#include "ac1_coop.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    uint8_t mission_id;
    const char *title;
} Ac1CoopMissionEntry;

/* Playable AC1 campaign missions ordered by campaign window, plus AC Battle Alt and Raven Test. */
static const Ac1CoopMissionEntry k_coop_missions[] = {
    { 0x1E, "Eliminate Squatters" },
    { 0x22, "Eliminate Strikers" },
    { 0x20, "Destroy Unknown MTs" },
    { 0x25, "Reclaim Oil Facility" },
    { 0x23, "Stop Security MTs" },
    { 0x21, "Rescue Transport Truck" },
    { 0x1F, "Eliminate Squatters II" },
    { 0x02, "Remove Gun Emplacement" },
    { 0x05, "Worker Robot Removal" },
    { 0x01, "Stop Terrorist Threat" },
    { 0x03, "Rescue Survey Team" },
    { 0x04, "Terrorist Pursuit" },
    { 0x1C, "Attack Urban Center" },
    { 0x09, "Destroy Fuel Depot" },
    { 0x08, "Guard Freight Train" },
    { 0x0A, "Prototype MT Test" },
    { 0x06, "Secret Factory Recon" },
    { 0x28, "Guard Factory Entrance" },
    { 0x24, "Stop Gang, Dark Soul" },
    { 0x11, "Guard Wharf Warehouse" },
    { 0x2D, "Stop Security MT" },
    { 0x18, "Destroy Plus Escapee" },
    { 0x0E, "Repulse Enemy Attack" },
    { 0x07, "Exterminate Organisms" },
    { 0x26, "Recover Capsules" },
    { 0x0D, "Prototype MT Test II" },
    { 0x1A, "Destroy Plane Computer" },
    { 0x0B, "Guard Airplane" },
    { 0x2E, "Destroy Base Computer" },
    { 0x1B, "AC Battle" },
    { 0x2A, "Release Organisms" },
    { 0x2C, "Kill Struggle Leader" },
    { 0x12, "Remove Base Occupants" },
    { 0x0C, "Stop Gas Exposure" },
    { 0x0F, "Exterminate Organisms II" },
    { 0x13, "Destroy Space Catapult" },
    { 0x19, "Destroy Intruders" },
    { 0x29, "Capture Space Station" },
    { 0x2B, "Retake Air Cleaner" },
    { 0x14, "Destroy Base Generator" },
    { 0x17, "Chrome Uprising" },
    { 0x15, "Mop Up Chrome Remnants" },
    { 0x16, "Destroy Justice" },
    { 0x2F, "Mop Up Chrome Remnants II" },
    { 0x30, "Destroy Floating Mines" },
    { 0x31, "Destruction of Ravens" },
    { 0x3C, "AC Battle (Alt)" },
    { 0x46, "Raven Test" },
};

static const int k_coop_mission_count =
    (int)(sizeof(k_coop_missions) / sizeof(k_coop_missions[0]));

static int g_coop_active = 0;
static int g_coop_return_pending = 0;
static int g_coop_saved_split_pads = 0;
static int g_coop_saved_opts_touched = 0;
static int g_coop_in_lobby = 0;
static int g_coop_lobby_page = 0;
static int g_coop_need_vram_rebuild = 0;
static Ac1CoopConfig g_coop_cfg = { 0, 0, 0, 0, 100, AC1_COOP_CTRL_AUTO, AC1_COOP_CTRL_AUTO };
static int g_coop_emb_valid[2] = { 0, 0 };
static uint16_t g_coop_emb_pixels[2][0x10 * 0x40];
static uint16_t g_coop_emb_clut[2][16];
static const void *s_coop_door_p1_pos = NULL;
static const void *s_coop_door_p2_pos = NULL;
static int32_t s_coop_door_p2_rad = 0;
static int32_t s_coop_door_p2_h = 0;

int Ac1_CoopIsActive(void) {
    return g_coop_active;
}

void Ac1_CoopSetActive(int active) {
    g_coop_active = active ? 1 : 0;
    if (!g_coop_active) {
        s_coop_door_p1_pos = NULL;
        s_coop_door_p2_pos = NULL;
        s_coop_door_p2_rad = 0;
        s_coop_door_p2_h = 0;
    }
}

int Ac1_CoopReturnPending(void) {
    return g_coop_return_pending;
}

void Ac1_CoopSetReturnPending(int pending) {
    g_coop_return_pending = pending ? 1 : 0;
}

int Ac1_CoopConsumeReturn(void) {
    int p = g_coop_return_pending;
    g_coop_return_pending = 0;
    return p;
}

void Ac1_CoopSetSavedSplitPads(int prev_split) {
    g_coop_saved_split_pads = prev_split ? 1 : 0;
}

int Ac1_CoopGetSavedSplitPads(void) {
    return g_coop_saved_split_pads;
}

void Ac1_CoopSetSavedOptsTouched(int touched) {
    g_coop_saved_opts_touched = touched ? 1 : 0;
}

int Ac1_CoopGetSavedOptsTouched(void) {
    return g_coop_saved_opts_touched;
}

int Ac1_CoopInLobby(void) {
    return g_coop_in_lobby;
}

void Ac1_CoopSetInLobby(int active) {
    g_coop_in_lobby = active ? 1 : 0;
}

int Ac1_CoopLobbyPage(void) {
    return g_coop_lobby_page;
}

void Ac1_CoopSetLobbyPage(int page) {
    g_coop_lobby_page = page ? 1 : 0;
}

int Ac1_CoopNeedVramRebuild(void) {
    return g_coop_need_vram_rebuild;
}

