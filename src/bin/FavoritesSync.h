// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "nlohmann/json.hpp"

namespace FavoritesSync
{
	void Init();

	bool AddToFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	bool RemoveFromFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	bool IsItemFavorited(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	void SyncAllWheelerItemsToFavorites();

	void RemoveFavoritesNotInWheeler();

	void RefreshMenuAfterWheelerClose();

	void SyncFavoritesWithWheeler();

	bool FavoritesChanged();

	void SerializeIntoJsonObj(nlohmann::json& a_json);
	void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);
	void Revert();
}
