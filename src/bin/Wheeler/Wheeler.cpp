// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include "Wheel.h"
#include "Wheeler.h"

#include "imgui.h"
#include "imgui_internal.h"

#include "bin/Rendering/Drawer.h"
#include "bin/Rendering/RenderManager.h"
#include "bin/Texts.h"
#include "bin/Utilities/Utils.h"

#include "WheelItems/WheelItem.h"
#include "WheelItems/WheelItemMutable.h"
#include "WheelItems/WheelItemShout.h"
#include "WheelItems/WheelItemSpell.h"
#include "WheelItems/WheelItemWeapon.h"
#include "bin/BeastForm.h"
#include "bin/FavoritesSync.h"


static bool IsWheelerAllowedToOpen()
{
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return true;  // If we can't check, allow it
	}

	// Check if any blocking menus are open
	if (ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::BarterMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::GiftMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::JournalMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::LockpickingMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::MapMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::StatsMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::TweenMenu::MENU_NAME) ||
		ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
		ui->IsMenuOpen("QuestMenu") ||
		ui->IsMenuOpen("QuestJournalMenu") ||
		ui->IsMenuOpen("LootMenu")) {
		return false;
	}

	// Special handling for Magic and Inventory menus
	// If they're open AND edit mode is disabled, block Wheeler
	bool inMagic = ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);
	bool inInventory = ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME);

	if ((inMagic || inInventory) && Config::Control::Wheel::EnableEditMode == 0) {
		return false;
	}

	return true;
}

void Wheeler::applyTimeEffect()
{
	if (_timeScaleModified || _gamePaused) {
		return;  // already applied
	}
	const float scale = Config::Styling::Wheel::SlowTimeScale;
	if (Config::Control::Wheel::PauseGame || scale <= 0.f) {
		// A real pause, counted the way an open menu counts. A time multiplier of 0 is not a pause: the game
		// keeps stepping with a zero time step, which leaves animation and physics in a bad state.
		if (auto* ui = RE::UI::GetSingleton()) {
			ui->numPausesGame++;
			_gamePaused = true;
		}
		return;
	}
	if (scale < 1.f) {
		_originalTimeScale = Utils::Time::GGTM();
		if (_originalTimeScale < 0.01f || _originalTimeScale > 10.0f) {
			logger::warn("Wheeler: Suspicious time scale ({}), using 1.0 as fallback", _originalTimeScale);
			_originalTimeScale = 1.0f;
		}
		_appliedTimeScale = (std::max)(scale, 0.01f);
		Utils::Time::SGTM(_originalTimeScale * _appliedTimeScale);
		_timeScaleModified = true;
	}
}

void Wheeler::removeTimeEffect()
{
	if (_gamePaused) {
		if (auto* ui = RE::UI::GetSingleton(); ui && ui->numPausesGame > 0) {
			ui->numPausesGame--;
		}
		_gamePaused = false;
	}
	if (_timeScaleModified) {
		// Divide the slowdown back out, so a change another mod made meanwhile is kept.
		float target = Utils::Time::GGTM() / _appliedTimeScale;
		const float highest = (std::max)(1.0f, _originalTimeScale);
		if (!(target >= 0.01f)) {
			target = _originalTimeScale;  // not a usable number: what it was when the wheel opened
		} else if (target > highest) {
			target = highest;
		}
		Utils::Time::SGTM(target);
		_timeScaleModified = false;
	}
}

void Wheeler::ForceResetTimeScale()
{
	removeTimeEffect();
}