void Ac1_CoopSetNeedVramRebuild(int rebuild) {
    g_coop_need_vram_rebuild = rebuild ? 1 : 0;
}

Ac1CoopConfig *Ac1_CoopConfigGet(void) {
    return &g_coop_cfg;
}

void Ac1_CoopResetConfig(void) {
    g_coop_cfg.mission_idx = 0;
    g_coop_cfg.p1_ac_mode = 0;
    g_coop_cfg.p2_ac_mode = 0;
    g_coop_cfg.friendly_fire = 0;
    g_coop_cfg.enemy_hp_pct = 100;
    g_coop_cfg.p1_ctrl_mode = AC1_COOP_CTRL_AUTO;
    g_coop_cfg.p2_ctrl_mode = AC1_COOP_CTRL_AUTO;
}

int Ac1_CoopFriendlyFire(void) {
    return g_coop_cfg.friendly_fire ? 1 : 0;
}

int Ac1_CoopEnemyHpPct(void) {
    if (g_coop_cfg.enemy_hp_pct == 150 || g_coop_cfg.enemy_hp_pct == 200) {
        return g_coop_cfg.enemy_hp_pct;
    }
    return 100;
}

uint16_t Ac1_CoopScaleEnemyHp(uint16_t base_hp, int hp_pct) {
    uint32_t scaled;
    if (base_hp == 0 || hp_pct <= 100) {
        return base_hp;
    }
    scaled = ((uint32_t)base_hp * (uint32_t)hp_pct) / 100u;
    if (scaled > 65535u) {
        scaled = 65535u;
    }
    return (uint16_t)scaled;
}

int Ac1_CoopWrapIndex(int idx, int delta, int count) {
    int r;
    if (count <= 0) {
        return 0;
    }
    r = (idx + delta) % count;
    if (r < 0) {
        r += count;
    }
    return r;
}

int Ac1_CoopNextEnemyHpPct(int cur_pct, int dir) {
    static const int k_steps[3] = { 100, 150, 200 };
    int idx = 0;
    if (cur_pct == 150) {
        idx = 1;
    } else if (cur_pct == 200) {
        idx = 2;
    }
    idx = Ac1_CoopWrapIndex(idx, dir >= 0 ? 1 : -1, 3);
    return k_steps[idx];
}

int Ac1_CoopMissionCount(void) {
    return k_coop_mission_count;
}

uint8_t Ac1_CoopMissionIdAt(int idx) {
    if (idx < 0 || idx >= k_coop_mission_count) {
        return k_coop_missions[0].mission_id;
    }
    return k_coop_missions[idx].mission_id;
}

const char *Ac1_CoopMissionTitleAt(int idx) {
    if (idx < 0 || idx >= k_coop_mission_count) {
        return k_coop_missions[0].title;
    }
    return k_coop_missions[idx].title;
}

int Ac1_CoopFindMissionIndex(uint8_t mission_id) {
    int i;
    for (i = 0; i < k_coop_mission_count; i++) {
        if (k_coop_missions[i].mission_id == mission_id) {
            return i;
        }
    }
    return -1;
}

void Ac1_CoopAdvanceMission(void) {
    g_coop_cfg.mission_idx = Ac1_CoopWrapIndex(g_coop_cfg.mission_idx, 1, k_coop_mission_count);
}

void Ac1_CoopStoreEmblem(int slot, const uint16_t pixels[0x10 * 0x40], const uint16_t clut[16]) {
    if (slot < 0 || slot > 1 || pixels == NULL || clut == NULL) {
        return;
    }
    memcpy(g_coop_emb_pixels[slot], pixels, sizeof(g_coop_emb_pixels[slot]));
    memcpy(g_coop_emb_clut[slot], clut, sizeof(g_coop_emb_clut[slot]));
    g_coop_emb_valid[slot] = 1;
}

int Ac1_CoopHasEmblem(int slot) {
    if (slot < 0 || slot > 1) {
        return 0;
    }
    return g_coop_emb_valid[slot];
}

void Ac1_CoopLoadEmblem(int slot, uint16_t pixels[0x10 * 0x40], uint16_t clut[16]) {
    if (slot < 0 || slot > 1 || !g_coop_emb_valid[slot]) {
        return;
    }
    if (pixels != NULL) {
        memcpy(pixels, g_coop_emb_pixels[slot], sizeof(g_coop_emb_pixels[slot]));
    }
    if (clut != NULL) {
        memcpy(clut, g_coop_emb_clut[slot], sizeof(g_coop_emb_clut[slot]));
    }
}

void Ac1_CoopClearEmblems(void) {
    g_coop_emb_valid[0] = 0;
    g_coop_emb_valid[1] = 0;
}

void Ac1_CoopSetDoorPlayer2(const void *p1_pos, const void *p2_pos, int32_t p2_rad, int32_t p2_h) {
    s_coop_door_p1_pos = p1_pos;
    s_coop_door_p2_pos = p2_pos;
    s_coop_door_p2_rad = p2_rad;
    s_coop_door_p2_h = p2_h;
}

int Ac1_CoopGetDoorPlayer2(const void *o, const void **out_pos, int32_t *out_rad, int32_t *out_h) {
    if (s_coop_door_p1_pos != NULL && o == s_coop_door_p1_pos && s_coop_door_p2_pos != NULL) {
        if (out_pos != NULL) {
            *out_pos = s_coop_door_p2_pos;
        }
        if (out_rad != NULL) {
            *out_rad = s_coop_door_p2_rad;
        }
        if (out_h != NULL) {
            *out_h = s_coop_door_p2_h;
        }
        return 1;
    }
    return 0;
}
