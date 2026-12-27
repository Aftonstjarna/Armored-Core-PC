#!/usr/bin/env python3
"""Export a vanilla Armored Core 1 stage from FDAT_<2*m+1>.BIN to TrenchBroom formats.

Outputs:
  --obj-out <stage.obj>: collision mesh geometry in TrenchBroom Z-up coordinates.
  --tb-model-out <stage.obj>: Assimp-aligned, double-sided .obj with grid MTL/PNG for TrenchBroom previews.
  --map-out <starter.map>: Valve 220 .map pre-populated with player and enemy spawns.
  --export-all-tb-models <dir>: export all valid vanilla stages into <dir>/models/stage_XX.obj.
"""

from __future__ import annotations

import argparse
import math
import struct
import zlib
from pathlib import Path
from typing import Any

# Matches k_valid_vanilla_missions[] in games/ac1/src/main/ac1_missions.c.
VANILLA_MISSIONS: dict[int, str] = {
    0: "Raven Test",
    1: "Guard Warehouse",
    2: "Guard Post (MTs & Turrets)",
    3: "Destroy Base",
    4: "Exterminate Organisms",
    5: "Destroy Gun Emplacements",
    6: "Escort Freight Train",
    7: "Stop the Bomber",
    8: "Guard Freight Train",
    9: "Destroy Generator",
    10: "Guard Factory Entrance",
    11: "Attack Urban Base",
    12: "Eliminate Strikers",
    13: "Retake Air Cleaner",
    14: "Secret Factory Recon",
    15: "Stop Gas Exposure",
    17: "Destroy Security System",
    18: "Protect Transport Craft",
    19: "Clear Out Underground",
    20: "Attack Missile Silo",
    21: "Destroy Fuel Depot",
    22: "Guard Research Facility",
    23: "Destroy Weapon Factory",
    24: "Destroy Chemical Truck",
    25: "Eliminate Intruders",
    26: "Defend Dam",
    27: "Remove Gun Emplacements",
    28: "Destroy Unknowns",
    30: "Guard Factory (2)",
    31: "Destroy Prototype",
    32: "Attack Power Plant",
    33: "Guard Power Plant",
    34: "Eliminate Intruders (2)",
    35: "Destroy Air Cleaner",
    36: "Eliminate Strikers (2)",
    37: "Rescue Stranded Craft",
    38: "Destroy Floating Mines",
    40: "Secret Factory Recon (2)",
    41: "Attack Cargo Ship",
    42: "Destroy Chemical Plant",
    43: "Defend Factory",
    44: "Destroy Satellite",
    45: "Eliminate Nine-Ball",
    46: "Destroy Floating Mines (2)",
    47: "Final Mission (Chrome)",
    48: "Destroy Floating Mines (Final)",
    49: "Final Mission (Murakumo)",
    60: "Arena / Special 0x3C",
    70: "Opening Mission (0x46)",
}


def parse_fdat_blocks(data: bytes) -> list[tuple[int, int]]:
    blocks: list[tuple[int, int]] = []
    pos = 0
    while pos + 4 <= len(data):
        sz = struct.unpack_from("<I", data, pos)[0]
        if pos + 4 + sz > len(data):
            break
        blocks.append((pos + 4, sz))
        pos += 4 + sz
    return blocks


def rotate_quarter_turns(x: int, y: int, z: int, turns: int) -> tuple[int, int, int]:
    # Matches func_8006FA30 in fdat202.c.
    t = turns & 3
    if t == 0:
        return (x, y, z)
    if t == 1:
        return (-z, y, x)
    if t == 2:
        return (-x, y, -z)
    return (z, y, -x)


def ac1_to_tb_pos(x: int, y: int, z: int, scale: float) -> tuple[float, float, float]:
    # Inverse of tb_compile.py tb_to_ac1_pos:
    #   AC1 X =  TB X * scale  -> TB X =  AC1 X / scale
    #   AC1 Y = -TB Z * scale  -> TB Z = -AC1 Y / scale
    #   AC1 Z =  TB Y * scale  -> TB Y =  AC1 Z / scale
    return (x / scale, z / scale, -y / scale)


def ac1_yaw_to_tb_angle(yaw: int) -> int:
    # Inverse of tb_compile.py tb_angle_to_ac1_yaw.
    deg = ((yaw & 0xFFF) * 360.0 / 4096.0 + 90.0) % 360.0
    return int(round(deg)) % 360


