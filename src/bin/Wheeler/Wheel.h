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

	void ActivateHoveredEntryPrimary(bool a_editMode);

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

	bool ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID) const;

	bool IsFull();

	bool CanAddEntry();

	void RemoveEmptyEntries();

private:
	std::vector<std::unique_ptr<WheelEntry>> _entries = {};
	std::shared_mutex _lock;

	int _hoveredEntryIdx = -1;
};
