#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define getpid_compat _getpid
#else
#include <sys/stat.h>
#include <unistd.h>
#define getpid_compat getpid
#endif

#include <SDL3/SDL.h>

#include "backend/psxgpu.h"
#include "backend/psxgpu_tex.h"
#include "host/disc_fs.h"
#include "host/locale.h"
#include "host/mod.h"

/* Standalone VRAM backing store for testing backend/psxgpu_tex.c without linking psxgpu.c. */
uint16_t PsxGpu_Vram[PSXGPU_VRAM_H][PSXGPU_VRAM_W];

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

static void write_file(const char *path, const void *data, size_t len) {
    FILE *fp = fopen(path, "wb");
    CHECK(fp != NULL);
    if (len > 0) {
        CHECK(fwrite(data, 1, len, fp) == len);
    }
    CHECK(fclose(fp) == 0);
}

static void write_text(const char *path, const char *s) {
    write_file(path, s, strlen(s));
}

static void make_temp_root(char *out, size_t out_sz, const char *tag) {
    const char *base = getenv("TMPDIR");
#ifdef _WIN32
    if (!base || !base[0]) base = getenv("TEMP");
    if (!base || !base[0]) base = getenv("TMP");
#endif
    if (!base || !base[0]) base = "/tmp";
    snprintf(out, out_sz, "%s/ac_mod_test_%s_%d", base, tag, (int)getpid_compat());
    SDL_RemovePath(out);
    CHECK(SDL_CreateDirectory(out));
}

static void make_mod(const char *root, const char *folder, const char *manifest_json, char *out_dir, size_t out_sz) {
    char mpath[1024];
    snprintf(out_dir, out_sz, "%s/mods/%s", root, folder);
    CHECK(SDL_CreateDirectory(out_dir));
    snprintf(mpath, sizeof(mpath), "%s/mod.json", out_dir);
    write_text(mpath, manifest_json);
}

static void test_semver(void) {
    CHECK(Host_ModCompareSemver("0.5.1", "0.5.1") == 0);
    CHECK(Host_ModCompareSemver("0.5.1", "0.5.2") < 0);
    CHECK(Host_ModCompareSemver("0.6.0", "0.5.9") > 0);
    CHECK(Host_ModCompareSemver("1.0.0", "0.99.99") > 0);
    CHECK(Host_ModCompareSemver("v0.5.1", "0.5.0") > 0);
    printf("[PASS] semver\n");
}