def _png_chunk(tag: bytes, payload: bytes) -> bytes:
    return (
        struct.pack(">I", len(payload))
        + tag
        + payload
        + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
    )


def write_preview_material(out_dir: Path) -> str:
    """Write a 64x64 architectural grid PNG and matching MTL file using stdlib only."""
    out_dir.mkdir(parents=True, exist_ok=True)
    w, h = 64, 64
    rows = bytearray()
    for y in range(h):
        rows.append(0)  # filter type 0 (None)
        for x in range(w):
            if x == 0 or y == 0 or x == w - 1 or y == h - 1:
                c = (156, 166, 176)
            elif x % 16 == 0 or y % 16 == 0:
                c = (128, 138, 148)
            else:
                checker = ((x // 32) ^ (y // 32)) & 1
                c = (108, 114, 122) if checker else (100, 106, 114)
            rows.extend(c)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 9)
    png_bytes = (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", ihdr)
        + _png_chunk(b"IDAT", idat)
        + _png_chunk(b"IEND", b"")
    )
    (out_dir / "stage_grid.png").write_bytes(png_bytes)

    mtl_name = "stage_preview.mtl"
    mtl_text = (
        "# Armored Core 1 TrenchBroom stage preview material\n"
        "newmtl ac1_stage\n"
        "Ka 0.35 0.35 0.38\n"
        "Kd 0.85 0.85 0.88\n"
        "Ks 0.05 0.05 0.05\n"
        "Ns 10.0\n"
        "d 1.0\n"
        "illum 1\n"
        "map_Kd stage_grid.png\n"
    )
    (out_dir / mtl_name).write_text(mtl_text, encoding="utf-8")
    return mtl_name


def _iter_stage_areas(
    data: bytes, blocks: list[tuple[int, int]]
) -> list[tuple[int, int, list[tuple[int, int, int]], list[tuple[int, int, int, int]]]]:
    """Parse AC1 collision areas from FDAT blocks 6 and 7 into AC1 world-space vertices/polys."""
    b6_off, b6_sz = blocks[6]
    b7_off, b7_sz = blocks[7]

    mesh_table: list[tuple[int, int]] = []
    for i in range(1024):
        if (i + 1) * 8 > b6_sz:
            break
        va, pa = struct.unpack_from("<II", data, b6_off + i * 8)
        mesh_table.append((va, pa))

    areas: list[tuple[int, int, list[tuple[int, int, int]], list[tuple[int, int, int, int]]]] = []
    # AC1's runtime area table D_801D0B68 is 0x6800 bytes = 512 entries of 52 bytes.
    max_areas = min(512, b7_sz // 52)
    for ai in range(max_areas):
        off = b7_off + ai * 52
        u6, = struct.unpack_from("<h", data, off + 6)
        ox, oy, oz, rot_raw = struct.unpack_from("<4h", data, off + 0x10)
        tmd, = struct.unpack_from("<h", data, off + 0x1E)
        if u6 == -1 or tmd < 0 or tmd >= len(mesh_table):
            continue
        va, pa = mesh_table[tmd]
        if va == 0 or pa == 0 or pa + 0x64 > b6_sz or va >= b6_sz:
            continue
        npoly, = struct.unpack_from("<H", data, b6_off + pa)
        if npoly == 0 or pa + 0x64 + npoly * 20 > b6_sz:
            continue
        turns = (rot_raw >> 10) & 3

        polys: list[tuple[int, int, int, int]] = []
        max_vi = -1
        for pi in range(npoly):
            poff = b6_off + pa + 0x64 + pi * 20
            hdr, _u4, _u6, _d, w0, w1 = struct.unpack_from("<Ihhiii", data, poff)
            v0 = (w0 >> 3) & 0xFFF
            v1 = (w0 >> 19) & 0xFFF
            v2 = (w1 >> 3) & 0xFFF
            v3 = (w1 >> 19) & 0xFFF
            has_v3 = (hdr & 1) != 0 and v3 != 0xFFF
            if has_v3:
                polys.append((v0, v1, v2, v3))
                max_vi = max(max_vi, v0, v1, v2, v3)
            else:
                polys.append((v0, v1, v2, -1))
                max_vi = max(max_vi, v0, v1, v2)

        if max_vi < 0 or va + (max_vi + 1) * 8 > b6_sz:
            continue

        verts: list[tuple[int, int, int]] = []
        for vi in range(max_vi + 1):
            lx, ly, lz, _pad = struct.unpack_from("<4h", data, b6_off + va + vi * 8)
            rx, ry, rz = rotate_quarter_turns(lx, ly, lz, turns)
            wx = ox + (rx >> 2)
            wy = oy + (ry >> 2)
            wz = oz + (rz >> 2)
            verts.append((wx, wy, wz))

        areas.append((ai, tmd, verts, polys))
    return areas


def _tri_normal(
    a: tuple[int, int, int], b: tuple[int, int, int], c: tuple[int, int, int]
) -> tuple[float, float, float]:
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx = uy * vz - uz * vy
    ny = uz * vx - ux * vz
    nz = ux * vy - uy * vx
    length = math.sqrt(nx * nx + ny * ny + nz * nz)
    if length < 1e-6:
        return (0.0, -1.0, 0.0)
    return (nx / length, ny / length, nz / length)


def extract_stage_geometry(data: bytes, blocks: list[tuple[int, int]]) -> dict[str, Any]:
    """Extract triangulated AC1-coordinate stage geometry and bounds for editors."""
    areas = _iter_stage_areas(data, blocks)
    positions: list[float] = []
    normals: list[float] = []
    face_count = 0
    min_x = min_y = min_z = 10**9
    max_x = max_y = max_z = -10**9

    for _ai, _tmd, verts, polys in areas:
        for wx, wy, wz in verts:
            if wx < min_x:
                min_x = wx
            if wy < min_y:
                min_y = wy
            if wz < min_z:
                min_z = wz
            if wx > max_x:
                max_x = wx
            if wy > max_y:
                max_y = wy
            if wz > max_z:
                max_z = wz

        for v0, v1, v2, v3 in polys:
            a = verts[v0]
            b = verts[v1]
            c = verts[v2]
            if v3 != -1:
                d = verts[v3]
                # CollPoly quad edge loop in func_8006E8D4 is v0 -> v1 -> v3 -> v2.
                tris = ((a, b, d), (a, d, c))
            else:
                tris = ((a, b, c),)
            for t0, t1, t2 in tris:
                nx, ny, nz = _tri_normal(t0, t1, t2)
                positions.extend((t0[0], t0[1], t0[2], t1[0], t1[1], t1[2], t2[0], t2[1], t2[2]))
                normals.extend((nx, ny, nz, nx, ny, nz, nx, ny, nz))
            face_count += 1

    if face_count == 0:
        bounds = {"min": [0, 0, 0], "max": [0, 0, 0]}
    else:
        bounds = {"min": [min_x, min_y, min_z], "max": [max_x, max_y, max_z]}

    return {
        "positions": positions,
        "normals": normals,
        "bounds": bounds,
        "face_count": face_count,
    }


def extract_stage_spawns(
    data: bytes, blocks: list[tuple[int, int]]
) -> tuple[dict[str, int], list[dict[str, int]]]:
    """Parse player spawn (slot 0) and active vanilla enemy spawns (slots 4..255)."""
    b12_off, b12_sz = blocks[12]
    max_spawns = min(256, b12_sz // 40)
    player_spawn = {"x": 0, "y": 0, "z": 0, "yaw": 0}
    vanilla_spawns: list[dict[str, int]] = []

    for si in range(max_spawns):
        off = b12_off + si * 40
        vals = struct.unpack_from("<20h", data, off)
        x, y, z, ac_def = vals[0], vals[1], vals[2], vals[3]
        yaw = vals[5] & 0xFFF
        flags = vals[8] & 0xFFFF
        hp = vals[11] & 0xFFFF
        if si == 0:
            player_spawn = {"x": int(x), "y": int(y), "z": int(z), "yaw": int(yaw)}
        elif si >= 4 and ac_def != -1 and not (flags & 0x40):
            vanilla_spawns.append({
                "slot": si,
                "x": int(x),
                "y": int(y),
                "z": int(z),
                "yaw": int(yaw),
                "def": int(ac_def),
                "hp": int(hp),
                "bounty": int(hp),
                "flags": int(flags),
            })

    return player_spawn, vanilla_spawns


def export_obj(
    data: bytes,
    blocks: list[tuple[int, int]],
    obj_path: Path,
    scale: float,
    *,
    tb_assimp: bool = False,
    double_sided: bool = False,
    mtl_name: str | None = None,
) -> int:
    areas = _iter_stage_areas(data, blocks)
    if tb_assimp:
        lines = [
            "# Exported from AC1 collision geometry (TrenchBroom Assimp-aligned)",
            "# Pre-swizzled (TB.y, TB.z, TB.x) for LoadAssimpModel.cpp axis transform",
        ]
    else:
        lines = ["# Exported from AC1 collision geometry (TrenchBroom Z-up coordinates)"]

    if mtl_name:
        lines.append(f"mtllib {mtl_name}")
        lines.append("usemtl ac1_stage")

    vert_base = 1
    face_count = 0

    for ai, tmd, verts, polys in areas:
        lines.append(f"o area_{ai}_mesh_{tmd}")
        for wx, wy, wz in verts:
            tx, ty, tz = ac1_to_tb_pos(wx, wy, wz, scale)
            if tb_assimp:
                # TrenchBroom LoadAssimpModel.cpp:817-845 maps OBJ (x, y, z) -> TB (z, x, y).
                # Emit (ty, tz, tx) so Assimp restores exact TrenchBroom (tx, ty, tz).
                lines.append(f"v {ty:.3f} {tz:.3f} {tx:.3f}")
            else:
                lines.append(f"v {tx:.3f} {ty:.3f} {tz:.3f}")
            if mtl_name:
                # Planar world-space UVs keep the preview grid readable on floors and walls.
                lines.append(f"vt {(tx + tz * 0.5) / 64.0:.4f} {(ty + tz * 0.5) / 64.0:.4f}")

        for v0, v1, v2, v3 in polys:
            if v3 != -1:
                # CollPoly quad edge loop in func_8006E8D4 is v0 -> v1 -> v3 -> v2.
                loop = (vert_base + v0, vert_base + v1, vert_base + v3, vert_base + v2)
            else:
                loop = (vert_base + v0, vert_base + v1, vert_base + v2)

            if mtl_name:
                lines.append("f " + " ".join(f"{idx}/{idx}" for idx in loop))
                if double_sided:
                    lines.append("f " + " ".join(f"{idx}/{idx}" for idx in reversed(loop)))
            else:
                lines.append("f " + " ".join(str(idx) for idx in loop))
                if double_sided:
                    lines.append("f " + " ".join(str(idx) for idx in reversed(loop)))
            face_count += 1

        vert_base += len(verts)

    obj_path.parent.mkdir(parents=True, exist_ok=True)
    obj_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return face_count


def export_map(
    data: bytes,
    blocks: list[tuple[int, int]],
    mission_id: int,
    map_path: Path,
    scale: float,
    *,
    stage_model: str | None = None,
) -> int:
    player_spawn, vanilla_spawns = extract_stage_spawns(data, blocks)

    lines = [
        "// Game: Armored Core 1",
        "// Format: Valve",
        "{",
        '"classname" "worldspawn"',
        f'"mission_id" "mission_{mission_id}_remix"',
        f'"title" "Mission {mission_id} Remix"',
        '"client" "Custom Contract"',
        f'"base_mission" "{mission_id}"',
        '"advance" "0"',
        '"reward" "25000"',
        '"clear_vanilla_spawns" "1"',
        '"skip_intro_carrier" "1"',
        '"objective_type" "eliminate_targets"',
        f'"coord_scale" "{scale:g}"',
        '"briefing_1" "Eliminate all marked targets\\ninside the sector."',
        "}",
    ]

    if stage_model:
        lines.extend([
            "{",
            '"classname" "ac1_stage_preview"',
            '"origin" "0 0 0"',
            f'"stage_model" "{stage_model}"',
            "}",
        ])

    px, py, pz = ac1_to_tb_pos(player_spawn["x"], player_spawn["y"], player_spawn["z"], scale)
    pang = ac1_yaw_to_tb_angle(player_spawn["yaw"])
    lines.extend([
        "{",
        '"classname" "info_player_start"',
        f'"origin" "{px:.1f} {py:.1f} {pz:.1f}"',
        f'"angle" "{pang}"',
        "}",
    ])

    for sp in vanilla_spawns:
        tx, ty, tz = ac1_to_tb_pos(sp["x"], sp["y"], sp["z"], scale)
        ang = ac1_yaw_to_tb_angle(sp["yaw"])
        lines.extend([
            "{",
            '"classname" "ac1_enemy_spawn"',
            f'"origin" "{tx:.1f} {ty:.1f} {tz:.1f}"',
            f'"angle" "{ang}"',
            f'"template_slot" "{sp["slot"]}"',
            f'"def" "{sp["def"]}"',
            f'"hp" "{sp["hp"]}"',
            f'"bounty" "{sp["bounty"]}"',
            '"target" "1"',
            '"always_active" "1"',
            "}",
        ])

    map_path.parent.mkdir(parents=True, exist_ok=True)
    map_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(vanilla_spawns)


def export_all_tb_models(assets_dir: Path, out_game_dir: Path, scale: float) -> tuple[int, int]:
    models_dir = out_game_dir / "models"
    mtl_name = write_preview_material(models_dir)
    exported = 0
    total_faces = 0
    for mid in sorted(VANILLA_MISSIONS):
        fdat_path = assets_dir / "fdat" / f"FDAT_{mid * 2 + 1:03d}.BIN"
        if not fdat_path.is_file():
            continue
        data = fdat_path.read_bytes()
        blocks = parse_fdat_blocks(data)
        if len(blocks) < 13:
            continue
        obj_path = models_dir / f"stage_{mid:02d}.obj"
        faces = export_obj(
            data,
            blocks,
            obj_path,
            scale,
            tb_assimp=True,
            double_sided=True,
            mtl_name=mtl_name,
        )
        exported += 1
        total_faces += faces
    return exported, total_faces


def main() -> int:
    ap = argparse.ArgumentParser(description="Export vanilla AC1 stage geometry and spawns for TrenchBroom.")
    ap.add_argument("--assets", type=Path, default=Path("assets/ac1"), help="Path to extracted assets/ac1 directory")
    ap.add_argument("--mission", type=int, default=None, help="Vanilla AC1 mission ID (e.g. 2 for Guard Post)")
    ap.add_argument("--scale", type=float, default=4.0, help="AC1 units per TrenchBroom unit (default: 4.0)")
    ap.add_argument("--obj-out", type=Path, default=None, help="Output Wavefront .obj geometry file (Z-up)")
    ap.add_argument("--tb-model-out", type=Path, default=None, help="Output TrenchBroom Assimp-aligned .obj with MTL/PNG")
    ap.add_argument("--stage-model", type=str, default=None, help="Relative stage_model path to embed in --map-out")
    ap.add_argument("--map-out", type=Path, default=None, help="Output starter TrenchBroom Valve 220 .map file")
    ap.add_argument("--export-all-tb-models", type=Path, default=None, help="Export all vanilla stages into <dir>/models/")
    args = ap.parse_args()

    did_work = False

    if args.export_all_tb_models is not None:
        exported, total_faces = export_all_tb_models(args.assets, args.export_all_tb_models, args.scale)
        print(f"[ac1_export_stage] exported {exported} TrenchBroom stage models ({total_faces} faces) to {args.export_all_tb_models / 'models'}")
        did_work = True

    single_requested = args.obj_out is not None or args.tb_model_out is not None or args.map_out is not None
    if single_requested:
        if args.mission is None:
            raise SystemExit("--mission is required with --obj-out, --tb-model-out, or --map-out")
        fdat_name = f"FDAT_{args.mission * 2 + 1:03d}.BIN"
        fdat_path = args.assets / "fdat" / fdat_name
        if not fdat_path.is_file():
            raise SystemExit(f"Stage file not found: {fdat_path}")

        data = fdat_path.read_bytes()
        blocks = parse_fdat_blocks(data)
        if len(blocks) < 13:
            raise SystemExit(f"Unexpected block count ({len(blocks)}) in {fdat_path}")

        if args.obj_out is not None:
            faces = export_obj(data, blocks, args.obj_out, args.scale)
            print(f"[ac1_export_stage] wrote {args.obj_out} ({faces} faces)")
        if args.tb_model_out is not None:
            mtl_name = write_preview_material(args.tb_model_out.parent)
            faces = export_obj(
                data,
                blocks,
                args.tb_model_out,
                args.scale,
                tb_assimp=True,
                double_sided=True,
                mtl_name=mtl_name,
            )
            print(f"[ac1_export_stage] wrote {args.tb_model_out} ({faces} double-sided faces)")
        if args.map_out is not None:
            spawns = export_map(
                data,
                blocks,
                args.mission,
                args.map_out,
                args.scale,
                stage_model=args.stage_model,
            )
            print(f"[ac1_export_stage] wrote {args.map_out} ({spawns} enemy spawns)")
        did_work = True

    if not did_work:
        raise SystemExit("Pass --export-all-tb-models and/or (--mission with --obj-out / --tb-model-out / --map-out)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
