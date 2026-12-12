// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "FavoritesSync.h"
#include "bin/Utilities/Utils.h"
#include "bin/Wheeler/WheelEntry.h"
#include "bin/Wheeler/WheelItems/WheelItemAlchemy.h"
#include "bin/Wheeler/WheelItems/WheelItemAmmo.h"
#include "bin/Wheeler/WheelItems/WheelItemArmor.h"
#include "bin/Wheeler/WheelItems/WheelItemLight.h"
#include "bin/Wheeler/WheelItems/WheelItemMisc.h"
#include "bin/Wheeler/WheelItems/WheelItemScroll.h"
#include "bin/Wheeler/WheelItems/WheelItemShout.h"
#include "bin/Wheeler/WheelItems/WheelItemSpell.h"
#include "bin/Wheeler/WheelItems/WheelItemWeapon.h"
#include "bin/Wheeler/WheelItems/WheelItemIngredient.h"
#include "bin/Wheeler/Wheeler.h"
#include "bin/Config.h"
#include "nlohmann/json.hpp"
#include <chrono>
#include <set>

namespace FavoritesSync
{
	void RefreshOpenMenu();

	namespace
	{
		using Key = std::pair<RE::FormID, uint16_t>;  // form, unique ID (0 for everything but weapons and armor)

		// Double Favorite As Important marks an item "Important" with this hotkey value, on the same ExtraHotkey
		// the game uses for favorites. An Important item is not a favorite.
		constexpr std::uint8_t kImportantHotkey = 0xFA;

		std::vector<Key> g_lastSynced;  // the favorites the wheels were last built from, sorted
		bool g_hasSynced = false;
		std::vector<Key> g_slotMemory;  // slot order; favorites that left the inventory keep their place
		constexpr size_t kSlotMemoryMax = 512;

		bool IsImportant(const RE::ExtraHotkey* a_hotkey);

		/// An Important mark the wheel must leave alone. With HideImportantItems off such an item is a favorite like any other.
		bool IsHiddenImportant(const RE::ExtraHotkey* a_hotkey)
		{
			return Config::Favorites::HideImportantItems && IsImportant(a_hotkey);
		}

		bool IsImportant(const RE::ExtraHotkey* a_hotkey)
		{
			return a_hotkey && static_cast<std::uint8_t>(a_hotkey->hotkey.underlying()) == kImportantHotkey;
		}

		RE::ExtraHotkey* GetHotkey(RE::ExtraDataList* a_list)
		{
			return a_list ? a_list->GetByType<RE::ExtraHotkey>() : nullptr;
		}

		/// Whether the wheel treats this stack as a favorite.
		bool CountsAsFavorite(RE::ExtraDataList* a_list)
		{
			const auto* hotkey = GetHotkey(a_list);
			if (!hotkey) {
				return false;
			}
			return !IsHiddenImportant(hotkey);
		}

		uint16_t GetUniqueID(RE::ExtraDataList* a_list)
		{
			const auto* xUniqueID = a_list ? a_list->GetByType<RE::ExtraUniqueID>() : nullptr;
			return xUniqueID ? xUniqueID->uniqueID : 0;
		}

		struct Favorite
		{
			RE::TESForm* form;
			uint16_t uniqueID;
		};

		/// The game's favorites: magic favorites first, then one stack per favorited inventory object.
		std::vector<Favorite> CollectFavorites()
		{
			std::vector<Favorite> out;
			if (auto* magicFavorites = RE::MagicFavorites::GetSingleton()) {
				for (auto* spell : magicFavorites->spells) {
					if (spell) {
						out.push_back({ spell, 0 });
					}
				}
			}

			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* invChanges = player ? player->GetInventoryChanges() : nullptr;
			if (invChanges && invChanges->entryList) {
				for (auto* entry : *invChanges->entryList) {
					if (!entry || !entry->object || !entry->extraLists) {
						continue;
					}
					for (auto* xList : *entry->extraLists) {
						if (!CountsAsFavorite(xList)) {
							continue;
						}
						out.push_back({ entry->object, GetUniqueID(xList) });
						break;  // one wheel item per object
					}
				}
			}
			return out;
		}

		std::vector<Key> SignatureOf(const std::vector<Favorite>& a_favorites)
		{
			std::vector<Key> keys;
			keys.reserve(a_favorites.size());
			for (const auto& favorite : a_favorites) {
				keys.emplace_back(favorite.form->GetFormID(), favorite.uniqueID);
			}
			std::sort(keys.begin(), keys.end());
			return keys;
		}

