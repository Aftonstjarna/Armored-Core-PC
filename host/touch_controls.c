#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/android_bridge.h"
#include "host/config.h"
#include "host/input.h"
#include "host/overlay.h"
#include "host/touch_controls.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* PS1 digital pad button bit order (matches host/input.c). */
#define TC_BTN_SELECT   (1u << 0)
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

#define TC_MAX_FINGERS  10
#define TC_CIRCLE_SEGS  28

typedef struct {
    float nx;
    float ny;
    int customized;
} TouchElem;

typedef enum {
    TC_ROLE_NONE = 0,
    TC_ROLE_LSTICK,
    TC_ROLE_DPAD,
    TC_ROLE_FACE,
    TC_ROLE_BTN,
    TC_ROLE_LOOK
} TouchFingerRole;

typedef struct {
    int active;
    SDL_FingerID fid;
    TouchFingerRole role;
    AcTouchElemId elem;
    unsigned short btn_mask;
    float nx;
    float ny;
    float dx_acc;
    float dy_acc;
} TouchFinger;

typedef struct {
    float def_nx;
    float def_ny;
    const char *label;
    unsigned short btn_mask;
} TouchElemMeta;

static const TouchElemMeta k_elem_meta[AC_TC_COUNT] = {
    /* AC_TC_LSTICK */ { 0.135f, 0.720f, "",      0 },
    /* AC_TC_DPAD   */ { 0.135f, 0.720f, "",      0 },
    /* AC_TC_L1     */ { 0.090f, 0.280f, "L1",    TC_BTN_L1 },
    /* AC_TC_L2     */ { 0.090f, 0.140f, "L2",    TC_BTN_L2 },
    /* AC_TC_R1     */ { 0.910f, 0.280f, "R1",    TC_BTN_R1 },
    /* AC_TC_R2     */ { 0.910f, 0.140f, "R2",    TC_BTN_R2 },
    /* AC_TC_FACE   */ { 0.865f, 0.700f, "",      0 },
    /* AC_TC_SELECT */ { 0.400f, 0.080f, "SEL",   TC_BTN_SELECT },
    /* AC_TC_MENU   */ { 0.500f, 0.080f, "MENU",  0 },
    /* AC_TC_START  */ { 0.600f, 0.080f, "START", TC_BTN_START },
};

static TouchElem g_elems[AC_TC_COUNT];
static int g_elems_init;
static TouchFinger g_fingers[TC_MAX_FINGERS];

static int g_platform_mobile =
#ifdef __ANDROID__
    1;
#else
    0;
#endif

static int g_vp_w = 1280;
static int g_vp_h = 720;
static int g_editing;
static int g_edit_active;
static int g_edit_is_mouse;
static SDL_FingerID g_edit_fid;
static AcTouchElemId g_edit_elem = AC_TC_LSTICK;
static float g_edit_off_x;
static float g_edit_off_y;

static unsigned short g_out_buttons;
static int g_out_lx;
static int g_out_ly;
static int g_out_rx;
static int g_out_ry;
static float g_stick_knob_nx;
static float g_stick_knob_ny;
static int g_look_idle_ticks;
static Uint64 g_last_haptic_ns;

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void init_defaults(void) {
    int i;
    for (i = 0; i < AC_TC_COUNT; i++) {
        g_elems[i].nx = k_elem_meta[i].def_nx;
        g_elems[i].ny = k_elem_meta[i].def_ny;
        g_elems[i].customized = 0;
    }
    g_elems_init = 1;
}

static void ensure_init(void) {
    if (!g_elems_init) {
        init_defaults();
        Host_TouchSyncConfig();
    }
}

static void effective_elem_pos(AcTouchElemId id, float *out_nx, float *out_ny) {
    float nx, ny;
    ensure_init();
    if (id < 0 || id >= AC_TC_COUNT) {
        if (out_nx) *out_nx = 0.5f;
        if (out_ny) *out_ny = 0.5f;
        return;
    }
    nx = g_elems[id].nx;
    ny = g_elems[id].ny;
    if (id == AC_TC_DPAD && !g_elems[id].customized &&
        Host_Config()->touch_left_mode == AC_TOUCH_LEFT_BOTH) {
        nx = 0.255f;
        ny = 0.540f;
    }
    if (out_nx) *out_nx = nx;
    if (out_ny) *out_ny = ny;
}

static int elem_is_shown(AcTouchElemId id) {
    int mode = Host_Config()->touch_left_mode;
    if (id == AC_TC_LSTICK) {
        return mode == AC_TOUCH_LEFT_STICK || mode == AC_TOUCH_LEFT_BOTH;
    }
    if (id == AC_TC_DPAD) {
        return mode == AC_TOUCH_LEFT_DPAD || mode == AC_TOUCH_LEFT_BOTH;
    }
    return 1;
}

static void haptic_tick(void) {
    Uint64 now;
    if (!Host_Config()->touch_haptics) {
        return;
    }
    now = SDL_GetTicksNS();
    if (g_last_haptic_ns != 0 && now - g_last_haptic_ns < 30000000ULL) {
        return;
    }
    g_last_haptic_ns = now;
    Host_AndroidHapticTick(10);
}

void Host_TouchSetPlatformDefault(int is_mobile) {
    g_platform_mobile = is_mobile ? 1 : 0;
}

void Host_TouchSetViewport(int rw, int rh) {
    if (rw > 0 && rh > 0) {
        g_vp_w = rw;
        g_vp_h = rh;
    }
}

