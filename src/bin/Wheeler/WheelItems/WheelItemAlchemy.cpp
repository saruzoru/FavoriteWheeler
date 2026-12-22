// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "bin/Rendering/Drawer.h"
#include "bin/Utilities/Utils.h"
#include "bin/Wheeler/Wheeler.h"
#include "bin/Texts.h"
#include "WheelItemAlchemy.h"

WheelItemAlchemy::WheelItemAlchemy(RE::AlchemyItem* a_alchemyItem)
{
	this->_alchemyItem = a_alchemyItem;
	Texture::icon_image_type iconType = Texture::icon_image_type::food;
	if (_alchemyItem->data.flags.any(RE::AlchemyItem::AlchemyFlag::kFoodItem)
		|| _alchemyItem->HasKeywordString("VendorItemFood")) {
		iconType = Texture::icon_image_type::food;
		this->_alchemyItemType = WheelItemAlchemyType::kFood;
	} else if (_alchemyItem->data.flags.any(RE::AlchemyItem::AlchemyFlag::kPoison)
			   || _alchemyItem->HasKeywordString("VendorItemPoison")) {
		iconType = Texture::icon_image_type::poison_default;
		this->_alchemyItemType = WheelItemAlchemyType::kPoison;
	} else if (_alchemyItem->data.flags.any(RE::AlchemyItem::AlchemyFlag::kMedicine)
			   || _alchemyItem->HasKeywordString("VendorItemPotion")) {
		// https://github.com/mlthelama/LamasTinyHUD/blob/main/src/handle/page_handle.cpp
		iconType = Texture::icon_image_type::potion_default;
		this->_alchemyItemType = WheelItemAlchemyType::kPotion;
		const RE::EffectSetting* effect = _alchemyItem->GetCostliestEffectItem()->baseEffect;
		RE::ActorValue actorValue = effect->GetMagickSkill();
		if (actorValue == RE::ActorValue::kNone) {
			actorValue = effect->data.primaryAV;
		}
		switch (actorValue) {
		case RE::ActorValue::kHealth:
		case RE::ActorValue::kHealRateMult:
		case RE::ActorValue::kHealRate:
			iconType = Texture::icon_image_type::potion_health;
			break;
		case RE::ActorValue::kStamina:
		case RE::ActorValue::kStaminaRateMult:
		case RE::ActorValue::kStaminaRate:
			iconType = Texture::icon_image_type::potion_stamina;
			break;
		case RE::ActorValue::kMagicka:
		case RE::ActorValue::kMagickaRateMult:
		case RE::ActorValue::kMagickaRate:
			iconType = Texture::icon_image_type::potion_magicka;
			break;
		case RE::ActorValue::kResistFire:
			iconType = Texture::icon_image_type::potion_fire_resist;
			break;
		case RE::ActorValue::kResistShock:
			iconType = Texture::icon_image_type::potion_shock_resist;
			break;
		case RE::ActorValue::kResistFrost:
			iconType = Texture::icon_image_type::potion_frost_resist;
			break;
		case RE::ActorValue::kResistMagic:
			iconType = Texture::icon_image_type::potion_magic_resist;
			break;
		default:
			iconType = Texture::icon_image_type::potion_default;
		}
	}
	this->_texture = Texture::GetIconImage(iconType, this->_alchemyItem);
	Utils::Magic::GetMagicItemDescription(_alchemyItem, this->_description);
}

void WheelItemAlchemy::DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	if (this->_alchemyItem) {
		const auto fullName = this->_alchemyItem->As<RE::TESFullName>();
		const char* itemName = nullptr;

		if (fullName) {
			itemName = fullName->GetFullName();
		}

		if (!itemName || reinterpret_cast<std::uintptr_t>(itemName) < 0x10000 || *itemName == '\0') {
			itemName = "Consumed out Item";
		}

		int itemCount = a_imap.contains(this->_alchemyItem) ? a_imap.find(this->_alchemyItem)->second.first : 0;

		std::string text = fmt::format("{} ({})", itemName, itemCount);
		this->drawSlotText(a_center, text.data(), a_drawArgs);
	} else {
		std::string text = "No Item";
		this->drawSlotText(a_center, text.data(), a_drawArgs);
	}
	this->drawSlotTexture(a_center, a_drawArgs);
}

void WheelItemAlchemy::DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	this->drawHighlightText(a_center, _alchemyItem->GetName(), a_drawArgs);
	this->drawHighlightTexture(a_center, a_drawArgs);
	if (!this->_description.empty()) {
		this->drawHighlightDescription(a_center, this->_description.data(), a_drawArgs);
	}
}

bool WheelItemAlchemy::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	return false;
}

bool WheelItemAlchemy::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	auto it = a_inv.find(this->_alchemyItem);
	if (it != a_inv.end()) {
		return it->second.first > 0;
	}
	return false;
}

void WheelItemAlchemy::ActivateItemPrimary()
{
	switch (this->_alchemyItemType) {
	case WheelItemAlchemyType::kPotion:
	case WheelItemAlchemyType::kFood:
		this->consume();
		break;
	case WheelItemAlchemyType::kPoison:
		this->applyPoison();
		break;
	}
}

void WheelItemAlchemy::ActivateItemSecondary()
{
	switch (this->_alchemyItemType) {
	case WheelItemAlchemyType::kPotion:
	case WheelItemAlchemyType::kFood:
		this->consume();
		break;
	case WheelItemAlchemyType::kPoison:
		this->applyPoison();
		break;
	}
}

void WheelItemAlchemy::ActivateItemSpecial()
{
	return;
}

void WheelItemAlchemy::SerializeIntoJsonObj(nlohmann::json& a_json)
{
	a_json["type"] = WheelItemAlchemy::ITEM_TYPE_STR;
	a_json["formID"] = this->_alchemyItem->GetFormID();
}

void WheelItemAlchemy::consume()
{
	if (this->_alchemyItemType != WheelItemAlchemyType::kFood && this->_alchemyItemType != WheelItemAlchemyType::kPotion) {
		throw std::exception("WheelItemAlchemy::consume : Item is not a food or potion");
	}
	RE::PlayerCharacter* pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return;
	}

	RE::ActorEquipManager::GetSingleton()->EquipObject(pc, this->_alchemyItem);
}

void WheelItemAlchemy::applyPoison()
{
	if (this->_alchemyItemType != WheelItemAlchemyType::kPoison) {
		throw std::exception("WheelItemAlchemy::applyPoison : Item is not a poison");
	}
	RE::PlayerCharacter* pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return;
	}
	RE::ActorEquipManager::GetSingleton()->EquipObject(pc, this->_alchemyItem);
	Wheeler::TryCloseWheeler();
}
