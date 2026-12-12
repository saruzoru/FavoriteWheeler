// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "bin/Rendering/Drawer.h"

#include "WheelEntry.h"
#include "WheelItems/WheelItem.h"
#include "WheelItems/WheelItemFactory.h"
#include "WheelItems/WheelItemMutable.h"
#include "WheelItems/WheelItemShout.h"
#include "bin/FavoritesSync.h"
#include "bin/Wheeler/Wheeler.h"
#include "nlohmann/json.hpp"

void WheelEntry::UpdateAnimation(RE::TESObjectREFR::InventoryItemMap& imap, float innerSpacingRad, float entryInnerAngleMin, float entryInnerAngleMax, float entryOuterAngleMin, float entryOuterAngleMax, bool hovered)
{
	using namespace Config::Styling::Wheel;
	bool active = this->IsActive(imap);
	if (hovered) {
		if (!_prevHovered) {
			float expandSize = Config::Animation::EntryHighlightExpandScale * (OuterCircleRadius - InnerCircleRadius);
			_arcRadiusIncInterpolator.InterpolateTo(expandSize, Config::Animation::EntryHighlightExpandTime);
			_arcOuterAngleIncInterpolator.InterpolateTo(innerSpacingRad * (InnerCircleRadius / OuterCircleRadius), Config::Animation::EntryHighlightExpandTime);
			_arcInnerAngleIncInterpolator.InterpolateTo(innerSpacingRad, Config::Animation::EntryHighlightExpandTime);
			_prevHovered = true;
		}
	} else {
		if (_prevHovered != false) {
			_prevHovered = false;
			_arcRadiusIncInterpolator.InterpolateTo(0, Config::Animation::EntryHighlightRetractTime);
			_arcOuterAngleIncInterpolator.InterpolateTo(0, Config::Animation::EntryHighlightRetractTime);
			_arcInnerAngleIncInterpolator.InterpolateTo(0, Config::Animation::EntryHighlightRetractTime);
		}
	}
}

void WheelEntry::DrawBackGround(
	const ImVec2 wheelCenter, const ImVec2 entryCenter,
	float innerSpacingRad,
	float entryInnerAngleMin, float entryInnerAngleMax,
	float entryOuterAngleMin, float entryOuterAngleMax,
	bool hovered,
	int numArcSegments, RE::TESObjectREFR::InventoryItemMap& inv, DrawArgs a_drawARGS)
{
	bool active = this->IsActive(inv);

	using namespace Config::Styling::Wheel;

	if (UseGeometricPrimitiveForBackgroundTexture) {
		float mainArcOuterBoundRadius = OuterCircleRadius;
		mainArcOuterBoundRadius += _arcRadiusIncInterpolator.GetValue();
		mainArcOuterBoundRadius += _arcRadiusBounceInterpolator.GetValue();

		float entryInnerAngleMinUpdated = entryInnerAngleMin - _arcInnerAngleIncInterpolator.GetValue() * 2;
		float entryInnerAngleMaxUpdated = entryInnerAngleMax + _arcInnerAngleIncInterpolator.GetValue() * 2;
		float entryOuterAngleMinUpdated = entryOuterAngleMin - _arcOuterAngleIncInterpolator.GetValue() * 2;
		float entryOuterAngleMaxUpdated = entryOuterAngleMax + _arcOuterAngleIncInterpolator.GetValue() * 2;

		Drawer::draw_arc_gradient(wheelCenter,
			InnerCircleRadius,
			mainArcOuterBoundRadius,
			entryInnerAngleMinUpdated, entryInnerAngleMaxUpdated,
			entryOuterAngleMinUpdated, entryOuterAngleMaxUpdated,
			hovered ? HoveredColorBegin : UnhoveredColorBegin,
			hovered ? HoveredColorEnd : UnhoveredColorEnd,
			numArcSegments, a_drawARGS);

		ImU32 arcColorBegin = active ? ActiveArcColorBegin : InActiveArcColorBegin;
		ImU32 arcColorEnd = active ? ActiveArcColorEnd : InActiveArcColorEnd;

		Drawer::draw_arc_gradient(wheelCenter,
			mainArcOuterBoundRadius,
			mainArcOuterBoundRadius + ActiveArcWidth,
			entryOuterAngleMinUpdated,
			entryOuterAngleMaxUpdated,
			entryOuterAngleMinUpdated,
			entryOuterAngleMaxUpdated,
			arcColorBegin,
			arcColorEnd,
			numArcSegments, a_drawARGS);
	} else {
		Texture::icon_image_type backgroundImageType = Texture::icon_image_type::slot_background;
		if (active) {
			backgroundImageType = Texture::icon_image_type::slot_active_background;
		} else if (hovered) {
			backgroundImageType = Texture::icon_image_type::slot_highlighted_background;
		}
		Texture::Image backgroundTexture = Texture::GetIconImage(backgroundImageType);

		// A name on 2 or 3 lines: move the part of the background below the first line down with it, so a
		// skin's frame (lines above and below the name) stays around the whole name. One frame behind the text.
		float extraTextHeight = 0.f;
		{
			std::shared_lock<std::shared_mutex> lock(this->_lock);
			if (_selectedItem >= 0 && static_cast<size_t>(_selectedItem) < _items.size()) {
				extraTextHeight = _items[_selectedItem]->GetSlotTextExtraHeight();
			}
		}
		Drawer::draw_texture_split(backgroundTexture.texture, entryCenter,
			ImVec2(backgroundTexture.width * Config::Styling::Item::Slot::BackgroundTexture::Scale, backgroundTexture.height * Config::Styling::Item::Slot::BackgroundTexture::Scale),
			Config::Styling::Item::Slot::Text::OffsetY, extraTextHeight, C_SKYRIMWHITE, a_drawARGS);
	}
}

