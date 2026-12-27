use std::fs;
use std::path::Path;

use super::model::SpawnPose;

/// Matches `k_valid_vanilla_missions[]` in `games/ac1/src/main/ac1_missions.c`.
pub const VANILLA_MISSIONS: &[(u8, &str)] = &[
    (0, "Raven Test"),
    (1, "Guard Warehouse"),
    (2, "Guard Post (MTs & Turrets)"),
    (3, "Destroy Base"),
    (4, "Exterminate Organisms"),
    (5, "Destroy Gun Emplacements"),
    (6, "Escort Freight Train"),
    (7, "Stop the Bomber"),
    (8, "Guard Freight Train"),
    (9, "Destroy Generator"),
    (10, "Guard Factory Entrance"),
    (11, "Attack Urban Base"),
    (12, "Eliminate Strikers"),
    (13, "Retake Air Cleaner"),
    (14, "Secret Factory Recon"),
    (15, "Stop Gas Exposure"),
    (17, "Destroy Security System"),
    (18, "Protect Transport Craft"),
    (19, "Clear Out Underground"),
    (20, "Attack Missile Silo"),
    (21, "Destroy Fuel Depot"),
    (22, "Guard Research Facility"),
    (23, "Destroy Weapon Factory"),
    (24, "Destroy Chemical Truck"),
    (25, "Eliminate Intruders"),
    (26, "Defend Dam"),
    (27, "Remove Gun Emplacements"),
    (28, "Destroy Unknowns"),
    (30, "Guard Factory (2)"),
    (31, "Destroy Prototype"),
    (32, "Attack Power Plant"),
    (33, "Guard Power Plant"),
    (34, "Eliminate Intruders (2)"),
    (35, "Destroy Air Cleaner"),
    (36, "Eliminate Strikers (2)"),
    (37, "Rescue Stranded Craft"),
    (38, "Destroy Floating Mines"),
    (40, "Secret Factory Recon (2)"),
    (41, "Attack Cargo Ship"),
    (42, "Destroy Chemical Plant"),
    (43, "Defend Factory"),
    (44, "Destroy Satellite"),
    (45, "Eliminate Nine-Ball"),
    (46, "Destroy Floating Mines (2)"),
    (47, "Final Mission (Chrome)"),
    (48, "Destroy Floating Mines (Final)"),
    (49, "Final Mission (Murakumo)"),
    (60, "Arena / Special 0x3C"),
    (70, "Opening Mission (0x46)"),
];

#[derive(Debug, Clone)]
pub struct VanillaSpawn {
    pub slot: usize,
    pub x: i32,
    pub y: i32,
    pub z: i32,
    pub yaw: i32,
    pub def: i32,
    pub hp: i32,
    pub bounty: i32,
    #[allow(dead_code)]
    pub flags: u16,
}

#[derive(Debug, Clone)]
pub struct StageData {
    pub id: u8,
    pub name: String,
    /// Interleaved `[vx, vy, vz, nx, ny, nz]` in viewer Y-up space (`viewerY = -ac1Y`).
    pub gl_vertices: Vec<f32>,
    /// Line-pair vertices `[vx, vy, vz]` in viewer Y-up space.
    pub wire_vertices: Vec<f32>,
    /// Triangle vertices in viewer Y-up space for Moller-Trumbore picking.
    pub triangles_viewer: Vec<[[f32; 3]; 3]>,
    pub bounds_ac1_min: [i32; 3],
    pub bounds_ac1_max: [i32; 3],
    pub face_count: usize,
    pub player_spawn: SpawnPose,
    pub vanilla_spawns: Vec<VanillaSpawn>,
}

fn read_u16_le(data: &[u8], off: usize) -> u16 {
    u16::from_le_bytes([data[off], data[off + 1]])
}

fn read_i16_le(data: &[u8], off: usize) -> i16 {
    i16::from_le_bytes([data[off], data[off + 1]])
}

fn read_u32_le(data: &[u8], off: usize) -> u32 {
    u32::from_le_bytes([data[off], data[off + 1], data[off + 2], data[off + 3]])
}

fn read_i32_le(data: &[u8], off: usize) -> i32 {
    i32::from_le_bytes([data[off], data[off + 1], data[off + 2], data[off + 3]])
}

pub fn parse_fdat_blocks(data: &[u8]) -> Vec<(usize, usize)> {
    let mut blocks = Vec::new();
    let mut pos = 0usize;
    while pos + 4 <= data.len() {
        let sz = read_u32_le(data, pos) as usize;
        if pos.saturating_add(4).saturating_add(sz) > data.len() {
            break;
        }
        blocks.push((pos + 4, sz));
        pos += 4 + sz;
    }
    blocks
}

