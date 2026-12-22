// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "WheelItemPerk.h"
#include "bin/Rendering/Drawer.h"
#include "bin/Rendering/TextureManager.h"
#include "bin/Utilities/Utils.h"

WheelItemPerk::WheelItemPerk(RE::BGSPerk* a_perk)
{
	this->_perk = a_perk;

	const char* texturePath = a_perk->textureName.c_str();
	this->_texture = Texture::GetIconImage(Texture::icon_image_type::icon_default, a_perk);

	RE::BSString descriptionBuf = "";
	this->_perk->GetDescription(descriptionBuf, nullptr);
	this->_description = descriptionBuf.c_str();
}

void WheelItemPerk::DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawSlotText(a_center, this->_perk->GetName(), a_drawArgs);
	this->drawSlotTexture(a_center, a_drawArgs);
}

void WheelItemPerk::DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawHighlightText(a_center, this->_perk->GetName(), a_drawArgs);
	this->drawHighlightTexture(a_center, a_drawArgs);

	if (!this->_description.empty()) {
		this->drawHighlightDescription(a_center, this->_description.data(), a_drawArgs);
	}
}

bool WheelItemPerk::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	auto pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return false;
	}

	return pc->HasPerk(this->_perk);
}

bool WheelItemPerk::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	auto pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return false;
	}

	return pc->HasPerk(this->_perk);
}

void WheelItemPerk::ActivateItemSecondary()
{
	auto pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return;
	}

}

void WheelItemPerk::ActivateItemPrimary()
{
	ActivateItemSecondary();
}

void WheelItemPerk::ActivateItemSpecial()
{
}

void WheelItemPerk::SerializeIntoJsonObj(nlohmann::json& a_json)
{
	a_json["type"] = WheelItemPerk::ITEM_TYPE_STR;
	a_json["formID"] = this->_perk->GetFormID();
}
