// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "SettingsMenu.h"
#include "Config.h"
#include "UserInput/Controls.h"
#include "Wheeler/Wheeler.h"

#include <Windows.h>

// The pages are drawn with the Menu Framework's own ImGui, reached through its exported C functions.
// They are looked up at run time, so the plugin loads and works without the framework.
namespace SettingsMenu
{
	namespace
	{
		struct Vec2
		{
			float x, y;
		};

		struct ImGuiApi
		{
			bool (*checkbox)(const char*, bool*) = nullptr;
			bool (*sliderFloat)(const char*, float*, float, float, const char*, int) = nullptr;
			bool (*button)(const char*, Vec2) = nullptr;
			void (*text)(const char*, const char*) = nullptr;
			void (*separatorText)(const char*) = nullptr;
			bool (*inputInt)(const char*, int*, int, int, int) = nullptr;
			bool (*colorEdit4)(const char*, float*, int) = nullptr;
			bool (*inputText)(const char*, char*, size_t, int, void*, void*) = nullptr;
			void (*sameLine)(float, float) = nullptr;
			void (*setNextItemWidth)(float) = nullptr;
		} g_ui;

		constexpr size_t kTextSize = 1024;
		std::vector<std::array<char, kTextSize>> g_textBuffers;  // one per setting; used by the text settings
		std::string g_status;
		bool g_unsaved = false;

		void Text(const char* a_text) { g_ui.text(a_text, nullptr); }

		void Separator(const char* a_text)
		{
			if (g_ui.separatorText) {
				g_ui.separatorText(a_text);
			} else {
				Text(a_text);
			}
		}

		bool Button(const char* a_label) { return g_ui.button(a_label, Vec2{ 0.0f, 0.0f }); }

		void SameLine()
		{
			if (g_ui.sameLine) {
				g_ui.sameLine(0.0f, -1.0f);
			}
		}

		void SyncTextBuffers()
		{
			auto& settings = Config::Settings();
			g_textBuffers.resize(settings.size());
			for (size_t i = 0; i < settings.size(); i++) {
				const auto& setting = settings[i];
				if (setting.type == Config::SettingType::kString || setting.type == Config::SettingType::kList) {
					strncpy_s(g_textBuffers[i].data(), kTextSize, setting.s.c_str(), _TRUNCATE);
				}
			}
		}

		/// Values go live on the game's main thread, where the wheel and the input code read them.
		void ApplyOnMainThread()
		{
			if (auto* tasks = SKSE::GetTaskInterface()) {
				tasks->AddTask([]() {
					Config::ApplyToLive();
					Controls::BindAllInputsFromConfig();
				});
			}
		}

		std::string KeyName(uint32_t a_code)
		{
			if (a_code == 0) {
				return "not bound";
			}
			if (a_code >= 266 && a_code <= 281) {
				static constexpr const char* pad[] = { "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Start", "Back",
					"Left Stick", "Right Stick", "LB", "RB", "A", "B", "X", "Y", "LT", "RT" };
				return pad[a_code - 266];
			}
			if (a_code >= 256 && a_code < 266) {
				static constexpr const char* mouse[] = { "Mouse Left", "Mouse Right", "Mouse Middle", "Mouse 4", "Mouse 5",
					"Mouse 6", "Mouse 7", "Mouse 8", "Wheel Up", "Wheel Down" };
				return mouse[a_code - 256];
			}
			if (a_code < 256) {
				// DirectInput code: the low 7 bits are the scan code, the high bit marks an extended key.
				char name[64] = {};
				const LONG lParam = static_cast<LONG>((a_code & 0x7F) << 16) | ((a_code & 0x80) ? (1L << 24) : 0L);
				if (GetKeyNameTextA(lParam, name, sizeof(name)) > 0) {
					return name;
				}
			}
			return "?";
		}

