// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "Config.h"
#include "UserInput/Controls.h"
#include "Wheeler/Wheeler.h"
#include "imgui.h"
#include <sstream>

#define STYLESETTINGS_PATH "Data\\SKSE\\Plugins\\wheeler\\Styles.ini"
#define CONTROLSETTINGS_PATH "Data\\SKSE\\Plugins\\wheeler\\Controls.ini"

namespace
{
	std::vector<std::string> ParseCommaSeparatedString(const std::string& input)
	{
		std::vector<std::string> result;
		std::stringstream ss(input);
		std::string item;

		while (std::getline(ss, item, ',')) {
			size_t start = item.find_first_not_of(" \t\r\n");
			if (start == std::string::npos) {
				continue;  // empty or whitespace-only
			}
			size_t end = item.find_last_not_of(" \t\r\n");
			std::string trimmed = item.substr(start, end - start + 1);
			if (!trimmed.empty()) {
				result.push_back(trimmed);
			}
		}
		return result;
	}

	std::string JoinCommaSeparated(const std::vector<std::string>& a_list)
	{
		std::string out;
		for (const auto& item : a_list) {
			if (!out.empty()) {
				out += ",";
			}
			out += item;
		}
		return out;
	}

	bool ParseUInt(const char* a_str, uint32_t& a_out)
	{
		if (!a_str) {
			return false;
		}
		try {
			std::string str(a_str);
			size_t start = str.find_first_not_of(" \t");
			if (start == std::string::npos) {
				return false;
			}
			const bool hex = str.size() > start + 1 && str[start] == '0' && (str[start + 1] == 'x' || str[start + 1] == 'X');
			a_out = static_cast<uint32_t>(std::stoul(str, nullptr, hex ? 16 : 10));
			return true;
		} catch (const std::exception&) {
			return false;
		}
	}

	bool ParseFloat(const char* a_str, float& a_out)
	{
		if (!a_str) {
			return false;
		}
		try {
			a_out = std::stof(a_str);
			return true;
		} catch (const std::exception&) {
			return false;
		}
	}

	std::vector<Config::Setting> g_settings;
	bool g_registered = false;
	float g_scale = 1.f;

	using Type = Config::SettingType;
	using File = Config::SettingFile;

	void Add(File a_file, const char* a_section, const char* a_key, const char* a_label, Type a_type, void* a_live,
		bool a_scaled = false, float a_min = 0.f, float a_max = 0.f)
	{
		Config::Setting s{ a_file, a_section, a_key, a_label, a_type, a_live, a_scaled, a_min, a_max };
		switch (a_type) {
		case Type::kFloat:
			s.f = s.fDefault = *static_cast<float*>(a_live);
			break;
		case Type::kBool:
			s.b = s.bDefault = *static_cast<bool*>(a_live);
			break;
		case Type::kUInt:
		case Type::kColor:
		case Type::kKey:
			s.u = s.uDefault = *static_cast<uint32_t*>(a_live);
			break;
		case Type::kString:
			s.s = s.sDefault = *static_cast<std::string*>(a_live);
			break;
		case Type::kList:
			s.s = s.sDefault = JoinCommaSeparated(*static_cast<std::vector<std::string>*>(a_live));
			break;
		}
		g_settings.push_back(std::move(s));
	}

	void Flt(File a_file, const char* a_section, const char* a_key, const char* a_label, float& a_live, bool a_scaled, float a_min, float a_max)
	{
		Add(a_file, a_section, a_key, a_label, Type::kFloat, &a_live, a_scaled, a_min, a_max);
	}
	void Bool(File a_file, const char* a_section, const char* a_key, const char* a_label, bool& a_live)
	{
		Add(a_file, a_section, a_key, a_label, Type::kBool, &a_live);
	}
	void UInt(File a_file, const char* a_section, const char* a_key, const char* a_label, uint32_t& a_live, float a_min, float a_max)
	{
		Add(a_file, a_section, a_key, a_label, Type::kUInt, &a_live, false, a_min, a_max);
	}
	void Col(const char* a_section, const char* a_key, const char* a_label, ImU32& a_live)
	{
		Add(File::kStyles, a_section, a_key, a_label, Type::kColor, &a_live);
	}
	void Key(const char* a_section, const char* a_key, const char* a_label, uint32_t& a_live)
	{
		Add(File::kControls, a_section, a_key, a_label, Type::kKey, &a_live, false, 0.f, 300.f);
	}
	void Str(File a_file, const char* a_section, const char* a_key, const char* a_label, std::string& a_live)
	{
		Add(a_file, a_section, a_key, a_label, Type::kString, &a_live);
	}
	void List(File a_file, const char* a_section, const char* a_key, const char* a_label, std::vector<std::string>& a_live)
	{
		Add(a_file, a_section, a_key, a_label, Type::kList, &a_live);
	}

