// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "Utils.h"
namespace Utils
{
	namespace Slot
	{
		// Equip slots come from the game's default objects (CommonLibSSE-NG), not from game functions.
#pragma push_macro("GetObject")
#undef GetObject
		static RE::BGSEquipSlot* GetDefaultSlot(RE::DEFAULT_OBJECT a_object, RE::FormID a_vanillaForm)
		{
			auto* dom = RE::BGSDefaultObjectManager::GetSingleton();
			auto* slot = dom ? dom->GetObject<RE::BGSEquipSlot>(a_object) : nullptr;
			// Same record by its Skyrim.esm form ID when the default object does not resolve.
			return slot ? slot : RE::TESForm::LookupByID<RE::BGSEquipSlot>(a_vanillaForm);
		}
#pragma pop_macro("GetObject")

		RE::BGSEquipSlot* GetLeftHandSlot()
		{
			return GetDefaultSlot(RE::DEFAULT_OBJECT::kLeftHandEquip, 0x00013F43);
		}

		RE::BGSEquipSlot* GetVoiceSlot()
		{
			return GetDefaultSlot(RE::DEFAULT_OBJECT::kVoiceEquip, 0x00025BEE);
		}

		RE::BGSEquipSlot* GetRightHandSlot()
		{
			return GetDefaultSlot(RE::DEFAULT_OBJECT::kRightHandEquip, 0x00013F42);
		}

		void CleanSlot(RE::PlayerCharacter* a_pc, RE::BGSEquipSlot* a_slot)
		{
			RE::ActorEquipManager* aem = RE::ActorEquipManager::GetSingleton();
			if (!aem) {
				return;
			}
			auto* dummy = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x00020163);
			if (!dummy || !a_slot) {
				return;
			}
			//sound false, queue false, force true
			aem->EquipObject(a_pc, dummy, nullptr, 1, a_slot, false, true, false);
			aem->UnequipObject(a_pc, dummy, nullptr, 1, a_slot, false, true, false);
		}

		void UnEquipSpell(RE::PlayerCharacter* pc, RE::SpellItem* spell, int hand)
		{
			auto aeMan = RE::ActorEquipManager::GetSingleton();
			if (!aeMan || !pc || !spell) {
				return;
			}

			//
			using func_t = void (RE::ActorEquipManager::*)(RE::Actor*, RE::SpellItem*, int);

			// UNVERIFIED on SE and VR. Do not resolve the legacy pair on VR.
			if (REL::Module::IsVR()) return;
			// ActorEquipManager::UnequipSpell. Pair from the original Wheeler (released for SE and AE); not in CommonLibSSE-NG.
			REL::Relocation<func_t> func{ RELOCATION_ID(37947, 38903) };

		
			return func(aeMan, pc, spell, hand);
		}

