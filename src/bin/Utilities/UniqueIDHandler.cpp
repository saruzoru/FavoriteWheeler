// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "UniqueIDHandler.h"
#include "Utils.h"

inline static RE::ExtraDataList* InitExtraDataList(RE::ExtraDataList* a_list)
{
	using func_t = RE::ExtraDataList* (*)(RE::ExtraDataList*);

	REL::Relocation<func_t> func{ RELOCATION_ID(11437, 11583) };
	return func(a_list);
}

void UniqueIDHandler::EnsureXListUniquenessInPcInventory()
{
	try {
		auto pc = RE::PlayerCharacter::GetSingleton();
		if (!pc) {
			return;
		}
		auto inv = pc->GetInventory();
		for (auto& [boundObj, data] : inv) {
			auto rawCount = data.first;
			auto& entryData = data.second;

			#undef GetObject

			auto ft = entryData.get()->GetObject()->GetFormType();
			if (ft != RE::FormType::Armor && ft != RE::FormType::Weapon) {
				continue;
			}

			if (entryData->extraLists) {
				for (auto& xList : *entryData->extraLists) {
					if (xList) {
						auto count = xList->GetCount();
						rawCount -= count;
						try {
							EnsureXListUniqueness(xList);
						} catch (std::exception& exception) {
							logger::error("Error occured when ensuring extraDataList uniqueness: {}, item: {}",
								exception.what(), entryData->GetObject() ? entryData->GetObject()->GetName() : "unknown");
#ifdef UNICODE
#	define GetObject GetObjectW
#else
#	define GetObject GetObjectA
#endif
						}
					}
				}
			}

			RE::ExtraDataList* xList = nullptr;
			while (rawCount-- > 0) {
				pc->RemoveItem(boundObj, 1, RE::ITEM_REMOVE_REASON::kStoreInContainer, xList, pc);
			}
		}
	} catch (std::exception& exception) {
		logger::error("Error occured when scanning player inventory extraDataList: {}", exception.what());
	}
}

void UniqueIDHandler::EnsureXListUniqueness(RE::ExtraDataList*& a_extraList)
{
	auto pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return;
	}
	auto invChanges = pc->GetInventoryChanges();
	if (!invChanges) {
		return;
	}

	if (a_extraList == nullptr) {
		void* memory = RE::malloc(0x20);
		if (!memory) {
			return;
		}
		std::memset(memory, 0, 0x20);
		a_extraList = InitExtraDataList(static_cast<RE::ExtraDataList*>(memory));
		if (!a_extraList) {
			a_extraList = static_cast<RE::ExtraDataList*>(memory);
		}
	}

	if (!a_extraList->HasType(RE::ExtraDataType::kUniqueID)) {
		uint16_t nextID = invChanges->GetNextUniqueID();
		auto xID = new RE::ExtraUniqueID(0x14, nextID);
		a_extraList->Add(xID);
	}
}
