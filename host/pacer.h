#ifndef HOST_PACER_H
#define HOST_PACER_H

#include <stdint.h>

#define AC_VBLANK_PERIOD_NS    16683333ULL /* NTSC 59.94006 Hz */
#define AC_COMBAT_TICK_NS      45448885ULL /* PS1 NTSC 0x2CB (715) HBlanks = 22.0027 Hz */
#define AC_COMBAT_HBLANKS_TICK      715ULL
#define AC_PS1_NTSC_SCANLINES       263ULL
#define AC_PS1_CPU_HZ               33868800ULL
#define AC_PS1_GPU_HZ               53693175ULL
#define AC_PS1_SLOWDOWN_MAX_TICK_NS 250000000ULL /* 4 FPS safety floor */

typedef struct {
    int active;
    int fast_mode;
    int vsync_on;
    int vsync_paced;
    int fps_mode;
    int sub_count;
    int max_subs;
    int clock_valid;
    int has_present;
    int vsync_fallback;
    int vsync_fast_streak;
    int vsync_unblocked_streak;
    uint64_t tick_t0_ns;
    uint64_t tick_end_ns;
    uint64_t step_ns;
    uint64_t slot_ns;
    uint64_t disp_period_ns;
    uint64_t last_present_ns;
    uint64_t est_period_ns;
    uint64_t vblank_next_ns;
    uint64_t hblank_accum;
    uint64_t combat_tick_ns;
    int64_t nudge_ns;
} AcPacer;

void AcPacer_Init(AcPacer *p);
void AcPacer_Invalidate(AcPacer *p);
void AcPacer_SetNudgeNs(AcPacer *p, int64_t nudge_ns);
void AcPacer_SetCombatTickNs(AcPacer *p, uint64_t tick_ns);
uint64_t AcPacer_EstimatePs1TickNs(uint64_t gte_cycles, uint64_t prev_gpu_cycles);
int AcPacer_CombatTickWaitBegin(AcPacer *p, uint64_t now_ns, int fast_mode, uint64_t *out_sleep_ns);
int AcPacer_DrainVBlanks(AcPacer *p, uint64_t up_to_ns);
void AcPacer_SubframeBegin(AcPacer *p, int fps_mode, int fast_mode, int vsync_on,
                           float display_hz, uint64_t now_ns);
int AcPacer_SubframeNext(AcPacer *p, uint64_t now_ns, int *out_num, int *out_den);
uint64_t AcPacer_SubframePreSleepNs(const AcPacer *p, uint64_t now_ns);
uint64_t AcPacer_SubframeAfterPresent(AcPacer *p, uint64_t after_ns, int *out_vblanks);
void AcPacer_SubframeRecordPresent(AcPacer *p, uint64_t after_ns);
int AcPacer_SubframeFinish(AcPacer *p, uint64_t now_ns);

#endif /* HOST_PACER_H */
