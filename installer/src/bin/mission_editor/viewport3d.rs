use eframe::egui_glow::ShaderVersion;
use eframe::glow::{self, HasContext};

use super::fdat::StageData;

fn f32_slice_as_u8(data: &[f32]) -> &[u8] {
    unsafe {
        std::slice::from_raw_parts(
            data.as_ptr() as *const u8,
            std::mem::size_of_val(data),
        )
    }
}

pub struct StageGlRenderer {
    program: glow::Program,
    wire_program: glow::Program,
    vao: glow::VertexArray,
    wire_vao: glow::VertexArray,
    vbo: glow::Buffer,
    wire_vbo: glow::Buffer,
    u_vp: glow::UniformLocation,
    u_max_y: glow::UniformLocation,
    w_vp: glow::UniformLocation,
    w_max_y: glow::UniformLocation,
    w_color: glow::UniformLocation,
    tri_vert_count: i32,
    wire_vert_count: i32,
    pub uploaded_revision: u64,
}

unsafe fn compile_program(
    gl: &glow::Context,
    vs_src: &str,
    fs_src: &str,
) -> Result<glow::Program, String> {
    let vs = gl.create_shader(glow::VERTEX_SHADER)?;
    gl.shader_source(vs, vs_src);
    gl.compile_shader(vs);
    if !gl.get_shader_compile_status(vs) {
        let log = gl.get_shader_info_log(vs);
        gl.delete_shader(vs);
        return Err(format!("Vertex shader compile failed: {log}"));
    }

    let fs = gl.create_shader(glow::FRAGMENT_SHADER)?;
    gl.shader_source(fs, fs_src);
    gl.compile_shader(fs);
    if !gl.get_shader_compile_status(fs) {
        let log = gl.get_shader_info_log(fs);
        gl.delete_shader(vs);
        gl.delete_shader(fs);
        return Err(format!("Fragment shader compile failed: {log}"));
    }

    let prog = gl.create_program()?;
    gl.attach_shader(prog, vs);
    gl.attach_shader(prog, fs);
    gl.link_program(prog);
    gl.delete_shader(vs);
    gl.delete_shader(fs);
    if !gl.get_program_link_status(prog) {
        let log = gl.get_program_info_log(prog);
        gl.delete_program(prog);
        return Err(format!("Shader program link failed: {log}"));
    }
    Ok(prog)
}

