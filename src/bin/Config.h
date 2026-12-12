// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "imgui.h"

static ImU32 C_SKYRIMGREY = IM_COL32(255, 255, 255, 100 );
static ImU32 C_SKYRIMWHITE = IM_COL32(255, 255, 255, 255);
static ImU32 C_BLACK = IM_COL32(0, 0, 0, 255);
static ImU32 C_SKYRIMDARKGREY_MENUBACKGROUND = IM_COL32(0, 0, 0, 125);
static ImU32 C_QUARTERTRANSPARENT = IM_COL32(255, 255, 255, (int)(255.f * .25));
static ImU32 C_HALFTRANSPARENT = IM_COL32(255, 255, 255, (int)(255.f * .5f));
static ImU32 C_TRIQUARTERTRANSPARENT = IM_COL32(255, 255, 255, (int)(255.f * .75));
static ImU32 C_VOID = IM_COL32(255, 255, 255, 0);
static inline bool _timeScaleModified = false;


namespace Config
{
	#define REFERENCE_WIDTH 1920
	#define REFERENCE_HEIGHT 1080
	inline bool doneProcessing = false;

	void ReadStyleConfig();
	void ReadControlConfig();

	/// Recomputes every live value from the unscaled INI value and the viewport height.
	/// Safe to call any number of times (values are never scaled twice).
	void OffsetSizingToViewport();

	// ---- settings table: one row per INI key. Drives INI load, INI save and the in-game settings page. ----
	enum class SettingType
	{
		kFloat,
		kBool,
		kUInt,
		kColor,   // ImU32 stored as a decimal number
		kKey,     // input code (keyboard 0-255, mouse 256+, gamepad 266+)
		kString,
		kList     // comma separated strings
	};

	enum class SettingFile
	{
		kStyles,
		kControls
	};

	struct Setting
	{
		SettingFile file;
		const char* section;
		const char* key;
		const char* label;  // text shown in the settings page
		SettingType type;
		void* live;         // the Config:: variable the mod reads
		bool scaled;        // float multiplied by viewport height / 1080
		float min;
		float max;

		// value as written in the INI (unscaled), and the built-in default
		float f = 0.f, fDefault = 0.f;
		uint32_t u = 0, uDefault = 0;
		bool b = false, bDefault = false;
		std::string s, sDefault;
	};

	std::vector<Setting>& Settings();

	/// Copies the table's values into the live variables (applying viewport scale). Render/main thread only.
	void ApplyToLive();
	/// Writes every row to Styles.ini / Controls.ini. Returns false when a file could not be written.
	bool SaveToIni();
	void ResetToDefaults();
	float GetViewportScale();

	enum WidgetAlignment
	{
		kLeft = 0,
		kCenter = 1
	};

	namespace InputBindings
	{
		namespace GamePad
		{
			inline uint32_t nextWheel = 269;          // D-Pad Right (when Wheeler is open)
			inline uint32_t prevWheel = 268;          // D-Pad Left (when Wheeler is open)
			inline uint32_t toggleWheel = 266;        // D-Pad Up (toggle Wheeler)
			inline uint32_t nextItem = 0;             // unmapped
			inline uint32_t prevItem = 0;             // unmapped
			inline uint32_t activatePrimary = 276;    // A button
			inline uint32_t activateSecondary = 280;  // Left Trigger
			inline uint32_t addWheel = 0;             // unmapped
			inline uint32_t addEmptyEntry = 0;        // unmapped
			inline uint32_t moveEntryForward = 0;     // unmapped
			inline uint32_t moveEntryBack = 0;        // unmapped
			inline uint32_t moveWheelForward = 0;     // unmapped
			inline uint32_t moveWheelBack = 0;        // unmapped

			// NEW: Additional context-sensitive gamepad controls
			inline uint32_t closeWheel = 277;            // B button
			inline uint32_t removeItem = 278;            // X button
			inline uint32_t toggleFavoriteInMenu = 279;  // Y button
			inline uint32_t equipRightHand = 281;        // Right Trigger
			inline uint32_t toggleFavorites = 267;       // D-Pad Down

			inline uint32_t toggleWheelIfInInventory = 0;     // deprecated
			inline uint32_t toggleWheelIfNotInInventory = 0;  // deprecated

