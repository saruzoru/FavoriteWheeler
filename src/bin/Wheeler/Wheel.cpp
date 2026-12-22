// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "bin/Rendering/Drawer.h"

#include "Wheel.h"
#include "WheelEntry.h"
#include "bin/Config.h"
#include "bin/Rendering/TextureManager.h"

Wheel::Wheel() {}
Wheel::~Wheel()
{
	this->Clear();
}

void Wheel::Draw(ImVec2 a_wheelCenter, float a_cursorAngle, bool a_cursorCentered, RE::TESObjectREFR::InventoryItemMap& a_imap,
	DrawArgs a_drawArgs)
{
	try {
		using namespace Config::Styling::Wheel;

		static bool logged = false;
		if (!logged) {
			logger::info("=== WHEEL DRAW ===");
			logger::info("wheelCenter: {}, {}", a_wheelCenter.x, a_wheelCenter.y);
			logger::info("InnerCircleRadius: {}", InnerCircleRadius);
			logger::info("OuterCircleRadius: {}", OuterCircleRadius);
			logged = true;
		}

		if (!UseGeometricPrimitiveForBackgroundTexture) {
			Texture::Image backgroundTexture = Texture::GetIconImage(Texture::icon_image_type::wheel_background);
			Drawer::draw_texture(backgroundTexture.texture,
				a_wheelCenter,
				0, 0,
				ImVec2(backgroundTexture.width * WheelBackgroundTextureScale, backgroundTexture.height * WheelBackgroundTextureScale),
				C_SKYRIMWHITE,
				a_drawArgs);
		}
		if (this->IsEmpty()) {
			Drawer::draw_text(a_wheelCenter.x, a_wheelCenter.y, "Empty Wheel", C_SKYRIMWHITE, 40.f, a_drawArgs);
			return;
		}
		float cursorIndicatorAngle = a_cursorAngle;

		using entryRuntimeData = std::pair<ImVec2, bool>;
		std::vector<entryRuntimeData> entryRuntimeDataVec;

		for (int entryIdx = 0; entryIdx < this->_entries.size(); entryIdx++) {
			const float entryArcSpan = 2 * IM_PI / _entries.size();

			const float innerSpacingRad = InnerSpacing / InnerCircleRadius / 2;
			float entryInnerAngleMin = entryArcSpan * (entryIdx - 0.5f) + innerSpacingRad + IM_PI / 2;
			float entryInnerAngleMax = entryArcSpan * (entryIdx + 0.5f) - innerSpacingRad + IM_PI / 2;

			float entryOuterAngleMin = entryArcSpan * (entryIdx - 0.5f) + innerSpacingRad * (InnerCircleRadius / OuterCircleRadius) + IM_PI / 2;
			float entryOuterAngleMax = entryArcSpan * (entryIdx + 0.5f) - innerSpacingRad * (InnerCircleRadius / OuterCircleRadius) + IM_PI / 2;

			if (entryInnerAngleMax > IM_PI * 2) {
				entryInnerAngleMin -= IM_PI * 2;
				entryInnerAngleMax -= IM_PI * 2;
			}

			if (entryOuterAngleMax > IM_PI * 2) {
				entryOuterAngleMin -= IM_PI * 2;
				entryOuterAngleMax -= IM_PI * 2;
			}
			bool hovered = false;
			if (!a_cursorCentered) {
				bool updatedActiveEntry = false;
				if (a_cursorAngle >= entryInnerAngleMin) {
					if (a_cursorAngle < entryInnerAngleMax) {
						if (entryIdx != _hoveredEntryIdx) {
							_hoveredEntryIdx = entryIdx;
							updatedActiveEntry = true;
						}
					}
				} else if (a_cursorAngle + 2 * IM_PI < entryInnerAngleMax && a_cursorAngle + 2 * IM_PI >= entryInnerAngleMin) {
					if (entryIdx != _hoveredEntryIdx) {
						_hoveredEntryIdx = entryIdx;
						updatedActiveEntry = true;
					}
				}
				if (updatedActiveEntry) {
#undef PlaySound
					RE::PlaySound(Config::Sound::SD_ENTRYSWITCH);
#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif
				}
				hovered = _hoveredEntryIdx == entryIdx;
			}

			float t1 = (OuterCircleRadius - InnerCircleRadius) / 2;
			float t2 = InnerCircleRadius + t1;
			float rad = (entryInnerAngleMax - entryInnerAngleMin) / 2 + entryInnerAngleMin;
			ImVec2 entryCenter = ImVec2(
				a_wheelCenter.x + t2 * cosf(rad),
				a_wheelCenter.y + t2 * sinf(rad));

			if (hovered) {
				if (Config::Animation::SnappyCursorIndicator) {
					cursorIndicatorAngle = rad;
				}
			}

			int numArcSegments = (int)(256 * entryArcSpan / (2 * IM_PI)) + 1;

			std::unique_ptr<WheelEntry>& wheelEntry = _entries[entryIdx];

			wheelEntry->UpdateAnimation(a_imap, innerSpacingRad,
				entryInnerAngleMin, entryInnerAngleMax,
				entryOuterAngleMin, entryOuterAngleMax, hovered);

			const float radiusMod = wheelEntry->GetRadiusMod();
			entryCenter.x += radiusMod * cosf(rad);
			entryCenter.y += radiusMod * sinf(rad);

			wheelEntry->DrawBackGround(a_wheelCenter, entryCenter,
				innerSpacingRad,
				entryInnerAngleMin, entryInnerAngleMax,
				entryOuterAngleMin, entryOuterAngleMax, hovered, numArcSegments, a_imap, a_drawArgs);

			entryRuntimeDataVec.push_back(std::make_pair(entryCenter, hovered));
		}

		for (int entryIdx = 0; entryIdx < entryRuntimeDataVec.size(); entryIdx++) {
			_entries[entryIdx]->DrawSlotAndHighlight(a_wheelCenter, entryRuntimeDataVec[entryIdx].first, entryRuntimeDataVec[entryIdx].second, a_imap, a_drawArgs);
		}

		if (!a_cursorCentered) {
			float cursorIndicatorToCenterDist = InnerCircleRadius - CursorIndicatorDist;
			Drawer::draw_arc(a_wheelCenter,
				cursorIndicatorToCenterDist - (CusorIndicatorArcWidth / 2),
				cursorIndicatorToCenterDist + (CusorIndicatorArcWidth / 2),
				cursorIndicatorAngle - (CursorIndicatorArcAngle / 2), cursorIndicatorAngle + (CursorIndicatorArcAngle / 2),
				cursorIndicatorAngle - (CursorIndicatorArcAngle / 2), cursorIndicatorAngle + (CursorIndicatorArcAngle / 2),
				CursorIndicatorColor,
				32, a_drawArgs);
			ImVec2 cursorIndicatorTriPts[3];
			if (Config::Styling::Wheel::CursorIndicatorInwardFacing) {
				cursorIndicatorTriPts[0] = { cursorIndicatorToCenterDist - (CusorIndicatorArcWidth / 2), +CursorIndicatorTriangleSideLength };
				cursorIndicatorTriPts[1] = { cursorIndicatorToCenterDist - (CusorIndicatorArcWidth / 2), -CursorIndicatorTriangleSideLength };
				cursorIndicatorTriPts[2] = { cursorIndicatorToCenterDist - (CusorIndicatorArcWidth / 2) - CursorIndicatorTriangleSideLength, 0 };
			} else {
				cursorIndicatorTriPts[0] = { cursorIndicatorToCenterDist + (CusorIndicatorArcWidth / 2), +CursorIndicatorTriangleSideLength };
				cursorIndicatorTriPts[1] = { cursorIndicatorToCenterDist + (CusorIndicatorArcWidth / 2), -CursorIndicatorTriangleSideLength };
				cursorIndicatorTriPts[2] = { cursorIndicatorToCenterDist + (CusorIndicatorArcWidth / 2) + CursorIndicatorTriangleSideLength, 0 };
			}
			for (ImVec2& pos : cursorIndicatorTriPts) {
				pos = ImRotate(pos, cos(cursorIndicatorAngle), sin(cursorIndicatorAngle));
			}
			Drawer::draw_triangle_filled(cursorIndicatorTriPts[0] + a_wheelCenter, cursorIndicatorTriPts[1] + a_wheelCenter, cursorIndicatorTriPts[2] + a_wheelCenter, CursorIndicatorColor, a_drawArgs);
		}
	} catch (const std::exception& e) {
		logger::error("Exception in Wheel::Draw: {}", e.what());
	}
}
void Wheel::PushEntry(std::unique_ptr<WheelEntry> a_entry)
{
	std::unique_lock<std::shared_mutex> lock(_lock);
	this->_entries.push_back(std::move(a_entry));
}

