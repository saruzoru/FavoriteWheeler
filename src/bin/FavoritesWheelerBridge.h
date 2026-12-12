// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once

#include "Wheeler/WheelItems/WheelItem.h"
#include <memory>
#include "nlohmann/json.hpp"

namespace FavoritesWheelerBridge
{
	/// <summary>
	/// Initialize the bridge system and hook into the favorite key
	/// </summary>
	void Init();

	/// <summary>
	/// Check if an item is currently in any wheel
	/// </summary>
	/// <param name="a_form">The form to check</param>
	/// <param name="a_uniqueID">UniqueID for weapons/armor, 0 for other items</param>
	/// <returns>True if item exists in any wheel</returns>
	bool IsItemInWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	/// <summary>
	/// Add an item from the currently hovered inventory/magic menu item to Wheeler
	/// </summary>
	/// <returns>True if item was added successfully</returns>
	bool AddHoveredItemToWheeler();

	/// <summary>
	/// Remove an item from Wheeler wheels
	/// </summary>
	/// <param name="a_form">The form to remove</param>
	/// <param name="a_uniqueID">UniqueID for weapons/armor, 0 for other items</param>
	/// <returns>True if item was removed</returns>
	bool RemoveItemFromWheeler(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	/// <summary>
	/// Handle the favorite key press - context aware behavior
	/// In menus: add/remove item from Wheeler
	/// In game: open Wheeler instead of vanilla favorites
	/// </summary>
	void OnFavoriteKeyPressed();

	/// <summary>
	/// Check if a key code is the F key (favorites in menus)
	/// </summary>
	bool IsFavoritesKeyInMenu(uint32_t a_keyCode);

	/// <summary>
	/// Check if a key code is the Q key (favorites in game)
	/// </summary>
	bool IsFavoritesKeyInGame(uint32_t a_keyCode);

	/// <summary>
	/// Check if a key code is a wheel navigation key (A/D/arrows)
	/// </summary>
	bool IsWheelNavigationKey(uint32_t a_keyCode);

	/// <summary>
	/// Handle the favorite key press - context aware behavior
	/// In menus: add/remove item from Wheeler
	/// In game: open Wheeler instead of vanilla favorites
	/// </summary>
	void OnFavoriteKeyPressed();

	/// <summary>
	/// Handle Q key press in-game (toggle Wheeler open/close)
	/// </summary>
	void OnQKeyPressedInGame();

	/// <summary>
	/// Handle wheel navigation keys (A/D/arrows) when Wheeler is open
	/// </summary>
	void OnWheelNavigationKey(uint32_t a_keyCode, bool a_isDown);

	/// <summary>
	/// Handle escape key press (close Wheeler without blocking escape menu)
	/// </summary>
	void OnEscapeKeyPressed();

	/// <summary>
	/// Toggle whether the bridge is active
	/// </summary>
	void ToggleBridgeEnabled();

	/// <summary>
	/// Check if the bridge is currently enabled
	/// </summary>
	bool IsBridgeEnabled();
}