		bool DrawSetting(Config::Setting& a_setting, size_t a_index)
		{
			using Type = Config::SettingType;
			const std::string label = fmt::format("{}##{}.{}", a_setting.label, a_setting.section, a_setting.key);

			switch (a_setting.type) {
			case Type::kFloat:
				{
					float value = a_setting.f;
					const char* format = (a_setting.max - a_setting.min) > 20.0f ? "%.1f" : "%.2f";
					if (g_ui.sliderFloat(label.c_str(), &value, a_setting.min, a_setting.max, format, 0)) {
						a_setting.f = value;
						return true;
					}
					return false;
				}
			case Type::kBool:
				return g_ui.checkbox(label.c_str(), &a_setting.b);
			case Type::kUInt:
				{
					int value = static_cast<int>(a_setting.u);
					if (g_ui.inputInt(label.c_str(), &value, 1, 5, 0)) {
						a_setting.u = static_cast<uint32_t>(std::clamp(value, static_cast<int>(a_setting.min), static_cast<int>(a_setting.max)));
						return true;
					}
					return false;
				}
			case Type::kKey:
				{
					bool changed = false;
					int value = static_cast<int>(a_setting.u);
					if (g_ui.setNextItemWidth) {
						g_ui.setNextItemWidth(160.0f);
					}
					if (g_ui.inputInt(label.c_str(), &value, 1, 10, 0)) {
						a_setting.u = static_cast<uint32_t>(std::clamp(value, 0, 300));
						changed = true;
					}
					SameLine();
					Text(fmt::format("[{}]", KeyName(a_setting.u)).c_str());
					return changed;
				}
			case Type::kColor:
				{
					// ImU32 is A B G R from the high byte down
					const uint32_t packed = a_setting.u;
					float color[4] = {
						static_cast<float>(packed & 0xFF) / 255.0f,
						static_cast<float>((packed >> 8) & 0xFF) / 255.0f,
						static_cast<float>((packed >> 16) & 0xFF) / 255.0f,
						static_cast<float>((packed >> 24) & 0xFF) / 255.0f
					};
					if (g_ui.colorEdit4(label.c_str(), color, 0)) {
						const auto channel = [](float a_value) {
							return static_cast<uint32_t>(std::lround(std::clamp(a_value, 0.0f, 1.0f) * 255.0f));
						};
						a_setting.u = channel(color[0]) | (channel(color[1]) << 8) | (channel(color[2]) << 16) | (channel(color[3]) << 24);
						return true;
					}
					return false;
				}
			case Type::kString:
			case Type::kList:
				{
					if (a_index >= g_textBuffers.size()) {
						return false;
					}
					auto& buffer = g_textBuffers[a_index];
					if (a_setting.s.size() >= kTextSize) {
						// Editing would cut the value: it stays as it is in the INI file.
						Text(fmt::format("{}: too long to edit here, change it in the INI file", a_setting.label).c_str());
						return false;
					}
					if (g_ui.inputText(label.c_str(), buffer.data(), kTextSize, 0, nullptr, nullptr)) {
						a_setting.s = buffer.data();
						return true;
					}
					return false;
				}
			}
			return false;
		}

		struct Section
		{
			const char* name;   // INI section
			const char* title;  // heading on the page
		};

		void DrawSections(std::initializer_list<Section> a_sections)
		{
			auto& settings = Config::Settings();
			bool changed = false;
			for (const auto& section : a_sections) {
				Separator(section.title);
				for (size_t i = 0; i < settings.size(); i++) {
					if (std::strcmp(settings[i].section, section.name) == 0) {
						changed |= DrawSetting(settings[i], i);
					}
				}
			}
			if (changed) {
				g_unsaved = true;
				g_status.clear();
				ApplyOnMainThread();
			}
		}

		void DrawFooter()
		{
			Separator("Save");
			if (Button("Save to INI")) {
				if (auto* tasks = SKSE::GetTaskInterface()) {
					tasks->AddTask([]() {
						const bool ok = Config::SaveToIni();
						g_status = ok ? "Saved to Styles.ini and Controls.ini." : "Could not write the INI files (see wheeler.log).";
						g_unsaved = !ok;
					});
				}
			}
			SameLine();
			if (Button("Reload from INI")) {
				if (auto* tasks = SKSE::GetTaskInterface()) {
					tasks->AddTask([]() {
						Config::ReadStyleConfig();
						Config::ReadControlConfig();
						Controls::BindAllInputsFromConfig();
						SyncTextBuffers();
						g_status = "Reloaded.";
						g_unsaved = false;
					});
				}
			}
			SameLine();
			if (Button("Defaults")) {
				if (auto* tasks = SKSE::GetTaskInterface()) {
					tasks->AddTask([]() {
						Config::ResetToDefaults();
						Config::ApplyToLive();
						Controls::BindAllInputsFromConfig();
						SyncTextBuffers();
						g_status = "Defaults set. Not saved yet.";
						g_unsaved = true;
					});
				}
			}
			if (!g_status.empty()) {
				Text(g_status.c_str());
			} else if (g_unsaved) {
				Text("Changes apply at once. Not saved yet.");
			}
		}

