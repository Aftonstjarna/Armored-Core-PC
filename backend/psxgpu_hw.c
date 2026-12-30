#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "backend/psxgpu.h"
#include "backend/psxgpu_hd.h"
#include "backend/psxgpu_hd_int.h"
#include "backend/psxgpu_hw_msl.h"
#include "backend/psxgpu_hw_spv.h"
#include "backend/psxgpu_tex.h"

/* GPU renderer for the HD surfaces (PG.10b), the DuckStation GPU_HW model on SDL_GPU (Vulkan,
 * SPIR-V from backend/shaders/). The queue of backend/psxgpu_hd.c is turned into triangles: each
 * surface is an RGBA8 render texture ((w + 2m) S x h S, alpha = mask bit), the fragment shader
 * shades every surface pixel by the PS1 rules with texels and CLUTs read from a copy of the 1x
 * VRAM (a storage buffer; rows changed since the last batch are uploaded first). Semi-
 * transparency by blend states: abr 0 constant 0.5 + 0.5, 1 add, 2 reverse subtract, 3 add (the
 * shader quarters the colour); a textured semi-transparent primitive is drawn twice (opaque texels
 * without blending, then semi-transparent texels blended), so each pixel is written once as on
 * the PS1. Positions: a surface pixel X samples coordinate X (as in the software HD rasterizer),
 * so vertices go to (p - origin) * S + 0.5 in framebuffer pixels.
 *
 * PR.34 smooth frames: the vertex building and submit state is per thread (Ctx): the game thread
 * draws the HD surfaces (game_ctx), the window thread draws the smooth pictures (win_ctx,
 * PsxHw_Replay: a logged frame drawn again into a picture texture whose origin is a point of the
 * surface, positions blended between the frame before and the frame by alpha). Pipelines, the
 * sharpen pipeline and the device are shared (SDL_GPU command buffers per thread). */

typedef struct {
    float x, y, z, w;
    float u, v;
    uint8_t r, g, b, a;
    uint32_t par[4];
} Vert;

typedef struct {
    PsxHdSurf *s;
    int pipe; /* 0 opaque, 1 + abr blended */
    int ztest;
    SDL_GPUTexture *tex; /* NULL = dummy_tex (SSBO path) */
    int tex_slot;        /* >= 0 if texture was pending UploadPending */
    SDL_GPUSampler *smp; /* NULL = dummy_smp */
    SDL_Rect scissor;
    Uint32 first, count;
} Draw;

#define VRAM_BYTES (PSXGPU_VRAM_W * PSXGPU_VRAM_H * 2)
#define FENCES 8 /* PR.36: submissions in flight per thread before a submit waits */
#define ROW_BYTES (PSXGPU_VRAM_W * 2)

enum {
    F_DITHER     = 1,
    F_BLOCK      = 2,
    F_SETMASK    = 0x100,
    F_CLAMP      = 0x200,
    F_HWTEX      = 0x400,
    F_HWTEX_SEMI = 0x800,
    F_HWTEX_HD   = 0x1000,
    F_TRUECOLOR  = 0x2000
};
#define F_PASS(p) ((uint32_t)(p) << 2)
#define F_ABR(a) ((uint32_t)(a) << 4)
#define F_KIND(k) ((uint32_t)(k) << 6)

typedef struct {
    Vert *verts;
    int nverts, verts_cap;
    Draw *draws;
    int ndraws, draws_cap;
    SDL_GPUBuffer *vbuf;
    SDL_GPUTransferBuffer *vtb;
    Uint32 vcap; /* bytes of vbuf / vtb */
    SDL_GPUFence *fences[FENCES]; /* PR.36: submissions not known done, oldest first */
    int nfences;
    int ox, oy;  /* PR.34: the target's origin in surface pixels */
    float alpha; /* PR.34: blend of logged positions, 1 = as drawn */
} Ctx;

static const SDL_GPUSampleCount k_msaa_sc[4] = {
    SDL_GPU_SAMPLECOUNT_1,
    SDL_GPU_SAMPLECOUNT_2,
    SDL_GPU_SAMPLECOUNT_4,
    SDL_GPU_SAMPLECOUNT_8,
};
static const int k_msaa_val[4] = { 1, 2, 4, 8 };

static SDL_GPUDevice *dev;
static int msaa_supported[4];
static SDL_GPUGraphicsPipeline *pipes[4][5];
static SDL_GPUGraphicsPipeline *zpipes_none[4][5];
static SDL_GPUGraphicsPipeline *zpipe_rw[4];
static SDL_GPUBuffer *vram_buf;
static SDL_GPUTransferBuffer *vram_tb;
static SDL_GPUTransferBuffer *read_tb;
static Uint32 read_cap;
static SDL_GPUTexture *win_ztex;
static int win_zw, win_zh, win_z_slot;
static SDL_GPUTexture *win_mstex;
static int win_msw, win_msh, win_ms_slot;
static SDL_GPUGraphicsPipeline *copy_pipes[4];
static SDL_GPUGraphicsPipeline *zcopy_pipes[4];
static SDL_GPUGraphicsPipeline *sharpen_pipe; /* PR.2b */
static SDL_GPUSampler *sharpen_sampler;
static SDL_GPUTexture *dummy_tex;
static SDL_GPUSampler *dummy_smp;
static SDL_GPUSampler *smp_ps1_clamp;
static SDL_GPUSampler *smp_ps1_repeat;
static SDL_GPUSampler *smp_hd_clamp;
static SDL_GPUSampler *smp_hd_repeat;
static int smp_mipmaps = -1;
static int smp_aniso = -1;
static int dirty_y0, dirty_y1 = PSXGPU_VRAM_H; /* VRAM rows to upload before the next batch */
static Ctx game_ctx = { .alpha = 1.0f }, win_ctx = { .alpha = 1.0f };

static void drain_ctx(Ctx *x);

static SDL_GPUSampler *make_tex_sampler(int linear_mag, int repeat, int mipmaps, int aniso) {
    SDL_GPUSamplerCreateInfo smp;
    SDL_zero(smp);
    smp.min_filter = SDL_GPU_FILTER_LINEAR;
    smp.mag_filter = linear_mag ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
    smp.mipmap_mode = mipmaps ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    smp.address_mode_u = repeat ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    smp.address_mode_v = repeat ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    smp.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    smp.min_lod = 0.0f;
    smp.max_lod = mipmaps ? 16.0f : 0.0f;
    smp.enable_anisotropy = (aniso > 1);
    smp.max_anisotropy = (float)(aniso > 1 ? aniso : 1);
    return SDL_CreateGPUSampler(dev, &smp);
}

static void release_tex_samplers(void) {
    if (smp_ps1_clamp)  { SDL_ReleaseGPUSampler(dev, smp_ps1_clamp);  smp_ps1_clamp = NULL; }
    if (smp_ps1_repeat) { SDL_ReleaseGPUSampler(dev, smp_ps1_repeat); smp_ps1_repeat = NULL; }
    if (smp_hd_clamp)   { SDL_ReleaseGPUSampler(dev, smp_hd_clamp);   smp_hd_clamp = NULL; }
    if (smp_hd_repeat)  { SDL_ReleaseGPUSampler(dev, smp_hd_repeat);  smp_hd_repeat = NULL; }
    smp_mipmaps = -1;
    smp_aniso = -1;
}

static void ensure_tex_samplers(void) {
    int m = PsxTex_Mipmaps();
    int a = PsxTex_Anisotropy();
    if (smp_ps1_clamp && smp_mipmaps == m && smp_aniso == a) {
        return;
    }
    PsxTex_LockReplay();
    release_tex_samplers();
    smp_ps1_clamp  = make_tex_sampler(0, 0, m, a);
    smp_ps1_repeat = make_tex_sampler(0, 1, m, a);
    smp_hd_clamp   = make_tex_sampler(1, 0, m, a);
    smp_hd_repeat  = make_tex_sampler(1, 1, m, a);
    smp_mipmaps = m;
    smp_aniso = a;
    PsxTex_UnlockReplay();
}

static SDL_GPUShader *make_gpu_shader(const uint32_t *spv, size_t spv_size, const char *msl,
                                      SDL_GPUShaderStage stage, int samplers, int storage, int uniforms) {
    SDL_GPUShaderCreateInfo si;
    SDL_GPUShaderFormat fmts = SDL_GetGPUShaderFormats(dev);

    SDL_zero(si);
    if ((fmts & SDL_GPU_SHADERFORMAT_MSL) && msl != NULL) {
        si.code = (const Uint8 *)msl;
        si.code_size = strlen(msl);
        si.entrypoint = "main0";
        si.format = SDL_GPU_SHADERFORMAT_MSL;
    } else {
        si.code = (const Uint8 *)spv;
        si.code_size = spv_size;
        si.entrypoint = "main";
        si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    }
    si.stage = stage;
    si.num_samplers = (Uint32)samplers;
    si.num_storage_buffers = (Uint32)storage;
    si.num_uniform_buffers = (Uint32)uniforms;
    return SDL_CreateGPUShader(dev, &si);
}

