#ifndef HOST_SLANG_FFI_H
#define HOST_SLANG_FFI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AcSlangChain AcSlangChain;

enum {
    AC_SLANG_FMT_R8G8B8A8_UNORM = 0,
    AC_SLANG_FMT_R8G8B8A8_SRGB = 1,
    AC_SLANG_FMT_R16G16B16A16_FLOAT = 2,
    AC_SLANG_FMT_R32G32B32A32_FLOAT = 3,
    AC_SLANG_FMT_R10G10B10A2_UNORM = 4,
    AC_SLANG_FMT_R16G16_FLOAT = 5,
    AC_SLANG_FMT_R8G8_UNORM = 6,
    AC_SLANG_FMT_R8_UNORM = 7,
};

enum {
    AC_SLANG_FILTER_NEAREST = 0,
    AC_SLANG_FILTER_LINEAR = 1,
};

enum {
    AC_SLANG_WRAP_CLAMP_TO_EDGE = 0,
    AC_SLANG_WRAP_REPEAT = 1,
    AC_SLANG_WRAP_MIRRORED_REPEAT = 2,
};

enum {
    AC_SLANG_TEX_ORIGINAL = 0,
    AC_SLANG_TEX_SOURCE = 1,
    AC_SLANG_TEX_HISTORY = 2,
    AC_SLANG_TEX_PASS_OUTPUT = 3,
    AC_SLANG_TEX_PASS_FEEDBACK = 4,
    AC_SLANG_TEX_USER_LUT = 5,
};

enum {
    AC_SLANG_STAGE_VERTEX = 0,
    AC_SLANG_STAGE_FRAGMENT = 1,
};

typedef struct {
    int32_t pass_count;
    int32_t lut_count;
    int32_t max_history;
} AcSlangChainInfo;

typedef struct {
    const uint8_t *vert_spv;
    size_t vert_spv_len;
    const uint8_t *frag_spv;
    size_t frag_spv_len;
    uint32_t vert_num_samplers;
    uint32_t vert_num_ubos;
    uint32_t frag_num_samplers;
    uint32_t frag_num_ubos;
    int32_t vert_ubo_slot;
    int32_t vert_pcb_slot;
    int32_t frag_ubo_slot;
    int32_t frag_pcb_slot;
    int32_t format;
    int32_t filter;
    int32_t wrap;
    int32_t mipmap_input;
    int32_t srgb_framebuffer;
    int32_t uses_feedback;
    int32_t frame_count_mod;
    int32_t binding_count;
} AcSlangPassDesc;

typedef struct {
    int32_t stage;
    uint32_t slot;
    int32_t semantic;
    int32_t index;
    int32_t filter;
    int32_t wrap;
    int32_t mipmap;
} AcSlangBinding;

typedef struct {
    const uint8_t *rgba;
    size_t rgba_len;
    uint32_t width;
    uint32_t height;
    int32_t filter;
    int32_t wrap;
    int32_t mipmap;
} AcSlangLutDesc;

typedef struct {
    uint32_t w;
    uint32_t h;
} AcSlangSizePair;

typedef struct {
    const uint8_t *ubo_ptr;
    size_t ubo_len;
    const uint8_t *pcb_ptr;
    size_t pcb_len;
} AcSlangPassUniforms;

AcSlangChain *ac_slang_load_preset(const char *path, char *err_buf, size_t err_sz);
void ac_slang_free_chain(AcSlangChain *chain);
int ac_slang_chain_info(const AcSlangChain *chain, AcSlangChainInfo *out);
int ac_slang_get_pass(const AcSlangChain *chain, int pass_idx, AcSlangPassDesc *out);
int ac_slang_get_pass_bindings(const AcSlangChain *chain, int pass_idx, AcSlangBinding *out, int max_out);
int ac_slang_get_lut(const AcSlangChain *chain, int lut_idx, AcSlangLutDesc *out);
int ac_slang_calc_pass_size(const AcSlangChain *chain, int pass_idx,
                            uint32_t orig_w, uint32_t orig_h,
                            uint32_t src_w, uint32_t src_h,
                            uint32_t vp_w, uint32_t vp_h,
                            uint32_t *out_w, uint32_t *out_h);
int ac_slang_prepare_pass(AcSlangChain *chain, int pass_idx,
                          int is_final,
                          uint32_t frame_count,
                          uint32_t orig_w, uint32_t orig_h,
                          uint32_t src_w, uint32_t src_h,
                          uint32_t out_w, uint32_t out_h,
                          uint32_t vp_w, uint32_t vp_h,
                          const AcSlangSizePair *pass_sizes, int pass_size_count,
                          const AcSlangSizePair *feedback_sizes, int feedback_size_count,
                          const AcSlangSizePair *history_sizes, int history_size_count,
                          AcSlangPassUniforms *out);

#ifdef __cplusplus
}
#endif

#endif /* HOST_SLANG_FFI_H */
