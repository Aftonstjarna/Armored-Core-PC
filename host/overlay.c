#include <math.h>
#include <stdio.h>
#include <string.h>

#include "host/android_bridge.h"
#include "host/config.h"
#include "host/host.h"
#include "host/overlay.h"
#include "host/rollback.h"
#include "host/sio_lan.h"
#include "host/touch_controls.h"

#define OVL_TOAST_VBLANKS     240
#define OVL_TOAST_MAX_VISIBLE 3
#define OVL_TOAST_QUEUE_CAP   16
#define OVL_MAX_ROWS          12

/* Crisp 8x8 ASCII bitmap font (0x20..0x7E), MSB = leftmost pixel. */
static const uint8_t k_font8x8[95][8] = {
    /* 0x20 ' ' */ {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 0x21 '!' */ {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00},
    /* 0x22 '"' */ {0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00},
    /* 0x23 '#' */ {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00},
    /* 0x24 '$' */ {0x18,0x3E,0x60,0x3C,0x06,0x7C,0x18,0x00},
    /* 0x25 '%' */ {0x00,0x62,0x64,0x08,0x10,0x26,0x46,0x00},
    /* 0x26 '&' */ {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00},
    /* 0x27 ''' */ {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00},
    /* 0x28 '(' */ {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00},
    /* 0x29 ')' */ {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00},
    /* 0x2A '*' */ {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00},
    /* 0x2B '+' */ {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00},
    /* 0x2C ',' */ {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30},
    /* 0x2D '-' */ {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
    /* 0x2E '.' */ {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00},
    /* 0x2F '/' */ {0x02,0x06,0x0C,0x18,0x30,0x60,0x40,0x00},
    /* 0x30 '0' */ {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
    /* 0x31 '1' */ {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
    /* 0x32 '2' */ {0x3C,0x66,0x06,0x1C,0x30,0x66,0x7E,0x00},
    /* 0x33 '3' */ {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    /* 0x34 '4' */ {0x0C,0x1C,0x3C,0x6C,0xFE,0x0C,0x0C,0x00},
    /* 0x35 '5' */ {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    /* 0x36 '6' */ {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00},
    /* 0x37 '7' */ {0x7E,0x66,0x0C,0x18,0x30,0x30,0x30,0x00},
    /* 0x38 '8' */ {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
    /* 0x39 '9' */ {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00},
    /* 0x3A ':' */ {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00},
    /* 0x3B ';' */ {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x30},
    /* 0x3C '<' */ {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00},
    /* 0x3D '=' */ {0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00},
    /* 0x3E '>' */ {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00},
    /* 0x3F '?' */ {0x3C,0x66,0x06,0x1C,0x18,0x00,0x18,0x00},
    /* 0x40 '@' */ {0x3C,0x66,0x6E,0x6A,0x6E,0x60,0x3C,0x00},
    /* 0x41 'A' */ {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
    /* 0x42 'B' */ {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    /* 0x43 'C' */ {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
    /* 0x44 'D' */ {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    /* 0x45 'E' */ {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00},
    /* 0x46 'F' */ {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00},
    /* 0x47 'G' */ {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00},
    /* 0x48 'H' */ {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    /* 0x49 'I' */ {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
    /* 0x4A 'J' */ {0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00},
    /* 0x4B 'K' */ {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
    /* 0x4C 'L' */ {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
    /* 0x4D 'M' */ {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
    /* 0x4E 'N' */ {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
    /* 0x4F 'O' */ {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    /* 0x50 'P' */ {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
    /* 0x51 'Q' */ {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x0E,0x00},
    /* 0x52 'R' */ {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00},
    /* 0x53 'S' */ {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
    /* 0x54 'T' */ {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    /* 0x55 'U' */ {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    /* 0x56 'V' */ {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
    /* 0x57 'W' */ {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
    /* 0x58 'X' */ {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
    /* 0x59 'Y' */ {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
    /* 0x5A 'Z' */ {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00},
    /* 0x5B '[' */ {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00},
    /* 0x5C '\' */ {0x40,0x60,0x30,0x18,0x0C,0x06,0x02,0x00},
    /* 0x5D ']' */ {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00},
    /* 0x5E '^' */ {0x10,0x38,0x6C,0x00,0x00,0x00,0x00,0x00},
    /* 0x5F '_' */ {0x00,0x00,0x00,0x00,0x00,0x00,0xFE,0x00},
    /* 0x60 '`' */ {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00},
    /* 0x61 'a' */ {0x00,0x00,0x3C,0x06,0x3E,0x66,0x3E,0x00},
    /* 0x62 'b' */ {0x60,0x60,0x7C,0x66,0x66,0x66,0x7C,0x00},
    /* 0x63 'c' */ {0x00,0x00,0x3C,0x66,0x60,0x66,0x3C,0x00},
    /* 0x64 'd' */ {0x06,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00},
    /* 0x65 'e' */ {0x00,0x00,0x3C,0x66,0x7E,0x60,0x3C,0x00},
    /* 0x66 'f' */ {0x1C,0x30,0x7C,0x30,0x30,0x30,0x30,0x00},
    /* 0x67 'g' */ {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C},
    /* 0x68 'h' */ {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00},
    /* 0x69 'i' */ {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00},
    /* 0x6A 'j' */ {0x0C,0x00,0x1C,0x0C,0x0C,0x6C,0x6C,0x38},
    /* 0x6B 'k' */ {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00},
    /* 0x6C 'l' */ {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
    /* 0x6D 'm' */ {0x00,0x00,0x66,0x7F,0x6B,0x63,0x63,0x00},
    /* 0x6E 'n' */ {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00},
    /* 0x6F 'o' */ {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00},
    /* 0x70 'p' */ {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60},
    /* 0x71 'q' */ {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x06},
    /* 0x72 'r' */ {0x00,0x00,0x6E,0x70,0x60,0x60,0x60,0x00},
    /* 0x73 's' */ {0x00,0x00,0x3E,0x60,0x3C,0x06,0x7C,0x00},
    /* 0x74 't' */ {0x30,0x30,0x7C,0x30,0x30,0x34,0x18,0x00},
    /* 0x75 'u' */ {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00},
    /* 0x76 'v' */ {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00},
    /* 0x77 'w' */ {0x00,0x00,0x63,0x63,0x6B,0x7F,0x36,0x00},
    /* 0x78 'x' */ {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00},
    /* 0x79 'y' */ {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C},
    /* 0x7A 'z' */ {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00},
    /* 0x7B '{' */ {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00},
    /* 0x7C '|' */ {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00},
    /* 0x7D '}' */ {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00},
    /* 0x7E '~' */ {0x32,0x4C,0x00,0x00,0x00,0x00,0x00,0x00},
};

typedef enum {
    ROW_RESUME = 0,
    ROW_TOUCH_CONTROLS,
    ROW_TOUCH_LOOK,
    ROW_TOUCH_HAPTICS,
    ROW_EDIT_LAYOUT,
    ROW_RESET_LAYOUT,
    ROW_INSTALL_LOCALE,
    ROW_DISCONNECT_LAN,
    ROW_EXIT_GAME
} TouchMenuRowId;

static int g_exit_open;
static int g_exit_choice = 1; /* normal: 0 = YES, 1 = NO; LAN VS: 0 = RESUME, 1 = DISCONNECT, 2 = EXIT GAME */
static int g_exit_lan_mode;
static int g_touch_menu =
#ifdef __ANDROID__
    1;
#else
    0;
#endif
static int g_vp_w = 1280;
static int g_vp_h = 720;
static int g_axis_y_latch;
static int g_axis_x_latch;

typedef struct {
    char title[48];
    char desc[64];
    int timer;
} OvlToast;

static OvlToast g_toasts[OVL_TOAST_MAX_VISIBLE];
static int g_toast_count;
static OvlToast g_toast_q[OVL_TOAST_QUEUE_CAP];
static int g_toast_q_head;
static int g_toast_q_count;

static int is_touch_menu_active(void) {
    return g_touch_menu ? 1 : 0;
}

static int build_touch_rows(TouchMenuRowId out[OVL_MAX_ROWS]) {
    int n = 0;
    out[n++] = ROW_RESUME;
    out[n++] = ROW_TOUCH_CONTROLS;
    out[n++] = ROW_TOUCH_LOOK;
    out[n++] = ROW_TOUCH_HAPTICS;
    out[n++] = ROW_EDIT_LAYOUT;
    out[n++] = ROW_RESET_LAYOUT;
#if defined(__ANDROID__) && defined(AC_HAVE_INSTALLER)
    out[n++] = ROW_INSTALL_LOCALE;
#endif
    if (g_exit_lan_mode) {
        out[n++] = ROW_DISCONNECT_LAN;
    }
    out[n++] = ROW_EXIT_GAME;
    return n;
}

void Host_OverlaySetTouchMenu(int enabled) {
    g_touch_menu = enabled ? 1 : 0;
}

void Host_OverlaySetViewport(int rw, int rh) {
    if (rw > 0 && rh > 0) {
        g_vp_w = rw;
        g_vp_h = rh;
    }
}

void Host_OverlayOpen(void) {
    Host_RumbleStopAll();
    g_exit_open = 1;
    g_exit_lan_mode = Host_SioIsEnabled() ? 1 : 0;
    if (is_touch_menu_active()) {
        g_exit_choice = 0;
    } else {
        g_exit_choice = g_exit_lan_mode ? 0 : 1;
    }
    g_axis_y_latch = 0;
    g_axis_x_latch = 0;
}

void Host_OverlayClose(void) {
    g_exit_open = 0;
}

void Host_OverlayToggle(void) {
    if (g_exit_open) {
        g_exit_open = 0;
    } else {
        Host_OverlayOpen();
    }
}

int Host_OverlayIsOpen(void) {
    return g_exit_open;
}

int Host_OverlayIsHudVisible(void) {
    HostNetTelemetry nt;
    if (g_toast_count > 0) {
        return 1;
    }
    if (Host_Config()->lan_netgraph != AC_NETGRAPH_OFF) {
        Host_NetGetTelemetry(&nt);
        if (nt.in_match) {
            return 1;
        }
    }
    return 0;
}

int Host_OverlayIsVisible(void) {
    return g_exit_open || Host_OverlayIsHudVisible();
}

void Host_OverlayToast(const char *title, const char *desc) {
    const char *t = title ? title : "";
    const char *d = desc ? desc : "";
    int i;

    if (!t[0] && !d[0]) {
        return;
    }
    if (t[0]) {
        for (i = 0; i < g_toast_count; i++) {
            if (strcmp(g_toasts[i].title, t) == 0) {
                snprintf(g_toasts[i].desc, sizeof(g_toasts[i].desc), "%s", d);
                g_toasts[i].timer = OVL_TOAST_VBLANKS;
                return;
            }
        }
        for (i = 0; i < g_toast_q_count; i++) {
            int qi = (g_toast_q_head + i) % OVL_TOAST_QUEUE_CAP;
            if (strcmp(g_toast_q[qi].title, t) == 0) {
                snprintf(g_toast_q[qi].desc, sizeof(g_toast_q[qi].desc), "%s", d);
                return;
            }
        }
    }
    if (g_toast_count < OVL_TOAST_MAX_VISIBLE) {
        OvlToast *slot = &g_toasts[g_toast_count++];
        snprintf(slot->title, sizeof(slot->title), "%s", t);
        snprintf(slot->desc, sizeof(slot->desc), "%s", d);
        slot->timer = OVL_TOAST_VBLANKS;
    } else {
        int qi;
        if (g_toast_q_count >= OVL_TOAST_QUEUE_CAP) {
            g_toast_q_head = (g_toast_q_head + 1) % OVL_TOAST_QUEUE_CAP;
            g_toast_q_count--;
        }
        qi = (g_toast_q_head + g_toast_q_count) % OVL_TOAST_QUEUE_CAP;
        snprintf(g_toast_q[qi].title, sizeof(g_toast_q[qi].title), "%s", t);
        snprintf(g_toast_q[qi].desc, sizeof(g_toast_q[qi].desc), "%s", d);
        g_toast_q[qi].timer = OVL_TOAST_VBLANKS;
        g_toast_q_count++;
    }
}

void Host_OverlayTick(void) {
    int i, dst = 0;
    for (i = 0; i < g_toast_count; i++) {
        g_toasts[i].timer--;
        if (g_toasts[i].timer > 0) {
            if (dst != i) {
                g_toasts[dst] = g_toasts[i];
            }
            dst++;
        }
    }
    g_toast_count = dst;
    while (g_toast_count < OVL_TOAST_MAX_VISIBLE && g_toast_q_count > 0) {
        g_toasts[g_toast_count] = g_toast_q[g_toast_q_head];
        g_toasts[g_toast_count].timer = OVL_TOAST_VBLANKS;
        g_toast_count++;
        g_toast_q_head = (g_toast_q_head + 1) % OVL_TOAST_QUEUE_CAP;
        g_toast_q_count--;
    }
}

static void step_touch_row(TouchMenuRowId id, int dir) {
    AcConfig *c = Host_Config();
    int changed = 0;

    switch (id) {
    case ROW_TOUCH_CONTROLS:
        c->touch_controls = (c->touch_controls + dir + AC_TOUCH_MODE_COUNT) % AC_TOUCH_MODE_COUNT;
        changed = 1;
        break;
    case ROW_TOUCH_LOOK:
        c->touch_look = c->touch_look ? 0 : 1;
        changed = 1;
        break;
    case ROW_TOUCH_HAPTICS:
        c->touch_haptics = c->touch_haptics ? 0 : 1;
        changed = 1;
        break;
    default:
        break;
    }

    if (changed) {
        Host_TouchSyncOverlay(Host_OverlayIsOpen(), 0);
        Host_ConfigSave();
    }
}

static void overlay_confirm(void) {
    if (is_touch_menu_active()) {
        TouchMenuRowId rows[OVL_MAX_ROWS];
        int count = build_touch_rows(rows);
        TouchMenuRowId id;
        if (g_exit_choice < 0 || g_exit_choice >= count) {
            g_exit_choice = 0;
        }
        id = rows[g_exit_choice];
        switch (id) {
        case ROW_RESUME:
            g_exit_open = 0;
            break;
        case ROW_TOUCH_CONTROLS:
        case ROW_TOUCH_LOOK:
        case ROW_TOUCH_HAPTICS:
            step_touch_row(id, 1);
            break;
        case ROW_EDIT_LAYOUT:
            g_exit_open = 0;
            Host_TouchOpenEditor();
            break;
        case ROW_RESET_LAYOUT:
            Host_TouchResetLayout();
            Host_OverlayToast("Touch Layout", "Layout reset to default");
            break;
#if defined(__ANDROID__) && defined(AC_HAVE_INSTALLER)
        case ROW_INSTALL_LOCALE: {
            char loc_root[1100];
            g_exit_open = 0;
            snprintf(loc_root, sizeof(loc_root), "%s/locale", Host_AssetsDir());
            Host_AndroidOpenLocaleInstaller(Host_BaseDiscPath(), loc_root);
            break;
        }
#else
        case ROW_INSTALL_LOCALE:
            break;
#endif
        case ROW_DISCONNECT_LAN:
            g_exit_open = 0;
            Host_RequestLanDisconnect();
            break;
        case ROW_EXIT_GAME:
            Host_Quit("user exit");
            break;
        }
        return;
    }

    if (g_exit_lan_mode) {
        if (g_exit_choice == 0) {
            g_exit_open = 0;
        } else if (g_exit_choice == 1) {
            g_exit_open = 0;
            Host_RequestLanDisconnect();
        } else {
            Host_Quit("user exit");
        }
    } else {
        if (g_exit_choice == 0) {
            Host_Quit("user exit");
        } else {
            g_exit_open = 0;
        }
    }
}

typedef struct {
    int s;
    int px0, py0, pw, ph;
    int header_h;
    int row_h;
    int row_x, row_w;
    int val_x, val_w;
    int count;
    TouchMenuRowId rows[OVL_MAX_ROWS];
} TouchPanelGeom;

static void compute_touch_panel(TouchPanelGeom *g) {
    int s, max_h, avail_rows;
    g->count = build_touch_rows(g->rows);
    s = g_vp_h / 260;
    if (s < 1) s = 1;
    if (s > 4) s = 4;

    g->pw = 250 * s;
    if (g->pw > g_vp_w - 24) {
        g->pw = g_vp_w - 24;
    }
    if (g->pw < 200) {
        g->pw = g_vp_w;
    }
    g->header_h = 20 * s;
    g->row_h = 18 * s;
    max_h = g_vp_h - 16;
    avail_rows = g->header_h + g->count * g->row_h + 12 * s;
    if (avail_rows > max_h && g->count > 0) {
        g->row_h = (max_h - g->header_h - 8 * s) / g->count;
        if (g->row_h < 18) g->row_h = 18;
    }
    g->ph = g->header_h + g->count * g->row_h + 8 * s;
    if (g->ph > g_vp_h) g->ph = g_vp_h;
    g->px0 = (g_vp_w - g->pw) / 2;
    g->py0 = (g_vp_h - g->ph) / 2;
    g->s = s;
    g->row_x = g->px0 + 8 * s;
    g->row_w = g->pw - 16 * s;
    g->val_w = 88 * s;
    if (g->val_w > g->row_w / 2) {
        g->val_w = g->row_w / 2;
    }
    g->val_x = g->row_x + g->row_w - g->val_w;
}

static void compute_desktop_panel(int *s_out, int *px0, int *py0, int *pw, int *ph) {
    int s = g_vp_h / 240;
    if (s < 1) s = 1;
    if (g_exit_lan_mode) {
        *pw = 148 * s;
        *ph = 88 * s;
    } else {
        *pw = 144 * s;
        *ph = 48 * s;
    }
    *px0 = (g_vp_w - *pw) / 2;
    *py0 = (g_vp_h - *ph) / 2;
    *s_out = s;
}

static int handle_pointer_tap(float px, float py) {
    if (is_touch_menu_active()) {
        TouchPanelGeom g;
        int i;
        compute_touch_panel(&g);
        if (px < (float)g.px0 || px > (float)(g.px0 + g.pw) ||
            py < (float)g.py0 || py > (float)(g.py0 + g.ph)) {
            g_exit_open = 0;
            return 1;
        }
        for (i = 0; i < g.count; i++) {
            int ry = g.py0 + g.header_h + i * g.row_h;
            if (px >= (float)g.row_x && px <= (float)(g.row_x + g.row_w) &&
                py >= (float)ry && py <= (float)(ry + g.row_h)) {
                TouchMenuRowId id = g.rows[i];
                g_exit_choice = i;
                if (id >= ROW_TOUCH_CONTROLS && id <= ROW_TOUCH_HAPTICS &&
                    px >= (float)g.val_x && px < (float)(g.val_x + g.val_w / 2)) {
                    step_touch_row(id, -1);
                } else {
                    overlay_confirm();
                }
                return 1;
            }
        }
        return 1;
    }

    {
        int s, px0, py0, pw, ph, i;
        compute_desktop_panel(&s, &px0, &py0, &pw, &ph);
        if (px < (float)px0 || px > (float)(px0 + pw) ||
            py < (float)py0 || py > (float)(py0 + ph)) {
            g_exit_open = 0;
            return 1;
        }
        if (g_exit_lan_mode) {
            for (i = 0; i < 3; i++) {
                int bx = px0 + 10 * s;
                int by = py0 + (22 + i * 20) * s;
                int bw = pw - 20 * s;
                int bh = 16 * s;
                if (px >= (float)bx && px <= (float)(bx + bw) &&
                    py >= (float)by && py <= (float)(by + bh)) {
                    g_exit_choice = i;
                    overlay_confirm();
                    return 1;
                }
            }
        } else {
            for (i = 0; i < 2; i++) {
                int bx = px0 + (i == 0 ? 7 : 75) * s;
                int by = py0 + 23 * s;
                int bw = 62 * s;
                int bh = 18 * s;
                if (px >= (float)bx && px <= (float)(bx + bw) &&
                    py >= (float)by && py <= (float)(by + bh)) {
                    g_exit_choice = i;
                    overlay_confirm();
                    return 1;
                }
            }
        }
    }
    return 1;
}

int Host_OverlayHandleEvent(const SDL_Event *ev) {
    if (!g_exit_open || !ev) {
        return 0;
    }
    if (ev->type == SDL_EVENT_FINGER_DOWN) {
        return handle_pointer_tap(ev->tfinger.x * (float)g_vp_w, ev->tfinger.y * (float)g_vp_h);
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev->button.which != SDL_TOUCH_MOUSEID &&
        ev->button.button == SDL_BUTTON_LEFT) {
        return handle_pointer_tap(ev->button.x, ev->button.y);
    }
    if (ev->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode sc = ev->key.scancode;
        if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK ||
            sc == SDL_SCANCODE_BACKSPACE || sc == SDL_SCANCODE_X) {
            g_exit_open = 0;
            return 1;
        }
        if (is_touch_menu_active()) {
            TouchMenuRowId rows[OVL_MAX_ROWS];
            int count = build_touch_rows(rows);
            if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) {
                g_exit_choice = (g_exit_choice + count - 1) % count;
            } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S || sc == SDL_SCANCODE_TAB) {
                g_exit_choice = (g_exit_choice + 1) % count;
            } else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
                step_touch_row(rows[g_exit_choice], -1);
            } else if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) {
                step_touch_row(rows[g_exit_choice], 1);
            } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                       sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z) {
                overlay_confirm();
            }
            return 1;
        }
        if (g_exit_lan_mode) {
            if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
                g_exit_choice = (g_exit_choice + 2) % 3;
            } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S || sc == SDL_SCANCODE_RIGHT ||
                       sc == SDL_SCANCODE_D || sc == SDL_SCANCODE_TAB) {
                g_exit_choice = (g_exit_choice + 1) % 3;
            } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                       sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z) {
                overlay_confirm();
            }
            return 1;
        }
        if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
            g_exit_choice = 0;
        } else if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) {
            g_exit_choice = 1;
        } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_TAB) {
            g_exit_choice = !g_exit_choice;
        } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                   sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z) {
            overlay_confirm();
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        SDL_GamepadButton btn = (SDL_GamepadButton)ev->gbutton.button;
        if (btn == SDL_GAMEPAD_BUTTON_EAST) {
            g_exit_open = 0;
            return 1;
        }
        if (btn == SDL_GAMEPAD_BUTTON_SOUTH) {
            overlay_confirm();
            return 1;
        }
        if (is_touch_menu_active()) {
            TouchMenuRowId rows[OVL_MAX_ROWS];
            int count = build_touch_rows(rows);
            if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) {
                g_exit_choice = (g_exit_choice + count - 1) % count;
            } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) {
                g_exit_choice = (g_exit_choice + 1) % count;
            } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
                step_touch_row(rows[g_exit_choice], -1);
            } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
                step_touch_row(rows[g_exit_choice], 1);
            }
            return 1;
        }
        if (g_exit_lan_mode) {
            if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP || btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
                g_exit_choice = (g_exit_choice + 2) % 3;
            } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN || btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
                g_exit_choice = (g_exit_choice + 1) % 3;
            }
            return 1;
        }
        if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
            g_exit_choice = 0;
        } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
            g_exit_choice = 1;
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && is_touch_menu_active()) {
        int val = ev->gaxis.value;
        int dir = (val > 18000) ? 1 : ((val < -18000) ? -1 : 0);
        TouchMenuRowId rows[OVL_MAX_ROWS];
        int count = build_touch_rows(rows);
        if (ev->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
            if (dir != 0 && dir != g_axis_y_latch) {
                g_exit_choice = (g_exit_choice + (dir > 0 ? 1 : count - 1)) % count;
            }
            g_axis_y_latch = dir;
        } else if (ev->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
            if (dir != 0 && dir != g_axis_x_latch) {
                step_touch_row(rows[g_exit_choice], dir);
            }
            g_axis_x_latch = dir;
        }
        return 1;
    }
    return 1;
}

/* ---- Software XRGB8888 / ARGB8888 HUD rendering (toasts + LAN netgraph) ---- */

static uint32_t blend_px(uint32_t dst, uint32_t src, int alpha256) {
    int inv = 256 - alpha256;
    uint32_t dr = (dst >> 16) & 0xFFu, dg = (dst >> 8) & 0xFFu, db = dst & 0xFFu;
    uint32_t sr = (src >> 16) & 0xFFu, sg = (src >> 8) & 0xFFu, sb = src & 0xFFu;
    uint32_t r = (dr * (uint32_t)inv + sr * (uint32_t)alpha256) >> 8;
    uint32_t g = (dg * (uint32_t)inv + sg * (uint32_t)alpha256) >> 8;
    uint32_t b = (db * (uint32_t)inv + sb * (uint32_t)alpha256) >> 8;
    return (r << 16) | (g << 8) | b;
}

static uint32_t blend_px_argb(uint32_t dst, uint32_t src_rgb, int alpha256) {
    uint32_t sa = alpha256 >= 256 ? 255u : (alpha256 < 0 ? 0u : (uint32_t)alpha256);
    uint32_t da = (dst >> 24) & 0xFFu;
    uint32_t da_scaled = (da * (255u - sa)) / 255u;
    uint32_t oa = sa + da_scaled;
    uint32_t dr, dg, db, sr, sg, sb, r, g, b;
    if (oa == 0u) {
        return 0u;
    }
    dr = (dst >> 16) & 0xFFu;
    dg = (dst >> 8) & 0xFFu;
    db = dst & 0xFFu;
    sr = (src_rgb >> 16) & 0xFFu;
    sg = (src_rgb >> 8) & 0xFFu;
    sb = src_rgb & 0xFFu;
    r = (sr * sa + dr * da_scaled) / oa;
    g = (sg * sa + dg * da_scaled) / oa;
    b = (sb * sa + db * da_scaled) / oa;
    return (oa << 24) | (r << 16) | (g << 8) | b;
}

static void fill_rect(uint32_t *px, int w, int h, int x0, int y0, int rw, int rh, uint32_t col, int alpha256, int argb) {
    int x1 = x0 + rw;
    int y1 = y0 + rh;
    int x, y;
    uint32_t opaque = argb ? (0xFF000000u | (col & 0xFFFFFFu)) : col;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > w) x1 = w;
    if (y1 > h) y1 = h;
    for (y = y0; y < y1; y++) {
        uint32_t *row = px + (size_t)y * (size_t)w;
        if (alpha256 >= 256) {
            for (x = x0; x < x1; x++) row[x] = opaque;
        } else if (argb) {
            for (x = x0; x < x1; x++) row[x] = blend_px_argb(row[x], col, alpha256);
        } else {
            for (x = x0; x < x1; x++) row[x] = blend_px(row[x], col, alpha256);
        }
    }
}

static void stroke_rect(uint32_t *px, int w, int h, int x0, int y0, int rw, int rh, int thick, uint32_t col, int argb) {
    fill_rect(px, w, h, x0, y0, rw, thick, col, 256, argb);
    fill_rect(px, w, h, x0, y0 + rh - thick, rw, thick, col, 256, argb);
    fill_rect(px, w, h, x0, y0, thick, rh, col, 256, argb);
    fill_rect(px, w, h, x0 + rw - thick, y0, thick, rh, col, 256, argb);
}

static void draw_char(uint32_t *px, int w, int h, int x, int y, int s, char ch, uint32_t col, int argb) {
    int idx, ry, rx, sy, sx;
    uint32_t out_col = argb ? (0xFF000000u | (col & 0xFFFFFFu)) : col;
    if (ch < 0x20 || ch > 0x7E) {
        ch = '?';
    }
    idx = (int)ch - 0x20;
    for (ry = 0; ry < 8; ry++) {
        uint8_t bits = k_font8x8[idx][ry];
        if (!bits) continue;
        for (rx = 0; rx < 8; rx++) {
            if (!(bits & (0x80u >> rx))) continue;
            for (sy = 0; sy < s; sy++) {
                int py = y + ry * s + sy;
                if (py < 0 || py >= h) continue;
                for (sx = 0; sx < s; sx++) {
                    int pxx = x + rx * s + sx;
                    if (pxx < 0 || pxx >= w) continue;
                    px[(size_t)py * (size_t)w + (size_t)pxx] = out_col;
                }
            }
        }
    }
}

static void draw_text(uint32_t *px, int w, int h, int x, int y, int s, const char *txt, uint32_t col, int max_chars, int argb) {
    int i;
    if (!txt) return;
    for (i = 0; txt[i] != '\0' && (max_chars <= 0 || i < max_chars); i++) {
        draw_char(px, w, h, x + i * 8 * s, y, s, txt[i], col, argb);
    }
}

static void render_hud(uint32_t *px, int w, int h, int argb) {
    const uint32_t ground = 0x000000u;
    const uint32_t ink = 0xFFFFFFu;
    const uint32_t ink_muted = 0xB8B0B0u;
    const uint32_t metal_hi = 0x7B7373u;
    const uint32_t metal_light = 0x736B6Bu;
    const uint32_t metal_mid = 0x524A4Au;
    const uint32_t metal_dark = 0x292121u;
    const uint32_t accent = 0xDE5A00u;
    const uint32_t accent_hi = 0xBD846Bu;
    const uint32_t accent_dark = 0x4A1800u;
    int s;

    if (!px || w <= 0 || h <= 0) {
        return;
    }
    s = h / 240;
    if (s < 1) s = 1;

    {
        int i;
        int ty = 8 * s;
        for (i = 0; i < g_toast_count; i++) {
            char line1[48];
            char line2[48];
            int tlen = (int)strlen(g_toasts[i].title);
            int dlen = (int)strlen(g_toasts[i].desc);
            int l1len, l2len, chars;
            int tw, th, tx, max_chars;
            line2[0] = '\0';
            if (dlen > 36) {
                int split = -1, k;
                for (k = 36; k > 0; k--) {
                    if (g_toasts[i].desc[k] == ' ') {
                        split = k;
                        break;
                    }
                }
                if (split <= 0) {
                    split = 36;
                }
                if (split >= (int)sizeof(line1)) {
                    split = (int)sizeof(line1) - 1;
                }
                memcpy(line1, g_toasts[i].desc, (size_t)split);
                line1[split] = '\0';
                while (g_toasts[i].desc[split] == ' ') {
                    split++;
                }
                snprintf(line2, sizeof(line2), "%s", g_toasts[i].desc + split);
            } else {
                snprintf(line1, sizeof(line1), "%s", g_toasts[i].desc);
            }
            l1len = (int)strlen(line1);
            l2len = (int)strlen(line2);
            chars = tlen;
            if (l1len > chars) chars = l1len;
            if (l2len > chars) chars = l2len;
            if (chars < 22) chars = 22;
            if (chars > 36) chars = 36;
            tw = (chars * 8 + 12) * s;
            if (tw > w - 16 * s) {
                tw = w - 16 * s;
            }
            th = (line2[0] ? 38 : 28) * s;
            tx = w - tw - 8 * s;
            if (tx < 8 * s) {
                tx = 8 * s;
            }
            if (ty + th > h) {
                break;
            }
            max_chars = (tw - 12 * s) / (8 * s);
            if (max_chars < 1) max_chars = 1;
            fill_rect(px, w, h, tx, ty, tw, th, ground, 256, argb);
            stroke_rect(px, w, h, tx + s, ty + s, tw - 2 * s, th - 2 * s, s, metal_mid, argb);
            fill_rect(px, w, h, tx, ty, tw, s, metal_light, 256, argb);
            fill_rect(px, w, h, tx, ty + s, s, th - s, metal_hi, 256, argb);
            fill_rect(px, w, h, tx, ty + th - s, tw, s, metal_dark, 256, argb);
            fill_rect(px, w, h, tx + tw - s, ty, s, th, metal_dark, 256, argb);
            fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, 12 * s, accent, 256, argb);
            fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, s, accent_hi, 256, argb);
            fill_rect(px, w, h, tx + 2 * s, ty + 13 * s, tw - 4 * s, s, accent_dark, 256, argb);
            draw_text(px, w, h, tx + 6 * s, ty + 4 * s, s, g_toasts[i].title, ink, max_chars, argb);
            draw_text(px, w, h, tx + 6 * s, ty + 16 * s, s, line1, ink, max_chars, argb);
            if (line2[0]) {
                draw_text(px, w, h, tx + 6 * s, ty + 26 * s, s, line2, ink, max_chars, argb);
            }
            ty += th + 4 * s;
        }
    }

    if (Host_Config()->lan_netgraph != AC_NETGRAPH_OFF) {
        HostNetTelemetry nt;
        Host_NetGetTelemetry(&nt);
        if (nt.in_match) {
            static const char *const k_mode_lbl[5] = {
                "NONE", "ORIGINAL", "ORIG-FB", "ROLLBACK", "RB-FAST"
            };
            const uint32_t col_clean = 0x4CD964u;
            const uint32_t col_warn = 0xF5A623u;
            const uint32_t col_bad = 0xFF453Au;
            int mode_idx = (nt.mode >= 0 && nt.mode <= 4) ? (int)nt.mode : 0;
            int is_udp = (nt.mode == HOST_NET_ROLLBACK || nt.mode == HOST_NET_RB_FAST);
            int show_graph = (Host_Config()->lan_netgraph == AC_NETGRAPH_GRAPH);
            char line[64];
            char rtt_buf[8];
            char jit_buf[8];
            char tail[16];
            int line_len, pw, ph, px0, py0;
            uint32_t head_col = ink;

            if (nt.rtt_ms >= 0) {
                snprintf(rtt_buf, sizeof(rtt_buf), "%3d", nt.rtt_ms);
                snprintf(jit_buf, sizeof(jit_buf), "%-2d", nt.jitter_ms);
            } else {
                snprintf(rtt_buf, sizeof(rtt_buf), " --");
                snprintf(jit_buf, sizeof(jit_buf), "--");
            }
            if (is_udp) {
                if (nt.desyncs > 0) {
                    snprintf(tail, sizeof(tail), "DESYNC!");
                    head_col = col_bad;
                } else {
                    snprintf(tail, sizeof(tail), "D:%d%c", nt.input_delay, nt.delay_auto ? 'A' : 'F');
                    if (nt.loss_pct >= 5 || nt.stalls > 0) {
                        head_col = col_warn;
                    }
                }
                snprintf(line, sizeof(line), "%-8s %sms J:%s L:%2d%% RB:%dF %s",
                         k_mode_lbl[mode_idx], rtt_buf, jit_buf, nt.loss_pct, nt.last_rb_depth, tail);
            } else {
                snprintf(tail, sizeof(tail), "%s",
                         (nt.mode == HOST_NET_ORIGINAL_FALLBACK) ? "FALLBACK" : "LOCKSTEP");
                snprintf(line, sizeof(line), "%-8s %sms J:%s L:--  %s",
                         k_mode_lbl[mode_idx], rtt_buf, jit_buf, tail);
                if (nt.mode == HOST_NET_ORIGINAL_FALLBACK) {
                    head_col = col_warn;
                }
            }

            line_len = (int)strlen(line);
            if (line_len > 38) {
                line_len = 38;
                line[line_len] = '\0';
            }
            pw = (line_len * 8 + 8) * s;
            if (show_graph && pw < 268 * s) {
                pw = 268 * s;
            }
            if (pw > w - 8 * s) {
                pw = w - 8 * s;
            }
            ph = (show_graph ? 36 : 14) * s;
            px0 = (w - pw) / 2;
            py0 = h - ph - 4 * s;
            if (py0 < 0) py0 = 0;

            fill_rect(px, w, h, px0, py0, pw, ph, ground, 185, argb);
            stroke_rect(px, w, h, px0, py0, pw, ph, s, metal_mid, argb);
            draw_text(px, w, h, px0 + 4 * s, py0 + 3 * s, s, line, head_col, 38, argb);

            if (show_graph) {
                int gx = px0 + 4 * s;
                int gy = py0 + 13 * s;
                int gh = 20 * s;
                int gw = HOST_NETGRAPH_SAMPLES * 2 * s;
                int i;
                char summary[32];

                fill_rect(px, w, h, gx, gy, gw, gh, ground, 160, argb);
                fill_rect(px, w, h, gx, gy + gh - (gh * 50) / 200, gw, s, metal_hi, 70, argb);
                fill_rect(px, w, h, gx, gy + gh - (gh * 100) / 200, gw, s, metal_hi, 70, argb);

                for (i = 0; i < nt.sample_count; i++) {
                    const HostNetSample *smp = &nt.samples[i];
                    int slot = HOST_NETGRAPH_SAMPLES - nt.sample_count + i;
                    int bx = gx + slot * 2 * s;
                    int rtt = (int)smp->rtt_ms;
                    int bh;
                    uint32_t bcol = col_clean;

                    if (smp->flags & (HOST_NET_FLAG_STALL | HOST_NET_FLAG_DESYNC)) {
                        bcol = col_bad;
                    } else if (smp->rb_depth > 0 || (smp->flags & HOST_NET_FLAG_LOSS)) {
                        bcol = col_warn;
                    }
                    if (rtt > 200) rtt = 200;
                    bh = (rtt * gh) / 200;
                    if (bh < s) bh = s;
                    fill_rect(px, w, h, bx, gy + gh - bh, 2 * s - (s > 1 ? 1 : 0), bh, bcol, 230, argb);
                }

                if (is_udp) {
                    snprintf(summary, sizeof(summary), "RB:%u M:%dF S:%u",
                             nt.rollbacks, nt.max_rb_depth, nt.stalls);
                } else {
                    snprintf(summary, sizeof(summary), "TCP LOCKSTEP");
                }
                if (gx + gw + 6 * s + (int)strlen(summary) * 8 * s <= px0 + pw - 2 * s) {
                    draw_text(px, w, h, gx + gw + 6 * s, gy + 6 * s, s, summary, ink_muted, 16, argb);
                }
            }
        }
    }
}

void Host_OverlayComposite(uint32_t *px, int w, int h) {
    render_hud(px, w, h, 0);
}

void Host_OverlayRenderArgb(uint32_t *px, int w, int h) {
    render_hud(px, w, h, 1);
}

/* ---- Native-resolution full-screen SDL3 modal rendering ---- */

static void sdl_fill(SDL_Renderer *r, int x, int y, int w, int h, uint32_t rgb, float a) {
    SDL_FRect rc = { (float)x, (float)y, (float)w, (float)h };
    Uint8 alpha = (Uint8)(a >= 1.0f ? 255 : (a <= 0.0f ? 0 : (int)lroundf(a * 255.0f)));
    SDL_SetRenderDrawColor(r, (Uint8)((rgb >> 16) & 0xFFu), (Uint8)((rgb >> 8) & 0xFFu),
                           (Uint8)(rgb & 0xFFu), alpha);
    SDL_RenderFillRect(r, &rc);
}

static void sdl_stroke(SDL_Renderer *r, int x, int y, int w, int h, int t, uint32_t rgb, float a) {
    sdl_fill(r, x, y, w, t, rgb, a);
    sdl_fill(r, x, y + h - t, w, t, rgb, a);
    sdl_fill(r, x, y, t, h, rgb, a);
    sdl_fill(r, x + w - t, y, t, h, rgb, a);
}

void Host_OverlayDrawTextSdl(SDL_Renderer *renderer, int x, int y, int s, const char *txt, uint32_t rgb, float alpha) {
    int i, ry, rx;
    Uint8 a;
    if (!renderer || !txt || s < 1) {
        return;
    }
    a = (Uint8)(alpha >= 1.0f ? 255 : (alpha <= 0.0f ? 0 : (int)lroundf(alpha * 255.0f)));
    SDL_SetRenderDrawColor(renderer, (Uint8)((rgb >> 16) & 0xFFu), (Uint8)((rgb >> 8) & 0xFFu),
                           (Uint8)(rgb & 0xFFu), a);
    for (i = 0; txt[i] != '\0'; i++) {
        char ch = txt[i];
        const uint8_t *glyph;
        if (ch < 0x20 || ch > 0x7E) ch = '?';
        glyph = k_font8x8[(int)ch - 0x20];
        for (ry = 0; ry < 8; ry++) {
            uint8_t bits = glyph[ry];
            if (!bits) continue;
            rx = 0;
            while (rx < 8) {
                int run_start, run_len;
                while (rx < 8 && !(bits & (0x80u >> rx))) rx++;
                if (rx >= 8) break;
                run_start = rx;
                while (rx < 8 && (bits & (0x80u >> rx))) rx++;
                run_len = rx - run_start;
                {
                    SDL_FRect rc = {
                        (float)(x + (i * 8 + run_start) * s),
                        (float)(y + ry * s),
                        (float)(run_len * s),
                        (float)s
                    };
                    SDL_RenderFillRect(renderer, &rc);
                }
            }
        }
    }
}

static void format_touch_row(TouchMenuRowId id, char *label_out, size_t label_sz, char *val_out, size_t val_sz) {
    AcConfig *c = Host_Config();
    val_out[0] = '\0';
    switch (id) {
    case ROW_RESUME:
        snprintf(label_out, label_sz, "RESUME");
        break;
    case ROW_TOUCH_CONTROLS:
        snprintf(label_out, label_sz, "TOUCH CONTROLS");
        snprintf(val_out, val_sz, "%s",
                 c->touch_controls == AC_TOUCH_ON ? "ON" :
                 (c->touch_controls == AC_TOUCH_OFF ? "OFF" : "AUTO"));
        break;
    case ROW_TOUCH_LOOK:
        snprintf(label_out, label_sz, "TOUCH LOOK");
        snprintf(val_out, val_sz, "%s", c->touch_look ? "ON" : "OFF");
        break;
    case ROW_TOUCH_HAPTICS:
        snprintf(label_out, label_sz, "TOUCH HAPTICS");
        snprintf(val_out, val_sz, "%s", c->touch_haptics ? "ON" : "OFF");
        break;
    case ROW_EDIT_LAYOUT:
        snprintf(label_out, label_sz, "EDIT TOUCH LAYOUT");
        break;
    case ROW_RESET_LAYOUT:
        snprintf(label_out, label_sz, "RESET LAYOUT");
        break;
    case ROW_INSTALL_LOCALE:
        snprintf(label_out, label_sz, "INSTALL LOCALE PACK");
        break;
    case ROW_DISCONNECT_LAN:
        snprintf(label_out, label_sz, "DISCONNECT LAN");
        break;
    case ROW_EXIT_GAME:
        snprintf(label_out, label_sz, "EXIT GAME");
        break;
    }
}

void Host_OverlayRenderSdl(SDL_Renderer *renderer) {
    const uint32_t ground = 0x000000u;
    const uint32_t ink = 0xFFFFFFu;
    const uint32_t ink_muted = 0xB8B0B0u;
    const uint32_t metal_hi = 0x7B7373u;
    const uint32_t metal_light = 0x736B6Bu;
    const uint32_t metal_mid = 0x524A4Au;
    const uint32_t metal_dark = 0x292121u;
    const uint32_t accent = 0xDE5A00u;
    const uint32_t accent_hi = 0xBD846Bu;
    const uint32_t accent_dark = 0x4A1800u;
    int rw = 0, rh = 0;

    if (!renderer || !g_exit_open) {
        return;
    }
    SDL_GetRenderOutputSize(renderer, &rw, &rh);
    if (rw <= 0 || rh <= 0) {
        return;
    }
    Host_OverlaySetViewport(rw, rh);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    sdl_fill(renderer, 0, 0, rw, rh, ground, 0.58f);

    if (is_touch_menu_active()) {
        TouchPanelGeom g;
        const char *title = g_exit_lan_mode ? "LAN VS PAUSED" : "PAUSED";
        int title_w, ts, i;
        compute_touch_panel(&g);
        ts = g.s;
        while (ts > 1 && 18 * 8 * ts > g.row_w - 8) {
            ts--;
        }

        sdl_fill(renderer, g.px0, g.py0, g.pw, g.ph, ground, 0.96f);
        sdl_fill(renderer, g.px0, g.py0, g.pw, 2 * g.s, metal_light, 1.0f);
        sdl_fill(renderer, g.px0, g.py0 + 2 * g.s, 2 * g.s, g.ph - 2 * g.s, metal_hi, 1.0f);
        sdl_fill(renderer, g.px0, g.py0 + g.ph - 2 * g.s, g.pw, 2 * g.s, metal_dark, 1.0f);
        sdl_fill(renderer, g.px0 + g.pw - 2 * g.s, g.py0, 2 * g.s, g.ph, metal_dark, 1.0f);
        sdl_stroke(renderer, g.px0 + 2 * g.s, g.py0 + 2 * g.s, g.pw - 4 * g.s, g.ph - 4 * g.s, g.s, metal_mid, 1.0f);

        title_w = (int)strlen(title) * 8 * ts;
        Host_OverlayDrawTextSdl(renderer, g.px0 + (g.pw - title_w) / 2,
                                g.py0 + (g.header_h - 8 * ts) / 2 + g.s, ts, title, ink, 1.0f);
        sdl_fill(renderer, g.row_x, g.py0 + g.header_h - 2 * g.s, g.row_w, g.s, metal_mid, 1.0f);

        for (i = 0; i < g.count; i++) {
            char lbl[32], val[24];
            int ry = g.py0 + g.header_h + i * g.row_h;
            int sel = (i == g_exit_choice);
            int ty = ry + (g.row_h - 8 * ts) / 2;
            format_touch_row(g.rows[i], lbl, sizeof(lbl), val, sizeof(val));

            if (sel) {
                sdl_fill(renderer, g.row_x, ry + 1, g.row_w, g.row_h - 2, accent, 1.0f);
                sdl_fill(renderer, g.row_x, ry + 1, g.row_w, g.s, accent_hi, 1.0f);
                sdl_fill(renderer, g.row_x, ry + g.row_h - 1 - g.s, g.row_w, g.s, accent_dark, 1.0f);
                Host_OverlayDrawTextSdl(renderer, g.row_x + 5 * g.s, ty, ts, lbl, ink, 1.0f);
            } else {
                sdl_fill(renderer, g.row_x, ry + g.row_h - 1, g.row_w, 1, metal_dark, 0.85f);
                Host_OverlayDrawTextSdl(renderer, g.row_x + 5 * g.s, ty, ts, lbl, ink_muted, 1.0f);
            }

            if (val[0]) {
                char disp[32];
                int vw;
                snprintf(disp, sizeof(disp), "< %s >", val);
                vw = (int)strlen(disp) * 8 * ts;
                if (vw > g.val_w) {
                    snprintf(disp, sizeof(disp), "%s", val);
                    vw = (int)strlen(disp) * 8 * ts;
                }
                Host_OverlayDrawTextSdl(renderer, g.val_x + g.val_w - vw - 4 * g.s,
                                        ty, ts, disp, sel ? ink : ink_muted, 1.0f);
            }
        }
    } else if (g_exit_lan_mode) {
        static const char *const k_prompt = "LAN VS Session";
        static const char *const k_btns[3] = { "RESUME", "DISCONNECT", "EXIT GAME" };
        int s, px0, py0, pw, ph, i, prompt_w;
        compute_desktop_panel(&s, &px0, &py0, &pw, &ph);
        prompt_w = (int)strlen(k_prompt) * 8 * s;

        sdl_fill(renderer, px0, py0, pw, ph, ground, 1.0f);
        sdl_fill(renderer, px0, py0, pw, 2 * s, metal_light, 1.0f);
        sdl_fill(renderer, px0, py0 + 2 * s, 2 * s, ph - 2 * s, metal_hi, 1.0f);
        sdl_fill(renderer, px0, py0 + ph - 2 * s, pw, 2 * s, metal_dark, 1.0f);
        sdl_fill(renderer, px0 + pw - 2 * s, py0, 2 * s, ph, metal_dark, 1.0f);
        sdl_stroke(renderer, px0 + 2 * s, py0 + 2 * s, pw - 4 * s, ph - 4 * s, s, metal_mid, 1.0f);
        Host_OverlayDrawTextSdl(renderer, px0 + (pw - prompt_w) / 2, py0 + 8 * s, s, k_prompt, ink, 1.0f);

        for (i = 0; i < 3; i++) {
            int bx = px0 + 10 * s;
            int by = py0 + (22 + i * 20) * s;
            int bw = pw - 20 * s;
            int bh = 16 * s;
            int sel = (i == g_exit_choice);
            int lw = (int)strlen(k_btns[i]) * 8 * s;
            sdl_stroke(renderer, bx, by, bw, bh, s, metal_mid, 1.0f);
            if (sel) {
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, bh - 2 * s, accent, 1.0f);
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, s, accent_hi, 1.0f);
                sdl_fill(renderer, bx + s, by + bh - 2 * s, bw - 2 * s, s, accent_dark, 1.0f);
                Host_OverlayDrawTextSdl(renderer, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink, 1.0f);
            } else {
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, bh - 2 * s, ground, 1.0f);
                Host_OverlayDrawTextSdl(renderer, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink_muted, 1.0f);
            }
        }
    } else {
        static const char *const k_prompt = "Exit the Game?";
        static const char *const k_btns[2] = { "YES", "NO" };
        int s, px0, py0, pw, ph, i, prompt_w;
        compute_desktop_panel(&s, &px0, &py0, &pw, &ph);
        prompt_w = (int)strlen(k_prompt) * 8 * s;

        sdl_fill(renderer, px0, py0, pw, ph, ground, 1.0f);
        sdl_fill(renderer, px0, py0, pw, 2 * s, metal_light, 1.0f);
        sdl_fill(renderer, px0, py0 + 2 * s, 2 * s, ph - 2 * s, metal_hi, 1.0f);
        sdl_fill(renderer, px0, py0 + ph - 2 * s, pw, 2 * s, metal_dark, 1.0f);
        sdl_fill(renderer, px0 + pw - 2 * s, py0, 2 * s, ph, metal_dark, 1.0f);
        sdl_stroke(renderer, px0 + 2 * s, py0 + 2 * s, pw - 4 * s, ph - 4 * s, s, metal_mid, 1.0f);
        Host_OverlayDrawTextSdl(renderer, px0 + (pw - prompt_w) / 2, py0 + 8 * s, s, k_prompt, ink, 1.0f);

        for (i = 0; i < 2; i++) {
            int bx = px0 + (i == 0 ? 7 : 75) * s;
            int by = py0 + 23 * s;
            int bw = 62 * s;
            int bh = 18 * s;
            int sel = (i == g_exit_choice);
            int lw = (int)strlen(k_btns[i]) * 8 * s;
            sdl_stroke(renderer, bx, by, bw, bh, s, metal_mid, 1.0f);
            if (sel) {
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, bh - 2 * s, accent, 1.0f);
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, s, accent_hi, 1.0f);
                sdl_fill(renderer, bx + s, by + bh - 2 * s, bw - 2 * s, s, accent_dark, 1.0f);
                Host_OverlayDrawTextSdl(renderer, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink, 1.0f);
            } else {
                sdl_fill(renderer, bx + s, by + s, bw - 2 * s, bh - 2 * s, ground, 1.0f);
                Host_OverlayDrawTextSdl(renderer, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink_muted, 1.0f);
            }
        }
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