	// Built once, before anything is scaled, so the defaults recorded here are the unscaled built-in values.
	void EnsureRegistered()
	{
		if (g_registered) {
			return;
		}
		g_registered = true;
		g_settings.reserve(160);

		const File S = File::kStyles;
		const File C = File::kControls;

		{
			using namespace Config::Styling::Wheel;
			const char* sec = "Styling.Wheel";
			Bool(S, sec, "UseGeometricPrimitiveForBackgroundTexture", "Draw the wheel with shapes instead of textures", UseGeometricPrimitiveForBackgroundTexture);
			Bool(S, sec, "BlurOnOpen", "Blur the screen while open", BlurOnOpen);
			Flt(S, sec, "SlowTimeScale", "Time scale while open (1 = no slowdown, 0 = pause)", SlowTimeScale, false, 0.f, 1.f);
			Flt(S, sec, "WheelBackgroundTextureScale", "Background texture scale", WheelBackgroundTextureScale, true, 0.f, 3.f);
			Flt(S, sec, "InnerCircleRadius", "Inner radius", InnerCircleRadius, true, 20.f, 600.f);
			Flt(S, sec, "OuterCircleRadius", "Outer radius", OuterCircleRadius, true, 40.f, 900.f);
			Flt(S, sec, "InnerSpacing", "Gap between slots", InnerSpacing, true, 0.f, 60.f);
			Flt(S, sec, "ActiveArcWidth", "Active arc width", ActiveArcWidth, true, 0.f, 40.f);
			Flt(S, sec, "CenterOffsetX", "Wheel position X (from screen center)", CenterOffsetX, true, -960.f, 960.f);
			Flt(S, sec, "CenterOffsetY", "Wheel position Y (from screen center)", CenterOffsetY, true, -540.f, 540.f);
			Bool(S, sec, "CursorIndicatorInwardFacing", "Cursor indicator points inward", CursorIndicatorInwardFacing);
			Flt(S, sec, "CursorIndicatorDist", "Cursor indicator distance", CursorIndicatorDist, true, 0.f, 100.f);
			Flt(S, sec, "CursorIndicatorArcAngle", "Cursor indicator arc angle (radians)", CursorIndicatorArcAngle, false, 0.f, 3.14f);
			Flt(S, sec, "CusorIndicatorArcWidth", "Cursor indicator arc width", CusorIndicatorArcWidth, true, 0.f, 30.f);
			Flt(S, sec, "CursorIndicatorTriangleSideLength", "Cursor indicator triangle size", CursorIndicatorTriangleSideLength, true, 0.f, 40.f);
			Flt(S, sec, "WheelIndicatorOffsetX", "Wheel dots position X", WheelIndicatorOffsetX, true, -960.f, 960.f);
			Flt(S, sec, "WheelIndicatorOffsetY", "Wheel dots position Y", WheelIndicatorOffsetY, true, -540.f, 540.f);
			Flt(S, sec, "WheelIndicatorSize", "Wheel dot size", WheelIndicatorSize, true, 0.f, 60.f);
			Flt(S, sec, "WheelIndicatorSpacing", "Wheel dot spacing", WheelIndicatorSpacing, true, 0.f, 200.f);
			Col(sec, "WheelIndicatorActiveColor", "Wheel dot colour, active", WheelIndicatorActiveColor);
			Col(sec, "WheelIndicatorInactiveColor", "Wheel dot colour, inactive", WheelIndicatorInactiveColor);
			Col(sec, "HoveredColorBegin", "Hovered slot colour, inner", HoveredColorBegin);
			Col(sec, "HoveredColorEnd", "Hovered slot colour, outer", HoveredColorEnd);
			Col(sec, "UnhoveredColorBegin", "Slot colour, inner", UnhoveredColorBegin);
			Col(sec, "UnhoveredColorEnd", "Slot colour, outer", UnhoveredColorEnd);
			Col(sec, "ActiveArcColorBegin", "Active arc colour, start", ActiveArcColorBegin);
			Col(sec, "ActiveArcColorEnd", "Active arc colour, end", ActiveArcColorEnd);
			Col(sec, "InActiveArcColorBegin", "Inactive arc colour, start", InActiveArcColorBegin);
			Col(sec, "InActiveArcColorEnd", "Inactive arc colour, end", InActiveArcColorEnd);
			Col(sec, "CursorIndicatorColor", "Cursor indicator colour", CursorIndicatorColor);
			Col(sec, "TextColor", "Text colour", TextColor);
			Col(sec, "TextShadowColor", "Text shadow colour", TextShadowColor);
		}
		{
			using namespace Config::Animation;
			const char* sec = "Animation";
			Flt(S, sec, "EntryHighlightExpandTime", "Highlight grow time (s)", EntryHighlightExpandTime, false, 0.f, 1.f);
			Flt(S, sec, "EntryHighlightRetractTime", "Highlight shrink time (s)", EntryHighlightRetractTime, false, 0.f, 1.f);
			Flt(S, sec, "EntryHighlightExpandScale", "Highlight grow amount", EntryHighlightExpandScale, false, 0.f, 1.f);
			Flt(S, sec, "EntryInputBumpTime", "Press bump time (s)", EntryInputBumpTime, false, 0.f, 1.f);
			Flt(S, sec, "EntryInputBumpScale", "Press bump amount", EntryInputBumpScale, false, -1.f, 1.f);
			Flt(S, sec, "FadeTime", "Fade in/out time (s, 0 = off)", FadeTime, false, 0.f, 1.f);
			Flt(S, sec, "ToggleVerticalFadeDistance", "Fade slide distance, vertical", ToggleVerticalFadeDistance, true, -200.f, 200.f);
			Flt(S, sec, "ToggleHorizontalFadeDistance", "Fade slide distance, horizontal", ToggleHorizontalFadeDistance, true, -200.f, 200.f);
		}
		{
			namespace T = Config::Styling::Entry::Highlight::Text;
			const char* sec = "Styling.Entry.Highlight.Text";
			Flt(S, sec, "OffsetX", "Offset X", T::OffsetX, true, -600.f, 600.f);
			Flt(S, sec, "OffsetY", "Offset Y", T::OffsetY, true, -600.f, 600.f);
			Flt(S, sec, "Size", "Text size", T::Size, true, 0.f, 120.f);
		}
		{
			namespace I = Config::Styling::Item::Slot;
			Flt(S, "Styling.Item.Slot.BackgroundTexture", "Scale", "Scale", I::BackgroundTexture::Scale, true, 0.f, 2.f);
			Flt(S, "Styling.Item.Slot.Texture", "OffsetX", "Offset X", I::Texture::OffsetX, true, -300.f, 300.f);
			Flt(S, "Styling.Item.Slot.Texture", "OffsetY", "Offset Y", I::Texture::OffsetY, true, -300.f, 300.f);
			Flt(S, "Styling.Item.Slot.Texture", "Scale", "Icon scale", I::Texture::Scale, true, 0.f, 2.f);
			Flt(S, "Styling.Item.Slot.Text", "OffsetX", "Offset X", I::Text::OffsetX, true, -300.f, 300.f);
			Flt(S, "Styling.Item.Slot.Text", "OffsetY", "Offset Y", I::Text::OffsetY, true, -300.f, 300.f);
			Flt(S, "Styling.Item.Slot.Text", "Size", "Text size", I::Text::Size, true, 0.f, 120.f);
			UInt(S, "Styling.Item.Slot.Text", "MaxLength", "Longest name in characters, then \"...\" (0 = no limit)", I::Text::MaxLength, 0.f, 64.f);
			UInt(S, "Styling.Item.Slot.Text", "MaxLines", "Lines a name may take (wraps at the length above, or at 16)", I::Text::MaxLines, 1.f, 3.f);
		}
		{
			namespace H = Config::Styling::Item::Highlight;
			Flt(S, "Styling.Item.Highlight.Texture", "OffsetX", "Offset X", H::Texture::OffsetX, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Texture", "OffsetY", "Offset Y", H::Texture::OffsetY, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Texture", "Scale", "Icon scale", H::Texture::Scale, true, 0.f, 2.f);
			Flt(S, "Styling.Item.Highlight.Text", "OffsetX", "Offset X", H::Text::OffsetX, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Text", "OffsetY", "Offset Y", H::Text::OffsetY, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Text", "Size", "Text size", H::Text::Size, true, 0.f, 120.f);
			Flt(S, "Styling.Item.Highlight.Desc", "OffsetX", "Offset X", H::Desc::OffsetX, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Desc", "OffsetY", "Offset Y", H::Desc::OffsetY, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.Desc", "Size", "Text size", H::Desc::Size, true, 0.f, 120.f);
			Flt(S, "Styling.Item.Highlight.Desc", "LineLength", "Line length", H::Desc::LineLength, true, 50.f, 1200.f);
			Flt(S, "Styling.Item.Highlight.Desc", "LineSpacing", "Line spacing", H::Desc::LineSpacing, true, 0.f, 60.f);
			Flt(S, "Styling.Item.Highlight.StatText", "OffsetX", "Offset X", H::StatText::OffsetX, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.StatText", "OffsetY", "Offset Y", H::StatText::OffsetY, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.StatText", "Size", "Text size", H::StatText::Size, true, 0.f, 120.f);
			Flt(S, "Styling.Item.Highlight.StatIcon", "OffsetX", "Offset X", H::StatIcon::OffsetX, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.StatIcon", "OffsetY", "Offset Y", H::StatIcon::OffsetY, true, -600.f, 600.f);
			Flt(S, "Styling.Item.Highlight.StatIcon", "Scale", "Icon scale", H::StatIcon::Scale, true, 0.f, 2.f);
		}
		{
			using namespace Config::Control::Wheel;
			const char* sec = "Control.Wheel";
			Flt(C, sec, "OpacityMultiplier", "Opacity", OpacityMultiplier, false, 0.f, 1.f);
			Flt(C, sec, "CursorRadiusPerEntry", "Mouse travel per slot", CursorRadiusPerEntry, true, 1.f, 60.f);
			Flt(C, sec, "ToggleHoldThreshold", "Hold time before release closes the wheel (s)", ToggleHoldThreshold, false, 0.f, 2.f);
			Bool(C, sec, "PauseGame", "Pause the game while the wheel is open", PauseGame);
			Bool(C, sec, "LeftStickSelects", "Left stick also moves the selection", LeftStickSelects);
			Bool(C, sec, "DoubleActivateDisable", "DoubleActivateDisable", DoubleActivateDisable);
			UInt(C, sec, "MaxEntriesPerWheel", "Slots per wheel (0 = no limit)", MaxEntriesPerWheel, 0.f, 40.f);
			UInt(C, sec, "EnableEditMode", "Edit mode in inventory / magic menu (unsupported)", EnableEditMode, 0.f, 1.f);
			Bool(C, sec, "HideGameUIInEditMode", "Hide the game menu in edit mode", HideGameUIInEditMode);
			Bool(C, sec, "AllowVanillaFavEventHandling", "Keep the game's own favorites key handling (needs a restart)", AllowVanillaFavEventHandling);
			List(C, sec, "AdditionalBlockedMenus", "Menus that block the wheel (comma separated)", AdditionalBlockedMenus);
			Bool(C, sec, "ShowWheelLabels", "Show wheel labels", ShowWheelLabels);
			Str(C, sec, "WheelLabel0", "Label, wheel 1", WheelLabel0);
			Str(C, sec, "WheelLabel1", "Label, wheel 2", WheelLabel1);
			Str(C, sec, "WheelLabel2", "Label, wheel 3", WheelLabel2);
			Str(C, sec, "WheelLabel3", "Label, wheel 4", WheelLabel3);
			Flt(C, sec, "TextOffsetY", "Label offset Y", WheelLabelTextOffsetY, true, -100.f, 100.f);
			Flt(C, sec, "FontSize", "Label text size", WheelLabelFontSize, true, 0.f, 80.f);
		}
		{
			using namespace Config::Favorites;
			const char* sec = "Favorites";
			Bool(C, sec, "HideImportantItems", "Leave out items marked Important (Double Favorite As Important)", HideImportantItems);
			Bool(C, sec, "ResyncOnOpen", "Check favorites every time the wheel opens (Persistent Favorites)", ResyncOnOpen);
			Bool(C, sec, "RememberSlots", "Returning favorites go back to their old slot", RememberSlots);
		}
		{
			using namespace Config::BeastForm;
			const char* sec = "BeastForm";
			Bool(C, sec, "Enable", "Beast form wheel (werewolf, werebear, Vampire Lord)", Enable);
			Bool(C, sec, "ShowHumanPowers", "Also list shouts and powers known before transforming", ShowHumanPowers);
			Str(C, sec, "WheelLabel", "Label", WheelLabel);
			List(C, sec, "ExtraRaces", "More beast races (editor IDs, comma separated)", ExtraRaces);
			List(C, sec, "Include", "Always list (editor ID or 0xFormID~Plugin, comma separated)", Include);
			List(C, sec, "Exclude", "Never list (editor ID or 0xFormID~Plugin, comma separated)", Exclude);
		}
		{
			using namespace Config::InputBindings::GamePad;
			const char* sec = "InputBindings.GamePad";
			Key(sec, "toggleWheel", "Open / close wheel", toggleWheel);
			Key(sec, "nextWheel", "Next wheel", nextWheel);
			Key(sec, "prevWheel", "Previous wheel", prevWheel);
			Key(sec, "nextItem", "Next item in slot", nextItem);
			Key(sec, "prevItem", "Previous item in slot", prevItem);
			Key(sec, "activatePrimary", "Use / equip", activatePrimary);
			Key(sec, "activateSecondary", "Equip left hand", activateSecondary);
			Key(sec, "equipRightHand", "Equip right hand", equipRightHand);
			Key(sec, "closeWheel", "Close wheel", closeWheel);
			Key(sec, "removeItem", "Close wheel (second key)", removeItem);
			Key(sec, "toggleFavoriteInMenu", "Favorite key in menus", toggleFavoriteInMenu);
			Key(sec, "toggleFavorites", "Open the game's favorites menu", toggleFavorites);
			Key(sec, "addWheel", "Edit mode: add wheel", addWheel);
			Key(sec, "addEmptyEntry", "Edit mode: add slot", addEmptyEntry);
			Key(sec, "moveEntryForward", "Edit mode: move slot forward", moveEntryForward);
			Key(sec, "moveEntryBack", "Edit mode: move slot back", moveEntryBack);
			Key(sec, "moveWheelForward", "Edit mode: move wheel forward", moveWheelForward);
			Key(sec, "moveWheelBack", "Edit mode: move wheel back", moveWheelBack);
			Key(sec, "toggleWheelIfInInventory", "toggleWheelIfInInventory (unused)", toggleWheelIfInInventory);
			Key(sec, "toggleWheelIfNotInInventory", "toggleWheelIfNotInInventory (unused)", toggleWheelIfNotInInventory);
			Key(sec, "toggleFavoritesBridge", "Toggle favorites bridge", toggleFavoritesBridge);
		}
		{
			using namespace Config::InputBindings::MKB;
			const char* sec = "InputBindings.MKB";
			Key(sec, "toggleWheel", "Open / close wheel", toggleWheel);
			Key(sec, "nextWheel", "Next wheel", nextWheel);
			Key(sec, "prevWheel", "Previous wheel", prevWheel);
			Key(sec, "nextItem", "Next item in slot", nextItem);
			Key(sec, "prevItem", "Previous item in slot", prevItem);
			Key(sec, "activatePrimary", "Use / equip right hand", activatePrimary);
			Key(sec, "activateSecondary", "Equip left hand", activateSecondary);
			Key(sec, "toggleFavorites", "Open the game's favorites menu", toggleFavorites);
			Key(sec, "addWheel", "Close wheel / edit mode: add wheel", addWheel);
			Key(sec, "addEmptyEntry", "Edit mode: add slot", addEmptyEntry);
			Key(sec, "moveEntryForward", "Edit mode: move slot forward", moveEntryForward);
			Key(sec, "moveEntryBack", "Edit mode: move slot back", moveEntryBack);
			Key(sec, "moveWheelForward", "Edit mode: move wheel forward", moveWheelForward);
			Key(sec, "moveWheelBack", "Edit mode: move wheel back", moveWheelBack);
			Key(sec, "toggleFavoritesBridge", "Toggle favorites bridge", toggleFavoritesBridge);
		}
	}

	void LoadFile(File a_file, const char* a_path)
	{
		EnsureRegistered();

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile(a_path) < 0) {
			logger::warn("Config: could not read {}, keeping current values", a_path);
		}

		for (auto& s : g_settings) {
			if (s.file != a_file) {
				continue;
			}
			const char* value = ini.GetValue(s.section, s.key, nullptr);
			if (!value) {
				continue;  // key not in the file: keep the current (default) value
			}
			switch (s.type) {
			case Type::kFloat:
				if (!ParseFloat(value, s.f)) {
					logger::error("Config: [{}] {} is not a number: {}", s.section, s.key, value);
				}
				break;
			case Type::kBool:
				s.b = ini.GetBoolValue(s.section, s.key, s.b);
				break;
			case Type::kUInt:
			case Type::kColor:
			case Type::kKey:
				if (!ParseUInt(value, s.u)) {
					logger::error("Config: [{}] {} is not a whole number: {}", s.section, s.key, value);
				}
				break;
			case Type::kString:
			case Type::kList:
				s.s = value;
				break;
			}
		}
	}
}

