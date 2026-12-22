// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "Input.h"

#include <WinUser.h>
#include <Windows.h>
#include <dinput.h>

#include <imgui.h>

#include "bin/Config.h"
#include "Controls.h"
#include "bin/FavoritesWheelerBridge.h"
#include "bin/Wheeler/Wheeler.h"

#define IM_VK_KEYPAD_ENTER (VK_RETURN + 256)

class CharEvent : public RE::InputEvent
{
public:
	uint32_t keyCode;
};

static enum : std::uint32_t {
	kInvalid = static_cast<std::uint32_t>(-1),
	kKeyboardOffset = 0,
	kMouseOffset = 256,
	kGamepadOffset = 266
};

static bool DirtyQuestJournalFix(){
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return false;
	}

	return ui->IsMenuOpen("QuestMenu");
}

static bool IsWheelerAllowedToOpen()
{
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return true;
	}

	bool inGameplay = !ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::BarterMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::GiftMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::JournalMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::LockpickingMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::MapMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::StatsMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::TweenMenu::MENU_NAME) &&
	                  !ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME)  ;

	for (const auto& menuName : Config::Control::Wheel::AdditionalBlockedMenus) {
		if (ui->IsMenuOpen(menuName)) {
			logger::trace("Wheeler blocked by additional menu: {}", menuName);
			return false;
		}
	}

	return inGameplay;
}

static bool TriggerFavoriteInMenu(RE::InputEvent** a_event, RE::InputEvent* current, RE::InputEvent* prev)
{
	auto controlMap = RE::ControlMap::GetSingleton();
	if (!controlMap) {
		return false;
	}

	auto ui = RE::UI::GetSingleton();
	bool inMenu = ui && (ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) ||
							ui->IsMenuOpen(RE::MagicMenu::MENU_NAME));

	if (!inMenu) {
		return false;
	}

	FavoritesWheelerBridge::OnFavoriteKeyPressed();

	return true;
}

static inline std::uint32_t GetGamepadIndex(RE::BSWin32GamepadDevice::Key a_key)
{
	using Key = RE::BSWin32GamepadDevice::Key;

	std::uint32_t index;
	switch (a_key) {
	case Key::kUp:
		index = 0;
		break;
	case Key::kDown:
		index = 1;
		break;
	case Key::kLeft:
		index = 2;
		break;
	case Key::kRight:
		index = 3;
		break;
	case Key::kStart:
		index = 4;
		break;
	case Key::kBack:
		index = 5;
		break;
	case Key::kLeftThumb:
		index = 6;
		break;
	case Key::kRightThumb:
		index = 7;
		break;
	case Key::kLeftShoulder:
		index = 8;
		break;
	case Key::kRightShoulder:
		index = 9;
		break;
	case Key::kA:
		index = 10;
		break;
	case Key::kB:
		index = 11;
		break;
	case Key::kX:
		index = 12;
		break;
	case Key::kY:
		index = 13;
		break;
	case Key::kLeftTrigger:
		index = 14;
		break;
	case Key::kRightTrigger:
		index = 15;
		break;
	default:
		index = kInvalid;
		break;
	}

	return index != kInvalid ? index + kGamepadOffset : kInvalid;
}

static inline bool IsMovementKey(uint32_t input)
{
	if (input == 0x1E || input == 0x20 || input == 0x11 || input == 0x1F) {
		return true;
	}
	if (input == 203 || input == 205 || input == 200 || input == 208) {
		return true;
	}
	if (input == (2 + kGamepadOffset) || input == (3 + kGamepadOffset)) {
		return true;
	}
	return false;
}

static bool blockFavorite = false;

void RemoveFavoritesHandler()
{
	logger::info("Now blocking FavoiteHandler");
	auto menuControls = RE::MenuControls::GetSingleton();
	if (menuControls && menuControls->favoritesHandler) {
		menuControls->RemoveHandler(menuControls->favoritesHandler);
	}
	blockFavorite = true;
}

