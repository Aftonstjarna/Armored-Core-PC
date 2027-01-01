#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/config.h"
#include "host/emblem/emblem_host.h"
#include "host/host.h"
#include "host/input.h"

/* Multi-controller SDL3 input modeled on khdays-libntr's sim_Input.cpp:
 * - Track all connected SDL_Gamepads plus unmapped fallback SDL_Joysticks.
 * - Deduplicate by instance ID so a mapped gamepad never double-reports as a raw joystick.
 * - Handle hotplug events AND prune detached handles every frame.
 * - By default (single-player), OR all connected devices + keyboard into Port 0 so idle or
 *   virtual secondary controllers never steal or cancel Player 1 input.
 * - With --split-pads (2P VS mode), slot 0 + keyboard drive Port 0 and slot 1 drives Port 1. */

#define AC_MAX_CONTROLLERS     16
#define AC_MAX_PRESSES         32
#define AC_ANALOG_DEADZONE     5242
#define AC_AXIAL_DEADZONE      3600
#define AC_ANALOG_OUTER        30500
#define AC_MENU_STICK_DEADZONE    16384
#define AC_TRIGGER_ON             8192
#define AC_STICK_MAX_AXES         8
#define AC_STICK_VID_THRUSTMASTER 0x044Fu
#define AC_STICK_PID_T16000M      0xB10Au

/* PS1 digital pad button bit order (active high here; psyq/libapi.c inverts to active low). */
#define PS1_BTN_SELECT   (1u << 0)
#define PS1_BTN_L3       (1u << 1)
#define PS1_BTN_R3       (1u << 2)
#define PS1_BTN_START    (1u << 3)
#define PS1_BTN_UP       (1u << 4)
#define PS1_BTN_RIGHT    (1u << 5)
#define PS1_BTN_DOWN     (1u << 6)
#define PS1_BTN_LEFT     (1u << 7)
#define PS1_BTN_L2       (1u << 8)
#define PS1_BTN_R2       (1u << 9)
#define PS1_BTN_L1       (1u << 10)
#define PS1_BTN_R1       (1u << 11)
#define PS1_BTN_TRIANGLE (1u << 12)
#define PS1_BTN_CIRCLE   (1u << 13)
#define PS1_BTN_CROSS    (1u << 14)
#define PS1_BTN_SQUARE   (1u << 15)

typedef struct {
    SDL_Gamepad *pad;
    SDL_JoystickID id;
    int axis_latched[6];
    int axis_init[6];
} GamepadSlot;

typedef struct {
    SDL_Joystick *joy;
    SDL_JoystickID id;
    int is_flight_stick;
    int is_t16000m;
    int axis_latched[6];
    int axis_init[6];
} JoystickSlot;

static GamepadSlot g_gamepads[AC_MAX_CONTROLLERS];
static int g_gamepad_count;
static JoystickSlot g_joysticks[AC_MAX_CONTROLLERS];
static int g_joystick_count;
static int g_split_pads;
static SDL_JoystickID g_last_active_pad_id;
static SDL_JoystickID g_split_port_id[2];
static int g_split_port_active[2];
static unsigned long long g_split_port0_claim_vb;
static unsigned short g_pad_raw_buttons[2];
static unsigned short g_pad_buttons[2];
static int g_pad_stick_x[2][2];
static int g_pad_stick_y[2][2];
static unsigned int g_pad_stick_bind[2][2];
static unsigned int g_pad_lstick[2];
static unsigned int g_pad_rstick[2];
static int g_deadzone_pct = 10;
static int g_analog_curve = 1;
static int g_rumble_enabled = 1;
static int g_rumble_frames[2];
static uint8_t g_rumble_small[2];
static uint8_t g_rumble_large[2];
static uint8_t g_last_rumble_small[2];
static uint8_t g_last_rumble_large[2];
static Uint64 g_last_rumble_ms[2];
static SDL_JoystickID g_last_rumble_id[2];
static int g_combat_mode;          /* 0 = menus/paused, 1 = combat + mouse aim, 2 = combat kbm binds only */
static int g_mouse_aim_enabled;
static int g_mouse_sens = 10;
static int g_mouse_invert_y;
static int g_mouse_captured;
static unsigned int g_mouse_buttons;
static int g_wheel_up_ticks;
static int g_wheel_dn_ticks;
static float g_mouse_dx;
static float g_mouse_dy;
static int g_kbm_binds[AC_KBM_ACT_COUNT];
static int g_kbm_binds_init;
static unsigned int g_kbm_action_mask;
static int g_stick_enabled = 1;
static int g_stick_dz_pct = 12;
static int g_stick_twist_dz_pct = 15;
static int g_stick_curve = 1;
static int g_stick_invert_y = 1;
static int g_stick_twist_enabled = 1;
static int g_stick_throttle_mode = AC_STICK_THROTTLE_OFF;
static int g_stick_sens = 10;
static int g_stick_binds[AC_STICK_ACT_COUNT];
static int g_stick_binds_init;
static unsigned int g_stick_action_mask;
static int g_stick_action_strength[AC_STICK_ACT_COUNT];
static unsigned int g_stick_action_analog_mask;
static int g_rebinding;
static int g_rebind_mode;          /* 0 = none, 1 = kbm, 2 = flight stick */
static int g_rebind_ready;
static int g_rebind_result;        /* 0 = waiting, 1 = captured, 2 = cleared, -1 = cancelled */
static int g_rebind_code;
static int g_rebind_suppress_ticks;
static SDL_JoystickID g_stick_rebind_ids[AC_MAX_CONTROLLERS];
static int g_stick_rebind_base[AC_MAX_CONTROLLERS][AC_STICK_MAX_AXES];
static int g_stick_rebind_count;
static char g_stick_name_buf[32];
#define HOST_TEXT_QUEUE_CAP 128
#define HOST_TEXT_TTL_TICKS 12
static HostTextEvent g_text_queue[HOST_TEXT_QUEUE_CAP];
static int g_text_head;
static int g_text_tail;
static int g_text_ttl;
static int g_text_flags;
static int g_text_wait_release;
static int g_ma_active;
static int g_ma_cockpit;
static float g_ma_yaw_off;
static float g_ma_pitch_off;
static int g_ma_yaw_owner;   /* 0 = manual/idle, 1 = mouse */
static int g_ma_pitch_owner; /* 0 = manual/idle, 1 = mouse */
static int g_log_state_changes;
static unsigned short g_prev_log_raw;
static unsigned int g_prev_log_ls_mask;
static unsigned int g_prev_log_rs_mask;
static unsigned int g_prev_log_trig_bits;
static int g_window_focused = 1;
static unsigned long long g_last_rescan_vb;
static unsigned short g_touch_buttons;
static int g_touch_lx;
static int g_touch_ly;
static int g_touch_rx;
static int g_touch_ry;

void Host_InputSetTouchState(unsigned short buttons, int lx, int ly, int rx, int ry) {
    if (lx < -32767) lx = -32767;
    if (lx >  32767) lx =  32767;
    if (ly < -32767) ly = -32767;
    if (ly >  32767) ly =  32767;
    if (rx < -4096) rx = -4096;
    if (rx >  4096) rx =  4096;
    if (ry < -4096) ry = -4096;
    if (ry >  4096) ry =  4096;
    g_touch_buttons = buttons;
    g_touch_lx = lx;
    g_touch_ly = ly;
    g_touch_rx = rx;
    g_touch_ry = ry;
}

void Host_InputResetLogBudget(void) {
    g_log_state_changes = 0;
    g_prev_log_raw = 0;
    g_prev_log_ls_mask = 0;
    g_prev_log_rs_mask = 0;
    g_prev_log_trig_bits = 0;
}

void Host_InputSetDeadzonePct(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 50) pct = 50;
    g_deadzone_pct = pct;
}

void Host_InputSetAnalogCurve(int blended) {
    g_analog_curve = blended ? 1 : 0;
}

void Host_InputSetMouseAim(int enabled, int sens, int invert_y) {
    if (sens < 1) sens = 1;
    if (sens > 30) sens = 30;
    g_mouse_aim_enabled = enabled ? 1 : 0;
    g_mouse_sens = sens;
    g_mouse_invert_y = invert_y ? 1 : 0;
    if (!g_mouse_aim_enabled) {
        Host_MouseAimReset();
    }
}

void Host_InputSetKbmBinds(const int *binds, int count) {
    int i;
    if (!binds || count <= 0) {
        return;
    }
    if (count > AC_KBM_ACT_COUNT) {
        count = AC_KBM_ACT_COUNT;
    }
    for (i = 0; i < count; i++) {
        g_kbm_binds[i] = binds[i];
    }
    for (i = count; i < AC_KBM_ACT_COUNT; i++) {
        g_kbm_binds[i] = AC_BIND_NONE;
    }
    g_kbm_binds_init = 1;
}

static void clear_stick_actions(void) {
    g_stick_action_mask = 0;
    memset(g_stick_action_strength, 0, sizeof(g_stick_action_strength));
    g_stick_action_analog_mask = 0;
}

static void snapshot_stick_rebind_baselines(void) {
    int i, a;
    g_stick_rebind_count = 0;
    for (i = 0; i < g_joystick_count && g_stick_rebind_count < AC_MAX_CONTROLLERS; i++) {
        SDL_Joystick *joy = g_joysticks[i].joy;
        int naxes;
        if (!joy || !g_joysticks[i].is_flight_stick) {
            continue;
        }
        naxes = SDL_GetNumJoystickAxes(joy);
        if (naxes > AC_STICK_MAX_AXES) naxes = AC_STICK_MAX_AXES;
        g_stick_rebind_ids[g_stick_rebind_count] = g_joysticks[i].id;
        memset(g_stick_rebind_base[g_stick_rebind_count], 0, sizeof(g_stick_rebind_base[0]));
        for (a = 0; a < naxes; a++) {
            g_stick_rebind_base[g_stick_rebind_count][a] = SDL_GetJoystickAxis(joy, a);
        }
        g_stick_rebind_count++;
    }
}

static int find_stick_rebind_slot(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_stick_rebind_count; i++) {
        if (g_stick_rebind_ids[i] == id) {
            return i;
        }
    }
    return -1;
}

static int apply_stick_sens(int str, int sens) {
    int v;
    if (str <= 0) {
        return 0;
    }
    if (sens < 1) sens = 1;
    if (sens > 20) sens = 20;
    v = (int)(((long long)str * (long long)sens) / 10LL);
    if (v < 1) v = 1;
    if (v > 4096) v = 4096;
    return v;
}

int Host_InputRescaleAxis1D(int raw, int deadzone_pct, int analog_curve) {
    int dz;
    int mag;
    double norm;
    int scaled;

    if (deadzone_pct < 0) deadzone_pct = 0;
    if (deadzone_pct > 50) deadzone_pct = 50;
    dz = (deadzone_pct * 32767) / 100;
    if (dz < 0) dz = 0;
    if (dz > AC_ANALOG_OUTER - 1000) dz = AC_ANALOG_OUTER - 1000;

    mag = (raw < 0) ? -raw : raw;
    if (mag <= dz) {
        return 0;
    }
    norm = (double)(mag - dz) / (double)(AC_ANALOG_OUTER - dz);
    if (norm > 1.0) {
        norm = 1.0;
    }
    if (analog_curve) {
        norm = norm * (1.0 + norm) * 0.5;
    }
    scaled = (int)lround(norm * 4096.0);
    if (scaled > 4096) scaled = 4096;
    if (scaled < 0) scaled = 0;
    return (raw < 0) ? -scaled : scaled;
}

void Host_InputSetFlightStickConfig(int enabled, int deadzone_pct, int twist_deadzone_pct,
                                    int curve, int invert_y, int twist_enabled,
                                    int throttle_mode, int sens) {
    if (deadzone_pct < 0) deadzone_pct = 0;
    if (deadzone_pct > 50) deadzone_pct = 50;
    if (twist_deadzone_pct < 0) twist_deadzone_pct = 0;
    if (twist_deadzone_pct > 50) twist_deadzone_pct = 50;
    if (throttle_mode < 0 || throttle_mode >= AC_STICK_THROTTLE_COUNT) {
        throttle_mode = AC_STICK_THROTTLE_OFF;
    }
    if (sens < 1) sens = 1;
    if (sens > 20) sens = 20;
    g_stick_enabled = enabled ? 1 : 0;
    g_stick_dz_pct = deadzone_pct;
    g_stick_twist_dz_pct = twist_deadzone_pct;
    g_stick_curve = curve ? 1 : 0;
    g_stick_invert_y = invert_y ? 1 : 0;
    g_stick_twist_enabled = twist_enabled ? 1 : 0;
    g_stick_throttle_mode = throttle_mode;
    g_stick_sens = sens;
    if (!g_stick_enabled) {
        clear_stick_actions();
    }
}

void Host_InputSetStickBinds(const int *binds, int count) {
    int i;
    if (!binds || count <= 0) {
        return;
    }
    if (count > AC_STICK_ACT_COUNT) {
        count = AC_STICK_ACT_COUNT;
    }
    for (i = 0; i < count; i++) {
        g_stick_binds[i] = binds[i];
    }
    for (i = count; i < AC_STICK_ACT_COUNT; i++) {
        g_stick_binds[i] = AC_STICK_BIND_NONE;
    }
    g_stick_binds_init = 1;
}