std::vector<Config::Setting>& Config::Settings()
{
	EnsureRegistered();
	return g_settings;
}

float Config::GetViewportScale()
{
	return g_scale;
}

void Config::ApplyToLive()
{
	EnsureRegistered();
	for (auto& s : g_settings) {
		switch (s.type) {
		case Type::kFloat:
			if (s.live == &Config::Control::Wheel::OpacityMultiplier) {
				s.f = std::clamp(s.f, 0.f, 1.f);
			}
			*static_cast<float*>(s.live) = s.scaled ? s.f * g_scale : s.f;
			break;
		case Type::kBool:
			*static_cast<bool*>(s.live) = s.b;
			break;
		case Type::kUInt:
		case Type::kColor:
		case Type::kKey:
			*static_cast<uint32_t*>(s.live) = s.u;
			break;
		case Type::kString:
			*static_cast<std::string*>(s.live) = s.s;
			break;
		case Type::kList:
			*static_cast<std::vector<std::string>*>(s.live) = ParseCommaSeparatedString(s.s);
			break;
		}
	}
}

void Config::ReadStyleConfig()
{
	LoadFile(File::kStyles, STYLESETTINGS_PATH);
	ApplyToLive();
}

void Config::ReadControlConfig()
{
	LoadFile(File::kControls, CONTROLSETTINGS_PATH);
	ApplyToLive();

	logger::info("Config: {} additional blocked menus, opacity {:.2f}",
		Config::Control::Wheel::AdditionalBlockedMenus.size(), Config::Control::Wheel::OpacityMultiplier);
	doneProcessing = true;
}

