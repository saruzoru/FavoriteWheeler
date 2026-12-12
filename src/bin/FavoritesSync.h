// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "nlohmann/json.hpp"

namespace FavoritesSync
{
	/// <summary>
	/// Initialize the favorites sync system
	/// </summary>
	void Init();

	/// <summary>
	/// Sync an item to favorites when added to Wheeler
	/// </summary>
	/// <param name="a_form">The form to favorite</param>
	/// <param name="a_uniqueID">UniqueID for weapons/armor, 0 for other items</param>
	/// <returns>True if successfully favorited</returns>
	bool AddToFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	/// <summary>
	/// Remove an item from favorites when removed from Wheeler
	/// </summary>
	/// <param name="a_form">The form to unfavorite</param>
	/// <param name="a_uniqueID">UniqueID for weapons/armor, 0 for other items</param>
	/// <returns>True if successfully unfavorited</returns>
	bool RemoveFromFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	/// <summary>
	/// Check if an item is currently favorited
	/// </summary>
	bool IsItemFavorited(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	/// <summary>
	/// Sync all Wheeler items to favorites
	/// Called on game load to ensure consistency
	/// </summary>
	void SyncAllWheelerItemsToFavorites();

	/// <summary>
	/// Remove all favorites that aren't in Wheeler
	/// Optional cleanup function
	/// </summary>
	void RemoveFavoritesNotInWheeler();

	void RefreshMenuAfterWheelerClose();

	// NEW FUNCTION: Sync favorites list with Wheeler after load
	void SyncFavoritesWithWheeler();


	/// True when the game's favorites are not the set the wheels were last built from
	/// (another mod or a script favorited or unfavorited something during play).
	bool FavoritesChanged();

	// co-save: remembered slot order
	void SerializeIntoJsonObj(nlohmann::json& a_json);
	void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);
	void Revert();
}