void Host_InputEvalFlightStick(const int *axes, int naxes, uint32_t btn_mask, Uint8 hat0,
                               const HostStickEvalConfig *cfg, const int *binds,
                               unsigned int *out_action_mask, int *out_strength,
                               unsigned int *out_analog_mask) {
    int scaled[AC_STICK_MAX_AXES];
    int a, act;
    HostStickEvalConfig def_cfg;

    if (!out_action_mask || !out_strength || !out_analog_mask) {
        return;
    }
    *out_action_mask = 0;
    *out_analog_mask = 0;
    memset(out_strength, 0, sizeof(int) * AC_STICK_ACT_COUNT);

    if (!cfg) {
        def_cfg.deadzone_pct = 12;
        def_cfg.twist_deadzone_pct = 15;
        def_cfg.curve = 1;
        def_cfg.invert_y = 1;
        def_cfg.twist_enabled = 1;
        def_cfg.throttle_mode = AC_STICK_THROTTLE_OFF;
        def_cfg.sens = 10;
        cfg = &def_cfg;
    }
    memset(scaled, 0, sizeof(scaled));
    if (axes && naxes > 0) {
        if (naxes >= 2) {
            Host_InputRescaleStick2D(axes[0], axes[1], cfg->deadzone_pct, cfg->curve,
                                     &scaled[0], &scaled[1]);
        } else {
            scaled[0] = Host_InputRescaleAxis1D(axes[0], cfg->deadzone_pct, cfg->curve);
        }
        if (naxes >= 3 && cfg->twist_enabled) {
            scaled[2] = Host_InputRescaleAxis1D(axes[2], cfg->twist_deadzone_pct, cfg->curve);
        }
        for (a = 3; a < naxes && a < AC_STICK_MAX_AXES; a++) {
            scaled[a] = Host_InputRescaleAxis1D(axes[a], cfg->deadzone_pct, cfg->curve);
        }
    }

    if (binds) {
        for (act = 0; act < AC_STICK_ACT_COUNT; act++) {
            int code = binds[act];
            if (code == AC_STICK_BIND_NONE) {
                continue;
            }
            if (code >= AC_STICK_BIND_BTN_BASE && code < AC_STICK_BIND_BTN_BASE + 32) {
                int btn = code - AC_STICK_BIND_BTN_BASE;
                if (btn_mask & (1u << btn)) {
                    *out_action_mask |= (1u << act);
                    out_strength[act] = 4096;
                    *out_analog_mask &= ~(1u << act);
                }
            } else if (code == AC_STICK_BIND_HAT_UP) {
                if (hat0 & SDL_HAT_UP) {
                    *out_action_mask |= (1u << act);
                    out_strength[act] = 4096;
                    *out_analog_mask &= ~(1u << act);
                }
            } else if (code == AC_STICK_BIND_HAT_DOWN) {
                if (hat0 & SDL_HAT_DOWN) {
                    *out_action_mask |= (1u << act);
                    out_strength[act] = 4096;
                    *out_analog_mask &= ~(1u << act);
                }
            } else if (code == AC_STICK_BIND_HAT_LEFT) {
                if (hat0 & SDL_HAT_LEFT) {
                    *out_action_mask |= (1u << act);
                    out_strength[act] = 4096;
                    *out_analog_mask &= ~(1u << act);
                }
            } else if (code == AC_STICK_BIND_HAT_RIGHT) {
                if (hat0 & SDL_HAT_RIGHT) {
                    *out_action_mask |= (1u << act);
                    out_strength[act] = 4096;
                    *out_analog_mask &= ~(1u << act);
                }
            } else if (code >= AC_STICK_BIND_AXIS_BASE && code < AC_STICK_BIND_AXIS_BASE + 16) {
                int idx = code - AC_STICK_BIND_AXIS_BASE;
                int axis = idx / 2;
                int want_pos = idx % 2;
                if (axes && axis < naxes && axis < AC_STICK_MAX_AXES) {
                    int v, raw_str, s;
                    if (cfg->invert_y && (act == AC_KBM_LOOK_UP || act == AC_KBM_LOOK_DN)) {
                        want_pos = !want_pos;
                    }
                    v = scaled[axis];
                    raw_str = want_pos ? (v > 0 ? v : 0) : (v < 0 ? -v : 0);
                    if (raw_str > 0) {
                        s = apply_stick_sens(raw_str, cfg->sens);
                        if (s > out_strength[act]) {
                            out_strength[act] = s;
                        }
                        *out_action_mask |= (1u << act);
                        *out_analog_mask |= (1u << act);
                    }
                }
            }
        }
    }

    if (axes && naxes >= 4) {
        if (cfg->throttle_mode == AC_STICK_THROTTLE_MOVE) {
            int tv = scaled[3];
            if (tv < 0) {
                int s = apply_stick_sens(-tv, cfg->sens);
                if (s > out_strength[AC_KBM_FORWARD]) {
                    out_strength[AC_KBM_FORWARD] = s;
                }
                *out_action_mask |= (1u << AC_KBM_FORWARD);
                *out_analog_mask |= (1u << AC_KBM_FORWARD);
            } else if (tv > 0) {
                int s = apply_stick_sens(tv, cfg->sens);
                if (s > out_strength[AC_KBM_BACK]) {
                    out_strength[AC_KBM_BACK] = s;
                }
                *out_action_mask |= (1u << AC_KBM_BACK);
                *out_analog_mask |= (1u << AC_KBM_BACK);
            }
        } else if (cfg->throttle_mode == AC_STICK_THROTTLE_FORWARD) {
            int clamped = axes[3];
            int raw_f, fwd;
            if (clamped < -32767) clamped = -32767;
            if (clamped > 32767) clamped = 32767;
            raw_f = (32767 - clamped) / 2;
            fwd = Host_InputRescaleAxis1D(raw_f, cfg->deadzone_pct, cfg->curve);
            if (fwd > 0) {
                int s = apply_stick_sens(fwd, cfg->sens);
                if (s > out_strength[AC_KBM_FORWARD]) {
                    out_strength[AC_KBM_FORWARD] = s;
                }
                *out_action_mask |= (1u << AC_KBM_FORWARD);
                *out_analog_mask |= (1u << AC_KBM_FORWARD);
            }
        }
    }
}

int Host_InputFlightStickIsActive(const int *axes, int naxes, uint32_t btn_mask,
                                  Uint8 hat0, int twist_enabled) {
    if (btn_mask != 0 || hat0 != 0) {
        return 1;
    }
    if (axes) {
        if (naxes >= 1 && abs(axes[0]) > 8000) return 1;
        if (naxes >= 2 && abs(axes[1]) > 8000) return 1;
        if (twist_enabled && naxes >= 3 && abs(axes[2]) > 8000) return 1;
    }
    return 0;
}

static unsigned short poll_flight_stick_menu(const int *axes, int naxes, uint32_t btn_mask, Uint8 hat0) {
    unsigned short btns = 0;
    if (hat0 & SDL_HAT_UP)    btns |= PS1_BTN_UP;
    if (hat0 & SDL_HAT_RIGHT) btns |= PS1_BTN_RIGHT;
    if (hat0 & SDL_HAT_DOWN)  btns |= PS1_BTN_DOWN;
    if (hat0 & SDL_HAT_LEFT)  btns |= PS1_BTN_LEFT;
    if (axes && naxes >= 2) {
        if (axes[1] < -AC_MENU_STICK_DEADZONE) btns |= PS1_BTN_UP;
        if (axes[1] >  AC_MENU_STICK_DEADZONE) btns |= PS1_BTN_DOWN;
        if (axes[0] < -AC_MENU_STICK_DEADZONE) btns |= PS1_BTN_LEFT;
        if (axes[0] >  AC_MENU_STICK_DEADZONE) btns |= PS1_BTN_RIGHT;
    }
    if (btn_mask & (1u << 0)) btns |= PS1_BTN_CROSS;
    if (btn_mask & (1u << 1)) btns |= PS1_BTN_CIRCLE;
    if (btn_mask & (1u << 2)) btns |= PS1_BTN_L1;
    if (btn_mask & (1u << 3)) btns |= PS1_BTN_R1;
    if (btn_mask & (1u << 4)) btns |= PS1_BTN_SQUARE;
    if (btn_mask & (1u << 5)) btns |= PS1_BTN_TRIANGLE;
    if (btn_mask & (1u << 6)) btns |= PS1_BTN_START;
    if (btn_mask & (1u << 7)) btns |= PS1_BTN_SELECT;
    return btns;
}

static int find_joystick_index(SDL_JoystickID id);

static int stick_rebind_try_capture_axis(SDL_JoystickID id, int axis, int val) {
    int slot, base = 0, is_t16000m = 0, is_uncentered = 0;
    int jidx;

    if (axis < 0 || axis >= AC_STICK_MAX_AXES) {
        return 0;
    }
    slot = find_stick_rebind_slot(id);
    if (slot >= 0) {
        base = g_stick_rebind_base[slot][axis];
    }
    jidx = find_joystick_index(id);
    if (jidx >= 0) {
        is_t16000m = g_joysticks[jidx].is_t16000m;
    }
    if ((is_t16000m && axis == 3) || abs(base) > 16000) {
        is_uncentered = 1;
    }
    if (is_uncentered) {
        if (abs(val - base) >= 16000) {
            return (val < base) ? AC_STICK_AXIS_NEG(axis) : AC_STICK_AXIS_POS(axis);
        }
        return AC_STICK_BIND_NONE;
    }
    if (abs(val) >= 18000 && abs(val - base) >= 10000) {
        return (val < 0) ? AC_STICK_AXIS_NEG(axis) : AC_STICK_AXIS_POS(axis);
    }
    return AC_STICK_BIND_NONE;
}

unsigned int Host_InputStickActionMask(void) {
    return g_stick_action_mask;
}

int Host_InputStickActionStrength(int act) {
    if (act < 0 || act >= AC_STICK_ACT_COUNT) {
        return 0;
    }
    return g_stick_action_strength[act];
}

int Host_InputStickActionIsAnalog(int act) {
    if (act < 0 || act >= AC_STICK_ACT_COUNT) {
        return 0;
    }
    return (g_stick_action_analog_mask & (1u << act)) ? 1 : 0;
}

int Host_InputStickHasAnalogTurn(void) {
    int i, tl, tr, has_stick = 0;
    if (!g_stick_enabled || !g_stick_binds_init) {
        return 0;
    }
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].is_flight_stick) {
            has_stick = 1;
            break;
        }
    }
    if (!has_stick) {
        return 0;
    }
    tl = g_stick_binds[AC_KBM_TURN_L];
    tr = g_stick_binds[AC_KBM_TURN_R];
    if (tl >= AC_STICK_BIND_AXIS_BASE && tl < AC_STICK_BIND_AXIS_BASE + 16) return 1;
    if (tr >= AC_STICK_BIND_AXIS_BASE && tr < AC_STICK_BIND_AXIS_BASE + 16) return 1;
    return 0;
}

int Host_InputFlightStickCount(void) {
    int i, n = 0;
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].is_flight_stick) {
            n++;
        }
    }
    return n;
}

const char *Host_InputFlightStickName(void) {
    int i;
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].is_flight_stick) {
            if (g_joysticks[i].is_t16000m) {
                return "T.16000M";
            }
            const char *name = g_joysticks[i].joy ? SDL_GetJoystickName(g_joysticks[i].joy) : NULL;
            if (!name || !name[0]) {
                return "FLIGHT STICK";
            }
            if (strlen(name) > 14) {
                snprintf(g_stick_name_buf, sizeof(g_stick_name_buf), "%.11s...", name);
            } else {
                snprintf(g_stick_name_buf, sizeof(g_stick_name_buf), "%s", name);
            }
            return g_stick_name_buf;
        }
    }
    return "NONE";
}

void Host_InputSetCombatMode(int mode) {
    if (mode != g_combat_mode) {
        g_combat_mode = mode;
        g_mouse_dx = 0.0f;
        g_mouse_dy = 0.0f;
        g_kbm_action_mask = 0;
        clear_stick_actions();
        if (mode != 1) {
            Host_MouseAimReset();
        }
        if (mode == 0) {
            Host_RumbleStopAll();
        }
    }
}

void Host_InputSetMouseCaptured(int captured) {
    int next = captured ? 1 : 0;
    if (next != g_mouse_captured) {
        g_mouse_captured = next;
        g_mouse_dx = 0.0f;
        g_mouse_dy = 0.0f;
    }
}

int Host_InputShouldCaptureMouse(void) {
    return (g_combat_mode == 1 && g_mouse_aim_enabled) ? 1 : 0;
}

unsigned int Host_InputKbmActionMask(void) {
    return g_kbm_action_mask;
}

void Host_InputBeginRebind(void) {
    g_rebinding = 1;
    g_rebind_mode = 1;
    g_rebind_ready = 0;
    g_rebind_result = 0;
    g_rebind_code = AC_BIND_NONE;
    g_rebind_suppress_ticks = 0;
    g_stick_rebind_count = 0;
}

void Host_InputBeginStickRebind(void) {
    g_rebinding = 1;
    g_rebind_mode = 2;
    g_rebind_ready = 0;
    g_rebind_result = 0;
    g_rebind_code = AC_STICK_BIND_NONE;
    g_rebind_suppress_ticks = 0;
    snapshot_stick_rebind_baselines();
}

int Host_InputIsRebinding(void) {
    return g_rebinding;
}

int Host_InputPollRebind(int *out_code) {
    int r = g_rebind_result;
    if (out_code) {
        *out_code = g_rebind_code;
    }
    if (r != 0) {
        g_rebind_result = 0;
        g_rebind_code = AC_BIND_NONE;
    }
    return r;
}

void Host_InputCancelRebind(void) {
    g_rebinding = 0;
    g_rebind_mode = 0;
    g_rebind_ready = 0;
    g_rebind_result = 0;
    g_rebind_code = AC_BIND_NONE;
    g_rebind_suppress_ticks = 0;
    g_stick_rebind_count = 0;
}

static void text_queue_clear(void) {
    g_text_head = 0;
    g_text_tail = 0;
}

static void text_queue_push(int key, char ch) {
    int next = (g_text_tail + 1) % HOST_TEXT_QUEUE_CAP;
    if (next == g_text_head) {
        return;
    }
    g_text_queue[g_text_tail].key = key;
    g_text_queue[g_text_tail].ch = ch;
    g_text_tail = next;
}

void Host_TextInputStart(int flags) {
    text_queue_clear();
    g_text_ttl = HOST_TEXT_TTL_TICKS;
    g_text_flags = flags;
    g_text_wait_release = 0;
}

void Host_TextInputKeepAlive(int flags) {
    if (g_text_ttl <= 0) {
        text_queue_clear();
        g_text_wait_release = 0;
    }
    g_text_ttl = HOST_TEXT_TTL_TICKS;
    g_text_flags = flags;
}

void Host_TextInputStop(void) {
    if (g_text_ttl > 0) {
        g_text_wait_release = 20;
    }
    g_text_ttl = 0;
    g_text_flags = 0;
    text_queue_clear();
}

int Host_TextInputIsActive(void) {
    return g_text_ttl > 0 ? 1 : 0;
}

int Host_TextInputCapturesEscape(void) {
    return (g_text_ttl > 0 && (g_text_flags & HOST_TEXT_FLAG_CAPTURE_ESC)) ? 1 : 0;
}

int Host_TextInputPoll(HostTextEvent *out) {
    if (!out || g_text_head == g_text_tail) {
        return 0;
    }
    *out = g_text_queue[g_text_head];
    g_text_head = (g_text_head + 1) % HOST_TEXT_QUEUE_CAP;
    return 1;
}

void Host_MouseAimReset(void) {
    g_ma_active = 0;
    g_ma_cockpit = 0;
    g_ma_yaw_off = 0.0f;
    g_ma_pitch_off = 0.0f;
    g_ma_yaw_owner = 0;
    g_ma_pitch_owner = 0;
    g_mouse_dx = 0.0f;
    g_mouse_dy = 0.0f;
}

void Host_MouseAimClearPitch(void) {
    g_ma_pitch_off = 0.0f;
    g_ma_pitch_owner = 0;
}

