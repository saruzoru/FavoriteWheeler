// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "WheelEntry.h"
#include "nlohmann/json.hpp"
#include <shared_mutex>

class Wheel
{
public:
	Wheel();
	~Wheel();

	void Draw(ImVec2 a_wheelCenter, float a_cursorAngle, bool a_cursorCentered, RE::TESObjectREFR::InventoryItemMap& a_imap,
		DrawArgs a_drawArgs);

	void Clear();
	bool IsEmpty();

	void PushEntry(std::unique_ptr<WheelEntry> a_entry);
	void PushEmptyEntry();

	void PrevItemInHoveredEntry();
	void NextItemInHoveredEntry();

	void ResetAnimation();

	/// <summary>
	/// Activate the entry using a primary input(mouse left click / controller right trigger), which either activates
	/// the currently active item in the entry, or, under edit mode, adds a new item to the entry(if applicable).
	/// </summary>
	void ActivateHoveredEntryPrimary(bool a_editMode);

	/// <summary>
	/// Activate the entry using a secondary input(mouse right click / controller left trigger), which either deletes
	/// an item in the entry, or the whole entry when it's empty.
	/// </summary>
	/// <param name="a_editMode">Whether we're in edit mode, which prompts us to deletion.</param>
	void ActivateHoveredEntrySecondary(bool a_editMode);

	void ActivateHoveredEntrySpecial(bool a_editMode);
	void SetHoveredEntryIndex(int a_index);

	void MoveHoveredEntryForward();
	void MoveHoveredEntryBack();

	void SerializeIntoJsonObj(nlohmann::json& a_json);
	static std::unique_ptr<Wheel> SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);

	int GetNumEntries();

	bool ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);
	bool RemoveItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);
	WheelEntry* GetEntry(int index);
	/// <summary>
	/// Check if this wheel contains a specific item
	/// </summary>
	/// <param name="a_form">The form to check</param>
	/// <param name="a_uniqueID">UniqueID for weapons/armor, 0 for other items</param>
	/// <returns>True if item is found in any entry in this wheel</returns>
	bool ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID) const;


	/// <summary>
	/// Check if the wheel has reached its maximum capacity
	/// </summary>
	/// <returns>True if wheel is at max entries (based on config), false otherwise</returns>
	bool IsFull();

	/// <summary>
	/// Check if an entry can be added to this wheel
	/// </summary>
	/// <returns>True if another entry can be added</returns>
	bool CanAddEntry();

	/// <summary>
	/// Remove empty entries (slots with no items) from this wheel
	/// </summary>
	void RemoveEmptyEntries();

private:
	std::vector<std::unique_ptr<WheelEntry>> _entries = {};
	std::shared_mutex _lock;

	// currently active item, will be highlighted. Gets reset every time wheel reopens.
	int _hoveredEntryIdx = -1;
};
