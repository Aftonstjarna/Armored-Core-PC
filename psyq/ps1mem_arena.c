#include "psyq_types.h"
#include "ps1mem.h"

#ifdef AC_PIE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif

#include "ac_fn_tbl.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#if !defined(MAP_ANONYMOUS) && defined(MAP_ANON)
#define MAP_ANONYMOUS MAP_ANON
#endif
#endif

#define PS1_MMIO_OFF    (PS1_RAM_SIZE + PS1_HEAP_SIZE + PS1_SCRATCHPAD_SIZE)
#define PS1_POOL_OFF    (PS1_RAM_SIZE + PS1_HEAP_SIZE + 0x1000u)
#define PS1_POOL_CAP    (PS1_ARENA_TOTAL - PS1_POOL_OFF)
#define PS1_OT_ALIGN    ((uintptr_t)0x01000000u)

#define PS1_EXT_PAGE_SHIFT 20u
#define PS1_EXT_PAGE_SIZE  (1u << PS1_EXT_PAGE_SHIFT)
#define PS1_EXT_PAGE_MASK  ((uintptr_t)(PS1_EXT_PAGE_SIZE - 1u))
#define PS1_EXT_PAGE_CAP   1024u
#define PS1_EXT_HASH_CAP   2048u

u_char *Ps1_Ram;
u_char *Ps1_Heap;
u_char *Ps1_Scratchpad;

static u_char *g_arena_base;
static size_t g_pool_used;

static uintptr_t g_ext_pages[PS1_EXT_PAGE_CAP];
static uint32_t g_ext_page_next;

typedef struct {
    uintptr_t page_base;
    uint32_t slot_plus_one;
} ExtPageHashSlot;

static ExtPageHashSlot g_ext_hash[PS1_EXT_HASH_CAP];

typedef struct {
    uintptr_t src;
    size_t len;
    void *dst;
} LowCacheSlot;

#define LOW_CACHE_CAP 4096u
static LowCacheSlot g_str_cache[LOW_CACHE_CAP];
static LowCacheSlot g_bytes_cache[LOW_CACHE_CAP];

static uintptr_t hash_ptr(uintptr_t v) {
    uint64_t x = (uint64_t)v;
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return (uintptr_t)x;
}

static int ptr_in_low_window(const void *p) {
    if (!g_arena_base) {
        return 0;
    }
    return ((uintptr_t)p - (uintptr_t)g_arena_base) < PS1_ARENA_TOTAL;
}

void Ps1_PtrExtReset(void) {
    memset(g_ext_pages, 0, sizeof(g_ext_pages));
    memset(g_ext_hash, 0, sizeof(g_ext_hash));
    g_ext_page_next = 0;
}

uint32_t Ps1_PtrTo32Slow(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t page_base;
    size_t idx, i;

    if (a == 0u) {
        return 0u;
    }
    /* Already encoded handles, virtual addresses, or 32-bit small/sentinel integers (< 4 GB).
     * All real 64-bit PIE pointers (including macOS ARM64 above XNU's 4 GB __PAGEZERO) are >= 4 GB. */
    if (a <= 0xFFFFFFFFULL) {
        return (uint32_t)a;
    }
    page_base = a & ~PS1_EXT_PAGE_MASK;
    idx = (size_t)hash_ptr(page_base) & (PS1_EXT_HASH_CAP - 1u);
    for (i = 0; i < PS1_EXT_HASH_CAP; i++) {
        ExtPageHashSlot *sl = &g_ext_hash[(idx + i) & (PS1_EXT_HASH_CAP - 1u)];
        if (sl->page_base == page_base && sl->slot_plus_one != 0u) {
            uint32_t slot = sl->slot_plus_one - 1u;
            return PS1_VADDR_EXT_BASE | (slot << PS1_EXT_PAGE_SHIFT) | (uint32_t)(a & PS1_EXT_PAGE_MASK);
        }
        if (sl->slot_plus_one == 0u) {
            uint32_t slot;
            if (g_ext_page_next >= PS1_EXT_PAGE_CAP) {
#ifdef __ANDROID__
                __android_log_print(ANDROID_LOG_FATAL, "AC1",
                                    "[ps1mem] FATAL: external 1 MB pointer page table full (%u pages)",
                                    g_ext_page_next);
#endif
                fprintf(stderr, "[ps1mem] FATAL: external 1 MB pointer page table full (%u pages)\n", g_ext_page_next);
                abort();
            }
            slot = g_ext_page_next++;
            g_ext_pages[slot] = page_base;
            sl->page_base = page_base;
            sl->slot_plus_one = slot + 1u;
            return PS1_VADDR_EXT_BASE | (slot << PS1_EXT_PAGE_SHIFT) | (uint32_t)(a & PS1_EXT_PAGE_MASK);
        }
    }
#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_FATAL, "AC1", "[ps1mem] FATAL: external pointer hash table full");
#endif
    fprintf(stderr, "[ps1mem] FATAL: external pointer hash table full\n");
    abort();
}