		void __stdcall DrawGeneral()
		{
			DrawSections({ { "Control.Wheel", "Wheel" }, { "Favorites", "Favorites" }, { "BeastForm", "Beast form" } });
			Text("Include / Exclude: 0xFormID~Plugin.esp, or an editor ID (needs powerofthree's Tweaks).");
			if (Button("Rebuild wheels from favorites")) {
				if (auto* tasks = SKSE::GetTaskInterface()) {
					tasks->AddTask([]() { Wheeler::SetNeedsFavoritesSync(true); });
				}
				g_status = "The wheels are rebuilt the next time the wheel opens.";
			}
			DrawFooter();
		}

		void __stdcall DrawWheel()
		{
			Text("Sizes and positions are for a 1080p screen and scale with the resolution.");
			DrawSections({ { "Styling.Wheel", "Wheel" }, { "Animation", "Animation" } });
			DrawFooter();
		}

		void __stdcall DrawItems()
		{
			Text("Sizes and positions are for a 1080p screen and scale with the resolution.");
			DrawSections({ { "Styling.Item.Slot.Text", "Slot: item name" },
				{ "Styling.Item.Slot.Texture", "Slot: icon" },
				{ "Styling.Item.Slot.BackgroundTexture", "Slot: background texture" },
				{ "Styling.Item.Highlight.Text", "Center: item name" },
				{ "Styling.Item.Highlight.Texture", "Center: icon" },
				{ "Styling.Item.Highlight.Desc", "Center: description" },
				{ "Styling.Item.Highlight.StatText", "Center: stat value" },
				{ "Styling.Item.Highlight.StatIcon", "Center: stat icon" },
				{ "Styling.Entry.Highlight.Text", "Center: item counter (1 / 3)" } });
			DrawFooter();
		}

		void __stdcall DrawKeys()
		{
			Text("Codes: keyboard = scan code, mouse = 256 + button (264 / 265 = wheel up / down),");
			Text("gamepad = 266 to 281 (D-pad, Start, Back, sticks, LB, RB, A, B, X, Y, LT, RT). 0 = not bound.");
			DrawSections({ { "InputBindings.MKB", "Keyboard and mouse" }, { "InputBindings.GamePad", "Gamepad" } });
			DrawFooter();
		}

		template <class T>
		bool Resolve(HMODULE a_module, const char* a_name, T& a_out)
		{
			a_out = reinterpret_cast<T>(GetProcAddress(a_module, a_name));
			return a_out != nullptr;
		}
	}

	void Install()
	{
		const HMODULE framework = GetModuleHandleW(L"SKSEMenuFramework.dll");
		if (!framework) {
			logger::info("SKSE Menu Framework not found: settings are in Styles.ini and Controls.ini only");
			return;
		}

		using AddSectionItem_t = void (*)(const char*, void(__stdcall*)());
		AddSectionItem_t addSectionItem = nullptr;
		const bool ok = Resolve(framework, "AddSectionItem", addSectionItem) &&
		                Resolve(framework, "igCheckbox", g_ui.checkbox) &&
		                Resolve(framework, "igSliderFloat", g_ui.sliderFloat) &&
		                Resolve(framework, "igButton", g_ui.button) &&
		                Resolve(framework, "igTextUnformatted", g_ui.text) &&
		                Resolve(framework, "igInputInt", g_ui.inputInt) &&
		                Resolve(framework, "igColorEdit4", g_ui.colorEdit4) &&
		                Resolve(framework, "igInputText", g_ui.inputText);
		Resolve(framework, "igSeparatorText", g_ui.separatorText);
		Resolve(framework, "igSameLine", g_ui.sameLine);
		Resolve(framework, "igSetNextItemWidth", g_ui.setNextItemWidth);
		if (!ok) {
			logger::warn("SKSE Menu Framework exports incomplete: settings are in Styles.ini and Controls.ini only");
			return;
		}

		SyncTextBuffers();
		addSectionItem("Favorite Wheeler/General", &DrawGeneral);
		addSectionItem("Favorite Wheeler/Wheel", &DrawWheel);
		addSectionItem("Favorite Wheeler/Text and icons", &DrawItems);
		addSectionItem("Favorite Wheeler/Keys", &DrawKeys);
		logger::info("Settings pages registered with SKSE Menu Framework");
	}
}
