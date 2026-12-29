#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <sys/utime.h>
#else
#include <utime.h>
#endif

#include "host/achievements.h"
#include "host/card.h"
#include "host/save.h"

/* Stubs for host audio/cheat/overlay hooks referenced by host/achievements.c */
#define TEST_MAX_TOASTS 16
static struct {
    char title[48];
    char desc[64];
} g_toasts[TEST_MAX_TOASTS];
static int g_toast_count;

static void reset_toasts(void) {
    g_toast_count = 0;
}

void Host_AudioPlayChime(void) {}
int Host_CheatsUsedSession(void) { return 0; }
void Host_OverlayToast(const char *title, const char *desc) {
    if (g_toast_count < TEST_MAX_TOASTS) {
        snprintf(g_toasts[g_toast_count].title, sizeof(g_toasts[g_toast_count].title), "%s", title ? title : "");
        snprintf(g_toasts[g_toast_count].desc, sizeof(g_toasts[g_toast_count].desc), "%s", desc ? desc : "");
    }
    g_toast_count++;
}

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static void wr_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void wr_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void build_test_save(uint8_t *buf, const char *name, int16_t sorties, int32_t credits, uint8_t tag) {
    uint32_t sum = 0;
    size_t i;

    memset(buf, 0, AC_SAVE_PAYLOAD_SIZE);
    buf[0] = 'S';
    buf[1] = 'C';
    buf[2] = 0x11;
    buf[3] = 1;

    memset(buf + 0x204, '>', 0x24);
    memcpy(buf + 0x204, name, strlen(name));
    wr_le16(buf + 0x228, (uint16_t)sorties);
    wr_le32(buf + 0x22C, (uint32_t)credits);

    buf[0x230] = tag;
    buf[0x240] = tag;
    for (i = 0; i < 0xBE4; i++) {
        sum += buf[0x230 + i];
    }
    wr_le32(buf + 0x200, sum);
}

static void set_mtime(const char *path, time_t t) {
#ifdef _WIN32
    struct _utimbuf ut;
    ut.actime = t;
    ut.modtime = t;
    _utime(path, &ut);
#else
    struct utimbuf ut;
    ut.actime = t;
    ut.modtime = t;
    utime(path, &ut);
#endif
}

static int dir_exists(const char *path) {
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static void rm_tree(const char *path);

static SDL_EnumerationResult SDLCALL rm_tree_cb(void *userdata, const char *dirname, const char *fname) {
    char child[1024];
    (void)userdata;
    if (!fname || strcmp(fname, ".") == 0 || strcmp(fname, "..") == 0) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(child, sizeof(child), "%s%s", dirname, fname);
    rm_tree(child);
    return SDL_ENUM_CONTINUE;
}

static void rm_tree(const char *path) {
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info)) {
        return;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        (void)SDL_EnumerateDirectory(path, rm_tree_cb, NULL);
    }
    SDL_RemovePath(path);
}

