# Favorite Wheeler

SKSE plugin for Skyrim. A fork of [Wheeler](https://github.com/D7ry/wheeler) by dTry where the wheel mirrors
the game's favorites. Nexus page: https://www.nexusmods.com/skyrimspecialedition/mods/166290

The icons, fonts and INI files of the mod are not part of this repository.

## 5.1.1

Fixed a crash when highlighting an item or spell whose description contains only line breaks.

## 5.1.0

Identical SVG icons share a texture. Wheeler rasterizes icons in parallel at native resolution.
The `Icons` and `DataLoaded` entries in `wheeler.log` show startup timings.

## Compatibility

One DLL targets Skyrim SE 1.5.97, AE 1.6.x (Steam and GOG) and 1.7.x through Address Library.
Unequipping spells and shouts needs testing on SE 1.5.97.

Skyrim VR: built in, never run. Requires VR Address Library for SKSEVR.
Unequipping spells and shouts from the wheel is disabled in VR.
Please report VR display and input issues with `wheeler.log`.

## Build

Requires Visual Studio 2022 (C++ desktop workload), CMake 3.25+ and Ninja.
Include the OpenVR headers and Win64 library in `extern/openvr` in the CommonLibSSE-NG checkout.

Libraries, all for the `x64-windows-static-md` triplet:

| Library | Version built against | Passed as |
|---|---|---|
| [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) | 16.7.0 | `WHEELER_COMMONLIB_DIR` (source checkout) |
| Dear ImGui with the dx11 and win32 backends | 1.89.2 | `WHEELER_DEPS_DIR` |
| FreeType (with libpng, zlib, bzip2, brotli) | 2.12.1 | `WHEELER_DEPS_DIR` |
| spdlog, fmt, DirectXTK, DirectXMath, rapidcsv | 1.17.0, 12.2.1 | `CMAKE_PREFIX_PATH`, `RAPIDCSV_INCLUDE_DIRS` |
| nlohmann-json | 3.12.0 | `WHEELER_JSON_INCLUDE` |
| SimpleIni | 4.27 | `WHEELER_SIMPLEINI_INCLUDE` |

`WHEELER_DEPS_DIR` is a folder with `include/` (`imgui.h`, `imgui_impl_dx11.h`, `imgui_impl_win32.h`, `ft2build.h`,
`freetype/`) and `lib/` (`imgui.lib`, `freetype.lib`, `libpng16.lib`, `zlib.lib`, `bz2.lib`,
`brotlidec-static.lib`, `brotlicommon-static.lib`). A vcpkg installed tree (`<vcpkg>/installed/x64-windows-static-md`)
has this layout. It must not hold another CommonLibSSE version: its headers would be found first. Newer Dear ImGui
versions need a matching `src/include/lib/imgui_freetype.cpp`.

From a VS x64 developer prompt, with `V` = a vcpkg installed tree that holds all of the above:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%V% -DWHEELER_COMMONLIB_DIR=<CommonLibSSE-NG> -DWHEELER_DEPS_DIR=%V% -DRAPIDCSV_INCLUDE_DIRS=%V%/include -DWHEELER_JSON_INCLUDE=%V%/include -DWHEELER_SIMPLEINI_INCLUDE=%V%/include
cmake --build build --target wheeler
```

Output: `build/wheeler.dll`. Install as `SKSE/Plugins/wheeler.dll` over the files of the Nexus download.

## License

Copyright (C) 2025-2026 Saruzoru

GPL-3.0-or-later. See [LICENSE](LICENSE). This program is distributed without any warranty.
Statically links CommonLibSSE-NG (GPL-3.0-or-later).

Based on Wheeler, Copyright (c) 2024 dTry, BSD-3-Clause: [LICENSE-Wheeler.txt](LICENSE-Wheeler.txt).
`src/include/lib` holds Dear ImGui's FreeType builder (MIT) and NanoSVG (zlib license), each with its own notice.
Licenses of the linked libraries: [third_party_licenses](third_party_licenses).
