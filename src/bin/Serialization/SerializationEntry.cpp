// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "nlohmann/json.hpp"

#include "SerializationEntry.h"
#include "bin/BeastForm.h"
#include "bin/FavoritesSync.h"
#include "bin/Wheeler/Wheeler.h"

namespace Serial
{
	template <typename T>
	bool Write(SKSE::SerializationInterface* a_interface, const T& data)
	{
		return a_interface->WriteRecordData(&data, sizeof(T));
	}

	template <>
	bool Write(SKSE::SerializationInterface* a_interface, const std::string& data)
	{
		const std::size_t size = data.length();
		return a_interface->WriteRecordData(size) && a_interface->WriteRecordData(data.data(), static_cast<std::uint32_t>(size));
	}

	template <typename T>
	bool Read(SKSE::SerializationInterface* a_interface, T& result)
	{
		return a_interface->ReadRecordData(&result, sizeof(T));
	}

	template <>
	bool Read(SKSE::SerializationInterface* a_interface, std::string& result)
	{
		std::size_t size = 0;
		if (!a_interface->ReadRecordData(size)) {
			return false;
		}
		if (size > 0) {
			result.resize(size);
			if (!a_interface->ReadRecordData(result.data(), static_cast<std::uint32_t>(size))) {
				return false;
			}
		} else {
			result = "";
		}
		return true;
	}
}
void SerializationEntry::BindSerializationCallbacks(const SKSE::SerializationInterface* a_in)
{
	a_in->SetLoadCallback(SerializationEntry::Load);
	a_in->SetSaveCallback(SerializationEntry::Save);
	a_in->SetRevertCallback(SerializationEntry::Revert);
}
void SerializationEntry::Save(SKSE::SerializationInterface* a_intfc)
{
	if (!a_intfc->OpenRecord(WHEELER_JSON_STRING_TYPE, SERIALIZER_VERSION)) {
		return;
	}
	nlohmann::json j_wheeler;
	Wheeler::SerializeIntoJsonObj(j_wheeler);
	FavoritesSync::SerializeIntoJsonObj(j_wheeler);
	BeastForm::SerializeIntoJsonObj(j_wheeler);

	std::string writeBuffer = j_wheeler.dump();

	Serial::Write(a_intfc, writeBuffer);

}

void SerializationEntry::Load(SKSE::SerializationInterface* a_intfc)
{
	std::uint32_t type, version, length;
	if (!a_intfc->GetNextRecordInfo(type, version, length)) {
		return;
	}
	if (type != WHEELER_JSON_STRING_TYPE) {
		return;
	}
	if (version != SERIALIZER_VERSION) {
		return;
	}
	std::string readBuffer;

	Serial::Read(a_intfc, readBuffer);

	try {
		nlohmann::json j_wheeler = nlohmann::json::parse(readBuffer);
		Wheeler::Clear();
		Wheeler::SerializeFromJsonObj(j_wheeler, a_intfc);
		FavoritesSync::SerializeFromJsonObj(j_wheeler, a_intfc);
		BeastForm::SerializeFromJsonObj(j_wheeler, a_intfc);
	} catch (const std::exception& e) {
		return;
	}

}

void SerializationEntry::Revert(SKSE::SerializationInterface* a_intfc)
{
	Wheeler::Clear();
	FavoritesSync::Revert();
	BeastForm::Revert();
}