impl StageGlRenderer {
    pub fn new(gl: &glow::Context) -> Result<Self, String> {
        let sv = ShaderVersion::get(gl);
        let ver = sv.version_declaration();
        let new_iface = sv.is_new_shader_interface();
        let prec = if sv.is_embedded() {
            "precision mediump float;\n"
        } else {
            ""
        };

        let (solid_vs, solid_fs, wire_vs, wire_fs) = if new_iface {
            (
                format!(
                    "{ver}
                    layout(location = 0) in vec3 a_pos;
                    layout(location = 1) in vec3 a_norm;
                    uniform mat4 u_vp;
                    out vec3 v_norm;
                    out float v_y;
                    void main() {{
                        v_norm = a_norm;
                        v_y = a_pos.y;
                        gl_Position = u_vp * vec4(a_pos, 1.0);
                    }}"
                ),
                format!(
                    "{ver}{prec}
                    uniform float u_max_y;
                    in vec3 v_norm;
                    in float v_y;
                    out vec4 f_col;
                    void main() {{
                        if (v_y > u_max_y) discard;
                        vec3 n = normalize(v_norm);
                        float flat_y = abs(n.y);
                        vec3 base_col = mix(vec3(0.27, 0.31, 0.37), vec3(0.45, 0.50, 0.56), smoothstep(0.45, 0.85, flat_y));
                        float d1 = abs(dot(n, normalize(vec3(0.45, 0.82, 0.35))));
                        float d2 = abs(dot(n, normalize(vec3(-0.6, 0.3, -0.7))));
                        float shade = 0.32 + 0.55 * d1 + 0.20 * d2;
                        f_col = vec4(base_col * shade, 1.0);
                    }}"
                ),
                format!(
                    "{ver}
                    layout(location = 0) in vec3 a_pos;
                    uniform mat4 u_vp;
                    out float v_y;
                    void main() {{
                        v_y = a_pos.y;
                        gl_Position = u_vp * vec4(a_pos, 1.0);
                    }}"
                ),
                format!(
                    "{ver}{prec}
                    uniform float u_max_y;
                    uniform vec4 u_color;
                    in float v_y;
                    out vec4 f_col;
                    void main() {{
                        if (v_y > u_max_y) discard;
                        f_col = u_color;
                    }}"
                ),
            )
        } else {
            (
                format!(
                    "{ver}
                    attribute vec3 a_pos;
                    attribute vec3 a_norm;
                    uniform mat4 u_vp;
                    varying vec3 v_norm;
                    varying float v_y;
                    void main() {{
                        v_norm = a_norm;
                        v_y = a_pos.y;
                        gl_Position = u_vp * vec4(a_pos, 1.0);
                    }}"
                ),
                format!(
                    "{ver}{prec}
                    uniform float u_max_y;
                    varying vec3 v_norm;
                    varying float v_y;
                    void main() {{
                        if (v_y > u_max_y) discard;
                        vec3 n = normalize(v_norm);
                        float flat_y = abs(n.y);
                        vec3 base_col = mix(vec3(0.27, 0.31, 0.37), vec3(0.45, 0.50, 0.56), smoothstep(0.45, 0.85, flat_y));
                        float d1 = abs(dot(n, normalize(vec3(0.45, 0.82, 0.35))));
                        float d2 = abs(dot(n, normalize(vec3(-0.6, 0.3, -0.7))));
                        float shade = 0.32 + 0.55 * d1 + 0.20 * d2;
                        gl_FragColor = vec4(base_col * shade, 1.0);
                    }}"
                ),
                format!(
                    "{ver}
                    attribute vec3 a_pos;
                    uniform mat4 u_vp;
                    varying float v_y;
                    void main() {{
                        v_y = a_pos.y;
                        gl_Position = u_vp * vec4(a_pos, 1.0);
                    }}"
                ),
                format!(
                    "{ver}{prec}
                    uniform float u_max_y;
                    uniform vec4 u_color;
                    varying float v_y;
                    void main() {{
                        if (v_y > u_max_y) discard;
                        gl_FragColor = u_color;
                    }}"
                ),
            )
        };

        unsafe {
            let program = compile_program(gl, &solid_vs, &solid_fs)?;
            let wire_program = compile_program(gl, &wire_vs, &wire_fs)?;

            let vao = gl.create_vertex_array()?;
            let vbo = gl.create_buffer()?;
            let stride = 6 * std::mem::size_of::<f32>() as i32;
            gl.bind_vertex_array(Some(vao));
            gl.bind_buffer(glow::ARRAY_BUFFER, Some(vbo));
            let pos_loc = gl.get_attrib_location(program, "a_pos").unwrap_or(0);
            let norm_loc = gl.get_attrib_location(program, "a_norm").unwrap_or(1);
            gl.enable_vertex_attrib_array(pos_loc);
            gl.vertex_attrib_pointer_f32(pos_loc, 3, glow::FLOAT, false, stride, 0);
            gl.enable_vertex_attrib_array(norm_loc);
            gl.vertex_attrib_pointer_f32(
                norm_loc,
                3,
                glow::FLOAT,
                false,
                stride,
                3 * std::mem::size_of::<f32>() as i32,
            );

            let wire_vao = gl.create_vertex_array()?;
            let wire_vbo = gl.create_buffer()?;
            gl.bind_vertex_array(Some(wire_vao));
            gl.bind_buffer(glow::ARRAY_BUFFER, Some(wire_vbo));
            let wpos_loc = gl.get_attrib_location(wire_program, "a_pos").unwrap_or(0);
            gl.enable_vertex_attrib_array(wpos_loc);
            gl.vertex_attrib_pointer_f32(
                wpos_loc,
                3,
                glow::FLOAT,
                false,
                3 * std::mem::size_of::<f32>() as i32,
                0,
            );
            gl.bind_vertex_array(None);
            gl.bind_buffer(glow::ARRAY_BUFFER, None);

            let u_vp = gl.get_uniform_location(program, "u_vp").ok_or("missing u_vp")?;
            let u_max_y = gl.get_uniform_location(program, "u_max_y").ok_or("missing u_max_y")?;
            let w_vp = gl.get_uniform_location(wire_program, "u_vp").ok_or("missing wire u_vp")?;
            let w_max_y = gl
                .get_uniform_location(wire_program, "u_max_y")
                .ok_or("missing wire u_max_y")?;
            let w_color = gl
                .get_uniform_location(wire_program, "u_color")
                .ok_or("missing wire u_color")?;

            Ok(Self {
                program,
                wire_program,
                vao,
                wire_vao,
                vbo,
                wire_vbo,
                u_vp,
                u_max_y,
                w_vp,
                w_max_y,
                w_color,
                tri_vert_count: 0,
                wire_vert_count: 0,
                uploaded_revision: 0,
            })
        }
    }

