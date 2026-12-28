#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define test_mkdir(p) _mkdir(p)
#define test_rmdir(p) _rmdir(p)
#define test_pid() _getpid()
#else
#include <sys/stat.h>
#include <unistd.h>
#define test_mkdir(p) mkdir((p), 0700)
#define test_rmdir(p) rmdir(p)
#define test_pid() ((int)getpid())
#endif

#include "host/locale.h"
#ifdef AC_PIE
#include "psyq/ps1mem.h"
#endif

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static void write_file(const char *path, const char *data, size_t len) {
    FILE *fp = fopen(path, "wb");
    if (fp) {
        fwrite(data, 1, len, fp);
        fclose(fp);
    }
}

int main(void) {
    char base_dir[256];
    char root[320], assets[384], loc_dir[448], jp_dir[512], es_dir[512], undub_dir[448];
    char p[640];
    char dummy[64];
    const char *env_tmp;
    size_t blen;
    const AcLocaleInfo *info;

    memset(dummy, 0x42, sizeof(dummy));
    env_tmp = getenv("TEMP");
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = getenv("TMP");
    }
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = "/tmp";
    }
    snprintf(base_dir, sizeof(base_dir), "%s", env_tmp);
    blen = strlen(base_dir);
    while (blen > 1 && (base_dir[blen - 1] == '/' || base_dir[blen - 1] == '\\')) {
        base_dir[--blen] = '\0';
    }
    snprintf(root, sizeof(root), "%s/ac_locale_test_%d", base_dir, test_pid());
    snprintf(assets, sizeof(assets), "%s/assets/ac1", root);
    snprintf(loc_dir, sizeof(loc_dir), "%s/locale", assets);
    snprintf(jp_dir, sizeof(jp_dir), "%s/jp", loc_dir);
    snprintf(es_dir, sizeof(es_dir), "%s/es", loc_dir);
    snprintf(undub_dir, sizeof(undub_dir), "%s/undub", assets);

    test_mkdir(root);
    snprintf(p, sizeof(p), "%s/assets", root); test_mkdir(p);
    test_mkdir(assets);

    /* Empty install: only built-in "en". */
    check(Host_LocaleScan(assets, "", "") == 1, "empty scan returns 1 (en)");
    info = Host_LocaleGet(0);
    check(info && strcmp(info->code, "en") == 0 && strcmp(info->name, "ENGLISH") == 0, "index 0 is built-in en");
    check(strcmp(Host_LocaleNextWithCap("en", AC_LOC_HAS_VOICE, 1, 0), "en") == 0, "voice stepper stays en");
    check(strcmp(Host_LocaleNextWithCap("en", AC_LOC_HAS_SUB, 1, 1), "off") == 0, "sub stepper wraps en -> off");
    check(strcmp(Host_LocaleNextWithCap("off", AC_LOC_HAS_SUB, 1, 1), "en") == 0, "sub stepper advances off -> en");

    /* Legacy undub/ fallback registers as "jp" when locale/jp/ is absent. */
    test_mkdir(undub_dir);
    snprintf(p, sizeof(p), "%s/GG", undub_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", undub_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", undub_dir); write_file(p, dummy, sizeof(dummy));
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_JP_SUB.BIN", undub_dir); write_file(p, dummy, sizeof(dummy));
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_JP_FONT.TIM", undub_dir); write_file(p, dummy, sizeof(dummy));

    check(Host_LocaleScan(assets, "", "") == 2, "legacy undub fallback registers jp");
    info = Host_LocaleFind("jp");
    check(info != NULL, "jp found via undub fallback");
    check(info && strcmp(info->dir, undub_dir) == 0, "jp dir points to undub");
    check(info && (info->caps & (AC_LOC_HAS_VOICE | AC_LOC_HAS_SUB | AC_LOC_HAS_FONT)) ==
          (AC_LOC_HAS_VOICE | AC_LOC_HAS_SUB | AC_LOC_HAS_FONT), "legacy jp has voice+sub+font");

    /* Create canonical locale/jp/ and locale/es/. locale/jp/ must take precedence over undub/. */
    test_mkdir(loc_dir);
    test_mkdir(jp_dir);
    snprintf(p, sizeof(p), "%s/locale.ini", jp_dir);
    write_file(p, "code=jp\nname=JAPANESE\nencoding=sjis\n", 36);
    snprintf(p, sizeof(p), "%s/GG", jp_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", jp_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", jp_dir); write_file(p, dummy, sizeof(dummy));
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", jp_dir); write_file(p, dummy, sizeof(dummy));
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_FONT.TIM", jp_dir); write_file(p, dummy, sizeof(dummy));

    /* Spanish ASCII subtitle + strings.ini pack (no font TIM required for ascii!). */
    test_mkdir(es_dir);
    snprintf(p, sizeof(p), "%s/locale.ini", es_dir);
    write_file(p, "code=es\nname=espanol\nencoding=ascii\n", 36);
    snprintf(p, sizeof(p), "%s/GG", es_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", es_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", es_dir); write_file(p, dummy, sizeof(dummy));
    snprintf(p, sizeof(p), "%s/strings.ini", es_dir);
    {
        static const char k_es_ini[] =
            "# Spanish UI\n"
            "[ui]\n"
            "opt_audio=SONIDO\n"
            "quoted_ws=\"   HOLA>\"\n"
            "empty_key=\n"
            "[translate]\n"
            "Save data?>=\"   \x94\\\\\x97\x70>\"\n"
            "Hex test>=\"\x8f\x6f\x8c\x82\\x3e\"\n";
        write_file(p, k_es_ini, sizeof(k_es_ini) - 1);
    }

    check(Host_LocaleScan(assets, "", "") == 3, "scan finds en, es, jp");
    check(Host_LocaleGet(1) && strcmp(Host_LocaleGet(1)->code, "es") == 0, "sorted order: index 1 is es");
    check(Host_LocaleGet(2) && strcmp(Host_LocaleGet(2)->code, "jp") == 0, "sorted order: index 2 is jp");
    check(Host_LocaleFind("jp") && strcmp(Host_LocaleFind("jp")->dir, jp_dir) == 0, "locale/jp overrides legacy undub");
    check(strcmp(Host_LocaleDisplayName("es"), "ESPANOL") == 0, "es display name uppercased from locale.ini");
    check(Host_LocaleHasCap("es", AC_LOC_HAS_SUB) == 1, "ascii es has sub without font TIM");
    check(Host_LocaleHasCap("es", AC_LOC_HAS_VOICE) == 0, "es has no voice cap");
    check(Host_LocaleHasCap("es", AC_LOC_HAS_STRINGS) == 1, "es has strings cap");

    /* Stepper cycling across capabilities. */
    check(strcmp(Host_LocaleNextWithCap("en", AC_LOC_HAS_VOICE, 1, 0), "jp") == 0, "voice fwd: en -> jp");
    check(strcmp(Host_LocaleNextWithCap("jp", AC_LOC_HAS_VOICE, 1, 0), "en") == 0, "voice fwd: jp -> en");
    check(strcmp(Host_LocaleNextWithCap("off", AC_LOC_HAS_SUB, 1, 1), "en") == 0, "sub fwd: off -> en");
    check(strcmp(Host_LocaleNextWithCap("en", AC_LOC_HAS_SUB, 1, 1), "es") == 0, "sub fwd: en -> es");
    check(strcmp(Host_LocaleNextWithCap("es", AC_LOC_HAS_SUB, 1, 1), "jp") == 0, "sub fwd: es -> jp");
    check(strcmp(Host_LocaleNextWithCap("jp", AC_LOC_HAS_SUB, 1, 1), "off") == 0, "sub fwd: jp -> off");
    check(strcmp(Host_LocaleNextWithCap("off", AC_LOC_HAS_SUB, -1, 1), "jp") == 0, "sub rev: off -> jp");

    /* UI string lookup, [translate], quotes, SJIS trail 0x5C escape, and 32-bit pool check. */
    check(Host_LocaleSetUi("es") == 1, "Host_LocaleSetUi(es) succeeds");
    check(strcmp(Host_LocaleUiCode(), "es") == 0, "ui code is es");
    {
        const char *s = Host_LocaleStr("opt_audio", "AUDIO");
        check(strcmp(s, "SONIDO") == 0, "strings.ini resolves opt_audio");
#ifdef AC_PIE
        {
            uint32_t v = Ps1_PtrTo32(s);
            check(v >= PS1_VADDR_ARENA_BASE && v < PS1_VADDR_ARENA_BASE + (uint32_t)PS1_ARENA_TOTAL,
                  "Host_LocaleStr ptr encodes into PS1 arena");
            check(Ps1_PtrFrom32(v) == s, "Host_LocaleStr ptr roundtrips through AcPtr32");
        }
#else
        check(((unsigned long long)(size_t)s) < 0x100000000ULL, "Host_LocaleStr ptr fits in 32 bits");
#endif
    }
    check(strcmp(Host_LocaleStr("quoted_ws", "X"), "   HOLA>") == 0, "quoted [ui] value preserves leading spaces");
    check(strcmp(Host_LocaleStr("missing_key", "FALLBACK"), "FALLBACK") == 0, "missing key returns fallback");
    {
        const char *t1 = Host_LocaleTranslate("Save data?>");
        check(strcmp(t1, "   \x94\\\x97\x70>") == 0, "translate decodes escaped SJIS trail 0x5C and preserves spaces");
#ifdef AC_PIE
        {
            uint32_t v = Ps1_PtrTo32(t1);
            check(v >= PS1_VADDR_ARENA_BASE && v < PS1_VADDR_ARENA_BASE + (uint32_t)PS1_ARENA_TOTAL,
                  "Host_LocaleTranslate ptr encodes into PS1 arena");
            check(Ps1_PtrFrom32(v) == t1, "Host_LocaleTranslate ptr roundtrips through AcPtr32");
        }
#else
        check(((unsigned long long)(size_t)t1) < 0x100000000ULL, "Host_LocaleTranslate ptr fits in 32 bits");
#endif
        check(strcmp(Host_LocaleTranslate("Hex test>"), "\x8f\x6f\x8c\x82>") == 0, "translate decodes \\xHH escape");
        check(strcmp(Host_LocaleTranslate("Untranslated>"), "Untranslated>") == 0, "missing translate returns original");
    }
    check(Host_LocaleSetUi("en") == 1, "Host_LocaleSetUi(en) succeeds");
    check(strcmp(Host_LocaleStr("opt_audio", "AUDIO"), "AUDIO") == 0, "en uses fallback string");
    check(strcmp(Host_LocaleTranslate("Save data?>"), "Save data?>") == 0, "en clears translate table");

    /* Phase 2: multi-cap helpers, menus, FMV cap, and "auto" ("MATCH DUB") display name. */
    snprintf(p, sizeof(p), "%s/STR", jp_dir);
    {
        char ggs[640];
        snprintf(ggs, sizeof(ggs), "%s/GG/STR", jp_dir); test_mkdir(ggs);
        snprintf(ggs, sizeof(ggs), "%s/GG/STR/ACOPA.STR", jp_dir); write_file(ggs, dummy, sizeof(dummy));
        snprintf(ggs, sizeof(ggs), "%s/GG/MS", jp_dir); test_mkdir(ggs);
        snprintf(ggs, sizeof(ggs), "%s/GG/MS/MIS.T", jp_dir); write_file(ggs, dummy, sizeof(dummy));
    }
    check(Host_LocaleScan(assets, "", "") == 3, "rescan with jp FMV + MIS.T finds 3");
    check(Host_LocaleHasCap("jp", AC_LOC_HAS_FMV) == 1, "jp has FMV cap");
    check(Host_LocaleHasCap("jp", AC_LOC_HAS_MENUS) == 1, "jp has MENUS cap");
    check(Host_LocaleHasAnyCap("es", AC_LOC_HAS_MENUS | AC_LOC_HAS_STRINGS) == 1, "es matches MENUS|STRINGS via strings.ini");
    check(Host_LocaleCountWithAnyCap(AC_LOC_HAS_MENUS | AC_LOC_HAS_STRINGS) == 3, "count MENUS|STRINGS == 3 (en, es, jp)");
    check(strcmp(Host_LocaleDisplayName("auto"), "MATCH DUB") == 0, "auto displays MATCH DUB");
    check(strcmp(Host_LocaleNextWithAnyCap("auto", AC_LOC_HAS_FMV, 1, "auto"), "en") == 0, "fmv fwd: auto -> en");
    check(strcmp(Host_LocaleNextWithAnyCap("en", AC_LOC_HAS_FMV, 1, "auto"), "jp") == 0, "fmv fwd: en -> jp");
    check(strcmp(Host_LocaleNextWithAnyCap("jp", AC_LOC_HAS_FMV, 1, "auto"), "auto") == 0, "fmv fwd: jp -> auto");
    check(strcmp(Host_LocaleNextWithAnyCap("auto", AC_LOC_HAS_FMV, -1, "auto"), "jp") == 0, "fmv rev: auto -> jp");
    {
        char ggs[640];
        snprintf(ggs, sizeof(ggs), "%s/GG/STR/ACOPA.STR", jp_dir); remove(ggs);
        snprintf(ggs, sizeof(ggs), "%s/GG/STR", jp_dir); test_rmdir(ggs);
        snprintf(ggs, sizeof(ggs), "%s/GG/MS/MIS.T", jp_dir); remove(ggs);
        snprintf(ggs, sizeof(ggs), "%s/GG/MS", jp_dir); test_rmdir(ggs);
    }

    /* Cleanup */
    snprintf(p, sizeof(p), "%s/strings.ini", es_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", es_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", es_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", es_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/locale.ini", es_dir); remove(p);
    test_rmdir(es_dir);

    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_FONT.TIM", jp_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", jp_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", jp_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", jp_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", jp_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/locale.ini", jp_dir); remove(p);
    test_rmdir(jp_dir);
    test_rmdir(loc_dir);

    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_JP_FONT.TIM", undub_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_JP_SUB.BIN", undub_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", undub_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", undub_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", undub_dir); test_rmdir(p);
    test_rmdir(undub_dir);

    test_rmdir(assets);
    snprintf(p, sizeof(p), "%s/assets", root); test_rmdir(p);
    test_rmdir(root);

    if (g_fails != 0) {
        fprintf(stderr, "locale_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("locale_test: all checks passed\n");
    return 0;
}
