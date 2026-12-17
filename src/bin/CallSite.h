// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstring>

namespace WheelerHooks
{
	enum class Site { Init, Present, Input };

	// Inspect the caller, not the callee. A previous SKSE plugin may already
	// have redirected the E8 to its own trampoline. Never follow or replace it.
	inline bool Matches(const std::uint8_t* p, Site site) noexcept
	{
		switch (site) {
		case Site::Init:
			return p[-6] == 0xFF && p[-5] == 0x15 &&
				std::memcmp(p + 5, "\x44\x39\x6E\x2C\x74", 5) == 0;
		case Site::Present:
			return std::memcmp(p - 5, "\xB9\x01\x00\x00\x00", 5) == 0 &&
				p[5] == 0x80 && p[6] == 0x3D && p[11] == 0;
		case Site::Input:
			return std::memcmp(p - 3, "\x48\x8B\xCE", 3) == 0 &&
				std::memcmp(p + 5, "\x48\x8B\x0D", 3) == 0 && p[12] == 0xE8;
		}
		return false;
	}

	inline bool ExecutableCall(const std::uint8_t* p) noexcept
	{
		if (*p != 0xE8) return false;
		std::int32_t displacement{};
		std::memcpy(&displacement, p + 1, sizeof(displacement));
		MEMORY_BASIC_INFORMATION info{};
		const auto address = reinterpret_cast<std::uintptr_t>(p) + 5 + displacement;
		return VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) &&
			info.State == MEM_COMMIT && !(info.Protect & PAGE_GUARD) &&
			(info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
	}

	// Recognize a unique matching call when the compiler moves it. Older
	// SE/AE builds also have Wheeler's established E8 hints. VR has no
	// verified offsets, so never fall back to a hint there.
	inline std::uintptr_t FindCallTo(std::uintptr_t caller, std::size_t hint, Site site, bool vr) noexcept
	{
		if (!caller || hint < 6) return 0;
		__try {
			const auto* start = reinterpret_cast<const std::uint8_t*>(caller);
			const auto* expected = start + hint;
			if (ExecutableCall(expected) && Matches(expected, site)) return caller + hint;
			const auto first = hint > 32 ? hint - 32 : 6;
			std::uintptr_t found = 0;
			for (auto i = first; i <= hint + 32; ++i) {
				const auto* p = start + i;
				if (*p != 0xE8 || !Matches(p, site) || !ExecutableCall(p)) continue;
				if (found) return 0;
				found = caller + i;
			}
			if (found) return found;
			return !vr && ExecutableCall(expected) ? caller + hint : 0;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			return 0;
		}
	}
}
