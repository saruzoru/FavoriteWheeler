// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "FavoritesWheelerBridge.h"
#include "bin/FavoritesSync.h"
#include "bin/Utilities/Utils.h"
#include "bin/Wheeler/WheelItems/WheelItemAlchemy.h"
#include "bin/Wheeler/WheelItems/WheelItemAmmo.h"
#include "bin/Wheeler/WheelItems/WheelItemFactory.h"
#include "bin/Wheeler/WheelItems/WheelItemLight.h"
#include "bin/Wheeler/WheelItems/WheelItemMisc.h"
#include "bin/Wheeler/WheelItems/WheelItemMutable.h"
#include "bin/Wheeler/WheelItems/WheelItemScroll.h"
#include "bin/Wheeler/WheelItems/WheelItemShout.h"
#include "bin/Wheeler/WheelItems/WheelItemSpell.h"
#include "bin/Wheeler/Wheeler.h"

namespace FavoritesWheelerBridge
{
	static bool g_bridgeEnabled = true;
	static std::mutex g_bridgeMutex;

	void Init()
	{
		FavoritesSync::Init();
		logger::info("FavoritesWheelerBridge initialized");
	}

	bool IsItemInWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
	{
		if (!a_form) {
			return false;
		}

		std::shared_lock<std::shared_mutex> lock(Wheeler::_wheelDataLock);

		for (auto& wheel : Wheeler::_wheels) {
			if (wheel->ContainsItem(a_form, a_uniqueID)) {
				return true;
			}
		}

		return false;
	}

bool AddHoveredItemToWheeler()
	{
		auto item = WheelItemFactory::MakeWheelItemFromMenuHovered();
		if (!item) {
			Utils::NotificationMessage("Failed to add item to Wheeler");
			return false;
		}

		nlohmann::json j_item;
		item->SerializeIntoJsonObj(j_item);

		RE::FormID formID = j_item.contains("formID") ? j_item["formID"].get<RE::FormID>() : 0;
		uint16_t uniqueID = j_item.contains("uniqueID") ? j_item["uniqueID"].get<uint16_t>() : 0;

		auto form = RE::TESForm::LookupByID<RE::TESBoundObject>(formID);

		bool added = Wheeler::SmartAddItem(item, false);

		if (added) {
			Utils::NotificationMessage("Added to Wheeler");
			logger::info("FavoritesWheelerBridge: Item added successfully");

			if (form) {
				FavoritesSync::AddToFavorites(form, uniqueID);
			}
		} else {
			Utils::NotificationMessage("Failed to add item to Wheeler");
			logger::error("FavoritesWheelerBridge: SmartAddItem failed");
		}

		return added;
	}

	bool RemoveItemFromWheeler(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
	{
		if (!a_form) {
			return false;
		}

		std::unique_lock<std::shared_mutex> lock(Wheeler::_wheelDataLock);

		bool removed = false;
		for (auto& wheel : Wheeler::_wheels) {
			if (wheel->RemoveItem(a_form, a_uniqueID)) {
				Utils::NotificationMessage("Removed from Wheeler");
				removed = true;

			}
		}

		lock.unlock();

		if (removed) {
			logger::info("Syncing removal to favorites: FormID {:08X}, UniqueID {}",
				a_form->GetFormID(), a_uniqueID);
			bool unfavorited = FavoritesSync::RemoveFromFavorites(a_form, a_uniqueID);
			if (unfavorited) {
				logger::info("Successfully unfavorited item");
			} else {
				logger::warn("Failed to unfavorite item - may not have been favorited");
			}
		}
		Wheeler::CleanupEmptyWheels();
		return removed;
	}

	void FavoritesWheelerBridge::OnFavoriteKeyPressed()
	{
		std::lock_guard<std::mutex> lock(g_bridgeMutex);

		auto ui = RE::UI::GetSingleton();
		if (!ui) {
			return;
		}

		bool inInventory = ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME);
		bool inMagic = ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);

		if (inInventory || inMagic) {
			if (Config::Control::Wheel::EnableEditMode > 0) {
				return;
			}

			Wheeler::SetNeedsFavoritesSync(true);

		} else {
			logger::info("FavoritesWheelerBridge: Opening Wheeler");
			Wheeler::TryOpenWheeler();
		}
	}

	void ToggleBridgeEnabled()
	{
		std::lock_guard<std::mutex> lock(g_bridgeMutex);
		g_bridgeEnabled = !g_bridgeEnabled;

		if (g_bridgeEnabled) {
			Utils::NotificationMessage("Wheeler-Favorites Bridge: Enabled");
		} else {
			Utils::NotificationMessage("Wheeler-Favorites Bridge: Disabled");
		}
	}

	bool IsBridgeEnabled()
	{
		std::lock_guard<std::mutex> lock(g_bridgeMutex);
		return g_bridgeEnabled;
	}
}