		/// Items in the order the wheels show them (the first wheel lists everything). Takes the wheel lock.
		std::vector<Key> CurrentWheelOrder()
		{
			std::vector<Key> order;
			std::set<Key> seen;
			std::shared_lock<std::shared_mutex> lock(Wheeler::_wheelDataLock);
			for (auto& wheel : Wheeler::GetWheels()) {
				if (!wheel) {
					continue;
				}
				for (int i = 0; i < wheel->GetNumEntries(); i++) {
					auto entry = wheel->GetEntry(i);
					if (!entry || entry->IsEmpty()) {
						continue;
					}
					nlohmann::json j_entry;
					entry->SerializeIntoJsonObj(j_entry);
					if (!j_entry.contains("items")) {
						continue;
					}
					for (const auto& j_item : j_entry["items"]) {
						if (!j_item.contains("formID")) {
							continue;
						}
						Key key{ j_item["formID"].get<RE::FormID>(),
							j_item.contains("uniqueID") ? j_item["uniqueID"].get<uint16_t>() : uint16_t(0) };
						if (seen.insert(key).second) {
							order.push_back(key);
						}
					}
				}
			}
			return order;
		}

		/// Puts the order the wheels show now into the remembered order. Favorites that are gone keep their place.
		void MergeWheelOrderIntoMemory(const std::vector<Key>& a_wheelOrder)
		{
			const std::set<Key> inWheel(a_wheelOrder.begin(), a_wheelOrder.end());
			std::set<Key> inMemory;
			std::vector<Key> memory;  // without duplicates
			for (const auto& key : g_slotMemory) {
				if (inMemory.insert(key).second) {
					memory.push_back(key);
				}
			}

			std::vector<Key> known;  // wheel items the memory already has, in wheel order
			for (const auto& key : a_wheelOrder) {
				if (inMemory.contains(key)) {
					known.push_back(key);
				}
			}

			std::vector<Key> merged;
			merged.reserve(memory.size() + a_wheelOrder.size());
			size_t next = 0;
			for (const auto& key : memory) {
				if (inWheel.contains(key) && next < known.size()) {
					merged.push_back(known[next++]);
				} else if (!inWheel.contains(key)) {
					merged.push_back(key);
				}
			}
			// Wheel items the memory does not know yet go right after the item before them on the wheel.
			for (size_t i = 0; i < a_wheelOrder.size(); i++) {
				const auto& key = a_wheelOrder[i];
				if (!inMemory.insert(key).second) {
					continue;
				}
				auto at = merged.end();
				if (i > 0) {
					const auto previous = std::find(merged.begin(), merged.end(), a_wheelOrder[i - 1]);
					if (previous != merged.end()) {
						at = previous + 1;
					}
				} else {
					at = std::find_if(merged.begin(), merged.end(), [&](const Key& a_key) { return inWheel.contains(a_key); });
				}
				merged.insert(at, key);
			}
			g_slotMemory = std::move(merged);
		}

		/// Slot number of a favorite in the remembered order; a favorite seen for the first time goes last.
		size_t SlotOf(const Key& a_key, const std::set<Key>& a_present)
		{
			for (size_t i = 0; i < g_slotMemory.size(); i++) {
				if (g_slotMemory[i] == a_key) {
					return i;
				}
			}
			if (a_key.second != 0) {
				// A weapon or armor that came back with a new unique ID takes the slot of its old copy.
				for (size_t i = 0; i < g_slotMemory.size(); i++) {
					if (g_slotMemory[i].first == a_key.first && !a_present.contains(g_slotMemory[i])) {
						g_slotMemory[i] = a_key;
						return i;
					}
				}
			}
			g_slotMemory.push_back(a_key);
			return g_slotMemory.size() - 1;
		}

		void TrimSlotMemory(const std::set<Key>& a_present)
		{
			for (auto it = g_slotMemory.begin(); g_slotMemory.size() > kSlotMemoryMax && it != g_slotMemory.end();) {
				if (!a_present.contains(*it)) {
					it = g_slotMemory.erase(it);  // oldest favorite that is gone
				} else {
					++it;
				}
			}
		}

