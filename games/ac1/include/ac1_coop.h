#ifndef AC1_COOP_H
#define AC1_COOP_H

#include <stdint.h>

typedef struct {
    int mission_idx;    /* Index into Ac1_CoopMissionCount() catalog */
    int p1_ac_mode;     /* 0 = Default Starter, 1..N = Saved AC slot */
    int p2_ac_mode;     /* 0 = Clone P1, 1 = Default Starter, 2..N+1 = Saved AC slot */
    int friendly_fire;  /* 0 = Off, 1 = On */
    int enemy_hp_pct;   /* 100, 150, or 200 */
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

#endif /* AC1_COOP_H */
