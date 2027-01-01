#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        exit(1); \
    } \
} while (0)

#include <string.h>
#include <SDL3/SDL.h>

#include "host/config.h"
#include "host/host.h"
#include "host/input.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Minimal stubs so tests/input_test.c links host/input.c without the full runtime. */
unsigned long long Host_VBlankCount(void) { return 0; }
int Host_DiagInput(void) { return 0; }
void Host_Log(const char *fmt, ...) { (void)fmt; }
int Host_EmblemHoldsKeyboard(const bool *keys) { (void)keys; return 0; }

static void test_deadzone(void) {
    int dz_pct = 10;
    int dz = (dz_pct * 32767) / 100;
    int deg;
    for (deg = 0; deg < 360; deg += 15) {
        double rad = (double)deg * (M_PI / 180.0);
        int rx = (int)lround(cos(rad) * (double)(dz - 50));
        int ry = (int)lround(sin(rad) * (double)(dz - 50));
        int ox = -1, oy = -1;
        Host_InputRescaleStick2D(rx, ry, dz_pct, 0, &ox, &oy);
        CHECK(ox == 0 && oy == 0);
        Host_InputRescaleStick2D(rx, ry, dz_pct, 1, &ox, &oy);
        CHECK(ox == 0 && oy == 0);
    }
    printf("[PASS] deadzone_radial_zero\n");
}

static void test_rescale_360_sweep(int tilt_pct, int curve) {
    const int dz_pct = 10;
    const int dz = (dz_pct * 32767) / 100;
    const int outer = 30500;
    const double raw_r = (double)dz + (double)(outer - dz) * ((double)tilt_pct / 100.0);
    double prev_ang = 0.0;
    double min_mag = 1e9;
    double max_mag = 0.0;
    int deg;

    for (deg = 0; deg <= 360; deg++) {
        double rad = (double)deg * (M_PI / 180.0);
        int rx = (int)lround(cos(rad) * raw_r);
        int ry = (int)lround(sin(rad) * raw_r);
        int ox = 0, oy = 0;
        double mag, ang, step;

        Host_InputRescaleStick2D(rx, ry, dz_pct, curve, &ox, &oy);
        CHECK(ox >= -4096 && ox <= 4096);
        CHECK(oy >= -4096 && oy <= 4096);
        mag = sqrt((double)ox * (double)ox + (double)oy * (double)oy);
        CHECK(mag > 0.0);
        if (mag < min_mag) min_mag = mag;
        if (mag > max_mag) max_mag = mag;

        ang = atan2((double)oy, (double)ox) * (180.0 / M_PI);
        if (ang < 0.0) ang += 360.0;
        if (deg > 0) {
            /* Unwrap across the 360 -> 0 seam. */
            step = ang - prev_ang;
            while (step < -180.0) step += 360.0;
            while (step >  180.0) step -= 360.0;
            CHECK(step >= -0.05); /* strictly monotonic up to 1-LSB integer rounding */
            CHECK(step <= 2.5);   /* jump-free: no axial-deadzone snapping */
        }
        prev_ang = ang;
    }

    /* Radial magnitude must stay consistent all the way around 360 degrees. */
    CHECK(max_mag - min_mag <= 6.0);
    printf("[PASS] rescale_360 tilt=%3d%% curve=%d mag=[%.1f..%.1f]\n",
           tilt_pct, curve, min_mag, max_mag);
}

static void test_radial_monotonicity(void) {
    static const double k_angles[] = { 0.0, 15.0, 22.5, 45.0, 67.5, 90.0, 135.0, 210.0, 315.0 };
    const int dz_pct = 10;
    const int dz = (dz_pct * 32767) / 100;
    const int outer = 30500;
    const int tilts[] = { 0, 15, 50, 100 };
    size_t ai, ti;
    int curve;

    for (curve = 0; curve <= 1; curve++) {
        for (ai = 0; ai < sizeof(k_angles) / sizeof(k_angles[0]); ai++) {
            double rad = k_angles[ai] * (M_PI / 180.0);
            double prev_mag = -1.0;
            for (ti = 0; ti < 4; ti++) {
                double raw_r = (double)dz + (double)(outer - dz) * ((double)tilts[ti] / 100.0);
                int rx = (int)lround(cos(rad) * raw_r);
                int ry = (int)lround(sin(rad) * raw_r);
                int ox = 0, oy = 0;
                double mag;
                Host_InputRescaleStick2D(rx, ry, dz_pct, curve, &ox, &oy);
                mag = sqrt((double)ox * (double)ox + (double)oy * (double)oy);
                if (tilts[ti] == 0) {
                    CHECK(mag == 0.0);
                } else {
                    CHECK(mag > prev_mag);
                }
                if (tilts[ti] == 100) {
                    CHECK(mag >= 4094.0 && mag <= 4097.0);
                }
                prev_mag = mag;
            }
        }
    }
    printf("[PASS] radial_monotonicity\n");
}

static void test_move_octants(void) {
    static const int k_mags[] = { 200, 4096 };
    static const struct {
        double deg;
        int expected;
    } k_centers[] = {
        {   0.0, AC1_OCT_FWD },
        {  45.0, AC1_OCT_FWD_LEFT },
        {  90.0, AC1_OCT_LEFT },
        { 135.0, AC1_OCT_BACK_LEFT },
        { 180.0, AC1_OCT_BACK },
        { 225.0, AC1_OCT_BACK_RIGHT },
        { 270.0, AC1_OCT_RIGHT },
        { 315.0, AC1_OCT_FWD_RIGHT },
    };
    static const double k_bounds[] = { 22.5, 67.5, 112.5, 157.5, 202.5, 247.5, 292.5, 337.5 };
    size_t mi, i;
    int deg;

    CHECK(Ac1_MoveOctant(0, 0) == AC1_OCT_NONE);

    for (mi = 0; mi < sizeof(k_mags) / sizeof(k_mags[0]); mi++) {
        int mag = k_mags[mi];

        for (i = 0; i < 8; i++) {
            double rad = k_centers[i].deg * (M_PI / 180.0);
            int32_t fwd = (int32_t)lround(cos(rad) * (double)mag);
            int32_t left = (int32_t)lround(sin(rad) * (double)mag);
            CHECK(Ac1_MoveOctant(fwd, left) == k_centers[i].expected);
        }

        /* Verify both sides of each +/-22.5 deg sector boundary. */
        for (i = 0; i < 8; i++) {
            double b = k_bounds[i];
            double r_lo = (b - 0.5) * (M_PI / 180.0);
            double r_hi = (b + 0.5) * (M_PI / 180.0);
            int32_t f_lo = (int32_t)lround(cos(r_lo) * (double)mag);
            int32_t l_lo = (int32_t)lround(sin(r_lo) * (double)mag);
            int32_t f_hi = (int32_t)lround(cos(r_hi) * (double)mag);
            int32_t l_hi = (int32_t)lround(sin(r_hi) * (double)mag);
            int exp_lo = (int)i;
            int exp_hi = (int)((i + 1u) % 8u);
            CHECK(Ac1_MoveOctant(f_lo, l_lo) == exp_lo);
            CHECK(Ac1_MoveOctant(f_hi, l_hi) == exp_hi);
        }
    }

    /* Full 360-degree sweep at mag=4096. */
    for (deg = 0; deg < 360; deg++) {
        double rad = (double)deg * (M_PI / 180.0);
        int32_t fwd = (int32_t)lround(cos(rad) * 4096.0);
        int32_t left = (int32_t)lround(sin(rad) * 4096.0);
        int exp_oct = ((int)floor(((double)deg + 22.5) / 45.0)) % 8;
        CHECK(Ac1_MoveOctant(fwd, left) == exp_oct);
    }
    printf("[PASS] move_octant_boundaries\n");
}