/* PR.2b: the sharpen pipeline (full-screen triangle, the source texture through a sampler). */
static int init_sharpen(void) {
    SDL_GPUShader *vs, *fs;
    SDL_GPUColorTargetDescription ctd;
    SDL_GPUGraphicsPipelineCreateInfo pi;
    SDL_GPUSamplerCreateInfo smp;

    vs = make_gpu_shader(spv_sharpen_vert, sizeof(spv_sharpen_vert), msl_sharpen_vert,
                         SDL_GPU_SHADERSTAGE_VERTEX, 0, 0, 0);
    fs = make_gpu_shader(spv_sharpen_frag, sizeof(spv_sharpen_frag), msl_sharpen_frag,
                         SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0, 1);
    if (vs == NULL || fs == NULL) {
        printf("[gpu] GPU renderer: sharpen shaders failed: %s\n", SDL_GetError());
        return 0;
    }
    SDL_zero(ctd);
    ctd.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_zero(pi);
    pi.vertex_shader = vs;
    pi.fragment_shader = fs;
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.target_info.color_target_descriptions = &ctd;
    pi.target_info.num_color_targets = 1;
    sharpen_pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    SDL_ReleaseGPUShader(dev, vs);
    SDL_ReleaseGPUShader(dev, fs);
    SDL_zero(smp);
    smp.min_filter = SDL_GPU_FILTER_NEAREST;
    smp.mag_filter = SDL_GPU_FILTER_NEAREST;
    smp.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    smp.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    smp.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    smp.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sharpen_sampler = SDL_CreateGPUSampler(dev, &smp);
    if (sharpen_pipe == NULL || sharpen_sampler == NULL) {
        printf("[gpu] GPU renderer: sharpen pipeline failed: %s\n", SDL_GetError());
        return 0;
    }
    return 1;
}

static void init_copy_pipes(void) {
    SDL_GPUShader *vs, *fs;
    SDL_GPUColorTargetDescription ctd;
    SDL_GPUGraphicsPipelineCreateInfo pi;
    int s;

    memset(copy_pipes, 0, sizeof(copy_pipes));
    memset(zcopy_pipes, 0, sizeof(zcopy_pipes));
    vs = make_gpu_shader(spv_sharpen_vert, sizeof(spv_sharpen_vert), msl_sharpen_vert,
                         SDL_GPU_SHADERSTAGE_VERTEX, 0, 0, 0);
    fs = make_gpu_shader(spv_copy_frag, sizeof(spv_copy_frag), msl_copy_frag,
                         SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0, 0);
    if (vs == NULL || fs == NULL) {
        if (vs != NULL) SDL_ReleaseGPUShader(dev, vs);
        if (fs != NULL) SDL_ReleaseGPUShader(dev, fs);
        printf("[gpu] GPU renderer: MSAA copy shaders failed: %s\n", SDL_GetError());
        return;
    }
    for (s = 1; s < 4; s++) {
        if (!msaa_supported[s]) {
            continue;
        }
        SDL_zero(ctd);
        ctd.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        SDL_zero(pi);
        pi.vertex_shader = vs;
        pi.fragment_shader = fs;
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pi.multisample_state.sample_count = k_msaa_sc[s];
        pi.target_info.color_target_descriptions = &ctd;
        pi.target_info.num_color_targets = 1;
        copy_pipes[s] = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        pi.target_info.has_depth_stencil_target = true;
        pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
        pi.depth_stencil_state.enable_depth_test = false;
        pi.depth_stencil_state.enable_depth_write = false;
        zcopy_pipes[s] = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        if (copy_pipes[s] == NULL || zcopy_pipes[s] == NULL) {
            if (copy_pipes[s] != NULL) {
                SDL_ReleaseGPUGraphicsPipeline(dev, copy_pipes[s]);
                copy_pipes[s] = NULL;
            }
            if (zcopy_pipes[s] != NULL) {
                SDL_ReleaseGPUGraphicsPipeline(dev, zcopy_pipes[s]);
                zcopy_pipes[s] = NULL;
            }
        }
    }
    SDL_ReleaseGPUShader(dev, vs);
    SDL_ReleaseGPUShader(dev, fs);
}

static int msaa_slot_for(int samples) {
    int slot = samples >= 8 ? 3 : (samples >= 4 ? 2 : (samples >= 2 ? 1 : 0));
    while (slot > 0 && !msaa_supported[slot]) {
        slot--;
    }
    return slot;
}

int PsxHw_MsaaEffective(int samples) {
    return dev != NULL ? k_msaa_val[msaa_slot_for(samples)] : 1;
}

