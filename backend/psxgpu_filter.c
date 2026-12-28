#include "backend/psxgpu_filter.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef AC_HAVE_INSTALLER
#include "host/slang_ffi.h"
#endif

#define FILTER_MAX_PRESETS 512
#define FILTER_MAX_DEPTH 6
#define FILTER_PATH_CAP 512
#define FILTER_LABEL_CAP 64
#define FILTER_SAMPLER_SLOTS 12 /* 2 filters * 3 wraps * 2 mipmaps */
#define FILTER_MAX_PASS_DIM 8192u
#define FILTER_DS_STAGES 4

typedef struct {
    char rel[FILTER_PATH_CAP];
    char label[FILTER_LABEL_CAP];
} FilterEntry;

static char g_filters_dir[1024];
static char g_preset_req[FILTER_PATH_CAP];
static int g_preset_dirty = 0;

static FilterEntry g_presets[FILTER_MAX_PRESETS];
static int g_preset_count = 0;

#ifdef AC_HAVE_INSTALLER

typedef struct {
    float pos[4];
    float uv[2];
} FilterVert;

static const FilterVert k_quad_verts[8] = {
    /* Offscreen quad (indices 0..3) */
    { { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } },
    { { -1.0f,  1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f } },
    { {  1.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } },
    { {  1.0f,  1.0f, 0.0f, 1.0f }, { 1.0f, 1.0f } },
    /* Final quad (indices 4..7) */
    { {  0.0f,  0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } },
    { {  0.0f,  1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f } },
    { {  1.0f,  0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } },
    { {  1.0f,  1.0f, 0.0f, 1.0f }, { 1.0f, 1.0f } },
};

typedef struct {
    SDL_GPUGraphicsPipeline *pipe;
    AcSlangPassDesc desc;
    AcSlangBinding *bindings;
    SDL_GPUTexture *out_tex;
    uint32_t out_w;
    uint32_t out_h;
    uint32_t out_levels;
    SDL_GPUTexture *fb_tex;
    uint32_t fb_w;
    uint32_t fb_h;
    uint32_t fb_levels;
} FilterPassRt;

typedef struct {
    SDL_GPUTexture *tex;
    uint32_t w;
    uint32_t h;
    uint32_t levels;
} FilterLutRt;

static SDL_GPUDevice *g_dev = NULL;
static SDL_GPUBuffer *g_vbo = NULL;
static SDL_GPUSampler *g_samplers[FILTER_SAMPLER_SLOTS];

static AcSlangChain *g_chain = NULL;
static char g_loaded_path[1536];
static FilterPassRt *g_passes = NULL;
static int g_pass_count = 0;
static FilterLutRt *g_luts = NULL;
static int g_lut_count = 0;
static SDL_GPUTexture **g_hist = NULL;
static int g_hist_count = 0;
static int g_hist_head = 0;
static uint32_t g_hist_w = 0;
static uint32_t g_hist_h = 0;
static SDL_GPUTexture *g_orig_tex = NULL;
static uint32_t g_orig_w = 0;
static uint32_t g_orig_h = 0;
static uint32_t g_orig_levels = 0;
static SDL_GPUTexture *g_ds_tex[FILTER_DS_STAGES];
static uint32_t g_ds_w[FILTER_DS_STAGES];
static uint32_t g_ds_h[FILTER_DS_STAGES];
static int g_alloc_err_logged = 0;
static SDL_GPUTexture *g_final_tex = NULL;
static uint32_t g_final_w = 0;
static uint32_t g_final_h = 0;
static SDL_GPUTexture *g_black_tex = NULL;

static uint32_t calc_mip_levels(uint32_t w, uint32_t h) {
    uint32_t m = w > h ? w : h;
    uint32_t levels = 0;
    while (m > 0) {
        levels++;
        m >>= 1;
    }
    return levels > 0 ? levels : 1;
}

static SDL_GPUTextureFormat map_sdl_fmt(int fmt, int srgb_fb) {
    switch (fmt) {
    case AC_SLANG_FMT_R8G8B8A8_SRGB:      return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    case AC_SLANG_FMT_R16G16B16A16_FLOAT: return SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
    case AC_SLANG_FMT_R32G32B32A32_FLOAT: return SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;
    case AC_SLANG_FMT_R10G10B10A2_UNORM:  return SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
    case AC_SLANG_FMT_R16G16_FLOAT:       return SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
    case AC_SLANG_FMT_R8G8_UNORM:         return SDL_GPU_TEXTUREFORMAT_R8G8_UNORM;
    case AC_SLANG_FMT_R8_UNORM:           return SDL_GPU_TEXTUREFORMAT_R8_UNORM;
    default:
        return srgb_fb ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB
                       : SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    }
}

static SDL_GPUSampler *get_sampler(int filter, int wrap, int mipmap) {
    int f = filter ? 1 : 0;
    int w = (wrap >= 0 && wrap < 3) ? wrap : 0;
    int m = mipmap ? 1 : 0;
    int idx = (f * 3 + w) * 2 + m;
    if (g_samplers[idx]) {
        return g_samplers[idx];
    }
    SDL_GPUSamplerCreateInfo ci;
    SDL_zero(ci);
    ci.min_filter = f ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
    ci.mag_filter = ci.min_filter;
    ci.mipmap_mode = (m && f) ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    switch (w) {
    case AC_SLANG_WRAP_REPEAT:          ci.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT; break;
    case AC_SLANG_WRAP_MIRRORED_REPEAT: ci.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT; break;
    default:                            ci.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE; break;
    }
    ci.address_mode_v = ci.address_mode_u;
    ci.address_mode_w = ci.address_mode_u;
    ci.max_lod = m ? 16.0f : 0.0f;
    g_samplers[idx] = SDL_CreateGPUSampler(g_dev, &ci);
    return g_samplers[idx];
}

