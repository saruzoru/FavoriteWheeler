// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once

class TimeFloatInterpolator
{
private:
	std::atomic<double> value;
	std::atomic<double> target;
	std::atomic<double> duration;
	std::atomic<double> elapsedTime;

public:
	TimeFloatInterpolator(double initialValue);
	TimeFloatInterpolator(double initialValue, std::function<void()> callback);
	TimeFloatInterpolator();
	~TimeFloatInterpolator();

	void InterpolateTo(double targetValue, double interpolDuration);

	void PushCallback(std::function<void()> callback);

	bool Update(double dt);

	double GetValue() const;

	void ForceFinish(bool wantCallback = true);

	void SetValue(double value);

	void ForceValue(double value);

	std::vector<std::function<void()>> _callbacks;
};