int PsxHw_Init(void *device) {
    SDL_GPUShader *vs_1x, *fs_1x, *vs_msaa = NULL, *fs_msaa = NULL;
    SDL_GPUVertexBufferDescription vbd;
    SDL_GPUVertexAttribute va[4];
    SDL_GPUColorTargetDescription ctd;
    SDL_GPUGraphicsPipelineCreateInfo pi;
    SDL_GPUBufferCreateInfo bi;
    SDL_GPUTransferBufferCreateInfo ti;
    int i, s, max_msaa = 1;

    dev = device;
    memset(msaa_supported, 0, sizeof(msaa_supported));
    memset(pipes, 0, sizeof(pipes));
    memset(zpipes_none, 0, sizeof(zpipes_none));
    memset(zpipe_rw, 0, sizeof(zpipe_rw));
    vs_1x = make_gpu_shader(spv_hd_vert, sizeof(spv_hd_vert), msl_hd_vert,
                            SDL_GPU_SHADERSTAGE_VERTEX, 0, 0, 1);
    fs_1x = make_gpu_shader(spv_hd_frag, sizeof(spv_hd_frag), msl_hd_frag,
                            SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1, 1);
    if (vs_1x == NULL || fs_1x == NULL) {
        printf("[gpu] GPU renderer: shaders failed: %s\n", SDL_GetError());
        if (vs_1x != NULL) SDL_ReleaseGPUShader(dev, vs_1x);
        if (fs_1x != NULL) SDL_ReleaseGPUShader(dev, fs_1x);
        dev = NULL;
        return 0;
    }
    vs_msaa = make_gpu_shader(spv_hd_msaa_vert, sizeof(spv_hd_msaa_vert), msl_hd_msaa_vert,
                              SDL_GPU_SHADERSTAGE_VERTEX, 0, 0, 1);
    fs_msaa = make_gpu_shader(spv_hd_msaa_frag, sizeof(spv_hd_msaa_frag), msl_hd_msaa_frag,
                              SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1, 1);
    if (vs_msaa == NULL || fs_msaa == NULL) {
        printf("[gpu] GPU renderer: MSAA shaders failed, MSAA disabled: %s\n", SDL_GetError());
        if (vs_msaa != NULL) SDL_ReleaseGPUShader(dev, vs_msaa);
        if (fs_msaa != NULL) SDL_ReleaseGPUShader(dev, fs_msaa);
        vs_msaa = NULL;
        fs_msaa = NULL;
    }
    SDL_zero(vbd);
    vbd.slot = 0;
    vbd.pitch = sizeof(Vert);
    vbd.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    SDL_zeroa(va);
    va[0].location = 0;
    va[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    va[0].offset = 0;
    va[1].location = 1;
    va[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    va[1].offset = 16;
    va[2].location = 2;
    va[2].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    va[2].offset = 24;
    va[3].location = 3;
    va[3].format = SDL_GPU_VERTEXELEMENTFORMAT_UINT4;
    va[3].offset = 28;
    msaa_supported[0] = 1;
    for (s = 1; s < 4; s++) {
        msaa_supported[s] =
            vs_msaa != NULL && fs_msaa != NULL &&
            SDL_GPUTextureSupportsSampleCount(dev, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, k_msaa_sc[s]) &&
            SDL_GPUTextureSupportsSampleCount(dev, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, k_msaa_sc[s]);
    }
    for (s = 0; s < 4; s++) {
        SDL_GPUShader *vs = (s == 0) ? vs_1x : vs_msaa;
        SDL_GPUShader *fs = (s == 0) ? fs_1x : fs_msaa;
        int slot_ok = 1;
        if (!msaa_supported[s]) {
            continue;
        }
        for (i = 0; i < 5; i++) {
            SDL_GPUColorTargetBlendState *b = &ctd.blend_state;

            SDL_zero(ctd);
            ctd.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            if (i > 0) {
                b->enable_blend = true;
                b->src_color_blendfactor = i == 1 ? SDL_GPU_BLENDFACTOR_CONSTANT_COLOR : SDL_GPU_BLENDFACTOR_ONE;
                b->dst_color_blendfactor = i == 1 ? SDL_GPU_BLENDFACTOR_CONSTANT_COLOR : SDL_GPU_BLENDFACTOR_ONE;
                b->color_blend_op = i == 3 ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
                b->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
                b->dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
                b->alpha_blend_op = SDL_GPU_BLENDOP_ADD;
            }
            SDL_zero(pi);
            pi.vertex_shader = vs;
            pi.fragment_shader = fs;
            pi.vertex_input_state.vertex_buffer_descriptions = &vbd;
            pi.vertex_input_state.num_vertex_buffers = 1;
            pi.vertex_input_state.vertex_attributes = va;
            pi.vertex_input_state.num_vertex_attributes = 4;
            pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            pi.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
            pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
            pi.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
            pi.multisample_state.sample_count = k_msaa_sc[s];
            pi.target_info.color_target_descriptions = &ctd;
            pi.target_info.num_color_targets = 1;
            pipes[s][i] = SDL_CreateGPUGraphicsPipeline(dev, &pi);
            if (pipes[s][i] == NULL) {
                slot_ok = 0;
                break;
            }
            pi.target_info.has_depth_stencil_target = true;
            pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
            pi.depth_stencil_state.enable_depth_test = false;
            pi.depth_stencil_state.enable_depth_write = false;
            zpipes_none[s][i] = SDL_CreateGPUGraphicsPipeline(dev, &pi);
            if (zpipes_none[s][i] == NULL) {
                slot_ok = 0;
                break;
            }
            if (i == 0) {
                pi.depth_stencil_state.enable_depth_test = true;
                pi.depth_stencil_state.enable_depth_write = true;
                pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
                zpipe_rw[s] = SDL_CreateGPUGraphicsPipeline(dev, &pi);
                if (zpipe_rw[s] == NULL) {
                    slot_ok = 0;
                    break;
                }
            }
        }
        if (!slot_ok) {
            if (s == 0) {
                printf("[gpu] GPU renderer: pipeline failed: %s\n", SDL_GetError());
                SDL_ReleaseGPUShader(dev, vs_1x);
                SDL_ReleaseGPUShader(dev, fs_1x);
                if (vs_msaa != NULL) SDL_ReleaseGPUShader(dev, vs_msaa);
                if (fs_msaa != NULL) SDL_ReleaseGPUShader(dev, fs_msaa);
                dev = NULL;
                return 0;
            }
            for (i = 0; i < 5; i++) {
                if (pipes[s][i] != NULL) {
                    SDL_ReleaseGPUGraphicsPipeline(dev, pipes[s][i]);
                    pipes[s][i] = NULL;
                }
                if (zpipes_none[s][i] != NULL) {
                    SDL_ReleaseGPUGraphicsPipeline(dev, zpipes_none[s][i]);
                    zpipes_none[s][i] = NULL;
                }
            }
            if (zpipe_rw[s] != NULL) {
                SDL_ReleaseGPUGraphicsPipeline(dev, zpipe_rw[s]);
                zpipe_rw[s] = NULL;
            }
            msaa_supported[s] = 0;
            printf("[gpu] GPU renderer: MSAA %dx pipeline failed, disabled: %s\n", k_msaa_val[s], SDL_GetError());
        } else {
            max_msaa = k_msaa_val[s];
        }
    }
    SDL_ReleaseGPUShader(dev, vs_1x);
    SDL_ReleaseGPUShader(dev, fs_1x);
    if (vs_msaa != NULL) SDL_ReleaseGPUShader(dev, vs_msaa);
    if (fs_msaa != NULL) SDL_ReleaseGPUShader(dev, fs_msaa);
    SDL_zero(bi);
    bi.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
    bi.size = VRAM_BYTES;
    vram_buf = SDL_CreateGPUBuffer(dev, &bi);
    SDL_zero(ti);
    ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    ti.size = VRAM_BYTES;
    vram_tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    if (vram_buf == NULL || vram_tb == NULL) {
        printf("[gpu] GPU renderer: VRAM buffer failed: %s\n", SDL_GetError());
        dev = NULL;
        return 0;
    }
    if (!init_sharpen()) {
        dev = NULL;
        return 0;
    }
    init_copy_pipes();
    {
        SDL_GPUTextureCreateInfo tci;
        SDL_GPUSamplerCreateInfo sci;
        SDL_zero(tci);
        tci.type = SDL_GPU_TEXTURETYPE_2D;
        tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        tci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tci.width = 1;
        tci.height = 1;
        tci.layer_count_or_depth = 1;
        tci.num_levels = 1;
        dummy_tex = SDL_CreateGPUTexture(dev, &tci);
        SDL_zero(sci);
        sci.min_filter = SDL_GPU_FILTER_NEAREST;
        sci.mag_filter = SDL_GPU_FILTER_NEAREST;
        sci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
        sci.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sci.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        dummy_smp = SDL_CreateGPUSampler(dev, &sci);
        if (!dummy_tex || !dummy_smp) {
            printf("[gpu] GPU renderer: dummy texture/sampler failed: %s\n", SDL_GetError());
            dev = NULL;
            return 0;
        }
    }
    ensure_tex_samplers();
    dirty_y0 = 0;
    dirty_y1 = PSXGPU_VRAM_H;
    printf("[gpu] GPU renderer: SDL_GPU %s (max MSAA %dx)\n", SDL_GetGPUDeviceDriver(dev), max_msaa);
    return 1;
}

void PsxHw_Shutdown(void) {
    int i;

    if (dev == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        Ctx *x = i == 0 ? &game_ctx : &win_ctx;

        drain_ctx(x);
        if (x->vbuf != NULL) {
            SDL_ReleaseGPUBuffer(dev, x->vbuf);
            SDL_ReleaseGPUTransferBuffer(dev, x->vtb);
        }
        x->vbuf = NULL;
        x->vtb = NULL;
        x->vcap = 0;
    }
    for (i = 0; i < 4; i++) {
        int j;
        for (j = 0; j < 5; j++) {
            if (pipes[i][j] != NULL) {
                SDL_ReleaseGPUGraphicsPipeline(dev, pipes[i][j]);
                pipes[i][j] = NULL;
            }
            if (zpipes_none[i][j] != NULL) {
                SDL_ReleaseGPUGraphicsPipeline(dev, zpipes_none[i][j]);
                zpipes_none[i][j] = NULL;
            }
        }
        if (zpipe_rw[i] != NULL) {
            SDL_ReleaseGPUGraphicsPipeline(dev, zpipe_rw[i]);
            zpipe_rw[i] = NULL;
        }
        if (copy_pipes[i] != NULL) {
            SDL_ReleaseGPUGraphicsPipeline(dev, copy_pipes[i]);
            copy_pipes[i] = NULL;
        }
        if (zcopy_pipes[i] != NULL) {
            SDL_ReleaseGPUGraphicsPipeline(dev, zcopy_pipes[i]);
            zcopy_pipes[i] = NULL;
        }
        msaa_supported[i] = 0;
    }
    SDL_ReleaseGPUGraphicsPipeline(dev, sharpen_pipe);
    SDL_ReleaseGPUSampler(dev, sharpen_sampler);
    sharpen_pipe = NULL;
    sharpen_sampler = NULL;
    PsxTex_ShutdownGpu(dev);
    release_tex_samplers();
    if (dummy_tex != NULL) {
        SDL_ReleaseGPUTexture(dev, dummy_tex);
        dummy_tex = NULL;
    }
    if (dummy_smp != NULL) {
        SDL_ReleaseGPUSampler(dev, dummy_smp);
        dummy_smp = NULL;
    }
    SDL_ReleaseGPUBuffer(dev, vram_buf);
    SDL_ReleaseGPUTransferBuffer(dev, vram_tb);
    if (read_tb != NULL) {
        SDL_ReleaseGPUTransferBuffer(dev, read_tb);
    }
    read_tb = NULL;
    read_cap = 0;
    if (win_ztex != NULL) {
        SDL_ReleaseGPUTexture(dev, win_ztex);
        win_ztex = NULL;
    }
    win_zw = 0;
    win_zh = 0;
    win_z_slot = 0;
    if (win_mstex != NULL) {
        SDL_ReleaseGPUTexture(dev, win_mstex);
        win_mstex = NULL;
    }
    win_msw = 0;
    win_msh = 0;
    win_ms_slot = 0;
    dev = NULL;
}

int PsxHw_Active(void) {
    return dev != NULL;
}

void *PsxHw_Create(int w, int h) {
    SDL_GPUTextureCreateInfo tci;

    if (dev == NULL) {
        return NULL;
    }
    SDL_zero(tci);
    tci.type = SDL_GPU_TEXTURETYPE_2D;
    tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    tci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    tci.width = (Uint32)w;
    tci.height = (Uint32)h;
    tci.layer_count_or_depth = 1;
    tci.num_levels = 1;
    return SDL_CreateGPUTexture(dev, &tci);
}

void *PsxHw_CreateMsaa(int w, int h, int samples) {
    SDL_GPUTextureCreateInfo tci;
    int slot = msaa_slot_for(samples);

    if (dev == NULL || slot == 0) {
        return NULL;
    }
    SDL_zero(tci);
    tci.type = SDL_GPU_TEXTURETYPE_2D;
    tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    tci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    tci.width = (Uint32)w;
    tci.height = (Uint32)h;
    tci.layer_count_or_depth = 1;
    tci.num_levels = 1;
    tci.sample_count = k_msaa_sc[slot];
    return SDL_CreateGPUTexture(dev, &tci);
}

void *PsxHw_CreateDepth(int w, int h, int samples) {
    SDL_GPUTextureCreateInfo tci;
    int slot = msaa_slot_for(samples);

    if (dev == NULL) {
        return NULL;
    }
    SDL_zero(tci);
    tci.type = SDL_GPU_TEXTURETYPE_2D;
    tci.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    tci.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    tci.width = (Uint32)w;
    tci.height = (Uint32)h;
    tci.layer_count_or_depth = 1;
    tci.num_levels = 1;
    tci.sample_count = k_msaa_sc[slot];
    return SDL_CreateGPUTexture(dev, &tci);
}

void PsxHw_Release(void *tex) {
    if (dev != NULL) {
        SDL_ReleaseGPUTexture(dev, tex);
    }
}

void PsxHw_MarkDirty(int y, int h) {
    int y1 = y + h;

    if (h <= 0) {
        return;
    }
    if (y < 0 || y1 > PSXGPU_VRAM_H) {
        y = 0;
        y1 = PSXGPU_VRAM_H;
    }
    if (dirty_y0 >= dirty_y1) {
        dirty_y0 = y;
        dirty_y1 = y1;
    } else {
        dirty_y0 = y < dirty_y0 ? y : dirty_y0;
        dirty_y1 = y1 > dirty_y1 ? y1 : dirty_y1;
    }
}

/* ---- queue to triangles ---- */

static void emit(Ctx *x, PsxHdSurf *s, int pipe, int ztest,
                 SDL_GPUTexture *tex, int tex_slot, SDL_GPUSampler *smp,
                 const SDL_Rect *scin, const Vert *v, int n) {
    Draw *d = x->ndraws > 0 ? &x->draws[x->ndraws - 1] : NULL;
    SDL_Rect scr = *scin, *sc = &scr;
    int i;

    if (x->ox != 0 || x->oy != 0) {
        /* PR.34: a target whose origin is surface pixel (ox, oy) */
        sc->x -= x->ox;
        sc->y -= x->oy;
        if (sc->x < 0) {
            sc->w += sc->x;
            sc->x = 0;
        }
        if (sc->y < 0) {
            sc->h += sc->y;
            sc->y = 0;
        }
        if (sc->w <= 0 || sc->h <= 0) {
            return;
        }
    }
    if (x->nverts + n > x->verts_cap) {
        int cap = x->verts_cap ? x->verts_cap * 2 : 1 << 16;
        Vert *nv;
        while (cap < x->nverts + n) {
            cap *= 2;
        }
        nv = realloc(x->verts, (size_t)cap * sizeof(Vert));
        if (nv == NULL) {
            return;
        }
        x->verts = nv;
        x->verts_cap = cap;
    }
    if (d == NULL || d->s != s || d->pipe != pipe || d->ztest != ztest ||
        d->tex != tex || d->tex_slot != tex_slot || d->smp != smp ||
        d->scissor.x != sc->x || d->scissor.y != sc->y ||
        d->scissor.w != sc->w || d->scissor.h != sc->h) {
        if (x->ndraws == x->draws_cap) {
            int cap = x->draws_cap ? x->draws_cap * 2 : 1024;
            Draw *nd = realloc(x->draws, (size_t)cap * sizeof(Draw));
            if (nd == NULL) {
                return;
            }
            x->draws = nd;
            x->draws_cap = cap;
        }
        d = &x->draws[x->ndraws++];
        d->s = s;
        d->pipe = pipe;
        d->ztest = ztest;
        d->tex = tex;
        d->tex_slot = tex_slot;
        d->smp = smp;
        d->scissor = *sc;
        d->first = (Uint32)x->nverts;
        d->count = 0;
    }
    memcpy(&x->verts[x->nverts], v, (size_t)n * sizeof(Vert));
    for (i = 0; i < n && (x->ox != 0 || x->oy != 0); i++) {
        x->verts[x->nverts + i].x -= (float)x->ox;
        x->verts[x->nverts + i].y -= (float)x->oy;
    }
    x->nverts += n;
    d->count += (Uint32)n;
}

/* Emits n vertices once, or twice for a textured semi-transparent primitive (opaque texels, then
 * semi-transparent texels blended). */
static void emit_prim(Ctx *x, const PsxHdCmd *c, int scale, Vert *v, int n, int textured, int ztest,
                      SDL_GPUTexture *tex, int tex_slot, SDL_GPUSampler *smp) {
    SDL_Rect sc;
    int x0, y0, x1, y1, i;

    PsxHd_CmdClipAt(c, scale, &x0, &y0, &x1, &y1);
    if (x0 > x1 || y0 > y1) {
        return;
    }
    sc.x = x0;
    sc.y = y0;
    sc.w = x1 - x0 + 1;
    sc.h = y1 - y0 + 1;
    if (!c->semi) {
        emit(x, c->s, 0, ztest, tex, tex_slot, smp, &sc, v, n);
        return;
    }
    if (textured) {
        for (i = 0; i < n; i++) {
            v[i].par[2] |= F_PASS(1);
        }
        emit(x, c->s, 0, ztest, tex, tex_slot, smp, &sc, v, n);
        for (i = 0; i < n; i++) {
            v[i].par[2] = (v[i].par[2] ^ (F_PASS(1) ^ F_PASS(2))) | F_ABR(c->abr & 3);
        }
    } else {
        for (i = 0; i < n; i++) {
            v[i].par[2] |= F_PASS(2) | F_ABR(c->abr & 3);
        }
    }
    emit(x, c->s, 1 + c->abr, 0, tex, tex_slot, smp, &sc, v, n);
}

static uint32_t tex_bits(const PsxTex *t) {
    return (uint32_t)t->mode | (t->raw ? 4u : 0u) | 8u | (uint32_t)(t->tx / 64) << 4 | (uint32_t)(t->ty / 256) << 8 |
           (uint32_t)(t->cx / 16) << 9 | (uint32_t)t->cy << 15;
}

static uint32_t win_bits(const PsxGpuState *st) {
    return (uint32_t)(st->tw_mask_x / 8) | (uint32_t)(st->tw_mask_y / 8) << 5 | (uint32_t)(st->tw_off_x / 8) << 10 |
           (uint32_t)(st->tw_off_y / 8) << 15;
}

static void set_par(Vert *v, int n, uint32_t tex, uint32_t win, uint32_t fl, uint32_t lim) {
    int i;

    for (i = 0; i < n; i++) {
        v[i].par[0] = tex;
        v[i].par[1] = win;
        v[i].par[2] = fl;
        v[i].par[3] = lim;
    }
}

static void tri(Ctx *x, const PsxHdCmd *c, int scale) {
    const PsxGpuState *st = &c->st;
    const PsxTex *t = c->textured ? &c->tex : NULL;
    PsxHdSurf *s = c->s;
    float ox = (float)(s->x - s->m), oy = (float)s->y, S = (float)scale;
    const PsxVtx *p = c->v;
    int has_z = p[0].pz > 0 && p[1].pz > 0 && p[2].pz > 0;
    int persp = t != NULL && PsxHd_PgxpTex() && has_z;
    int ztest = PsxHd_PgxpZbuf() && !c->no_zbuf && has_z;
    int block = 0;
    uint32_t fl = 0, lim = 0;
    Vert v[3];
    float a = x->alpha, k = 1.0f - x->alpha;
    int blend = a < 1.0f && c->blend, shift = a < 1.0f && !c->precise && (c->dx != 0 || c->dy != 0);
    int i;

    if (t != NULL && !c->precise && !persp) {
        /* no cross terms in the mapping (du / dy = dv / dx = 0): sprite-like, read at the 1x pixel */
        int64_t dudy = (int64_t)p[0].u * (p[2].x - p[1].x) + (int64_t)p[1].u * (p[0].x - p[2].x) +
                       (int64_t)p[2].u * (p[1].x - p[0].x);
        int64_t dvdx = (int64_t)p[0].v * (p[2].y - p[1].y) + (int64_t)p[1].v * (p[0].y - p[2].y) +
                       (int64_t)p[2].v * (p[1].y - p[0].y);
        block = dudy == 0 && dvdx == 0;
    }
    if (PsxHd_TrueColor()) {
        fl |= F_TRUECOLOR;
    } else if (st->dither && (c->gouraud || (t != NULL && !t->raw))) {
        fl |= F_DITHER;
    }
    if (block) {
        int umin = p[0].u < p[1].u ? p[0].u : p[1].u, umax = p[0].u > p[1].u ? p[0].u : p[1].u;
        /* PR.34: a moved 2D layer triangle: no 1x block rule (see rect), the clamp stays */
        umin = p[2].u < umin ? p[2].u : umin;
        umax = p[2].u > umax ? p[2].u : umax;
        fl |= (shift ? 0 : F_BLOCK) | F_CLAMP;
        lim = (uint32_t)umin | (uint32_t)umax << 8;
    }
    if (st->set_mask) {
        fl |= F_SETMASK;
    }
    for (i = 0; i < 3; i++) {
        const PsxVtx *q = c->gouraud ? &p[i] : &p[0];
        if (blend) {
            /* PR.34: between the frame before (q) and this frame (p) */
            v[i].x = (p[i].qx * k + p[i].px * a - ox) * S + 0.5f;
            v[i].y = (p[i].qy * k + p[i].py * a - oy) * S + 0.5f;
        } else if (c->precise) {
            v[i].x = (p[i].px - ox) * S + 0.5f;
            v[i].y = (p[i].py - oy) * S + 0.5f;
        } else if (shift) {
            /* PR.34: a 2D layer moved by its scroll (backend/psxgpu_hd.c PsxHd_SmoothLayer) */
            v[i].x = ((float)p[i].x + c->dx * k - ox) * S + 0.5f;
            v[i].y = ((float)p[i].y + c->dy * k - oy) * S + 0.5f;
        } else {
            v[i].x = ((float)p[i].x - ox) * S + 0.5f;
            v[i].y = ((float)p[i].y - oy) * S + 0.5f;
        }
        float zval = blend ? (p[i].qz * k + p[i].pz * a) : p[i].pz;
        float iz = 0.0f;
        if (has_z && zval > 0.0f) {
            iz = 1.0f / zval;
            if (iz < 1e-6f) iz = 1e-6f;
            if (iz > 1.0f) iz = 1.0f;
        }
        v[i].z = iz;
        v[i].w = persp ? zval : 1.0f;
        v[i].u = (float)p[i].u;
        v[i].v = (float)p[i].v;
        v[i].r = (uint8_t)q->r;
        v[i].g = (uint8_t)q->g;
        v[i].b = (uint8_t)q->b;
        v[i].a = 0;
    }
    SDL_GPUTexture *hw_tex = NULL;
    SDL_GPUSampler *hw_smp = NULL;
    if (t != NULL && (x == &game_ctx || (x == &win_ctx && smp_hd_clamp != NULL))) {
        int want_filter = (!block) && (PsxTex_Mipmaps() || PsxTex_Anisotropy() > 1);
        int want_hd = PsxTex_HdEnabled();
        int want_dump = (x == &game_ctx) && PsxTex_DumpEnabled();
        if (want_filter || want_hd || want_dump) {
            int umin = p[0].u, umax = p[0].u, vmin = p[0].v, vmax = p[0].v;
            PsxTexResolved res;
            int rc;
            for (i = 1; i < 3; i++) {
                if (p[i].u < umin) umin = p[i].u;
                if (p[i].u > umax) umax = p[i].u;
                if (p[i].v < vmin) vmin = p[i].v;
                if (p[i].v > vmax) vmax = p[i].v;
            }
            if (x == &game_ctx) {
                rc = PsxTex_ResolveForDraw(t->mode, t->tx, t->ty, t->cx, t->cy,
                                           st->tw_mask_x, st->tw_mask_y, st->tw_off_x, st->tw_off_y,
                                           umin, vmin, umax, vmax,
                                           !want_filter, want_dump, &res);
            } else {
                rc = PsxTex_ResolveForReplay(t->mode, t->tx, t->ty, t->cx, t->cy,
                                             st->tw_mask_x, st->tw_mask_y, st->tw_off_x, st->tw_off_y,
                                             umin, vmin, umax, vmax,
                                             !want_filter, &res);
            }
            if (rc > 0 && res.gpu_tex != NULL && !(c->semi && res.semi_class == PSXTEX_SEMI_MIXED)) {
                if (res.is_hd) fl &= ~F_BLOCK;
                fl |= F_HWTEX;
                if (res.semi_class == PSXTEX_SEMI_ALL) fl |= F_HWTEX_SEMI;
                if (res.is_hd || want_filter) fl |= F_HWTEX_HD;
                for (i = 0; i < 3; i++) {
                    if (block && res.is_hd) {
                        PsxTex_MapAtlasUv(&res, (float)umin, (float)vmin, (float)umax, (float)vmax,
                                          v[i].u, v[i].v, &v[i].u, &v[i].v);
                    } else {
                        PsxTex_MapPolyUv(&res, v[i].u, v[i].v, &v[i].u, &v[i].v);
                    }
                }
                hw_tex = (SDL_GPUTexture *)res.gpu_tex;
                hw_smp = res.is_hd ? (res.wrap ? smp_hd_repeat : smp_hd_clamp)
                                   : (res.wrap ? smp_ps1_repeat : smp_ps1_clamp);
            }
        }
    }
    set_par(v, 3, t != NULL ? tex_bits(t) : 0, win_bits(st), fl, lim);
    emit_prim(x, c, scale, v, 3, t != NULL, ztest, hw_tex, -1, hw_smp);
}

/* Two triangles of the quad a b c d (a b on one side, c d on the other). */
static void quad(Vert *o, const Vert *a, const Vert *b, const Vert *c, const Vert *d) {
    o[0] = *a;
    o[1] = *b;
    o[2] = *c;
    o[3] = *b;
    o[4] = *c;
    o[5] = *d;
}

static void corner(Vert *v, float x, float y, float u, float t, int r, int g, int b) {
    memset(v, 0, sizeof(*v));
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->w = 1.0f;
    v->u = u;
    v->v = t;
    v->r = (uint8_t)r;
    v->g = (uint8_t)g;
    v->b = (uint8_t)b;
}

static void rect(Ctx *x, const PsxHdCmd *c, int scale) {
    const PsxGpuState *st = &c->st;
    const PsxTex *t = c->textured ? &c->tex : NULL;
    PsxHdSurf *s = c->s;
    float back = x->alpha < 1.0f ? 1.0f - x->alpha : 0.0f; /* PR.34: a 2D layer moved by its scroll */
    float x0 = (float)((c->x0 - (s->x - s->m)) * scale) + c->dx * back * (float)scale;
    float y0 = (float)((c->y0 - s->y) * scale) + c->dy * back * (float)scale;
    float x1 = x0 + (float)(c->w * scale), y1 = y0 + (float)(c->h * scale);
    /* the texel of 1x column xx is u0 + xx (u0 - xx flipped: the left edge one texel up) */
    float ul = st->flip_x ? (float)(c->u0 + 1) : (float)c->u0;
    float ur = st->flip_x ? (float)(c->u0 + 1 - c->w) : (float)(c->u0 + c->w);
    float vt = st->flip_y ? (float)(c->v0 + 1) : (float)c->v0;
    float vb = st->flip_y ? (float)(c->v0 + 1 - c->h) : (float)(c->v0 + c->h);
    Vert k[4], v[6];

    uint32_t fl = F_BLOCK, lim = 0;

    corner(&k[0], x0, y0, ul, vt, c->r, c->g, c->b);
    corner(&k[1], x1, y0, ur, vt, c->r, c->g, c->b);
    corner(&k[2], x0, y1, ul, vb, c->r, c->g, c->b);
    corner(&k[3], x1, y1, ur, vb, c->r, c->g, c->b);
    quad(v, &k[0], &k[1], &k[2], &k[3]);
    if (back > 0.0f && (c->dx != 0 || c->dy != 0)) {
        /* PR.34: moved by a fraction of a 1x pixel. The block rule reads the texel of the 1x
         * pixel grid of the surface, which is not the rect's grid any more: at the edges it read
         * one texel outside the rect (black seams between the city map strips). The texels move
         * with the rect instead, kept inside its columns. */
        fl = 0;
        if (!st->flip_x) {
            fl = F_CLAMP;
            lim = (uint32_t)(c->u0 & 255) | (uint32_t)((c->u0 + c->w - 1) & 255) << 8;
        }
    }
    {
        SDL_GPUTexture *hw_tex = NULL;
        SDL_GPUSampler *hw_smp = NULL;
        uint32_t rfl = fl | (st->set_mask ? F_SETMASK : 0) | (PsxHd_TrueColor() ? F_TRUECOLOR : 0);
        if (t != NULL && (x == &game_ctx || (x == &win_ctx && smp_hd_clamp != NULL))) {
            int want_hd = PsxTex_HdEnabled();
            int want_dump = (x == &game_ctx) && PsxTex_DumpEnabled();
            if (want_hd || want_dump) {
                int u0 = (int)(ul < ur ? ul : ur), u1 = (int)(ul > ur ? ul : ur);
                int v0 = (int)(vt < vb ? vt : vb), v1 = (int)(vt > vb ? vt : vb);
                PsxTexResolved res;
                int rc;
                if (x == &game_ctx) {
                    rc = PsxTex_ResolveForDraw(t->mode, t->tx, t->ty, t->cx, t->cy,
                                               st->tw_mask_x, st->tw_mask_y, st->tw_off_x, st->tw_off_y,
                                               u0, v0, u1, v1, 1, want_dump, &res);
                } else {
                    rc = PsxTex_ResolveForReplay(t->mode, t->tx, t->ty, t->cx, t->cy,
                                                 st->tw_mask_x, st->tw_mask_y, st->tw_off_x, st->tw_off_y,
                                                 u0, v0, u1, v1, 1, &res);
                }
                if (rc > 0 && res.gpu_tex != NULL && res.is_hd &&
                    !(c->semi && res.semi_class == PSXTEX_SEMI_MIXED)) {
                    rfl = (rfl & ~F_BLOCK) | F_HWTEX | F_HWTEX_HD;
                    if (res.semi_class == PSXTEX_SEMI_ALL) rfl |= F_HWTEX_SEMI;
                    for (int j = 0; j < 6; j++) {
                        PsxTex_MapAtlasUv(&res, (float)u0, (float)v0, (float)u1, (float)v1,
                                          v[j].u, v[j].v, &v[j].u, &v[j].v);
                    }
                    hw_tex = (SDL_GPUTexture *)res.gpu_tex;
                    hw_smp = res.wrap ? smp_hd_repeat : smp_hd_clamp;
                }
            }
        }
        set_par(v, 6, t != NULL ? tex_bits(t) : 0, win_bits(st), rfl, lim);
        emit_prim(x, c, scale, v, 6, t != NULL, 0, hw_tex, -1, hw_smp);
    }
}

/* A line S pixels thick: a parallelogram from the first end pixel's block to the last one's
 * along the major axis, S wide across it (backend/psxgpu_hd.c draw_line). */
static void line(Ctx *x, const PsxHdCmd *c, int scale) {
    const PsxGpuState *st = &c->st;
    PsxHdSurf *s = c->s;
    const PsxVtx *a = &c->v[0], *b = &c->v[1];
    int dx = b->x - a->x, dy = b->y - a->y;
    int xmajor = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy);
    float S = (float)scale;
    float ax, ay, bx, by;
    const PsxVtx *ca, *cb;
    Vert k[4], v[6];

    if ((xmajor && dx < 0) || (!xmajor && dy < 0)) {
        const PsxVtx *tmp = a;
        a = b;
        b = tmp;
    }
    ca = a;
    cb = c->gouraud ? b : &c->v[0];
    if (!c->gouraud) {
        ca = &c->v[0];
    }
    ax = (float)(a->x - (s->x - s->m)) * S;
    ay = (float)(a->y - s->y) * S;
    bx = (float)(b->x - (s->x - s->m)) * S;
    by = (float)(b->y - s->y) * S;
    if (x->alpha < 1.0f && c->blend) {
        /* PR.34: moved back by the end points' move since the frame before */
        float k = 1.0f - x->alpha;

        ax += (a->qx - a->px) * k * S;
        ay += (a->qy - a->py) * k * S;
        bx += (b->qx - b->px) * k * S;
        by += (b->qy - b->py) * k * S;
    }
    if (xmajor) {
        corner(&k[0], ax, ay, 0, 0, ca->r, ca->g, ca->b);
        corner(&k[1], ax, ay + S, 0, 0, ca->r, ca->g, ca->b);
        corner(&k[2], bx + S, by, 0, 0, cb->r, cb->g, cb->b);
        corner(&k[3], bx + S, by + S, 0, 0, cb->r, cb->g, cb->b);
    } else {
        corner(&k[0], ax, ay, 0, 0, ca->r, ca->g, ca->b);
        corner(&k[1], ax + S, ay, 0, 0, ca->r, ca->g, ca->b);
        corner(&k[2], bx, by + S, 0, 0, cb->r, cb->g, cb->b);
        corner(&k[3], bx + S, by + S, 0, 0, cb->r, cb->g, cb->b);
    }
    quad(v, &k[0], &k[1], &k[2], &k[3]);
    set_par(v, 6, 0, 0,
            (PsxHd_TrueColor() ? F_TRUECOLOR : (st->dither && c->gouraud ? F_DITHER : 0)) |
                (st->set_mask ? F_SETMASK : 0),
            0);
    emit_prim(x, c, scale, v, 6, 0, 0, NULL, -1, NULL);
}

/* Fill (kind 1, colour in VRAM format) or VRAM copy (kind 2) of the surface pixel rect x0, y0,
 * w, h; the copy reads VRAM from u0, v0. */
static void transfer(Ctx *x, const PsxHdCmd *c, int scale) {
    PsxHdSurf *s = c->s;
    float x0 = (float)c->x0, y0 = (float)c->y0, x1 = x0 + (float)c->w, y1 = y0 + (float)c->h;
    int r = (c->r & 31) << 3, g = ((c->r >> 5) & 31) << 3, b = ((c->r >> 10) & 31) << 3;
    float u0 = (float)c->u0, v0 = (float)c->v0;
    float u1 = u0 + (float)c->w / (float)scale, v1 = v0 + (float)c->h / (float)scale;
    SDL_Rect sc;
    Vert k[4], v[6];

    sc.x = 0;
    sc.y = 0;
    sc.w = (s->w + 2 * s->m) * scale;
    sc.h = s->h * scale;
    corner(&k[0], x0, y0, u0, v0, r, g, b);
    corner(&k[1], x1, y0, u1, v0, r, g, b);
    corner(&k[2], x0, y1, u0, v1, r, g, b);
    corner(&k[3], x1, y1, u1, v1, r, g, b);
    quad(v, &k[0], &k[1], &k[2], &k[3]);
    set_par(v, 6, 0, 0, F_KIND(c->type == PSXHD_FILL ? 1 : 2) | F_BLOCK, 0);
    emit(x, s, 0, 0, NULL, -1, NULL, &sc, v, 6);
}

/* ---- batch ---- */

/* PG.10 b3: submits cmd, then waits for the previous submission (normally done long ago). The
 * wait lets SDL_GPU recycle finished command buffers and cycled transfer buffers; without it they
 * piled up whenever the SDL renderer did not present (headless runs, a window held by a drag):
 * about 115 MB per second at 2x.
 * PR.36: the wait is for the submission FENCES - 1 back, not the one just before. With smooth
 * frames a game frame submits three times (draw, base copy, VRAM copy), behind the window
 * thread's pictures on the same GPU queue: waiting for the previous one made every game frame wait
 * for its own drawing and the window's queued pictures, and the game slowed down on slower GPUs and
 * with the speed-up. Fences are released only after a wait: releasing one early once
 * SDL_QueryGPUFence said done crashed SDL's Vulkan backend (uniform buffer pool) in long runs. */
static void submit_ctx(Ctx *x, SDL_GPUCommandBuffer *cmd) {
    SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);

    if (x->nfences == FENCES) {
        SDL_WaitForGPUFences(dev, true, &x->fences[0], 1);
        SDL_ReleaseGPUFence(dev, x->fences[0]);
        memmove(&x->fences[0], &x->fences[1], (FENCES - 1) * sizeof(x->fences[0]));
        x->nfences--;
    }
    if (fence != NULL) {
        x->fences[x->nfences++] = fence;
    }
}