static void feed_mouse_motion(float dx, float dy) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_MOUSE_MOTION;
    ev.motion.xrel = dx;
    ev.motion.yrel = dy;
    Host_InputHandleEvent(&ev);
}

static void feed_key_down(SDL_Scancode sc) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.scancode = sc;
    ev.key.repeat = false;
    Host_InputHandleEvent(&ev);
}

static void feed_mouse_btn_down(Uint8 btn) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    ev.button.button = btn;
    Host_InputHandleEvent(&ev);
}

static void feed_mouse_wheel(float y) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_MOUSE_WHEEL;
    ev.wheel.y = y;
    Host_InputHandleEvent(&ev);
}

static void test_mouse_aim_clamps_and_sens(void) {
    int yoff = 0, poff = 0;

    Host_InputOnFocusGained();
    Host_InputSetCombatMode(1);
    Host_InputSetMouseAim(1, 10, 0); /* scale = 2.0 */
    Host_InputSetMouseCaptured(1);
    CHECK(Host_InputShouldCaptureMouse() == 1);

    /* Non-SP combat mode (LAN=2) must never capture mouse or activate mouse aim. */
    Host_InputSetCombatMode(2);
    CHECK(Host_InputShouldCaptureMouse() == 0);
    Host_MouseAimTick(1, 0, 0);
    CHECK(Host_MouseAimIsActive() == 0);

    Host_InputSetCombatMode(1);
    Host_InputSetMouseCaptured(1);
    Host_MouseAimReset();
    Host_MouseAimTick(1, 0, 0);
    CHECK(Host_MouseAimIsActive() == 1);

    /* Sensitivity 10 -> 2.0 units per pixel; +dx right decreases yaw_off, +dy down increases pitch_off. */
    feed_mouse_motion(50.0f, 30.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == -100 && poff == 60);

    /* Invert Y flips pitch direction. */
    Host_InputSetMouseAim(1, 10, 1);
    feed_mouse_motion(0.0f, 20.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == -100 && poff == 20);

    /* 3rd-person clamps: yaw +-1365, pitch total +-768. */
    Host_InputSetMouseAim(1, 10, 0);
    feed_mouse_motion(-2000.0f, 2000.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == 1365 && poff == 768);

    feed_mouse_motion(4000.0f, -4000.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == -1365 && poff == -768);

    /* Pitch offset is clamped relative to current_ac_pitch so ac_pitch + pitch_off stays in [-768, 768]. */
    feed_mouse_motion(0.0f, 2000.0f);
    Host_MouseAimTick(1, 0, 300);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(300 + poff == 768);

    /* Cockpit clamps: yaw +-512, pitch +-400. */
    feed_mouse_motion(-2000.0f, 2000.0f);
    Host_MouseAimTick(1, 1, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == 512 && poff == 400);

    feed_mouse_motion(4000.0f, -4000.0f);
    Host_MouseAimTick(1, 1, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == -512 && poff == -400);

    Host_MouseAimReset();
    Host_InputSetMouseCaptured(0);
    Host_InputSetCombatMode(0);
    printf("[PASS] mouse_aim_clamps_and_sens\n");
}

static void run_yaw_convergence_case(int accel, int max_vel, int init_off) {
    int ac_yaw = 1000;
    int vel = 0;
    int yoff = 0, poff = 0;
    int world_cam_start;
    int tick;
    int settled = 0;

    Host_InputOnFocusGained();
    Host_InputSetCombatMode(1);
    Host_InputSetMouseAim(1, 10, 0); /* scale = 2.0 */
    Host_InputSetMouseCaptured(1);
    Host_MouseAimReset();
    Host_MouseAimTick(1, 0, 0);
    feed_mouse_motion(-(float)init_off * 0.5f, 0.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == init_off);
    world_cam_start = ac_yaw + yoff;

    for (tick = 0; tick < 600; tick++) {
        int prev_vel = vel;
        int target = Host_MouseAimSteerYaw(accel, max_vel, vel, 0);
        if (vel < target) {
            int next = vel + accel;
            vel = (next > target) ? target : next;
        } else if (vel > target) {
            int next = vel - accel;
            vel = (next < target) ? target : next;
        }
        if (vel > max_vel) vel = max_vel;
        if (vel < -max_vel) vel = -max_vel;
        CHECK(abs(vel) <= max_vel);
        CHECK(abs(vel - prev_vel) <= accel);

        ac_yaw += vel;
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);

        /* World camera angle stays constant (within 1 LSB rounding). */
        CHECK(abs((ac_yaw + yoff) - world_cam_start) <= 1);
        /* Zero overshoot past 0. */
        if (init_off > 0) CHECK(yoff >= 0);
        if (init_off < 0) CHECK(yoff <= 0);

        if (yoff == 0 && vel == 0) {
            settled = 1;
            break;
        }
    }
    CHECK(settled);
    CHECK(ac_yaw == world_cam_start);
}