void Wheeler::Update(float a_deltaTime)
{
	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
	using namespace Config::Styling::Wheel;
	if (!RE::PlayerCharacter::GetSingleton() || !RE::PlayerCharacter::GetSingleton()->Is3DLoaded()) {
		return;
	}

	// The wheel is closed but its time effect is still on: take it off.
	if (_state == WheelState::KClosed && (_timeScaleModified || _gamePaused)) {
		logger::warn("Wheeler: closed with its time effect still on, removing it");
		removeTimeEffect();
	}

	// begin draw
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return;
	}

	if (_state == WheelState::KClosed) {                  // should close
		if (ImGui::IsPopupOpen(_wheelWindowID)) {         // if it's open, close it
			ImGui::SetNextWindowPos(ImVec2(-100, -100));  // set the pop-up pos to be outside the screen space.
			ImGui::BeginPopup(_wheelWindowID);
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
			if (_activeWheelIdx >= 0 && _activeWheelIdx < _wheels.size()) {
				_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry on close
			}
			//ImGui::GetIO().MouseDrawCursor = false;
			if (_editMode) {
				showEditModeVanillaMenus(ui);
			}
		}
		return;
	}
	// state is opened, opening, or closing, draw the wheel with different alphas.

	if (!ImGui::IsPopupOpen(_wheelWindowID)) {  // should open, but not opened yet
		//ImGui::GetIO().MouseDrawCursor = true;
		ImGui::OpenPopup(_wheelWindowID);
		if (_activeWheelIdx >= 0 && _activeWheelIdx < _wheels.size()) {
			_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry on reopen
		}
		_cursorPos = { 0, 0 };  // reset cursor pos
	}

	//ImGui::GetWindowDrawList()->AddCircleFilled(_cursorPos, 10, ImGuiCol_ButtonHovered, 32);

	ImGui::SetNextWindowPos(ImVec2(-100, -100));  // set the pop-up pos to be outside the screen space.

	if (shouldBeInEditMode(ui)) {
		if (!_editMode) {
			enterEditMode();
		}
		hideEditModeVanillaMenus(ui);
	} else {
		if (_editMode) {
			exitEditMode();
		}
	}

	bool poppedUp = _editMode ? ImGui::BeginPopupModal(_wheelWindowID) : ImGui::BeginPopup(_wheelWindowID);
	if (poppedUp) {
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRectFullScreen();

		// update fade timer, alpha and wheel state.
		_openTimer += a_deltaTime;

		float fadeLerp = 1.0f;
		switch (_state) {
		case WheelState::KOpening:
			fadeLerp = std::fminf(_openTimer / Config::Animation::FadeTime, 1.f);
			if (_openTimer >= Config::Animation::FadeTime) {
				_state = WheelState::KOpened;
			}
			break;
		case WheelState::KClosing:
			_closeTimer += a_deltaTime;
			fadeLerp = std::fmaxf(1 - _closeTimer / Config::Animation::FadeTime, 0.f);
			if (_closeTimer >= Config::Animation::FadeTime) {
				CloseWheeler();
				_closeTimer = 0;
			}
			break;
		}

		DrawArgs drawArgs;
		drawArgs.alphaMult = fadeLerp * Config::Control::Wheel::OpacityMultiplier;
		// get ready to draw the wheel

		// lerp wheel center
		ImVec2 wheelCenter = getWheelCenter();
		wheelCenter.y += (1 - fadeLerp) * Config::Animation::ToggleVerticalFadeDistance;
		wheelCenter.x += (1 - fadeLerp) * Config::Animation::ToggleHorizontalFadeDistance;

		RE::TESObjectREFR::InventoryItemMap inv = RE::PlayerCharacter::GetSingleton()->GetInventory();



		float cursorAngle = atan2f(_cursorPos.y, _cursorPos.x);  // where the cursor is pointing to

		if (_wheels.empty()) {
			Drawer::draw_text(wheelCenter.x, wheelCenter.y, Texts::GetText(Texts::TextType::NoWheelPresent), C_SKYRIMWHITE, 40.F, drawArgs);
		} else {
			bool isCursorCentered = _cursorPos.x == 0 && _cursorPos.y == 0;
			if (_activeWheelIdx < 0 || _activeWheelIdx >= static_cast<int>(_wheels.size())) {
				_activeWheelIdx = 0;
			}
			_wheels[_activeWheelIdx]->Draw(wheelCenter, cursorAngle, isCursorCentered, inv, drawArgs);
		}

		// draw wheel indicator
		for (int i = 0; i < _wheels.size(); i++) {
			bool isWheelActive = i == _activeWheelIdx;
			ImVec2 wheelIndicatorPos = { wheelCenter.x + Config::Styling::Wheel::WheelIndicatorOffsetX + i * Config::Styling::Wheel::WheelIndicatorSpacing,
				wheelCenter.y + Config::Styling::Wheel::WheelIndicatorOffsetY };
			if (Config::Styling::Wheel::WheelIndicatorAlignment == Config::WidgetAlignment::kCenter) {  // offset from center
				wheelIndicatorPos.x -= (_wheels.size() - 1) * Config::Styling::Wheel::WheelIndicatorSpacing / 2.f;
			}
			if (!Config::Styling::Wheel::UseGeometricPrimitiveForBackgroundTexture) {
				Texture::Image wheelIndicatorTexture = isWheelActive ? Texture::GetIconImage(Texture::icon_image_type::wheel_indicator_active) : Texture::GetIconImage(Texture::icon_image_type::wheel_indicator_inactive);
				Drawer::draw_texture(wheelIndicatorTexture.texture, wheelIndicatorPos,
					0, 0,
					{ Config::Styling::Wheel::WheelIndicatorSize, Config::Styling::Wheel::WheelIndicatorSize },
					C_SKYRIMWHITE, drawArgs);
			} else {
				Drawer::draw_circle_filled(
					wheelIndicatorPos,
					Config::Styling::Wheel::WheelIndicatorSize / 2,
					isWheelActive ? Config::Styling::Wheel::WheelIndicatorActiveColor : Config::Styling::Wheel::WheelIndicatorInactiveColor,
					10, drawArgs);

			}
		}

		// Draw wheel labels AFTER all indicators (separate loop to avoid clipping)
		// Draw wheel labels AFTER all indicators (separate loop to avoid clipping)
		if (Config::Control::Wheel::ShowWheelLabels) {
			for (int i = 0; i < _wheels.size(); i++) {
				bool isWheelActive = i == _activeWheelIdx;

				// Recalculate indicator position (same as above)
				ImVec2 wheelIndicatorPos = { wheelCenter.x + Config::Styling::Wheel::WheelIndicatorOffsetX + i * Config::Styling::Wheel::WheelIndicatorSpacing,
					wheelCenter.y + Config::Styling::Wheel::WheelIndicatorOffsetY };
				if (Config::Styling::Wheel::WheelIndicatorAlignment == Config::WidgetAlignment::kCenter) {
					wheelIndicatorPos.x -= (_wheels.size() - 1) * Config::Styling::Wheel::WheelIndicatorSpacing / 2.f;
				}

				// Determine label
				const char* wheelLabel = "Other";
				std::string beastLabel;
				if (_beastMode) {
					beastLabel = Config::BeastForm::WheelLabel;
					if (_wheels.size() > 1) {
						beastLabel += fmt::format(" {}", i + 1);
					}
					wheelLabel = beastLabel.c_str();
				} else if (i == 0) {
					wheelLabel = Config::Control::Wheel::WheelLabel0.c_str();
				} else if (i == 1) {
					wheelLabel = Config::Control::Wheel::WheelLabel1.c_str();
				} else if (i == 2) {
					wheelLabel = Config::Control::Wheel::WheelLabel2.c_str();
				} else if (i == 3) {
					wheelLabel = Config::Control::Wheel::WheelLabel3.c_str();
				}

				// Position text below the indicator
				float textOffsetY = Config::Styling::Wheel::WheelIndicatorSize + Config::Control::Wheel::WheelLabelTextOffsetY;

				// Use full white with proper alpha
				ImU32 textColor = isWheelActive ? C_SKYRIMWHITE : IM_COL32(200, 200, 200, 180);

				Drawer::draw_text(
					wheelIndicatorPos.x,
					wheelIndicatorPos.y + textOffsetY,
					wheelLabel,
					textColor,
					Config::Control::Wheel::WheelLabelFontSize,
					drawArgs,
					true  // Center the text
				);
			}
		}

		drawList->PopClipRect();
		ImGui::EndPopup();
	}

	if (!IsWheelerAllowedToOpen()) {
		Wheeler::CloseWheeler();
	}
}

static bool DirtyQuestJournalFix()
{
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return false;  // If we can't check, allow it
	}

	return ui->IsMenuOpen("QuestMenu");
}


void Wheeler::SetNeedsFavoritesSync(bool a_needs)
{
	_needsFavoritesSync = a_needs;
}

void Wheeler::Clear()
{

	removeTimeEffect();

	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (_state != WheelState::KClosed) {
		CloseWheeler();  // force close menu, since we're loading items
	}
	if (_editMode) {
		exitEditMode();
	}
	// clean up old wheels
	for (auto& wheel : _wheels) {
		wheel->Clear();
	}
	_wheels.clear();

	// and the favorites wheels set aside for a beast form
	for (auto& wheel : _humanWheels) {
		if (wheel) {
			wheel->Clear();
		}
	}
	_humanWheels.clear();
	_humanActiveWheelIdx = 0;
	_beastWheelForms.clear();
	_beastMode = false;
}

void Wheeler::ToggleWheeler()
{
	if (_state == WheelState::KClosed) {
		TryOpenWheeler();
	} else {
		TryCloseWheeler();
	}
}

void Wheeler::ToggleWheelIfInInventory()
{
	RE::UI* ui = RE::UI::GetSingleton();
	if (ui && shouldBeInEditMode(ui)) {
		ToggleWheeler();
	}
}

void Wheeler::ToggleWheelIfNotInInventory()
{
	RE::UI* ui = RE::UI::GetSingleton();
	if (ui && !shouldBeInEditMode(ui)) {
		ToggleWheeler();
	}
}

void Wheeler::CloseWheelerIfOpenedLongEnough()
{
	if (_openTimer > Config::Control::Wheel::ToggleHoldThreshold) {
		TryCloseWheeler();
	}
}

