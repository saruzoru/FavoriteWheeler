// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <shared_mutex>
#include <unordered_set>
class WheelItemMutable;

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

	void Track(WheelItemMutable* a_mutable);

	void UnTrack(WheelItemMutable* a_mutable);

	void Clear();

private:
	std::vector<WheelItemMutable*> _mutables = {};

	using EventResult = RE::BSEventNotifyControl;
	virtual EventResult ProcessEvent(const RE::TESUniqueIDChangeEvent* a_event, RE::BSTEventSource<RE::TESUniqueIDChangeEvent>* a_dispatcher) override;
	std::shared_mutex _lock;
};
