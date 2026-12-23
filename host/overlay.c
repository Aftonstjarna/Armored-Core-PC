#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/psxgpu_hd.h"
#include "host/achievements.h"
#include "host/config.h"
#include "host/host.h"
#include "host/music.h"
#include "host/overlay.h"
#include "host/sio_lan.h"

#define OVL_TAB_COUNT 7
#define OVL_TOAST_VBLANKS 240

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

static const char *const k_tab_short[OVL_TAB_COUNT] = {
    "SYS", "DISP", "CTRL", "LINK", "AUD", "CHT", "ACH"
};
static const char *const k_tab_titles[OVL_TAB_COUNT] = {
    "System", "Display", "Controls", "Link VS", "Audio", "Cheats", "Achievements"
};
static const int k_scales[6] = { 1, 2, 3, 4, 6, 8 };
static const char *const k_filter_names[3] = { "Nearest", "Pixel Art", "Linear" };
static const char *const k_scanline_names[4] = { "Off", "Light", "Medium", "Strong" };
static const char *const k_fps_names[5] = { "Original", "30 FPS", "60 FPS", "120 FPS", "Unlocked" };
static const char *const k_cam_names[5] = { "100%", "125%", "150%", "175%", "200%" };
static const char *const k_ip_chars = "0123456789.";

static int g_open;
static int g_tab;
static int g_row;
static int g_scroll;
static int g_dirty;
static int g_edit_mode; /* 0 = none, 1 = host IP, 2 = TCP port */
static char g_edit_buf[64];

static char g_toast_title[48];
static char g_toast_desc[64];
static int g_toast_timer;

static int tab_row_count(int tab) {
    switch (tab) {
    case 0: return 4;  /* Resume, Portable Mode, Save Settings, Quit Game */
    case 1: return 17; /* Renderer, Resolution, Filtering..PGXP Geometry, PGXP Textures, PGXP Z-Buffer..Frame Rate..Chase Camera */
    case 2: return 4;  /* Deadzone, Curve, Preset Analog, Preset Original */
    case 3: return 7;  /* Local IP, TCP Port, Host IP, Host, Join, Disconnect, Status */
    case 4: return 6;  /* Master Vol, Custom Music, Music Vol, Shuffle, Loop, Music Folder */
    case 5: return Host_SioIsEnabled() ? 1 : 9;
    case 6: {
        int n = Host_AchCount();
        return n > 0 ? n : 1;
    }
    default: return 1;
    }
}

void Host_OverlayOpen(int tab) {
    if (tab < 0) tab = 0;
    if (tab >= OVL_TAB_COUNT) tab = OVL_TAB_COUNT - 1;
    g_open = 1;
    g_tab = tab;
    g_row = 0;
    g_scroll = 0;
    g_edit_mode = 0;
}

void Host_OverlaySaveIfDirty(void) {
    if (g_dirty) {
        Host_ConfigSave();
        g_dirty = 0;
    }
}

void Host_OverlayClose(void) {
    Host_OverlaySaveIfDirty();
    g_edit_mode = 0;
    g_open = 0;
}

void Host_OverlayToggle(void) {
    if (g_open) {
        Host_OverlayClose();
    } else {
        Host_OverlayOpen(g_tab);
    }
}

int Host_OverlayIsOpen(void) {
    return g_open;
}

int Host_OverlayIsVisible(void) {
    return g_open || (g_toast_timer > 0 && (g_toast_title[0] || g_toast_desc[0]));
}

int Host_OverlayIsEditing(void) {
    return g_open && g_edit_mode != 0;
}

void Host_OverlayToast(const char *title, const char *desc) {
    snprintf(g_toast_title, sizeof(g_toast_title), "%s", title ? title : "");
    snprintf(g_toast_desc, sizeof(g_toast_desc), "%s", desc ? desc : "");
    g_toast_timer = OVL_TOAST_VBLANKS;
}

