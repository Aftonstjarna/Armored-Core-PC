#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "host/config.h"
#include "host/pacer.h"

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static const char *fps_name(int mode) {
    switch (mode) {
    case AC_FPS_ORIGINAL: return "Original";
    case AC_FPS_30: return "30";
    case AC_FPS_60: return "60";
    case AC_FPS_120: return "120";
    case AC_FPS_UNLOCKED: return "Unlocked";
    default: return "?";
    }
}

static double fps_target(int mode) {
    switch (mode) {
    case AC_FPS_30: return 30.0;
    case AC_FPS_60: return 60.0;
    case AC_FPS_120: return 120.0;
    case AC_FPS_UNLOCKED: return 240.0;
    default: return 22.0;
    }
}

static void test_original_mode(int fast_mode) {
    AcPacer p;
    uint64_t now = 0;
    uint64_t vblanks = 0;
    int ticks = 0;
    const uint64_t target_ns = 100ULL * 1000000000ULL;
    const int target_ticks = 2200;

    AcPacer_Init(&p);
    while (fast_mode ? (ticks < target_ticks) : (now < target_ns)) {
        uint64_t sleep_ns = 0;
        int v = AcPacer_CombatTickWaitBegin(&p, now, fast_mode, &sleep_ns);
        if (fast_mode) {
            vblanks += (uint64_t)v;
        } else {
            now += sleep_ns;
            vblanks += (uint64_t)AcPacer_DrainVBlanks(&p, p.tick_end_ns);
        }
        ticks++;
    }

    if (fast_mode) {
        double expected_vb = (double)target_ticks * (double)AC_COMBAT_HBLANKS_TICK / (double)AC_PS1_NTSC_SCANLINES;
        double err = fabs((double)vblanks - expected_vb);
        printf("[Original fast] ticks=%d vblanks=%llu (expected %.1f)\n",
               ticks, (unsigned long long)vblanks, expected_vb);
        check(err <= 2.0, "Original fast vblanks within +/-2");
    } else {
        double sec = (double)now / 1e9;
        double tick_hz = (double)ticks / sec;
        double vb_hz = (double)vblanks / sec;
        printf("[Original rt] ticks=%d (%.3f Hz) vblanks=%llu (%.3f Hz)\n",
               ticks, tick_hz, (unsigned long long)vblanks, vb_hz);
        check(ticks >= 2198 && ticks <= 2202, "Original rt ~2200 ticks in 100s");
        check(vblanks >= 5992 && vblanks <= 5996, "Original rt ~5994 vblanks in 100s");
    }
}

