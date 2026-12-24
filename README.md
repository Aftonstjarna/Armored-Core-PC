# Armored Core PC (WIP)

Work-in-progress native Linux PC port of *Armored Core* (PlayStation, `SCUS-94182` / `SLUS-01323`),
running the decompiled C source on a native SDL3/Vulkan PsyQ runtime. The `psyq/`, `backend/`, and
`host/` layers are structured so *Project Phantasma* and *Master of Arena* can share the same
runtime later.

> This project is developed with AI coding assistance. Features are tracked as work in progress and
> pending human playtesting until verified in-game.

> **Bring your own disc.** This repository contains no ROMs, disc images, retail tables, or
> copyrighted game assets.

## Current Features (WIP — Playtesting Ongoing)

- **Game coverage:** Full campaign mission overlays, AC Test, split-screen VS Mode, and UDP LAN VS
  multiplayer (replacing the PlayStation Link Cable, configurable directly under Title Screen
  **VS Mode → LAN VS**).
- **Graphics & performance:** Vulkan/SDL3 GPU-accelerated 3D renderer (with CPU software fallback),
  1x–8x internal resolution scaling, output scaling filter (`Nearest`, `Pixel Art`, `Linear`), 16:9
  and 16:10 widescreen, PGXP geometry/textures/Z-buffer, sharpening, scanlines, and a framerate stepper
  (`Original`, `30`, `60`, `120`, `Unlocked`) using continuous-alpha interpolation while keeping
  combat ticks at native 22 Hz.
- **Controls:** Simultaneous gamepad and keyboard input, proportional twin-stick analog controls,
  optional separate Digital Strafe and Analog Strafe binds, configurable deadzone and response
  curve, and New Game control presets (`Analog`, `Original`, `Custom`).
- **Native menus & quality of life:** Title Screen `Options` and `Exit Game`, Nest `System` menu
  with `Graphics`, `Gameplay`, `TITLE SCREEN`, and `EXIT GAME` entries, native `MASTER VOLUME` and
  `BGM VOLUME` sliders synced directly with `settings.ini`, native per-playthrough Achievements
  viewer tied to `Overall %` (with native-styled unlock toasts), per-save Human+ toggle, autosave
  toggle, startup FMV skip options, and a native-styled `Esc` exit confirmation dialog. Cheats are
  configured in `settings.ini`.
- **Saves & companion media:** Playthrough-paged 99-slot save system with a dedicated auto slot,
  Square delete confirmation, automatic migration of PS1 `.mcd` memory cards placed in `saves/mcd/`,
  custom soundtrack replacement (FLAC/OGG/WAV via `ffmpeg` if installed), custom cutscenes, and
  portable mode (`saves/`, `music/`, `cutscenes/`, and `settings.ini` alongside the binary).

## Setup, Saves, Controls & Media

### Extracting your disc

Supply your own clean USA PlayStation `.chd`, `.cue`/`.bin`, or `.bin` image (MODE2/2352).

Launch `ac1` directly — on a first-time run (when no extracted assets are found), the built-in
setup window opens automatically (no Python or `chdman` required). If a disc image is in the same
folder as `ac1`, its path is filled in automatically. Pick your disc image (or drag and drop it
onto the window) and either:

- Click **Extract** to unpack files into `./assets/ac1/` in the same folder as `ac1` (gitignored)
  and verify against the embedded manifests for *Armored Core*, *Project Phantasma*, and
  *Master of Arena*. Click **Launch Game** when extraction finishes.
- Click **Use Directly** (for *Armored Core* USA images) to boot straight from the `.chd`, `.cue`,
  or `.bin` with no extraction and no duplicate disk space. The chosen path is saved in
  `settings.ini` as `disc_image=...` (if moved or deleted later, `ac1` reopens the setup window).

To open the setup tool anytime, pass `--installer`. CLI modes are also built into `ac1`:

- `./ac1 --disc "/path/to/Armored Core (USA).chd"` (boot directly from an image without modifying `settings.ini`)
- `./ac1 --install "/path/to/Armored Core (USA).chd"` (optional `--out DIR`)
- `./ac1 --verify-disc "/path/to/Armored Core (USA).chd"`
- `./ac1 --extract-cd "/path/to/Armored Core (USA).chd"` (converts `.chd` to `.cue`/`.bin`, like `chdman extractcd`; optional `--out DIR|FILE.cue`)

### Saves, settings, and companion folders

By default, saves, `settings.ini`, and optional companion media folders (`music/` and `cutscenes/`)
are stored in the per-user SDL preferences directory.

- **Portable mode:** Pass `--portable` or place `saves/`, `music/`, `cutscenes/`, or `settings.ini`
  in the same directory as the `ac1` binary to keep data beside the executable.
