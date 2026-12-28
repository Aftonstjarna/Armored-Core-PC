#ifndef PSYQ_AC_FN_TBL_H
#define PSYQ_AC_FN_TBL_H

#include <stdint.h>

#include "ps1mem.h"

/* 32-bit handle table for function pointers stored inside PS1 structs.
 * Avoids 64-bit pointer truncation under PIE/ASLR (including > 4 GB macOS ARM64)
 * and avoids calling through __ptr32 on AArch64.
 * Encoded data addresses in [0x10000000, 0x60000000) pass through unchanged so
 * generic slots (e.g. Obj8004DEB0::unk80) can carry either code or data. */

#define AC_FN_ID_BASE 0x60000000u
#define AC_FN_ID_MAX  0x60010000u

typedef struct {
    uint32_t id;
} AcFn32;

_Static_assert(sizeof(AcFn32) == 4, "AcFn32 must be 4 bytes");

extern const void *g_ac_fn_tbl[AC_FN_ID_MAX - AC_FN_ID_BASE];

uint32_t Ac_FnTo32(const void *p);
void Ac_FnReset(void);

static inline AcFn32 Ac_FnWrap(const void *p) {
    AcFn32 f;
    f.id = Ac_FnTo32(p);
    return f;
}

static inline void *Ac_FnFrom32(uint32_t id) {
    if (id == 0u) {
        return (void *)0;
    }
    if (id >= AC_FN_ID_BASE && id < AC_FN_ID_MAX) {
        return (void *)(uintptr_t)g_ac_fn_tbl[id - AC_FN_ID_BASE];
    }
    return Ps1_PtrFrom32(id);
}

static inline void *Ac_FnUnwrap(AcFn32 f) {
    return Ac_FnFrom32(f.id);
}

#endif /* PSYQ_AC_FN_TBL_H */