/// Matches `func_8006FA30` in `fdat202.c`.
pub fn rotate_quarter_turns(x: i32, y: i32, z: i32, turns: i32) -> (i32, i32, i32) {
    match turns & 3 {
        0 => (x, y, z),
        1 => (-z, y, x),
        2 => (-x, y, -z),
        _ => (z, y, -x),
    }
}

pub fn list_available_stages(assets_dir: &Path) -> Vec<(u8, &'static str)> {
    let fdat_dir = assets_dir.join("fdat");
    VANILLA_MISSIONS
        .iter()
        .copied()
        .filter(|(id, _)| {
            let fname = format!("FDAT_{:03}.BIN", (*id as usize) * 2 + 1);
            fdat_dir.join(fname).is_file()
        })
        .collect()
}

pub fn mission_name(mission_id: u8) -> &'static str {
    VANILLA_MISSIONS
        .iter()
        .find(|(id, _)| *id == mission_id)
        .map(|(_, name)| *name)
        .unwrap_or("Unknown Stage")
}

fn tri_normal_viewer(a: [f32; 3], b: [f32; 3], c: [f32; 3]) -> [f32; 3] {
    let u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]];
    let v = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    let nx = u[1] * v[2] - u[2] * v[1];
    let ny = u[2] * v[0] - u[0] * v[2];
    let nz = u[0] * v[1] - u[1] * v[0];
    let len = (nx * nx + ny * ny + nz * nz).sqrt();
    if len < 1e-6 {
        [0.0, 1.0, 0.0]
    } else {
        [nx / len, ny / len, nz / len]
    }
}