void Host_MouseAimTick(int active, int cockpit, int current_ac_pitch) {
    float yaw_lim, pitch_lim, scale;
    float dx = g_mouse_dx;
    float dy = g_mouse_dy;

    g_mouse_dx = 0.0f;
    g_mouse_dy = 0.0f;

    if (!active || g_combat_mode != 1 || !g_mouse_aim_enabled) {
        g_ma_active = 0;
        g_ma_cockpit = 0;
        g_ma_yaw_off = 0.0f;
        g_ma_pitch_off = 0.0f;
        g_ma_yaw_owner = 0;
        g_ma_pitch_owner = 0;
        return;
    }

    g_ma_active = 1;
    g_ma_cockpit = cockpit ? 1 : 0;
    yaw_lim = g_ma_cockpit ? 512.0f : 1365.0f;
    pitch_lim = g_ma_cockpit ? 400.0f : 768.0f;
    scale = (float)g_mouse_sens * 0.20f;

    if (dx != 0.0f) {
        g_ma_yaw_owner = 1;
        g_ma_yaw_off -= dx * scale;
    }
    if (g_ma_yaw_off > yaw_lim) g_ma_yaw_off = yaw_lim;
    if (g_ma_yaw_off < -yaw_lim) g_ma_yaw_off = -yaw_lim;

    if (dy != 0.0f) {
        g_ma_pitch_owner = 1;
        g_ma_pitch_off += (g_mouse_invert_y ? -dy : dy) * scale;
    }
    if (g_ma_pitch_owner) {
        if ((float)current_ac_pitch + g_ma_pitch_off > pitch_lim) {
            g_ma_pitch_off = pitch_lim - (float)current_ac_pitch;
        }
        if ((float)current_ac_pitch + g_ma_pitch_off < -pitch_lim) {
            g_ma_pitch_off = -pitch_lim - (float)current_ac_pitch;
        }
    }
}

void Host_MouseAimGetCameraOffset(int *out_yaw_off, int *out_pitch_off) {
    if (out_yaw_off) {
        *out_yaw_off = g_ma_active ? (int)lroundf(g_ma_yaw_off) : 0;
    }
    if (out_pitch_off) {
        *out_pitch_off = g_ma_active ? (int)lroundf(g_ma_pitch_off) : 0;
    }
}

int Host_MouseAimIsActive(void) {
    return g_ma_active;
}

int Host_MouseAimOwnsCamera(void) {
    if (!g_ma_active) {
        return 0;
    }
    return (g_ma_yaw_owner || g_ma_pitch_owner ||
            fabsf(g_ma_yaw_off) >= 0.5f || fabsf(g_ma_pitch_off) >= 0.5f) ? 1 : 0;
}

static int discrete_stop_dist(int v, int a) {
    int q;
    if (v <= 0) {
        return 0;
    }
    q = v / a;
    return (q + 1) * v - a * q * (q + 1) / 2;
}

int Host_MouseAimStepAxis(float *offset, int max_accel, int max_vel, int cur_vel, int manual_axis) {
    int a, vmax, ie, sign, v_brake;
    float e;

    if (manual_axis != 0) {
        int target;
        if (offset) {
            *offset *= 0.75f;
            if (fabsf(*offset) < 1.0f) {
                *offset = 0.0f;
            }
        }
        target = (int)(((long long)manual_axis * (long long)max_vel) / 4096LL);
        if (manual_axis > 0 && target == 0) target = 1;
        else if (manual_axis < 0 && target == 0) target = -1;
        return target;
    }
    if (!offset) {
        return 0;
    }
    e = fabsf(*offset);
    if (e < 0.5f) {
        *offset = 0.0f;
        return 0;
    }
    a = (max_accel > 0) ? max_accel : 1;
    vmax = (max_vel > 0) ? max_vel : 1;
    ie = (int)lroundf(e);
    sign = (*offset > 0.0f) ? 1 : -1;
    if (ie <= a && abs(cur_vel) <= a) {
        return sign * (ie > vmax ? vmax : ie);
    }
    v_brake = (int)floor((sqrt((double)a * (double)a + 8.0 * (double)a * (double)ie) - (double)a) * 0.5);
    if (v_brake < 1) v_brake = 1;
    if (v_brake > vmax) v_brake = vmax;
    while (v_brake > 1 && discrete_stop_dist(v_brake, a) > ie) {
        v_brake--;
    }
    while (v_brake < vmax && discrete_stop_dist(v_brake + 1, a) <= ie) {
        v_brake++;
    }
    return sign * v_brake;
}

int Host_MouseAimSteerYaw(int max_accel, int max_vel, int cur_vel, int manual_yaw) {
    if (!g_ma_active) {
        return Host_MouseAimStepAxis(NULL, max_accel, max_vel, cur_vel, manual_yaw);
    }
    if (manual_yaw != 0) {
        g_ma_yaw_owner = 0;
        g_ma_pitch_owner = 0;
        return Host_MouseAimStepAxis(&g_ma_yaw_off, max_accel, max_vel, cur_vel, manual_yaw);
    }
    if (!g_ma_yaw_owner) {
        g_ma_yaw_off *= 0.75f;
        if (fabsf(g_ma_yaw_off) < 1.0f) {
            g_ma_yaw_off = 0.0f;
        }
        return 0;
    }
    return Host_MouseAimStepAxis(&g_ma_yaw_off, max_accel, max_vel, cur_vel, 0);
}

void Host_MouseAimOnAcTurned(int actual_delta_yaw) {
    if (!g_ma_active || !g_ma_yaw_owner) {
        return;
    }
    g_ma_yaw_off -= (float)actual_delta_yaw;
    if (fabsf(g_ma_yaw_off) < 0.5f) {
        g_ma_yaw_off = 0.0f;
    }
}

int Host_MouseAimSteerPitch(int max_accel, int max_vel, int cur_vel, int manual_pitch) {
    if (!g_ma_active) {
        return Host_MouseAimStepAxis(NULL, max_accel, max_vel, cur_vel, manual_pitch);
    }
    if (manual_pitch != 0) {
        g_ma_pitch_owner = 0;
        g_ma_yaw_owner = 0;
        return Host_MouseAimStepAxis(&g_ma_pitch_off, max_accel, max_vel, cur_vel, manual_pitch);
    }
    if (!g_ma_pitch_owner) {
        g_ma_pitch_off *= 0.75f;
        if (fabsf(g_ma_pitch_off) < 1.0f) {
            g_ma_pitch_off = 0.0f;
        }
        return 0;
    }
    return Host_MouseAimStepAxis(&g_ma_pitch_off, max_accel, max_vel, cur_vel, 0);
}

void Host_MouseAimOnAcPitched(int actual_delta_pitch) {
    if (!g_ma_active || !g_ma_pitch_owner) {
        return;
    }
    g_ma_pitch_off -= (float)actual_delta_pitch;
    if (fabsf(g_ma_pitch_off) < 0.5f) {
        g_ma_pitch_off = 0.0f;
    }
}

static int current_deadzone(void) {
    int dz = (g_deadzone_pct * 32767) / 100;
    if (dz < 0) dz = 0;
    if (dz > AC_ANALOG_OUTER - 1000) dz = AC_ANALOG_OUTER - 1000;
    return dz;
}

typedef struct {
    unsigned long long start_vb;
    unsigned long long end_vb;
    unsigned int mask;
    int pct;
} ScriptedPress;

static ScriptedPress g_presses[AC_MAX_PRESSES];
static int g_press_count;

static unsigned int parse_button_name(const char *name) {
    if (SDL_strcasecmp(name, "Start") == 0)    return PS1_BTN_START;
    if (SDL_strcasecmp(name, "Select") == 0)   return PS1_BTN_SELECT;
    if (SDL_strcasecmp(name, "Cross") == 0)    return PS1_BTN_CROSS;
    if (SDL_strcasecmp(name, "Circle") == 0)   return PS1_BTN_CIRCLE;
    if (SDL_strcasecmp(name, "Square") == 0)   return PS1_BTN_SQUARE;
    if (SDL_strcasecmp(name, "Triangle") == 0) return PS1_BTN_TRIANGLE;
    if (SDL_strcasecmp(name, "Up") == 0)       return PS1_BTN_UP;
    if (SDL_strcasecmp(name, "Down") == 0)     return PS1_BTN_DOWN;
    if (SDL_strcasecmp(name, "Left") == 0)     return PS1_BTN_LEFT;
    if (SDL_strcasecmp(name, "Right") == 0)    return PS1_BTN_RIGHT;
    if (SDL_strcasecmp(name, "L1") == 0)       return PS1_BTN_L1;
    if (SDL_strcasecmp(name, "R1") == 0)       return PS1_BTN_R1;
    if (SDL_strcasecmp(name, "L2") == 0)       return PS1_BTN_L2;
    if (SDL_strcasecmp(name, "R2") == 0)       return PS1_BTN_R2;
    if (SDL_strcasecmp(name, "L3") == 0)       return PS1_BTN_L3;
    if (SDL_strcasecmp(name, "R3") == 0)       return PS1_BTN_R3;
    if (SDL_strcasecmp(name, "RUp") == 0)      return AC_KEY_RS_UP;
    if (SDL_strcasecmp(name, "RDown") == 0)    return AC_KEY_RS_DOWN;
    if (SDL_strcasecmp(name, "RLeft") == 0)    return AC_KEY_RS_LEFT;
    if (SDL_strcasecmp(name, "RRight") == 0)   return AC_KEY_RS_RIGHT;
    if (SDL_strcasecmp(name, "LUp") == 0)      return AC_KEY_LS_UP;
    if (SDL_strcasecmp(name, "LDown") == 0)    return AC_KEY_LS_DOWN;
    if (SDL_strcasecmp(name, "LLeft") == 0)    return AC_KEY_LS_LEFT;
    if (SDL_strcasecmp(name, "LRight") == 0)   return AC_KEY_LS_RIGHT;
    return 0;
}

int Host_InputAddPress(const char *spec) {
    char btn[32];
    char *at;
    unsigned long long vb = 0, len = 0;
    unsigned int mask;
    int pct = 100;

    if (!spec || g_press_count >= AC_MAX_PRESSES) {
        return -1;
    }
    if (sscanf(spec, "%llu:%31[^:]:%llu", &vb, btn, &len) != 3 || len == 0) {
        return -1;
    }
    at = strchr(btn, '@');
    if (at) {
        *at = '\0';
        pct = atoi(at + 1);
        if (pct < 1) pct = 1;
        if (pct > 100) pct = 100;
    }
    mask = parse_button_name(btn);
    if (!mask) {
        return -1;
    }
    g_presses[g_press_count].start_vb = vb;
    g_presses[g_press_count].end_vb = vb + len;
    g_presses[g_press_count].mask = mask;
    g_presses[g_press_count].pct = pct;
    g_press_count++;
    return 0;
}

static unsigned short poll_scripted(unsigned long long vb) {
    unsigned short btns = 0;
    int i;
    for (i = 0; i < g_press_count; i++) {
        if (vb >= g_presses[i].start_vb && vb < g_presses[i].end_vb) {
            btns |= (unsigned short)(g_presses[i].mask & 0xFFFFu);
        }
    }
    return btns;
}

void Host_InputRescaleStick2D(int raw_x, int raw_y, int deadzone_pct, int analog_curve,
                              int *out_x, int *out_y) {
    double r = sqrt((double)raw_x * (double)raw_x + (double)raw_y * (double)raw_y);
    int dz;
    double norm, scaled;
    int sx, sy;

    if (!out_x || !out_y) {
        return;
    }
    if (deadzone_pct < 0) deadzone_pct = 0;
    if (deadzone_pct > 50) deadzone_pct = 50;
    dz = (deadzone_pct * 32767) / 100;
    if (dz < 0) dz = 0;
    if (dz > AC_ANALOG_OUTER - 1000) dz = AC_ANALOG_OUTER - 1000;

    if (r <= (double)dz) {
        *out_x = 0;
        *out_y = 0;
        return;
    }
    norm = (r - (double)dz) / (double)(AC_ANALOG_OUTER - dz);
    if (norm > 1.0) {
        norm = 1.0;
    }
    if (analog_curve) {
        norm = norm * (1.0 + norm) * 0.5;
    }
    scaled = norm * 4096.0;
    sx = (int)lround(((double)raw_x / r) * scaled);
    sy = (int)lround(((double)raw_y / r) * scaled);
    if (sx > 4096) sx = 4096;
    if (sx < -4096) sx = -4096;
    if (sy > 4096) sy = 4096;
    if (sy < -4096) sy = -4096;
    *out_x = sx;
    *out_y = sy;
}

static void rescale_stick_2d(int raw_x, int raw_y, int *out_x, int *out_y) {
    Host_InputRescaleStick2D(raw_x, raw_y, g_deadzone_pct, g_analog_curve, out_x, out_y);
}

int Ac1_MoveOctant(int32_t fwd, int32_t left) {
    int64_t af, al;
    if (fwd == 0 && left == 0) {
        return AC1_OCT_NONE;
    }
    af = (fwd < 0) ? -(int64_t)fwd : (int64_t)fwd;
    al = (left < 0) ? -(int64_t)left : (int64_t)left;
    /* tan(22.5 deg) = sqrt(2) - 1 ~= 0.41421356 */
    if (al * 1000000LL <= af * 414214LL) {
        return (fwd > 0) ? AC1_OCT_FWD : AC1_OCT_BACK;
    }
    if (af * 1000000LL <= al * 414214LL) {
        return (left > 0) ? AC1_OCT_LEFT : AC1_OCT_RIGHT;
    }
    if (fwd > 0) {
        return (left > 0) ? AC1_OCT_FWD_LEFT : AC1_OCT_FWD_RIGHT;
    }
    return (left > 0) ? AC1_OCT_BACK_LEFT : AC1_OCT_BACK_RIGHT;
}

