#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

#include "backend/psxgpu.h"
#include "backend/psxgpu_tex.h"

/* Standalone VRAM backing store for testing backend/psxgpu_tex.c without linking psxgpu.c. */
uint16_t PsxGpu_Vram[PSXGPU_VRAM_H][PSXGPU_VRAM_W];

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static uint16_t rgb5(int r, int g, int b, int semi) {
    return (uint16_t)((r & 31) | ((g & 31) << 5) | ((b & 31) << 10) | (semi ? 0x8000u : 0u));
}

static void test_decode_modes_and_bleed(void) {
    uint8_t rgba[4 * 4 * 4];
    int semi = -1;

    memset(PsxGpu_Vram, 0, sizeof(PsxGpu_Vram));

    /* 4-bit CLUT at (0, 240): idx 0 transparent, idx 1 red opaque, idx 2 green semi. */
    PsxGpu_Vram[240][0] = 0;
    PsxGpu_Vram[240][1] = rgb5(31, 0, 0, 0);
    PsxGpu_Vram[240][2] = rgb5(0, 31, 0, 1);

    /* 4x2 pixels at texture page (320, 0): row 0 = [0, 1, 1, 0], row 1 = [1, 1, 1, 1]. */
    PsxGpu_Vram[0][320] = (uint16_t)(0u | (1u << 4) | (1u << 8) | (0u << 12));
    PsxGpu_Vram[1][320] = (uint16_t)(1u | (1u << 4) | (1u << 8) | (1u << 12));

    check(PsxTex_DecodeRgba(0, 320, 0, 0, 0, 4, 2, 0, 240, 1, rgba, &semi), "4-bit decode ok");
    check(semi == PSXTEX_SEMI_NONE, "4-bit opaque only => SEMI_NONE");
    check(rgba[0 * 4 + 3] == 0, "4-bit cutout pixel alpha == 0");
    check(rgba[0 * 4 + 0] == 255 && rgba[0 * 4 + 1] == 0 && rgba[0 * 4 + 2] == 0,
          "4-bit cutout pixel bled neighbor RGB (no black halo)");
    check(rgba[1 * 4 + 0] == 255 && rgba[1 * 4 + 3] == 255, "4-bit opaque pixel red");

    /* Switch one pixel to idx 2 (semi) => MIXED. */
    PsxGpu_Vram[0][320] = (uint16_t)(0u | (1u << 4) | (2u << 8) | (0u << 12));
    PsxTex_DecodeRgba(0, 320, 0, 0, 0, 4, 2, 0, 240, 0, rgba, &semi);
    check(semi == PSXTEX_SEMI_MIXED, "4-bit opaque + semi => SEMI_MIXED");

    /* All semi => SEMI_ALL. */
    PsxGpu_Vram[0][320] = (uint16_t)(2u | (2u << 4) | (2u << 8) | (2u << 12));
    PsxGpu_Vram[1][320] = (uint16_t)(2u | (2u << 4) | (2u << 8) | (2u << 12));
    PsxTex_DecodeRgba(0, 320, 0, 0, 0, 4, 2, 0, 240, 0, rgba, &semi);
    check(semi == PSXTEX_SEMI_ALL, "4-bit all semi => SEMI_ALL");

    /* 8-bit CLUT test. */
    PsxGpu_Vram[241][5] = rgb5(0, 0, 31, 0);
    PsxGpu_Vram[10][384] = (uint16_t)(5u | (5u << 8));
    PsxTex_DecodeRgba(1, 384, 10, 0, 0, 2, 1, 0, 241, 0, rgba, &semi);
    check(rgba[2] == 255 && rgba[3] == 255 && semi == PSXTEX_SEMI_NONE, "8-bit decode blue opaque");

    /* 15-bit direct test. */
    PsxGpu_Vram[20][512] = rgb5(31, 31, 0, 1);
    PsxTex_DecodeRgba(2, 512, 20, 0, 0, 1, 1, 0, 0, 0, rgba, &semi);
    check(rgba[0] == 255 && rgba[1] == 255 && rgba[2] == 0 && rgba[3] == 255 &&
          semi == PSXTEX_SEMI_ALL, "15-bit decode yellow semi");
}

