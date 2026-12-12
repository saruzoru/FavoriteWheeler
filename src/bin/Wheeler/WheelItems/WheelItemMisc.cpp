// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "bin/Rendering/TextureManager.h"
#include "bin/Rendering/Drawer.h"
#include "WheelItemMisc.h"
#include "bin/Wheeler/Wheeler.h"

WheelItemMisc::WheelItemMisc(RE::TESBoundObject* a_item)
{
	this->_miscItem = a_item;
	this->_texture = Texture::GetIconImage(Texture::icon_image_type::icon_default, a_item);
}

bool WheelItemMisc::Handles(RE::FormType a_type)
{
	switch (a_type) {
	case RE::FormType::Misc:
	case RE::FormType::Book:
	case RE::FormType::KeyMaster:
	case RE::FormType::SoulGem:
	case RE::FormType::Apparatus:
		return true;
	default:
		return false;
	}
}

void WheelItemMisc::DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawSlotText(a_center, this->_miscItem->GetName(), a_drawArgs);
	this->drawSlotTexture(a_center, a_drawArgs);
}

void WheelItemMisc::DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawHighlightText(a_center, this->_miscItem->GetName(), a_drawArgs);
	this->drawHighlightTexture(a_center, a_drawArgs);
}

bool WheelItemMisc::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return false;
}

bool WheelItemMisc::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return a_inv.contains(this->_miscItem) && a_inv[this->_miscItem].first > 0;
}

void WheelItemMisc::ActivateItemSecondary()
{
	this->useItem();
}

void WheelItemMisc::ActivateItemPrimary()
{
	this->useItem();
}

void WheelItemMisc::SerializeIntoJsonObj(nlohmann::json& a_json)
{
	a_json["type"] = WheelItemMisc::ITEM_TYPE_STR;
	a_json["formID"] = this->_miscItem->GetFormID();
}

void WheelItemMisc::useItem()
{
	RE::PlayerCharacter* pc = RE::PlayerCharacter::GetSingleton();
	RE::ActorEquipManager* aeMan = RE::ActorEquipManager::GetSingleton();
	if (!pc || !aeMan || pc->GetItemCount(this->_miscItem) <= 0) {
		return;
	}

	// Books the way Favorite Misc Items handles them in the favorites menu: a spell tome is read and used up,
	// any other book opens.
	if (auto* book = this->_miscItem->As<RE::TESObjectBOOK>()) {
		if (book->TeachesSpell()) {
			if (book->Read(pc)) {
				pc->RemoveItem(book, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			}
			return;
		}
		if (auto* tasks = SKSE::GetTaskInterface()) {
			const RE::FormID bookID = book->GetFormID();
			tasks->AddTask([bookID]() {
				Wheeler::CloseWheeler();  // the book needs the screen and the input
				if (auto* form = RE::TESForm::LookupByID<RE::TESObjectBOOK>(bookID)) {
					RE::BookMenu::OpenMenuFromBaseForm(form);
				}
			});
		}
		return;
	}

	// Everything else goes through the equip call, which is what scripts listening for OnEquipped react to.
	aeMan->EquipObject(pc, this->_miscItem);
	// What such an item does comes from a script, often a menu or a message: get out of its way.
	Wheeler::TryCloseWheeler();
}