void Wheeler::CloseWheelerIfOpenedLongEnoughIfInInventory()
{
	RE::UI* ui = RE::UI::GetSingleton();
	if (ui && shouldBeInEditMode(ui)) {
		CloseWheelerIfOpenedLongEnough();
	}
}

void Wheeler::CloseWheelerIfOpenedLongEnoughIfNotInInventory()
{
	RE::UI* ui = RE::UI::GetSingleton();
	if (ui && !shouldBeInEditMode(ui)) {
		CloseWheelerIfOpenedLongEnough();
	}
}

void Wheeler::TryOpenWheeler()
{
	// here we straight up open the wheel, and set state to opening if we have a fade time.
	// this is because for the fade to start showing the wheel has to be actually fully opened,
	// but to track the state we give it a "opening" state.
	OpenWheeler();
}

void Wheeler::TryCloseWheeler()
{
	if (_state == WheelState::KClosed || _state == WheelState::KClosing) {
		return;
	}
	if (Config::Animation::FadeTime == 0) {
		CloseWheeler();
	} else {
		removeTimeEffect();  // time runs again while the wheel fades out

		_state = WheelState::KClosing;
		_closeTimer = 0;
	}
}


// Helper function to check if time is slowed by spell/shout
// Add this near the top of Wheeler.cpp, before OpenWheeler()
namespace
{
	bool IsTimeSlowedBySpell()
	{
		// Check VATS magic time slowdown
		auto vats = RE::VATS::GetSingleton();
		if (vats && (vats->magicTimeSlowdown < 1.0f || vats->playerMagicTimeSlowdown < 1.0f)) {
			return true;
		}

		return false;
	}
}




void Wheeler::buildBeastWheels(const std::vector<RE::TESForm*>& a_forms)
{
	for (auto& wheel : _wheels) {
		if (wheel) {
			wheel->Clear();
		}
	}
	_wheels.clear();
	_wheels.push_back(std::make_unique<Wheel>());

	const int perWheel = static_cast<int>(Config::Control::Wheel::MaxEntriesPerWheel);  // 0 = no limit
	const size_t maxWheels = static_cast<size_t>(_defaultConfig.maxWheels);
	for (auto* form : a_forms) {
		if (!form) {
			continue;
		}
		std::shared_ptr<WheelItem> item;
		if (auto* shout = form->As<RE::TESShout>()) {
			item = std::make_shared<WheelItemShout>(shout);
		} else if (auto* spell = form->As<RE::SpellItem>()) {
			item = std::make_shared<WheelItemSpell>(spell);
		}
		if (!item) {
			continue;
		}
		if (perWheel > 0 && _wheels.back()->GetNumEntries() >= perWheel && _wheels.size() < maxWheels) {
			_wheels.push_back(std::make_unique<Wheel>());
		}
		auto entry = std::make_unique<WheelEntry>();
		entry->PushItem(item);
		_wheels.back()->PushEntry(std::move(entry));
	}
	_activeWheelIdx = 0;
}

void Wheeler::prepareWheelsForOpen()
{
	const bool beast = Config::BeastForm::Enable && BeastForm::IsPlayerInBeastForm();

	if (beast) {
		const std::vector<RE::TESForm*> forms = BeastForm::CollectAbilities();
		std::vector<RE::FormID> formIDs;
		formIDs.reserve(forms.size());
		for (auto* form : forms) {
			formIDs.push_back(form->GetFormID());
		}

		if (!_beastMode || formIDs != _beastWheelForms) {
			std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
			if (!_beastMode) {
				// set the favorites wheels aside, untouched
				_humanWheels = std::move(_wheels);
				_humanActiveWheelIdx = _activeWheelIdx;
				_wheels.clear();
				_beastMode = true;
				logger::info("Wheeler: beast form, showing {} shouts and powers", forms.size());
			}
			buildBeastWheels(forms);
			_beastWheelForms = std::move(formIDs);
		}
		return;
	}

	if (_beastMode) {
		// back in normal form: bring the favorites wheels back
		std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
		for (auto& wheel : _wheels) {
			if (wheel) {
				wheel->Clear();
			}
		}
		_wheels = std::move(_humanWheels);
		_humanWheels.clear();
		_activeWheelIdx = _humanActiveWheelIdx;
		if (_activeWheelIdx < 0 || _activeWheelIdx >= static_cast<int>(_wheels.size())) {
			_activeWheelIdx = 0;
		}
		_beastWheelForms.clear();
		_beastMode = false;
		_needsFavoritesSync = true;
		logger::info("Wheeler: normal form, favorites wheels restored");
	}

	if (!ValidateWheelsState(true)) {    // Quick structure check
		if (!ValidateWheelIntegrity()) {  // Deep check only if needed
			Clear();
			SetupDefaultWheels();  // Rebuild from scratch
		}
	}

	// Rebuild from the favorites after a load or a menu, and whenever something else changed the favorites
	// during play (Persistent Favorites, scripts). Not while editing the wheel in the inventory.
	auto ui = RE::UI::GetSingleton();
	const bool editing = ui && shouldBeInEditMode(ui);
	const bool check = !editing && (Config::Favorites::ResyncOnOpen || _favoritesCheckPending);
	if (_needsFavoritesSync || (check && FavoritesSync::FavoritesChanged())) {
		FavoritesSync::SyncFavoritesWithWheeler();
		_needsFavoritesSync = false;
	}
	if (!editing) {
		_favoritesCheckPending = false;
	}

	BeastForm::RecordHumanBaseline();

	RemoveEmptySlots();
}

void Wheeler::OpenWheeler()
{
	if (!RenderManager::IsReady()) {
		return;  // nothing can draw the wheel; opening it would only slow time and take the input
	}
	if (_state == WheelState::KClosed) {
		prepareWheelsForOpen();
	}

	if (!RE::PlayerCharacter::GetSingleton() || !RE::PlayerCharacter::GetSingleton()->Is3DLoaded()) {
		return;
	}
	auto ui = RE::UI::GetSingleton();
	if (!ui) {
		return;
	}
	static constexpr std::array<std::string_view, 19> conflictingMenus({ RE::BookMenu::MENU_NAME,
		RE::BarterMenu::MENU_NAME,
		RE::CraftingMenu::MENU_NAME,
		RE::JournalMenu::MENU_NAME,
		RE::LevelUpMenu::MENU_NAME,
		RE::LockpickingMenu::MENU_NAME,
		RE::LoadingMenu::MENU_NAME,
		RE::MainMenu::MENU_NAME,
		RE::MapMenu::MENU_NAME,
		RE::RaceSexMenu::MENU_NAME,
		RE::SleepWaitMenu::MENU_NAME,
		RE::StatsMenu::MENU_NAME,
		RE::TweenMenu::MENU_NAME,
		RE::Console::MENU_NAME,
		RE::DialogueMenu::MENU_NAME,
		RE::GiftMenu::MENU_NAME,
		RE::ModManagerMenu::MENU_NAME,
		RE::ContainerMenu::MENU_NAME,
		"LootMenu" });
	for (std::string_view menuName : conflictingMenus) {
		if (ui->IsMenuOpen(menuName) && !ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) && !ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
			return;
		}
	}

	if (!IsWheelerAllowedToOpen()) {
		return;
	}

	if (_state != WheelState::KOpened && _state != WheelState::KOpening) {
		applyTimeEffect();

		if (Config::Styling::Wheel::BlurOnOpen && !_blurApplied) {
			RE::UIBlurManager::GetSingleton()->IncrementBlurCount();
			_blurApplied = true;
		}
		if (_activeWheelIdx >= 0 && _activeWheelIdx < _wheels.size()) {
			_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);
			_wheels[_activeWheelIdx]->ResetAnimation();
		}
		_state = Config::Animation::FadeTime > 0 ? WheelState::KOpening : WheelState::KOpened;
		_openTimer = 0;