static void test_upload_resolve_rect(void) {
    int rx, ry, rw, rh, wrap;
    PsxTex_ResetVram();

    /* Track a 16x32 halfword upload (= 64x32 in 4-bit mode) inside page (320, 0). */
    PsxTex_TrackUpload(328, 16, 16, 32);
    check(PsxTex_ResolveRect(0, 320, 0, 0, 0, 0, 0, 32, 16, 95, 47, &rx, &ry, &rw, &rh, &wrap),
          "resolve inside tracked upload");
    check(rx == 32 && ry == 16 && rw == 64 && rh == 32 && wrap == PSXTEX_WRAP_CLAMP,
          "resolved exact sub-rect and CLAMP wrap");

    /* Spanning outside upload falls back to full 256x256 REPEAT. */
    check(PsxTex_ResolveRect(0, 320, 0, 0, 0, 0, 0, 0, 0, 200, 200, &rx, &ry, &rw, &rh, &wrap),
          "resolve spanning outside upload");
    check(rx == 0 && ry == 0 && rw == 256 && rh == 256 && wrap == PSXTEX_WRAP_REPEAT,
          "fallback to full 256x256 REPEAT");

    /* Power-of-two texture window (32x32 tile at offset 64, 32). */
    check(PsxTex_ResolveRect(0, 320, 0, 0xE0, 0xE0, 64, 32, 0, 0, 255, 255, &rx, &ry, &rw, &rh, &wrap),
          "resolve pow2 texture window");
    check(rx == 64 && ry == 32 && rw == 32 && rh == 32 && wrap == PSXTEX_WRAP_REPEAT,
          "texture window returned 32x32 REPEAT tile");
}

static void test_hashing_position_independent(void) {
    uint64_t th1, ch1, th2, ch2, th3, ch3, th4, ch4;
    int x, y;
    memset(PsxGpu_Vram, 0, sizeof(PsxGpu_Vram));

    /* Write identical 4x8 halfwords at (320, 0) and (512, 256). */
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 4; x++) {
            uint16_t v = (uint16_t)(0x1234u + y * 17 + x * 3);
            PsxGpu_Vram[y][320 + x] = v;
            PsxGpu_Vram[256 + y][512 + x] = v;
        }
    }
    for (x = 0; x < 16; x++) {
        PsxGpu_Vram[300][x] = rgb5(x, x * 2, 31 - x, 0);
        PsxGpu_Vram[400][64 + x] = rgb5(x, x * 2, 31 - x, 0);
    }

    PsxTex_ComputeHash(0, 320, 0, 0, 0, 16, 8, 0, 300, &th1, &ch1);
    PsxTex_ComputeHash(0, 512, 256, 0, 0, 16, 8, 64, 400, &th2, &ch2);
    check(th1 == th2 && ch1 == ch2, "identical content at different VRAM coords hashes identically");

    /* Change one texel => tex_hash changes, clut_hash unchanged. */
    PsxGpu_Vram[0][320] ^= 1u;
    PsxTex_ComputeHash(0, 320, 0, 0, 0, 16, 8, 0, 300, &th3, &ch3);
    check(th3 != th1 && ch3 == ch1, "texel change alters tex_hash only");

    /* Change one CLUT entry => clut_hash changes, tex_hash unchanged. */
    PsxGpu_Vram[300][3] ^= 1u;
    PsxTex_ComputeHash(0, 512, 256, 0, 0, 16, 8, 0, 300, &th4, &ch4);
    check(th4 == th2 && ch4 != ch2, "CLUT change alters clut_hash only");
}

static void rm_tree(const char *path);

static SDL_EnumerationResult SDLCALL rm_tree_cb(void *userdata, const char *dirname, const char *fname) {
    char child[1024];
    (void)userdata;
    if (!fname || strcmp(fname, ".") == 0 || strcmp(fname, "..") == 0) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(child, sizeof(child), "%s%s", dirname, fname);
    rm_tree(child);
    return SDL_ENUM_CONTINUE;
}

