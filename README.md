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
  - Added CMake/Ninja Linux x64 build (`ac_gte`, `ac_backend`, `gte_test`).
- **Next:** Milestone 1A-2 wires the SDL3 `host/` layer, disc pack loader (`SCUS_941.82` +
  `FDAT.T`), and compiles/links AC1's `main` + program overlays + mission overlays natively.

## Building on Linux (Advanced Install)

Prerequisites: CMake 3.20+, Ninja, GCC/G++ (x86_64), and SDL3 development headers/libraries.

```bash
cmake -S . -B build/linux64 -G Ninja
cmake --build build/linux64
./build/linux64/gte_test
```

If SDL3 is installed in a custom prefix, pass `-DSDL3_DIR=/path/to/lib/cmake/SDL3`.

## Credits & Contributors

- **[Wyrelade](https://github.com/Wyrelade)** — `DW2-PC` (CC0 1.0) native PsyQ, GTE core, SPU/XA/MDEC,
  and SDL3/Vulkan HD/PGXP rendering backend, plus the original `Armored-Core-Decomp` foundation.
- **[nin9ball](https://github.com/nin9ball)** — completed matching C decompilations of
  `Armored-Core-Decomp`, `Armored-Core-PP-Decomp`, and `Armored-Core-MoA-Decomp` (CC0 1.0).
- **SDL3** (zlib license) and **Dear ImGui** (MIT license, planned for settings UI).

## License

Project code is released under [CC0 1.0](LICENSE). *Armored Core* and its assets belong to their
respective owners.
