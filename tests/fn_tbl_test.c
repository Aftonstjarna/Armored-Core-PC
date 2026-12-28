#include <stdint.h>
#include <stdio.h>

#include "psyq/ac_fn_tbl.h"

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static int dummy_fn_a(int x) { return x + 1; }
static int dummy_fn_b(int x) { return x * 2; }

int main(void) {
    int i;
    uint32_t ids[4096];

    Ac_FnReset();

    check(Ac_FnTo32(NULL) == 0u, "NULL -> 0");
    check(Ac_FnFrom32(0u) == NULL, "0 -> NULL");

    /* Encoded data virtual addresses in [0x10000000, 0x60000000) pass through unchanged. */
    {
        const void *lo1 = (const void *)(uintptr_t)0x10040000u;
        const void *lo2 = (const void *)(uintptr_t)0x5FFFFF00u;
        check(Ac_FnTo32(lo1) == 0x10040000u, "arena vaddr passthrough");
        check(Ac_FnTo32(lo2) == 0x5FFFFF00u, "ext vaddr passthrough");
    }

#ifdef AC_PIE
    /* Real Ps1_Ram pointers (potentially > 4 GB) roundtrip through Ac_FnTo32 / Ac_FnFrom32. */
    {
        check(Ps1_ArenaInit() == 0, "Ps1_ArenaInit succeeds");
        uint32_t rv = Ac_FnTo32(Ps1_Ram + 0x1234);
        check(rv == PS1_VADDR_ARENA_BASE + 0x1234u, "Ps1_Ram ptr encodes as arena vaddr in Ac_FnTo32");
        check(Ac_FnFrom32(rv) == Ps1_Ram + 0x1234, "Ac_FnFrom32 recovers Ps1_Ram ptr");
    }
#endif

    /* Real function pointers roundtrip through AcFn32. */
    {
        AcFn32 fa = Ac_FnWrap((const void *)dummy_fn_a);
        AcFn32 fb = Ac_FnWrap((const void *)dummy_fn_b);
        AcFn32 fa2 = Ac_FnWrap((const void *)dummy_fn_a);
        int (*ca)(int) = (int (*)(int))Ac_FnUnwrap(fa);
        int (*cb)(int) = (int (*)(int))Ac_FnUnwrap(fb);
        check(fa.id >= AC_FN_ID_BASE && fa.id < AC_FN_ID_MAX, "fa id in handle range");
        check(fb.id >= AC_FN_ID_BASE && fb.id < AC_FN_ID_MAX, "fb id in handle range");
        check(fa.id != fb.id, "distinct fns get distinct ids");
        check(fa.id == fa2.id, "duplicate registration returns same id");
        check(Ac_FnTo32((const void *)(uintptr_t)fa.id) == fa.id, "Ac_FnTo32 is idempotent on handle ids");
        check(Ac_FnFrom32((uint32_t)(int32_t)fa.id) == (const void *)dummy_fn_a, "s32 roundtrip recovers fn ptr");
        check(ca(41) == 42 && cb(21) == 42, "indirect call through unwrapped handle works");
    }

    /* 4,096 synthetic high 64-bit code pointers (> 4 GB) roundtrip without collision. */
    for (i = 0; i < 4096; i++) {
        const void *p = (const void *)(uintptr_t)(0x00007F0010000000ULL + (uint64_t)i * 64ULL);
        ids[i] = Ac_FnTo32(p);
        check(ids[i] >= AC_FN_ID_BASE && ids[i] < AC_FN_ID_MAX, "high ptr id in handle range");
        check(Ac_FnFrom32(ids[i]) == p, "high ptr roundtrip exact");
    }
    for (i = 0; i < 4096; i++) {
        const void *p = (const void *)(uintptr_t)(0x00007F0010000000ULL + (uint64_t)i * 64ULL);
        check(Ac_FnTo32(p) == ids[i], "high ptr re-lookup returns identical id");
    }

    if (g_fails != 0) {
        fprintf(stderr, "fn_tbl_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("fn_tbl_test: all checks passed\n");
    return 0;
}