void WheelEntry::DrawSlotAndHighlight(ImVec2 a_wheelCenter, ImVec2 a_entryCenter, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	try {
		if (a_hovered) {
			this->drawHighlight(a_wheelCenter, a_imap, a_drawArgs);
		}
		this->drawSlot(a_entryCenter, a_hovered, a_imap, a_drawArgs);
	} catch (std::exception& e) {
		logger::error("Exception in WheelEntry::DrawSlotAndHighlight: {}", e.what());
	}
}

void WheelEntry::drawSlot(ImVec2 a_center, bool a_hovered, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	try {
		std::shared_lock<std::shared_mutex> lock(this->_lock);

		if (_items.empty()) {
			return;
		}

		bool itemRemoved = false;

		for (int i = 0; i < _items.size(); ++i) {
			auto item = _items[i];
			if (auto shoutItem = std::dynamic_pointer_cast<WheelItemShout>(item)) {
				continue;
			}
			if (!item->IsAvailable(a_imap)) {
				_items.erase(_items.begin() + i);
				if (i < _selectedItem && _selectedItem > 0) {
					_selectedItem--;
				}
				i--;
				itemRemoved = true;
			}
		}

		if (_items.empty()) {
			return;
		}

		if (_selectedItem >= _items.size()) {
			_selectedItem = _items.size() - 1;
		}

		_items[_selectedItem]->DrawSlot(a_center, a_hovered, a_imap, a_drawArgs);
	} catch (const std::exception& e) {
		logger::error("Exception in WheelEntry::drawSlot: {}", e.what());
	}
}

void WheelEntry::drawHighlight(ImVec2 a_center, RE::TESObjectREFR::InventoryItemMap& a_imap, DrawArgs a_drawArgs)
{
	try {
		std::shared_lock<std::shared_mutex> lock(this->_lock);

		if (_items.size() == 0) {
			return;
		}
		_items[_selectedItem]->DrawHighlight(a_center, a_imap, a_drawArgs);
		if (_items.size() > 1) {
			Drawer::draw_text(
				a_center.x + Config::Styling::Entry::Highlight::Text::OffsetX,
				a_center.y + Config::Styling::Entry::Highlight::Text::OffsetY,
				fmt::format("{} / {}", _selectedItem + 1, _items.size()).data(),
				C_SKYRIMWHITE,
				Config::Styling::Entry::Highlight::Text::Size,
				a_drawArgs);
		}
	} catch (std::exception& e) {
		logger::error("Exception in WheelEntry::drawHighlight: {}", e.what());
	}
}