static unsigned int stick_bind_from_raw(int raw_x, int raw_y, int stick) {
    unsigned int m = 0;
    if (stick == 0) {
        if (raw_y < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_UP;
        if (raw_y >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_DOWN;
        if (raw_x < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_LEFT;
        if (raw_x >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_RIGHT;
    } else {
        if (raw_y < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_UP;
        if (raw_y >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_DOWN;
        if (raw_x < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_LEFT;
        if (raw_x >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_RIGHT;
    }
    return m;
}

static unsigned int stick_mask_from_axes(int sx, int sy, int stick) {
    unsigned int m = 0;
    if (stick == 0) {
        if (sy < 0) m |= AC_KEY_LS_UP;
        if (sy > 0) m |= AC_KEY_LS_DOWN;
        if (sx < 0) m |= AC_KEY_LS_LEFT;
        if (sx > 0) m |= AC_KEY_LS_RIGHT;
    } else {
        if (sy < 0) m |= AC_KEY_RS_UP;
        if (sy > 0) m |= AC_KEY_RS_DOWN;
        if (sx < 0) m |= AC_KEY_RS_LEFT;
        if (sx > 0) m |= AC_KEY_RS_RIGHT;
    }
    return m;
}

unsigned int Host_InputStickToFourWayMask(int ax, int ay) {
    int aax = abs(ax);
    int aay = abs(ay);
    unsigned int m = 0;
    if (aay >= 768 && aay * 2 >= aax) {
        m |= (ay < 0) ? AC_KEY_LS_UP : AC_KEY_LS_DOWN;
    }
    if (aax >= 768 && aax * 2 >= aay) {
        m |= (ax < 0) ? AC_KEY_LS_LEFT : AC_KEY_LS_RIGHT;
    }
    return m;
}

static void merge_stick_sample(int *best_x, int *best_y, unsigned int *bind_mask,
                               int raw_x, int raw_y, int stick) {
    int sx, sy;
    long long cur_mag, new_mag;

    *bind_mask |= stick_bind_from_raw(raw_x, raw_y, stick);
    rescale_stick_2d(raw_x, raw_y, &sx, &sy);
    cur_mag = (long long)(*best_x) * (long long)(*best_x) + (long long)(*best_y) * (long long)(*best_y);
    new_mag = (long long)sx * (long long)sx + (long long)sy * (long long)sy;
    if (new_mag > cur_mag) {
        *best_x = sx;
        *best_y = sy;
    }
}

static void poll_scripted_stick(unsigned long long vb, int stick,
                                int *out_x, int *out_y, unsigned int *out_bind) {
    int raw_x = 0, raw_y = 0;
    unsigned int bind = 0;
    int i;

    for (i = 0; i < g_press_count; i++) {
        unsigned int m = g_presses[i].mask;
        int pct, raw_mag;
        if (vb < g_presses[i].start_vb || vb >= g_presses[i].end_vb) {
            continue;
        }
        pct = g_presses[i].pct;
        {
            int dz = current_deadzone();
            raw_mag = dz + ((AC_ANALOG_OUTER - dz) * pct) / 100;
        }
        if (stick == 0 && (m & AC_KEY_LS_MASK)) {
            if (m & AC_KEY_LS_UP)    raw_y -= raw_mag;
            if (m & AC_KEY_LS_DOWN)  raw_y += raw_mag;
            if (m & AC_KEY_LS_LEFT)  raw_x -= raw_mag;
            if (m & AC_KEY_LS_RIGHT) raw_x += raw_mag;
            if (pct >= 50) bind |= (m & AC_KEY_LS_MASK);
        } else if (stick == 1 && (m & AC_KEY_RS_MASK)) {
            if (m & AC_KEY_RS_UP)    raw_y -= raw_mag;
            if (m & AC_KEY_RS_DOWN)  raw_y += raw_mag;
            if (m & AC_KEY_RS_LEFT)  raw_x -= raw_mag;
            if (m & AC_KEY_RS_RIGHT) raw_x += raw_mag;
            if (pct >= 50) bind |= (m & AC_KEY_RS_MASK);
        }
    }
    if (raw_x > 32767) raw_x = 32767;
    if (raw_x < -32767) raw_x = -32767;
    if (raw_y > 32767) raw_y = 32767;
    if (raw_y < -32767) raw_y = -32767;
    rescale_stick_2d(raw_x, raw_y, out_x, out_y);
    *out_bind = bind | stick_bind_from_raw(raw_x, raw_y, stick);
}

static int find_gamepad_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_gamepad_count; i++) {
        if (g_gamepads[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int find_joystick_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void close_joystick_at(int idx, int log_removal) {
    SDL_JoystickID id = g_joysticks[idx].id;
    int i;
    if (g_joysticks[idx].joy) {
        SDL_CloseJoystick(g_joysticks[idx].joy);
    }
    for (i = idx; i + 1 < g_joystick_count; i++) {
        g_joysticks[i] = g_joysticks[i + 1];
    }
    g_joystick_count--;
    if (log_removal) {
        Host_Log("[input] joystick removed (id=%u, remaining=%d)\n", (unsigned)id, g_joystick_count);
    }
}

static int resolve_rumble_gamepad(int port) {
    int i;
    if (port < 0 || port > 1 || g_gamepad_count <= 0) {
        return -1;
    }
    if (!g_split_pads) {
        if (port != 0) {
            return -1;
        }
        if (g_last_active_pad_id != 0) {
            int idx = find_gamepad_index(g_last_active_pad_id);
            if (idx >= 0 && g_gamepads[idx].pad) {
                return idx;
            }
        }
        return g_gamepads[0].pad ? 0 : -1;
    }
    if (g_split_port_id[port] != 0) {
        int idx = find_gamepad_index(g_split_port_id[port]);
        if (idx >= 0 && g_gamepads[idx].pad) {
            return idx;
        }
    }
    {
        SDL_JoystickID other_id = g_split_port_id[1 - port];
        int target = (port == 1 && g_split_port_id[0] == 0) ? 1 : 0;
        int seen = 0;
        for (i = 0; i < g_gamepad_count; i++) {
            if (!g_gamepads[i].pad || (other_id != 0 && g_gamepads[i].id == other_id)) {
                continue;
            }
            if (seen == target) {
                return i;
            }
            seen++;
        }
    }
    return -1;
}

static void flush_rumble_port(int port) {
    int gp_idx = resolve_rumble_gamepad(port);
    SDL_JoystickID cur_id = (gp_idx >= 0) ? g_gamepads[gp_idx].id : 0;
    uint8_t small_m;
    uint8_t large_m;
    int active;
    int changed;
    Uint64 now;

    if (g_last_rumble_id[port] != 0 && g_last_rumble_id[port] != cur_id) {
        int old_idx = find_gamepad_index(g_last_rumble_id[port]);
        if (old_idx >= 0 && g_gamepads[old_idx].pad) {
            SDL_RumbleGamepad(g_gamepads[old_idx].pad, 0, 0, 0);
        }
    }
    small_m = g_rumble_small[port];
    large_m = g_rumble_large[port];
    active = (small_m != 0 || large_m != 0);
    changed = (g_last_rumble_small[port] != small_m ||
               g_last_rumble_large[port] != large_m ||
               g_last_rumble_id[port] != cur_id);
    now = SDL_GetTicks();
    if (!changed && (!active || (now - g_last_rumble_ms[port]) < 120u)) {
        return;
    }
    g_last_rumble_small[port] = small_m;
    g_last_rumble_large[port] = large_m;
    g_last_rumble_id[port] = cur_id;
    g_last_rumble_ms[port] = active ? now : 0u;
    if (cur_id != 0 && g_gamepads[gp_idx].pad) {
        Uint16 low = (Uint16)((unsigned)large_m * 257u);
        Uint16 high = (Uint16)((unsigned)small_m * 257u);
        SDL_RumbleGamepad(g_gamepads[gp_idx].pad, low, high, active ? 250u : 0u);
    }
}

void Host_InputSetVibration(int enabled) {
    g_rumble_enabled = enabled ? 1 : 0;
    if (!g_rumble_enabled) {
        Host_RumbleStopAll();
    }
}

void Host_RumbleStop(int port) {
    if (port != 0 && port != 1) {
        return;
    }
    g_rumble_frames[port] = 0;
    g_rumble_small[port] = 0;
    g_rumble_large[port] = 0;
    flush_rumble_port(port);
}

void Host_RumbleStopAll(void) {
    Host_RumbleStop(0);
    Host_RumbleStop(1);
}

void Host_RumbleTrigger(int port, int intensity, int frames) {
    if (port != 0 && port != 1) {
        return;
    }
    if (!g_rumble_enabled) {
        if (g_rumble_frames[port] || g_rumble_small[port] || g_rumble_large[port]) {
            Host_RumbleStop(port);
        }
        return;
    }
    if (intensity <= 0 || frames <= 0) {
        Host_RumbleStop(port);
        return;
    }
    if (intensity > 255) {
        intensity = 255;
    }
    g_rumble_frames[port] = frames;
    g_rumble_small[port] = (uint8_t)intensity;
    g_rumble_large[port] = (uint8_t)intensity;
    flush_rumble_port(port);
}

void Host_RumbleTick(void) {
    int p;
    for (p = 0; p < 2; p++) {
        if (!g_rumble_enabled) {
            if (g_rumble_frames[p] || g_rumble_small[p] || g_rumble_large[p] ||
                g_last_rumble_small[p] || g_last_rumble_large[p]) {
                Host_RumbleStop(p);
            }
            continue;
        }
        if (g_rumble_frames[p] > 0) {
            g_rumble_frames[p]--;
            if (g_rumble_frames[p] == 0) {
                g_rumble_small[p] = 0;
                g_rumble_large[p] = 0;
            }
            flush_rumble_port(p);
        } else if (g_rumble_small[p] || g_rumble_large[p] ||
                   g_last_rumble_small[p] || g_last_rumble_large[p]) {
            g_rumble_small[p] = 0;
            g_rumble_large[p] = 0;
            flush_rumble_port(p);
        }
    }
}

void Host_RumbleDebugState(int port, uint8_t *out_small, uint8_t *out_large, int *out_frames) {
    if (port != 0 && port != 1) {
        if (out_small) *out_small = 0;
        if (out_large) *out_large = 0;
        if (out_frames) *out_frames = 0;
        return;
    }
    if (out_small) *out_small = g_rumble_small[port];
    if (out_large) *out_large = g_rumble_large[port];
    if (out_frames) *out_frames = g_rumble_frames[port];
}

static void close_gamepad_at(int idx, int log_removal) {
    SDL_JoystickID id = g_gamepads[idx].id;
    int i;
    if (g_gamepads[idx].pad) {
        SDL_RumbleGamepad(g_gamepads[idx].pad, 0, 0, 0);
        SDL_CloseGamepad(g_gamepads[idx].pad);
    }
    for (i = 0; i < 2; i++) {
        if (g_last_rumble_id[i] == id) {
            g_last_rumble_id[i] = 0;
            g_last_rumble_small[i] = 0;
            g_last_rumble_large[i] = 0;
            g_last_rumble_ms[i] = 0;
        }
    }
    for (i = idx; i + 1 < g_gamepad_count; i++) {
        g_gamepads[i] = g_gamepads[i + 1];
    }
    g_gamepad_count--;
    if (log_removal) {
        Host_Log("[input] gamepad removed (id=%u, remaining=%d)\n", (unsigned)id, g_gamepad_count);
    }
}

static void close_joystick_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_joystick_index(id);
    if (idx >= 0) {
        close_joystick_at(idx, log_removal);
    }
}

static void close_gamepad_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_gamepad_index(id);
    if (idx >= 0) {
        close_gamepad_at(idx, log_removal);
    }
}

void Host_InputAxisLatchInit(int *latched, int *init_val, int raw_val, int is_trigger) {
    if (!latched || !init_val) {
        return;
    }
    if (is_trigger) {
        if (raw_val > AC_TRIGGER_ON) {
            *latched = 1;
            *init_val = raw_val;
        } else {
            *latched = 0;
            *init_val = 0;
        }
    } else {
        if (abs(raw_val) > 16000) {
            *latched = 1;
            *init_val = raw_val;
        } else {
            *latched = 0;
            *init_val = 0;
        }
    }
}

int Host_InputAxisLatchFilter(int *latched, int init_val, int raw_val, int is_trigger) {
    if (!latched || !(*latched)) {
        return raw_val;
    }
    if (is_trigger) {
        if (raw_val < (AC_TRIGGER_ON / 2) || abs(raw_val - init_val) >= 8000) {
            *latched = 0;
            return raw_val;
        }
        return 0;
    }
    if (abs(raw_val) <= 8000 || abs(raw_val - init_val) >= 8000) {
        *latched = 0;
        return raw_val;
    }
    return 0;
}

static void init_gamepad_axis_latches(GamepadSlot *slot) {
    static const SDL_GamepadAxis k_axes[6] = {
        SDL_GAMEPAD_AXIS_LEFTX,
        SDL_GAMEPAD_AXIS_LEFTY,
        SDL_GAMEPAD_AXIS_RIGHTX,
        SDL_GAMEPAD_AXIS_RIGHTY,
        SDL_GAMEPAD_AXIS_LEFT_TRIGGER,
        SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
    };
    unsigned int mask = 0;
    int a;
    if (!slot || !slot->pad) {
        return;
    }
    for (a = 0; a < 6; a++) {
        int raw = SDL_GetGamepadAxis(slot->pad, k_axes[a]);
        int is_trig = (a >= 4) ? 1 : 0;
        Host_InputAxisLatchInit(&slot->axis_latched[a], &slot->axis_init[a], raw, is_trig);
        if (slot->axis_latched[a]) {
            mask |= (1u << a);
        }
    }
    if (mask != 0) {
        Host_Log("[input] gamepad id=%u (\"%s\") suppressing uncentered initial axes (mask=0x%X)\n",
                 (unsigned)slot->id,
                 SDL_GetGamepadName(slot->pad) ? SDL_GetGamepadName(slot->pad) : "Unknown",
                 mask);
    }
}

static void init_joystick_axis_latches(JoystickSlot *slot) {
    unsigned int mask = 0;
    int naxes, a;
    if (!slot || !slot->joy) {
        return;
    }
    memset(slot->axis_latched, 0, sizeof(slot->axis_latched));
    memset(slot->axis_init, 0, sizeof(slot->axis_init));
    naxes = SDL_GetNumJoystickAxes(slot->joy);
    if (naxes > 6) {
        naxes = 6;
    }
    for (a = 0; a < naxes; a++) {
        int raw = SDL_GetJoystickAxis(slot->joy, a);
        int is_trig = (a >= 4) ? 1 : 0;
        Host_InputAxisLatchInit(&slot->axis_latched[a], &slot->axis_init[a], raw, is_trig);
        if (slot->axis_latched[a]) {
            mask |= (1u << a);
        }
    }
    if (mask != 0) {
        Host_Log("[input] joystick id=%u (\"%s\") suppressing uncentered initial axes (mask=0x%X)\n",
                 (unsigned)slot->id,
                 SDL_GetJoystickName(slot->joy) ? SDL_GetJoystickName(slot->joy) : "Unknown",
                 mask);
    }
}

static void open_device_by_id(SDL_JoystickID id) {
    char guid_str[40];
    SDL_GUID guid;

    if (id == 0) {
        return;
    }
    guid = SDL_GetJoystickGUIDForID(id);
    SDL_GUIDToString(guid, guid_str, sizeof(guid_str));
    if (SDL_IsGamepad(id)) {
        SDL_Gamepad *pad;
        SDL_Joystick *joy;
        char *mapping;
        if (find_gamepad_index(id) >= 0) {
            return;
        }
        if (g_gamepad_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        pad = SDL_OpenGamepad(id);
        if (!pad) {
            Host_Log("[input] gamepad open failed (id=%u, guid=%s): %s\n",
                     (unsigned)id, guid_str, SDL_GetError());
            return;
        }
        /* Upgrade/deduplicate if this device was previously opened as a raw joystick. */
        close_joystick_by_id(id, 0);
        g_gamepads[g_gamepad_count].pad = pad;
        g_gamepads[g_gamepad_count].id = id;
        init_gamepad_axis_latches(&g_gamepads[g_gamepad_count]);
        g_gamepad_count++;
        joy = SDL_GetGamepadJoystick(pad);
        if (Host_DiagInput()) {
            mapping = SDL_GetGamepadMapping(pad);
            Host_Log("[input] gamepad added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s type=%d steam=0x%llX axes=%d btns=%d hats=%d mapping=\"%s\"\n",
                     (unsigned)id, g_gamepad_count,
                     SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "Unknown",
                     (unsigned)SDL_GetGamepadVendor(pad),
                     (unsigned)SDL_GetGamepadProduct(pad),
                     guid_str,
                     (int)SDL_GetGamepadType(pad),
                     (unsigned long long)SDL_GetGamepadSteamHandle(pad),
                     joy ? SDL_GetNumJoystickAxes(joy) : -1,
                     joy ? SDL_GetNumJoystickButtons(joy) : -1,
                     joy ? SDL_GetNumJoystickHats(joy) : -1,
                     mapping ? mapping : "");
            if (mapping) {
                SDL_free(mapping);
            }
        } else {
            Host_Log("[input] gamepad added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s type=%d steam=0x%llX axes=%d btns=%d hats=%d\n",
                     (unsigned)id, g_gamepad_count,
                     SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "Unknown",
                     (unsigned)SDL_GetGamepadVendor(pad),
                     (unsigned)SDL_GetGamepadProduct(pad),
                     guid_str,
                     (int)SDL_GetGamepadType(pad),
                     (unsigned long long)SDL_GetGamepadSteamHandle(pad),
                     joy ? SDL_GetNumJoystickAxes(joy) : -1,
                     joy ? SDL_GetNumJoystickButtons(joy) : -1,
                     joy ? SDL_GetNumJoystickHats(joy) : -1);
        }
    } else {
        SDL_Joystick *joy;
        Uint16 vid, pid;
        SDL_JoystickType jtype;
        int is_t16000m, is_flight_stick;
        if (find_gamepad_index(id) >= 0 || find_joystick_index(id) >= 0) {
            return;
        }
        if (g_joystick_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        joy = SDL_OpenJoystick(id);
        if (!joy) {
            Host_Log("[input] joystick open failed (id=%u, guid=%s): %s\n",
                     (unsigned)id, guid_str, SDL_GetError());
            return;
        }
        vid = SDL_GetJoystickVendor(joy);
        pid = SDL_GetJoystickProduct(joy);
        jtype = SDL_GetJoystickType(joy);
        is_t16000m = (vid == AC_STICK_VID_THRUSTMASTER && pid == AC_STICK_PID_T16000M) ? 1 : 0;
        is_flight_stick = (is_t16000m || jtype == SDL_JOYSTICK_TYPE_FLIGHT_STICK) ? 1 : 0;
        g_joysticks[g_joystick_count].joy = joy;
        g_joysticks[g_joystick_count].id = id;
        g_joysticks[g_joystick_count].is_flight_stick = is_flight_stick;
        g_joysticks[g_joystick_count].is_t16000m = is_t16000m;
        if (is_flight_stick) {
            memset(g_joysticks[g_joystick_count].axis_latched, 0, sizeof(g_joysticks[g_joystick_count].axis_latched));
            memset(g_joysticks[g_joystick_count].axis_init, 0, sizeof(g_joysticks[g_joystick_count].axis_init));
        } else {
            init_joystick_axis_latches(&g_joysticks[g_joystick_count]);
        }
        g_joystick_count++;
        Host_Log("[input] joystick added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s type=%d flight_stick=%d t16000m=%d is_gamepad=0 axes=%d btns=%d hats=%d\n",
                 (unsigned)id, g_joystick_count,
                 SDL_GetJoystickName(joy) ? SDL_GetJoystickName(joy) : "Unknown",
                 (unsigned)vid,
                 (unsigned)pid,
                 guid_str,
                 (int)jtype,
                 is_flight_stick,
                 is_t16000m,
                 SDL_GetNumJoystickAxes(joy),
                 SDL_GetNumJoystickButtons(joy),
                 SDL_GetNumJoystickHats(joy));
    }
}

static void rescan_devices(void) {
    int count = 0;
    int i;
    SDL_JoystickID *ids;

    for (i = g_gamepad_count - 1; i >= 0; i--) {
        if (!SDL_GamepadConnected(g_gamepads[i].pad)) {
            close_gamepad_at(i, 1);
        }
    }
    for (i = g_joystick_count - 1; i >= 0; i--) {
        if (!SDL_JoystickConnected(g_joysticks[i].joy)) {
            close_joystick_at(i, 1);
        }
    }
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    ids = SDL_GetJoysticks(&count);
    if (ids) {
        for (i = 0; i < count; i++) {
            open_device_by_id(ids[i]);
        }
        SDL_free(ids);
    }
}

void Host_InputRescanDevices(void) {
    SDL_UpdateGamepads();
    SDL_UpdateJoysticks();
    rescan_devices();
}

void Host_InputOnFocusLost(void) {
    Host_RumbleStopAll();
    g_window_focused = 0;
    g_mouse_buttons = 0;
    g_wheel_up_ticks = 0;
    g_wheel_dn_ticks = 0;
    g_mouse_dx = 0.0f;
    g_mouse_dy = 0.0f;
    g_kbm_action_mask = 0;
    clear_stick_actions();
    g_touch_buttons = 0;
    g_touch_lx = 0;
    g_touch_ly = 0;
    g_touch_rx = 0;
    g_touch_ry = 0;
    text_queue_clear();
    SDL_ResetKeyboard();
    Host_Log("[input] window focus lost\n");
}

void Host_InputOnFocusGained(void) {
    g_window_focused = 1;
    SDL_ResetKeyboard();
    SDL_UpdateGamepads();
    SDL_UpdateJoysticks();
    rescan_devices();
    Host_Log("[input] window focus gained (pads=%d joys=%d)\n",
             g_gamepad_count, g_joystick_count);
}

void Host_InputInit(int split_pads) {
    int count = 0;
    int i;
    SDL_JoystickID *ids;

    g_split_pads = split_pads ? 1 : 0;
    g_last_active_pad_id = 0;
    g_split_port_id[0] = 0;
    g_split_port_id[1] = 0;
    g_split_port_active[0] = 0;
    g_split_port_active[1] = 0;
    g_split_port0_claim_vb = 0;
    g_window_focused = 1;
    g_last_rescan_vb = 0;
    Host_InputResetLogBudget();
    clear_stick_actions();
    g_pad_raw_buttons[0] = 0;
    g_pad_raw_buttons[1] = 0;
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    memset(g_pad_stick_x, 0, sizeof(g_pad_stick_x));
    memset(g_pad_stick_y, 0, sizeof(g_pad_stick_y));
    memset(g_pad_stick_bind, 0, sizeof(g_pad_stick_bind));
    g_pad_lstick[0] = 0;
    g_pad_lstick[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;
    memset(g_rumble_frames, 0, sizeof(g_rumble_frames));
    memset(g_rumble_small, 0, sizeof(g_rumble_small));
    memset(g_rumble_large, 0, sizeof(g_rumble_large));
    memset(g_last_rumble_small, 0, sizeof(g_last_rumble_small));
    memset(g_last_rumble_large, 0, sizeof(g_last_rumble_large));
    memset(g_last_rumble_ms, 0, sizeof(g_last_rumble_ms));
    memset(g_last_rumble_id, 0, sizeof(g_last_rumble_id));

    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    ids = SDL_GetJoysticks(&count);
    Host_Log("[input] init: split_pads=%d initial_joysticks=%d\n", g_split_pads, count);
    if (ids) {
        for (i = 0; i < count; i++) {
            open_device_by_id(ids[i]);
        }
        SDL_free(ids);
    }
}

static int is_device_connected_id(SDL_JoystickID id) {
    return (id != 0) && (find_gamepad_index(id) >= 0 || find_joystick_index(id) >= 0);
}

static int pad_input_is_active(unsigned short btns, int lx, int ly, int rx, int ry) {
    return btns != 0 || abs(lx) > 8000 || abs(ly) > 8000 || abs(rx) > 8000 || abs(ry) > 8000;
}

static int resolve_split_target(SDL_JoystickID id, const char *name, int is_active,
                                unsigned short btns, int lx, int ly, int rx, int ry,
                                unsigned short p0_btns, int p0_lx, int p0_ly, int p0_rx, int p0_ry,
                                int p0_sampled, unsigned long long vb) {
    if (!g_split_pads) {
        if (is_active) {
            g_last_active_pad_id = id;
        }
        return 0;
    }
    if (id == g_split_port_id[0]) {
        if (is_active) {
            g_split_port_active[0] = 1;
        }
        return 0;
    }
    if (id == g_split_port_id[1]) {
        if (is_active) {
            g_split_port_active[1] = 1;
        }
        return 1;
    }
    if (is_active) {
        if (!g_split_port_active[0]) {
            g_split_port_id[0] = id;
            g_split_port_active[0] = 1;
            g_split_port0_claim_vb = vb;
            Host_Log("[input] split port 0 claimed by id=%u name=\"%s\" (pads=%d joys=%d)\n",
                     (unsigned)id, name ? name : "Unknown", g_gamepad_count, g_joystick_count);
            return 0;
        }
        if (!g_split_port_active[1]) {
            if (vb == g_split_port0_claim_vb) {
                return -1;
            }
            if (p0_sampled && btns == p0_btns &&
                abs(lx - p0_lx) < 512 && abs(ly - p0_ly) < 512 &&
                abs(rx - p0_rx) < 512 && abs(ry - p0_ry) < 512) {
                return -1;
            }
            g_split_port_id[1] = id;
            g_split_port_active[1] = 1;
            Host_Log("[input] split port 1 claimed by id=%u name=\"%s\" (pads=%d joys=%d)\n",
                     (unsigned)id, name ? name : "Unknown", g_gamepad_count, g_joystick_count);
            return 1;
        }
    }
    return -1;
}

void Host_InputSetSplitPads(int enable) {
    Host_RumbleStopAll();
    g_split_pads = enable ? 1 : 0;
    g_split_port_id[0] = 0;
    g_split_port_id[1] = 0;
    g_split_port_active[0] = 0;
    g_split_port_active[1] = 0;
    g_split_port0_claim_vb = 0;
    if (g_split_pads && g_last_active_pad_id != 0 && is_device_connected_id(g_last_active_pad_id)) {
        g_split_port_id[0] = g_last_active_pad_id;
        g_split_port_active[0] = 1;
        g_split_port0_claim_vb = Host_VBlankCount();
        Host_Log("[input] split port 0 pre-assigned to menu pad id=%u (pads=%d joys=%d)\n",
                 (unsigned)g_last_active_pad_id, g_gamepad_count, g_joystick_count);
    }
}

int Host_InputGetSplitPads(void) {
    return g_split_pads;
}

void Host_InputShutdown(void) {
    Host_RumbleStopAll();
    while (g_gamepad_count > 0) {
        close_gamepad_at(g_gamepad_count - 1, 0);
    }
    while (g_joystick_count > 0) {
        close_joystick_at(g_joystick_count - 1, 0);
    }
    memset(g_rumble_frames, 0, sizeof(g_rumble_frames));
    memset(g_rumble_small, 0, sizeof(g_rumble_small));
    memset(g_rumble_large, 0, sizeof(g_rumble_large));
    memset(g_last_rumble_small, 0, sizeof(g_last_rumble_small));
    memset(g_last_rumble_large, 0, sizeof(g_last_rumble_large));
    memset(g_last_rumble_ms, 0, sizeof(g_last_rumble_ms));
    memset(g_last_rumble_id, 0, sizeof(g_last_rumble_id));
    g_last_active_pad_id = 0;
    g_split_port_id[0] = 0;
    g_split_port_id[1] = 0;
    g_split_port_active[0] = 0;
    g_split_port_active[1] = 0;
    g_split_port0_claim_vb = 0;
    g_pad_raw_buttons[0] = 0;
    g_pad_raw_buttons[1] = 0;
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    memset(g_pad_stick_x, 0, sizeof(g_pad_stick_x));
    memset(g_pad_stick_y, 0, sizeof(g_pad_stick_y));
    memset(g_pad_stick_bind, 0, sizeof(g_pad_stick_bind));
    g_pad_lstick[0] = 0;
    g_pad_lstick[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;
    g_mouse_buttons = 0;
    g_wheel_up_ticks = 0;
    g_wheel_dn_ticks = 0;
    g_mouse_dx = 0.0f;
    g_mouse_dy = 0.0f;
    g_kbm_action_mask = 0;
    clear_stick_actions();
    g_rebinding = 0;
    g_rebind_mode = 0;
    g_rebind_ready = 0;
    g_rebind_result = 0;
    g_rebind_suppress_ticks = 0;
    g_stick_rebind_count = 0;
    Host_MouseAimReset();
}

static int mouse_button_to_bind(Uint8 button) {
    switch (button) {
    case SDL_BUTTON_LEFT:   return AC_BIND_MOUSE_LEFT;
    case SDL_BUTTON_MIDDLE: return AC_BIND_MOUSE_MID;
    case SDL_BUTTON_RIGHT:  return AC_BIND_MOUSE_RIGHT;
    case SDL_BUTTON_X1:     return AC_BIND_MOUSE_X1;
    case SDL_BUTTON_X2:     return AC_BIND_MOUSE_X2;
    default:                return AC_BIND_NONE;
    }
}

void Host_InputHandleEvent(const SDL_Event *ev) {
    if (!ev) {
        return;
    }
    if (g_rebinding && g_rebind_mode == 2) {
        if (ev->type == SDL_EVENT_KEY_UP || ev->type == SDL_EVENT_GAMEPAD_BUTTON_UP ||
            ev->type == SDL_EVENT_JOYSTICK_BUTTON_UP) {
            if (!g_rebind_ready) {
                g_rebind_ready = 1;
                snapshot_stick_rebind_baselines();
            }
            return;
        }
        if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat) {
            SDL_Scancode sc = ev->key.scancode;
            int is_confirm_key = (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                                  sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z);
            if (!g_rebind_ready && is_confirm_key) {
                g_rebind_ready = 1;
                snapshot_stick_rebind_baselines();
                return;
            }
            if (sc == SDL_SCANCODE_ESCAPE) {
                g_rebind_result = -1;
                g_rebind_code = AC_STICK_BIND_NONE;
            } else if (sc == SDL_SCANCODE_DELETE || sc == SDL_SCANCODE_BACKSPACE) {
                g_rebind_result = 2;
                g_rebind_code = AC_STICK_BIND_NONE;
            } else {
                return;
            }
            g_rebinding = 0;
            g_rebind_mode = 0;
            g_rebind_ready = 0;
            g_rebind_suppress_ticks = 6;
            return;
        }
        if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            if (ev->gbutton.button == SDL_GAMEPAD_BUTTON_EAST ||
                ev->gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
                g_rebind_result = -1;
                g_rebind_code = AC_STICK_BIND_NONE;
            } else if (ev->gbutton.button == SDL_GAMEPAD_BUTTON_WEST) {
                g_rebind_result = 2;
                g_rebind_code = AC_STICK_BIND_NONE;
            } else if (!g_rebind_ready && ev->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) {
                g_rebind_ready = 1;
                snapshot_stick_rebind_baselines();
                return;
            } else {
                return;
            }
            g_rebinding = 0;
            g_rebind_mode = 0;
            g_rebind_ready = 0;
            g_rebind_suppress_ticks = 6;
            return;
        }
        if (ev->type == SDL_EVENT_JOYSTICK_BUTTON_DOWN) {
            int btn = (int)ev->jbutton.button;
            int jidx = find_joystick_index(ev->jbutton.which);
            if (jidx >= 0 && !g_joysticks[jidx].is_flight_stick) {
                return;
            }
            if (!g_rebind_ready && btn == 0) {
                g_rebind_ready = 1;
                snapshot_stick_rebind_baselines();
                return;
            }
            if (btn >= 0 && btn < 32) {
                g_rebind_result = 1;
                g_rebind_code = AC_STICK_BTN(btn);
                g_rebinding = 0;
                g_rebind_mode = 0;
                g_rebind_ready = 0;
                g_rebind_suppress_ticks = 6;
            }
            return;
        }
        if (ev->type == SDL_EVENT_JOYSTICK_HAT_MOTION) {
            Uint8 hat = ev->jhat.value;
            int code = AC_STICK_BIND_NONE;
            int jidx = find_joystick_index(ev->jhat.which);
            if (jidx >= 0 && !g_joysticks[jidx].is_flight_stick) {
                return;
            }
            if (hat == SDL_HAT_UP)         code = AC_STICK_BIND_HAT_UP;
            else if (hat == SDL_HAT_DOWN)  code = AC_STICK_BIND_HAT_DOWN;
            else if (hat == SDL_HAT_LEFT)  code = AC_STICK_BIND_HAT_LEFT;
            else if (hat == SDL_HAT_RIGHT) code = AC_STICK_BIND_HAT_RIGHT;
            if (code != AC_STICK_BIND_NONE) {
                g_rebind_result = 1;
                g_rebind_code = code;
                g_rebinding = 0;
                g_rebind_mode = 0;
                g_rebind_ready = 0;
                g_rebind_suppress_ticks = 6;
            }
            return;
        }
        if (ev->type == SDL_EVENT_JOYSTICK_AXIS_MOTION) {
            int jidx = find_joystick_index(ev->jaxis.which);
            int code;
            if (!g_rebind_ready) {
                return;
            }
            if (jidx >= 0 && !g_joysticks[jidx].is_flight_stick) {
                return;
            }
            code = stick_rebind_try_capture_axis(ev->jaxis.which, (int)ev->jaxis.axis, (int)ev->jaxis.value);
            if (code != AC_STICK_BIND_NONE) {
                g_rebind_result = 1;
                g_rebind_code = code;
                g_rebinding = 0;
                g_rebind_mode = 0;
                g_rebind_ready = 0;
                g_rebind_suppress_ticks = 6;
            }
            return;
        }
    }
    if (g_rebinding && g_rebind_mode == 1) {
        if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat) {
            SDL_Scancode sc = ev->key.scancode;
            int is_confirm_key = (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                                  sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z);
            if (g_kbm_binds_init && g_kbm_binds[AC_KBM_BOOST] > 0 &&
                g_kbm_binds[AC_KBM_BOOST] < SDL_SCANCODE_COUNT &&
                (int)sc == g_kbm_binds[AC_KBM_BOOST]) {
                is_confirm_key = 1;
            }
            if (!g_rebind_ready && is_confirm_key) {
                g_rebind_ready = 1;
                return;
            }
            if (sc == SDL_SCANCODE_ESCAPE) {
                g_rebind_result = -1;
                g_rebind_code = AC_BIND_NONE;
            } else if (sc == SDL_SCANCODE_DELETE) {
                g_rebind_result = 2;
                g_rebind_code = AC_BIND_NONE;
            } else if (sc != SDL_SCANCODE_UNKNOWN) {
                g_rebind_result = 1;
                g_rebind_code = (int)sc;
            } else {
                return;
            }
            g_rebinding = 0;
            g_rebind_mode = 0;
            g_rebind_ready = 0;
            g_rebind_suppress_ticks = 6;
            return;
        }
        if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            int code = mouse_button_to_bind(ev->button.button);
            if (!g_rebind_ready && g_kbm_binds_init && code != AC_BIND_NONE &&
                code == g_kbm_binds[AC_KBM_BOOST]) {
                g_rebind_ready = 1;
                return;
            }
            if (code != AC_BIND_NONE) {
                g_rebind_result = 1;
                g_rebind_code = code;
                g_rebinding = 0;
                g_rebind_mode = 0;
                g_rebind_ready = 0;
                g_rebind_suppress_ticks = 6;
                return;
            }
        }
        if (ev->type == SDL_EVENT_MOUSE_BUTTON_UP) {
            int code = mouse_button_to_bind(ev->button.button);
            if (g_kbm_binds_init && code != AC_BIND_NONE &&
                code == g_kbm_binds[AC_KBM_BOOST]) {
                g_rebind_ready = 1;
                return;
            }
        }
        if (ev->type == SDL_EVENT_MOUSE_WHEEL) {
            if (ev->wheel.y > 0.0f) {
                g_rebind_result = 1;
                g_rebind_code = AC_BIND_WHEEL_UP;
            } else if (ev->wheel.y < 0.0f) {
                g_rebind_result = 1;
                g_rebind_code = AC_BIND_WHEEL_DOWN;
            } else {
                return;
            }
            g_rebinding = 0;
            g_rebind_mode = 0;
            g_rebind_ready = 0;
            g_rebind_suppress_ticks = 6;
            return;
        }
        if (ev->type == SDL_EVENT_KEY_UP) {
            g_rebind_ready = 1;
            return;
        }
        if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            if (ev->gbutton.button == SDL_GAMEPAD_BUTTON_EAST ||
                ev->gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
                g_rebind_result = -1;
                g_rebind_code = AC_BIND_NONE;
                g_rebinding = 0;
                g_rebind_mode = 0;
                g_rebind_ready = 0;
                g_rebind_suppress_ticks = 6;
                return;
            }
        }
    }
    if (!g_rebinding && g_text_ttl > 0 && g_window_focused) {
        if (ev->type == SDL_EVENT_TEXT_INPUT && ev->text.text) {
            const unsigned char *s = (const unsigned char *)ev->text.text;
            while (*s) {
                if (*s >= 0x20 && *s <= 0x7E) {
                    if ((g_text_flags & HOST_TEXT_FLAG_ALLOW_ARROWS) && *s == '=') {
                        s++;
                        continue;
                    }
                    text_queue_push(HOST_TEXT_KEY_NONE, (char)*s);
                }
                s++;
            }
            return;
        }
        if (ev->type == SDL_EVENT_KEY_DOWN) {
            SDL_Scancode sc = ev->key.scancode;
            if ((ev->key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) &&
                sc == SDL_SCANCODE_V && !ev->key.repeat) {
                char *clip = SDL_GetClipboardText();
                if (clip) {
                    int n = 0;
                    const unsigned char *s = (const unsigned char *)clip;
                    while (*s && n < 64) {
                        if (*s >= 0x20 && *s <= 0x7E) {
                            text_queue_push(HOST_TEXT_KEY_NONE, (char)*s);
                            n++;
                        }
                        s++;
                    }
                    SDL_free(clip);
                }
                return;
            } else if (sc == SDL_SCANCODE_BACKSPACE) {
                text_queue_push(HOST_TEXT_KEY_BACKSPACE, ev->key.repeat ? 1 : 0);
                return;
            } else if (sc == SDL_SCANCODE_DELETE) {
                text_queue_push(HOST_TEXT_KEY_DELETE, 0);
                return;
            } else if ((sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) && !ev->key.repeat) {
                if (ev->key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) {
                    text_queue_push(HOST_TEXT_KEY_CONFIRM, 0);
                } else {
                    text_queue_push(HOST_TEXT_KEY_ENTER, 0);
                }
                return;
            } else if (sc == SDL_SCANCODE_END && !ev->key.repeat) {
                text_queue_push(HOST_TEXT_KEY_END, 0);
                return;
            } else if (sc == SDL_SCANCODE_ESCAPE && !ev->key.repeat &&
                       (g_text_flags & HOST_TEXT_FLAG_CAPTURE_ESC)) {
                text_queue_push(HOST_TEXT_KEY_ESCAPE, 0);
                return;
            }
        }
    }
    switch (ev->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (ev->button.button >= 1 && ev->button.button <= 5) {
            g_mouse_buttons |= (1u << ev->button.button);
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (ev->button.button >= 1 && ev->button.button <= 5) {
            g_mouse_buttons &= ~(1u << ev->button.button);
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (ev->wheel.y > 0.0f) {
            g_wheel_up_ticks = 3;
        } else if (ev->wheel.y < 0.0f) {
            g_wheel_dn_ticks = 3;
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (g_mouse_captured && g_combat_mode == 1 && g_mouse_aim_enabled && g_window_focused) {
            g_mouse_dx += ev->motion.xrel;
            g_mouse_dy += ev->motion.yrel;
        }
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        open_device_by_id(ev->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        close_gamepad_by_id(ev->gdevice.which, 1);
        break;
    case SDL_EVENT_GAMEPAD_REMAPPED:
    case SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED: {
        SDL_JoystickID id = ev->gdevice.which;
        int gp_idx = find_gamepad_index(id);
        int is_gp = SDL_IsGamepad(id) ? 1 : 0;
        const char *name = "Unknown";
        unsigned long long steam_h = 0;
        if (gp_idx >= 0) {
            SDL_Gamepad *pad = g_gamepads[gp_idx].pad;
            if (SDL_GetGamepadName(pad)) {
                name = SDL_GetGamepadName(pad);
            }
            steam_h = (unsigned long long)SDL_GetGamepadSteamHandle(pad);
        }
        Host_Log("[input] gamepad %s (id=%u, is_gamepad=%d, steam=0x%llX): \"%s\"\n",
                 ev->type == SDL_EVENT_GAMEPAD_REMAPPED ? "remapped" : "steam_handle_updated",
                 (unsigned)id, is_gp, steam_h, name);
        if (gp_idx < 0 && is_gp) {
            open_device_by_id(id);
        } else if (gp_idx >= 0 && ev->type == SDL_EVENT_GAMEPAD_REMAPPED) {
            init_gamepad_axis_latches(&g_gamepads[gp_idx]);
        }
        break;
    }
    case SDL_EVENT_JOYSTICK_ADDED:
        open_device_by_id(ev->jdevice.which);
        break;
    case SDL_EVENT_JOYSTICK_REMOVED:
        close_joystick_by_id(ev->jdevice.which, 1);
        break;
    default:
        break;
    }
}

static int is_kbm_bind_active(const bool *keys, int code, unsigned int mouse_buttons,
                              int wheel_up, int wheel_dn) {
    if (code == AC_BIND_NONE) {
        return 0;
    }
    if (code >= AC_BIND_MOUSE_LEFT && code <= AC_BIND_MOUSE_X2) {
        int btn = code - AC_BIND_MOUSE_LEFT + 1;
        return (mouse_buttons & (1u << btn)) != 0;
    }
    if (code == AC_BIND_WHEEL_UP) {
        return wheel_up > 0;
    }
    if (code == AC_BIND_WHEEL_DOWN) {
        return wheel_dn > 0;
    }
    if (keys && code > 0 && code < SDL_SCANCODE_COUNT) {
        return keys[code] ? 1 : 0;
    }
    return 0;
}

static int kbm_code_is_bound(const int *binds, int code) {
    int i;
    if (!binds || code == AC_BIND_NONE) {
        return 0;
    }
    for (i = 0; i < AC_KBM_ACT_COUNT; i++) {
        if (binds[i] == code) {
            return 1;
        }
    }
    return 0;
}

unsigned short Host_InputMapKbmMenu(const int *binds, int mouse_aim, const bool *keys,
                                    unsigned int mouse_buttons, int wheel_up, int wheel_dn) {
    unsigned short btns = 0;
    int strafe_is_lr;
    int left_act, right_act, l1_act, r1_act;

    if (!binds) {
        return 0;
    }
    strafe_is_lr = mouse_aim ||
        (binds[AC_KBM_TURN_L] != SDL_SCANCODE_LEFT &&
         binds[AC_KBM_TURN_R] != SDL_SCANCODE_RIGHT &&
         binds[AC_KBM_STRAFE_L] != SDL_SCANCODE_Q &&
         binds[AC_KBM_STRAFE_R] != SDL_SCANCODE_E);
    left_act  = strafe_is_lr ? AC_KBM_STRAFE_L : AC_KBM_TURN_L;
    right_act = strafe_is_lr ? AC_KBM_STRAFE_R : AC_KBM_TURN_R;
    l1_act    = strafe_is_lr ? AC_KBM_TURN_L   : AC_KBM_STRAFE_L;
    r1_act    = strafe_is_lr ? AC_KBM_TURN_R   : AC_KBM_STRAFE_R;

    if (is_kbm_bind_active(keys, binds[AC_KBM_FORWARD], mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_UP;
    if (is_kbm_bind_active(keys, binds[AC_KBM_BACK],    mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_DOWN;
    if (is_kbm_bind_active(keys, binds[left_act],       mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_LEFT;
    if (is_kbm_bind_active(keys, binds[right_act],      mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_RIGHT;
    if (is_kbm_bind_active(keys, binds[l1_act],         mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_L1;
    if (is_kbm_bind_active(keys, binds[r1_act],         mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_R1;
    if (is_kbm_bind_active(keys, binds[AC_KBM_LOOK_UP], mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_L2;
    if (is_kbm_bind_active(keys, binds[AC_KBM_LOOK_DN], mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_R2;
    if (is_kbm_bind_active(keys, binds[AC_KBM_BOOST],   mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_CROSS;
    if (is_kbm_bind_active(keys, binds[AC_KBM_ACTION],  mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_CIRCLE;
    if (is_kbm_bind_active(keys, binds[AC_KBM_CHANGE],  mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_TRIANGLE;
    if (is_kbm_bind_active(keys, binds[AC_KBM_FIRE],    mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_SQUARE;
    if (is_kbm_bind_active(keys, binds[AC_KBM_PAUSE],   mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_START;
    if (is_kbm_bind_active(keys, binds[AC_KBM_CAMERA],  mouse_buttons, wheel_up, wheel_dn)) btns |= PS1_BTN_SELECT;

    /* Lockout-safety fallbacks for unbound keys only. */
    if (keys) {
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_UP)    && keys[SDL_SCANCODE_UP])    btns |= PS1_BTN_UP;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_DOWN)  && keys[SDL_SCANCODE_DOWN])  btns |= PS1_BTN_DOWN;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_LEFT)  && keys[SDL_SCANCODE_LEFT])  btns |= PS1_BTN_LEFT;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_RIGHT) && keys[SDL_SCANCODE_RIGHT]) btns |= PS1_BTN_RIGHT;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_RETURN)    && keys[SDL_SCANCODE_RETURN])    btns |= PS1_BTN_START;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_BACKSPACE) && keys[SDL_SCANCODE_BACKSPACE]) btns |= PS1_BTN_CIRCLE;
        if (!kbm_code_is_bound(binds, SDL_SCANCODE_EQUALS) && keys[SDL_SCANCODE_EQUALS] &&
            !keys[SDL_SCANCODE_LSHIFT] && !keys[SDL_SCANCODE_RSHIFT]) {
            btns |= PS1_BTN_CROSS;
        }
        if (binds[AC_KBM_BOOST] == AC_BIND_NONE) {
            if (!kbm_code_is_bound(binds, SDL_SCANCODE_Z) && keys[SDL_SCANCODE_Z]) btns |= PS1_BTN_CROSS;
            if (!kbm_code_is_bound(binds, SDL_SCANCODE_RETURN) && keys[SDL_SCANCODE_RETURN]) btns |= PS1_BTN_CROSS;
        }
        if (binds[AC_KBM_ACTION] == AC_BIND_NONE) {
            if (!kbm_code_is_bound(binds, SDL_SCANCODE_X) && keys[SDL_SCANCODE_X]) btns |= PS1_BTN_CIRCLE;
        }
    }
    return btns;
}

unsigned short Host_InputMapTextNav(int flags, const bool *keys) {
    unsigned short btns = 0;
    if (!keys || !(flags & HOST_TEXT_FLAG_ALLOW_ARROWS)) {
        return 0;
    }
    if (keys[SDL_SCANCODE_UP])    btns |= PS1_BTN_UP;
    if (keys[SDL_SCANCODE_DOWN])  btns |= PS1_BTN_DOWN;
    if (keys[SDL_SCANCODE_LEFT])  btns |= PS1_BTN_LEFT;
    if (keys[SDL_SCANCODE_RIGHT]) btns |= PS1_BTN_RIGHT;
    if (keys[SDL_SCANCODE_EQUALS] &&
        !keys[SDL_SCANCODE_LSHIFT] && !keys[SDL_SCANCODE_RSHIFT]) {
        btns |= PS1_BTN_CROSS;
    }
    return btns;
}

static unsigned short poll_keyboard(void) {
    unsigned short btns = 0;
    const bool *keys = SDL_GetKeyboardState(NULL);
    if (!keys || Host_EmblemHoldsKeyboard(keys) || g_rebinding || g_rebind_suppress_ticks > 0 || g_combat_mode != 0) {
        return 0;
    }
    if (g_text_ttl > 0) {
        return Host_InputMapTextNav(g_text_flags, keys);
    }
    if (g_text_wait_release > 0) {
        if (!keys[SDL_SCANCODE_RETURN] && !keys[SDL_SCANCODE_KP_ENTER] &&
            !keys[SDL_SCANCODE_ESCAPE] && !keys[SDL_SCANCODE_BACKSPACE] &&
            !keys[SDL_SCANCODE_EQUALS]) {
            g_text_wait_release = 0;
        } else {
            g_text_wait_release--;
            return 0;
        }
    }
    if (g_kbm_binds_init) {
        return Host_InputMapKbmMenu(g_kbm_binds, g_mouse_aim_enabled, keys,
                                    g_mouse_buttons, g_wheel_up_ticks, g_wheel_dn_ticks);
    }
    if (keys[SDL_SCANCODE_RETURN])    btns |= PS1_BTN_START;
    if (keys[SDL_SCANCODE_SPACE])     btns |= PS1_BTN_SELECT;
    if (keys[SDL_SCANCODE_BACKSPACE]) btns |= PS1_BTN_CIRCLE;
    if (keys[SDL_SCANCODE_EQUALS] &&
        !keys[SDL_SCANCODE_LSHIFT] && !keys[SDL_SCANCODE_RSHIFT]) {
        btns |= PS1_BTN_CROSS;
    }
    if (keys[SDL_SCANCODE_UP])        btns |= PS1_BTN_UP;
    if (keys[SDL_SCANCODE_RIGHT])     btns |= PS1_BTN_RIGHT;
    if (keys[SDL_SCANCODE_DOWN])      btns |= PS1_BTN_DOWN;
    if (keys[SDL_SCANCODE_LEFT])      btns |= PS1_BTN_LEFT;
    if (keys[SDL_SCANCODE_Z])         btns |= PS1_BTN_CROSS;
    if (keys[SDL_SCANCODE_X])         btns |= PS1_BTN_CIRCLE;
    if (keys[SDL_SCANCODE_A])         btns |= PS1_BTN_SQUARE;
    if (keys[SDL_SCANCODE_S])         btns |= PS1_BTN_TRIANGLE;
    if (keys[SDL_SCANCODE_Q])         btns |= PS1_BTN_L1;
    if (keys[SDL_SCANCODE_E])         btns |= PS1_BTN_R1;
    if (keys[SDL_SCANCODE_1] || keys[SDL_SCANCODE_TAB])    btns |= PS1_BTN_L2;
    if (keys[SDL_SCANCODE_3] || keys[SDL_SCANCODE_LSHIFT]) btns |= PS1_BTN_R2;
    return btns;
}

static unsigned int poll_kbm_actions(void) {
    const bool *keys = SDL_GetKeyboardState(NULL);
    unsigned int mask = 0;
    int i;

    if (!g_kbm_binds_init || g_combat_mode == 0 || !g_window_focused ||
        g_rebinding || g_rebind_suppress_ticks > 0 || (keys && Host_EmblemHoldsKeyboard(keys))) {
        return 0;
    }
    for (i = 0; i < AC_KBM_ACT_COUNT; i++) {
        if (is_kbm_bind_active(keys, g_kbm_binds[i], g_mouse_buttons,
                               g_wheel_up_ticks, g_wheel_dn_ticks)) {
            mask |= (1u << i);
        }
    }
    return mask;
}

static void poll_keyboard_rstick(int *out_x, int *out_y, unsigned int *out_bind) {
    const bool *keys = SDL_GetKeyboardState(NULL);
    int kx = 0, ky = 0;
    unsigned int bind = 0;

    if (!keys || g_kbm_binds_init || g_combat_mode != 0 || g_rebinding || g_rebind_suppress_ticks > 0) {
        return;
    }
    if (keys[SDL_SCANCODE_I]) { ky = -4096; bind |= AC_KEY_RS_UP; }
    if (keys[SDL_SCANCODE_K]) { ky =  4096; bind |= AC_KEY_RS_DOWN; }
    if (keys[SDL_SCANCODE_J]) { kx = -4096; bind |= AC_KEY_RS_LEFT; }
    if (keys[SDL_SCANCODE_L]) { kx =  4096; bind |= AC_KEY_RS_RIGHT; }
    if (kx != 0) *out_x = kx;
    if (ky != 0) *out_y = ky;
    *out_bind |= bind;
}

static unsigned short poll_gamepad(SDL_Gamepad *pad, int lt, int rt) {
    unsigned short btns = 0;

    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH))          btns |= PS1_BTN_CROSS;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))           btns |= PS1_BTN_CIRCLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST))           btns |= PS1_BTN_SQUARE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH))          btns |= PS1_BTN_TRIANGLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  btns |= PS1_BTN_L1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) btns |= PS1_BTN_R1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START))          btns |= PS1_BTN_START;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK))           btns |= PS1_BTN_SELECT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK))     btns |= PS1_BTN_L3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))    btns |= PS1_BTN_R3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP))        btns |= PS1_BTN_UP;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))     btns |= PS1_BTN_RIGHT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))      btns |= PS1_BTN_DOWN;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))      btns |= PS1_BTN_LEFT;

    if (lt > AC_TRIGGER_ON) btns |= PS1_BTN_L2;
    if (rt > AC_TRIGGER_ON) btns |= PS1_BTN_R2;

    return btns;
}