static void test_interp_mode(int fps_mode, int vsync_on, float display_hz) {
    AcPacer p;
    uint64_t now = 0;
    uint64_t disp_period_ns = (uint64_t)(1000000000.0 / (double)display_hz + 0.5);
    uint64_t next_vblank_ns = disp_period_ns;
    const uint64_t sim_ns = 10ULL * 1000000000ULL;
    const uint64_t render_cost_ns = 1500000ULL; /* 1.5 ms frame work */
    int ticks = 0;
    int presents = 0;
    uint64_t vblanks = 0;
    int has_prev = 0;
    double prev_world = 0.0;
    double min_delta = 1e9;
    double max_delta = 0.0;
    int bad_deltas = 0;

    AcPacer_Init(&p);
    while (now < sim_ns) {
        int num = 0, den = 1;
        AcPacer_SubframeBegin(&p, fps_mode, 0, vsync_on, display_hz, now);
        while (AcPacer_SubframeNext(&p, now, &num, &den)) {
            uint64_t pre = AcPacer_SubframePreSleepNs(&p, now);
            int vbs = 0;
            uint64_t post;
            double world = (double)ticks + (double)num / (double)den;

            now += pre + render_cost_ns;
            if (vsync_on) {
                while (next_vblank_ns <= now) {
                    next_vblank_ns += disp_period_ns;
                }
                now = next_vblank_ns;
                next_vblank_ns += disp_period_ns;
            } else if (fps_mode == AC_FPS_UNLOCKED) {
                /* Simulated 240 FPS free-running render time */
                now += 4166667ULL - render_cost_ns;
            }

            post = AcPacer_SubframeAfterPresent(&p, now, &vbs);
            check(post == 0, "Normal vsync blocking should not trigger mailbox fallback sleep");
            vblanks += (uint64_t)vbs;
            presents++;

            if (has_prev) {
                double d = world - prev_world;
                /* Skip the first 10 frames while initial phase settles */
                if (presents > 10) {
                    if (d < min_delta) min_delta = d;
                    if (d > max_delta) max_delta = d;
                    if (d <= 0.0) bad_deltas++;
                }
            }
            prev_world = world;
            has_prev = 1;
        }
        vblanks += (uint64_t)AcPacer_SubframeFinish(&p, now);
        ticks++;
    }

    {
        double sec = (double)now / 1e9;
        double tick_hz = (double)ticks / sec;
        double vb_hz = (double)vblanks / sec;
        double fps = (double)presents / sec;
        double expected_fps = vsync_on ? fmin(fps_target(fps_mode), (double)display_hz) : fps_target(fps_mode);
        double spread = max_delta - min_delta;
        double tol = 3.0 / 1024.0;
        char msg[160];

        printf("[%-8s vsync=%d @%6.2fHz] ticks=%.3fHz vb=%.3fHz fps=%.2f (exp %.2f) delta=[%.5f..%.5f] spread=%.5f\n",
               fps_name(fps_mode), vsync_on, (double)display_hz, tick_hz, vb_hz, fps, expected_fps,
               min_delta, max_delta, spread);

        snprintf(msg, sizeof(msg), "%s vsync=%d @%.2fHz tick_hz %.3f near 22.003", fps_name(fps_mode), vsync_on, display_hz, tick_hz);
        check(fabs(tick_hz - 22.0027) <= 0.05, msg);

        snprintf(msg, sizeof(msg), "%s vsync=%d @%.2fHz vb_hz %.3f near 59.940", fps_name(fps_mode), vsync_on, display_hz, vb_hz);
        check(fabs(vb_hz - 59.94) <= 0.25, msg);

        snprintf(msg, sizeof(msg), "%s vsync=%d @%.2fHz fps %.2f near %.2f", fps_name(fps_mode), vsync_on, display_hz, fps, expected_fps);
        check(fabs(fps - expected_fps) <= fmax(1.0, expected_fps * 0.015), msg);

        snprintf(msg, sizeof(msg), "%s vsync=%d @%.2fHz no non-positive world-time deltas", fps_name(fps_mode), vsync_on, display_hz);
        check(bad_deltas == 0, msg);

        snprintf(msg, sizeof(msg), "%s vsync=%d @%.2fHz spread %.5f <= %.5f", fps_name(fps_mode), vsync_on, display_hz, spread, tol);
        check(spread <= tol, msg);
    }
}

static void test_fast_mode(int fps_mode) {
    AcPacer p;
    int ticks = 0;
    int presents = 0;
    uint64_t vblanks = 0;
    int has_prev = 0;
    double prev_world = 0.0;
    double min_delta = 1e9;
    double max_delta = 0.0;
    const int target_ticks = 220;

    AcPacer_Init(&p);
    while (ticks < target_ticks) {
        int num = 0, den = 1;
        AcPacer_SubframeBegin(&p, fps_mode, 1, 0, 60.0f, 0);
        while (AcPacer_SubframeNext(&p, 0, &num, &den)) {
            int vbs = 0;
            double world = (double)ticks + (double)num / (double)den;
            (void)AcPacer_SubframeAfterPresent(&p, 0, &vbs);
            vblanks += (uint64_t)vbs;
            presents++;
            if (has_prev) {
                double d = world - prev_world;
                if (d < min_delta) min_delta = d;
                if (d > max_delta) max_delta = d;
            }
            prev_world = world;
            has_prev = 1;
        }
        vblanks += (uint64_t)AcPacer_SubframeFinish(&p, 0);
        ticks++;
    }
    {
        double expected_vb = (double)target_ticks * (double)AC_COMBAT_TICK_NS / (double)AC_VBLANK_PERIOD_NS;
        double spread = max_delta - min_delta;
        printf("[%-8s fast] ticks=%d presents=%d vblanks=%llu (exp %.1f) delta=[%.5f..%.5f] spread=%.5f\n",
               fps_name(fps_mode), ticks, presents, (unsigned long long)vblanks, expected_vb,
               min_delta, max_delta, spread);
        check(fabs((double)vblanks - expected_vb) <= 2.0, "fast mode vblanks match expected");
        check(spread <= 3.0 / 1024.0, "fast mode delta spread <= 3/1024");
    }
}