const float WheelEntry::GetRadiusMod()
{
	return this->_arcRadiusIncInterpolator.GetValue() + _arcRadiusBounceInterpolator.GetValue();
}

bool WheelEntry::IsActive(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	std::shared_lock<std::shared_mutex> lock(this->_lock);

	if (_items.size() == 0) {
		return false;
	}
	return _items[_selectedItem]->IsActive(a_inv);
}

bool WheelEntry::IsAvailable(RE::TESObjectREFR::InventoryItemMap& a_inv)
{
	std::shared_lock<std::shared_mutex> lock(this->_lock);

	if (_items.size() == 0) {
		return false;
	}
	return _items[_selectedItem]->IsAvailable(a_inv);
}

void WheelEntry::ActivateItemSecondary(bool editMode)
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);

	if (_items.size() == 0) {
		return;
	}

	if (!editMode) {
		_items[_selectedItem]->ActivateItemSecondary();
		_arcRadiusBounceInterpolator.InterpolateTo(
			Config::Animation::EntryInputBumpScale * (Config::Styling::Wheel::OuterCircleRadius - Config::Styling::Wheel::InnerCircleRadius),
			Config::Animation::EntryInputBumpTime);
	} else {
		// Edit mode: remove item
		logger::info("WheelEntry: Removing item in edit mode");

		std::shared_ptr<WheelItem> itemToDelete = _items[_selectedItem];

		nlohmann::json j_item;
		itemToDelete->SerializeIntoJsonObj(j_item);

		RE::FormID formID = 0;
		uint16_t uniqueID = 0;
		RE::TESBoundObject* form = nullptr;

		if (j_item.contains("formID")) {
			formID = j_item["formID"].get<RE::FormID>();
			form = RE::TESForm::LookupByID<RE::TESBoundObject>(formID);

			if (j_item.contains("uniqueID")) {
				uniqueID = j_item["uniqueID"].get<uint16_t>();
			}
		}

		_items.erase(_items.begin() + _selectedItem);

		if (_selectedItem > 0) {
			_selectedItem--;
		}

		// Check if entry is now empty
		bool entryIsEmpty = _items.empty();

		lock.unlock();

		if (form) {
			bool stillInWheeler = Wheeler::ContainsItem(form, uniqueID);

			if (!stillInWheeler) {
				FavoritesSync::RemoveFromFavorites(form, uniqueID);
			}
		}

		// If entry is empty, schedule wheel cleanup
		if (entryIsEmpty) {
			Wheeler::CleanupEmptyWheels();
		}
	}
}