void Host_OverlayTick(void) {
    if (g_toast_timer > 0) {
        g_toast_timer--;
    }
}

static void switch_tab(int delta) {
    g_edit_mode = 0;
    g_tab = (g_tab + delta + OVL_TAB_COUNT) % OVL_TAB_COUNT;
    g_row = 0;
    g_scroll = 0;
}

static void move_row(int delta) {
    int count = tab_row_count(g_tab);
    if (count <= 0) {
        g_row = 0;
        return;
    }
    g_row = (g_row + delta + count) % count;
}

static void adjust_scale(int delta) {
    AcConfig *c = Host_Config();
    int i, idx = 0;
    for (i = 0; i < 6; i++) {
        if (k_scales[i] == c->scale) {
            idx = i;
            break;
        }
    }
    idx = (idx + delta + 6) % 6;
    c->scale = k_scales[idx];
    g_dirty = 1;
    Host_ConfigApply();
}

static void commit_edit(void) {
    AcConfig *c = Host_Config();
    if (g_edit_mode == 1) {
        if (g_edit_buf[0]) {
            snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "%s", g_edit_buf);
            g_dirty = 1;
        }
    } else if (g_edit_mode == 2) {
        int p = atoi(g_edit_buf);
        if (p > 0 && p <= 65535) {
            c->lan_port = p;
            g_dirty = 1;
        }
    }
    g_edit_mode = 0;
}

static void begin_edit(int mode) {
    AcConfig *c = Host_Config();
    g_edit_mode = mode;
    if (mode == 1) {
        snprintf(g_edit_buf, sizeof(g_edit_buf), "%s", c->lan_host_ip);
    } else if (mode == 2) {
        snprintf(g_edit_buf, sizeof(g_edit_buf), "%d", c->lan_port);
    }
}

static void adjust_row(int delta) {
    AcConfig *c = Host_Config();
    if (g_tab == 0 && g_row == 1) {
        Host_SetPortable(!Host_IsPortable());
        g_dirty = 0;
        Host_OverlayToast("Portable Mode", Host_IsPortable() ? "Enabled" : "Disabled");
        return;
    }
    if (g_tab == 1) {
        switch (g_row) {
        case 0: c->gpu_renderer = !c->gpu_renderer; break;
        case 1: adjust_scale(delta); return;
        case 2: c->scale_filter = (c->scale_filter + delta + 3) % 3; break;
        case 3: c->wide = !c->wide; break;
        case 4: c->pgxp = !c->pgxp; break;
        case 5: c->pgxp_tex = !c->pgxp_tex; break;
        case 6: c->pgxp_zbuf = !c->pgxp_zbuf; break;
        case 7:
            c->sharpen += delta * 10;
            if (c->sharpen < 0) c->sharpen = 0;
            if (c->sharpen > 100) c->sharpen = 100;
            break;
        case 8: c->scanlines = (c->scanlines + delta + 4) % 4; break;
        case 9: c->framerate = (c->framerate + delta + 5) % 5; break;
        case 10: c->fullscreen = !c->fullscreen; break;
        case 11: c->vsync = !c->vsync; break;
        case 12: c->skip_startup_fmvs = !c->skip_startup_fmvs; break;
        case 13: c->skip_startup_all = !c->skip_startup_all; break;
        case 14: c->skip_fmvs = !c->skip_fmvs; break;
        case 15: c->custom_cutscenes = !c->custom_cutscenes; break;
        case 16: c->camera_step = (c->camera_step + delta + 5) % 5; break;
        default: return;
        }
        g_dirty = 1;
        Host_ConfigApply();
    } else if (g_tab == 2) {
        if (g_row == 0) {
            c->deadzone_pct += delta * 5;
            if (c->deadzone_pct < 0) c->deadzone_pct = 0;
            if (c->deadzone_pct > 50) c->deadzone_pct = 50;
            g_dirty = 1;
            Host_ConfigApply();
        } else if (g_row == 1) {
            c->analog_curve = !c->analog_curve;
            g_dirty = 1;
            Host_ConfigApply();
        }
    } else if (g_tab == 3 && g_row == 1) {
        int p = c->lan_port + delta;
        if (p < 1) p = 1;
        if (p > 65535) p = 65535;
        c->lan_port = p;
        g_dirty = 1;
    } else if (g_tab == 4) {
        switch (g_row) {
        case 0:
            c->master_volume += delta * 5;
            if (c->master_volume < 0) c->master_volume = 0;
            if (c->master_volume > 100) c->master_volume = 100;
            break;
        case 1: c->custom_music = !c->custom_music; break;
        case 2:
            c->music_volume += delta * 5;
            if (c->music_volume < 0) c->music_volume = 0;
            if (c->music_volume > 100) c->music_volume = 100;
            break;
        case 3: c->music_shuffle = !c->music_shuffle; break;
        case 4: c->music_loop = !c->music_loop; break;
        default: return;
        }
        g_dirty = 1;
        Host_ConfigApply();
    } else if (g_tab == 5 && !Host_SioIsEnabled()) {
        if (g_row == 0) {
            c->cheats_enabled = !c->cheats_enabled;
        } else {
            unsigned int bit = 1u << (unsigned int)(g_row - 1);
            c->cheat_flags ^= bit;
        }
        g_dirty = 1;
    }
}