static void test_stall_recovery(void) {
    AcPacer p;
    uint64_t now = 0;
    int vbs = 0;
    int num = 0, den = 1;

    AcPacer_Init(&p);
    AcPacer_SubframeBegin(&p, AC_FPS_60, 0, 1, 60.0f, now);
    check(AcPacer_SubframeNext(&p, now, &num, &den), "stall test initial subframe");
    (void)AcPacer_SubframeAfterPresent(&p, 16666667ULL, &vbs);
    (void)AcPacer_SubframeFinish(&p, 50000000ULL);

    /* Simulate a 500 ms stall */
    now = 550000000ULL;
    AcPacer_SubframeBegin(&p, AC_FPS_60, 0, 1, 60.0f, now);
    check(p.tick_t0_ns == now, "stall resets tick_t0_ns to now");
    check(p.vblank_next_ns == now + AC_VBLANK_PERIOD_NS, "stall resets vblank_next_ns to now + 1 vblank");
    vbs = AcPacer_DrainVBlanks(&p, now);
    check(vbs == 0, "stall produces zero catch-up vblank burst");
}

static void test_mailbox_guard(void) {
    int modes[] = { AC_FPS_60, AC_FPS_120 };
    size_t i;
    for (i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        AcPacer p;
        int num = 0, den = 1, vbs = 0;
        uint64_t post;

        AcPacer_Init(&p);
        AcPacer_SubframeBegin(&p, modes[i], 0, 1, 60.0f, 0);
        check(AcPacer_SubframeNext(&p, 0, &num, &den), "mailbox test subframe");
        /* Simulate non-blocking present returning in 0.2 ms */
        post = AcPacer_SubframeAfterPresent(&p, 200000ULL, &vbs);
        check(post > 0, "mailbox non-blocking present returns fallback sleep");
        AcPacer_SubframeRecordPresent(&p, 200000ULL + post);
        printf("[%-8s mailbox guard] fallback_sleep=%.2f ms\n", fps_name(modes[i]), (double)post / 1e6);
    }
}