		std::shared_ptr<WheelItem> MakeWheelItem(const Favorite& a_favorite)
		{
			auto* form = a_favorite.form;
			switch (form->GetFormType()) {
			case RE::FormType::Spell:
				if (auto* spell = form->As<RE::SpellItem>()) {
					return std::make_shared<WheelItemSpell>(spell);
				}
				return nullptr;
			case RE::FormType::Shout:
				if (auto* shout = form->As<RE::TESShout>()) {
					return std::make_shared<WheelItemShout>(shout);
				}
				return nullptr;
			default:
				break;
			}

			auto* boundObj = form->As<RE::TESBoundObject>();
			if (!boundObj) {
				return nullptr;
			}
			switch (boundObj->GetFormType()) {
			case RE::FormType::Weapon:
				if (a_favorite.uniqueID != 0) {
					return WheelItemMutable::CreateWheelItemMutable<WheelItemWeapon>(boundObj, a_favorite.uniqueID);
				}
				return std::make_shared<WheelItemWeapon>(boundObj->As<RE::TESObjectWEAP>(), 0);
			case RE::FormType::Armor:
				if (a_favorite.uniqueID != 0) {
					return WheelItemMutable::CreateWheelItemMutable<WheelItemArmor>(boundObj, a_favorite.uniqueID);
				}
				return std::make_shared<WheelItemArmor>(boundObj->As<RE::TESObjectARMO>(), 0);
			case RE::FormType::Light:
				return std::make_shared<WheelItemLight>(boundObj->As<RE::TESObjectLIGH>());
			case RE::FormType::Ammo:
				return std::make_shared<WheelItemAmmo>(boundObj->As<RE::TESAmmo>());
			case RE::FormType::AlchemyItem:
				return std::make_shared<WheelItemAlchemy>(boundObj->As<RE::AlchemyItem>());
			case RE::FormType::Scroll:
				return std::make_shared<WheelItemScroll>(boundObj->As<RE::ScrollItem>());
			case RE::FormType::Misc:
			case RE::FormType::Book:
			case RE::FormType::KeyMaster:
			case RE::FormType::SoulGem:
			case RE::FormType::Apparatus:
				// the last four can only be favorites with Favorite Misc Items installed
				return std::make_shared<WheelItemMisc>(boundObj);
			case RE::FormType::Ingredient:
				return std::make_shared<WheelItemIngredient>(boundObj->As<RE::IngredientItem>());
			default:
				return nullptr;
			}
		}
	}

	void Init()
	{
		logger::info("FavoritesSync initialized");
	}

	bool AddToFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
	{
		if (!a_form) {
			return false;
		}

		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}

		const auto formType = a_form->GetFormType();

		// Spells and shouts
		if (formType == RE::FormType::Spell || formType == RE::FormType::Shout) {
			auto magicFavorites = RE::MagicFavorites::GetSingleton();
			if (!magicFavorites) {
				logger::error("FavoritesSync: MagicFavorites singleton is null");
				return false;
			}
			for (auto spell : magicFavorites->spells) {
				if (spell && spell->GetFormID() == a_form->GetFormID()) {
					return true;  // already a favorite
				}
			}
			magicFavorites->SetFavorite(a_form);
			return true;
		}

		// Inventory items
		auto invChanges = player->GetInventoryChanges();
		if (!invChanges || !invChanges->entryList) {
			logger::error("FavoritesSync: No inventory changes found");
			return false;
		}

		const bool byUniqueID = a_uniqueID != 0 &&
		                        (formType == RE::FormType::Weapon || formType == RE::FormType::Armor);

		for (auto* entry : *invChanges->entryList) {
			if (!entry || entry->object != a_form) {
				continue;
			}

			RE::ExtraDataList* target = nullptr;
			if (entry->extraLists) {
				for (auto* xList : *entry->extraLists) {
					if (!xList) {
						continue;
					}
					if (byUniqueID) {
						if (GetUniqueID(xList) == a_uniqueID) {
							target = xList;
							break;
						}
					} else {
						if (!target) {
							target = xList;
						}
						if (GetHotkey(xList)) {
							target = xList;  // prefer the stack that already carries a hotkey
							break;
						}
					}
				}
			}
			if (byUniqueID && !target) {
				logger::warn("FavoritesSync: item {:08X} with unique ID {} is not in the inventory", a_form->GetFormID(), a_uniqueID);
				return false;
			}

			if (auto* hotkey = GetHotkey(target)) {
				if (IsHiddenImportant(hotkey)) {
					// The player put an item marked Important on the wheel: it becomes a normal favorite.
					hotkey->hotkey = RE::ExtraHotkey::Hotkey::kUnbound;
				}
				return true;
			}

			// The game's own function: it also handles stacks that have no extra data yet.
			invChanges->SetFavorite(entry, target);
			return true;
		}

