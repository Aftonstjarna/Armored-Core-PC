#ifndef PSYQ_PS1MEM_H
#define PSYQ_PS1MEM_H

#include <stddef.h>
#include <stdint.h>

#include "psyq_types.h"

/* PS1 memory map on PC. The game C names a few fixed PS1 addresses (heap 0x80075000 up to
 * 0x801FF000, RAM top 0x801FFFFF, scratchpad 0x1F800000). The native build maps them into
 * one arena with the size of PS1 main RAM: PS1_RAM(0x80075000) = Ps1_Ram + 0x75000.
 *
 * The 24-bit OT links (P1.4): game C stores (u32)p & 0xFFFFFF in GPU packets. On non-PIE builds
 * the exe is linked at a 16 MB-aligned image base below 2 GB. Under AC_PIE (PIE Linux, macOS
 * Apple Silicon with XNU's mandatory 4 GB __PAGEZERO, Android arm64), Ps1_ArenaInit() maps an
 * 8 MB 16 MB-aligned slab anywhere in the 64-bit address space holding Ps1_Ram (2 MB), Ps1_Heap
 * (2 MB), Ps1_Scratchpad (2 KB), MMIO dummies, and a 4 MB pool. 32-bit encoded pointers (AcPtr32)
 * use base-plus-offset encoding:
 *   0x00000000               -> NULL
 *   0x00000001 .. 0x0FFFFFFF -> pass-through small/medium integers
 *   0x10000000 .. 0x107FFFFF -> Ps1_Ram + (v - 0x10000000)  (24-bit OT offset matches directly)
 *   0x20000000 .. 0x5FFFFFFF -> 1,024 x 1 MB virtual page slots for external 64-bit host ptrs
 *   0x60000000 .. 0x6000FFFF -> 65,536 AcFn32 function handle entries
 *   0x60010000 .. 0xFFFFFFFF -> pass-through sentinels (e.g. 0x7FFFFFFF, 0xFFFFFFFF) */

#define PS1_RAM_SIZE 0x200000
#define PS1_HEAP_SIZE (2 * 1024 * 1024)
/* 1 KB on the PS1; twice that here: Gfx_CalcModelBoneMatrices keeps its bone nodes there
 * (0x44 bytes each, 0x48 in 64-bit, P1.12). */
#define PS1_SCRATCHPAD_SIZE 0x800
#define PS1_LOW_POOL_SIZE (4 * 1024 * 1024)
#define PS1_ARENA_TOTAL ((size_t)(PS1_RAM_SIZE + PS1_HEAP_SIZE + PS1_LOW_POOL_SIZE))

#define PS1_VADDR_ARENA_BASE 0x10000000u
#define PS1_VADDR_EXT_BASE   0x20000000u
#define PS1_VADDR_EXT_END    0x60000000u

#ifdef AC_PIE
typedef struct {
    uint32_t v;
} AcPtr32;

_Static_assert(sizeof(AcPtr32) == 4, "AcPtr32 must be 4 bytes");

extern u_char *Ps1_Ram;
extern u_char *Ps1_Heap;
extern u_char *Ps1_Scratchpad;

int Ps1_ArenaInit(void);
void *Ps1_LowAlloc(size_t size, size_t align);
const char *Ps1_LowStr(const char *s);
void *Ps1_LowInternBytes(const void *src, size_t len);
uint8_t *Ps1_MmioSio(void);
uint32_t *Ps1_MmioSioWord(void);
uint32_t *Ps1_MmioIrq(void);

uint32_t Ps1_PtrTo32Slow(const void *p);
void *Ps1_PtrFrom32Slow(uint32_t v);
void Ps1_PtrExtReset(void);

static inline uint32_t Ps1_PtrTo32(const void *p) {
    uintptr_t a = (uintptr_t)p;
    if (a == 0u) {
        return 0u;
    }
    if (Ps1_Ram != NULL) {
        uintptr_t off = a - (uintptr_t)Ps1_Ram;
        if (off < PS1_ARENA_TOTAL) {
            return PS1_VADDR_ARENA_BASE + (uint32_t)off;
        }
    }
    return Ps1_PtrTo32Slow(p);
}

static inline void *Ps1_PtrFrom32(uint32_t v) {
    if (v == 0u) {
        return (void *)0;
    }
    uint32_t off = v - PS1_VADDR_ARENA_BASE;
    if (off < (uint32_t)PS1_ARENA_TOTAL && Ps1_Ram != NULL) {
        return (void *)(Ps1_Ram + off);
    }
    return Ps1_PtrFrom32Slow(v);
}

static inline void *Ps1_PtrFromUptr(uintptr_t v) {
    if (v == 0u) {
        return (void *)0;
    }
    if (v >= PS1_VADDR_ARENA_BASE && v < PS1_VADDR_EXT_END) {
        return Ps1_PtrFrom32((uint32_t)v);
    }
    return (void *)v;
}

static inline AcPtr32 Ps1_PtrWrap(const void *p) {
    AcPtr32 r;
    r.v = Ps1_PtrTo32(p);
    return r;
}

static inline void *Ps1_PtrUnwrap(AcPtr32 p) {
    return Ps1_PtrFrom32(p.v);
}

static inline void *Ps1_PtrAssign(volatile AcPtr32 *dst, const void *val) {
    dst->v = Ps1_PtrTo32(val);
    return (void *)val;
}
#else
extern u_char Ps1_Ram[PS1_RAM_SIZE];
extern u_char Ps1_Heap[PS1_HEAP_SIZE];
extern u_char Ps1_Scratchpad[PS1_SCRATCHPAD_SIZE];

static inline int Ps1_ArenaInit(void) { return 0; }
static inline const char *Ps1_LowStr(const char *s) { return s; }
static inline void *Ps1_LowInternBytes(const void *src, size_t len) {
    (void)len;
    return (void *)src;
}
static inline uint32_t Ps1_PtrTo32(const void *p) {
    return (uint32_t)(uintptr_t)p;
}
static inline void *Ps1_PtrFrom32(uint32_t v) {
    return (void *)(uintptr_t)v;
}
static inline void *Ps1_PtrFromUptr(uintptr_t v) {
    return (void *)v;
}
#endif

/* A PS1 RAM address (KSEG0 / KUSEG / KSEG1 alike) inside the arena. */
#define PS1_RAM(addr) ((void *)(Ps1_Ram + ((u_long)(addr) & (PS1_RAM_SIZE - 1))))
/* A 24-bit GPU packet link (OT tag) back to a pointer in the 16 MB window of Ps1_Ram. */
#define PS1_LINK_PTR(link) \
    ((u_long *)(((uintptr_t)Ps1_Ram & ~(uintptr_t)0xFFFFFF) | ((uintptr_t)(link) & 0xFFFFFF)))
/* The 1 KB data cache used as fast RAM (0x1F800000). */
#define PS1_SCRATCHPAD ((void *)Ps1_Scratchpad)

#endif /* PSYQ_PS1MEM_H */
