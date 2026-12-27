#!/usr/bin/env python3
"""Compile a TrenchBroom Quake/Valve-220 .map file into an armored-core-pc mission JSON.

Supports both Standard Quake and Valve 220 brush formats using pure Python stdlib.
Implements half-space plane intersection to extract exact brush face geometry and
tight AABBs for trigger_goal volumes and optional --stage-out geometry export.
"""

from __future__ import annotations

import argparse
import json
import math
import re
import sys
from pathlib import Path
from typing import Any

EPS = 1e-4
LARGE_EXTENT = 131072.0

PLANE_RE = re.compile(
    r"^\s*"
    r"\(\s*([^\s)]+)\s+([^\s)]+)\s+([^\s)]+)\s*\)\s*"
    r"\(\s*([^\s)]+)\s+([^\s)]+)\s+([^\s)]+)\s*\)\s*"
    r"\(\s*([^\s)]+)\s+([^\s)]+)\s+([^\s)]+)\s*\)\s*"
    r"(\S+)\s+(.*)$"
)
KV_RE = re.compile(r'^\s*"((?:[^"\\]|\\.)*)"\s*"((?:[^"\\]|\\.)*)"\s*$')


def unescape_kv(s: str) -> str:
    return (
        s.replace(r"\\n", "\n")
        .replace(r"\n", "\n")
        .replace(r"\r", "\r")
        .replace(r"\t", "\t")
        .replace(r'\"', '"')
        .replace(r"\\", "\\")
    )


def v_sub(a: tuple[float, float, float], b: tuple[float, float, float]) -> tuple[float, float, float]:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def v_add(a: tuple[float, float, float], b: tuple[float, float, float]) -> tuple[float, float, float]:
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def v_mul(a: tuple[float, float, float], s: float) -> tuple[float, float, float]:
    return (a[0] * s, a[1] * s, a[2] * s)


def v_dot(a: tuple[float, float, float], b: tuple[float, float, float]) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def v_cross(a: tuple[float, float, float], b: tuple[float, float, float]) -> tuple[float, float, float]:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def v_norm(a: tuple[float, float, float]) -> tuple[float, float, float]:
    length = math.sqrt(v_dot(a, a))
    if length < 1e-12:
        return (0.0, 0.0, 0.0)
    return (a[0] / length, a[1] / length, a[2] / length)


def make_plane(
    p0: tuple[float, float, float],
    p1: tuple[float, float, float],
    p2: tuple[float, float, float],
    texture: str,
) -> dict[str, Any] | None:
    # Quake/TrenchBroom winding: p0, p1, p2 clockwise seen from outside ->
    # outward normal is (p0 - p1) x (p2 - p1).
    n = v_norm(v_cross(v_sub(p0, p1), v_sub(p2, p1)))
    if v_dot(n, n) < 0.5:
        return None
    d = v_dot(n, p0)
    return {"normal": n, "dist": d, "texture": texture}


def base_quad_for_plane(normal: tuple[float, float, float], dist: float) -> list[tuple[float, float, float]]:
    up = (0.0, 0.0, 1.0) if abs(normal[2]) < 0.9 else (1.0, 0.0, 0.0)
    right = v_norm(v_cross(up, normal))
    up = v_norm(v_cross(normal, right))
    center = v_mul(normal, dist)
    r = v_mul(right, LARGE_EXTENT)
    u = v_mul(up, LARGE_EXTENT)
    return [
        v_add(v_sub(center, r), u),
        v_add(v_add(center, r), u),
        v_sub(v_add(center, r), u),
        v_sub(v_sub(center, r), u),
    ]


def clip_polygon(
    poly: list[tuple[float, float, float]],
    normal: tuple[float, float, float],
    dist: float,
) -> list[tuple[float, float, float]]:
    """Keep the half-space where dot(normal, p) - dist <= 0."""
    if not poly:
        return []
    out: list[tuple[float, float, float]] = []
    prev = poly[-1]
    prev_d = v_dot(normal, prev) - dist
    prev_in = prev_d <= EPS
    for cur in poly:
        cur_d = v_dot(normal, cur) - dist
        cur_in = cur_d <= EPS
        if cur_in:
            if not prev_in:
                denom = prev_d - cur_d
                if abs(denom) > 1e-12:
                    t = prev_d / denom
                    out.append(v_add(prev, v_mul(v_sub(cur, prev), t)))
            out.append(cur)
        elif prev_in:
            denom = prev_d - cur_d
            if abs(denom) > 1e-12:
                t = prev_d / denom
                out.append(v_add(prev, v_mul(v_sub(cur, prev), t)))
        prev = cur
        prev_d = cur_d
        prev_in = cur_in
    return out


