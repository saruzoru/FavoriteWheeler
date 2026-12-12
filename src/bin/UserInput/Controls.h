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
	/// <summary>
	/// Find the action for the corresponding keyID and down/up condition, dispatching the function is found.
	/// </summary>
	/// <param name="key">id of the key input</param>
	/// <param name="isDown">whether the key is being pressed down or being released</param>
	/// <param name="isGamePad">whether the input comes from game pad</param>
	/// <returns>whether the dispatch is successful.</returns>
	static bool Dispatch(KeyId key, bool isDown = true, bool isGamePad = false);

	// Check if a key is bound to any action
	static bool IsKeyBound(KeyId key);

private:
	static void bindInput(KeyId key, FunctionPtr func, bool isDown = true, bool isGamePad = false);

	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapDown;
	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapUp;

	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapDownGamepad;
	static inline std::unordered_map<KeyId, FunctionPtr> _keyFunctionMapUpGamepad;
	static inline std::mutex _lock;
};
