// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "TextureManager.h"
#define NANOSVG_IMPLEMENTATION
#define NANOSVG_ALL_COLOR_KEYWORDS
#include "include/lib/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "include/lib/nanosvgrast.h"


#include <charconv>
#include <chrono>
#include <execution>
#include <filesystem>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <wrl/client.h>

namespace
{
	namespace fs = std::filesystem;
	using Clock = std::chrono::steady_clock;
	using Microsoft::WRL::ComPtr;
	using Image = Texture::Image;
	using Svg = std::unique_ptr<NSVGimage, decltype(&nsvgDelete)>;

	// The wheel copies Image by value. Only this pool owns the views, for the
	// whole D3D session. No SVG data or disk cache survives initialization.
	std::vector<ComPtr<ID3D11ShaderResourceView>> views;

	double Since(Clock::time_point t)
	{
		return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
	}

	struct Raster
	{
		Svg svg{ nullptr, nsvgDelete };
		std::unique_ptr<unsigned char[]> pixels;
		int width{}, height{};
		Image* result{};
		std::string name;

		void Render() noexcept
		{
			std::unique_ptr<NSVGrasterizer, decltype(&nsvgDeleteRasterizer)> raster(
				nsvgCreateRasterizer(), nsvgDeleteRasterizer);
			if (!raster) return;
			pixels.reset(new (std::nothrow) unsigned char[size_t(width) * height * 4]);
			if (!pixels) return;
			nsvgRasterize(raster.get(), svg.get(), 0, 0, 1, pixels.get(), width, height, width * 4);
		}

		bool Upload(ID3D11Device* device) const
		{
			if (!pixels) return false;
			D3D11_TEXTURE2D_DESC desc{};
			desc.Width = width;
			desc.Height = height;
			desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.Usage = D3D11_USAGE_DEFAULT;
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			D3D11_SUBRESOURCE_DATA data{ pixels.get(), desc.Width * 4, 0 };
			ComPtr<ID3D11Texture2D> texture;
			ComPtr<ID3D11ShaderResourceView> view;
			if (FAILED(device->CreateTexture2D(&desc, &data, texture.GetAddressOf())) ||
				FAILED(device->CreateShaderResourceView(texture.Get(), nullptr, view.GetAddressOf()))) {
				return false;
			}
			views.emplace_back(std::move(view));
			*result = { views.back().Get(), width, height };
			return true;
		}
	};

	struct Loader
	{
		// Exact byte equality, including on hash collisions. Node addresses
		// survive rehash. NanoSVG only modifies a separate writable copy.
		std::unordered_map<std::string, Image> cache;
		std::vector<Raster> batch;
		std::vector<std::pair<Image*, Image*>> bindings;
		size_t pendingBytes{}, bytes{}, shared{}, failed{}, skipped{}, uploaded{};
		double lookup{}, read{}, parse{}, raster{}, upload{};

		void Flush()
		{
			if (batch.empty()) return;
			auto t = Clock::now();
			// Only independent NanoSVG buffers run concurrently. No game
			// objects, MO2 paths, ImGui or D3D calls on pool threads.
			std::for_each(std::execution::par, batch.begin(), batch.end(),
				[](Raster& job) noexcept { job.Render(); });
			raster += Since(t);
			t = Clock::now();
			for (auto& job : batch) {
				if (job.Upload(Texture::device_)) {
					++uploaded;
					bytes += size_t(job.width) * job.height * 4;
				} else {
					++failed;
					logger::warn("Cannot create icon {}", job.name);
				}
			}
			upload += Since(t);
			batch.clear();
			pendingBytes = 0;
		}

