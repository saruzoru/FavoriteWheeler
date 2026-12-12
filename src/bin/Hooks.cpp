// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "Hooks.h"
#include "Utilities/UniqueIDHandler.h"
#include "bin/Config.h"
#include "bin/UserInput/Input.h"
#include "bin/Wheeler/Wheeler.h"

namespace Hooks
{
	namespace
	{
		////https://github.com/ahzaab/iEquipUtil/blob/master/src/BaseExtraListEX.cpp

		/// <summary>
		/// Hooks any action that adds item to the player's inventory.
		/// Ensures all added items that will potentially be a WheelItemMutable(weapon & armor) have an uniqueID attached to its extraDataList.
		/// uniqueID is used to differentiate diffeent instances of a form in the player's inventory; more about it in WheelItemMutable.
		/// </summary>
		class OnChangePlayerInventory : public RE::PlayerCharacter
		{
		public:
			static void Install()
			{
				REL::Relocation<std::uintptr_t> vTable(RE::PlayerCharacter::VTABLE[0]);
				//_RemoveItem = vTable.write_vfunc(0x56, &OnChangePlayerInventory::Hook_RemoveItem);
				_AddObjectToContainer = vTable.write_vfunc(0x5A, &OnChangePlayerInventory::Hook_AddObjectToContainer);
				_PickUpObject = vTable.write_vfunc(0xCC, &OnChangePlayerInventory::Hook_PickUpObject);

				logger::info("Installed hooks for ({})", typeid(OnChangePlayerInventory).name());
			}

		private:
			//using RemoveItem_t = decltype(&RE::PlayerCharacter::RemoveItem);  // 56
			//inline static REL::Relocation<RemoveItem_t> _RemoveItem;

			using AddObjectToContainer_t = decltype(&RE::PlayerCharacter::AddObjectToContainer);  // 5A
			inline static REL::Relocation<AddObjectToContainer_t> _AddObjectToContainer;

			using PickUpObject_t = decltype(&RE::PlayerCharacter::PickUpObject);  // CC
			inline static REL::Relocation<PickUpObject_t> _PickUpObject;

			void Hook_AddObjectToContainer(RE::TESBoundObject* a_object, RE::ExtraDataList* a_extraList, int32_t a_count, RE::TESObjectREFR* a_fromRefr)
			{
				if (!a_object || a_count <= 0) {
					return _AddObjectToContainer(this, a_object, a_extraList, a_count, a_fromRefr);
				}
				auto ft = a_object->GetFormType();
				if (ft != RE::FormType::Weapon && ft != RE::FormType::Armor) {
					return _AddObjectToContainer(this, a_object, a_extraList, a_count, a_fromRefr);
				}

				auto countLeft = a_count;

				if (a_extraList) {
					auto count = a_extraList->GetCount();
					countLeft -= count;
					UniqueIDHandler::EnsureXListUniqueness(a_extraList);
					_AddObjectToContainer(this, a_object, a_extraList, count, a_fromRefr);
				}

				while (countLeft-- > 0) {
					a_extraList = 0;
					_AddObjectToContainer(this, a_object, a_extraList, 1, a_fromRefr);
				}

				auto invChanges = this->GetInventoryChanges();

				if (invChanges && invChanges->entryList) {
					for (auto& entry : *invChanges->entryList) {
						auto item = entry->object;

						if (item == a_object) {
							auto rawCount = entry->countDelta;

							if (entry->extraLists) {
								for (auto& xList : *entry->extraLists) {
									if (xList) {
										auto count = xList->GetCount();
										rawCount -= count;
										UniqueIDHandler::EnsureXListUniqueness(xList);
									}
								}
							}

							RE::ExtraDataList* xList = nullptr;
							while (rawCount-- > 0) {
								xList = 0;
								UniqueIDHandler::EnsureXListUniqueness(xList);
								entry->AddExtraList(xList);
							}
						}
					}
				}
			}

