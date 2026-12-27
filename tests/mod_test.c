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

#include "ac1_mods.h"
#include "ac1_missions.h"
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

static SDL_EnumerationResult SDLCALL remove_tree_cb(void *userdata, const char *dirname, const char *fname) {
    char child[1408];
    SDL_PathInfo info;
    (void)userdata;
    if (!fname || !fname[0] || strcmp(fname, ".") == 0 || strcmp(fname, "..") == 0) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(child, sizeof(child), "%s/%s", dirname, fname);
    if (SDL_GetPathInfo(child, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        SDL_EnumerateDirectory(child, remove_tree_cb, NULL);
    }
    SDL_RemovePath(child);
    return SDL_ENUM_CONTINUE;
}

static void remove_tree(const char *path) {
    SDL_PathInfo info;
    if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        SDL_EnumerateDirectory(path, remove_tree_cb, NULL);
    }
    SDL_RemovePath(path);
}

static void make_temp_root(char *out, size_t out_sz, const char *tag) {
    const char *base = getenv("TMPDIR");
#ifdef _WIN32
    if (!base || !base[0]) base = getenv("TEMP");
    if (!base || !base[0]) base = getenv("TMP");
#endif
    if (!base || !base[0]) base = "/tmp";
    snprintf(out, out_sz, "%s/ac_mod_test_%s_%d", base, tag, (int)getpid_compat());
    remove_tree(out);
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
    remove_tree(root);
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
    remove_tree(root);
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
    remove_tree(root);
    printf("[PASS] layered_vfs_tex_and_locale\n");
}

