# TrenchBroom Game Config for Armored Core 1

Author custom AC1 mission definitions and spatial layouts visually in [TrenchBroom](https://trenchbroom.github.io/), then compile `.map` files directly into `armored-core-pc` mission JSON with `tools/tb_compile.py`.

## Installing TrenchBroom

Use an official prebuilt TrenchBroom release (AppImage, Flatpak, Windows installer, or macOS bundle) from the TrenchBroom releases page rather than building from source.

## Installing This Game Config

Copy `tools/trenchbroom/ArmoredCore1/` into TrenchBroom's user games directory:

- **Linux:** `~/.TrenchBroom/games/ArmoredCore1/`
- **Linux (Flatpak):** `~/.var/app/com.github.TrenchBroom/data/TrenchBroom/games/ArmoredCore1/`
- **Windows:** `%APPDATA%\TrenchBroom\games\ArmoredCore1\`
- **macOS:** `~/Library/Application Support/TrenchBroom/games/ArmoredCore1/`

Restart TrenchBroom and choose **Armored Core 1** when creating a new map.

## Enabling Live 3D Stage Previews in TrenchBroom

Export all extracted vanilla AC1 collision meshes as TrenchBroom-oriented `.obj` models (aligned for Assimp's axis convention with a tiled grid material):

```bash
python3 tools/ac1_export_stage.py \
  --assets assets/ac1 \
  --export-all-tb-models ~/.TrenchBroom/games/ArmoredCore1
```

In TrenchBroom's **Preferences -> Games -> Armored Core 1**, set the **Game Path** to `~/.TrenchBroom/games/ArmoredCore1`. Maps that include an `ac1_stage_preview` entity (`stage_model` set to `models/stage_02.obj`, etc.) will display the vanilla stage geometry directly in the 3D viewport. `tools/tb_compile.py` ignores `ac1_stage_preview` during compilation.

## Standalone Mission Remix Editor (Native Rust GUI)

For quick mission remixing without authoring raw entity key/values, build and launch the native Rust `egui` / OpenGL editor (`ac1-mission-editor`):

```bash
cargo build --release --bin ac1-mission-editor --manifest-path installer/Cargo.toml --locked
./installer/target/release/ac1-mission-editor --assets assets/ac1 --mods-dir examples/mods
```

It loads real AC1 collision meshes and vanilla spawn slots (`4..255`), lets you click/drag spawns and goal boxes directly onto the stage geometry, edit mission metadata and briefing pages, save `mods/<id>/missions/<mission>.json`, and export TrenchBroom `.map` files with `ac1_stage_preview`.

## Exporting a Vanilla AC1 Stage Reference

```bash
python3 tools/ac1_export_stage.py \
  --assets assets/ac1 \
  --mission 2 \
  --obj-out guard_post.obj \
  --tb-model-out ~/.TrenchBroom/games/ArmoredCore1/models/stage_02.obj \
  --stage-model models/stage_02.obj \
  --map-out guard_post_base.map
```

- `guard_post_base.map` opens directly in TrenchBroom with `ac1_stage_preview`, `info_player_start`, and all active vanilla `ac1_enemy_spawn` positions pre-placed.
- `guard_post.obj` provides exact AC1 collision mesh geometry in TrenchBroom Z-up coordinates for viewing in Blender.

## Compiling a `.map` to a Mission JSON

```bash
python3 tools/tb_compile.py \
  examples/mods/guard-post-remix/maps/guard-post-remix.map \
  --out examples/mods/guard-post-remix/missions/guard-post-remix.json
```

Pass `--stage-out out.ac1stage.json` to also export compiled `worldspawn` brush geometry (faces, normals, vertices, and AABBs in AC1 coordinates) for custom stage tooling.

## Coordinate Convention

- Default scale: `4.0` AC1 units per `1` TrenchBroom unit (override with `worldspawn.coord_scale` or `--scale`).
- `AC1 X = TB X * scale`
- `AC1 Y = -TB Z * scale` (TrenchBroom `+Z` is up; AC1 `-Y` is up)
- `AC1 Z = TB Y * scale`
- `AC1 yaw = round((TB angle - 90) * 4096 / 360) & 4095`