#undef PlaySound
		RE::PlaySound(Config::Sound::SD_WHEELERTOGGLE);
#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif

		if (_editMode) {
			// Sync logic if needed
		}
	}
}

void Wheeler::CloseWheeler()
{
	removeTimeEffect();  // first: a pause must never outlive the wheel
	if (_blurApplied) {
		RE::UIBlurManager::GetSingleton()->DecrementBlurCount();
		_blurApplied = false;
	}
	if (!RE::PlayerCharacter::GetSingleton() || !RE::PlayerCharacter::GetSingleton()->Is3DLoaded()) {
		_state = WheelState::KClosed;  // no player to refresh a menu for, but the wheel is shut
		return;
	}
	if (_state != WheelState::KClosed) {
		if (_activeWheelIdx >= 0 && _activeWheelIdx < _wheels.size()) {
			_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);
			_wheels[_activeWheelIdx]->ResetAnimation();
		}
		_openTimer = 0;
		_closeTimer = 0;

		if (_editMode) {
			logger::info("Wheeler: Closing in edit mode - refreshing menu to show favorite changes");
			FavoritesSync::RefreshMenuAfterWheelerClose();
		}
	}
	_state = WheelState::KClosed;
}


void Wheeler::UpdateCursorPosMouse(float a_deltaX, float a_deltaY)
{
	if (_state == WheelState::KClosed) {
		return;
	}
	ImVec2 newPos = _cursorPos + ImVec2{ a_deltaX, a_deltaY };
	// Calculate the distance from the wheel center to the new cursor position
	float distanceFromCenter = sqrt(newPos.x * newPos.x + newPos.y * newPos.y);

	// If the distance exceeds the cursor radius, adjust the cursor position
	float cursorRadius = getCursorRadiusMax();
	if (distanceFromCenter > cursorRadius) {
		// Calculate the normalized direction vector from the center to the new position
		ImVec2 direction = newPos / distanceFromCenter;

		// Set the cursor position at the edge of the cursor radius
		newPos = direction * cursorRadius;
	}

	_cursorPos = newPos;
}

void Wheeler::UpdateCursorPosGamepad(float a_x, float a_y)
{
	if (_state == WheelState::KClosed) {
		return;
	}
	RE::PlayerControls* controls = RE::PlayerControls::GetSingleton();

#define CONTROLLER_DEADZONE 0.1f
	if (abs(a_x) <= CONTROLLER_DEADZONE && abs(a_y) <= CONTROLLER_DEADZONE) {
		return;
	}
	float cursorRadius = getCursorRadiusMax();
	_cursorPos.x = a_x * cursorRadius;
	_cursorPos.y = -a_y * cursorRadius;
}

void Wheeler::NextWheel()
{
	if (_state == WheelState::KOpened) {
		if (_wheels.empty()) {
			return;
		}
		_cursorPos = { 0, 0 };
		if (_activeWheelIdx >= 0) {
			_wheels[_activeWheelIdx]->ResetAnimation();
			_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry for current wheel
		}
		_activeWheelIdx += 1;
		if (_activeWheelIdx >= _wheels.size()) {
			_activeWheelIdx = 0;
		}
		_wheels[_activeWheelIdx]->ResetAnimation();
		_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry for new wheel
		if (_wheels.size() > 1) {
#undef PlaySound
			RE::PlaySound(Config::Sound::SD_WHEELSWITCH);
#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif  // !UNICODE
		}
	}
}

void Wheeler::PrevWheel()
{
	if (_state == WheelState::KOpened) {
		if (_wheels.empty()) {
			return;
		}
		_cursorPos = { 0, 0 };
		if (_activeWheelIdx >= 0) {
			_wheels[_activeWheelIdx]->ResetAnimation();
			_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry for current wheel
		}
		_activeWheelIdx -= 1;
		if (_activeWheelIdx < 0) {
			_activeWheelIdx = _wheels.size() - 1;
		}
		_wheels[_activeWheelIdx]->ResetAnimation();
		_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry for new wheel
		if (_wheels.size() > 1) {
#undef PlaySound

			RE::PlaySound(Config::Sound::SD_WHEELSWITCH);

#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif  // !UNICODE
		}
	}
}

void Wheeler::PrevItemInEntry()
{
	if (_state == WheelState::KOpened) {
		_wheels[_activeWheelIdx]->PrevItemInHoveredEntry();
	}
}

void Wheeler::NextItemInEntry()
{
	if (_state == WheelState::KOpened) {
		_wheels[_activeWheelIdx]->NextItemInHoveredEntry();
	}
}

bool Wheeler::GetCursorAngleRadian(float& r_ret)
{
	if (_cursorPos.x != 0 || _cursorPos.y != 0) {
		r_ret = atan2(_cursorPos.y, _cursorPos.x);
		return true;
	}
	return false;
}

void Wheeler::ActivateHoveredEntrySecondary()
{
	if (_wheels.empty()) {
		return;
	}
	if (_state == WheelState::KOpened) {
		// Get a reference to the active wheel, but DON'T hold the lock
		// while calling into the wheel's methods
		std::unique_ptr<Wheel>* activeWheelPtr = nullptr;
		bool isEmpty = false;

		{
			std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
			activeWheelPtr = &_wheels[_activeWheelIdx];
			isEmpty = (*activeWheelPtr)->IsEmpty();
		}

		if (!activeWheelPtr) {
			return;
		}

		if (isEmpty) {
			// Empty wheel - try to delete it in edit mode
			if (_editMode) {
				CleanupEmptyWheels();  // This handles the "keep at least 1 wheel" logic
			}
		} else {
			// Call the method WITHOUT holding the Wheeler lock
			// The wheel/entry will manage their own locks
			(*activeWheelPtr)->ActivateHoveredEntrySecondary(_editMode && !_beastMode);
		}
	}
}