static SDL_GPUTexture *create_rt_tex(uint32_t w, uint32_t h, SDL_GPUTextureFormat fmt, uint32_t levels) {
    SDL_GPUTextureCreateInfo ci;
    SDL_zero(ci);
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = fmt;
    ci.width = w > 0 ? w : 1;
    ci.height = h > 0 ? h : 1;
    ci.layer_count_or_depth = 1;
    ci.num_levels = levels > 0 ? levels : 1;
    ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    return SDL_CreateGPUTexture(g_dev, &ci);
}

static void clear_tex_black(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *tex) {
    if (!cmd || !tex) {
        return;
    }
    SDL_GPUColorTargetInfo ct;
    SDL_zero(ct);
    ct.texture = tex;
    ct.load_op = SDL_GPU_LOADOP_CLEAR;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass *rp = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
    if (rp) {
        SDL_EndGPURenderPass(rp);
    }
}

static void release_chain_resources(void) {
    int i;
    if (g_dev) {
        if (g_passes) {
            for (i = 0; i < g_pass_count; i++) {
                if (g_passes[i].pipe) SDL_ReleaseGPUGraphicsPipeline(g_dev, g_passes[i].pipe);
                if (g_passes[i].out_tex) SDL_ReleaseGPUTexture(g_dev, g_passes[i].out_tex);
                if (g_passes[i].fb_tex) SDL_ReleaseGPUTexture(g_dev, g_passes[i].fb_tex);
                free(g_passes[i].bindings);
            }
        }
        if (g_luts) {
            for (i = 0; i < g_lut_count; i++) {
                if (g_luts[i].tex) SDL_ReleaseGPUTexture(g_dev, g_luts[i].tex);
            }
        }
        if (g_hist) {
            for (i = 0; i < g_hist_count; i++) {
                if (g_hist[i]) SDL_ReleaseGPUTexture(g_dev, g_hist[i]);
            }
        }
        if (g_orig_tex) {
            SDL_ReleaseGPUTexture(g_dev, g_orig_tex);
            g_orig_tex = NULL;
        }
        for (i = 0; i < FILTER_DS_STAGES; i++) {
            if (g_ds_tex[i]) {
                SDL_ReleaseGPUTexture(g_dev, g_ds_tex[i]);
                g_ds_tex[i] = NULL;
            }
            g_ds_w[i] = 0;
            g_ds_h[i] = 0;
        }
    }
    free(g_passes);
    g_passes = NULL;
    g_pass_count = 0;
    free(g_luts);
    g_luts = NULL;
    g_lut_count = 0;
    free(g_hist);
    g_hist = NULL;
    g_hist_count = 0;
    g_hist_head = 0;
    g_hist_w = 0;
    g_hist_h = 0;
    g_orig_w = 0;
    g_orig_h = 0;
    g_orig_levels = 0;
    g_alloc_err_logged = 0;
    if (g_chain) {
        ac_slang_free_chain(g_chain);
        g_chain = NULL;
    }
    g_loaded_path[0] = '\0';
}

