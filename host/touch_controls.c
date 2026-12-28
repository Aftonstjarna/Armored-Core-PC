#include <SDL3/SDL.h>
#include <math.h>
#include <string.h>

#include "host/android_bridge.h"
#include "host/config.h"
#include "host/input.h"
#include "host/overlay.h"
#include "host/touch_controls.h"

/* PS1 digital pad button bit order (matches host/input.c). */
#define TC_BTN_SELECT   (1u << 0)
#define TC_BTN_L3       (1u << 1)
#define TC_BTN_R3       (1u << 2)
#define TC_BTN_START    (1u << 3)
#define TC_BTN_UP       (1u << 4)
#define TC_BTN_RIGHT    (1u << 5)
#define TC_BTN_DOWN     (1u << 6)
#define TC_BTN_LEFT     (1u << 7)
#define TC_BTN_L2       (1u << 8)
#define TC_BTN_R2       (1u << 9)
#define TC_BTN_L1       (1u << 10)
#define TC_BTN_R1       (1u << 11)
#define TC_BTN_TRIANGLE (1u << 12)
#define TC_BTN_CIRCLE   (1u << 13)
#define TC_BTN_CROSS    (1u << 14)
#define TC_BTN_SQUARE   (1u << 15)

/* RetroTouch onLook emits normalized deltas (deltaPx / minDim * sensitivity). */
#define TC_LOOK_SCALE   18.0f
#define TC_LOOK_DECAY   0.55f
#define TC_LOOK_EPSILON 0.005f

static SDL_SpinLock g_tc_lock;
static unsigned short g_buttons;
static int g_lx;
static int g_ly;
static int g_rx_stick;
static int g_ry_stick;
static float g_look_dx;
static float g_look_dy;
static int g_look_rx;
static int g_look_ry;
static int g_editing;
static int g_menu_requested;

static int g_is_mobile =
#ifdef __ANDROID__
    1;
#else
    0;
#endif
static int g_last_mode = -1;
static int g_last_haptics = -1;

static int clamp_axis_f(float v) {
    if (v > 1.0f) v = 1.0f;
    if (v < -1.0f) v = -1.0f;
    return (int)lroundf(v * 32767.0f);
}

static void clear_inputs_locked(void) {
    g_buttons = 0;
    g_lx = 0;
    g_ly = 0;
    g_rx_stick = 0;
    g_ry_stick = 0;
    g_look_dx = 0.0f;
    g_look_dy = 0.0f;
    g_look_rx = 0;
    g_look_ry = 0;
    g_menu_requested = 0;
}

unsigned short Host_TouchActionBit(const char *action_id) {
    if (!action_id || !action_id[0]) {
        return 0;
    }
    if (strcmp(action_id, "select") == 0)   return TC_BTN_SELECT;
    if (strcmp(action_id, "l3") == 0)       return TC_BTN_L3;
    if (strcmp(action_id, "r3") == 0)       return TC_BTN_R3;
    if (strcmp(action_id, "start") == 0)    return TC_BTN_START;
    if (strcmp(action_id, "up") == 0 || strcmp(action_id, "nav_up") == 0)       return TC_BTN_UP;
    if (strcmp(action_id, "right") == 0 || strcmp(action_id, "nav_right") == 0) return TC_BTN_RIGHT;
    if (strcmp(action_id, "down") == 0 || strcmp(action_id, "nav_down") == 0)   return TC_BTN_DOWN;
    if (strcmp(action_id, "left") == 0 || strcmp(action_id, "nav_left") == 0)   return TC_BTN_LEFT;
    if (strcmp(action_id, "l2") == 0)       return TC_BTN_L2;
    if (strcmp(action_id, "r2") == 0)       return TC_BTN_R2;
    if (strcmp(action_id, "l1") == 0)       return TC_BTN_L1;
    if (strcmp(action_id, "r1") == 0)       return TC_BTN_R1;
    if (strcmp(action_id, "triangle") == 0) return TC_BTN_TRIANGLE;
    if (strcmp(action_id, "circle") == 0)   return TC_BTN_CIRCLE;
    if (strcmp(action_id, "cross") == 0)    return TC_BTN_CROSS;
    if (strcmp(action_id, "square") == 0)   return TC_BTN_SQUARE;
    return 0;
}

void Host_TouchOnAction(const char *action_id, int pressed) {
    unsigned short bit;
    if (!action_id || !action_id[0]) {
        return;
    }
    if (strcmp(action_id, "menu") == 0) {
        if (pressed) {
            SDL_LockSpinlock(&g_tc_lock);
            g_menu_requested = 1;
            SDL_UnlockSpinlock(&g_tc_lock);
        }
        return;
    }
    bit = Host_TouchActionBit(action_id);
    if (!bit) {
        return;
    }
    SDL_LockSpinlock(&g_tc_lock);
    if (pressed) {
        g_buttons |= bit;
    } else {
        g_buttons &= (unsigned short)~bit;
    }
    SDL_UnlockSpinlock(&g_tc_lock);
}

void Host_TouchOnMove(float x, float y) {
    SDL_LockSpinlock(&g_tc_lock);
    g_lx = clamp_axis_f(x);
    g_ly = clamp_axis_f(y);
    SDL_UnlockSpinlock(&g_tc_lock);
}

