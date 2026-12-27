use eframe::egui;

#[derive(Debug, Clone)]
pub struct CameraState {
    /// Target position in viewer Y-up space (`viewerY = -ac1Y`).
    pub target: [f32; 3],
    pub yaw: f32,
    pub pitch: f32,
    pub dist: f32,
    pub ortho_scale: f32,
    pub top_down: bool,
}

impl Default for CameraState {
    fn default() -> Self {
        Self {
            target: [0.0, 0.0, 0.0],
            yaw: 0.7,
            pitch: 0.65,
            dist: 8000.0,
            ortho_scale: 16000.0,
            top_down: false,
        }
    }
}

pub fn ac1_to_viewer(x: i32, y: i32, z: i32) -> [f32; 3] {
    [x as f32, -(y as f32), z as f32]
}

pub fn yaw_to_deg(yaw: i32) -> i32 {
    (((yaw & 0xFFF) as f32) * 360.0 / 4096.0).round() as i32 % 360
}

pub fn deg_to_yaw(deg: i32) -> i32 {
    (((deg.rem_euclid(360)) as f32) * 4096.0 / 360.0).round() as i32 & 0xFFF
}

/// Verified from `func_80014728`: AC1 forward in `(X, Z)` is `(-sin(yaw), cos(yaw))`.
pub fn ac1_forward_xz(yaw: i32) -> (f32, f32) {
    let rad = ((yaw & 0xFFF) as f32) * std::f32::consts::TAU / 4096.0;
    (-rad.sin(), rad.cos())
}

pub fn vec3_sub(a: [f32; 3], b: [f32; 3]) -> [f32; 3] {
    [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
}

pub fn vec3_dot(a: [f32; 3], b: [f32; 3]) -> f32 {
    a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
}

pub fn vec3_cross(a: [f32; 3], b: [f32; 3]) -> [f32; 3] {
    [
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    ]
}

pub fn vec3_norm(a: [f32; 3]) -> [f32; 3] {
    let l = vec3_dot(a, a).sqrt();
    if l < 1e-8 {
        [0.0, 0.0, 0.0]
    } else {
        [a[0] / l, a[1] / l, a[2] / l]
    }
}

pub fn mat4_mul(a: [f32; 16], b: [f32; 16]) -> [f32; 16] {
    let mut out = [0.0f32; 16];
    for c in 0..4 {
        for r in 0..4 {
            out[c * 4 + r] = a[r] * b[c * 4]
                + a[4 + r] * b[c * 4 + 1]
                + a[8 + r] * b[c * 4 + 2]
                + a[12 + r] * b[c * 4 + 3];
        }
    }
    out
}

pub fn mat4_perspective(fov_y: f32, aspect: f32, near: f32, far: f32) -> [f32; 16] {
    let f = 1.0 / (fov_y * 0.5).tan();
    let nf = 1.0 / (near - far);
    let mut out = [0.0f32; 16];
    out[0] = f / aspect.max(0.01);
    out[5] = f;
    out[10] = (far + near) * nf;
    out[11] = -1.0;
    out[14] = (2.0 * far * near) * nf;
    out
}

pub fn mat4_ortho(l: f32, r: f32, b: f32, t: f32, n: f32, f: f32) -> [f32; 16] {
    let mut out = [0.0f32; 16];
    out[0] = 2.0 / (r - l);
    out[5] = 2.0 / (t - b);
    out[10] = -2.0 / (f - n);
    out[12] = -(r + l) / (r - l);
    out[13] = -(t + b) / (t - b);
    out[14] = -(f + n) / (f - n);
    out[15] = 1.0;
    out
}

pub fn mat4_look_at(eye: [f32; 3], target: [f32; 3], up: [f32; 3]) -> [f32; 16] {
    let f = vec3_norm(vec3_sub(target, eye));
    let s = vec3_norm(vec3_cross(f, up));
    let u = vec3_cross(s, f);
    let mut out = [0.0f32; 16];
    out[0] = s[0];
    out[4] = s[1];
    out[8] = s[2];
    out[12] = -vec3_dot(s, eye);
    out[1] = u[0];
    out[5] = u[1];
    out[9] = u[2];
    out[13] = -vec3_dot(u, eye);
    out[2] = -f[0];
    out[6] = -f[1];
    out[10] = -f[2];
    out[14] = vec3_dot(f, eye);
    out[15] = 1.0;
    out
}

pub fn mat4_mul_vec4(m: [f32; 16], v: [f32; 4]) -> [f32; 4] {
    [
        m[0] * v[0] + m[4] * v[1] + m[8] * v[2] + m[12] * v[3],
        m[1] * v[0] + m[5] * v[1] + m[9] * v[2] + m[13] * v[3],
        m[2] * v[0] + m[6] * v[1] + m[10] * v[2] + m[14] * v[3],
        m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15] * v[3],
    ]
}