void Wheeler::ActivateHoveredEntryPrimary()
{
	if (_wheels.empty()) {
		return;
	}
	if (_state == WheelState::KOpened) {
		std::unique_ptr<Wheel>* activeWheelPtr = nullptr;

		{
			std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
			activeWheelPtr = &_wheels[_activeWheelIdx];
		}

		if (!activeWheelPtr) {
			return;
		}

		// Call WITHOUT holding the Wheeler lock
		(*activeWheelPtr)->ActivateHoveredEntryPrimary(_editMode && !_beastMode);
	}
}

void Wheeler::ActivateHoveredEntrySpecial()
{
	if (_wheels.empty()) {
		return;
	}
	if (_state == WheelState::KOpened) {
		std::unique_ptr<Wheel>* activeWheelPtr = nullptr;

		{
			std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
			activeWheelPtr = &_wheels[_activeWheelIdx];
		}

		if (!activeWheelPtr) {
			return;
		}

		// Call WITHOUT holding the Wheeler lock
		(*activeWheelPtr)->ActivateHoveredEntrySpecial(_editMode && !_beastMode);
	}
}

void Wheeler::AddEmptyEntryToCurrentWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed || _wheels.empty() || _activeWheelIdx == -1) {
		return;
	}

	// Check if current wheel can accept more entries
	if (_wheels[_activeWheelIdx]->CanAddEntry()) {
		_wheels[_activeWheelIdx]->PushEmptyEntry();
	} else {
		// Current wheel is full, create a new wheel and add entry there
		_wheels.push_back(std::make_unique<Wheel>());
		_activeWheelIdx = _wheels.size() - 1;  // Switch to new wheel
		_wheels[_activeWheelIdx]->PushEmptyEntry();
		Utils::NotificationMessage("Wheel full - created new wheel");
		logger::info("Wheeler: Current wheel full, created new wheel {}", _activeWheelIdx);
	}
}

void Wheeler::AddWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	_wheels.push_back(std::make_unique<Wheel>());
}

void Wheeler::PushWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	_wheels.push_back(std::make_unique<Wheel>());
}

void Wheeler::DeleteCurrentWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	if (_wheels.size() > 1) {
		std::unique_ptr<Wheel>& toDelete = _wheels[_activeWheelIdx];
		if (!toDelete->IsEmpty()) {  // do not delete an non-empty wheel
			return;
		}
		_wheels.erase(_wheels.begin() + _activeWheelIdx);
		if (_activeWheelIdx == _wheels.size() && _activeWheelIdx != 0) {  //deleted the last wheel
			_activeWheelIdx = _wheels.size() - 1;
		}
		_wheels[_activeWheelIdx]->SetHoveredEntryIndex(-1);  // reset active entry for new wheel
	}
}

void Wheeler::MoveEntryForwardInCurrentWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	if (_activeWheelIdx != -1) {
		_wheels[_activeWheelIdx]->MoveHoveredEntryForward();
	}
}

void Wheeler::MoveEntryBackInCurrentWheel()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	if (_activeWheelIdx != -1) {
		_wheels[_activeWheelIdx]->MoveHoveredEntryBack();
	}
}

void Wheeler::MoveWheelForward()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	if (_wheels.size() > 1) {
		int targetIdx;
		if (_activeWheelIdx == _wheels.size() - 1) {
			// Move the current wheel to the very front
			targetIdx = 0;
			auto currentWheel = std::move(_wheels.back());
			_wheels.pop_back();
			_wheels.insert(_wheels.begin(), std::move(currentWheel));
		} else {
			targetIdx = _activeWheelIdx + 1;
			std::swap(_wheels[_activeWheelIdx], _wheels[targetIdx]);
		}
		_activeWheelIdx = targetIdx;
	}
}

void Wheeler::MoveWheelBack()
{
	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);
	if (!_editMode || _beastMode || _state == WheelState::KClosed) {
		return;
	}
	if (_wheels.size() > 1) {
		int targetIdx;
		if (_activeWheelIdx == 0) {
			// Move the current wheel to the very end
			targetIdx = _wheels.size() - 1;
			auto currentWheel = std::move(_wheels.front());
			_wheels.erase(_wheels.begin());
			_wheels.push_back(std::move(currentWheel));
			_activeWheelIdx = _wheels.size() - 1;
		} else {
			targetIdx = _activeWheelIdx - 1;
			std::swap(_wheels[_activeWheelIdx], _wheels[targetIdx]);
		}
		_activeWheelIdx = targetIdx;
	}
}

int Wheeler::GetActiveWheelIndex()
{
	return _activeWheelIdx;
}

void Wheeler::SetActiveWheelIndex(int a_index)
{
	_activeWheelIdx = a_index;
}

bool Wheeler::IsWheelerOpen() { return _state != WheelState::KClosed; }

bool Wheeler::IsInEditMode() { return _editMode; }

void Wheeler::SerializeFromJsonObj(const nlohmann::json& j_wheeler, SKSE::SerializationInterface* a_intfc)
{
	nlohmann::json j_wheels = j_wheeler["wheels"];
	for (const auto& j_wheel : j_wheels) {
		std::unique_ptr<Wheel> wheel = Wheel::SerializeFromJsonObj(j_wheel, a_intfc);
		_wheels.push_back(std::move(wheel));
	}
	SetActiveWheelIndex(j_wheeler["activewheel"]);
}

void Wheeler::SerializeIntoJsonObj(nlohmann::json& j_wheeler)
{
	// In beast form the save still gets the favorites wheels, never the beast wheel.
	const auto& wheels = _beastMode ? _humanWheels : _wheels;
	j_wheeler["wheels"] = nlohmann::json::array();
	for (const std::unique_ptr<Wheel>& wheel : wheels) {
		if (!wheel) {
			continue;
		}
		nlohmann::json j_wheel;
		wheel->SerializeIntoJsonObj(j_wheel);
		j_wheeler["wheels"].push_back(j_wheel);
	}
	j_wheeler["activewheel"] = _beastMode ? _humanActiveWheelIdx : _activeWheelIdx;
}

void Wheeler::SetupDefaultWheels()
{
	const int defaultWheelNum = 4;
	const int defaultEntryNum = 4;

	logger::info("Wheeler::SetupDefaultWheels: Creating {} wheels with {} entries each",
		defaultWheelNum, defaultEntryNum);

	Wheeler::Clear();
	_needsFavoritesSync = true;  // filled from the favorites at the next open

	int wheelIdx = 0;
	while (wheelIdx < defaultWheelNum) {
		Wheeler::PushWheel();
		logger::info("Wheeler::SetupDefaultWheels: Created wheel {}", wheelIdx);

		int entryIdx = 0;
		while (entryIdx < defaultEntryNum) {
			_wheels[wheelIdx]->PushEmptyEntry();
			entryIdx++;
		}
		wheelIdx++;
	}

	Wheeler::SetActiveWheelIndex(0);

	logger::info("Wheeler::SetupDefaultWheels: Complete - {} wheels created", _wheels.size());
}

