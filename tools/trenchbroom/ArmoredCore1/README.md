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

## Exporting a Vanilla AC1 Stage Reference

```bash
python3 tools/ac1_export_stage.py \
  --assets assets/ac1 \
  --mission 2 \
  --obj-out guard_post.obj \
  --map-out guard_post_base.map
```

- `guard_post_base.map` opens directly in TrenchBroom with `info_player_start` and all active vanilla `ac1_enemy_spawn` positions pre-placed.
- `guard_post.obj` provides exact AC1 collision mesh geometry in TrenchBroom Z-up coordinates for viewing in TrenchBroom or Blender.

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