pub fn mat4_invert(m: [f32; 16]) -> Option<[f32; 16]> {
    let mut inv = [0.0f32; 16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15]
        + m[9] * m[7] * m[14]
        + m[13] * m[6] * m[11]
        - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15]
        - m[8] * m[7] * m[14]
        - m[12] * m[6] * m[11]
        + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15]
        + m[8] * m[7] * m[13]
        + m[12] * m[5] * m[11]
        - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14]
        - m[8] * m[6] * m[13]
        - m[12] * m[5] * m[10]
        + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15]
        - m[9] * m[3] * m[14]
        - m[13] * m[2] * m[11]
        + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15]
        + m[8] * m[3] * m[14]
        + m[12] * m[2] * m[11]
        - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15]
        - m[8] * m[3] * m[13]
        - m[12] * m[1] * m[11]
        + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14]
        + m[8] * m[2] * m[13]
        + m[12] * m[1] * m[10]
        - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15]
        + m[5] * m[3] * m[14]
        + m[13] * m[2] * m[7]
        - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15]
        - m[4] * m[3] * m[14]
        - m[12] * m[2] * m[7]
        + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15]
        + m[4] * m[3] * m[13]
        + m[12] * m[1] * m[7]
        - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14]
        - m[4] * m[2] * m[13]
        - m[12] * m[1] * m[6]
        + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11]
        - m[5] * m[3] * m[10]
        - m[9] * m[2] * m[7]
        + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11]
        + m[4] * m[3] * m[10]
        + m[8] * m[2] * m[7]
        - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11]
        - m[4] * m[3] * m[9]
        - m[8] * m[1] * m[7]
        + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10]
        + m[4] * m[2] * m[9]
        + m[8] * m[1] * m[6]
        - m[8] * m[2] * m[5];

    let det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if det.abs() < 1e-12 {
        return None;
    }
    let inv_det = 1.0 / det;
    for v in &mut inv {
        *v *= inv_det;
    }
    Some(inv)
}

pub fn camera_vp(cam: &CameraState, width: f32, height: f32) -> [f32; 16] {
    let aspect = width / height.max(1.0);
    if cam.top_down {
        let half_h = cam.ortho_scale * 0.5;
        let half_w = half_h * aspect;
        let eye = [cam.target[0], cam.target[1] + 50_000.0, cam.target[2]];
        let view = mat4_look_at(eye, cam.target, [0.0, 0.0, -1.0]);
        let proj = mat4_ortho(-half_w, half_w, -half_h, half_h, 100.0, 120_000.0);
        mat4_mul(proj, view)
    } else {
        let cp = cam.pitch.cos();
        let eye = [
            cam.target[0] + cam.yaw.sin() * cp * cam.dist,
            cam.target[1] + cam.pitch.sin() * cam.dist,
            cam.target[2] + cam.yaw.cos() * cp * cam.dist,
        ];
        let view = mat4_look_at(eye, cam.target, [0.0, 1.0, 0.0]);
        let proj = mat4_perspective(std::f32::consts::PI / 3.4, aspect, 10.0, 150_000.0);
        mat4_mul(proj, view)
    }
}

pub fn project_to_screen(vp: [f32; 16], viewer_pos: [f32; 3], rect: egui::Rect) -> Option<[f32; 3]> {
    let c = mat4_mul_vec4(vp, [viewer_pos[0], viewer_pos[1], viewer_pos[2], 1.0]);
    if c[3] <= 0.001 {
        return None;
    }
    let nx = c[0] / c[3];
    let ny = c[1] / c[3];
    let nz = c[2] / c[3];
    if !(-1.0..=1.0).contains(&nz) {
        return None;
    }
    let sx = rect.left() + (nx * 0.5 + 0.5) * rect.width();
    let sy = rect.top() + (0.5 - ny * 0.5) * rect.height();
    Some([sx, sy, nz])
}

