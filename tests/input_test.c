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
    printf("All input unit tests passed.\n");
    return 0;
}
