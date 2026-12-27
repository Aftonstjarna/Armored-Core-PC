#ifndef BACKEND_PSXGPU_TEX_H
#define BACKEND_PSXGPU_TEX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PSXTEX_SEMI_NONE  = 0,
    PSXTEX_SEMI_ALL   = 1,
    PSXTEX_SEMI_MIXED = 2
};

enum {
    PSXTEX_WRAP_CLAMP  = 0,
    PSXTEX_WRAP_REPEAT = 1
};

typedef struct {
    void *gpu_tex;   /* SDL_GPUTexture * (opaque to avoid SDL header requirement) */
    int rx, ry;      /* sub-rect origin inside the 256x256 texture page (texels) */
    int rw, rh;      /* sub-rect size inside the texture page (texels) */
    int gpu_w, gpu_h; /* backing GPU texture dimensions (pixels, 0 if unknown) */
    int wrap;        /* PSXTEX_WRAP_CLAMP or PSXTEX_WRAP_REPEAT */
    int semi_class;  /* PSXTEX_SEMI_NONE / ALL / MIXED */
    int is_hd;       /* 1 if backed by an HD replacement PNG */
} PsxTexResolved;

/* Config setters / getters (also forwarded by backend/psxgpu_hd.h). */
void PsxTex_SetMipmaps(int on);
int  PsxTex_Mipmaps(void);
void PsxTex_SetAnisotropy(int level);
int  PsxTex_Anisotropy(void);
void PsxTex_SetHdEnabled(int on);
int  PsxTex_HdEnabled(void);
void PsxTex_SetDumpEnabled(int on);
int  PsxTex_DumpEnabled(void);
void PsxTex_SetDir(const char *dir);
const char *PsxTex_Dir(void);
void PsxTex_ClearExtraDirs(void);
int  PsxTex_AddExtraDir(const char *dir);
int  PsxTex_PackCount(void);

/* VRAM tracking (called from backend/psxgpu.c). */
void PsxTex_ResetVram(void);
void PsxTex_TrackUpload(int x, int y, int w, int h);
void PsxTex_TrackMove(int sx, int sy, int dx, int dy, int w, int h);
void PsxTex_Invalidate(int x, int y, int w, int h);

/* Pure / testable helpers. */
int PsxTex_ResolveRect(int mode, int tx, int ty,
                       int mx, int my, int ox, int oy,
                       int umin, int vmin, int umax, int vmax,
                       int *rx, int *ry, int *rw, int *rh, int *wrap);
void PsxTex_ComputeHash(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                        int cx, int cy, uint64_t *tex_hash, uint64_t *clut_hash);
int PsxTex_DecodeRgba(int mode, int tx, int ty, int rx, int ry, int rw, int rh,
                      int cx, int cy, int bleed, uint8_t *out_rgba, int *out_semi_class);
int PsxTex_ScanPackDir(const char *dir);
int PsxTex_LookupPack(uint64_t tex_hash, uint64_t clut_hash, int has_clut,
                      char *out_path, int out_sz);
int PsxTex_LookupPackEx(uint64_t tex_hash, uint64_t clut_hash, int has_clut,
                        char *out_path, int out_sz, int *out_is_pal);
void PsxTex_ColorizePalRgba(uint8_t *rgba, int w, int h, const uint16_t clut[256]);
int PsxTex_LoadPngRgba(const char *path, uint8_t **out_rgba, int *out_w, int *out_h);
int PsxTex_DumpPngOnce(int mode, uint64_t tex_hash, uint64_t clut_hash,
                       int w, int h, const uint8_t *rgba_clean);
void PsxTex_MapAtlasUv(const PsxTexResolved *res,
                       float u_lo, float v_lo, float u_hi, float v_hi,
                       float raw_u, float raw_v,
                       float *out_u, float *out_v);
void PsxTex_MapPolyUv(const PsxTexResolved *res,
                      float raw_u, float raw_v,
                      float *out_u, float *out_v);

/* GPU cache lifecycle (called from backend/psxgpu_hw.c). */
void PsxTex_BeginFrame(void);
void PsxTex_LockReplay(void);
void PsxTex_UnlockReplay(void);
int  PsxTex_ResolveForDraw(int mode, int tx, int ty, int cx, int cy,
                           int mx, int my, int ox, int oy,
                           int umin, int vmin, int umax, int vmax,
                           int require_hd, int allow_dump,
                           PsxTexResolved *out);
int  PsxTex_ResolveForReplay(int mode, int tx, int ty, int cx, int cy,
                             int mx, int my, int ox, int oy,
                             int umin, int vmin, int umax, int vmax,
                             int require_hd, PsxTexResolved *out);
uint64_t PsxTex_HashCount(void);
void PsxTex_UploadPending(void *device, void *copy_pass);
void *PsxTex_GetGpuTex(int slot);
void PsxTex_GenerateMipmaps(void *cmd_buf);
void PsxTex_ShutdownGpu(void *device);

#ifdef __cplusplus
}
#endif

#endif /* BACKEND_PSXGPU_TEX_H */
