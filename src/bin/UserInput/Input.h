// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "PCH.h"
#include <unordered_set>

class Input
{
public:
	static Input* GetSingleton()
	{
		static Input listener;
		return std::addressof(listener);
	}

	void ProcessAndFilter(RE::InputEvent** a_event);

	static inline const std::unordered_set<std::string> EventsToFilterWhenWheelerActive = {
		"Favorites",
		"Inventory",
		"Stats",
		"Map",
		"Tween Menu",
		"Quick Inventory",
		"Quick Magic",
		"Quick Stats",
		"Quick Map",
		"Wait",
		"Journal"
	};

};
