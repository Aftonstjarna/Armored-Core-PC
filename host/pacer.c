#include <math.h>
#include <string.h>

#include "host/config.h"
#include "host/pacer.h"

static uint64_t target_step_ns(int fps_mode, int fast_mode) {
    switch (fps_mode) {
    case AC_FPS_30:
        return 33333333ULL;
    case AC_FPS_60:
        return 16666667ULL;
    case AC_FPS_120:
        return 8333333ULL;
    case AC_FPS_UNLOCKED:
        return fast_mode ? 4166667ULL : 0ULL;
    default:
        return 16666667ULL;
    }
}

static uint64_t effective_slot_step_ns(const AcPacer *p) {
    if (p->vsync_fallback && p->vsync_on && p->step_ns > 0 &&
        p->disp_period_ns > p->step_ns &&
        p->disp_period_ns <= p->step_ns + p->step_ns / 50ULL) {
        return p->disp_period_ns;
    }
    return p->step_ns;
}

void AcPacer_Init(AcPacer *p) {
    if (p) {
        memset(p, 0, sizeof(*p));
    }
}

void AcPacer_Invalidate(AcPacer *p) {
    if (p) {
        p->active = 0;
        p->clock_valid = 0;
        p->combat_tick_ns = 0;
        p->has_present = 0;
        p->vsync_fallback = 0;
        p->vsync_fast_streak = 0;
        p->vsync_unblocked_streak = 0;
    }
}

void AcPacer_SetCombatTickNs(AcPacer *p, uint64_t tick_ns) {
    if (!p) {
        return;
    }
    if (tick_ns == 0) {
        p->combat_tick_ns = 0;
    } else if (tick_ns < AC_COMBAT_TICK_NS) {
        p->combat_tick_ns = AC_COMBAT_TICK_NS;
    } else if (tick_ns > AC_PS1_SLOWDOWN_MAX_TICK_NS) {
        p->combat_tick_ns = AC_PS1_SLOWDOWN_MAX_TICK_NS;
    } else {
        p->combat_tick_ns = tick_ns;
    }
}

uint64_t AcPacer_EstimatePs1TickNs(uint64_t gte_cycles, uint64_t prev_gpu_cycles) {
    uint64_t cpu_cycles = 380000ULL + (gte_cycles > 2000000ULL ? 20000000ULL : gte_cycles * 10ULL);
    uint64_t cpu_ns = (cpu_cycles * 1000000000ULL) / AC_PS1_CPU_HZ;
    uint64_t gpu_ns = (prev_gpu_cycles > 20000000ULL)
        ? AC_PS1_SLOWDOWN_MAX_TICK_NS
        : ((prev_gpu_cycles * 1000000000ULL) / AC_PS1_GPU_HZ);
    uint64_t tick_ns = AC_COMBAT_TICK_NS;

    if (cpu_ns > tick_ns) {
        tick_ns = cpu_ns;
    }
    if (gpu_ns > tick_ns) {
        tick_ns = gpu_ns;
    }
    if (tick_ns > AC_PS1_SLOWDOWN_MAX_TICK_NS) {
        tick_ns = AC_PS1_SLOWDOWN_MAX_TICK_NS;
    }
    return tick_ns;
}

void AcPacer_SetNudgeNs(AcPacer *p, int64_t nudge_ns) {
    if (!p) {
        return;
    }
    if (nudge_ns < 0) {
        nudge_ns = 0;
    } else if (nudge_ns > 6000000) {
        nudge_ns = 6000000;
    }
    p->nudge_ns = nudge_ns;
}

