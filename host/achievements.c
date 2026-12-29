#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/achievements.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/cheats.h"
#include "host/host.h"
#include "host/overlay.h"
#include "host/save.h"

typedef struct {
    const char *id;
    const char *title;
    const char *desc;
} AchDef;

enum {
    AC_ACH_RAVEN_CERTIFIED = 0,
    AC_ACH_FIRST_SORTIE,
    AC_ACH_FIVE_WINS,
    AC_ACH_TEN_WINS,
    AC_ACH_TWENTY_FIVE_WINS,
    AC_ACH_ALL_MISSIONS,
    AC_ACH_RANK_TOP10,
    AC_ACH_RANK_TOP5,
    AC_ACH_RANK_1,
    AC_ACH_RANKED_RIVAL,
    AC_ACH_HIDDEN_MOONLIGHT,
    AC_ACH_HIDDEN_HD_X1487,
    AC_ACH_HIDDEN_B_T001,
    AC_ACH_HIDDEN_WM_S60_4,
    AC_ACH_HIDDEN_WR_L24,
    AC_ACH_HIDDEN_WG_FG99,
    AC_ACH_HIDDEN_KARASAWA,
    AC_ACH_HIDDEN_RZT_333,
    AC_ACH_HIDDEN_QX_AF,
    AC_ACH_HIDDEN_WX_S800_GF,
    AC_ACH_HIDDEN_GBG_XR,
    AC_ACH_ALL_HIDDEN,
    AC_ACH_ARMORY_25,
    AC_ACH_ARMORY_75,
    AC_ACH_ARMORY_ALL,
    AC_ACH_CREDITS_100K,
    AC_ACH_CREDITS_500K,
    AC_ACH_CREDITS_1M,
    AC_ACH_IN_THE_RED,
    AC_ACH_HUMAN_PLUS_MAX,
    AC_ACH_UNTOUCHABLE,
    AC_ACH_BLADE_MASTER,
    AC_ACH_FINAL_CLEAR,
    AC_ACH_VS_IDX,
    AC_ACH_STRUGGLER_IDX,
    AC_ACH_ORGANIC_IDX,
    AC_ACH_VETERAN_IDX,
    AC_ACH_KILL_A_PAIR_IDX,
    AC_ACH_WORKER_GENERATORS_IDX,
    AC_ACH_NEW_GAME_PLUS_IDX,
    AC_ACH_CHROME_LACKEY_IDX,
    AC_ACH_MURAKUMO_LACKEY_IDX,
    AC_ACH_FENCE_SITTER_IDX,
    AC_ACH_ALL_IDX,
    AC_ACH_ENUM_COUNT
};

_Static_assert(AC_ACH_ENUM_COUNT == AC_ACH_COUNT, "AC_ACH_COUNT must match achievement enum");

