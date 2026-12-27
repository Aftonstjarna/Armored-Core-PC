#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "backend/psxgpu.h"
#include "backend/psxgpu_tex.h"

/* Shared VRAM texture tracker, decoded RGBA cache, DuckStation-style hash-based HD pack loader
 * (with background PNG decode worker), and one-shot texture dumper.
 *
 * Used by backend/psxgpu_hw.c to provide:
 *   1. Real Vulkan mipmaps + up to 16x hardware anisotropic filtering on 3D textures.
 *   2. Hash-based HD replacement PNG packs (<tex>-<clut>.png or <tex>.png) with mipmaps + AF.
 *
 * Note: this module deliberately avoids calling any Host_* functions so ac_backend never creates
 * a link cycle with ac_host. */

#define MAX_UPLOADS               256
#define MAX_CACHE                 1024
#define HT_SIZE                   2048
#define HT_MASK                   (HT_SIZE - 1)
#define MAX_DEFERRED_REL          1024
#define MAX_MIP_QUEUE             1024
#define MAX_DUMP_SEEN             4096
#define MAX_ASYNC_Q               256
#define MAX_PACK_PATH             512
#define PSXTEX_MAX_EXTRA_DIRS     32
#define MAX_HD_SIDE               4096
#define MAX_UPLOAD_BYTES_PER_FRAME (8u << 20)
#define MAX_UPLOAD_PER_FRAME      8

/* ---- thread synchronization ----
 * g_tex_mtx protects g_cache, g_buckets, g_uploads, g_page_list, g_deferred_rel, g_pack, and
 * PsxTex_LockReplay / PsxTex_UnlockReplay. g_lock protects only the async worker queues.
 * Lock order: never hold both at the same time (poll_hd_done drains under g_lock, then applies
 * under g_tex_mtx). */

static SDL_Mutex *g_tex_mtx;

static void ensure_tex_mtx(void) {
    if (!g_tex_mtx) {
        g_tex_mtx = SDL_CreateMutex();
    }
}

void PsxTex_LockReplay(void) {
    ensure_tex_mtx();
    if (g_tex_mtx) {
        SDL_LockMutex(g_tex_mtx);
    }
}

void PsxTex_UnlockReplay(void) {
    if (g_tex_mtx) {
        SDL_UnlockMutex(g_tex_mtx);
    }
}

/* ---- configuration ---- */

static int g_mipmaps;
static int g_aniso = 1;
static int g_hd_on;
static int g_dump_on;
static char g_tex_dir[512];
static char g_extra_dirs[PSXTEX_MAX_EXTRA_DIRS][512];
static int g_extra_dir_count;
static int g_pack_scanned;
static uint64_t g_hash_count;

uint64_t PsxTex_HashCount(void) { return g_hash_count; }

static int clamp_aniso(int level) {
    if (level >= 16) return 16;
    if (level >= 8)  return 8;
    if (level >= 4)  return 4;
    if (level >= 2)  return 2;
    return 1;
}

void PsxTex_SetMipmaps(int on) { g_mipmaps = on ? 1 : 0; }
int  PsxTex_Mipmaps(void)      { return g_mipmaps; }

void PsxTex_SetAnisotropy(int level) { g_aniso = clamp_aniso(level); }
int  PsxTex_Anisotropy(void)         { return g_aniso; }

static void reset_hd_state_locked(int hd_on);

void PsxTex_SetHdEnabled(int on) {
    int v = on ? 1 : 0;
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    if (g_hd_on != v) {
        g_hd_on = v;
        reset_hd_state_locked(v);
    }
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}
int  PsxTex_HdEnabled(void)      { return g_hd_on; }

void PsxTex_SetDumpEnabled(int on) { g_dump_on = on ? 1 : 0; }
int  PsxTex_DumpEnabled(void)      { return g_dump_on; }

static void normalize_dir(const char *in, char *out, size_t out_sz) {
    size_t n;
    if (!in || !in[0]) {
        out[0] = '\0';
        return;
    }
    snprintf(out, out_sz, "%s", in);
    n = strlen(out);
    while (n > 1 && (out[n - 1] == '/' || out[n - 1] == '\\')) {
        out[--n] = '\0';
    }
}

/* ---- pack directory index ---- */

typedef struct {
    uint64_t tex_hash;
    uint64_t clut_hash;
    int has_clut;
    int priority;
    char path[MAX_PACK_PATH];
} PackEntry;

static PackEntry *g_pack;
static int g_pack_count;
static int g_pack_cap;

static int pack_key_cmp(const PackEntry *pa, const PackEntry *pb) {
    if (pa->tex_hash != pb->tex_hash) return pa->tex_hash < pb->tex_hash ? -1 : 1;
    if (pa->has_clut != pb->has_clut) return pa->has_clut < pb->has_clut ? -1 : 1;
    if (pa->clut_hash != pb->clut_hash) return pa->clut_hash < pb->clut_hash ? -1 : 1;
    return 0;
}

static int pack_cmp(const void *a, const void *b) {
    const PackEntry *pa = (const PackEntry *)a;
    const PackEntry *pb = (const PackEntry *)b;
    int c = pack_key_cmp(pa, pb);
    if (c != 0) return c;
    if (pa->priority != pb->priority) return pa->priority > pb->priority ? -1 : 1;
    return 0;
}

static int parse_hex16(const char *s, uint64_t *out) {
    uint64_t v = 0;
    int i;
    for (i = 0; i < 16; i++) {
        char c = s[i];
        uint64_t d;
        if (c >= '0' && c <= '9')      d = (uint64_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uint64_t)(10 + c - 'a');
        else if (c >= 'A' && c <= 'F') d = (uint64_t)(10 + c - 'A');
        else return 0;
        v = (v << 4) | d;
    }
    *out = v;
    return 1;
}

static int parse_pack_filename(const char *name, uint64_t *tex_h, uint64_t *clut_h, int *has_clut) {
    size_t len;
    if (!name) return 0;
    len = strlen(name);
    if (len == 20 && SDL_strcasecmp(name + 16, ".png") == 0) {
        if (!parse_hex16(name, tex_h)) return 0;
        *clut_h = 0;
        *has_clut = 0;
        return 1;
    }
    if (len == 24 && SDL_strcasecmp(name + 16, "-pal.png") == 0) {
        if (!parse_hex16(name, tex_h)) return 0;
        *clut_h = 0;
        *has_clut = 2;
        return 1;
    }
    if (len == 37 && name[16] == '-' && SDL_strcasecmp(name + 33, ".png") == 0) {
        if (!parse_hex16(name, tex_h) || !parse_hex16(name + 17, clut_h)) return 0;
        *has_clut = 1;
        return 1;
    }
    return 0;
}

typedef struct {
    int depth;
    int priority;
} ScanCtx;

static void pack_add(uint64_t th, uint64_t ch, int has_clut, int priority, const char *full_path) {
    if (g_pack_count == g_pack_cap) {
        int ncap = g_pack_cap ? g_pack_cap * 2 : 64;
        PackEntry *np = (PackEntry *)realloc(g_pack, (size_t)ncap * sizeof(PackEntry));
        if (!np) return;
        g_pack = np;
        g_pack_cap = ncap;
    }
    g_pack[g_pack_count].tex_hash = th;
    g_pack[g_pack_count].clut_hash = ch;
    g_pack[g_pack_count].has_clut = has_clut;
    g_pack[g_pack_count].priority = priority;
    snprintf(g_pack[g_pack_count].path, MAX_PACK_PATH, "%s", full_path);
    g_pack_count++;
}

