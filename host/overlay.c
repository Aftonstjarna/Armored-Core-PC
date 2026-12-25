#include <stdio.h>
#include <string.h>

#include "host/config.h"
#include "host/host.h"
#include "host/overlay.h"
#include "host/rollback.h"
#include "host/sio_lan.h"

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

static int g_exit_open;
static int g_exit_choice = 1; /* normal: 0 = YES, 1 = NO; LAN VS: 0 = RESUME, 1 = DISCONNECT, 2 = EXIT GAME */
static int g_exit_lan_mode;

static char g_toast_title[48];
static char g_toast_desc[64];
static int g_toast_timer;

void Host_OverlayClose(void) {
    g_exit_open = 0;
}

void Host_OverlayToggle(void) {
    if (g_exit_open) {
        g_exit_open = 0;
    } else {
        g_exit_open = 1;
        g_exit_lan_mode = Host_SioIsEnabled() ? 1 : 0;
        g_exit_choice = g_exit_lan_mode ? 0 : 1;
    }
}

int Host_OverlayIsOpen(void) {
    return g_exit_open;
}

int Host_OverlayIsVisible(void) {
    HostNetTelemetry nt;
    if (g_exit_open || (g_toast_timer > 0 && (g_toast_title[0] || g_toast_desc[0]))) {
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

static void overlay_confirm(void) {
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

int Host_OverlayHandleEvent(const SDL_Event *ev) {
    if (!g_exit_open || !ev) {
        return 0;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode sc = ev->key.scancode;
        if (g_exit_lan_mode) {
            if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) {
                g_exit_choice = (g_exit_choice + 2) % 3;
            } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S || sc == SDL_SCANCODE_RIGHT ||
                       sc == SDL_SCANCODE_D || sc == SDL_SCANCODE_TAB) {
                g_exit_choice = (g_exit_choice + 1) % 3;
            } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                       sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_Z) {
                overlay_confirm();
            } else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_BACKSPACE || sc == SDL_SCANCODE_X) {
                g_exit_open = 0;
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
        } else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_BACKSPACE || sc == SDL_SCANCODE_X) {
            g_exit_open = 0;
        }
        return 1;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        SDL_GamepadButton btn = (SDL_GamepadButton)ev->gbutton.button;
        if (g_exit_lan_mode) {
            if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP || btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
                g_exit_choice = (g_exit_choice + 2) % 3;
            } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN || btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
                g_exit_choice = (g_exit_choice + 1) % 3;
            } else if (btn == SDL_GAMEPAD_BUTTON_SOUTH) {
                overlay_confirm();
            } else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
                g_exit_open = 0;
            }
            return 1;
        }
        if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
            g_exit_choice = 0;
        } else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
            g_exit_choice = 1;
        } else if (btn == SDL_GAMEPAD_BUTTON_SOUTH) {
            overlay_confirm();
        } else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
            g_exit_open = 0;
        }
        return 1;
    }
    return 1;
}

/* ---- Software XRGB8888 / ARGB8888 rendering helpers ---- */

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