static void test_mouse_aim_convergence(void) {
    static const int k_offsets[] = { 5, -5, 41, -41, 100, -100, 512, -512, 1365, -1365 };
    size_t i;
    int pitch, pvel, p_settled, tick, yoff, poff;
    float manual_off;

    for (i = 0; i < sizeof(k_offsets) / sizeof(k_offsets[0]); i++) {
        run_yaw_convergence_case(4, 20, k_offsets[i]);  /* heavy tank */
        run_yaw_convergence_case(12, 60, k_offsets[i]); /* light biped */
    }

    /* Pitch convergence (accel=8, decel=16, max_vel=0x30, clamp +-0x300). */
    for (i = 0; i < sizeof(k_offsets) / sizeof(k_offsets[0]); i++) {
        int off = k_offsets[i];
        int world_pitch_start;
        if (off > 0x300) off = 0x300;
        if (off < -0x300) off = -0x300;
        pitch = 0;
        pvel = 0;
        p_settled = 0;
        Host_MouseAimReset();
        Host_MouseAimTick(1, 0, 0);
        feed_mouse_motion(0.0f, (float)off * 0.5f);
        Host_MouseAimTick(1, 0, 0);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        world_pitch_start = pitch + poff;

        for (tick = 0; tick < 200; tick++) {
            int old_p = pitch;
            int target = Host_MouseAimSteerPitch(8, 0x30, pvel, 0);
            if (target > 0) {
                if (pvel < target) { pvel += 8; if (pvel > target) pvel = target; }
                else if (pvel > target) { pvel -= 16; if (pvel < target) pvel = target; }
            } else if (target < 0) {
                if (pvel > target) { pvel -= 8; if (pvel < target) pvel = target; }
                else if (pvel < target) { pvel += 16; if (pvel > target) pvel = target; }
            } else if (pvel > 0) {
                pvel -= 16; if (pvel < 0) pvel = 0;
            } else if (pvel < 0) {
                pvel += 16; if (pvel > 0) pvel = 0;
            }
            pitch += pvel;
            if (pitch > 0x300) { pitch = 0x300; pvel = 0; }
            if (pitch < -0x300) { pitch = -0x300; pvel = 0; }
            Host_MouseAimOnAcPitched(pitch - old_p);
            Host_MouseAimGetCameraOffset(&yoff, &poff);
            CHECK(abs((pitch + poff) - world_pitch_start) <= 1);
            if (off > 0) CHECK(poff >= 0);
            if (off < 0) CHECK(poff <= 0);
            if (poff == 0 && pvel == 0) {
                p_settled = 1;
                break;
            }
        }
        CHECK(p_settled);
    }

    /* Manual override decays offset by 0.75 per tick down to 0 while returning manual target. */
    manual_off = 400.0f;
    for (tick = 0; tick < 40; tick++) {
        int t = Host_MouseAimStepAxis(&manual_off, 8, 40, 0, 4096);
        CHECK(t == 40);
    }
    CHECK(manual_off == 0.0f);

    Host_MouseAimReset();
    Host_InputSetMouseCaptured(0);
    Host_InputSetCombatMode(0);
    printf("[PASS] mouse_aim_convergence\n");
}

static int step_yaw_vel(int vel, int target, int accel, int max_vel) {
    if (vel < target) {
        int next = vel + accel;
        vel = (next > target) ? target : next;
    } else if (vel > target) {
        int next = vel - accel;
        vel = (next < target) ? target : next;
    }
    if (vel > max_vel) vel = max_vel;
    if (vel < -max_vel) vel = -max_vel;
    return vel;
}

static int step_pitch_vel(int pvel, int target) {
    if (target > 0) {
        if (pvel < target) { pvel += 8; if (pvel > target) pvel = target; }
        else if (pvel > target) { pvel -= 16; if (pvel < target) pvel = target; }
    } else if (target < 0) {
        if (pvel > target) { pvel -= 8; if (pvel < target) pvel = target; }
        else if (pvel < target) { pvel += 16; if (pvel > target) pvel = target; }
    } else if (pvel > 0) {
        pvel -= 16; if (pvel < 0) pvel = 0;
    } else if (pvel < 0) {
        pvel += 16; if (pvel > 0) pvel = 0;
    }
    return pvel;
}

static void test_mouse_aim_controller_no_drift(void) {
    int tick, vel, pvel, pitch, ac_yaw, yoff, poff, world_cam_start, settled;

    Host_InputOnFocusGained();
    Host_InputSetCombatMode(1);
    Host_InputSetMouseAim(1, 10, 0); /* scale = 2.0 */
    Host_InputSetMouseCaptured(1);

    /* 1. Controller yaw turn + release coast-down must never create offset or reverse drift. */
    Host_MouseAimReset();
    Host_MouseAimTick(1, 0, 0);
    CHECK(Host_MouseAimIsActive() == 1);
    CHECK(Host_MouseAimOwnsCamera() == 0);
    vel = 0;
    for (tick = 0; tick < 20; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 4096);
        vel = step_yaw_vel(vel, target, 12, 60);
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(yoff == 0);
        CHECK(Host_MouseAimOwnsCamera() == 0);
    }
    CHECK(vel == 60);
    for (tick = 0; tick < 40; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(yoff == 0);
        CHECK(vel >= 0);
        CHECK(Host_MouseAimOwnsCamera() == 0);
    }
    CHECK(vel == 0);

    /* 2. Controller pitch + release coast-down in cockpit view past +-400 must stay at poff == 0. */
    Host_MouseAimReset();
    pitch = 0;
    pvel = 0;
    for (tick = 0; tick < 20; tick++) {
        int old_p = pitch;
        int target;
        Host_MouseAimTick(1, 1, pitch);
        target = Host_MouseAimSteerPitch(8, 0x30, pvel, 4096);
        pvel = step_pitch_vel(pvel, target);
        pitch += pvel;
        if (pitch > 0x300) { pitch = 0x300; pvel = 0; }
        if (pitch < -0x300) { pitch = -0x300; pvel = 0; }
        Host_MouseAimOnAcPitched(pitch - old_p);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(poff == 0);
        CHECK(Host_MouseAimOwnsCamera() == 0);
    }
    CHECK(pitch > 400);
    /* Releasing from cockpit pitch > 400 with non-zero velocity coasts down with poff == 0. */
    pitch = 500;
    pvel = 0x30;
    for (tick = 0; tick < 30; tick++) {
        int old_p = pitch;
        int target;
        Host_MouseAimTick(1, 1, pitch);
        target = Host_MouseAimSteerPitch(8, 0x30, pvel, 0);
        pvel = step_pitch_vel(pvel, target);
        pitch += pvel;
        if (pitch > 0x300) { pitch = 0x300; pvel = 0; }
        if (pitch < -0x300) { pitch = -0x300; pvel = 0; }
        Host_MouseAimOnAcPitched(pitch - old_p);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(poff == 0);
        CHECK(pvel >= 0);
        CHECK(Host_MouseAimOwnsCamera() == 0);
    }
    CHECK(pvel == 0);

    /* 3. Mouse-to-controller handoff mid-offset decays both axes and releases camera ownership. */
    Host_MouseAimReset();
    Host_MouseAimTick(1, 0, 0);
    feed_mouse_motion(-200.0f, 100.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == 400);
    CHECK(poff == 200);
    CHECK(Host_MouseAimOwnsCamera() == 1);
    vel = 0;
    pvel = 0;
    for (tick = 0; tick < 2; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 0);
        int pt = Host_MouseAimSteerPitch(8, 0x30, pvel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        pvel = step_pitch_vel(pvel, pt);
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimOnAcPitched(pvel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(yoff >= 0);
        CHECK(poff >= 0);
    }
    /* Horizontal-only controller turn clears both yaw and pitch camera ownership. */
    for (tick = 0; tick < 2; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 4096);
        int pt = Host_MouseAimSteerPitch(8, 0x30, pvel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        pvel = step_pitch_vel(pvel, pt);
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimOnAcPitched(pvel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(yoff >= 0);
        CHECK(poff >= 0);
    }
    for (tick = 0; tick < 40; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 0);
        int pt = Host_MouseAimSteerPitch(8, 0x30, pvel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        pvel = step_pitch_vel(pvel, pt);
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimOnAcPitched(pvel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        CHECK(yoff >= 0);
        CHECK(poff >= 0);
    }
    CHECK(yoff == 0);
    CHECK(poff == 0);
    CHECK(vel == 0);
    CHECK(pvel == 0);
    CHECK(Host_MouseAimOwnsCamera() == 0);

    /* 4. Controller-to-mouse handoff converges accurately, and ClearPitch resets pitch offset. */
    Host_MouseAimReset();
    Host_MouseAimTick(1, 0, 0);
    vel = 0;
    ac_yaw = 500;
    for (tick = 0; tick < 10; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 4096);
        vel = step_yaw_vel(vel, target, 12, 60);
        ac_yaw += vel;
        Host_MouseAimOnAcTurned(vel);
    }
    for (tick = 0; tick < 20; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        ac_yaw += vel;
        Host_MouseAimOnAcTurned(vel);
    }
    CHECK(vel == 0);
    feed_mouse_motion(-100.0f, 0.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(yoff == 200);
    CHECK(Host_MouseAimOwnsCamera() == 1);
    world_cam_start = ac_yaw + yoff;
    settled = 0;
    for (tick = 0; tick < 200; tick++) {
        int target = Host_MouseAimSteerYaw(12, 60, vel, 0);
        vel = step_yaw_vel(vel, target, 12, 60);
        ac_yaw += vel;
        Host_MouseAimOnAcTurned(vel);
        Host_MouseAimGetCameraOffset(&yoff, &poff);
        if (yoff == 0 && vel == 0) {
            settled = 1;
            break;
        }
    }
    CHECK(settled);
    CHECK(ac_yaw == world_cam_start);

    feed_mouse_motion(0.0f, 100.0f);
    Host_MouseAimTick(1, 0, 0);
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(poff == 200);
    Host_MouseAimClearPitch();
    Host_MouseAimGetCameraOffset(&yoff, &poff);
    CHECK(poff == 0);
    CHECK(Host_MouseAimSteerPitch(8, 0x30, 0, 0) == 0);

    Host_MouseAimReset();
    Host_InputSetMouseCaptured(0);
    Host_InputSetCombatMode(0);
    printf("[PASS] mouse_aim_controller_no_drift\n");
}

static void test_rebind_state_machine(void) {
    int code = -999;

    Host_InputCancelRebind();
    CHECK(Host_InputIsRebinding() == 0);

    /* Key bind (first Enter is swallowed as confirm key until released/ready). */
    Host_InputBeginRebind();
    CHECK(Host_InputIsRebinding() == 1);
    feed_key_down(SDL_SCANCODE_RETURN);
    CHECK(Host_InputIsRebinding() == 1);
    CHECK(Host_InputPollRebind(&code) == 0);
    feed_key_down(SDL_SCANCODE_F);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 1 && code == SDL_SCANCODE_F);
    CHECK(Host_InputPollRebind(&code) == 0);

    /* Mouse button bind. */
    Host_InputBeginRebind();
    feed_mouse_btn_down(SDL_BUTTON_RIGHT);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_BIND_MOUSE_RIGHT);

    /* Mouse wheel bind. */
    Host_InputBeginRebind();
    feed_mouse_wheel(1.0f);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_BIND_WHEEL_UP);

    Host_InputBeginRebind();
    feed_mouse_wheel(-1.0f);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_BIND_WHEEL_DOWN);

    /* Delete clears to AC_BIND_NONE with result 2. */
    Host_InputBeginRebind();
    feed_key_down(SDL_SCANCODE_DELETE);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 2 && code == AC_BIND_NONE);

    /* Escape cancels with result -1. */
    Host_InputBeginRebind();
    feed_key_down(SDL_SCANCODE_ESCAPE);
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == -1 && code == AC_BIND_NONE);

    /* Explicit cancel resets cleanly. */
    Host_InputBeginRebind();
    CHECK(Host_InputIsRebinding() == 1);
    Host_InputCancelRebind();
    CHECK(Host_InputIsRebinding() == 0);
    CHECK(Host_InputPollRebind(&code) == 0);
    printf("[PASS] rebind_state_machine\n");
}

