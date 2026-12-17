// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#include "UserInput/Controls.h"
#include "UserInput/Input.h"

#include "Rendering/RenderManager.h"
#include "Rendering/TextureManager.h"

#include "Hooks.h"

#include "Serialization/SerializationEntry.h"
#include "Utilities/UniqueIDHandler.h"
#include "Wheeler/WheelItems/WheelItemMutableManager.h"
#include "Wheeler/Wheeler.h"

#include "Config.h"
#include "ModCallbackEventHandler.h"
#include "Texts.h"
#include "FavoritesWheelerBridge.h"
#include <fmt/core.h>

#include <spdlog/sinks/basic_file_sink.h>
#include "BeastForm.h"
#include "FavoritesSync.h"
#include "MenuEventHandler.h"
#include "SettingsMenu.h"

namespace logger = SKSE::log;

void SetupLog()
{
	auto logsFolder = SKSE::log::log_directory();
	if (!logsFolder)
		SKSE::stl::report_and_fail("SKSE log_directory not provided, logs disabled.");
	auto pluginName = SKSE::PluginDeclaration::GetSingleton()->GetName();
	auto logFilePath = *logsFolder / std::format("{}.log", "wheeler");
	auto fileLoggerPtr = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFilePath.string(), true);
	auto loggerPtr = std::make_shared<spdlog::logger>("log", std::move(fileLoggerPtr));
	spdlog::set_default_logger(std::move(loggerPtr));
	spdlog::set_level(spdlog::level::trace);
	spdlog::flush_on(spdlog::level::trace);
}

void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
	switch (a_msg->type) {
	case SKSE::MessagingInterface::kDataLoaded: {
		using Clock = std::chrono::steady_clock;
		const auto begin = Clock::now();
		WheelItemMutableManager::GetSingleton()->Register();
		Config::ReadStyleConfig();
		Config::ReadControlConfig();

		Config::OffsetSizingToViewport();
		Controls::BindAllInputsFromConfig();
		const auto beforeIcons = Clock::now();
		Texture::Init();
		const auto afterIcons = Clock::now();
		Texts::LoadTranslations();
		ModCallbackEventHandler::Register();
		FavoritesWheelerBridge::Init();
		MenuEventHandler::Register();
		SettingsMenu::Install();
		const auto end = Clock::now();
		const auto ms = [](auto dt) { return std::chrono::duration<double, std::milli>(dt).count(); };
		logger::info("DataLoaded: {:.1f} ms (setup {:.1f}, icons {:.1f}, registrations {:.1f})",
			ms(end - begin), ms(beforeIcons - begin), ms(afterIcons - beforeIcons), ms(end - afterIcons));
		break;
	}

	case SKSE::MessagingInterface::kPostLoad:
		break;

	case SKSE::MessagingInterface::kSaveGame:
		break;

	case SKSE::MessagingInterface::kNewGame:
		Wheeler::SetupDefaultWheels();
		break;

	case SKSE::MessagingInterface::kPostLoadGame:
		UniqueIDHandler::EnsureXListUniquenessInPcInventory();
		// The wheels are rebuilt from the favorites the first time the wheel opens.
		Wheeler::SetNeedsFavoritesSync(true);
		// What the character can cast in normal form (kept from the save when it was made while transformed).
		BeastForm::RecordHumanBaseline();
		break;
	}
}

void onSKSEInit()
{
	// One allocation for all three call hooks (2 render + 1 input, 14 bytes each). Allocating twice would
	// release the first block while its hooks still jump through it.
	SKSE::AllocTrampoline(1 << 7);
	const bool render = RenderManager::Install();
	Wheeler::Init();
	if (render) Hooks::Install();
	auto serialization = SKSE::GetSerializationInterface();
	serialization->SetUniqueID(WHEELER_SERIALIZATION_ID);
	SerializationEntry::BindSerializationCallbacks(serialization);
}



std::string wstring2string(const std::wstring& wstr, UINT CodePage)

{
	std::string ret;

	int len = WideCharToMultiByte(CodePage, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);

	ret.resize((size_t)len, 0);

	WideCharToMultiByte(CodePage, 0, wstr.c_str(), (int)wstr.size(), &ret[0], len, NULL, NULL);

	return ret;
}

// One DLL for SE 1.5.97 and every AE build (Steam/GOG) through Address Library. Also emits SKSEPlugin_Query for SE.
SKSEPluginInfo(
	.Version = Plugin::VERSION,
	.Name = Plugin::NAME,
	.Author = "Saruzoru",
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary
)

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	if (!a_skse) {
		return false;
	}
	SKSE::Init(a_skse);

	SetupLog();
	logger::info("{} v{} loaded, game {} [{}]", Plugin::NAME, Plugin::VERSION.string(),
		a_skse->RuntimeVersion().string(), REL::Module::IsVR() ? "VR" : REL::Module::IsAE() ? "AE" : "SE");


	auto messaging = SKSE::GetMessagingInterface();
	if (!messaging->RegisterListener("SKSE", MessageHandler)) {
		return false;
	}

	onSKSEInit();

	return true;
}