static void render_overlay(uint32_t *px, int w, int h, int argb) {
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

    if (g_exit_open && g_exit_lan_mode) {
        static const char *const k_prompt = "LAN VS Session";
        static const char *const k_btns[3] = { "RESUME", "DISCONNECT", "EXIT GAME" };
        int pw = 148 * s;
        int ph = 88 * s;
        int px0 = (w - pw) / 2;
        int py0 = (h - ph) / 2;
        int prompt_w = (int)strlen(k_prompt) * 8 * s;
        int i;

        fill_rect(px, w, h, 0, 0, w, h, ground, 128, argb);
        fill_rect(px, w, h, px0, py0, pw, ph, ground, 256, argb);
        fill_rect(px, w, h, px0, py0, pw, 2 * s, metal_light, 256, argb);
        fill_rect(px, w, h, px0, py0 + 2 * s, 2 * s, ph - 2 * s, metal_hi, 256, argb);
        fill_rect(px, w, h, px0, py0 + ph - 2 * s, pw, 2 * s, metal_dark, 256, argb);
        fill_rect(px, w, h, px0 + pw - 2 * s, py0, 2 * s, ph, metal_dark, 256, argb);
        stroke_rect(px, w, h, px0 + 2 * s, py0 + 2 * s, pw - 4 * s, ph - 4 * s, s, metal_mid, argb);

        draw_text(px, w, h, px0 + (pw - prompt_w) / 2, py0 + 8 * s, s, k_prompt, ink, 0, argb);

        for (i = 0; i < 3; i++) {
            int bx = px0 + 10 * s;
            int by = py0 + (22 + i * 20) * s;
            int bw = pw - 20 * s;
            int bh = 16 * s;
            int sel = (i == g_exit_choice);
            int lw = (int)strlen(k_btns[i]) * 8 * s;
            stroke_rect(px, w, h, bx, by, bw, bh, s, metal_mid, argb);
            if (sel) {
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, bh - 2 * s, accent, 256, argb);
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, s, accent_hi, 256, argb);
                fill_rect(px, w, h, bx + s, by + bh - 2 * s, bw - 2 * s, s, accent_dark, 256, argb);
                draw_text(px, w, h, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink, 0, argb);
            } else {
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, bh - 2 * s, ground, 256, argb);
                draw_text(px, w, h, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink_muted, 0, argb);
            }
        }
    } else if (g_exit_open) {
        static const char *const k_prompt = "Exit the Game?";
        static const char *const k_btns[2] = { "YES", "NO" };
        int pw = 144 * s;
        int ph = 48 * s;
        int px0 = (w - pw) / 2;
        int py0 = (h - ph) / 2;
        int prompt_w = (int)strlen(k_prompt) * 8 * s;
        int i;

        fill_rect(px, w, h, 0, 0, w, h, ground, 128, argb);
        fill_rect(px, w, h, px0, py0, pw, ph, ground, 256, argb);
        /* 2px outer metallic bevel + 1px inner frame (matches AC1 native windows). */
        fill_rect(px, w, h, px0, py0, pw, 2 * s, metal_light, 256, argb);
        fill_rect(px, w, h, px0, py0 + 2 * s, 2 * s, ph - 2 * s, metal_hi, 256, argb);
        fill_rect(px, w, h, px0, py0 + ph - 2 * s, pw, 2 * s, metal_dark, 256, argb);
        fill_rect(px, w, h, px0 + pw - 2 * s, py0, 2 * s, ph, metal_dark, 256, argb);
        stroke_rect(px, w, h, px0 + 2 * s, py0 + 2 * s, pw - 4 * s, ph - 4 * s, s, metal_mid, argb);

        draw_text(px, w, h, px0 + (pw - prompt_w) / 2, py0 + 8 * s, s, k_prompt, ink, 0, argb);

        for (i = 0; i < 2; i++) {
            int bx = px0 + (i == 0 ? 7 : 75) * s;
            int by = py0 + 23 * s;
            int bw = 62 * s;
            int bh = 18 * s;
            int sel = (i == g_exit_choice);
            int lw = (int)strlen(k_btns[i]) * 8 * s;
            stroke_rect(px, w, h, bx, by, bw, bh, s, metal_mid, argb);
            if (sel) {
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, bh - 2 * s, accent, 256, argb);
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, s, accent_hi, 256, argb);
                fill_rect(px, w, h, bx + s, by + bh - 2 * s, bw - 2 * s, s, accent_dark, 256, argb);
                draw_text(px, w, h, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink, 0, argb);
            } else {
                fill_rect(px, w, h, bx + s, by + s, bw - 2 * s, bh - 2 * s, ground, 256, argb);
                draw_text(px, w, h, bx + (bw - lw) / 2, by + (bh - 8 * s) / 2, s, k_btns[i], ink_muted, 0, argb);
            }
        }
    }

    if (g_toast_timer > 0 && (g_toast_title[0] || g_toast_desc[0])) {
        int tw = 196 * s;
        int th = 28 * s;
        int tx = w - tw - 8 * s;
        int ty = 8 * s;
        if (tw > w - 16 * s) {
            tw = w - 16 * s;
            tx = 8 * s;
        }
        fill_rect(px, w, h, tx, ty, tw, th, ground, 256, argb);
        stroke_rect(px, w, h, tx + s, ty + s, tw - 2 * s, th - 2 * s, s, metal_mid, argb);
        fill_rect(px, w, h, tx, ty, tw, s, metal_light, 256, argb);
        fill_rect(px, w, h, tx, ty + s, s, th - s, metal_hi, 256, argb);
        fill_rect(px, w, h, tx, ty + th - s, tw, s, metal_dark, 256, argb);
        fill_rect(px, w, h, tx + tw - s, ty, s, th, metal_dark, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, 12 * s, accent, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 2 * s, tw - 4 * s, s, accent_hi, 256, argb);
        fill_rect(px, w, h, tx + 2 * s, ty + 13 * s, tw - 4 * s, s, accent_dark, 256, argb);
        draw_text(px, w, h, tx + 6 * s, ty + 4 * s, s, g_toast_title, ink, 22, argb);
        draw_text(px, w, h, tx + 6 * s, ty + 16 * s, s, g_toast_desc, ink, 22, argb);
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
                /* 50ms and 100ms horizontal reference lines (0..200ms vertical scale). */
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
    render_overlay(px, w, h, 0);
}

void Host_OverlayRenderArgb(uint32_t *px, int w, int h) {
    render_overlay(px, w, h, 1);
}