static void rm_tree(const char *path) {
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info)) {
        return;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        (void)SDL_EnumerateDirectory(path, rm_tree_cb, NULL);
    }
    SDL_RemovePath(path);
}

static int path_eq(const char *a, const char *b) {
    while (*a && *b) {
        char ca = (*a == '\\') ? '/' : *a;
        char cb = (*b == '\\') ? '/' : *b;
        if (ca != cb) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static void test_pack_index_dump_and_roundtrip(void) {
    char base_dir[256];
    char root[320];
    char sub[384];
    char p_base[460];
    char p_clut[460];
    char found[512];
    const char *env_tmp;
    size_t blen;
    uint8_t px[4 * 4 * 4];
    uint8_t *loaded = NULL;
    int lw = 0, lh = 0;
    uint64_t th = 0x0123456789abcdefULL;
    uint64_t ch = 0xfedcba9876543210ULL;
    SDL_Surface *surf;
    int i;

    env_tmp = getenv("TEMP");
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = getenv("TMP");
    }
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = "/tmp";
    }
    snprintf(base_dir, sizeof(base_dir), "%s", env_tmp);
    blen = strlen(base_dir);
    while (blen > 1 && (base_dir[blen - 1] == '/' || base_dir[blen - 1] == '\\')) {
        base_dir[--blen] = '\0';
    }
    snprintf(root, sizeof(root), "%s/ac1_tex_test_%llu", base_dir, (unsigned long long)SDL_GetTicksNS());
    snprintf(sub, sizeof(sub), "%s/pack", root);
    rm_tree(root);
    SDL_CreateDirectory(root);
    SDL_CreateDirectory(sub);

    for (i = 0; i < 16; i++) {
        px[i * 4 + 0] = (uint8_t)(i * 16);
        px[i * 4 + 1] = (uint8_t)(255 - i * 16);
        px[i * 4 + 2] = (uint8_t)(i * 8);
        px[i * 4 + 3] = 255;
    }

    PsxTex_SetDir(root);
    check(PsxTex_DumpPngOnce(0, th, ch, 4, 4, px) == 1, "dump PNG succeeds");
    check(PsxTex_DumpPngOnce(0, th, ch, 4, 4, px) == 0, "second dump of same hash skipped");

    /* dumps/ must be ignored by replacement pack scanner. */
    check(PsxTex_ScanPackDir(root) == 0, "pack scanner ignores dumps/ subdir");

    /* Save palette-agnostic fallback PNG in root and CLUT-specific PNG in subfolder. */
    snprintf(p_base, sizeof(p_base), "%s/%016llx.png", root, (unsigned long long)th);
    snprintf(p_clut, sizeof(p_clut), "%s/%016llx-%016llx.png", sub, (unsigned long long)th, (unsigned long long)ch);
    surf = SDL_CreateSurfaceFrom(4, 4, SDL_PIXELFORMAT_RGBA32, px, 4 * 4);
    check(surf != NULL && SDL_SavePNG(surf, p_base), "save base PNG");
    check(surf != NULL && SDL_SavePNG(surf, p_clut), "save CLUT-specific PNG");
    if (surf) SDL_DestroySurface(surf);

    check(PsxTex_ScanPackDir(root) == 2, "pack scanner indexes root + subfolder PNGs");
    check(PsxTex_LookupPack(th, ch, 1, found, sizeof(found)) && path_eq(found, p_clut),
          "CLUT-specific PNG overrides base PNG");
    check(PsxTex_LookupPack(th, 0x1111111111111111ULL, 1, found, sizeof(found)) && path_eq(found, p_base),
          "unknown CLUT falls back to base PNG");

    check(PsxTex_LoadPngRgba(p_clut, &loaded, &lw, &lh), "load dumped PNG back as RGBA");
    check(lw == 4 && lh == 4 && loaded != NULL && memcmp(loaded, px, sizeof(px)) == 0,
          "PNG save/load RGBA roundtrip matches exact bytes");
    free(loaded);

    rm_tree(root);
}