			//https://github.com/ahzaab/iEquipUtil/commit/34ff707f1a2654eded7023dd66237e4f6d5df578
			void Hook_PickUpObject(RE::TESObjectREFR* a_object, uint32_t a_count, bool a_arg3, bool a_playSound)
			{
				if (!a_object) {
					return _PickUpObject(this, a_object, a_count, a_arg3, a_playSound);
				}
				auto bo = a_object->GetBaseObject();
				if (!bo) {
					return _PickUpObject(this, a_object, a_count, a_arg3, a_playSound);
				}

				auto ft = bo->GetFormType();

				if (a_count <= 0 || (ft != RE::FormType::Weapon && ft != RE::FormType::Armor)) {
					return _PickUpObject(this, a_object, a_count, a_arg3, a_playSound);
				}
				_PickUpObject(this, a_object, a_count, a_arg3, a_playSound);
				auto countLeft = a_count;

				auto count = a_object->extraList.GetCount();
				countLeft -= count;
				auto ptr = &a_object->extraList;
				UniqueIDHandler::EnsureXListUniqueness(ptr);
				//manager->ActivateAndDispatch(a_object->GetBaseObject(), a_object->extraList, count);
				//_PickUpObject(this, a_object, count, a_arg3, a_playSound);

				while (countLeft-- > 0) {  // why are we calling this?
					_AddObjectToContainer(this, a_object->GetBaseObject(), nullptr, 1, nullptr);
				}

				auto invChanges = this->GetInventoryChanges();

				if (invChanges && invChanges->entryList) {
					for (auto& entry : *invChanges->entryList) {
						auto item = entry->object;

						if (item == a_object->GetBaseObject()) {
							auto rawCount = entry->countDelta;

							if (entry->extraLists) {
								for (auto& xList : *entry->extraLists) {
									if (xList) {
										auto count2 = xList->GetCount();
										rawCount -= count2;
										UniqueIDHandler::EnsureXListUniqueness(xList);
									}
								}
							}

							RE::ExtraDataList* xList;
							while (rawCount-- > 0) {
								xList = 0;
								UniqueIDHandler::EnsureXListUniqueness(xList);
								entry->AddExtraList(xList);
							}
						}
					}
				}
			}
		};

		// https://github.com/SlavicPotato/ied-dev
		/// <summary>
		/// Hooks the input event dispatching function, this function dispatches a linked list of input events
		/// to other input event handlers, hence by modifying the linked list we can filter out unwanted input events.
		/// </summary>
		class OnInputEventDispatch
		{
		public:
			static void Install()
			{
				auto& trampoline = SKSE::GetTrampoline();
				// BSInputDeviceManager::PollInputDevices (same pair as CommonLibSSE-NG), call that dispatches the events.
				REL::Relocation<uintptr_t> caller{ RELOCATION_ID(67315, 68617) };
				const auto site = caller.address() + RELOCATION_OFFSET(0x7B, 0x7B);
				if (*reinterpret_cast<const std::uint8_t*>(site) != 0xE8) {
					logger::error("Input hook NOT installed: no call instruction at the expected site. The wheel cannot be opened.");
					return;
				}
				_DispatchInputEvent = trampoline.write_call<5>(site, DispatchInputEvent);
				logger::info("Input hook installed");
			}

		private:
			static void DispatchInputEvent(RE::BSTEventSource<RE::InputEvent*>* a_dispatcher, RE::InputEvent** a_evns)
			{
				if (!a_evns) {
					_DispatchInputEvent(a_dispatcher, a_evns);
					return;
				}

				Input::GetSingleton()->ProcessAndFilter(a_evns);

				_DispatchInputEvent(a_dispatcher, a_evns);
			}
			static inline REL::Relocation<decltype(DispatchInputEvent)> _DispatchInputEvent;
		};

		//https://github.com/ersh1/Precision/blob/main/src/Hooks.h
		class OnCameraUpdate
		{
		public:
			static void Install()
			{
				REL::Relocation<std::uintptr_t> hook1{ RELOCATION_ID(49852, 50784) };  // 84AB90, 876700

				auto& trampoline = SKSE::GetTrampoline();
				_TESCamera_Update = trampoline.write_call<5>(hook1.address() + RELOCATION_OFFSET(0x1A6, 0x1A6), TESCamera_Update);  // 84AD36, 8768A6
			}