static void test_discovery_filtering_and_validation(void) {
    char root[512], d[768], sub[1024], p[1152];
    const AcModInfo *m;

    make_temp_root(root, sizeof(root), "discover");

    /* Cosmetic mod with textures only. */
    make_mod(root, "b-tex",
             "{\"schema\":1,\"id\":\"b-tex\",\"name\":\"Tex Pack\",\"version\":\"1.0.0\","
             "\"author\":\"Alice\",\"games\":[\"ac1\"],\"scope\":\"cosmetic\"}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/textures", d);
    CHECK(SDL_CreateDirectory(sub));

    /* Mod declared cosmetic, but has disc/ -> auto-promoted to gameplay. */
    make_mod(root, "a-disc",
             "{\"schema\":1,\"id\":\"a-disc\",\"name\":\"Disc Patch\",\"version\":\"0.2.0\","
             "\"games\":[\"ac1\",\"acpp\"],\"scope\":\"cosmetic\"}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/disc", d);
    CHECK(SDL_CreateDirectory(sub));

    /* Different game -> filtered out. */
    make_mod(root, "pp-only",
             "{\"schema\":1,\"id\":\"pp-only\",\"name\":\"PP Only\",\"version\":\"1.0.0\","
             "\"games\":[\"acpp\"]}",
             d, sizeof(d));

    /* Bad JSON -> reported with AC_MOD_ERR_JSON. */
    make_mod(root, "z-bad", "{not json", d, sizeof(d));

    /* Invalid id -> reported with AC_MOD_ERR_JSON. */
    make_mod(root, "y-badid",
             "{\"schema\":1,\"id\":\"Bad Id!\",\"name\":\"Bad\",\"version\":\"1.0.0\",\"games\":[\"ac1\"]}",
             d, sizeof(d));

    /* Requires future port version. */
    make_mod(root, "c-future",
             "{\"schema\":1,\"id\":\"c-future\",\"name\":\"Future\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"min_port_version\":\"9.0.0\"}",
             d, sizeof(d));

    /* Declared parts file -> auto-promoted to gameplay. */
    make_mod(root, "d-parts",
             "{\"schema\":1,\"id\":\"d-parts\",\"name\":\"Parts\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"parts\":[\"parts/w.json\"]}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/parts", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/w.json", sub);
    write_text(p, "{\"parts\":[]}");

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 6);

    /* Newly discovered mods default to OFF and sort alphabetically by id. */
    m = Host_ModGet(0);
    CHECK(m && strcmp(m->id, "a-disc") == 0 && m->enabled == 0 && m->scope == AC_MOD_SCOPE_GAMEPLAY);
    m = Host_ModFind("b-tex");
    CHECK(m && m->enabled == 0 && m->scope == AC_MOD_SCOPE_COSMETIC && m->has_textures == 1);
    CHECK(Host_ModFind("pp-only") == NULL);
    m = Host_ModFind("d-parts");
    CHECK(m && m->scope == AC_MOD_SCOPE_GAMEPLAY && m->part_file_count == 1);
    m = Host_ModFind("c-future");
    CHECK(m && m->status == AC_MOD_ERR_VERSION);
    m = Host_ModFind("z-bad");
    CHECK(m && m->status == AC_MOD_ERR_JSON);
    m = Host_ModFind("y-badid");
    CHECK(m && m->status == AC_MOD_ERR_JSON);

    CHECK(Host_ModHasGameplayMods() == 0);
    CHECK(Host_ModGameplayHash() == 0ULL);

    Host_ModShutdown();
    SDL_RemovePath(root);
    printf("[PASS] discovery_filtering_and_validation\n");
}