pub fn screen_to_ray(vp: [f32; 16], pos: egui::Pos2, rect: egui::Rect) -> Option<([f32; 3], [f32; 3])> {
    let inv = mat4_invert(vp)?;
    let nx = ((pos.x - rect.left()) / rect.width().max(1.0)) * 2.0 - 1.0;
    let ny = 1.0 - ((pos.y - rect.top()) / rect.height().max(1.0)) * 2.0;
    let p0 = mat4_mul_vec4(inv, [nx, ny, -1.0, 1.0]);
    let p1 = mat4_mul_vec4(inv, [nx, ny, 1.0, 1.0]);
    if p0[3].abs() < 1e-9 || p1[3].abs() < 1e-9 {
        return None;
    }
    let orig = [p0[0] / p0[3], p0[1] / p0[3], p0[2] / p0[3]];
    let end = [p1[0] / p1[3], p1[1] / p1[3], p1[2] / p1[3]];
    Some((orig, vec3_norm(vec3_sub(end, orig))))
}

/// Moller-Trumbore raycast against stage triangles in viewer space, returning AC1 `(x, y, z)`.
pub fn raycast_stage(
    orig: [f32; 3],
    dir: [f32; 3],
    tris: &[[[f32; 3]; 3]],
    max_viewer_y: f32,
) -> Option<[i32; 3]> {
    let mut best_t = f32::INFINITY;
    let mut hit = None;
    for tri in tris {
        if tri[0][1] > max_viewer_y && tri[1][1] > max_viewer_y && tri[2][1] > max_viewer_y {
            continue;
        }
        let e1 = vec3_sub(tri[1], tri[0]);
        let e2 = vec3_sub(tri[2], tri[0]);
        let h = vec3_cross(dir, e2);
        let a = vec3_dot(e1, h);
        if a.abs() < 1e-6 {
            continue;
        }
        let f = 1.0 / a;
        let s = vec3_sub(orig, tri[0]);
        let u = f * vec3_dot(s, h);
        if !(0.0..=1.0).contains(&u) {
            continue;
        }
        let q = vec3_cross(s, e1);
        let v = f * vec3_dot(dir, q);
        if v < 0.0 || u + v > 1.0 {
            continue;
        }
        let t = f * vec3_dot(e2, q);
        if t > 1e-3 && t < best_t {
            let hy = orig[1] + dir[1] * t;
            if hy <= max_viewer_y + 1.0 {
                best_t = t;
                hit = Some([
                    (orig[0] + dir[0] * t).round() as i32,
                    (-hy).round() as i32,
                    (orig[2] + dir[2] * t).round() as i32,
                ]);
            }
        }
    }
    hit
}

pub fn ray_plane_ac1_y(orig: [f32; 3], dir: [f32; 3], ac1_y: i32) -> Option<[i32; 3]> {
    let vy = -(ac1_y as f32);
    if dir[1].abs() < 1e-5 {
        return None;
    }
    let t = (vy - orig[1]) / dir[1];
    if t < 0.0 {
        return None;
    }
    Some([
        (orig[0] + dir[0] * t).round() as i32,
        ac1_y,
        (orig[2] + dir[2] * t).round() as i32,
    ])
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn raycast_hits_floor_and_returns_ac1_coords() {
        // Horizontal floor at viewerY = 500 -> AC1 Y = -500.
        let tri = [[-100.0, 500.0, -100.0], [100.0, 500.0, -100.0], [0.0, 500.0, 100.0]];
        let hit = raycast_stage([0.0, 1000.0, 0.0], [0.0, -1.0, 0.0], &[tri], 1e9);
        assert_eq!(hit, Some([0, -500, 0]));
        let miss = raycast_stage([0.0, 1000.0, 0.0], [0.0, -1.0, 0.0], &[tri], 200.0);
        assert_eq!(miss, None);
    }

    #[test]
    fn yaw_degree_roundtrip() {
        for deg in [0, 90, 180, 270] {
            let yaw = deg_to_yaw(deg);
            assert_eq!(yaw_to_deg(yaw), deg);
        }
    }
}
