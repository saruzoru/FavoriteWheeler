// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
constexpr std::uint32_t WHEELER_SERIALIZATION_ID = 'WHLR';
constexpr std::uint32_t WHEELER_JSON_STRING_TYPE = 'WJSN';
constexpr std::uint32_t SERIALIZER_VERSION = 2;

class SerializationEntry
{
public:

	static void BindSerializationCallbacks(const SKSE::SerializationInterface* a_in);

protected:
	static void Save(SKSE::SerializationInterface* a_intfc);
	static void Load(SKSE::SerializationInterface* a_intfc);
	static void Revert(SKSE::SerializationInterface* a_intfc);
};
