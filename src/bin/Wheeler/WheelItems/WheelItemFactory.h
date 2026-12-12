// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "nlohmann/json.hpp"

class WheelItem;
class WheelItemFactory
{
public:
	/// <summary>
	/// Creates a new wheel item that's either a:
	/// WheelItemSpell, WheelItemWeapon, WheelItemArmor, WheelItemAmmo, WheelItemPower, WheelItemShout,
	/// based on the item that's currently being hovered on in the inventory.
	/// Returns nullptr if no item is being currently hovered, or the item do not match any of the above types.
	/// </summary>
	/// <returns>Created item, or null if no item is applicable.</returns>
	static std::shared_ptr<WheelItem> MakeWheelItemFromMenuHovered();

	/// <summary>
	/// Creates a new wheel item that's either a:
	/// WheelItemSpell, WheelItemWeapon, WheelItemArmor, WheelItemAmmo, WheelItemPower, WheelItemShout,
	/// based on a .json object.
	/// Returns nullptr if no item is being currently hovered, or the item do not match any of the above types.
	/// </summary>
	/// <returns>Created item, or null if no item is applicable.</returns>
	static std::shared_ptr<WheelItem> MakeWheelItemFromJsonObject(nlohmann::json a_json, SKSE::SerializationInterface* a_intfc);
};
