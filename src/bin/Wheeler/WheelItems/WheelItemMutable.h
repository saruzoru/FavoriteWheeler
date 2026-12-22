// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "WheelItem.h"
#include "WheelItemMutableManager.h"

class WheelItemMutable : public WheelItem
{
public:
	uint16_t GetUniqueID();
	void SetUniqueID(uint16_t a_id);
	RE::FormID GetFormID();

	template <typename T, typename... Args>
	static std::shared_ptr<T>CreateWheelItemMutable(RE::TESBoundObject* a_obj, uint16_t a_uniqueID)
	{
		std::shared_ptr<T> ret = std::make_shared<T>(a_obj, a_uniqueID);
		WheelItemMutableManager::GetSingleton()->Track(ret.get());
		return ret;
	}

protected:

	WheelItemMutable(){};
	~WheelItemMutable();

	std::pair<int, RE::ExtraDataList*> GetItemExtraDataAndCount(RE::TESObjectREFR::InventoryItemMap& a_inv);

	void GetItemEnchantment(RE::TESObjectREFR::InventoryItemMap& a_invMap, std::vector<RE::EnchantmentItem*>& r_enchantments);
	void GetItemEnchantment(RE::InventoryEntryData* a_iData, std::vector<RE::EnchantmentItem*>& r_enchantments);

	RE::TESBoundObject* _obj;

private:

	uint16_t _uniqueID = 0;
	std::mutex _uniqueIDLock;
};