inline ImVec2 Wheeler::getWheelCenter()
{
	using namespace Config::Styling::Wheel;
	return ImVec2(ImGui::GetIO().DisplaySize.x / 2 + CenterOffsetX, ImGui::GetIO().DisplaySize.y / 2 + CenterOffsetY);
}

bool Wheeler::shouldBeInEditMode(RE::UI* a_ui)
{
	return a_ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) || a_ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);
}

void Wheeler::hideEditModeVanillaMenus(RE::UI* a_ui)
{
	if (!Config::Control::Wheel::HideGameUIInEditMode) {
		return;  // don't hide
	}
	if (a_ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
		RE::GFxMovieView* uiMovie = a_ui->GetMenu<RE::InventoryMenu>()->uiMovie.get();
		if (uiMovie) {
			uiMovie->SetVisible(false);
		}
	}
	if (a_ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
		RE::GFxMovieView* uiMovie = a_ui->GetMenu<RE::MagicMenu>()->uiMovie.get();
		if (uiMovie) {
			uiMovie->SetVisible(false);
		}
	}
}

void Wheeler::showEditModeVanillaMenus(RE::UI* a_ui)
{
	if (a_ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
		RE::GFxMovieView* uiMovie = a_ui->GetMenu<RE::InventoryMenu>()->uiMovie.get();
		if (uiMovie) {
			uiMovie->SetVisible(true);
		}
	}
	if (a_ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
		RE::GFxMovieView* uiMovie = a_ui->GetMenu<RE::MagicMenu>()->uiMovie.get();
		if (uiMovie) {
			uiMovie->SetVisible(true);
		}
	}
}

void Wheeler::enterEditMode()
{
	if (_editMode) {
		return;
	}
	_editMode = true;
}

void Wheeler::exitEditMode()
{
	if (!_editMode) {
		return;
	}
	_editMode = false;
}

float Wheeler::getCursorRadiusMax()
{
	if (_activeWheelIdx == -1 || _wheels.empty()) {
		return 0.0f;
	}
	return Config::Control::Wheel::CursorRadiusPerEntry * _wheels[_activeWheelIdx]->GetNumEntries();
}

// Add these implementations to Wheeler.cpp:

bool Wheeler::ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	for (auto& wheel : _wheels) {
		if (wheel->ContainsItem(a_form, a_uniqueID)) {
			return true;
		}
	}

	return false;
}

bool Wheeler::RemoveItemFromWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);

	bool removed = false;
	for (auto& wheel : _wheels) {
		if (wheel->RemoveItem(a_form, a_uniqueID)) {
			removed = true;
			// Don't break - remove from all wheels
		}
	}

	return removed;
}

bool Wheeler::IsItemInWheels(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		logger::trace("IsItemInWheels: form is null");
		return false;
	}

	logger::trace("IsItemInWheels: Checking FormID {:08X}, uniqueID {}", a_form->GetFormID(), a_uniqueID);

	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	logger::trace("IsItemInWheels: Total wheels: {}", _wheels.size());

	for (size_t i = 0; i < _wheels.size(); i++) {
		auto& wheel = _wheels[i];
		if (!wheel) {
			continue;
		}

		logger::trace("IsItemInWheels: Checking wheel {}", i);

		if (wheel->ContainsItem(a_form, a_uniqueID)) {
			logger::info("IsItemInWheels: Found item in wheel {}!", i);
			return true;
		}
	}

	logger::trace("IsItemInWheels: Item not found in any wheel");
	return false;
}



void Wheeler::CleanupEmptyWheels()
{
	//std::unique_lock<std::shared_mutex> lock(_wheelDataLock);

	//// Never remove the last wheel
	//if (_wheels.size() <= 1) {
	//	return;
	//}

	//// Remove all empty wheels except if it would leave us with 0 wheels
	//for (int i = _wheels.size() - 1; i >= 0; i--) {
	//	if (_wheels.size() <= 1) {
	//		break;  // Keep at least one wheel
	//	}

	//	if (_wheels[i]->IsEmpty()) {
	//		logger::info("Wheeler: Removing empty wheel at index {}", i);
	//		_wheels.erase(_wheels.begin() + i);

	//		// Adjust active wheel index if necessary
	//		if (_activeWheelIdx >= _wheels.size()) {
	//			_activeWheelIdx = _wheels.size() - 1;
	//		}

	//		Utils::NotificationMessage("Empty wheel removed");
	//	}
	//}
}

// Add to Wheeler class - put this before SmartAddItem
namespace
{
	enum class WheelCategory
	{
		All = 0,   // Wheel 0: All favorites
		Gear = 1,  // Wheel 1: Weapons, Armor, Lights, Ammo
		Aid = 2,   // Wheel 2: Potions, Food, Ingredients, Misc
		Magic = 3  // Wheel 3: Spells, Shouts, Scrolls
	};

	WheelCategory GetItemCategory(std::shared_ptr<WheelItem> item)
	{
		if (!item) {
			return WheelCategory::All;
		}

		nlohmann::json j;
		item->SerializeIntoJsonObj(j);

		if (!j.contains("formID")) {
			return WheelCategory::All;
		}

		RE::FormID formID = j["formID"].get<RE::FormID>();
		auto form = RE::TESForm::LookupByID(formID);
		if (!form) {
			return WheelCategory::All;
		}

		RE::FormType formType = form->GetFormType();

		switch (formType) {
		case RE::FormType::Weapon:
		case RE::FormType::Armor:
		case RE::FormType::Light:
		case RE::FormType::Ammo:
			return WheelCategory::Gear;

		case RE::FormType::AlchemyItem:
		case RE::FormType::Misc:
		case RE::FormType::Book:
		case RE::FormType::KeyMaster:
		case RE::FormType::SoulGem:
		case RE::FormType::Apparatus:
		case RE::FormType::Ingredient:
			return WheelCategory::Aid;

		case RE::FormType::Spell:
		case RE::FormType::Shout:
		case RE::FormType::Scroll:
			return WheelCategory::Magic;

		default:
			return WheelCategory::All;
		}
	}
}


