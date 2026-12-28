#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psyq/ps1mem.h"

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static int in_arena_vaddr(uint32_t v) {
#ifdef AC_PIE
    return v >= PS1_VADDR_ARENA_BASE && v < PS1_VADDR_ARENA_BASE + (uint32_t)PS1_ARENA_TOTAL;
#else
    return v != 0u && v < 0x80000000u;
#endif
}

static int in_arena_mem(const void *p) {
#ifdef AC_PIE
    return Ps1_Ram != NULL && ((uintptr_t)p - (uintptr_t)Ps1_Ram) < PS1_ARENA_TOTAL;
#else
    uintptr_t a = (uintptr_t)p;
    return a != 0u && a < 0x80000000u;
#endif
}

int main(void) {
    int rc = Ps1_ArenaInit();
    check(rc == 0, "Ps1_ArenaInit returns 0");
    check(Ps1_ArenaInit() == 0, "Ps1_ArenaInit is idempotent");

    check(in_arena_mem(Ps1_Ram), "Ps1_Ram inside arena");
    check(in_arena_mem(Ps1_Heap), "Ps1_Heap inside arena");
    check(in_arena_mem(Ps1_Scratchpad), "Ps1_Scratchpad inside arena");
#ifdef AC_PIE
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_Ram)), "Ps1_Ram encoded in arena vaddr range");
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_Heap)), "Ps1_Heap encoded in arena vaddr range");
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_Scratchpad)), "Ps1_Scratchpad encoded in arena vaddr range");
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_MmioSio())), "Ps1_MmioSio encoded in arena vaddr range");
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_MmioSioWord())), "Ps1_MmioSioWord encoded in arena vaddr range");
    check(in_arena_vaddr(Ps1_PtrTo32(Ps1_MmioIrq())), "Ps1_MmioIrq encoded in arena vaddr range");
    check(Ps1_MmioSio()[4] == 0x80, "SIO status default byte is 0x80");
    check(Ps1_PtrTo32(Ps1_Ram) == PS1_VADDR_ARENA_BASE, "Ps1_Ram maps to PS1_VADDR_ARENA_BASE");
    check((Ps1_PtrTo32(Ps1_Heap) & 0xFFFFFFu) == PS1_RAM_SIZE, "Ps1_Heap low 24 bits match offset");
    check(Ps1_PtrFrom32(Ps1_PtrTo32(Ps1_Ram)) == Ps1_Ram, "Ps1_Ram roundtrip exact");
    check(Ps1_PtrFrom32(Ps1_PtrTo32(Ps1_Heap)) == Ps1_Heap, "Ps1_Heap roundtrip exact");
    check(Ps1_PtrFrom32(Ps1_PtrTo32(Ps1_Scratchpad)) == Ps1_Scratchpad, "Ps1_Scratchpad roundtrip exact");
#endif

    {
        uintptr_t win = (uintptr_t)Ps1_Ram & ~(uintptr_t)0xFFFFFFu;
        const void *pts[4] = {
            Ps1_Ram,
            Ps1_Ram + PS1_RAM_SIZE - 1,
            Ps1_Heap,
            Ps1_Heap + PS1_HEAP_SIZE - 1,
        };
        int i;
        for (i = 0; i < 4; i++) {
            uintptr_t a = (uintptr_t)pts[i];
            check((a & ~(uintptr_t)0xFFFFFFu) == win, "Ps1_Ram/Ps1_Heap share 16 MB window");
            check((const void *)PS1_LINK_PTR(a & 0xFFFFFFu) == pts[i], "PS1_LINK_PTR roundtrip exact");
            check((const void *)PS1_LINK_PTR(Ps1_PtrTo32(pts[i]) & 0xFFFFFFu) == pts[i],
                  "PS1_LINK_PTR matches encoded vaddr low 24 bits");
        }
    }

