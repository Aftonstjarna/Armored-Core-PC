# Armored Core PC

Native Linux (`x86_64` and `ARM64`), Windows (`x86_64`), macOS (`ARM64` / Metal), and Android (`arm64-v8a`) port of *Armored Core* (PlayStation, `SCUS-94182` / `SLUS-01323`), running the
decompiled C source on a native SDL3/Vulkan (or Metal) PsyQ runtime. The `psyq/`, `backend/`, and `host/`
layers are structured so *Project Phantasma* and *Master of Arena* can share the same runtime later.

Current version: **`v0.7.1`** (early release — playtesting ongoing).

> This project is developed with AI coding assistance. Features are tracked as work in progress and
> pending human playtesting until verified in-game.

> **Bring your own disc.** This repository contains no ROMs, disc images, retail tables, or
> copyrighted game assets.

[![Watch gameplay on YouTube](https://markdown-videos-api.jorgenkh.no/youtube/4HQ_yV-N_tU)](https://www.youtube.com/watch?v=4HQ_yV-N_tU)

*[Watch gameplay on YouTube](https://www.youtube.com/watch?v=4HQ_yV-N_tU)*

## Download & First Run

1. Download the archive for your platform from the Releases page and extract it to a folder of your choice:
   - `ac1-v0.7.1-linux-x86_64.tar.gz` (Linux x86_64)
   - `ac1-v0.7.1-linux-arm64.tar.gz` (Linux ARM64 — **experimental**)
   - `ac1-v0.7.1-windows-x86_64.zip` (Windows x86_64)
   - `ac1-v0.7.1-macos-arm64.tar.gz` (macOS Apple Silicon / Metal — **experimental**)
   - `ac1-v0.7.1-android-arm64.apk` / `ac1-v0.7.1-android-arm64-debug.apk` (Android `arm64-v8a` — **experimental**; or build from source via [android/README.md](android/README.md))
2. Supply your own clean USA PlayStation `.chd`, `.cue`/`.bin`, or `.bin` image (MODE2/2352). Place
   it in the same folder as `ac1` to auto-fill it, or select/drag it into the setup window.
3. Run `ac1` directly. On Linux and Steam Deck, you can
   also add `ac1` as a Non-Steam Game and launch it natively without setting a compatibility layer.
4. On first run, the built-in setup window opens automatically:
   - Choose a **Modern** or **Original** settings preset and optionally enable **Portable Install**
     before launching.
   - Click **Extract** to unpack files into `./assets/ac1/` next to `ac1` and verify against the
     built-in manifests for *Armored Core*, *Project Phantasma*, and *Master of Arena*. Click
     **Launch Game** when finished.
   - Click **Use Directly** (for *Armored Core* USA images) to boot straight from the `.chd`,
     `.cue`, or `.bin` without extracting. The path is saved in `settings.ini` as `disc_image=...`
     (if moved or deleted later, `ac1` reopens the setup window).
   - Switch to **Extract CHD to CUE/BIN** anytime to convert a `.chd` image into `.cue` and `.bin`
     files.
   - Switch to **Locale Pack** (requires extracted base USA assets) to extract Japanese voices, subtitles, menus, FMVs, and dialogs from
     a user-supplied Japan disc image (or apply an `.xdelta3` undub patch), or to install the PT-BR
     fan translation disc into `locale/pt-br/`.
   - Switch to **Mods** to enable, disable, and reorder mods installed in `mods/`.

## Features

- **Game coverage:** Full campaign mission overlays, AC Test, split-screen VS Mode, and UDP LAN VS
  multiplayer (replacing the PlayStation Link Cable, configurable directly under Title Screen
  **VS Mode → LAN VS**) with rollback netcode (`ROLLBACK`, `RB-FAST`, `ORIGINAL` lockstep),
  `AUTO` / `0–4` input delay, an `F3` netgraph telemetry overlay, a merged 10-map pool across
  Splitscreen and Link VS (**VS MAPS** / **LINK MAP**), persistent **VS STAGE** / **VS TIME LIMIT**
  rules, opt-in **AUTOLOAD SAVE** for the first save slot, and deterministic **Auto P2 (Fewer Parts)**
  slot assignment.
- **Graphics & performance:** Vulkan/SDL3 GPU-accelerated 3D renderer (Metal MSL backend on macOS ARM64, plus CPU software fallback),
  `Auto` / `1x–12x` internal resolution scaling, output scaling filter (`Nearest`, `Pixel Art`,
  `Linear`), RetroArch `.slangp` multi-pass shader presets loaded from `filters/` (**SHADER PRESET**
  and **SHADER RES** under **Options → Graphics**), `4:3`, `16:10`, `16:9`, and `21:9` aspect ratios, configurable UI aspect ratio with HUD
  edge anchoring, widescreen split-screen VS, Vulkan mipmaps, up to 16× anisotropic filtering,
  hardware Vulkan **MSAA** (`Off`, `2x`, `4x`, `8x`),
  **COLOR DEPTH** (`PS1 15-BIT` / `24-BIT` true color), HD texture pack loading (`textures/`,
  including dynamic-paint `-pal.png` textures), an **Unlock Draw Distance** toggle, PGXP
  geometry/textures/Z-buffer, sharpening, scanlines, a framerate stepper (`Original`, `30`, `60`,
  `120`, `Unlocked`) keeping combat ticks at native 22 Hz, and a **PS1 Accurate Slowdown** toggle.
- **Controls:** Simultaneous gamepad and keyboard input, proportional twin-stick analog controls
  with 360° analog movement (`360 DEG` / `OG 8-WAY`), radial deadzone, and smooth aiming across
  single-player, split-screen VS, and LAN VS; separate `ANALOG STRAFE` and `DIGITAL STRAFE` binds,
  configurable deadzone and response curve, New Game presets (`Analog`, `Original`, `Custom`),
  `PRESET ANALOG` / `PRESET ORIGINAL` in **Control Config**, and **Options → KB & MOUSE** with full
  in-game remapping across combat and menus, **WASD + Mouse** / **Classic** presets, and
  balance-preserving decoupled **Mouse Aim** (with sensitivity and Y-invert), plus direct keyboard
  typing and paste in native name and LAN fields (with arrow-key symbol-grid navigation, `Esc` or
  empty-field `Backspace` to cancel, `Backspace` as backup Back, and `=` as backup Confirm).
- **Native menus & quality of life:** Title Screen `Options` and `Exit Game`, Nest `System` menu
  with `Audio`, `VS`, `KB & MOUSE`, `Graphics`, `Gameplay`, `Mods`, `TITLE SCREEN`, and `EXIT GAME`
  entries, `L2`/`R2` and `L1`/`R1` page scrolling in the Mission / Free Play list and Options pages,
  native `MASTER VOLUME` and `BGM VOLUME` sliders synced with `settings.ini`, independent `UI LANGUAGE`,
  `FMV LANGUAGE`, `VOICE (DUB)`, and `SUBTITLES` options with multi-locale pack support (`locale/`),
  in-mission map coordinates and yaw heading, Shop stat diffs against the
  currently equipped part (including `±N` feature diffs), Garage Square-sell with confirmation,
  configurable CD/menu loading speed for the Nest loading animation, per-playthrough Achievements
  viewer tied to `Overall %` (44 achievements including individual hidden-part awards, 10% progress
  toasts, and up to 3 stacked unlock toasts), per-save Human+ toggle, opt-in **POST-GAME H+** reset toggle, autosave toggle, startup FMV skip options, and a native-styled
  `Esc` exit confirmation dialog. Cheats are configured in `settings.ini`.
- **Emblem editor:** Undo/redo, mirror drawing, color pick, extra sample pages, picture import, and
  saved emblems in the garage's emblem editor (see [docs/EMBLEM_TOOLS.md](docs/EMBLEM_TOOLS.md);
  verified on Linux, Windows playtesting pending).
- **Experimental Mod loader & custom missions:** Game-agnostic JSON mod loader (default-off; reads
  `mods/<id>/mod.json` and `mods/load_order.json`) with **Options → Mods** and the setup window's
  **Mods** tab for enabling and reordering mods. Supports layered asset, texture, and locale
  overrides, unlimited custom AC parts (including custom blade waves usable without Human+),
  unlimited custom Nest mail rewards, and unlimited custom JSON missions (`missions/*.json`)
  selectable in Mission and Free Play lists, with companion `.mods.json` save state stored alongside
  `.sav` slots.
- **Audio, saves & companion media:** SPU reverb presets, Gaussian (default) and HQ cubic SPU
  interpolation with adaptive buffering,
  playthrough-paged 99-slot save system with a dedicated auto slot, Square delete confirmation,
  automatic migration of PS1 `.mcd` memory cards placed in `saves/mcd/`, background-threaded custom
  soundtrack replacement (FLAC/OGG/WAV via `ffmpeg` if installed), custom cutscenes (up to 4K/60fps
  with raw/MP4 dumper), HD texture packs (`textures/`), and portable mode (`portable.txt`, `saves/`,
  `settings.ini`, `music/`, and `cutscenes/` beside `ac1`).

### Campaign playtesting status

- **Campaign cleared (Linux):** All **47 of 47** campaign missions plus the opening Raven Test
  (**48 missions total**) cleared end-to-end on Linux, covering both the **Chrome** and **Murakumo**
  routes, all alternate and optional contracts, **Free Play**, and all **11 of 11** hidden parts.
- **Ongoing testing:** ARM builds (Linux ARM64, macOS ARM64, and Android ARM64) are **experimental**. Windows x86_64 builds, RetroArch `.slangp` shader presets, PT-BR locale support, custom mods and missions, and recently added QoL
  features remain under ongoing playtesting.

## Saves, Settings, and Controls

By default, saves, `settings.ini`, and optional companion media folders (`music/`, `cutscenes/`, `filters/`, and
`mods/`) are stored in the per-user SDL preferences directory (`~/.local/share/armored-core-pc/saves/`).

- **Portable mode:** Automatically enabled if `portable.txt`, `settings.ini`, or `saves/` is in
  the same folder as `ac1` (or pass `--portable`). Keep `saves/`, `music/`, `cutscenes/`, `filters/`, `mods/`,
  and `settings.ini` beside the binary.
- **Diagnostic logging:** Off by default. To write `ac1.log` for troubleshooting, set **Gameplay →
  DIAGNOSTIC LOG** (`OFF` / `BASIC` / `FULL`), edit `[Diagnostics]` (`diag_log`, `diag_input`,
  `diag_collision`) in `settings.ini`, or pass `--diag`.
- **PS1 memory card import:** Drop existing `.mcd` memory card images into `saves/mcd/` to import
  saves automatically into the playthrough-paged save system.
- **Custom music & cutscenes:** Put replacement FLAC/OGG/WAV tracks in `music/` and replacement
  videos in `cutscenes/` (requires `ffmpeg` on `PATH`), then enable them under **Audio** or
  **Gameplay**.

### Default keyboard controls

Connected gamepads work simultaneously with the keyboard for Player 1. Pass `--split-pads` to
assign the second controller to Player 2. Keyboard/mouse bindings, **WASD + Mouse** / **Classic**
presets, and decoupled **Mouse Aim** can be configured in-game under **Options → KB & MOUSE**.

| Action | Keyboard default |
| --- | --- |
| D-pad | Arrow keys |
| Cross / Circle | `Z` (or `=` backup) / `X` (or `Backspace` backup) |
| Square / Triangle | `A` / `S` |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` or `Tab` / `3` or `Left Shift` |
| Start / Select | `Enter` / `Space` or `Backspace` |
| Text entry | Direct keyboard typing, arrow keys for symbol grid, `Esc` or empty `Backspace` to cancel |
| Exit prompt | `Esc` |
| Soft reset (to Title Screen) | Hold `L1 + L2 + R1 + R2 + Start + Select` |

## Advanced Install

### Prerequisites (building from source)

Linux x86_64 with CMake 3.20+, Ninja, Clang (for `-fms-extensions` / `__ptr32`), `lld`, Python 3
(build-time symbol generation only), and Rust/Cargo (used automatically by CMake to embed the disc
installer library into `ac1`; pass `-DAC_EMBED_INSTALLER=OFF` to skip Cargo). SDL3 is linked
statically into the binary; if no SDL3 package is found, CMake fetches and builds SDL3 3.4.22
automatically (pass `-DAC_FETCH_SDL3=ON` to force building from source, or `-DAC_SDL3_SHARED=ON` to
use a shared system SDL3 package). If SDL3 is installed in a custom prefix, pass
`-DSDL3_DIR=/path/to/lib/cmake/SDL3`.

### Build, test, and run

```bash
# Run embedded installer unit tests
cargo test --locked --manifest-path installer/Cargo.toml

# Build, test, and run (Linux)
cmake -S . -B build/linux64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux64

# Tests
./build/linux64/gte_test
./build/linux64/disc_fs_test --assets assets/ac1
./build/linux64/pacer_test
./build/linux64/audio_vol_test
./build/linux64/save_test
./build/linux64/rollback_test
./build/linux64/input_test
./build/linux64/cd_speed_test
./build/linux64/locale_test
./build/linux64/config_preset_test
./build/linux64/tex_cache_test
./build/linux64/mod_test
for t in convert disc history mirror png; do ./build/linux64/emblem_${t}_test; done

# Run
./build/linux64/ac1
```

Windows x86_64 builds are supported using **MSYS2 `CLANG64`** (`clang`, `lld`, `llvm`, `cmake`,
`ninja`, `python`) and Rust `x86_64-pc-windows-gnullvm` with
`CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER=clang`:

```bash
cargo test --locked --manifest-path installer/Cargo.toml --target x86_64-pc-windows-gnullvm
cmake -S . -B build/win64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DAC_FETCH_SDL3=ON
cmake --build build/win64
```

Windows x86_64 builds are tested on Windows Steam Deck; playtesting is ongoing.

### CLI flags

- **Setup & disc:** `--installer`, `--disc IMAGE`, `--install DISC`, `--install-locale PATCH_OR_DISC`,
  `--install-undub PATCH_OR_DISC`, `--verify-disc DISC`,
  `--extract-cd CHD`, `--out PATH`, `--assets DIR`
- **Paths & mode:** `--save-dir DIR`, `--portable`, `--no-window`, `--fast`, `--vblanks N`,
  `--log PATH`, `--diag`, `--diag-log`, `--diag-input`, `--diag-collision`
- **Graphics & pacing:** `--renderer <gpu|soft>`, `--scale <auto|1..12>`,
  `--filter <nearest|pixelart|linear>`, `--wide` / `--no-wide`, `--aspect <4:3|16:10|16:9|21:9>`,
  `--ui-aspect <auto|4:3|16:10|16:9|21:9>`, `--pgxp` / `--no-pgxp`, `--pgxp-tex` / `--no-pgxp-tex`,
  `--pgxp-zbuf` / `--no-pgxp-zbuf`, `--true-color` / `--no-true-color`, `--msaa <off|2|4|8>`, `--unlock-draw-distance` / `--no-unlock-draw-distance`,
  `--hd-textures` / `--no-hd-textures`, `--dump-textures` / `--no-dump-textures`,
  `--sharpen <0..100>`, `--scanlines <0..3>`, `--filter-preset PATH`, `--filters-dir DIR`,
  `--filter-res <native|2x|viewport>`, `--fps <original|30|60|120|unlocked>`,
  `--ps1-slowdown` / `--no-ps1-slowdown`
- **Input & camera:** `--camera-dist <100..200>`, `--deadzone <0..50>`, `--touch-controls <auto|on|off>`, `--split-pads`
- **Audio & FMVs:** `--volume <0..100>`, `--ui-lang CODE`, `--fmv-lang auto|CODE`, `--voice-lang CODE`,
  `--subtitles off|CODE`, `--custom-music`, `--music-dir DIR`, `--custom-cutscenes`,
  `--cutscenes-dir DIR`, `--movies`, `--skip-startup-movies`, `--skip-startup-all`, `--skip-movies`,
  `--dump-fmvs` / `--dump-fmvs-raw`
- **Mods:** `--no-mods`, `--mods-dir DIR`
- **LAN VS:** `--lan-host [PORT]`, `--lan-join <HOST[:PORT]>`, `--lan-rollback`,
  `--lan-rollback-fast`, `--lan-lockstep`, `--lan-delay <auto|0..4>`,
  `--lan-netgraph <off|compact|graph|0..2>`, `--vs-auto-p2` / `--no-vs-auto-p2`,
  `--vs-all-maps` / `--no-vs-all-maps`, `--vs-autoload-save` / `--no-vs-autoload-save`

## Credits & Contributors

- **[Wyrelade](https://github.com/Wyrelade)** — `DW2-PC` (CC0 1.0) native PsyQ, GTE core,
  SPU/XA/MDEC, and SDL3/Vulkan HD/PGXP rendering backend, plus the original `Armored-Core-Decomp`
  foundation.
- **[nin9ball](https://github.com/nin9ball)** — completed matching C decompilations
  of `Armored-Core-Decomp`, `Armored-Core-PP-Decomp`, and `Armored-Core-MoA-Decomp` (CC0 1.0), and
  contributed the garage emblem editor tools.
- **SDL3** (zlib license) for windowing, GPU, audio, and controller input.
- **[chd-rs](https://github.com/SnowflakePowered/chd-rs)** (BSD-3-Clause),
  **[eframe / egui](https://github.com/emilk/egui)** (MIT/Apache-2.0), and
  **[rfd](https://github.com/PolyMeilex/rfd)** (MIT) for the embedded Rust disc installer.
- **[cJSON](https://github.com/DaveGamble/cJSON)** (MIT license) for JSON mod manifest and
  custom-mission parsing.
- **[librashader](https://github.com/SnowflakePowered/librashader)** for RetroArch `.slangp`
  multi-pass shader preset support.
- **[RetroTouch](https://github.com/Andiweli/RetroTouch)** (MIT license) for Android on-screen
  touch controls.
- **FFmpeg** (optional runtime tool) for custom music and cutscene decoding.

## License

Project code is released under [CC0 1.0](LICENSE). *Armored Core* and its assets belong to their
respective owners.
