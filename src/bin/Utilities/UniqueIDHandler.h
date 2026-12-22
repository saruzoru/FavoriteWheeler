// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
class UniqueIDHandler
{
public:
	static void EnsureXListUniquenessInPcInventory();

	static void EnsureXListUniqueness(RE::ExtraDataList*& a_extraList);
};