- **PS1 memory card import:** Place existing `.mcd` memory card images in `saves/mcd/` to import
  saves automatically into the playthrough-paged save system.
- **Custom music & cutscenes:** Put replacement FLAC/OGG/WAV tracks in `music/` and replacement
  videos in `cutscenes/` (requires `ffmpeg` on `PATH`), then enable them in settings or via CLI
  flags.

### Default controls

Connected gamepads work simultaneously with the keyboard for Player 1. Pass `--split-pads` to
assign the second controller to Player 2. On New Game, you can choose between `Analog`, `Original`,
and `Custom` (preserving changes made in Title Screen `Options`).

| Action | Keyboard default |
| --- | --- |
| D-pad | Arrow keys |
| Cross / Circle | `Z` / `X` |
| Square / Triangle | `A` / `S` |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` or `Tab` / `3` or `Left Shift` |
| Start / Select | `Enter` / `Space` or `Backspace` |
| Exit prompt | `Esc` |

## Advanced Install

### Prerequisites

Linux x86_64 with CMake 3.20+, Ninja, Clang (for `-fms-extensions` / `__ptr32`), `lld`, and
Rust/Cargo (used automatically by CMake to embed the disc installer into `ac1`; pass
`-DAC_EMBED_INSTALLER=OFF` to skip Cargo). Python 3 is only needed when building the C game binary
from source (end users running `ac1` do not need Python or `chdman`). SDL3 is linked statically into
the binary; if no SDL3 package is found, CMake fetches and builds SDL3 3.4.0 automatically (pass
`-DAC_FETCH_SDL3=ON` to force building from source, or `-DAC_SDL3_SHARED=ON` to use a shared system
SDL3 package). If SDL3 is installed in a custom prefix, pass `-DSDL3_DIR=/path/to/lib/cmake/SDL3`.

### Build, test, and run

```bash
# Run installer unit tests (CMake builds and links libac_installer.a into ac1 automatically)
cargo test --manifest-path installer/Cargo.toml

# Build and run the game (pass -DAC_CARGO_OFFLINE=ON for offline Cargo builds, or
# -DAC_EMBED_INSTALLER=OFF to build without the embedded installer)
cmake -S . -B build/linux64 -G Ninja
cmake --build build/linux64
./build/linux64/ac1 --installer
./build/linux64/gte_test
./build/linux64/disc_fs_test --assets assets/ac1
./build/linux64/pacer_test
./build/linux64/audio_vol_test
./build/linux64/save_test
./build/linux64/ac1 --assets assets/ac1
```

### CLI flags

- **Paths & mode:** `--assets DIR`, `--save-dir DIR`, `--portable`, `--no-window`, `--fast`,
  `--vblanks N`
- **Graphics & pacing:** `--renderer <gpu|sw>`, `--scale <1..8>`, `--filter <nearest|pixel|linear>`,
  `--wide` / `--no-wide`, `--aspect <4:3|16:10|16:9>`, `--pgxp` / `--no-pgxp`, `--pgxp-tex` / `--no-pgxp-tex`, `--pgxp-zbuf` /
  `--no-pgxp-zbuf`, `--sharpen <0..100>`, `--scanlines <0..3>`,
  `--fps <original|30|60|120|unlocked>`
- **Input & camera:** `--camera-dist <0..4>`, `--deadzone <0..50>`, `--split-pads`
- **Audio & FMVs:** `--volume <0..100>`, `--custom-music`, `--music-dir DIR`, `--custom-cutscenes`,
  `--cutscenes-dir DIR`, `--movies`, `--skip-startup-movies`, `--skip-startup-all`, `--skip-movies`
- **LAN VS:** `--lan-host`, `--lan-join <ip>`

## Credits & Contributors

- **[Wyrelade](https://github.com/Wyrelade)** — `DW2-PC` (CC0 1.0) native PsyQ, GTE core,
  SPU/XA/MDEC, and SDL3/Vulkan HD/PGXP rendering backend, plus the original `Armored-Core-Decomp`
  foundation.
- **[nin9ball](https://github.com/nin9ball)** — completed matching C decompilations of
  `Armored-Core-Decomp`, `Armored-Core-PP-Decomp`, and `Armored-Core-MoA-Decomp` (CC0 1.0).
- **SDL3** (zlib license) for windowing, GPU, audio, and controller input.
- **[chd-rs](https://github.com/SnowflakePowered/chd-rs)** (BSD-3-Clause), **[eframe / egui](https://github.com/emilk/egui)** (MIT/Apache-2.0), and **[rfd](https://github.com/PolyMeilex/rfd)** (MIT) for the self-contained Rust disc installer.
- **FFmpeg** (optional runtime tool) for custom music and cutscene decoding.

## License

Project code is released under [CC0 1.0](LICENSE). *Armored Core* and its assets belong to their
respective owners.