static SDL_EnumerationResult SDLCALL scan_dir_cb(void *userdata, const char *dirname, const char *fname) {
    ScanCtx *ctx = (ScanCtx *)userdata;
    char full[MAX_PACK_PATH];
    SDL_PathInfo info;
    uint64_t th = 0, ch = 0;
    int has_clut = 0;

    if (!fname || !fname[0] || fname[0] == '.') {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(full, sizeof(full), "%s%s", dirname, fname);
    if (!SDL_GetPathInfo(full, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (ctx->depth < 2 && SDL_strcasecmp(fname, "dumps") != 0) {
            ScanCtx sub = { ctx->depth + 1, ctx->priority };
            SDL_EnumerateDirectory(full, scan_dir_cb, &sub);
        }
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_FILE && parse_pack_filename(fname, &th, &ch, &has_clut)) {
        pack_add(th, ch, has_clut, ctx->priority, full);
    }
    return SDL_ENUM_CONTINUE;
}

int PsxTex_ScanPackDir(const char *dir) {
    char norm[512];
    int count, k;

    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);

    free(g_pack);
    g_pack = NULL;
    g_pack_count = 0;
    g_pack_cap = 0;

    normalize_dir(dir, norm, sizeof(norm));
    if (norm[0]) {
        ScanCtx ctx = { 0, 0 };
        SDL_EnumerateDirectory(norm, scan_dir_cb, &ctx);
    }
    for (k = 0; k < g_extra_dir_count; k++) {
        if (g_extra_dirs[k][0]) {
            ScanCtx ctx = { 0, 1 + k };
            SDL_EnumerateDirectory(g_extra_dirs[k], scan_dir_cb, &ctx);
        }
    }
    if (g_pack_count > 1) {
        int out = 1;
        qsort(g_pack, (size_t)g_pack_count, sizeof(PackEntry), pack_cmp);
        for (k = 1; k < g_pack_count; k++) {
            if (g_pack[k].tex_hash == g_pack[out - 1].tex_hash &&
                g_pack[k].has_clut == g_pack[out - 1].has_clut &&
                g_pack[k].clut_hash == g_pack[out - 1].clut_hash) {
                continue;
            }
            if (out != k) {
                g_pack[out] = g_pack[k];
            }
            out++;
        }
        g_pack_count = out;
    }
    g_pack_scanned = 1;
    reset_hd_state_locked(g_hd_on);
    count = g_pack_count;
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
    return count;
}

int PsxTex_PackCount(void) {
    return g_pack_count;
}

static int pack_find_exact(uint64_t tex_hash, uint64_t clut_hash, int has_clut) {
    int lo = 0, hi = g_pack_count - 1;
    PackEntry key;
    key.tex_hash = tex_hash;
    key.clut_hash = clut_hash;
    key.has_clut = has_clut;
    key.priority = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c = pack_key_cmp(&g_pack[mid], &key);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int PsxTex_LookupPackEx(uint64_t tex_hash, uint64_t clut_hash, int has_clut,
                        char *out_path, int out_sz, int *out_is_pal) {
    int idx = -1;
    if (out_is_pal) *out_is_pal = 0;
    if (g_pack_count == 0) return 0;
    if (has_clut) {
        idx = pack_find_exact(tex_hash, clut_hash, 1);
        if (idx < 0) {
            idx = pack_find_exact(tex_hash, 0, 2);
        }
        if (idx < 0) {
            idx = pack_find_exact(tex_hash, 0, 0);
        }
    } else {
        idx = pack_find_exact(tex_hash, 0, 0);
    }
    if (idx < 0) return 0;
    if (out_is_pal) *out_is_pal = (g_pack[idx].has_clut == 2) ? 1 : 0;
    if (out_path && out_sz > 0) {
        snprintf(out_path, (size_t)out_sz, "%s", g_pack[idx].path);
    }
    return 1;
}

int PsxTex_LookupPack(uint64_t tex_hash, uint64_t clut_hash, int has_clut,
                      char *out_path, int out_sz) {
    return PsxTex_LookupPackEx(tex_hash, clut_hash, has_clut, out_path, out_sz, NULL);
}

void PsxTex_SetDir(const char *dir) {
    char norm[512];
    normalize_dir(dir, norm, sizeof(norm));
    if (strcmp(norm, g_tex_dir) != 0) {
        snprintf(g_tex_dir, sizeof(g_tex_dir), "%s", norm);
        g_pack_scanned = 0;
    }
}

const char *PsxTex_Dir(void) {
    return g_tex_dir;
}

void PsxTex_ClearExtraDirs(void) {
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    if (g_extra_dir_count > 0) {
        g_extra_dir_count = 0;
        g_pack_scanned = 0;
    }
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

int PsxTex_AddExtraDir(const char *dir) {
    char norm[512];
    int idx = -1;
    normalize_dir(dir, norm, sizeof(norm));
    if (!norm[0]) {
        return -1;
    }
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    if (g_extra_dir_count < PSXTEX_MAX_EXTRA_DIRS) {
        idx = g_extra_dir_count++;
        snprintf(g_extra_dirs[idx], sizeof(g_extra_dirs[idx]), "%s", norm);
        g_pack_scanned = 0;
    }
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
    return idx;
}

/* ---- VRAM upload tracking & cache invalidation ---- */

typedef struct {
    int x, y, w, h;
    uint32_t seq;
} UploadRect;

static UploadRect g_uploads[MAX_UPLOADS];
static int g_upload_count;
static uint32_t g_upload_seq;
static uint32_t g_upload_gen = 1;
static uint32_t g_page_gen;
static uint16_t g_page_list[3][32][MAX_UPLOADS];
static uint16_t g_page_cnt[3][32];

typedef struct {
    int valid;
    int invalid;
    int ht_next;
    int mode;
    int tx, ty, rx, ry, rw, rh;
    int cx, cy;
    int px_x, px_y, px_w, px_h;     /* VRAM halfword rect for texels */
    int clut_x, clut_y, clut_w, clut_h; /* VRAM halfword rect for CLUT (0 if 15-bit) */
    uint64_t tex_hash;
    uint64_t clut_hash;
    int semi_class;
    int has_semi_class;
    int dumped;
    int gpu_is_hd;
    int upload_is_hd;
    int hd_checked;
    int hd_pending;
    uint64_t hd_gen;
    uint32_t last_used;
    void *gpu_tex;
    int gpu_w, gpu_h, mip_levels;
    int needs_upload;
    uint8_t *upload_rgba;
    int upload_w, upload_h;
} CacheEntry;

static CacheEntry g_cache[MAX_CACHE];
static int g_buckets[HT_SIZE];
static int g_ht_init;
static uint32_t g_frame_seq = 1;
static uint64_t g_next_gen = 1;
static void *g_deferred_rel[MAX_DEFERRED_REL];
static int g_deferred_count;
static void *g_mip_queue[MAX_MIP_QUEUE];
static int g_mip_count;
static SDL_GPUTransferBuffer *g_stage_tb;
static Uint32 g_stage_cap;

static void queue_release_tex(void *tex);

static void ensure_ht_init(void) {
    int i;
    if (g_ht_init) return;
    for (i = 0; i < HT_SIZE; i++) {
        g_buckets[i] = -1;
    }
    g_ht_init = 1;
}

static uint32_t cache_key_hash(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                               int cx, int cy) {
    uint32_t h = 2166136261u;
    h = (h ^ (uint32_t)mode) * 16777619u;
    h = (h ^ (uint32_t)tx)   * 16777619u;
    h = (h ^ (uint32_t)ty)   * 16777619u;
    h = (h ^ (uint32_t)rx)   * 16777619u;
    h = (h ^ (uint32_t)ry)   * 16777619u;
    h = (h ^ (uint32_t)rw)   * 16777619u;
    h = (h ^ (uint32_t)rh)   * 16777619u;
    if (mode != 2) {
        h = (h ^ (uint32_t)cx) * 16777619u;
        h = (h ^ (uint32_t)cy) * 16777619u;
    }
    return h & HT_MASK;
}

static int cache_find_locked(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                             int cx, int cy) {
    uint32_t b;
    int idx;
    ensure_ht_init();
    b = cache_key_hash(mode, tx, ty, rx, ry, rw, rh, cx, cy);
    for (idx = g_buckets[b]; idx >= 0; idx = g_cache[idx].ht_next) {
        const CacheEntry *c = &g_cache[idx];
        if (c->valid && c->mode == mode && c->tx == tx && c->ty == ty &&
            c->rx == rx && c->ry == ry && c->rw == rw && c->rh == rh &&
            (mode == 2 || (c->cx == cx && c->cy == cy))) {
            return idx;
        }
    }
    return -1;
}

static void cache_unlink_locked(int slot) {
    CacheEntry *e = &g_cache[slot];
    uint32_t b;
    int *pp;
    ensure_ht_init();
    b = cache_key_hash(e->mode, e->tx, e->ty, e->rx, e->ry, e->rw, e->rh, e->cx, e->cy);
    pp = &g_buckets[b];
    while (*pp >= 0) {
        if (*pp == slot) {
            *pp = e->ht_next;
            e->ht_next = -1;
            return;
        }
        pp = &g_cache[*pp].ht_next;
    }
    e->ht_next = -1;
}

static void cache_insert_locked(int slot) {
    CacheEntry *e = &g_cache[slot];
    uint32_t b;
    ensure_ht_init();
    b = cache_key_hash(e->mode, e->tx, e->ty, e->rx, e->ry, e->rw, e->rh, e->cx, e->cy);
    e->ht_next = g_buckets[b];
    g_buckets[b] = slot;
}

static void reset_hd_state_locked(int hd_on) {
    int i;
    for (i = 0; i < MAX_CACHE; i++) {
        CacheEntry *e = &g_cache[i];
        if (!e->valid) continue;
        if (hd_on) {
            e->hd_checked = 0;
        } else if (e->gpu_is_hd || e->upload_is_hd || e->hd_pending) {
            e->hd_gen = g_next_gen++;
            e->hd_pending = 0;
            e->hd_checked = 0;
            if (e->gpu_is_hd) {
                queue_release_tex(e->gpu_tex);
                e->gpu_tex = NULL;
                e->gpu_w = e->gpu_h = e->mip_levels = 0;
                e->gpu_is_hd = 0;
            }
            if (e->upload_is_hd) {
                free(e->upload_rgba);
                e->upload_rgba = NULL;
                e->upload_w = e->upload_h = 0;
                e->upload_is_hd = 0;
                e->needs_upload = 0;
            }
        }
    }
}

static int rect_overlap_axis(int a0, int aw, int b0, int bw, int limit) {
    int mask = limit - 1;
    int ax = a0 & mask;
    int bx = b0 & mask;
    if (aw >= limit || bw >= limit) return 1;
    if (ax + aw <= limit && bx + bw <= limit) {
        return ax < bx + bw && bx < ax + aw;
    }
    /* Split wrapping intervals into up to two non-wrapping ranges. */
    if (ax + aw > limit) {
        return rect_overlap_axis(ax, limit - ax, bx, bw, limit) ||
               rect_overlap_axis(0, ax + aw - limit, bx, bw, limit);
    }
    return rect_overlap_axis(ax, aw, bx, limit - bx, limit) ||
           rect_overlap_axis(ax, aw, 0, bx + bw - limit, limit);
}

static int rects_overlap(int x0, int y0, int w0, int h0, int x1, int y1, int w1, int h1) {
    if (w0 <= 0 || h0 <= 0 || w1 <= 0 || h1 <= 0) return 0;
    return rect_overlap_axis(x0, w0, x1, w1, PSXGPU_VRAM_W) &&
           rect_overlap_axis(y0, h0, y1, h1, PSXGPU_VRAM_H);
}

static void invalidate_locked(int x, int y, int w, int h) {
    int i;
    if (w <= 0 || h <= 0) return;
    for (i = 0; i < MAX_CACHE; i++) {
        CacheEntry *e = &g_cache[i];
        if (!e->valid || e->invalid) continue;
        if (rects_overlap(e->px_x, e->px_y, e->px_w, e->px_h, x, y, w, h) ||
            (e->clut_w > 0 && rects_overlap(e->clut_x, e->clut_y, e->clut_w, e->clut_h, x, y, w, h))) {
            e->invalid = 1;
        }
    }
}

static int rect_contains_nonwrap(int ox, int oy, int ow, int oh,
                                 int ix, int iy, int iw, int ih) {
    return ix >= ox && ix + iw <= ox + ow &&
           iy >= oy && iy + ih <= oy + oh;
}

static void prune_overwritten_uploads_locked(int x, int y, int w, int h, int keep_exact) {
    int i, write_idx = 0;
    if (w < 2 || h < 8) {
        return; /* Ignore 1-row CLUT loads and tiny patches. */
    }
    x &= (PSXGPU_VRAM_W - 1);
    y &= (PSXGPU_VRAM_H - 1);
    for (i = 0; i < g_upload_count; i++) {
        const UploadRect *u = &g_uploads[i];
        if (u->x == x && u->y == y && u->w == w && u->h == h) {
            if (keep_exact) {
                g_uploads[write_idx++] = *u;
            }
            continue;
        }
        if (rects_overlap(u->x, u->y, u->w, u->h, x, y, w, h) &&
            !rect_contains_nonwrap(u->x, u->y, u->w, u->h, x, y, w, h)) {
            continue; /* Old upload was completely or partially overwritten. */
        }
        g_uploads[write_idx++] = *u;
    }
    if (write_idx != g_upload_count) {
        g_upload_count = write_idx;
        g_upload_gen++;
    }
}

void PsxTex_Invalidate(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    invalidate_locked(x, y, w, h);
    prune_overwritten_uploads_locked(x, y, w, h, 0);
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

static void track_upload_rect_locked(int x, int y, int w, int h) {
    int i, slot = -1;
    uint32_t oldest = UINT32_MAX;
    if (w < 2 || h < 8) {
        return; /* Skip 1-row CLUT loads and tiny patches from the upload table. */
    }
    x &= (PSXGPU_VRAM_W - 1);
    y &= (PSXGPU_VRAM_H - 1);
    prune_overwritten_uploads_locked(x, y, w, h, 1);
    for (i = 0; i < g_upload_count; i++) {
        if (g_uploads[i].x == x && g_uploads[i].y == y &&
            g_uploads[i].w == w && g_uploads[i].h == h) {
            g_uploads[i].seq = ++g_upload_seq;
            return;
        }
    }
    if (g_upload_count < MAX_UPLOADS) {
        slot = g_upload_count++;
    } else {
        for (i = 0; i < MAX_UPLOADS; i++) {
            if (g_uploads[i].seq < oldest) {
                oldest = g_uploads[i].seq;
                slot = i;
            }
        }
    }
    if (slot >= 0) {
        g_uploads[slot].x = x;
        g_uploads[slot].y = y;
        g_uploads[slot].w = w;
        g_uploads[slot].h = h;
        g_uploads[slot].seq = ++g_upload_seq;
        g_upload_gen++;
    }
}

void PsxTex_TrackUpload(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    invalidate_locked(x, y, w, h);
    track_upload_rect_locked(x, y, w, h);
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

void PsxTex_TrackMove(int sx, int sy, int dx, int dy, int w, int h) {
    UploadRect saved[MAX_UPLOADS];
    int saved_count = 0;
    int i;
    if (w <= 0 || h <= 0) return;
    sx &= (PSXGPU_VRAM_W - 1);
    sy &= (PSXGPU_VRAM_H - 1);
    dx &= (PSXGPU_VRAM_W - 1);
    dy &= (PSXGPU_VRAM_H - 1);

    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);

    /* Preserve contained sub-rects when copying composite VRAM regions (e.g., AC part atlases). */
    for (i = 0; i < g_upload_count; i++) {
        const UploadRect *u = &g_uploads[i];
        if (u->x >= sx && u->x + u->w <= sx + w &&
            u->y >= sy && u->y + u->h <= sy + h) {
            saved[saved_count++] = *u;
        }
    }

    invalidate_locked(dx, dy, w, h);

    if (saved_count > 0) {
        /* Insertion-sort ascending by seq so enclosing rects precede newer nested sub-rects. */
        for (i = 1; i < saved_count; i++) {
            UploadRect tmp = saved[i];
            int j = i;
            while (j > 0 && saved[j - 1].seq > tmp.seq) {
                saved[j] = saved[j - 1];
                j--;
            }
            saved[j] = tmp;
        }
        prune_overwritten_uploads_locked(dx, dy, w, h, 0);
        for (i = 0; i < saved_count; i++) {
            track_upload_rect_locked(saved[i].x - sx + dx, saved[i].y - sy + dy,
                                     saved[i].w, saved[i].h);
        }
    } else {
        track_upload_rect_locked(dx, dy, w, h);
    }

    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

/* ---- dump seen set ---- */

typedef struct {
    uint64_t tex_hash;
    uint64_t clut_hash;
} DumpKey;

static DumpKey g_dumped[MAX_DUMP_SEEN];
static int g_dumped_count;

void PsxTex_ResetVram(void) {
    int i;
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    g_upload_count = 0;
    g_upload_seq = 0;
    g_upload_gen++;
    for (i = 0; i < MAX_CACHE; i++) {
        if (g_cache[i].valid) {
            g_cache[i].invalid = 1;
        }
    }
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

/* ---- sub-rect resolution ---- */

static int is_pow2(int v) {
    return v > 0 && (v & (v - 1)) == 0;
}

static void rebuild_page_index_locked(void) {
    int mode, p, i;
    for (mode = 0; mode < 3; mode++) {
        int shift = (mode == 0) ? 2 : (mode == 1 ? 1 : 0);
        int page_hw_w = 256 >> shift;
        for (p = 0; p < 32; p++) {
            int tx = (p & 15) * 64;
            int ty = (p >> 4) * 256;
            uint16_t *list = g_page_list[mode][p];
            int cnt = 0;
            for (i = 0; i < g_upload_count; i++) {
                const UploadRect *u = &g_uploads[i];
                int area, j;
                if (u->x < tx || u->x + u->w > tx + page_hw_w) continue;
                if (u->y < ty || u->y + u->h > ty + 256) continue;
                area = u->w * u->h;
                /* Insertion-sort ascending by area so first match is smallest enclosing upload. */
                j = cnt++;
                while (j > 0 && g_uploads[list[j - 1]].w * g_uploads[list[j - 1]].h > area) {
                    list[j] = list[j - 1];
                    j--;
                }
                list[j] = (uint16_t)i;
            }
            g_page_cnt[mode][p] = (uint16_t)cnt;
        }
    }
    g_page_gen = g_upload_gen;
}

static int resolve_rect_locked(int mode, int tx, int ty,
                               int mx, int my, int ox, int oy,
                               int umin, int vmin, int umax, int vmax,
                               int *rx, int *ry, int *rw, int *rh, int *wrap) {
    int shift = (mode == 0) ? 2 : (mode == 1 ? 1 : 0);
    int page_hw_w = 256 >> shift;
    int bx0, by0, bx1, by1;
    int i, best = -1;

    if (mx != 0 || my != 0) {
        int tile_w = ((~mx) & 255) + 1;
        int tile_h = ((~my) & 255) + 1;
        if (!is_pow2(tile_w) || !is_pow2(tile_h)) return 0;
        if ((ox & (tile_w - 1)) != 0 || (oy & (tile_h - 1)) != 0) return 0;
        *rx = ox & mx;
        *ry = oy & my;
        *rw = tile_w;
        *rh = tile_h;
        *wrap = PSXTEX_WRAP_REPEAT;
        return 1;
    }

    if (umin < 0) umin = 0;
    if (vmin < 0) vmin = 0;
    if (umax > 255) umax = 255;
    if (vmax > 255) vmax = 255;
    if (umin > umax) { int t = umin; umin = umax; umax = t; }
    if (vmin > vmax) { int t = vmin; vmin = vmax; vmax = t; }

    bx0 = tx + (umin >> shift);
    bx1 = tx + (umax >> shift) + 1;
    by0 = ty + vmin;
    by1 = ty + vmax + 1;

    if (g_page_gen != g_upload_gen) {
        rebuild_page_index_locked();
    }

    if (mode >= 0 && mode < 3 && (tx & 63) == 0 && (tx >= 0 && tx < 1024) &&
        (ty == 0 || ty == 256)) {
        int p = (tx >> 6) | ((ty >> 8) << 4);
        int cnt = g_page_cnt[mode][p];
        const uint16_t *list = g_page_list[mode][p];
        for (i = 0; i < cnt; i++) {
            const UploadRect *u = &g_uploads[list[i]];
            if (u->x <= bx0 && u->x + u->w >= bx1 && u->y <= by0 && u->y + u->h >= by1) {
                best = (int)list[i];
                break;
            }
        }
    } else {
        int best_area = 0x7FFFFFFF;
        for (i = 0; i < g_upload_count; i++) {
            const UploadRect *u = &g_uploads[i];
            int ux0 = u->x, uy0 = u->y;
            int ux1 = ux0 + u->w, uy1 = uy0 + u->h;
            int area;
            if (ux0 < tx || ux1 > tx + page_hw_w) continue;
            if (uy0 < ty || uy1 > ty + 256) continue;
            if (ux0 <= bx0 && ux1 >= bx1 && uy0 <= by0 && uy1 >= by1) {
                area = u->w * u->h;
                if (area < best_area) {
                    best_area = area;
                    best = i;
                }
            }
        }
    }

    if (best >= 0) {
        const UploadRect *u = &g_uploads[best];
        int x0 = (u->x - tx) << shift;
        int y0 = u->y - ty;
        int w0 = u->w << shift;
        int h0 = u->h;
        if (x0 + w0 > 256) w0 = 256 - x0;
        if (y0 + h0 > 256) h0 = 256 - y0;
        if (w0 > 0 && h0 > 0) {
            *rx = x0;
            *ry = y0;
            *rw = w0;
            *rh = h0;
            *wrap = PSXTEX_WRAP_CLAMP;
            return 1;
        }
    }

    *rx = 0;
    *ry = 0;
    *rw = 256;
    *rh = 256;
    *wrap = PSXTEX_WRAP_REPEAT;
    return 1;
}

int PsxTex_ResolveRect(int mode, int tx, int ty,
                       int mx, int my, int ox, int oy,
                       int umin, int vmin, int umax, int vmax,
                       int *rx, int *ry, int *rw, int *rh, int *wrap) {
    int ok;
    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    ok = resolve_rect_locked(mode, tx, ty, mx, my, ox, oy, umin, vmin, umax, vmax,
                             rx, ry, rw, rh, wrap);
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
    return ok;
}

/* ---- hashing & decoding ---- */

static uint64_t fnv_mix16(uint64_t h, uint16_t v) {
    h ^= (uint64_t)(v & 0xFFu);
    h *= 1099511628211ULL;
    h ^= (uint64_t)(v >> 8);
    h *= 1099511628211ULL;
    return h;
}

static uint64_t splitmix64(uint64_t x) {
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

void PsxTex_ComputeHash(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                        int cx, int cy, uint64_t *tex_hash, uint64_t *clut_hash) {
    int shift = (mode == 0) ? 2 : (mode == 1 ? 1 : 0);
    int hx0 = (tx + (rx >> shift)) & (PSXGPU_VRAM_W - 1);
    int hw  = rw >> shift;
    int x, y;
    uint64_t h = 14695981039346656037ULL;

    g_hash_count++;
    h = fnv_mix16(h, (uint16_t)mode);
    h = fnv_mix16(h, (uint16_t)rw);
    h = fnv_mix16(h, (uint16_t)rh);
    if (hx0 + hw <= PSXGPU_VRAM_W) {
        for (y = 0; y < rh; y++) {
            const uint16_t *p = &PsxGpu_Vram[(ty + ry + y) & (PSXGPU_VRAM_H - 1)][hx0];
            for (x = 0; x < hw; x++) {
                h = fnv_mix16(h, p[x]);
            }
        }
    } else {
        for (y = 0; y < rh; y++) {
            const uint16_t *row = PsxGpu_Vram[(ty + ry + y) & (PSXGPU_VRAM_H - 1)];
            for (x = 0; x < hw; x++) {
                h = fnv_mix16(h, row[(hx0 + x) & (PSXGPU_VRAM_W - 1)]);
            }
        }
    }
    *tex_hash = splitmix64(h);

    if (mode == 0 || mode == 1) {
        int n = (mode == 0) ? 16 : 256;
        uint64_t ch = 14695981039346656037ULL;
        const uint16_t *crow = PsxGpu_Vram[cy & (PSXGPU_VRAM_H - 1)];
        for (x = 0; x < n; x++) {
            ch = fnv_mix16(ch, crow[(cx + x) & (PSXGPU_VRAM_W - 1)]);
        }
        *clut_hash = splitmix64(ch);
    } else {
        *clut_hash = 0;
    }
}

static uint16_t vram_read16(int x, int y) {
    return PsxGpu_Vram[y & (PSXGPU_VRAM_H - 1)][x & (PSXGPU_VRAM_W - 1)];
}

static int compute_semi_class(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                              int cx, int cy) {
    int x, y;
    int has_opaque = 0, has_semi = 0;
    for (y = 0; y < rh; y++) {
        int vy = ty + ry + y;
        for (x = 0; x < rw; x++) {
            int u = rx + x;
            uint16_t t;
            if (mode == 0) {
                uint16_t word = vram_read16(tx + (u >> 2), vy);
                int idx = (word >> ((u & 3) * 4)) & 15;
                t = vram_read16(cx + idx, cy);
            } else if (mode == 1) {
                uint16_t word = vram_read16(tx + (u >> 1), vy);
                int idx = (word >> ((u & 1) * 8)) & 255;
                t = vram_read16(cx + idx, cy);
            } else {
                t = vram_read16(tx + u, vy);
            }
            if (t != 0) {
                if (t & 0x8000u) has_semi = 1;
                else has_opaque = 1;
                if (has_semi && has_opaque) return PSXTEX_SEMI_MIXED;
            }
        }
    }
    return has_semi ? PSXTEX_SEMI_ALL : PSXTEX_SEMI_NONE;
}

int PsxTex_DecodeRgba(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                      int cx, int cy, int bleed, uint8_t *out_rgba, int *out_semi_class) {
    int x, y;
    int has_opaque = 0, has_semi = 0;
    if (!out_rgba || rw <= 0 || rh <= 0) return 0;

    for (y = 0; y < rh; y++) {
        int vy = ty + ry + y;
        for (x = 0; x < rw; x++) {
            int u = rx + x;
            uint16_t t;
            uint8_t *dst = out_rgba + ((size_t)y * (size_t)rw + (size_t)x) * 4u;
            if (mode == 0) {
                uint16_t word = vram_read16(tx + (u >> 2), vy);
                int idx = (word >> ((u & 3) * 4)) & 15;
                t = vram_read16(cx + idx, cy);
            } else if (mode == 1) {
                uint16_t word = vram_read16(tx + (u >> 1), vy);
                int idx = (word >> ((u & 1) * 8)) & 255;
                t = vram_read16(cx + idx, cy);
            } else {
                t = vram_read16(tx + u, vy);
            }
            if (t == 0) {
                dst[0] = dst[1] = dst[2] = dst[3] = 0;
            } else {
                int r5 = t & 31;
                int g5 = (t >> 5) & 31;
                int b5 = (t >> 10) & 31;
                dst[0] = (uint8_t)((r5 << 3) | (r5 >> 2));
                dst[1] = (uint8_t)((g5 << 3) | (g5 >> 2));
                dst[2] = (uint8_t)((b5 << 3) | (b5 >> 2));
                dst[3] = 255;
                if (t & 0x8000u) has_semi = 1;
                else has_opaque = 1;
            }
        }
    }

    if (out_semi_class) {
        if (has_semi && has_opaque) *out_semi_class = PSXTEX_SEMI_MIXED;
        else if (has_semi)          *out_semi_class = PSXTEX_SEMI_ALL;
        else                        *out_semi_class = PSXTEX_SEMI_NONE;
    }

    if (bleed) {
        size_t bytes = (size_t)rw * (size_t)rh * 4u;
        uint8_t *src = (uint8_t *)malloc(bytes);
        if (src) {
            memcpy(src, out_rgba, bytes);
            for (y = 0; y < rh; y++) {
                for (x = 0; x < rw; x++) {
                    size_t idx = ((size_t)y * (size_t)rw + (size_t)x) * 4u;
                    int dx, dy, rs = 0, gs = 0, bs = 0, cnt = 0;
                    if (src[idx + 3] != 0) continue;
                    for (dy = -1; dy <= 1; dy++) {
                        int ny = y + dy;
                        if (ny < 0 || ny >= rh) continue;
                        for (dx = -1; dx <= 1; dx++) {
                            int nx = x + dx;
                            size_t nidx;
                            if (nx < 0 || nx >= rw) continue;
                            nidx = ((size_t)ny * (size_t)rw + (size_t)nx) * 4u;
                            if (src[nidx + 3] != 0) {
                                rs += src[nidx + 0];
                                gs += src[nidx + 1];
                                bs += src[nidx + 2];
                                cnt++;
                            }
                        }
                    }
                    if (cnt > 0) {
                        out_rgba[idx + 0] = (uint8_t)(rs / cnt);
                        out_rgba[idx + 1] = (uint8_t)(gs / cnt);
                        out_rgba[idx + 2] = (uint8_t)(bs / cnt);
                        out_rgba[idx + 3] = 0;
                    }
                }
            }
            free(src);
        }
    }
    return 1;
}

/* ---- PNG load & dump ---- */

int PsxTex_LoadPngRgba(const char *path, uint8_t **out_rgba, int *out_w, int *out_h) {
    SDL_Surface *raw = NULL;
    SDL_Surface *rgba = NULL;
    uint8_t *buf = NULL;
    int w, h, y;

    if (!path || !out_rgba || !out_w || !out_h) return 0;
    *out_rgba = NULL;
    *out_w = 0;
    *out_h = 0;

    raw = SDL_LoadPNG(path);
    if (!raw) return 0;
    if (raw->w <= 0 || raw->h <= 0 || raw->w > MAX_HD_SIDE || raw->h > MAX_HD_SIDE) {
        SDL_DestroySurface(raw);
        return 0;
    }
    rgba = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!rgba) return 0;
    w = rgba->w;
    h = rgba->h;
    buf = (uint8_t *)malloc((size_t)w * (size_t)h * 4u);
    if (!buf) {
        SDL_DestroySurface(rgba);
        return 0;
    }
    for (y = 0; y < h; y++) {
        memcpy(buf + (size_t)y * (size_t)w * 4u,
               (const uint8_t *)rgba->pixels + (size_t)y * (size_t)rgba->pitch,
               (size_t)w * 4u);
    }
    SDL_DestroySurface(rgba);
    *out_rgba = buf;
    *out_w = w;
    *out_h = h;
    return 1;
}

int PsxTex_DumpPngOnce(int mode, uint64_t tex_hash, uint64_t clut_hash,
                       int w, int h, const uint8_t *rgba_clean) {
    char dumps_dir[600];
    char path[700];
    SDL_Surface *surf;
    int i, ok = 0;

    if (!g_tex_dir[0] || !rgba_clean || w <= 0 || h <= 0) return 0;
    for (i = 0; i < g_dumped_count; i++) {
        if (g_dumped[i].tex_hash == tex_hash && g_dumped[i].clut_hash == clut_hash) {
            return 0;
        }
    }
    if (g_dumped_count < MAX_DUMP_SEEN) {
        g_dumped[g_dumped_count].tex_hash = tex_hash;
        g_dumped[g_dumped_count].clut_hash = clut_hash;
        g_dumped_count++;
    }
    snprintf(dumps_dir, sizeof(dumps_dir), "%s/dumps", g_tex_dir);
    SDL_CreateDirectory(g_tex_dir);
    SDL_CreateDirectory(dumps_dir);
    if (mode == 2) {
        snprintf(path, sizeof(path), "%s/%016llx.png",
                 dumps_dir, (unsigned long long)tex_hash);
    } else {
        snprintf(path, sizeof(path), "%s/%016llx-%016llx.png",
                 dumps_dir, (unsigned long long)tex_hash, (unsigned long long)clut_hash);
    }
    surf = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, (void *)rgba_clean, w * 4);
    if (surf) {
        ok = SDL_SavePNG(surf, path) ? 1 : 0;
        SDL_DestroySurface(surf);
    }
    return ok;
}

void PsxTex_ColorizePalRgba(uint8_t *rgba, int w, int h, const uint16_t clut[256]) {
    size_t count, i;
    if (!rgba || !clut || w <= 0 || h <= 0) return;
    count = (size_t)w * (size_t)h;
    for (i = 0; i < count; i++) {
        uint8_t *p = rgba + i * 4u;
        int a_in = p[3];
        int zone, pos256, lo, hi, frac, inv;
        uint16_t c0, c1;
        int r0, g0, b0, r1, g1, b1;
        if (a_in == 0) {
            p[0] = p[1] = p[2] = 0;
            continue;
        }
        zone = (p[1] >> 6) & 3;
        pos256 = (p[0] * 63 * 256 + 127) / 255;
        lo = pos256 >> 8;
        if (lo > 63) lo = 63;
        hi = (lo < 63) ? (lo + 1) : 63;
        frac = pos256 & 255;
        inv = 256 - frac;
        c0 = clut[zone * 64 + lo];
        c1 = clut[zone * 64 + hi];
        r0 = ((c0 & 31) << 3) | ((c0 & 31) >> 2);
        g0 = (((c0 >> 5) & 31) << 3) | (((c0 >> 5) & 31) >> 2);
        b0 = (((c0 >> 10) & 31) << 3) | (((c0 >> 10) & 31) >> 2);
        r1 = ((c1 & 31) << 3) | ((c1 & 31) >> 2);
        g1 = (((c1 >> 5) & 31) << 3) | (((c1 >> 5) & 31) >> 2);
        b1 = (((c1 >> 10) & 31) << 3) | (((c1 >> 10) & 31) >> 2);
        p[0] = (uint8_t)((r0 * inv + r1 * frac + 128) >> 8);
        p[1] = (uint8_t)((g0 * inv + g1 * frac + 128) >> 8);
        p[2] = (uint8_t)((b0 * inv + b1 * frac + 128) >> 8);
        p[3] = (uint8_t)a_in;
    }
}

/* ---- async HD PNG worker ---- */

typedef struct {
    int slot;
    uint64_t gen;
    int is_pal;
    uint16_t clut[256];
    char path[MAX_PACK_PATH];
} AsyncReq;

typedef struct {
    int slot;
    uint64_t gen;
    int ok;
    int w, h;
    uint8_t *rgba;
} AsyncDone;

static SDL_Thread *g_worker;
static SDL_Mutex *g_lock;
static SDL_Condition *g_cond;
static int g_worker_stop;
static AsyncReq g_req_q[MAX_ASYNC_Q];
static int g_req_head, g_req_tail;
static AsyncDone g_done_q[MAX_ASYNC_Q];
static int g_done_head, g_done_tail;

static int SDLCALL worker_main(void *arg) {
    (void)arg;
    for (;;) {
        AsyncReq req;
        AsyncDone done;
        int has = 0;

        SDL_LockMutex(g_lock);
        while (!g_worker_stop && g_req_head == g_req_tail) {
            SDL_WaitCondition(g_cond, g_lock);
        }
        if (g_worker_stop) {
            SDL_UnlockMutex(g_lock);
            break;
        }
        req = g_req_q[g_req_head];
        g_req_head = (g_req_head + 1) & (MAX_ASYNC_Q - 1);
        has = 1;
        SDL_UnlockMutex(g_lock);

        if (has) {
            memset(&done, 0, sizeof(done));
            done.slot = req.slot;
            done.gen = req.gen;
            done.ok = PsxTex_LoadPngRgba(req.path, &done.rgba, &done.w, &done.h);
            if (done.ok && done.rgba && req.is_pal) {
                PsxTex_ColorizePalRgba(done.rgba, done.w, done.h, req.clut);
            }

            SDL_LockMutex(g_lock);
            if (((g_done_tail + 1) & (MAX_ASYNC_Q - 1)) != g_done_head) {
                g_done_q[g_done_tail] = done;
                g_done_tail = (g_done_tail + 1) & (MAX_ASYNC_Q - 1);
            } else {
                free(done.rgba);
            }
            SDL_UnlockMutex(g_lock);
        }
    }
    return 0;
}

static int ensure_worker(void) {
    if (g_worker) return 1;
    if (!g_lock) g_lock = SDL_CreateMutex();
    if (!g_cond) g_cond = SDL_CreateCondition();
    if (!g_lock || !g_cond) return 0;
    g_worker_stop = 0;
    g_worker = SDL_CreateThread(worker_main, "psxtex_png", NULL);
    return g_worker != NULL;
}

static void queue_hd_load(int slot, uint64_t gen, const char *path,
                          int is_pal, const uint16_t *clut256) {
    int next;
    if (!ensure_worker()) return;
    SDL_LockMutex(g_lock);
    next = (g_req_tail + 1) & (MAX_ASYNC_Q - 1);
    if (next != g_req_head) {
        g_req_q[g_req_tail].slot = slot;
        g_req_q[g_req_tail].gen = gen;
        g_req_q[g_req_tail].is_pal = is_pal ? 1 : 0;
        if (is_pal && clut256) {
            memcpy(g_req_q[g_req_tail].clut, clut256, sizeof(g_req_q[g_req_tail].clut));
        }
        snprintf(g_req_q[g_req_tail].path, MAX_PACK_PATH, "%s", path);
        g_req_tail = next;
        SDL_SignalCondition(g_cond);
    }
    SDL_UnlockMutex(g_lock);
}

static void poll_hd_done(void) {
    AsyncDone local[MAX_ASYNC_Q];
    int n = 0, i;

    if (!g_lock) return;
    SDL_LockMutex(g_lock);
    while (g_done_head != g_done_tail && n < MAX_ASYNC_Q) {
        local[n++] = g_done_q[g_done_head];
        g_done_head = (g_done_head + 1) & (MAX_ASYNC_Q - 1);
    }
    SDL_UnlockMutex(g_lock);
    if (n == 0) return;

    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    for (i = 0; i < n; i++) {
        AsyncDone *d = &local[i];
        if (d->slot >= 0 && d->slot < MAX_CACHE) {
            CacheEntry *e = &g_cache[d->slot];
            if (e->valid && e->hd_gen == d->gen) {
                e->hd_pending = 0;
                if (d->ok && d->rgba) {
                    free(e->upload_rgba);
                    e->upload_rgba = d->rgba;
                    e->upload_w = d->w;
                    e->upload_h = d->h;
                    e->upload_is_hd = 1;
                    e->needs_upload = 1;
                    d->rgba = NULL;
                }
            }
        }
        free(d->rgba);
    }
    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

/* ---- GPU cache ---- */

static int calc_mip_levels(int w, int h) {
    int m = w > h ? w : h;
    int levels = 1;
    while (m > 1) {
        m >>= 1;
        levels++;
    }
    return levels;
}

static void queue_release_tex(void *tex) {
    if (!tex) return;
    if (g_deferred_count < MAX_DEFERRED_REL) {
        g_deferred_rel[g_deferred_count++] = tex;
    }
}

void PsxTex_BeginFrame(void) {
    g_frame_seq++;
    if (g_hd_on && !g_pack_scanned) {
        PsxTex_ScanPackDir(g_tex_dir);
    }
    poll_hd_done();
}

static void dump_entry_once_locked(CacheEntry *e) {
    size_t bytes = (size_t)e->rw * (size_t)e->rh * 4u;
    uint8_t *clean;
    if (!g_dump_on || !g_tex_dir[0] || e->dumped) return;
    e->dumped = 1;
    clean = (uint8_t *)malloc(bytes);
    if (clean) {
        PsxTex_DecodeRgba(e->mode, e->tx, e->ty, e->rx, e->ry, e->rw, e->rh,
                          e->cx, e->cy, 0, clean, &e->semi_class);
        e->has_semi_class = 1;
        PsxTex_DumpPngOnce(e->mode, e->tex_hash, e->clut_hash, e->rw, e->rh, clean);
        free(clean);
    }
}

static void queue_ps1_decode_locked(CacheEntry *e) {
    size_t bytes = (size_t)e->rw * (size_t)e->rh * 4u;
    uint8_t *rgba = (uint8_t *)malloc(bytes);
    if (!rgba) return;
    PsxTex_DecodeRgba(e->mode, e->tx, e->ty, e->rx, e->ry, e->rw, e->rh,
                      e->cx, e->cy, 1, rgba, &e->semi_class);
    e->has_semi_class = 1;
    free(e->upload_rgba);
    e->upload_rgba = rgba;
    e->upload_w = e->rw;
    e->upload_h = e->rh;
    e->upload_is_hd = 0;
    e->needs_upload = 1;
}

int PsxTex_ResolveForDraw(int mode, int tx, int ty, int cx, int cy,
                          int mx, int my, int ox, int oy,
                          int umin, int vmin, int umax, int vmax,
                          int require_hd, int allow_dump,
                          PsxTexResolved *out) {
    int rx, ry, rw, rh, wrap;
    int i, slot, rc = 0;
    uint32_t oldest = UINT32_MAX;
    CacheEntry *e;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));

    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);

    if (!resolve_rect_locked(mode, tx, ty, mx, my, ox, oy, umin, vmin, umax, vmax,
                             &rx, &ry, &rw, &rh, &wrap)) {
        if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
        return 0;
    }

    slot = cache_find_locked(mode, tx, ty, rx, ry, rw, rh, cx, cy);
    if (slot >= 0) {
        e = &g_cache[slot];
        e->last_used = g_frame_seq;
        if (e->invalid) {
            uint64_t nth = 0, nch = 0;
            PsxTex_ComputeHash(mode, tx, ty, rx, ry, rw, rh, cx, cy, &nth, &nch);
            e->invalid = 0;
            if (nth != e->tex_hash || nch != e->clut_hash) {
                e->tex_hash = nth;
                e->clut_hash = nch;
                e->hd_gen = g_next_gen++;
                e->hd_checked = 0;
                e->hd_pending = 0;
                e->dumped = 0;
                e->has_semi_class = 0;
                if (e->gpu_tex) {
                    queue_release_tex(e->gpu_tex);
                    e->gpu_tex = NULL;
                    e->gpu_w = e->gpu_h = e->mip_levels = 0;
                    e->gpu_is_hd = 0;
                }
                free(e->upload_rgba);
                e->upload_rgba = NULL;
                e->upload_w = e->upload_h = 0;
                e->upload_is_hd = 0;
                e->needs_upload = 0;
            }
        }
    } else {
        int shift = (mode == 0) ? 2 : (mode == 1 ? 1 : 0);
        slot = -1;
        for (i = 0; i < MAX_CACHE; i++) {
            if (!g_cache[i].valid) {
                slot = i;
                break;
            }
            if (g_cache[i].last_used < oldest) {
                oldest = g_cache[i].last_used;
                slot = i;
            }
        }
        e = &g_cache[slot];
        if (e->valid) {
            cache_unlink_locked(slot);
            queue_release_tex(e->gpu_tex);
            free(e->upload_rgba);
        }
        memset(e, 0, sizeof(*e));
        e->valid = 1;
        e->ht_next = -1;
        e->mode = mode;
        e->tx = tx;
        e->ty = ty;
        e->rx = rx;
        e->ry = ry;
        e->rw = rw;
        e->rh = rh;
        e->cx = cx;
        e->cy = cy;
        e->px_x = tx + (rx >> shift);
        e->px_y = ty + ry;
        e->px_w = rw >> shift;
        e->px_h = rh;
        if (mode == 0) {
            e->clut_x = cx; e->clut_y = cy; e->clut_w = 16; e->clut_h = 1;
        } else if (mode == 1) {
            e->clut_x = cx; e->clut_y = cy; e->clut_w = 256; e->clut_h = 1;
        }
        cache_insert_locked(slot);
        PsxTex_ComputeHash(mode, tx, ty, rx, ry, rw, rh, cx, cy, &e->tex_hash, &e->clut_hash);
        e->hd_gen = g_next_gen++;
        e->last_used = g_frame_seq;
    }

    if (allow_dump && g_dump_on && g_tex_dir[0] && !e->dumped) {
        dump_entry_once_locked(e);
    }

    if (g_hd_on && g_pack_count > 0 && !e->hd_checked) {
        char p[MAX_PACK_PATH];
        int is_pal = 0;
        e->hd_checked = 1;
        if (PsxTex_LookupPackEx(e->tex_hash, e->clut_hash, mode != 2, p, sizeof(p), &is_pal)) {
            uint16_t clut_snap[256];
            int use_pal = (is_pal && mode == 1);
            if (!e->has_semi_class) {
                e->semi_class = compute_semi_class(mode, tx, ty, rx, ry, rw, rh, cx, cy);
                e->has_semi_class = 1;
            }
            if (use_pal) {
                int ci;
                const uint16_t *crow = PsxGpu_Vram[cy & (PSXGPU_VRAM_H - 1)];
                for (ci = 0; ci < 256; ci++) {
                    clut_snap[ci] = crow[(cx + ci) & (PSXGPU_VRAM_W - 1)];
                }
            }
            if (!is_pal || use_pal) {
                e->hd_gen = g_next_gen++;
                e->hd_pending = 1;
                queue_hd_load(slot, e->hd_gen, p, use_pal, use_pal ? clut_snap : NULL);
            }
        }
    }

    if (!require_hd && !e->gpu_tex && !e->needs_upload && !e->hd_pending) {
        queue_ps1_decode_locked(e);
    }

    if (e->gpu_tex != NULL && (!require_hd || e->gpu_is_hd)) {
        out->gpu_tex = e->gpu_tex;
        out->rx = e->rx;
        out->ry = e->ry;
        out->rw = e->rw;
        out->rh = e->rh;
        out->gpu_w = e->gpu_w;
        out->gpu_h = e->gpu_h;
        out->wrap = wrap;
        out->semi_class = e->semi_class;
        out->is_hd = e->gpu_is_hd;
        rc = 1;
    }

    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
    return rc;
}

int PsxTex_ResolveForReplay(int mode, int tx, int ty, int cx, int cy,
                            int mx, int my, int ox, int oy,
                            int umin, int vmin, int umax, int vmax,
                            int require_hd, PsxTexResolved *out) {
    int rx, ry, rw, rh, wrap, slot;
    const CacheEntry *e;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!resolve_rect_locked(mode, tx, ty, mx, my, ox, oy, umin, vmin, umax, vmax,
                             &rx, &ry, &rw, &rh, &wrap)) {
        return 0;
    }
    slot = cache_find_locked(mode, tx, ty, rx, ry, rw, rh, cx, cy);
    if (slot < 0) return 0;
    e = &g_cache[slot];
    if (!e->gpu_tex || (require_hd && !e->gpu_is_hd)) return 0;
    out->gpu_tex = e->gpu_tex;
    out->rx = e->rx;
    out->ry = e->ry;
    out->rw = e->rw;
    out->rh = e->rh;
    out->gpu_w = e->gpu_w;
    out->gpu_h = e->gpu_h;
    out->wrap = wrap;
    out->semi_class = e->semi_class;
    out->is_hd = e->gpu_is_hd;
    return 1;
}

void PsxTex_MapAtlasUv(const PsxTexResolved *res,
                       float u_lo, float v_lo, float u_hi, float v_hi,
                       float raw_u, float raw_v,
                       float *out_u, float *out_v) {
    float u = (raw_u - (float)res->rx) / (float)res->rw;
    float v = (raw_v - (float)res->ry) / (float)res->rh;

    if (res->wrap == PSXTEX_WRAP_CLAMP) {
        if (res->gpu_w > 0 && u_lo < u_hi) {
            float hu = 0.5f / (float)res->gpu_w;
            float max_hu = 0.25f * ((u_hi - u_lo) / (float)res->rw);
            if (hu > max_hu) {
                hu = max_hu;
            }
            if (u_lo > (float)res->rx && raw_u <= u_lo) {
                u += hu;
            } else if (u_hi < (float)(res->rx + res->rw) && raw_u >= u_hi) {
                u -= hu;
            }
        }
        if (res->gpu_h > 0 && v_lo < v_hi) {
            float hv = 0.5f / (float)res->gpu_h;
            float max_hv = 0.25f * ((v_hi - v_lo) / (float)res->rh);
            if (hv > max_hv) {
                hv = max_hv;
            }
            if (v_lo > (float)res->ry && raw_v <= v_lo) {
                v += hv;
            } else if (v_hi < (float)(res->ry + res->rh) && raw_v >= v_hi) {
                v -= hv;
            }
        }
    }
    *out_u = u;
    *out_v = v;
}

void PsxTex_MapPolyUv(const PsxTexResolved *res,
                      float raw_u, float raw_v,
                      float *out_u, float *out_v) {
    *out_u = (raw_u - (float)res->rx + 0.5f) / (float)res->rw;
    *out_v = (raw_v - (float)res->ry + 0.5f) / (float)res->rh;
}

void PsxTex_UploadPending(void *device, void *copy_pass) {
    SDL_GPUDevice *dev = (SDL_GPUDevice *)device;
    SDL_GPUCopyPass *copy = (SDL_GPUCopyPass *)copy_pass;
    Uint32 total = 0, off = 0;
    int sel[MAX_UPLOAD_PER_FRAME];
    int nsel = 0, i;
    Uint8 *mapped;

    if (!dev || !copy) return;

    ensure_tex_mtx();
    if (g_tex_mtx) SDL_LockMutex(g_tex_mtx);
    g_mip_count = 0;

    for (i = 0; i < g_deferred_count; i++) {
        SDL_ReleaseGPUTexture(dev, (SDL_GPUTexture *)g_deferred_rel[i]);
    }
    g_deferred_count = 0;

    for (i = 0; i < MAX_CACHE && nsel < MAX_UPLOAD_PER_FRAME; i++) {
        CacheEntry *e = &g_cache[i];
        Uint32 bytes;
        if (!e->valid || !e->needs_upload || !e->upload_rgba || e->upload_w <= 0 || e->upload_h <= 0) {
            continue;
        }
        bytes = (Uint32)e->upload_w * (Uint32)e->upload_h * 4u;
        if (nsel > 0 && total + bytes > MAX_UPLOAD_BYTES_PER_FRAME) {
            continue;
        }
        if (!e->gpu_tex || e->gpu_w != e->upload_w || e->gpu_h != e->upload_h) {
            SDL_GPUTextureCreateInfo tci;
            int levels = calc_mip_levels(e->upload_w, e->upload_h);
            void *old_tex = e->gpu_tex;
            SDL_zero(tci);
            tci.type = SDL_GPU_TEXTURETYPE_2D;
            tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            tci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
            tci.width = (Uint32)e->upload_w;
            tci.height = (Uint32)e->upload_h;
            tci.layer_count_or_depth = 1;
            tci.num_levels = (Uint32)levels;
            e->gpu_tex = SDL_CreateGPUTexture(dev, &tci);
            e->gpu_w = e->upload_w;
            e->gpu_h = e->upload_h;
            e->mip_levels = levels;
            if (old_tex) {
                queue_release_tex(old_tex);
            }
        }
        if (!e->gpu_tex) {
            continue;
        }
        sel[nsel++] = i;
        total += bytes;
    }
    if (nsel == 0 || total == 0) {
        if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
        return;
    }

    if (total > g_stage_cap) {
        SDL_GPUTransferBufferCreateInfo ti;
        Uint32 ncap = g_stage_cap ? g_stage_cap : (4u << 20);
        while (ncap < total) ncap *= 2u;
        if (g_stage_tb) {
            SDL_ReleaseGPUTransferBuffer(dev, g_stage_tb);
        }
        SDL_zero(ti);
        ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        ti.size = ncap;
        g_stage_tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        g_stage_cap = g_stage_tb ? ncap : 0;
        if (!g_stage_tb) {
            if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
            return;
        }
    }

    mapped = (Uint8 *)SDL_MapGPUTransferBuffer(dev, g_stage_tb, true);
    if (!mapped) {
        if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
        return;
    }

    for (i = 0; i < nsel; i++) {
        CacheEntry *e = &g_cache[sel[i]];
        Uint32 bytes = (Uint32)e->upload_w * (Uint32)e->upload_h * 4u;
        memcpy(mapped + off, e->upload_rgba, bytes);
        off += bytes;
    }
    SDL_UnmapGPUTransferBuffer(dev, g_stage_tb);

    off = 0;
    for (i = 0; i < nsel; i++) {
        CacheEntry *e = &g_cache[sel[i]];
        Uint32 bytes = (Uint32)e->upload_w * (Uint32)e->upload_h * 4u;
        SDL_GPUTextureTransferInfo src;
        SDL_GPUTextureRegion dst;
        SDL_zero(src);
        src.transfer_buffer = g_stage_tb;
        src.offset = off;
        src.pixels_per_row = (Uint32)e->upload_w;
        src.rows_per_layer = (Uint32)e->upload_h;
        SDL_zero(dst);
        dst.texture = (SDL_GPUTexture *)e->gpu_tex;
        dst.mip_level = 0;
        dst.w = (Uint32)e->upload_w;
        dst.h = (Uint32)e->upload_h;
        dst.d = 1;
        SDL_UploadToGPUTexture(copy, &src, &dst, false);
        off += bytes;
        e->gpu_is_hd = e->upload_is_hd;
        if (e->mip_levels > 1 && g_mip_count < MAX_MIP_QUEUE) {
            g_mip_queue[g_mip_count++] = e->gpu_tex;
        }
        free(e->upload_rgba);
        e->upload_rgba = NULL;
        e->needs_upload = 0;
    }

    if (g_tex_mtx) SDL_UnlockMutex(g_tex_mtx);
}

void *PsxTex_GetGpuTex(int slot) {
    if (slot < 0 || slot >= MAX_CACHE || !g_cache[slot].valid) {
        return NULL;
    }
    return g_cache[slot].gpu_tex;
}

void PsxTex_GenerateMipmaps(void *cmd_buf) {
    SDL_GPUCommandBuffer *cmd = (SDL_GPUCommandBuffer *)cmd_buf;
    int i;
    if (!cmd) return;
    for (i = 0; i < g_mip_count; i++) {
        if (g_mip_queue[i]) {
            SDL_GenerateMipmapsForGPUTexture(cmd, (SDL_GPUTexture *)g_mip_queue[i]);
        }
    }
    g_mip_count = 0;
}

void PsxTex_ShutdownGpu(void *device) {
    SDL_GPUDevice *dev = (SDL_GPUDevice *)device;
    int i;

    if (g_worker) {
        SDL_LockMutex(g_lock);
        g_worker_stop = 1;
        SDL_BroadcastCondition(g_cond);
        SDL_UnlockMutex(g_lock);
        SDL_WaitThread(g_worker, NULL);
        g_worker = NULL;
    }
    if (g_lock) {
        SDL_LockMutex(g_lock);
        while (g_done_head != g_done_tail) {
            free(g_done_q[g_done_head].rgba);
            g_done_q[g_done_head].rgba = NULL;
            g_done_head = (g_done_head + 1) & (MAX_ASYNC_Q - 1);
        }
        g_req_head = g_req_tail = 0;
        SDL_UnlockMutex(g_lock);
        SDL_DestroyCondition(g_cond);
        SDL_DestroyMutex(g_lock);
        g_cond = NULL;
        g_lock = NULL;
    }
    if (g_tex_mtx) {
        SDL_LockMutex(g_tex_mtx);
    }
    for (i = 0; i < g_deferred_count; i++) {
        if (dev) {
            SDL_ReleaseGPUTexture(dev, (SDL_GPUTexture *)g_deferred_rel[i]);
        }
    }
    for (i = 0; i < MAX_CACHE; i++) {
        if (dev && g_cache[i].gpu_tex) {
            SDL_ReleaseGPUTexture(dev, (SDL_GPUTexture *)g_cache[i].gpu_tex);
        }
        free(g_cache[i].upload_rgba);
        memset(&g_cache[i], 0, sizeof(g_cache[i]));
        g_cache[i].ht_next = -1;
    }
    for (i = 0; i < HT_SIZE; i++) {
        g_buckets[i] = -1;
    }
    g_ht_init = 1;
    if (dev && g_stage_tb) {
        SDL_ReleaseGPUTransferBuffer(dev, g_stage_tb);
        g_stage_tb = NULL;
        g_stage_cap = 0;
    }
    g_deferred_count = 0;
    g_mip_count = 0;
    if (g_tex_mtx) {
        SDL_UnlockMutex(g_tex_mtx);
        SDL_DestroyMutex(g_tex_mtx);
        g_tex_mtx = NULL;
    }
}