static unsigned short poll_joystick(SDL_Joystick *joy, int lt, int rt) {
    static const unsigned short btn_map[12] = {
        PS1_BTN_CROSS, PS1_BTN_CIRCLE, PS1_BTN_SQUARE, PS1_BTN_TRIANGLE,
        PS1_BTN_L1, PS1_BTN_R1, PS1_BTN_L2, PS1_BTN_R2,
        PS1_BTN_SELECT, PS1_BTN_START, PS1_BTN_L3, PS1_BTN_R3,
    };
    unsigned short btns = 0;
    int nbtns, i;

    if (SDL_GetNumJoystickHats(joy) > 0) {
        Uint8 hat = SDL_GetJoystickHat(joy, 0);
        if (hat & SDL_HAT_UP)    btns |= PS1_BTN_UP;
        if (hat & SDL_HAT_RIGHT) btns |= PS1_BTN_RIGHT;
        if (hat & SDL_HAT_DOWN)  btns |= PS1_BTN_DOWN;
        if (hat & SDL_HAT_LEFT)  btns |= PS1_BTN_LEFT;
    }
    nbtns = SDL_GetNumJoystickButtons(joy);
    if (nbtns > 12) {
        nbtns = 12;
    }
    for (i = 0; i < nbtns; i++) {
        if (SDL_GetJoystickButton(joy, i)) {
            btns |= btn_map[i];
        }
    }
    if (lt > AC_TRIGGER_ON) btns |= PS1_BTN_L2;
    if (rt > AC_TRIGGER_ON) btns |= PS1_BTN_R2;
    return btns;
}