#ifdef AC_PIE
    {
        void *p1 = Ps1_LowAlloc(13, 16);
        void *p2 = Ps1_LowAlloc(64, 64);
        check(in_arena_mem(p1) && ((uintptr_t)p1 & 15u) == 0, "Ps1_LowAlloc 16-byte aligned");
        check(in_arena_mem(p2) && ((uintptr_t)p2 & 63u) == 0, "Ps1_LowAlloc 64-byte aligned");

        const char *lit = "Armored Core PIE test";
        const char *s1 = Ps1_LowStr(lit);
        const char *s2 = Ps1_LowStr(lit);
        check(in_arena_mem(s1), "Ps1_LowStr returns arena pointer");
        check(in_arena_vaddr(Ps1_PtrTo32(s1)), "Ps1_LowStr encodes in arena vaddr range");
        check(s1 == s2, "Ps1_LowStr deduplicates identical source pointer");
        check(strcmp(s1, lit) == 0, "Ps1_LowStr preserves string content");
        check(Ps1_LowStr(s1) == s1, "Ps1_LowStr fast-paths already-in-arena pointer");

        char stack_buf[32];
        strcpy(stack_buf, "FIRST");
        const char *sb1 = Ps1_LowStr(stack_buf);
        check(in_arena_mem(sb1) && strcmp(sb1, "FIRST") == 0, "stack_buf FIRST");
        strcpy(stack_buf, "SECOND");
        const char *sb2 = Ps1_LowStr(stack_buf);
        check(in_arena_mem(sb2) && strcmp(sb2, "SECOND") == 0, "stack_buf SECOND updated");

        static const uint8_t desc[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
        void *d1 = Ps1_LowInternBytes(desc, sizeof(desc));
        void *d2 = Ps1_LowInternBytes(desc, sizeof(desc));
        check(in_arena_mem(d1) && d1 == d2, "Ps1_LowInternBytes deduplicates");
        check(memcmp(d1, desc, sizeof(desc)) == 0, "Ps1_LowInternBytes preserves bytes");

        /* External host pointers (> 4 GB on macOS ARM64 / PIE Linux) roundtrip via 1 MB page table. */
        uint8_t arr[64];
        memset(arr, 0xA5, sizeof(arr));
        uint32_t va = Ps1_PtrTo32(&arr[0]);
        check(va >= PS1_VADDR_EXT_BASE && va < PS1_VADDR_EXT_END, "stack ptr encoded in ext vaddr range");
        check(Ps1_PtrFrom32(va) == &arr[0], "stack ptr roundtrip exact");
        if ((va & 0xFFFFFu) + 4u < 0x100000u) {
            check(Ps1_PtrFrom32(va + 4u) == &arr[4], "ext page preserves byte-exact pointer arithmetic");
        }
        uint8_t *heap_buf = (uint8_t *)malloc(256);
        check(heap_buf != NULL, "malloc succeeded");
        if (heap_buf) {
            uint32_t hv = Ps1_PtrTo32(heap_buf);
            check(hv >= PS1_VADDR_EXT_BASE && hv < PS1_VADDR_EXT_END, "heap ptr encoded in ext vaddr range");
            check(Ps1_PtrFrom32(hv) == heap_buf, "heap ptr roundtrip exact");
            AcPtr32 slot;
            void *ret = Ps1_PtrAssign(&slot, heap_buf);
            check(ret == heap_buf && slot.v == hv, "Ps1_PtrAssign stores encoded vaddr and returns native ptr");
            check(Ps1_PtrUnwrap(slot) == heap_buf, "Ps1_PtrUnwrap recovers heap ptr");
            free(heap_buf);
        }

        /* Small integers and sentinels pass through unchanged. */
        {
            uint32_t ints[] = { 0u, 1u, 2u, 0x10050u, 0x7FFFFFFFu, 0xFFFFFFFFu };
            size_t k;
            for (k = 0; k < sizeof(ints) / sizeof(ints[0]); k++) {
                void *pp = Ps1_PtrFrom32(ints[k]);
                check(Ps1_PtrTo32(pp) == ints[k], "small int / sentinel passthrough roundtrip");
            }
        }

        /* Ps1_PtrFromUptr accepts NULL, encoded AcPtr32, and raw 64-bit host pointers. */
        check(Ps1_PtrFromUptr(0u) == NULL, "Ps1_PtrFromUptr(0) == NULL");
        check(Ps1_PtrFromUptr((uintptr_t)Ps1_PtrTo32(Ps1_Ram)) == Ps1_Ram,
              "Ps1_PtrFromUptr decodes arena AcPtr32");
        check(Ps1_PtrFromUptr((uintptr_t)va) == &arr[0],
              "Ps1_PtrFromUptr decodes ext AcPtr32");
        check(Ps1_PtrFromUptr((uintptr_t)Ps1_Ram) == Ps1_Ram,
              "Ps1_PtrFromUptr passes through raw 64-bit host pointer");
    }
#endif

    if (g_fails != 0) {
        fprintf(stderr, "arena_pie_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("arena_pie_test: all checks passed\n");
    return 0;
}