static void activate_row(void) {
    AcConfig *c = Host_Config();
    if (g_tab == 0) {
        if (g_row == 0) {
            Host_OverlayClose();
        } else if (g_row == 1) {
            Host_SetPortable(!Host_IsPortable());
            g_dirty = 0;
            Host_OverlayToast("Portable Mode", Host_IsPortable() ? "Enabled" : "Disabled");
        } else if (g_row == 2) {
            Host_ConfigSave();
            g_dirty = 0;
            Host_OverlayToast("Settings Saved", "Saved to settings.ini");
        } else if (g_row == 3) {
            if (g_dirty) {
                Host_ConfigSave();
                g_dirty = 0;
            }
            Host_Quit("quit from overlay");
        }
    } else if (g_tab == 1) {
        adjust_row(1);
    } else if (g_tab == 2) {
        if (g_row == 2) {
            Ac1_ApplyControlPreset(1);
            Host_OverlayToast("Preset Applied", "Analog (L1 Boost)");
        } else if (g_row == 3) {
            Ac1_ApplyControlPreset(0);
            Host_OverlayToast("Preset Applied", "Original PS1");
        } else {
            adjust_row(1);
        }
    } else if (g_tab == 3) {
        if (g_row == 1) {
            begin_edit(2);
        } else if (g_row == 2) {
            begin_edit(1);
        } else if (g_row == 3) {
            Host_ConfigSave();
            g_dirty = 0;
            if (Host_SioConfigureHost(c->lan_port) == 0) {
                Host_OverlayToast("Link VS", "Hosting on LAN");
            } else {
                Host_OverlayToast("Link VS Error", "Could not bind port");
            }
        } else if (g_row == 4) {
            char addr[96];
            Host_ConfigSave();
            g_dirty = 0;
            snprintf(addr, sizeof(addr), "%s:%d", c->lan_host_ip, c->lan_port);
            if (Host_SioConfigureJoin(addr) == 0) {
                Host_OverlayToast("Link VS", "Connecting to host");
            } else {
                Host_OverlayToast("Link VS Error", "Invalid host address");
            }
        } else if (g_row == 5) {
            Host_SioShutdown();
            Host_OverlayToast("Link VS", "Disconnected");
        }
    } else if (g_tab == 4 || g_tab == 5) {
        adjust_row(1);
    }
}