static void test_deps_conflicts_order_and_hash(void) {
    char root[512], d[768], sub[1024], p[1152];
    int i_base, i_addon, i_chain, i_rival, i_cos;
    uint64_t h1, h2;

    make_temp_root(root, sizeof(root), "rules");
    make_mod(root, "base",
             "{\"schema\":1,\"id\":\"base\",\"name\":\"Base\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"scope\":\"gameplay\"}", d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/parts", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/p.json", sub);
    write_text(p, "{\"v\":1}");

    make_mod(root, "addon",
             "{\"schema\":1,\"id\":\"addon\",\"name\":\"Addon\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"requires\":[\"base\"],\"conflicts\":[\"rival\"],"
             "\"parts\":[\"parts/p.json\"]}", d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/parts", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/p.json", sub);
    write_text(p, "{\"dmg\":100}");

    make_mod(root, "chain",
             "{\"schema\":1,\"id\":\"chain\",\"name\":\"Chain\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"requires\":[\"addon\"]}", d, sizeof(d));
    make_mod(root, "rival",
             "{\"schema\":1,\"id\":\"rival\",\"name\":\"Rival\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"]}", d, sizeof(d));
    make_mod(root, "cos",
             "{\"schema\":1,\"id\":\"cos\",\"name\":\"Cosmetic\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"scope\":\"cosmetic\"}", d, sizeof(d));

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 5);
    i_base = 0; i_addon = 0; i_chain = 0; i_rival = 0; i_cos = 0;
    for (int i = 0; i < Host_ModCount(); i++) {
        const char *id = Host_ModGet(i)->id;
        if (strcmp(id, "base") == 0) i_base = i;
        if (strcmp(id, "addon") == 0) i_addon = i;
        if (strcmp(id, "chain") == 0) i_chain = i;
        if (strcmp(id, "rival") == 0) i_rival = i;
        if (strcmp(id, "cos") == 0) i_cos = i;
    }

    /* Cosmetic alone keeps gameplay flag & hash at 0. */
    Host_ModSetEnabled(i_cos, 1);
    Host_ModRevalidate();
    CHECK(Host_ModFind("cos")->active == 1);
    CHECK(Host_ModHasGameplayMods() == 0);
    CHECK(Host_ModGameplayHash() == 0ULL);

    /* Enabling addon + chain without base fails transitively. */
    Host_ModSetEnabled(i_addon, 1);
    Host_ModSetEnabled(i_chain, 1);
    Host_ModRevalidate();
    CHECK(Host_ModFind("addon")->status == AC_MOD_ERR_MISSING_DEP);
    CHECK(Host_ModFind("chain")->status == AC_MOD_ERR_MISSING_DEP);

    /* Enabling base activates both addon and chain. */
    Host_ModSetEnabled(i_base, 1);
    Host_ModRevalidate();
    CHECK(Host_ModFind("addon")->active == 1);
    CHECK(Host_ModFind("chain")->active == 1);
    CHECK(Host_ModHasGameplayMods() == 1);
    h1 = Host_ModGameplayHash();
    CHECK(h1 != 0ULL);

    /* Reordering gameplay mods changes gameplay hash deterministically. */
    CHECK(Host_ModMove(i_addon, 1) == 1);
    Host_ModRevalidate();
    h2 = Host_ModGameplayHash();
    CHECK(h2 != 0ULL && h2 != h1);

    /* Enabling conflicting rival flags both. */
    for (int i = 0; i < Host_ModCount(); i++) {
        if (strcmp(Host_ModGet(i)->id, "rival") == 0) i_rival = i;
    }
    Host_ModSetEnabled(i_rival, 1);
    Host_ModRevalidate();
    CHECK(Host_ModFind("addon")->status == AC_MOD_ERR_CONFLICT);
    CHECK(Host_ModFind("rival")->status == AC_MOD_ERR_CONFLICT);
    CHECK(Host_ModFind("chain")->status == AC_MOD_ERR_MISSING_DEP);
    Host_ModSetEnabled(i_rival, 0);
    Host_ModRevalidate();

    /* Save and reload load_order.json preserves order and enabled flags. */
    CHECK(Host_ModSaveOrder() == 0);
    Host_ModShutdown();
    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 5);
    CHECK(Host_ModFind("addon")->active == 1);
    CHECK(Host_ModFind("cos")->active == 1);
    CHECK(Host_ModFind("rival")->enabled == 0);
    CHECK(Host_ModGameplayHash() == h2);

    Host_ModShutdown();
    SDL_RemovePath(root);
    printf("[PASS] deps_conflicts_order_and_hash\n");
}

