# Armored Core PC (WIP)

Work-in-progress native PC port of *Armored Core* (PlayStation, `SCUS-94182`), built to run the
decompiled C source with a native SDL3/Vulkan PsyQ runtime. The `psyq/`, `backend/`, and `host/`
layers are kept modular so *Project Phantasma* and *Master of Arena* can plug into the same runtime
later.

> This project is being developed with AI coding assistance. Code is verified by unit tests, clean
> native builds, and eventually direct playtesting before any feature is marked complete.

> **Bring your own disc.** This repository contains no ROMs, disc images, retail tables, or
> copyrighted game assets.

## Status

- **Milestone 1A-1 (foundation, pending human testing):**
  - Integrated CC0 1.0 `psyq/` and `backend/` layers adapted from `Wyrelade/DW2-PC`.
  - Extended `psyq/gte.c` / `psyq/gte_native.h` with all 50+ inline GTE macros used by AC1's
    `include/gte.h`.
  - Replaced DW2's embedded `ratan_tbl.bin` with generated `math.h` `atan()` lookup initialization.
  - Added CMake/Ninja Linux x64 build (`ac_gte`, `ac_backend`, `ac_disc_fs`, `gte_test`,
    `disc_fs_test`).
- **ROM extractor & extracted-disc backend (implemented, pending human testing):**
  - Added `tools/extract_rom.py` (pure Python 3) supporting AC1 (`SCUS_941.82` / `SLUS_013.23`),
    Project Phantasma (`SLUS_006.70`), and Master of Arena (`SLUS_010.30` / `SLUS_010.81`) with
    hash-only manifests in `configs/{ac1,pp,moa}/manifest.txt`.
  - Added `host/disc_fs.c` implementing `psyq/libcd.c`'s `Host_Pak*` interface over extracted files
    (`2048 B` Form 1 + raw `2336 B` `.XA`/`.STR` sectors). Direct `.bin`/`.chd` reading can plug
    into the same interface later.
- **Milestone 1A-2 (boot & loading screen, confirmed in windowed mode):**
  - Added the SDL3/headless `host/` runtime (`--assets`, `--no-window`, `--movies`, `--press`,
    `--fast`, `--vblanks`, `--shot-dir`, `--shot-at`), BIOS event/pad/card/timer stubs
    (`psyq/libapi.c`), `libsnd` stubs (`psyq/libsnd_stub.c`), and `TIM`/`CdSearchFile`/`CdRead`/`CdReadSync`/matrix helpers.
  - Wired AC1's `main` (`games/ac1/src/main/1664.c`) to link and boot natively on Linux x64, mount
    `COM\RTIM.T`, `COM\FDAT.T`, and the 16 `MS\*.T` archives, load `FDAT_201`, and render the
    pulsing "Now Loading" screen (windowed display confirmed by human testing).
- **Milestone 1B (`FDAT_201` title screen & menus, pending human testing):**
  - Compiled and linked `FDAT_201` (`games/ac1/src/fdat201/fdat201.c`) natively on Linux x64
    alongside `main`, sharing exact 32-bit pointer layouts inside `Ps1_Ram` (`__ptr32`) and
    relocating all `FDAT_201` data/function pointer tables on load (`tools/gen_ovl_relocs.py`).
  - Added async CD completion events, memory-card no-card event responses, `InitHeap2`,
    `DMACallback`, `RotMatrix`, `CompMatrix`, `TransMatrix`, `SetLightMatrix`, `SetColorMatrix`,
    `SetBackColor`, `SetGeomScreen`, `SetDrawArea`, `SetTexWindow`, `MargePrim`, and `libsnd` stubs.
  - Added PS1 STR Version 3 (Huffman DC difference) decoding to `backend/mdec.c` so the opening
    movies decode instead of showing a black screen after the Agetec splash.
  - Converted the remaining 21 raw double-pointer (`**`) casts and declarations in `fdat201.c` to
    `__ptr32` (fixing the menu/New Game crash) and guarded uncompiled mode overlays (`FDAT_202..204`)
    to log and return cleanly to the menu until Milestone 1C.
  - Verified in headless mode that AC1 plays `ACOPA.STR` with `--movies` and navigates from the
    title screen through **Scenario Mode → New Game → PILOT NAME** with `--press` without crashing.
    Interactive windowed testing of both fixes is pending.