static void edit_cycle_char(int delta) {
    size_t len = strlen(g_edit_buf);
    const char *chars = (g_edit_mode == 1) ? k_ip_chars : "0123456789";
    int nchars = (int)strlen(chars);
    int idx = 0;
    const char *p;

    if (len == 0) {
        g_edit_buf[0] = '0';
        g_edit_buf[1] = '\0';
        return;
    }
    p = strchr(chars, g_edit_buf[len - 1]);
    if (p) {
        idx = (int)(p - chars);
    }
    idx = (idx + delta + nchars) % nchars;
    g_edit_buf[len - 1] = chars[idx];
}

static void edit_append_char(char ch) {
    size_t len = strlen(g_edit_buf);
    size_t max_len = (g_edit_mode == 1) ? 45u : 5u;
    if (len >= max_len) {
        return;
    }
    if (g_edit_mode == 1 && !((ch >= '0' && ch <= '9') || ch == '.')) {
        return;
    }
    if (g_edit_mode == 2 && !(ch >= '0' && ch <= '9')) {
        return;
    }
    g_edit_buf[len] = ch;
    g_edit_buf[len + 1] = '\0';
}

static void edit_backspace(void) {
    size_t len = strlen(g_edit_buf);
    if (len > 0) {
        g_edit_buf[len - 1] = '\0';
    }
}

int Host_OverlayHandleEvent(const SDL_Event *ev) {
    if (!g_open || !ev) {
        return 0;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode sc = ev->key.scancode;
        if (g_edit_mode) {
            if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                commit_edit();
            } else if (sc == SDL_SCANCODE_ESCAPE) {
                g_edit_mode = 0;
            } else if (sc == SDL_SCANCODE_BACKSPACE) {
                edit_backspace();
            } else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) {
                edit_append_char((char)('1' + (sc - SDL_SCANCODE_1)));
            } else if (sc == SDL_SCANCODE_0 || sc == SDL_SCANCODE_KP_0) {
                edit_append_char('0');
            } else if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) {
                edit_append_char((char)('1' + (sc - SDL_SCANCODE_KP_1)));
            } else if (sc == SDL_SCANCODE_PERIOD || sc == SDL_SCANCODE_KP_PERIOD) {
                edit_append_char('.');
            } else if (sc == SDL_SCANCODE_UP) {
                edit_cycle_char(1);
            } else if (sc == SDL_SCANCODE_DOWN) {
                edit_cycle_char(-1);
            } else if (sc == SDL_SCANCODE_RIGHT) {
                edit_append_char('0');
            }
            return 1;
        }
        if (sc == SDL_SCANCODE_ESCAPE) {
            Host_OverlayClose();
        } else if (sc == SDL_SCANCODE_TAB) {
            switch_tab((ev->key.mod & SDL_KMOD_SHIFT) ? -1 : 1);
        } else if (sc == SDL_SCANCODE_Q || sc == SDL_SCANCODE_PAGEUP) {
            switch_tab(-1);
        } else if (sc == SDL_SCANCODE_E || sc == SDL_SCANCODE_PAGEDOWN) {
            switch_tab(1);
        } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) {
            move_row(-1);
        } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) {
            move_row(1);
        } else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
            adjust_row(-1);
        } else if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) {
            adjust_row(1);
        } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE) {
            activate_row();
        } else if (sc == SDL_SCANCODE_BACKSPACE) {
            Host_OverlayClose();
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        SDL_GamepadButton btn = (SDL_GamepadButton)ev->gbutton.button;
        if (g_edit_mode) {
            if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) edit_cycle_char(1);
            else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) edit_cycle_char(-1);
            else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) edit_append_char('0');
            else if (btn == SDL_GAMEPAD_BUTTON_WEST || btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) edit_backspace();
            else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START) commit_edit();
            else if (btn == SDL_GAMEPAD_BUTTON_EAST) g_edit_mode = 0;
            return 1;
        }
        if (btn == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) switch_tab(-1);
        else if (btn == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) switch_tab(1);
        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) move_row(-1);
        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) move_row(1);
        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) adjust_row(-1);
        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) adjust_row(1);
        else if (btn == SDL_GAMEPAD_BUTTON_SOUTH) activate_row();
        else if (btn == SDL_GAMEPAD_BUTTON_EAST) Host_OverlayClose();
        return 1;
    }
    return 1;
}

