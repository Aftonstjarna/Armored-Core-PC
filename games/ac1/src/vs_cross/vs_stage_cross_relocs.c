/* Cross-mode relocation tables for VS stage overlays:
 * - FDAT_160..166 (0x50..0x54) loaded at 0x801B80C8 in FDAT_203 (slot shift -0x10398)
 * - FDAT_180..188 (0x5A..0x5E) loaded at 0x801C8460 in FDAT_204 (slot shift +0x10398)
 */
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
} AcCrossFuncReloc;

static void apply_cross_relocs(const char *name, const AcCrossFuncReloc *tbl, size_t n) {
    size_t i;
    size_t bad_func = 0;
    for (i = 0; i < n; i++) {
        uint32_t *p = (uint32_t *)PS1_RAM(tbl[i].slot);
        uint32_t cur = *p;
        if (cur != tbl[i].orig) {
            if (bad_func < 8) {
                fprintf(stderr, "[reloc] %s func mismatch @0x%08X: got 0x%08X expected 0x%08X\n",
                        name, tbl[i].slot, cur, tbl[i].orig);
            }
            bad_func++;
            continue;
        }
#ifdef AC_PIE
        *p = Ac_FnTo32(tbl[i].fn);
#else
        *p = (uint32_t)(uintptr_t)tbl[i].fn;
#endif
    }
    printf("[reloc] %s: data=0 (bad=0) func=%zu (bad=%zu)\n", name, n, bad_func);
    fflush(stdout);
}

/* FDAT_160..166 for Link VS (FDAT_203, base 0x801B80C8). */
extern void f160_203_func_801C8BA8(void);
extern void f160_203_func_801C8F00(void);
extern void f160_203_func_801C8F3C(void);

extern void f162_203_func_801C8B2C(void);
extern void f162_203_func_801C8CD0(void);
extern void f162_203_func_801C8D18(void);

extern void f164_203_func_801C89D4(void);
extern void f164_203_func_801C8D88(void);
extern void f164_203_func_801C8DC4(void);
extern void f164_203_func_801C8DCC(void);

extern void f166_203_func_801C87C4(void);
extern void f166_203_func_801C8800(void);

static const AcCrossFuncReloc g_f160_link_relocs[] = {
    { 0x801B80C8u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80CCu, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80D0u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80D4u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80D8u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80DCu, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80E0u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B80E4u, 0x801C8F3Cu, (const void *)f160_203_func_801C8F3C },
    { 0x801B8168u, 0x801C8BA8u, (const void *)f160_203_func_801C8BA8 },
    { 0x801B8170u, 0x801C8F00u, (const void *)f160_203_func_801C8F00 },
};

static const AcCrossFuncReloc g_f162_link_relocs[] = {
    { 0x801B80C8u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80CCu, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80D0u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80D4u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80D8u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80DCu, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80E0u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B80E4u, 0x801C8D18u, (const void *)f162_203_func_801C8D18 },
    { 0x801B8128u, 0x801C8B2Cu, (const void *)f162_203_func_801C8B2C },
    { 0x801B812Cu, 0x801C8CD0u, (const void *)f162_203_func_801C8CD0 },
};

static const AcCrossFuncReloc g_f164_link_relocs[] = {
    { 0x801B80C8u, 0x801C8DCCu, (const void *)f164_203_func_801C8DCC },
    { 0x801B80CCu, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80D0u, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80D4u, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80D8u, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80DCu, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80E0u, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B80E4u, 0x801C8DC4u, (const void *)f164_203_func_801C8DC4 },
    { 0x801B8128u, 0x801C89D4u, (const void *)f164_203_func_801C89D4 },
    { 0x801B816Cu, 0x801C8D88u, (const void *)f164_203_func_801C8D88 },
};

static const AcCrossFuncReloc g_f166_link_relocs[] = {
    { 0x801B80C8u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80CCu, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80D0u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80D4u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80D8u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80DCu, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80E0u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B80E4u, 0x801C8800u, (const void *)f166_203_func_801C8800 },
    { 0x801B8168u, 0x801C87C4u, (const void *)f166_203_func_801C87C4 },
};

void Ac1_RelocateFdat160ForLink(void) {
    apply_cross_relocs("Ac1_RelocateFdat160ForLink", g_f160_link_relocs,
                       sizeof(g_f160_link_relocs) / sizeof(g_f160_link_relocs[0]));
}

void Ac1_RelocateFdat162ForLink(void) {
    apply_cross_relocs("Ac1_RelocateFdat162ForLink", g_f162_link_relocs,
                       sizeof(g_f162_link_relocs) / sizeof(g_f162_link_relocs[0]));
}

void Ac1_RelocateFdat164ForLink(void) {
    apply_cross_relocs("Ac1_RelocateFdat164ForLink", g_f164_link_relocs,
                       sizeof(g_f164_link_relocs) / sizeof(g_f164_link_relocs[0]));
}

void Ac1_RelocateFdat166ForLink(void) {
    apply_cross_relocs("Ac1_RelocateFdat166ForLink", g_f166_link_relocs,
                       sizeof(g_f166_link_relocs) / sizeof(g_f166_link_relocs[0]));
}

