#version 450

/* 1:1 fullscreen texture copy into an MSAA render target (backend/psxgpu_hw.c PsxHw_Replay). */

layout(location = 0) out vec4 o_col;

layout(set = 2, binding = 0) uniform sampler2D src;

void main() {
    o_col = texelFetch(src, ivec2(gl_FragCoord.xy), 0);
}
