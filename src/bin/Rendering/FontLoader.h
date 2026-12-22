// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025-2026 Saruzoru
// Part of Favorite Wheeler, a fork of Wheeler, Copyright (c) 2024 dTry (BSD-3-Clause, see LICENSE-Wheeler.txt)

#pragma once
#include <imgui.h>
#include "imgui_internal.h"

namespace FontLoader
{
    static const ImWchar* GetGlyphRangesPolish()
    {
        static ImVector<ImWchar> ranges;
        if (ranges.empty())
        {
            ImFontGlyphRangesBuilder builder;
            builder.AddRanges(ImGui::GetIO().Fonts->GetGlyphRangesDefault());

            const ImWchar polish_chars[] = {
                0x0104, 0x0105,
                0x0106, 0x0107,
                0x0118, 0x0119,
                0x0141, 0x0142,
                0x0143, 0x0144,
                0x00D3, 0x00F3,
                0x015A, 0x015B,
                0x0179, 0x017A,
                0x017B, 0x017C,
                0
            };

            for (int i = 0; polish_chars[i]; i++) {
                builder.AddChar(polish_chars[i]);
            }

            builder.BuildRanges(&ranges);
        }
        return ranges.Data;
    }
}