static void test_resolve_cache_no_rehash_and_perf(void) {
    PsxTexResolved res;
    uint64_t h0, h1, h2;
    uint64_t t0, t1;
    int rx, ry, rw, rh, wrap;
    int x, y, i;
    double ms;

    memset(PsxGpu_Vram, 0, sizeof(PsxGpu_Vram));
    PsxTex_ResetVram();

    /* Populate a 128x256 8-bit texture at page (320, 0) (= 64x256 halfwords) + CLUT at (0, 240). */
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 64; x++) {
            PsxGpu_Vram[y][320 + x] = (uint16_t)(((y + x) & 0xFFu) | (((y * 3 + x) & 0xFFu) << 8));
        }
    }
    for (x = 0; x < 256; x++) {
        PsxGpu_Vram[240][x] = rgb5(x & 31, (x >> 2) & 31, (x >> 4) & 31, 0);
    }

    /* Track multiple uploads including nested ones across different tpages. */
    PsxTex_TrackUpload(320, 0, 64, 256);   /* tpage (320, 0): full 128x256 */
    PsxTex_TrackUpload(320, 0, 32, 64);    /* tpage (320, 0): smaller 64x64 nested */
    PsxTex_TrackUpload(384, 0, 64, 128);   /* tpage (384, 0): 128x128 */
    PsxTex_TrackUpload(384, 0, 32, 32);    /* tpage (384, 0): smallest 64x32 */

    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 60, 60, &rx, &ry, &rw, &rh, &wrap),
          "per-tpage index resolves nested upload");
    check(rx == 0 && ry == 0 && rw == 64 && rh == 64 && wrap == PSXTEX_WRAP_CLAMP,
          "per-tpage index picks smallest nested rect in (320,0)");
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 120, 200, &rx, &ry, &rw, &rh, &wrap),
          "per-tpage index resolves enclosing upload");
    check(rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "per-tpage index picks enclosing 128x256 rect in (320,0)");
    check(PsxTex_ResolveRect(1, 384, 0, 0, 0, 0, 0, 0, 0, 16, 16, &rx, &ry, &rw, &rh, &wrap),
          "per-tpage index resolves nested rect in second tpage");
    check(rx == 0 && ry == 0 && rw == 64 && rh == 32 && wrap == PSXTEX_WRAP_CLAMP,
          "per-tpage index picks smallest 64x32 rect in (384,0)");

    /* Empty pack, HD enabled, require_hd=1: 10,000 draws on a miss must hash only ONCE. */
    PsxTex_SetDir("");
    PsxTex_ScanPackDir("");
    PsxTex_SetHdEnabled(1);
    PsxTex_SetDumpEnabled(0);

    h0 = PsxTex_HashCount();
    t0 = SDL_GetTicksNS();
    for (i = 0; i < 10000; i++) {
        int rc = PsxTex_ResolveForDraw(1, 320, 0, 0, 240, 0, 0, 0, 0, 0, 0, 120, 200, 1, 0, &res);
        check(rc == 0, "pack miss with require_hd=1 returns 0");
    }
    t1 = SDL_GetTicksNS();
    h1 = PsxTex_HashCount();
    ms = (double)(t1 - t0) / 1e6;
    check(h1 - h0 == 1, "10,000 require_hd=1 calls on cached miss hash only once");
    check(ms < 200.0, "10,000 require_hd=1 calls complete under 200ms");

    /* Invalidating + changing a texel must trigger exactly 1 re-hash. */
    PsxGpu_Vram[10][325] ^= 0x0101u;
    PsxTex_Invalidate(325, 10, 1, 1);
    PsxTex_ResolveForDraw(1, 320, 0, 0, 240, 0, 0, 0, 0, 0, 0, 120, 200, 1, 0, &res);
    h2 = PsxTex_HashCount();
    check(h2 - h1 == 1, "invalidate + resolve triggers exactly 1 re-hash");

    /* Promoting the cached miss to require_hd=0 must not re-hash. */
    PsxTex_ResolveForDraw(1, 320, 0, 0, 240, 0, 0, 0, 0, 0, 0, 120, 200, 0, 0, &res);
    check(PsxTex_HashCount() == h2, "promoting cached miss to require_hd=0 does not re-hash");
    check(PsxTex_ResolveForReplay(1, 320, 0, 0, 240, 0, 0, 0, 0, 0, 0, 120, 200, 0, &res) == 0,
          "replay lookup returns 0 before gpu_tex is uploaded");

    PsxTex_SetHdEnabled(0);
    PsxTex_ShutdownGpu(NULL);
}

