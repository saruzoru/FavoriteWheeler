// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include "TimeInterpolator/TimeFloatInterpolator.h"
class TimeBounceInterpolator
{
private:
	TimeFloatInterpolator _interpolator;
	double _original;
	double _target;
	float _duration;
	std::function<void()> _interpolateBackToOriginal;
	bool _isInterpolatingBackToOriginal = false;
public:
	TimeBounceInterpolator(double originalValue);

	void InterpolateTo(double target, double duration);

	double GetValue() const;

	void ForceFinish();

	void SetValue(double value);

	void ForceValue(double value);
};
