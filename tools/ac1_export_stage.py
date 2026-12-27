#!/usr/bin/env python3
"""Export a vanilla Armored Core 1 stage from FDAT_<2*m+1>.BIN to TrenchBroom formats.

Outputs:
  --obj-out <stage.obj>: collision mesh geometry in TrenchBroom Z-up coordinates.
  --map-out <starter.map>: Valve 220 .map pre-populated with player and enemy spawns.
"""

from __future__ import annotations

import argparse
import struct
from pathlib import Path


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


def export_obj(data: bytes, blocks: list[tuple[int, int]], obj_path: Path, scale: float) -> int:
    b6_off, b6_sz = blocks[6]
    b7_off, b7_sz = blocks[7]

    # Collect valid mesh pointers for bounding vertex array length.
    mesh_table: list[tuple[int, int]] = []
    for i in range(1024):
        if (i + 1) * 8 > b6_sz:
            break
        va, pa = struct.unpack_from("<II", data, b6_off + i * 8)
        mesh_table.append((va, pa))

    lines = ["# Exported from AC1 collision geometry (TrenchBroom Z-up coordinates)"]
    vert_base = 1
    face_count = 0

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

        lines.append(f"o area_{ai}_mesh_{tmd}")
        for vi in range(max_vi + 1):
            lx, ly, lz, _pad = struct.unpack_from("<4h", data, b6_off + va + vi * 8)
            rx, ry, rz = rotate_quarter_turns(lx, ly, lz, turns)
            wx = ox + (rx >> 2)
            wy = oy + (ry >> 2)
            wz = oz + (rz >> 2)
            tx, ty, tz = ac1_to_tb_pos(wx, wy, wz, scale)
            lines.append(f"v {tx:.3f} {ty:.3f} {tz:.3f}")

        for v0, v1, v2, v3 in polys:
            if v3 != -1:
                # CollPoly quad edge loop in func_8006E8D4 is v0 -> v1 -> v3 -> v2.
                lines.append(f"f {vert_base + v0} {vert_base + v1} {vert_base + v3} {vert_base + v2}")
            else:
                lines.append(f"f {vert_base + v0} {vert_base + v1} {vert_base + v2}")
            face_count += 1

        vert_base += max_vi + 1

    obj_path.parent.mkdir(parents=True, exist_ok=True)
    obj_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return face_count


def export_map(
    data: bytes,
    blocks: list[tuple[int, int]],
    mission_id: int,
    map_path: Path,
    scale: float,
) -> int:
    b12_off, b12_sz = blocks[12]
    max_spawns = min(256, b12_sz // 40)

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
        f'"briefing_1" "Eliminate all marked targets\\ninside the sector."',
        "}",
    ]

    spawn_count = 0
    for si in range(max_spawns):
        off = b12_off + si * 40
        vals = struct.unpack_from("<20h", data, off)
        x, y, z, ac_def = vals[0], vals[1], vals[2], vals[3]
        yaw = vals[5]
        flags = vals[8] & 0xFFFF
        hp = vals[11] & 0xFFFF
        if si == 0:
            tx, ty, tz = ac1_to_tb_pos(x, y, z, scale)
            ang = ac1_yaw_to_tb_angle(yaw)
            lines.extend([
                "{",
                '"classname" "info_player_start"',
                f'"origin" "{tx:.1f} {ty:.1f} {tz:.1f}"',
                f'"angle" "{ang}"',
                "}",
            ])
        elif si >= 4 and ac_def != -1 and not (flags & 0x40):
            tx, ty, tz = ac1_to_tb_pos(x, y, z, scale)
            ang = ac1_yaw_to_tb_angle(yaw)
            lines.extend([
                "{",
                '"classname" "ac1_enemy_spawn"',
                f'"origin" "{tx:.1f} {ty:.1f} {tz:.1f}"',
                f'"angle" "{ang}"',
                f'"template_slot" "{si}"',
                f'"def" "{ac_def}"',
                f'"hp" "{hp}"',
                f'"bounty" "{hp}"',
                '"target" "1"',
                '"always_active" "1"',
                "}",
            ])
            spawn_count += 1

    map_path.parent.mkdir(parents=True, exist_ok=True)
    map_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return spawn_count


def main() -> int:
    ap = argparse.ArgumentParser(description="Export vanilla AC1 stage geometry and spawns for TrenchBroom.")
    ap.add_argument("--assets", type=Path, default=Path("assets/ac1"), help="Path to extracted assets/ac1 directory")
    ap.add_argument("--mission", type=int, required=True, help="Vanilla AC1 mission ID (e.g. 2 for Guard Post)")
    ap.add_argument("--scale", type=float, default=4.0, help="AC1 units per TrenchBroom unit (default: 4.0)")
    ap.add_argument("--obj-out", type=Path, default=None, help="Output Wavefront .obj geometry file")
    ap.add_argument("--map-out", type=Path, default=None, help="Output starter TrenchBroom Valve 220 .map file")
    args = ap.parse_args()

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
    if args.map_out is not None:
        spawns = export_map(data, blocks, args.mission, args.map_out, args.scale)
        print(f"[ac1_export_stage] wrote {args.map_out} ({spawns} enemy spawns)")
    if args.obj_out is None and args.map_out is None:
        raise SystemExit("Pass --obj-out and/or --map-out")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
