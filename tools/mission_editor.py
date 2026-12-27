#!/usr/bin/env python3
"""Standalone local web 3D mission remix editor for Armored Core 1.

Pure Python stdlib HTTP server + offline WebGL single-page app.
Zero external pip, npm, or CDN dependencies.

Usage:
  python3 tools/mission_editor.py --assets assets/ac1 --mods-dir examples/mods
"""

from __future__ import annotations

import argparse
import json
import re
import sys
import urllib.parse
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

TOOLS_DIR = Path(__file__).resolve().parent
REPO_ROOT = TOOLS_DIR.parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import ac1_export_stage  # noqa: E402
import tb_compile  # noqa: E402

SAFE_ID_RE = re.compile(r"^[a-zA-Z0-9_-]{1,60}$")


def _is_within(path: Path, root: Path) -> bool:
    try:
        path.resolve().relative_to(root.resolve())
        return True
    except ValueError:
        return False


class MissionEditorApp:
    def __init__(self, assets_dir: Path, mods_dir: Path, extra_mod_roots: list[Path] | None = None) -> None:
        self.assets_dir = assets_dir.resolve()
        self.mods_dir = mods_dir.resolve()
        roots: list[Path] = [self.mods_dir]
        if extra_mod_roots:
            for r in extra_mod_roots:
                rr = r.resolve()
                if rr not in roots:
                    roots.append(rr)
        self.mod_roots = roots
        self._stage_cache: dict[int, dict[str, Any]] = {}

    def list_stages(self) -> list[dict[str, Any]]:
        out: list[dict[str, Any]] = []
        fdat_dir = self.assets_dir / "fdat"
        for mid in sorted(ac1_export_stage.VANILLA_MISSIONS):
            fname = f"FDAT_{mid * 2 + 1:03d}.BIN"
            if (fdat_dir / fname).is_file():
                out.append({
                    "id": mid,
                    "name": ac1_export_stage.VANILLA_MISSIONS[mid],
                    "fdat": fname,
                })
        return out

    def get_stage(self, mission_id: int) -> dict[str, Any]:
        if mission_id not in ac1_export_stage.VANILLA_MISSIONS:
            raise KeyError(f"Unknown vanilla mission ID: {mission_id}")
        if mission_id in self._stage_cache:
            return self._stage_cache[mission_id]

        fname = f"FDAT_{mission_id * 2 + 1:03d}.BIN"
        fpath = self.assets_dir / "fdat" / fname
        if not fpath.is_file():
            raise FileNotFoundError(f"Stage file not found: {fpath}")

        data = fpath.read_bytes()
        blocks = ac1_export_stage.parse_fdat_blocks(data)
        if len(blocks) < 13:
            raise ValueError(f"Unexpected block count ({len(blocks)}) in {fname}")

        geom = ac1_export_stage.extract_stage_geometry(data, blocks)
        player_spawn, vanilla_spawns = ac1_export_stage.extract_stage_spawns(data, blocks)
        payload: dict[str, Any] = {
            "id": mission_id,
            "name": ac1_export_stage.VANILLA_MISSIONS[mission_id],
            "bounds": geom["bounds"],
            "face_count": geom["face_count"],
            "positions": geom["positions"],
            "normals": geom["normals"],
            "player_spawn": player_spawn,
            "vanilla_spawns": vanilla_spawns,
        }
        self._stage_cache[mission_id] = payload
        return payload

    def list_mods(self) -> list[dict[str, Any]]:
        items: list[dict[str, Any]] = []
        seen_paths: set[Path] = set()
        for root in self.mod_roots:
            if not root.is_dir():
                continue
            for mod_dir in sorted(root.iterdir()):
                if not mod_dir.is_dir():
                    continue
                missions_dir = mod_dir / "missions"
                if not missions_dir.is_dir():
                    continue
                manifest = {}
                mf = mod_dir / "mod.json"
                if mf.is_file():
                    try:
                        manifest = json.loads(mf.read_text(encoding="utf-8"))
                    except (OSError, json.JSONDecodeError):
                        manifest = {}
                mod_id = str(manifest.get("id") or mod_dir.name)
                mod_name = str(manifest.get("name") or mod_id)
                for mfile in sorted(missions_dir.glob("*.json")):
                    rm = mfile.resolve()
                    if rm in seen_paths:
                        continue
                    seen_paths.add(rm)
                    try:
                        data = json.loads(mfile.read_text(encoding="utf-8"))
                    except (OSError, json.JSONDecodeError):
                        continue
                    items.append({
                        "mod_id": mod_id,
                        "mod_name": mod_name,
                        "mission_file": mfile.name,
                        "mission_id": str(data.get("id") or mfile.stem),
                        "title": str(data.get("title") or mfile.stem),
                        "base_mission": int(data.get("base_mission", 2)),
                        "path": str(rm),
                        "root": str(root),
                        "writable": _is_within(rm, self.mods_dir),
                    })
        return items

    def load_mission(self, raw_path: str) -> dict[str, Any]:
        if not raw_path:
            raise ValueError("Missing path parameter")
        target = Path(raw_path).resolve()
        if not any(_is_within(target, r) for r in self.mod_roots):
            raise PermissionError("Path is outside allowed mod directories")
        if not target.is_file() or target.suffix.lower() != ".json":
            raise FileNotFoundError(f"Mission file not found: {target.name}")

        mission = json.loads(target.read_text(encoding="utf-8"))
        mod_dir = target.parent.parent
        mod_id = mod_dir.name
        mod_name = mod_id
        mod_author = ""
        mod_desc = ""
        mf = mod_dir / "mod.json"
        if mf.is_file():
            try:
                manifest = json.loads(mf.read_text(encoding="utf-8"))
                mod_id = str(manifest.get("id") or mod_id)
                mod_name = str(manifest.get("name") or mod_id)
                mod_author = str(manifest.get("author") or "")
                mod_desc = str(manifest.get("description") or "")
            except (OSError, json.JSONDecodeError):
                pass
        return {
            "path": str(target),
            "mod_id": mod_id,
            "mod_name": mod_name,
            "mod_author": mod_author,
            "mod_description": mod_desc,
            "mission": mission,
        }

    def save_mission(self, body: dict[str, Any]) -> dict[str, Any]:
        mod_id = str(body.get("mod_id") or "").strip()
        mission = body.get("mission")
        if not isinstance(mission, dict):
            raise ValueError("mission must be a JSON object")
        mission_id = str(mission.get("id") or "").strip()

        if not SAFE_ID_RE.match(mod_id):
            raise ValueError("Invalid mod_id (use 1-60 chars: letters, digits, _, -)")
        if not SAFE_ID_RE.match(mission_id):
            raise ValueError("Invalid mission id (use 1-60 chars: letters, digits, _, -)")

        mod_dir = (self.mods_dir / mod_id).resolve()
        if not _is_within(mod_dir, self.mods_dir):
            raise PermissionError("Resolved mod path escapes mods_dir")

        missions_dir = mod_dir / "missions"
        missions_dir.mkdir(parents=True, exist_ok=True)
        mission_path = missions_dir / f"{mission_id}.json"
        mission_path.write_text(json.dumps(mission, indent=2) + "\n", encoding="utf-8")

        manifest_path = mod_dir / "mod.json"
        overwrite_manifest = bool(body.get("overwrite_manifest", False))
        if not manifest_path.is_file() or overwrite_manifest:
            manifest = {
                "schema": 1,
                "id": mod_id,
                "name": str(body.get("mod_name") or mod_id).strip() or mod_id,
                "version": "1.0.0",
                "author": str(body.get("mod_author") or "").strip(),
                "description": str(body.get("mod_description") or f"Custom AC1 mission remix ({mission_id}).").strip(),
                "gameplay": True,
            }
            manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

        return {
            "ok": True,
            "mission_path": str(mission_path),
            "manifest_path": str(manifest_path),
        }

    def export_map(self, body: dict[str, Any]) -> dict[str, Any]:
        mission = body.get("mission")
        if not isinstance(mission, dict):
            raise ValueError("mission must be a JSON object")
        scale = float(body.get("scale", 4.0))
        if scale <= 0.0:
            raise ValueError("scale must be positive")
        include_preview = bool(body.get("include_stage_preview", True))
        base_mission = int(mission.get("base_mission", 2))
        stage_model = f"models/stage_{base_mission:02d}.obj" if include_preview else None
        map_text = tb_compile.export_mission_to_map(mission, scale=scale, stage_model=stage_model)

        saved_path: str | None = None
        save_mod_id = str(body.get("save_mod_id") or "").strip()
        if save_mod_id:
            if not SAFE_ID_RE.match(save_mod_id):
                raise ValueError("Invalid save_mod_id")
            mission_id = str(mission.get("id") or "custom_mission").strip()
            if not SAFE_ID_RE.match(mission_id):
                raise ValueError("Invalid mission id")
            mod_dir = (self.mods_dir / save_mod_id).resolve()
            if not _is_within(mod_dir, self.mods_dir):
                raise PermissionError("Resolved mod path escapes mods_dir")
            maps_dir = mod_dir / "maps"
            maps_dir.mkdir(parents=True, exist_ok=True)
            out_path = maps_dir / f"{mission_id}.map"
            out_path.write_text(map_text, encoding="utf-8")
            saved_path = str(out_path)

        return {
            "ok": True,
            "map_text": map_text,
            "saved_path": saved_path,
        }