static void test_layered_vfs_tex_and_locale(void) {
    char root[512], assets[768], disc[896], d[768], sub[1024], p[1152];
    unsigned char sec_base[2048], sec_lo[2048], sec_hi[4096], body[2336];
    int lba = 0, sz = 0, fid;
    char out_path[512];

    make_temp_root(root, sizeof(root), "layers");

    /* Create synthetic extracted disc with 1-sector file GG/TEST.BIN at LBA 100. */
    snprintf(assets, sizeof(assets), "%s/assets", root);
    snprintf(disc, sizeof(disc), "%s/disc/GG", assets);
    CHECK(SDL_CreateDirectory(disc));
    memset(sec_base, 0x11, sizeof(sec_base));
    snprintf(p, sizeof(p), "%s/TEST.BIN", disc);
    write_file(p, sec_base, sizeof(sec_base));
    snprintf(p, sizeof(p), "%s/disc_index.txt", assets);
    write_text(p, "100 1 2048 f1 0000000000000000000000000000000000000000 GG/TEST.BIN\n");
    CHECK(Host_PakOpenDir(assets) == 1);

    /* Mod A (lower priority): 1-sector disc override, texture, locale string. */
    make_mod(root, "mod-a",
             "{\"schema\":1,\"id\":\"mod-a\",\"name\":\"Mod A\",\"version\":\"1.0.0\",\"games\":[\"ac1\"]}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/disc/GG", d);
    CHECK(SDL_CreateDirectory(sub));
    memset(sec_lo, 0x22, sizeof(sec_lo));
    snprintf(p, sizeof(p), "%s/TEST.BIN", sub);
    write_file(p, sec_lo, sizeof(sec_lo));
    snprintf(sub, sizeof(sub), "%s/textures", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/1122334455667788.png", sub);
    write_text(p, "A");
    snprintf(sub, sizeof(sub), "%s/locale", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/en.json", sub);
    write_text(p, "{\"k_hello\":\"FROM_A\",\"k_only_a\":\"ONLY_A\"}");

    /* Mod B (higher priority): oversized 2-sector disc override, same texture hash, locale override. */
    make_mod(root, "mod-b",
             "{\"schema\":1,\"id\":\"mod-b\",\"name\":\"Mod B\",\"version\":\"1.0.0\",\"games\":[\"ac1\"]}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/disc/GG", d);
    CHECK(SDL_CreateDirectory(sub));
    memset(sec_hi, 0x33, 2048);
    memset(sec_hi + 2048, 0x44, 2048);
    snprintf(p, sizeof(p), "%s/TEST.BIN", sub);
    write_file(p, sec_hi, sizeof(sec_hi));
    snprintf(sub, sizeof(sub), "%s/textures", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/1122334455667788.png", sub);
    write_text(p, "B");
    snprintf(sub, sizeof(sub), "%s/locale", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/en.json", sub);
    write_text(p, "{\"k_hello\":\"FROM_B\"}");

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 2);
    Host_ModSetEnabled(0, 1); /* mod-a */
    Host_ModSetEnabled(1, 1); /* mod-b (higher priority) */
    Host_ModRevalidate();
    Host_ModApply();

    /* Disc VFS: mod-b wins and gets a virtual LBA for its 2-sector file. */
    fid = Host_PakFind("GG/TEST.BIN", &lba, &sz);
    CHECK(fid == 0 && sz == 4096 && lba >= 392000);
    CHECK(Host_PakSector(lba, body) == fid && body[8] == 0x33);
    CHECK(Host_PakSector(lba + 1, body) == fid && body[8] == 0x44);

    /* HD texture pack: mod-b overrides mod-a for same hash. */
    CHECK(PsxTex_LookupPack(0x1122334455667788ULL, 0, 0, out_path, (int)sizeof(out_path)) == 1);
    CHECK(strstr(out_path, "mod-b") != NULL);

    /* Locale overrides: mod-b beats mod-a, mod-a still supplies non-overlapping keys. */
    CHECK(strcmp(Host_LocaleStr("k_hello", "BASE"), "FROM_B") == 0);
    CHECK(strcmp(Host_LocaleStr("k_only_a", "BASE"), "ONLY_A") == 0);

    /* Reverse priority (mod-a on top): mod-a wins on all three layers. */
    Host_ModMove(0, 1);
    Host_ModRevalidate();
    Host_ModApply();
    fid = Host_PakFind("GG/TEST.BIN", &lba, &sz);
    CHECK(fid == 0 && sz == 2048 && lba == 100);
    CHECK(Host_PakSector(lba, body) == fid && body[8] == 0x22);
    CHECK(PsxTex_LookupPack(0x1122334455667788ULL, 0, 0, out_path, (int)sizeof(out_path)) == 1);
    CHECK(strstr(out_path, "mod-a") != NULL);
    CHECK(strcmp(Host_LocaleStr("k_hello", "BASE"), "FROM_A") == 0);

    Host_ModShutdown();
    Host_PakClose();
    SDL_RemovePath(root);
    printf("[PASS] layered_vfs_tex_and_locale\n");
}

int main(void) {
    test_semver();
    test_discovery_filtering_and_validation();
    test_deps_conflicts_order_and_hash();
    test_layered_vfs_tex_and_locale();
    printf("All mod loader unit tests passed.\n");
    return 0;
}