		void UnEquipShout(RE::PlayerCharacter* pc, RE::TESShout* shout)
		{
			auto aeMan = RE::ActorEquipManager::GetSingleton();
			if (!aeMan || !pc || !shout) {
				return;
			}

			using func_t = void (RE::ActorEquipManager::*)(RE::Actor*, RE::TESShout*);
			// UNVERIFIED on SE and VR. Do not resolve the legacy pair on VR.
			if (REL::Module::IsVR()) return;
			// ActorEquipManager::UnequipShout. Pair from the original Wheeler (released for SE and AE); not in CommonLibSSE-NG.
			REL::Relocation<func_t> func{ RELOCATION_ID(37948, 38904) };

			return func(aeMan, pc, shout);
		}


	}

	namespace Time
	{
		// Global time multiplier target: the same variable as CommonLibSSE-NG's BSTimer::QGlobalTimeMultiplierTarget().
		static float* GlobalTimeMultiplier()
		{
			static REL::Relocation<float*> value{ RELOCATION_ID(511883, 388443) };
			return value.get();
		}

		float GGTM()
		{
			return *GlobalTimeMultiplier();
		}
		void SGTM(float a_in)
		{
			*GlobalTimeMultiplier() = a_in;
		}
	}

	namespace Inventory
	{
		std::pair<RE::EnchantmentItem*, float> GetEntryEnchantAndHealth(const std::unique_ptr<RE::InventoryEntryData>& a_invEntry)
		{
			std::pair<RE::EnchantmentItem*, float> ret = { nullptr, -1.f };
			if (a_invEntry->extraLists == nullptr) {
				return ret;
			}
			bool foundEnchant = false, foundHealth = false;
			for (RE::ExtraDataList* extraDataList : *a_invEntry->extraLists) {
				if (extraDataList == nullptr) {
					continue;
				}
				if (extraDataList->HasType(RE::ExtraDataType::kEnchantment)) {
					auto Xench = extraDataList->GetByType<RE::ExtraEnchantment>();
					if (Xench != nullptr) {
						ret.first = Xench->enchantment;
						foundEnchant = true;
						if (foundHealth) {
							return ret;
						}
					}
				}
				if (extraDataList->HasType(RE::ExtraDataType::kHealth)) {
					auto Xhealth = extraDataList->GetByType<RE::ExtraHealth>();
					if (Xhealth != nullptr) {
						ret.second = Xhealth->health;
						foundHealth = true;
						if (foundEnchant) {
							return ret;
						}
					}
				}
			}
			return ret;
		}

		/// <summary>
		/// Gets all extradatalists of one inventory entry. 
		/// Inventory entries in Skyrim is designed as follows:
		/// Each entry has its base information stored directly in its form. However, once the entry is modified
		/// by player(e.g. smithing, enchanting, poisoning), the item the entry is associated with gains an ExtraData.
		/// The trick is that items of the same form(for example, 2 iron swords), albeit their different tempering/enchants,
		///  are stored in the same InventoryEntryData. Their modifications are in turn stored in 2 extradatlists of the given entry.
		/// </summary>
		void GetEntryExtraDataLists(std::vector<RE::ExtraDataList*>& r_ret, const std::unique_ptr<RE::InventoryEntryData>& a_invEntry)
		{
			if (a_invEntry->extraLists == nullptr) {
				return;
			}
			for (RE::ExtraDataList* extraDataList : *a_invEntry->extraLists) {
				if (extraDataList == nullptr) {
					continue;
				}
				r_ret.push_back(extraDataList);
			}
		}

		uint16_t GetNextUniqueID()
		{
			auto pc = RE::PlayerCharacter::GetSingleton();
			if (!pc) {
				return 0;
			}
			auto invc = pc->GetInventoryChanges();
			if (!invc) {
				return 0;
			}
			return invc->GetNextUniqueID();
		}

		RE::ExtraHealth GetExtraHealth(RE::ExtraDataList* a_list)
		{
			return *a_list->GetByType<RE::ExtraHealth>();
		}
		RE::ExtraEnchantment GetExtraEnchant(RE::ExtraDataList* a_list)
		{
			return *a_list->GetByType<RE::ExtraEnchantment>();
		}
		RE::ExtraPoison GetExtraPoison(RE::ExtraDataList* a_list)
		{
			return *a_list->GetByType<RE::ExtraPoison>();
		}

		Hand GetWeaponEquippedHand(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, uint32_t a_uniqueID, bool itemClean)
		{
			if (!a_actor) {
				return Hand::None;
			}
			bool lhsEquipped = false, rhsEquipped = false;
			bool lhsEquippedBase = false, rhsEquippedBase = false;
			RE::InventoryEntryData* lhs = a_actor->GetEquippedEntryData(true);

			#undef GetObject
			if (lhs && lhs->GetObject() && lhs->GetObject()->GetFormID() == a_weapon->GetFormID()) {
				if (lhs->extraLists) {
					for (auto* extraList : *lhs->extraLists) {
						if (!extraList->HasType(RE::ExtraDataType::kEnchantment) 
							&& !extraList->HasType(RE::ExtraDataType::kHealth) 
							&& !extraList->HasType(RE::ExtraDataType::kPoison)
							) {
							lhsEquippedBase = true;
						}
						if (extraList->HasType(RE::ExtraDataType::kUniqueID) && extraList->GetByType<RE::ExtraUniqueID>()->uniqueID == a_uniqueID) {
							lhsEquipped = true;
							break;
						}
					}
				}
			}
			auto rhs = a_actor->GetEquippedEntryData(false);
			if (rhs && rhs->GetObject() && rhs->GetObject()->GetFormID() == a_weapon->GetFormID()) {
#ifdef UNICODE /*take windows def back*/
#	define GetObject GetObjectW
#else
#	define GetObject GetObjectA
#endif  // !UNICODE
				if (rhs->extraLists) {
					for (auto* extraList : *rhs->extraLists) {
						if (!extraList->HasType(RE::ExtraDataType::kEnchantment) 
							&& !extraList->HasType(RE::ExtraDataType::kHealth) 
							&& !extraList->HasType(RE::ExtraDataType::kPoison)) {
							rhsEquippedBase = true;
						}
						if (extraList->HasType(RE::ExtraDataType::kUniqueID) && extraList->GetByType<RE::ExtraUniqueID>()->uniqueID == a_uniqueID) {
							rhsEquipped = true;
							break;
						}
					}
				}
			}
			if (itemClean) {
				if (lhsEquippedBase && rhsEquippedBase) {
					return Hand::Both;
				} else if (lhsEquippedBase) {
					return Hand::Left;
				} else if (rhsEquippedBase) {
					return Hand::Right;
				}
			}
			if (lhsEquipped && rhsEquipped) {
				return Hand::Both;
			} else if (lhsEquipped) {
				return Hand::Left;
			} else if (rhsEquipped) {
				return Hand::Right;
			}
			return Hand::None;
		}
		RE::InventoryEntryData* GetSelectedItemIninventory(RE::InventoryMenu* a_invMenu)
		{
			if (!a_invMenu) {
				return nullptr;
			}
			RE::ItemList* il = a_invMenu->GetRuntimeData().itemList;
			if (!il) {
				return nullptr;
			}
			RE::ItemList::Item* selectedItem = il->GetSelectedItem();
			if (!selectedItem) {
				return nullptr;
			}
			RE::InventoryEntryData* invEntry = selectedItem->data.objDesc;
			return invEntry;
		}
		RE::TESForm* GetSelectedFormInMagicMenu(RE::MagicMenu* a_magMen)
		{
			if (a_magMen) {
				RE::GFxValue result;
				a_magMen->uiMovie->GetVariable(&result, "_root.Menu_mc.inventoryLists.itemList.selectedEntry.formId");
				if (result.GetType() == RE::GFxValue::ValueType::kNumber) {
					RE::FormID formID = static_cast<std::uint32_t>(result.GetNumber());
					return RE::TESForm::LookupByID(formID);
				}
			}
			return nullptr;
		}
	}
	void NotificationMessage(std::string a_message)
	{
		RE::SendHUDMessage::ShowHUDMessage(a_message.c_str());
	}
}