			inline uint32_t toggleFavoritesBridge = 0x00;
		}
		namespace MKB
		{
			inline uint32_t nextWheel = 0x12;  // e
			inline uint32_t prevWheel = 0x10;  // q
			inline uint32_t toggleWheel = 16;  // capslock
			inline uint32_t prevItem = 264;    // mouse wheel up
			inline uint32_t nextItem = 265;    // mouse wheel down
			inline uint32_t activatePrimary = 256;  // left mouse button
			inline uint32_t activateSecondary = 257;  // right mouse button
			inline uint32_t addWheel = 49;            // N
			inline uint32_t addEmptyEntry = 50;       // M
			inline uint32_t moveEntryForward = 200;   // up arrow
			inline uint32_t moveEntryBack = 208;      // down arrow
			inline uint32_t moveWheelForward = 205;   // right arrow
			inline uint32_t moveWheelBack = 203;      // left arrow
			inline uint32_t toggleFavoritesBridge = 0x00;
			inline uint32_t toggleFavorites = 58;  // D-Pad Down
		}
	}
	namespace Sound
	{
		static inline const char* SD_WHEELSWITCH = "UIFavorite";
		static inline const char* SD_ENTRYSWITCH = "UIMenuFocus";
		static inline const char* SD_WHEELERTOGGLE = "UIInventoryOpenSD";
		static inline const char* SD_ITEMSWITCH = "UIMenuPrevNextSD";

	}
	namespace Control
	{
		namespace Wheel
		{
			// radius that bounds the mouse cursor. Increases with each entry in wheel to make sure MKB users don't rotate the cursor too fast.
			inline float CursorRadiusPerEntry = 10.f;
			inline bool DoubleActivateDisable = true;
			
			// if the user presses longer than this(without sending close), the wheel will close on release
			// the the user presses shorter than this, the wheel will close on a second press.
			inline float ToggleHoldThreshold = 0.25f;

			// Pause the game while the wheel is open, the way an open menu does. Styling.Wheel SlowTimeScale = 0 does the same.
			inline bool PauseGame = false;
			// The left stick moves the selection too (and does not move the character while the wheel is open).
			inline bool LeftStickSelects = false;

			inline bool HideGameUIInEditMode = true;

			inline UINT32 MaxEntriesPerWheel = 12;  // 0 = unlimited
			inline UINT32 EnableEditMode = 0;  // 0 = No Edit Mode

			inline bool ShowWheelLabels = true;
			inline std::string WheelLabel0 = "All";
			inline std::string WheelLabel1 = "Gear";
			inline std::string WheelLabel2 = "Aid";
			inline std::string WheelLabel3 = "Magic";
			inline float WheelLabelTextOffsetY = 18.0f;
			inline float WheelLabelFontSize = 20.0f;
			inline std::vector<std::string> AdditionalBlockedMenus;
			inline float OpacityMultiplier = 1.0f;
			inline bool AllowVanillaFavEventHandling = false;

		}

	}

	namespace Favorites
	{
		// Double Favorite As Important marks "Important" items with hotkey byte 0xFA on the same ExtraHotkey
		// the game uses for favorites. Such items are not favorites and stay out of the wheel.
		inline bool HideImportantItems = true;
		// Compare the game's favorites with the wheel every time the wheel opens and rebuild it when they differ
		// (other mods, e.g. Persistent Favorites, change favorites during play).
		inline bool ResyncOnOpen = true;
		// Remember the slot order of favorites that left the inventory so they return to the same place.
		inline bool RememberSlots = true;
	}

	namespace BeastForm
	{
		// Werewolf / werebear / Vampire Lord: show a wheel of that form's shouts and powers instead of the favorites.
		inline bool Enable = true;
		// Also list the shouts and powers the character knew before transforming.
		inline bool ShowHumanPowers = false;
		inline std::string WheelLabel = "Beast";
		// Race editor IDs treated as beast forms, next to the engine's werewolf / vampire lord races.
		inline std::vector<std::string> ExtraRaces = { "DLC2WerebearBeastRace" };
		// Always / never listed in beast form: editor IDs or FormID~Plugin (0x12345~Mod.esp).
		inline std::vector<std::string> Include;
		inline std::vector<std::string> Exclude;
	}

	namespace Animation
	{
		inline float EntryHighlightExpandTime = 0.2f;
		inline float EntryHighlightRetractTime = 0.2f;
		inline float EntryHighlightExpandScale = 0.15f;
		inline float EntryInputBumpTime = 0.1f;
		inline float EntryInputBumpScale = -0.1f;
		
		inline float ToggleVerticalFadeDistance = 0.f;
		inline float ToggleHorizontalFadeDistance = 0.f;
		inline float FadeTime = 0.08f;  // time it takes to fade in/out, set to 0 to disable.

