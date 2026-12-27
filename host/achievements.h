#ifndef HOST_ACHIEVEMENTS_H
#define HOST_ACHIEVEMENTS_H

#include <stdint.h>

#define AC_ACH_COUNT 30
#define AC_PART_SLOT_COUNT 0x93
#define AC_OBTAINABLE_PARTS 138

void Host_AchLoad(void);
void Host_AchSave(void);
void Host_AchClearSlot(void);
void Host_AchStartNewGame(void);
void Host_AchBindSlot(int slot, char letter);
void Host_AchSaveToSlot(int slot, char letter);
void Host_AchBindRun(int run_id);
void Host_AchSaveToRun(int run_id);
void Host_AchDetachRun(void);
int Host_AchGetBoundRun(int *run_id_out);
const char *Host_AchSlotLabel(void);
int Host_AchCount(void);
int Host_AchUnlockedCount(void);
int Host_AchPercent(void);
int Host_AchInfo(int idx, const char **title, const char **desc, int *unlocked);
int Host_IsObtainablePart(int idx);
void Host_AchUnlock(int idx);

int Host_AchHasActiveSave(void);
int Host_AchGetBoundSlot(int *slot_out, char *letter_out);
int Host_AchHumanPlusDisabled(void);
void Host_AchSetHumanPlusDisabled(int disabled);
void Host_AchOnHumanPlusReset(void);
void Host_AchOnMissionStart(int human_plus, int hp_disabled);
void Host_AchOnCampaignMissionClear(int mission_id, int human_plus);
void Host_AchOnNewGamePreset(int is_original);
void Host_AchOnControlsChanged(void);
void Host_AchSetModsBlocked(int blocked);
int Host_AchModsBlocked(void);

void Host_AchCheckNest(int32_t credits, uint8_t rank, uint16_t wins,
                       int rivals_defeated, int hidden_parts, int parts_owned,
                       int all_missions, int final_cleared, int human_plus,
                       int in_nest, uint64_t cleared_mask);
void Host_AchOnMissionWin(int mission_id, int hp, int max_hp, int ammo_spent, int human_plus);
void Host_AchOnVsStart(void);
void Host_AchOnAllNineBallsKilled(void);

#endif /* HOST_ACHIEVEMENTS_H */
