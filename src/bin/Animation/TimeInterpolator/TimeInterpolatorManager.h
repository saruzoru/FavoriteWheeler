// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <unordered_set>
#include <mutex>
#include "TimeFloatInterpolator.h"

class TimeFloatInterpolator;

class TimeFloatInterpolatorManager
{
private:
	static inline std::unordered_set<TimeFloatInterpolator*> interpolators;
	static inline std::mutex mutex;

public:
	static void RegisterInterpolator(TimeFloatInterpolator* interpolator);

	static void UnregisterInterpolator(TimeFloatInterpolator* interpolator);

	static void Update(float dt);
};
