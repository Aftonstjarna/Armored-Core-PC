#ifndef AC1_COOP_H
#define AC1_COOP_H

#include <stdint.h>

typedef enum {
    AC1_COOP_CTRL_AUTO = 0,     /* Use save / Title Options binds */
    AC1_COOP_CTRL_ANALOG = 1,   /* Dual-stick Analog preset */
    AC1_COOP_CTRL_ORIGINAL = 2, /* Original PS1 preset */
    AC1_COOP_CTRL_COUNT = 3
} Ac1CoopCtrlMode;

typedef struct {
    int mission_idx;    /* Index into Ac1_CoopMissionCount() catalog */
    int p1_ac_mode;     /* 0 = Default Starter, 1..N = Saved AC slot */
    int p2_ac_mode;     /* 0 = Clone P1, 1 = Default Starter, 2..N+1 = Saved AC slot */
    int friendly_fire;  /* 0 = Off, 1 = On */
    int enemy_hp_pct;   /* 100, 150, or 200 */
    int p1_ctrl_mode;   /* Ac1CoopCtrlMode */
    int p2_ctrl_mode;   /* Ac1CoopCtrlMode */
} Ac1CoopConfig;

/* Runtime state lifecycle. */
int Ac1_CoopIsActive(void);
void Ac1_CoopSetActive(int active);

int Ac1_CoopReturnPending(void);
void Ac1_CoopSetReturnPending(int pending);
int Ac1_CoopConsumeReturn(void);

void Ac1_CoopSetSavedSplitPads(int prev_split);
int Ac1_CoopGetSavedSplitPads(void);

void Ac1_CoopSetSavedOptsTouched(int touched);
int Ac1_CoopGetSavedOptsTouched(void);

int Ac1_CoopInLobby(void);
void Ac1_CoopSetInLobby(int active);

int Ac1_CoopLobbyPage(void);
void Ac1_CoopSetLobbyPage(int page);

int Ac1_CoopNeedVramRebuild(void);
void Ac1_CoopSetNeedVramRebuild(int rebuild);

/* Persistent session config for the Co-op Campaign setup screen. */
Ac1CoopConfig *Ac1_CoopConfigGet(void);
void Ac1_CoopResetConfig(void);

int Ac1_CoopFriendlyFire(void);
int Ac1_CoopEnemyHpPct(void);
uint16_t Ac1_CoopScaleEnemyHp(uint16_t base_hp, int hp_pct);
int Ac1_CoopWrapIndex(int idx, int delta, int count);
int Ac1_CoopNextEnemyHpPct(int cur_pct, int dir);

/* Mission catalog (playable campaign missions in campaign order). */
int Ac1_CoopMissionCount(void);
uint8_t Ac1_CoopMissionIdAt(int idx);
const char *Ac1_CoopMissionTitleAt(int idx);
int Ac1_CoopFindMissionIndex(uint8_t mission_id);
void Ac1_CoopAdvanceMission(void);

/* Persistent per-player emblem backups (survive FDAT_202 TIM uploads and returns). */
void Ac1_CoopStoreEmblem(int slot, const uint16_t pixels[0x10 * 0x40], const uint16_t clut[16]);
int Ac1_CoopHasEmblem(int slot);
void Ac1_CoopLoadEmblem(int slot, uint16_t pixels[0x10 * 0x40], uint16_t clut[16]);
void Ac1_CoopClearEmblems(void);

/* Active P2 actor window for mission door/lift keep-open checks during func_80073104. */
void Ac1_CoopSetDoorPlayer2(const void *p1_pos, const void *p2_pos, int32_t p2_rad, int32_t p2_h);
int Ac1_CoopGetDoorPlayer2(const void *o, const void **out_pos, int32_t *out_rad, int32_t *out_h);

#endif /* AC1_COOP_H */