static const AchDef k_ach[AC_ACH_COUNT] = {
    [AC_ACH_RAVEN_CERTIFIED]  = { "raven_certified",  "Raven Certified",    "Clear the Raven Test into the Nest" },
    [AC_ACH_FIRST_SORTIE]     = { "first_sortie",     "First Sortie",       "Complete your first mission" },
    [AC_ACH_FIVE_WINS]        = { "five_wins",        "Contract Regular",   "Complete 5 missions" },
    [AC_ACH_TEN_WINS]         = { "ten_wins",         "Veteran Pilot",      "Complete 10 missions" },
    [AC_ACH_TWENTY_FIVE_WINS] = { "twenty_five_wins", "Ace Raven",          "Complete 25 missions" },
    [AC_ACH_ALL_MISSIONS]     = { "all_missions",     "Full Roster",        "Clear every campaign mission" },
    [AC_ACH_RANK_TOP10]       = { "rank_top10",       "Top Ten",            "Reach Top 10 in Raven rankings" },
    [AC_ACH_RANK_TOP5]        = { "rank_top5",        "Elite Five",         "Reach Top 5 in Raven rankings" },
    [AC_ACH_RANK_1]           = { "rank_1",           "Bird of Prey",       "Claim Rank 1 in Raven rankings" },
    [AC_ACH_RANKED_RIVAL]     = { "ranked_rival",          "Rival Down",         "Defeat a ranked Raven" },
    [AC_ACH_HIDDEN_MOONLIGHT] = { "hidden_ls_99_moonlight","LS-99-MOONLIGHT",    "Found hidden part LS-99-MOONLIGHT" },
    [AC_ACH_HIDDEN_HD_X1487]  = { "hidden_hd_x1487",       "HD-X1487",           "Found hidden part HD-X1487" },
    [AC_ACH_HIDDEN_B_T001]    = { "hidden_b_t001",         "B-T001",             "Found hidden part B-T001" },
    [AC_ACH_HIDDEN_WM_S60_4]  = { "hidden_wm_s60_4",       "WM-S60/4",           "Found hidden part WM-S60/4" },
    [AC_ACH_HIDDEN_WR_L24]    = { "hidden_wr_l24",         "WR-L24",             "Found hidden part WR-L24" },
    [AC_ACH_HIDDEN_WG_FG99]   = { "hidden_wg_fg99",        "WG-FG99",            "Found hidden part WG-FG99" },
    [AC_ACH_HIDDEN_KARASAWA]  = { "hidden_wg_1_karasawa",  "WG-1-KARASAWA",      "Found hidden part WG-1-KARASAWA" },
    [AC_ACH_HIDDEN_RZT_333]   = { "hidden_rzt_333",        "RZT-333",            "Found hidden part RZT-333" },
    [AC_ACH_HIDDEN_QX_AF]     = { "hidden_qx_af",          "QX-AF",              "Found hidden part QX-AF" },
    [AC_ACH_HIDDEN_WX_S800_GF]= { "hidden_wx_s800_gf",     "WX-S800-GF",         "Found hidden part WX-S800-GF" },
    [AC_ACH_HIDDEN_GBG_XR]    = { "hidden_gbg_xr",         "GBG-XR",             "Found hidden part GBG-XR" },
    [AC_ACH_ALL_HIDDEN]       = { "all_hidden",            "Relic Hunter",       "Acquire all 11 hidden parts" },
    [AC_ACH_ARMORY_25]        = { "armory_25",        "Hangar Expansion",   "Own 25 AC parts" },
    [AC_ACH_ARMORY_75]        = { "armory_75",        "Quartermaster",      "Own 75 AC parts" },
    [AC_ACH_ARMORY_ALL]       = { "armory_all",       "Full Armory",        "Own all 138 AC parts" },
    [AC_ACH_CREDITS_100K]     = { "credits_100k",     "Mercenary Payday",   "Hold 100,000 C or more" },
    [AC_ACH_CREDITS_500K]     = { "credits_500k",     "Corporate Favorite", "Hold 500,000 C or more" },
    [AC_ACH_CREDITS_1M]       = { "credits_1m",       "Self Made",          "Become a millionaire" },
    [AC_ACH_IN_THE_RED]       = { "in_the_red",       "Drowning in Debt",   "Drop to -50,000 C or lower" },
    [AC_ACH_HUMAN_PLUS_MAX]   = { "human_plus_max",   "Borged Up",          "Reach max Human Plus (level 6)" },
    [AC_ACH_UNTOUCHABLE]      = { "untouchable",      "Untouchable",        "Clear a mission with 95%+ AP" },
    [AC_ACH_BLADE_MASTER]     = { "blade_master",     "Blade Master",       "Clear a mission using 0 ammo" },
    [AC_ACH_FINAL_CLEAR]      = { "final_clear",      "Nine-Ball Down",     "Clear the final campaign mission" },
    [AC_ACH_VS_IDX]           = { "vs_contender",     "Arena Contender",    "Start a Split-Screen or LAN VS" },
    [AC_ACH_STRUGGLER_IDX]    = { "struggler",        "Struggler",          "All missions with H+ off (1 run)" },
    [AC_ACH_ORGANIC_IDX]      = { "organic",          "Organic",            "Finish the playthrough without H+" },
    [AC_ACH_VETERAN_IDX]      = { "veteran",          "Veteran Raven",      "Finish on Original, no rebinds" },
    [AC_ACH_KILL_A_PAIR_IDX]       = { "kill_a_pair",       "Kill a Pair",             "Kill all Nine-Balls in the finale" },
    [AC_ACH_WORKER_GENERATORS_IDX] = { "worker_generators", "Accidentally on Purpose", "Destroyed every generator in \"Worker Robot Removal\"" },
    [AC_ACH_NEW_GAME_PLUS_IDX]     = { "new_game_plus",     "New Game Plus",           "Human Plus in the post game" },
    [AC_ACH_CHROME_LACKEY_IDX]     = { "chrome_lackey",     "Chrome Lackey",           "Lock into the Chrome route" },
    [AC_ACH_MURAKUMO_LACKEY_IDX]   = { "murakumo_lackey",   "Murakumo Lackey",         "Lock into the Murakumo route" },
    [AC_ACH_FENCE_SITTER_IDX]      = { "fence_sitter",      "Fence Sitter",            "Reach the route split neutral" },
    [AC_ACH_ALL_IDX]               = { "core_pride",        "Core Pride",              "Unlock all other achievements" },
};

enum {
    ACH_SLOT_NONE = 0,
    ACH_SLOT_UNSAVED = 1,
    ACH_SLOT_BOUND = 2,
};

static uint8_t g_unlocked[AC_ACH_COUNT];
static uint8_t g_opt_disable_hp;
static uint64_t g_struggler_mask;
static uint8_t g_struggler_tainted;
static uint64_t g_saved_struggler_mask;
static uint8_t g_saved_struggler_tainted;
static uint8_t g_veteran_eligible;
static uint8_t g_veteran_tainted;
static uint8_t g_saved_veteran_eligible;
static uint8_t g_saved_veteran_tainted;
static uint8_t g_mission_hp_clean;
static uint8_t g_prog_seeded;
static uint8_t g_prog_bucket[AC_ACH_COUNT];
static int g_slot_mode = ACH_SLOT_NONE;
static int g_run_id = 0;
static int g_slot_port = 0;
static char g_slot_letter = '\0';
static char g_slot_label[16] = "None";

static void ach_dir(char *out, size_t out_sz) {
    const char *dir = Host_CardGetDir();
    snprintf(out, out_sz, "%sachievements/", dir ? dir : "");
    SDL_CreateDirectory(out);
}

static void ach_slot_path(int slot, char letter, char *out, size_t out_sz) {
    char dir[1100];
    ach_dir(dir, sizeof(dir));
    snprintf(out, out_sz, "%sslot%d_BASCUS-94182%c.txt", dir, slot, letter);
}

