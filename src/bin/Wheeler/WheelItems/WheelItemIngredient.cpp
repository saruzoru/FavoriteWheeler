// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "WheelItemIngredient.h"
#include "bin/Rendering/Drawer.h"
#include "bin/Rendering/TextureManager.h"

WheelItemIngredient::WheelItemIngredient(RE::IngredientItem* a_ingredientItem)  
{  
	this->_ingredientItem = a_ingredientItem;  
	Texture::icon_image_type iconType = Texture::icon_image_type::icon_default;  
	  
	// Check if ingredient is a food item  
	if (_ingredientItem->data.flags.any(RE::IngredientItem::IngredientFlag::kFoodItem)  
		|| _ingredientItem->HasKeywordString("VendorItemFood")) {  
		iconType = Texture::icon_image_type::food;  
	} else {  
		// Default ingredient icon  
		iconType = Texture::icon_image_type::icon_default;  
	}  
	  
	this->_texture = Texture::GetIconImage(iconType, this->_ingredientItem);  
	// Ingredients don't have descriptions like alchemy items  
	this->_description = "";  
}

void WheelItemIngredient::DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawSlotText(a_center, this->_ingredientItem->GetName(), a_drawArgs);
	this->drawSlotTexture(a_center, a_drawArgs);
}

void WheelItemIngredient::DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawHighlightText(a_center, this->_ingredientItem->GetName(), a_drawArgs);
	this->drawHighlightTexture(a_center, a_drawArgs);
}

bool WheelItemIngredient::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return false;
}

bool WheelItemIngredient::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return a_inv.contains(this->_ingredientItem) && a_inv[this->_ingredientItem].first > 0;
}

void WheelItemIngredient::ActivateItemSecondary()
{
	this->useItem();
}

void WheelItemIngredient::ActivateItemPrimary()
{
	this->useItem();
}

void WheelItemIngredient::SerializeIntoJsonObj(nlohmann::json& a_json)
{
	a_json["type"] = WheelItemIngredient::ITEM_TYPE_STR;
	a_json["formID"] = this->_ingredientItem->GetFormID();
}

void WheelItemIngredient::useItem()
{
	RE::PlayerCharacter* pc = RE::PlayerCharacter::GetSingleton();
	RE::ActorEquipManager* aeMan = RE::ActorEquipManager::GetSingleton();
	if (!pc || !aeMan) {
		return;
	}
	aeMan->EquipObject(pc, this->_ingredientItem);
}