void WheelEntry::ActivateItemPrimary(bool editMode)
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);

	if (!editMode) {
		if (_items.size() == 0) {
			return;
		}
		_items[_selectedItem]->ActivateItemPrimary();
		_arcRadiusBounceInterpolator.InterpolateTo(Config::Animation::EntryInputBumpScale * (Config::Styling::Wheel::OuterCircleRadius - Config::Styling::Wheel::InnerCircleRadius), Config::Animation::EntryInputBumpTime);
	} else {
		// Edit mode: replace item
		std::shared_ptr<WheelItem> newItem = WheelItemFactory::MakeWheelItemFromMenuHovered();
		if (newItem) {
			// Extract NEW item data
			nlohmann::json j_newItem;
			newItem->SerializeIntoJsonObj(j_newItem);

			RE::FormID newFormID = j_newItem.contains("formID") ? j_newItem["formID"].get<RE::FormID>() : 0;
			uint16_t newUniqueID = j_newItem.contains("uniqueID") ? j_newItem["uniqueID"].get<uint16_t>() : 0;
			auto newForm = RE::TESForm::LookupByID<RE::TESBoundObject>(newFormID);

			logger::info("WheelEntry: Adding item - FormID: {:08X}, UniqueID: {}", newFormID, newUniqueID);

			// If there's an existing item, extract its data before replacing
			RE::FormID oldFormID = 0;
			uint16_t oldUniqueID = 0;
			RE::TESBoundObject* oldForm = nullptr;

			if (!_items.empty() && _selectedItem < _items.size()) {
				std::shared_ptr<WheelItem> oldItem = _items[_selectedItem];
				nlohmann::json j_oldItem;
				oldItem->SerializeIntoJsonObj(j_oldItem);

				if (j_oldItem.contains("formID")) {
					oldFormID = j_oldItem["formID"].get<RE::FormID>();
					oldForm = RE::TESForm::LookupByID<RE::TESBoundObject>(oldFormID);
					if (j_oldItem.contains("uniqueID")) {
						oldUniqueID = j_oldItem["uniqueID"].get<uint16_t>();
					}
					logger::info("WheelEntry: Replacing old item - FormID: {:08X}, UniqueID: {}", oldFormID, oldUniqueID);
				}

				// Replace the item at this position
				_items[_selectedItem] = newItem;
			} else {
				// No item exists, just add it
				_items.push_back(newItem);
				_selectedItem = _items.size() - 1;
				logger::info("WheelEntry: No existing item, adding to new slot");
			}

			lock.unlock();

			// Favorite the new item
			if (newForm) {
				logger::info("WheelEntry: Calling AddToFavorites for new item");
				bool favorited = FavoritesSync::AddToFavorites(newForm, newUniqueID);
				if (favorited) {
					logger::info("WheelEntry: Successfully favorited new item");
				} else {
					logger::warn("WheelEntry: Failed to favorite new item or already favorited");
				}
			}

			// Check if old item should be unfavorited
			if (oldForm) {
				bool stillInWheeler = Wheeler::ContainsItem(oldForm, oldUniqueID);
				if (!stillInWheeler) {
					logger::info("WheelEntry: Old item not in any wheel, unfavoriting");
					FavoritesSync::RemoveFromFavorites(oldForm, oldUniqueID);
				} else {
					logger::info("WheelEntry: Old item still in another wheel, keeping favorited");
				}
			}
		} else {
			logger::warn("WheelEntry: Failed to create item from menu hover");
		}
	}
}

void WheelEntry::ActivateItemSpecial(bool editMode)
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);
	if (editMode || _items.size() == 0) {
		return;
	}
	_items[_selectedItem]->ActivateItemSpecial();
}

void WheelEntry::PrevItem()
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);

	_selectedItem--;
	if (_selectedItem < 0) {
		if (_items.size() > 1) {
			_selectedItem = _items.size() - 1;
		} else {
			_selectedItem = 0;
		}
	}
	if (_items.size() > 1) {
#undef PlaySound
		RE::PlaySound(Config::Sound::SD_ITEMSWITCH);
#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif
	}
}

void WheelEntry::NextItem()
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);

	_selectedItem++;
	if (_selectedItem >= _items.size()) {
		_selectedItem = 0;
	}
	if (_items.size() > 1) {
#undef PlaySound
		RE::PlaySound(Config::Sound::SD_ITEMSWITCH);
#ifdef UNICODE
#	define PlaySound PlaySoundW
#else
#	define PlaySound PlaySoundA
#endif
	}
}

bool WheelEntry::IsEmpty()
{
	std::shared_lock<std::shared_mutex> lock(this->_lock);
	return this->_items.empty();
}

int WheelEntry::GetNumItems()
{
	std::shared_lock<std::shared_mutex> lock(this->_lock);
	return this->_items.size();
}

WheelEntry::WheelEntry()
{
	_selectedItem = 0;
}

void WheelEntry::PushItem(std::shared_ptr<WheelItem> item)
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);
	this->_items.push_back(item);
}

WheelEntry::~WheelEntry()
{
	_items.clear();
}

int WheelEntry::GetSelectedItemIndex()
{
	std::shared_lock<std::shared_mutex> lock(this->_lock);
	return this->_selectedItem;
}

void WheelEntry::SerializeIntoJsonObj(nlohmann::json& j_entry)
{
	j_entry["items"] = nlohmann::json::array();
	for (std::shared_ptr<WheelItem> item : this->_items) {
		nlohmann::json j_item;
		item->SerializeIntoJsonObj(j_item);
		j_entry["items"].push_back(j_item);
	}
	j_entry["selecteditem"] = this->_selectedItem;
}