static void test_kbm_menu_mapping(void) {
    /* PS1 button bit order matching host/input.c. */
    enum {
        BTN_SELECT   = (1u << 0),
        BTN_START    = (1u << 3),
        BTN_UP       = (1u << 4),
        BTN_RIGHT    = (1u << 5),
        BTN_DOWN     = (1u << 6),
        BTN_LEFT     = (1u << 7),
        BTN_L2       = (1u << 8),
        BTN_R2       = (1u << 9),
        BTN_L1       = (1u << 10),
        BTN_R1       = (1u << 11),
        BTN_TRIANGLE = (1u << 12),
        BTN_CIRCLE   = (1u << 13),
        BTN_CROSS    = (1u << 14),
        BTN_SQUARE   = (1u << 15)
    };
    const int classic[AC_KBM_ACT_COUNT] = {
        SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_TAB, SDL_SCANCODE_LSHIFT,
        SDL_SCANCODE_X, SDL_SCANCODE_Z, SDL_SCANCODE_S, SDL_SCANCODE_A,
        SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE
    };
    const int wasd_mouse[AC_KBM_ACT_COUNT] = {
        SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_J, SDL_SCANCODE_L,
        SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_I, SDL_SCANCODE_K,
        AC_BIND_MOUSE_RIGHT, SDL_SCANCODE_SPACE, SDL_SCANCODE_E, AC_BIND_MOUSE_LEFT,
        SDL_SCANCODE_RETURN, SDL_SCANCODE_TAB
    };
    int custom[AC_KBM_ACT_COUNT];
    bool keys[SDL_SCANCODE_COUNT];

    /* Classic preset (mouse_aim=0). */
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_UP] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_UP);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_DOWN] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_DOWN);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_LEFT] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_LEFT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_RIGHT] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_RIGHT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_Q] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_L1);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_E] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_R1);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_TAB] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_L2);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_LSHIFT] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_R2);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_Z] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_CROSS);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_X] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_CIRCLE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_S] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_TRIANGLE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_A] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_SQUARE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_RETURN] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_START);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_SPACE] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_SELECT);

    /* WASD + Mouse preset (mouse_aim=1). */
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_W] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_UP);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_S] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_DOWN);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_A] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_LEFT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_D] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_RIGHT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_J] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_L1);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_L] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_R1);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_I] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_L2);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_K] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_R2);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_SPACE] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_CROSS);
    memset(keys, 0, sizeof(keys));
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, (1u << SDL_BUTTON_RIGHT), 0, 0) == BTN_CIRCLE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_E] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_TRIANGLE);
    memset(keys, 0, sizeof(keys));
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, (1u << SDL_BUTTON_LEFT), 0, 0) == BTN_SQUARE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_RETURN] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_START);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_TAB] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_SELECT);

    /* Unbound arrow keys still fall back to D-pad without colliding. */
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_UP] = true;
    keys[SDL_SCANCODE_LEFT] = true;
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == (BTN_UP | BTN_LEFT));

    /* Custom WASD without mouse (mouse_aim=0): STRAFE=A/D -> LEFT/RIGHT, TURN=J/L -> L1/R1. */
    memcpy(custom, wasd_mouse, sizeof(custom));
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_A] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_LEFT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_D] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_RIGHT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_J] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_L1);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_L] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_R1);

    /* Unbound BOOST/ACTION fall back to Z/X; bound UP arrow does not double-fire BTN_UP. */
    custom[AC_KBM_BOOST] = AC_BIND_NONE;
    custom[AC_KBM_ACTION] = AC_BIND_NONE;
    custom[AC_KBM_LOOK_UP] = SDL_SCANCODE_UP;
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_Z] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_CROSS);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_X] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_CIRCLE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_UP] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_L2);

    /* Unbound Backspace -> BTN_CIRCLE, unshifted '=' -> BTN_CROSS (Shift+'=' ignored). */
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_BACKSPACE] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_CIRCLE);
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_CIRCLE);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_EQUALS] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_CROSS);
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == BTN_CROSS);
    keys[SDL_SCANCODE_LSHIFT] = true;
    /* In classic preset, LSHIFT is bound to LOOK_DN (BTN_R2); Shift+'=' must NOT fire BTN_CROSS. */
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == BTN_R2);
    CHECK(Host_InputMapKbmMenu(wasd_mouse, 1, keys, 0, 0, 0) == 0);
    keys[SDL_SCANCODE_LSHIFT] = false;
    keys[SDL_SCANCODE_RSHIFT] = true;
    CHECK(Host_InputMapKbmMenu(classic, 0, keys, 0, 0, 0) == 0);

    /* Bound Backspace / '=' do not double-fire fallback buttons. */
    memcpy(custom, classic, sizeof(custom));
    custom[AC_KBM_CAMERA] = SDL_SCANCODE_BACKSPACE;
    custom[AC_KBM_CHANGE] = SDL_SCANCODE_EQUALS;
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_BACKSPACE] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_SELECT);
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_EQUALS] = true;
    CHECK(Host_InputMapKbmMenu(custom, 0, keys, 0, 0, 0) == BTN_TRIANGLE);
    printf("[PASS] kbm_menu_mapping\n");
}

