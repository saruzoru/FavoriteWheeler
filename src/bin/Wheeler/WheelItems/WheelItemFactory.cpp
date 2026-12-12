// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "nlohmann/json.hpp"

#include "WheelItemFactory.h"
#include "bin/Utilities/Utils.h"
#include "WheelItem.h"
#include "WheelItemSpell.h"
#include "WheelItemWeapon.h"
#include "WheelItemArmor.h"
#include "WheelItemShout.h"
#include "WheelItemLight.h"
#include "WheelItemAmmo.h"
#include "WheelItemAlchemy.h"
#include "WheelItemScroll.h"
#include "WheelItemMisc.h"
#include "WheelItemPerk.h"
#include "WheelItemIngredient.h"

std::shared_ptr<WheelItem> WheelItemFactory::MakeWheelItemFromMenuHovered()
{
	RE::PlayerCharacter* pc = RE::PlayerCharacter::GetSingleton();
	if (!pc || !pc->Is3DLoaded()) {
		return nullptr;
	}
	RE::UI* ui = RE::UI::GetSingleton();
	if (!ui) {
		return nullptr;
	}
	try {
		if (ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
			auto* invMenu = static_cast<RE::InventoryMenu*>(ui->GetMenu(RE::InventoryMenu::MENU_NAME).get());
			if (!invMenu) {
				return nullptr;
			}
			RE::InventoryEntryData* invEntry = Utils::Inventory::GetSelectedItemIninventory(invMenu);
			if (!invEntry) {
				return nullptr;
			}
#undef GetObject
			RE::TESBoundObject* boundObj = invEntry->GetObject();
			if (!boundObj) {
				return nullptr;
			}
#ifdef UNICODE
#	define GetObject GetObjectW
#else
#	define GetObject GetObjectA
#endif  // !UNICODE

			// Get unique ID for weapons/armor (if it exists)
			uint16_t uniqueID = 0;
			RE::FormType formType = boundObj->GetFormType();

			

			switch (formType) {
			case RE::FormType::Weapon:
				{
					RE::TESObjectWEAP* weap = boundObj->As<RE::TESObjectWEAP>();
					if (!weap) {
						return nullptr;
					}

					// For base items without uniqueID, verify player actually has it
					if (uniqueID == 0) {
						// Check if player has this weapon in inventory
						auto invChanges = pc->GetInventoryChanges();
						if (invChanges && invChanges->entryList) {
							bool hasItem = false;
							for (auto& entry : *invChanges->entryList) {
								if (entry && entry->object && entry->object->GetFormID() == weap->GetFormID()) {
									hasItem = true;
									break;
								}
							}
							if (!hasItem) {
								logger::warn("WheelItemFactory: Player doesn't have base weapon {} in inventory",
									boundObj->GetName());
								return nullptr;
							}
						}
					}

					// Create appropriate item type
					if (uniqueID != 0) {
						std::shared_ptr<WheelItemWeapon> wheelItemweap =
							WheelItemMutable::CreateWheelItemMutable<WheelItemWeapon>(boundObj, uniqueID);
						return wheelItemweap;
					} else {
						std::shared_ptr<WheelItemWeapon> wheelItemweap =
							std::make_shared<WheelItemWeapon>(weap, 0);
						return wheelItemweap;
					}
				}
				break;
			case RE::FormType::Armor:
				{
					RE::TESObjectARMO* armor = boundObj->As<RE::TESObjectARMO>();
					if (!armor) {
						return nullptr;
					}

					// If uniqueID exists, create mutable item; otherwise create base item
					if (uniqueID != 0) {
						std::shared_ptr<WheelItemArmor> wheelItemArmo =
							WheelItemMutable::CreateWheelItemMutable<WheelItemArmor>(boundObj, uniqueID);
						return wheelItemArmo;
					} else {
						// Create base armor with uniqueID = 0
						std::shared_ptr<WheelItemArmor> wheelItemArmo =
							std::make_shared<WheelItemArmor>(armor, 0);
						return wheelItemArmo;
					}
				}
				break;
			case RE::FormType::Light:
				{
					RE::TESObjectLIGH* light = boundObj->As<RE::TESObjectLIGH>();
					if (!light || !light->CanBeCarried()) {
						return nullptr;
					}
					std::shared_ptr<WheelItemLight> wheelItemLight = std::make_shared<WheelItemLight>(light);
					return wheelItemLight;
				}
				break;
			case RE::FormType::Ammo:
				{
					RE::TESAmmo* ammo = boundObj->As<RE::TESAmmo>();
					if (!ammo) {
						return nullptr;
					}
					std::shared_ptr<WheelItemAmmo> wheelItemAmmo = std::make_shared<WheelItemAmmo>(ammo);
					return wheelItemAmmo;
				}
				break;
			case RE::FormType::AlchemyItem:  // can be food, drink, poison, potion
				{
					RE::AlchemyItem* alchemyItem = boundObj->As<RE::AlchemyItem>();
					if (!alchemyItem) {
						return nullptr;
					}
					std::shared_ptr<WheelItemAlchemy> wheelItemAlchemy = std::make_shared<WheelItemAlchemy>(alchemyItem);
					return wheelItemAlchemy;
				}
				break;
			case RE::FormType::Scroll:
				{
					RE::ScrollItem* scrollItem = boundObj->As<RE::ScrollItem>();
					if (!scrollItem) {
						return nullptr;
					}
					std::shared_ptr<WheelItemScroll> wheelItemScroll = std::make_shared<WheelItemScroll>(scrollItem);
					return wheelItemScroll;
				}
				break;
			case RE::FormType::Misc:
			case RE::FormType::Book:
			case RE::FormType::KeyMaster:
			case RE::FormType::SoulGem:
			case RE::FormType::Apparatus:
				{
					std::shared_ptr<WheelItemMisc> wheelItemMisc = std::make_shared<WheelItemMisc>(boundObj);
					return wheelItemMisc;
				}
				break;
			case RE::FormType::Ingredient:
				{
					RE::IngredientItem* ingredientItem = boundObj->As<RE::IngredientItem>();
					if (!ingredientItem) {
						return nullptr;
					}
					std::shared_ptr<WheelItemIngredient> wheelItemIngredient = std::make_shared<WheelItemIngredient>(ingredientItem);
					return wheelItemIngredient;
				}
				break;
			}
		} else if (ui->IsMenuOpen(RE::MagicMenu::MENU_NAME)) {
			auto* magMenu = static_cast<RE::MagicMenu*>(ui->GetMenu(RE::MagicMenu::MENU_NAME).get());
			if (!magMenu) {
				return nullptr;
			}
			RE::TESForm* form = Utils::Inventory::GetSelectedFormInMagicMenu(magMenu);
			if (!form) {
				return nullptr;
			}
			switch (form->GetFormType()) {
			case RE::FormType::Spell:
				{
					std::shared_ptr<WheelItemSpell> wheelItemSpell = std::make_shared<WheelItemSpell>(form->As<RE::SpellItem>());
					return wheelItemSpell;
				}
				break;
			case RE::FormType::Shout:
				{
					std::shared_ptr<WheelItemShout> wheelItemShout = std::make_shared<WheelItemShout>(form->As<RE::TESShout>());
					return wheelItemShout;
				}
				break;
			}
		}
	} catch (std::exception exception) {
		logger::error("WheelItemFactory exception: {}", exception.what());
	}

	return nullptr;
}

