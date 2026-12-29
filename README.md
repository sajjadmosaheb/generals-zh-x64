# Command & Conquer: Generals — Zero Hour (64-bit Port)

> 🇮🇷 [راهنمای فارسی (Persian README)](README.fa.md)

A **native 64-bit (x64)** port of *Command & Conquer: Generals — Zero Hour*, built on top of [TheSuperHackers/GeneralsGameCode](https://github.com/TheSuperHackers/GeneralsGameCode) (derived from Electronic Arts' official GPL-3.0 source release), with **OpenAL Soft + FFmpeg audio/video**, modern GPU compatibility (NVIDIA, AMD, and Intel iGPU), unlimited RAM/resolution support, and a ready-to-use **Linux Wine + DXVK** installer/launcher.

> **Legal Notice:** This repository contains **only GPL-3.0 source code and scripts**. It does **not** distribute any copyrighted Electronic Arts game assets (`.big` archives, textures, maps, audio, or movies). You must own a legal copy of *Command & Conquer: Generals — Zero Hour* (e.g., Steam / EA App / The First Decade) to supply the game data files. *Command & Conquer* is a trademark of Electronic Arts Inc.; this project is not affiliated with EA.

---

## Key Highlights & Engineering Fixes

- **True 64-bit (x64) Architecture:** Removes legacy 32-bit 2GB/4GB memory ceilings; built with Visual Studio 2022 + CMake (`-A x64`), including a static `D3DX8Shim` and x64 `DbgHelp` / `StackWalk64` crash reporting.
- **Critical x64 Memory & Texture Fixes (contributed upstream):**
  - `WWLib/mempool.h`: Fixed 32-bit block header pointer arithmetic in `ObjectPoolClass` / `AutoPoolClass` that caused memory corruption and teardown crashes on x64 ([TheSuperHackers/GeneralsGameCode#3838](https://github.com/TheSuperHackers/GeneralsGameCode/pull/3838)).
  - `WW3D2/ddsfile.h`: Fixed `LegacyDDSURFACEDESC2::Surface` (`void*` → `unsigned`) so the on-disk DX7 DDS header stays 124 bytes on x64 instead of 136 bytes ([TheSuperHackers/GeneralsGameCode#3839](https://github.com/TheSuperHackers/GeneralsGameCode/pull/3839)).
- **Complete OpenAL Soft + FFmpeg Audio Engine:** Replaced 32-bit-only Miles Sound System (`mss32.dll`) with an OpenAL Soft + FFmpeg backend (ported from `feliwir`'s PR #784) with fixes for:
  - `PlayingOALAudio` union pointer corruption (eliminated ~12s crash on movie stream release)
  - `OpenALAudioManager::selectProvider()` / `initSamplePools()` bug that left 2D/3D sample pools uninitialized (76,178 "no channels" culls → 0)
  - Stream playback, looping, and volume/gain scaling
- **Modern GPU Compatibility:**
  - Works with `d3d8to9` (x64) on Windows across NVIDIA, AMD, and Intel GPUs.
  - Auto-enables Windows `D3D9On12` on Intel primary adapters (fixes crash inside `igdumdim64.dll`; opt-out via `DisableD3D9on12.txt`).
- **Stability & Quality-of-Life:**
  - Null-pointer guards in `W3dWaypointBuffer.cpp` and `W3DWater.cpp` (`SCMNode`, `m_skyBox`).
  - Self-contained `Base/*.big` mounting (prevents LAN mismatch from host registry installs).
  - Skips full WW3D asset purge when maps lack `AssetUsage.txt` (faster map loading).
  - `FPSLimit = no` respected in `Options.ini` even under `VeryHigh` LOD preset.
  - Diagnostic VEH/watchdog hooks gated behind `ZH_DIAG=1`.
- **Linux Support (`linux-port/`):** Automated Wine 64-bit + DXVK (Vulkan) installer and launcher with multi-monitor virtual desktop edge-scroll fix (`--vdesktop`), fsync/esync frame pacing, and LAN compatibility with the Windows x64 build.

For the full chronological engineering diary (MiniDump analysis, WASAPI metering, backbuffer verification, etc.), see [docs/BUILD-LOG.md](docs/BUILD-LOG.md).

---

## Building from Source (Windows x64)

### Prerequisites
- Visual Studio 2022 (Desktop development with C++)
- CMake 3.25+ / 4.x
- Windows 10/11 SDK (x64)
- OpenAL Soft x64 (`OpenAL32.lib` / `OpenAL32.dll`) and FFmpeg x64 dev libraries

### Configure & Build
```bash
cmake -B build/x64 -S . -A x64 -DRTS_BUILD_OPTION_OPENAL=ON
cmake --build build/x64 --config Release --target z_generals
```
Output binary: `build/x64/GeneralsMD/Release/generalszh.exe`

---

## Running on Windows & Linux

### Windows
1. Place `generalszh.exe` alongside the open-source runtime DLLs (`D3D8.dll` from `d3d8to9` x64, `OpenAL32.dll` from OpenAL Soft x64, and FFmpeg x64 DLLs).
2. Copy the game assets (`*.big`, `Data/`, `Maps/`, and base `Base/W3D.big`, `Base/Terrain.big`, `Base/shaders.big`) from your legal copy of *Generals: Zero Hour*.
3. Run `generalszh.exe`.

### Linux (Wine + DXVK)
See [linux-port/README-LINUX.md](linux-port/README-LINUX.md) for the automated installer (`linux-port/install-linux.sh`) and launcher (`linux-port/generals-zh.sh`).

### LAN Multiplayer
All players on the LAN (Windows and Linux) must use the **exact same x64 build and archive set** (x64 builds are not lockstep-compatible with legacy 32-bit VC6 retail builds).

---

## Credits & License

This project stands on the shoulders of:
- **Electronic Arts** — Official GPL-3.0 source code release (February 2025)
- **[TheSuperHackers / GeneralsGameCode](https://github.com/TheSuperHackers/GeneralsGameCode)** — Mainline community codebase and modernization
- **Stephan Vedder (`feliwir`)** — Original OpenAL audio device prototype (PR #784)
- **crosire (`d3d8to9`)**, **OpenAL Soft**, **FFmpeg**, and **DXVK**

Licensed under the **GNU General Public License v3.0** — see [LICENSE.md](LICENSE.md).