void Wheel::PushEmptyEntry()
{
	this->PushEntry(std::make_unique<WheelEntry>());
}

bool Wheel::IsEmpty()
{
	std::shared_lock<std::shared_mutex> lock(_lock);
	return this->_entries.empty();
}

void Wheel::Clear()
{
	std::unique_lock<std::shared_mutex> lock(_lock);
	this->_entries.clear();
}

void Wheel::PrevItemInHoveredEntry()
{
	if (_hoveredEntryIdx < 0 || _hoveredEntryIdx >= this->_entries.size()) {
		return;
	}
	this->_entries[_hoveredEntryIdx]->PrevItem();
}

void Wheel::NextItemInHoveredEntry()
{
	if (_hoveredEntryIdx < 0 || _hoveredEntryIdx >= this->_entries.size()) {
		return;
	}
	this->_entries[_hoveredEntryIdx]->NextItem();
}

void Wheel::ResetAnimation()
{
	std::shared_lock<std::shared_mutex> lock(_lock);
	for (auto& entry : this->_entries) {
		entry->ResetAnimation();
	}
}

void Wheel::ActivateHoveredEntryPrimary(bool a_editMode)
{
	WheelEntry* entryPtr = nullptr;

	{
		std::shared_lock<std::shared_mutex> lock(_lock);
		if (_hoveredEntryIdx < 0 || _hoveredEntryIdx >= this->_entries.size()) {
			return;
		}
		entryPtr = this->_entries[_hoveredEntryIdx].get();
	}

	if (entryPtr) {
		entryPtr->ActivateItemPrimary(a_editMode);
	}
}