def compile_brush(planes: list[dict[str, Any]]) -> dict[str, Any] | None:
    if len(planes) < 4:
        return None
    faces: list[dict[str, Any]] = []
    all_verts: list[tuple[float, float, float]] = []
    for i, p in enumerate(planes):
        poly = base_quad_for_plane(p["normal"], p["dist"])
        for j, q in enumerate(planes):
            if i == j:
                continue
            poly = clip_polygon(poly, q["normal"], q["dist"])
            if len(poly) < 3:
                break
        if len(poly) >= 3:
            faces.append(
                {
                    "texture": p["texture"],
                    "normal": p["normal"],
                    "vertices": poly,
                }
            )
            all_verts.extend(poly)
    if not faces or not all_verts:
        return None
    bmin = (
        min(v[0] for v in all_verts),
        min(v[1] for v in all_verts),
        min(v[2] for v in all_verts),
    )
    bmax = (
        max(v[0] for v in all_verts),
        max(v[1] for v in all_verts),
        max(v[2] for v in all_verts),
    )
    return {"faces": faces, "min": bmin, "max": bmax}


def parse_map_text(text: str) -> list[dict[str, Any]]:
    entities: list[dict[str, Any]] = []
    cur_ent: dict[str, Any] | None = None
    cur_brush: list[dict[str, Any]] | None = None
    depth = 0

    for lineno, raw_line in enumerate(text.splitlines(), 1):
        line = raw_line.split("//", 1)[0].strip()
        if not line:
            continue
        if line == "{":
            depth += 1
            if depth == 1:
                cur_ent = {"props": {}, "brushes": []}
            elif depth == 2 and cur_ent is not None:
                cur_brush = []
            else:
                raise ValueError(f"Line {lineno}: unexpected nested '{{'")
            continue
        if line == "}":
            if depth == 2 and cur_ent is not None and cur_brush is not None:
                brush = compile_brush(cur_brush)
                if brush is not None:
                    cur_ent["brushes"].append(brush)
                cur_brush = None
            elif depth == 1 and cur_ent is not None:
                entities.append(cur_ent)
                cur_ent = None
            else:
                raise ValueError(f"Line {lineno}: unmatched '}}'")
            depth -= 1
            continue

        if depth == 1 and cur_ent is not None:
            m = KV_RE.match(line)
            if not m:
                raise ValueError(f"Line {lineno}: invalid entity property: {line}")
            k = unescape_kv(m.group(1))
            v = unescape_kv(m.group(2))
            cur_ent["props"][k] = v
        elif depth == 2 and cur_brush is not None:
            m = PLANE_RE.match(line)
            if not m:
                raise ValueError(f"Line {lineno}: invalid brush plane: {line}")
            p0 = (float(m.group(1)), float(m.group(2)), float(m.group(3)))
            p1 = (float(m.group(4)), float(m.group(5)), float(m.group(6)))
            p2 = (float(m.group(7)), float(m.group(8)), float(m.group(9)))
            tex = m.group(10)
            plane = make_plane(p0, p1, p2, tex)
            if plane is not None:
                cur_brush.append(plane)

    if depth != 0:
        raise ValueError("Unexpected EOF: unclosed '{' block")
    return entities


def tb_to_ac1_pos(p: tuple[float, float, float], scale: float) -> tuple[int, int, int]:
    return (
        int(round(p[0] * scale)),
        int(round(-p[2] * scale)),
        int(round(p[1] * scale)),
    )


def tb_angle_to_ac1_yaw(angle_deg: float) -> int:
    # Verified against func_80014728: forward = (-sin(yaw), cos(yaw)) in AC1 (X, Z).
    return int(round((angle_deg - 90.0) * 4096.0 / 360.0)) & 0xFFF


def parse_vec3(s: str) -> tuple[float, float, float]:
    parts = s.replace(",", " ").split()
    if len(parts) != 3:
        return (0.0, 0.0, 0.0)
    return (float(parts[0]), float(parts[1]), float(parts[2]))


def prop_int(props: dict[str, str], key: str, default: int) -> int:
    raw = props.get(key)
    if raw is None or raw == "":
        return default
    return int(round(float(raw)))


def prop_float(props: dict[str, str], key: str, default: float) -> float:
    raw = props.get(key)
    if raw is None or raw == "":
        return default
    return float(raw)


def prop_bool(props: dict[str, str], key: str, default: bool) -> bool:
    raw = props.get(key)
    if raw is None or raw == "":
        return default
    return raw.strip().lower() in ("1", "true", "yes", "on")