static int near_f(float a, float b) {
    return fabsf(a - b) < 1e-6f;
}

static void test_map_atlas_uv(void) {
    PsxTexResolved res;
    float u = 0.0f, v = 0.0f;

    memset(&res, 0, sizeof(res));
    res.rx = 0;
    res.ry = 0;
    res.rw = 128;
    res.rh = 128;
    res.gpu_w = 512;
    res.gpu_h = 512;
    res.wrap = PSXTEX_WRAP_CLAMP;
    res.is_hd = 1;

    /* Interior vertical strip (vmin=64, vmax=96) inside 128x128 at 512x512 HD. */
    PsxTex_MapAtlasUv(&res, 0.0f, 64.0f, 128.0f, 96.0f, 0.0f, 64.0f, &u, &v);
    check(near_f(u, 0.0f), "outer left U edge not inset");
    check(near_f(v, 256.5f / 512.0f), "interior top V seam inset by +0.5/512");

    PsxTex_MapAtlasUv(&res, 0.0f, 64.0f, 128.0f, 96.0f, 128.0f, 96.0f, &u, &v);
    check(near_f(u, 1.0f), "outer right U edge not inset");
    check(near_f(v, 383.5f / 512.0f), "interior bottom V seam inset by -0.5/512");

    /* Strip 0: outer top edge (0) not inset, interior bottom seam (32) inset. */
    PsxTex_MapAtlasUv(&res, 0.0f, 0.0f, 128.0f, 32.0f, 0.0f, 0.0f, &u, &v);
    check(near_f(v, 0.0f), "strip 0 outer top V edge not inset");
    PsxTex_MapAtlasUv(&res, 0.0f, 0.0f, 128.0f, 32.0f, 128.0f, 32.0f, &u, &v);
    check(near_f(v, 127.5f / 512.0f), "strip 0 interior bottom V seam inset");

    /* Strip 3: interior top seam (96) inset, outer bottom edge (128) not inset. */
    PsxTex_MapAtlasUv(&res, 0.0f, 96.0f, 128.0f, 128.0f, 0.0f, 96.0f, &u, &v);
    check(near_f(v, 384.5f / 512.0f), "strip 3 interior top V seam inset");
    PsxTex_MapAtlasUv(&res, 0.0f, 96.0f, 128.0f, 128.0f, 128.0f, 128.0f, &u, &v);
    check(near_f(v, 1.0f), "strip 3 outer bottom V edge not inset");

    /* Wrap repeat applies no inset. */
    res.wrap = PSXTEX_WRAP_REPEAT;
    PsxTex_MapAtlasUv(&res, 0.0f, 64.0f, 128.0f, 96.0f, 0.0f, 64.0f, &u, &v);
    check(near_f(u, 0.0f) && near_f(v, 0.5f), "repeat wrap applies no seam inset");

    /* Degenerate ranges and zero gpu dimensions must not produce NaN or invert. */
    res.wrap = PSXTEX_WRAP_CLAMP;
    PsxTex_MapAtlasUv(&res, 32.0f, 64.0f, 32.0f, 64.0f, 32.0f, 64.0f, &u, &v);
    check(!isnan(u) && !isnan(v) && near_f(u, 0.25f) && near_f(v, 0.5f),
          "degenerate range leaves UV unchanged without NaN");

    res.gpu_w = 0;
    res.gpu_h = 0;
    PsxTex_MapAtlasUv(&res, 16.0f, 64.0f, 96.0f, 96.0f, 16.0f, 64.0f, &u, &v);
    check(!isnan(u) && !isnan(v) && near_f(u, 16.0f / 128.0f) && near_f(v, 0.5f),
          "zero gpu dimensions leave UV unchanged without NaN");
}