static void test_nonblocking_variable_render(int fps_mode, float display_hz) {
    static const uint64_t work_60_30[] = {
        1000000ULL, 4500000ULL, 6500000ULL, 9500000ULL, 11000000ULL
    };
    static const uint64_t work_120[] = {
        1000000ULL, 3000000ULL, 4500000ULL, 5500000ULL, 6000000ULL
    };
    const uint64_t *work = (fps_mode == AC_FPS_120) ? work_120 : work_60_30;
    const size_t work_n = 5;
    const uint64_t present_cost_ns = 200000ULL; /* 0.2 ms non-blocking present */
    const uint64_t tick_sim_ns = 2000000ULL;    /* 2.0 ms tick simulation work */
    const uint64_t sim_ns = 10ULL * 1000000000ULL;
    AcPacer p;
    uint64_t now = 0;
    uint64_t prev_present_ns = 0;
    int has_present = 0;
    uint64_t min_ft_ns = ~0ULL;
    uint64_t max_ft_ns = 0;
    int ticks = 0;
    int presents = 0;
    uint64_t vblanks = 0;
    int has_prev = 0;
    double prev_world = 0.0;
    double min_delta = 1e9;
    double max_delta = 0.0;
    int bad_deltas = 0;
    double target_fps = fps_target(fps_mode);
    double expected_fps = target_fps;

    if (display_hz > 1.0f && (double)display_hz < target_fps &&
        target_fps <= (double)display_hz * 1.02) {
        expected_fps = (double)display_hz;
    }

    AcPacer_Init(&p);
    while (now < sim_ns) {
        int num = 0, den = 1;
        now += tick_sim_ns;
        AcPacer_SubframeBegin(&p, fps_mode, 0, 1, display_hz, now);
        while (AcPacer_SubframeNext(&p, now, &num, &den)) {
            uint64_t pre;
            uint64_t present_ns;
            uint64_t post;
            int vbs = 0;
            double world = (double)ticks + (double)num / (double)den;

            now += work[(size_t)presents % work_n];
            pre = AcPacer_SubframePreSleepNs(&p, now);
            now += pre;
            now += present_cost_ns;
            present_ns = now;
            post = AcPacer_SubframeAfterPresent(&p, present_ns, &vbs);
            if (post > 0) {
                now += post;
                AcPacer_SubframeRecordPresent(&p, now);
                vbs = AcPacer_DrainVBlanks(&p, now);
            }
            vblanks += (uint64_t)vbs;
            presents++;

            if (has_present && presents > 5) {
                uint64_t ft = present_ns - prev_present_ns;
                if (ft < min_ft_ns) min_ft_ns = ft;
                if (ft > max_ft_ns) max_ft_ns = ft;
            }
            prev_present_ns = present_ns;
            has_present = 1;

            if (has_prev && presents > 5) {
                double d = world - prev_world;
                if (d < min_delta) min_delta = d;
                if (d > max_delta) max_delta = d;
                if (d <= 0.0) bad_deltas++;
            }
            prev_world = world;
            has_prev = 1;
        }
        vblanks += (uint64_t)AcPacer_SubframeFinish(&p, now);
        ticks++;
    }

    {
        double sec = (double)now / 1e9;
        double tick_hz = (double)ticks / sec;
        double vb_hz = (double)vblanks / sec;
        double fps = (double)presents / sec;
        double exp_ft_ms = 1000.0 / expected_fps;
        double min_ft_ms = (double)min_ft_ns / 1e6;
        double max_ft_ms = (double)max_ft_ns / 1e6;
        double spread = max_delta - min_delta;
        double tol = 3.0 / 1024.0;
        char msg[192];

        printf("[%-8s nonblock @%6.2fHz] ticks=%.3fHz vb=%.3fHz fps=%.2f (exp %.2f) ft=[%.2f..%.2fms] spread=%.5f\n",
               fps_name(fps_mode), (double)display_hz, tick_hz, vb_hz, fps, expected_fps,
               min_ft_ms, max_ft_ms, spread);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz tick_hz %.3f near 22.003", fps_name(fps_mode), display_hz, tick_hz);
        check(fabs(tick_hz - 22.0027) <= 0.05, msg);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz vb_hz %.3f near 59.940", fps_name(fps_mode), display_hz, vb_hz);
        check(fabs(vb_hz - 59.94) <= 0.25, msg);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz fps %.2f locked near %.2f", fps_name(fps_mode), display_hz, fps, expected_fps);
        check(fabs(fps - expected_fps) <= 0.5, msg);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz frametime [%.2f..%.2fms] within +/-0.5ms of %.2fms",
                 fps_name(fps_mode), display_hz, min_ft_ms, max_ft_ms, exp_ft_ms);
        check(fabs(min_ft_ms - exp_ft_ms) <= 0.5 && fabs(max_ft_ms - exp_ft_ms) <= 0.5, msg);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz no non-positive world-time deltas", fps_name(fps_mode), display_hz);
        check(bad_deltas == 0, msg);

        snprintf(msg, sizeof(msg), "%s nonblock @%.2fHz spread %.5f <= %.5f", fps_name(fps_mode), display_hz, spread, tol);
        check(spread <= tol, msg);
    }
}