- **Static SDL3 & multi-controller input (pending human testing):**
  - Updated `CMakeLists.txt` to link SDL3 statically by default (no runtime `libSDL3.so`
    dependency), automatically building SDL3 3.4.0 via `FetchContent` if not preinstalled (or when
    `-DAC_FETCH_SDL3=ON` is passed).
  - Added `host/input.{h,c}` with hotplug + detach pruning, deduplicated `SDL_Gamepad` and raw
    `SDL_Joystick` tracking, left-stick D-pad fallback, and full PS1 button mapping (including
    L1/R1/L2/R2 and L3/R3). By default all connected controllers and the keyboard feed Player 1;
    pass `--split-pads` for 2P VS mode.
- **Next:** Compile and link `FDAT_202..204` and mission overlays, then wire full SPU/VAB audio and
  modern input/rendering features.

## Extracting your disc

Supply your own clean USA PlayStation `.cue`/`.bin` image (MODE2/2352). If you have a `.chd`,
convert it first with `chdman extractcd -i game.chd -o game.cue`.

```bash
python3 tools/extract_rom.py "/path/to/Armored Core (USA).cue"
```

Files are extracted into `assets/<game>/` (gitignored) and checked against the hash-only manifest
in `configs/<game>/manifest.txt`. Pass `--out DIR` to write somewhere else or `--verify-only` to
check a disc without extracting.

## Building on Linux (Advanced Install)

Prerequisites: CMake 3.20+, Ninja, Clang (x86_64, for `-fms-extensions` / `__ptr32`), and `lld`.
SDL3 is linked statically into the binary; if no SDL3 package is found, CMake fetches and builds
SDL3 3.4.0 automatically (or pass `-DAC_FETCH_SDL3=ON` to force building it from source, or
`-DAC_SDL3_SHARED=ON` to prefer a shared system SDL3 package).

```bash
cmake -S . -B build/linux64 -G Ninja
cmake --build build/linux64
./build/linux64/gte_test
./build/linux64/disc_fs_test --assets assets/ac1
./build/linux64/ac1 --assets assets/ac1
```

Keyboard defaults: Arrow keys = D-pad, `Z` = Cross, `X` = Circle, `A` = Square, `S` = Triangle,
`Q`/`E` = L1/R1, `1`/`Tab` = L2, `3`/`Left Shift` = R2, `Enter` = Start, `Space`/`Backspace` =
Select, `Esc` = quit. Connected gamepads work simultaneously with the keyboard for Player 1; pass
`--split-pads` to assign the second controller to Player 2.

Pass `--no-window --fast --vblanks 600 --shot-dir /tmp/ac1_shots --shot-at 30 --shot-at 350` to run
a headless boot test through the Agetec logo to the title screen and capture display/VRAM PNGs. If
SDL3 is installed in a custom prefix, pass `-DSDL3_DIR=/path/to/lib/cmake/SDL3`.

## Credits & Contributors

- **[Wyrelade](https://github.com/Wyrelade)** — `DW2-PC` (CC0 1.0) native PsyQ, GTE core, SPU/XA/MDEC,
  and SDL3/Vulkan HD/PGXP rendering backend, plus the original `Armored-Core-Decomp` foundation.
- **[nin9ball](https://github.com/nin9ball)** — completed matching C decompilations of
  `Armored-Core-Decomp`, `Armored-Core-PP-Decomp`, and `Armored-Core-MoA-Decomp` (CC0 1.0).
- **SDL3** (zlib license) and **Dear ImGui** (MIT license, planned for settings UI).

## License

Project code is released under [CC0 1.0](LICENSE). *Armored Core* and its assets belong to their
respective owners.
