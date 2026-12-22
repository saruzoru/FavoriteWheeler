// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "imgui.h"
#include "nlohmann/json.hpp"
#include <mutex>
#include <shared_mutex>

#include "Wheel.h"
#include "bin/Config.h"
class Wheeler
{
public:

	static inline float _originalTimeScale = 1.0f;
	static void Init()
	{
		_wheels.emplace_back(std::make_unique<Wheel>());
	}

	static void ForceResetTimeScale();

	static void Update(float a_deltaTime);

	static void Clear();

	static void UpdateCursorPosMouse(float a_deltaX, float a_deltaY);
	static void UpdateCursorPosGamepad(float a_x, float a_y);

	static void ToggleWheeler();
	static void ToggleWheelIfInInventory();
	static void ToggleWheelIfNotInInventory();

	static void CloseWheelerIfOpenedLongEnough();
	static void CloseWheelerIfOpenedLongEnoughIfInInventory();
	static void CloseWheelerIfOpenedLongEnoughIfNotInInventory();

	static void TryOpenWheeler();
	static void TryCloseWheeler();

	static void OpenWheeler();
	static void CloseWheeler();

	static void NextWheel();
	static void PrevWheel();
	static void PrevItemInEntry();
	static void NextItemInEntry();

	static bool GetCursorAngleRadian(float& r_ret);

	static bool OffsetCamera(RE::TESCamera* a_this) = delete;

	static void ActivateHoveredEntrySecondary();

	static void ActivateHoveredEntryPrimary();

	static void ActivateHoveredEntrySpecial();

	static void AddEmptyEntryToCurrentWheel();

	static void AddWheel();

	static void PushWheel();

	static void DeleteCurrentWheel();

	static void MoveEntryForwardInCurrentWheel();

	static void MoveEntryBackInCurrentWheel();

	static void MoveWheelForward();

	static void MoveWheelBack();

	static int GetActiveWheelIndex();
	static void SetActiveWheelIndex(int a_index);

	static bool IsWheelerOpen();
	static bool IsInEditMode();

	static void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);
	static void SerializeIntoJsonObj(nlohmann::json& a_json);

	static void SetupDefaultWheels();

	static bool ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);
	static bool RemoveItemFromWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);
	static std::vector<std::unique_ptr<Wheel>>& GetWheels() { return _wheels; }

	enum class WheelState
	{
		KOpened,
		KClosed,
		KOpening,
		KClosing
	};
	static inline WheelState _state = WheelState::KClosed;

	static inline bool _editMode = false;

	static inline const char* _wheelWindowID = "##Wheeler";

	static inline ImVec2 _cursorPos = { 0, 0 };

	static ImVec2 getWheelCenter();

	static inline std::vector<std::unique_ptr<Wheel>> _wheels;
	static inline int _activeWheelIdx = 0;

	static inline float _openTimer = 0;
	static inline float _closeTimer = 0;

	static inline std::shared_mutex _wheelDataLock;

	static bool shouldBeInEditMode(RE::UI* a_ui);

	static void hideEditModeVanillaMenus(RE::UI* a_ui);
	static void showEditModeVanillaMenus(RE::UI* a_ui);

	static void enterEditMode();
	static void exitEditMode();

	static float getCursorRadiusMax();

	static bool RemoveItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);
	static bool IsItemInWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID = 0);

	static void SetNeedsFavoritesSync(bool a_needs);
	static inline bool _needsFavoritesSync = false;

	static void SetFavoritesCheckPending() { _favoritesCheckPending = true; }
	static inline bool _favoritesCheckPending = false;

	static void applyTimeEffect();
	static void removeTimeEffect();
	static inline bool _gamePaused = false;
	static inline float _appliedTimeScale = 1.0f;
	static inline bool _blurApplied = false;
	static bool IsGamePausedByWheel() { return _gamePaused; }

	static bool IsInBeastMode() { return _beastMode; }
	static inline bool _beastMode = false;
	static inline std::vector<std::unique_ptr<Wheel>> _humanWheels;
	static inline int _humanActiveWheelIdx = 0;
	static inline std::vector<RE::FormID> _beastWheelForms;

	static void prepareWheelsForOpen();

	static void buildBeastWheels(const std::vector<RE::TESForm*>& a_forms);

	static void CleanupEmptyWheels();

	static bool SmartAddItem(std::shared_ptr<WheelItem> item);

	static void RemoveEmptySlots();

	static bool SmartAddItem(std::shared_ptr<WheelItem> item, bool useCategoryWheels = true);

	struct DefaultWheelConfig
	{
		int numWheels = 4;
		int entriesPerWheel = 4;
		bool allowEmpty = true;

		int minWheels = 1;
		int minEntries = 0;
		int maxWheels = 10;
		int maxEntries = 200;
	};

	static DefaultWheelConfig GetDefaultConfig();

	static bool SetDefaultConfig(const DefaultWheelConfig& config);

	static bool ValidateWheelsState(bool requireMinimumSetup = true);

	static bool EnsureWheelsInitialized();

	static bool ValidateWheelIntegrity();

	static bool MatchesDefaultSetup();

	static inline bool _wheelsInitialized = false;
	static inline std::mutex _initMutex;
	static inline DefaultWheelConfig _defaultConfig;
};
