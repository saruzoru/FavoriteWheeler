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

	// Track the original time scale before we modified it
	static inline float _originalTimeScale = 1.0f; 
	static void Init()
	{
		// insert an empty wheel
		_wheels.emplace_back(std::make_unique<Wheel>());
	}


	static void ForceResetTimeScale();
	
	/// <summary>
	/// Update wheeler, calling draw function etc...
	/// This function can only be invoked by the renderer.
	/// </summary>
	static void Update(float a_deltaTime);

	/// <summary>
	/// Resets everything, freeing wheels and their memebers in the hierarchy.
	/// must be called prior to reloading the wheels.
	/// </summary>
	static void Clear();

	static void UpdateCursorPosMouse(float a_deltaX, float a_deltaY);
	static void UpdateCursorPosGamepad(float a_x, float a_y);

	static void ToggleWheeler();
	static void ToggleWheelIfInInventory();
	static void ToggleWheelIfNotInInventory();

	/// <summary>
	/// Close the current wheel, if it's been opened long enough(more than 0.2 seconds).
	/// This collaborates with `Controls` that invokes this function when the user releases the wheel toggle key.
	/// Correct usage of this function and ToggleWheeler() ensures the following behavior:
	/// 	When the user presses down the toggle key for the first time, wheeler opens.
	///		If the user immediately releases the key, wheeler stays open, until the user presses the toggle key again.
	///		If the user keeps pressing the toggle key for a while and then releases the key, wheeler automatically closes.
	/// This allows the toggle key to simultaneously act as a press-open, press-close toggle, and a hold-open, release-close button.
	/// </summary>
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

	/// <summary>
	/// Offset camera rotation with current cusor position. Returns whether a change has been made to the camera's rotation.
	/// </summary>
	static bool OffsetCamera(RE::TESCamera* a_this) = delete;

	/// <summary>
	/// Activate the currently active entry with secondary (left) input, which corresponds to right mouse click or left controller trigger.
	/// If we're in edit mode:
	///  - the function first checks if there's any entry left. If not, the function calls DeleteCurrentWheel(), given there are more than 1 wheel present(must have at least 1 wheel on stack).
	///  - if there's some entry left, the function calls the current wheel's ActivateItemSecondary(), which handles deletion of entry items, or the entry via subsequent calls.
	/// If we're not in edit mode, the entry calls the current wheel's ActivateItemSecondary()
	/// </summary>
	static void ActivateHoveredEntrySecondary();

	/// <summary>
	/// Activate the currently active entry with primary (right) input, which corresponds to left mouse click or right controller trigger,
	/// The function simply invokes current entry's ActivateItemPrimary(), which either handles activation of items or addition of items, if in edit mode.
	/// </summary>
	static void ActivateHoveredEntryPrimary();

	static void ActivateHoveredEntrySpecial();

	/// <summary>
	/// Push an empty entry to the current wheel.
	/// </summary>
	static void AddEmptyEntryToCurrentWheel();

	/// <summary>
	/// Add a new empty wheel to the set of wheels.
	/// Wheel is added only if the user is in edit mode.
	/// </summary>
	static void AddWheel();

	/// <summary>
	/// Push a new empty wheel to the set of wheels.
	/// Doesn't check for edit mode.
	/// </summary>
	static void PushWheel();

	/// <summary>
	/// Delete the current wheel. The deletion may be performed if and only if the current wheel is empty, and the current wheel is not the last wheel present.
	/// The caller is responsible for checking the wheel's emptiness.
	/// </summary>
	static void DeleteCurrentWheel();

	/// <summary>
	/// Move the currently active entry forward by one in the current wheel. Only available in edit mode.
	/// </summary>
	static void MoveEntryForwardInCurrentWheel();
	/// <summary>
	/// Move the currently active entry backward by one in the current wheel. Only available in edit mode.
	/// </summary>
	static void MoveEntryBackInCurrentWheel();

	/// <summary>
	/// Move the currently active wheel forward by one in the set of wheels. Only available in edit mode.
	/// </summary>
	static void MoveWheelForward();
	/// <summary>
	/// Move the currently active wheel backward by one in the set of wheels. Only available in edit mode.
	/// </summary>
	static void MoveWheelBack();

	static int GetActiveWheelIndex();
	static void SetActiveWheelIndex(int a_index);

	static bool IsWheelerOpen();
	static bool IsInEditMode();

	static void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);
	static void SerializeIntoJsonObj(nlohmann::json& a_json);

	/// <summary>
	/// Set up 2 wheels, each with 4 empty slots.
	/// Used to create a template when a user starts a new game.
	/// </summary>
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

	static inline std::shared_mutex _wheelDataLock;  // global lock

	// Whether the wheel should enter edit mode. Edit mode toggles whenever a game inventory UI opens up.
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

	/// A menu that can change favorites was open: compare the favorites at the next open, rebuild only on a difference.
	static void SetFavoritesCheckPending() { _favoritesCheckPending = true; }
	static inline bool _favoritesCheckPending = false;

	// ---- time while the wheel is open: slowed, or paused like a menu does it ----
	static void applyTimeEffect();
	static void removeTimeEffect();
	static inline bool _gamePaused = false;
	static inline float _appliedTimeScale = 1.0f;
	static inline bool _blurApplied = false;
	static bool IsGamePausedByWheel() { return _gamePaused; }

	// ---- beast form (werewolf, werebear, Vampire Lord) ----
	// While the player is transformed the favorites wheels are set aside in _humanWheels and _wheels holds a
	// wheel of that form's shouts and powers. The favorites wheels are what goes into the save.
	static bool IsInBeastMode() { return _beastMode; }
	static inline bool _beastMode = false;
	static inline std::vector<std::unique_ptr<Wheel>> _humanWheels;
	static inline int _humanActiveWheelIdx = 0;
	static inline std::vector<RE::FormID> _beastWheelForms;  // what the beast wheel was built from

	/// Called when the wheel is about to open: picks the beast or the favorites wheels and brings them up to date.
	static void prepareWheelsForOpen();
	/// Fills _wheels with a_forms. The caller holds _wheelDataLock exclusively.
	static void buildBeastWheels(const std::vector<RE::TESForm*>& a_forms);

	/// <summary>
	/// Remove all empty wheels, ensuring at least one wheel remains
	/// Called automatically when entries are deleted
	/// </summary>
	static void CleanupEmptyWheels();

	/// <summary>
	/// Smart item addition that fills existing wheels before creating new ones
	/// Respects MaxEntriesPerWheel setting
	/// Thread-safe - caller must NOT hold _wheelDataLock
	/// </summary>
	/// <param name="item">The item to add</param>
	/// <returns>True if item was added successfully</returns>
	static bool SmartAddItem(std::shared_ptr<WheelItem> item);

	/// <summary>
	/// Remove all empty slots (entries with no items) from all wheels
	/// Called when opening Wheeler to clean up empty entries
	/// Does nothing if no wheels are present
	/// </summary>
	static void RemoveEmptySlots();
	/// <summary>
	/// Smart item addition that fills existing wheels before creating new ones
	/// Respects MaxEntriesPerWheel setting
	/// Thread-safe - caller must NOT hold _wheelDataLock
	/// </summary>
	/// <param name="item">The item to add</param>
	/// <param name="useCategoryWheels">If true, distributes items across 4 category wheels. If false, uses single wheel behavior</param>
	/// <returns>True if item was added successfully</returns>
	static bool SmartAddItem(std::shared_ptr<WheelItem> item, bool useCategoryWheels = true);

	/// <summary>
	/// Configuration for default wheel setup
	/// </summary>
	struct DefaultWheelConfig
	{
		int numWheels = 4;
		int entriesPerWheel = 4;
		bool allowEmpty = true;  // Allow wheels with 0 entries to be valid

		// Validation thresholds
		int minWheels = 1;     // Absolute minimum wheels required
		int minEntries = 0;    // Minimum entries per wheel (0 = allow empty)
		int maxWheels = 10;    // Sanity check upper bound
		int maxEntries = 200;  // Sanity check upper bound
	};

	/// <summary>
	/// Get the current default wheel configuration
	/// </summary>
	static DefaultWheelConfig GetDefaultConfig();

	/// <summary>
	/// Set a custom default wheel configuration
	/// Will be validated before accepting
	/// </summary>
	static bool SetDefaultConfig(const DefaultWheelConfig& config);

	/// <summary>
	/// Validate that wheels are in a healthy state
	/// </summary>
	/// <param name="requireMinimumSetup">If true, ensures at least default wheel count/entries</param>
	/// <returns>True if wheels are valid and usable</returns>
	static bool ValidateWheelsState(bool requireMinimumSetup = true);

	/// <summary>
	/// Ensure wheels are properly initialized, creating defaults if needed
	/// Thread-safe and idempotent
	/// </summary>
	/// <returns>True if wheels are now valid</returns>
	static bool EnsureWheelsInitialized();

	/// <summary>
	/// Deep validation that checks wheel integrity
	/// </summary>
	static bool ValidateWheelIntegrity();

	/// <summary>
	/// Check if current wheel setup matches the expected default configuration
	/// </summary>
	static bool MatchesDefaultSetup();

	static inline bool _wheelsInitialized = false;
	static inline std::mutex _initMutex;
	static inline DefaultWheelConfig _defaultConfig;
};