static void feed_text_input(const char *s) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_TEXT_INPUT;
    ev.text.text = s;
    Host_InputHandleEvent(&ev);
}

static void feed_text_key_down_mod(SDL_Scancode sc, SDL_Keymod mod, bool repeat) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.scancode = sc;
    ev.key.mod = mod;
    ev.key.repeat = repeat;
    Host_InputHandleEvent(&ev);
}

static void feed_text_key_down(SDL_Scancode sc, bool repeat) {
    feed_text_key_down_mod(sc, SDL_KMOD_NONE, repeat);
}

static void test_text_input_queue(void) {
    HostTextEvent tev;
    bool keys[SDL_SCANCODE_COUNT];

    Host_InputOnFocusGained();
    Host_TextInputStop();
    CHECK(Host_TextInputIsActive() == 0);
    CHECK(Host_TextInputCapturesEscape() == 0);

    /* Inactive mode ignores text and key events. */
    feed_text_input("X");
    feed_text_key_down(SDL_SCANCODE_BACKSPACE, false);
    CHECK(Host_TextInputPoll(&tev) == 0);

    /* Start without ESC capture: filters non-printable chars and does not queue Escape. */
    Host_TextInputStart(0);
    CHECK(Host_TextInputIsActive() == 1);
    CHECK(Host_TextInputCapturesEscape() == 0);
    feed_text_key_down(SDL_SCANCODE_ESCAPE, false);
    feed_text_input("A1-z\n");
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_NONE && tev.ch == 'A');
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_NONE && tev.ch == '1');
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_NONE && tev.ch == '-');
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_NONE && tev.ch == 'z');
    CHECK(Host_TextInputPoll(&tev) == 0);

    /* Start with CAPTURE_ESC clears stale events and queues edit keys properly. */
    feed_text_input("Z");
    Host_TextInputStart(HOST_TEXT_FLAG_CAPTURE_ESC);
    CHECK(Host_TextInputCapturesEscape() == 1);
    CHECK(Host_TextInputPoll(&tev) == 0);
    feed_text_key_down(SDL_SCANCODE_ESCAPE, false);
    feed_text_key_down(SDL_SCANCODE_BACKSPACE, false);
    feed_text_key_down(SDL_SCANCODE_BACKSPACE, true);
    feed_text_key_down(SDL_SCANCODE_DELETE, false);
    feed_text_key_down(SDL_SCANCODE_RETURN, false);
    feed_text_key_down(SDL_SCANCODE_RETURN, true);
    feed_text_key_down(SDL_SCANCODE_KP_ENTER, false);
    feed_text_key_down(SDL_SCANCODE_END, false);
    feed_text_key_down(SDL_SCANCODE_END, true);
    feed_text_key_down_mod(SDL_SCANCODE_RETURN, SDL_KMOD_CTRL, false);
    feed_text_key_down_mod(SDL_SCANCODE_RETURN, SDL_KMOD_CTRL, true);
    feed_text_key_down_mod(SDL_SCANCODE_KP_ENTER, SDL_KMOD_LCTRL, false);
    feed_text_key_down_mod(SDL_SCANCODE_KP_ENTER, SDL_KMOD_LCTRL, true);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_ESCAPE);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_BACKSPACE && tev.ch == 0);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_BACKSPACE && tev.ch == 1);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_DELETE);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_ENTER);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_ENTER);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_END);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_CONFIRM);
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_CONFIRM);
    CHECK(Host_TextInputPoll(&tev) == 0);

    /* Unshifted '=' is suppressed from text queue under ALLOW_ARROWS while '+' still types. */
    Host_TextInputStart(HOST_TEXT_FLAG_CAPTURE_ESC | HOST_TEXT_FLAG_ALLOW_ARROWS);
    feed_text_input("=+");
    CHECK(Host_TextInputPoll(&tev) == 1 && tev.key == HOST_TEXT_KEY_NONE && tev.ch == '+');
    CHECK(Host_TextInputPoll(&tev) == 0);

    /* Arrow-key passthrough and unshifted '=' confirm only enable with HOST_TEXT_FLAG_ALLOW_ARROWS. */
    {
        enum {
            BTN_UP    = (1u << 4),
            BTN_RIGHT = (1u << 5),
            BTN_DOWN  = (1u << 6),
            BTN_LEFT  = (1u << 7),
            BTN_CROSS = (1u << 14)
        };
        memset(keys, 0, sizeof(keys));
        keys[SDL_SCANCODE_UP] = true;
        keys[SDL_SCANCODE_DOWN] = true;
        keys[SDL_SCANCODE_LEFT] = true;
        keys[SDL_SCANCODE_RIGHT] = true;
        CHECK(Host_InputMapTextNav(0, keys) == 0);
        CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_CAPTURE_ESC, keys) == 0);
        CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_ALLOW_ARROWS, keys) ==
              (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT));

        memset(keys, 0, sizeof(keys));
        keys[SDL_SCANCODE_EQUALS] = true;
        CHECK(Host_InputMapTextNav(0, keys) == 0);
        CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_ALLOW_ARROWS, keys) == BTN_CROSS);
        keys[SDL_SCANCODE_LSHIFT] = true;
        CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_ALLOW_ARROWS, keys) == 0);
        keys[SDL_SCANCODE_LSHIFT] = false;
        keys[SDL_SCANCODE_RSHIFT] = true;
        CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_ALLOW_ARROWS, keys) == 0);
    }
    memset(keys, 0, sizeof(keys));
    keys[SDL_SCANCODE_W] = true;
    keys[SDL_SCANCODE_A] = true;
    keys[SDL_SCANCODE_S] = true;
    keys[SDL_SCANCODE_D] = true;
    keys[SDL_SCANCODE_Z] = true;
    keys[SDL_SCANCODE_X] = true;
    keys[SDL_SCANCODE_RETURN] = true;
    keys[SDL_SCANCODE_SPACE] = true;
    CHECK(Host_InputMapTextNav(HOST_TEXT_FLAG_ALLOW_ARROWS, keys) == 0);

    /* Focus loss clears queued events. */
    feed_text_input("Q");
    Host_InputOnFocusLost();
    CHECK(Host_TextInputPoll(&tev) == 0);
    Host_InputOnFocusGained();

    /* TTL auto-expires after 12 polls without KeepAlive. */
    Host_TextInputStart(HOST_TEXT_FLAG_CAPTURE_ESC);
    {
        int i;
        for (i = 0; i < 11; i++) {
            Host_InputPoll(1);
            CHECK(Host_TextInputIsActive() == 1);
        }
        Host_InputPoll(1);
    }
    CHECK(Host_TextInputIsActive() == 0);
    CHECK(Host_TextInputCapturesEscape() == 0);

    /* Stop immediately deactivates and clears queued events. */
    Host_TextInputStart(0);
    feed_text_input("W");
    Host_TextInputStop();
    CHECK(Host_TextInputIsActive() == 0);
    CHECK(Host_TextInputPoll(&tev) == 0);
    printf("[PASS] text_input_queue\n");
}