    pub fn upload_stage(&mut self, gl: &glow::Context, stage: &StageData, revision: u64) {
        unsafe {
            gl.bind_buffer(glow::ARRAY_BUFFER, Some(self.vbo));
            gl.buffer_data_u8_slice(
                glow::ARRAY_BUFFER,
                f32_slice_as_u8(&stage.gl_vertices),
                glow::STATIC_DRAW,
            );
            self.tri_vert_count = (stage.gl_vertices.len() / 6) as i32;

            gl.bind_buffer(glow::ARRAY_BUFFER, Some(self.wire_vbo));
            gl.buffer_data_u8_slice(
                glow::ARRAY_BUFFER,
                f32_slice_as_u8(&stage.wire_vertices),
                glow::STATIC_DRAW,
            );
            self.wire_vert_count = (stage.wire_vertices.len() / 3) as i32;
            gl.bind_buffer(glow::ARRAY_BUFFER, None);
        }
        self.uploaded_revision = revision;
    }

    pub fn paint(&self, gl: &glow::Context, vp: &[f32; 16], max_viewer_y: f32, wireframe: bool) {
        if self.tri_vert_count <= 0 {
            return;
        }
        unsafe {
            gl.enable(glow::DEPTH_TEST);
            gl.depth_func(glow::LESS);
            gl.depth_mask(true);
            gl.disable(glow::CULL_FACE);
            gl.clear(glow::DEPTH_BUFFER_BIT);

            gl.use_program(Some(self.program));
            gl.uniform_matrix_4_f32_slice(Some(&self.u_vp), false, vp);
            gl.uniform_1_f32(Some(&self.u_max_y), max_viewer_y);
            gl.bind_vertex_array(Some(self.vao));
            gl.draw_arrays(glow::TRIANGLES, 0, self.tri_vert_count);

            if wireframe && self.wire_vert_count > 0 {
                gl.enable(glow::BLEND);
                gl.blend_func(glow::SRC_ALPHA, glow::ONE_MINUS_SRC_ALPHA);
                gl.use_program(Some(self.wire_program));
                gl.uniform_matrix_4_f32_slice(Some(&self.w_vp), false, vp);
                gl.uniform_1_f32(Some(&self.w_max_y), max_viewer_y);
                gl.uniform_4_f32(Some(&self.w_color), 0.72, 0.80, 0.90, 0.32);
                gl.bind_vertex_array(Some(self.wire_vao));
                gl.draw_arrays(glow::LINES, 0, self.wire_vert_count);
            }

            gl.bind_vertex_array(None);
            gl.use_program(None);
            gl.disable(glow::DEPTH_TEST);
        }
    }

    pub fn destroy(&self, gl: &glow::Context) {
        unsafe {
            gl.delete_program(self.program);
            gl.delete_program(self.wire_program);
            gl.delete_vertex_array(self.vao);
            gl.delete_vertex_array(self.wire_vao);
            gl.delete_buffer(self.vbo);
            gl.delete_buffer(self.wire_vbo);
        }
    }
}