def _make_handler(app: MissionEditorApp):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt: str, *args: Any) -> None:
            return

        def _send_json(self, code: int, payload: Any) -> None:
            raw = json.dumps(payload).encode("utf-8")
            self.send_response(code)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(raw)

        def _send_html(self, html: str) -> None:
            raw = html.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(raw)

        def _read_json_body(self) -> dict[str, Any]:
            length = int(self.headers.get("Content-Length", "0"))
            if length <= 0 or length > 8 * 1024 * 1024:
                raise ValueError("Invalid request body length")
            raw = self.rfile.read(length)
            data = json.loads(raw.decode("utf-8"))
            if not isinstance(data, dict):
                raise ValueError("Expected JSON object")
            return data

        def do_GET(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            path = parsed.path
            qs = urllib.parse.parse_qs(parsed.query)

            try:
                if path == "/" or path == "/index.html":
                    self._send_html(HTML_PAGE)
                    return
                if path == "/api/config":
                    self._send_json(200, {
                        "assets_dir": str(app.assets_dir),
                        "mods_dir": str(app.mods_dir),
                        "valid_missions_count": len(ac1_export_stage.VANILLA_MISSIONS),
                    })
                    return
                if path == "/api/stages":
                    self._send_json(200, {"stages": app.list_stages()})
                    return
                if path.startswith("/api/stage/"):
                    mid_str = path[len("/api/stage/"):].strip("/")
                    try:
                        mid = int(mid_str)
                    except ValueError:
                        self._send_json(400, {"error": "Invalid stage ID"})
                        return
                    self._send_json(200, app.get_stage(mid))
                    return
                if path == "/api/mods":
                    self._send_json(200, {"missions": app.list_mods()})
                    return
                if path == "/api/mission":
                    raw_p = (qs.get("path") or [""])[0]
                    self._send_json(200, app.load_mission(raw_p))
                    return
                self._send_json(404, {"error": "Not found"})
            except (ValueError, PermissionError) as exc:
                self._send_json(400, {"error": str(exc)})
            except (KeyError, FileNotFoundError) as exc:
                self._send_json(404, {"error": str(exc)})
            except Exception as exc:
                self._send_json(500, {"error": str(exc)})

        def do_POST(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            path = parsed.path
            try:
                body = self._read_json_body()
                if path == "/api/save":
                    self._send_json(200, app.save_mission(body))
                    return
                if path == "/api/export-map":
                    self._send_json(200, app.export_map(body))
                    return
                self._send_json(404, {"error": "Not found"})
            except (ValueError, PermissionError) as exc:
                self._send_json(400, {"error": str(exc)})
            except Exception as exc:
                self._send_json(500, {"error": str(exc)})

    return Handler


def create_server(
    assets_dir: Path,
    mods_dir: Path,
    host: str = "127.0.0.1",
    port: int = 8765,
    extra_mod_roots: list[Path] | None = None,
) -> ThreadingHTTPServer:
    app = MissionEditorApp(assets_dir, mods_dir, extra_mod_roots=extra_mod_roots)
    handler = _make_handler(app)
    return ThreadingHTTPServer((host, port), handler)


HTML_PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>AC1 Mission Remix Editor</title>
<style>
:root {
  --bg: #141619;
  --panel: #1b1e23;
  --panel-alt: #22262d;
  --border: #313742;
  --text: #e2e6ec;
  --muted: #929aa8;
  --accent: #4c8dff;
  --accent-dim: #2b4a82;
  --green: #38c172;
  --red: #e05d5d;
  --amber: #e2a43b;
  --cyan: #3ac4d8;
  --font: ui-sans-serif, system-ui, -apple-system, Segoe UI, Roboto, sans-serif;
  --mono: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
}
* { box-sizing: border-box; }
html, body {
  margin: 0; padding: 0; height: 100%; overflow: hidden;
  background: var(--bg); color: var(--text);
  font-family: var(--font); font-size: 12px;
}
#app {
  display: grid;
  grid-template-rows: 40px 1fr 24px;
  grid-template-columns: 248px 1fr 300px;
  height: 100vh;
}
header {
  grid-column: 1 / -1;
  display: flex; align-items: center; gap: 6px;
  padding: 0 10px;
  background: var(--panel);
  border-bottom: 1px solid var(--border);
  overflow-x: auto;
}
header .brand {
  font-weight: 600; font-size: 12px; letter-spacing: 0.02em;
  margin-right: 10px; white-space: nowrap;
}
.sep { width: 1px; height: 20px; background: var(--border); margin: 0 4px; flex: 0 0 auto; }
button, select, input, textarea {
  font-family: inherit; font-size: 12px; color: var(--text);
  background: var(--panel-alt); border: 1px solid var(--border); border-radius: 3px;
}
button {
  padding: 4px 8px; cursor: pointer; white-space: nowrap;
}
button:hover { border-color: #556072; background: #292e37; }
button.active { background: var(--accent-dim); border-color: var(--accent); color: #fff; }
button.primary { background: #2758a8; border-color: var(--accent); color: #fff; }
button.primary:hover { background: #3169c4; }
button.danger:hover { border-color: var(--red); color: #ff9d9d; }
button.sm { padding: 2px 6px; font-size: 11px; }
label.inline {
  display: inline-flex; align-items: center; gap: 4px; color: var(--muted); white-space: nowrap;
}
input[type="checkbox"] { margin: 0; accent-color: var(--accent); }
input[type="range"] { accent-color: var(--accent); background: transparent; border: 0; }
input[type="text"], input[type="number"], select, textarea {
  padding: 4px 6px; width: 100%;
}
input:focus, select:focus, textarea:focus { outline: none; border-color: var(--accent); }
textarea { resize: vertical; font-family: var(--mono); font-size: 11px; line-height: 1.35; }

#left-pane, #right-pane {
  background: var(--panel);
  display: flex; flex-direction: column;
  min-height: 0; overflow: hidden;
}
#left-pane { border-right: 1px solid var(--border); }
#right-pane { border-left: 1px solid var(--border); }

.section { padding: 8px; border-bottom: 1px solid var(--border); }
.section-title {
  display: flex; align-items: center; justify-content: space-between;
  font-size: 11px; font-weight: 600; text-transform: uppercase; letter-spacing: 0.04em;
  color: var(--muted); margin-bottom: 6px;
}
.scroll { overflow-y: auto; flex: 1; min-height: 0; }
.row { display: flex; gap: 4px; align-items: center; margin-bottom: 5px; }
.row:last-child { margin-bottom: 0; }
.row label.field { width: 92px; flex: 0 0 92px; color: var(--muted); font-size: 11px; }
.grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 4px; margin-bottom: 5px; }
.grid3 { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 4px; margin-bottom: 5px; }
.mini-label { font-size: 10px; color: var(--muted); display: block; margin-bottom: 2px; }

.outliner-item {
  display: flex; align-items: center; gap: 6px;
  padding: 4px 8px; cursor: pointer;
  border-bottom: 1px solid rgba(49,55,66,0.5);
  user-select: none;
}
.outliner-item:hover { background: var(--panel-alt); }
.outliner-item.selected { background: var(--accent-dim); color: #fff; }
.outliner-item.dimmed { opacity: 0.5; }
.dot { width: 8px; height: 8px; border-radius: 50%; flex: 0 0 8px; }
.dot.player { background: var(--green); }
.dot.custom { background: var(--red); border: 1px solid #ffd27a; }
.dot.custom-non-target { background: var(--red); }
.dot.vanilla { background: var(--amber); border-radius: 1px; }
.dot.vanilla-ov { background: var(--amber); border-radius: 1px; box-shadow: 0 0 0 2px var(--accent); }
.dot.goal { background: var(--cyan); border-radius: 1px; }
.oi-label { flex: 1; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; font-family: var(--mono); font-size: 11px; }
.oi-sub { font-size: 10px; color: var(--muted); white-space: nowrap; }

#viewport-wrap {
  position: relative; background: #101216; overflow: hidden; min-width: 0; min-height: 0;
}
#viewport-wrap canvas {
  position: absolute; inset: 0; width: 100%; height: 100%; display: block;
}
#overlay-canvas { pointer-events: auto; cursor: crosshair; }

#tabs {
  display: flex; border-bottom: 1px solid var(--border); background: var(--panel);
}
#tabs button {
  flex: 1; border: 0; border-right: 1px solid var(--border); border-radius: 0;
  padding: 7px 4px; background: var(--panel); color: var(--muted); font-weight: 500;
}
#tabs button:last-child { border-right: 0; }
#tabs button.active { background: var(--panel-alt); color: #fff; border-bottom: 2px solid var(--accent); }
.tab-body { padding: 8px; overflow-y: auto; flex: 1; min-height: 0; }
.hint { color: var(--muted); font-size: 11px; line-height: 1.35; margin: 4px 0; }
.badge-warn { color: var(--amber); }
.badge-ok { color: var(--green); }
.badge-err { color: var(--red); }

footer {
  grid-column: 1 / -1;
  display: flex; align-items: center; justify-content: space-between;
  padding: 0 10px;
  background: var(--panel); border-top: 1px solid var(--border);
  font-family: var(--mono); font-size: 11px; color: var(--muted);
}
.page-card {
  border: 1px solid var(--border); border-radius: 3px; padding: 6px; margin-bottom: 6px; background: #171a1f;
}
</style>
</head>
<body>
<div id="app">
  <header>
    <span class="brand">AC1 Mission Remix Editor</span>
    <button id="tool-select" class="active" title="Select / drag entities (1)">Select</button>
    <button id="tool-enemy" title="Click floor to place enemy spawn (2)">Place Enemy</button>
    <button id="tool-player" title="Click floor to set player spawn (3)">Set Player</button>
    <button id="tool-goal" title="Drag on stage to set reach_goal box (4)">Set Goal Box</button>
    <div class="sep"></div>
    <button id="view-3d" class="active">3D Orbit</button>
    <button id="view-2d">Top-Down</button>
    <label class="inline"><input id="chk-wire" type="checkbox"> Wire</label>
    <label class="inline"><input id="chk-vanilla" type="checkbox" checked> Vanilla</label>
    <label class="inline">Y-Cut <input id="rng-ycut" type="range" min="0" max="100" value="100" style="width:90px"> <span id="lbl-ycut" style="font-family:var(--mono);width:48px">off</span></label>
    <div class="sep"></div>
    <button id="btn-reset-view" title="Reset camera (R)">Reset</button>
    <button id="btn-focus" title="Focus selected (F)">Focus</button>
  </header>

  <aside id="left-pane">
    <div class="section">
      <div class="section-title">Mission <button id="btn-new" class="sm">New Remix</button></div>
      <div class="row">
        <select id="sel-mod-mission"><option value="">Load existing mission...</option></select>
      </div>
      <div class="row">
        <label class="field" style="width:70px;flex:0 0 70px">Base Stage</label>
        <select id="sel-stage"></select>
      </div>
    </div>

    <div class="scroll">
      <div class="section" style="padding-bottom:4px">
        <div class="section-title">Core</div>
        <div id="outliner-core"></div>
      </div>

      <div class="section" style="padding-bottom:4px">
        <div class="section-title">
          <span id="hdr-custom">Custom Spawns (0)</span>
          <span>
            <button id="btn-add-spawn" class="sm">+ Add</button>
            <button id="btn-clone-spawn" class="sm">Clone</button>
            <button id="btn-del-spawn" class="sm danger">Del</button>
          </span>
        </div>
        <div id="outliner-custom"></div>
      </div>

      <div class="section" style="border-bottom:0">
        <div class="section-title"><span id="hdr-vanilla">Vanilla Spawns (0)</span></div>
        <div id="outliner-vanilla"></div>
      </div>
    </div>
  </aside>

  <main id="viewport-wrap">
    <canvas id="gl-canvas"></canvas>
    <canvas id="overlay-canvas"></canvas>
  </main>

  <aside id="right-pane">
    <div id="tabs">
      <button data-tab="entity" class="active">Entity</button>
      <button data-tab="mission">Mission</button>
      <button data-tab="briefing">Briefing</button>
      <button data-tab="save">Save</button>
    </div>
    <div id="tab-entity" class="tab-body"></div>
    <div id="tab-mission" class="tab-body" style="display:none"></div>
    <div id="tab-briefing" class="tab-body" style="display:none"></div>
    <div id="tab-save" class="tab-body" style="display:none"></div>
  </aside>

  <footer>
    <span id="status-left">Loading stages...</span>
    <span id="status-mid"></span>
    <span id="status-right"></span>
  </footer>
</div>

<script>
"use strict";

// --- State ---
const state = {
  stages: [],
  mods: [],
  stage: null,         // { id, name, bounds, face_count, positions, normals, player_spawn, vanilla_spawns }
  triCount: 0,
  vertsF32: null,      // viewer space: (ac1X, -ac1Y, ac1Z)
  normsF32: null,
  ac1VertsF32: null,   // raw AC1 coords for raycast reporting & Y-cut
  mission: defaultMission(2),
  modMeta: { mod_id: "custom_remix", mod_name: "Custom Remix", mod_author: "", mod_description: "", overwrite_manifest: false },
  tool: "select",      // select | enemy | player | goal
  viewMode: "3d",      // 3d | 2d
  wireframe: false,
  showVanilla: true,
  yCutRatio: 1.0,      // 1.0 = no cut; cuts polygons with AC1 Y < yCutValue (higher ceiling)
  selected: { kind: "player", index: 0 }, // player | custom | vanilla | goal
  hoverAc1: null,
  cam: {
    target: [0, 0, 0], // viewer space
    yaw: 0.7,
    pitch: 0.65,
    dist: 8000,
    orthoScale: 16000,
  },
  drag: null,
  activeTab: "entity",
};

function defaultMission(baseId) {
  return {
    schema: 1,
    id: `mission_${baseId}_remix`,
    title: `Mission ${baseId} Remix`,
    client: "Independent",
    base_mission: baseId,
    advance: 0,
    reward: 25000,
    rank_points: 0,
    repeatable: true,
    clear_vanilla_spawns: true,
    skip_intro_carrier: true,
    unlock: { type: "always" },
    briefing: ["Eliminate all marked targets\ninside the sector."],
    player_spawn: { x: 0, y: 0, z: 0, yaw: 0 },
    objective: { type: "eliminate_targets" },
    spawns: [],
    overrides: [],
  };
}

function yawToDeg(yaw) {
  return Math.round((((yaw | 0) & 4095) * 360) / 4096) % 360;
}
function degToYaw(deg) {
  return Math.round((((Number(deg) || 0) % 360) * 4096) / 360) & 4095;
}
function ac1ToViewer(x, y, z) { return [x, -y, z]; }
function clamp(v, lo, hi) { return v < lo ? lo : v > hi ? hi : v; }
function esc(s) {
  return String(s ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
}
function byteLen(s) { return new TextEncoder().encode(String(s ?? "")).length; }
function setStatus(msg, cls) {
  const el = document.getElementById("status-right");
  el.textContent = msg;
  el.className = cls || "";
}

// --- Matrix math (column-major Float32Array) ---
function mat4Mul(a, b) {
  const out = new Float32Array(16);
  for (let c = 0; c < 4; c++) {
    for (let r = 0; r < 4; r++) {
      out[c*4 + r] =
        a[0*4+r]*b[c*4+0] + a[1*4+r]*b[c*4+1] + a[2*4+r]*b[c*4+2] + a[3*4+r]*b[c*4+3];
    }
  }
  return out;
}
function mat4Perspective(fovY, aspect, near, far) {
  const f = 1.0 / Math.tan(fovY * 0.5);
  const nf = 1.0 / (near - far);
  const out = new Float32Array(16);
  out[0] = f / Math.max(aspect, 0.01);
  out[5] = f;
  out[10] = (far + near) * nf;
  out[11] = -1;
  out[14] = (2 * far * near) * nf;
  return out;
}
function mat4Ortho(l, r, b, t, n, f) {
  const out = new Float32Array(16);
  out[0] = 2 / (r - l);
  out[5] = 2 / (t - b);
  out[10] = -2 / (f - n);
  out[12] = -(r + l) / (r - l);
  out[13] = -(t + b) / (t - b);
  out[14] = -(f + n) / (f - n);
  out[15] = 1;
  return out;
}
function vec3Sub(a, b) { return [a[0]-b[0], a[1]-b[1], a[2]-b[2]]; }
function vec3Add(a, b) { return [a[0]+b[0], a[1]+b[1], a[2]+b[2]]; }
function vec3Cross(a, b) { return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]; }
function vec3Dot(a, b) { return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]; }
function vec3Norm(a) {
  const l = Math.hypot(a[0], a[1], a[2]) || 1;
  return [a[0]/l, a[1]/l, a[2]/l];
}
function mat4LookAt(eye, target, up) {
  const f = vec3Norm(vec3Sub(target, eye));
  const s = vec3Norm(vec3Cross(f, up));
  const u = vec3Cross(s, f);
  const out = new Float32Array(16);
  out[0] = s[0]; out[4] = s[1]; out[8]  = s[2]; out[12] = -vec3Dot(s, eye);
  out[1] = u[0]; out[5] = u[1]; out[9]  = u[2]; out[13] = -vec3Dot(u, eye);
  out[2] = -f[0]; out[6] = -f[1]; out[10] = -f[2]; out[14] = vec3Dot(f, eye);
  out[15] = 1;
  return out;
}
function mat4Invert(m) {
  const inv = new Float32Array(16);
  inv[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
  inv[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
  inv[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
  inv[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
  inv[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
  inv[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
  inv[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
  inv[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
  inv[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
  inv[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
  inv[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
  inv[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
  inv[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
  inv[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
  inv[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
  inv[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];
  let det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
  if (Math.abs(det) < 1e-12) return null;
  det = 1.0 / det;
  for (let i = 0; i < 16; i++) inv[i] *= det;
  return inv;
}
function mat4MulVec4(m, v) {
  return [
    m[0]*v[0] + m[4]*v[1] + m[8]*v[2]  + m[12]*v[3],
    m[1]*v[0] + m[5]*v[1] + m[9]*v[2]  + m[13]*v[3],
    m[2]*v[0] + m[6]*v[1] + m[10]*v[2] + m[14]*v[3],
    m[3]*v[0] + m[7]*v[1] + m[11]*v[2] + m[15]*v[3],
  ];
}

// --- WebGL Setup ---
const glCanvas = document.getElementById("gl-canvas");
const ovCanvas = document.getElementById("overlay-canvas");
const ovCtx = ovCanvas.getContext("2d");
const gl = glCanvas.getContext("webgl", { antialias: true, alpha: false });
let glProg = null, glWireProg = null, glPosBuf = null, glNormBuf = null, glWireBuf = null;
let glWireCount = 0;
let glLocs = {}, glWireLocs = {};

function compileShader(type, src) {
  const s = gl.createShader(type);
  gl.shaderSource(s, src);
  gl.compileShader(s);
  if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) {
    throw new Error(gl.getShaderInfoLog(s));
  }
  return s;
}
function initGL() {
  if (!gl) return;
  const vs = compileShader(gl.VERTEX_SHADER, `
    attribute vec3 aPos;
    attribute vec3 aNorm;
    uniform mat4 uVP;
    varying vec3 vNorm;
    varying float vY;
    void main() {
      vNorm = aNorm;
      vY = aPos.y;
      gl_Position = uVP * vec4(aPos, 1.0);
    }
  `);
  const fs = compileShader(gl.FRAGMENT_SHADER, `
    precision mediump float;
    uniform float uMaxY;
    varying vec3 vNorm;
    varying float vY;
    void main() {
      if (vY > uMaxY) discard;
      vec3 n = normalize(vNorm);
      float flatY = abs(n.y);
      vec3 baseCol = mix(vec3(0.27, 0.31, 0.37), vec3(0.45, 0.50, 0.56), smoothstep(0.45, 0.85, flatY));
      float d1 = abs(dot(n, normalize(vec3(0.45, 0.82, 0.35))));
      float d2 = abs(dot(n, normalize(vec3(-0.6, 0.3, -0.7))));
      float shade = 0.32 + 0.55 * d1 + 0.20 * d2;
      vec3 col = baseCol * shade;
      gl_FragColor = vec4(col, 1.0);
    }
  `);
  glProg = gl.createProgram();
  gl.attachShader(glProg, vs);
  gl.attachShader(glProg, fs);
  gl.linkProgram(glProg);
  glLocs = {
    aPos: gl.getAttribLocation(glProg, "aPos"),
    aNorm: gl.getAttribLocation(glProg, "aNorm"),
    uVP: gl.getUniformLocation(glProg, "uVP"),
    uMaxY: gl.getUniformLocation(glProg, "uMaxY"),
  };

  const wvs = compileShader(gl.VERTEX_SHADER, `
    attribute vec3 aPos;
    uniform mat4 uVP;
    varying float vY;
    void main() {
      vY = aPos.y;
      gl_Position = uVP * vec4(aPos, 1.0);
    }
  `);
  const wfs = compileShader(gl.FRAGMENT_SHADER, `
    precision mediump float;
    uniform float uMaxY;
    uniform vec4 uColor;
    varying float vY;
    void main() {
      if (vY > uMaxY) discard;
      gl_FragColor = uColor;
    }
  `);
  glWireProg = gl.createProgram();
  gl.attachShader(glWireProg, wvs);
  gl.attachShader(glWireProg, wfs);
  gl.linkProgram(glWireProg);
  glWireLocs = {
    aPos: gl.getAttribLocation(glWireProg, "aPos"),
    uVP: gl.getUniformLocation(glWireProg, "uVP"),
    uMaxY: gl.getUniformLocation(glWireProg, "uMaxY"),
    uColor: gl.getUniformLocation(glWireProg, "uColor"),
  };

  glPosBuf = gl.createBuffer();
  glNormBuf = gl.createBuffer();
  glWireBuf = gl.createBuffer();
  gl.enable(gl.DEPTH_TEST);
  gl.clearColor(0.065, 0.075, 0.095, 1.0);
}

function uploadStageGeometry(stage) {
  const pos = stage.positions;
  const nrm = stage.normals;
  const count = pos.length / 3;
  state.triCount = count / 3;
  state.ac1VertsF32 = new Float32Array(pos);
  const vPos = new Float32Array(pos.length);
  const vNrm = new Float32Array(nrm.length);
  for (let i = 0; i < pos.length; i += 3) {
    vPos[i]   = pos[i];
    vPos[i+1] = -pos[i+1];
    vPos[i+2] = pos[i+2];
    vNrm[i]   = nrm[i];
    vNrm[i+1] = -nrm[i+1];
    vNrm[i+2] = nrm[i+2];
  }
  state.vertsF32 = vPos;
  state.normsF32 = vNrm;

  if (!gl) return;
  gl.bindBuffer(gl.ARRAY_BUFFER, glPosBuf);
  gl.bufferData(gl.ARRAY_BUFFER, vPos, gl.STATIC_DRAW);
  gl.bindBuffer(gl.ARRAY_BUFFER, glNormBuf);
  gl.bufferData(gl.ARRAY_BUFFER, vNrm, gl.STATIC_DRAW);

  const wire = new Float32Array(state.triCount * 6 * 3);
  let w = 0;
  for (let t = 0; t < vPos.length; t += 9) {
    for (let e = 0; e < 3; e++) {
      const a = t + e * 3;
      const b = t + ((e + 1) % 3) * 3;
      wire[w++] = vPos[a]; wire[w++] = vPos[a+1]; wire[w++] = vPos[a+2];
      wire[w++] = vPos[b]; wire[w++] = vPos[b+1]; wire[w++] = vPos[b+2];
    }
  }
  glWireCount = wire.length / 3;
  gl.bindBuffer(gl.ARRAY_BUFFER, glWireBuf);
  gl.bufferData(gl.ARRAY_BUFFER, wire, gl.STATIC_DRAW);
}

function getYCutMaxViewerY() {
  if (!state.stage || state.yCutRatio >= 0.999) return 1e9;
  const b = state.stage.bounds;
  // Viewer Y = -AC1 Y, so floor is low viewerY = -b.max[1], ceiling is high viewerY = -b.min[1].
  const lo = -b.max[1];
  const hi = -b.min[1];
  return lo + (hi - lo) * state.yCutRatio;
}

function getCameraMatrices(w, h) {
  const aspect = w / Math.max(h, 1);
  if (state.viewMode === "2d") {
    const halfH = state.cam.orthoScale * 0.5;
    const halfW = halfH * aspect;
    const eye = [state.cam.target[0], state.cam.target[1] + 50000, state.cam.target[2]];
    const view = mat4LookAt(eye, state.cam.target, [0, 0, -1]);
    const proj = mat4Ortho(-halfW, halfW, -halfH, halfH, 100, 120000);
    return { vp: mat4Mul(proj, view), eye, view, proj };
  }
  const cp = Math.cos(state.cam.pitch);
  const eye = [
    state.cam.target[0] + Math.sin(state.cam.yaw) * cp * state.cam.dist,
    state.cam.target[1] + Math.sin(state.cam.pitch) * state.cam.dist,
    state.cam.target[2] + Math.cos(state.cam.yaw) * cp * state.cam.dist,
  ];
  const view = mat4LookAt(eye, state.cam.target, [0, 1, 0]);
  const proj = mat4Perspective(Math.PI / 3.4, aspect, 10, 150000);
  return { vp: mat4Mul(proj, view), eye, view, proj };
}

function projectToScreen(vp, v, w, h) {
  const c = mat4MulVec4(vp, [v[0], v[1], v[2], 1]);
  if (c[3] <= 0.001) return null;
  const nx = c[0] / c[3], ny = c[1] / c[3], nz = c[2] / c[3];
  if (nz < -1 || nz > 1) return null;
  return [(nx * 0.5 + 0.5) * w, (0.5 - ny * 0.5) * h, nz];
}

function screenToRay(vp, sx, sy, w, h) {
  const inv = mat4Invert(vp);
  if (!inv) return null;
  const nx = (sx / w) * 2 - 1;
  const ny = 1 - (sy / h) * 2;
  const p0 = mat4MulVec4(inv, [nx, ny, -1, 1]);
  const p1 = mat4MulVec4(inv, [nx, ny, 1, 1]);
  if (Math.abs(p0[3]) < 1e-9 || Math.abs(p1[3]) < 1e-9) return null;
  const o = [p0[0]/p0[3], p0[1]/p0[3], p0[2]/p0[3]];
  const e = [p1[0]/p1[3], p1[1]/p1[3], p1[2]/p1[3]];
  return { orig: o, dir: vec3Norm(vec3Sub(e, o)) };
}

function raycastStage(ray) {
  if (!ray || !state.vertsF32) return null;
  const v = state.vertsF32;
  const ox = ray.orig[0], oy = ray.orig[1], oz = ray.orig[2];
  const dx = ray.dir[0], dy = ray.dir[1], dz = ray.dir[2];
  const maxY = getYCutMaxViewerY();
  let bestT = Infinity;
  let hit = null;

  for (let i = 0; i < v.length; i += 9) {
    const y0 = v[i+1], y1 = v[i+4], y2 = v[i+7];
    if (y0 > maxY && y1 > maxY && y2 > maxY) continue;
    const x0 = v[i], z0 = v[i+2];
    const e1x = v[i+3] - x0, e1y = y1 - y0, e1z = v[i+5] - z0;
    const e2x = v[i+6] - x0, e2y = y2 - y0, e2z = v[i+8] - z0;

    const hx = dy*e2z - dz*e2y, hy = dz*e2x - dx*e2z, hz = dx*e2y - dy*e2x;
    const a = e1x*hx + e1y*hy + e1z*hz;
    if (Math.abs(a) < 1e-6) continue;
    const f = 1.0 / a;
    const sx = ox - x0, sy = oy - y0, sz = oz - z0;
    const u = f * (sx*hx + sy*hy + sz*hz);
    if (u < 0.0 || u > 1.0) continue;
    const qx = sy*e1z - sz*e1y, qy = sz*e1x - sx*e1z, qz = sx*e1y - sy*e1x;
    const vv = f * (dx*qx + dy*qy + dz*qz);
    if (vv < 0.0 || u + vv > 1.0) continue;
    const t = f * (e2x*qx + e2y*qy + e2z*qz);
    if (t > 1e-3 && t < bestT) {
      const hyVal = oy + dy * t;
      if (hyVal <= maxY + 1) {
        bestT = t;
        hit = [Math.round(ox + dx * t), Math.round(-hyVal), Math.round(oz + dz * t)];
      }
    }
  }
  return hit;
}

function rayPlaneY(ray, ac1Y) {
  const vy = -ac1Y;
  if (Math.abs(ray.dir[1]) < 1e-5) return null;
  const t = (vy - ray.orig[1]) / ray.dir[1];
  if (t < 0) return null;
  return [
    Math.round(ray.orig[0] + ray.dir[0] * t),
    Math.round(ac1Y),
    Math.round(ray.orig[2] + ray.dir[2] * t),
  ];
}

// --- Overrides helpers ---
function getOverride(slot) {
  return (state.mission.overrides || []).find(o => o.slot === slot) || null;
}
function ensureOverride(slot) {
  if (!state.mission.overrides) state.mission.overrides = [];
  let ov = state.mission.overrides.find(o => o.slot === slot);
  if (!ov) {
    ov = { slot };
    state.mission.overrides.push(ov);
  }
  return ov;
}
function removeOverride(slot) {
  if (!state.mission.overrides) return;
  state.mission.overrides = state.mission.overrides.filter(o => o.slot !== slot);
}

// --- Rendering ---
function resizeCanvases() {
  const wrap = document.getElementById("viewport-wrap");
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = Math.max(1, wrap.clientWidth);
  const h = Math.max(1, wrap.clientHeight);
  if (glCanvas.width !== Math.round(w * dpr) || glCanvas.height !== Math.round(h * dpr)) {
    glCanvas.width = Math.round(w * dpr);
    glCanvas.height = Math.round(h * dpr);
    ovCanvas.width = Math.round(w * dpr);
    ovCanvas.height = Math.round(h * dpr);
  }
  return { w, h, dpr };
}

function drawArrow(ctx, p0, p1, color, width) {
  ctx.strokeStyle = color;
  ctx.lineWidth = width;
  ctx.beginPath();
  ctx.moveTo(p0[0], p0[1]);
  ctx.lineTo(p1[0], p1[1]);
  ctx.stroke();
  const ang = Math.atan2(p1[1] - p0[1], p1[0] - p0[0]);
  const head = 6;
  ctx.beginPath();
  ctx.moveTo(p1[0], p1[1]);
  ctx.lineTo(p1[0] - head * Math.cos(ang - 0.5), p1[1] - head * Math.sin(ang - 0.5));
  ctx.lineTo(p1[0] - head * Math.cos(ang + 0.5), p1[1] - head * Math.sin(ang + 0.5));
  ctx.closePath();
  ctx.fillStyle = color;
  ctx.fill();
}

function drawGoalBox(ctx, vp, w, h, gb, selected) {
  const mn = gb.min, mx = gb.max;
  const corners = [
    ac1ToViewer(mn[0], mn[1], mn[2]),
    ac1ToViewer(mx[0], mn[1], mn[2]),
    ac1ToViewer(mx[0], mn[1], mx[2]),
    ac1ToViewer(mn[0], mn[1], mx[2]),
    ac1ToViewer(mn[0], mx[1], mn[2]),
    ac1ToViewer(mx[0], mx[1], mn[2]),
    ac1ToViewer(mx[0], mx[1], mx[2]),
    ac1ToViewer(mn[0], mx[1], mx[2]),
  ].map(c => projectToScreen(vp, c, w, h));
  const edges = [[0,1],[1,2],[2,3],[3,0],[4,5],[5,6],[6,7],[7,4],[0,4],[1,5],[2,6],[3,7]];
  ctx.strokeStyle = selected ? "#8cf2ff" : "#3ac4d8";
  ctx.lineWidth = selected ? 2.5 : 1.5;
  ctx.setLineDash([5, 3]);
  ctx.beginPath();
  for (const [a, b] of edges) {
    if (!corners[a] || !corners[b]) continue;
    ctx.moveTo(corners[a][0], corners[a][1]);
    ctx.lineTo(corners[b][0], corners[b][1]);
  }
  ctx.stroke();
  ctx.setLineDash([]);
  const center = projectToScreen(vp, ac1ToViewer((mn[0]+mx[0])*0.5, (mn[1]+mx[1])*0.5, (mn[2]+mx[2])*0.5), w, h);
  if (center) {
    ctx.fillStyle = "#8cf2ff";
    ctx.font = "11px monospace";
    ctx.fillText("GOAL", center[0] + 6, center[1] - 4);
  }
}

function getMarkerScreenList(vp, w, h) {
  const list = [];
  const ps = state.mission.player_spawn;
  if (ps) {
    const p = projectToScreen(vp, ac1ToViewer(ps.x, ps.y, ps.z), w, h);
    if (p) list.push({ kind: "player", index: 0, sx: p[0], sy: p[1], z: p[2], data: ps });
  }
  (state.mission.spawns || []).forEach((sp, i) => {
    const p = projectToScreen(vp, ac1ToViewer(sp.x, sp.y, sp.z), w, h);
    if (p) list.push({ kind: "custom", index: i, sx: p[0], sy: p[1], z: p[2], data: sp });
  });
  if (state.showVanilla && state.stage) {
    for (const vs of state.stage.vanilla_spawns) {
      const ov = getOverride(vs.slot);
      const x = ov && ov.x !== undefined ? ov.x : vs.x;
      const y = ov && ov.y !== undefined ? ov.y : vs.y;
      const z = ov && ov.z !== undefined ? ov.z : vs.z;
      const yaw = ov && ov.yaw !== undefined ? ov.yaw : vs.yaw;
      const p = projectToScreen(vp, ac1ToViewer(x, y, z), w, h);
      if (p) list.push({ kind: "vanilla", index: vs.slot, sx: p[0], sy: p[1], z: p[2], data: { ...vs, x, y, z, yaw, ov } });
    }
  }
  return list;
}

function render() {
  const { w, h, dpr } = resizeCanvases();
  const { vp } = getCameraMatrices(w, h);
  const maxY = getYCutMaxViewerY();

  if (gl && state.vertsF32 && state.vertsF32.length > 0) {
    gl.viewport(0, 0, glCanvas.width, glCanvas.height);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

    gl.useProgram(glProg);
    gl.uniformMatrix4fv(glLocs.uVP, false, vp);
    gl.uniform1f(glLocs.uMaxY, maxY);
    gl.bindBuffer(gl.ARRAY_BUFFER, glPosBuf);
    gl.enableVertexAttribArray(glLocs.aPos);
    gl.vertexAttribPointer(glLocs.aPos, 3, gl.FLOAT, false, 0, 0);
    gl.bindBuffer(gl.ARRAY_BUFFER, glNormBuf);
    gl.enableVertexAttribArray(glLocs.aNorm);
    gl.vertexAttribPointer(glLocs.aNorm, 3, gl.FLOAT, false, 0, 0);
    gl.drawArrays(gl.TRIANGLES, 0, state.triCount * 3);

    if (state.wireframe) {
      gl.useProgram(glWireProg);
      gl.uniformMatrix4fv(glWireLocs.uVP, false, vp);
      gl.uniform1f(glWireLocs.uMaxY, maxY);
      gl.uniform4f(glWireLocs.uColor, 0.72, 0.80, 0.90, 0.35);
      gl.bindBuffer(gl.ARRAY_BUFFER, glWireBuf);
      gl.enableVertexAttribArray(glWireLocs.aPos);
      gl.vertexAttribPointer(glWireLocs.aPos, 3, gl.FLOAT, false, 0, 0);
      gl.disableVertexAttribArray(glLocs.aNorm);
      gl.drawArrays(gl.LINES, 0, glWireCount);
    }
  } else if (gl) {
    gl.viewport(0, 0, glCanvas.width, glCanvas.height);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  }

  ovCtx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ovCtx.clearRect(0, 0, w, h);

  // Axis reference near origin
  const o0 = projectToScreen(vp, [0, 0, 0], w, h);
  if (o0) {
    const ox = projectToScreen(vp, [400, 0, 0], w, h);
    const oy = projectToScreen(vp, [0, 400, 0], w, h);
    const oz = projectToScreen(vp, [0, 0, 400], w, h);
    ovCtx.font = "10px monospace";
    if (ox) { drawArrow(ovCtx, o0, ox, "#e05d5d", 1); ovCtx.fillStyle = "#e05d5d"; ovCtx.fillText("+X", ox[0]+2, ox[1]); }
    if (oy) { drawArrow(ovCtx, o0, oy, "#38c172", 1); ovCtx.fillStyle = "#38c172"; ovCtx.fillText("-Y(up)", oy[0]+2, oy[1]); }
    if (oz) { drawArrow(ovCtx, o0, oz, "#4c8dff", 1); ovCtx.fillStyle = "#4c8dff"; ovCtx.fillText("+Z", oz[0]+2, oz[1]); }
  }

  // Goal box
  const gb = state.mission.objective && state.mission.objective.goal_box;
  if (gb) {
    drawGoalBox(ovCtx, vp, w, h, gb, state.selected && state.selected.kind === "goal");
  }

  // Dragging goal preview
  if (state.drag && state.drag.mode === "goal" && state.drag.curAc1) {
    const a = state.drag.startAc1, b = state.drag.curAc1;
    const minY = Math.min(a[1], b[1]) - 400;
    const maxYVal = Math.max(a[1], b[1]) + 40;
    drawGoalBox(ovCtx, vp, w, h, {
      min: [Math.min(a[0], b[0]), minY, Math.min(a[2], b[2])],
      max: [Math.max(a[0], b[0]), maxYVal, Math.max(a[2], b[2])],
    }, true);
  }

  // Entities sorted far-to-near
  const markers = getMarkerScreenList(vp, w, h).sort((a, b) => b.z - a.z);
  ovCtx.font = "bold 10px monospace";
  for (const m of markers) {
    const isSel = state.selected && state.selected.kind === m.kind && state.selected.index === m.index;
    const rad = (m.data.yaw & 4095) * (Math.PI * 2 / 4096);
    // AC1 forward = (-sin(yaw), cos(yaw)) in (X, Z)
    const tipAc1 = [m.data.x - Math.sin(rad) * 320, m.data.y, m.data.z + Math.cos(rad) * 320];
    const tip = projectToScreen(vp, ac1ToViewer(tipAc1[0], tipAc1[1], tipAc1[2]), w, h);

    if (m.kind === "player") {
      if (tip) drawArrow(ovCtx, [m.sx, m.sy], tip, "#38c172", isSel ? 2.5 : 1.8);
      ovCtx.save();
      ovCtx.translate(m.sx, m.sy);
      ovCtx.rotate(Math.PI / 4);
      ovCtx.fillStyle = "#38c172";
      ovCtx.strokeStyle = isSel ? "#fff" : "#0b2416";
      ovCtx.lineWidth = isSel ? 2.5 : 1.5;
      const r = isSel ? 8 : 6.5;
      ovCtx.fillRect(-r, -r, r*2, r*2);
      ovCtx.strokeRect(-r, -r, r*2, r*2);
      ovCtx.restore();
      ovCtx.fillStyle = "#a8f5c7";
      ovCtx.fillText("P", m.sx + 10, m.sy + 3);
    } else if (m.kind === "custom") {
      if (tip) drawArrow(ovCtx, [m.sx, m.sy], tip, "#e05d5d", isSel ? 2.5 : 1.5);
      ovCtx.beginPath();
      ovCtx.arc(m.sx, m.sy, isSel ? 8 : 6.5, 0, Math.PI * 2);
      ovCtx.fillStyle = "#d94e4e";
      ovCtx.fill();
      ovCtx.lineWidth = isSel ? 2.5 : (m.data.target ? 2 : 1);
      ovCtx.strokeStyle = isSel ? "#fff" : (m.data.target ? "#ffd27a" : "#220b0b");
      ovCtx.stroke();
      ovCtx.fillStyle = "#fff";
      ovCtx.fillText(String(m.index + 1), m.sx + 9, m.sy + 3);
    } else {
      const ov = m.data.ov;
      const disabled = Boolean(state.mission.clear_vanilla_spawns) || Boolean(ov && ov.disabled);
      ovCtx.globalAlpha = disabled ? 0.35 : 0.9;
      if (tip) drawArrow(ovCtx, [m.sx, m.sy], tip, ov ? "#4c8dff" : "#e2a43b", 1.2);
      const r = isSel ? 6.5 : 5;
      ovCtx.fillStyle = disabled ? "#6e7682" : "#e2a43b";
      ovCtx.strokeStyle = isSel ? "#fff" : (ov ? "#4c8dff" : "#221a0a");
      ovCtx.lineWidth = isSel ? 2.2 : (ov ? 2 : 1);
      ovCtx.fillRect(m.sx - r, m.sy - r, r*2, r*2);
      ovCtx.strokeRect(m.sx - r, m.sy - r, r*2, r*2);
      ovCtx.fillStyle = disabled ? "#9aa3b0" : "#f5cf84";
      ovCtx.fillText(`S${m.index}`, m.sx + 7, m.sy + 3);
      ovCtx.globalAlpha = 1.0;
    }
  }

  // Hover point preview
  if (state.hoverAc1 && state.tool !== "select") {
    const hp = projectToScreen(vp, ac1ToViewer(state.hoverAc1[0], state.hoverAc1[1], state.hoverAc1[2]), w, h);
    if (hp) {
      ovCtx.strokeStyle = state.tool === "player" ? "#38c172" : (state.tool === "goal" ? "#3ac4d8" : "#ff8a8a");
      ovCtx.lineWidth = 1.5;
      ovCtx.beginPath();
      ovCtx.arc(hp[0], hp[1], 8, 0, Math.PI * 2);
      ovCtx.stroke();
    }
  }
}

function resetCamera() {
  if (!state.stage) return;
  const b = state.stage.bounds;
  const cx = (b.min[0] + b.max[0]) * 0.5;
  const cy = -(b.min[1] + b.max[1]) * 0.5;
  const cz = (b.min[2] + b.max[2]) * 0.5;
  const sx = Math.max(500, b.max[0] - b.min[0]);
  const sy = Math.max(500, b.max[1] - b.min[1]);
  const sz = Math.max(500, b.max[2] - b.min[2]);
  const diag = Math.hypot(sx, sy, sz);
  state.cam.target = [cx, cy, cz];
  state.cam.dist = Math.max(1500, diag * 0.85);
  state.cam.orthoScale = Math.max(2000, Math.max(sx, sz) * 1.15);
  state.cam.yaw = 0.7;
  state.cam.pitch = 0.65;
  render();
}

function focusSelected() {
  let pt = null;
  const s = state.selected;
  if (!s) return;
  if (s.kind === "player" && state.mission.player_spawn) {
    pt = ac1ToViewer(state.mission.player_spawn.x, state.mission.player_spawn.y, state.mission.player_spawn.z);
  } else if (s.kind === "custom" && state.mission.spawns[s.index]) {
    const sp = state.mission.spawns[s.index];
    pt = ac1ToViewer(sp.x, sp.y, sp.z);
  } else if (s.kind === "vanilla" && state.stage) {
    const vs = state.stage.vanilla_spawns.find(v => v.slot === s.index);
    if (vs) {
      const ov = getOverride(vs.slot);
      pt = ac1ToViewer(ov && ov.x !== undefined ? ov.x : vs.x, ov && ov.y !== undefined ? ov.y : vs.y, ov && ov.z !== undefined ? ov.z : vs.z);
    }
  } else if (s.kind === "goal" && state.mission.objective.goal_box) {
    const gb = state.mission.objective.goal_box;
    pt = ac1ToViewer((gb.min[0]+gb.max[0])*0.5, (gb.min[1]+gb.max[1])*0.5, (gb.min[2]+gb.max[2])*0.5);
  }
  if (pt) {
    state.cam.target = pt;
    render();
  }
}

// --- Outliner & Inspector UI ---
function refreshOutliner() {
  const core = document.getElementById("outliner-core");
  const ps = state.mission.player_spawn || { x: 0, y: 0, z: 0, yaw: 0 };
  let coreHtml = `<div class="outliner-item ${state.selected?.kind === "player" ? "selected" : ""}" data-sel="player:0">
    <span class="dot player"></span>
    <span class="oi-label">Player Spawn</span>
    <span class="oi-sub">${ps.x},${ps.y},${ps.z}</span>
  </div>`;
  const gb = state.mission.objective && state.mission.objective.goal_box;
  if (gb) {
    coreHtml += `<div class="outliner-item ${state.selected?.kind === "goal" ? "selected" : ""}" data-sel="goal:0">
      <span class="dot goal"></span>
      <span class="oi-label">Goal Box</span>
      <span class="oi-sub">${gb.min[0]}..${gb.max[0]}</span>
    </div>`;
  }
  core.innerHTML = coreHtml;

  const spawns = state.mission.spawns || [];
  document.getElementById("hdr-custom").textContent = `Custom Spawns (${spawns.length})`;
  const cEl = document.getElementById("outliner-custom");
  if (spawns.length === 0) {
    cEl.innerHTML = `<div class="hint" style="padding:2px 4px">No custom spawns. Use Place Enemy or + Add.</div>`;
  } else {
    cEl.innerHTML = spawns.map((sp, i) => {
      const sel = state.selected?.kind === "custom" && state.selected.index === i;
      return `<div class="outliner-item ${sel ? "selected" : ""}" data-sel="custom:${i}">
        <span class="dot ${sp.target ? "custom" : "custom-non-target"}"></span>
        <span class="oi-label">#${i+1} ${sp.template_slot ? "tmpl:"+sp.template_slot : "slot:"+(sp.slot||"auto")} def=${sp.def ?? "-"}</span>
        <span class="oi-sub">HP ${sp.hp ?? "-"}</span>
      </div>`;
    }).join("");
  }

  const vList = state.stage ? state.stage.vanilla_spawns : [];
  document.getElementById("hdr-vanilla").textContent = `Vanilla Spawns (${vList.length})`;
  const vEl = document.getElementById("outliner-vanilla");
  vEl.innerHTML = vList.map(vs => {
    const ov = getOverride(vs.slot);
    const disabled = Boolean(state.mission.clear_vanilla_spawns) || Boolean(ov && ov.disabled);
    const sel = state.selected?.kind === "vanilla" && state.selected.index === vs.slot;
    return `<div class="outliner-item ${sel ? "selected" : ""} ${disabled ? "dimmed" : ""}" data-sel="vanilla:${vs.slot}">
      <span class="dot ${ov ? "vanilla-ov" : "vanilla"}"></span>
      <span class="oi-label">S${vs.slot} def=${vs.def} HP=${vs.hp}</span>
      <span class="oi-sub">
        <button class="sm" data-act="clone-v:${vs.slot}" title="Clone to Custom Spawns">Clone</button>
        <button class="sm" data-act="toggle-v:${vs.slot}" title="Toggle disabled">${ov && ov.disabled ? "On" : "Off"}</button>
      </span>
    </div>`;
  }).join("");

  document.querySelectorAll("[data-sel]").forEach(el => {
    el.addEventListener("click", ev => {
      if (ev.target.dataset && ev.target.dataset.act) return;
      const [kind, idx] = el.dataset.sel.split(":");
      state.selected = { kind, index: Number(idx) };
      refreshOutliner();
      refreshInspector();
      updateStatusMid();
      render();
    });
  });
  document.querySelectorAll("[data-act]").forEach(btn => {
    btn.addEventListener("click", ev => {
      ev.stopPropagation();
      const [act, slotStr] = btn.dataset.act.split(":");
      const slot = Number(slotStr);
      const vs = state.stage && state.stage.vanilla_spawns.find(x => x.slot === slot);
      if (!vs) return;
      if (act === "clone-v") {
        cloneVanillaToCustom(vs);
      } else if (act === "toggle-v") {
        const ov = ensureOverride(slot);
        ov.disabled = !ov.disabled;
        refreshOutliner();
        refreshInspector();
        render();
      }
    });
  });
}

function updateStatusMid() {
  const s = state.selected;
  const el = document.getElementById("status-mid");
  if (!s) { el.textContent = ""; return; }
  if (s.kind === "player") el.textContent = "Selected: Player Spawn";
  else if (s.kind === "custom") el.textContent = `Selected: Custom Spawn #${s.index + 1}`;
  else if (s.kind === "vanilla") el.textContent = `Selected: Vanilla Slot ${s.index}`;
  else if (s.kind === "goal") el.textContent = "Selected: Goal Box";
}

function cloneVanillaToCustom(vs) {
  if (!state.mission.spawns) state.mission.spawns = [];
  state.mission.spawns.push({
    x: vs.x, y: vs.y, z: vs.z, yaw: vs.yaw,
    template_slot: vs.slot,
    def: vs.def,
    hp: vs.hp,
    bounty: vs.bounty,
    target: true,
    always_active: true,
  });
  state.selected = { kind: "custom", index: state.mission.spawns.length - 1 };
  refreshOutliner();
  refreshInspector();
  render();
  setStatus(`Cloned vanilla slot ${vs.slot}`, "badge-ok");
}

function refreshInspector() {
  renderEntityTab();
  renderMissionTab();
  renderBriefingTab();
  renderSaveTab();
  updateStatusMid();
}

function renderEntityTab() {
  const el = document.getElementById("tab-entity");
  const s = state.selected;
  if (!s) { el.innerHTML = `<div class="hint">Select an entity in the outliner or viewport.</div>`; return; }

  if (s.kind === "player") {
    const ps = state.mission.player_spawn || (state.mission.player_spawn = { x: 0, y: 0, z: 0, yaw: 0 });
    el.innerHTML = `
      <div class="section-title">Player Spawn (slot 0)</div>
      <div class="grid3">
        <label><span class="mini-label">AC1 X</span><input type="number" id="ent-x" value="${ps.x}"></label>
        <label><span class="mini-label">AC1 Y (-up)</span><input type="number" id="ent-y" value="${ps.y}"></label>
        <label><span class="mini-label">AC1 Z</span><input type="number" id="ent-z" value="${ps.z}"></label>
      </div>
      <div class="row">
        <label class="field">Yaw (0-4095)</label>
        <input type="number" id="ent-yaw" value="${ps.yaw}" min="0" max="4095">
      </div>
      <div class="row">
        <label class="field">Angle (<span id="ent-deg-lbl">${yawToDeg(ps.yaw)}</span> deg)</label>
        <input type="range" id="ent-deg" min="0" max="359" value="${yawToDeg(ps.yaw)}">
      </div>
      <div class="hint">AC1 coordinates: -Y is up. Forward vector is (-sin(yaw), cos(yaw)) in (X, Z).</div>
    `;
    bindXYZ(ps);
    return;
  }

  if (s.kind === "custom") {
    const sp = state.mission.spawns[s.index];
    if (!sp) { el.innerHTML = `<div class="hint">No custom spawn selected.</div>`; return; }
    const tmplOpts = [`<option value="">None</option>`].concat(
      (state.stage ? state.stage.vanilla_spawns : []).map(vs =>
        `<option value="${vs.slot}" ${sp.template_slot === vs.slot ? "selected" : ""}>Slot ${vs.slot} (def=${vs.def}, HP=${vs.hp})</option>`
      )
    ).join("");
    el.innerHTML = `
      <div class="section-title">Custom Spawn #${s.index + 1}</div>
      <div class="grid3">
        <label><span class="mini-label">AC1 X</span><input type="number" id="ent-x" value="${sp.x}"></label>
        <label><span class="mini-label">AC1 Y (-up)</span><input type="number" id="ent-y" value="${sp.y}"></label>
        <label><span class="mini-label">AC1 Z</span><input type="number" id="ent-z" value="${sp.z}"></label>
      </div>
      <div class="row">
        <label class="field">Yaw (0-4095)</label>
        <input type="number" id="ent-yaw" value="${sp.yaw}" min="0" max="4095">
      </div>
      <div class="row">
        <label class="field">Angle (<span id="ent-deg-lbl">${yawToDeg(sp.yaw)}</span> deg)</label>
        <input type="range" id="ent-deg" min="0" max="359" value="${yawToDeg(sp.yaw)}">
      </div>
      <div class="row"><label class="field">Template Slot</label><select id="sp-tmpl">${tmplOpts}</select></div>
      <div class="grid2">
        <label><span class="mini-label">Actor Def (-1 keep)</span><input type="number" id="sp-def" value="${sp.def ?? -1}"></label>
        <label><span class="mini-label">Forced Slot (-1 auto)</span><input type="number" id="sp-slot" value="${sp.slot ?? -1}"></label>
      </div>
      <div class="grid2">
        <label><span class="mini-label">HP (-1 keep)</span><input type="number" id="sp-hp" value="${sp.hp ?? -1}"></label>
        <label><span class="mini-label">Bounty (-1 keep)</span><input type="number" id="sp-bounty" value="${sp.bounty ?? -1}"></label>
      </div>
      <div class="row">
        <label class="inline"><input type="checkbox" id="sp-target" ${sp.target !== false ? "checked" : ""}> Objective Target</label>
        <label class="inline" style="margin-left:10px"><input type="checkbox" id="sp-always" ${sp.always_active !== false ? "checked" : ""}> Always Active</label>
      </div>
    `;
    bindXYZ(sp);
    el.querySelector("#sp-tmpl").onchange = e => {
      const v = e.target.value;
      if (v) sp.template_slot = Number(v); else delete sp.template_slot;
      refreshOutliner();
    };
    el.querySelector("#sp-def").onchange = e => { const v = Number(e.target.value); if (v >= 0) sp.def = v; else delete sp.def; refreshOutliner(); };
    el.querySelector("#sp-slot").onchange = e => { const v = Number(e.target.value); if (v >= 4) sp.slot = v; else delete sp.slot; refreshOutliner(); };
    el.querySelector("#sp-hp").onchange = e => { const v = Number(e.target.value); if (v > 0) sp.hp = v; else delete sp.hp; refreshOutliner(); };
    el.querySelector("#sp-bounty").onchange = e => { const v = Number(e.target.value); if (v >= 0) sp.bounty = v; else delete sp.bounty; };
    el.querySelector("#sp-target").onchange = e => { sp.target = e.target.checked; refreshOutliner(); render(); };
    el.querySelector("#sp-always").onchange = e => { sp.always_active = e.target.checked; };
    return;
  }

  if (s.kind === "vanilla") {
    const vs = state.stage && state.stage.vanilla_spawns.find(x => x.slot === s.index);
    if (!vs) { el.innerHTML = `<div class="hint">Vanilla slot not found on this stage.</div>`; return; }
    const ov = getOverride(vs.slot) || {};
    el.innerHTML = `
      <div class="section-title">Vanilla Slot ${vs.slot} <button id="ov-reset" class="sm">Reset Override</button></div>
      <div class="hint">Base: def=${vs.def}, HP=${vs.hp}, pos=(${vs.x}, ${vs.y}, ${vs.z}), yaw=${vs.yaw}</div>
      <div class="row">
        <button id="ov-clone" class="sm primary">Clone to Custom Spawn</button>
      </div>
      <div class="row">
        <label class="inline"><input type="checkbox" id="ov-disabled" ${ov.disabled ? "checked" : ""}> Disabled</label>
      </div>
      <div class="grid2">
        <label><span class="mini-label">Override HP</span><input type="number" id="ov-hp" placeholder="${vs.hp}" value="${ov.hp ?? ""}"></label>
        <label><span class="mini-label">HP Scale</span><input type="number" step="0.1" id="ov-hpscale" placeholder="1.0" value="${ov.hp_scale ?? ""}"></label>
      </div>
      <div class="grid2">
        <label><span class="mini-label">Bounty Override</span><input type="number" id="ov-bounty" placeholder="${vs.bounty}" value="${ov.bounty ?? ""}"></label>
        <label><span class="mini-label">Target</span>
          <select id="ov-target">
            <option value="">Default</option>
            <option value="1" ${ov.target === true ? "selected" : ""}>Mark target</option>
            <option value="0" ${ov.target === false ? "selected" : ""}>Not target</option>
          </select>
        </label>
      </div>
      <div class="grid3">
        <label><span class="mini-label">X</span><input type="number" id="ov-x" placeholder="${vs.x}" value="${ov.x ?? ""}"></label>
        <label><span class="mini-label">Y (-up)</span><input type="number" id="ov-y" placeholder="${vs.y}" value="${ov.y ?? ""}"></label>
        <label><span class="mini-label">Z</span><input type="number" id="ov-z" placeholder="${vs.z}" value="${ov.z ?? ""}"></label>
      </div>
      <div class="row">
        <label class="field">Yaw Override</label>
        <input type="number" id="ov-yaw" min="0" max="4095" placeholder="${vs.yaw}" value="${ov.yaw ?? ""}">
      </div>
      ${state.mission.clear_vanilla_spawns ? `<div class="hint badge-warn">clear_vanilla_spawns is enabled in Mission tab, so vanilla slots are disabled in-game.</div>` : ""}
    `;
    el.querySelector("#ov-clone").onclick = () => cloneVanillaToCustom(vs);
    el.querySelector("#ov-reset").onclick = () => { removeOverride(vs.slot); refreshOutliner(); refreshInspector(); render(); };
    const setOpt = (id, key, parseFn) => {
      el.querySelector(id).onchange = e => {
        const raw = e.target.value.trim();
        if (raw === "") {
          if (getOverride(vs.slot)) delete getOverride(vs.slot)[key];
        } else {
          ensureOverride(vs.slot)[key] = parseFn(raw);
        }
        refreshOutliner(); render();
      };
    };
    el.querySelector("#ov-disabled").onchange = e => {
      if (e.target.checked) ensureOverride(vs.slot).disabled = true;
      else if (getOverride(vs.slot)) delete getOverride(vs.slot).disabled;
      refreshOutliner(); render();
    };
    setOpt("#ov-hp", "hp", Number);
    setOpt("#ov-hpscale", "hp_scale", Number);
    setOpt("#ov-bounty", "bounty", Number);
    setOpt("#ov-x", "x", Number);
    setOpt("#ov-y", "y", Number);
    setOpt("#ov-z", "z", Number);
    setOpt("#ov-yaw", "yaw", v => Number(v) & 4095);
    setOpt("#ov-target", "target", v => v === "1");
    return;
  }

  if (s.kind === "goal") {
    const gb = state.mission.objective && state.mission.objective.goal_box;
    if (!gb) { el.innerHTML = `<div class="hint">No goal box. Use Set Goal Box tool and drag on stage.</div>`; return; }
    el.innerHTML = `
      <div class="section-title">Goal Box (AC1 coords) <button id="gb-del" class="sm danger">Remove</button></div>
      <div class="grid3">
        <label><span class="mini-label">Min X</span><input type="number" id="gb-min0" value="${gb.min[0]}"></label>
        <label><span class="mini-label">Min Y</span><input type="number" id="gb-min1" value="${gb.min[1]}"></label>
        <label><span class="mini-label">Min Z</span><input type="number" id="gb-min2" value="${gb.min[2]}"></label>
      </div>
      <div class="grid3">
        <label><span class="mini-label">Max X</span><input type="number" id="gb-max0" value="${gb.max[0]}"></label>
        <label><span class="mini-label">Max Y</span><input type="number" id="gb-max1" value="${gb.max[1]}"></label>
        <label><span class="mini-label">Max Z</span><input type="number" id="gb-max2" value="${gb.max[2]}"></label>
      </div>
    `;
    el.querySelector("#gb-del").onclick = () => {
      delete state.mission.objective.goal_box;
      state.selected = { kind: "player", index: 0 };
      refreshOutliner(); refreshInspector(); render();
    };
    for (let i = 0; i < 3; i++) {
      el.querySelector(`#gb-min${i}`).onchange = e => { gb.min[i] = Number(e.target.value); render(); refreshOutliner(); };
      el.querySelector(`#gb-max${i}`).onchange = e => { gb.max[i] = Number(e.target.value); render(); refreshOutliner(); };
    }
  }
}

function bindXYZ(obj) {
  const el = document.getElementById("tab-entity");
  el.querySelector("#ent-x").onchange = e => { obj.x = Math.round(Number(e.target.value) || 0); refreshOutliner(); render(); };
  el.querySelector("#ent-y").onchange = e => { obj.y = Math.round(Number(e.target.value) || 0); refreshOutliner(); render(); };
  el.querySelector("#ent-z").onchange = e => { obj.z = Math.round(Number(e.target.value) || 0); refreshOutliner(); render(); };
  const yawIn = el.querySelector("#ent-yaw");
  const degIn = el.querySelector("#ent-deg");
  const degLbl = el.querySelector("#ent-deg-lbl");
  yawIn.oninput = e => {
    obj.yaw = (Number(e.target.value) || 0) & 4095;
    const d = yawToDeg(obj.yaw);
    degIn.value = d; degLbl.textContent = d; render();
  };
  degIn.oninput = e => {
    const d = Number(e.target.value) || 0;
    obj.yaw = degToYaw(d);
    yawIn.value = obj.yaw; degLbl.textContent = d; render();
  };
}

function renderMissionTab() {
  const el = document.getElementById("tab-mission");
  const m = state.mission;
  const u = m.unlock || (m.unlock = { type: "always" });
  const o = m.objective || (m.objective = { type: "eliminate_targets" });
  const rm = m.reward_mail || null;
  const tLen = (m.title || "").length;
  el.innerHTML = `
    <div class="row"><label class="field">Mission ID</label><input type="text" id="m-id" value="${esc(m.id)}"></div>
    <div class="row"><label class="field">Title (<span id="m-tlen" class="${tLen > 27 ? "badge-warn" : ""}">${tLen}/27</span>)</label><input type="text" id="m-title" value="${esc(m.title)}"></div>
    <div class="row"><label class="field">Client</label><input type="text" id="m-client" value="${esc(m.client || "")}"></div>
    <div class="grid2">
      <label><span class="mini-label">Advance (C)</span><input type="number" id="m-adv" value="${m.advance || 0}"></label>
      <label><span class="mini-label">Reward (C)</span><input type="number" id="m-rew" value="${m.reward || 0}"></label>
    </div>
    <div class="grid2">
      <label><span class="mini-label">Rank Points</span><input type="number" id="m-rank" value="${m.rank_points || 0}"></label>
      <label><span class="mini-label">Music (-1 def)</span><input type="number" id="m-music" value="${m.music ?? -1}"></label>
    </div>
    <div class="row"><label class="inline"><input type="checkbox" id="m-rep" ${m.repeatable !== false ? "checked" : ""}> Repeatable</label></div>
    <div class="row"><label class="inline"><input type="checkbox" id="m-clearv" ${m.clear_vanilla_spawns ? "checked" : ""}> Clear Vanilla Spawns</label></div>
    <div class="row"><label class="inline"><input type="checkbox" id="m-skipc" ${m.skip_intro_carrier !== false ? "checked" : ""}> Skip Intro Carrier</label></div>
    <div class="section-title" style="margin-top:8px">Unlock</div>
    <div class="row"><label class="field">Rule</label>
      <select id="m-utype">
        <option value="always" ${u.type==="always"?"selected":""}>Always available</option>
        <option value="after_mission" ${u.type==="after_mission"?"selected":""}>After vanilla mission</option>
        <option value="after_custom_mission" ${u.type==="after_custom_mission"?"selected":""}>After custom mission</option>
        <option value="final_complete" ${u.type==="final_complete"?"selected":""}>After final mission</option>
        <option value="sorties" ${u.type==="sorties"?"selected":""}>After N sorties</option>
      </select>
    </div>
    ${u.type==="after_mission" ? `<div class="row"><label class="field">Vanilla ID</label><input type="number" id="m-umission" value="${u.mission ?? 0}"></div>` : ""}
    ${u.type==="after_custom_mission" ? `<div class="row"><label class="field">Mission Key</label><input type="text" id="m-ukey" value="${esc(u.mission_key || "")}"></div>` : ""}
    ${u.type==="sorties" ? `<div class="row"><label class="field">Sorties</label><input type="number" id="m-usorties" value="${u.sorties ?? 1}"></div>` : ""}
    <div class="section-title" style="margin-top:8px">Objective</div>
    <div class="row"><label class="field">Type</label>
      <select id="m-otype">
        <option value="vanilla" ${o.type==="vanilla"?"selected":""}>vanilla</option>
        <option value="eliminate_targets" ${o.type==="eliminate_targets"?"selected":""}>eliminate_targets</option>
        <option value="eliminate_all" ${o.type==="eliminate_all"?"selected":""}>eliminate_all</option>
        <option value="survive" ${o.type==="survive"?"selected":""}>survive</option>
        <option value="reach_goal" ${o.type==="reach_goal"?"selected":""}>reach_goal</option>
      </select>
    </div>
    <div class="row"><label class="field">Time Limit (s)</label><input type="number" id="m-time" value="${o.time_limit_sec || 0}"></div>
    <div class="row"><label class="inline"><input type="checkbox" id="m-reqt" ${o.require_targets_cleared ? "checked" : ""}> Require Targets Cleared (reach_goal)</label></div>
    <div class="section-title" style="margin-top:8px">Rewards (Optional)</div>
    <div class="row"><label class="field">Reward Part</label><input type="text" id="m-rpart" placeholder="mod:part_id" value="${esc(m.reward_part || "")}"></div>
    <div class="row"><label class="field">Mail ID</label><input type="text" id="m-rmid" value="${esc(rm ? rm.id || "" : "")}"></div>
    <div class="row"><label class="field">Mail Subject</label><input type="text" id="m-rmsubj" value="${esc(rm ? rm.subject || "" : "")}"></div>
    <label><span class="mini-label">Mail Body</span><textarea id="m-rmbody" rows="3">${esc(rm ? rm.body || "" : "")}</textarea></label>
  `;
  el.querySelector("#m-id").onchange = e => { m.id = e.target.value.trim(); };
  el.querySelector("#m-title").oninput = e => {
    m.title = e.target.value;
    const tl = el.querySelector("#m-tlen");
    tl.textContent = `${m.title.length}/27`;
    tl.className = m.title.length > 27 ? "badge-warn" : "";
  };
  el.querySelector("#m-client").onchange = e => { m.client = e.target.value; };
  el.querySelector("#m-adv").onchange = e => { m.advance = Number(e.target.value) || 0; };
  el.querySelector("#m-rew").onchange = e => { m.reward = Number(e.target.value) || 0; };
  el.querySelector("#m-rank").onchange = e => { m.rank_points = Number(e.target.value) || 0; };
  el.querySelector("#m-music").onchange = e => { const v = Number(e.target.value); if (v >= 0) m.music = v; else delete m.music; };
  el.querySelector("#m-rep").onchange = e => { m.repeatable = e.target.checked; };
  el.querySelector("#m-clearv").onchange = e => { m.clear_vanilla_spawns = e.target.checked; refreshOutliner(); render(); };
  el.querySelector("#m-skipc").onchange = e => { m.skip_intro_carrier = e.target.checked; };
  el.querySelector("#m-utype").onchange = e => { m.unlock = { type: e.target.value }; renderMissionTab(); };
  const um = el.querySelector("#m-umission"); if (um) um.onchange = e => { m.unlock.mission = Number(e.target.value) || 0; };
  const uk = el.querySelector("#m-ukey"); if (uk) uk.onchange = e => { m.unlock.mission_key = e.target.value.trim(); };
  const us = el.querySelector("#m-usorties"); if (us) us.onchange = e => { m.unlock.sorties = Number(e.target.value) || 1; };
  el.querySelector("#m-otype").onchange = e => { m.objective.type = e.target.value; };
  el.querySelector("#m-time").onchange = e => { const v = Number(e.target.value) || 0; if (v > 0) m.objective.time_limit_sec = v; else delete m.objective.time_limit_sec; };
  el.querySelector("#m-reqt").onchange = e => { if (e.target.checked) m.objective.require_targets_cleared = true; else delete m.objective.require_targets_cleared; };
  el.querySelector("#m-rpart").onchange = e => { const v = e.target.value.trim(); if (v) m.reward_part = v; else delete m.reward_part; };
  const syncMail = () => {
    const id = el.querySelector("#m-rmid").value.trim();
    const subject = el.querySelector("#m-rmsubj").value;
    const body = el.querySelector("#m-rmbody").value;
    if (id) m.reward_mail = { id, subject: subject || m.title, header: subject || m.title, body };
    else delete m.reward_mail;
  };
  el.querySelector("#m-rmid").onchange = syncMail;
  el.querySelector("#m-rmsubj").onchange = syncMail;
  el.querySelector("#m-rmbody").onchange = syncMail;
}

function renderBriefingTab() {
  const el = document.getElementById("tab-briefing");
  if (!Array.isArray(state.mission.briefing)) state.mission.briefing = [];
  const pages = state.mission.briefing;
  el.innerHTML = `
    <div class="section-title">Briefing Pages (${pages.length}) <button id="br-add" class="sm">+ Page</button></div>
    <div id="br-list">${pages.map((txt, i) => {
      const bl = byteLen(txt);
      return `<div class="page-card">
        <div class="row" style="justify-content:space-between">
          <strong>Page ${i+1} <span id="br-len-${i}" class="${bl > 254 ? "badge-err" : "oi-sub"}">(${bl} / 254 bytes)</span></strong>
          <span>
            <button class="sm" data-br="up:${i}" ${i===0?"disabled":""}>Up</button>
            <button class="sm" data-br="dn:${i}" ${i===pages.length-1?"disabled":""}>Dn</button>
            <button class="sm danger" data-br="del:${i}">Del</button>
          </span>
        </div>
        <textarea rows="5" data-bri="${i}">${esc(txt)}</textarea>
      </div>`;
    }).join("")}</div>
    <div class="hint">Each AC1 briefing page fits 254 bytes after formatting. Use Enter for line breaks.</div>
  `;
  el.querySelector("#br-add").onclick = () => {
    if (pages.length < 8) pages.push("");
    renderBriefingTab();
  };
  el.querySelectorAll("[data-bri]").forEach(ta => {
    ta.oninput = e => {
      const i = Number(ta.dataset.bri);
      pages[i] = e.target.value;
      const bl = byteLen(pages[i]);
      const sp = el.querySelector(`#br-len-${i}`);
      sp.textContent = `(${bl} / 254 bytes)`;
      sp.className = bl > 254 ? "badge-err" : "oi-sub";
    };
  });
  el.querySelectorAll("[data-br]").forEach(btn => {
    btn.onclick = () => {
      const [act, idxStr] = btn.dataset.br.split(":");
      const i = Number(idxStr);
      if (act === "del") pages.splice(i, 1);
      else if (act === "up" && i > 0) [pages[i-1], pages[i]] = [pages[i], pages[i-1]];
      else if (act === "dn" && i < pages.length - 1) [pages[i+1], pages[i]] = [pages[i], pages[i+1]];
      renderBriefingTab();
    };
  });
}

function renderSaveTab() {
  const el = document.getElementById("tab-save");
  const mm = state.modMeta;
  el.innerHTML = `
    <div class="section-title">Mod Output</div>
    <div class="row"><label class="field">Mod ID</label><input type="text" id="sv-modid" value="${esc(mm.mod_id)}"></div>
    <div class="row"><label class="field">Mod Name</label><input type="text" id="sv-modname" value="${esc(mm.mod_name)}"></div>
    <div class="row"><label class="field">Author</label><input type="text" id="sv-author" value="${esc(mm.mod_author)}"></div>
    <label><span class="mini-label">Description</span><textarea id="sv-desc" rows="2">${esc(mm.mod_description)}</textarea></label>
    <div class="row" style="margin-top:6px"><label class="inline"><input type="checkbox" id="sv-owm" ${mm.overwrite_manifest ? "checked" : ""}> Overwrite existing mod.json</label></div>
    <div class="row" style="margin-top:8px"><button id="sv-disk" class="primary" style="width:100%">Save Mod to Disk</button></div>
    <div class="row"><button id="sv-json" style="width:100%">Download Mission JSON</button></div>
    <div class="section-title" style="margin-top:12px">TrenchBroom Export</div>
    <div class="row"><label class="field">Coord Scale</label><input type="number" step="0.5" id="sv-scale" value="4.0"></div>
    <div class="row"><label class="inline"><input type="checkbox" id="sv-preview" checked> Include ac1_stage_preview</label></div>
    <div class="row"><label class="inline"><input type="checkbox" id="sv-savemap" checked> Also save to mod maps/</label></div>
    <div class="row"><button id="sv-map" style="width:100%">Export TrenchBroom .map</button></div>
    <div id="sv-log" class="hint" style="margin-top:8px;word-break:break-all"></div>
  `;
  el.querySelector("#sv-modid").onchange = e => { mm.mod_id = e.target.value.trim(); };
  el.querySelector("#sv-modname").onchange = e => { mm.mod_name = e.target.value; };
  el.querySelector("#sv-author").onchange = e => { mm.mod_author = e.target.value; };
  el.querySelector("#sv-desc").onchange = e => { mm.mod_description = e.target.value; };
  el.querySelector("#sv-owm").onchange = e => { mm.overwrite_manifest = e.target.checked; };

  el.querySelector("#sv-disk").onclick = async () => {
    const log = el.querySelector("#sv-log");
    try {
      const res = await fetch("/api/save", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ ...mm, mission: state.mission }),
      });
      const data = await res.json();
      if (!res.ok) throw new Error(data.error || "Save failed");
      log.textContent = `Saved: ${data.mission_path}`;
      log.className = "hint badge-ok";
      setStatus("Saved mod to disk", "badge-ok");
      await loadModList();
    } catch (err) {
      log.textContent = err.message;
      log.className = "hint badge-err";
      setStatus(err.message, "badge-err");
    }
  };
  el.querySelector("#sv-json").onclick = () => {
    downloadText(`${state.mission.id || "mission"}.json`, JSON.stringify(state.mission, null, 2) + "\n", "application/json");
  };
  el.querySelector("#sv-map").onclick = async () => {
    const log = el.querySelector("#sv-log");
    try {
      const saveMod = el.querySelector("#sv-savemap").checked ? mm.mod_id : "";
      const res = await fetch("/api/export-map", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          mission: state.mission,
          scale: Number(el.querySelector("#sv-scale").value) || 4.0,
          include_stage_preview: el.querySelector("#sv-preview").checked,
          save_mod_id: saveMod,
        }),
      });
      const data = await res.json();
      if (!res.ok) throw new Error(data.error || "Export failed");
      downloadText(`${state.mission.id || "mission"}.map`, data.map_text, "text/plain");
      log.textContent = data.saved_path ? `Exported & saved: ${data.saved_path}` : "Downloaded .map file";
      log.className = "hint badge-ok";
      setStatus("Exported TrenchBroom .map", "badge-ok");
    } catch (err) {
      log.textContent = err.message;
      log.className = "hint badge-err";
      setStatus(err.message, "badge-err");
    }
  };
}

function downloadText(name, text, mime) {
  const blob = new Blob([text], { type: mime });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url; a.download = name; a.click();
  URL.revokeObjectURL(url);
}

// --- API loading ---
async function loadStage(id, resetCamAndPlayer = false) {
  setStatus(`Loading stage ${id}...`);
  const res = await fetch(`/api/stage/${id}`);
  if (!res.ok) {
    const d = await res.json();
    setStatus(d.error || "Stage load failed", "badge-err");
    return;
  }
  const stage = await res.json();
  state.stage = stage;
  uploadStageGeometry(stage);
  document.getElementById("sel-stage").value = String(id);
  document.getElementById("status-left").textContent = `Stage ${id}: ${stage.name} | ${stage.face_count} faces (${state.triCount} tris)`;
  if (resetCamAndPlayer) {
    state.mission.player_spawn = { ...stage.player_spawn };
    resetCamera();
  } else if (state.cam.dist === 8000) {
    resetCamera();
  }
  state.yCutRatio = 1.0;
  document.getElementById("rng-ycut").value = "100";
  document.getElementById("lbl-ycut").textContent = "off";
  refreshOutliner();
  refreshInspector();
  render();
  setStatus("Ready");
}

async function loadModList() {
  const res = await fetch("/api/mods");
  if (!res.ok) return;
  const data = await res.json();
  state.mods = data.missions || [];
  const sel = document.getElementById("sel-mod-mission");
  sel.innerHTML = `<option value="">Load existing mission...</option>` +
    state.mods.map(it =>
      `<option value="${esc(it.path)}">[${esc(it.mod_id)}] ${esc(it.title)} (S${it.base_mission})</option>`
    ).join("");
}

async function loadMissionFile(path) {
  const res = await fetch(`/api/mission?path=${encodeURIComponent(path)}`);
  const data = await res.json();
  if (!res.ok) { setStatus(data.error || "Load failed", "badge-err"); return; }
  state.mission = data.mission;
  if (!Array.isArray(state.mission.spawns)) state.mission.spawns = [];
  if (!Array.isArray(state.mission.overrides)) state.mission.overrides = [];
  if (!state.mission.objective) state.mission.objective = { type: "eliminate_targets" };
  state.modMeta = {
    mod_id: data.mod_id || "custom_remix",
    mod_name: data.mod_name || data.mod_id || "Custom Remix",
    mod_author: data.mod_author || "",
    mod_description: data.mod_description || "",
    overwrite_manifest: false,
  };
  await loadStage(Number(state.mission.base_mission ?? 2), false);
  resetCamera();
  state.selected = { kind: "player", index: 0 };
  refreshOutliner();
  refreshInspector();
  render();
  setStatus(`Loaded ${data.mission.id}`, "badge-ok");
}

// --- Viewport Pointer Events ---
function getPointer(ev) {
  const r = ovCanvas.getBoundingClientRect();
  return { x: ev.clientX - r.left, y: ev.clientY - r.top, w: r.width, h: r.height };
}

ovCanvas.addEventListener("contextmenu", e => e.preventDefault());

ovCanvas.addEventListener("pointerdown", ev => {
  const p = getPointer(ev);
  const { vp } = getCameraMatrices(p.w, p.h);
  const ray = screenToRay(vp, p.x, p.y, p.w, p.h);
  ovCanvas.setPointerCapture(ev.pointerId);

  // Orbit / Pan controls
  if (ev.button === 1 || (ev.button === 2 && ev.shiftKey)) {
    state.drag = { mode: "pan", sx: p.x, sy: p.y, startTarget: [...state.cam.target] };
    return;
  }
  if (ev.button === 2) {
    state.drag = { mode: state.viewMode === "2d" ? "pan" : "orbit", sx: p.x, sy: p.y, startYaw: state.cam.yaw, startPitch: state.cam.pitch, startTarget: [...state.cam.target] };
    return;
  }
  if (ev.button !== 0) return;

  if (state.tool === "enemy" || state.tool === "player") {
    const hit = raycastStage(ray) || rayPlaneY(ray, state.mission.player_spawn ? state.mission.player_spawn.y : 0);
    if (hit) {
      if (state.tool === "player") {
        state.mission.player_spawn = { x: hit[0], y: hit[1], z: hit[2], yaw: state.mission.player_spawn ? state.mission.player_spawn.yaw : 0 };
        state.selected = { kind: "player", index: 0 };
      } else {
        const tmpl = state.stage && state.stage.vanilla_spawns.length ? state.stage.vanilla_spawns[0] : null;
        state.mission.spawns.push({
          x: hit[0], y: hit[1], z: hit[2], yaw: 0,
          template_slot: tmpl ? tmpl.slot : undefined,
          def: tmpl ? tmpl.def : 1,
          hp: tmpl ? tmpl.hp : 1600,
          bounty: tmpl ? tmpl.bounty : 1600,
          target: true,
          always_active: true,
        });
        state.selected = { kind: "custom", index: state.mission.spawns.length - 1 };
      }
      refreshOutliner(); refreshInspector(); render();
    }
    return;
  }

  if (state.tool === "goal") {
    const hit = raycastStage(ray) || rayPlaneY(ray, state.mission.player_spawn ? state.mission.player_spawn.y : 0);
    if (hit) {
      state.drag = { mode: "goal", startAc1: hit, curAc1: hit };
    }
    return;
  }

  // Select / drag markers
  const markers = getMarkerScreenList(vp, p.w, p.h);
  let best = null, bestD = 14;
  for (const m of markers) {
    const d = Math.hypot(m.sx - p.x, m.sy - p.y);
    if (d < bestD) { bestD = d; best = m; }
  }
  if (best) {
    state.selected = { kind: best.kind, index: best.index };
    refreshOutliner(); refreshInspector(); render();
    if (best.kind === "player" || best.kind === "custom") {
      const obj = best.kind === "player" ? state.mission.player_spawn : state.mission.spawns[best.index];
      state.drag = { mode: "move", obj, sx: p.x, sy: p.y, startY: obj.y };
    }
    return;
  }

  // Left-drag empty space orbits (3D) or pans (2D)
  state.drag = { mode: state.viewMode === "2d" ? "pan" : "orbit", sx: p.x, sy: p.y, startYaw: state.cam.yaw, startPitch: state.cam.pitch, startTarget: [...state.cam.target] };
});

ovCanvas.addEventListener("pointermove", ev => {
  const p = getPointer(ev);
  const { vp } = getCameraMatrices(p.w, p.h);
  const ray = screenToRay(vp, p.x, p.y, p.w, p.h);

  if (state.drag) {
    const d = state.drag;
    if (d.mode === "orbit") {
      state.cam.yaw = d.startYaw - (p.x - d.sx) * 0.008;
      state.cam.pitch = clamp(d.startPitch + (p.y - d.sy) * 0.008, -1.5, 1.5);
      render();
      return;
    }
    if (d.mode === "pan") {
      const dx = p.x - d.sx, dy = p.y - d.sy;
      if (state.viewMode === "2d") {
        const scale = state.cam.orthoScale / Math.max(p.h, 1);
        state.cam.target = [d.startTarget[0] - dx * scale, d.startTarget[1], d.startTarget[2] - dy * scale];
      } else {
        const scale = state.cam.dist * 0.0014;
        const rx = Math.cos(state.cam.yaw), rz = -Math.sin(state.cam.yaw);
        const fx = -Math.sin(state.cam.yaw), fz = -Math.cos(state.cam.yaw);
        state.cam.target = [
          d.startTarget[0] - dx * scale * rx + dy * scale * fx,
          d.startTarget[1],
          d.startTarget[2] - dx * scale * rz + dy * scale * fz,
        ];
      }
      render();
      return;
    }
    if (d.mode === "move") {
      if (ev.shiftKey) {
        // Vertical adjustment: drag up makes AC1 Y more negative (-Y is up)
        d.obj.y = Math.round(d.startY + (p.y - d.sy) * 8);
      } else {
        const hit = rayPlaneY(ray, d.obj.y);
        if (hit) { d.obj.x = hit[0]; d.obj.z = hit[2]; }
      }
      renderEntityTab();
      refreshOutliner();
      render();
      return;
    }
    if (d.mode === "goal") {
      const hit = raycastStage(ray) || rayPlaneY(ray, d.startAc1[1]);
      if (hit) d.curAc1 = hit;
      render();
      return;
    }
  }

  // Hover raycast
  if (state.tool !== "select") {
    state.hoverAc1 = raycastStage(ray) || null;
    if (state.hoverAc1) {
      document.getElementById("status-right").textContent = `Cursor AC1: (${state.hoverAc1[0]}, ${state.hoverAc1[1]}, ${state.hoverAc1[2]})`;
    }
    render();
  }
});

ovCanvas.addEventListener("pointerup", () => {
  if (state.drag && state.drag.mode === "goal" && state.drag.curAc1) {
    const a = state.drag.startAc1, b = state.drag.curAc1;
    state.mission.objective.goal_box = {
      min: [Math.min(a[0], b[0]) - 64, Math.min(a[1], b[1]) - 400, Math.min(a[2], b[2]) - 64],
      max: [Math.max(a[0], b[0]) + 64, Math.max(a[1], b[1]) + 40, Math.max(a[2], b[2]) + 64],
    };
    state.selected = { kind: "goal", index: 0 };
    refreshOutliner(); refreshInspector();
  }
  state.drag = null;
  render();
});

ovCanvas.addEventListener("wheel", ev => {
  ev.preventDefault();
  const f = ev.deltaY > 0 ? 1.12 : 0.89;
  if (state.viewMode === "2d") state.cam.orthoScale = clamp(state.cam.orthoScale * f, 400, 100000);
  else state.cam.dist = clamp(state.cam.dist * f, 200, 120000);
  render();
}, { passive: false });

// --- Toolbar & Tabs wiring ---
function setTool(t) {
  state.tool = t;
  ["select", "enemy", "player", "goal"].forEach(id => {
    document.getElementById(`tool-${id}`).classList.toggle("active", id === t);
  });
  ovCanvas.style.cursor = t === "select" ? "default" : "crosshair";
  render();
}
document.getElementById("tool-select").onclick = () => setTool("select");
document.getElementById("tool-enemy").onclick = () => setTool("enemy");
document.getElementById("tool-player").onclick = () => setTool("player");
document.getElementById("tool-goal").onclick = () => setTool("goal");

document.getElementById("view-3d").onclick = () => {
  state.viewMode = "3d";
  document.getElementById("view-3d").classList.add("active");
  document.getElementById("view-2d").classList.remove("active");
  render();
};
document.getElementById("view-2d").onclick = () => {
  state.viewMode = "2d";
  document.getElementById("view-2d").classList.add("active");
  document.getElementById("view-3d").classList.remove("active");
  render();
};
document.getElementById("chk-wire").onchange = e => { state.wireframe = e.target.checked; render(); };
document.getElementById("chk-vanilla").onchange = e => { state.showVanilla = e.target.checked; render(); };
document.getElementById("rng-ycut").oninput = e => {
  const v = Number(e.target.value);
  state.yCutRatio = v / 100;
  document.getElementById("lbl-ycut").textContent = v >= 100 ? "off" : `${v}%`;
  render();
};
document.getElementById("btn-reset-view").onclick = resetCamera;
document.getElementById("btn-focus").onclick = focusSelected;

document.querySelectorAll("#tabs button").forEach(btn => {
  btn.onclick = () => {
    state.activeTab = btn.dataset.tab;
    document.querySelectorAll("#tabs button").forEach(b => b.classList.toggle("active", b === btn));
    ["entity", "mission", "briefing", "save"].forEach(t => {
      document.getElementById(`tab-${t}`).style.display = t === state.activeTab ? "block" : "none";
    });
  };
});

document.getElementById("sel-stage").onchange = e => {
  const id = Number(e.target.value);
  state.mission.base_mission = id;
  loadStage(id, false);
};
document.getElementById("sel-mod-mission").onchange = e => {
  if (e.target.value) loadMissionFile(e.target.value);
};
document.getElementById("btn-new").onclick = () => {
  const id = Number(document.getElementById("sel-stage").value || 2);
  state.mission = defaultMission(id);
  state.modMeta = { mod_id: `mission_${id}_remix`, mod_name: `Mission ${id} Remix`, mod_author: "", mod_description: "", overwrite_manifest: false };
  if (state.stage) state.mission.player_spawn = { ...state.stage.player_spawn };
  state.selected = { kind: "player", index: 0 };
  refreshOutliner(); refreshInspector(); render();
};

document.getElementById("btn-add-spawn").onclick = () => {
  const ps = state.mission.player_spawn || { x: 0, y: 0, z: 0 };
  const tmpl = state.stage && state.stage.vanilla_spawns.length ? state.stage.vanilla_spawns[0] : null;
  state.mission.spawns.push({
    x: ps.x, y: ps.y, z: ps.z + 400, yaw: 0,
    template_slot: tmpl ? tmpl.slot : undefined,
    def: tmpl ? tmpl.def : 1,
    hp: tmpl ? tmpl.hp : 1600,
    bounty: tmpl ? tmpl.bounty : 1600,
    target: true,
    always_active: true,
  });
  state.selected = { kind: "custom", index: state.mission.spawns.length - 1 };
  refreshOutliner(); refreshInspector(); render();
};
document.getElementById("btn-clone-spawn").onclick = () => {
  const s = state.selected;
  if (s && s.kind === "custom" && state.mission.spawns[s.index]) {
    const copy = { ...state.mission.spawns[s.index] };
    copy.x += 120;
    state.mission.spawns.push(copy);
    state.selected = { kind: "custom", index: state.mission.spawns.length - 1 };
    refreshOutliner(); refreshInspector(); render();
  } else if (s && s.kind === "vanilla" && state.stage) {
    const vs = state.stage.vanilla_spawns.find(x => x.slot === s.index);
    if (vs) cloneVanillaToCustom(vs);
  }
};
document.getElementById("btn-del-spawn").onclick = () => {
  const s = state.selected;
  if (s && s.kind === "custom") {
    state.mission.spawns.splice(s.index, 1);
    state.selected = state.mission.spawns.length ? { kind: "custom", index: Math.max(0, s.index - 1) } : { kind: "player", index: 0 };
    refreshOutliner(); refreshInspector(); render();
  }
};

window.addEventListener("keydown", e => {
  if (["INPUT", "TEXTAREA", "SELECT"].includes(document.activeElement.tagName)) return;
  if (e.key === "1") setTool("select");
  else if (e.key === "2") setTool("enemy");
  else if (e.key === "3") setTool("player");
  else if (e.key === "4") setTool("goal");
  else if (e.key.toLowerCase() === "r") resetCamera();
  else if (e.key.toLowerCase() === "f") focusSelected();
});
window.addEventListener("resize", render);

// --- Boot ---
(async function boot() {
  initGL();
  const sRes = await fetch("/api/stages");
  const sData = await sRes.json();
  state.stages = sData.stages || [];
  const sel = document.getElementById("sel-stage");
  sel.innerHTML = state.stages.map(st => `<option value="${st.id}">${st.id} - ${esc(st.name)}</option>`).join("");
  await loadModList();
  const initialId = state.stages.find(st => st.id === 2) ? 2 : (state.stages[0] ? state.stages[0].id : 2);
  state.mission.base_mission = initialId;
  await loadStage(initialId, true);
})();
</script>
</body>
</html>
"""


def main() -> int:
    ap = argparse.ArgumentParser(description="Standalone offline WebGL mission remix editor for AC1.")
    ap.add_argument("--assets", type=Path, default=REPO_ROOT / "assets" / "ac1", help="Path to extracted assets/ac1")
    ap.add_argument("--mods-dir", type=Path, default=REPO_ROOT / "examples" / "mods", help="Primary writable mods directory")
    ap.add_argument("--host", type=str, default="127.0.0.1", help="Bind host (default: 127.0.0.1)")
    ap.add_argument("--port", type=int, default=8765, help="Bind port (default: 8765, 0 = ephemeral)")
    ap.add_argument("--no-browser", action="store_true", help="Do not open a web browser automatically")
    args = ap.parse_args()

    extra_roots = [REPO_ROOT / "examples" / "mods"]
    server = create_server(args.assets, args.mods_dir, host=args.host, port=args.port, extra_mod_roots=extra_roots)
    host, port = server.server_address[0], server.server_address[1]
    url = f"http://{host}:{port}/"
    print(f"[mission_editor] serving {url}")
    print(f"[mission_editor] assets:   {args.assets.resolve()}")
    print(f"[mission_editor] mods dir: {args.mods_dir.resolve()}")
    if not args.no_browser:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n[mission_editor] stopping")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