static void test_touch_state_merge(void) {
    int lx = 0, ly = 0, rx = 0, ry = 0;
    unsigned short btns;
    unsigned int bind_r;

    Host_InputSetDeadzonePct(10);
    Host_InputSetAnalogCurve(0);
    Host_InputSetTouchState((1u << 14) | (1u << 15), 25000, -18000, 1500, -800);
    Host_InputPoll(0);
    btns = Host_PadRawButtons(0);
    CHECK((btns & (1u << 14)) != 0);
    CHECK((btns & (1u << 15)) != 0);
    CHECK(Host_PadRawButtons(1) == 0);
    Host_PadStickAxes(0, 0, &lx, &ly);
    CHECK(lx > 2000 && ly < -1500);
    Host_PadStickAxes(0, 1, &rx, &ry);
    CHECK(rx == 1500 && ry == -800);
    bind_r = Host_PadStickBindMask(0, 1);
    CHECK((bind_r & AC_KEY_RS_RIGHT) != 0);
    CHECK((bind_r & AC_KEY_RS_UP) == 0);
    /* Left stick should also feed menu D-pad mask on Port 0. */
    CHECK((Host_PadButtons(0) & (1u << 5)) != 0); /* RIGHT */
    CHECK((Host_PadButtons(0) & (1u << 4)) != 0); /* UP */
    /* Port 1 stays completely untouched. */
    Host_PadStickAxes(1, 0, &lx, &ly);
    CHECK(lx == 0 && ly == 0);
    Host_PadStickAxes(1, 1, &rx, &ry);
    CHECK(rx == 0 && ry == 0);
    /* Focus loss clears touch state. */
    Host_InputOnFocusLost();
    Host_InputPoll(0);
    CHECK(Host_PadRawButtons(0) == 0);
    Host_PadStickAxes(0, 0, &lx, &ly);
    CHECK(lx == 0 && ly == 0);
    Host_PadStickAxes(0, 1, &rx, &ry);
    CHECK(rx == 0 && ry == 0);
    Host_InputOnFocusGained();
    printf("[PASS] touch_state_merge\n");
}

static void test_stick_to_four_way_mask(void) {
    /* Pure horizontal turn with small vertical drift -> ONLY left/right. */
    CHECK(Host_InputStickToFourWayMask(-4096, -1) == AC_KEY_LS_LEFT);
    CHECK(Host_InputStickToFourWayMask(4096, -500) == AC_KEY_LS_RIGHT);
    CHECK(Host_InputStickToFourWayMask(-4096, 1000) == AC_KEY_LS_LEFT);

    /* Pure vertical walk with small horizontal drift -> ONLY up/down. */
    CHECK(Host_InputStickToFourWayMask(300, -4096) == AC_KEY_LS_UP);
    CHECK(Host_InputStickToFourWayMask(-1000, 4096) == AC_KEY_LS_DOWN);

    /* Diagonal walk+turn -> BOTH axes. */
    CHECK(Host_InputStickToFourWayMask(-2896, -2896) == (AC_KEY_LS_LEFT | AC_KEY_LS_UP));
    CHECK(Host_InputStickToFourWayMask(2896, 2896) == (AC_KEY_LS_RIGHT | AC_KEY_LS_DOWN));

    /* Sub-threshold tilts -> 0. */
    CHECK(Host_InputStickToFourWayMask(500, -500) == 0u);
    printf("[PASS] stick_to_four_way_mask\n");
}

static void test_rumble_state_machine(void) {
    uint8_t s0, l0, s1, l1;
    int f0, f1;

    Host_InputSetVibration(1);
    Host_RumbleStopAll();
    Host_InputSetCombatMode(1);

    /* Basic trigger and exact fields. */
    Host_RumbleTrigger(0, 0xA0, 5);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0xA0u && l0 == 0xA0u && f0 == 5);

    /* Intensity clamp above 255. */
    Host_RumbleTrigger(0, 400, 4);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0xFFu && l0 == 0xFFu && f0 == 4);

    /* Exact 30 Hz countdown: active for ticks 1..4, zero on tick 5. */
    Host_RumbleTrigger(0, 0x90, 5);
    Host_RumbleTick();
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0x90u && l0 == 0x90u && f0 == 4);
    Host_RumbleTick();
    Host_RumbleTick();
    Host_RumbleTick();
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0x90u && l0 == 0x90u && f0 == 1);
    Host_RumbleTick();
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0u && l0 == 0u && f0 == 0);

    /* Independent P1 and P2 durations/intensities. */
    Host_RumbleTrigger(0, 0x80, 3);
    Host_RumbleTrigger(1, 0xC0, 6);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    Host_RumbleDebugState(1, &s1, &l1, &f1);
    CHECK(s0 == 0x80u && l0 == 0x80u && f0 == 3);
    CHECK(s1 == 0xC0u && l1 == 0xC0u && f1 == 6);

    /* Host_RumbleStop(0) leaves port 1 running; Host_RumbleStopAll() stops both. */
    Host_RumbleStop(0);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    Host_RumbleDebugState(1, &s1, &l1, &f1);
    CHECK(s0 == 0u && l0 == 0u && f0 == 0);
    CHECK(s1 == 0xC0u && l1 == 0xC0u && f1 == 6);
    Host_RumbleStopAll();
    Host_RumbleDebugState(1, &s1, &l1, &f1);
    CHECK(s1 == 0u && l1 == 0u && f1 == 0);

    /* Leaving combat mode stops active rumble. */
    Host_RumbleTrigger(0, 0xB0, 5);
    Host_InputSetCombatMode(0);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0u && l0 == 0u && f0 == 0);

    /* Disabling vibration stops active rumble and suppresses new triggers. */
    Host_InputSetCombatMode(1);
    Host_RumbleTrigger(0, 0xD0, 5);
    Host_InputSetVibration(0);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0u && l0 == 0u && f0 == 0);
    Host_RumbleTrigger(0, 0xD0, 5);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0u && l0 == 0u && f0 == 0);

    /* Re-enabling vibration restores triggers. */
    Host_InputSetVibration(1);
    Host_RumbleTrigger(0, 0x70, 2);
    Host_RumbleDebugState(0, &s0, &l0, &f0);
    CHECK(s0 == 0x70u && l0 == 0x70u && f0 == 2);
    Host_RumbleStopAll();
    Host_InputSetCombatMode(0);
    printf("[PASS] rumble_state_machine\n");
}