/* every submission of x done (shutdown) */
static void drain_ctx(Ctx *x) {
    if (x->nfences > 0) {
        SDL_WaitForGPUFences(dev, true, x->fences, (Uint32)x->nfences);
    }
    while (x->nfences > 0) {
        SDL_ReleaseGPUFence(dev, x->fences[--x->nfences]);
    }
}

static void submit(SDL_GPUCommandBuffer *cmd) {
    submit_ctx(&game_ctx, cmd);
}

/* The dirty VRAM rows (game thread only, with_vram) and x's vertices to the GPU. */
static int upload(Ctx *x, SDL_GPUCopyPass *copy, int with_vram) {
    if (with_vram && dirty_y0 < dirty_y1) {
        Uint8 *m = SDL_MapGPUTransferBuffer(dev, vram_tb, true);
        SDL_GPUTransferBufferLocation src;
        SDL_GPUBufferRegion dst;

        if (m == NULL) {
            return 0;
        }
        memcpy(m + (size_t)dirty_y0 * ROW_BYTES, PsxGpu_Vram[dirty_y0], (size_t)(dirty_y1 - dirty_y0) * ROW_BYTES);
        SDL_UnmapGPUTransferBuffer(dev, vram_tb);
        src.transfer_buffer = vram_tb;
        src.offset = (Uint32)dirty_y0 * ROW_BYTES;
        dst.buffer = vram_buf;
        dst.offset = (Uint32)dirty_y0 * ROW_BYTES;
        dst.size = (Uint32)(dirty_y1 - dirty_y0) * ROW_BYTES;
        SDL_UploadToGPUBuffer(copy, &src, &dst, false);
        dirty_y0 = dirty_y1 = 0;
    }
    if (x->nverts > 0) {
        Uint32 bytes = (Uint32)x->nverts * sizeof(Vert);
        SDL_GPUTransferBufferLocation src;
        SDL_GPUBufferRegion dst;
        void *m;

        if (bytes > x->vcap) {
            SDL_GPUBufferCreateInfo bi;
            SDL_GPUTransferBufferCreateInfo ti;
            Uint32 cap = x->vcap ? x->vcap : 1u << 20;

            while (cap < bytes) {
                cap *= 2;
            }
            if (x->vbuf != NULL) {
                SDL_ReleaseGPUBuffer(dev, x->vbuf);
                SDL_ReleaseGPUTransferBuffer(dev, x->vtb);
            }
            SDL_zero(bi);
            bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
            bi.size = cap;
            x->vbuf = SDL_CreateGPUBuffer(dev, &bi);
            SDL_zero(ti);
            ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
            ti.size = cap;
            x->vtb = SDL_CreateGPUTransferBuffer(dev, &ti);
            x->vcap = cap;
            if (x->vbuf == NULL || x->vtb == NULL) {
                printf("[gpu] GPU renderer: vertex buffer failed: %s\n", SDL_GetError());
                x->vcap = 0;
                return 0;
            }
        }
        m = SDL_MapGPUTransferBuffer(dev, x->vtb, true);
        if (m == NULL) {
            return 0;
        }
        memcpy(m, x->verts, bytes);
        SDL_UnmapGPUTransferBuffer(dev, x->vtb);
        src.transfer_buffer = x->vtb;
        src.offset = 0;
        dst.buffer = x->vbuf;
        dst.offset = 0;
        dst.size = bytes;
        SDL_UploadToGPUBuffer(copy, &src, &dst, true);
    }
    return 1;
}