static void test_mismatched_higher_hz_vsync(float reported_hz, float actual_hz) {
    AcPacer p;
    uint64_t now = 0;
    uint64_t actual_period_ns = (uint64_t)(1000000000.0 / (double)actual_hz + 0.5);
    uint64_t next_vblank_ns = actual_period_ns;
    const uint64_t sim_ns = 10ULL * 1000000000ULL;
    const uint64_t render_cost_ns = 1500000ULL;
    int ticks = 0;
    int presents = 0;
    int has_prev = 0;
    double prev_world = 0.0;
    int bad_deltas = 0;

    AcPacer_Init(&p);
    while (now < sim_ns) {
        int num = 0, den = 1;
        AcPacer_SubframeBegin(&p, AC_FPS_60, 0, 1, reported_hz, now);
        while (AcPacer_SubframeNext(&p, now, &num, &den)) {
            uint64_t pre = AcPacer_SubframePreSleepNs(&p, now);
            uint64_t post;
            int vbs = 0;
            double world = (double)ticks + (double)num / (double)den;

            now += pre + render_cost_ns;
            while (next_vblank_ns <= now) {
                next_vblank_ns += actual_period_ns;
            }
            now = next_vblank_ns;
            next_vblank_ns += actual_period_ns;

            post = AcPacer_SubframeAfterPresent(&p, now, &vbs);
            if (post > 0) {
                now += post;
                AcPacer_SubframeRecordPresent(&p, now);
                (void)AcPacer_DrainVBlanks(&p, now);
            }
            presents++;

            if (has_prev && presents > 5) {
                if (world <= prev_world) {
                    bad_deltas++;
                }
            }
            prev_world = world;
            has_prev = 1;
        }
        (void)AcPacer_SubframeFinish(&p, now);
        ticks++;
    }

    {
        double sec = (double)now / 1e9;
        double tick_hz = (double)ticks / sec;
        double fps = (double)presents / sec;
        char msg[160];

        printf("[60       mismatch rep=%.2fHz act=%.2fHz] ticks=%.3fHz fps=%.2f fallback=%d\n",
               (double)reported_hz, (double)actual_hz, tick_hz, fps, p.vsync_fallback);

        snprintf(msg, sizeof(msg), "mismatch rep=%.2f act=%.2f fps %.2f capped near 60", reported_hz, actual_hz, fps);
        check(fabs(fps - (double)reported_hz) <= 1.0, msg);

        snprintf(msg, sizeof(msg), "mismatch rep=%.2f act=%.2f tick_hz %.3f near 22.003", reported_hz, actual_hz, tick_hz);
        check(fabs(tick_hz - 22.0027) <= 0.05, msg);

        snprintf(msg, sizeof(msg), "mismatch rep=%.2f act=%.2f no non-positive world-time deltas", reported_hz, actual_hz);
        check(bad_deltas == 0, msg);
    }
}

static void test_blocking_vsync_partial_initial_phase(void) {
    AcPacer p;
    uint64_t now = 0;
    const float display_hz = 59.94006f;
    uint64_t disp_period_ns = (uint64_t)(1000000000.0 / (double)display_hz + 0.5);
    uint64_t next_vblank_ns = 6000000ULL; /* mid-phase on frame 0 */
    const uint64_t sim_ns = 10ULL * 1000000000ULL;
    const uint64_t render_cost_ns = 1500000ULL;
    int presents = 0;
    int ticks = 0;
    int has_prev = 0;
    double prev_world = 0.0;
    double min_delta = 1e9;
    double max_delta = 0.0;
    int bad_deltas = 0;

    AcPacer_Init(&p);
    while (now < sim_ns) {
        int num = 0, den = 1;
        AcPacer_SubframeBegin(&p, AC_FPS_60, 0, 1, display_hz, now);
        while (AcPacer_SubframeNext(&p, now, &num, &den)) {
            uint64_t pre = AcPacer_SubframePreSleepNs(&p, now);
            uint64_t post;
            int vbs = 0;
            double world = (double)ticks + (double)num / (double)den;

            now += pre + render_cost_ns;
            while (next_vblank_ns <= now) {
                next_vblank_ns += disp_period_ns;
            }
            now = next_vblank_ns;
            next_vblank_ns += disp_period_ns;

            post = AcPacer_SubframeAfterPresent(&p, now, &vbs);
            check(post == 0, "blocking vsync with partial initial phase should not post-sleep");
            presents++;

            if (has_prev && presents > 10) {
                double d = world - prev_world;
                if (d < min_delta) min_delta = d;
                if (d > max_delta) max_delta = d;
                if (d <= 0.0) bad_deltas++;
            }
            prev_world = world;
            has_prev = 1;
        }
        (void)AcPacer_SubframeFinish(&p, now);
        ticks++;
    }

    {
        double sec = (double)now / 1e9;
        double fps = (double)presents / sec;
        double spread = max_delta - min_delta;
        printf("[60       partial phase @59.94Hz] fps=%.2f fallback=%d spread=%.5f\n",
               fps, p.vsync_fallback, spread);
        check(p.vsync_fallback == 0, "partial initial phase must not trigger false vsync fallback");
        check(fabs(fps - (double)display_hz) <= 1.0, "partial initial phase stays near 59.94 FPS");
        check(bad_deltas == 0, "partial initial phase has no non-positive world-time deltas");
        check(spread <= 3.0 / 1024.0, "partial initial phase spread <= 3/1024");
    }
}