int AcPacer_CombatTickWaitBegin(AcPacer *p, uint64_t now_ns, int fast_mode, uint64_t *out_sleep_ns) {
    if (out_sleep_ns) {
        *out_sleep_ns = 0;
    }
    if (!p) {
        return 0;
    }
    p->active = 0;
    p->fast_mode = fast_mode ? 1 : 0;
    if (p->fast_mode) {
        int vbs = 0;
        p->hblank_accum += AC_COMBAT_HBLANKS_TICK;
        while (p->hblank_accum >= AC_PS1_NTSC_SCANLINES) {
            p->hblank_accum -= AC_PS1_NTSC_SCANLINES;
            vbs++;
        }
        return vbs;
    }
    {
        uint64_t base = (p->combat_tick_ns >= AC_COMBAT_TICK_NS) ? p->combat_tick_ns : AC_COMBAT_TICK_NS;
        uint64_t period = base + (uint64_t)(p->nudge_ns > 0 ? p->nudge_ns : 0);
        if (!p->clock_valid || now_ns > p->tick_end_ns + 2ULL * base) {
            p->tick_t0_ns = now_ns;
            p->tick_end_ns = now_ns + period;
            p->vblank_next_ns = now_ns + AC_VBLANK_PERIOD_NS;
            p->clock_valid = 1;
        } else {
            p->tick_t0_ns = p->tick_end_ns;
            p->tick_end_ns = p->tick_t0_ns + period;
        }
    }
    if (out_sleep_ns && p->tick_end_ns > now_ns) {
        *out_sleep_ns = p->tick_end_ns - now_ns;
    }
    return 0;
}

int AcPacer_DrainVBlanks(AcPacer *p, uint64_t up_to_ns) {
    int count = 0;
    if (!p) {
        return 0;
    }
    if (!p->clock_valid || up_to_ns > p->vblank_next_ns + 16ULL * AC_VBLANK_PERIOD_NS) {
        p->vblank_next_ns = up_to_ns;
        p->clock_valid = 1;
    }
    while (p->vblank_next_ns <= up_to_ns) {
        p->vblank_next_ns += AC_VBLANK_PERIOD_NS;
        count++;
    }
    return count;
}

void AcPacer_SubframeBegin(AcPacer *p, int fps_mode, int fast_mode, int vsync_on,
                           float display_hz, uint64_t now_ns) {
    double disp_hz;
    uint64_t step_ns;
    uint64_t disp_period_ns;
    int want_vsync_paced;
    int disp_changed;
    int mode_changed;

    if (!p) {
        return;
    }
    disp_hz = (display_hz > 1.0f) ? (double)display_hz : 60.0;
    disp_period_ns = (uint64_t)(1000000000.0 / disp_hz + 0.5);
    step_ns = target_step_ns(fps_mode, fast_mode);
    want_vsync_paced = (!fast_mode && vsync_on &&
                        (fps_mode == AC_FPS_UNLOCKED ||
                         (step_ns > 0 && (1000000000.0 / (double)step_ns) >= disp_hz - 0.5))) ? 1 : 0;
    disp_changed = (p->disp_period_ns > 0 &&
                    (disp_period_ns > p->disp_period_ns + p->disp_period_ns / 50ULL ||
                     disp_period_ns + p->disp_period_ns / 50ULL < p->disp_period_ns));
    mode_changed = (p->fps_mode != fps_mode || p->step_ns != step_ns ||
                    p->fast_mode != (fast_mode ? 1 : 0) ||
                    p->vsync_on != (vsync_on ? 1 : 0) ||
                    disp_changed);

    if (mode_changed || !want_vsync_paced) {
        p->vsync_fallback = 0;
        p->vsync_fast_streak = 0;
    }
    if (mode_changed) {
        p->has_present = 0;
        p->vsync_unblocked_streak = 0;
    }

    p->active = 1;
    p->fast_mode = fast_mode ? 1 : 0;
    p->vsync_on = vsync_on ? 1 : 0;
    p->vsync_paced = (want_vsync_paced && !p->vsync_fallback) ? 1 : 0;
    p->fps_mode = fps_mode;
    p->sub_count = 0;
    p->step_ns = step_ns;
    p->disp_period_ns = disp_period_ns;

    if (!p->clock_valid || (!p->fast_mode && now_ns > p->tick_end_ns + 2ULL * AC_COMBAT_TICK_NS)) {
        uint64_t period = AC_COMBAT_TICK_NS + (uint64_t)((!p->fast_mode && p->nudge_ns > 0) ? p->nudge_ns : 0);
        p->tick_t0_ns = now_ns;
        p->tick_end_ns = now_ns + period;
        p->vblank_next_ns = now_ns + AC_VBLANK_PERIOD_NS;
        p->last_present_ns = now_ns;
        p->est_period_ns = disp_period_ns;
        p->slot_ns = (step_ns > 0) ? (now_ns + step_ns) : now_ns;
        p->has_present = 0;
        p->vsync_fallback = 0;
        p->vsync_fast_streak = 0;
        p->vsync_unblocked_streak = 0;
        p->clock_valid = 1;
    } else {
        uint64_t period = AC_COMBAT_TICK_NS + (uint64_t)((!p->fast_mode && p->nudge_ns > 0) ? p->nudge_ns : 0);
        p->tick_t0_ns = p->tick_end_ns;
        p->tick_end_ns = p->tick_t0_ns + period;
        if (mode_changed) {
            p->slot_ns = (step_ns > 0)
                ? ((p->fast_mode ? p->tick_t0_ns : now_ns) + step_ns)
                : now_ns;
            p->est_period_ns = disp_period_ns;
        }
        if (p->est_period_ns < disp_period_ns / 2ULL || p->est_period_ns > disp_period_ns * 2ULL) {
            p->est_period_ns = disp_period_ns;
        }
    }

    p->vsync_paced = (want_vsync_paced && !p->vsync_fallback) ? 1 : 0;
    p->max_subs = (fps_mode == AC_FPS_UNLOCKED && !p->vsync_paced) ? 64 : 16;
}