		void Queue(const fs::path& path, Image& destination)
		{
			auto t = Clock::now();
			std::ifstream file(path, std::ios::binary | std::ios::ate);
			const std::streamoff count = file.tellg();
			if (count <= 0 || count > 64 * 1024 * 1024) {
				++failed;
				logger::warn("Unreadable or oversized icon {}", path.filename().string());
				return;
			}
			std::string data(static_cast<size_t>(count), '\0');
			if (!file.seekg(0).read(data.data(), count)) {
				++failed;
				logger::warn("Short read for icon {}", path.filename().string());
				return;
			}
			read += Since(t);
			auto [it, fresh] = cache.try_emplace(data);
			bindings.emplace_back(&destination, &it->second);
			if (!fresh) {
				++shared;
				return;
			}

			t = Clock::now();
			Svg svg(nsvgParse(data.data(), "px", 96.0f), nsvgDelete);
			parse += Since(t);
			constexpr float limit = D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
			if (!svg || !(svg->width >= 1 && svg->height >= 1 &&
				svg->width <= limit && svg->height <= limit)) {
				++failed;
				logger::warn("Invalid SVG dimensions for {}", path.filename().string());
				return;
			}
			const int w = static_cast<int>(svg->width), h = static_cast<int>(svg->height);
			const auto size = size_t(w) * h * 4;
			// Bound temporary RGBA memory. Render larger artwork on its own.
			if (batch.size() >= 8 || pendingBytes + size > 8 * 1024 * 1024) Flush();
			batch.push_back({ std::move(svg), {}, w, h, &it->second, path.filename().string() });
			pendingBytes += size;
		}

		template <class F>
		void Visit(const std::string& folder, F fn)
		{
			std::error_code ec;
			for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
				const auto& path = it->path();
				if (path.extension() == ".svg") fn(path, path.filename().string());
			}
			if (ec) logger::warn("Cannot enumerate {} ({})", folder, ec.value());
		}
	};
}

void Texture::Init()
{
	if (!device_ || !views.empty()) return;
	const auto start = Clock::now();
	Loader loader;
	loader.Visit(icon_directory, [&](const auto& path, const std::string& name) {
		if (const auto it = icon_type_name_map.find(name); it != icon_type_name_map.end()) {
			loader.Queue(path, icon_struct[static_cast<uint32_t>(it->second)]);
		}
	});
	auto* handler = RE::TESDataHandler::GetSingleton();
	if (handler) {
		loader.Visit(icon_custom_directory, [&](const auto& path, const std::string& name) {
			const std::string_view stem(name.data(), name.size() - 4);
			if (stem.starts_with("KWD_") && stem.size() > 4) {
				loader.Queue(path, icon_struct_keyword[std::string(stem.substr(4))]);
				return;
			}
			if (!stem.starts_with("FID_")) return;
			auto pos = stem.find("_0x", 4);
			if (pos == stem.npos) pos = stem.find("_0X", 4);
			if (pos == stem.npos || pos == 4) { ++loader.skipped; return; }
			uint32_t id{};
			const auto last = stem.data() + stem.size();
			const auto parsed = std::from_chars(stem.data() + pos + 3, last, id, 16);
			if (parsed.ec != std::errc{} || parsed.ptr != last) { ++loader.skipped; return; }
			const auto t = Clock::now();
			auto* form = handler->LookupForm(id, stem.substr(4, pos - 4));
			loader.lookup += Since(t);
			if (!form) { ++loader.skipped; return; }
			loader.Queue(path, icon_struct_formID[form->GetFormID()]);
		});
	}
	loader.Flush();
	for (auto [dest, image] : loader.bindings) {
		if (image->texture) *dest = *image;
	}
	// A failed custom image must not mask a working keyword or type fallback.
	std::erase_if(icon_struct_formID, [](const auto& item) { return !item.second.texture; });
	std::erase_if(icon_struct_keyword, [](const auto& item) { return !item.second.texture; });
	logger::info("Icons: {} textures, {} shared, {} skipped, {} failed, {:.1f} MiB. "
		"Total {:.1f} ms (lookup {:.1f}, read {:.1f}, parse {:.1f}, raster {:.1f}, upload {:.1f})",
		loader.uploaded, loader.shared, loader.skipped, loader.failed, loader.bytes / 1048576.0,
		Since(start), loader.lookup, loader.read, loader.parse, loader.raster, loader.upload);
}


Texture::Image Texture::GetIconImage(icon_image_type a_imageType, RE::TESForm* a_form)
{
	// look for formId matches
	if (a_form) {
		if (icon_struct_formID.contains(a_form->GetFormID())) {
			return icon_struct_formID[a_form->GetFormID()];
		}
		// look for keyword matches
		const auto keywordForm = a_form->As<RE::BGSKeywordForm>();
		if (keywordForm) {
			for (auto& entry : icon_struct_keyword) {
				if (keywordForm->HasKeywordString(entry.first)) {
					return entry.second;
				}
			}
		}
	}
	// look for type matches
	return icon_struct[static_cast<int32_t>(a_imageType)];
}