/* ---- Software XRGB8888 rendering helpers ---- */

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

static void get_row_text(int tab, int row, char *label, size_t lsz, char *val, size_t vsz) {
    AcConfig *c = Host_Config();
    label[0] = '\0';
    val[0] = '\0';
    switch (tab) {
    case 0:
        if (row == 0) { snprintf(label, lsz, "Resume"); snprintf(val, vsz, ""); }
        else if (row == 1) { snprintf(label, lsz, "Portable Mode"); snprintf(val, vsz, Host_IsPortable() ? "On" : "Off"); }
        else if (row == 2) { snprintf(label, lsz, "Save Settings"); snprintf(val, vsz, g_dirty ? "*" : ""); }
        else { snprintf(label, lsz, "Quit Game"); snprintf(val, vsz, ""); }
        break;
    case 1:
        switch (row) {
        case 0:
            snprintf(label, lsz, "Renderer");
            snprintf(val, vsz, "%s", PsxHd_Gpu() ? "Vulkan" : (c->gpu_renderer ? "Soft (N/A)" : "Software"));
            break;
        case 1: snprintf(label, lsz, "Resolution"); snprintf(val, vsz, "%dx", c->scale); break;
        case 2: snprintf(label, lsz, "Filtering"); snprintf(val, vsz, "%s", k_filter_names[(c->scale_filter >= 0 && c->scale_filter < 3) ? c->scale_filter : 0]); break;
        case 3: snprintf(label, lsz, "Aspect Ratio"); snprintf(val, vsz, c->wide ? "16:9" : "4:3"); break;
        case 4: snprintf(label, lsz, "PGXP Geometry"); snprintf(val, vsz, c->pgxp ? "On" : "Off"); break;
        case 5: snprintf(label, lsz, "PGXP Textures"); snprintf(val, vsz, c->pgxp_tex ? "On" : "Off"); break;
        case 6: snprintf(label, lsz, "PGXP Z-Buffer"); snprintf(val, vsz, c->pgxp_zbuf ? "On" : "Off"); break;
        case 7: snprintf(label, lsz, "Sharpening"); snprintf(val, vsz, "%d%%", c->sharpen); break;
        case 8: snprintf(label, lsz, "Scanlines"); snprintf(val, vsz, "%s", k_scanline_names[c->scanlines & 3]); break;
        case 9: snprintf(label, lsz, "Frame Rate"); snprintf(val, vsz, "%s", k_fps_names[(c->framerate >= 0 && c->framerate < 5) ? c->framerate : 2]); break;
        case 10: snprintf(label, lsz, "Fullscreen"); snprintf(val, vsz, c->fullscreen ? "On" : "Off"); break;
        case 11: snprintf(label, lsz, "VSync"); snprintf(val, vsz, c->vsync ? "On" : "Off"); break;
        case 12: snprintf(label, lsz, "Skip Startup FMVs"); snprintf(val, vsz, c->skip_startup_fmvs ? "On" : "Off"); break;
        case 13: snprintf(label, lsz, "Skip Startup All"); snprintf(val, vsz, c->skip_startup_all ? "On" : "Off"); break;
        case 14: snprintf(label, lsz, "Skip All FMVs"); snprintf(val, vsz, c->skip_fmvs ? "On" : "Off"); break;
        case 15: snprintf(label, lsz, "Custom Cutscenes"); snprintf(val, vsz, c->custom_cutscenes ? "On" : "Off"); break;
        case 16: snprintf(label, lsz, "Chase Camera"); snprintf(val, vsz, "%s", k_cam_names[c->camera_step % 5]); break;
        }
        break;
    case 2:
        switch (row) {
        case 0: snprintf(label, lsz, "Stick Deadzone"); snprintf(val, vsz, "%d%%", c->deadzone_pct); break;
        case 1: snprintf(label, lsz, "Analog Curve"); snprintf(val, vsz, c->analog_curve ? "Blended" : "Linear"); break;
        case 2: snprintf(label, lsz, "Preset: Analog"); snprintf(val, vsz, "L1 Boost"); break;
        case 3: snprintf(label, lsz, "Preset: Original"); snprintf(val, vsz, "PS1"); break;
        }
        break;
    case 3:
        switch (row) {
        case 0:
            snprintf(label, lsz, "Local IP");
            Host_SioGetLocalIp(val, vsz);
            break;
        case 1:
            snprintf(label, lsz, "TCP Port");
            if (g_edit_mode == 2) snprintf(val, vsz, "[%s_]", g_edit_buf);
            else snprintf(val, vsz, "%d", c->lan_port);
            break;
        case 2:
            snprintf(label, lsz, "Host IP");
            if (g_edit_mode == 1) snprintf(val, vsz, "[%s_]", g_edit_buf);
            else snprintf(val, vsz, "%s", c->lan_host_ip);
            break;
        case 3: snprintf(label, lsz, "Host (Serve)"); snprintf(val, vsz, ""); break;
        case 4: snprintf(label, lsz, "Join (Connect)"); snprintf(val, vsz, ""); break;
        case 5: snprintf(label, lsz, "Disconnect"); snprintf(val, vsz, ""); break;
        case 6:
            snprintf(label, lsz, "Status");
            Host_SioGetStatus(val, vsz);
            break;
        }
        break;
    case 4:
        switch (row) {
        case 0: snprintf(label, lsz, "Master Volume"); snprintf(val, vsz, "%d%%", c->master_volume); break;
        case 1: snprintf(label, lsz, "Custom Music"); snprintf(val, vsz, c->custom_music ? "On" : "Off"); break;
        case 2: snprintf(label, lsz, "Music Volume"); snprintf(val, vsz, "%d%%", c->music_volume); break;
        case 3: snprintf(label, lsz, "Shuffle"); snprintf(val, vsz, c->music_shuffle ? "On" : "Off"); break;
        case 4: snprintf(label, lsz, "Loop"); snprintf(val, vsz, c->music_loop ? "On" : "Off"); break;
        case 5: {
            snprintf(label, lsz, "Music Folder");
            if (!c->music_dir[0]) {
                snprintf(val, vsz, "%s", Host_MusicIsCompanion() ? "music/" : "Default");
            } else {
                const char *end = c->music_dir + strlen(c->music_dir);
                const char *p;
                while (end > c->music_dir && (end[-1] == '/' || end[-1] == '\\')) {
                    end--;
                }
                p = end;
                while (p > c->music_dir && p[-1] != '/' && p[-1] != '\\') {
                    p--;
                }
                snprintf(val, vsz, "%.*s", (int)(end - p), p);
            }
            break;
        }
        }
        break;
    case 5:
        if (Host_SioIsEnabled()) {
            snprintf(label, lsz, "Disabled in LAN VS");
            snprintf(val, vsz, "");
        } else {
            static const char *const k_cheats[8] = {
                "Max Credits", "Infinite AP", "Infinite Energy", "Infinite Ammo",
                "Unlock All Parts", "Human Plus", "Unlimited Time", "Weak Enemies",
            };
            if (row == 0) {
                snprintf(label, lsz, "Enable Cheats");
                snprintf(val, vsz, c->cheats_enabled ? "On" : "Off");
            } else {
                unsigned int bit = 1u << (unsigned int)(row - 1);
                snprintf(label, lsz, "%s", k_cheats[row - 1]);
                snprintf(val, vsz, (c->cheat_flags & bit) ? "On" : "Off");
            }
        }
        break;
    case 6: {
        int n = Host_AchCount();
        if (n <= 0) {
            snprintf(label, lsz, "No achievements loaded");
            snprintf(val, vsz, "");
        } else {
            const char *t = NULL, *d = NULL;
            int unlocked = 0;
            Host_AchInfo(row, &t, &d, &unlocked);
            snprintf(label, lsz, "%s", t ? t : "");
            snprintf(val, vsz, unlocked ? "Unlocked" : "Locked");
        }
        break;
    }
    }
}