int Host_TouchIsVisible(void) {
    int mode = Host_Config()->touch_controls;
    if (mode == AC_TOUCH_OFF) {
        return 0;
    }
    if (mode == AC_TOUCH_ON) {
        return 1;
    }
    return (g_platform_mobile && Host_InputControllerCount() == 0) ? 1 : 0;
}

void Host_TouchSyncConfig(void) {
    const char *p = Host_Config()->touch_layout;
    init_defaults();
    if (!p || !p[0]) {
        return;
    }
    while (*p) {
        int id = -1, x = -1, y = -1;
        char *end = NULL;
        id = (int)strtol(p, &end, 10);
        if (end == p || !end || *end != ':') {
            break;
        }
        p = end + 1;
        x = (int)strtol(p, &end, 10);
        if (end == p || !end || *end != ',') {
            break;
        }
        p = end + 1;
        y = (int)strtol(p, &end, 10);
        if (end == p || !end) {
            break;
        }
        if (id >= 0 && id < AC_TC_COUNT) {
            if (x < 40) x = 40;
            if (x > 960) x = 960;
            if (y < 60) y = 60;
            if (y > 940) y = 940;
            g_elems[id].nx = (float)x / 1000.0f;
            g_elems[id].ny = (float)y / 1000.0f;
            g_elems[id].customized = 1;
        }
        p = end;
        if (*p == ';') {
            p++;
        } else if (*p != '\0') {
            break;
        }
    }
}

void Host_TouchSerializeLayout(char *out, size_t out_sz) {
    size_t used = 0;
    int i;
    if (!out || out_sz == 0) {
        return;
    }
    out[0] = '\0';
    ensure_init();
    for (i = 0; i < AC_TC_COUNT; i++) {
        int x, y, n;
        if (!g_elems[i].customized) {
            continue;
        }
        x = (int)lroundf(clampf(g_elems[i].nx, 0.04f, 0.96f) * 1000.0f);
        y = (int)lroundf(clampf(g_elems[i].ny, 0.06f, 0.94f) * 1000.0f);
        n = snprintf(out + used, out_sz - used, "%d:%d,%d;", i, x, y);
        if (n <= 0 || (size_t)n >= out_sz - used) {
            break;
        }
        used += (size_t)n;
    }
}

void Host_TouchResetLayout(void) {
    init_defaults();
    Host_Config()->touch_layout[0] = '\0';
    Host_ConfigSave();
}

void Host_TouchGetElemPos(AcTouchElemId id, float *out_nx, float *out_ny) {
    effective_elem_pos(id, out_nx, out_ny);
}

void Host_TouchSetElemPos(AcTouchElemId id, float nx, float ny) {
    ensure_init();
    if (id < 0 || id >= AC_TC_COUNT) {
        return;
    }
    g_elems[id].nx = clampf(nx, 0.04f, 0.96f);
    g_elems[id].ny = clampf(ny, 0.06f, 0.94f);
    g_elems[id].customized = 1;
}

void Host_TouchEnterEdit(void) {
    ensure_init();
    Host_TouchResetFingers();
    g_editing = 1;
    g_edit_active = 0;
}

void Host_TouchExitEdit(int save) {
    g_editing = 0;
    g_edit_active = 0;
    if (save) {
        Host_TouchSerializeLayout(Host_Config()->touch_layout, sizeof(Host_Config()->touch_layout));
        Host_ConfigSave();
    }
}

int Host_TouchIsEditing(void) {
    return g_editing;
}

void Host_TouchResetFingers(void) {
    memset(g_fingers, 0, sizeof(g_fingers));
    g_out_buttons = 0;
    g_out_lx = 0;
    g_out_ly = 0;
    g_out_rx = 0;
    g_out_ry = 0;
    g_stick_knob_nx = 0.0f;
    g_stick_knob_ny = 0.0f;
    g_look_idle_ticks = 0;
}

static float ui_unit(void) {
    float min_dim = (float)(g_vp_w < g_vp_h ? g_vp_w : g_vp_h);
    float scale = (float)Host_Config()->touch_scale / 100.0f;
    if (min_dim < 200.0f) min_dim = 200.0f;
    return min_dim * 0.01f * scale;
}

static void get_elem_geom(AcTouchElemId id, float *cx, float *cy, float *rw, float *rh, int *is_pill) {
    float u = ui_unit();
    float nx, ny;
    effective_elem_pos(id, &nx, &ny);
    *cx = nx * (float)g_vp_w;
    *cy = ny * (float)g_vp_h;
    if (is_pill) *is_pill = 0;

    switch (id) {
    case AC_TC_LSTICK:
        *rw = 14.5f * u;
        *rh = 14.5f * u;
        break;
    case AC_TC_DPAD:
        *rw = (Host_Config()->touch_left_mode == AC_TOUCH_LEFT_BOTH) ? 10.5f * u : 14.0f * u;
        *rh = *rw;
        break;
    case AC_TC_FACE:
        *rw = 14.5f * u;
        *rh = 14.5f * u;
        break;
    case AC_TC_L1:
    case AC_TC_L2:
    case AC_TC_R1:
    case AC_TC_R2:
        *rw = 9.0f * u;
        *rh = 4.6f * u;
        if (is_pill) *is_pill = 1;
        break;
    case AC_TC_SELECT:
    case AC_TC_START:
    case AC_TC_MENU:
        *rw = 6.8f * u;
        *rh = 3.2f * u;
        if (is_pill) *is_pill = 1;
        break;
    default:
        *rw = 6.0f * u;
        *rh = 6.0f * u;
        break;
    }
}

