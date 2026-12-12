// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <shared_mutex>
#include <unordered_set>
class WheelItemMutable;
/// <summary>
/// Tracker of all instances of WheelItemMutable through direct reference to their raw pointers.
/// This class should be dealt with extreme caution as WheelItemMutables are passed around as smart pointers.
/// Instances of WheelItemMutable are responsible of adding themselves to the manager right after initialization, and removing themselves on right before destruction.
/// </summary>
class WheelItemMutableManager : public RE::BSTEventSink<RE::TESUniqueIDChangeEvent>
{
public:
	void Register()
	{
		auto events = RE::ScriptEventSourceHolder::GetSingleton();
		events->AddEventSink(this);
	}

	static WheelItemMutableManager* GetSingleton()
	{
		static WheelItemMutableManager singleton;
		return &singleton;
	}

	/// <summary>
	/// Track a mutable wheel item. Must be called following initialization of a WheelItemMutable
	/// </summary>
	void Track(WheelItemMutable* a_mutable);

	void UnTrack(WheelItemMutable* a_mutable);

	/// <summary>
	/// Clear the tracked items. Right before reloading the wheels.
	/// </summary>
	void Clear();
	
private:
	std::vector<WheelItemMutable*> _mutables = {};
	
	using EventResult = RE::BSEventNotifyControl;
	virtual EventResult ProcessEvent(const RE::TESUniqueIDChangeEvent* a_event, RE::BSTEventSource<RE::TESUniqueIDChangeEvent>* a_dispatcher) override;
	std::shared_mutex _lock;
};
