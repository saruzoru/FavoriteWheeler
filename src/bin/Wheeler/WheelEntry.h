// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <shared_mutex>
#include "nlohmann/json.hpp"
#include "imgui.h"

#include "bin/Animation/TimeInterpolator/TimeFloatInterpolator.h"
#include "bin/Animation/TimeBounceInterpolator.h"
class WheelItem;
class WheelEntry
{
public:
	WheelEntry();
	~WheelEntry();

	void UpdateAnimation(
		RE::TESObjectREFR::InventoryItemMap& imap,
		float innerSpacingRad,
		float entryInnerAngleMin, float entryInnerAngleMax,
		float entryOuterAngleMin, float entryOuterAngleMax, bool hovered);

	void DrawBackGround(const ImVec2 wheelCenter, const ImVec2 entryCenter, float innerSpacing,
		float entryInnerAngleMin, float entryInnerAngleMax,
		float entryOuterAngleMin, float entryOuterAngleMax,
		bool hovered, int numArcSegments, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawARGS);

	void DrawSlotAndHighlight(ImVec2 a_wheelCenter, ImVec2 a_entryCenter, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs);

	const float GetRadiusMod();

	void DrawControlPrompt(ImVec2 a_center, DrawArgs a_drawArgs);

	bool IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv);
	bool IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv);

	void ActivateItemSecondary(bool editMode = false);

	void ActivateItemPrimary(bool editMode = false);

	void ActivateItemSpecial(bool editMode = false);

	void PrevItem();
	void NextItem();
	void PushItem(std::shared_ptr<WheelItem> item);

	int GetSelectedItemIndex();
	void SetSelectedItem(int a_selected);

	bool IsEmpty();
	int GetNumItems();

    void SerializeIntoJsonObj(nlohmann::json& a_json);
	static std::unique_ptr<WheelEntry> SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);

	void ResetAnimation();

	bool ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	bool RemoveItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

private:
	void drawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs);
	void drawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs);

	bool _prevHovered = false;
	int _selectedItem = -1;

	std::shared_mutex _lock;
	std::vector<std::shared_ptr<WheelItem>> _items;

	TimeFloatInterpolator _arcRadiusIncInterpolator;
	TimeFloatInterpolator _arcInnerAngleIncInterpolator;
	TimeFloatInterpolator _arcOuterAngleIncInterpolator;
	TimeBounceInterpolator _arcRadiusBounceInterpolator = TimeBounceInterpolator(0);
};