static void test_unlimited_mods_and_parts(void) {
    char root[512], d[768], sub[1024], p[1152], sidecar[1024];
    int m, k;
    int total_parts = 0;
    int total_mails = 0;
    uint8_t vanilla_byte = 0xFF;
    int32_t stepped;

    make_temp_root(root, sizeof(root), "unlimited");

    /* 70 mods (> 64), 300 custom left_arm parts (> 127, > 160, > 255), 80 custom mails (> 64). */
    for (m = 0; m < 70; m++) {
        char manifest[512], parts_json[4096], mod_id[32];
        size_t pos = 0;
        int nparts = (m < 20) ? 5 : 4; /* 20*5 + 50*4 = 300 */
        int nmail = (m < 10) ? 2 : 1;  /* 10*2 + 60*1 = 80 */

        snprintf(mod_id, sizeof(mod_id), "u-%03d", m);
        snprintf(manifest, sizeof(manifest),
                 "{\"schema\":1,\"id\":\"%s\",\"name\":\"Mod %03d\",\"version\":\"1.0.0\","
                 "\"games\":[\"ac1\"],\"scope\":\"gameplay\",\"parts\":[\"parts/p.json\"]}",
                 mod_id, m);
        make_mod(root, mod_id, manifest, d, sizeof(d));
        snprintf(sub, sizeof(sub), "%s/parts", d);
        CHECK(SDL_CreateDirectory(sub));

        pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos, "{\"parts\":[");
        for (k = 0; k < nparts; k++) {
            if (k > 0) pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos, ",");
            pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos,
                "{\"category\":\"left_arm\",\"id\":\"BLADE-%03d-%d\","
                "\"name\":\"BLD-%03d-%d\",\"clone_from\":\"LS-99-MOONLIGHT\","
                "\"price\":%d,\"availability\":\"shop\"}",
                m, k, m, k, 10000 + total_parts * 10);
            total_parts++;
        }
        pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos, "],\"mails\":[");
        for (k = 0; k < nmail; k++) {
            if (k > 0) pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos, ",");
            pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos,
                "{\"id\":\"mail-%03d-%d\",\"trigger\":\"always\","
                "\"subject\":\"SUBJ %03d-%d\",\"header\":\"H1\\nH2\",\"body\":\"Body %03d-%d\"}",
                m, k, m, k, m, k);
            total_mails++;
        }
        pos += (size_t)snprintf(parts_json + pos, sizeof(parts_json) - pos, "]}");
        CHECK(pos < sizeof(parts_json));

        snprintf(p, sizeof(p), "%s/p.json", sub);
        write_text(p, parts_json);
    }

    CHECK(total_parts == 300);
    CHECK(total_mails == 80);

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 70);
    Ac1_ModsInit();
    for (m = 0; m < Host_ModCount(); m++) {
        Host_ModSetEnabled(m, 1);
    }
    Host_ModRevalidate();
    Host_ModApply();

    CHECK(Host_ModCount() == 70);
    CHECK(Ac1_ModsExtraLeftArmCount() == 300);
    CHECK(Ac1_ModsLeftArmCount() == 304);
    CHECK(Host_ModMailsCount() == 80);

    /* Buy/sell and step past index 255. */
    CHECK(Ac1_ModsLeftArmShopCount(260) == 1);
    CHECK(Ac1_ModsBuyLeftArm(260) == 1);
    CHECK(Ac1_ModsLeftArmOwnedCount(260) == 1);
    CHECK(Ac1_ModsLeftArmShopCount(260) == 0);

    CHECK(Ac1_ModsBuyLeftArm(259) == 1);
    stepped = Ac1_ModsStepOwnedLeftArm(0x01, 0, 'N');
    CHECK(stepped == 259);
    stepped = Ac1_ModsStepOwnedLeftArm(0x01, 259, 'N');
    CHECK(stepped == 260);
    stepped = Ac1_ModsStepOwnedLeftArm(0x01, 260, 'N');
    CHECK(stepped == 0);
    stepped = Ac1_ModsStepOwnedLeftArm(0x01, 0, 'P');
    CHECK(stepped == 260);

    /* Sell 259 back to shop, equip 260 (0xFE sentinel). */
    CHECK(Ac1_ModsSellLeftArm(259) == 1);
    CHECK(Ac1_ModsLeftArmOwnedCount(259) == 0);
    CHECK(Ac1_ModsLeftArmShopCount(259) == 1);
    Ac1_ModsSetEquippedLeftArm(260, &vanilla_byte);
    CHECK(vanilla_byte == AC1_EQUIP_CUSTOM_SENTINEL);
    CHECK(Ac1_ModsGetEquippedLeftArm(vanilla_byte) == 260);
    CHECK(strcmp((const char *)Ac1_ModsGetLeftArmRec(260, NULL), "BLD-059-0") == 0);

    /* Mark mail 75 delivered+read, save sidecar, reverse load order, reload sidecar. */
    Host_ModMailsSetState(75, 1, 1, 0);
    snprintf(sidecar, sizeof(sidecar), "%s/slot_00.mods.json", root);
    CHECK(Ac1_ModsSaveToPath(sidecar, vanilla_byte) == 0);

    /* Verify ownership, equipped part (by full_key!), and mail state survive reordered load. */
    {
        int32_t new_id = -1;
        const char *target_name = "BLD-059-0";
        CHECK(Host_ModMove(0, 69) == 69);
        Host_ModRevalidate();
        Host_ModApply();
        vanilla_byte = 0xFF;
        CHECK(Ac1_ModsLoadFromPath(sidecar, &vanilla_byte) == 0);
        CHECK(vanilla_byte == AC1_EQUIP_CUSTOM_SENTINEL);
        new_id = Ac1_ModsGetEquippedLeftArm(vanilla_byte);
        CHECK(new_id >= AC1_VANILLA_LEFT_ARM_COUNT && new_id != 260);
        CHECK(strcmp((const char *)Ac1_ModsGetLeftArmRec(new_id, NULL), target_name) == 0);
        CHECK(Ac1_ModsLeftArmOwnedCount(new_id) == 1);
        CHECK(Ac1_ModsMailIsRead(Host_ModMailsFindByKey("u-065:mail-065-0")) == 1);
        CHECK(Ac1_ModsExtraLeftArmCount() == 300);
        CHECK(Host_ModMailsCount() == 80);
    }

    Host_ModShutdown();
    remove_tree(root);
    printf("[PASS] unlimited_mods_and_parts\n");
}