int AcPacer_SubframeNext(AcPacer *p, uint64_t now_ns, int *out_num, int *out_den) {
    uint64_t dur;
    uint64_t t_sample;
    uint64_t rel;
    int num;

    if (!p || !p->active || p->sub_count >= p->max_subs) {
        return 0;
    }
    dur = p->tick_end_ns - p->tick_t0_ns;
    if (dur == 0) {
        return 0;
    }
    if (p->fast_mode) {
        if (p->slot_ns >= p->tick_end_ns) {
            return 0;
        }
        t_sample = p->slot_ns;
    } else if (p->vsync_paced) {
        uint64_t t_pred = p->last_present_ns + p->est_period_ns;
        if (now_ns >= p->tick_end_ns || t_pred >= p->tick_end_ns) {
            return 0;
        }
        t_sample = t_pred;
    } else if (p->step_ns > 0) {
        if (p->slot_ns + p->step_ns < now_ns) {
            p->slot_ns = now_ns;
        }
        if (p->slot_ns >= p->tick_end_ns) {
            return 0;
        }
        t_sample = p->slot_ns;
    } else {
        if (now_ns >= p->tick_end_ns) {
            return 0;
        }
        t_sample = now_ns;
    }

    rel = (t_sample > p->tick_t0_ns) ? (t_sample - p->tick_t0_ns) : 0;
    num = (int)((rel * 1024ULL + dur / 2ULL) / dur);
    if (num < 0) {
        num = 0;
    }
    if (num > 1024) {
        num = 1024;
    }
    if (out_num) {
        *out_num = num;
    }
    if (out_den) {
        *out_den = 1024;
    }
    p->sub_count++;
    return 1;
}

uint64_t AcPacer_SubframePreSleepNs(const AcPacer *p, uint64_t now_ns) {
    uint64_t target;

    if (!p || p->fast_mode || p->vsync_paced || p->step_ns == 0) {
        return 0;
    }
    target = p->slot_ns;
    if (p->vsync_on && !p->vsync_fallback && p->vsync_unblocked_streak < 2) {
        uint64_t lead = p->disp_period_ns / 4ULL;
        target = (p->slot_ns > lead) ? (p->slot_ns - lead) : p->slot_ns;
    }
    return (target > now_ns) ? (target - now_ns) : 0;
}

