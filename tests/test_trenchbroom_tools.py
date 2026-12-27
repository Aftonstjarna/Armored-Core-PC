#!/usr/bin/env python3
"""Unit tests for TrenchBroom .map compiler and AC1 stage exporter tools."""

from __future__ import annotations

import json
import sys
import tempfile
import threading
import unittest
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import ac1_export_stage  # noqa: E402
import mission_editor  # noqa: E402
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

    def test_tb_assimp_obj_and_stage_preview_map(self) -> None:
        assets = REPO_ROOT / "assets/ac1"
        if not (assets / "fdat/FDAT_005.BIN").is_file():
            self.skipTest("assets/ac1 not extracted")
        data = (assets / "fdat/FDAT_005.BIN").read_bytes()
        blocks = ac1_export_stage.parse_fdat_blocks(data)
        with tempfile.TemporaryDirectory() as td:
            out_dir = Path(td)
            mtl_name = ac1_export_stage.write_preview_material(out_dir)
            self.assertEqual(mtl_name, "stage_preview.mtl")
            self.assertTrue((out_dir / mtl_name).is_file())
            png = (out_dir / "stage_grid.png").read_bytes()
            self.assertTrue(png.startswith(b"\x89PNG\r\n\x1a\n"))

            zup_obj = out_dir / "zup.obj"
            tb_obj = out_dir / "stage_02.obj"
            f_zup = ac1_export_stage.export_obj(data, blocks, zup_obj, 4.0)
            f_tb = ac1_export_stage.export_obj(
                data, blocks, tb_obj, 4.0, tb_assimp=True, double_sided=True, mtl_name=mtl_name
            )
            self.assertEqual(f_zup, f_tb)

            zup_v = [ln.split()[1:] for ln in zup_obj.read_text().splitlines() if ln.startswith("v ")]
            tb_v = [ln.split()[1:] for ln in tb_obj.read_text().splitlines() if ln.startswith("v ")]
            self.assertEqual(len(zup_v), len(tb_v))
            # Assimp axis swizzle: (tx, ty, tz) -> (ty, tz, tx)
            for (tx, ty, tz), (ox, oy, oz) in zip(zup_v[:20], tb_v[:20]):
                self.assertEqual((ox, oy, oz), (ty, tz, tx))

            tb_faces = [ln for ln in tb_obj.read_text().splitlines() if ln.startswith("f ")]
            self.assertEqual(len(tb_faces), f_tb * 2)

            map_path = out_dir / "preview.map"
            ac1_export_stage.export_map(data, blocks, 2, map_path, 4.0, stage_model="models/stage_02.obj")
            map_text = map_path.read_text(encoding="utf-8")
            self.assertIn('"classname" "ac1_stage_preview"', map_text)
            self.assertIn('"stage_model" "models/stage_02.obj"', map_text)
            ents = tb_compile.parse_map_text(map_text)
            mission, _ = tb_compile.compile_entities_to_mission(ents)
            self.assertEqual(mission["base_mission"], 2)

    def test_export_mission_to_map_roundtrip(self) -> None:
        src_mission = {
            "schema": 1,
            "id": "roundtrip_test",
            "title": "Roundtrip Test",
            "client": "Chrome",
            "base_mission": 2,
            "advance": 2500,
            "reward": 35000,
            "rank_points": 50,
            "repeatable": True,
            "clear_vanilla_spawns": False,
            "skip_intro_carrier": True,
            "music": 4,
            "unlock": {"type": "after_mission", "mission": 1},
            "briefing": ["Page one\nLine two", "Page two"],
            "reward_part": "my_mod:part_x",
            "reward_mail": {"id": "mail_1", "subject": "Cleared", "header": "Cleared", "body": "Good job"},
            "player_spawn": {"x": 40, "y": -120, "z": 80, "yaw": 0},
            "objective": {
                "type": "reach_goal",
                "time_limit_sec": 120,
                "require_targets_cleared": True,
                "goal_box": {"min": [-200, -256, -100], "max": [200, 0, 300]},
            },
            "overrides": [
                {"slot": 7, "disabled": True},
                {"slot": 5, "hp": 3200, "bounty": 4000, "yaw": 1024, "target": False},
            ],
            "spawns": [
                {
                    "x": 100, "y": -200, "z": 400, "yaw": 2048,
                    "template_slot": 5, "def": 1, "hp": 1800, "bounty": 2000,
                    "target": True, "always_active": True,
                }
            ],
        }
        map_text = tb_compile.export_mission_to_map(src_mission, scale=4.0, stage_model="models/stage_02.obj")
        ents = tb_compile.parse_map_text(map_text)
        compiled, _ = tb_compile.compile_entities_to_mission(ents)

        self.assertEqual(compiled["id"], "roundtrip_test")
        self.assertEqual(compiled["title"], "Roundtrip Test")
        self.assertEqual(compiled["music"], 4)
        self.assertEqual(compiled["unlock"], {"type": "after_mission", "mission": 1})
        self.assertEqual(compiled["briefing"], ["Page one\nLine two", "Page two"])
        self.assertEqual(compiled["player_spawn"], src_mission["player_spawn"])
        self.assertEqual(compiled["spawns"], src_mission["spawns"])
        self.assertEqual(compiled["overrides"], src_mission["overrides"])
        self.assertEqual(compiled["objective"], src_mission["objective"])
        self.assertEqual(compiled["reward_part"], "my_mod:part_x")
        self.assertEqual(compiled["reward_mail"], src_mission["reward_mail"])

    def test_mission_editor_http_api(self) -> None:
        assets = REPO_ROOT / "assets/ac1"
        if not (assets / "fdat/FDAT_005.BIN").is_file():
            self.skipTest("assets/ac1 not extracted")
        with tempfile.TemporaryDirectory() as td:
            mods_dir = Path(td) / "mods"
            mods_dir.mkdir()
            srv = mission_editor.create_server(assets, mods_dir, host="127.0.0.1", port=0)
            port = srv.server_address[1]
            t = threading.Thread(target=srv.serve_forever, daemon=True)
            t.start()
            base = f"http://127.0.0.1:{port}"
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
            try:
                with opener.open(f"{base}/") as r:
                    html = r.read().decode("utf-8")
                    self.assertEqual(r.status, 200)
                    self.assertIn("AC1 Mission Remix Editor", html)

                with opener.open(f"{base}/api/stages") as r:
                    stages = json.loads(r.read().decode("utf-8"))["stages"]
                    self.assertGreaterEqual(len(stages), 40)
                    self.assertTrue(any(s["id"] == 2 for s in stages))

                with opener.open(f"{base}/api/stage/2") as r:
                    st2 = json.loads(r.read().decode("utf-8"))
                    self.assertEqual(st2["id"], 2)
                    self.assertGreater(st2["face_count"], 100)
                    self.assertGreater(len(st2["vanilla_spawns"]), 5)

                save_payload = json.dumps({
                    "mod_id": "test_remix",
                    "mod_name": "Test Remix",
                    "mod_author": "Tester",
                    "mission": {
                        "schema": 1,
                        "id": "m2_test",
                        "title": "M2 Test",
                        "base_mission": 2,
                        "player_spawn": st2["player_spawn"],
                        "objective": {"type": "eliminate_targets"},
                        "spawns": [],
                        "overrides": [],
                    },
                }).encode("utf-8")
                req = urllib.request.Request(
                    f"{base}/api/save", data=save_payload, headers={"Content-Type": "application/json"}, method="POST"
                )
                with opener.open(req) as r:
                    res = json.loads(r.read().decode("utf-8"))
                    self.assertTrue(res["ok"])
                    saved_mission_path = res["mission_path"]
                    self.assertTrue(Path(saved_mission_path).is_file())
                    self.assertTrue(Path(res["manifest_path"]).is_file())

                with opener.open(f"{base}/api/mods") as r:
                    mods = json.loads(r.read().decode("utf-8"))["missions"]
                    self.assertEqual(len(mods), 1)
                    self.assertEqual(mods[0]["mission_id"], "m2_test")

                q = urllib.parse.urlencode({"path": saved_mission_path})
                with opener.open(f"{base}/api/mission?{q}") as r:
                    loaded = json.loads(r.read().decode("utf-8"))
                    self.assertEqual(loaded["mission"]["id"], "m2_test")

                # Path traversal must be rejected with 400
                bad_q = urllib.parse.urlencode({"path": "/etc/passwd"})
                with self.assertRaises(urllib.error.HTTPError) as ctx:
                    opener.open(f"{base}/api/mission?{bad_q}")
                self.assertEqual(ctx.exception.code, 400)
                ctx.exception.close()

                bad_save = json.dumps({
                    "mod_id": "../escape",
                    "mission": {"id": "m2_test", "base_mission": 2},
                }).encode("utf-8")
                bad_req = urllib.request.Request(
                    f"{base}/api/save", data=bad_save, headers={"Content-Type": "application/json"}, method="POST"
                )
                with self.assertRaises(urllib.error.HTTPError) as ctx2:
                    opener.open(bad_req)
                self.assertEqual(ctx2.exception.code, 400)
                ctx2.exception.close()

                exp_payload = json.dumps({
                    "mission": {"id": "m2_test", "title": "M2 Test", "base_mission": 2, "objective": {"type": "eliminate_targets"}},
                    "scale": 4.0,
                    "include_stage_preview": True,
                    "save_mod_id": "test_remix",
                }).encode("utf-8")
                exp_req = urllib.request.Request(
                    f"{base}/api/export-map", data=exp_payload, headers={"Content-Type": "application/json"}, method="POST"
                )
                with opener.open(exp_req) as r:
                    exp_res = json.loads(r.read().decode("utf-8"))
                    self.assertTrue(exp_res["ok"])
                    self.assertIn("ac1_stage_preview", exp_res["map_text"])
                    self.assertTrue(Path(exp_res["saved_path"]).is_file())
            finally:
                srv.shutdown()
                srv.server_close()


if __name__ == "__main__":
    unittest.main()