/* The commands as triangles into x (vertices and draws). */
static void build(Ctx *x, const PsxHdCmd *q, int n, int scale) {
    static int warned;
    int i;

    x->nverts = 0;
    x->ndraws = 0;
    for (i = 0; i < n; i++) {
        const PsxHdCmd *c = &q[i];

        if (c->st.check_mask && !warned) {
            warned = 1;
            printf("[gpu] GPU renderer: mask check not supported (logged once)\n");
        }
        switch (c->type) {
        case PSXHD_TRI:
            tri(x, c, scale);
            break;
        case PSXHD_RECT:
            rect(x, c, scale);
            break;
        case PSXHD_LINE:
            line(x, c, scale);
            break;
        default:
            transfer(x, c, scale);
            break;
        }
    }
}

/* x's draws into their surfaces' textures (target NULL) or all into target (tw x th, the
 * window thread's smooth picture), textures from vram. */
static void draw_built(Ctx *x, SDL_GPUCommandBuffer *cmd, int scale, SDL_GPUBuffer *vram, void *target, void *base,
                       int tw, int th, int target_slot) {
    SDL_GPURenderPass *pass = NULL;
    PsxHdSurf *cur = NULL;
    SDL_GPUTexture *cur_tex = NULL;
    SDL_GPUSampler *cur_smp = NULL;
    int curpipe = -1, cur_depth = 0, cur_slot = 0, i;
    int want_depth = PsxHd_PgxpZbuf();

    for (i = 0; i < x->ndraws; i++) {
        const Draw *d = &x->draws[i];
        SDL_GPUTexture *btex;
        SDL_GPUSampler *bsmp;
        int pkey;

        if (pass == NULL || (target == NULL && d->s != cur)) {
            SDL_GPUColorTargetInfo ct;
            SDL_GPUDepthStencilTargetInfo dt;
            SDL_GPUBufferBinding vb;
            SDL_FColor half = { 0.5f, 0.5f, 0.5f, 0.5f };
            float size[2];
            int par[4] = { scale, x->ox, x->oy, 0 };

            if (pass != NULL) {
                SDL_EndGPURenderPass(pass);
            }
            cur = d->s;
            cur_depth = 0;
            cur_slot = target == NULL ? (cur->mstex != NULL ? msaa_slot_for(cur->msaa_samples) : 0) : target_slot;
            if (want_depth) {
                if (target == NULL) {
                    if (cur->ztex == NULL) {
                        cur->ztex = PsxHw_CreateDepth((cur->w + 2 * cur->m) * scale, cur->h * scale,
                                                      cur_slot > 0 ? cur->msaa_samples : 1);
                    }
                    if (cur->ztex != NULL) {
                        SDL_zero(dt);
                        dt.texture = cur->ztex;
                        dt.load_op = cur->zclear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
                        dt.clear_depth = 0.0f;
                        dt.store_op = SDL_GPU_STOREOP_STORE;
                        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
                        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
                        cur->zclear = 0;
                        cur_depth = 1;
                    }
                } else {
                    if (win_ztex == NULL || win_zw != tw || win_zh != th || win_z_slot != cur_slot) {
                        if (win_ztex != NULL) {
                            SDL_ReleaseGPUTexture(dev, win_ztex);
                        }
                        win_ztex = PsxHw_CreateDepth(tw, th, k_msaa_val[cur_slot]);
                        win_zw = win_ztex != NULL ? tw : 0;
                        win_zh = win_ztex != NULL ? th : 0;
                        win_z_slot = win_ztex != NULL ? cur_slot : 0;
                    }
                    if (win_ztex != NULL) {
                        SDL_zero(dt);
                        dt.texture = win_ztex;
                        dt.load_op = SDL_GPU_LOADOP_CLEAR;
                        dt.clear_depth = 0.0f;
                        dt.store_op = SDL_GPU_STOREOP_DONT_CARE;
                        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
                        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
                        cur_depth = 1;
                    }
                }
            }
            SDL_zero(ct);
            if (target == NULL && cur_slot > 0) {
                ct.texture = cur->mstex;
                ct.resolve_texture = cur->tex;
                ct.load_op = cur->msclear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
                ct.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
                cur->msclear = 0;
            } else if (target != NULL && cur_slot > 0) {
                ct.texture = win_mstex;
                ct.resolve_texture = target;
                ct.load_op = SDL_GPU_LOADOP_DONT_CARE;
                ct.store_op = SDL_GPU_STOREOP_RESOLVE;
            } else {
                ct.texture = target != NULL ? target : cur->tex;
                ct.load_op = SDL_GPU_LOADOP_LOAD;
                ct.store_op = SDL_GPU_STOREOP_STORE;
            }
            pass = SDL_BeginGPURenderPass(cmd, &ct, 1, cur_depth ? &dt : NULL);
            if (target != NULL && cur_slot > 0) {
                SDL_Rect full_sc = { 0, 0, tw, th };
                SDL_GPUTextureSamplerBinding btsb;
                SDL_SetGPUScissor(pass, &full_sc);
                SDL_BindGPUGraphicsPipeline(pass, cur_depth ? zcopy_pipes[cur_slot] : copy_pipes[cur_slot]);
                btsb.texture = base;
                btsb.sampler = sharpen_sampler;
                SDL_BindGPUFragmentSamplers(pass, 0, &btsb, 1);
                SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
            }
            vb.buffer = x->vbuf;
            vb.offset = 0;
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);
            SDL_BindGPUFragmentStorageBuffers(pass, 0, &vram, 1);
            SDL_SetGPUBlendConstants(pass, half);
            size[0] = target != NULL ? (float)tw : (float)((cur->w + 2 * cur->m) * scale);
            size[1] = target != NULL ? (float)th : (float)(cur->h * scale);
            SDL_PushGPUVertexUniformData(cmd, 0, size, sizeof(size));
            SDL_PushGPUFragmentUniformData(cmd, 0, par, sizeof(par));
            curpipe = -1;
            cur_tex = NULL;
            cur_smp = NULL;
        }
        btex = d->tex ? d->tex : (d->tex_slot >= 0 ? (SDL_GPUTexture *)PsxTex_GetGpuTex(d->tex_slot) : NULL);
        if (!btex) btex = dummy_tex;
        bsmp = d->smp ? d->smp : dummy_smp;
        if (btex != cur_tex || bsmp != cur_smp) {
            SDL_GPUTextureSamplerBinding tsb;
            tsb.texture = btex;
            tsb.sampler = bsmp;
            SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
            cur_tex = btex;
            cur_smp = bsmp;
        }
        pkey = (cur_slot << 5) | (cur_depth ? (d->pipe | (d->ztest ? 16 : 0)) : d->pipe);
        if (pkey != curpipe) {
            SDL_GPUGraphicsPipeline *p;
            curpipe = pkey;
            if (cur_depth) {
                p = (d->ztest && d->pipe == 0) ? zpipe_rw[cur_slot] : zpipes_none[cur_slot][d->pipe];
            } else {
                p = pipes[cur_slot][d->pipe];
            }
            SDL_BindGPUGraphicsPipeline(pass, p);
        }
        SDL_SetGPUScissor(pass, &d->scissor);
        SDL_DrawGPUPrimitives(pass, d->count, 1, d->first, 0);
    }
    if (pass != NULL) {
        SDL_EndGPURenderPass(pass);
    }
}