void Wheel::ActivateHoveredEntrySecondary(bool a_editMode)
{
	WheelEntry* entryPtr = nullptr;
	bool isEmpty = false;

	{
		std::unique_lock<std::shared_mutex> lock(_lock);
		if (_hoveredEntryIdx < 0 || _hoveredEntryIdx >= this->_entries.size()) {
			return;
		}

		std::unique_ptr<WheelEntry>& entry = this->_entries[_hoveredEntryIdx];
		isEmpty = entry->IsEmpty();

		if (isEmpty) {
			this->_entries.erase(this->_entries.begin() + _hoveredEntryIdx);
			return;
		}

		entryPtr = this->_entries[_hoveredEntryIdx].get();
	}

	if (entryPtr) {
		entryPtr->ActivateItemSecondary(a_editMode);
	}
}

void Wheel::ActivateHoveredEntrySpecial(bool a_editMode)
{
	WheelEntry* entryPtr = nullptr;

	{
		std::shared_lock<std::shared_mutex> lock(_lock);
		if (_hoveredEntryIdx < 0 || _hoveredEntryIdx >= this->_entries.size() || a_editMode) {
			return;
		}
		entryPtr = this->_entries[_hoveredEntryIdx].get();
	}

	if (entryPtr) {
		entryPtr->ActivateItemSpecial(a_editMode);
	}
}