static void get_face_button_center(int idx, float fcx, float fcy, float fr, float *bx, float *by, float *br) {
    float off = fr * 0.68f;
    *br = fr * 0.34f;
    switch (idx) {
    case 0: *bx = fcx;       *by = fcy - off; break; /* Triangle */
    case 1: *bx = fcx + off; *by = fcy;       break; /* Circle */
    case 2: *bx = fcx;       *by = fcy + off; break; /* Cross */
    default:*bx = fcx - off; *by = fcy;       break; /* Square */
    }
}

static unsigned short face_btn_mask(int idx) {
    switch (idx) {
    case 0: return TC_BTN_TRIANGLE;
    case 1: return TC_BTN_CIRCLE;
    case 2: return TC_BTN_CROSS;
    default:return TC_BTN_SQUARE;
    }
}

static unsigned short dpad_from_vec(float dx, float dy, float radius) {
    float dist = sqrtf(dx * dx + dy * dy);
    float ang;
    unsigned short m = 0;
    if (dist < radius * 0.22f) {
        return 0;
    }
    ang = atan2f(dy, dx) * (180.0f / (float)M_PI);
    /* Each cardinal spans +/-67.5 deg so diagonals sit in comfortable 45 deg wedges. */
    if (ang > -67.5f && ang < 67.5f)   m |= TC_BTN_RIGHT;
    if (ang > 22.5f && ang < 157.5f)   m |= TC_BTN_DOWN;
    if (ang > 112.5f || ang < -112.5f) m |= TC_BTN_LEFT;
    if (ang < -22.5f && ang > -157.5f) m |= TC_BTN_UP;
    return m;
}

static void get_edit_toolbar_rects(SDL_FRect *reset_rect, SDL_FRect *done_rect) {
    float bh = clampf((float)g_vp_h * 0.085f, 36.0f, 64.0f);
    float bw = clampf((float)g_vp_w * 0.14f, 96.0f, 180.0f);
    float gap = bw * 0.16f;
    float cx = (float)g_vp_w * 0.5f;
    float y = (float)g_vp_h * 0.04f;
    reset_rect->x = cx - bw - gap * 0.5f;
    reset_rect->y = y;
    reset_rect->w = bw;
    reset_rect->h = bh;
    done_rect->x = cx + gap * 0.5f;
    done_rect->y = y;
    done_rect->w = bw;
    done_rect->h = bh;
}

static int hit_elem(AcTouchElemId id, float px, float py, float margin) {
    float cx, cy, rw, rh;
    int is_pill = 0;
    get_elem_geom(id, &cx, &cy, &rw, &rh, &is_pill);
    if (is_pill) {
        return (fabsf(px - cx) <= rw * margin && fabsf(py - cy) <= rh * margin);
    }
    {
        float dx = px - cx;
        float dy = py - cy;
        float r = rw * margin;
        if (id == AC_TC_FACE) {
            r = rw * 1.18f * margin;
        }
        return (dx * dx + dy * dy <= r * r);
    }
}

static unsigned short pick_face_button(float px, float py) {
    float cx, cy, rw, rh;
    float best_d2 = 1e30f;
    int best_i = 2;
    int i;
    get_elem_geom(AC_TC_FACE, &cx, &cy, &rw, &rh, NULL);
    for (i = 0; i < 4; i++) {
        float bx, by, br, dx, dy, d2;
        get_face_button_center(i, cx, cy, rw, &bx, &by, &br);
        dx = px - bx;
        dy = py - by;
        d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            best_i = i;
        }
    }
    return face_btn_mask(best_i);
}

static int find_finger(SDL_FingerID fid) {
    int i;
    for (i = 0; i < TC_MAX_FINGERS; i++) {
        if (g_fingers[i].active && g_fingers[i].fid == fid) {
            return i;
        }
    }
    return -1;
}

static int alloc_finger(void) {
    int i;
    for (i = 0; i < TC_MAX_FINGERS; i++) {
        if (!g_fingers[i].active) {
            return i;
        }
    }
    return -1;
}

static void recompute_buttons_and_stick(void) {
    unsigned short btns = 0;
    int lx = 0, ly = 0;
    float knob_nx = 0.0f, knob_ny = 0.0f;
    int i;

    for (i = 0; i < TC_MAX_FINGERS; i++) {
        TouchFinger *f = &g_fingers[i];
        if (!f->active) continue;
        if (f->role == TC_ROLE_BTN || f->role == TC_ROLE_FACE) {
            btns |= f->btn_mask;
        } else if (f->role == TC_ROLE_DPAD) {
            float cx, cy, rw, rh;
            get_elem_geom(AC_TC_DPAD, &cx, &cy, &rw, &rh, NULL);
            btns |= dpad_from_vec(f->nx * (float)g_vp_w - cx, f->ny * (float)g_vp_h - cy, rw);
        } else if (f->role == TC_ROLE_LSTICK) {
            float cx, cy, rw, rh, dx, dy, dist;
            get_elem_geom(AC_TC_LSTICK, &cx, &cy, &rw, &rh, NULL);
            dx = f->nx * (float)g_vp_w - cx;
            dy = f->ny * (float)g_vp_h - cy;
            dist = sqrtf(dx * dx + dy * dy);
            if (rw > 1.0f) {
                float ndx = dx / rw;
                float ndy = dy / rw;
                if (dist > rw) {
                    ndx = dx / dist;
                    ndy = dy / dist;
                }
                knob_nx = ndx;
                knob_ny = ndy;
                lx = (int)lroundf(ndx * 32767.0f);
                ly = (int)lroundf(ndy * 32767.0f);
            }
        }
    }
    g_out_buttons = btns;
    g_out_lx = lx;
    g_out_ly = ly;
    g_stick_knob_nx = knob_nx;
    g_stick_knob_ny = knob_ny;
}

