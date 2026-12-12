// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "WheelItemMutable.h"
class TimeColorInterpolator;
class WheelItemArmor : public WheelItemMutable 
{
public:
	WheelItemArmor() = delete;
	void DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs) override;
	void DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs) override;
	bool IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv) override;
	bool IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv) override;
	WheelItemArmor(RE::TESBoundObject* a_armor, uint16_t a_uniqueID);

	~WheelItemArmor()
	{
		// wheelitemmutable's destructor will remove it from the manager
	};
	void ActivateItemSecondary() override;
	void ActivateItemPrimary() override;
	
	virtual void SerializeIntoJsonObj(nlohmann::json& a_json) override;


	static inline const char* ITEM_TYPE_STR = "WheelItemArmor";

private:
	void toggleEquip();
	void equipArmor();
	void unequipArmor();
};
