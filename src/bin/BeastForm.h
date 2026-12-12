// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "nlohmann/json.hpp"

/// Beast forms (werewolf, werebear, Vampire Lord, any race a mod turns the player into with Game.SetBeastForm).
/// While transformed the wheel lists that form's shouts and powers instead of the favorites.
namespace BeastForm
{
	bool IsPlayerInBeastForm();
	bool IsPlayerVampireLord();

	/// Remembers what the character can cast in normal form. Does nothing while transformed.
	/// Anything the character has in beast form that is not in this set belongs to the beast form.
	void RecordHumanBaseline();

	/// Shouts and powers for the beast form wheel, in display order.
	std::vector<RE::TESForm*> CollectAbilities();

	// co-save
	void SerializeIntoJsonObj(nlohmann::json& a_json);
	void SerializeFromJsonObj(const nlohmann::json& a_json, SKSE::SerializationInterface* a_intfc);
	void Revert();
}
