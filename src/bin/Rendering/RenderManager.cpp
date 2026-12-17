// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "RenderManager.h"
#include "bin/CallSite.h"
#include "FontLoader.h"

#include <d3d11.h>

#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <dxgi.h>

#include "imgui_internal.h"
// stole this from MaxSu's detection meter
#include "include/lib/imgui_freetype.h"

#include "bin/Wheeler/Wheeler.h"
#include "bin/Rendering/TextureManager.h"

#include "bin/Animation/TimeInterpolator/TimeInterpolatorManager.h"


namespace stl
{
	using namespace SKSE::stl;

	// Installs a call-site hook only when the expected E8 call is there (it may already point at another plugin's
	// trampoline; write_call chains onto it). Logs the outcome so a wrong address shows in the log, not as a crash.
	template <class T>
	bool write_thunk_call(const char* a_name, WheelerHooks::Site site, decltype(&T::thunk) fn = &T::thunk)
	{
		auto& trampoline = SKSE::GetTrampoline();
		const auto hook = WheelerHooks::FindCallTo(T::id.address(), T::offset.offset(), site, REL::Module::IsVR());
		if (!hook) {
			logger::error("{} hook NOT installed: no call instruction at the expected site", a_name);
			return false;
		}
		T::func = trampoline.write_call<5>(hook, fn);
		logger::info("{} hook installed", a_name);
		return true;
	}
}

LRESULT RenderManager::WndProcHook::thunk(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	auto& io = ImGui::GetIO();
	if (uMsg == WM_KILLFOCUS) {
		io.ClearInputCharacters();
		io.ClearInputKeys();
	}

	return func(hWnd, uMsg, wParam, lParam);
}

void RenderManager::D3DInitHook::thunk()
{
	func();
	Initialize();
}

void RenderManager::D3DInitHook::Initialize()
{

	//INFO("RenderManager: Initializing...");
	auto render_manager = RE::BSGraphics::Renderer::GetSingleton();
	if (!render_manager) {
		logger::error("Cannot find render manager. Initialization failed!");
		return;
	}

	auto& render_data = render_manager->GetRuntimeData();

	//INFO("Getting swapchain...");
	auto swapchain = reinterpret_cast<IDXGISwapChain*>(render_data.renderWindows[0].swapChain);
	if (!swapchain) {
		ERROR("Cannot find swapchain. Initialization failed!");
		return;
	}

	//INFO("Getting swapchain desc...");
	DXGI_SWAP_CHAIN_DESC sd{};
	if (swapchain->GetDesc(std::addressof(sd)) < 0) {
		ERROR("IDXGISwapChain::GetDesc failed.");
		return;
	}

	device = reinterpret_cast<ID3D11Device*>(render_data.forwarder);
	Texture::device_ = device;
	context = reinterpret_cast<ID3D11DeviceContext*>(render_data.context);

	//INFO("Initializing ImGui...");
	ImGui::CreateContext();
	if (!ImGui_ImplWin32_Init(sd.OutputWindow)) {
		ERROR("ImGui initialization failed (Win32)");
		return;
	}
	if (!ImGui_ImplDX11_Init(device, context)) {
		ERROR("ImGui initialization failed (DX11)");
		return;
	}

	//INFO("...ImGui Initialized");


	WndProcHook::func = reinterpret_cast<WNDPROC>(
		SetWindowLongPtrA(
			sd.OutputWindow,
			GWLP_WNDPROC,
			reinterpret_cast<LONG_PTR>(WndProcHook::thunk)));
	if (!WndProcHook::func)
		ERROR("SetWindowLongPtrA failed!");

	//INFO("Building font atlas...");
	std::filesystem::path fontPath;
	bool foundCustomFont = false;
	const ImWchar* glyphRanges = 0;
#define FONTSETTING_PATH "Data\\SKSE\\Plugins\\wheeler\\resources\\fonts\\FontConfig.ini"
	CSimpleIniA ini;
	ini.LoadFile(FONTSETTING_PATH);
	if (!ini.IsEmpty()) {
		const char* language = ini.GetValue("config", "font", 0);
		if (language) {
			std::string fontDir = R"(Data\SKSE\Plugins\wheeler\resources\fonts\)" + std::string(language);
			// check if folder exists
			if (std::filesystem::exists(fontDir) && std::filesystem::is_directory(fontDir)) {
				for (const auto& entry : std::filesystem::directory_iterator(fontDir)) {
					auto entryPath = entry.path();
					if (entryPath.extension() == ".ttf" || entryPath.extension() == ".ttc") {
						fontPath = entryPath;
						foundCustomFont = true;
						break;
					}
				}
			}
			if (foundCustomFont) {
				std::string languageStr = language;
				//INFO("Loading font: {}", fontPath.string().c_str());
				if (languageStr == "Chinese") {
					//INFO("Glyph range set to Chinese");
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesChineseFull();
				} else if (languageStr == "Korean") {
					//INFO("Glyph range set to Korean");
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesKorean();
				} else if (languageStr == "Japanese") {
					//INFO("Glyph range set to Japanese");
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesJapanese();
				} else if (languageStr == "Thai") {
					//INFO("Glyph range set to Thai");
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesThai();
				} else if (languageStr == "Vietnamese") {
					//INFO("Glyph range set to Vietnamese");
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesVietnamese();
				} else if (languageStr == "Cyrillic") {
					glyphRanges = ImGui::GetIO().Fonts->GetGlyphRangesCyrillic();
					//INFO("Glyph range set to Cyrillic");
				} else if (languageStr == "Polish") {
					glyphRanges = FontLoader::GetGlyphRangesPolish();
					//INFO("Glyph range set to Polish");
				}
			} else {
				//INFO("No font found for language: {}", language);
			}
		}
	}
#define ENABLE_FREETYPE 1
#if ENABLE_FREETYPE
	ImFontAtlas* atlas = ImGui::GetIO().Fonts;
	atlas->FontBuilderIO = ImGuiFreeType::GetBuilderForFreeType();
	atlas->FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting;
#else
#endif
	if (foundCustomFont) {
		ImGui::GetIO().Fonts->AddFontFromFileTTF(fontPath.string().c_str(), 64.0f, NULL, glyphRanges);
	}
	
	//INFO("...font atlas built");

	initialized.store(true);

}

