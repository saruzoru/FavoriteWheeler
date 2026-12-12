// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "WheelItemMutable.h"
#include "WheelItemMutableManager.h"

WheelItemMutable::~WheelItemMutable()
{
	WheelItemMutableManager::GetSingleton()->UnTrack(this);
}
uint16_t WheelItemMutable::GetUniqueID()
{
	std::lock_guard<std::mutex> lock(_uniqueIDLock);
	return this->_uniqueID;
}

void WheelItemMutable::SetUniqueID(uint16_t a_id)
{
	std::lock_guard<std::mutex> lock(this->_uniqueIDLock);
	this->_uniqueID = a_id;
}

RE::FormID WheelItemMutable::GetFormID()
{
	return this->_obj->GetFormID();
}


std::pair<int, RE::ExtraDataList*> WheelItemMutable::GetItemExtraDataAndCount(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	try {
		std::pair<int, RE::ExtraDataList*> ret = { 0, nullptr };

		std::unique_ptr<RE::InventoryEntryData>* pp = nullptr;
		for (auto& [boundObj, data] : a_inv) {
			if (boundObj->formID == this->_obj->GetFormID()) {
				pp = &data.second;
			}
		}

		if (!pp || !*pp || !(*pp)->extraLists) {
			return ret;
		}

		int cleanItemCount = 0;
		uint16_t uniqueID = this->GetUniqueID();
		bool targetClean = false;

		// Special handling for base items (uniqueID == 0)
		if (uniqueID == 0) {
			// For base items, find any extraList WITHOUT a uniqueID, or use the first clean one
			int totalCount = 0;
			for (auto* extraList : *(*pp)->extraLists) {
				if (!extraList) {
					continue;
				}

				totalCount++;

				bool thisClean = !extraList->HasType(RE::ExtraDataType::kEnchantment) ||
				                 extraList->HasType(RE::ExtraDataType::kHealth);

				if (thisClean) {
					cleanItemCount++;
				}

				// For base items, find an extraList that doesn't have a uniqueID
				if (!extraList->HasType(RE::ExtraDataType::kUniqueID)) {
					if (!ret.second) {
						ret.second = extraList;
					}
					if (thisClean) {
						targetClean = true;
					}
				}
			}

			if (targetClean || ret.second) {
				ret.first = cleanItemCount > 0 ? cleanItemCount : totalCount;
				return ret;
			}
		} else {
			// Original logic for items with uniqueID
			for (auto* extraList : *(*pp)->extraLists) {
				if (!extraList) {
					continue;
				}

				bool thisClean = !extraList->HasType(RE::ExtraDataType::kEnchantment) ||
				                 extraList->HasType(RE::ExtraDataType::kHealth);

				if (thisClean) {
					cleanItemCount++;
				}

				if (extraList->HasType(RE::ExtraDataType::kUniqueID)) {
					if (uniqueID == extraList->GetByType<RE::ExtraUniqueID>()->uniqueID) {
						ret.second = extraList;
						if (thisClean) {
							targetClean = true;
						} else {
							ret.first = 1;
							return ret;
						}
					}
				}
			}

			if (targetClean) {
				ret.first = cleanItemCount;
			}
		}

		return ret;
	} catch (const std::exception& e) {
		logger::error("Exception caught in WheelItemMutable::GetItemExtraDataAndCount: {}", e.what());
		return { 0, nullptr };
	}
}


void WheelItemMutable::GetItemEnchantment(RE::TESObjectREFR::InventoryItemMap& a_invMap, std::vector<RE::EnchantmentItem*>& r_enchantments)
{
	switch (this->_obj->GetFormType()) {
	case RE::FormType::Weapon:
		{
			auto weapon = static_cast<RE::TESObjectWEAP*>(this->_obj);
			if (weapon->formEnchanting) {
				r_enchantments.push_back(weapon->formEnchanting);
			}
			break;
		}
	case RE::FormType::Armor:
		{
			auto armor = static_cast<RE::TESObjectARMO*>(this->_obj);
			if (armor->formEnchanting) {
				r_enchantments.push_back(armor->formEnchanting);
			}
			break;
		}
	}
	std::unique_ptr<RE::InventoryEntryData>* pp = nullptr;
	for (auto& [boundObj, data] : a_invMap) {
		if (boundObj->formID == this->_obj->GetFormID()) {
			pp = &data.second;
			break;
		}
	}
	if (pp) {
		for (auto* extraList : *pp->get()->extraLists) {
			if (extraList->HasType(RE::ExtraDataType::kUniqueID)) {
				if (this->GetUniqueID() == extraList->GetByType<RE::ExtraUniqueID>()->uniqueID) {
					if (extraList->HasType(RE::ExtraDataType::kEnchantment)) {
						r_enchantments.push_back(extraList->GetByType<RE::ExtraEnchantment>()->enchantment);
					}
					break;
				}
			}
		}
	}
}

void WheelItemMutable::GetItemEnchantment(RE::InventoryEntryData* a_iData, std::vector<RE::EnchantmentItem*>& r_enchantments)
{
	switch (this->_obj->GetFormType()) {
	case RE::FormType::Weapon:
		{
			auto weapon = static_cast<RE::TESObjectWEAP*>(this->_obj);
			if (weapon->formEnchanting) {
				r_enchantments.push_back(weapon->formEnchanting);
			}
			break;
		}
	case RE::FormType::Armor:
		{
			auto armor = static_cast<RE::TESObjectARMO*>(this->_obj);
			if (armor->formEnchanting) {
				r_enchantments.push_back(armor->formEnchanting);
			}
			break;
		}
	}

	if (a_iData) {
		for (RE::ExtraDataList* extraList : *a_iData->extraLists) {
			if (extraList->HasType(RE::ExtraDataType::kUniqueID)) {
				if (this->GetUniqueID() == extraList->GetByType<RE::ExtraUniqueID>()->uniqueID) {
					if (extraList->HasType(RE::ExtraDataType::kEnchantment)) {
						r_enchantments.push_back(extraList->GetByType<RE::ExtraEnchantment>()->enchantment);
					}
					break;
				}
			}
		}
	}
}

static bool filterMutableItems(RE::TESBoundObject& a_obj)
{
	switch (a_obj.GetFormType()) {
	case RE::FormType::Weapon:
	case RE::FormType::Armor:
		return true;
	}
	return false;
}