static void test_sample_moonlight_v2_mod(void) {
    char temp_data[512], temp_mods[640], mod_dir[768], sub[896], p[1024], sidecar[768];
    const AcModInfo *m;
    uint8_t mission_flags[0x40];
    uint8_t vanilla_byte = 0xFF;
    Ac1BladeWaveSpec bw;
    char hdr[0x4C], body[0x400];
    const char *nl1, *nl2;

    make_temp_root(temp_data, sizeof(temp_data), "moonlight_v2");
    snprintf(temp_mods, sizeof(temp_mods), "%s/mods", temp_data);
    make_mod(
        temp_data,
        "moonlight-v2",
        "{\n"
        "  \"schema\": 1,\n"
        "  \"id\": \"moonlight-v2\",\n"
        "  \"name\": \"LS-99-MOONLIGHT V2\",\n"
        "  \"version\": \"1.0.0\",\n"
        "  \"author\": \"Armored Core PC\",\n"
        "  \"description\": \"Awards LS-99-MLv2 via mail after completing the final mission. Fires a blade wave without Human Plus.\",\n"
        "  \"games\": [\"ac1\"],\n"
        "  \"scope\": \"gameplay\",\n"
        "  \"min_port_version\": \"0.5.1\",\n"
        "  \"parts\": [\"parts/moonlight_v2.json\"]\n"
        "}\n",
        mod_dir,
        sizeof(mod_dir));
    snprintf(sub, sizeof(sub), "%s/parts", mod_dir);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/moonlight_v2.json", sub);
    write_text(
        p,
        "{\n"
        "  \"parts\": [\n"
        "    {\n"
        "      \"category\": \"left_arm\",\n"
        "      \"id\": \"LS-99-MOONLIGHT-V2\",\n"
        "      \"name\": \"LS-99-MLv2\",\n"
        "      \"type_label\": \"LASERBLADE\",\n"
        "      \"description\": \"Prototype Moonlight model with built-in wave emitter. Fires blade wave without Human Plus.\",\n"
        "      \"clone_from\": \"LS-99-MOONLIGHT\",\n"
        "      \"price\": 68000,\n"
        "      \"availability\": \"hidden\",\n"
        "      \"blade_wave\": { \"requires_human_plus\": false },\n"
        "      \"reward_mail\": {\n"
        "        \"id\": \"final_reward\",\n"
        "        \"trigger\": \"final_mission_complete\",\n"
        "        \"subject\": \"PROTOTYPE BLADE AWARD\",\n"
        "        \"header\": \"FROM: RAVENS NEST\\nSUBJ: LS-99-MLv2\",\n"
        "        \"body\": \"Congratulations, Raven.\\n\\nFor completing the final\\nmission, Ravens Nest has\\ntransferred a prototype\\nLS-99-MLv2 blade\\nto your garage.\\n\\nThis model includes a\\nbuilt-in wave emitter and\\nfires a blade wave without\\nHuman Plus.\"\n"
        "      }\n"
        "    }\n"
        "  ]\n"
        "}\n");

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, temp_data, temp_mods, 0) >= 1);
    Ac1_ModsInit();
    m = Host_ModFind("moonlight-v2");
    CHECK(m != NULL);
    CHECK(m->enabled == 0);
    CHECK(m->scope == AC_MOD_SCOPE_GAMEPLAY);

    /* Enable in memory and apply. */
    for (int i = 0; i < Host_ModCount(); i++) {
        if (strcmp(Host_ModGet(i)->id, "moonlight-v2") == 0) {
            Host_ModSetEnabled(i, 1);
        }
    }
    Host_ModRevalidate();
    Host_ModApply();

    CHECK(Ac1_ModsLeftArmCount() == 5);
    CHECK(strcmp((const char *)Ac1_ModsGetLeftArmRec(4, NULL), "LS-99-MLv2") == 0);
    CHECK(Ac1_ModsLeftArmOwnedCount(4) == 0);
    CHECK(Ac1_ModsLeftArmShopCount(4) == 0);

    /* Mail trigger checks: off when incomplete, on for Murakumo (0x30) and Chrome (0x31) finals. */
    memset(mission_flags, 0, sizeof(mission_flags));
    CHECK(Ac1_ModsHasDueMail(mission_flags, 10) == 0);
    mission_flags[0x30] = 2;
    CHECK(Ac1_ModsHasDueMail(mission_flags, 10) == 1);
    mission_flags[0x30] = 0;
    mission_flags[0x31] = 2;
    CHECK(Ac1_ModsHasDueMail(mission_flags, 10) == 1);

    /* Deliver and open mail once -> awards blade 4; reopening does not duplicate. */
    CHECK(Ac1_ModsDeliverDueMails(mission_flags, 10) == 1);
    CHECK(Ac1_ModsHasDueMail(mission_flags, 10) == 0);
    CHECK(Ac1_ModsDeliveredMailCount() == 1);
    CHECK(Ac1_ModsOpenMail(0) == 1);
    CHECK(Ac1_ModsMailIsRead(0) == 1);
    CHECK(Ac1_ModsLeftArmOwnedCount(4) == 1);
    CHECK(Ac1_ModsOpenMail(0) == 0);
    CHECK(Ac1_ModsLeftArmOwnedCount(4) == 1);

    /* Verify viewer formatting: header has two \r\n lines with no '/' or '>'; body ends with '/'. */
    Ac1_ModsFormatMailViewer(0, hdr, sizeof(hdr), body, sizeof(body));
    CHECK(strchr(hdr, '/') == NULL);
    CHECK(strchr(hdr, '>') == NULL);
    nl1 = strstr(hdr, "\r\n");
    CHECK(nl1 != NULL);
    nl2 = strstr(nl1 + 2, "\r\n");
    CHECK(nl2 != NULL && nl2[2] == '\0');
    CHECK(strlen(body) > 0 && body[strlen(body) - 1] == '/');

    /* Equip blade 4 (0xFE sentinel) and verify no-H+ blade wave matches Moonlight stats. */
    Ac1_ModsSetEquippedLeftArm(4, &vanilla_byte);
    CHECK(vanilla_byte == AC1_EQUIP_CUSTOM_SENTINEL);
    CHECK(Ac1_ModsGetEquippedLeftArm(vanilla_byte) == 4);
    CHECK(Ac1_ModsGetBladeWave(4, 0, 1, 1, &bw) == 1);
    CHECK(bw.damage == 0x1400 && bw.radius == 0x20 && bw.range == 0x2710 && bw.kind == 6 && bw.count == 1);
    CHECK(Ac1_ModsGetBladeWave(3, 0, 1, 1, &bw) == 0); /* Vanilla Moonlight still requires H+. */

    /* Save sidecar, reset, reload sidecar -> mail stays claimed & blade stays owned and equipped. */
    snprintf(sidecar, sizeof(sidecar), "%s/auto.mods.json", temp_data);
    CHECK(Ac1_ModsSaveToPath(sidecar, vanilla_byte) == 0);
    Host_ModPartsResetInventory();
    Host_ModMailsResetState();
    vanilla_byte = 0xFF;
    CHECK(Ac1_ModsLoadFromPath(sidecar, &vanilla_byte) == 0);
    CHECK(Ac1_ModsLeftArmOwnedCount(4) == 1);
    CHECK(vanilla_byte == AC1_EQUIP_CUSTOM_SENTINEL);
    CHECK(Ac1_ModsGetEquippedLeftArm(vanilla_byte) == 4);
    CHECK(Ac1_ModsMailIsRead(0) == 1);
    CHECK(Ac1_ModsHasDueMail(mission_flags, 10) == 0);

    /* Disabling mod cleanly unequips custom blade back to 0xFF / -1. */
    for (int i = 0; i < Host_ModCount(); i++) {
        if (strcmp(Host_ModGet(i)->id, "moonlight-v2") == 0) {
            Host_ModSetEnabled(i, 0);
        }
    }
    Host_ModRevalidate();
    Host_ModApply();
    CHECK(Ac1_ModsLeftArmCount() == 4);
    CHECK(Ac1_ModsGetEquippedLeftArm(vanilla_byte) == -1);
    Ac1_ModsSetEquippedLeftArm(Ac1_ModsGetEquippedLeftArm(vanilla_byte), &vanilla_byte);
    CHECK(vanilla_byte == 0xFF);

    Host_ModShutdown();
    remove_tree(temp_data);
    printf("[PASS] sample_moonlight_v2_mod\n");
}