		private:
			static void TESCamera_Update(RE::TESCamera* a_this)
			{
				_TESCamera_Update(a_this);
				// if (Wheeler::OffsetCamera(a_this)) {  // if we offset the camera, we need to update the camera
				// 	RE::NiUpdateData updateData;
				// 	a_this->cameraRoot->UpdateDownwardPass(updateData, 0);
				// }
			}

			static inline REL::Relocation<decltype(TESCamera_Update)> _TESCamera_Update;
		};

		/// <summary>
		/// NEW: Adds Wheeler star markers to items in inventory menus
		/// </summary>
		class WheelerInventoryMarker
		{
		public:
			static void Install()
			{
				// Hook StandardItemData::GetName() which is called when menus display items
				REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_StandardItemData[0] };
				_GetName = vtbl.write_vfunc(0x01, &WheelerInventoryMarker::GetName);

				logger::info("Installed hooks for {}", typeid(WheelerInventoryMarker).name());
			}

		private:
			static const char* GetName(RE::StandardItemData* a_this)
			{
				// Get original name first
				const char* originalName = _GetName(a_this);

				// Check if we're in a menu where we want to show markers
				auto ui = RE::UI::GetSingleton();
				if (!ui) {
					logger::trace("WheelerMarker: UI is null");
					return originalName;
				}

				bool inInventory = ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME);
				bool inMagic = ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);
				bool inContainer = ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME);

				if (!inInventory && !inMagic && !inContainer) {
					return originalName;
				}

				logger::trace("WheelerMarker: In menu (Inv:{} Magic:{} Container:{})", inInventory, inMagic, inContainer);

				// Get the InventoryEntryData from StandardItemData
				auto objDesc = a_this->objDesc;
				if (!objDesc) {
					logger::trace("WheelerMarker: objDesc is null");
					return originalName;
				}

				// Get the form from InventoryEntryData->object
				auto boundObj = objDesc->object;
				if (!boundObj) {
					logger::trace("WheelerMarker: boundObj is null");
					return originalName;
				}

				logger::trace("WheelerMarker: Checking item: {} (FormID: {:08X})", originalName, boundObj->GetFormID());

				// Get uniqueID if this item has one
				uint16_t uniqueID = 0;
				if (objDesc->extraLists && !objDesc->extraLists->empty()) {
					// Check the first extralist for uniqueID
					auto xList = objDesc->extraLists->front();
					if (xList) {
						auto xUniqueID = xList->GetByType<RE::ExtraUniqueID>();
						if (xUniqueID) {
							uniqueID = xUniqueID->uniqueID;
							logger::trace("WheelerMarker: Item has uniqueID: {}", uniqueID);
						}
					}
				}

				// Check if item is in Wheeler
				bool inWheeler = Wheeler::IsItemInWheels(boundObj, uniqueID);

				logger::trace("WheelerMarker: Item {} in Wheeler: {}", originalName, inWheeler);

				if (!inWheeler) {
					return originalName;
				}

				// Create modified name with star
				// Use thread_local static to avoid repeated allocations
				thread_local static std::string modifiedName;
				modifiedName = originalName;
				modifiedName += " ****";

				logger::info("WheelerMarker: Adding star to item: {} -> {}", originalName, modifiedName);

				return modifiedName.c_str();
			}

			using GetName_t = decltype(&RE::StandardItemData::GetName);
			static inline REL::Relocation<GetName_t> _GetName;
		};
	}

	void Install()
	{
		// The trampoline is allocated once in main.cpp for every hook of this plugin.

		OnChangePlayerInventory::Install();
		OnInputEventDispatch::Install();
		//WheelerInventoryMarker::Install();  // NEW: Install Wheeler marker hook
		//OnCameraUpdate::Install(); // hooking camera is a terrible idea

		logger::info("Installed all hooks");
	}
}