static void ach_global_path(char *out, size_t out_sz) {
    char dir[1100];
    ach_dir(dir, sizeof(dir));
    snprintf(out, out_sz, "%sglobal.txt", dir);
}

static void load_ach_file(const char *path, int vs_only) {
    char line[128];
    FILE *fp;
    int i;

    fp = fopen(path, "r");
    if (!fp) {
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        char *eq;
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) {
            line[--n] = '\0';
        }
        if (!line[0] || line[0] == '#') {
            continue;
        }
        eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        if (!vs_only) {
            if (strcmp(line, "opt_disable_hp") == 0) {
                g_opt_disable_hp = (eq[1] == '1') ? 1 : 0;
                continue;
            }
            if (strcmp(line, "struggler_mask") == 0) {
                g_struggler_mask = (uint64_t)strtoull(eq + 1, NULL, 16);
                g_saved_struggler_mask = g_struggler_mask;
                continue;
            }
            if (strcmp(line, "struggler_tainted") == 0) {
                g_struggler_tainted = (eq[1] == '1') ? 1 : 0;
                g_saved_struggler_tainted = g_struggler_tainted;
                continue;
            }
            if (strcmp(line, "veteran_eligible") == 0) {
                g_veteran_eligible = (eq[1] == '1') ? 1 : 0;
                g_saved_veteran_eligible = g_veteran_eligible;
                continue;
            }
            if (strcmp(line, "veteran_tainted") == 0) {
                g_veteran_tainted = (eq[1] == '1') ? 1 : 0;
                g_saved_veteran_tainted = g_veteran_tainted;
                continue;
            }
        }
        if (eq[1] != '1') {
            continue;
        }
        if (vs_only) {
            if (strcmp(line, k_ach[AC_ACH_VS_IDX].id) == 0) {
                g_unlocked[AC_ACH_VS_IDX] = 1;
            }
            continue;
        }
        for (i = 0; i < AC_ACH_COUNT; i++) {
            if (strcmp(line, k_ach[i].id) == 0) {
                g_unlocked[i] = 1;
                break;
            }
        }
    }
    fclose(fp);
}

typedef struct {
    char *key;
    char *val;
} AchUnknownKv;

static int is_managed_state_key(const char *key) {
    return strcmp(key, "opt_disable_hp") == 0 ||
           strcmp(key, "struggler_mask") == 0 ||
           strcmp(key, "struggler_tainted") == 0 ||
           strcmp(key, "veteran_eligible") == 0 ||
           strcmp(key, "veteran_tainted") == 0;
}

static char *ach_dup_str(const char *s) {
    size_t len = strlen(s);
    char *out = (char *)malloc(len + 1);
    if (out) {
        memcpy(out, s, len + 1);
    }
    return out;
}

static void free_unknown_kvs(AchUnknownKv *kvs, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) {
        free(kvs[i].key);
        free(kvs[i].val);
    }
    free(kvs);
}

static void upsert_unknown_kv(AchUnknownKv **kvs, size_t *count, size_t *cap,
                              const char *key, const char *val) {
    size_t i;
    for (i = 0; i < *count; i++) {
        if (strcmp((*kvs)[i].key, key) == 0) {
            char *nv = ach_dup_str(val);
            if (nv) {
                free((*kvs)[i].val);
                (*kvs)[i].val = nv;
            }
            return;
        }
    }
    if (*count >= *cap) {
        size_t ncap = (*cap > 0) ? (*cap * 2) : 16;
        AchUnknownKv *np = (AchUnknownKv *)realloc(*kvs, ncap * sizeof(*np));
        if (!np) {
            return;
        }
        *kvs = np;
        *cap = ncap;
    }
    (*kvs)[*count].key = ach_dup_str(key);
    (*kvs)[*count].val = ach_dup_str(val);
    if ((*kvs)[*count].key && (*kvs)[*count].val) {
        (*count)++;
    } else {
        free((*kvs)[*count].key);
        free((*kvs)[*count].val);
    }
}

