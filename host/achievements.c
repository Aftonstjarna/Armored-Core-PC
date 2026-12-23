#include <stdio.h>
#include <string.h>

#include "host/achievements.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/cheats.h"
#include "host/host.h"
#include "host/overlay.h"

typedef struct {
    const char *id;
    const char *title;
    const char *desc;
} AchDef;

static const AchDef k_ach[AC_ACH_COUNT] = {
    { "raven_certified",  "Raven Certified",    "Clear the Raven Test into the Nest" },
    { "first_sortie",     "First Sortie",       "Complete your first mission" },
    { "five_wins",        "Contract Regular",   "Complete 5 missions" },
    { "ten_wins",         "Veteran Pilot",      "Complete 10 missions" },
    { "twenty_five_wins", "Ace Raven",          "Complete 25 missions" },
    { "all_missions",     "Full Roster",        "Clear every campaign mission" },
    { "rank_top10",       "Top Ten",            "Reach Top 10 in Raven rankings" },
    { "rank_top5",        "Elite Five",         "Reach Top 5 in Raven rankings" },
    { "rank_1",           "Top of the Nest",    "Claim Rank 1 in Raven rankings" },
    { "ranked_rival",     "Rival Down",         "Defeat a ranked Raven" },
    { "all_rivals",       "Apex Predator",      "Defeat all 15 ranked Ravens" },
    { "first_hidden",     "Field Salvage",      "Acquire a hidden part" },
    { "five_hidden",      "Scavenger",          "Acquire 5 hidden parts" },
    { "all_hidden",       "Relic Hunter",       "Acquire all 11 hidden parts" },
    { "armory_25",        "Hangar Expansion",   "Own 25 AC parts" },
    { "armory_75",        "Quartermaster",      "Own 75 AC parts" },
    { "armory_all",       "Full Armory",        "Own all 138 AC parts" },
    { "credits_100k",     "Mercenary Payday",   "Hold 100,000 C or more" },
    { "credits_500k",     "Corporate Favorite", "Hold 500,000 C or more" },
    { "in_the_red",       "Drowning in Debt",   "Drop to -50,000 C or lower" },
    { "human_plus",       "Human Plus",         "Awaken Human Plus enhancements" },
    { "untouchable",      "Untouchable",        "Clear a mission with 95%+ AP" },
    { "blade_master",     "Blade Master",       "Clear a mission using 0 ammo" },
    { "final_clear",      "Nine-Ball Down",     "Clear the final campaign mission" },
    { "vs_contender",     "Arena Contender",    "Start a Split-Screen or LAN VS" },
};

static uint8_t g_unlocked[AC_ACH_COUNT];

static void ach_path(char *out, size_t out_sz) {
    const char *dir = Host_DataDir();
    snprintf(out, out_sz, "%sachievements.txt", dir ? dir : "");
}

void Host_AchLoad(void) {
    char path[1200];
    char line[128];
    FILE *fp;
    int i;

    memset(g_unlocked, 0, sizeof(g_unlocked));
    ach_path(path, sizeof(path));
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
        if (eq[1] != '1') {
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

void Host_AchSave(void) {
    char path[1200];
    FILE *fp;
    int i;

    ach_path(path, sizeof(path));
    fp = fopen(path, "w");
    if (!fp) {
        return;
    }
    fprintf(fp, "# Armored Core PC offline achievements\n");
    for (i = 0; i < AC_ACH_COUNT; i++) {
        if (g_unlocked[i]) {
            fprintf(fp, "%s=1\n", k_ach[i].id);
        }
    }
    fclose(fp);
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

void Host_AchUnlock(int idx) {
    if (idx < 0 || idx >= AC_ACH_COUNT || g_unlocked[idx]) {
        return;
    }
    if (Host_CheatsUsedSession()) {
        return;
    }
    g_unlocked[idx] = 1;
    Host_AchSave();
    Host_OverlayToast(k_ach[idx].title, k_ach[idx].desc);
    Host_AudioPlayChime();
    printf("[ach] unlocked: %s (%d/%d, %d%%)\n",
           k_ach[idx].title, Host_AchUnlockedCount(), AC_ACH_COUNT, Host_AchPercent());
    fflush(stdout);
}

void Host_AchCheckNest(int32_t credits, uint8_t rank, uint16_t wins,
                       int rivals_defeated, int hidden_parts, int parts_owned,
                       int all_missions, int final_cleared, int human_plus,
                       int in_nest) {
    if (in_nest)               Host_AchUnlock(0);
    if (wins >= 1)             Host_AchUnlock(1);
    if (wins >= 5)             Host_AchUnlock(2);
    if (wins >= 10)            Host_AchUnlock(3);
    if (wins >= 25)            Host_AchUnlock(4);
    if (all_missions)          Host_AchUnlock(5);
    if (rank > 0 && rank <= 10) Host_AchUnlock(6);
    if (rank > 0 && rank <= 5)  Host_AchUnlock(7);
    if (rank == 1)             Host_AchUnlock(8);
    if (rivals_defeated >= 1)  Host_AchUnlock(9);
    if (rivals_defeated >= 15) Host_AchUnlock(10);
    if (hidden_parts >= 1)     Host_AchUnlock(11);
    if (hidden_parts >= 5)     Host_AchUnlock(12);
    if (hidden_parts >= 11)    Host_AchUnlock(13);
    if (parts_owned >= 25)     Host_AchUnlock(14);
    if (parts_owned >= 75)     Host_AchUnlock(15);
    if (parts_owned >= AC_OBTAINABLE_PARTS) Host_AchUnlock(16);
    if (credits >= 100000)     Host_AchUnlock(17);
    if (credits >= 500000)     Host_AchUnlock(18);
    if (credits <= -50000)     Host_AchUnlock(19);
    if (human_plus)            Host_AchUnlock(20);
    if (final_cleared)         Host_AchUnlock(23);
}

void Host_AchOnMissionWin(int mission_id, int hp, int max_hp, int ammo_spent) {
    Host_AchUnlock(1);
    if (max_hp > 0 && hp * 100 >= max_hp * 95) {
        Host_AchUnlock(21);
    }
    if (ammo_spent == 0) {
        Host_AchUnlock(22);
    }
    if (mission_id == 0x30 || mission_id == 0x31) {
        Host_AchUnlock(23);
    }
}

void Host_AchOnVsStart(void) {
    Host_AchUnlock(24);
}
