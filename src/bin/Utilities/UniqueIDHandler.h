// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
class UniqueIDHandler
{
public:
	static void EnsureXListUniquenessInPcInventory();

	/// <summary>
	/// Add a uniqueID to the given extraDatalist. If the given extradatalist is a nullptr, initialize it.
	/// Do nothing if the given extraDatalist already has a uniqueID.
	/// </summary>
	/// <param name="a_extraList"></param>
	/// <param name="a_count"></param>
	static void EnsureXListUniqueness(RE::ExtraDataList*& a_extraList);
};