		logger::warn("FavoritesSync: Could not find item in inventory to favorite");
		return false;
	}

	bool RemoveFromFavorites(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
	{
		if (!a_form) {
			logger::error("RemoveFromFavorites: Form is null");
			return false;
		}

		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			logger::error("RemoveFromFavorites: Player is null");
			return false;
		}

		const auto formType = a_form->GetFormType();
		bool success = false;

		if (formType == RE::FormType::Spell || formType == RE::FormType::Shout) {
			auto magicFavorites = RE::MagicFavorites::GetSingleton();
			if (!magicFavorites) {
				logger::error("RemoveFromFavorites: MagicFavorites is null");
				return false;
			}
			for (auto spell : magicFavorites->spells) {
				if (spell && spell->GetFormID() == a_form->GetFormID()) {
					magicFavorites->RemoveFavorite(a_form);
					success = true;
					break;
				}
			}
		} else {
			auto invChanges = player->GetInventoryChanges();
			if (!invChanges || !invChanges->entryList) {
				logger::error("RemoveFromFavorites: InventoryChanges is null");
				return false;
			}

			const bool isConsumable = formType == RE::FormType::AlchemyItem || formType == RE::FormType::Ingredient;
			const bool byUniqueID = a_uniqueID != 0 && !isConsumable;

			for (auto* entry : *invChanges->entryList) {
				if (!entry || entry->object != a_form) {
					continue;
				}
				if (!entry->extraLists) {
					break;
				}

				// Collect first: removing a favorite can drop a stack's extra data from the list.
				std::vector<RE::ExtraDataList*> targets;
				for (auto* xList : *entry->extraLists) {
					const auto* hotkey = GetHotkey(xList);
					if (!hotkey || IsHiddenImportant(hotkey)) {
						continue;  // not a favorite; an Important mark is never touched
					}
					if (byUniqueID && GetUniqueID(xList) != a_uniqueID) {
						continue;
					}
					targets.push_back(xList);
					if (!isConsumable) {
						break;
					}
				}
				for (auto* xList : targets) {
					invChanges->RemoveFavorite(entry, xList);
					success = true;
				}
				break;
			}
		}

		if (success) {
			RefreshOpenMenu();
		}

		return success;
	}

	bool IsItemFavorited(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
	{
		if (!a_form) {
			return false;
		}

		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}

		const auto formType = a_form->GetFormType();

		if (formType == RE::FormType::Spell || formType == RE::FormType::Shout) {
			auto magicFavorites = RE::MagicFavorites::GetSingleton();
			if (!magicFavorites) {
				return false;
			}
			for (auto spell : magicFavorites->spells) {
				if (spell && spell->GetFormID() == a_form->GetFormID()) {
					return true;
				}
			}
			return false;
		}

		auto invChanges = player->GetInventoryChanges();
		if (!invChanges || !invChanges->entryList) {
			return false;
		}

		for (auto* entry : *invChanges->entryList) {
			if (!entry || entry->object != a_form || !entry->extraLists) {
				continue;
			}
			for (auto* xList : *entry->extraLists) {
				if (!xList) {
					continue;
				}
				if (a_uniqueID != 0) {
					if (GetUniqueID(xList) == a_uniqueID) {
						return CountsAsFavorite(xList);
					}
				} else {
					return CountsAsFavorite(xList);  // first stack, as the inventory menu shows it
				}
			}
		}

		return false;
	}

	void SyncAllWheelerItemsToFavorites()
	{
		logger::info("FavoritesSync: Starting full sync of Wheeler items to favorites");

		// CRITICAL FIX: Check if wheels exist first
		auto& wheels = Wheeler::GetWheels();
		if (wheels.empty()) {
			logger::warn("FavoritesSync: No wheels exist, setting up default wheels");
			Wheeler::SetupDefaultWheels();
			return;  // No items to sync yet
		}

		int syncCount = 0;

		// Use shared lock to read from wheels safely
		std::shared_lock<std::shared_mutex> lock(Wheeler::_wheelDataLock);

		for (auto& wheel : wheels) {
			if (!wheel) {
				continue;
			}

			int numEntries = wheel->GetNumEntries();
			for (int i = 0; i < numEntries; i++) {
				auto entry = wheel->GetEntry(i);
				if (!entry || entry->IsEmpty()) {
					continue;
				}

				// Serialize entry to get item data
				nlohmann::json j_entry;
				entry->SerializeIntoJsonObj(j_entry);

				if (j_entry.contains("items")) {
					for (const auto& j_item : j_entry["items"]) {
						if (!j_item.contains("formID")) {
							continue;
						}

						RE::FormID formID = j_item["formID"].get<RE::FormID>();
						auto form = RE::TESForm::LookupByID<RE::TESBoundObject>(formID);
						if (!form) {
							continue;
						}

						uint16_t uniqueID = 0;
						if (j_item.contains("uniqueID")) {
							uniqueID = j_item["uniqueID"].get<uint16_t>();
						}

						// Only add if not already favorited to avoid spam
						if (!IsItemFavorited(form, uniqueID)) {
							if (AddToFavorites(form, uniqueID)) {
								syncCount++;
							}
						}
					}
				}
			}
		}

		logger::info("FavoritesSync: Synced {} items to favorites", syncCount);
	}

	/// Rebuilds the wheels from the game's favorites. Slot order comes from the wheels as they are and from
	/// the remembered order; favorites seen for the first time go last.
	void SyncFavoritesWithWheeler()
	{
		const auto started = std::chrono::steady_clock::now();
		if (Wheeler::IsInBeastMode()) {
			// The favorites wheels are set aside while a beast form wheel is shown; rebuild them afterwards.
			Wheeler::SetNeedsFavoritesSync(true);
			return;
		}

		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			logger::error("FavoritesSync: Player is null");
			return;
		}

		if (Wheeler::GetWheels().empty()) {
			logger::warn("FavoritesSync: No wheels exist, setting up default wheels");
			Wheeler::SetupDefaultWheels();
			if (Wheeler::GetWheels().empty()) {
				logger::error("FavoritesSync: Failed to create default wheels!");
				return;
			}
		}

		// 1. remember the order the wheels show now
		const std::vector<Key> wheelOrder = CurrentWheelOrder();
		if (Config::Favorites::RememberSlots) {
			MergeWheelOrderIntoMemory(wheelOrder);
		} else {
			g_slotMemory = wheelOrder;
		}

		// 2. read the favorites and give each its slot
		const std::vector<Favorite> favorites = CollectFavorites();
		std::set<Key> present;
		for (const auto& favorite : favorites) {
			present.emplace(favorite.form->GetFormID(), favorite.uniqueID);
		}

		struct Slotted
		{
			Favorite favorite;
			size_t slot;
		};
		std::vector<Slotted> ordered;
		ordered.reserve(favorites.size());
		for (const auto& favorite : favorites) {
			ordered.push_back({ favorite, SlotOf({ favorite.form->GetFormID(), favorite.uniqueID }, present) });
		}
		std::stable_sort(ordered.begin(), ordered.end(),
			[](const Slotted& a, const Slotted& b) { return a.slot < b.slot; });

		// 3. empty the wheels (the wheels themselves stay)
		{
			std::unique_lock<std::shared_mutex> lock(Wheeler::_wheelDataLock);
			for (auto& wheel : Wheeler::GetWheels()) {
				if (wheel) {
					wheel->Clear();
				}
			}
		}

		// 4. refill
		int addedCount = 0;
		for (const auto& slotted : ordered) {
			std::shared_ptr<WheelItem> item = MakeWheelItem(slotted.favorite);
			if (!item) {
				continue;
			}
			if (Wheeler::SmartAddItem(item, true)) {
				addedCount++;
			} else {
				logger::warn("FavoritesSync: SmartAddItem failed for FormID {:08X}", slotted.favorite.form->GetFormID());
			}
		}

		TrimSlotMemory(present);
		g_lastSynced = SignatureOf(favorites);
		g_hasSynced = true;

		Wheeler::CleanupEmptyWheels();
		const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
		logger::info("FavoritesSync: wheels rebuilt from {} favorites in {} ms", addedCount, took);
	}

	bool FavoritesChanged()
	{
		if (!g_hasSynced) {
			return true;
		}
		return SignatureOf(CollectFavorites()) != g_lastSynced;
	}

	void SerializeIntoJsonObj(nlohmann::json& a_json)
	{
		auto j_memory = nlohmann::json::array();
		for (const auto& [formID, uniqueID] : g_slotMemory) {
			auto j_key = nlohmann::json::array();
			j_key.push_back(formID);
			j_key.push_back(uniqueID);
			j_memory.push_back(j_key);
		}
		a_json["slotMemory"] = j_memory;
	}

	void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc)
	{
		Revert();
		try {
			if (!a_intfc || !a_json.contains("slotMemory") || !a_json["slotMemory"].is_array()) {
				return;
			}
			for (const auto& j_key : a_json["slotMemory"]) {
				if (!j_key.is_array() || j_key.size() != 2) {
					continue;
				}
				RE::FormID formID = j_key[0].get<RE::FormID>();
				if (!a_intfc->ResolveFormID(formID, formID)) {
					continue;  // its plugin is gone
				}
				g_slotMemory.emplace_back(formID, j_key[1].get<uint16_t>());
			}
		} catch (const std::exception& e) {
			logger::error("FavoritesSync: could not read the remembered slot order: {}", e.what());
			g_slotMemory.clear();
		}
	}

	void Revert()
	{
		g_slotMemory.clear();
		g_lastSynced.clear();
		g_hasSynced = false;
	}


	void RemoveFavoritesNotInWheeler()
	{
		logger::info("FavoritesSync: Removing favorites not in Wheeler");

		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}

		// Clean up magic favorites
		auto magicFavorites = RE::MagicFavorites::GetSingleton();
		if (magicFavorites) {
			auto& spells = magicFavorites->spells;
			for (auto it = spells.begin(); it != spells.end();) {
				if (*it) {
					auto boundObj = (*it)->As<RE::TESBoundObject>();
					if (boundObj && !Wheeler::ContainsItem(boundObj, 0)) {
						it = spells.erase(it);
						continue;
					}
				}
				++it;
			}
		}

		// Clean up item favorites
		auto invChanges = player->GetInventoryChanges();
		if (!invChanges || !invChanges->entryList) {
			return;
		}

		for (auto& entry : *invChanges->entryList) {
			if (!entry || !entry->extraLists) {
				continue;
			}

			for (auto& xList : *entry->extraLists) {
				if (!xList || !xList->HasType<RE::ExtraHotkey>() || IsHiddenImportant(GetHotkey(xList))) {
					continue;
				}

				uint16_t uniqueID = 0;
				auto xUniqueID = xList->GetByType<RE::ExtraUniqueID>();
				if (xUniqueID) {
					uniqueID = xUniqueID->uniqueID;
				}

				if (!Wheeler::ContainsItem(entry->object, uniqueID)) {
					auto extraHotkey = xList->GetByType<RE::ExtraHotkey>();
					if (extraHotkey) {
						xList->Remove(extraHotkey);
					}
				}
			}
		}

		logger::info("FavoritesSync: Cleanup complete");
	}

	void RefreshOpenMenu()
	{
		auto ui = RE::UI::GetSingleton();
		if (!ui) {
			return;
		}

		// Check which menu is open and refresh it
		if (ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
			auto menu = ui->GetMenu<RE::InventoryMenu>();
			if (menu && menu->uiMovie) {
				menu->uiMovie->Invoke("Menu.InvalidateListData", nullptr, nullptr, 0);
			}
		} else if (ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
			auto menu = ui->GetMenu<RE::MagicMenu>();
			if (menu && menu->uiMovie) {
				menu->uiMovie->Invoke("Menu.InvalidateListData", nullptr, nullptr, 0);
			}
		}
	}

	void RefreshMenuAfterWheelerClose()
	{
		SKSE::GetTaskInterface()->AddUITask([]() {
			auto ui = RE::UI::GetSingleton();
			if (!ui) {
				return;
			}

			std::string_view menuToRefresh;

			if (ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
				menuToRefresh = RE::InventoryMenu::MENU_NAME;
			} else if (ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
				menuToRefresh = RE::MagicMenu::MENU_NAME;
			} else {
				return;
			}

			logger::info("FavoritesSync: Refreshing {} after Wheeler close", menuToRefresh);

			auto msgQueue = RE::UIMessageQueue::GetSingleton();
			if (!msgQueue) {
				return;
			}

			msgQueue->AddMessage(menuToRefresh, RE::UI_MESSAGE_TYPE::kHide, nullptr);

			SKSE::GetTaskInterface()->AddUITask([menuToRefresh]() {
				auto msgQueue = RE::UIMessageQueue::GetSingleton();
				if (msgQueue) {
					msgQueue->AddMessage(menuToRefresh, RE::UI_MESSAGE_TYPE::kShow, nullptr);
				}
			});
		});
	}
}