static void stripMagicItemDescriptionFormatCode(std::string& a_description)
{
	if (a_description.empty()) {
		return;
	}
	while (true) {
		size_t bracketLhs = a_description.find_first_of('<');
		if (bracketLhs == std::string::npos) {
			break; // gtfo, no more format codes
		}
		// found '<', now to find '>'
		size_t bracketRhs = a_description.find_first_of('>');
		if (bracketRhs == std::string::npos) {
			break; // shouldn't happen, an opening bracket without a closing one
		}
		size_t bracketSize = bracketRhs - bracketLhs + 1;
		a_description.erase(bracketLhs, bracketSize); // get rid of bracket.
	}

}

/// <summary>
/// Get the description of the magic item without html formatting.
/// </summary>
void Utils::Magic::GetMagicItemDescription(RE::MagicItem* a_magicItem, std::string& a_buf)
{
	if (!a_magicItem) {
		a_buf.clear();
		return;
	}
	RE::BSString buf;
	RE::MagicSystem::GetMagicItemDescription(buf, a_magicItem, "", "");
	a_buf = buf.c_str() ? buf.c_str() : "";
	stripMagicItemDescriptionFormatCode(a_buf);
}

bool Utils::Text::Shorten(const char* a_text, uint32_t a_maxChars, std::string& r_out)
{
	if (!a_text || a_maxChars == 0) {
		return false;
	}
	const std::string_view full(a_text);

	// keep a trailing item count such as " (12)"
	std::string_view name = full;
	std::string_view suffix;
	if (full.size() >= 4 && full.back() == ')') {
		const size_t open = full.rfind(" (");
		if (open != std::string_view::npos && open > 0) {
			bool digits = open + 2 < full.size() - 1;
			for (size_t i = open + 2; i + 1 < full.size(); i++) {
				if (full[i] < '0' || full[i] > '9') {
					digits = false;
					break;
				}
			}
			if (digits) {
				name = full.substr(0, open);
				suffix = full.substr(open);
			}
		}
	}

	// walk UTF-8 code points; a byte that is not 10xxxxxx starts a new character
	size_t chars = 0;
	size_t cut = name.size();
	for (size_t i = 0; i < name.size(); i++) {
		if ((static_cast<unsigned char>(name[i]) & 0xC0) != 0x80) {
			if (chars == a_maxChars) {
				cut = i;
				chars++;
				break;
			}
			chars++;
		}
	}
	if (chars <= a_maxChars) {
		return false;  // fits
	}
	while (cut > 0 && name[cut - 1] == ' ') {
		cut--;
	}
	r_out.assign(name.substr(0, cut));
	r_out += "...";
	r_out += suffix;
	return true;
}