static void save_ach_file(const char *path, int vs_only) {
    uint8_t merged[AC_ACH_COUNT];
    AchUnknownKv *unknowns = NULL;
    size_t unk_count = 0, unk_cap = 0;
    char tmp_path[1500];
    FILE *fp;
    int i;
    size_t u;
    int write_ok = 1;

    memcpy(merged, g_unlocked, sizeof(merged));

    /* Union-merge already-unlocked achievements and preserve unknown keys on disk. */
    fp = fopen(path, "r");
    if (fp) {
        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            char *eq;
            size_t n = strlen(line);
            int matched = 0;
            while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) {
                line[--n] = '\0';
            }
            if (!line[0] || line[0] == '#') {
                continue;
            }
            eq = strchr(line, '=');
            if (!eq) {
                continue;
            }
            *eq++ = '\0';
            if (vs_only) {
                if (strcmp(line, k_ach[AC_ACH_VS_IDX].id) == 0) {
                    if (eq[0] == '1') {
                        merged[AC_ACH_VS_IDX] = 1;
                        g_unlocked[AC_ACH_VS_IDX] = 1;
                    }
                    matched = 1;
                }
            } else {
                if (is_managed_state_key(line)) {
                    continue;
                }
                for (i = 0; i < AC_ACH_COUNT; i++) {
                    if (strcmp(line, k_ach[i].id) == 0) {
                        if (eq[0] == '1') {
                            merged[i] = 1;
                            g_unlocked[i] = 1;
                        }
                        matched = 1;
                        break;
                    }
                }
            }
            if (!matched) {
                upsert_unknown_kv(&unknowns, &unk_count, &unk_cap, line, eq);
            }
        }
        fclose(fp);
    }

    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) >= (int)sizeof(tmp_path)) {
        free_unknown_kvs(unknowns, unk_count);
        return;
    }

    fp = fopen(tmp_path, "w");
    if (!fp) {
        free_unknown_kvs(unknowns, unk_count);
        return;
    }
    if (fprintf(fp, "# Armored Core PC offline achievements\n") < 0) {
        write_ok = 0;
    }
    if (vs_only) {
        if (merged[AC_ACH_VS_IDX]) {
            if (fprintf(fp, "%s=1\n", k_ach[AC_ACH_VS_IDX].id) < 0) {
                write_ok = 0;
            }
        }
    } else {
        for (i = 0; i < AC_ACH_COUNT; i++) {
            if (merged[i]) {
                if (fprintf(fp, "%s=1\n", k_ach[i].id) < 0) {
                    write_ok = 0;
                }
            }
        }
        if (g_opt_disable_hp && fprintf(fp, "opt_disable_hp=1\n") < 0) {
            write_ok = 0;
        }
        if (g_saved_struggler_mask &&
            fprintf(fp, "struggler_mask=%llx\n", (unsigned long long)g_saved_struggler_mask) < 0) {
            write_ok = 0;
        }
        if (g_saved_struggler_tainted && fprintf(fp, "struggler_tainted=1\n") < 0) {
            write_ok = 0;
        }
        if (g_saved_veteran_eligible && fprintf(fp, "veteran_eligible=1\n") < 0) {
            write_ok = 0;
        }
        if (g_saved_veteran_tainted && fprintf(fp, "veteran_tainted=1\n") < 0) {
            write_ok = 0;
        }
    }
    for (u = 0; u < unk_count; u++) {
        if (fprintf(fp, "%s=%s\n", unknowns[u].key, unknowns[u].val) < 0) {
            write_ok = 0;
        }
    }
    if (fflush(fp) != 0) {
        write_ok = 0;
    }
    if (fclose(fp) != 0) {
        write_ok = 0;
    }
    if (!write_ok || !SDL_RenamePath(tmp_path, path)) {
        remove(tmp_path);
    }
    free_unknown_kvs(unknowns, unk_count);
}

static void merge_global_vs(void) {
    char path[1200];
    ach_global_path(path, sizeof(path));
    load_ach_file(path, 1);
}

static int valid_slot_id(int slot, char letter) {
    return (slot == 0 || slot == 1) && (letter >= 'A' && letter <= 'O');
}

static void clear_per_save_state(void) {
    g_opt_disable_hp = 0;
    g_struggler_mask = 0;
    g_struggler_tainted = 0;
    g_saved_struggler_mask = 0;
    g_saved_struggler_tainted = 0;
    g_veteran_eligible = 0;
    g_veteran_tainted = 0;
    g_saved_veteran_eligible = 0;
    g_saved_veteran_tainted = 0;
    g_mission_hp_clean = 0;
    g_prog_seeded = 0;
    memset(g_prog_bucket, 0, sizeof(g_prog_bucket));
}

static int is_campaign_mission_id(int id) {
    return id >= 1 && id < 0x33 && id != 0x10 && id != 0x1D && id != 0x27;
}

void Host_AchClearSlot(void) {
    memset(g_unlocked, 0, sizeof(g_unlocked));
    clear_per_save_state();
    g_slot_mode = ACH_SLOT_NONE;
    g_run_id = 0;
    g_slot_port = 0;
    g_slot_letter = '\0';
    snprintf(g_slot_label, sizeof(g_slot_label), "None");
    merge_global_vs();
}

void Host_AchStartNewGame(void) {
    memset(g_unlocked, 0, sizeof(g_unlocked));
    clear_per_save_state();
    g_slot_mode = ACH_SLOT_UNSAVED;
    g_run_id = 0;
    g_slot_port = 0;
    g_slot_letter = '\0';
    snprintf(g_slot_label, sizeof(g_slot_label), "New");
    merge_global_vs();
}

