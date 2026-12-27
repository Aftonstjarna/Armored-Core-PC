#!/usr/bin/env python3
"""Unit tests for TrenchBroom .map compiler and AC1 stage exporter tools."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import ac1_export_stage  # noqa: E402
import tb_compile  # noqa: E402


VALVE_MAP = """// Game: Armored Core 1
// Format: Valve
{
"classname" "worldspawn"
"mission_id" "tb_valve_test"
"title" "Valve Test"
"base_mission" "2"
"advance" "1000"
"reward" "15000"
"objective_type" "reach_goal"
"require_targets_cleared" "1"
"coord_scale" "4.0"
"briefing_1" "Line one\\nLine two"
"briefing_2" "Final page"
// floor brush (TB: x in [-100,100], y in [-100,100], z in [-16,0])
{
( -100 100 0 ) ( 100 100 0 ) ( 100 -100 0 ) metal [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1
( -100 -100 -16 ) ( 100 -100 -16 ) ( 100 100 -16 ) metal [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1
( -100 100 0 ) ( -100 -100 0 ) ( -100 -100 -16 ) metal [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1
( 100 100 -16 ) ( 100 -100 -16 ) ( 100 -100 0 ) metal [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1
( 100 100 0 ) ( -100 100 0 ) ( -100 100 -16 ) metal [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1
( -100 -100 0 ) ( 100 -100 0 ) ( 100 -100 -16 ) metal [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1
}
}
{
"classname" "info_player_start"
"origin" "10 20 30"
"angle" "90"
}
{
"classname" "ac1_enemy_spawn"
"origin" "0 50 10"
"angle" "270"
"template_slot" "5"
"hp" "2500"
"target" "1"
}
{
"classname" "ac1_enemy_override"
"slot" "7"
"disabled" "1"
}
{
"classname" "trigger_goal"
{
( -50 50 64 ) ( 50 50 64 ) ( 50 -50 64 ) trigger [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1
( -50 -50 0 ) ( 50 -50 0 ) ( 50 50 0 ) trigger [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1
( -50 50 64 ) ( -50 -50 64 ) ( -50 -50 0 ) trigger [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1
( 50 50 0 ) ( 50 -50 0 ) ( 50 -50 64 ) trigger [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1
( 50 50 64 ) ( -50 50 64 ) ( -50 50 0 ) trigger [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1
( -50 -50 64 ) ( 50 -50 64 ) ( 50 -50 0 ) trigger [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1
}
}
"""

STANDARD_MAP = """{
"classname" "worldspawn"
"mission_id" "tb_std_test"
"title" "Std Test"
"base_mission" "2"
"objective_type" "survive"
"time_limit_sec" "60"
"coord_scale" "2.0"
{
( -32 32 0 ) ( 32 32 0 ) ( 32 -32 0 ) concrete 0 0 0 1 1
( -32 -32 -16 ) ( 32 -32 -16 ) ( 32 32 -16 ) concrete 0 0 0 1 1
( -32 32 0 ) ( -32 -32 0 ) ( -32 -32 -16 ) concrete 0 0 0 1 1
( 32 32 -16 ) ( 32 -32 -16 ) ( 32 -32 0 ) concrete 0 0 0 1 1
( 32 32 0 ) ( -32 32 0 ) ( -32 32 -16 ) concrete 0 0 0 1 1
( -32 -32 0 ) ( 32 -32 0 ) ( 32 -32 -16 ) concrete 0 0 0 1 1
}
}
{
"classname" "info_player_start"
"origin" "5 10 -4"
"angle" "0"
}
"""


class TrenchBroomToolsTest(unittest.TestCase):
    def test_valve_map_compile_and_goal_box(self) -> None:
        ents = tb_compile.parse_map_text(VALVE_MAP)
        mission, stage = tb_compile.compile_entities_to_mission(ents, stage_rel_path="test.ac1stage.json")

        self.assertEqual(mission["id"], "tb_valve_test")
        self.assertEqual(mission["title"], "Valve Test")
        self.assertEqual(mission["base_mission"], 2)
        self.assertEqual(mission["advance"], 1000)
        self.assertEqual(mission["reward"], 15000)
        self.assertEqual(mission["briefing"], ["Line one\nLine two", "Final page"])
        self.assertEqual(mission["custom_stage"], "test.ac1stage.json")

        # TB (10, 20, 30) * 4 -> AC1 (40, -120, 80), angle 90 -> yaw 0
        self.assertEqual(mission["player_spawn"], {"x": 40, "y": -120, "z": 80, "yaw": 0})
        self.assertEqual(len(mission["spawns"]), 1)
        self.assertEqual(mission["spawns"][0]["yaw"], 2048)
        self.assertEqual(mission["spawns"][0]["y"], -40)
        self.assertEqual(mission["spawns"][0]["hp"], 2500)
        self.assertEqual(mission["overrides"], [{"slot": 7, "disabled": True}])

        # trigger_goal: TB [-50,50]x[-50,50]x[0,64] * 4 -> AC1 [-200,200]x[-256,0]x[-200,200]
        obj = mission["objective"]
        self.assertEqual(obj["type"], "reach_goal")
        self.assertTrue(obj["require_targets_cleared"])
        self.assertEqual(obj["goal_box"]["min"], [-200, -256, -200])
        self.assertEqual(obj["goal_box"]["max"], [200, 0, 200])

        # Stage geometry brush has 6 faces and exact AABB
        self.assertEqual(len(stage["brushes"]), 1)
        b = stage["brushes"][0]
        self.assertEqual(len(b["faces"]), 6)
        self.assertEqual(b["min"], [-400, 0, -400])
        self.assertEqual(b["max"], [400, 64, 400])

    def test_standard_map_and_angle_roundtrip(self) -> None:
        ents = tb_compile.parse_map_text(STANDARD_MAP)
        mission, stage = tb_compile.compile_entities_to_mission(ents)
        self.assertEqual(mission["id"], "tb_std_test")
        self.assertEqual(mission["player_spawn"], {"x": 10, "y": 8, "z": 20, "yaw": 3072})
        self.assertEqual(mission["objective"]["type"], "survive")
        self.assertEqual(mission["objective"]["time_limit_sec"], 60)
        self.assertEqual(len(stage["brushes"]), 1)
        self.assertEqual(len(stage["brushes"][0]["faces"]), 6)

        for deg in (0, 90, 180, 270):
            yaw = tb_compile.tb_angle_to_ac1_yaw(deg)
            self.assertEqual(ac1_export_stage.ac1_yaw_to_tb_angle(yaw), deg)

    def test_sample_guard_post_remix_compiles_identically(self) -> None:
        src_map = REPO_ROOT / "examples/mods/guard-post-remix/maps/guard-post-remix.map"
        dst_json = REPO_ROOT / "examples/mods/guard-post-remix/missions/guard-post-remix.json"
        ents = tb_compile.parse_map_text(src_map.read_text(encoding="utf-8"))
        mission, _ = tb_compile.compile_entities_to_mission(ents)
        expected = json.loads(dst_json.read_text(encoding="utf-8"))
        self.assertEqual(mission, expected)

    def test_export_mission_2_roundtrip(self) -> None:
        assets = REPO_ROOT / "assets/ac1"
        if not (assets / "fdat/FDAT_005.BIN").is_file():
            self.skipTest("assets/ac1 not extracted")
        data = (assets / "fdat/FDAT_005.BIN").read_bytes()
        blocks = ac1_export_stage.parse_fdat_blocks(data)
        with tempfile.TemporaryDirectory() as td:
            obj_path = Path(td) / "m2.obj"
            map_path = Path(td) / "m2.map"
            faces = ac1_export_stage.export_obj(data, blocks, obj_path, 4.0)
            spawns = ac1_export_stage.export_map(data, blocks, 2, map_path, 4.0)
            self.assertGreater(faces, 100)
            self.assertGreater(spawns, 5)
            ents = tb_compile.parse_map_text(map_path.read_text(encoding="utf-8"))
            mission, _ = tb_compile.compile_entities_to_mission(ents)
            self.assertEqual(mission["base_mission"], 2)
            self.assertEqual(len(mission["spawns"]), spawns)


if __name__ == "__main__":
    unittest.main()