void Host_TouchTick(void) {
    float dx = 0.0f, dy = 0.0f;
    int has_look = 0;
    int i;

    for (i = 0; i < TC_MAX_FINGERS; i++) {
        if (g_fingers[i].active && g_fingers[i].role == TC_ROLE_LOOK) {
            dx += g_fingers[i].dx_acc;
            dy += g_fingers[i].dy_acc;
            g_fingers[i].dx_acc = 0.0f;
            g_fingers[i].dy_acc = 0.0f;
            has_look = 1;
        }
    }

    if (!has_look) {
        g_out_rx = 0;
        g_out_ry = 0;
        g_look_idle_ticks = 0;
        return;
    }

    if (fabsf(dx) > 0.0001f || fabsf(dy) > 0.0001f) {
        /* 2% screen drag per frame reaches full right-stick deflection (~4096). */
        float vx = dx * 204800.0f;
        float vy = dy * 204800.0f;
        if (vx < -4096.0f) vx = -4096.0f;
        if (vx >  4096.0f) vx =  4096.0f;
        if (vy < -4096.0f) vy = -4096.0f;
        if (vy >  4096.0f) vy =  4096.0f;
        g_out_rx = (int)lroundf(vx);
        g_out_ry = (int)lroundf(vy);
        g_look_idle_ticks = 0;
    } else {
        g_look_idle_ticks++;
        if (g_look_idle_ticks >= 2) {
            g_out_rx = 0;
            g_out_ry = 0;
        }
    }
}

void Host_TouchGetState(unsigned short *out_buttons, int *out_lx, int *out_ly, int *out_rx, int *out_ry) {
    if (out_buttons) *out_buttons = g_out_buttons;
    if (out_lx) *out_lx = g_out_lx;
    if (out_ly) *out_ly = g_out_ly;
    if (out_rx) *out_rx = g_out_rx;
    if (out_ry) *out_ry = g_out_ry;
}

int Host_TouchHandleEvent(const SDL_Event *ev) {
    int idx;
    float px, py;

    if (!ev || !Host_TouchIsVisible()) {
        return 0;
    }
    if (ev->type != SDL_EVENT_FINGER_DOWN &&
        ev->type != SDL_EVENT_FINGER_MOTION &&
        ev->type != SDL_EVENT_FINGER_UP &&
        ev->type != SDL_EVENT_FINGER_CANCELED) {
        return 0;
    }

    ensure_init();
    px = ev->tfinger.x * (float)g_vp_w;
    py = ev->tfinger.y * (float)g_vp_h;

    if (ev->type == SDL_EVENT_FINGER_DOWN) {
        static const AcTouchElemId k_btn_order[6] = {
            AC_TC_MENU, AC_TC_SELECT, AC_TC_START, AC_TC_L1, AC_TC_L2, AC_TC_R1
        };
        int bi;
        TouchFinger *f;

        /* Check pill buttons first (small targets). */
        for (bi = 0; bi < 6; bi++) {
            if (hit_elem(k_btn_order[bi], px, py, 1.25f)) {
                if (k_btn_order[bi] == AC_TC_MENU) {
                    haptic_tick();
                    Host_TouchResetFingers();
                    Host_InputSetTouchState(0, 0, 0, 0, 0);
                    Host_OverlayToggle();
                    return 1;
                }
                idx = alloc_finger();
                if (idx >= 0) {
                    f = &g_fingers[idx];
                    memset(f, 0, sizeof(*f));
                    f->active = 1;
                    f->fid = ev->tfinger.fingerID;
                    f->role = TC_ROLE_BTN;
                    f->elem = k_btn_order[bi];
                    f->btn_mask = k_elem_meta[k_btn_order[bi]].btn_mask;
                    f->nx = ev->tfinger.x;
                    f->ny = ev->tfinger.y;
                    haptic_tick();
                    recompute_buttons_and_stick();
                }
                return 1;
            }
        }
        if (hit_elem(AC_TC_R2, px, py, 1.25f)) {
            idx = alloc_finger();
            if (idx >= 0) {
                f = &g_fingers[idx];
                memset(f, 0, sizeof(*f));
                f->active = 1;
                f->fid = ev->tfinger.fingerID;
                f->role = TC_ROLE_BTN;
                f->elem = AC_TC_R2;
                f->btn_mask = TC_BTN_R2;
                f->nx = ev->tfinger.x;
                f->ny = ev->tfinger.y;
                haptic_tick();
                recompute_buttons_and_stick();
            }
            return 1;
        }
        if (hit_elem(AC_TC_FACE, px, py, 1.20f)) {
            idx = alloc_finger();
            if (idx >= 0) {
                f = &g_fingers[idx];
                memset(f, 0, sizeof(*f));
                f->active = 1;
                f->fid = ev->tfinger.fingerID;
                f->role = TC_ROLE_FACE;
                f->elem = AC_TC_FACE;
                f->btn_mask = pick_face_button(px, py);
                f->nx = ev->tfinger.x;
                f->ny = ev->tfinger.y;
                haptic_tick();
                recompute_buttons_and_stick();
            }
            return 1;
        }
        if (elem_is_shown(AC_TC_DPAD) && hit_elem(AC_TC_DPAD, px, py, 1.20f)) {
            idx = alloc_finger();
            if (idx >= 0) {
                f = &g_fingers[idx];
                memset(f, 0, sizeof(*f));
                f->active = 1;
                f->fid = ev->tfinger.fingerID;
                f->role = TC_ROLE_DPAD;
                f->elem = AC_TC_DPAD;
                f->nx = ev->tfinger.x;
                f->ny = ev->tfinger.y;
                haptic_tick();
                recompute_buttons_and_stick();
            }
            return 1;
        }
        if (elem_is_shown(AC_TC_LSTICK) && hit_elem(AC_TC_LSTICK, px, py, 1.25f)) {
            idx = alloc_finger();
            if (idx >= 0) {
                f = &g_fingers[idx];
                memset(f, 0, sizeof(*f));
                f->active = 1;
                f->fid = ev->tfinger.fingerID;
                f->role = TC_ROLE_LSTICK;
                f->elem = AC_TC_LSTICK;
                f->nx = ev->tfinger.x;
                f->ny = ev->tfinger.y;
                haptic_tick();
                recompute_buttons_and_stick();
            }
            return 1;
        }
        if (Host_Config()->touch_look && ev->tfinger.x >= 0.45f) {
            idx = alloc_finger();
            if (idx >= 0) {
                f = &g_fingers[idx];
                memset(f, 0, sizeof(*f));
                f->active = 1;
                f->fid = ev->tfinger.fingerID;
                f->role = TC_ROLE_LOOK;
                f->nx = ev->tfinger.x;
                f->ny = ev->tfinger.y;
            }
            return 1;
        }
        return 1;
    }

    idx = find_finger(ev->tfinger.fingerID);
    if (idx < 0) {
        return 1;
    }

    if (ev->type == SDL_EVENT_FINGER_MOTION) {
        TouchFinger *f = &g_fingers[idx];
        f->nx = ev->tfinger.x;
        f->ny = ev->tfinger.y;
        if (f->role == TC_ROLE_FACE) {
            unsigned short next_btn = pick_face_button(px, py);
            if (next_btn != f->btn_mask) {
                f->btn_mask = next_btn;
                haptic_tick();
            }
        } else if (f->role == TC_ROLE_LOOK) {
            f->dx_acc += ev->tfinger.dx;
            f->dy_acc += ev->tfinger.dy;
        }
        recompute_buttons_and_stick();
        return 1;
    }

    /* FINGER_UP / FINGER_CANCELED */
    {
        TouchFingerRole old_role = g_fingers[idx].role;
        memset(&g_fingers[idx], 0, sizeof(g_fingers[idx]));
        if (old_role == TC_ROLE_LOOK) {
            g_out_rx = 0;
            g_out_ry = 0;
            g_look_idle_ticks = 0;
        }
        recompute_buttons_and_stick();
    }
    return 1;
}

