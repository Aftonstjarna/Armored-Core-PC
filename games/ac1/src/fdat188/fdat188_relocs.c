/* Relocation table for FDAT_188.BIN (all 8 header slots point to 0x801B81E8). */
#include <stdint.h>
#include <stdio.h>

#include "psyq/ps1mem.h"
#ifdef AC_PIE
#include "psyq/ac_fn_tbl.h"
#endif

typedef struct {
    uint32_t slot;
    uint32_t orig;
    const void *fn;
} AcFuncReloc;

extern void f188_func_801B81E8(void);

static const AcFuncReloc g_func_relocs[] = {
    { 0x801B80C8u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80CCu, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80D0u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80D4u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80D8u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80DCu, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80E0u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801B80E4u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
};

void Ac1_RelocateFdat188(void) {
    size_t i;
    size_t bad_func = 0;
    for (i = 0; i < sizeof(g_func_relocs) / sizeof(g_func_relocs[0]); i++) {
        uint32_t *p = (uint32_t *)PS1_RAM(g_func_relocs[i].slot);
        uint32_t cur = *p;
        if (cur != g_func_relocs[i].orig) {
            if (bad_func < 8) {
                fprintf(stderr, "[reloc] Ac1_RelocateFdat188 func mismatch @0x%08X: got 0x%08X expected 0x%08X\n",
                        g_func_relocs[i].slot, cur, g_func_relocs[i].orig);
            }
            bad_func++;
            continue;
        }
#ifdef AC_PIE
        *p = Ac_FnTo32(g_func_relocs[i].fn);
#else
        *p = (uint32_t)(uintptr_t)g_func_relocs[i].fn;
#endif
    }
    printf("[reloc] Ac1_RelocateFdat188: data=0 (bad=0) func=%zu (bad=%zu)\n",
           sizeof(g_func_relocs) / sizeof(g_func_relocs[0]), bad_func);
    fflush(stdout);
}