static void test_flight_stick_rescale_and_eval(void) {
    HostStickEvalConfig cfg;
    int binds[AC_STICK_ACT_COUNT];
    int axes[4];
    int str[AC_STICK_ACT_COUNT];
    unsigned int mask = 0, ana = 0;

    /* 1D rescale: deadzone, linear vs blended curve, symmetry, clamps. */
    CHECK(Host_InputRescaleAxis1D(0, 12, 0) == 0);
    CHECK(Host_InputRescaleAxis1D(3800, 12, 0) == 0);
    CHECK(Host_InputRescaleAxis1D(-3800, 12, 1) == 0);
    CHECK(Host_InputRescaleAxis1D(32767, 12, 0) == 4096);
    CHECK(Host_InputRescaleAxis1D(-32768, 12, 0) == -4096);
    CHECK(Host_InputRescaleAxis1D(17000, 12, 0) == -Host_InputRescaleAxis1D(-17000, 12, 0));
    CHECK(Host_InputRescaleAxis1D(17000, 12, 1) < Host_InputRescaleAxis1D(17000, 12, 0));

    /* Idle T.16000M with throttle resting at +32767 must be inactive and emit zero actions. */
    memset(binds, 0, sizeof(binds));
    binds[AC_KBM_TURN_L]   = AC_STICK_AXIS_NEG(0);
    binds[AC_KBM_TURN_R]   = AC_STICK_AXIS_POS(0);
    binds[AC_KBM_LOOK_UP]  = AC_STICK_AXIS_NEG(1);
    binds[AC_KBM_LOOK_DN]  = AC_STICK_AXIS_POS(1);
    binds[AC_KBM_STRAFE_L] = AC_STICK_AXIS_NEG(2);
    binds[AC_KBM_STRAFE_R] = AC_STICK_AXIS_POS(2);
    binds[AC_KBM_ACTION]   = AC_STICK_BTN(1);
    binds[AC_KBM_BOOST]    = AC_STICK_BTN(2);
    binds[AC_KBM_CHANGE]   = AC_STICK_BTN(3);
    binds[AC_KBM_FIRE]     = AC_STICK_BTN(0);
    binds[AC_KBM_PAUSE]    = AC_STICK_BTN(6);
    binds[AC_KBM_CAMERA]   = AC_STICK_BTN(4);

    cfg.deadzone_pct = 12;
    cfg.twist_deadzone_pct = 15;
    cfg.curve = 0;
    cfg.invert_y = 0;
    cfg.twist_enabled = 1;
    cfg.throttle_mode = AC_STICK_THROTTLE_OFF;
    cfg.sens = 10;

    axes[0] = -99; axes[1] = -95; axes[2] = 128; axes[3] = 32767;
    CHECK(Host_InputFlightStickIsActive(axes, 4, 0, 0, 1) == 0);
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK(mask == 0 && ana == 0);

    /* HOSAK default: X->Turn, Y->Look, Rz->Strafe, Trigger/Top buttons. */
    axes[0] = 20000; axes[1] = -20000; axes[2] = -20000; axes[3] = 32767;
    CHECK(Host_InputFlightStickIsActive(axes, 4, 0, 0, 1) == 1);
    Host_InputEvalFlightStick(axes, 4, (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3), 0,
                              &cfg, binds, &mask, str, &ana);
    CHECK(mask & (1u << AC_KBM_TURN_R));
    CHECK(mask & (1u << AC_KBM_LOOK_UP));
    CHECK(mask & (1u << AC_KBM_STRAFE_L));
    CHECK(mask & (1u << AC_KBM_FIRE));
    CHECK(mask & (1u << AC_KBM_ACTION));
    CHECK(mask & (1u << AC_KBM_BOOST));
    CHECK(mask & (1u << AC_KBM_CHANGE));
    CHECK(str[AC_KBM_TURN_R] > 0 && str[AC_KBM_TURN_R] < 4096);
    CHECK(str[AC_KBM_LOOK_UP] > 0 && str[AC_KBM_LOOK_UP] < 4096);
    CHECK(str[AC_KBM_STRAFE_L] > 0 && str[AC_KBM_STRAFE_L] < 4096);
    CHECK(str[AC_KBM_FIRE] == 4096);
    CHECK((ana & (1u << AC_KBM_TURN_R)) != 0);
    CHECK((ana & (1u << AC_KBM_FIRE)) == 0);

    /* invert_y flips LOOK_UP/LOOK_DN but NOT FORWARD/BACK when Y is bound to movement. */
    cfg.invert_y = 1;
    axes[0] = 0; axes[1] = -20000; axes[2] = 0; axes[3] = 0;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_LOOK_DN)) != 0);
    CHECK((mask & (1u << AC_KBM_LOOK_UP)) == 0);
    binds[AC_KBM_FORWARD] = AC_STICK_AXIS_NEG(1);
    binds[AC_KBM_BACK]    = AC_STICK_AXIS_POS(1);
    binds[AC_KBM_LOOK_UP] = AC_STICK_BIND_NONE;
    binds[AC_KBM_LOOK_DN] = AC_STICK_BIND_NONE;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_FORWARD)) != 0);
    CHECK((mask & (1u << AC_KBM_BACK)) == 0);
    cfg.invert_y = 0;

    /* twist_enabled=0 suppresses Rz and twist active check. */
    axes[0] = 0; axes[1] = 0; axes[2] = 25000; axes[3] = 32767;
    CHECK(Host_InputFlightStickIsActive(axes, 4, 0, 0, 0) == 0);
    cfg.twist_enabled = 0;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_STRAFE_R)) == 0);
    cfg.twist_enabled = 1;

    /* Throttle modes: MOVE (centered) and FORWARD (unipolar). */
    binds[AC_KBM_FORWARD] = AC_STICK_BIND_NONE;
    binds[AC_KBM_BACK]    = AC_STICK_BIND_NONE;
    cfg.throttle_mode = AC_STICK_THROTTLE_MOVE;
    axes[3] = -32768;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_FORWARD)) != 0 && str[AC_KBM_FORWARD] == 4096);
    axes[3] = 32767;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_BACK)) != 0 && str[AC_KBM_BACK] == 4096);
    cfg.throttle_mode = AC_STICK_THROTTLE_FORWARD;
    axes[3] = 32767;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_FORWARD)) == 0 && (mask & (1u << AC_KBM_BACK)) == 0);
    axes[3] = -32768;
    Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_FORWARD)) != 0 && str[AC_KBM_FORWARD] == 4096);
    cfg.throttle_mode = AC_STICK_THROTTLE_OFF;

    /* Freebind custom hat + button + sensitivity scaling. */
    binds[AC_KBM_FORWARD] = AC_STICK_BIND_HAT_UP;
    binds[AC_KBM_FIRE]    = AC_STICK_BTN(12);
    axes[0] = 17000; axes[1] = 0; axes[2] = 0; axes[3] = 0;
    cfg.sens = 10;
    Host_InputEvalFlightStick(axes, 4, (1u << 12), SDL_HAT_UP, &cfg, binds, &mask, str, &ana);
    CHECK((mask & (1u << AC_KBM_FORWARD)) != 0 && str[AC_KBM_FORWARD] == 4096);
    CHECK((mask & (1u << AC_KBM_FIRE)) != 0 && str[AC_KBM_FIRE] == 4096);
    {
        int s10 = str[AC_KBM_TURN_R];
        cfg.sens = 20;
        Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
        CHECK(str[AC_KBM_TURN_R] > s10 && str[AC_KBM_TURN_R] <= 4096);
        cfg.sens = 5;
        Host_InputEvalFlightStick(axes, 4, 0, 0, &cfg, binds, &mask, str, &ana);
        CHECK(str[AC_KBM_TURN_R] > 0 && str[AC_KBM_TURN_R] < s10);
    }
    printf("[PASS] flight_stick_rescale_and_eval\n");
}

