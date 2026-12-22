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

	void OffsetSizingToViewport();

	enum class SettingType
	{
		kFloat,
		kBool,
		kUInt,
		kColor,
		kKey,
		kString,
		kList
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
		const char* label;
		SettingType type;
		void* live;
		bool scaled;
		float min;
		float max;

		float f = 0.f, fDefault = 0.f;
		uint32_t u = 0, uDefault = 0;
		bool b = false, bDefault = false;
		std::string s, sDefault;
	};

	std::vector<Setting>& Settings();

	void ApplyToLive();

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
			inline uint32_t nextWheel = 269;
			inline uint32_t prevWheel = 268;
			inline uint32_t toggleWheel = 266;
			inline uint32_t nextItem = 0;
			inline uint32_t prevItem = 0;
			inline uint32_t activatePrimary = 276;
			inline uint32_t activateSecondary = 280;
			inline uint32_t addWheel = 0;
			inline uint32_t addEmptyEntry = 0;
			inline uint32_t moveEntryForward = 0;
			inline uint32_t moveEntryBack = 0;
			inline uint32_t moveWheelForward = 0;
			inline uint32_t moveWheelBack = 0;

			inline uint32_t closeWheel = 277;
			inline uint32_t removeItem = 278;
			inline uint32_t toggleFavoriteInMenu = 279;
			inline uint32_t equipRightHand = 281;
			inline uint32_t toggleFavorites = 267;

			inline uint32_t toggleWheelIfInInventory = 0;
			inline uint32_t toggleWheelIfNotInInventory = 0;

			inline uint32_t toggleFavoritesBridge = 0x00;
		}
		namespace MKB
		{
			inline uint32_t nextWheel = 0x12;
			inline uint32_t prevWheel = 0x10;
			inline uint32_t toggleWheel = 16;
			inline uint32_t prevItem = 264;
			inline uint32_t nextItem = 265;
			inline uint32_t activatePrimary = 256;
			inline uint32_t activateSecondary = 257;
			inline uint32_t addWheel = 49;
			inline uint32_t addEmptyEntry = 50;
			inline uint32_t moveEntryForward = 200;
			inline uint32_t moveEntryBack = 208;
			inline uint32_t moveWheelForward = 205;
			inline uint32_t moveWheelBack = 203;
			inline uint32_t toggleFavoritesBridge = 0x00;
			inline uint32_t toggleFavorites = 58;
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
			inline float CursorRadiusPerEntry = 10.f;
			inline bool DoubleActivateDisable = true;

			inline float ToggleHoldThreshold = 0.25f;

			inline bool PauseGame = false;

			inline bool LeftStickSelects = false;

			inline bool HideGameUIInEditMode = true;

			inline UINT32 MaxEntriesPerWheel = 12;
			inline UINT32 EnableEditMode = 0;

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
		inline bool HideImportantItems = true;

		inline bool ResyncOnOpen = true;

		inline bool RememberSlots = true;
	}

	namespace BeastForm
	{
		inline bool Enable = true;

		inline bool ShowHumanPowers = false;
		inline std::string WheelLabel = "Beast";

		inline std::vector<std::string> ExtraRaces = { "DLC2WerebearBeastRace" };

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
		inline float FadeTime = 0.08f;

		inline bool SnappyCursorIndicator = false;

	}

	namespace Styling
	{
		namespace Wheel
		{
			inline bool UseGeometricPrimitiveForBackgroundTexture = false;

			inline float WheelBackgroundTextureScale = 1.f;

			inline float CursorIndicatorDist = 10.f;
			inline float CusorIndicatorArcWidth = 3.f;
			inline float CursorIndicatorArcAngle = 2 * IM_PI * 1 / 12.f;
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

					inline uint32_t MaxLength = 0;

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
		inline uint32_t ToggleFavoritesBridgeKey = 0x42;
	}

}