typedef struct {
    uint8_t state;
    uint8_t unk1;
    uint16_t hp;
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t def;
    int16_t rot_x;
    int16_t rot_y;
    int16_t rot_z;
    int16_t area;
    uint16_t flags;
    uint8_t unk16[4];
    uint16_t unk1A;
    uint8_t unk1C[6];
    int16_t unk22[5];
} TestSpawnRec;

_Static_assert(sizeof(TestSpawnRec) == 0x2C, "TestSpawnRec size mismatch");

static int mock_find_area(int16_t x, int16_t y, int16_t z) {
    (void)x; (void)y; (void)z;
    return 42;
}

static void test_unlimited_custom_missions_and_sidecar(void) {
    char root[512], d[768], sub[1024], p[1152], sidecar[1152];
    char json_buf[2048], title_buf[32], page_buf[256];
    uint8_t vanilla_flags[64];
    uint8_t vanilla_byte = 0xFF;
    TestSpawnRec recs[256];
    int32_t end_code = 0, finished_id = -1;
    int won = 0;

    make_temp_root(root, sizeof(root), "missions70");
    memset(vanilla_flags, 0, sizeof(vanilla_flags));

    /* 70 custom missions in one mod -> proves no 64-entry cap. */
    make_mod(root, "mpack",
             "{\"schema\":1,\"id\":\"mpack\",\"name\":\"Mission Pack\",\"version\":\"1.0.0\","
             "\"games\":[\"ac1\"],\"missions\":[\"missions/pack.json\"]}",
             d, sizeof(d));
    snprintf(sub, sizeof(sub), "%s/missions", d);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/pack.json", sub);
    {
        FILE *fp = fopen(p, "wb");
        CHECK(fp != NULL);
        fputs("{\"schema\":1,\"missions\":[", fp);
        for (int i = 0; i < 70; i++) {
            if (i > 0) fputc(',', fp);
            if (i == 0) {
                fprintf(fp,
                        "{\"id\":\"m%02d\",\"title\":\"Alpha>One/\",\"base_mission\":2,"
                        "\"advance\":1000,\"reward\":9000,\"clear_vanilla_spawns\":true,"
                        "\"player_spawn\":{\"x\":10,\"y\":-20,\"z\":30,\"yaw\":1024},"
                        "\"briefing\":[\"Page 1/>%s\",\"Page 2\"],"
                        "\"spawns\":[{\"slot\":5,\"def\":1,\"x\":100,\"y\":-200,\"z\":300,\"hp\":1500,\"target\":true}],"
                        "\"objective\":{\"type\":\"eliminate_targets\"},"
                        "\"reward_mail\":{\"id\":\"clear_m00\",\"subject\":\"Done\",\"body\":\"Nice work\"}}",
                        i, "%%1");
            } else if (i == 1) {
                fprintf(fp,
                        "{\"id\":\"m%02d\",\"title\":\"Locked\",\"base_mission\":2,"
                        "\"repeatable\":false,\"unlock\":{\"type\":\"after_custom_mission\",\"mission_key\":\"mpack:m00\"},"
                        "\"objective\":{\"type\":\"reach_goal\",\"goal_box\":{\"min\":[0,-100,0],\"max\":[50,0,50]}}}",
                        i);
            } else if (i == 2) {
                fprintf(fp,
                        "{\"id\":\"m%02d\",\"title\":\"Survive\",\"base_mission\":2,"
                        "\"unlock\":{\"type\":\"after_mission\",\"mission\":2},"
                        "\"objective\":{\"type\":\"survive\",\"time_limit_sec\":1}}",
                        i);
            } else {
                fprintf(fp, "{\"id\":\"m%02d\",\"title\":\"Sortie %02d\",\"base_mission\":2}", i, i);
            }
        }
        fputs("]}", fp);
        CHECK(fclose(fp) == 0);
    }

    (void)json_buf;
    CHECK(Host_ModInit("ac1", "0.5.1", NULL, root, NULL, 0) == 1);
    Host_ModSetEnabled(0, 1);
    Host_ModRevalidate();
    Ac1_ModsInit();
    Host_ModApply();

    CHECK(Ac1_MissionsCount() == 70);
    CHECK(Host_ModMissionsCount() == 70);

    /* Title sanitization & briefing pagination terminators ('>' then '/'). */
    Ac1_MissionsFormatTitle(0, 0, title_buf, sizeof(title_buf));
    CHECK(strcmp(title_buf, "Alpha One>") == 0);
    Ac1_MissionsFormatTitle(0, 1, title_buf, sizeof(title_buf));
    CHECK((uint8_t)title_buf[0] == 0x81 && (uint8_t)title_buf[1] == 0x40);
    CHECK(Ac1_MissionsPageCount(0) == 2);
    CHECK(Ac1_MissionsFormatBriefingPage(0, 0, page_buf, sizeof(page_buf)) == 1);
    CHECK(page_buf[strlen(page_buf) - 1] == '>');
    CHECK(strchr(page_buf, '/') == NULL && strchr(page_buf, '%') == NULL);
    CHECK(Ac1_MissionsFormatBriefingPage(0, 1, page_buf, sizeof(page_buf)) == 1);
    CHECK(page_buf[strlen(page_buf) - 1] == '/');

    /* Unlock checks. */
    CHECK(Ac1_MissionsIsAvailable(0, vanilla_flags, 0, 1) == 1);
    CHECK(Ac1_MissionsIsAvailable(1, vanilla_flags, 0, 1) == 0);
    CHECK(Ac1_MissionsIsAvailable(2, vanilla_flags, 0, 1) == 0);
    vanilla_flags[2] = 2;
    CHECK(Ac1_MissionsIsAvailable(2, vanilla_flags, 0, 1) == 1);

    /* Stage load + runtime objective: eliminate_targets. */
    memset(recs, 0, sizeof(recs));
    for (int i = 4; i < 16; i++) {
        recs[i].def = 1;
        recs[i].hp = 500;
    }
    Ac1_MissionsSetActive(0);
    CHECK(Ac1_MissionsIsActive() == 1);
    CHECK(Ac1_MissionsShouldSkipIntro() == 1);
    CHECK(Ac1_MissionsAllowEndCode(0x80) == 0);
    CHECK(Ac1_MissionsAllowEndCode(0x101) == 1);
    CHECK(Ac1_MissionsAllowEndCode(0x200) == 1);
    Ac1_MissionsOnStageLoaded(recs, mock_find_area);
    CHECK(recs[0].x == 10 && recs[0].y == -20 && recs[0].z == 30 && recs[0].rot_y == 1024 && recs[0].area == 42);
    CHECK((recs[4].flags & 0x40) != 0 && recs[4].def == -1); /* cleared */
    CHECK(recs[5].def == 1 && recs[5].hp == 1500 && (recs[5].flags & 0x80) != 0 && recs[5].area == 42);
    CHECK(Ac1_MissionsTickRuntime(recs, 0, 0, 0, &end_code) == 0);
    recs[5].state = 3; /* destroyed */
    CHECK(Ac1_MissionsTickRuntime(recs, 0, 0, 0, &end_code) == 1 && end_code == 0x80);
    CHECK(Ac1_MissionsAllowEndCode(0x80) == 1);
    Ac1_MissionsMarkFinished(1);
    CHECK(Ac1_MissionsIsActive() == 0);
    CHECK(Ac1_MissionsConsumeFinished(&finished_id, &won) == 1 && finished_id == 0 && won == 1);

    /* Clearing m00 unlocks m01 and triggers reward mail! */
    CHECK(Ac1_MissionsIsCleared(0) == 1);
    CHECK(Ac1_MissionsIsAvailable(1, vanilla_flags, 0, 1) == 1);
    CHECK(Ac1_ModsHasDueMail(vanilla_flags, 0) == 1);
    CHECK(Ac1_ModsDeliverDueMails(vanilla_flags, 0) == 1);

    /* Reach-goal test (m01). */
    Ac1_MissionsSetActive(1);
    Ac1_MissionsOnStageLoaded(recs, mock_find_area);
    CHECK(Ac1_MissionsTickRuntime(recs, 200, -50, 25, &end_code) == 0);
    CHECK(Ac1_MissionsTickRuntime(recs, 25, -50, 25, &end_code) == 1 && end_code == 0x80);
    Ac1_MissionsMarkFinished(1);
    CHECK(Ac1_MissionsConsumeFinished(&finished_id, &won) == 1 && finished_id == 1 && won == 1);
    /* Non-repeatable mission disappears in campaign mode after clear, stays in free play. */
    CHECK(Ac1_MissionsIsAvailable(1, vanilla_flags, 0, 1) == 0);
    CHECK(Ac1_MissionsIsAvailable(1, vanilla_flags, 0, 0) == 1);

    /* Survive test (m02, 1 sec = 30 ticks). */
    Ac1_MissionsSetActive(2);
    Ac1_MissionsOnStageLoaded(recs, mock_find_area);
    for (int f = 0; f < 29; f++) {
        CHECK(Ac1_MissionsTickRuntime(recs, 0, 0, 0, &end_code) == 0);
    }
    CHECK(Ac1_MissionsTickRuntime(recs, 0, 0, 0, &end_code) == 1 && end_code == 0x80);
    Ac1_MissionsMarkFinished(1);
    CHECK(Ac1_MissionsConsumeFinished(&finished_id, &won) == 1 && finished_id == 2 && won == 1);

    /* Save sidecar, reset, reload -> cleared states and delivered mail persist. */
    snprintf(sidecar, sizeof(sidecar), "%s/auto.mods.json", root);
    CHECK(Ac1_ModsSaveToPath(sidecar, vanilla_byte) == 0);
    Host_ModMissionsResetState();
    Host_ModMailsResetState();
    CHECK(Ac1_MissionsIsCleared(0) == 0);
    CHECK(Ac1_ModsLoadFromPath(sidecar, &vanilla_byte) == 0);
    CHECK(Ac1_MissionsIsCleared(0) == 1);
    CHECK(Ac1_MissionsIsCleared(1) == 1);
    CHECK(Ac1_MissionsIsCleared(2) == 1);
    CHECK(Ac1_ModsHasDueMail(vanilla_flags, 0) == 0);

    Host_ModShutdown();
    remove_tree(root);
    printf("[PASS] unlimited_custom_missions_and_sidecar\n");
}

