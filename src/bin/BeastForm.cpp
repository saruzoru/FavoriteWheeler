// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "BeastForm.h"
#include "Config.h"

#include <unordered_set>

#undef GetObject  // wingdi.h macro, clashes with BGSDefaultObjectManager::GetObject

namespace BeastForm
{
	namespace
	{
		std::unordered_set<RE::FormID> g_baseline;  // spells and shouts known in normal form
		bool g_baselineValid = false;

		// Config lists resolved to forms. Rebuilt when the settings change.
		struct ResolvedLists
		{
			std::vector<std::string> racesSrc;
			std::vector<std::string> includeSrc;
			std::vector<std::string> excludeSrc;
			std::unordered_set<const RE::TESRace*> races;
			std::vector<RE::TESForm*> include;
			std::unordered_set<RE::FormID> exclude;
			bool valid = false;
		};
		ResolvedLists g_lists;

		template <class T>
		T* DefaultObject(RE::DefaultObjectID a_object)
		{
			auto* manager = RE::BGSDefaultObjectManager::GetSingleton();
			auto** slot = manager ? manager->GetObject<T>(a_object) : nullptr;
			return slot ? *slot : nullptr;
		}

		bool EqualsNoCase(std::string_view a_lhs, std::string_view a_rhs)
		{
			return a_lhs.size() == a_rhs.size() &&
			       std::equal(a_lhs.begin(), a_lhs.end(), a_rhs.begin(), [](char a, char b) {
					   return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
				   });
		}

		/// "0x12345~Plugin.esp" or an editor ID. Editor IDs of spells and shouts only resolve when
		/// powerofthree's Tweaks keeps them; the FormID~Plugin form always works.
		RE::TESForm* ResolveForm(const std::string& a_spec)
		{
			const auto tilde = a_spec.find('~');
			if (tilde != std::string::npos) {
				RE::FormID localID = 0;
				try {
					localID = static_cast<RE::FormID>(std::stoul(a_spec.substr(0, tilde), nullptr, 16));
				} catch (const std::exception&) {
					return nullptr;
				}
				std::string plugin = a_spec.substr(tilde + 1);
				const auto first = plugin.find_first_not_of(" \t");
				const auto last = plugin.find_last_not_of(" \t");
				if (first == std::string::npos) {
					return nullptr;
				}
				plugin = plugin.substr(first, last - first + 1);
				auto* dataHandler = RE::TESDataHandler::GetSingleton();
				return dataHandler ? dataHandler->LookupForm(localID & 0x00FFFFFF, plugin) : nullptr;
			}
			return RE::TESForm::LookupByEditorID(a_spec);
		}

		void RefreshLists()
		{
			using namespace Config::BeastForm;
			if (g_lists.valid && g_lists.racesSrc == ExtraRaces && g_lists.includeSrc == Include && g_lists.excludeSrc == Exclude) {
				return;
			}
			g_lists = ResolvedLists{};
			auto* dataHandler = RE::TESDataHandler::GetSingleton();
			if (!dataHandler) {
				return;
			}
			g_lists.racesSrc = ExtraRaces;
			g_lists.includeSrc = Include;
			g_lists.excludeSrc = Exclude;

			// Races keep their editor ID in the record itself, so this needs no other mod.
			for (auto* race : dataHandler->GetFormArray<RE::TESRace>()) {
				const char* editorID = race ? race->GetFormEditorID() : nullptr;
				if (!editorID || !*editorID) {
					continue;
				}
				// The two vanilla beast races by name as well, in case the default objects do not resolve.
				if (EqualsNoCase(editorID, "WerewolfBeastRace") || EqualsNoCase(editorID, "DLC1VampireBeastRace")) {
					g_lists.races.insert(race);
				}
				for (const auto& name : ExtraRaces) {
					if (EqualsNoCase(editorID, name)) {
						g_lists.races.insert(race);
					}
				}
			}
			for (const auto& spec : Include) {
				if (auto* form = ResolveForm(spec)) {
					g_lists.include.push_back(form);
				} else {
					logger::warn("BeastForm: Include entry not found: {}", spec);
				}
			}
			for (const auto& spec : Exclude) {
				if (auto* form = ResolveForm(spec)) {
					g_lists.exclude.insert(form->GetFormID());
				} else {
					logger::warn("BeastForm: Exclude entry not found: {}", spec);
				}
			}
			g_lists.valid = true;
		}

