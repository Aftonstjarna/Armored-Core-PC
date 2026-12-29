#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif

#include "ac_fn_tbl.h"

#define AC_FN_CAP       (AC_FN_ID_MAX - AC_FN_ID_BASE)
#define AC_FN_HASH_CAP  16384u /* power of 2; >= 4x expected unique functions (~2600) */

const void *g_ac_fn_tbl[AC_FN_CAP];
static uint32_t g_fn_next;

typedef struct {
    uintptr_t ptr;
    uint32_t id;
} FnHashSlot;

static FnHashSlot g_fn_hash[AC_FN_HASH_CAP];

static size_t fn_hash_ptr(uintptr_t v) {
    uint64_t x = (uint64_t)v;
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return (size_t)x;
}

void Ac_FnReset(void) {
    memset(g_ac_fn_tbl, 0, sizeof(g_ac_fn_tbl));
    memset(g_fn_hash, 0, sizeof(g_fn_hash));
    g_fn_next = 0;
}

uint32_t Ac_FnTo32(const void *p) {
    uintptr_t addr = (uintptr_t)p;
    size_t idx, i;
    uint32_t id;

    if (addr == 0u) {
        return 0u;
    }
    if (addr >= AC_FN_ID_BASE && addr < AC_FN_ID_MAX) {
        return (uint32_t)addr;
    }
#ifdef AC_PIE
    if (Ps1_Ram != NULL) {
        uintptr_t off = addr - (uintptr_t)Ps1_Ram;
        if (off < PS1_ARENA_TOTAL) {
            return PS1_VADDR_ARENA_BASE + (uint32_t)off;
        }
    }
#endif
    if (addr >= PS1_VADDR_ARENA_BASE && addr < PS1_VADDR_EXT_END) {
        return (uint32_t)addr;
    }

    idx = fn_hash_ptr(addr) & (AC_FN_HASH_CAP - 1u);
    for (i = 0; i < AC_FN_HASH_CAP; i++) {
        FnHashSlot *sl = &g_fn_hash[(idx + i) & (AC_FN_HASH_CAP - 1u)];
        if (sl->ptr == addr) {
            return sl->id;
        }
        if (sl->ptr == 0u) {
            if (g_fn_next >= AC_FN_CAP) {
#ifdef __ANDROID__
                __android_log_print(ANDROID_LOG_FATAL, "AC1",
                                    "[ac_fn_tbl] FATAL: function handle table full (%u entries)", g_fn_next);
#endif
                fprintf(stderr, "[ac_fn_tbl] FATAL: function handle table full (%u entries)\n", g_fn_next);
                abort();
            }
            id = AC_FN_ID_BASE + g_fn_next;
            g_ac_fn_tbl[g_fn_next] = p;
            g_fn_next++;
            sl->ptr = addr;
            sl->id = id;
            return id;
        }
    }

#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_FATAL, "AC1", "[ac_fn_tbl] FATAL: function hash table full");
#endif
    fprintf(stderr, "[ac_fn_tbl] FATAL: function hash table full\n");
    abort();
}