void Utils::Text::Wrap(const char* a_text, uint32_t a_maxChars, uint32_t a_maxLines, std::vector<std::string>& r_lines)
{
	r_lines.clear();
	if (!a_text) {
		return;
	}
	const std::string_view full(a_text);
	if (a_maxChars == 0 || a_maxLines == 0) {
		r_lines.emplace_back(full);
		return;
	}

	// keep a trailing item count such as " (12)" (same rule as Shorten)
	std::string_view name = full;
	std::string_view suffix;
	if (full.size() >= 4 && full.back() == ')') {
		const size_t open = full.rfind(" (");
		if (open != std::string_view::npos && open > 0) {
			bool digits = open + 2 < full.size() - 1;
			for (size_t i = open + 2; i + 1 < full.size(); i++) {
				if (full[i] < '0' || full[i] > '9') {
					digits = false;
					break;
				}
			}
			if (digits) {
				name = full.substr(0, open);
				suffix = full.substr(open);
			}
		}
	}

	// a byte that is not 10xxxxxx starts a new character
	const auto charCount = [](std::string_view a_view) {
		size_t count = 0;
		for (const char c : a_view) {
			if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) {
				count++;
			}
		}
		return count;
	};
	// byte length of the first a_chars characters
	const auto bytesOf = [](std::string_view a_view, size_t a_chars) {
		size_t count = 0;
		for (size_t i = 0; i < a_view.size(); i++) {
			if ((static_cast<unsigned char>(a_view[i]) & 0xC0) != 0x80) {
				if (count == a_chars) {
					return i;
				}
				count++;
			}
		}
		return a_view.size();
	};

	std::vector<std::string> lines;
	std::string current;
	size_t pos = 0;
	while (pos < name.size()) {
		while (pos < name.size() && name[pos] == ' ') {
			pos++;
		}
		size_t end = name.find(' ', pos);
		if (end == std::string_view::npos) {
			end = name.size();
		}
		std::string_view word = name.substr(pos, end - pos);
		pos = end;
		if (word.empty()) {
			continue;
		}
		if (!current.empty()) {
			if (charCount(current) + 1 + charCount(word) <= a_maxChars) {
				current += ' ';
				current += word;
				continue;
			}
			lines.push_back(std::move(current));
			current.clear();
		}
		// a word longer than a line is cut into line-sized pieces
		while (charCount(word) > a_maxChars) {
			const size_t bytes = bytesOf(word, a_maxChars);
			lines.emplace_back(word.substr(0, bytes));
			word.remove_prefix(bytes);
		}
		current.assign(word);
	}
	if (!current.empty()) {
		lines.push_back(std::move(current));
	}
	if (lines.empty()) {
		r_lines.emplace_back(full);
		return;
	}
	if (lines.size() > a_maxLines) {
		lines.resize(a_maxLines);
		lines.back() += "...";
	}
	lines.back() += suffix;
	r_lines = std::move(lines);
}

RE::NiMatrix3 Utils::Math::MatrixFromAxisAngle(float theta, const RE::NiPoint3& axis)
{
	RE::NiPoint3 a = axis;
	float cosTheta = cosf(theta);
	float sinTheta = sinf(theta);
	RE::NiMatrix3 result;

	result.entry[0][0] = cosTheta + a.x * a.x * (1 - cosTheta);
	result.entry[0][1] = a.x * a.y * (1 - cosTheta) - a.z * sinTheta;
	result.entry[0][2] = a.x * a.z * (1 - cosTheta) + a.y * sinTheta;

	result.entry[1][0] = a.y * a.x * (1 - cosTheta) + a.z * sinTheta;
	result.entry[1][1] = cosTheta + a.y * a.y * (1 - cosTheta);
	result.entry[1][2] = a.y * a.z * (1 - cosTheta) - a.x * sinTheta;

	result.entry[2][0] = a.z * a.x * (1 - cosTheta) - a.y * sinTheta;
	result.entry[2][1] = a.z * a.y * (1 - cosTheta) + a.x * sinTheta;
	result.entry[2][2] = cosTheta + a.z * a.z * (1 - cosTheta);

	return result;
}