		struct Known
		{
			std::vector<RE::SpellItem*> spells;
			std::vector<RE::TESShout*> shouts;
		};

		/// Everything the player has now: added spells, the character's own list, the current race's list.
		Known CollectKnown(RE::PlayerCharacter* a_player)
		{
			Known known;
			std::unordered_set<RE::FormID> seen;
			const auto addSpell = [&](RE::SpellItem* a_spell) {
				if (a_spell && seen.insert(a_spell->GetFormID()).second) {
					known.spells.push_back(a_spell);
				}
			};
			const auto addShout = [&](RE::TESShout* a_shout) {
				if (a_shout && seen.insert(a_shout->GetFormID()).second) {
					known.shouts.push_back(a_shout);
				}
			};
			const auto addList = [&](const RE::TESSpellList::SpellData* a_data) {
				if (!a_data) {
					return;
				}
				if (a_data->spells) {
					for (std::uint32_t i = 0; i < a_data->numSpells; i++) {
						addSpell(a_data->spells[i]);
					}
				}
				if (a_data->shouts) {
					for (std::uint32_t i = 0; i < a_data->numShouts; i++) {
						addShout(a_data->shouts[i]);
					}
				}
			};

			for (auto* spell : a_player->GetActorRuntimeData().addedSpells) {
				addSpell(spell);
			}
			if (auto* base = a_player->GetActorBase()) {
				addList(base->actorEffects);
			}
			if (auto* race = a_player->GetRace()) {
				addList(race->actorEffects);
			}
			return known;
		}

		bool HasName(const RE::TESForm* a_form)
		{
			const char* name = a_form ? a_form->GetName() : nullptr;
			return name && *name;
		}

		bool HasEffect(RE::SpellItem* a_spell)
		{
			const auto* effect = a_spell->GetCostliestEffectItem();
			return effect && effect->baseEffect;
		}

		/// Powers go to the voice slot. Hand spells are listed for the Vampire Lord only (a_handSpells).
		bool IsWheelSpell(RE::SpellItem* a_spell, bool a_handSpells)
		{
			if (!a_spell || !HasName(a_spell) || !HasEffect(a_spell)) {
				return false;
			}
			switch (a_spell->GetSpellType()) {
			case RE::MagicSystem::SpellType::kPower:
			case RE::MagicSystem::SpellType::kLesserPower:
				return true;
			case RE::MagicSystem::SpellType::kSpell:
				return a_handSpells;
			default:
				return false;
			}
		}
	}

