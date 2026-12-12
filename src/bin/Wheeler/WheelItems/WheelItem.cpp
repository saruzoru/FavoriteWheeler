// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "WheelItem.h"
#include "bin/Rendering/Drawer.h"
#include "bin/Config.h"
#include "bin/Utilities/Utils.h"
void WheelItem::DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	//Drawer::draw_element(_texture, ImVec2(0, 0), ImVec2(100, 100), 0);
}

void WheelItem::DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
}


bool WheelItem::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return false;
}

bool WheelItem::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return false;
}

void WheelItem::ActivateItemSecondary()
{
}

void WheelItem::ActivateItemPrimary()
{
}

void WheelItem::ActivateItemSpecial()
{
}

void WheelItem::SerializeIntoJsonObj(nlohmann::json& a_json)
{
	a_json["type"] = ITEM_TYPE_STR;
	a_json["WARNING"] = "This is a placeholder item. It should not be used.";
}

void WheelItem::drawItemHighlightStatIconAndValue(ImVec2 a_center, Texture::Image& a_stat_icon, float a_stat_value, DrawArgs a_drawArgs)
{
	Drawer::draw_text(
		a_center.x + Config::Styling::Item::Highlight::StatText::OffsetX,
		a_center.y + Config::Styling::Item::Highlight::StatText::OffsetY,
		fmt::format(": {}", int(std::ceil(a_stat_value))).data(),
		Config::Styling::Wheel::TextColor,
		Config::Styling::Item::Highlight::StatText::Size,
		a_drawArgs,
		false);
	
	Drawer::draw_texture(
		a_stat_icon.texture,
		a_center,
		Config::Styling::Item::Highlight::StatIcon::OffsetX,
		Config::Styling::Item::Highlight::StatIcon::OffsetY,
		ImVec2(a_stat_icon.width * Config::Styling::Item::Highlight::StatIcon::Scale, a_stat_icon.height * Config::Styling::Item::Highlight::StatIcon::Scale),
		C_SKYRIMWHITE,
		a_drawArgs);
}

void WheelItem::drawHighlightDescription(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs)
{
	std::string buf = std::string(a_text);
	Drawer::draw_text_block(a_center.x + Config::Styling::Item::Highlight::Desc::OffsetX, a_center.y + Config::Styling::Item::Highlight::Desc::OffsetY,
		buf, Config::Styling::Wheel::TextColor, Config::Styling::Item::Highlight::Desc::Size, Config::Styling::Item::Highlight::Desc::LineSpacing, Config::Styling::Item::Highlight::Desc::LineLength, a_drawArgs);
}

void WheelItem::drawHighlightTexture(ImVec2 a_center, DrawArgs a_drawArgs)
{
	Drawer::draw_texture(_texture.texture,
		ImVec2(a_center.x, a_center.y),
		Config::Styling::Item::Highlight::Texture::OffsetX,
		Config::Styling::Item::Highlight::Texture::OffsetY,
		ImVec2(_texture.width * Config::Styling::Item::Highlight::Texture::Scale, _texture.height * Config::Styling::Item::Highlight::Texture::Scale),
		C_SKYRIMWHITE, a_drawArgs);
}

void WheelItem::drawHighlightText(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs)
{
	using namespace Config::Styling::Item::Highlight;
	Drawer::draw_text(a_center.x + Text::OffsetX, a_center.y + Text::OffsetY,
		a_text, Config::Styling::Wheel::TextColor, Text::Size, a_drawArgs);
}

void WheelItem::drawSlotTexture(ImVec2 a_center, DrawArgs a_drawArgs)
{
	using namespace Config::Styling::Item::Slot;	
	Drawer::draw_texture(_texture.texture,
		ImVec2(a_center.x, a_center.y),
		Config::Styling::Item::Slot::Texture::OffsetX,
		Config::Styling::Item::Slot::Texture::OffsetY,
		ImVec2(_texture.width * Config::Styling::Item::Slot::Texture::Scale, _texture.height * Config::Styling::Item::Slot::Texture::Scale),
		C_SKYRIMWHITE, a_drawArgs);
}

void WheelItem::drawSlotText(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs)
{
	using namespace Config::Styling::Item::Slot;
	_slotTextExtraHeight = 0.f;
	if (Text::MaxLines > 1 && reinterpret_cast<std::uintptr_t>(a_text) > 0x10000 && *a_text) {
		// Several lines: the first one sits where the single line does, the others go below it.
		std::vector<std::string> lines;
		Utils::Text::Wrap(a_text, Text::MaxLength > 0 ? Text::MaxLength : 16, (std::min)(Text::MaxLines, uint32_t(3)), lines);
		const float lineHeight = ImGui::CalcTextSize("t").y * Text::Size / ImGui::GetFontSize();
		if (lines.size() > 1) {
			_slotTextExtraHeight = lineHeight * static_cast<float>(lines.size() - 1);
		}
		float y = a_center.y + Text::OffsetY;
		for (const auto& line : lines) {
			Drawer::draw_text(a_center.x + Text::OffsetX, y, line.c_str(), Config::Styling::Wheel::TextColor, Text::Size, a_drawArgs);
			y += lineHeight;
		}
		return;
	}
	std::string shortened;
	if (Text::MaxLength > 0 && Utils::Text::Shorten(a_text, Text::MaxLength, shortened)) {
		a_text = shortened.c_str();
	}
	Drawer::draw_text(a_center.x + Text::OffsetX, a_center.y + Text::OffsetY,
		a_text, Config::Styling::Wheel::TextColor, Text::Size, a_drawArgs);
}