void PsxHw_Flush(const PsxHdCmd *q, int n, int scale) {
    Ctx *x = &game_ctx;
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUCopyPass *copy;

    if (dev == NULL) {
        return;
    }
    ensure_tex_samplers();
    PsxTex_BeginFrame();
    build(x, q, n, scale);
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        printf("[gpu] GPU renderer: no command buffer: %s\n", SDL_GetError());
        return;
    }
    copy = SDL_BeginGPUCopyPass(cmd);
    if (!upload(x, copy, 1)) {
        x->ndraws = 0;
    }
    PsxTex_UploadPending(dev, copy);
    SDL_EndGPUCopyPass(copy);
    PsxTex_GenerateMipmaps(cmd);
    draw_built(x, cmd, scale, vram_buf, NULL, NULL, 0, 0, 0);
    submit(cmd);
}

void *PsxHw_VramCopy(void *buf) {
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUCopyPass *copy;
    SDL_GPUBufferLocation from, to;

    if (dev == NULL) {
        return NULL;
    }
    if (buf == NULL) {
        SDL_GPUBufferCreateInfo bi;

        SDL_zero(bi);
        bi.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
        bi.size = VRAM_BYTES;
        buf = SDL_CreateGPUBuffer(dev, &bi);
        if (buf == NULL) {
            return NULL;
        }
    }
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        return buf;
    }
    copy = SDL_BeginGPUCopyPass(cmd);
    from.buffer = vram_buf;
    from.offset = 0;
    to.buffer = buf;
    to.offset = 0;
    SDL_CopyGPUBufferToBuffer(copy, &from, &to, VRAM_BYTES, false);
    SDL_EndGPUCopyPass(copy);
    submit(cmd);
    return buf;
}