bool Wheeler::SmartAddItem(std::shared_ptr<WheelItem> item, bool useCategoryWheels)
{
	if (!item) {
		return false;
	}

	std::unique_lock<std::shared_mutex> lock(_wheelDataLock);

	// CRITICAL SAFETY CHECK: If wheels are somehow empty, create defaults
	if (_wheels.empty()) {
		logger::error("Wheeler::SmartAddItem: Wheels are empty! Creating default wheels...");
		lock.unlock();
		SetupDefaultWheels();
		lock.lock();

		if (_wheels.empty()) {
			logger::error("Wheeler::SmartAddItem: Failed to create wheels!");
			return false;
		}
	}


	// Vampire Lord mode: ensure single wheel exists
	if (!useCategoryWheels) {
		if (_wheels.empty()) {
			_wheels.push_back(std::make_unique<Wheel>());
			_activeWheelIdx = 0;
			logger::info("Wheeler::SmartAddItem: Created single wheel for vampire lord mode");
		}

		bool added = false;

		// PHASE 1: Try to fill existing empty entries
		for (int i = 0; i < _wheels[0]->GetNumEntries(); i++) {
			auto entry = _wheels[0]->GetEntry(i);
			if (entry && entry->IsEmpty()) {
				entry->PushItem(item);
				added = true;
				logger::info("Wheeler::SmartAddItem: Added to empty entry {} (vampire lord mode)", i);
				break;
			}
		}

		// PHASE 2: Try to add new entry if wheel has capacity
		if (!added && _wheels[0]->CanAddEntry()) {
			auto newEntry = std::make_unique<WheelEntry>();
			newEntry->PushItem(item);
			_wheels[0]->PushEntry(std::move(newEntry));
			added = true;
			logger::info("Wheeler::SmartAddItem: Added to new entry in wheel 0 (vampire lord mode)");
		}

		// PHASE 3: Wheel is full - just log warning, don't create more wheels
		if (!added) {
			logger::warn("Wheeler::SmartAddItem: Vampire lord wheel is full, cannot add item");
		}

		return added;
	}

	// Normal mode: use category-based distribution
	// Ensure we have at least 4 wheels
	while (_wheels.size() < 4) {
		_wheels.push_back(std::make_unique<Wheel>());
		logger::info("Wheeler::SmartAddItem: Created wheel {} to reach 4 wheels", _wheels.size() - 1);
	}

	WheelCategory category = GetItemCategory(item);

	// Determine target wheels based on category
	std::vector<size_t> targetWheels;

	// Always add to "All" wheel (wheel 0)
	targetWheels.push_back(0);

	// Add to category-specific wheel
	if (category == WheelCategory::Gear) {
		targetWheels.push_back(1);
	} else if (category == WheelCategory::Aid) {
		targetWheels.push_back(2);
	} else if (category == WheelCategory::Magic) {
		targetWheels.push_back(3);
	}

	// Add the item to ALL target wheels
	bool allAdded = true;
	for (size_t wheelIdx : targetWheels) {
		bool addedToThisWheel = false;

		if (wheelIdx >= _wheels.size()) {
			allAdded = false;
			continue;
		}

		auto& wheel = _wheels[wheelIdx];

		// PHASE 1: Try to fill existing empty entry in this wheel
		for (int i = 0; i < wheel->GetNumEntries(); i++) {
			auto entry = wheel->GetEntry(i);
			if (entry && entry->IsEmpty()) {
				entry->PushItem(item);
				addedToThisWheel = true;
				logger::info("Wheeler::SmartAddItem: Added to empty entry {} in wheel {}", i, wheelIdx);
				break;
			}
		}

		// PHASE 2: Try to add new entry to this wheel if it has capacity
		if (!addedToThisWheel && wheel->CanAddEntry()) {
			auto newEntry = std::make_unique<WheelEntry>();
			newEntry->PushItem(item);
			wheel->PushEntry(std::move(newEntry));
			addedToThisWheel = true;
			logger::info("Wheeler::SmartAddItem: Added to new entry in wheel {}", wheelIdx);
		}

		// PHASE 3: This wheel is full - create overflow wheel if this is the last target wheel
		if (!addedToThisWheel && wheelIdx == targetWheels.back()) {
			_wheels.push_back(std::make_unique<Wheel>());
			size_t newWheelIdx = _wheels.size() - 1;

			auto newEntry = std::make_unique<WheelEntry>();
			newEntry->PushItem(item);
			_wheels[newWheelIdx]->PushEntry(std::move(newEntry));
			addedToThisWheel = true;
			logger::info("Wheeler::SmartAddItem: Target wheels full - created new wheel {} and added item", newWheelIdx);
		}

		if (!addedToThisWheel) {
			allAdded = false;
			logger::warn("Wheeler::SmartAddItem: Failed to add item to wheel {}", wheelIdx);
		}
	}

	return allAdded;
}

void Wheeler::RemoveEmptySlots()
{
	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	// Do nothing if no wheels present
	if (_wheels.empty()) {
		logger::info("Wheeler::RemoveEmptySlots: No wheels present, nothing to clean");
		return;
	}

	logger::info("Wheeler::RemoveEmptySlots: Cleaning empty slots from {} wheel(s)", _wheels.size());

	// Iterate through all wheels
	for (size_t i = 0; i < _wheels.size(); i++) {
		auto& wheel = _wheels[i];
		if (!wheel) {
			continue;
		}

		int entriesBeforeClean = wheel->GetNumEntries();
		wheel->RemoveEmptyEntries();
		int entriesAfterClean = wheel->GetNumEntries();

		if (entriesBeforeClean != entriesAfterClean) {
			logger::info("Wheeler::RemoveEmptySlots: Wheel {} had {} entries, now has {} entries",
				i, entriesBeforeClean, entriesAfterClean);
		}
	}
}

Wheeler::DefaultWheelConfig Wheeler::GetDefaultConfig()
{
	std::lock_guard<std::mutex> lock(_initMutex);
	return _defaultConfig;
}

bool Wheeler::SetDefaultConfig(const DefaultWheelConfig& config)
{
	// Validate the config before accepting it
	if (config.numWheels < config.minWheels) {
		logger::error("SetDefaultConfig: numWheels ({}) < minWheels ({})",
			config.numWheels, config.minWheels);
		return false;
	}

	if (config.numWheels > config.maxWheels) {
		logger::error("SetDefaultConfig: numWheels ({}) > maxWheels ({})",
			config.numWheels, config.maxWheels);
		return false;
	}

	if (config.entriesPerWheel < config.minEntries) {
		logger::error("SetDefaultConfig: entriesPerWheel ({}) < minEntries ({})",
			config.entriesPerWheel, config.minEntries);
		return false;
	}

	if (config.entriesPerWheel > config.maxEntries) {
		logger::error("SetDefaultConfig: entriesPerWheel ({}) > maxEntries ({})",
			config.entriesPerWheel, config.maxEntries);
		return false;
	}

	if (config.minWheels < 1) {
		logger::error("SetDefaultConfig: minWheels must be at least 1");
		return false;
	}

	std::lock_guard<std::mutex> lock(_initMutex);
	_defaultConfig = config;

	logger::info("SetDefaultConfig: Updated - {} wheels with {} entries each",
		config.numWheels, config.entriesPerWheel);

	// Mark as uninitialized so next EnsureWheelsInitialized() will rebuild
	_wheelsInitialized = false;

	return true;
}