static void test_sample_guard_post_remix_mod(void) {
    char temp_data[512], temp_mods[640], mod_dir[768], sub[896], p[1024];
    make_temp_root(temp_data, sizeof(temp_data), "sample_gpr");
    snprintf(temp_mods, sizeof(temp_mods), "%s/mods", temp_data);
    make_mod(
        temp_data,
        "guard-post-remix",
        "{\n"
        "  \"schema\": 1,\n"
        "  \"id\": \"guard-post-remix\",\n"
        "  \"name\": \"Guard Post Remix\",\n"
        "  \"version\": \"1.0.0\",\n"
        "  \"author\": \"ac-psx-modding\",\n"
        "  \"description\": \"Sample TrenchBroom-authored custom mission remixing Guard Post (Mission 2).\",\n"
        "  \"games\": [\"ac1\"],\n"
        "  \"scope\": \"gameplay\",\n"
        "  \"missions\": [\"missions/guard-post-remix.json\"]\n"
        "}\n",
        mod_dir,
        sizeof(mod_dir));
    snprintf(sub, sizeof(sub), "%s/missions", mod_dir);
    CHECK(SDL_CreateDirectory(sub));
    snprintf(p, sizeof(p), "%s/guard-post-remix.json", sub);
    write_text(
        p,
        "{\n"
        "  \"schema\": 1,\n"
        "  \"id\": \"guard_post_remix\",\n"
        "  \"title\": \"Guard Post Sweep\",\n"
        "  \"client\": \"Independent\",\n"
        "  \"base_mission\": 2,\n"
        "  \"advance\": 5000,\n"
        "  \"reward\": 40000,\n"
        "  \"rank_points\": 100,\n"
        "  \"repeatable\": true,\n"
        "  \"clear_vanilla_spawns\": true,\n"
        "  \"skip_intro_carrier\": true,\n"
        "  \"unlock\": { \"type\": \"always\" },\n"
        "  \"briefing\": [\n"
        "    \"Rogue defense units have seized\\nthe old guard post.\\nNeutralize all marked targets\\nto clear the compound.\",\n"
        "    \"Two heavy turrets guard the\\nperimeter deck alongside a pair\\nof mobile MTs.\\n\\nGood luck, Raven.\"\n"
        "  ],\n"
        "  \"player_spawn\": { \"x\": 0, \"y\": -240, \"z\": 9600, \"yaw\": 2048 },\n"
        "  \"objective\": { \"type\": \"eliminate_targets\" },\n"
        "  \"spawns\": [\n"
        "    { \"x\": 0, \"y\": -552, \"z\": 0, \"yaw\": 0, \"target\": true, \"always_active\": true, \"template_slot\": 5, \"def\": 1, \"hp\": 1600, \"bounty\": 2000 },\n"
        "    { \"x\": -740, \"y\": -552, \"z\": -800, \"yaw\": 0, \"target\": true, \"always_active\": true, \"template_slot\": 5, \"def\": 1, \"hp\": 1600, \"bounty\": 2000 },\n"
        "    { \"x\": -1512, \"y\": -652, \"z\": 1508, \"yaw\": 2048, \"target\": true, \"always_active\": true, \"template_slot\": 7, \"def\": 2, \"hp\": 4500, \"bounty\": 4000 },\n"
        "    { \"x\": 1500, \"y\": -652, \"z\": 1508, \"yaw\": 2048, \"target\": true, \"always_active\": true, \"template_slot\": 7, \"def\": 2, \"hp\": 4500, \"bounty\": 4000 }\n"
        "  ]\n"
        "}\n");

    CHECK(Host_ModInit("ac1", "0.5.1", NULL, temp_data, temp_mods, 0) >= 1);
    for (int i = 0; i < Host_ModCount(); i++) {
        const AcModInfo *mi = Host_ModGet(i);
        if (mi && strcmp(mi->id, "guard-post-remix") == 0) {
            Host_ModSetEnabled(i, 1);
        }
    }
    Host_ModRevalidate();
    Ac1_ModsInit();
    Host_ModApply();

    CHECK(Ac1_MissionsCount() == 1);
    CHECK(strcmp(Ac1_MissionsFullKey(0), "guard-post-remix:guard_post_remix") == 0);
    CHECK(Ac1_MissionsBaseMission(0) == 2);
    CHECK(Ac1_MissionsAdvance(0) == 5000);
    CHECK(Ac1_MissionsReward(0) == 40000);
    CHECK(Ac1_MissionsDisplayPay(0) == 45000);
    CHECK(Ac1_MissionsPageCount(0) == 2);

    Host_ModShutdown();
    remove_tree(temp_data);
    printf("[PASS] sample_guard_post_remix_mod\n");
}

int main(void) {
    test_semver();
    test_discovery_filtering_and_validation();
    test_deps_conflicts_order_and_hash();
    test_layered_vfs_tex_and_locale();
    test_unlimited_mods_and_parts();
    test_sample_moonlight_v2_mod();
    test_unlimited_custom_missions_and_sidecar();
    test_sample_guard_post_remix_mod();
    printf("All mod loader unit tests passed.\n");
    return 0;
}