static int point_in_rect(float px, float py, const SDL_FRect *r) {
    return (px >= r->x && px <= r->x + r->w && py >= r->y && py <= r->y + r->h);
}

static int edit_begin_drag(float px, float py, int is_mouse, SDL_FingerID fid) {
    SDL_FRect r_reset, r_done;
    int i;

    ensure_init();
    get_edit_toolbar_rects(&r_reset, &r_done);
    if (point_in_rect(px, py, &r_reset)) {
        haptic_tick();
        Host_TouchResetLayout();
        return 1;
    }
    if (point_in_rect(px, py, &r_done)) {
        haptic_tick();
        Host_TouchExitEdit(1);
        Host_OverlayOpen();
        return 1;
    }
    for (i = AC_TC_COUNT - 1; i >= 0; i--) {
        if (!elem_is_shown((AcTouchElemId)i)) continue;
        if (hit_elem((AcTouchElemId)i, px, py, 1.25f)) {
            float cx, cy, rw, rh;
            get_elem_geom((AcTouchElemId)i, &cx, &cy, &rw, &rh, NULL);
            g_edit_active = 1;
            g_edit_is_mouse = is_mouse;
            g_edit_fid = fid;
            g_edit_elem = (AcTouchElemId)i;
            g_edit_off_x = cx - px;
            g_edit_off_y = cy - py;
            haptic_tick();
            return 1;
        }
    }
    return 1;
}

