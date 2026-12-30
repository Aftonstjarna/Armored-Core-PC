# Changelog

All notable user-facing changes to *Armored Core PC* are documented here.

## [0.7.1] - 2026-12-30

Early release; playtesting ongoing. The Vulkan shader fix for Windows AMD GPUs remains pending reporter confirmation.

> **Note:** ARM builds (Linux ARM64, macOS ARM64, and Android ARM64) remain **experimental** and pending broader hardware playtesting.

### Changes
- **SPU reverb & Master Volume fix (#56):** Scaled SPU reverb output volume proportionally with **Master Volume** so lowering Master Volume keeps the dry/wet balance intact and setting it to 0% fully mutes audio (instead of leaking full-strength wet reverb), and synced live Master Volume adjustments in **Options → Audio** with FMV and notification chime volume.
- **Vulkan 24-bit / MSAA rendering fix (#56):** Split 1× (`MSAA = Off`) and MSAA HD shaders and removed `noperspective centroid` color interpolation with unconditional top-of-shader attribute loads, addressing missing menu boxes, diagonal quad cutouts, black speckles, and wavefront corruption seen on Windows AMD Vulkan drivers since v0.5.1.
- **Confirmation dialog text fix:** Restored the compact-font control code in confirmation prompts (such as Load/Save dialogs), fixing stray `↓8` glyphs and oversized text overlapping the `YES`/`NO` buttons introduced in v0.7.0.
- **Installer Locale Pack UI fix:** Fixed misaligned and right-edge-clipped **Browse...** and bottom action buttons in the setup window's **Locale Pack** tab, and noted that locale packs require an extracted base USA disc.

## [0.7.0] - 2026-12-28

Early release; playtesting ongoing. New platforms, shader presets, PT-BR locale support, and the Android APK locale installer remain pending broader human playtesting.

> **Note:** ARM builds (Linux ARM64, macOS ARM64, and Android ARM64) are **experimental** and pending broader hardware playtesting.

### Changes
- **New platforms (Linux ARM64, macOS ARM64, Android — experimental):** Added `AC_PIE` dynamic 16 MB arena (`AcPtr32` and 32-bit function handles) enabling native Linux ARM64 and macOS Apple Silicon (Metal MSL backend) releases, plus an Android (`arm64-v8a`) Gradle/NDK port with Storage Access Framework disc import, RetroTouch on-screen touch controls, Back pause/settings overlay, and built-in locale pack installer (in first-run setup and the Back menu). Prebuilt Android ARM64 APKs are included alongside the Linux, Windows, and macOS release archives.
- **RetroArch `.slangp` shader presets:** Added `librashader`-based multi-pass `.slangp` shader preset support via a sidecar `filters/` folder (**SHADER PRESET** and **SHADER RES** under **Options → Graphics**; `--filter-preset`, `--filters-dir`, `--filter-res`) with ellipsis truncation for long preset names.
- **PT-BR fan translation & `.cue` companion fallback:** Added auto-detection and compact (~4.6 MB) locale pack installation for the Brazilian Portuguese fan translation disc (`locale/pt-br`, custom ASCII font, 2-page subtitle font, literal `{`/`}` braces, and live font reload preserving Options row framing), plus companion `.bin` fallback when a `.cue` references a mismatched `.bin` filename.
- **SPU audio accuracy:** Enabled SPU reverb presets, protected releasing and looping voices from premature eviction, and set **Gaussian** as the default SPU interpolation mode.
- **Achievements expansion (44 total):** Replaced Tier 1 / Tier 2 hidden part achievements with individual achievements for all 11 hidden parts, added **Accidentally on Purpose**, **New Game Plus**, **Chrome Lackey**, **Murakumo Lackey**, **Fence Sitter**, and **Self Made**, renamed **Full Human Plus** to **Borged Up**, added 10% progress toasts and 3-toast stacking, and resized the in-game Achievements description box for 2-line descriptions.

## [0.6.1] - 2026-12-27

Early release; playtesting ongoing.

### Changes
- **Shop short-list crash fix:** Fixed a crash when buying or selling in a Shop category or Sell list with fewer than 3 items remaining, and prevented negative scroll offsets when a short list shrinks.
- **Achievement progression & single-run 100%:** Removed the unreachable **Apex Predator** achievement (since only 5 of the 15 ranking-board Ravens can be fought in retail *Armored Core*, updating the total to 29 achievements), renamed **Top of the Nest** to **Bird of Prey**, ensured **Drowning in Debt** unlocks when triggering a Human+ debt reset, and reset **Veteran Raven** eligibility on Human+ resets performed on the **Original** control preset with **Mouse Aim** off.
- **Post-game Human+ reset toggle:** Added an opt-in **POST-GAME H+** option under **Options → Gameplay** (`post_ending_hplus` in `settings.ini`, default `OFF`) to allow Human+ debt resets after clearing the ending while protecting Free Play saves from accidental resets by default.

## [0.6.0] - 2026-12-27

Early release; playtesting ongoing.

### Changes
- **Mod loader & load-order manager:** Added a game-agnostic JSON mod loader (default-off; reads `mods/<id>/mod.json` and `mods/load_order.json`) supporting layered asset, texture, and locale overrides, unlimited custom AC parts (including custom blade waves usable without Human+), unlimited custom Nest mail rewards, an in-game **Options → Mods** toggle/reorder menu, a **Mods** tab in the built-in setup window, and `--no-mods` / `--mods-dir DIR` CLI flags.
- **Custom missions:** Added unlimited custom JSON mission support (`missions/*.json`) selectable in Mission and Free Play lists, companion `.mods.json` save state stored alongside `.sav` slots for modded parts/mails/missions, and removed the gameplay-mod achievement blocker.
- **Native keyboard typing & backup menu keys:** Added direct keyboard typing and clipboard paste in native pilot/AC/emblem name and LAN IP/hostname entry fields, `Esc` or empty-field `Backspace` to cancel typing, arrow-key navigation over the original character grid for symbol entry, `Backspace` as a backup Back (`Circle`) key, and unshifted `=` as a backup Confirm (`Cross`) key.
- **Trigger page scrolling:** Added `L2`/`R2` and `L1`/`R1` page scrolling to the Mission / Free Play list and Options pages.
- **Achievement fixes:** Fixed mission-win achievements (such as `Untouchable` and `Blade Master`) not unlocking on mission clear, and preserved unknown keys with union-merged unlocks when saving `achievements.txt` so switching builds or mods does not relock previously earned achievements.

## [0.5.1] - 2026-12-27

Early release; playtesting ongoing.

### Changes
- **Hardware Vulkan MSAA:** Added an **MSAA** option under **Options → Graphics** (`Off`, `2x`, `4x`, `8x`; `msaa` in `settings.ini`, `--msaa <off|2|4|8>`, defaulting to `4x` on the **Modern** preset and `Off` on **Original**) covering both normal 3D rendering and smooth `60` / `120` / `Unlocked` replay frames, with separate pixel-center derivatives and centroid 3D UV sampling to avoid 2D quad-diagonal artifacts.
- **Options menu reorganization:** Reordered the top-level **Options** categories (`GRAPHICS`, `AUDIO`, `GAMEPLAY`, `CONTROL CONFIG`, `KB & MOUSE`, `VS SETTINGS`) and grouped rows logically inside **Graphics**, **Audio**, **Gameplay**, and **VS Settings**.
- **Controller & Mouse Aim handoff:** Fixed controller yaw/pitch turning and post-release coast-down accumulating opposite mouse-aim camera offsets (which caused camera lag and reverse aim/FCS drift when **Mouse Aim** was enabled), kept retail chase-camera easing and FCS target-tracking camera active on controller until the mouse takes camera control, prevented cockpit-view controller pitch past `±400` from injecting phantom pitch offsets, and cleared mouse pitch offset on the Look Up + Look Down recenter chord.

## [0.5.0] - 2026-12-26

Early release; playtesting ongoing.

### Changes
- **Keyboard & Mouse remapping and decoupled Mouse Aim:** Added **Options → KB & MOUSE** with full in-game remapping for all 14 actions (keyboard keys, mouse buttons, mouse wheel, or `NONE`) driving both combat and menus, **WASD + Mouse** and **Classic** presets, and balance-preserving decoupled **Mouse Aim** (`MOUSE AIM`, `MOUSE SENS` `10%–300%`, `INVERT MOUSE Y`) for single-player and split-screen VS with exact discrete braking so the AC tracks the camera within its legal turn and pitch rates without overshooting.
- **Cutscenes & packaging:** Fixed custom MP4 cutscene stutter and frame drops using poll/blocking pipe I/O, a reader thread, and wall-clock A/V sync, and included `recomplauncher.json` in release archives.
- **Campaign stability & achievements:** Fixed a Mission 45 (`Mop Up Chrome Remnants`) divide-by-zero crash in shot-lead calculation and added the **Kill a Pair** achievement for defeating all Nine-Balls in the final mission.

## [0.4.0] - 2026-12-26

Early release; playtesting ongoing.

### Changes
- **Multi-locale & Japanese localization:** Added independent **UI LANGUAGE**, **FMV LANGUAGE**, **VOICE (DUB)**, and **SUBTITLES** options (`--ui-lang`, `--fmv-lang`, `--voice-lang`, `--subtitles`) backed by `locale/<code>/` overlays (`locale.ini` and `strings.ini`). Added Shift-JIS font/label rendering and JP overlay support across menus, missions/briefings, mail, Shop part descriptions, Ranking bios, dialogs, FMVs, and in-mission COM/voice subtitles. Added built-in **Locale Pack** installer support (`--install-locale` / `--install-undub`) to extract Japanese voices, subtitles, menus, FMVs, and dialogs directly from a user-supplied Japan PlayStation disc image (`.chd` / `.cue` / `.bin`) or apply an `.xdelta3` undub patch, with automatic XA EOF voice-duration repair and `.T` archive checksum verification.
- **Graphics & HD textures:** Added **COLOR DEPTH** (`PS1 15-BIT` / `24-BIT` true color; `--true-color` / `--no-true-color`) to disable PS1 5-bit dithering, added dynamic-paint (`-pal.png`) HD texture support with `TrackMove` sub-rect preservation for player-painted AC parts, and fixed HD texture flickering caused by stale overwritten VRAM upload rectangles.
- **Gameplay & Shop fixes:** Added player coordinates and yaw heading to the in-mission Map screen, and fixed Shop part descriptions disappearing when cycling through parts with Triangle open (#18).

## [0.3.1] - 2026-12-26

Early release; playtesting ongoing.

### Changes
- **VS Mode autoload first save slot:** Added an opt-in **AUTOLOAD SAVE** toggle under **Options → VS Settings** (`vs_autoload_save` in `settings.ini`, `--vs-autoload-save` / `--no-vs-autoload-save`) that loads slot `01` (falling back to `AUTO` or the lowest occupied slot) on initial entry into Splitscreen VS and Link VS while keeping in-lobby Garage edits across rematches.
- **VS Settings cleanup & persistence:** Removed duplicated LAN connection rows from **Options → VS Settings** (keeping them in **VS Mode → LAN VS**) so all 8 VS settings fit on one screen, and persisted **VS STAGE** (`vs_stage_mode`) and **VS TIME LIMIT** (`vs_time_limit`) in `settings.ini` across lobbies, save loads, and restarts.
- **Splitscreen VS stability:** Fixed a crash in Splitscreen VS when switching to a missile weapon or soft-resetting before a target lock is active.

## [0.3.0] - 2026-12-26

Early release; playtesting ongoing.

### Changes
- **Graphics, aspect ratio & HD textures:** Added Vulkan mipmap generation, up to 16× anisotropic filtering, HD texture pack loading (`textures/` with hash-matched PNGs, 3D UV texel-center alignment, and 2D atlas seam fixes), a standalone TIM-to-PNG texture exporter (`tools/export_textures.py` and `--dump-textures`), `21:9` ultrawide support, configurable UI aspect ratio with HUD edge anchoring (`Auto`, `4:3`, `16:10`, `16:9`, `21:9`), widescreen split-screen VS (fixing pillarbox windowboxing), and an **Unlock Draw Distance** toggle.
- **VS Mode & LAN netplay:** Merged all 10 Splitscreen and Link VS arenas across both modes with a **VS MAPS** toggle (`ALL 10` / `ORIGINAL`) and **LINK MAP** selector, and added deterministic **Auto P2 (Fewer Parts)** slot assignment for Link VS and Splitscreen. Fixed Link VS host-authoritative lobby map/settings sync, symmetric `ROLLBACK` / `RB-FAST` mode negotiation, non-blocking background DNS resolution on hostname join, UDP host role/final-frame hash/connect pumping, rematch round counter and continue-prompt input recovery, and the Stage `0x51` (Sewerage) door-interaction crash (`__ptr32` pointer load). Verified cross-machine between Linux host and Windows client across 5 arenas including Sewerage and Steel Frame with 0 desyncs and 0 in-match stalls.
- **Garage, Shop & Gameplay QoL:** Added Shop stat diffs against the currently equipped part in both list and detail views (including `±N` diffs for radar, map, computer, bio sensor, noise canceler, and jump capabilities), Garage Square-sell with a safety confirmation dialog, a **PS1 Accurate Slowdown** toggle for Original framerate mode, configurable **CD / Menu Load Speed** to preserve the original Nest loading animation, **Modern / Original** settings presets and **Portable Install** toggle in the first-run setup window, and two new playthrough achievements (`Organic` and `Veteran Raven`).
- **Audio, FMV & stability:** Added HQ cubic SPU interpolation, a background worker thread for custom music disk I/O and decoding (fixing in-game hitches), custom music playback modes, adaptive audio buffering and SPU key-status fixes (resolving AC Test audio dropouts), 4K/60fps custom cutscene support and raw/MP4 FMV dumper, Mission 24 & Mission 36 organism-mission crash fixes, and tab-out hang / unpause input recovery.

## [0.2.0] - 2026-12-24

Early release; playtesting ongoing.

### Changes
- **LAN VS rollback netcode & telemetry:** Added UDP rollback netcode (`ROLLBACK`, `RB-FAST`, and `ORIGINAL` lockstep), configurable input delay (`AUTO` or `0–4` ticks), a `cl_netgraph`-style telemetry overlay (`OFF` / `COMPACT` / `GRAPH`, toggled with `F3`), and wire v2 packets carrying quantized dual-stick analog inputs. Fixed the LAN VS lock-on/hit-debris crash, missing LAN VS menu routing, and missing title screen text after exiting VS. Verified cross-machine between Linux host and Windows client. Note: both LAN VS peers must run `v0.2.0` due to the wire v2 packet format.
- **360° analog movement & aiming:** Replaced axial stick snapping with a pure radial deadzone, true 8-octant (`±22.5°`) movement sector selection, per-tick biped/reverse-joint analog walk steering, smooth standing turn response, and an `ANALOG MOVEMENT` (`360 DEG` / `OG 8-WAY`) setting across single-player, split-screen VS, and LAN VS.
- **Garage emblem editor tools:** Added undo/redo, mirror drawing, color pick, canvas panning, an optional pixel grid, extra sample pages (the Ravens and mission emblems), image import (`IMPORT`, `Ctrl+O`, or drag-and-drop), and saved emblems (`SAVE`, stored as PNG files in `emblems/`). Each tool can be toggled under `[Garage]` in `settings.ini`; `emblem_tools=0` restores the original editor. See `docs/EMBLEM_TOOLS.md`. Contributed by [nin9ball](https://github.com/nin9ball). Verified on Linux; Windows WIC/Recycle Bin playtesting pending.

## [0.1.2] - 2026-12-24

Early release; playtesting ongoing.

### Changes
- **Windows x86_64 gameplay and physics fixes:** Fixed MS x64 ABI mismatches on actor state callbacks (`unk50`) and cross-TU narrow prototypes that caused MTs and the player to fall through floors and blocked movement/action inputs in missions (verified on Windows Steam Deck in Raven Test).
- **SDL3 3.4.22 & Steam Input fixes:** Upgraded SDL3 to `3.4.22` and fixed Steam Input device lifecycle and overlay event handling.
- **Opt-in diagnostic logging:** Diagnostic log output (`ac1.log`) and verbose input/collision traces now default to off. Enable them via **Gameplay → DIAGNOSTIC LOG** (`OFF` / `BASIC` / `FULL`), `[Diagnostics]` (`diag_log`, `diag_input`, `diag_collision`) in `settings.ini`, or `--diag` / `--diag-log` / `--diag-input` / `--diag-collision` / `--log PATH` (toggle UI pending human testing).

## [0.1.1] - 2026-12-24

Early release; playtesting ongoing.

### Changes
- **Windows x86_64 native build:** Added a standalone Windows x86_64 (`ac1.exe`) build with static SDL3 and static C++ runtime (no external DLLs required; pending human testing on Windows hardware).
- **Soft-reset shortcut:** Added PlayStation-style soft-reset chord (`L1 + L2 + R1 + R2 + Start + Select`) to reboot cleanly back to the Title Screen from gameplay or menus while skipping startup splashes/FMVs once (pending human controller testing).

## [0.1.0] - 2026-12-24

First public Linux x86_64 release (early release; playtesting ongoing).

### Highlights
- **Single-binary native port with built-in first-run setup:** Launch `ac1` directly with no Python or `chdman` required. The embedded Rust setup window auto-populates a disc image in the same folder as `ac1` (or accepts drag-and-drop / browsing) and supports:
  - extracting and SHA-1 verifying USA `.chd`, `.cue`/`.bin`, or `.bin` images into `./assets/ac1/`,
  - reading a verified *Armored Core* (USA) image directly (**Use Directly**, saved as `disc_image` in `settings.ini`),
  - converting `.chd` images to `.cue`/`.bin` (`Extract CHD to CUE/BIN` / `--extract-cd`).
- **Graphics & pacing:** SDL3/Vulkan GPU-accelerated 3D renderer with CPU software fallback, 1x–8x internal resolution scaling, output scaling filters (`Nearest`, `Pixel Art`, `Linear`), 4:3 / 16:10 / 16:9 widescreen, PGXP geometry/textures/Z-buffer, sharpening, scanlines, and an `Original` / `30` / `60` / `120` / `Unlocked` framerate stepper keeping combat ticks at native 22 Hz.
- **Audio & media:** Sample-clocked retail SEQ sequencer, working native `MASTER VOLUME` and `BGM VOLUME` sliders, optional custom music replacement (FLAC/OGG/WAV via `ffmpeg`) with shuffle/loop controls, optional custom cutscenes, and startup FMV skip options.
- **Controls:** Simultaneous gamepad and keyboard input, proportional twin-stick analog controls, separate `ANALOG STRAFE` and `DIGITAL STRAFE` binds, deadzone and curve settings, New Game presets (`Analog`, `Original`, `Custom`), and `PRESET ANALOG` / `PRESET ORIGINAL` directly inside **Control Config**.
- **Native menus & achievements:** Merged `Audio`, `VS`, `Graphics`, and `Gameplay` options pages, Nest `System` menu with `TITLE SCREEN` and `EXIT GAME`, native-styled `Esc` exit confirmation, per-playthrough Achievements viewer tied to `Overall %` with native-styled unlock toasts, and a per-save Human+ enhancement toggle.
- **Saves & portable mode:** Playthrough-paged 99-slot save system with a dedicated auto slot, Square delete confirmation, optional Nest autosave, automatic `.mcd` memory card import from `saves/mcd/`, and automatic portable mode when `portable.txt`, `settings.ini`, or `saves/` sits beside `ac1` (including hardlinked binaries).
- **Multiplayer:** Split-screen VS Mode and UDP LAN VS multiplayer (configurable under **VS Mode → LAN VS**).
