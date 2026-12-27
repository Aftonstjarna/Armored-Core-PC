# Guard Post Remix (Sample Custom Mission Mod)

A sample `armored-core-pc` mod showing how to author a custom mission on a vanilla AC1 stage (`base_mission: 2`, Guard Post) in TrenchBroom and compile it to JSON.

## Files

- `mod.json` — mod manifest declaring `missions/guard-post-remix.json`
- `maps/guard-post-remix.map` — TrenchBroom Valve 220 source map
- `missions/guard-post-remix.json` — compiled mission definition loaded by AC1

## Recompiling the Map

From the repository root:

```bash
python3 tools/tb_compile.py \
  examples/mods/guard-post-remix/maps/guard-post-remix.map \
  --out examples/mods/guard-post-remix/missions/guard-post-remix.json
```

## Installing

Copy `examples/mods/guard-post-remix` into `<install>/mods/guard-post-remix`, enable it in the Mods menu, and look for **Guard Post Sweep** on the Nest Mission Board.