static void render_overlay(uint32_t *px, int w, int h, int argb) {
    int s;
    const uint32_t col_bg = 0x0B0E14u;
    const uint32_t col_panel = 0x141923u;
    const uint32_t col_border = 0x4A5568u;
    const uint32_t col_amber = 0xE08A1Eu;
    const uint32_t col_text = 0xF0F4F8u;
    const uint32_t col_muted = 0x9AA5B1u;

    if (!px || w <= 0 || h <= 0) {
        return;
    }
    s = h / 240;
    if (s < 1) s = 1;

    if (g_open) {
        int pw = 304 * s;
        int ph = 216 * s;
        int px0, py0;
        int tab_w, i;
        int list_y, row_h, vis_rows, count;

        if (pw > w - 8 * s) pw = w - 8 * s;
        if (ph > h - 8 * s) ph = h - 8 * s;
        px0 = (w - pw) / 2;
        py0 = (h - ph) / 2;

        fill_rect(px, w, h, 0, 0, w, h, col_bg, 200, argb);
        fill_rect(px, w, h, px0, py0, pw, ph, col_panel, 245, argb);
        stroke_rect(px, w, h, px0, py0, pw, ph, s, col_border, argb);

        /* Tab bar */
        tab_w = pw / OVL_TAB_COUNT;
        for (i = 0; i < OVL_TAB_COUNT; i++) {
            int tx = px0 + i * tab_w;
            int active = (i == g_tab);
            int tw = (i == OVL_TAB_COUNT - 1) ? (px0 + pw - tx) : tab_w;
            int lbl_px = (int)strlen(k_tab_short[i]) * 8 * s;
            int lx = tx + (tw - lbl_px) / 2;
            if (active) {
                fill_rect(px, w, h, tx, py0, tw, 18 * s, col_amber, 256, argb);
            }
            draw_text(px, w, h, lx, py0 + 5 * s, s, k_tab_short[i], active ? col_bg : col_muted, 0, argb);
        }
        fill_rect(px, w, h, px0, py0 + 18 * s, pw, s, col_border, 256, argb);

        /* Tab heading */
        if (g_tab == 6 && Host_AchCount() > 0) {
            char heading[64];
            snprintf(heading, sizeof(heading), "Achievements [%s] %d/%d (%d%%)",
                     Host_AchSlotLabel(), Host_AchUnlockedCount(), Host_AchCount(), Host_AchPercent());
            draw_text(px, w, h, px0 + 10 * s, py0 + 25 * s, s, heading, col_amber, 36, argb);
        } else {
            draw_text(px, w, h, px0 + 10 * s, py0 + 25 * s, s, k_tab_titles[g_tab], col_amber, 0, argb);
        }
        fill_rect(px, w, h, px0 + 10 * s, py0 + 36 * s, pw - 20 * s, s, col_border, 160, argb);

        /* Scrollable rows */
        list_y = py0 + 42 * s;
        row_h = 13 * s;
        vis_rows = (ph - (g_tab == 6 ? 76 : 62) * s) / row_h;
        if (vis_rows < 1) vis_rows = 1;
        count = tab_row_count(g_tab);
        if (g_row < g_scroll) g_scroll = g_row;
        if (g_row >= g_scroll + vis_rows) g_scroll = g_row - vis_rows + 1;

        for (i = 0; i < vis_rows && (g_scroll + i) < count; i++) {
            int r = g_scroll + i;
            int ry = list_y + i * row_h;
            int sel = (r == g_row);
            char lbl[64], val[64];

            get_row_text(g_tab, r, lbl, sizeof(lbl), val, sizeof(val));
            if (sel) {
                fill_rect(px, w, h, px0 + 6 * s, ry, pw - 12 * s, row_h - s, col_amber, 220, argb);
            }
            draw_text(px, w, h, px0 + 10 * s, ry + 2 * s, s, lbl, sel ? col_bg : col_text, 20, argb);
            if (val[0]) {
                int vlen = (int)strlen(val);
                int max_v = (pw / (8 * s)) - (int)strlen(lbl) - 4;
                if (max_v < 8) max_v = 8;
                if (vlen > max_v) vlen = max_v;
                draw_text(px, w, h, px0 + pw - 10 * s - vlen * 8 * s, ry + 2 * s, s,
                          val, sel ? col_bg : col_muted, max_v, argb);
            }
        }

        /* Achievement description line */
        if (g_tab == 6 && Host_AchCount() > 0) {
            const char *t = NULL, *d = NULL;
            int unlocked = 0;
            Host_AchInfo(g_row, &t, &d, &unlocked);
            if (d && d[0]) {
                fill_rect(px, w, h, px0 + 6 * s, py0 + ph - 30 * s, pw - 12 * s, s, col_border, 140, argb);
                draw_text(px, w, h, px0 + 10 * s, py0 + ph - 26 * s, s, d, col_text, 36, argb);
            }
        }

        /* Footer */
        fill_rect(px, w, h, px0, py0 + ph - 16 * s, pw, s, col_border, 256, argb);
        draw_text(px, w, h, px0 + 10 * s, py0 + ph - 12 * s, s,
                  g_edit_mode ? "Type/UpDn Enter:OK Esc:Cancel" : "L1/R1:Tab Enter:Set Esc:Close",
                  col_muted, 36, argb);
    }

    if (g_toast_timer > 0 && (g_toast_title[0] || g_toast_desc[0])) {
        const uint32_t toast_ground = 0x000000u;
        const uint32_t toast_ink = 0xFFFFFFu;
        const uint32_t toast_metal_hi = 0x7B7373u;
        const uint32_t toast_metal_light = 0x736B6Bu;
        const uint32_t toast_metal_mid = 0x524A4Au;
        const uint32_t toast_metal_dark = 0x292121u;
        const uint32_t toast_accent = 0xDE5A00u;
        const uint32_t toast_accent_hi = 0xBD846Bu;
        const uint32_t toast_accent_dark = 0x4A1800u;
        int tw = 196 * s;
        int th = 28 * s;
        int tx = w - tw - 8 * s;
        int ty = 8 * s;
        if (tw > w - 16 * s) {
            tw = w - 16 * s;
            tx = 8 * s;
        }
        fill_rect(px, w, h, tx, ty, tw, th, toast_ground, 256, argb);
        stroke_rect(px, w, h, tx + s, ty + s, tw - 2 * s, th - 2 * s, s, toast_metal_mid, argb);
        fill_rect(px, w, h, tx, ty, tw, s, toast_metal_light, 256, argb);
        fill_rect(px, w, h, tx, ty + s, s, th - s, toast_metal_hi, 256, argb);
        fill_rect(px, w, h, tx, ty + th - s, tw, s, toast_metal_dark, 256, argb);
        fill_rect(px, w, h, tx + tw - s, ty, s, th, toast_metal_dark, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, 12 * s, toast_accent, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, s, toast_accent_hi, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 13 * s, tw - 4 * s, s, toast_accent_dark, 256, argb);
        draw_text(px, w, h, tx + 6 * s, ty + 4 * s, s, g_toast_title, toast_ink, 22, argb);
        draw_text(px, w, h, tx + 6 * s, ty + 16 * s, s, g_toast_desc, toast_ink, 22, argb);
    }
}

void Host_OverlayComposite(uint32_t *px, int w, int h) {
    render_overlay(px, w, h, 0);
}

void Host_OverlayRenderArgb(uint32_t *px, int w, int h) {
    render_overlay(px, w, h, 1);
}
