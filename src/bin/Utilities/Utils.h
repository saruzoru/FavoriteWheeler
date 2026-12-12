// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <unordered_map>
#include <PCH.h>
#include "imgui.h"
namespace Utils
{
	namespace Slot
	{
		RE::BGSEquipSlot* GetLeftHandSlot();
		RE::BGSEquipSlot* GetVoiceSlot();
		RE::BGSEquipSlot* GetRightHandSlot();
		void CleanSlot(RE::PlayerCharacter* a_pc, RE::BGSEquipSlot* a_slot);
		void UnEquipSpell(RE::PlayerCharacter* pc, RE::SpellItem* spell, int hand);
		void UnEquipShout(RE::PlayerCharacter* pc, RE::TESShout* shout);
	}

	namespace Time
	{
		float GGTM();
		void SGTM(float a_in);
	}

	namespace Magic
	{

		void GetMagicItemDescription(RE::MagicItem* a_magicItem, std::string& a_buf);
	}

	namespace Inventory
	{
		std::pair<RE::EnchantmentItem*, float> GetEntryEnchantAndHealth(const std::unique_ptr<RE::InventoryEntryData>& a_invEntry);

		void GetEntryExtraDataLists(std::vector<RE::ExtraDataList*>& r_ret, const std::unique_ptr<RE::InventoryEntryData>& a_invEntry);
		
		enum class Hand
		{
			Left,
			Right,
			Both,
			None
		};
		Hand GetWeaponEquippedHand(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, uint32_t a_uniqueID, bool itemClean = false);

		RE::InventoryEntryData* GetSelectedItemIninventory(RE::InventoryMenu* a_invMenu);
		RE::TESForm* GetSelectedFormInMagicMenu(RE::MagicMenu* a_magMen);

	}

	namespace Color
	{
		inline void MultAlpha(ImU32& a_u32, double a_mult)
		{
			a_u32 = (a_u32 & 0x00FFFFFF) | (static_cast<ImU32>(static_cast<double>(a_u32 >> 24) * a_mult) << 24);
		}
	};

	namespace Math
	{
		const RE::NiPoint3 HORIZONTAL_AXIS = { 0.0f, 0.0f, 1.0f }; 
		const RE::NiPoint3 VERTICAL_AXIS = { 1.0f, 0.0f, 0.0f };

		RE::NiMatrix3 MatrixFromAxisAngle(float theta, const RE::NiPoint3& axis = HORIZONTAL_AXIS);
	}

	namespace Text
	{
		/// Shortens a_text to a_maxChars characters (UTF-8 aware) and appends "...". A trailing count such as
		/// " (12)" is kept. Returns false, leaving r_out alone, when the text already fits.
		bool Shorten(const char* a_text, uint32_t a_maxChars, std::string& r_out);

		/// Breaks a_text into at most a_maxLines lines of at most a_maxChars characters (UTF-8 aware), at spaces
		/// where it can. What does not fit ends in "...". A trailing count such as " (12)" stays on the last line.
		void Wrap(const char* a_text, uint32_t a_maxChars, uint32_t a_maxLines, std::vector<std::string>& r_lines);
	}

	void NotificationMessage(std::string a_message);

}
