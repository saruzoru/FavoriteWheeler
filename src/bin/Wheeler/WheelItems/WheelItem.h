// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "bin/Rendering/TextureManager.h"
#include "bin/Config.h"
#include "nlohmann/json.hpp"
class ImVec2;
class WheelItem
{
public:
	WheelItem(){};

	virtual void DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs);

	virtual void DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs);
	virtual bool IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv);

	virtual bool IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv);

	virtual void ActivateItemPrimary();
	virtual void ActivateItemSecondary();
	virtual void ActivateItemSpecial();

	virtual void SerializeIntoJsonObj(nlohmann::json& a_json);
	static std::shared_ptr<WheelItem> SerializeFromJsonObj(nlohmann::json& a_json);

	static inline const char* ITEM_TYPE_STR = "WheelItem";

	float GetSlotTextExtraHeight() const { return _slotTextExtraHeight; }

protected:
	float _slotTextExtraHeight = 0.f;
	Texture::Image _texture = Texture::Image();
	Texture::Image _stat_texture = Texture::Image();
	std::string _description = "";

	void drawItemHighlightStatIconAndValue(ImVec2 a_center, Texture::Image& a_stat_icon, float a_stat_value, DrawArgs a_drawArgs);

	void drawHighlightDescription(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs);
	void drawHighlightTexture(ImVec2 a_center, DrawArgs a_drawArgs);
	void drawHighlightText(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs);
	void drawSlotTexture(ImVec2 a_center, DrawArgs a_drawArgs);
	void drawSlotText(ImVec2 a_center, const char* a_text, DrawArgs a_drawArgs);
};
