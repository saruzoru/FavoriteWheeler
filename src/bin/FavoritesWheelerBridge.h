// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once

#include "Wheeler/WheelItems/WheelItem.h"
#include <memory>
#include "nlohmann/json.hpp"

namespace FavoritesWheelerBridge
{
	void Init();

	bool IsItemInWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	bool AddHoveredItemToWheeler();

	bool RemoveItemFromWheeler(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	void OnFavoriteKeyPressed();

	bool IsFavoritesKeyInMenu(uint32_t a_keyCode);

	bool IsFavoritesKeyInGame(uint32_t a_keyCode);

	bool IsWheelNavigationKey(uint32_t a_keyCode);

	void OnFavoriteKeyPressed();

	void OnQKeyPressedInGame();

	void OnWheelNavigationKey(uint32_t a_keyCode, bool a_isDown);

	void OnEscapeKeyPressed();

	void ToggleBridgeEnabled();

	bool IsBridgeEnabled();
}
