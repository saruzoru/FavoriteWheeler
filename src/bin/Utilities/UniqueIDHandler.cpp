// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "UniqueIDHandler.h"
#include "Utils.h"

inline static RE::ExtraDataList* InitExtraDataList(RE::ExtraDataList* a_list)
{
	using func_t = RE::ExtraDataList* (*)(RE::ExtraDataList*);
	// ExtraDataList constructor: the pair CommonLibSSE-NG uses in ExtraDataList::ExtraDataList().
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
			//过滤非武器或非护甲
			auto ft = entryData.get()->GetObject()->GetFormType();
			if (ft != RE::FormType::Armor && ft != RE::FormType::Weapon) {
				continue;
			}

			//处理 ExtraDataLists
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
#endif  // !UNICODE
						}
					}
				}
			}

			//如果还有未处理的数量，移除这些物品
			RE::ExtraDataList* xList = nullptr;// extra data list to be added
			while (rawCount-- > 0) {
				// workaround: directly adding the extradatalist doesn't work. instead we remove the item with the removal target
				// set to pc, and the hook on addItem will append the extraDatalist.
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
		// The game constructs the list in memory from its own heap. 0x20 bytes covers every runtime
		// (0x18 on SE 1.5.97, 0x20 since AE 1.6.629).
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