void PsxHw_ReleaseBuffer(void *buf) {
    if (dev != NULL && buf != NULL) {
        SDL_ReleaseGPUBuffer(dev, buf);
    }
}

/* SDL_CopyGPUTextureToTexture of the rect x, y, w, h of src to dx, dy of dst in cmd */
static void copy_tex(SDL_GPUCommandBuffer *cmd, void *src, int x, int y, int w, int h, void *dst, int dx, int dy) {
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureLocation from, to;

    SDL_zero(from);
    from.texture = src;
    from.x = (Uint32)x;
    from.y = (Uint32)y;
    SDL_zero(to);
    to.texture = dst;
    to.x = (Uint32)dx;
    to.y = (Uint32)dy;
    SDL_CopyGPUTextureToTexture(copy, &from, &to, (Uint32)w, (Uint32)h, 1, false);
    SDL_EndGPUCopyPass(copy);
}

void PsxHw_Replay(const PsxHdCmd *q, int n, int scale, int ox, int oy, float alpha, void *vram, void *base, void *dst,
                  int w, int h) {
    Ctx *x = &win_ctx;
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUCopyPass *copy;
    int lock_tex, win_slot;

    if (dev == NULL || vram == NULL || base == NULL || dst == NULL) {
        return;
    }
    x->ox = ox;
    x->oy = oy;
    x->alpha = alpha;
    lock_tex = (smp_hd_clamp != NULL) && (PsxTex_HdEnabled() || PsxTex_Mipmaps() || PsxTex_Anisotropy() > 1);
    if (lock_tex) {
        PsxTex_LockReplay();
    }
    build(x, q, n, scale);
    win_slot = (n > 0 && q[0].s != NULL) ? msaa_slot_for(q[0].s->msaa_samples) : 0;
    if (win_slot > 0 && (copy_pipes[win_slot] == NULL || zcopy_pipes[win_slot] == NULL)) {
        win_slot = 0;
    }
    if (win_slot > 0 && x->ndraws > 0) {
        if (win_mstex == NULL || win_msw != w || win_msh != h || win_ms_slot != win_slot) {
            if (win_mstex != NULL) {
                SDL_ReleaseGPUTexture(dev, win_mstex);
            }
            win_mstex = PsxHw_CreateMsaa(w, h, k_msaa_val[win_slot]);
            win_msw = win_mstex != NULL ? w : 0;
            win_msh = win_mstex != NULL ? h : 0;
            win_ms_slot = win_mstex != NULL ? win_slot : 0;
        }
        if (win_mstex == NULL) {
            win_slot = 0;
        }
    } else {
        if (win_slot == 0 && win_mstex != NULL) {
            SDL_ReleaseGPUTexture(dev, win_mstex);
            win_mstex = NULL;
            win_msw = win_msh = win_ms_slot = 0;
        }
        win_slot = 0;
    }
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        if (lock_tex) {
            PsxTex_UnlockReplay();
        }
        return;
    }
    copy = SDL_BeginGPUCopyPass(cmd);
    if (!upload(x, copy, 0)) {
        x->ndraws = 0;
    }
    SDL_EndGPUCopyPass(copy);
    if (x->ndraws == 0) {
        win_slot = 0;
    }
    if (win_slot == 0) {
        copy_tex(cmd, base, 0, 0, w, h, dst, 0, 0);
    }
    draw_built(x, cmd, scale, vram, dst, base, w, h, win_slot);
    if (lock_tex) {
        PsxTex_UnlockReplay();
    }
    submit_ctx(x, cmd);
}