void Wheel::MoveHoveredEntryForward()
{
	std::unique_lock<std::shared_mutex> lock(_lock);
	if (_hoveredEntryIdx < 0 || this->_entries.empty()) {
		return;
	}
	int target = _hoveredEntryIdx == this->_entries.size() - 1 ? 0 : _hoveredEntryIdx + 1;
	std::swap(this->_entries[_hoveredEntryIdx], this->_entries[target]);
}

void Wheel::MoveHoveredEntryBack()
{
	std::unique_lock<std::shared_mutex> lock(_lock);
	if (_hoveredEntryIdx < 0 || this->_entries.empty()) {
		return;
	}
	int target = _hoveredEntryIdx == 0 ? this->_entries.size() - 1 : _hoveredEntryIdx - 1;
	std::swap(this->_entries[_hoveredEntryIdx], this->_entries[target]);
}

void Wheel::SerializeIntoJsonObj(nlohmann::json& j_wheel)
{
	j_wheel["entries"] = nlohmann::json::array();
	for (const std::unique_ptr<WheelEntry>& entry : this->_entries) {
		nlohmann::json j_entry;

		entry->SerializeIntoJsonObj(j_entry);

		j_wheel["entries"].push_back(j_entry);
	}
}

std::unique_ptr<Wheel> Wheel::SerializeFromJsonObj(const nlohmann::json& j_wheel, SKSE::SerializationInterface* a_intfc)
{
	std::unique_ptr<Wheel> wheel = std::make_unique<Wheel>();
	nlohmann::json j_entries = j_wheel["entries"];
	for (const auto& j_entry : j_entries) {
		std::unique_ptr<WheelEntry> entry = WheelEntry::SerializeFromJsonObj(j_entry, a_intfc);
		wheel->PushEntry(std::move(entry));
	}
	return std::move(wheel);
}

void Wheel::SetHoveredEntryIndex(int a_index)
{
	this->_hoveredEntryIdx = a_index;
}

int Wheel::GetNumEntries()
{
	return this->_entries.size();
}

bool Wheel::ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::shared_lock<std::shared_mutex> lock(_lock);

	for (auto& entry : _entries) {
		if (entry->ContainsItem(a_form, a_uniqueID)) {
			return true;
		}
	}

	return false;
}

bool Wheel::RemoveItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::unique_lock<std::shared_mutex> lock(_lock);

	bool removed = false;
	for (auto& entry : _entries) {
		if (entry->RemoveItem(a_form, a_uniqueID)) {
			removed = true;

		}
	}

	return removed;
}

WheelEntry* Wheel::GetEntry(int index)
{
	std::shared_lock<std::shared_mutex> lock(_lock);

	if (index >= 0 && index < _entries.size()) {
		return _entries[index].get();
	}

	return nullptr;
}

bool Wheel::IsFull()
{
	std::shared_lock<std::shared_mutex> lock(_lock);

	if (Config::Control::Wheel::MaxEntriesPerWheel == 0) {
		return false;
	}

	return _entries.size() >= Config::Control::Wheel::MaxEntriesPerWheel;
}

bool Wheel::CanAddEntry()
{
	return true;
}

void Wheel::RemoveEmptyEntries()
{
	std::unique_lock<std::shared_mutex> lock(_lock);

	for (int i = _entries.size() - 1; i >= 0; i--) {
		if (_entries[i] && _entries[i]->IsEmpty()) {
			logger::info("Wheel: Removing empty entry at index {}", i);
			_entries.erase(_entries.begin() + i);

			if (i < _hoveredEntryIdx) {
				_hoveredEntryIdx--;
			} else if (i == _hoveredEntryIdx) {
				_hoveredEntryIdx = -1;
			}
		}
	}

	if (_hoveredEntryIdx >= _entries.size()) {
		_hoveredEntryIdx = _entries.empty() ? -1 : _entries.size() - 1;
	}
}