void Input::ProcessAndFilter(RE::InputEvent** a_event)
{
	if (!blockFavorite && !Config::Control::Wheel::AllowVanillaFavEventHandling && Config::doneProcessing) {
		logger::info("Removing vanilla favorite event handling: {}", Config::Control::Wheel::AllowVanillaFavEventHandling);
		RemoveFavoritesHandler();
	}

	if (!a_event) {
		return;
	}
	if (DirtyQuestJournalFix()) {
		return;
	}

	bool wheelerOpen = Wheeler::IsWheelerOpen();
	RE::InputEvent* event = *a_event;
	RE::InputEvent* prev = nullptr;
	try {
		while (event != nullptr) {
			RE::InputEvent* nextEvent = event->next;

			if (nextEvent) {
				uintptr_t ptr = (uintptr_t)nextEvent;

				if (ptr < 0x10000) {
					logger::error("Corrupted event->next pointer (too low): {:X}", ptr);
					break;
				}

				if (ptr % 8 != 0) {
					logger::error("Corrupted event->next pointer (misaligned): {:X}", ptr);
					break;
				}

				if (ptr > 0x7FFFFFFFFFFF) {
					logger::error("Corrupted event->next pointer (out of user space): {:X}", ptr);
					break;
				}
			}

			bool shouldDispatch = true;
			auto eventType = event->eventType;

			if (event->eventType == RE::INPUT_EVENT_TYPE::kMouseMove) {
				if (wheelerOpen) {
					RE::MouseMoveEvent* mouseMove = static_cast<RE::MouseMoveEvent*>(event);
					Wheeler::UpdateCursorPosMouse(mouseMove->mouseInputX, mouseMove->mouseInputY);
					shouldDispatch = false;
				}
			} else if (event->eventType == RE::INPUT_EVENT_TYPE::kThumbstick) {
				if (wheelerOpen) {
					RE::ThumbstickEvent* thumbstick = static_cast<RE::ThumbstickEvent*>(event);
					if (thumbstick->IsRight()) {
						Wheeler::UpdateCursorPosGamepad(thumbstick->xValue, thumbstick->yValue);
						shouldDispatch = false;
					} else if (Config::Control::Wheel::LeftStickSelects && thumbstick->IsLeft()) {
						Wheeler::UpdateCursorPosGamepad(thumbstick->xValue, thumbstick->yValue);

						thumbstick->xValue = 0.f;
						thumbstick->yValue = 0.f;
					}
				}
			} else if (event->eventType == RE::INPUT_EVENT_TYPE::kButton) {
				const auto button = static_cast<RE::ButtonEvent*>(event);
				if (!button) {
					if (prev != nullptr) {
						prev->next = nextEvent;
					} else {
						*a_event = nextEvent;
					}
					event = nextEvent;
					continue;
				}
				if (button) {
					uint32_t input = button->GetIDCode();
					using DeviceType = RE::INPUT_DEVICE;
					bool isGamePad = false;
					RE::INPUT_DEVICE device = button->device.get();
					switch (device) {
					case DeviceType::kMouse:
						input += kMouseOffset;
						break;
					case DeviceType::kKeyboard:
						input += kKeyboardOffset;
						break;
					case DeviceType::kGamepad:
						input = GetGamepadIndex((RE::BSWin32GamepadDevice::Key)input);
						isGamePad = true;
						break;
					}

					auto ui = RE::UI::GetSingleton();
					bool inMenu = ui && (ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) ||
											ui->IsMenuOpen(RE::MagicMenu::MENU_NAME));

					if (input == Config::InputBindings::GamePad::toggleWheel && !inMenu && button->IsDown() && IsWheelerAllowedToOpen()) {
						Wheeler::ToggleWheeler();

						shouldDispatch = false;

						if (prev != nullptr) {
							prev->next = nextEvent;
						} else {
							*a_event = nextEvent;
						}
						event = nextEvent;
						continue;
					}

					if ((input == Config::InputBindings::GamePad::toggleFavorites || input == Config::InputBindings::MKB::toggleFavorites)
						&& button->IsDown() && IsWheelerAllowedToOpen()) {
						bool favoritesOpen = ui && ui->IsMenuOpen(RE::FavoritesMenu::MENU_NAME);
						auto msgQ = RE::UIMessageQueue::GetSingleton();
						if (favoritesOpen) {
							if (msgQ) {
								msgQ->AddMessage(RE::FavoritesMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kHide, nullptr);
							}
						} else if (!inMenu && !wheelerOpen) {
							if (msgQ) {
								msgQ->AddMessage(RE::FavoritesMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
							}
						}

						if (shouldDispatch == false) {
							if (prev != nullptr) {
								prev->next = nextEvent;
							} else {
								*a_event = nextEvent;
							}
							event = nextEvent;

							continue;
						}
					}

					if (input == 0x01 && button->IsDown()) {
						Wheeler::TryCloseWheeler();

						if (wheelerOpen) {
							shouldDispatch = false;

							if (prev != nullptr) {
								prev->next = nextEvent;
							} else {
								*a_event = nextEvent;
							}
							event = nextEvent;
							continue;
						}
					}

					if (input == Config::InputBindings::GamePad::activatePrimary && wheelerOpen && button->IsDown()) {
						Wheeler::ActivateHoveredEntryPrimary();
						shouldDispatch = false;

						if (prev != nullptr) {
							prev->next = nextEvent;
						} else {
							*a_event = nextEvent;
						}
						event = nextEvent;
						continue;
					}

					if (input == Config::InputBindings::GamePad::activateSecondary && wheelerOpen && button->IsDown()) {
						Wheeler::ActivateHoveredEntrySecondary();

						shouldDispatch = false;

						if (prev != nullptr) {
							prev->next = nextEvent;
						} else {
							*a_event = nextEvent;
						}
						event = nextEvent;
						continue;
					}

					if (input == Config::InputBindings::GamePad::equipRightHand && wheelerOpen && button->IsDown()) {
						Wheeler::ActivateHoveredEntryPrimary();
						shouldDispatch = false;

						if (prev != nullptr) {
							prev->next = nextEvent;
						} else {
							*a_event = nextEvent;
						}
						event = nextEvent;
						continue;
					}

					if ((input == Config::InputBindings::GamePad::removeItem || input == Config::InputBindings::MKB::addWheel || input == Config::InputBindings::GamePad::closeWheel)
						&& wheelerOpen && button->IsDown()) {
						Wheeler::TryCloseWheeler();
							shouldDispatch = false;

							if (prev != nullptr) {
								prev->next = nextEvent;
							} else {
								*a_event = nextEvent;
							}
							event = nextEvent;
							continue;

					}

					bool isKeyBound = Controls::IsKeyBound(input);
					if (wheelerOpen) {
						if (isKeyBound || Wheeler::IsGamePausedByWheel()) {
							shouldDispatch = false;
						} else {
							RE::ControlMap* ctrlMap = RE::ControlMap::GetSingleton();
							if (ctrlMap) {
								shouldDispatch = !EventsToFilterWhenWheelerActive.contains(std::string(ctrlMap->GetUserEventName(button->GetIDCode(), device)));

								if (input == Config::InputBindings::GamePad::toggleWheel && button->IsDown()) {
									shouldDispatch = false;
								}
							}
						}
					}
					if (isKeyBound) {
						if (button->IsDown() || button->IsUp()) {
							Controls::Dispatch(input, button->IsDown(), isGamePad);
						}
					}
				}
			}

			if (!shouldDispatch) {
				if (prev != nullptr) {
					prev->next = nextEvent;
				} else {
					*a_event = nextEvent;
				}
			} else {
				prev = event;
			}
			event = nextEvent;
		}
	} catch (const std::exception& e) {
		logger::error("Unknown exception");
	}
}
