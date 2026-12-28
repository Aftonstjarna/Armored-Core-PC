#ifndef PSXGPU_FILTER_H
#define PSXGPU_FILTER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize / tear down the SDL_GPU .slangp filter chain runtime. */
int PsxFilter_Init(void *sdl_gpu_device);
void PsxFilter_Shutdown(void);

/* Configure sidecar filters/ directory and active .slangp preset (empty/"off"/"none" disables). */
void PsxFilter_SetDir(const char *dir);
const char *PsxFilter_GetDir(void);
void PsxFilter_SetPreset(const char *rel_or_abs);
const char *PsxFilter_GetPreset(void);
int PsxFilter_IsActive(void);

/* Scan filters_dir recursively for .slangp presets (sorted alphabetically). */
int PsxFilter_RefreshList(void);
int PsxFilter_PresetCount(void);
const char *PsxFilter_PresetRelPath(int idx);
const char *PsxFilter_PresetLabel(int idx);

/* Execute the active .slangp chain on src_tex (src_w x src_h), optionally downsampled to
 * (in_w x in_h) before pass 0, targeting dst_w x dst_h.
 * Returns an SDL_GPUTexture* (R8G8B8A8_UNORM, dst_w x dst_h) owned by PsxFilter, or NULL if
 * inactive / failed (caller falls back to presenting src_tex directly). */
void *PsxFilter_Apply(void *src_tex, int src_w, int src_h,
                      int in_w, int in_h,
                      int dst_w, int dst_h, uint32_t frame_count);

#ifdef __cplusplus
}
#endif

#endif /* PSXGPU_FILTER_H */