static unsigned short menu_dpad_from_lstick(unsigned int ls_bind) {
    unsigned short btns = 0;
    if (ls_bind & AC_KEY_LS_UP)    btns |= PS1_BTN_UP;
    if (ls_bind & AC_KEY_LS_DOWN)  btns |= PS1_BTN_DOWN;
    if (ls_bind & AC_KEY_LS_LEFT)  btns |= PS1_BTN_LEFT;
    if (ls_bind & AC_KEY_LS_RIGHT) btns |= PS1_BTN_RIGHT;
    return btns;
}

void Host_InputPoll(int no_window) {
    unsigned short raw[2] = { 0, 0 };
    unsigned short kb_btns = 0;
    unsigned short pad_btns = 0;
    int raw_axes[6] = { 0, 0, 0, 0, 0, 0 };
    unsigned int trig_bits = 0;
    int sx[2][2] = { { 0, 0 }, { 0, 0 } };
    int sy[2][2] = { { 0, 0 }, { 0, 0 } };
    unsigned int bind[2][2] = { { 0, 0 }, { 0, 0 } };
    unsigned long long vb = Host_VBlankCount();
    int i, p, s;

    if (no_window) {
        g_kbm_action_mask = 0;
        clear_stick_actions();
        raw[0] = poll_scripted(vb);
        poll_scripted_stick(vb, 0, &sx[0][0], &sy[0][0], &bind[0][0]);
        poll_scripted_stick(vb, 1, &sx[0][1], &sy[0][1], &bind[0][1]);
    } else {
        clear_stick_actions();
        if (g_rebinding && !g_rebind_ready) {
            const bool *keys = SDL_GetKeyboardState(NULL);
            int confirm_held = (!keys) ? 0 :
                (keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER] ||
                 keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_Z]);
            if (g_rebind_mode == 1 && g_kbm_binds_init && g_kbm_binds[AC_KBM_BOOST] != AC_BIND_NONE) {
                confirm_held = confirm_held || is_kbm_bind_active(keys, g_kbm_binds[AC_KBM_BOOST],
                                                                  g_mouse_buttons, 0, 0);
            }
            if (g_rebind_mode == 2) {
                int gi;
                for (gi = 0; gi < g_gamepad_count; gi++) {
                    if (g_gamepads[gi].pad &&
                        SDL_GetGamepadButton(g_gamepads[gi].pad, SDL_GAMEPAD_BUTTON_SOUTH)) {
                        confirm_held = 1;
                    }
                }
                for (gi = 0; gi < g_joystick_count; gi++) {
                    if (g_joysticks[gi].joy && g_joysticks[gi].is_flight_stick &&
                        SDL_GetNumJoystickButtons(g_joysticks[gi].joy) > 0 &&
                        SDL_GetJoystickButton(g_joysticks[gi].joy, 0)) {
                        confirm_held = 1;
                    }
                }
            }
            if (!confirm_held) {
                g_rebind_ready = 1;
                if (g_rebind_mode == 2) {
                    snapshot_stick_rebind_baselines();
                }
            }
        }
        if (g_rebinding && g_rebind_mode == 2 && g_rebind_ready) {
            int ji, ax;
            for (ji = 0; ji < g_joystick_count && g_rebinding; ji++) {
                SDL_Joystick *joy = g_joysticks[ji].joy;
                int naxes;
                if (!joy || !g_joysticks[ji].is_flight_stick) {
                    continue;
                }
                naxes = SDL_GetNumJoystickAxes(joy);
                if (naxes > AC_STICK_MAX_AXES) naxes = AC_STICK_MAX_AXES;
                for (ax = 0; ax < naxes; ax++) {
                    int val = SDL_GetJoystickAxis(joy, ax);
                    int code = stick_rebind_try_capture_axis(g_joysticks[ji].id, ax, val);
                    if (code != AC_STICK_BIND_NONE) {
                        g_rebind_result = 1;
                        g_rebind_code = code;
                        g_rebinding = 0;
                        g_rebind_mode = 0;
                        g_rebind_ready = 0;
                        g_rebind_suppress_ticks = 6;
                        break;
                    }
                }
            }
        }
        if (g_rebind_suppress_ticks > 0) {
            g_rebind_suppress_ticks--;
        }
        /* Prune any detached controllers defensively in addition to hotplug events. */
        for (i = g_gamepad_count - 1; i >= 0; i--) {
            if (!SDL_GamepadConnected(g_gamepads[i].pad)) {
                close_gamepad_at(i, 1);
            }
        }
        for (i = g_joystick_count - 1; i >= 0; i--) {
            if (!SDL_JoystickConnected(g_joysticks[i].joy)) {
                close_joystick_at(i, 1);
            }
        }
        for (p = 0; p < 2; p++) {
            if (g_split_port_id[p] != 0 && !is_device_connected_id(g_split_port_id[p])) {
                g_split_port_id[p] = 0;
                g_split_port_active[p] = 0;
            }
        }
        if (g_window_focused && g_gamepad_count == 0 && g_joystick_count == 0 &&
            (vb < g_last_rescan_vb || vb - g_last_rescan_vb >= 60ULL)) {
            g_last_rescan_vb = vb;
            rescan_devices();
        }

        if (g_window_focused) {
            kb_btns = poll_keyboard();
            raw[0] |= kb_btns;
        }
        raw[0] |= poll_scripted(vb);
        poll_scripted_stick(vb, 0, &sx[0][0], &sy[0][0], &bind[0][0]);
        poll_scripted_stick(vb, 1, &sx[0][1], &sy[0][1], &bind[0][1]);

        {
            unsigned short p0_btns = 0;
            int p0_lx = 0, p0_ly = 0, p0_rx = 0, p0_ry = 0;
            int p0_sampled = 0;
            int pass;

            for (pass = 0; pass < 2; pass++) {
                if (pass == 1 && !g_split_pads) {
                    break;
                }
                for (i = 0; i < g_gamepad_count; i++) {
                    SDL_Gamepad *pad = g_gamepads[i].pad;
                    SDL_JoystickID id = g_gamepads[i].id;
                    int assigned = (id == g_split_port_id[0] || id == g_split_port_id[1]);
                    int lx, ly, rx, ry, lt, rt;
                    unsigned short gp_btns;
                    int is_active, target;
                    if (g_split_pads && ((pass == 0 && !assigned) || (pass == 1 && assigned))) {
                        continue;
                    }
                    lx = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[0], g_gamepads[i].axis_init[0],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), 0);
                    ly = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[1], g_gamepads[i].axis_init[1],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY), 0);
                    rx = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[2], g_gamepads[i].axis_init[2],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX), 0);
                    ry = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[3], g_gamepads[i].axis_init[3],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY), 0);
                    lt = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[4], g_gamepads[i].axis_init[4],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER), 1);
                    rt = Host_InputAxisLatchFilter(&g_gamepads[i].axis_latched[5], g_gamepads[i].axis_init[5],
                                                   SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER), 1);
                    gp_btns = poll_gamepad(pad, lt, rt);
                    is_active = pad_input_is_active(gp_btns, lx, ly, rx, ry);
                    target = resolve_split_target(id, SDL_GetGamepadName(pad), is_active,
                                                  gp_btns, lx, ly, rx, ry,
                                                  p0_btns, p0_lx, p0_ly, p0_rx, p0_ry,
                                                  p0_sampled, vb);
                    if (i == 0) {
                        raw_axes[0] = lx;
                        raw_axes[1] = ly;
                        raw_axes[2] = rx;
                        raw_axes[3] = ry;
                        raw_axes[4] = lt;
                        raw_axes[5] = rt;
                        if (lt > AC_TRIGGER_ON) trig_bits |= 1u;
                        if (rt > AC_TRIGGER_ON) trig_bits |= 2u;
                    }
                    if (target == 0 && !p0_sampled) {
                        p0_btns = gp_btns;
                        p0_lx = lx;
                        p0_ly = ly;
                        p0_rx = rx;
                        p0_ry = ry;
                        p0_sampled = 1;
                    }
                    if (target >= 0) {
                        if (target == 0) {
                            pad_btns |= gp_btns;
                        }
                        raw[target] |= gp_btns;
                        merge_stick_sample(&sx[target][0], &sy[target][0], &bind[target][0], lx, ly, 0);
                        merge_stick_sample(&sx[target][1], &sy[target][1], &bind[target][1], rx, ry, 1);
                    }
                }
                for (i = 0; i < g_joystick_count; i++) {
                    SDL_Joystick *joy = g_joysticks[i].joy;
                    SDL_JoystickID id = g_joysticks[i].id;
                    int assigned = (id == g_split_port_id[0] || id == g_split_port_id[1]);
                    int naxes = SDL_GetNumJoystickAxes(joy);
                    if (g_joysticks[i].is_flight_stick) {
                        int axes[AC_STICK_MAX_AXES];
                        int nbtns, bi, a;
                        uint32_t btn_mask = 0;
                        Uint8 hat0 = (SDL_GetNumJoystickHats(joy) > 0) ? SDL_GetJoystickHat(joy, 0) : 0;
                        int is_active, target;
                        unsigned short fs_menu_btns = 0;

                        if (!g_stick_enabled) {
                            continue;
                        }
                        if (g_split_pads && ((pass == 0 && !assigned) || (pass == 1 && assigned))) {
                            continue;
                        }
                        if (naxes > AC_STICK_MAX_AXES) naxes = AC_STICK_MAX_AXES;
                        memset(axes, 0, sizeof(axes));
                        for (a = 0; a < naxes; a++) {
                            axes[a] = SDL_GetJoystickAxis(joy, a);
                        }
                        nbtns = SDL_GetNumJoystickButtons(joy);
                        if (nbtns > 32) nbtns = 32;
                        for (bi = 0; bi < nbtns; bi++) {
                            if (SDL_GetJoystickButton(joy, bi)) {
                                btn_mask |= (1u << bi);
                            }
                        }
                        is_active = Host_InputFlightStickIsActive(axes, naxes, btn_mask, hat0,
                                                                  g_stick_twist_enabled);
                        if (g_combat_mode == 0 && g_rebind_mode == 0 && g_rebind_suppress_ticks == 0) {
                            fs_menu_btns = poll_flight_stick_menu(axes, naxes, btn_mask, hat0);
                        }
                        target = resolve_split_target(id, SDL_GetJoystickName(joy), is_active,
                                                      fs_menu_btns,
                                                      naxes >= 1 ? axes[0] : 0,
                                                      naxes >= 2 ? axes[1] : 0,
                                                      0, 0,
                                                      p0_btns, p0_lx, p0_ly, p0_rx, p0_ry,
                                                      p0_sampled, vb);
                        if (target == 0 && !p0_sampled) {
                            p0_btns = fs_menu_btns;
                            p0_lx = naxes >= 1 ? axes[0] : 0;
                            p0_ly = naxes >= 2 ? axes[1] : 0;
                            p0_rx = 0;
                            p0_ry = 0;
                            p0_sampled = 1;
                        }
                        if (target >= 0) {
                            if (g_combat_mode != 0 && g_window_focused &&
                                g_rebind_mode == 0 && g_rebind_suppress_ticks == 0 &&
                                g_stick_binds_init) {
                                HostStickEvalConfig cfg;
                                unsigned int act_mask = 0;
                                unsigned int ana_mask = 0;
                                int act_str[AC_STICK_ACT_COUNT];
                                int act;
                                cfg.deadzone_pct = g_stick_dz_pct;
                                cfg.twist_deadzone_pct = g_stick_twist_dz_pct;
                                cfg.curve = g_stick_curve;
                                cfg.invert_y = g_stick_invert_y;
                                cfg.twist_enabled = g_stick_twist_enabled;
                                cfg.throttle_mode = g_stick_throttle_mode;
                                cfg.sens = g_stick_sens;
                                Host_InputEvalFlightStick(axes, naxes, btn_mask, hat0, &cfg,
                                                          g_stick_binds, &act_mask, act_str,
                                                          &ana_mask);
                                if (target == 0) {
                                    g_stick_action_mask |= act_mask;
                                    g_stick_action_analog_mask |= ana_mask;
                                    for (act = 0; act < AC_STICK_ACT_COUNT; act++) {
                                        if (act_str[act] > g_stick_action_strength[act]) {
                                            g_stick_action_strength[act] = act_str[act];
                                        }
                                    }
                                }
                            } else if (g_combat_mode == 0 && fs_menu_btns != 0) {
                                if (target == 0) {
                                    pad_btns |= fs_menu_btns;
                                }
                                raw[target] |= fs_menu_btns;
                            }
                        }
                        continue;
                    }
                    {
                        int lx = (naxes >= 2) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[0], g_joysticks[i].axis_init[0],
                                                                          SDL_GetJoystickAxis(joy, 0), 0) : 0;
                        int ly = (naxes >= 2) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[1], g_joysticks[i].axis_init[1],
                                                                          SDL_GetJoystickAxis(joy, 1), 0) : 0;
                        int rx = (naxes >= 4) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[2], g_joysticks[i].axis_init[2],
                                                                          SDL_GetJoystickAxis(joy, 2), 0) : 0;
                        int ry = (naxes >= 4) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[3], g_joysticks[i].axis_init[3],
                                                                          SDL_GetJoystickAxis(joy, 3), 0) : 0;
                        int lt = (naxes >= 6) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[4], g_joysticks[i].axis_init[4],
                                                                          SDL_GetJoystickAxis(joy, 4), 1) : 0;
                        int rt = (naxes >= 6) ? Host_InputAxisLatchFilter(&g_joysticks[i].axis_latched[5], g_joysticks[i].axis_init[5],
                                                                          SDL_GetJoystickAxis(joy, 5), 1) : 0;
                        unsigned short joy_btns;
                        int is_active, target;
                        if (g_split_pads && ((pass == 0 && !assigned) || (pass == 1 && assigned))) {
                            continue;
                        }
                        joy_btns = poll_joystick(joy, lt, rt);
                        is_active = pad_input_is_active(joy_btns, lx, ly, rx, ry);
                        target = resolve_split_target(id, SDL_GetJoystickName(joy), is_active,
                                                      joy_btns, lx, ly, rx, ry,
                                                      p0_btns, p0_lx, p0_ly, p0_rx, p0_ry,
                                                      p0_sampled, vb);
                        if (target == 0 && !p0_sampled) {
                            p0_btns = joy_btns;
                            p0_lx = lx;
                            p0_ly = ly;
                            p0_rx = rx;
                            p0_ry = ry;
                            p0_sampled = 1;
                        }
                        if (target >= 0) {
                            if (target == 0) {
                                pad_btns |= joy_btns;
                            }
                            raw[target] |= joy_btns;
                            if (naxes >= 2) {
                                merge_stick_sample(&sx[target][0], &sy[target][0], &bind[target][0], lx, ly, 0);
                            }
                            if (naxes >= 4) {
                                merge_stick_sample(&sx[target][1], &sy[target][1], &bind[target][1], rx, ry, 1);
                            }
                        }
                    }
                }
            }
        }

        if (g_window_focused) {
            poll_keyboard_rstick(&sx[0][1], &sy[0][1], &bind[0][1]);
            g_kbm_action_mask = poll_kbm_actions();
        } else {
            g_kbm_action_mask = 0;
        }
        /* Merge virtual touch controls into Port 0 (buttons, left stick raw, right look scaled). */
        raw[0] |= g_touch_buttons;
        if (g_touch_lx != 0 || g_touch_ly != 0) {
            merge_stick_sample(&sx[0][0], &sy[0][0], &bind[0][0], g_touch_lx, g_touch_ly, 0);
        }
        if (g_touch_rx != 0 || g_touch_ry != 0) {
            long long cur_mag = (long long)sx[0][1] * (long long)sx[0][1] +
                                (long long)sy[0][1] * (long long)sy[0][1];
            long long new_mag = (long long)g_touch_rx * (long long)g_touch_rx +
                                (long long)g_touch_ry * (long long)g_touch_ry;
            if (new_mag > cur_mag) {
                sx[0][1] = g_touch_rx;
                sy[0][1] = g_touch_ry;
            }
            if (g_touch_ry <= -1024) bind[0][1] |= AC_KEY_RS_UP;
            if (g_touch_ry >=  1024) bind[0][1] |= AC_KEY_RS_DOWN;
            if (g_touch_rx <= -1024) bind[0][1] |= AC_KEY_RS_LEFT;
            if (g_touch_rx >=  1024) bind[0][1] |= AC_KEY_RS_RIGHT;
        }
        if (g_wheel_up_ticks > 0) {
            g_wheel_up_ticks--;
        }
        if (g_wheel_dn_ticks > 0) {
            g_wheel_dn_ticks--;
        }
    }

    for (p = 0; p < 2; p++) {
        g_pad_raw_buttons[p] = raw[p];
        g_pad_buttons[p] = (unsigned short)(raw[p] | menu_dpad_from_lstick(bind[p][0]));
        for (s = 0; s < 2; s++) {
            g_pad_stick_x[p][s] = sx[p][s];
            g_pad_stick_y[p][s] = sy[p][s];
            g_pad_stick_bind[p][s] = bind[p][s];
        }
        g_pad_lstick[p] = stick_mask_from_axes(sx[p][0], sy[p][0], 0);
        g_pad_rstick[p] = stick_mask_from_axes(sx[p][1], sy[p][1], 1);
    }
    if (!no_window && Host_DiagInput() && g_log_state_changes < 120 &&
        (raw[0] != g_prev_log_raw ||
         g_pad_lstick[0] != g_prev_log_ls_mask ||
         g_pad_rstick[0] != g_prev_log_rs_mask ||
         trig_bits != g_prev_log_trig_bits)) {
        g_prev_log_raw = raw[0];
        g_prev_log_ls_mask = g_pad_lstick[0];
        g_prev_log_rs_mask = g_pad_rstick[0];
        g_prev_log_trig_bits = trig_bits;
        g_log_state_changes++;
        Host_Log("[input] state vb=%llu kb=0x%04X pad=0x%04X raw=0x%04X btns=0x%04X ls=(%d,%d) rs=(%d,%d) raw_axes=(%d,%d,%d,%d,%d,%d) pads=%d joys=%d\n",
                 (unsigned long long)vb, kb_btns, pad_btns, raw[0], g_pad_buttons[0],
                 sx[0][0], sy[0][0], sx[0][1], sy[0][1],
                 raw_axes[0], raw_axes[1], raw_axes[2], raw_axes[3], raw_axes[4], raw_axes[5],
                 g_gamepad_count, g_joystick_count);
    }
    if (g_text_ttl > 0) {
        g_text_ttl--;
        if (g_text_ttl == 0) {
            g_text_flags = 0;
            text_queue_clear();
            g_text_wait_release = 20;
        }
    }
}