// VR only. There is no verified D3D initialization call site there.
void RenderManager::DXGIPresentHook::VRThunk(std::uint32_t a_p1)
{
	static std::once_flag init;
	std::call_once(init, [] { D3DInitHook::Initialize(); });
	thunk(a_p1);
}

void RenderManager::DXGIPresentHook::thunk(std::uint32_t a_p1)
{
	func(a_p1);

	if (!D3DInitHook::initialized.load())
		return;

	// prologue
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	// do stuff
	RenderManager::draw();

	// epilogue
	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

struct ImageSet
{
	std::int32_t my_image_width = 0;
	std::int32_t my_image_height = 0;
	ID3D11ShaderResourceView* my_texture = nullptr;
};


void RenderManager::MessageCallback(SKSE::MessagingInterface::Message* msg)  //CallBack & LoadTextureFromFile should called after resource loaded.
{
	if (msg->type == SKSE::MessagingInterface::kDataLoaded && D3DInitHook::initialized) {
		auto& io = ImGui::GetIO();
		io.MouseDrawCursor = true;
		io.WantSetMousePos = true;
	}
}

static bool g_hooksInstalled = false;

bool RenderManager::IsReady()
{
	return g_hooksInstalled && D3DInitHook::initialized.load();
}

bool RenderManager::Install()
{
	auto g_message = SKSE::GetMessagingInterface();
	if (!g_message) {
		ERROR("Messaging Interface Not Found!");
		return false;
	}

	g_message->RegisterListener(MessageCallback);

	// The trampoline is allocated once in main.cpp for every hook of this plugin.
	const bool vr = REL::Module::IsVR();
	const bool init = vr || stl::write_thunk_call<D3DInitHook>("D3D init", WheelerHooks::Site::Init);
	const bool present = init && stl::write_thunk_call<DXGIPresentHook>("Present", WheelerHooks::Site::Present,
		vr ? &DXGIPresentHook::VRThunk : &DXGIPresentHook::thunk);
	g_hooksInstalled = init && present;
	return g_hooksInstalled;
}



float RenderManager::GetResolutionScaleWidth()
{
	return ImGui::GetIO().DisplaySize.x / 1920.f;
}

float RenderManager::GetResolutionScaleHeight()
{
	return ImGui::GetIO().DisplaySize.y / 1080.f;
}


void RenderManager::draw()
{

	// Add UI elements here
	float deltaTime = ImGui::GetIO().DeltaTime;
	Wheeler::Update(deltaTime);
	TimeFloatInterpolatorManager::Update(deltaTime);

}