static void test_ps1_slowdown(void) {
    AcPacer p;
    uint64_t now = 0;
    uint64_t vblanks = 0;
    uint64_t t_quiet = AcPacer_EstimatePs1TickNs(40000ULL, 900000ULL);
    uint64_t t_gpu = AcPacer_EstimatePs1TickNs(40000ULL, 3500000ULL);
    uint64_t t_cpu = AcPacer_EstimatePs1TickNs(180000ULL, 900000ULL);
    uint64_t t_clamp = AcPacer_EstimatePs1TickNs(10000000ULL, 50000000ULL);
    int i;

    printf("[PS1 slowdown] quiet=%.2f ms gpu=%.2f ms cpu=%.2f ms clamp=%.2f ms\n",
           (double)t_quiet / 1e6, (double)t_gpu / 1e6, (double)t_cpu / 1e6, (double)t_clamp / 1e6);
    check(t_quiet == AC_COMBAT_TICK_NS, "quiet frame stays at 22.00 Hz");
    check(t_gpu >= 64000000ULL && t_gpu <= 66000000ULL, "heavy GPU explosion load stretches tick to ~65 ms");
    check(t_cpu >= 63000000ULL && t_cpu <= 66000000ULL, "heavy CPU+GTE load stretches tick to ~64 ms");
    check(t_clamp == AC_PS1_SLOWDOWN_MAX_TICK_NS, "extreme load clamps at 250 ms safety floor");

    AcPacer_Init(&p);
    AcPacer_SetCombatTickNs(&p, t_gpu);
    for (i = 0; i < 20; i++) {
        uint64_t sleep_ns = 0;
        (void)AcPacer_CombatTickWaitBegin(&p, now, 0, &sleep_ns);
        now += sleep_ns;
        vblanks += (uint64_t)AcPacer_DrainVBlanks(&p, p.tick_end_ns);
    }
    {
        double expected_vb = 20.0 * (double)t_gpu / (double)AC_VBLANK_PERIOD_NS;
        double err = fabs((double)vblanks - expected_vb);
        printf("[PS1 slowdown] 20 stretched ticks: %.2f ms total, vblanks=%llu (exp %.1f)\n",
               (double)now / 1e6, (unsigned long long)vblanks, expected_vb);
        check(err <= 2.0, "stretched ticks drain expected vblanks without drops");
    }
}

int main(void) {
    int modes[] = { AC_FPS_30, AC_FPS_60, AC_FPS_120, AC_FPS_UNLOCKED };
    float hz_list[] = { 59.94006f, 60.0f, 120.0f, 144.0f, 165.0f };
    size_t mi, hi;

    test_original_mode(1);
    test_original_mode(0);

    for (mi = 0; mi < sizeof(modes) / sizeof(modes[0]); mi++) {
        test_fast_mode(modes[mi]);
        for (hi = 0; hi < sizeof(hz_list) / sizeof(hz_list[0]); hi++) {
            test_interp_mode(modes[mi], 1, hz_list[hi]);
        }
        test_interp_mode(modes[mi], 0, 60.0f);
    }

    test_stall_recovery();
    test_mailbox_guard();
    test_nonblocking_variable_render(AC_FPS_60, 59.96f);
    test_nonblocking_variable_render(AC_FPS_60, 120.0f);
    test_nonblocking_variable_render(AC_FPS_30, 60.0f);
    test_nonblocking_variable_render(AC_FPS_120, 60.0f);
    test_mismatched_higher_hz_vsync(59.96f, 120.0f);
    test_mismatched_higher_hz_vsync(59.96f, 144.0f);
    test_blocking_vsync_partial_initial_phase();
    test_ps1_slowdown();

    if (g_fails == 0) {
        printf("pacer_test: ALL CHECKS PASSED\n");
        return 0;
    }
    fprintf(stderr, "pacer_test: %d FAILED\n", g_fails);
    return 1;
}
