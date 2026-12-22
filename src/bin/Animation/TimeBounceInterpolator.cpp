// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "TimeBounceInterpolator.h"

TimeBounceInterpolator::TimeBounceInterpolator(double originalValue) :
	_original(originalValue)
{
	_interpolateBackToOriginal = [this]() {
		_interpolator.InterpolateTo(_original, _duration);
	};
	std::function<void()> funcReset = [this]() {
		if (!_isInterpolatingBackToOriginal) {
			_isInterpolatingBackToOriginal = true;
			_interpolateBackToOriginal();
		}
	};
	_interpolator.PushCallback(funcReset);
}

void TimeBounceInterpolator::InterpolateTo(double target, double duration)
{
	_target = target;
	_duration = duration;
	_isInterpolatingBackToOriginal = false;
	_interpolator.InterpolateTo(_target, _duration);
}

double TimeBounceInterpolator::GetValue() const
{
	return _interpolator.GetValue();
}

void TimeBounceInterpolator::ForceFinish()
{
	_interpolator.ForceFinish(false);
	if (!_isInterpolatingBackToOriginal) {
		_interpolator.ForceValue(this->_original);
	}
	_isInterpolatingBackToOriginal = false;
}

void TimeBounceInterpolator::SetValue(double value)
{
	_interpolator.SetValue(value);
}

void TimeBounceInterpolator::ForceValue(double value)
{
	_interpolator.ForceValue(value);
}