static void test_flight_stick_rebind(void) {
    SDL_Event ev;
    int code = 0;

    /* Button capture. */
    Host_InputBeginStickRebind();
    CHECK(Host_InputIsRebinding() == 1);
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_UP;
    ev.key.scancode = SDL_SCANCODE_RETURN;
    Host_InputHandleEvent(&ev);
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_JOYSTICK_BUTTON_DOWN;
    ev.jbutton.button = 3;
    Host_InputHandleEvent(&ev);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_STICK_BTN(3));
    CHECK(Host_InputIsRebinding() == 0);

    /* Cardinal hat capture (diagonal ignored). */
    Host_InputBeginStickRebind();
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_JOYSTICK_HAT_MOTION;
    ev.jhat.value = SDL_HAT_RIGHTUP;
    Host_InputHandleEvent(&ev);
    CHECK(Host_InputPollRebind(&code) == 0);
    ev.jhat.value = SDL_HAT_LEFT;
    Host_InputHandleEvent(&ev);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_STICK_BIND_HAT_LEFT);

    /* Centered axis capture. */
    Host_InputBeginStickRebind();
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_UP;
    Host_InputHandleEvent(&ev);
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_JOYSTICK_AXIS_MOTION;
    ev.jaxis.axis = 0;
    ev.jaxis.value = 5000;
    Host_InputHandleEvent(&ev);
    CHECK(Host_InputPollRebind(&code) == 0);
    ev.jaxis.value = -25000;
    Host_InputHandleEvent(&ev);
    CHECK(Host_InputPollRebind(&code) == 1 && code == AC_STICK_AXIS_NEG(0));

    /* Delete clears, Escape cancels. */
    Host_InputBeginStickRebind();
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_UP;
    Host_InputHandleEvent(&ev);
    feed_key_down(SDL_SCANCODE_DELETE);
    CHECK(Host_InputPollRebind(&code) == 2);

    Host_InputBeginStickRebind();
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_UP;
    Host_InputHandleEvent(&ev);
    feed_key_down(SDL_SCANCODE_ESCAPE);
    CHECK(Host_InputPollRebind(&code) == -1);
    printf("[PASS] flight_stick_rebind\n");
}

static void test_axis_init_latch(void) {
    int latched, init_val;

    /* Normal centered stick axes do not latch. */
    Host_InputAxisLatchInit(&latched, &init_val, 0, 0);
    CHECK(latched == 0);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 5000, 0) == 5000);
    Host_InputAxisLatchInit(&latched, &init_val, 1664, 0);
    CHECK(latched == 0);
    Host_InputAxisLatchInit(&latched, &init_val, -2000, 0);
    CHECK(latched == 0);

    /* Uncentered initial stick axis (-32768) latches to 0 under small noise, then unlatches on center. */
    Host_InputAxisLatchInit(&latched, &init_val, -32768, 0);
    CHECK(latched == 1 && init_val == -32768);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, -32768, 0) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, -32000, 0) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 0, 0) == 0 && latched == 0);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, -20000, 0) == -20000 && latched == 0);

    /* Uncentered initial stick axis (+32767) unlatches on movement >= 8000. */
    Host_InputAxisLatchInit(&latched, &init_val, 32767, 0);
    CHECK(latched == 1 && init_val == 32767);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 30000, 0) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 24000, 0) == 24000 && latched == 0);

    /* Normal resting triggers do not latch. */
    Host_InputAxisLatchInit(&latched, &init_val, 0, 1);
    CHECK(latched == 0);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 20000, 1) == 20000);
    Host_InputAxisLatchInit(&latched, &init_val, 500, 1);
    CHECK(latched == 0);

    /* Stuck/missing trigger (16383) latches to 0, then unlatches on release (< 4000) or delta >= 8000. */
    Host_InputAxisLatchInit(&latched, &init_val, 16383, 1);
    CHECK(latched == 1 && init_val == 16383);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 16383, 1) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 15000, 1) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 3000, 1) == 3000 && latched == 0);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 16383, 1) == 16383 && latched == 0);

    Host_InputAxisLatchInit(&latched, &init_val, 32767, 1);
    CHECK(latched == 1 && init_val == 32767);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 28000, 1) == 0 && latched == 1);
    CHECK(Host_InputAxisLatchFilter(&latched, init_val, 24000, 1) == 24000 && latched == 0);
    printf("[PASS] axis_init_latch\n");
}

int main(void) {
    test_deadzone();
    test_rescale_360_sweep(15, 0);
    test_rescale_360_sweep(50, 0);
    test_rescale_360_sweep(100, 0);
    test_rescale_360_sweep(15, 1);
    test_rescale_360_sweep(50, 1);
    test_rescale_360_sweep(100, 1);
    test_radial_monotonicity();
    test_move_octants();
    test_stick_to_four_way_mask();
    test_mouse_aim_clamps_and_sens();
    test_mouse_aim_convergence();
    test_mouse_aim_controller_no_drift();
    test_rebind_state_machine();
    test_kbm_menu_mapping();
    test_text_input_queue();
    test_touch_state_merge();
    test_rumble_state_machine();
    test_flight_stick_rescale_and_eval();
    test_flight_stick_rebind();
    test_axis_init_latch();
    printf("All input unit tests passed.\n");
    return 0;
}