void *Ps1_PtrFrom32Slow(uint32_t v) {
    if (v >= PS1_VADDR_EXT_BASE && v < PS1_VADDR_EXT_END) {
        uint32_t slot = (v - PS1_VADDR_EXT_BASE) >> PS1_EXT_PAGE_SHIFT;
        if (slot < g_ext_page_next && g_ext_pages[slot] != 0u) {
            return (void *)(g_ext_pages[slot] + (v & PS1_EXT_PAGE_MASK));
        }
    }
    if (v >= AC_FN_ID_BASE && v < AC_FN_ID_MAX) {
        return Ac_FnFrom32(v);
    }
    return (void *)(uintptr_t)v;
}

/* Allocate a 16 MB-aligned slab anywhere in the 64-bit address space so 24-bit GPU OT links
 * share one 16 MB window while complying with XNU's mandatory 4 GB __PAGEZERO on macOS ARM64. */
static u_char *map_aligned_slab(size_t total) {
#ifdef _WIN32
    int tries;
    for (tries = 0; tries < 64; tries++) {
        size_t big = total + PS1_OT_ALIGN;
        void *r = VirtualAlloc(NULL, big, MEM_RESERVE, PAGE_NOACCESS);
        if (!r) {
            return NULL;
        }
        uintptr_t a = (uintptr_t)r;
        uintptr_t aligned = (a + PS1_OT_ALIGN - 1u) & ~(PS1_OT_ALIGN - 1u);
        VirtualFree(r, 0, MEM_RELEASE);
        void *p = VirtualAlloc((void *)aligned, total, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (p != NULL && (((uintptr_t)p & (PS1_OT_ALIGN - 1u)) == 0u)) {
            return (u_char *)p;
        }
        if (p != NULL) {
            VirtualFree(p, 0, MEM_RELEASE);
        }
    }
    return NULL;
#else
    size_t big = total + PS1_OT_ALIGN;
    void *p = mmap(NULL, big, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        return NULL;
    }
    uintptr_t a = (uintptr_t)p;
    uintptr_t aligned = (a + PS1_OT_ALIGN - 1u) & ~(PS1_OT_ALIGN - 1u);
    if (aligned > a) {
        munmap((void *)a, aligned - a);
    }
    if (a + big > aligned + total) {
        munmap((void *)(aligned + total), (a + big) - (aligned + total));
    }
    return (u_char *)aligned;
#endif
}

#ifndef _WIN32
__attribute__((constructor))
#endif
int Ps1_ArenaInit(void) {
    u_char *base;
    if (g_arena_base != NULL) {
        return 0;
    }
    base = map_aligned_slab(PS1_ARENA_TOTAL);
    if (!base) {
        fprintf(stderr, "[ps1mem] FATAL: failed to map 8 MB 16 MB-aligned PS1 arena\n");
        return -1;
    }
    g_arena_base = base;
    Ps1_Ram = base;
    Ps1_Heap = base + PS1_RAM_SIZE;
    Ps1_Scratchpad = base + PS1_RAM_SIZE + PS1_HEAP_SIZE;
    g_pool_used = 0;

    /* Match retail default SIO status byte at offset 4. */
    base[PS1_MMIO_OFF + 4] = 0x80;
    return 0;
}

uint8_t *Ps1_MmioSio(void) {
    if (!g_arena_base && Ps1_ArenaInit() != 0) abort();
    return (uint8_t *)(g_arena_base + PS1_MMIO_OFF);
}

uint32_t *Ps1_MmioSioWord(void) {
    if (!g_arena_base && Ps1_ArenaInit() != 0) abort();
    return (uint32_t *)(g_arena_base + PS1_MMIO_OFF + 16u);
}

uint32_t *Ps1_MmioIrq(void) {
    if (!g_arena_base && Ps1_ArenaInit() != 0) abort();
    return (uint32_t *)(g_arena_base + PS1_MMIO_OFF + 32u);
}

void *Ps1_LowAlloc(size_t size, size_t align) {
    size_t mask;
    size_t off;
    void *ptr;

    if (!g_arena_base && Ps1_ArenaInit() != 0) {
        abort();
    }
    if (align == 0) {
        align = 16;
    }
    mask = align - 1u;
    off = (g_pool_used + mask) & ~mask;
    if (size == 0) {
        size = 1;
    }
    if (off > PS1_POOL_CAP || size > PS1_POOL_CAP - off) {
        fprintf(stderr, "[ps1mem] FATAL: low-window pool exhausted (used=%zu req=%zu cap=%zu)\n",
                g_pool_used, size, (size_t)PS1_POOL_CAP);
        abort();
    }
    ptr = g_arena_base + PS1_POOL_OFF + off;
    g_pool_used = off + size;
    return ptr;
}

const char *Ps1_LowStr(const char *s) {
    uintptr_t key;
    size_t idx, i, len;
    char *copy;

    if (!s || ptr_in_low_window(s)) {
        return s;
    }
    key = (uintptr_t)s;
    idx = (size_t)hash_ptr(key) & (LOW_CACHE_CAP - 1u);
    for (i = 0; i < LOW_CACHE_CAP; i++) {
        LowCacheSlot *sl = &g_str_cache[(idx + i) & (LOW_CACHE_CAP - 1u)];
        if (sl->src == 0) {
            len = strlen(s) + 1u;
            copy = (char *)Ps1_LowAlloc(len, 1);
            memcpy(copy, s, len);
            sl->src = key;
            sl->len = len;
            sl->dst = copy;
            return copy;
        }
        if (sl->src == key) {
            if (strcmp((const char *)sl->dst, s) == 0) {
                return (const char *)sl->dst;
            }
            /* Caller reused a mutable buffer with different content; store fresh copy. */
            len = strlen(s) + 1u;
            copy = (char *)Ps1_LowAlloc(len, 1);
            memcpy(copy, s, len);
            sl->len = len;
            sl->dst = copy;
            return copy;
        }
    }
    /* Cache full: allocate directly so correctness is preserved. */
    len = strlen(s) + 1u;
    copy = (char *)Ps1_LowAlloc(len, 1);
    memcpy(copy, s, len);
    return copy;
}

void *Ps1_LowInternBytes(const void *src, size_t len) {
    uintptr_t key;
    size_t idx, i;
    void *copy;

    if (!src || len == 0 || ptr_in_low_window(src)) {
        return (void *)src;
    }
    key = (uintptr_t)src;
    idx = (size_t)hash_ptr(key) & (LOW_CACHE_CAP - 1u);
    for (i = 0; i < LOW_CACHE_CAP; i++) {
        LowCacheSlot *sl = &g_bytes_cache[(idx + i) & (LOW_CACHE_CAP - 1u)];
        if (sl->src == 0) {
            copy = Ps1_LowAlloc(len, 16);
            memcpy(copy, src, len);
            sl->src = key;
            sl->len = len;
            sl->dst = copy;
            return copy;
        }
        if (sl->src == key && sl->len == len) {
            if (memcmp(sl->dst, src, len) != 0) {
                memcpy(sl->dst, src, len);
            }
            return sl->dst;
        }
    }
    copy = Ps1_LowAlloc(len, 16);
    memcpy(copy, src, len);
    return copy;
}
#else
/* PS1 main RAM (2 MB) and low-window heap (2 MB).
 * On ELF targets, keeping Ps1_Ram and Ps1_Heap in one 16 MB-aligned nobits section guarantees that
 * all 24-bit GPU OT packet links stay in the same 16 MB window. On COFF/PE targets, section
 * alignment is capped at 8192 bytes, so ac1 uses generated assembly (ac1_syms.S) and tools/check_pe_layout.py
 * verifies the 16 MB window; this file satisfies non-game targets (tests) that link ac_gte alone. */
#ifdef _WIN32
u_char Ps1_Ram[PS1_RAM_SIZE] __attribute__((section(".bss.ps1arena"), aligned(4096)));
#else
u_char Ps1_Ram[PS1_RAM_SIZE] __attribute__((section(".bss.ps1arena"), aligned(0x1000000)));
#endif
u_char Ps1_Heap[PS1_HEAP_SIZE] __attribute__((section(".bss.ps1arena"), aligned(16)));
#endif