int Host_TouchHandleEditEvent(const SDL_Event *ev) {
    if (!g_editing || !ev) {
        return 0;
    }
    if (ev->type == SDL_EVENT_FINGER_DOWN) {
        return edit_begin_drag(ev->tfinger.x * (float)g_vp_w, ev->tfinger.y * (float)g_vp_h,
                               0, ev->tfinger.fingerID);
    }
    if (ev->type == SDL_EVENT_FINGER_MOTION) {
        if (g_edit_active && !g_edit_is_mouse && g_edit_fid == ev->tfinger.fingerID) {
            float px = ev->tfinger.x * (float)g_vp_w + g_edit_off_x;
            float py = ev->tfinger.y * (float)g_vp_h + g_edit_off_y;
            Host_TouchSetElemPos(g_edit_elem, px / (float)g_vp_w, py / (float)g_vp_h);
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_FINGER_UP || ev->type == SDL_EVENT_FINGER_CANCELED) {
        if (g_edit_active && !g_edit_is_mouse && g_edit_fid == ev->tfinger.fingerID) {
            g_edit_active = 0;
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev->button.which != SDL_TOUCH_MOUSEID &&
        ev->button.button == SDL_BUTTON_LEFT) {
        return edit_begin_drag(ev->button.x, ev->button.y, 1, 0);
    }
    if (ev->type == SDL_EVENT_MOUSE_MOTION && ev->motion.which != SDL_TOUCH_MOUSEID) {
        if (g_edit_active && g_edit_is_mouse) {
            float px = ev->motion.x + g_edit_off_x;
            float py = ev->motion.y + g_edit_off_y;
            Host_TouchSetElemPos(g_edit_elem, px / (float)g_vp_w, py / (float)g_vp_h);
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_UP && ev->button.which != SDL_TOUCH_MOUSEID &&
        ev->button.button == SDL_BUTTON_LEFT) {
        if (g_edit_active && g_edit_is_mouse) {
            g_edit_active = 0;
        }
        return 1;
    }
    return 1;
}

/* ---- Native-resolution SDL3 geometry rendering ---- */

static SDL_FColor rgba_fcolor(uint32_t rgb, float alpha) {
    SDL_FColor c;
    c.r = (float)((rgb >> 16) & 0xFFu) / 255.0f;
    c.g = (float)((rgb >> 8) & 0xFFu) / 255.0f;
    c.b = (float)(rgb & 0xFFu) / 255.0f;
    c.a = clampf(alpha, 0.0f, 1.0f);
    return c;
}

static void draw_filled_circle(SDL_Renderer *r, float cx, float cy, float rad, SDL_FColor col) {
    SDL_Vertex verts[TC_CIRCLE_SEGS + 1];
    int indices[TC_CIRCLE_SEGS * 3];
    int i;

    verts[0].position.x = cx;
    verts[0].position.y = cy;
    verts[0].color = col;
    verts[0].tex_coord.x = 0.0f;
    verts[0].tex_coord.y = 0.0f;
    for (i = 0; i < TC_CIRCLE_SEGS; i++) {
        float a = (float)i * (2.0f * (float)M_PI / (float)TC_CIRCLE_SEGS);
        verts[i + 1].position.x = cx + cosf(a) * rad;
        verts[i + 1].position.y = cy + sinf(a) * rad;
        verts[i + 1].color = col;
        verts[i + 1].tex_coord.x = 0.0f;
        verts[i + 1].tex_coord.y = 0.0f;
        indices[i * 3 + 0] = 0;
        indices[i * 3 + 1] = i + 1;
        indices[i * 3 + 2] = (i + 1 == TC_CIRCLE_SEGS) ? 1 : (i + 2);
    }
    SDL_RenderGeometry(r, NULL, verts, TC_CIRCLE_SEGS + 1, indices, TC_CIRCLE_SEGS * 3);
}

static void draw_ring(SDL_Renderer *r, float cx, float cy, float rad, float thick, SDL_FColor col) {
    SDL_Vertex verts[TC_CIRCLE_SEGS * 2];
    int indices[TC_CIRCLE_SEGS * 6];
    float r_in = rad - thick;
    int i;
    if (r_in < 0.0f) r_in = 0.0f;

    for (i = 0; i < TC_CIRCLE_SEGS; i++) {
        float a = (float)i * (2.0f * (float)M_PI / (float)TC_CIRCLE_SEGS);
        float ca = cosf(a), sa = sinf(a);
        int next = (i + 1) % TC_CIRCLE_SEGS;
        verts[i * 2 + 0].position.x = cx + ca * r_in;
        verts[i * 2 + 0].position.y = cy + sa * r_in;
        verts[i * 2 + 0].color = col;
        verts[i * 2 + 0].tex_coord.x = 0.0f;
        verts[i * 2 + 0].tex_coord.y = 0.0f;
        verts[i * 2 + 1].position.x = cx + ca * rad;
        verts[i * 2 + 1].position.y = cy + sa * rad;
        verts[i * 2 + 1].color = col;
        verts[i * 2 + 1].tex_coord.x = 0.0f;
        verts[i * 2 + 1].tex_coord.y = 0.0f;
        indices[i * 6 + 0] = i * 2 + 0;
        indices[i * 6 + 1] = i * 2 + 1;
        indices[i * 6 + 2] = next * 2 + 1;
        indices[i * 6 + 3] = i * 2 + 0;
        indices[i * 6 + 4] = next * 2 + 1;
        indices[i * 6 + 5] = next * 2 + 0;
    }
    SDL_RenderGeometry(r, NULL, verts, TC_CIRCLE_SEGS * 2, indices, TC_CIRCLE_SEGS * 6);
}

static void draw_line_quad(SDL_Renderer *r, float x0, float y0, float x1, float y1, float thick, SDL_FColor col) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    float nx, ny;
    SDL_Vertex v[4];
    int idx[6] = { 0, 1, 2, 0, 2, 3 };
    if (len < 0.01f) return;
    nx = (-dy / len) * (thick * 0.5f);
    ny = ( dx / len) * (thick * 0.5f);
    v[0].position.x = x0 + nx; v[0].position.y = y0 + ny; v[0].color = col;
    v[1].position.x = x1 + nx; v[1].position.y = y1 + ny; v[1].color = col;
    v[2].position.x = x1 - nx; v[2].position.y = y1 - ny; v[2].color = col;
    v[3].position.x = x0 - nx; v[3].position.y = y0 - ny; v[3].color = col;
    v[0].tex_coord.x = v[0].tex_coord.y = 0.0f;
    v[1].tex_coord.x = v[1].tex_coord.y = 0.0f;
    v[2].tex_coord.x = v[2].tex_coord.y = 0.0f;
    v[3].tex_coord.x = v[3].tex_coord.y = 0.0f;
    SDL_RenderGeometry(r, NULL, v, 4, idx, 6);
}

static void draw_rect_outline(SDL_Renderer *r, float x, float y, float w, float h, float t, uint32_t rgb, float a) {
    SDL_FRect rc;
    SDL_SetRenderDrawColor(r, (Uint8)((rgb >> 16) & 0xFFu), (Uint8)((rgb >> 8) & 0xFFu),
                           (Uint8)(rgb & 0xFFu), (Uint8)lroundf(clampf(a, 0.0f, 1.0f) * 255.0f));
    rc.x = x; rc.y = y; rc.w = w; rc.h = t; SDL_RenderFillRect(r, &rc);
    rc.x = x; rc.y = y + h - t; rc.w = w; rc.h = t; SDL_RenderFillRect(r, &rc);
    rc.x = x; rc.y = y; rc.w = t; rc.h = h; SDL_RenderFillRect(r, &rc);
    rc.x = x + w - t; rc.y = y; rc.w = t; rc.h = h; SDL_RenderFillRect(r, &rc);
}

static void draw_rect_fill(SDL_Renderer *r, float x, float y, float w, float h, uint32_t rgb, float a) {
    SDL_FRect rc = { x, y, w, h };
    SDL_SetRenderDrawColor(r, (Uint8)((rgb >> 16) & 0xFFu), (Uint8)((rgb >> 8) & 0xFFu),
                           (Uint8)(rgb & 0xFFu), (Uint8)lroundf(clampf(a, 0.0f, 1.0f) * 255.0f));
    SDL_RenderFillRect(r, &rc);
}

static void draw_face_glyph(SDL_Renderer *r, int idx, float cx, float cy, float rad, float thick, SDL_FColor col) {
    float g = rad * 0.46f;
    switch (idx) {
    case 0: /* Triangle */
        draw_line_quad(r, cx, cy - g, cx + g * 0.96f, cy + g * 0.72f, thick, col);
        draw_line_quad(r, cx + g * 0.96f, cy + g * 0.72f, cx - g * 0.96f, cy + g * 0.72f, thick, col);
        draw_line_quad(r, cx - g * 0.96f, cy + g * 0.72f, cx, cy - g, thick, col);
        break;
    case 1: /* Circle */
        draw_ring(r, cx, cy, g * 0.92f, thick, col);
        break;
    case 2: /* Cross */
        draw_line_quad(r, cx - g * 0.8f, cy - g * 0.8f, cx + g * 0.8f, cy + g * 0.8f, thick, col);
        draw_line_quad(r, cx + g * 0.8f, cy - g * 0.8f, cx - g * 0.8f, cy + g * 0.8f, thick, col);
        break;
    default: /* Square */
        draw_line_quad(r, cx - g * 0.8f, cy - g * 0.8f, cx + g * 0.8f, cy - g * 0.8f, thick, col);
        draw_line_quad(r, cx + g * 0.8f, cy - g * 0.8f, cx + g * 0.8f, cy + g * 0.8f, thick, col);
        draw_line_quad(r, cx + g * 0.8f, cy + g * 0.8f, cx - g * 0.8f, cy + g * 0.8f, thick, col);
        draw_line_quad(r, cx - g * 0.8f, cy + g * 0.8f, cx - g * 0.8f, cy - g * 0.8f, thick, col);
        break;
    }
}

void Host_TouchRender(SDL_Renderer *renderer) {
    const uint32_t col_fill = 0x141212u;
    const uint32_t col_outline = 0x7B7373u;
    const uint32_t col_ink = 0xFFFFFFu;
    const uint32_t col_accent = 0xDE5A00u;
    int rw = 0, rh = 0;
    float op, t;
    int i;

    if (!renderer || (!g_editing && !Host_TouchIsVisible())) {
        return;
    }
    SDL_GetRenderOutputSize(renderer, &rw, &rh);
    if (rw <= 0 || rh <= 0) {
        return;
    }
    Host_TouchSetViewport(rw, rh);
    ensure_init();

    op = g_editing ? 0.92f : clampf((float)Host_Config()->touch_opacity / 100.0f, 0.2f, 1.0f);
    t = clampf(ui_unit() * 0.30f, 1.5f, 4.0f);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    if (g_editing) {
        SDL_FRect r_reset, r_done;
        int ts;
        draw_rect_fill(renderer, 0.0f, 0.0f, (float)rw, (float)rh, 0x000000u, 0.42f);
        get_edit_toolbar_rects(&r_reset, &r_done);
        ts = (int)floorf(r_done.h / 20.0f);
        if (ts < 1) ts = 1;

        draw_rect_fill(renderer, r_reset.x, r_reset.y, r_reset.w, r_reset.h, col_fill, 0.95f);
        draw_rect_outline(renderer, r_reset.x, r_reset.y, r_reset.w, r_reset.h, t, col_outline, 1.0f);
        Host_OverlayDrawTextSdl(renderer, (int)(r_reset.x + (r_reset.w - 5 * 8 * ts) * 0.5f),
                                (int)(r_reset.y + (r_reset.h - 8 * ts) * 0.5f), ts, "RESET", col_ink, 1.0f);

        draw_rect_fill(renderer, r_done.x, r_done.y, r_done.w, r_done.h, col_accent, 0.95f);
        draw_rect_outline(renderer, r_done.x, r_done.y, r_done.w, r_done.h, t, col_ink, 0.9f);
        Host_OverlayDrawTextSdl(renderer, (int)(r_done.x + (r_done.w - 4 * 8 * ts) * 0.5f),
                                (int)(r_done.y + (r_done.h - 8 * ts) * 0.5f), ts, "DONE", col_ink, 1.0f);
    }

    for (i = 0; i < AC_TC_COUNT; i++) {
        AcTouchElemId id = (AcTouchElemId)i;
        float cx, cy, ew, eh;
        int is_pill = 0;
        if (!elem_is_shown(id)) {
            continue;
        }
        get_elem_geom(id, &cx, &cy, &ew, &eh, &is_pill);

        if (id == AC_TC_LSTICK) {
            int active = (g_out_lx != 0 || g_out_ly != 0);
            float kx = cx + g_stick_knob_nx * ew * 0.58f;
            float ky = cy + g_stick_knob_ny * ew * 0.58f;
            draw_filled_circle(renderer, cx, cy, ew, rgba_fcolor(col_fill, op * 0.42f));
            draw_ring(renderer, cx, cy, ew, t, rgba_fcolor(active ? col_accent : col_outline, op * 0.85f));
            draw_filled_circle(renderer, kx, ky, ew * 0.36f,
                               rgba_fcolor(active ? col_accent : col_fill, op * (active ? 0.78f : 0.65f)));
            draw_ring(renderer, kx, ky, ew * 0.36f, t,
                      rgba_fcolor(active ? col_ink : col_outline, op * 0.95f));
        } else if (id == AC_TC_DPAD) {
            float arm = ew * 0.86f;
            float w2 = ew * 0.30f;
            int up = (g_out_buttons & TC_BTN_UP) != 0;
            int dn = (g_out_buttons & TC_BTN_DOWN) != 0;
            int lt = (g_out_buttons & TC_BTN_LEFT) != 0;
            int rt = (g_out_buttons & TC_BTN_RIGHT) != 0;

            draw_filled_circle(renderer, cx, cy, ew, rgba_fcolor(col_fill, op * 0.30f));
            /* 4 cardinal arms */
            draw_rect_fill(renderer, cx - w2, cy - arm, w2 * 2.0f, arm - w2 * 0.4f, up ? col_accent : col_fill, op * (up ? 0.82f : 0.65f));
            draw_rect_outline(renderer, cx - w2, cy - arm, w2 * 2.0f, arm - w2 * 0.4f, t, up ? col_ink : col_outline, op * 0.90f);

            draw_rect_fill(renderer, cx - w2, cy + w2 * 0.4f, w2 * 2.0f, arm - w2 * 0.4f, dn ? col_accent : col_fill, op * (dn ? 0.82f : 0.65f));
            draw_rect_outline(renderer, cx - w2, cy + w2 * 0.4f, w2 * 2.0f, arm - w2 * 0.4f, t, dn ? col_ink : col_outline, op * 0.90f);

            draw_rect_fill(renderer, cx - arm, cy - w2, arm - w2 * 0.4f, w2 * 2.0f, lt ? col_accent : col_fill, op * (lt ? 0.82f : 0.65f));
            draw_rect_outline(renderer, cx - arm, cy - w2, arm - w2 * 0.4f, w2 * 2.0f, t, lt ? col_ink : col_outline, op * 0.90f);

            draw_rect_fill(renderer, cx + w2 * 0.4f, cy - w2, arm - w2 * 0.4f, w2 * 2.0f, rt ? col_accent : col_fill, op * (rt ? 0.82f : 0.65f));
            draw_rect_outline(renderer, cx + w2 * 0.4f, cy - w2, arm - w2 * 0.4f, w2 * 2.0f, t, rt ? col_ink : col_outline, op * 0.90f);
        } else if (id == AC_TC_FACE) {
            int bi;
            if (g_editing) {
                draw_ring(renderer, cx, cy, ew * 1.08f, t * 0.7f, rgba_fcolor(col_accent, 0.55f));
            }
            for (bi = 0; bi < 4; bi++) {
                float bx, by, br;
                int pressed = (g_out_buttons & face_btn_mask(bi)) != 0;
                get_face_button_center(bi, cx, cy, ew, &bx, &by, &br);
                draw_filled_circle(renderer, bx, by, br,
                                   rgba_fcolor(pressed ? col_accent : col_fill, op * (pressed ? 0.82f : 0.58f)));
                draw_ring(renderer, bx, by, br, t,
                          rgba_fcolor(pressed ? col_ink : col_outline, op * 0.92f));
                draw_face_glyph(renderer, bi, bx, by, br, t * 0.9f, rgba_fcolor(col_ink, op * 0.95f));
            }
        } else if (is_pill) {
            int pressed = (k_elem_meta[id].btn_mask != 0) && ((g_out_buttons & k_elem_meta[id].btn_mask) != 0);
            const char *lbl = k_elem_meta[id].label;
            int len = (int)strlen(lbl);
            int ts = (int)floorf((eh * 1.15f) / 8.0f);
            if (ts < 1) ts = 1;
            while (ts > 1 && len * 8 * ts > (int)(ew * 1.75f)) {
                ts--;
            }
            draw_rect_fill(renderer, cx - ew, cy - eh, ew * 2.0f, eh * 2.0f,
                           pressed ? col_accent : col_fill, op * (pressed ? 0.85f : 0.58f));
            draw_rect_outline(renderer, cx - ew, cy - eh, ew * 2.0f, eh * 2.0f, t,
                              pressed ? col_ink : col_outline, op * 0.92f);
            Host_OverlayDrawTextSdl(renderer,
                                    (int)(cx - (float)(len * 8 * ts) * 0.5f),
                                    (int)(cy - (float)(8 * ts) * 0.5f),
                                    ts, lbl, col_ink, op * 0.96f);
        }
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
