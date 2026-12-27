#ifndef AC1_MISSIONS_H
#define AC1_MISSIONS_H

#include <stddef.h>
#include <stdint.h>

/* Custom mission IDs in the Nest mission board start here so they never collide
 * with vanilla AC1 mission indices (0..63). */
#define AC1_CUSTOM_MISSION_BASE 0x1000
#define AC1_MISSION_MAX_PAGES   8
#define AC1_MISSION_PAGE_BYTES  256

/* Lifecycle: called from Ac1_ModsApply() after custom parts are registered. */
void Ac1_MissionsClear(void);
void Ac1_MissionsLoadAll(void);

/* Query & Nest mission board helpers. */
int32_t Ac1_MissionsCount(void);
int Ac1_MissionsIsAvailable(int32_t local_id, const uint8_t *vanilla_flags,
                            int32_t sorties, int campaign_mode);
int Ac1_MissionsIsCleared(int32_t local_id);
int Ac1_MissionsIsAccepted(int32_t local_id);
void Ac1_MissionsMarkAccepted(int32_t local_id);
int32_t Ac1_MissionsDisplayPay(int32_t local_id);
int32_t Ac1_MissionsAdvance(int32_t local_id);
int32_t Ac1_MissionsReward(int32_t local_id);
int32_t Ac1_MissionsRankPoints(int32_t local_id);
uint8_t Ac1_MissionsBaseMission(int32_t local_id);
uint8_t Ac1_MissionsMusic(int32_t local_id, uint8_t vanilla_fallback);
void Ac1_MissionsFormatTitle(int32_t local_id, int free_play, char *out, size_t out_sz);
int Ac1_MissionsPageCount(int32_t local_id);
int Ac1_MissionsFormatBriefingPage(int32_t local_id, int page_idx, char *out, size_t out_sz);
const char *Ac1_MissionsFullKey(int32_t local_id);
const char *Ac1_MissionsCustomStage(int32_t local_id);

/* Launch, stage-load, runtime objective & debrief helpers. */
void Ac1_MissionsSetActive(int32_t local_id);
void Ac1_MissionsClearActive(void);
int Ac1_MissionsIsActive(void);
int32_t Ac1_MissionsActiveLocalId(void);
int Ac1_MissionsHasCustomObjective(void);
int Ac1_MissionsShouldSkipIntro(void);
int Ac1_MissionsAllowEndCode(int32_t end_code);
void Ac1_MissionsOnStageLoaded(void *spawn_recs_256,
                               int (*find_area_fn)(int16_t x, int16_t y, int16_t z));
int Ac1_MissionsTickRuntime(const void *spawn_recs_256,
                            int16_t px, int16_t py, int16_t pz,
                            int32_t *out_end_code);
void Ac1_MissionsMarkFinished(int won);
int Ac1_MissionsConsumeFinished(int32_t *out_local_id, int *out_won);

/* Utility: returns 1 if mission_id has a compiled AC1 mission overlay. */
int Ac1_IsValidVanillaMissionId(int mission_id);

#endif /* AC1_MISSIONS_H */
