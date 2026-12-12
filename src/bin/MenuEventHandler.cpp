// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

// Create a new file: MenuEventHandler.cpp

#include "MenuEventHandler.h"
#include "BeastForm.h"
#include "FavoritesSync.h"
#include "Wheeler/Wheeler.h"

namespace MenuEventHandler
{
	class Handler : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static Handler* GetSingleton()
		{
			static Handler singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(
			const RE::MenuOpenCloseEvent* a_event,
			RE::BSTEventSource<RE::MenuOpenCloseEvent>* a_eventSource) override
		{
			if (!a_event) {
				return RE::BSEventNotifyControl::kContinue;
			}

			// Check if Inventory or Magic menu is closing
			bool isInventoryMenu = a_event->menuName == RE::InventoryMenu::MENU_NAME;
			bool isMagicMenu = a_event->menuName == RE::MagicMenu::MENU_NAME;

			if ((isInventoryMenu || isMagicMenu) && !a_event->opening) {
				logger::info("Menu closed, syncing favorites: {}", a_event->menuName);

				// Schedule sync after menu fully closes
				// The wheels are rebuilt from the favorites the next time the wheel opens.
				Wheeler::SetFavoritesCheckPending();
				// Spells learned in the menu count as known in normal form.
				BeastForm::RecordHumanBaseline();
			}

			return RE::BSEventNotifyControl::kContinue;
		}

		Handler(const Handler&) = delete;
		Handler(Handler&&) = delete;
		Handler& operator=(const Handler&) = delete;
		Handler& operator=(Handler&&) = delete;

	private:
		Handler() = default;
		~Handler() = default;
	};

	void Register()
	{
		auto ui = RE::UI::GetSingleton();
		if (!ui) {
			logger::error("MenuEventHandler: UI singleton is null");
			return;
		}

		ui->AddEventSink<RE::MenuOpenCloseEvent>(Handler::GetSingleton());
		logger::info("MenuEventHandler: Registered for menu events");
	}
}