uint64_t AcPacer_SubframeAfterPresent(AcPacer *p, uint64_t after_ns, int *out_vblanks) {
    if (out_vblanks) {
        *out_vblanks = 0;
    }
    if (!p) {
        return 0;
    }
    if (p->fast_mode) {
        p->slot_ns += p->step_ns;
        if (out_vblanks) {
            *out_vblanks = AcPacer_DrainVBlanks(p, p->slot_ns);
        }
        return 0;
    }
    if (p->vsync_paced) {
        uint64_t dt = (after_ns > p->last_present_ns) ? (after_ns - p->last_present_ns) : 0;
        if (p->step_ns > 0) {
            if (!p->has_present) {
                p->has_present = 1;
                if (dt < p->disp_period_ns / 4ULL) {
                    p->vsync_fast_streak = 1;
                    return p->step_ns - dt;
                }
            } else {
                uint64_t min_paced_ns = (p->step_ns * 7ULL) / 8ULL;
                if (dt < min_paced_ns) {
                    p->vsync_fast_streak++;
                    if (p->vsync_fast_streak >= 2) {
                        p->vsync_fallback = 1;
                        p->vsync_paced = 0;
                        p->vsync_unblocked_streak = 0;
                        p->slot_ns = after_ns + effective_slot_step_ns(p);
                        p->last_present_ns = after_ns;
                        if (out_vblanks) {
                            *out_vblanks = AcPacer_DrainVBlanks(p, after_ns);
                        }
                        return 0;
                    }
                    return p->step_ns - dt;
                }
            }
        }
        p->vsync_fast_streak = 0;
        if (dt >= (p->disp_period_ns * 3ULL) / 4ULL && dt <= (p->disp_period_ns * 5ULL) / 4ULL) {
            p->est_period_ns = (p->est_period_ns * 15ULL + dt + 8ULL) / 16ULL;
        }
        p->last_present_ns = after_ns;
        if (out_vblanks) {
            *out_vblanks = AcPacer_DrainVBlanks(p, after_ns);
        }
        return 0;
    }
    if (p->step_ns > 0) {
        uint64_t slot_step = effective_slot_step_ns(p);
        if (p->vsync_on && !p->vsync_fallback && p->disp_period_ns > 0) {
            uint64_t lead = p->disp_period_ns / 4ULL;
            int64_t diff = (int64_t)after_ns - (int64_t)p->slot_ns;
            if (p->vsync_unblocked_streak < 2 && diff < -(int64_t)(lead / 2ULL)) {
                p->vsync_unblocked_streak++;
            } else if (p->vsync_unblocked_streak < 2) {
                double r = (double)p->step_ns / (double)p->disp_period_ns;
                double near = floor(r + 0.5);
                p->vsync_unblocked_streak = 0;
                if (fabs(r - near) < 0.02) {
                    int64_t half = (int64_t)(p->disp_period_ns / 2ULL);
                    if (diff > -half && diff < half) {
                        p->slot_ns = (uint64_t)((int64_t)p->slot_ns + diff / 4);
                    }
                }
            }
        }
        p->slot_ns += slot_step;
        p->last_present_ns = after_ns;
        if (out_vblanks) {
            *out_vblanks = AcPacer_DrainVBlanks(p, after_ns);
        }
        return 0;
    }
    p->last_present_ns = after_ns;
    if (out_vblanks) {
        *out_vblanks = AcPacer_DrainVBlanks(p, after_ns);
    }
    return 0;
}

void AcPacer_SubframeRecordPresent(AcPacer *p, uint64_t after_ns) {
    if (p) {
        p->last_present_ns = after_ns;
    }
}

int AcPacer_SubframeFinish(AcPacer *p, uint64_t now_ns) {
    if (!p) {
        return 0;
    }
    p->active = 0;
    return AcPacer_DrainVBlanks(p, p->fast_mode ? p->tick_end_ns : now_ns);
}