def compile_entities_to_mission(
    entities: list[dict[str, Any]],
    scale_override: float | None = None,
    stage_rel_path: str | None = None,
) -> tuple[dict[str, Any], dict[str, Any]]:
    ws = None
    for ent in entities:
        if ent["props"].get("classname") == "worldspawn":
            ws = ent
            break
    if ws is None:
        raise ValueError("Map contains no worldspawn entity")

    wp = ws["props"]
    scale = scale_override if scale_override is not None else prop_float(wp, "coord_scale", 4.0)

    mission_id = wp.get("mission_id", "custom_mission").strip() or "custom_mission"
    title = wp.get("title", "Custom Mission").strip() or "Custom Mission"
    mission: dict[str, Any] = {
        "schema": 1,
        "id": mission_id,
        "title": title,
        "client": wp.get("client", "Independent"),
        "base_mission": prop_int(wp, "base_mission", 2),
        "advance": prop_int(wp, "advance", 0),
        "reward": prop_int(wp, "reward", 20000),
        "rank_points": prop_int(wp, "rank_points", 0),
        "repeatable": prop_bool(wp, "repeatable", True),
        "clear_vanilla_spawns": prop_bool(wp, "clear_vanilla_spawns", False),
        "skip_intro_carrier": prop_bool(wp, "skip_intro_carrier", True),
    }

    music = prop_int(wp, "music", -1)
    if music >= 0:
        mission["music"] = music

    unlock_type = wp.get("unlock_type", "always").strip() or "always"
    unlock_param = wp.get("unlock_param", "").strip()
    unlock: dict[str, Any] = {"type": unlock_type}
    if unlock_type == "after_mission" and unlock_param:
        unlock["mission"] = int(unlock_param)
    elif unlock_type == "sorties" and unlock_param:
        unlock["sorties"] = int(unlock_param)
    elif unlock_type == "after_custom_mission" and unlock_param:
        unlock["mission_key"] = unlock_param
    mission["unlock"] = unlock

    briefing = []
    for k in ("briefing_1", "briefing_2", "briefing_3", "briefing_4", "briefing_5", "briefing_6", "briefing_7", "briefing_8"):
        txt = wp.get(k, "").strip()
        if txt:
            briefing.append(txt)
    if briefing:
        mission["briefing"] = briefing

    reward_part = wp.get("reward_part", "").strip()
    if reward_part:
        mission["reward_part"] = reward_part

    mail_id = wp.get("reward_mail_id", "").strip()
    if mail_id:
        mission["reward_mail"] = {
            "id": mail_id,
            "subject": wp.get("reward_mail_subject", title).strip() or title,
            "header": wp.get("reward_mail_subject", title).strip() or title,
            "body": wp.get("reward_mail_body", ""),
        }

    if stage_rel_path:
        mission["custom_stage"] = stage_rel_path

    objective: dict[str, Any] = {
        "type": wp.get("objective_type", "eliminate_targets").strip() or "eliminate_targets",
    }
    time_limit = prop_int(wp, "time_limit_sec", 0)
    if time_limit > 0:
        objective["time_limit_sec"] = time_limit
    if prop_bool(wp, "require_targets_cleared", False):
        objective["require_targets_cleared"] = True

    spawns: list[dict[str, Any]] = []
    overrides: list[dict[str, Any]] = []
    goal_mins: list[tuple[int, int, int]] = []
    goal_maxs: list[tuple[int, int, int]] = []

    for ent in entities:
        p = ent["props"]
        cls = p.get("classname", "")
        if cls == "info_player_start":
            org = parse_vec3(p.get("origin", "0 0 0"))
            x, y, z = tb_to_ac1_pos(org, scale)
            yaw = tb_angle_to_ac1_yaw(prop_float(p, "angle", 90.0))
            mission["player_spawn"] = {"x": x, "y": y, "z": z, "yaw": yaw}
        elif cls == "ac1_enemy_spawn":
            org = parse_vec3(p.get("origin", "0 0 0"))
            x, y, z = tb_to_ac1_pos(org, scale)
            yaw = tb_angle_to_ac1_yaw(prop_float(p, "angle", 90.0))
            sp: dict[str, Any] = {
                "x": x,
                "y": y,
                "z": z,
                "yaw": yaw,
                "target": prop_bool(p, "target", True),
                "always_active": prop_bool(p, "always_active", True),
            }
            slot = prop_int(p, "slot", -1)
            if slot >= 4:
                sp["slot"] = slot
            tmpl = prop_int(p, "template_slot", -1)
            if tmpl >= 4:
                sp["template_slot"] = tmpl
            ac_def = prop_int(p, "def", -1)
            if ac_def >= 0:
                sp["def"] = ac_def
            hp = prop_int(p, "hp", -1)
            if hp > 0:
                sp["hp"] = hp
            bounty = prop_int(p, "bounty", -1)
            if bounty >= 0:
                sp["bounty"] = bounty
            spawns.append(sp)
        elif cls == "ac1_enemy_override":
            slot = prop_int(p, "slot", -1)
            if slot < 4:
                continue
            ov: dict[str, Any] = {"slot": slot}
            if prop_bool(p, "disabled", False):
                ov["disabled"] = True
            else:
                hp = prop_int(p, "hp", -1)
                if hp > 0:
                    ov["hp"] = hp
                else:
                    hs = prop_float(p, "hp_scale", 1.0)
                    if abs(hs - 1.0) > 1e-4:
                        ov["hp_scale"] = hs
                bounty = prop_int(p, "bounty", -1)
                if bounty >= 0:
                    ov["bounty"] = bounty
                ang = prop_float(p, "angle", -1.0)
                if ang >= 0.0:
                    ov["yaw"] = tb_angle_to_ac1_yaw(ang)
                tgt = prop_int(p, "target", -1)
                if tgt in (0, 1):
                    ov["target"] = (tgt == 1)
            overrides.append(ov)
        elif cls == "trigger_goal":
            for b in ent["brushes"]:
                c0 = tb_to_ac1_pos(b["min"], scale)
                c1 = tb_to_ac1_pos(b["max"], scale)
                goal_mins.append((min(c0[0], c1[0]), min(c0[1], c1[1]), min(c0[2], c1[2])))
                goal_maxs.append((max(c0[0], c1[0]), max(c0[1], c1[1]), max(c0[2], c1[2])))

    if goal_mins and goal_maxs:
        objective["goal_box"] = {
            "min": [min(p[0] for p in goal_mins), min(p[1] for p in goal_mins), min(p[2] for p in goal_mins)],
            "max": [max(p[0] for p in goal_maxs), max(p[1] for p in goal_maxs), max(p[2] for p in goal_maxs)],
        }

    mission["objective"] = objective
    if overrides:
        mission["overrides"] = overrides
    if spawns:
        mission["spawns"] = spawns

    stage_brushes = []
    for b in ws["brushes"]:
        c0 = tb_to_ac1_pos(b["min"], scale)
        c1 = tb_to_ac1_pos(b["max"], scale)
        faces_out = []
        for f in b["faces"]:
            n = f["normal"]
            ac_n = (round(n[0], 5), round(-n[2], 5), round(n[1], 5))
            ac_verts = [list(tb_to_ac1_pos(v, scale)) for v in f["vertices"]]
            faces_out.append({
                "texture": f["texture"],
                "normal": list(ac_n),
                "vertices": ac_verts,
            })
        stage_brushes.append({
            "min": [min(c0[0], c1[0]), min(c0[1], c1[1]), min(c0[2], c1[2])],
            "max": [max(c0[0], c1[0]), max(c0[1], c1[1]), max(c0[2], c1[2])],
            "faces": faces_out,
        })

    stage_doc = {
        "schema": 1,
        "format": "ac1stage",
        "coord_scale": scale,
        "brushes": stage_brushes,
    }
    return mission, stage_doc