	bool IsPlayerVampireLord()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* race = player ? player->GetRace() : nullptr;
		if (!race) {
			return false;
		}
		if (race == DefaultObject<RE::TESRace>(RE::DefaultObjectID::kVampireRace)) {
			return true;
		}
		const char* editorID = race->GetFormEditorID();
		return editorID && EqualsNoCase(editorID, "DLC1VampireBeastRace");
	}

	bool IsPlayerInBeastForm()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* race = player ? player->GetRace() : nullptr;
		if (!race) {
			return false;
		}
		if (race == DefaultObject<RE::TESRace>(RE::DefaultObjectID::kWerewolfRace) ||
			race == DefaultObject<RE::TESRace>(RE::DefaultObjectID::kVampireRace)) {
			return true;
		}
		RefreshLists();
		if (g_lists.races.contains(race)) {
			return true;
		}
		// Game.SetBeastForm, called by the werewolf and Vampire Lord scripts and by mods built on them, covers
		// forms with a race of their own. On a playable race the flag is a leftover and the character is not transformed.
		auto* menuControls = RE::MenuControls::GetSingleton();
		return menuControls && menuControls->InBeastForm() && !race->GetPlayable();
	}

	void RecordHumanBaseline()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || IsPlayerInBeastForm()) {
			return;
		}
		const Known known = CollectKnown(player);
		g_baseline.clear();
		for (auto* spell : known.spells) {
			g_baseline.insert(spell->GetFormID());
		}
		for (auto* shout : known.shouts) {
			g_baseline.insert(shout->GetFormID());
		}
		g_baselineValid = true;
	}

	std::vector<RE::TESForm*> CollectAbilities()
	{
		std::vector<RE::TESForm*> out;
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return out;
		}
		RefreshLists();

		const bool vampireLord = IsPlayerVampireLord();
		// Without a record of the normal form (first use on a save made while transformed) list everything.
		const bool showHuman = Config::BeastForm::ShowHumanPowers || !g_baselineValid;

		std::unordered_set<RE::FormID> seen;
		const auto push = [&](RE::TESForm* a_form) {
			if (a_form && !g_lists.exclude.contains(a_form->GetFormID()) && seen.insert(a_form->GetFormID()).second) {
				out.push_back(a_form);
			}
		};

		// 1. What the form's script put in the voice slot (the howl).
		if (auto* power = player->GetActorRuntimeData().selectedPower) {
			if (power->Is(RE::FormType::Shout)) {
				if (HasName(power)) {
					push(power);
				}
			} else if (IsWheelSpell(power->As<RE::SpellItem>(), vampireLord)) {
				push(power);
			}
		}

		// 2. Vampire Lord: the game's own list of Vampire Lord spells and powers, in its order.
		if (vampireLord) {
			if (auto* list = DefaultObject<RE::BGSListForm>(RE::DefaultObjectID::kVampireSpells)) {
				list->ForEachForm([&](RE::TESForm* a_form) {
					auto* spell = a_form ? a_form->As<RE::SpellItem>() : nullptr;
					if (spell && IsWheelSpell(spell, true) && player->HasSpell(spell)) {
						push(spell);
					}
					return RE::BSContainer::ForEachResult::kContinue;
				});
			}
		}

		// 3. Shouts and powers the character did not have in normal form.
		const Known known = CollectKnown(player);
		for (auto* shout : known.shouts) {
			if (HasName(shout) && (showHuman || !g_baseline.contains(shout->GetFormID()))) {
				push(shout);
			}
		}
		for (auto* spell : known.spells) {
			if (!IsWheelSpell(spell, vampireLord)) {
				continue;
			}
			if (!showHuman && g_baseline.contains(spell->GetFormID())) {
				continue;
			}
			if (player->HasSpell(spell)) {
				push(spell);
			}
		}

		// 4. The Include list, when the character has the spell or shout.
		for (auto* form : g_lists.include) {
			if (auto* shout = form->As<RE::TESShout>()) {
				if (player->HasShout(shout)) {
					push(shout);
				}
			} else if (auto* spell = form->As<RE::SpellItem>()) {
				if (HasName(spell) && HasEffect(spell) && player->HasSpell(spell)) {
					push(spell);
				}
			}
		}
		return out;
	}

	void SerializeIntoJsonObj(nlohmann::json& a_json)
	{
		if (!g_baselineValid) {
			return;
		}
		auto j_baseline = nlohmann::json::array();
		for (const auto formID : g_baseline) {
			j_baseline.push_back(formID);
		}
		a_json["humanBaseline"] = j_baseline;
	}

	void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc)
	{
		Revert();
		try {
			if (!a_intfc || !a_json.contains("humanBaseline") || !a_json["humanBaseline"].is_array()) {
				return;
			}
			for (const auto& j_formID : a_json["humanBaseline"]) {
				RE::FormID formID = j_formID.get<RE::FormID>();
				if (a_intfc->ResolveFormID(formID, formID)) {
					g_baseline.insert(formID);
				}
			}
			g_baselineValid = true;
		} catch (const std::exception& e) {
			logger::error("BeastForm: could not read the saved spell list: {}", e.what());
			Revert();
		}
	}

	void Revert()
	{
		g_baseline.clear();
		g_baselineValid = false;
	}
}