pub fn load_stage(assets_dir: &Path, mission_id: u8) -> Result<StageData, String> {
    let fname = format!("FDAT_{:03}.BIN", (mission_id as usize) * 2 + 1);
    let path = assets_dir.join("fdat").join(&fname);
    let data = fs::read(&path).map_err(|e| format!("Failed to read {}: {e}", path.display()))?;
    let blocks = parse_fdat_blocks(&data);
    if blocks.len() < 13 {
        return Err(format!("Unexpected block count ({}) in {fname}", blocks.len()));
    }

    let (b6_off, b6_sz) = blocks[6];
    let (b7_off, b7_sz) = blocks[7];
    let (b12_off, b12_sz) = blocks[12];

    let mut mesh_table = Vec::new();
    let max_meshes = (b6_sz / 8).min(1024);
    for i in 0..max_meshes {
        let va = read_u32_le(&data, b6_off + i * 8) as usize;
        let pa = read_u32_le(&data, b6_off + i * 8 + 4) as usize;
        mesh_table.push((va, pa));
    }

    let mut gl_vertices = Vec::new();
    let mut wire_vertices = Vec::new();
    let mut triangles_viewer = Vec::new();
    let mut face_count = 0usize;
    let mut bmin = [i32::MAX; 3];
    let mut bmax = [i32::MIN; 3];

    // AC1's runtime area table D_801D0B68 is 0x6800 bytes = 512 entries of 52 bytes.
    let max_areas = (b7_sz / 52).min(512);
    for ai in 0..max_areas {
        let off = b7_off + ai * 52;
        let u6 = read_i16_le(&data, off + 6);
        let ox = read_i16_le(&data, off + 0x10) as i32;
        let oy = read_i16_le(&data, off + 0x12) as i32;
        let oz = read_i16_le(&data, off + 0x14) as i32;
        let rot_raw = read_i16_le(&data, off + 0x16) as i32;
        let tmd = read_i16_le(&data, off + 0x1E);
        if u6 == -1 || tmd < 0 || (tmd as usize) >= mesh_table.len() {
            continue;
        }
        let (va, pa) = mesh_table[tmd as usize];
        if va == 0 || pa == 0 || pa + 0x64 > b6_sz || va >= b6_sz {
            continue;
        }
        let npoly = read_u16_le(&data, b6_off + pa) as usize;
        if npoly == 0 || pa + 0x64 + npoly * 20 > b6_sz {
            continue;
        }
        let turns = (rot_raw >> 10) & 3;

        let mut polys = Vec::with_capacity(npoly);
        let mut max_vi: Option<usize> = None;
        for pi in 0..npoly {
            let poff = b6_off + pa + 0x64 + pi * 20;
            let hdr = read_u32_le(&data, poff);
            let w0 = read_i32_le(&data, poff + 12);
            let w1 = read_i32_le(&data, poff + 16);
            let v0 = ((w0 >> 3) & 0xFFF) as usize;
            let v1 = ((w0 >> 19) & 0xFFF) as usize;
            let v2 = ((w1 >> 3) & 0xFFF) as usize;
            let v3 = ((w1 >> 19) & 0xFFF) as usize;
            let has_v3 = (hdr & 1) != 0 && v3 != 0xFFF;
            let local_max = if has_v3 {
                v0.max(v1).max(v2).max(v3)
            } else {
                v0.max(v1).max(v2)
            };
            max_vi = Some(max_vi.map_or(local_max, |m| m.max(local_max)));
            polys.push((v0, v1, v2, if has_v3 { Some(v3) } else { None }));
        }

        let Some(max_vi) = max_vi else { continue };
        if va + (max_vi + 1) * 8 > b6_sz {
            continue;
        }

        let mut verts_viewer = Vec::with_capacity(max_vi + 1);
        for vi in 0..=max_vi {
            let voff = b6_off + va + vi * 8;
            let lx = read_i16_le(&data, voff) as i32;
            let ly = read_i16_le(&data, voff + 2) as i32;
            let lz = read_i16_le(&data, voff + 4) as i32;
            let (rx, ry, rz) = rotate_quarter_turns(lx, ly, lz, turns);
            let wx = ox + (rx >> 2);
            let wy = oy + (ry >> 2);
            let wz = oz + (rz >> 2);
            bmin[0] = bmin[0].min(wx);
            bmin[1] = bmin[1].min(wy);
            bmin[2] = bmin[2].min(wz);
            bmax[0] = bmax[0].max(wx);
            bmax[1] = bmax[1].max(wy);
            bmax[2] = bmax[2].max(wz);
            // Viewer Y-up: viewerY = -ac1Y.
            verts_viewer.push([wx as f32, -(wy as f32), wz as f32]);
        }

        for (v0, v1, v2, v3) in polys {
            let a = verts_viewer[v0];
            let b = verts_viewer[v1];
            let c = verts_viewer[v2];
            let tris: [[ [f32; 3]; 3]; 2];
            let count = if let Some(v3) = v3 {
                // CollPoly quad edge loop in func_8006E8D4 is v0 -> v1 -> v3 -> v2.
                let d = verts_viewer[v3];
                tris = [[a, b, d], [a, d, c]];
                2
            } else {
                tris = [[a, b, c], [a, b, c]];
                1
            };
            for tri in &tris[..count] {
                let n = tri_normal_viewer(tri[0], tri[1], tri[2]);
                for v in tri {
                    gl_vertices.extend_from_slice(&[v[0], v[1], v[2], n[0], n[1], n[2]]);
                }
                wire_vertices.extend_from_slice(&[
                    tri[0][0], tri[0][1], tri[0][2], tri[1][0], tri[1][1], tri[1][2],
                    tri[1][0], tri[1][1], tri[1][2], tri[2][0], tri[2][1], tri[2][2],
                    tri[2][0], tri[2][1], tri[2][2], tri[0][0], tri[0][1], tri[0][2],
                ]);
                triangles_viewer.push(*tri);
            }
            face_count += 1;
        }
    }

    if face_count == 0 {
        bmin = [0, 0, 0];
        bmax = [0, 0, 0];
    }

    let mut player_spawn = SpawnPose::default();
    let mut vanilla_spawns = Vec::new();
    let max_spawns = (b12_sz / 40).min(256);
    for si in 0..max_spawns {
        let off = b12_off + si * 40;
        let x = read_i16_le(&data, off) as i32;
        let y = read_i16_le(&data, off + 2) as i32;
        let z = read_i16_le(&data, off + 4) as i32;
        let ac_def = read_i16_le(&data, off + 6) as i32;
        let yaw = (read_i16_le(&data, off + 10) as i32) & 0xFFF;
        let flags = read_u16_le(&data, off + 16);
        let hp = read_u16_le(&data, off + 22) as i32;
        if si == 0 {
            player_spawn = SpawnPose { x, y, z, yaw };
        } else if si >= 4 && ac_def != -1 && (flags & 0x40) == 0 {
            vanilla_spawns.push(VanillaSpawn {
                slot: si,
                x,
                y,
                z,
                yaw,
                def: ac_def,
                hp,
                bounty: hp,
                flags,
            });
        }
    }

    Ok(StageData {
        id: mission_id,
        name: mission_name(mission_id).to_string(),
        gl_vertices,
        wire_vertices,
        triangles_viewer,
        bounds_ac1_min: bmin,
        bounds_ac1_max: bmax,
        face_count,
        player_spawn,
        vanilla_spawns,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::PathBuf;

    #[test]
    fn loads_mission_2_when_assets_present() {
        let assets = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../assets/ac1");
        if !assets.join("fdat/FDAT_005.BIN").is_file() {
            return;
        }
        let stage = load_stage(&assets, 2).expect("load stage 2");
        assert_eq!(stage.id, 2);
        assert!(stage.face_count > 100, "faces={}", stage.face_count);
        assert!(stage.vanilla_spawns.len() > 5, "spawns={}", stage.vanilla_spawns.len());
        assert!(stage.bounds_ac1_min[0] < stage.bounds_ac1_max[0]);
        assert_eq!(stage.gl_vertices.len() % 18, 0);
        assert_eq!(stage.triangles_viewer.len() * 18, stage.gl_vertices.len());
    }
}