std::unique_ptr<WheelEntry> WheelEntry::SerializeFromJsonObj(const nlohmann::json& j_entry, SKSE::SerializationInterface* a_intfc)
{
	std::unique_ptr<WheelEntry> entry = std::make_unique<WheelEntry>();

	nlohmann::json j_items = j_entry["items"];
	try {
		for (const auto& j_item : j_items) {
			std::shared_ptr<WheelItem> item = WheelItemFactory::MakeWheelItemFromJsonObject(j_item, a_intfc);
			if (item) {
				entry->PushItem(std::move(item));
			}
		}
	} catch (std::exception exception) {
		logger::info("Exception serializing wheel entry: {}", exception.what());
	}
	int selectedItem = std::clamp(j_entry["selecteditem"].get<int>(), 0, entry->GetNumItems());
	entry->SetSelectedItem(selectedItem);

	return std::move(entry);
}

void WheelEntry::ResetAnimation()
{
	_arcInnerAngleIncInterpolator.ForceFinish();
	_arcOuterAngleIncInterpolator.ForceFinish();
	_arcRadiusIncInterpolator.ForceFinish();
	_arcInnerAngleIncInterpolator.ForceValue(0);
	_arcOuterAngleIncInterpolator.ForceValue(0);
	_arcRadiusIncInterpolator.ForceValue(0);
	_arcRadiusBounceInterpolator.ForceFinish();
	this->_prevHovered = false;
}

void WheelEntry::SetSelectedItem(int a_selected)
{
	std::unique_lock<std::shared_mutex> lock(this->_lock);
	this->_selectedItem = a_selected;
}

bool WheelEntry::ContainsItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::shared_lock<std::shared_mutex> lock(this->_lock);

	RE::FormID targetFormID = a_form->GetFormID();
	RE::FormType formType = a_form->GetFormType();

	for (auto& item : _items) {
		nlohmann::json j_item;
		item->SerializeIntoJsonObj(j_item);

		if (!j_item.contains("formID")) {
			continue;
		}

		RE::FormID itemFormID = j_item["formID"].get<RE::FormID>();

		if (itemFormID == targetFormID) {
			if (formType == RE::FormType::Weapon || formType == RE::FormType::Armor) {
				if (j_item.contains("uniqueID")) {
					uint16_t itemUniqueID = j_item["uniqueID"].get<uint16_t>();
					if (itemUniqueID == a_uniqueID) {
						return true;
					}
				}
			} else {
				return true;
			}
		}
	}

	return false;
}

bool WheelEntry::RemoveItem(RE::TESBoundObject* a_form, uint16_t a_uniqueID)
{
	if (!a_form) {
		return false;
	}

	std::unique_lock<std::shared_mutex> lock(this->_lock);

	bool removed = false;
	RE::FormID targetFormID = a_form->GetFormID();
	RE::FormType formType = a_form->GetFormType();

	for (int i = _items.size() - 1; i >= 0; i--) {
		auto& item = _items[i];

		nlohmann::json j_item;
		item->SerializeIntoJsonObj(j_item);

		if (!j_item.contains("formID")) {
			continue;
		}

		RE::FormID itemFormID = j_item["formID"].get<RE::FormID>();

		if (itemFormID == targetFormID) {
			bool shouldRemove = false;

			if (formType == RE::FormType::Weapon || formType == RE::FormType::Armor) {
				if (j_item.contains("uniqueID")) {
					uint16_t itemUniqueID = j_item["uniqueID"].get<uint16_t>();
					if (itemUniqueID == a_uniqueID) {
						shouldRemove = true;
					}
				}
			} else {
				shouldRemove = true;
			}

			if (shouldRemove) {
				_items.erase(_items.begin() + i);
				removed = true;

				if (i < _selectedItem && _selectedItem > 0) {
					_selectedItem--;
				} else if (i == _selectedItem && _selectedItem >= _items.size() && !_items.empty()) {
					_selectedItem = _items.size() - 1;
				}
			}
		}
	}

	if (_items.empty()) {
		_selectedItem = 0;
	}

	return removed;
}