static int upload_buffer_bytes(SDL_GPUBuffer *dst, const void *data, uint32_t size) {
    SDL_GPUTransferBufferCreateInfo tci;
    SDL_zero(tci);
    tci.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tci.size = size;
    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(g_dev, &tci);
    if (!tb) return 0;
    void *mapped = SDL_MapGPUTransferBuffer(g_dev, tb, false);
    if (!mapped) {
        SDL_ReleaseGPUTransferBuffer(g_dev, tb);
        return 0;
    }
    memcpy(mapped, data, size);
    SDL_UnmapGPUTransferBuffer(g_dev, tb);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(g_dev);
    SDL_GPUCopyPass *cp = cmd ? SDL_BeginGPUCopyPass(cmd) : NULL;
    if (!cp) {
        if (cmd) SDL_CancelGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(g_dev, tb);
        return 0;
    }
    SDL_GPUTransferBufferLocation src = { .transfer_buffer = tb, .offset = 0 };
    SDL_GPUBufferRegion reg = { .buffer = dst, .offset = 0, .size = size };
    SDL_UploadToGPUBuffer(cp, &src, &reg, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(g_dev, tb);
    return 1;
}

static SDL_GPUTexture *upload_lut_texture(const AcSlangLutDesc *lut) {
    if (!lut || !lut->rgba || lut->width == 0 || lut->height == 0) {
        return NULL;
    }
    uint32_t levels = lut->mipmap ? calc_mip_levels(lut->width, lut->height) : 1;
    SDL_GPUTextureCreateInfo ci;
    SDL_zero(ci);
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.width = lut->width;
    ci.height = lut->height;
    ci.layer_count_or_depth = 1;
    ci.num_levels = levels;
    ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | (levels > 1 ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET : 0);
    SDL_GPUTexture *tex = SDL_CreateGPUTexture(g_dev, &ci);
    if (!tex) {
        return NULL;
    }

    SDL_GPUTransferBufferCreateInfo tci;
    SDL_zero(tci);
    tci.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tci.size = (Uint32)lut->rgba_len;
    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(g_dev, &tci);
    if (!tb) {
        SDL_ReleaseGPUTexture(g_dev, tex);
        return NULL;
    }
    void *mapped = SDL_MapGPUTransferBuffer(g_dev, tb, false);
    if (!mapped) {
        SDL_ReleaseGPUTransferBuffer(g_dev, tb);
        SDL_ReleaseGPUTexture(g_dev, tex);
        return NULL;
    }
    memcpy(mapped, lut->rgba, lut->rgba_len);
    SDL_UnmapGPUTransferBuffer(g_dev, tb);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(g_dev);
    SDL_GPUCopyPass *cp = cmd ? SDL_BeginGPUCopyPass(cmd) : NULL;
    if (!cp) {
        if (cmd) SDL_CancelGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(g_dev, tb);
        SDL_ReleaseGPUTexture(g_dev, tex);
        return NULL;
    }
    SDL_GPUTextureTransferInfo tsrc;
    SDL_zero(tsrc);
    tsrc.transfer_buffer = tb;
    tsrc.pixels_per_row = lut->width;
    tsrc.rows_per_layer = lut->height;
    SDL_GPUTextureRegion dst;
    SDL_zero(dst);
    dst.texture = tex;
    dst.w = lut->width;
    dst.h = lut->height;
    dst.d = 1;
    SDL_UploadToGPUTexture(cp, &tsrc, &dst, false);
    SDL_EndGPUCopyPass(cp);
    if (levels > 1) {
        SDL_GenerateMipmapsForGPUTexture(cmd, tex);
    }
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(g_dev, tb);
    return tex;
}

static int resolve_preset_path(const char *req, char *out, size_t out_sz) {
    if (!req || !req[0] || SDL_strcasecmp(req, "off") == 0 || SDL_strcasecmp(req, "none") == 0) {
        out[0] = '\0';
        return 0;
    }
    if (req[0] == '/' || (req[0] && req[1] == ':')) {
        snprintf(out, out_sz, "%s", req);
        return 1;
    }
    if (g_filters_dir[0]) {
        snprintf(out, out_sz, "%s/%s", g_filters_dir, req);
        return 1;
    }
    snprintf(out, out_sz, "%s", req);
    return 1;
}

static int reload_preset_if_needed(void) {
    char full_path[1536];
    char err[512];
    AcSlangChainInfo info;
    int i;

    if (!g_preset_dirty) {
        return g_chain != NULL;
    }
    g_preset_dirty = 0;

    if (!resolve_preset_path(g_preset_req, full_path, sizeof(full_path))) {
        release_chain_resources();
        return 0;
    }
    if (g_chain && strcmp(full_path, g_loaded_path) == 0) {
        return 1;
    }

    release_chain_resources();
    err[0] = '\0';
    g_chain = ac_slang_load_preset(full_path, err, sizeof(err));
    if (!g_chain) {
        printf("[filter] failed to load '%s': %s\n", full_path, err[0] ? err : "unknown error");
        fflush(stdout);
        return 0;
    }

    if (!ac_slang_chain_info(g_chain, &info) || info.pass_count <= 0) {
        printf("[filter] invalid preset '%s' (no passes)\n", full_path);
        fflush(stdout);
        release_chain_resources();
        return 0;
    }

    g_pass_count = info.pass_count;
    g_passes = (FilterPassRt *)calloc((size_t)g_pass_count, sizeof(FilterPassRt));
    g_lut_count = info.lut_count;
    if (g_lut_count > 0) {
        g_luts = (FilterLutRt *)calloc((size_t)g_lut_count, sizeof(FilterLutRt));
    }
    g_hist_count = info.max_history;
    if (g_hist_count > 0) {
        g_hist = (SDL_GPUTexture **)calloc((size_t)g_hist_count, sizeof(SDL_GPUTexture *));
    }
    if (!g_passes || (g_lut_count > 0 && !g_luts) || (g_hist_count > 0 && !g_hist)) {
        release_chain_resources();
        return 0;
    }

    for (i = 0; i < g_lut_count; i++) {
        AcSlangLutDesc ld;
        if (!ac_slang_get_lut(g_chain, i, &ld)) {
            release_chain_resources();
            return 0;
        }
        g_luts[i].tex = upload_lut_texture(&ld);
        g_luts[i].w = ld.width;
        g_luts[i].h = ld.height;
        g_luts[i].levels = ld.mipmap ? calc_mip_levels(ld.width, ld.height) : 1;
        if (!g_luts[i].tex) {
            printf("[filter] LUT %d upload failed for '%s'\n", i, full_path);
            fflush(stdout);
            release_chain_resources();
            return 0;
        }
    }

    for (i = 0; i < g_pass_count; i++) {
        AcSlangPassDesc pd;
        int is_final = (i + 1 == g_pass_count);
        if (!ac_slang_get_pass(g_chain, i, &pd)) {
            release_chain_resources();
            return 0;
        }
        g_passes[i].desc = pd;
        if (pd.binding_count > 0) {
            g_passes[i].bindings = (AcSlangBinding *)calloc((size_t)pd.binding_count, sizeof(AcSlangBinding));
            if (!g_passes[i].bindings) {
                release_chain_resources();
                return 0;
            }
            ac_slang_get_pass_bindings(g_chain, i, g_passes[i].bindings, pd.binding_count);
        }

        SDL_GPUShaderCreateInfo vsi;
        SDL_zero(vsi);
        vsi.code = pd.vert_spv;
        vsi.code_size = pd.vert_spv_len;
        vsi.entrypoint = "main";
        vsi.format = SDL_GPU_SHADERFORMAT_SPIRV;
        vsi.stage = SDL_GPU_SHADERSTAGE_VERTEX;
        vsi.num_samplers = pd.vert_num_samplers;
        vsi.num_uniform_buffers = pd.vert_num_ubos;

        SDL_GPUShaderCreateInfo fsi;
        SDL_zero(fsi);
        fsi.code = pd.frag_spv;
        fsi.code_size = pd.frag_spv_len;
        fsi.entrypoint = "main";
        fsi.format = SDL_GPU_SHADERFORMAT_SPIRV;
        fsi.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
        fsi.num_samplers = pd.frag_num_samplers;
        fsi.num_uniform_buffers = pd.frag_num_ubos;

        SDL_GPUShader *vs = SDL_CreateGPUShader(g_dev, &vsi);
        SDL_GPUShader *fs = SDL_CreateGPUShader(g_dev, &fsi);
        if (!vs || !fs) {
            printf("[filter] pass %d shader creation failed for '%s': %s\n", i, full_path, SDL_GetError());
            fflush(stdout);
            if (vs) SDL_ReleaseGPUShader(g_dev, vs);
            if (fs) SDL_ReleaseGPUShader(g_dev, fs);
            release_chain_resources();
            return 0;
        }

        SDL_GPUVertexBufferDescription vbd;
        SDL_zero(vbd);
        vbd.slot = 0;
        vbd.pitch = sizeof(FilterVert);
        vbd.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute vattr[2];
        SDL_zero(vattr);
        vattr[0].location = 0;
        vattr[0].buffer_slot = 0;
        vattr[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vattr[0].offset = 0;
        vattr[1].location = 1;
        vattr[1].buffer_slot = 0;
        vattr[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vattr[1].offset = 16;

        SDL_GPUColorTargetDescription ctd;
        SDL_zero(ctd);
        ctd.format = is_final ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM : map_sdl_fmt(pd.format, pd.srgb_framebuffer);

        SDL_GPUGraphicsPipelineCreateInfo pci;
        SDL_zero(pci);
        pci.vertex_shader = vs;
        pci.fragment_shader = fs;
        pci.vertex_input_state.vertex_buffer_descriptions = &vbd;
        pci.vertex_input_state.num_vertex_buffers = 1;
        pci.vertex_input_state.vertex_attributes = vattr;
        pci.vertex_input_state.num_vertex_attributes = 2;
        pci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
        pci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pci.target_info.color_target_descriptions = &ctd;
        pci.target_info.num_color_targets = 1;

        g_passes[i].pipe = SDL_CreateGPUGraphicsPipeline(g_dev, &pci);
        SDL_ReleaseGPUShader(g_dev, vs);
        SDL_ReleaseGPUShader(g_dev, fs);
        if (!g_passes[i].pipe) {
            printf("[filter] pass %d pipeline creation failed for '%s': %s\n", i, full_path, SDL_GetError());
            fflush(stdout);
            release_chain_resources();
            return 0;
        }
    }

    snprintf(g_loaded_path, sizeof(g_loaded_path), "%s", full_path);
    printf("[filter] loaded '%s' (%d pass(es), %d LUT(s), history=%d)\n",
           g_loaded_path, g_pass_count, g_lut_count, g_hist_count);
    fflush(stdout);
    return 1;
}

#endif /* AC_HAVE_INSTALLER */

static int preset_cmp(const void *a, const void *b) {
    const FilterEntry *ea = (const FilterEntry *)a;
    const FilterEntry *eb = (const FilterEntry *)b;
    return SDL_strcasecmp(ea->rel, eb->rel);
}

static void make_label_from_rel(const char *rel, char *out, size_t out_sz) {
    const char *base = strrchr(rel, '/');
    const char *bs = strrchr(rel, '\\');
    if (bs && (!base || bs > base)) base = bs;
    base = base ? base + 1 : rel;
    size_t len = strlen(base);
    if (len > 7 && SDL_strcasecmp(base + len - 7, ".slangp") == 0) {
        len -= 7;
    }
    if (len >= out_sz) len = out_sz - 1;
    memcpy(out, base, len);
    out[len] = '\0';
}

typedef struct {
    int depth;
    const char *rel_prefix;
} ScanCtx;

static SDL_EnumerationResult SDLCALL scan_cb(void *userdata, const char *dirname, const char *fname) {
    ScanCtx *ctx = (ScanCtx *)userdata;
    SDL_PathInfo info;
    char full[1536];
    char rel[FILTER_PATH_CAP];

    if (!fname || fname[0] == '.' || g_preset_count >= FILTER_MAX_PRESETS) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(full, sizeof(full), "%s%s", dirname, fname);
    if (!SDL_GetPathInfo(full, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    if (ctx->rel_prefix && ctx->rel_prefix[0]) {
        snprintf(rel, sizeof(rel), "%s/%s", ctx->rel_prefix, fname);
    } else {
        snprintf(rel, sizeof(rel), "%s", fname);
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (ctx->depth < FILTER_MAX_DEPTH) {
            ScanCtx sub = { ctx->depth + 1, rel };
            SDL_EnumerateDirectory(full, scan_cb, &sub);
        }
    } else if (info.type == SDL_PATHTYPE_FILE) {
        size_t len = strlen(fname);
        if (len > 7 && SDL_strcasecmp(fname + len - 7, ".slangp") == 0) {
            FilterEntry *e = &g_presets[g_preset_count++];
            snprintf(e->rel, sizeof(e->rel), "%s", rel);
            make_label_from_rel(rel, e->label, sizeof(e->label));
        }
    }
    return SDL_ENUM_CONTINUE;
}

int PsxFilter_Init(void *sdl_gpu_device) {
#ifdef AC_HAVE_INSTALLER
    g_dev = (SDL_GPUDevice *)sdl_gpu_device;
    if (!g_dev) return 0;

    SDL_GPUBufferCreateInfo bci;
    SDL_zero(bci);
    bci.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    bci.size = sizeof(k_quad_verts);
    g_vbo = SDL_CreateGPUBuffer(g_dev, &bci);
    if (!g_vbo || !upload_buffer_bytes(g_vbo, k_quad_verts, sizeof(k_quad_verts))) {
        PsxFilter_Shutdown();
        return 0;
    }

    uint32_t black = 0xFF000000u;
    AcSlangLutDesc bld = {
        .rgba = (const uint8_t *)&black,
        .rgba_len = 4,
        .width = 1,
        .height = 1,
        .filter = AC_SLANG_FILTER_NEAREST,
        .wrap = AC_SLANG_WRAP_CLAMP_TO_EDGE,
        .mipmap = 0,
    };
    g_black_tex = upload_lut_texture(&bld);
    if (g_preset_req[0]) {
        g_preset_dirty = 1;
    }
    return 1;
#else
    (void)sdl_gpu_device;
    return 0;
#endif
}

void PsxFilter_Shutdown(void) {
#ifdef AC_HAVE_INSTALLER
    int i;
    release_chain_resources();
    if (g_dev) {
        if (g_final_tex) {
            SDL_ReleaseGPUTexture(g_dev, g_final_tex);
            g_final_tex = NULL;
            g_final_w = 0;
            g_final_h = 0;
        }
        if (g_black_tex) {
            SDL_ReleaseGPUTexture(g_dev, g_black_tex);
            g_black_tex = NULL;
        }
        if (g_vbo) {
            SDL_ReleaseGPUBuffer(g_dev, g_vbo);
            g_vbo = NULL;
        }
        for (i = 0; i < FILTER_SAMPLER_SLOTS; i++) {
            if (g_samplers[i]) {
                SDL_ReleaseGPUSampler(g_dev, g_samplers[i]);
                g_samplers[i] = NULL;
            }
        }
    }
    g_dev = NULL;
#endif
}

void PsxFilter_SetDir(const char *dir) {
    if (!dir) dir = "";
    if (strcmp(g_filters_dir, dir) != 0) {
        snprintf(g_filters_dir, sizeof(g_filters_dir), "%s", dir);
        g_preset_dirty = 1;
    }
}

const char *PsxFilter_GetDir(void) {
    return g_filters_dir;
}

void PsxFilter_SetPreset(const char *rel_or_abs) {
    const char *v = rel_or_abs ? rel_or_abs : "";
    if (SDL_strcasecmp(v, "off") == 0 || SDL_strcasecmp(v, "none") == 0) {
        v = "";
    }
    if (strcmp(g_preset_req, v) != 0) {
        snprintf(g_preset_req, sizeof(g_preset_req), "%s", v);
        g_preset_dirty = 1;
    }
}

const char *PsxFilter_GetPreset(void) {
    return g_preset_req;
}

int PsxFilter_IsActive(void) {
#ifdef AC_HAVE_INSTALLER
    return (g_dev != NULL && g_preset_req[0] != '\0');
#else
    return 0;
#endif
}

int PsxFilter_RefreshList(void) {
    g_preset_count = 0;
    if (!g_filters_dir[0]) {
        return 0;
    }
    ScanCtx ctx = { 0, "" };
    SDL_EnumerateDirectory(g_filters_dir, scan_cb, &ctx);
    if (g_preset_count > 1) {
        qsort(g_presets, (size_t)g_preset_count, sizeof(FilterEntry), preset_cmp);
    }
    return g_preset_count;
}

int PsxFilter_PresetCount(void) {
    return g_preset_count;
}

const char *PsxFilter_PresetRelPath(int idx) {
    return (idx >= 0 && idx < g_preset_count) ? g_presets[idx].rel : "";
}

const char *PsxFilter_PresetLabel(int idx) {
    return (idx >= 0 && idx < g_preset_count) ? g_presets[idx].label : "";
}

void *PsxFilter_Apply(void *src_tex_ptr, int src_w, int src_h,
                      int in_w, int in_h,
                      int dst_w, int dst_h, uint32_t frame_count) {
#ifdef AC_HAVE_INSTALLER
    SDL_GPUTexture *src_tex = (SDL_GPUTexture *)src_tex_ptr;
    int i, b, need_clear_hist = 0, need_clear_fb = 0;
    int need_ds, ds_count = 0, need_copy = 0;
    uint32_t raw_w, raw_h, ow, oh, sw, sh, dw, dh;
    uint32_t ds_step_w[FILTER_DS_STAGES];
    uint32_t ds_step_h[FILTER_DS_STAGES];
    AcSlangSizePair pass_sizes[64];
    AcSlangSizePair fb_sizes[64];
    AcSlangSizePair hist_sizes[64];

    if (!g_dev || !src_tex || src_w <= 0 || src_h <= 0 || dst_w <= 0 || dst_h <= 0) {
        return NULL;
    }
    if (!reload_preset_if_needed() || !g_chain || g_pass_count <= 0) {
        return NULL;
    }

    raw_w = (uint32_t)src_w;
    raw_h = (uint32_t)src_h;
    ow = (in_w > 0 && (uint32_t)in_w < raw_w) ? (uint32_t)in_w : raw_w;
    oh = (in_h > 0 && (uint32_t)in_h < raw_h) ? (uint32_t)in_h : raw_h;
    need_ds = (ow < raw_w || oh < raw_h);
    dw = (uint32_t)dst_w;
    dh = (uint32_t)dst_h;

    if (!g_final_tex || g_final_w != dw || g_final_h != dh) {
        if (g_final_tex) SDL_ReleaseGPUTexture(g_dev, g_final_tex);
        g_final_tex = create_rt_tex(dw, dh, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1);
        g_final_w = dw;
        g_final_h = dh;
        if (!g_final_tex) return NULL;
    }

    if (g_hist_count > 0 && (g_hist_w != ow || g_hist_h != oh)) {
        for (i = 0; i < g_hist_count; i++) {
            if (g_hist[i]) SDL_ReleaseGPUTexture(g_dev, g_hist[i]);
            g_hist[i] = create_rt_tex(ow, oh, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1);
            if (!g_hist[i]) return NULL;
        }
        g_hist_w = ow;
        g_hist_h = oh;
        g_hist_head = 0;
        need_clear_hist = 1;
    }

    if (need_ds || g_passes[0].desc.mipmap_input) {
        uint32_t orig_levels = g_passes[0].desc.mipmap_input ? calc_mip_levels(ow, oh) : 1;
        if (!g_orig_tex || g_orig_w != ow || g_orig_h != oh || g_orig_levels != orig_levels) {
            if (g_orig_tex) SDL_ReleaseGPUTexture(g_dev, g_orig_tex);
            g_orig_tex = create_rt_tex(ow, oh, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, orig_levels);
            g_orig_w = ow;
            g_orig_h = oh;
            g_orig_levels = orig_levels;
            if (!g_orig_tex) return NULL;
        }
    }

    if (need_ds) {
        uint32_t cw = raw_w, ch = raw_h;
        while (ds_count < FILTER_DS_STAGES && (cw > ow * 2u || ch > oh * 2u)) {
            uint32_t nw = cw > ow * 2u ? (cw + 1u) / 2u : ow;
            uint32_t nh = ch > oh * 2u ? (ch + 1u) / 2u : oh;
            if (!g_ds_tex[ds_count] || g_ds_w[ds_count] != nw || g_ds_h[ds_count] != nh) {
                if (g_ds_tex[ds_count]) SDL_ReleaseGPUTexture(g_dev, g_ds_tex[ds_count]);
                g_ds_tex[ds_count] = create_rt_tex(nw, nh, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1);
                g_ds_w[ds_count] = nw;
                g_ds_h[ds_count] = nh;
                if (!g_ds_tex[ds_count]) return NULL;
            }
            ds_step_w[ds_count] = nw;
            ds_step_h[ds_count] = nh;
            ds_count++;
            cw = nw;
            ch = nh;
        }
    }

    /* Calculate & resize all pass output/feedback textures before starting passes. */
    sw = ow;
    sh = oh;
    for (i = 0; i < g_pass_count; i++) {
        uint32_t pw = dw, ph = dh;
        int is_final = (i + 1 == g_pass_count);
        if (!is_final) {
            ac_slang_calc_pass_size(g_chain, i, ow, oh, sw, sh, dw, dh, &pw, &ph);
            if (pw > FILTER_MAX_PASS_DIM) pw = FILTER_MAX_PASS_DIM;
            if (ph > FILTER_MAX_PASS_DIM) ph = FILTER_MAX_PASS_DIM;
            int want_mip = (i + 1 < g_pass_count && g_passes[i + 1].desc.mipmap_input);
            uint32_t levels = want_mip ? calc_mip_levels(pw, ph) : 1;
            SDL_GPUTextureFormat fmt = map_sdl_fmt(g_passes[i].desc.format, g_passes[i].desc.srgb_framebuffer);
            if (!g_passes[i].out_tex || g_passes[i].out_w != pw || g_passes[i].out_h != ph || g_passes[i].out_levels != levels) {
                if (g_passes[i].out_tex) SDL_ReleaseGPUTexture(g_dev, g_passes[i].out_tex);
                g_passes[i].out_tex = create_rt_tex(pw, ph, fmt, levels);
                g_passes[i].out_w = pw;
                g_passes[i].out_h = ph;
                g_passes[i].out_levels = levels;
                if (!g_passes[i].out_tex) {
                    if (!g_alloc_err_logged) {
                        printf("[filter] pass %d output alloc failed (%ux%u, fmt=%d)\n", i, pw, ph, (int)fmt);
                        fflush(stdout);
                        g_alloc_err_logged = 1;
                    }
                    return NULL;
                }
            }
            if (g_passes[i].desc.uses_feedback &&
                (!g_passes[i].fb_tex || g_passes[i].fb_w != pw || g_passes[i].fb_h != ph || g_passes[i].fb_levels != levels)) {
                if (g_passes[i].fb_tex) SDL_ReleaseGPUTexture(g_dev, g_passes[i].fb_tex);
                g_passes[i].fb_tex = create_rt_tex(pw, ph, fmt, levels);
                g_passes[i].fb_w = pw;
                g_passes[i].fb_h = ph;
                g_passes[i].fb_levels = levels;
                need_clear_fb = 1;
                if (!g_passes[i].fb_tex) {
                    if (!g_alloc_err_logged) {
                        printf("[filter] pass %d feedback alloc failed (%ux%u, fmt=%d)\n", i, pw, ph, (int)fmt);
                        fflush(stdout);
                        g_alloc_err_logged = 1;
                    }
                    return NULL;
                }
            }
            if (i < 64) {
                pass_sizes[i].w = pw;
                pass_sizes[i].h = ph;
                fb_sizes[i].w = pw;
                fb_sizes[i].h = ph;
            }
        } else {
            if (g_passes[i].desc.uses_feedback &&
                (!g_passes[i].fb_tex || g_passes[i].fb_w != dw || g_passes[i].fb_h != dh)) {
                if (g_passes[i].fb_tex) SDL_ReleaseGPUTexture(g_dev, g_passes[i].fb_tex);
                g_passes[i].fb_tex = create_rt_tex(dw, dh, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1);
                g_passes[i].fb_w = dw;
                g_passes[i].fb_h = dh;
                g_passes[i].fb_levels = 1;
                need_clear_fb = 1;
                if (!g_passes[i].fb_tex) {
                    if (!g_alloc_err_logged) {
                        printf("[filter] final pass feedback alloc failed (%ux%u)\n", dw, dh);
                        fflush(stdout);
                        g_alloc_err_logged = 1;
                    }
                    return NULL;
                }
            }
            if (i < 64) {
                pass_sizes[i].w = dw;
                pass_sizes[i].h = dh;
                fb_sizes[i].w = dw;
                fb_sizes[i].h = dh;
            }
        }
        sw = pw;
        sh = ph;
    }

    for (i = 0; i < g_hist_count && i < 64; i++) {
        hist_sizes[i].w = ow;
        hist_sizes[i].h = oh;
    }

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(g_dev);
    if (!cmd) return NULL;

    if (need_clear_hist) {
        for (i = 0; i < g_hist_count; i++) {
            clear_tex_black(cmd, g_hist[i]);
        }
    }
    if (need_clear_fb) {
        for (i = 0; i < g_pass_count; i++) {
            if (g_passes[i].fb_tex) {
                clear_tex_black(cmd, g_passes[i].fb_tex);
            }
        }
    }

    SDL_GPUTexture *orig_tex = src_tex;
    if (need_ds && g_orig_tex) {
        SDL_GPUTexture *bsrc = src_tex;
        uint32_t bw = raw_w, bh = raw_h;
        for (i = 0; i < ds_count; i++) {
            SDL_GPUBlitInfo bi;
            SDL_zero(bi);
            bi.source.texture = bsrc;
            bi.source.w = bw;
            bi.source.h = bh;
            bi.destination.texture = g_ds_tex[i];
            bi.destination.w = ds_step_w[i];
            bi.destination.h = ds_step_h[i];
            bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
            bi.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &bi);
            bsrc = g_ds_tex[i];
            bw = ds_step_w[i];
            bh = ds_step_h[i];
        }
        {
            SDL_GPUBlitInfo bi;
            SDL_zero(bi);
            bi.source.texture = bsrc;
            bi.source.w = bw;
            bi.source.h = bh;
            bi.destination.texture = g_orig_tex;
            bi.destination.w = ow;
            bi.destination.h = oh;
            bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
            bi.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &bi);
        }
        if (g_passes[0].desc.mipmap_input) {
            SDL_GenerateMipmapsForGPUTexture(cmd, g_orig_tex);
        }
        orig_tex = g_orig_tex;
    } else if (g_passes[0].desc.mipmap_input && g_orig_tex) {
        SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(cmd);
        if (cp) {
            SDL_GPUTextureLocation csrc = { .texture = src_tex };
            SDL_GPUTextureLocation cdst = { .texture = g_orig_tex };
            SDL_CopyGPUTextureToTexture(cp, &csrc, &cdst, ow, oh, 1, false);
            SDL_EndGPUCopyPass(cp);
        }
        SDL_GenerateMipmapsForGPUTexture(cmd, g_orig_tex);
        orig_tex = g_orig_tex;
    }

    sw = ow;
    sh = oh;
    SDL_GPUTexture *cur_src = orig_tex;

    for (i = 0; i < g_pass_count; i++) {
        FilterPassRt *pr = &g_passes[i];
        int is_final = (i + 1 == g_pass_count);
        SDL_GPUTexture *target = is_final ? g_final_tex : pr->out_tex;
        uint32_t tw = is_final ? dw : pr->out_w;
        uint32_t th = is_final ? dh : pr->out_h;

        if (i > 0 && pr->desc.mipmap_input && cur_src && g_passes[i - 1].out_levels > 1) {
            SDL_GenerateMipmapsForGPUTexture(cmd, cur_src);
        }

        AcSlangPassUniforms uni;
        SDL_zero(uni);
        ac_slang_prepare_pass(g_chain, i, is_final, frame_count, ow, oh, sw, sh, tw, th, dw, dh,
                              pass_sizes, g_pass_count < 64 ? g_pass_count : 64,
                              fb_sizes, g_pass_count < 64 ? g_pass_count : 64,
                              hist_sizes, g_hist_count < 64 ? g_hist_count : 64,
                              &uni);

        SDL_GPUColorTargetInfo ct;
        SDL_zero(ct);
        ct.texture = target;
        ct.load_op = SDL_GPU_LOADOP_DONT_CARE;
        ct.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass *rp = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
        if (!rp) {
            SDL_CancelGPUCommandBuffer(cmd);
            return NULL;
        }
        SDL_GPUViewport vp = { 0.0f, 0.0f, (float)tw, (float)th, 0.0f, 1.0f };
        SDL_SetGPUViewport(rp, &vp);
        SDL_BindGPUGraphicsPipeline(rp, pr->pipe);

        SDL_GPUBufferBinding vbb = { .buffer = g_vbo, .offset = 0 };
        SDL_BindGPUVertexBuffers(rp, 0, &vbb, 1);

        static const uint8_t k_zero_ubo[16] = { 0 };
        if (pr->desc.vert_ubo_slot >= 0) {
            const void *p = (uni.ubo_len > 0 && uni.ubo_ptr) ? (const void *)uni.ubo_ptr : (const void *)k_zero_ubo;
            Uint32 n = (uni.ubo_len > 0 && uni.ubo_ptr) ? (Uint32)uni.ubo_len : 16u;
            SDL_PushGPUVertexUniformData(cmd, (Uint32)pr->desc.vert_ubo_slot, p, n);
        }
        if (pr->desc.vert_pcb_slot >= 0) {
            const void *p = (uni.pcb_len > 0 && uni.pcb_ptr) ? (const void *)uni.pcb_ptr : (const void *)k_zero_ubo;
            Uint32 n = (uni.pcb_len > 0 && uni.pcb_ptr) ? (Uint32)uni.pcb_len : 16u;
            SDL_PushGPUVertexUniformData(cmd, (Uint32)pr->desc.vert_pcb_slot, p, n);
        }
        if (pr->desc.frag_ubo_slot >= 0) {
            const void *p = (uni.ubo_len > 0 && uni.ubo_ptr) ? (const void *)uni.ubo_ptr : (const void *)k_zero_ubo;
            Uint32 n = (uni.ubo_len > 0 && uni.ubo_ptr) ? (Uint32)uni.ubo_len : 16u;
            SDL_PushGPUFragmentUniformData(cmd, (Uint32)pr->desc.frag_ubo_slot, p, n);
        }
        if (pr->desc.frag_pcb_slot >= 0) {
            const void *p = (uni.pcb_len > 0 && uni.pcb_ptr) ? (const void *)uni.pcb_ptr : (const void *)k_zero_ubo;
            Uint32 n = (uni.pcb_len > 0 && uni.pcb_ptr) ? (Uint32)uni.pcb_len : 16u;
            SDL_PushGPUFragmentUniformData(cmd, (Uint32)pr->desc.frag_pcb_slot, p, n);
        }

        SDL_GPUTextureSamplerBinding vs_binds[16];
        SDL_GPUTextureSamplerBinding fs_binds[16];
        uint32_t vs_n = pr->desc.vert_num_samplers <= 16 ? pr->desc.vert_num_samplers : 16;
        uint32_t fs_n = pr->desc.frag_num_samplers <= 16 ? pr->desc.frag_num_samplers : 16;
        for (uint32_t s = 0; s < vs_n; s++) {
            vs_binds[s].texture = g_black_tex;
            vs_binds[s].sampler = get_sampler(0, 0, 0);
        }
        for (uint32_t s = 0; s < fs_n; s++) {
            fs_binds[s].texture = g_black_tex;
            fs_binds[s].sampler = get_sampler(0, 0, 0);
        }

        for (b = 0; b < pr->desc.binding_count; b++) {
            const AcSlangBinding *bd = &pr->bindings[b];
            SDL_GPUTexture *t = g_black_tex;
            switch (bd->semantic) {
            case AC_SLANG_TEX_ORIGINAL:
                t = orig_tex;
                break;
            case AC_SLANG_TEX_SOURCE:
                t = cur_src;
                break;
            case AC_SLANG_TEX_HISTORY:
                if (bd->index == 0) {
                    t = orig_tex;
                } else if (g_hist_count > 0) {
                    int hidx = (g_hist_head + bd->index - 1) % g_hist_count;
                    if (g_hist[hidx]) t = g_hist[hidx];
                }
                break;
            case AC_SLANG_TEX_PASS_OUTPUT:
                if (bd->index >= 0 && bd->index < i && g_passes[bd->index].out_tex) {
                    t = g_passes[bd->index].out_tex;
                }
                break;
            case AC_SLANG_TEX_PASS_FEEDBACK:
                if (bd->index >= 0 && bd->index < g_pass_count && g_passes[bd->index].fb_tex) {
                    t = g_passes[bd->index].fb_tex;
                }
                break;
            case AC_SLANG_TEX_USER_LUT:
                if (bd->index >= 0 && bd->index < g_lut_count && g_luts[bd->index].tex) {
                    t = g_luts[bd->index].tex;
                }
                break;
            }
            SDL_GPUSampler *smp = get_sampler(bd->filter, bd->wrap, bd->mipmap);
            if (bd->stage == AC_SLANG_STAGE_VERTEX && bd->slot < vs_n) {
                vs_binds[bd->slot].texture = t ? t : g_black_tex;
                vs_binds[bd->slot].sampler = smp;
            } else if (bd->stage == AC_SLANG_STAGE_FRAGMENT && bd->slot < fs_n) {
                fs_binds[bd->slot].texture = t ? t : g_black_tex;
                fs_binds[bd->slot].sampler = smp;
            }
        }

        if (vs_n > 0) SDL_BindGPUVertexSamplers(rp, 0, vs_binds, vs_n);
        if (fs_n > 0) SDL_BindGPUFragmentSamplers(rp, 0, fs_binds, fs_n);

        SDL_DrawGPUPrimitives(rp, 4, 1, is_final ? 4 : 0, 0);
        SDL_EndGPURenderPass(rp);

        cur_src = target;
        sw = tw;
        sh = th;
    }

    /* Update feedback and history copies for the next frame. */
    need_copy = (g_hist_count > 0);
    for (i = 0; i < g_pass_count && !need_copy; i++) {
        if (g_passes[i].fb_tex) {
            need_copy = 1;
        }
    }
    if (need_copy) {
        SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(cmd);
        if (cp) {
            for (i = 0; i < g_pass_count; i++) {
                if (g_passes[i].fb_tex) {
                    SDL_GPUTexture *src = (i + 1 == g_pass_count) ? g_final_tex : g_passes[i].out_tex;
                    if (src) {
                        SDL_GPUTextureLocation csrc = { .texture = src };
                        SDL_GPUTextureLocation cdst = { .texture = g_passes[i].fb_tex };
                        SDL_CopyGPUTextureToTexture(cp, &csrc, &cdst, g_passes[i].fb_w, g_passes[i].fb_h, 1, false);
                    }
                }
            }
            if (g_hist_count > 0) {
                g_hist_head = (g_hist_head + g_hist_count - 1) % g_hist_count;
                SDL_GPUTextureLocation csrc = { .texture = orig_tex };
                SDL_GPUTextureLocation cdst = { .texture = g_hist[g_hist_head] };
                SDL_CopyGPUTextureToTexture(cp, &csrc, &cdst, ow, oh, 1, false);
            }
            SDL_EndGPUCopyPass(cp);
        }
    }
    for (i = 0; i < g_pass_count; i++) {
        if (g_passes[i].fb_tex && g_passes[i].fb_levels > 1) {
            SDL_GenerateMipmapsForGPUTexture(cmd, g_passes[i].fb_tex);
        }
    }

    SDL_SubmitGPUCommandBuffer(cmd);
    return g_final_tex;
#else
    (void)src_tex_ptr;
    (void)src_w;
    (void)src_h;
    (void)in_w;
    (void)in_h;
    (void)dst_w;
    (void)dst_h;
    (void)frame_count;
    return NULL;
#endif
}