std::shared_ptr<WheelItem> WheelItemFactory::MakeWheelItemFromJsonObject(nlohmann::json a_json, SKSE::SerializationInterface* a_intfc)
{
	if (!a_json.contains("type")) {
		throw std::exception("WheelItemFactory::MakeWheelItemFromJsonObject: Json object does not contain a \"type\" field.");
	}
	if (!a_json.contains("formID")) {
		throw std::exception("WheelItemFactory::MakeWheelItemFromJsonObject: Json object does not contain a \"formID\" field.");
	}
	std::string type = a_json["type"];
	RE::FormID formID = a_json["formID"].get<RE::FormID>();
	if (!a_intfc->ResolveFormID(formID, formID)) {
		return nullptr;
	}
	try
	{
		if (type == WheelItemWeapon::ITEM_TYPE_STR) {
			RE::TESObjectWEAP* weap = static_cast<RE::TESObjectWEAP*>(RE::TESForm::LookupByID(formID));
			if (!weap) {
				return nullptr;
			}
			uint16_t uniqueID = a_json["uniqueID"].get<uint16_t>();
			std::shared_ptr<WheelItemWeapon> wheelItemweap = WheelItemMutable::CreateWheelItemMutable<WheelItemWeapon>(weap, uniqueID);
			return wheelItemweap;
		} else if (type == WheelItemArmor::ITEM_TYPE_STR) {
			RE::TESObjectARMO* armor = static_cast<RE::TESObjectARMO*>(RE::TESForm::LookupByID(formID));
			if (!armor) {
				return nullptr;
			}
			uint16_t uniqueID = a_json["uniqueID"].get<uint16_t>();
			std::shared_ptr<WheelItemArmor> wheelItemArmo = WheelItemMutable::CreateWheelItemMutable<WheelItemArmor>(armor, uniqueID);
			return wheelItemArmo;
		} else if (type == WheelItemSpell::ITEM_TYPE_STR) {
			RE::SpellItem* spell = static_cast<RE::SpellItem*>(RE::TESForm::LookupByID(formID));
			if (!spell) {
				return nullptr;
			}
			std::shared_ptr<WheelItemSpell> wheelItemSpell = std::make_shared<WheelItemSpell>(spell);
			return wheelItemSpell;
		} else if (type == WheelItemShout::ITEM_TYPE_STR) {
			RE::TESShout* shout = static_cast<RE::TESShout*>(RE::TESForm::LookupByID(formID));
			if (!shout) {
				return nullptr;
			}
			std::shared_ptr<WheelItemShout> wheelItemShout = std::make_shared<WheelItemShout>(shout);
			return wheelItemShout;
		} else if (type == WheelItemLight::ITEM_TYPE_STR) {
			RE::TESObjectLIGH* light = static_cast<RE::TESObjectLIGH*>(RE::TESForm::LookupByID(formID));
			if (!light) {
				return nullptr;
			}
			std::shared_ptr<WheelItemLight> wheelItemLight = std::make_shared<WheelItemLight>(light);
			return wheelItemLight;
		} else if (type == WheelItemAmmo::ITEM_TYPE_STR) {
			RE::TESAmmo* ammo = static_cast<RE::TESAmmo*>(RE::TESForm::LookupByID(formID));
			if (!ammo) {
				return nullptr;
			}
			std::shared_ptr<WheelItemAmmo> wheelItemAmmo = std::make_shared<WheelItemAmmo>(ammo);
			return wheelItemAmmo;
		} else if (type == WheelItemAlchemy::ITEM_TYPE_STR) {
			RE::AlchemyItem* alchemyItem = static_cast<RE::AlchemyItem*>(RE::TESForm::LookupByID(formID));
			if (!alchemyItem) {
				return nullptr;
			}
			std::shared_ptr<WheelItemAlchemy> wheelItemAlchemy = std::make_shared<WheelItemAlchemy>(alchemyItem);
			return wheelItemAlchemy;
		} else if (type == WheelItemScroll::ITEM_TYPE_STR) {
			RE::ScrollItem* scrollItem = static_cast<RE::ScrollItem*>(RE::TESForm::LookupByID(formID));
			if (!scrollItem) {
				return nullptr;
			}
			std::shared_ptr<WheelItemScroll> wheelItemScroll = std::make_shared<WheelItemScroll>(scrollItem);
			return wheelItemScroll;
		} else if (type == WheelItemMisc::ITEM_TYPE_STR) {
			RE::TESForm* miscForm = RE::TESForm::LookupByID(formID);
			RE::TESBoundObject* miscObj = miscForm && WheelItemMisc::Handles(miscForm->GetFormType()) ? miscForm->As<RE::TESBoundObject>() : nullptr;
			if (!miscObj) {
				return nullptr;
			}
			std::shared_ptr<WheelItemMisc> wheelItemMisc = std::make_shared<WheelItemMisc>(miscObj);
			return wheelItemMisc;
		} else if (type == WheelItemIngredient::ITEM_TYPE_STR) {
			RE::IngredientItem* ingredientObj = static_cast<RE::IngredientItem*>(RE::TESForm::LookupByID(formID));
			if (!ingredientObj) {
				return nullptr;
			}
			std::shared_ptr<WheelItemIngredient> wheelItemIngredient = std::make_shared<WheelItemIngredient>(ingredientObj);
			return wheelItemIngredient;
		} else if (type == WheelItemPerk::ITEM_TYPE_STR) {
			RE::BGSPerk* perk = static_cast<RE::BGSPerk*>(RE::TESForm::LookupByID(formID));
			if (!perk) {
				return nullptr;
			}
			std::shared_ptr<WheelItemPerk> wheelItemPerk = std::make_shared<WheelItemPerk>(perk);
			return wheelItemPerk;
		}
	}
	catch (std::exception exception) {
		//INFO("Exception when de-serializing wheel item: {}", exception.what());
	}
	
	return nullptr;
}