void Host_AchBindRun(int run_id) {
    char path[1400];
    if (run_id <= 0) {
        return;
    }
    memset(g_unlocked, 0, sizeof(g_unlocked));
    clear_per_save_state();
    g_slot_mode = ACH_SLOT_BOUND;
    g_run_id = run_id;
    g_slot_port = 0;
    g_slot_letter = '\0';
    snprintf(g_slot_label, sizeof(g_slot_label), "Run %02d", run_id);
    Host_SaveAchPath(run_id, path, sizeof(path));
    load_ach_file(path, 0);
    merge_global_vs();
    printf("[ach] active playthrough: %s (%d/%d, %d%%)\n",
           g_slot_label, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
}

void Host_AchSaveToRun(int run_id) {
    if (run_id <= 0) {
        return;
    }
    g_slot_mode = ACH_SLOT_BOUND;
    g_run_id = run_id;
    g_slot_port = 0;
    g_slot_letter = '\0';
    g_saved_struggler_mask = g_struggler_mask;
    g_saved_struggler_tainted = g_struggler_tainted;
    g_saved_veteran_eligible = g_veteran_eligible;
    g_saved_veteran_tainted = g_veteran_tainted;
    snprintf(g_slot_label, sizeof(g_slot_label), "Run %02d", run_id);
    Host_AchSave();
    printf("[ach] saved playthrough: %s (%d/%d, %d%%)\n",
           g_slot_label, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
}

void Host_AchDetachRun(void) {
    g_slot_mode = ACH_SLOT_UNSAVED;
    g_run_id = 0;
    g_slot_port = 0;
    g_slot_letter = '\0';
    snprintf(g_slot_label, sizeof(g_slot_label), "New");
}

int Host_AchGetBoundRun(int *run_id_out) {
    if (g_slot_mode != ACH_SLOT_BOUND || g_run_id <= 0) {
        return 0;
    }
    if (run_id_out) *run_id_out = g_run_id;
    return 1;
}

void Host_AchBindSlot(int slot, char letter) {
    char path[1200];
    if (!valid_slot_id(slot, letter)) {
        return;
    }
    memset(g_unlocked, 0, sizeof(g_unlocked));
    clear_per_save_state();
    g_slot_mode = ACH_SLOT_BOUND;
    g_run_id = 0;
    g_slot_port = slot;
    g_slot_letter = letter;
    snprintf(g_slot_label, sizeof(g_slot_label), "S%d-%c", slot + 1, letter);
    ach_slot_path(slot, letter, path, sizeof(path));
    load_ach_file(path, 0);
    merge_global_vs();
    printf("[ach] active slot: %s (%d/%d, %d%%)\n",
           g_slot_label, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
}

void Host_AchSaveToSlot(int slot, char letter) {
    if (!valid_slot_id(slot, letter)) {
        return;
    }
    g_slot_mode = ACH_SLOT_BOUND;
    g_run_id = 0;
    g_slot_port = slot;
    g_slot_letter = letter;
    g_saved_struggler_mask = g_struggler_mask;
    g_saved_struggler_tainted = g_struggler_tainted;
    g_saved_veteran_eligible = g_veteran_eligible;
    g_saved_veteran_tainted = g_veteran_tainted;
    snprintf(g_slot_label, sizeof(g_slot_label), "S%d-%c", slot + 1, letter);
    Host_AchSave();
    printf("[ach] saved slot: %s (%d/%d, %d%%)\n",
           g_slot_label, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
}

int Host_AchHasActiveSave(void) {
    return g_slot_mode != ACH_SLOT_NONE;
}

int Host_AchGetBoundSlot(int *slot_out, char *letter_out) {
    if (g_slot_mode != ACH_SLOT_BOUND || !valid_slot_id(g_slot_port, g_slot_letter)) {
        return 0;
    }
    if (slot_out) *slot_out = g_slot_port;
    if (letter_out) *letter_out = g_slot_letter;
    return 1;
}

int Host_AchHumanPlusDisabled(void) {
    return (g_slot_mode != ACH_SLOT_NONE && g_opt_disable_hp) ? 1 : 0;
}

void Host_AchSetHumanPlusDisabled(int disabled) {
    if (g_slot_mode == ACH_SLOT_NONE) {
        return;
    }
    g_opt_disable_hp = disabled ? 1 : 0;
    if (g_slot_mode == ACH_SLOT_BOUND) {
        Host_AchSave();
    }
}

void Host_AchOnMissionStart(int human_plus, int hp_disabled) {
    g_mission_hp_clean = (human_plus >= 1 && hp_disabled) ? 1 : 0;
    g_prog_bucket[AC_ACH_WORKER_GENERATORS_IDX] = 0;
}

void Host_AchOnCampaignMissionClear(int mission_id, int human_plus) {
    if (!is_campaign_mission_id(mission_id)) {
        g_mission_hp_clean = 0;
        return;
    }
    if (g_mission_hp_clean && human_plus >= 1 && !Host_CheatsUsedSession()) {
        if (mission_id == 0x30 || mission_id == 0x31) {
            g_struggler_mask |= (1ULL << 0x30) | (1ULL << 0x31);
        } else {
            g_struggler_mask |= (1ULL << (unsigned)mission_id);
        }
    } else {
        g_struggler_tainted = 1;
    }
    g_mission_hp_clean = 0;
}

void Host_AchOnNewGamePreset(int is_original) {
    if (g_slot_mode == ACH_SLOT_NONE) {
        return;
    }
    g_veteran_eligible = is_original ? 1 : 0;
    g_veteran_tainted = 0;
    g_saved_veteran_eligible = g_veteran_eligible;
    g_saved_veteran_tainted = 0;
}

void Host_AchOnControlsChanged(void) {
    if (g_slot_mode == ACH_SLOT_NONE || !g_veteran_eligible || g_veteran_tainted) {
        return;
    }
    g_veteran_tainted = 1;
    g_saved_veteran_tainted = 1;
    if (g_slot_mode == ACH_SLOT_BOUND) {
        Host_AchSave();
    }
}

const char *Host_AchSlotLabel(void) {
    return g_slot_label[0] ? g_slot_label : "None";
}

void Host_AchLoad(void) {
    Host_AchClearSlot();
}

void Host_AchSave(void) {
    char path[1400];
    if (g_slot_mode != ACH_SLOT_BOUND) {
        return;
    }
    if (g_run_id > 0) {
        Host_SaveAchPath(g_run_id, path, sizeof(path));
        save_ach_file(path, 0);
        return;
    }
    if (!valid_slot_id(g_slot_port, g_slot_letter)) {
        return;
    }
    ach_slot_path(g_slot_port, g_slot_letter, path, sizeof(path));
    save_ach_file(path, 0);
}

int Host_AchCount(void) {
    return AC_ACH_COUNT;
}

int Host_AchUnlockedCount(void) {
    int i, n = 0;
    for (i = 0; i < AC_ACH_COUNT; i++) {
        if (g_unlocked[i]) {
            n++;
        }
    }
    return n;
}

int Host_AchPercent(void) {
    return (Host_AchUnlockedCount() * 100) / AC_ACH_COUNT;
}

int Host_AchInfo(int idx, const char **title, const char **desc, int *unlocked) {
    if (idx < 0 || idx >= AC_ACH_COUNT) {
        return 0;
    }
    if (title) *title = k_ach[idx].title;
    if (desc) *desc = k_ach[idx].desc;
    if (unlocked) *unlocked = g_unlocked[idx] ? 1 : 0;
    return 1;
}

int Host_IsObtainablePart(int idx) {
    if (idx < 0 || idx >= AC_PART_SLOT_COUNT) {
        return 0;
    }
    switch (idx) {
    /* Eight DUMMY leg slots and the NO WEAPON right-arm slot. */
    case 0x24:
    case 0x26:
    case 0x29:
    case 0x2C:
    case 0x31:
    case 0x35:
    case 0x36:
    case 0x3A:
    case 0x7F:
        return 0;
    default:
        return 1;
    }
}

static int ach_try_unlock_quiet(int idx) {
    if (idx < 0 || idx >= AC_ACH_COUNT || g_unlocked[idx]) {
        return 0;
    }
    if (Host_CheatsUsedSession()) {
        return 0;
    }
    g_unlocked[idx] = 1;
    printf("[ach] unlocked: %s (%d/%d, %d%%)\n",
           k_ach[idx].title, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
    return 1;
}

static int ach_all_others_unlocked(void) {
    int i;
    for (i = 0; i < AC_ACH_COUNT; i++) {
        if (i != AC_ACH_ALL_IDX && !g_unlocked[i]) {
            return 0;
        }
    }
    return 1;
}

static int popcount32(uint32_t x) {
    int n = 0;
    while (x) {
        x &= (x - 1u);
        n++;
    }
    return n;
}

static int popcount64(uint64_t x) {
    int n = 0;
    while (x) {
        x &= (x - 1ULL);
        n++;
    }
    return n;
}

static int ach_emit_unlock_toasts(const int *idxs, int count) {
    int i;
    if (count <= 0) {
        return 0;
    }
    if (count <= 3) {
        for (i = 0; i < count; i++) {
            Host_OverlayToast(k_ach[idxs[i]].title, k_ach[idxs[i]].desc);
        }
        return count;
    }
    Host_OverlayToast(k_ach[idxs[0]].title, k_ach[idxs[0]].desc);
    Host_OverlayToast(k_ach[idxs[1]].title, k_ach[idxs[1]].desc);
    {
        char title[48];
        char desc[64];
        snprintf(title, sizeof(title), "+%d More Unlocked", count - 2);
        snprintf(desc, sizeof(desc), "%d/%d (%d%%)",
                 Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
        Host_OverlayToast(title, desc);
    }
    return 3;
}

void Host_AchUnlock(int idx) {
    int idxs[2];
    int n = 0;
    if (!ach_try_unlock_quiet(idx)) {
        return;
    }
    idxs[n++] = idx;
    if (idx != AC_ACH_ALL_IDX && ach_all_others_unlocked() && ach_try_unlock_quiet(AC_ACH_ALL_IDX)) {
        idxs[n++] = AC_ACH_ALL_IDX;
    }
    Host_AchSave();
    ach_emit_unlock_toasts(idxs, n);
    Host_AudioPlayChime();
}

void Host_AchOnHumanPlusReset(int is_original, int is_post_game) {
    int idxs[3];
    int n = 0;
    g_struggler_mask = 0;
    g_struggler_tainted = 0;
    g_saved_struggler_mask = 0;
    g_saved_struggler_tainted = 0;
    g_mission_hp_clean = 0;
    g_veteran_eligible = is_original ? 1 : 0;
    g_veteran_tainted = 0;
    g_saved_veteran_eligible = g_veteran_eligible;
    g_saved_veteran_tainted = 0;
    if (ach_try_unlock_quiet(AC_ACH_IN_THE_RED)) {
        idxs[n++] = AC_ACH_IN_THE_RED;
    }
    if (is_post_game && ach_try_unlock_quiet(AC_ACH_NEW_GAME_PLUS_IDX)) {
        idxs[n++] = AC_ACH_NEW_GAME_PLUS_IDX;
    }
    if (n > 0) {
        if (ach_all_others_unlocked() && ach_try_unlock_quiet(AC_ACH_ALL_IDX)) {
            idxs[n++] = AC_ACH_ALL_IDX;
        }
        Host_AchSave();
        ach_emit_unlock_toasts(idxs, n);
        Host_AudioPlayChime();
    }
}

void Host_AchCheckNest(int32_t credits, uint8_t rank, uint16_t wins,
                       int rivals_defeated, uint32_t hidden_mask, int parts_owned,
                       int all_missions, int final_cleared, int human_plus,
                       int in_nest, uint64_t cleared_mask, int route_lock) {
    int unlocked_idxs[AC_ACH_COUNT];
    int count = 0;
    int emitted = 0;
    int hidden_parts;
    int i;

    hidden_mask &= ((1u << AC_HIDDEN_PART_COUNT) - 1u);
    hidden_parts = popcount32(hidden_mask);

    if ((cleared_mask & ~g_struggler_mask) != 0) {
        g_struggler_tainted = 1;
    }
    g_struggler_mask &= cleared_mask;

#define CHECK_ACH(cond, idx) do { \
    if ((cond) && ach_try_unlock_quiet(idx)) { \
        if (count < AC_ACH_COUNT) unlocked_idxs[count++] = (idx); \
    } \
} while (0)

    CHECK_ACH(in_nest, AC_ACH_RAVEN_CERTIFIED);
    CHECK_ACH(wins >= 1, AC_ACH_FIRST_SORTIE);
    CHECK_ACH(wins >= 5, AC_ACH_FIVE_WINS);
    CHECK_ACH(wins >= 10, AC_ACH_TEN_WINS);
    CHECK_ACH(wins >= 25, AC_ACH_TWENTY_FIVE_WINS);
    CHECK_ACH(all_missions, AC_ACH_ALL_MISSIONS);
    CHECK_ACH(rank > 0 && rank <= 10, AC_ACH_RANK_TOP10);
    CHECK_ACH(rank > 0 && rank <= 5, AC_ACH_RANK_TOP5);
    CHECK_ACH(rank == 1, AC_ACH_RANK_1);
    CHECK_ACH(rivals_defeated >= 1, AC_ACH_RANKED_RIVAL);
    for (i = 0; i < AC_HIDDEN_PART_COUNT; i++) {
        CHECK_ACH((hidden_mask & (1u << (unsigned)i)) != 0, AC_ACH_HIDDEN_MOONLIGHT + i);
    }
    CHECK_ACH(hidden_parts >= AC_HIDDEN_PART_COUNT, AC_ACH_ALL_HIDDEN);
    CHECK_ACH(parts_owned >= 25, AC_ACH_ARMORY_25);
    CHECK_ACH(parts_owned >= 75, AC_ACH_ARMORY_75);
    CHECK_ACH(parts_owned >= AC_OBTAINABLE_PARTS, AC_ACH_ARMORY_ALL);
    CHECK_ACH(credits >= 100000, AC_ACH_CREDITS_100K);
    CHECK_ACH(credits >= 500000, AC_ACH_CREDITS_500K);
    CHECK_ACH(credits >= 1000000, AC_ACH_CREDITS_1M);
    CHECK_ACH(credits <= -50000, AC_ACH_IN_THE_RED);
    CHECK_ACH(human_plus >= 6, AC_ACH_HUMAN_PLUS_MAX);
    CHECK_ACH(final_cleared, AC_ACH_FINAL_CLEAR);
    CHECK_ACH(!g_struggler_tainted && human_plus >= 1 && all_missions &&
              cleared_mask != 0 && cleared_mask == g_struggler_mask,
              AC_ACH_STRUGGLER_IDX);
    CHECK_ACH(final_cleared && human_plus == 0, AC_ACH_ORGANIC_IDX);
    CHECK_ACH(final_cleared && g_veteran_eligible && !g_veteran_tainted, AC_ACH_VETERAN_IDX);
    CHECK_ACH(route_lock == -1, AC_ACH_CHROME_LACKEY_IDX);
    CHECK_ACH(route_lock == 1, AC_ACH_MURAKUMO_LACKEY_IDX);
    CHECK_ACH(route_lock == 2, AC_ACH_FENCE_SITTER_IDX);
    CHECK_ACH(ach_all_others_unlocked(), AC_ACH_ALL_IDX);

#undef CHECK_ACH

    if (count > 0) {
        Host_AchSave();
        Host_AudioPlayChime();
        emitted = ach_emit_unlock_toasts(unlocked_idxs, count);
    }

    {
        struct {
            int idx;
            int cur;
            int target;
            int is_credits;
        } prog[] = {
            { AC_ACH_FIVE_WINS,        (int)wins,                                                              5,                         0 },
            { AC_ACH_TEN_WINS,         (int)wins,                                                              10,                        0 },
            { AC_ACH_TWENTY_FIVE_WINS, (int)wins,                                                              25,                        0 },
            { AC_ACH_ALL_MISSIONS,     popcount64(cleared_mask),                                               AC_CAMPAIGN_MISSION_COUNT, 0 },
            { AC_ACH_ALL_HIDDEN,       hidden_parts,                                                           AC_HIDDEN_PART_COUNT,      0 },
            { AC_ACH_ARMORY_25,        parts_owned,                                                            25,                        0 },
            { AC_ACH_ARMORY_75,        parts_owned,                                                            75,                        0 },
            { AC_ACH_ARMORY_ALL,       parts_owned,                                                            AC_OBTAINABLE_PARTS,       0 },
            { AC_ACH_CREDITS_100K,     credits > 0 ? (int)credits : 0,                                         100000,                    1 },
            { AC_ACH_CREDITS_500K,     credits > 0 ? (int)credits : 0,                                         500000,                    1 },
            { AC_ACH_CREDITS_1M,       credits > 0 ? (int)credits : 0,                                         1000000,                   1 },
            { AC_ACH_HUMAN_PLUS_MAX,   human_plus > 0 ? human_plus : 0,                                        6,                         0 },
            { AC_ACH_STRUGGLER_IDX,    (!g_struggler_tainted && human_plus >= 1) ? popcount64(g_struggler_mask) : 0, AC_CAMPAIGN_MISSION_COUNT, 0 },
        };
        int nprog = (int)(sizeof(prog) / sizeof(prog[0]));
        for (i = 0; i < nprog; i++) {
            int idx = prog[i].idx;
            int cur = prog[i].cur;
            int target = prog[i].target;
            int pct, bucket;
            if (cur < 0) cur = 0;
            if (cur > target) cur = target;
            pct = (int)(((int64_t)cur * 100) / target);
            bucket = pct / 10;
            if (g_unlocked[idx]) {
                g_prog_bucket[idx] = 10;
                continue;
            }
            if (!g_prog_seeded) {
                g_prog_bucket[idx] = (uint8_t)bucket;
                continue;
            }
            if (bucket > g_prog_bucket[idx]) {
                g_prog_bucket[idx] = (uint8_t)bucket;
                if (!Host_CheatsUsedSession() && bucket >= 1 && bucket <= 9 && emitted < 3) {
                    char desc[64];
                    if (prog[i].is_credits) {
                        snprintf(desc, sizeof(desc), "%d/%d C (%d%%)", cur, target, pct);
                    } else {
                        snprintf(desc, sizeof(desc), "%d/%d (%d%%)", cur, target, pct);
                    }
                    Host_OverlayToast(k_ach[idx].title, desc);
                    emitted++;
                }
            }
        }
        g_prog_seeded = 1;
    }
}

void Host_AchOnMissionWin(int mission_id, int hp, int max_hp, int ammo_spent, int human_plus) {
    int unlocked_idxs[AC_ACH_COUNT];
    int count = 0;

#define CHECK_ACH(cond, idx) do { \
    if ((cond) && ach_try_unlock_quiet(idx)) { \
        if (count < AC_ACH_COUNT) unlocked_idxs[count++] = (idx); \
    } \
} while (0)

    CHECK_ACH(1, AC_ACH_FIRST_SORTIE);
    CHECK_ACH(max_hp > 0 && hp * 100 >= max_hp * 95, AC_ACH_UNTOUCHABLE);
    CHECK_ACH(ammo_spent == 0, AC_ACH_BLADE_MASTER);
    if (mission_id == 0x30 || mission_id == 0x31) {
        CHECK_ACH(1, AC_ACH_FINAL_CLEAR);
        CHECK_ACH(human_plus == 0, AC_ACH_ORGANIC_IDX);
        CHECK_ACH(g_veteran_eligible && !g_veteran_tainted, AC_ACH_VETERAN_IDX);
    }
    CHECK_ACH(ach_all_others_unlocked(), AC_ACH_ALL_IDX);

#undef CHECK_ACH

    if (count > 0) {
        Host_AchSave();
        Host_AudioPlayChime();
        ach_emit_unlock_toasts(unlocked_idxs, count);
    }
}

void Host_AchOnVsStart(void) {
    char path[1200];
    int idxs[2];
    int n = 0;
    if (!ach_try_unlock_quiet(AC_ACH_VS_IDX)) {
        return;
    }
    idxs[n++] = AC_ACH_VS_IDX;
    if (ach_all_others_unlocked() && ach_try_unlock_quiet(AC_ACH_ALL_IDX)) {
        idxs[n++] = AC_ACH_ALL_IDX;
    }
    ach_global_path(path, sizeof(path));
    save_ach_file(path, 1);
    if (g_slot_mode == ACH_SLOT_BOUND) {
        Host_AchSave();
    }
    ach_emit_unlock_toasts(idxs, n);
    Host_AudioPlayChime();
}

void Host_AchOnAllNineBallsKilled(void) {
    Host_AchUnlock(AC_ACH_KILL_A_PAIR_IDX);
}

void Host_AchOnWorkerGeneratorProgress(int destroyed, int total) {
    int pct, bucket;
    if (total <= 0 || destroyed <= 0) {
        return;
    }
    if (destroyed >= total) {
        Host_AchUnlock(AC_ACH_WORKER_GENERATORS_IDX);
        return;
    }
    if (g_unlocked[AC_ACH_WORKER_GENERATORS_IDX] || Host_CheatsUsedSession()) {
        return;
    }
    pct = (int)(((int64_t)destroyed * 100) / total);
    bucket = pct / 10;
    if (bucket > g_prog_bucket[AC_ACH_WORKER_GENERATORS_IDX]) {
        g_prog_bucket[AC_ACH_WORKER_GENERATORS_IDX] = (uint8_t)bucket;
        if (bucket >= 1 && bucket <= 9) {
            char desc[64];
            snprintf(desc, sizeof(desc), "%d/%d (%d%%)", destroyed, total, pct);
            Host_OverlayToast(k_ach[AC_ACH_WORKER_GENERATORS_IDX].title, desc);
        }
    }
}