static void test_multislot_and_delete(const char *base_dir) {
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE], rbuf[AC_SAVE_PAYLOAD_SIZE];
    AcSaveSlotMeta meta;
    char path[512];
    int run1, run2;

    Host_SaveRefresh();
    check(Host_SaveRunCount() == 0, "fresh dir has 0 runs");

    run1 = Host_SaveAllocRun();
    run2 = Host_SaveAllocRun();
    check(run1 == 1 && run2 == 2, "allocated runs 1 and 2");

    /* Write AUTO (0) and manual slots 1, 50, 99 on run1 */
    build_test_save(wbuf, "AUTO-AC", 5, 12000, 0xA0);
    check(Host_SaveWriteSlot(run1, 0, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run1 AUTO");
    snprintf(path, sizeof(path), "%s/playthroughs/run_001/auto.sav", base_dir);
    set_mtime(path, 1700000400);

    build_test_save(wbuf, "MANUAL-01", 1, 5000, 0x01);
    check(Host_SaveWriteSlot(run1, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run1 slot 1");
    snprintf(path, sizeof(path), "%s/playthroughs/run_001/slot_01.sav", base_dir);
    set_mtime(path, 1700000100);

    build_test_save(wbuf, "MANUAL-50", 12, 85000, 0x50);
    check(Host_SaveWriteSlot(run1, 50, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run1 slot 50");
    snprintf(path, sizeof(path), "%s/playthroughs/run_001/slot_50.sav", base_dir);
    set_mtime(path, 1700000300);

    build_test_save(wbuf, "MANUAL-99", 25, 250000, 0x99);
    check(Host_SaveWriteSlot(run1, 99, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run1 slot 99");
    snprintf(path, sizeof(path), "%s/playthroughs/run_001/slot_99.sav", base_dir);
    set_mtime(path, 1700000200);

    /* Write single slot on run2 */
    build_test_save(wbuf, "RUN2-ONLY", 3, 9000, 0x22);
    check(Host_SaveWriteSlot(run2, 7, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run2 slot 7");

    Host_SaveRefresh();
    check(Host_SaveRunCount() == 2, "refresh finds 2 runs");
    check(Host_SaveRunIdAt(0) == 1 && Host_SaveRunIdAt(1) == 2, "runs sorted ascending");

    /* Check metadata & exact byte round-trip */
    check(Host_SaveGetSlotMeta(run1, 0, &meta) && meta.occupied && meta.sorties == 5 && meta.credits == 12000,
          "run1 AUTO metadata matches");
    check(!Host_SaveGetSlotMeta(run1, 2, &meta) && !meta.occupied, "run1 slot 2 is empty");
    check(Host_SaveGetSlotMeta(run1, 99, &meta) && meta.occupied && meta.sorties == 25 && meta.credits == 250000,
          "run1 slot 99 metadata matches");
    check(Host_SaveReadSlot(run1, 50, rbuf, AC_SAVE_PAYLOAD_SIZE) && rbuf[0x230] == 0x50,
          "run1 slot 50 bytes match");

    /* Best row selection: Load picks newest overall (AUTO=0), Save picks newest manual (50) */
    check(Host_SaveBestLoadRow(run1) == 0, "best load row is newest (AUTO)");
    check(Host_SaveBestSaveRow(run1) == 50, "best save row is newest manual (50)");

    /* First slot selection: prefers slot 1 over newer AUTO, then AUTO, then lowest manual >= 2 */
    check(Host_SaveFirstSlot(run1) == 1, "first slot prefers slot 1 over newer AUTO");
    check(Host_SaveFirstSlot(0) == -1, "first slot returns -1 for invalid run id");
    check(Host_SaveFirstSlot(99) == -1, "first slot returns -1 for missing run");

    /* Overwriting AUTO must leave manual slots intact */
    build_test_save(wbuf, "AUTO-NEW", 6, 15000, 0xA1);
    check(Host_SaveWriteSlot(run1, 0, wbuf, AC_SAVE_PAYLOAD_SIZE), "overwrite run1 AUTO");
    check(Host_SaveReadSlot(run1, 1, rbuf, AC_SAVE_PAYLOAD_SIZE) && rbuf[0x230] == 0x01,
          "manual slot 1 untouched after AUTO write");
    check(Host_SaveReadSlot(run1, 99, rbuf, AC_SAVE_PAYLOAD_SIZE) && rbuf[0x230] == 0x99,
          "manual slot 99 untouched after AUTO write");

    /* Deleting individual slots preserves others */
    check(Host_SaveDeleteSlot(run1, 50), "delete run1 slot 50");
    check(!Host_SaveGetSlotMeta(run1, 50, &meta), "run1 slot 50 now empty");
    check(Host_SaveGetSlotMeta(run1, 99, &meta) && meta.occupied, "run1 slot 99 still present");
    check(Host_SaveDeleteSlot(run1, 1), "delete run1 slot 1");
    check(Host_SaveFirstSlot(run1) == AC_SAVE_SLOT_AUTO, "first slot falls back to AUTO when slot 1 empty");
    check(Host_SaveDeleteSlot(run1, 0), "delete run1 AUTO");
    check(!Host_SaveGetSlotMeta(run1, 0, &meta), "run1 AUTO now empty");
    check(Host_SaveFirstSlot(run1) == 99, "first slot falls back to first occupied manual slot >= 2");

    /* Deleting the last remaining slot on run2 removes its directory */
    Host_SaveSetActiveRun(run2);
    check(Host_SaveDeleteSlot(run2, 7), "delete run2 last slot");
    snprintf(path, sizeof(path), "%s/playthroughs/run_002", base_dir);
    check(!dir_exists(path), "empty run_002 directory removed");
    check(Host_SaveActiveRunId() == -1, "deleting active run detaches active run id");

    Host_SaveRefresh();
    check(Host_SaveRunCount() == 1, "only 1 run remains after cleanup");
}

static void test_achievement_isolation(void) {
    int run_a = 1;
    int run_b = Host_SaveAllocRun();
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE];
    int unlocked = 0;

    build_test_save(wbuf, "RUN-B", 1, 1000, 0xB1);
    check(Host_SaveWriteSlot(run_b, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_b slot 1");

    Host_AchBindRun(run_a);
    Host_AchUnlock(0);
    Host_AchSetHumanPlusDisabled(1);
    Host_AchSaveToRun(run_a);

    Host_AchBindRun(run_b);
    Host_AchInfo(0, NULL, NULL, &unlocked);
    check(unlocked == 0, "run_b does not inherit run_a achievements");
    check(Host_AchHumanPlusDisabled() == 0, "run_b does not inherit run_a H+ disabled flag");

    Host_AchBindRun(run_a);
    Host_AchInfo(0, NULL, NULL, &unlocked);
    check(unlocked == 1, "run_a retains its unlocked achievement");
    check(Host_AchHumanPlusDisabled() == 1, "run_a retains its H+ disabled flag");

    Host_SaveRefresh();
}

static void test_legacy_migration_no_reimport(const char *base_dir) {
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE];
    char slot_dir[512], ach_dir[512], path[600];
    FILE *fp;
    int before, migrated_run, unlocked = 0;
    AcSaveSlotMeta meta;

    snprintf(slot_dir, sizeof(slot_dir), "%s/slot1", base_dir);
    snprintf(ach_dir, sizeof(ach_dir), "%s/achievements", base_dir);
    SDL_CreateDirectory(slot_dir);
    SDL_CreateDirectory(ach_dir);

    build_test_save(wbuf, "LEGACY-A", 42, 77777, 0x77);
    snprintf(path, sizeof(path), "%s/BASCUS-94182A", slot_dir);
    fp = fopen(path, "wb");
    check(fp != NULL, "create legacy save file");
    if (fp) {
        fwrite(wbuf, 1, sizeof(wbuf), fp);
        fclose(fp);
    }

    snprintf(path, sizeof(path), "%s/slot1_BASCUS-94182A.txt", ach_dir);
    fp = fopen(path, "w");
    check(fp != NULL, "create legacy ach file");
    if (fp) {
        fprintf(fp, "raven_certified=1\nopt_disable_hp=1\n");
        fclose(fp);
    }

    before = Host_SaveRunCount();
    Host_SaveRefresh();
    check(Host_SaveRunCount() == before + 1, "legacy slot1 migrated into a new playthrough");

    migrated_run = Host_SaveRunIdAt(Host_SaveRunCount() - 1);
    check(Host_SaveGetSlotMeta(migrated_run, 1, &meta) && meta.occupied && meta.sorties == 42,
          "migrated legacy save metadata matches");

    Host_AchBindRun(migrated_run);
    Host_AchInfo(0, NULL, NULL, &unlocked);
    check(unlocked == 1 && Host_AchHumanPlusDisabled() == 1,
          "migrated legacy achievement and H+ flag preserved");

    /* Deleting migrated save must NOT cause it to re-import on refresh */
    check(Host_SaveDeleteSlot(migrated_run, 1), "delete migrated save");
    Host_SaveRefresh();
    check(Host_SaveRunCount() == before, "deleted migrated save is not re-imported");
}

static void test_organic_and_veteran_achievements(void) {
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE];
    static const char *const k_hidden_names[11] = {
        "LS-99-MOONLIGHT",
        "HD-X1487",
        "B-T001",
        "WM-S60/4",
        "WR-L24",
        "WG-FG99",
        "WG-1-KARASAWA",
        "RZT-333",
        "QX-AF",
        "WX-S800-GF",
        "GBG-XR",
    };
    const char *title = NULL;
    const char *desc = NULL;
    int unlocked = 0;
    int i;
    int run_org, run_vet_ok, run_vet_taint, run_analog, run_pair;

    check(Host_AchCount() == 44, "achievement count is 44");
    check(Host_AchInfo(8, &title, NULL, &unlocked) && strcmp(title, "Bird of Prey") == 0,
          "index 8 is Bird of Prey");
    check(Host_AchInfo(9, &title, NULL, &unlocked) && strcmp(title, "Rival Down") == 0,
          "index 9 is Rival Down");
    for (i = 0; i < 11; i++) {
        char exp_desc[64];
        snprintf(exp_desc, sizeof(exp_desc), "Found hidden part %s", k_hidden_names[i]);
        check(Host_AchInfo(10 + i, &title, &desc, &unlocked) &&
              strcmp(title, k_hidden_names[i]) == 0 &&
              strcmp(desc, exp_desc) == 0,
              "hidden part achievement title and description match");
    }
    check(Host_AchInfo(21, &title, NULL, &unlocked) && strcmp(title, "Relic Hunter") == 0,
          "index 21 is Relic Hunter");
    check(Host_AchInfo(27, &title, &desc, &unlocked) &&
          strcmp(title, "Self Made") == 0 &&
          strcmp(desc, "Become a millionaire") == 0,
          "index 27 is Self Made");
    check(Host_AchInfo(29, &title, NULL, &unlocked) && strcmp(title, "Borged Up") == 0,
          "index 29 is Borged Up");
    check(Host_AchInfo(30, &title, NULL, &unlocked) && strcmp(title, "Untouchable") == 0,
          "index 30 is Untouchable");
    check(Host_AchInfo(31, &title, NULL, &unlocked) && strcmp(title, "Blade Master") == 0,
          "index 31 is Blade Master");
    check(Host_AchInfo(32, &title, NULL, &unlocked) && strcmp(title, "Nine-Ball Down") == 0,
          "index 32 is Nine-Ball Down");
    check(Host_AchInfo(35, &title, NULL, &unlocked) && strcmp(title, "Organic") == 0,
          "index 35 is Organic");
    check(Host_AchInfo(36, &title, NULL, &unlocked) && strcmp(title, "Veteran Raven") == 0,
          "index 36 is Veteran Raven");
    check(Host_AchInfo(37, &title, NULL, &unlocked) && strcmp(title, "Kill a Pair") == 0,
          "index 37 is Kill a Pair");
    check(Host_AchInfo(38, &title, &desc, &unlocked) &&
          strcmp(title, "Accidentally on Purpose") == 0 &&
          strcmp(desc, "Destroyed every generator in \"Worker Robot Removal\"") == 0,
          "index 38 is Accidentally on Purpose");
    check(Host_AchInfo(39, &title, &desc, &unlocked) &&
          strcmp(title, "New Game Plus") == 0 &&
          strcmp(desc, "Human Plus in the post game") == 0,
          "index 39 is New Game Plus");
    check(Host_AchInfo(40, &title, &desc, &unlocked) &&
          strcmp(title, "Chrome Lackey") == 0 &&
          strcmp(desc, "Lock into the Chrome route") == 0,
          "index 40 is Chrome Lackey");
    check(Host_AchInfo(41, &title, &desc, &unlocked) &&
          strcmp(title, "Murakumo Lackey") == 0 &&
          strcmp(desc, "Lock into the Murakumo route") == 0,
          "index 41 is Murakumo Lackey");
    check(Host_AchInfo(42, &title, &desc, &unlocked) &&
          strcmp(title, "Fence Sitter") == 0 &&
          strcmp(desc, "Reach the route split neutral") == 0,
          "index 42 is Fence Sitter");
    check(Host_AchInfo(43, &title, NULL, &unlocked) && strcmp(title, "Core Pride") == 0,
          "index 43 is Core Pride");

    /* Organic: requires final_cleared == 1 and human_plus == 0 */
    run_org = Host_SaveAllocRun();
    build_test_save(wbuf, "ORG-RUN", 10, 10000, 0xC1);
    check(Host_SaveWriteSlot(run_org, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_org slot 1");
    Host_AchBindRun(run_org);
    reset_toasts();
    Host_AchCheckNest(10000, 10, 10, 0, 0x1Fu, 10, 0, 0, 0, 1, 0, 0);
    Host_AchInfo(10, NULL, NULL, &unlocked);
    check(unlocked == 1, "LS-99-MOONLIGHT unlocks at hidden_mask bit 0");
    Host_AchInfo(14, NULL, NULL, &unlocked);
    check(unlocked == 1, "WR-L24 unlocks at hidden_mask bit 4");
    Host_AchInfo(15, NULL, NULL, &unlocked);
    check(unlocked == 0, "WG-FG99 stays locked when bit 5 is clear");
    Host_AchInfo(21, NULL, NULL, &unlocked);
    check(unlocked == 0, "Relic Hunter stays locked at 5 hidden parts");
    check(g_toast_count == 3, ">3 simultaneous unlocks cap at 3 stacked toasts");
    check(strcmp(g_toasts[2].title, "+8 More Unlocked") == 0, "overflow toast reports remaining unlock count");
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 0, "Organic stays locked before final mission");
    Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 1, 1, 1, 0, 0);
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 0, "Organic stays locked with H+ >= 1");
    Host_AchCheckNest(10000, 1, 10, 0, 0x7FFu, 10, 0, 1, 0, 1, 0, 0);
    Host_AchInfo(8, NULL, NULL, &unlocked);
    check(unlocked == 1, "Bird of Prey unlocks at rank 1");
    Host_AchInfo(16, NULL, NULL, &unlocked);
    check(unlocked == 1, "WG-1-KARASAWA unlocks at hidden_mask bit 6");
    Host_AchInfo(21, NULL, NULL, &unlocked);
    check(unlocked == 1, "Relic Hunter unlocks at 11 hidden parts");
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 1, "Organic unlocks on final clear without H+ (CheckNest)");

    /* Organic via Host_AchOnMissionWin */
    run_analog = Host_SaveAllocRun();
    build_test_save(wbuf, "ANA-RUN", 10, 10000, 0xC2);
    check(Host_SaveWriteSlot(run_analog, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_analog slot 1");
    Host_AchStartNewGame();
    Host_AchOnNewGamePreset(0);
    Host_AchSaveToRun(run_analog);
    reset_toasts();
    Host_AchOnMissionWin(0x30, 100, 100, 10, 1);
    check(g_toast_count == 3, "3 simultaneous mission-win unlocks emit 3 stacked toasts");
    Host_AchInfo(30, NULL, NULL, &unlocked);
    check(unlocked == 1, "Untouchable unlocks at 95%+ AP on mission win");
    Host_AchInfo(31, NULL, NULL, &unlocked);
    check(unlocked == 0, "Blade Master stays locked when ammo spent > 0");
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 0, "Organic stays locked on mission win with H+");
    Host_AchInfo(36, NULL, NULL, &unlocked);
    check(unlocked == 0, "Veteran stays locked on Analog preset");
    reset_toasts();
    Host_AchOnMissionWin(0x30, 100, 100, 0, 0);
    check(g_toast_count == 2, "2 simultaneous mission-win unlocks emit 2 stacked toasts");
    Host_AchInfo(31, NULL, NULL, &unlocked);
    check(unlocked == 1, "Blade Master unlocks at 0 ammo spent on mission win");
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 1, "Organic unlocks on mission win without H+");
    Host_AchInfo(36, NULL, NULL, &unlocked);
    check(unlocked == 0, "Veteran still locked on Analog preset after final win");

    /* Veteran: Original preset, no rebinds, survives save/reload; title-screen change does not taint */
    run_vet_ok = Host_SaveAllocRun();
    build_test_save(wbuf, "VET-OK", 10, 10000, 0xC3);
    check(Host_SaveWriteSlot(run_vet_ok, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_vet_ok slot 1");
    Host_AchStartNewGame();
    Host_AchOnNewGamePreset(1);
    Host_AchSaveToRun(run_vet_ok);
    Host_AchClearSlot();
    Host_AchOnControlsChanged(); /* title screen change should not taint saved run */
    Host_AchBindRun(run_vet_ok);
    Host_AchOnMissionWin(0x31, 100, 100, 10, 2);
    Host_AchInfo(36, NULL, NULL, &unlocked);
    check(unlocked == 1, "Veteran unlocks after Original preset save/reload with no rebinds");

    /* Veteran: changing controls during run taints permanently across save/reload */
    run_vet_taint = Host_SaveAllocRun();
    build_test_save(wbuf, "VET-NO", 10, 10000, 0xC4);
    check(Host_SaveWriteSlot(run_vet_taint, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_vet_taint slot 1");
    Host_AchStartNewGame();
    Host_AchOnNewGamePreset(1);
    Host_AchSaveToRun(run_vet_taint);
    Host_AchOnControlsChanged();
    Host_AchBindRun(run_vet_taint);
    Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 1, 0, 1, 0, 0);
    Host_AchInfo(36, NULL, NULL, &unlocked);
    check(unlocked == 0, "Veteran stays locked after control change across reload");
    Host_AchInfo(35, NULL, NULL, &unlocked);
    check(unlocked == 1, "Organic still unlocks even when Veteran is tainted");

    /* Kill a Pair: unlocked when all Nine-Balls in the final mission are destroyed, persisted per run */
    run_pair = Host_SaveAllocRun();
    build_test_save(wbuf, "PAIR", 10, 10000, 0xC5);
    check(Host_SaveWriteSlot(run_pair, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_pair slot 1");
    Host_AchBindRun(run_pair);
    Host_AchInfo(37, NULL, NULL, &unlocked);
    check(unlocked == 0, "Kill a Pair starts locked");
    Host_AchOnAllNineBallsKilled();
    Host_AchInfo(37, NULL, NULL, &unlocked);
    check(unlocked == 1, "Kill a Pair unlocks on Host_AchOnAllNineBallsKilled");
    Host_AchClearSlot();
    Host_AchBindRun(run_pair);
    Host_AchInfo(37, NULL, NULL, &unlocked);
    check(unlocked == 1, "Kill a Pair persists across save/reload");
    Host_AchBindRun(run_org);
    Host_AchInfo(37, NULL, NULL, &unlocked);
    check(unlocked == 0, "Kill a Pair stays locked on unrelated run");

    /* Veteran: resetting H+ with non-Original keeps ineligible, unlocks Drowning in Debt;
       resetting H+ on Original makes Veteran eligible across save/reload until controls change. */
    {
        int run_hp_vet = Host_SaveAllocRun();
        build_test_save(wbuf, "HPVET", 10, 10000, 0xC6);
        check(Host_SaveWriteSlot(run_hp_vet, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_hp_vet slot 1");
        Host_AchStartNewGame();
        Host_AchOnNewGamePreset(0);
        Host_AchSaveToRun(run_hp_vet);
        Host_AchOnHumanPlusReset(0, 0);
        Host_AchInfo(28, NULL, NULL, &unlocked);
        check(unlocked == 1, "Drowning in Debt unlocks on H+ reset");
        Host_AchInfo(39, NULL, NULL, &unlocked);
        check(unlocked == 0, "New Game Plus stays locked on pre-ending H+ reset");
        Host_AchOnMissionWin(0x30, 100, 100, 10, 1);
        Host_AchInfo(36, NULL, NULL, &unlocked);
        check(unlocked == 0, "Veteran stays locked after non-Original H+ reset");

        Host_AchOnHumanPlusReset(1, 0);
        Host_AchSaveToRun(run_hp_vet);
        Host_AchClearSlot();
        Host_AchBindRun(run_hp_vet);
        Host_AchOnMissionWin(0x30, 100, 100, 10, 6);
        Host_AchInfo(36, NULL, NULL, &unlocked);
        check(unlocked == 1, "Veteran unlocks after Original H+ reset across save/reload");

        /* Control change after Original H+ reset taints eligibility again. */
        {
            int run_hp_taint = Host_SaveAllocRun();
            build_test_save(wbuf, "HPVTT", 10, 10000, 0xC7);
            check(Host_SaveWriteSlot(run_hp_taint, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_hp_taint slot 1");
            Host_AchStartNewGame();
            Host_AchOnNewGamePreset(0);
            Host_AchSaveToRun(run_hp_taint);
            Host_AchOnHumanPlusReset(1, 0);
            Host_AchOnControlsChanged();
            Host_AchSaveToRun(run_hp_taint);
            Host_AchClearSlot();
            Host_AchBindRun(run_hp_taint);
            Host_AchOnMissionWin(0x30, 100, 100, 10, 6);
            Host_AchInfo(36, NULL, NULL, &unlocked);
            check(unlocked == 0, "Veteran stays locked if controls change after Original H+ reset");
        }
    }

    /* Accidentally on Purpose: 10% generator destruction progress, reset on mission start, unlock at 49/49 */
    {
        int run_gen = Host_SaveAllocRun();
        build_test_save(wbuf, "GEN", 10, 10000, 0xC8);
        check(Host_SaveWriteSlot(run_gen, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_gen slot 1");
        Host_AchBindRun(run_gen);
        Host_AchOnMissionStart(0, 0);
        reset_toasts();
        Host_AchOnWorkerGeneratorProgress(5, 49);
        check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Accidentally on Purpose") == 0 &&
              strcmp(g_toasts[0].desc, "5/49 (10%)") == 0,
              "generator 5/49 emits 10% progress toast");
        Host_AchInfo(38, NULL, NULL, &unlocked);
        check(unlocked == 0, "Accidentally on Purpose stays locked at 5/49");
        reset_toasts();
        Host_AchOnWorkerGeneratorProgress(6, 49);
        check(g_toast_count == 0, "generator 6/49 stays in 10% bucket with no duplicate toast");
        reset_toasts();
        Host_AchOnWorkerGeneratorProgress(25, 49);
        check(g_toast_count == 1 && strcmp(g_toasts[0].desc, "25/49 (51%)") == 0,
              "generator 25/49 emits 51% progress toast");
        /* Retry resets in-mission progress bucket */
        Host_AchOnMissionStart(0, 0);
        reset_toasts();
        Host_AchOnWorkerGeneratorProgress(5, 49);
        check(g_toast_count == 1 && strcmp(g_toasts[0].desc, "5/49 (10%)") == 0,
              "generator progress bucket resets on mission start");
        reset_toasts();
        Host_AchOnWorkerGeneratorProgress(49, 49);
        check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Accidentally on Purpose") == 0 &&
              strcmp(g_toasts[0].desc, "Destroyed every generator in \"Worker Robot Removal\"") == 0,
              "generator 49/49 emits full unlock toast");
        Host_AchClearSlot();
        Host_AchBindRun(run_gen);
        Host_AchInfo(38, NULL, NULL, &unlocked);
        check(unlocked == 1, "Accidentally on Purpose persists across save/reload");
    }

    /* New Game Plus: post-game H+ reset unlocks both Drowning in Debt and New Game Plus */
    {
        int run_ngp = Host_SaveAllocRun();
        build_test_save(wbuf, "NGP", 10, 10000, 0xC9);
        check(Host_SaveWriteSlot(run_ngp, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_ngp slot 1");
        Host_AchBindRun(run_ngp);
        reset_toasts();
        Host_AchOnHumanPlusReset(1, 1);
        check(g_toast_count == 2, "post-game H+ reset emits 2 stacked toasts");
        check(strcmp(g_toasts[0].title, "Drowning in Debt") == 0, "first toast is Drowning in Debt");
        check(strcmp(g_toasts[1].title, "New Game Plus") == 0 &&
              strcmp(g_toasts[1].desc, "Human Plus in the post game") == 0,
              "second toast is New Game Plus");
        Host_AchInfo(28, NULL, NULL, &unlocked);
        check(unlocked == 1, "Drowning in Debt unlocked on post-game H+ reset");
        Host_AchInfo(39, NULL, NULL, &unlocked);
        check(unlocked == 1, "New Game Plus unlocked on post-game H+ reset");
        Host_AchClearSlot();
        Host_AchBindRun(run_ngp);
        Host_AchInfo(39, NULL, NULL, &unlocked);
        check(unlocked == 1, "New Game Plus persists across save/reload");
    }

    /* Chrome Lackey / Murakumo Lackey: unlock on route lock and persist across save/reload */
    {
        int run_route = Host_SaveAllocRun();
        build_test_save(wbuf, "ROUTE", 26, 10000, 0xCA);
        check(Host_SaveWriteSlot(run_route, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_route slot 1");
        Host_AchBindRun(run_route);
        reset_toasts();
        Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 0, 0, 1, 0, 0);
        Host_AchInfo(40, NULL, NULL, &unlocked);
        check(unlocked == 0, "Chrome Lackey stays locked when route_lock == 0");
        Host_AchInfo(41, NULL, NULL, &unlocked);
        check(unlocked == 0, "Murakumo Lackey stays locked when route_lock == 0");
        Host_AchInfo(42, NULL, NULL, &unlocked);
        check(unlocked == 0, "Fence Sitter stays locked when route_lock == 0");

        reset_toasts();
        Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 0, 0, 1, 0, -1);
        check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Chrome Lackey") == 0 &&
              strcmp(g_toasts[0].desc, "Lock into the Chrome route") == 0,
              "route_lock == -1 emits Chrome Lackey toast");
        Host_AchInfo(40, NULL, NULL, &unlocked);
        check(unlocked == 1, "Chrome Lackey unlocks when route_lock == -1");
        Host_AchInfo(41, NULL, NULL, &unlocked);
        check(unlocked == 0, "Murakumo Lackey stays locked when route_lock == -1");
        Host_AchInfo(42, NULL, NULL, &unlocked);
        check(unlocked == 0, "Fence Sitter stays locked when route_lock == -1");
        Host_AchClearSlot();
        Host_AchBindRun(run_route);
        Host_AchInfo(40, NULL, NULL, &unlocked);
        check(unlocked == 1, "Chrome Lackey persists across save/reload");

        reset_toasts();
        Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 0, 0, 1, 0, 1);
        check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Murakumo Lackey") == 0 &&
              strcmp(g_toasts[0].desc, "Lock into the Murakumo route") == 0,
              "route_lock == 1 emits Murakumo Lackey toast");
        Host_AchInfo(41, NULL, NULL, &unlocked);
        check(unlocked == 1, "Murakumo Lackey unlocks when route_lock == 1");
        Host_AchInfo(42, NULL, NULL, &unlocked);
        check(unlocked == 0, "Fence Sitter stays locked when route_lock == 1");
        Host_AchClearSlot();
        Host_AchBindRun(run_route);
        Host_AchInfo(40, NULL, NULL, &unlocked);
        check(unlocked == 1, "Chrome Lackey still unlocked alongside Murakumo Lackey");
        Host_AchInfo(41, NULL, NULL, &unlocked);
        check(unlocked == 1, "Murakumo Lackey persists across save/reload");

        /* Fence Sitter on a fresh run must unlock ONLY index 42 (not Chrome or Murakumo Lackey) */
        {
            int run_neutral = Host_SaveAllocRun();
            build_test_save(wbuf, "NEUT", 26, 10000, 0xCB);
            check(Host_SaveWriteSlot(run_neutral, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write run_neutral slot 1");
            Host_AchBindRun(run_neutral);
            Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 0, 0, 1, 0, 0);
            reset_toasts();
            Host_AchCheckNest(10000, 10, 10, 0, 0, 10, 0, 0, 0, 1, 0, 2);
            check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Fence Sitter") == 0 &&
                  strcmp(g_toasts[0].desc, "Reach the route split neutral") == 0,
                  "route_lock == 2 emits Fence Sitter toast");
            Host_AchInfo(40, NULL, NULL, &unlocked);
            check(unlocked == 0, "Chrome Lackey stays locked when route_lock == 2");
            Host_AchInfo(41, NULL, NULL, &unlocked);
            check(unlocked == 0, "Murakumo Lackey stays locked when route_lock == 2");
            Host_AchInfo(42, NULL, NULL, &unlocked);
            check(unlocked == 1, "Fence Sitter unlocks when route_lock == 2");
            Host_AchClearSlot();
            Host_AchBindRun(run_neutral);
            Host_AchInfo(42, NULL, NULL, &unlocked);
            check(unlocked == 1, "Fence Sitter persists across save/reload");
        }
    }

    Host_SaveRefresh();
}

static void test_achievement_progress_toasts(void) {
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE];
    int run_id, i;

    run_id = Host_SaveAllocRun();
    build_test_save(wbuf, "PROG", 1, 0, 0xE1);
    check(Host_SaveWriteSlot(run_id, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write prog run slot 1");
    Host_AchBindRun(run_id);

    /* First check seeds baseline without emitting progress toasts. */
    reset_toasts();
    Host_AchCheckNest(0, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
    check(g_toast_count == 1 && strcmp(g_toasts[0].title, "Raven Certified") == 0,
          "initial CheckNest seeds progress baseline without progress toasts");

    /* Crossing 10% boundaries emits progress toasts (capped at 3). */
    reset_toasts();
    Host_AchCheckNest(200000, 20, 0, 0, 0, 42, 0, 0, 0, 1, 0, 0);
    /* Wait: parts_owned=42 unlocks Hangar Expansion (25), credits=200000 unlocks Mercenary Payday (100K) -> 2 unlocks + 1 progress */
    check(g_toast_count == 3, "2 unlocks + progress stack to 3 toasts");
    check(strcmp(g_toasts[0].title, "Hangar Expansion") == 0, "first toast is Hangar Expansion unlock");
    check(strcmp(g_toasts[1].title, "Mercenary Payday") == 0, "second toast is Mercenary Payday unlock");
    check(strcmp(g_toasts[2].title, "Quartermaster") == 0 && strcmp(g_toasts[2].desc, "42/75 (56%)") == 0,
          "third toast is Quartermaster 42/75 (56%) progress");

    /* Re-entering with lower credits then returning to 200000 must not re-emit already seen bucket. */
    reset_toasts();
    Host_AchCheckNest(50000, 20, 0, 0, 0, 42, 0, 0, 0, 1, 0, 0);
    for (i = 0; i < g_toast_count; i++) {
        check(strcmp(g_toasts[i].title, "Corporate Favorite") != 0, "no Corporate Favorite toast on dip");
    }
    reset_toasts();
    Host_AchCheckNest(200000, 20, 0, 0, 0, 42, 0, 0, 0, 1, 0, 0);
    /* Fresh run check to verify Corporate Favorite credit formatting explicitly. */
    {
        int run_cr = Host_SaveAllocRun();
        build_test_save(wbuf, "CRPG", 1, 0, 0xE2);
        check(Host_SaveWriteSlot(run_cr, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write crpg run slot 1");
        Host_AchBindRun(run_cr);
        reset_toasts();
        Host_AchCheckNest(0, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
        reset_toasts();
        Host_AchCheckNest(50000, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
        check(g_toast_count == 2, "50k credits emits progress for 100k and 500k");
        check(strcmp(g_toasts[0].title, "Mercenary Payday") == 0 && strcmp(g_toasts[0].desc, "50000/100000 C (50%)") == 0,
              "credit progress toast format for 100k");
        check(strcmp(g_toasts[1].title, "Corporate Favorite") == 0 && strcmp(g_toasts[1].desc, "50000/500000 C (10%)") == 0,
              "credit progress toast format for 500k");
        /* Dip and return to same bucket must NOT re-emit */
        reset_toasts();
        Host_AchCheckNest(10000, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
        check(g_toast_count == 0, "no toast on credit dip");
        reset_toasts();
        Host_AchCheckNest(55000, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
        check(g_toast_count == 0, "no duplicate toast within same 10% bucket after dip");
        /* 100k unlocks Mercenary Payday, bumps Corporate Favorite to 20%, and Self Made to 10% */
        reset_toasts();
        Host_AchCheckNest(100000, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
        check(g_toast_count == 3, "100k credits emits 1 unlock + 2 progress toasts");
        check(strcmp(g_toasts[0].title, "Mercenary Payday") == 0, "100k unlocks Mercenary Payday");
        check(strcmp(g_toasts[1].title, "Corporate Favorite") == 0 &&
              strcmp(g_toasts[1].desc, "100000/500000 C (20%)") == 0,
              "100k emits Corporate Favorite 20% progress");
        check(strcmp(g_toasts[2].title, "Self Made") == 0 &&
              strcmp(g_toasts[2].desc, "100000/1000000 C (10%)") == 0,
              "100k emits Self Made 10% progress");
        {
            int unlocked = 0;
            Host_AchInfo(27, NULL, NULL, &unlocked);
            check(unlocked == 0, "Self Made stays locked at 100k");
            reset_toasts();
            Host_AchCheckNest(1000000, 20, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0);
            check(g_toast_count == 2 &&
                  strcmp(g_toasts[0].title, "Corporate Favorite") == 0 &&
                  strcmp(g_toasts[1].title, "Self Made") == 0 &&
                  strcmp(g_toasts[1].desc, "Become a millionaire") == 0,
                  "1M credits unlocks Corporate Favorite and Self Made");
            Host_AchInfo(27, NULL, NULL, &unlocked);
            check(unlocked == 1, "Self Made unlocked at 1M credits");
            Host_AchClearSlot();
            Host_AchBindRun(run_cr);
            Host_AchInfo(27, NULL, NULL, &unlocked);
            check(unlocked == 1, "Self Made persists across save/reload");
        }
    }

    Host_SaveRefresh();
}

static int count_substr(const char *hay, const char *needle) {
    int count = 0;
    size_t nlen = strlen(needle);
    const char *p = hay;
    while ((p = strstr(p, needle)) != NULL) {
        count++;
        p += nlen;
    }
    return count;
}

static void read_text_buf(const char *path, char *out, size_t out_sz) {
    FILE *fp = fopen(path, "r");
    size_t n = 0;
    out[0] = '\0';
    if (!fp) {
        return;
    }
    n = fread(out, 1, out_sz - 1, fp);
    out[n] = '\0';
    fclose(fp);
}

static void test_achievement_preserve_unknown_and_merge(void) {
    uint8_t wbuf[AC_SAVE_PAYLOAD_SIZE];
    char ach_path[1400];
    char text[2048];
    FILE *fp;
    int run_id, unlocked = 0;

    run_id = Host_SaveAllocRun();
    build_test_save(wbuf, "MERGE", 15, 25000, 0xD1);
    check(Host_SaveWriteSlot(run_id, 1, wbuf, AC_SAVE_PAYLOAD_SIZE), "write merge run slot 1");

    Host_SaveAchPath(run_id, ach_path, sizeof(ach_path));
    fp = fopen(ach_path, "w");
    check(fp != NULL, "seed achievements.txt with unknown key");
    if (fp) {
        fprintf(fp, "# seed\nkill_a_pair=1\nfuture_ach_xyz=1\nopt_disable_hp=1\n");
        fclose(fp);
    }

    Host_AchBindRun(run_id);
    check(Host_AchHumanPlusDisabled() == 1, "seeded opt_disable_hp loaded");
    Host_AchSetHumanPlusDisabled(0); /* forces a save */
    Host_AchUnlock(0);               /* forces a second save */

    read_text_buf(ach_path, text, sizeof(text));
    check(strstr(text, "kill_a_pair=1") != NULL, "kill_a_pair=1 preserved after saves");
    check(count_substr(text, "future_ach_xyz=1") == 1, "unknown key preserved exactly once");
    check(strstr(text, "opt_disable_hp=1") == NULL, "managed opt_disable_hp cleared to 0");

    /* Saving an empty in-memory new game over the existing run must union-merge unlocks. */
    Host_AchStartNewGame();
    Host_AchSaveToRun(run_id);
    read_text_buf(ach_path, text, sizeof(text));
    check(count_substr(text, "future_ach_xyz=1") == 1, "unknown key still preserved after save-over");
    Host_AchBindRun(run_id);
    Host_AchInfo(37, NULL, NULL, &unlocked);
    check(unlocked == 1, "Kill a Pair remains unlocked after saving unbound state over run");

    Host_SaveRefresh();
}

int main(void) {
    char tmp_dir[512];
    const char *base = getenv("TEMP");
    if (!base || !base[0]) {
        base = getenv("TMP");
    }
    if (!base || !base[0]) {
        base = "/tmp";
    }
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/ac1_save_test_%llu", base, (unsigned long long)SDL_GetTicksNS());
    rm_tree(tmp_dir);
    SDL_CreateDirectory(tmp_dir);

    Host_CardSetDir(tmp_dir);
    test_multislot_and_delete(tmp_dir);
    test_achievement_isolation();
    test_legacy_migration_no_reimport(tmp_dir);
    test_organic_and_veteran_achievements();
    test_achievement_progress_toasts();
    test_achievement_preserve_unknown_and_merge();

    rm_tree(tmp_dir);

    if (g_fails != 0) {
        fprintf(stderr, "save_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("save_test: PASS\n");
    return 0;
}
