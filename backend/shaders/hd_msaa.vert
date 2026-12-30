#version 450

/* HD surface primitives for MSAA targets (backend/psxgpu_hw.c). Same as hd.vert except v_uv_c is
 * centroid-interpolated for textured non-block polygons so MSAA edge coverage never samples
 * outside a polygon's UV bounds. Colour stays noperspective without centroid to avoid driver bugs
 * with noperspective centroid in SPIR-V. */

layout(location = 0) in vec4 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_col;
layout(location = 3) in uvec4 a_par;

layout(set = 1, binding = 0) uniform Target {
    vec2 size;
} target;

layout(location = 0) out vec2 v_uv;
layout(location = 1) noperspective out vec3 v_col;
layout(location = 2) flat out uvec4 v_par;
layout(location = 3) centroid out vec2 v_uv_c;

void main() {
    float w = a_pos.w;
    vec2 ndc = vec2(a_pos.x / target.size.x * 2.0 - 1.0, 1.0 - a_pos.y / target.size.y * 2.0);

    gl_Position = vec4(ndc * w, a_pos.z * w, w);
    v_uv = a_uv;
    v_uv_c = a_uv;
    v_col = a_col.rgb * 255.0;
    v_par = a_par;
}