int Host_InputControllerCount(void) {
    return g_gamepad_count + g_joystick_count;
}

int Host_PadConnected(int port) {
    if (port == 0) {
        return 1;
    }
    if (port == 1 && g_split_pads && (g_split_port_id[1] != 0 || (g_gamepad_count + g_joystick_count) >= 2)) {
        return 1;
    }
    return 0;
}

unsigned short Host_PadButtons(int port) {
    if (port == 0 || port == 1) {
        return g_pad_buttons[port];
    }
    return 0;
}

unsigned short Host_PadRawButtons(int port) {
    if (port == 0 || port == 1) {
        return g_pad_raw_buttons[port];
    }
    return 0;
}

unsigned int Host_PadLeftStick(int port) {
    if (port == 0 || port == 1) {
        return g_pad_lstick[port];
    }
    return 0;
}

unsigned int Host_PadRightStick(int port) {
    if (port == 0 || port == 1) {
        return g_pad_rstick[port];
    }
    return 0;
}

unsigned int Host_PadStickBindMask(int port, int stick) {
    if ((port == 0 || port == 1) && (stick == 0 || stick == 1)) {
        return g_pad_stick_bind[port][stick];
    }
    return 0;
}

void Host_PadStickAxes(int port, int stick, int *out_x, int *out_y) {
    if (!out_x || !out_y) {
        return;
    }
    if ((port == 0 || port == 1) && (stick == 0 || stick == 1)) {
        *out_x = g_pad_stick_x[port][stick];
        *out_y = g_pad_stick_y[port][stick];
    } else {
        *out_x = 0;
        *out_y = 0;
    }
}