void Config::OffsetSizingToViewport()
{
	if (!ImGui::GetCurrentContext()) {
		// The render hook did not install: there is no ImGui to ask and nothing will be drawn.
		g_scale = 1.f;
		ApplyToLive();
		return;
	}
	float height = ImGui::GetMainViewport() ? ImGui::GetMainViewport()->Size.y : 0.f;
	if (height <= 0.f) {
		height = ImGui::GetIO().DisplaySize.y;
	}
	g_scale = height > 0.f ? height / REFERENCE_HEIGHT : 1.f;  // base scale on height
	logger::info("Config: viewport height {}, scale {}", height, g_scale);
	ApplyToLive();
}

void Config::ResetToDefaults()
{
	EnsureRegistered();
	for (auto& s : g_settings) {
		s.f = s.fDefault;
		s.u = s.uDefault;
		s.b = s.bDefault;
		s.s = s.sDefault;
	}
}

bool Config::SaveToIni()
{
	EnsureRegistered();
	bool ok = true;
	for (const File file : { File::kStyles, File::kControls }) {
		const char* path = file == File::kStyles ? STYLESETTINGS_PATH : CONTROLSETTINGS_PATH;
		CSimpleIniA ini;
		ini.SetUnicode();
		ini.LoadFile(path);  // keep comments and keys this table does not know

		for (const auto& s : g_settings) {
			if (s.file != file) {
				continue;
			}
			switch (s.type) {
			case Type::kFloat:
				ini.SetValue(s.section, s.key, fmt::format("{:.6f}", s.f).c_str());
				break;
			case Type::kBool:
				ini.SetValue(s.section, s.key, s.b ? "true" : "false");
				break;
			case Type::kUInt:
			case Type::kColor:
			case Type::kKey:
				ini.SetValue(s.section, s.key, std::to_string(s.u).c_str());
				break;
			case Type::kString:
			case Type::kList:
				ini.SetValue(s.section, s.key, s.s.c_str());
				break;
			}
		}
		if (ini.SaveFile(path) < 0) {
			logger::error("Config: could not write {}", path);
			ok = false;
		} else {
			logger::info("Config: saved {}", path);
		}
	}
	return ok;
}