static void test_map_poly_uv(void) {
    PsxTexResolved res;
    float u = 0.0f, v = 0.0f;

    memset(&res, 0, sizeof(res));
    res.rx = 0;
    res.ry = 0;
    res.rw = 128;
    res.rh = 256;

    PsxTex_MapPolyUv(&res, 0.0f, 0.0f, &u, &v);
    check(near_f(u, 0.5f / 128.0f) && near_f(v, 0.5f / 256.0f),
          "poly UV (0,0) maps to first texel center");

    PsxTex_MapPolyUv(&res, 127.0f, 255.0f, &u, &v);
    check(near_f(u, 127.5f / 128.0f) && near_f(v, 255.5f / 256.0f),
          "poly UV (127,255) maps symmetrically to last texel center");

    PsxTex_MapPolyUv(&res, 0.0f, 127.0f, &u, &v);
    check(near_f(v, 127.5f / 256.0f),
          "shared subdivision boundary v=127 maps to 127.5/256");

    res.rx = 64;
    res.ry = 128;
    res.rw = 64;
    res.rh = 64;

    PsxTex_MapPolyUv(&res, 64.0f, 128.0f, &u, &v);
    check(near_f(u, 0.5f / 64.0f) && near_f(v, 0.5f / 64.0f),
          "sub-region min UV maps to 0.5/64");

    PsxTex_MapPolyUv(&res, 127.0f, 191.0f, &u, &v);
    check(near_f(u, 63.5f / 64.0f) && near_f(v, 63.5f / 64.0f),
          "sub-region max UV maps to 63.5/64");
}