def main() -> int:
    ap = argparse.ArgumentParser(description="Compile a TrenchBroom .map file into an AC1 mission JSON.")
    ap.add_argument("map_file", type=Path, help="Input .map file (Standard or Valve 220)")
    ap.add_argument("--out", required=True, type=Path, help="Output mission JSON file")
    ap.add_argument("--stage-out", type=Path, default=None, help="Optional output .ac1stage.json brush geometry file")
    ap.add_argument("--scale", type=float, default=None, help="Override AC1 units per TB unit (default: worldspawn.coord_scale or 4.0)")
    args = ap.parse_args()

    text = args.map_file.read_text(encoding="utf-8")
    entities = parse_map_text(text)
    stage_rel = args.stage_out.name if args.stage_out is not None else None
    mission, stage_doc = compile_entities_to_mission(entities, args.scale, stage_rel)

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(mission, indent=2) + "\n", encoding="utf-8")
    print(f"[tb_compile] wrote {args.out} ({len(mission.get('spawns', []))} spawns, {len(mission.get('overrides', []))} overrides)")

    if args.stage_out is not None:
        args.stage_out.parent.mkdir(parents=True, exist_ok=True)
        args.stage_out.write_text(json.dumps(stage_doc, indent=2) + "\n", encoding="utf-8")
        print(f"[tb_compile] wrote {args.stage_out} ({len(stage_doc['brushes'])} brushes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