void PsxHw_Copy(void *src, int x, int y, int w, int h, void *dst) {
    SDL_GPUCommandBuffer *cmd;

    if (dev == NULL || src == NULL || dst == NULL) {
        return;
    }
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        return;
    }
    copy_tex(cmd, src, x, y, w, h, dst, 0, 0);
    submit(cmd);
}

/* PR.2b: the rect x, y, w, h of src sharpened (strength 1..100) into the top-left corner of dst. */
static void sharpen_ctx(Ctx *cx, void *src, int x, int y, int w, int h, void *dst, int strength) {
    SDL_GPUCommandBuffer *cmd;
    SDL_GPURenderPass *pass;
    SDL_GPUColorTargetInfo ct;
    SDL_GPUTextureSamplerBinding tsb;
    SDL_GPUViewport vp;
    SDL_Rect sc = { 0, 0, w, h };
    struct {
        int32_t origin[2], size[2];
        float sharpness, pad[3];
    } par = { { x, y }, { w, h }, strength / 100.0f, { 0, 0, 0 } };

    if (dev == NULL || src == NULL || dst == NULL) {
        return;
    }
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        return;
    }
    SDL_zero(ct);
    ct.texture = dst;
    ct.load_op = SDL_GPU_LOADOP_LOAD;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    pass = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
    vp.x = 0;
    vp.y = 0;
    vp.w = (float)w;
    vp.h = (float)h;
    vp.min_depth = 0;
    vp.max_depth = 1;
    SDL_SetGPUViewport(pass, &vp);
    SDL_SetGPUScissor(pass, &sc);
    SDL_BindGPUGraphicsPipeline(pass, sharpen_pipe);
    tsb.texture = src;
    tsb.sampler = sharpen_sampler;
    SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
    SDL_PushGPUFragmentUniformData(cmd, 0, &par, sizeof(par));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
    submit_ctx(cx, cmd);
}

void PsxHw_Sharpen(void *src, int x, int y, int w, int h, void *dst, int strength) {
    sharpen_ctx(&game_ctx, src, x, y, w, h, dst, strength);
}

void PsxHw_SharpenWin(void *src, int x, int y, int w, int h, void *dst, int strength) {
    sharpen_ctx(&win_ctx, src, x, y, w, h, dst, strength);
}

int PsxHw_Read(void *tex, int x, int y, int w, int h, uint32_t *out) {
    Uint32 bytes = (Uint32)w * (Uint32)h * 4;
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUCopyPass *copy;
    SDL_GPUTextureRegion src;
    SDL_GPUTextureTransferInfo dst;
    SDL_GPUFence *fence;
    const Uint8 *m;
    int i;

    if (dev == NULL || tex == NULL) {
        return 0;
    }
    if (bytes > read_cap) {
        SDL_GPUTransferBufferCreateInfo ti;

        if (read_tb != NULL) {
            SDL_ReleaseGPUTransferBuffer(dev, read_tb);
        }
        SDL_zero(ti);
        ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        ti.size = bytes;
        read_tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        read_cap = read_tb != NULL ? bytes : 0;
        if (read_tb == NULL) {
            return 0;
        }
    }
    cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (cmd == NULL) {
        return 0;
    }
    copy = SDL_BeginGPUCopyPass(cmd);
    SDL_zero(src);
    src.texture = tex;
    src.x = (Uint32)x;
    src.y = (Uint32)y;
    src.w = (Uint32)w;
    src.h = (Uint32)h;
    src.d = 1;
    SDL_zero(dst);
    dst.transfer_buffer = read_tb;
    dst.pixels_per_row = (Uint32)w;
    dst.rows_per_layer = (Uint32)h;
    SDL_DownloadFromGPUTexture(copy, &src, &dst);
    SDL_EndGPUCopyPass(copy);
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    if (fence == NULL) {
        return 0;
    }
    SDL_WaitForGPUFences(dev, true, &fence, 1);
    SDL_ReleaseGPUFence(dev, fence);
    m = SDL_MapGPUTransferBuffer(dev, read_tb, false);
    if (m == NULL) {
        return 0;
    }
    for (i = 0; i < w * h; i++) {
        out[i] = (uint32_t)m[i * 4] << 16 | (uint32_t)m[i * 4 + 1] << 8 | m[i * 4 + 2];
    }
    SDL_UnmapGPUTransferBuffer(dev, read_tb);
    return 1;
}