void Host_TouchOnStick(const char *action_id, float x, float y) {
    if (!action_id || strcmp(action_id, "rstick") != 0) {
        return;
    }
    SDL_LockSpinlock(&g_tc_lock);
    g_rx_stick = clamp_axis_f(x);
    g_ry_stick = clamp_axis_f(y);
    SDL_UnlockSpinlock(&g_tc_lock);
}

void Host_TouchOnLook(float dx, float dy) {
    if (!Host_Config()->touch_look) {
        return;
    }
    SDL_LockSpinlock(&g_tc_lock);
    g_look_dx += dx;
    g_look_dy += dy;
    SDL_UnlockSpinlock(&g_tc_lock);
}

void Host_TouchOnEditorChanged(int editing) {
    SDL_LockSpinlock(&g_tc_lock);
    g_editing = editing ? 1 : 0;
    clear_inputs_locked();
    SDL_UnlockSpinlock(&g_tc_lock);
}

int Host_TouchIsEditing(void) {
    int ed;
    SDL_LockSpinlock(&g_tc_lock);
    ed = g_editing;
    SDL_UnlockSpinlock(&g_tc_lock);
    return ed;
}

void Host_TouchSetPlatformDefault(int is_mobile) {
    g_is_mobile = is_mobile ? 1 : 0;
}

int Host_TouchWantOverlay(int is_mobile, int ctrl_count, int pause_overlay_open, int text_input_active) {
    const AcConfig *c = Host_Config();
    if (pause_overlay_open || text_input_active) {
        return 0;
    }
    if (c->touch_controls == AC_TOUCH_ON) {
        return 1;
    }
    if (c->touch_controls == AC_TOUCH_OFF) {
        return 0;
    }
    return (is_mobile && ctrl_count == 0) ? 1 : 0;
}

void Host_TouchSyncOverlay(int pause_overlay_open, int text_input_active) {
    const AcConfig *c = Host_Config();
    int want_mode = Host_TouchWantOverlay(g_is_mobile, Host_InputControllerCount(),
                                          pause_overlay_open, text_input_active);
    int want_haptics = c->touch_haptics ? 1 : 0;

    if (want_mode != g_last_mode) {
        g_last_mode = want_mode;
        if (!want_mode) {
            Host_TouchClearLocal();
        }
        Host_AndroidTouchSetMode(want_mode);
    }
    if (want_haptics != g_last_haptics) {
        g_last_haptics = want_haptics;
        Host_AndroidTouchSetHaptics(want_haptics);
    }
}

void Host_TouchClearLocal(void) {
    SDL_LockSpinlock(&g_tc_lock);
    clear_inputs_locked();
    SDL_UnlockSpinlock(&g_tc_lock);
}

void Host_TouchResetState(void) {
    Host_TouchClearLocal();
    Host_AndroidTouchResetInput();
}

void Host_TouchResetLayout(void) {
    Host_AndroidTouchResetLayout();
}

void Host_TouchOpenEditor(void) {
    Host_TouchClearLocal();
    Host_AndroidTouchOpenEditor();
}

void Host_TouchTick(void) {
    int open_menu = 0;
    int look_enabled = Host_Config()->touch_look ? 1 : 0;

    SDL_LockSpinlock(&g_tc_lock);
    if (g_menu_requested) {
        g_menu_requested = 0;
        open_menu = 1;
        clear_inputs_locked();
    } else if (!look_enabled) {
        g_look_dx = 0.0f;
        g_look_dy = 0.0f;
        g_look_rx = 0;
        g_look_ry = 0;
    } else {
        float vx = g_look_dx * TC_LOOK_SCALE;
        float vy = g_look_dy * TC_LOOK_SCALE;
        g_look_rx = clamp_axis_f(vx);
        g_look_ry = clamp_axis_f(vy);
        g_look_dx *= TC_LOOK_DECAY;
        g_look_dy *= TC_LOOK_DECAY;
        if (fabsf(g_look_dx) < TC_LOOK_EPSILON) g_look_dx = 0.0f;
        if (fabsf(g_look_dy) < TC_LOOK_EPSILON) g_look_dy = 0.0f;
    }
    SDL_UnlockSpinlock(&g_tc_lock);

    if (open_menu) {
        Host_OverlayOpen();
    }
}

void Host_TouchGetState(unsigned short *out_buttons, int *out_lx, int *out_ly, int *out_rx, int *out_ry) {
    unsigned short b;
    int lx, ly, rx, ry;

    SDL_LockSpinlock(&g_tc_lock);
    b = g_buttons;
    lx = g_lx;
    ly = g_ly;
    if (g_rx_stick != 0 || g_ry_stick != 0) {
        rx = g_rx_stick;
        ry = g_ry_stick;
    } else {
        rx = g_look_rx;
        ry = g_look_ry;
    }
    SDL_UnlockSpinlock(&g_tc_lock);

    if (out_buttons) *out_buttons = b;
    if (out_lx) *out_lx = lx;
    if (out_ly) *out_ly = ly;
    if (out_rx) *out_rx = rx;
    if (out_ry) *out_ry = ry;
}