static void test_pal_lookup_colorize_and_track_move(void) {
    char base_dir[256];
    char root[320];
    char p_base[400];
    char p_pal[400];
    char p_clut[400];
    char found[512];
    const char *env_tmp;
    size_t blen;
    uint64_t th = 0x79933d4ee312369dULL;
    uint64_t ch = 0x1122334455667788ULL;
    int is_pal = 0;
    uint8_t px[4 * 4];
    uint16_t clut[256];
    SDL_Surface *surf;
    int rx, ry, rw, rh, wrap, i;

    env_tmp = getenv("TEMP");
    if (!env_tmp || !env_tmp[0]) env_tmp = getenv("TMP");
    if (!env_tmp || !env_tmp[0]) env_tmp = "/tmp";
    snprintf(base_dir, sizeof(base_dir), "%s", env_tmp);
    blen = strlen(base_dir);
    while (blen > 1 && (base_dir[blen - 1] == '/' || base_dir[blen - 1] == '\\')) {
        base_dir[--blen] = '\0';
    }
    snprintf(root, sizeof(root), "%s/ac1_pal_test_%llu", base_dir, (unsigned long long)SDL_GetTicksNS());
    rm_tree(root);
    SDL_CreateDirectory(root);

    memset(px, 255, sizeof(px));
    surf = SDL_CreateSurfaceFrom(2, 2, SDL_PIXELFORMAT_RGBA32, px, 8);
    snprintf(p_base, sizeof(p_base), "%s/%016llx.png", root, (unsigned long long)th);
    snprintf(p_pal, sizeof(p_pal), "%s/%016llx-pal.png", root, (unsigned long long)th);
    snprintf(p_clut, sizeof(p_clut), "%s/%016llx-%016llx.png", root, (unsigned long long)th, (unsigned long long)ch);
    check(surf != NULL && SDL_SavePNG(surf, p_base), "pal test: save base");
    check(surf != NULL && SDL_SavePNG(surf, p_pal), "pal test: save -pal");
    check(surf != NULL && SDL_SavePNG(surf, p_clut), "pal test: save exact clut");
    if (surf) SDL_DestroySurface(surf);

    check(PsxTex_ScanPackDir(root) == 3, "pal test: indexed base + -pal + exact");
    check(PsxTex_LookupPackEx(th, ch, 1, found, sizeof(found), &is_pal) &&
          path_eq(found, p_clut) && is_pal == 0,
          "pal test: exact clut overrides -pal");
    check(PsxTex_LookupPackEx(th, 0x9999999999999999ULL, 1, found, sizeof(found), &is_pal) &&
          path_eq(found, p_pal) && is_pal == 1,
          "pal test: -pal overrides base for dynamic CLUT");
    check(PsxTex_LookupPackEx(th, 0, 0, found, sizeof(found), &is_pal) &&
          path_eq(found, p_base) && is_pal == 0,
          "pal test: 15-bit lookup still resolves base");
    rm_tree(root);

    /* Colorize test: 4 paint zones (G=0,85,170,255), endpoints R=0/255, and alpha=0 cutout. */
    memset(clut, 0, sizeof(clut));
    for (i = 0; i < 64; i++) {
        int v = (63 - i) >> 1; /* k=0 bright (31), k=63 dark (0) */
        clut[0 * 64 + i] = rgb5(v, 0, 0, 0);   /* Zone 0: red */
        clut[1 * 64 + i] = rgb5(0, v, 0, 0);   /* Zone 1: green */
        clut[2 * 64 + i] = rgb5(0, 0, v, 0);   /* Zone 2: blue */
        clut[3 * 64 + i] = rgb5(v, v, 0, 0);   /* Zone 3: yellow */
    }
    /* Pixel 0: zone 0 brightest, Pixel 1: zone 1 mid, Pixel 2: zone 2 darkest, Pixel 3: alpha=0 */
    px[0] = 0;   px[1] = 0;   px[2] = 0; px[3] = 255;
    px[4] = 128; px[5] = 85;  px[6] = 0; px[7] = 255;
    px[8] = 255; px[9] = 170; px[10] = 0; px[11] = 255;
    px[12] = 0;  px[13] = 255; px[14] = 0; px[15] = 0;
    PsxTex_ColorizePalRgba(px, 2, 2, clut);
    check(px[0] == 255 && px[1] == 0 && px[2] == 0 && px[3] == 255, "pal colorize: zone 0 brightest red");
    check(px[4] == 0 && px[5] > 100 && px[5] < 160 && px[6] == 0, "pal colorize: zone 1 mid green");
    check(px[8] == 0 && px[9] == 0 && px[10] == 0 && px[11] == 255, "pal colorize: zone 2 darkest");
    check(px[12] == 0 && px[13] == 0 && px[14] == 0 && px[15] == 0, "pal colorize: alpha 0 preserved");

    /* PsxTex_TrackMove preserves contained sub-rects (AC MoveImage composite copy). */
    PsxTex_ResetVram();
    PsxTex_TrackUpload(704, 256, 64, 128); /* CORE 128x128 (8-bit) */
    PsxTex_TrackUpload(768, 352, 64, 32);  /* HEAD 128x32  (8-bit) */
    PsxTex_TrackMove(704, 256, 704, 0, 128, 256);
    check(PsxTex_ResolveRect(1, 704, 0, 0, 0, 0, 0, 0, 0, 127, 127, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 128 && wrap == PSXTEX_WRAP_CLAMP,
          "track move: CORE sub-rect preserved after composite copy");
    check(PsxTex_ResolveRect(1, 768, 0, 0, 0, 0, 0, 0, 96, 127, 127, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 96 && rw == 128 && rh == 32 && wrap == PSXTEX_WRAP_CLAMP,
          "track move: HEAD sub-rect preserved after composite copy");
}

static void test_upload_overwrite_pruning(void) {
    int rx, ry, rw, rh, wrap;
    int i;

    /* 1. Capture Space Station: stale MENU_TIM and MIS uploads must be pruned by stage RTIM. */
    PsxTex_ResetVram();
    PsxTex_TrackUpload(320, 0, 48, 48);   /* MENU_TIM 5 */
    PsxTex_TrackUpload(320, 48, 48, 48);  /* MENU_TIM 4 */
    PsxTex_TrackUpload(368, 96, 48, 96);  /* MENU_TIM 0 (partially overlaps both 320 and 384 pages) */
    PsxTex_TrackUpload(320, 0, 50, 100);  /* MIS briefing */
    PsxTex_TrackUpload(320, 0, 64, 256);  /* RTIM 229 floor 128x256 (8-bit) */
    PsxTex_TrackUpload(384, 0, 64, 256);  /* RTIM 230 vents 128x256 (8-bit) */

    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 63, 63, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: 2x2 TL sub-quad resolves to RTIM 229");
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 31, 31, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: 4x4 (0,0) sub-quad resolves to RTIM 229");
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 64, 31, 95, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: 4x4 (0,2) sub-quad resolves to RTIM 229");
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 96, 96, 127, 127, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: 4x4 (3,3) sub-quad resolves to RTIM 229");

    /* 2. Intentional nested upload after a larger upload stays intact. */
    PsxTex_TrackUpload(320, 0, 32, 64); /* nested 64x64 (8-bit) */
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 60, 60, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 64 && rh == 64 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: nested upload resolves to 64x64");
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 120, 200, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: enclosing upload still resolves outside nested rect");

    /* 3. CapSlot-style scrolling animated uploads do not evict static stage RTIM. */
    PsxTex_ResetVram();
    PsxTex_TrackUpload(320, 0, 64, 256);
    for (i = 0; i < 128; i++) {
        int split = (i % 64);
        PsxTex_TrackUpload(576, split, 32, 64 - split);
        if (split > 0) {
            PsxTex_TrackUpload(576, 0, 32, split);
        }
    }
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 127, 255, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: scrolling uploads do not evict static RTIM");

    /* 4. Invalidate covering rect prunes it; 1x1 invalidate does not. */
    PsxTex_Invalidate(330, 10, 1, 1);
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 127, 255, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 256 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: 1x1 invalidate preserves enclosing upload");
    PsxTex_Invalidate(320, 0, 64, 256);
    check(PsxTex_ResolveRect(1, 320, 0, 0, 0, 0, 0, 0, 0, 127, 255, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 256 && rh == 256 && wrap == PSXTEX_WRAP_REPEAT,
          "overwrite prune: full invalidate prunes upload rect");

    /* 5. TrackMove preserves enclosing + nested sub-rects in order and prunes partial dst overlap. */
    PsxTex_ResetVram();
    PsxTex_TrackUpload(704, 256, 64, 128); /* enclosing 128x128 (8-bit) */
    PsxTex_TrackUpload(704, 256, 32, 64);  /* newer nested 64x64 (8-bit) */
    PsxTex_TrackUpload(752, 64, 48, 96);   /* stale partially-overlapping rect at destination */
    PsxTex_TrackMove(704, 256, 704, 0, 64, 128);
    check(PsxTex_ResolveRect(1, 704, 0, 0, 0, 0, 0, 0, 0, 60, 60, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 64 && rh == 64 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: TrackMove preserves nested sub-rect");
    check(PsxTex_ResolveRect(1, 704, 0, 0, 0, 0, 0, 0, 0, 120, 120, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 128 && rh == 128 && wrap == PSXTEX_WRAP_CLAMP,
          "overwrite prune: TrackMove preserves enclosing rect");
    check(PsxTex_ResolveRect(1, 768, 0, 0, 0, 0, 0, 0, 64, 63, 159, &rx, &ry, &rw, &rh, &wrap) &&
          rx == 0 && ry == 0 && rw == 256 && rh == 256 && wrap == PSXTEX_WRAP_REPEAT,
          "overwrite prune: TrackMove prunes partially overlapping stale dst rect");
}

int main(void) {
    test_decode_modes_and_bleed();
    test_upload_resolve_rect();
    test_upload_overwrite_pruning();
    test_hashing_position_independent();
    test_pack_index_dump_and_roundtrip();
    test_pal_lookup_colorize_and_track_move();
    test_resolve_cache_no_rehash_and_perf();
    test_map_atlas_uv();
    test_map_poly_uv();
    if (g_fails != 0) {
        fprintf(stderr, "tex_cache_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("tex_cache_test: all checks passed\n");
    return 0;
}
