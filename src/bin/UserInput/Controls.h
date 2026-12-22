// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <functional>
#include <unordered_map>
#include <unordered_set>
class Controls
{
public:
	using KeyId = uint32_t;
	using FunctionPtr = void (*)();
	static void Init();
	static void BindAllInputsFromConfig();

	static bool Dispatch(KeyId key, bool isDown = true, bool isGamePad = false);

	static bool IsKeyBound(KeyId key);

private:
	static void bindInput(KeyId key, FunctionPtr func, bool isDown = true, bool isGamePad = false);

	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapDown;
	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapUp;

	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapDownGamepad;
	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapUpGamepad;
	static inline std::mutex _lock;
};