/* FDAT_180..188 for Splitscreen VS (FDAT_204, base 0x801C8460). */
extern void f180_204_func_801B8280(void);
extern void f180_204_func_801B82DC(void);
extern void f180_204_func_801B83F8(void);
extern void f180_204_func_801B8670(void);
extern void f180_204_func_801B86AC(void);
extern void f180_204_func_801B86B4(void);

extern void f182_204_func_801B8440(void);
extern void f182_204_func_801B8560(void);
extern void f182_204_func_801B85D0(void);
extern void f182_204_func_801B86EC(void);
extern void f182_204_func_801B8964(void);
extern void f182_204_func_801B89A0(void);

extern void f184_204_func_801B8440(void);
extern void f184_204_func_801B8490(void);
extern void f184_204_func_801B8708(void);
extern void f184_204_func_801B8744(void);

extern void f186_204_func_801B8440(void);
extern void f186_204_func_801B855C(void);
extern void f186_204_func_801B87D4(void);
extern void f186_204_func_801B8810(void);

extern void f188_func_801B81E8(void);

static const AcCrossFuncReloc g_f180_vs_relocs[] = {
    { 0x801C8460u, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C8464u, 0x801B86B4u, (const void *)f180_204_func_801B86B4 },
    { 0x801C8468u, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C846Cu, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C8470u, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C8474u, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C8478u, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C847Cu, 0x801B86ACu, (const void *)f180_204_func_801B86AC },
    { 0x801C84C0u, 0x801B8280u, (const void *)f180_204_func_801B8280 },
    { 0x801C8500u, 0x801B82DCu, (const void *)f180_204_func_801B82DC },
    { 0x801C8508u, 0x801B83F8u, (const void *)f180_204_func_801B83F8 },
    { 0x801C850Cu, 0x801B8670u, (const void *)f180_204_func_801B8670 },
};

static const AcCrossFuncReloc g_f182_vs_relocs[] = {
    { 0x801C8460u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C8464u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C8468u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C846Cu, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C8470u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C8474u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C8478u, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C847Cu, 0x801B89A0u, (const void *)f182_204_func_801B89A0 },
    { 0x801C84C0u, 0x801B8440u, (const void *)f182_204_func_801B8440 },
    { 0x801C84C4u, 0x801B8560u, (const void *)f182_204_func_801B8560 },
    { 0x801C8500u, 0x801B85D0u, (const void *)f182_204_func_801B85D0 },
    { 0x801C8508u, 0x801B86ECu, (const void *)f182_204_func_801B86EC },
    { 0x801C850Cu, 0x801B8964u, (const void *)f182_204_func_801B8964 },
};

static const AcCrossFuncReloc g_f184_vs_relocs[] = {
    { 0x801C8460u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C8464u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C8468u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C846Cu, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C8470u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C8474u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C8478u, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C847Cu, 0x801B8744u, (const void *)f184_204_func_801B8744 },
    { 0x801C84C0u, 0x801B8440u, (const void *)f184_204_func_801B8440 },
    { 0x801C8500u, 0x801B8490u, (const void *)f184_204_func_801B8490 },
    { 0x801C8508u, 0x801B8708u, (const void *)f184_204_func_801B8708 },
};

static const AcCrossFuncReloc g_f186_vs_relocs[] = {
    { 0x801C8460u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C8464u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C8468u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C846Cu, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C8470u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C8474u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C8478u, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C847Cu, 0x801B8810u, (const void *)f186_204_func_801B8810 },
    { 0x801C84C0u, 0x801B8440u, (const void *)f186_204_func_801B8440 },
    { 0x801C8504u, 0x801B855Cu, (const void *)f186_204_func_801B855C },
    { 0x801C8508u, 0x801B87D4u, (const void *)f186_204_func_801B87D4 },
};

static const AcCrossFuncReloc g_f188_vs_relocs[] = {
    { 0x801C8460u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C8464u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C8468u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C846Cu, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C8470u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C8474u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C8478u, 0x801B81E8u, (const void *)f188_func_801B81E8 },
    { 0x801C847Cu, 0x801B81E8u, (const void *)f188_func_801B81E8 },
};

void Ac1_RelocateFdat180ForVs(void) {
    apply_cross_relocs("Ac1_RelocateFdat180ForVs", g_f180_vs_relocs,
                       sizeof(g_f180_vs_relocs) / sizeof(g_f180_vs_relocs[0]));
}

void Ac1_RelocateFdat182ForVs(void) {
    apply_cross_relocs("Ac1_RelocateFdat182ForVs", g_f182_vs_relocs,
                       sizeof(g_f182_vs_relocs) / sizeof(g_f182_vs_relocs[0]));
}

void Ac1_RelocateFdat184ForVs(void) {
    apply_cross_relocs("Ac1_RelocateFdat184ForVs", g_f184_vs_relocs,
                       sizeof(g_f184_vs_relocs) / sizeof(g_f184_vs_relocs[0]));
}

void Ac1_RelocateFdat186ForVs(void) {
    apply_cross_relocs("Ac1_RelocateFdat186ForVs", g_f186_vs_relocs,
                       sizeof(g_f186_vs_relocs) / sizeof(g_f186_vs_relocs[0]));
}

void Ac1_RelocateFdat188ForVs(void) {
    apply_cross_relocs("Ac1_RelocateFdat188ForVs", g_f188_vs_relocs,
                       sizeof(g_f188_vs_relocs) / sizeof(g_f188_vs_relocs[0]));
}
