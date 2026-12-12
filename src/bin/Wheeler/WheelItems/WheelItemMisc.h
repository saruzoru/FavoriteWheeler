// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "WheelItem.h"

/// Items with no hand or body slot: misc objects, and with Favorite Misc Items also books, keys, soul gems and
/// alchemy apparatus.
class WheelItemMisc : public WheelItem
{
public:
	WheelItemMisc() = delete;
	WheelItemMisc(RE::TESBoundObject* a_item);

	virtual void DrawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs) override;
	virtual void DrawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs) override;
	virtual bool IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv) override;
	virtual bool IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv) override;
	virtual void ActivateItemSecondary() override;
	virtual void ActivateItemPrimary() override;

	virtual void SerializeIntoJsonObj(nlohmann::json& a_json) override;

	static inline const char* ITEM_TYPE_STR = "WheelItemMisc";

	/// Form types this class shows.
	static bool Handles(RE::FormType a_type);

private:
	RE::TESBoundObject* _miscItem;

	void useItem();
};