		inline bool SnappyCursorIndicator = false;
		//inline bool CameraRotation = true;
	}

	namespace Styling
	{
		namespace Wheel
		{
			inline bool UseGeometricPrimitiveForBackgroundTexture = false;

			inline float WheelBackgroundTextureScale = 1.f;

			inline float CursorIndicatorDist = 10.f; // distance from cusor indicator to the inner circle
			inline float CusorIndicatorArcWidth = 3.f; 
			inline float CursorIndicatorArcAngle = 2 * IM_PI * 1 / 12.f;  // 1/12 of a circle
			inline float CursorIndicatorTriangleSideLength = 5.f;
			inline ImU32 CursorIndicatorColor = C_SKYRIMWHITE;
			inline bool CursorIndicatorInwardFacing = true;

			inline float WheelIndicatorOffsetX = 260.f;
			inline float WheelIndicatorOffsetY = 340.f;
			inline float WheelIndicatorSize = 10.f;
			inline float WheelIndicatorSpacing = 25.f;
			inline ImU32 WheelIndicatorActiveColor = C_SKYRIMWHITE;
			inline ImU32 WheelIndicatorInactiveColor = C_SKYRIMGREY;

			inline WidgetAlignment WheelIndicatorAlignment = WidgetAlignment::kLeft;

			inline float InnerCircleRadius = 220.0f;
			inline float OuterCircleRadius = 360.0f;
			inline float InnerSpacing = 10.f;

			inline ImU32 HoveredColorBegin = C_QUARTERTRANSPARENT;
			inline ImU32 HoveredColorEnd = C_HALFTRANSPARENT;

			inline ImU32 UnhoveredColorBegin = C_SKYRIMDARKGREY_MENUBACKGROUND;
			inline ImU32 UnhoveredColorEnd = C_SKYRIMDARKGREY_MENUBACKGROUND;

			inline ImU32 ActiveArcColorBegin = C_SKYRIMWHITE;
			inline ImU32 ActiveArcColorEnd = C_SKYRIMWHITE;
			
			inline ImU32 InActiveArcColorBegin = C_SKYRIMGREY;
			inline ImU32 InActiveArcColorEnd = C_SKYRIMGREY;

			inline float ActiveArcWidth = 7.f;
			
			inline bool BlurOnOpen = true;
			inline float SlowTimeScale = .1f;

			
			// offset of wheel center, to which everything else is relative to
			inline float CenterOffsetX = 450.f;
			inline float CenterOffsetY = 0.f;

			inline ImU32 TextColor = C_SKYRIMWHITE;
			inline ImU32 TextShadowColor = C_BLACK;

		}

		namespace Entry
		{
			namespace Highlight
			{
				namespace Text
				{
					inline float OffsetX = 0;
					inline float OffsetY = -130;
					inline float Size = 27;
				}
			}

		}
		
		namespace Item
		{
			namespace Highlight
			{
				namespace Texture
				{
					inline float OffsetX = 0;
					inline float OffsetY = -50;
					inline float Scale = .2f;
				}

				namespace Text
				{
					inline float OffsetX = 0;
					inline float OffsetY = 20;
					inline float Size = 35;
				}

				namespace Desc
				{
					inline float OffsetX = 0;
					inline float OffsetY = 50;
					inline float Size = 30;
					inline float LineLength = 500.f;
					inline float LineSpacing = 5.f;
				}

				namespace StatIcon
				{
					inline float OffsetX = 0;
					inline float OffsetY = 0;
					inline float Scale = .2f;
				}

				namespace StatText
				{
					inline float OffsetX = 0;
					inline float OffsetY = 0;
					inline float Size = 35;
				}
			}
			namespace Slot
			{
				namespace Texture
				{
					inline float OffsetX = 0;
					inline float OffsetY = -25;
					inline float Scale = .1f;
				}

				namespace Text
				{
					inline float OffsetX = 0;
					inline float OffsetY = 10;
					inline float Size = 30;
					// Longest item name drawn in a slot, in characters. Longer names end in "...". 0 = no limit.
					inline uint32_t MaxLength = 0;
					// Lines a slot name may take (1 to 3). Above 1 the name wraps at MaxLength characters (16 when MaxLength is 0).
					inline uint32_t MaxLines = 2;
				}

				namespace BackgroundTexture
				{
					inline float Scale = .1f;
				}

			}
			
		}

		
	}

	namespace FavoritesBridge
	{
		inline bool EnableFavoritesBridge = true;
		inline uint32_t ToggleFavoritesBridgeKey = 0x42;  // F8
	}





}