bool Wheeler::MatchesDefaultSetup()
{
	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	auto config = GetDefaultConfig();

	// Check wheel count
	if (_wheels.size() != config.numWheels) {
		logger::trace("MatchesDefaultSetup: Have {} wheels, expected {}",
			_wheels.size(), config.numWheels);
		return false;
	}

	// Check each wheel has the expected number of entries
	for (size_t i = 0; i < _wheels.size(); i++) {
		if (!_wheels[i]) {
			logger::trace("MatchesDefaultSetup: Wheel {} is null", i);
			return false;
		}

		int numEntries = _wheels[i]->GetNumEntries();
		if (numEntries != config.entriesPerWheel) {
			logger::trace("MatchesDefaultSetup: Wheel {} has {} entries, expected {}",
				i, numEntries, config.entriesPerWheel);
			return false;
		}
	}

	return true;
}

bool Wheeler::ValidateWheelsState(bool requireMinimumSetup)
{
	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	auto config = GetDefaultConfig();

	// Check 1: Do we have any wheels?
	if (_wheels.empty()) {
		logger::warn("ValidateWheelsState: No wheels present");
		return false;
	}

	// Check 2: Do we meet minimum wheel count?
	if (_wheels.size() < config.minWheels) {
		logger::warn("ValidateWheelsState: Only {} wheels, minimum required is {}",
			_wheels.size(), config.minWheels);
		return false;
	}

	// Check 3: Sanity check - not too many wheels
	if (_wheels.size() > config.maxWheels) {
		logger::error("ValidateWheelsState: {} wheels exceeds maximum of {}",
			_wheels.size(), config.maxWheels);
		return false;
	}

	// Check 4: Are all wheel pointers valid?
	for (size_t i = 0; i < _wheels.size(); i++) {
		if (!_wheels[i]) {
			logger::error("ValidateWheelsState: Wheel {} is null pointer!", i);
			return false;
		}
	}

	// Check 5: If we require minimum setup, validate structure
	if (requireMinimumSetup) {
		// For minimum setup, we expect at least the default configuration
		if (_wheels.size() < config.numWheels) {
			logger::warn("ValidateWheelsState: Only {} wheels, expected at least {}",
				_wheels.size(), config.numWheels);
			return false;
		}

		// Check each wheel meets minimum entry requirements
		size_t wheelsToCheck = (_wheels.size() < (size_t)config.numWheels) ? _wheels.size() : (size_t)config.numWheels;
		for (size_t i = 0; i < wheelsToCheck; i++) {
			int numEntries = _wheels[i]->GetNumEntries();

			// Check against minimum
			if (numEntries < config.minEntries) {
				logger::warn("ValidateWheelsState: Wheel {} has {} entries, minimum is {}",
					i, numEntries, config.minEntries);
				return false;
			}

			// For the default wheels, expect the full entry count
			if (numEntries < config.entriesPerWheel) {
				logger::warn("ValidateWheelsState: Wheel {} has {} entries, expected at least {}",
					i, numEntries, config.entriesPerWheel);
				return false;
			}
		}
	} else {
		// Just validate entries are within sane bounds
		for (size_t i = 0; i < _wheels.size(); i++) {
			int numEntries = _wheels[i]->GetNumEntries();

			if (numEntries < config.minEntries) {
				logger::warn("ValidateWheelsState: Wheel {} has {} entries, below minimum {}",
					i, numEntries, config.minEntries);
				return false;
			}

			if (numEntries > config.maxEntries) {
				logger::error("ValidateWheelsState: Wheel {} has {} entries, exceeds maximum {}",
					i, numEntries, config.maxEntries);
				return false;
			}
		}
	}

	// Check 6: Validate active wheel index
	if (_activeWheelIdx < 0 || _activeWheelIdx >= _wheels.size()) {
		logger::error("ValidateWheelsState: Invalid active wheel index {} (have {} wheels)",
			_activeWheelIdx, _wheels.size());
		return false;
	}

	return true;
}

bool Wheeler::ValidateWheelIntegrity()
{
	std::shared_lock<std::shared_mutex> lock(_wheelDataLock);

	auto config = GetDefaultConfig();

	if (_wheels.empty()) {
		return false;
	}

	// Check for corrupted wheel data
	for (size_t i = 0; i < _wheels.size(); i++) {
		auto& wheel = _wheels[i];
		if (!wheel) {
			logger::error("ValidateWheelIntegrity: Wheel {} is null", i);
			return false;
		}

		// Try to get number of entries - this will catch some corruption
		try {
			int numEntries = wheel->GetNumEntries();

			// Sanity check using config bounds
			if (numEntries < 0 || numEntries > config.maxEntries) {
				logger::error("ValidateWheelIntegrity: Wheel {} has invalid entry count: {}",
					i, numEntries);
				return false;
			}

			// Validate each entry pointer
			for (int j = 0; j < numEntries; j++) {
				auto entry = wheel->GetEntry(j);
				if (!entry) {
					logger::error("ValidateWheelIntegrity: Wheel {} entry {} is null", i, j);
					return false;
				}

				// Optional: Validate entry contents
				try {
					int numItems = entry->GetNumItems();
					if (numItems < 0 || numItems > 100) {
						logger::error("ValidateWheelIntegrity: Wheel {} entry {} has invalid item count: {}",
							i, j, numItems);
						return false;
					}
				} catch (const std::exception& e) {
					logger::error("ValidateWheelIntegrity: Exception validating wheel {} entry {}: {}",
						i, j, e.what());
					return false;
				}
			}
		} catch (const std::exception& e) {
			logger::error("ValidateWheelIntegrity: Exception checking wheel {}: {}", i, e.what());
			return false;
		}
	}

	return true;
}

bool Wheeler::EnsureWheelsInitialized()
{
	// Quick check without lock first
	{
		std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
		if (_wheelsInitialized && ValidateWheelsState(true)) {
			return true;
		}
	}

	// Need to initialize - use separate mutex to prevent deadlock
	std::lock_guard<std::mutex> initLock(_initMutex);

	// Double-check after acquiring init lock
	{
		std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
		if (_wheelsInitialized && ValidateWheelsState(true)) {
			return true;
		}
	}

	logger::warn("EnsureWheelsInitialized: Wheels not properly initialized, setting up defaults");

	// Check if we need to clear corrupted data
	bool needsClear = false;
	{
		std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
		if (!_wheels.empty() && !ValidateWheelIntegrity()) {
			logger::error("EnsureWheelsInitialized: Detected corrupted wheels, clearing");
			needsClear = true;
		}
	}

	if (needsClear) {
		Clear();
	}

	// Now set up defaults
	SetupDefaultWheels();

	// Validate the setup worked
	{
		std::shared_lock<std::shared_mutex> lock(_wheelDataLock);
		if (!ValidateWheelsState(true)) {
			logger::error("EnsureWheelsInitialized: Failed to create valid default wheels!");
			_wheelsInitialized = false;
			return false;
		}
	}

	_wheelsInitialized = true;
	logger::info("EnsureWheelsInitialized: Successfully initialized wheels");
	return true;
}

