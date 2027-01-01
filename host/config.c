#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/pgxp.h"
#include "backend/psxgpu_filter.h"
#include "backend/psxgpu_hd.h"
#include "backend/psxspu.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/disc_fs.h"
#include "host/host.h"
#include "host/input.h"
#include "host/locale.h"
#include "host/music.h"
#include "host/sio_lan.h"
#include "psyq/gte_core.h"
#include "psyq/libcd.h"

static AcConfig g_cfg;
static int g_cfg_init;
static int g_needs_write;

enum {
    CFG_KEY_PORTABLE = 0,
    CFG_KEY_AUTOSAVE,
    CFG_KEY_POST_ENDING_HPLUS,
    CFG_KEY_CD_LOAD_SPEED,
    CFG_KEY_DISC_IMAGE,
    CFG_KEY_UI_LANG,
    CFG_KEY_FMV_LANG,
    CFG_KEY_GPU_RENDERER,
    CFG_KEY_SCALE,
    CFG_KEY_SCALE_FILTER,
    CFG_KEY_MOVIE_FILTER,
    CFG_KEY_WIDE,
    CFG_KEY_UI_ASPECT,
    CFG_KEY_PGXP,
    CFG_KEY_PGXP_TEX,
    CFG_KEY_PGXP_ZBUF,
    CFG_KEY_MIPMAPS,
    CFG_KEY_ANISOTROPY,
    CFG_KEY_MSAA,
    CFG_KEY_HD_TEXTURES,
    CFG_KEY_DUMP_TEXTURES,
    CFG_KEY_TRUE_COLOR,
    CFG_KEY_TEXTURES_DIR,
    CFG_KEY_UNLOCK_DRAW_DISTANCE,
    CFG_KEY_SHARPEN,
    CFG_KEY_SCANLINES,
    CFG_KEY_FILTER_PRESET,
    CFG_KEY_FILTER_RES,
    CFG_KEY_FILTERS_DIR,
    CFG_KEY_FRAMERATE,
    CFG_KEY_PS1_SLOWDOWN,
    CFG_KEY_FULLSCREEN,
    CFG_KEY_VSYNC,
    CFG_KEY_SKIP_STARTUP_FMVS,
    CFG_KEY_SKIP_STARTUP_ALL,
    CFG_KEY_SKIP_FMVS,
    CFG_KEY_CUSTOM_CUTSCENES,
    CFG_KEY_CUTSCENES_DIR,
    CFG_KEY_CAMERA_STEP,
    CFG_KEY_DEADZONE_PCT,
    CFG_KEY_ANALOG_CURVE,
    CFG_KEY_ANALOG_360,
    CFG_KEY_VIBRATION,
    CFG_KEY_MOUSE_AIM,
    CFG_KEY_MOUSE_SENS,
    CFG_KEY_MOUSE_INVERT_Y,
    CFG_KEY_KB_FORWARD,
    CFG_KEY_KB_BACK,
    CFG_KEY_KB_TURN_L,
    CFG_KEY_KB_TURN_R,
    CFG_KEY_KB_STRAFE_L,
    CFG_KEY_KB_STRAFE_R,
    CFG_KEY_KB_LOOK_UP,
    CFG_KEY_KB_LOOK_DN,
    CFG_KEY_KB_ACTION,
    CFG_KEY_KB_BOOST,
    CFG_KEY_KB_CHANGE,
    CFG_KEY_KB_FIRE,
    CFG_KEY_KB_PAUSE,
    CFG_KEY_KB_CAMERA,
    CFG_KEY_STICK_ENABLED,
    CFG_KEY_STICK_DEADZONE_PCT,
    CFG_KEY_STICK_TWIST_DEADZONE_PCT,
    CFG_KEY_STICK_CURVE,
    CFG_KEY_STICK_INVERT_Y,
    CFG_KEY_STICK_TWIST_ENABLED,
    CFG_KEY_STICK_THROTTLE_MODE,
    CFG_KEY_STICK_SENS,
    CFG_KEY_STICK_FORWARD,
    CFG_KEY_STICK_BACK,
    CFG_KEY_STICK_TURN_L,
    CFG_KEY_STICK_TURN_R,
    CFG_KEY_STICK_STRAFE_L,
    CFG_KEY_STICK_STRAFE_R,
    CFG_KEY_STICK_LOOK_UP,
    CFG_KEY_STICK_LOOK_DN,
    CFG_KEY_STICK_ACTION,
    CFG_KEY_STICK_BOOST,
    CFG_KEY_STICK_CHANGE,
    CFG_KEY_STICK_FIRE,
    CFG_KEY_STICK_PAUSE,
    CFG_KEY_STICK_CAMERA,
    CFG_KEY_MASTER_VOLUME,
    CFG_KEY_HQ_SPU_AUDIO,
    CFG_KEY_VOICE_LANG,
    CFG_KEY_SUB_LANG,
    CFG_KEY_CUSTOM_MUSIC,
    CFG_KEY_MUSIC_VOLUME,
    CFG_KEY_MUSIC_SHUFFLE,
    CFG_KEY_MUSIC_LOOP,
    CFG_KEY_MUSIC_INCLUDE_ORIG,
    CFG_KEY_MUSIC_LIVE_RELOAD,
    CFG_KEY_MUSIC_SEAMLESS_LOOP,
    CFG_KEY_MUSIC_CROSSFADE,
    CFG_KEY_MUSIC_FINISH_TRACK,
    CFG_KEY_MUSIC_NORMALIZE,
    CFG_KEY_MUSIC_DIR,
    CFG_KEY_CHEATS_ENABLED,
    CFG_KEY_CHEAT_CREDITS,
    CFG_KEY_CHEAT_ARMOR,
    CFG_KEY_CHEAT_ENERGY,
    CFG_KEY_CHEAT_AMMO,
    CFG_KEY_CHEAT_PARTS,
    CFG_KEY_CHEAT_PLUS,
    CFG_KEY_CHEAT_TIME,
    CFG_KEY_CHEAT_WEAK,
    CFG_KEY_LAN_PORT,
    CFG_KEY_LAN_HOST_IP,
    CFG_KEY_LAN_ROLLBACK,
    CFG_KEY_LAN_INPUT_DELAY,
    CFG_KEY_LAN_NETGRAPH,
    CFG_KEY_VS_AUTO_P2,
    CFG_KEY_VS_ALL_MAPS,
    CFG_KEY_VS_AUTOLOAD_SAVE,
    CFG_KEY_VS_LINK_MAP,
    CFG_KEY_VS_STAGE_MODE,
    CFG_KEY_VS_TIME_LIMIT,
    CFG_KEY_EMBLEM_TOOLS,
    CFG_KEY_EMBLEM_UNDO,
    CFG_KEY_EMBLEM_MIRROR,
    CFG_KEY_EMBLEM_PICK,
    CFG_KEY_EMBLEM_PAN,
    CFG_KEY_EMBLEM_GRID,
    CFG_KEY_EMBLEM_HINT,
    CFG_KEY_EMBLEM_SAMPLES,
    CFG_KEY_EMBLEM_IMPORT,
    CFG_KEY_EMBLEM_LIBRARY,
    CFG_KEY_EMBLEM_FOLDER,
    CFG_KEY_TOUCH_CONTROLS,
    CFG_KEY_TOUCH_LOOK,
    CFG_KEY_TOUCH_HAPTICS,
    CFG_KEY_DIAG_LOG,
    CFG_KEY_DIAG_INPUT,
    CFG_KEY_DIAG_COLLISION,
    CFG_KEY_COUNT
};

static void set_cheat_bit(AcConfig *c, unsigned int bit, int on) {
    if (on) {
        c->cheat_flags |= bit;
    } else {
        c->cheat_flags &= ~bit;
    }
}

int Host_ConfigNeedsWrite(void) {
    return g_needs_write;
}

int Ac1_CountEquippedParts(const unsigned char *ac_spec) {
    int arms, booster, back_r, back_l, arm_l, wpn_cnt;
    int known_wpns, has_arm_r;
    if (!ac_spec) {
        return 0;
    }
    arms = ac_spec[0x2C];
    booster = ac_spec[0x2D];
    back_r = ac_spec[0x2F];
    back_l = ac_spec[0x30];
    arm_l = ac_spec[0x31];
    wpn_cnt = ac_spec[0x84];

    /* func_8009C964 encodes an unequipped Right Arm (0xFF) as 0 in ac_spec[0x2E], so recover
     * whether a Right Arm is equipped from the total weapon count (ac_spec[0x84]). */
    known_wpns = (arms >= 8 ? 1 : 0) +
                 ((back_r != 0xFF && !(back_r >= 0x18 && back_r <= 0x1E)) ? 1 : 0) +
                 ((back_l != 0xFF && !(back_l >= 0x18 && back_l <= 0x1E)) ? 1 : 0);
    has_arm_r = (wpn_cnt > known_wpns) ? 1 : 0;

    return 4 + (booster != 0xFF ? 1 : 0) + (arm_l != 0xFF ? 1 : 0) +
           has_arm_r + (back_r != 0xFF ? 1 : 0) + (back_l != 0xFF ? 1 : 0);
}

int Ac1_ResolveLinkAutoP2(unsigned short local_tag, unsigned short peer_tag, int is_master) {
    if ((peer_tag & 0xFF00u) != 0xA200u) {
        return 0; /* Older peer without auto-P2 negotiation tag: keep retail order to avoid desync. */
    }
    if (((local_tag & 2u) != 0) != ((peer_tag & 2u) != 0)) {
        return (local_tag & 2u) ? (local_tag & 1) : (peer_tag & 1);
    }
    return is_master ? (local_tag & 1) : (peer_tag & 1);
}

int Ac1_IsValidVsStage(unsigned char stage_id) {
    return (stage_id >= 0x50u && stage_id <= 0x54u) ||
           (stage_id >= 0x5Au && stage_id <= 0x5Eu);
}

int Ac1_VsStagePreviewTim(unsigned char stage_id) {
    if (stage_id >= 0x5Au && stage_id <= 0x5Eu) {
        return (int)stage_id - 0x26;
    }
    if (stage_id >= 0x50u && stage_id <= 0x54u) {
        return (int)stage_id - 0x17;
    }
    return 0x39;
}

int Ac1_VsStageList(int is_link, int all_maps, unsigned char *out_ids) {
    static const unsigned char k_split[5] = { 0x50, 0x51, 0x52, 0x53, 0x54 };
    static const unsigned char k_link[5]  = { 0x5A, 0x5B, 0x5C, 0x5D, 0x5E };
    const unsigned char *first = is_link ? k_link : k_split;
    const unsigned char *second = is_link ? k_split : k_link;
    int i;
    if (out_ids) {
        for (i = 0; i < 5; i++) {
            out_ids[i] = first[i];
        }
        if (all_maps) {
            for (i = 0; i < 5; i++) {
                out_ids[5 + i] = second[i];
            }
        }
    }
    return all_maps ? 10 : 5;
}

int Ac1_VsStageInPool(unsigned char stage_id, int is_link, int all_maps) {
    unsigned char list[10];
    int count = Ac1_VsStageList(is_link, all_maps, list);
    int i;
    for (i = 0; i < count; i++) {
        if (list[i] == stage_id) {
            return 1;
        }
    }
    return 0;
}

unsigned char Ac1_VsStageStep(unsigned char cur, int delta, int is_link, int all_maps) {
    unsigned char list[10];
    int count = Ac1_VsStageList(is_link, all_maps, list);
    int idx = -1;
    int i;
    for (i = 0; i < count; i++) {
        if (list[i] == cur) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        return list[0];
    }
    idx = (idx + delta) % count;
    if (idx < 0) {
        idx += count;
    }
    return list[idx];
}

unsigned char Ac1_VsStagePickRandom(unsigned char rand_byte, int is_link, int all_maps) {
    unsigned char list[10];
    int count = Ac1_VsStageList(is_link, all_maps, list);
    if (count == 5) {
        if (rand_byte >= 0xCDu) return list[0];
        if (rand_byte >= 0x9Au) return list[1];
        if (rand_byte >= 0x67u) return list[2];
        if (rand_byte >= 0x34u) return list[3];
        return list[4];
    }
    return list[((unsigned int)rand_byte * (unsigned int)count) >> 8];
}

const char *Ac1_VsStageName(unsigned char stage_id) {
    switch (stage_id) {
    case 0x50: return "MINEFIELD";
    case 0x51: return "SEWERAGE";
    case 0x52: return "STEEL FRAME";
    case 0x53: return "NIGHT CITY";
    case 0x54: return "CAVE";
    case 0x5A: return "OFFSHORE BASE";
    case 0x5B: return "CHROME BASE";
    case 0x5C: return "DESERT BASE";
    case 0x5D: return "NIGHT SNOW";
    case 0x5E: return "TEST GROUND 6";
    default:   return "UNKNOWN";
    }
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void normalize_locale_code(char *out, size_t out_sz, const char *in, int allow_off, const char *fallback) {
    size_t i = 0;
    if (!out || out_sz == 0) {
        return;
    }
    if (!in || !in[0]) {
        snprintf(out, out_sz, "%s", fallback);
        return;
    }
    if (SDL_strcasecmp(in, "en") == 0 || SDL_strcasecmp(in, "english") == 0) {
        snprintf(out, out_sz, "en");
        return;
    }
    if (SDL_strcasecmp(in, "jp") == 0 || SDL_strcasecmp(in, "japanese") == 0) {
        snprintf(out, out_sz, "jp");
        return;
    }
    if (SDL_strcasecmp(in, "off") == 0 || SDL_strcasecmp(in, "none") == 0) {
        snprintf(out, out_sz, "%s", allow_off ? "off" : fallback);
        return;
    }
    while (in[i] && i + 1 < out_sz) {
        unsigned char ch = (unsigned char)in[i];
        if (ch >= 'A' && ch <= 'Z') {
            ch = (unsigned char)(ch - 'A' + 'a');
        }
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) {
            snprintf(out, out_sz, "%s", fallback);
            return;
        }
        out[i++] = (char)ch;
    }
    out[i] = '\0';
    if (!out[0]) {
        snprintf(out, out_sz, "%s", fallback);
    }
}

void Host_ConfigSetUiLocale(AcConfig *c, const char *code) {
    if (!c) {
        return;
    }
    normalize_locale_code(c->ui_locale, sizeof(c->ui_locale), code, 0, "en");
}

void Host_ConfigSetFmvLocale(AcConfig *c, const char *code) {
    if (!c) {
        return;
    }
    if (!code || !code[0] || SDL_strcasecmp(code, "auto") == 0 || SDL_strcasecmp(code, "match") == 0) {
        snprintf(c->fmv_locale, sizeof(c->fmv_locale), "auto");
        return;
    }
    normalize_locale_code(c->fmv_locale, sizeof(c->fmv_locale), code, 0, "auto");
}

const char *Host_ConfigResolveFmvLocale(const AcConfig *c) {
    if (!c) {
        return "en";
    }
    if (c->fmv_locale[0] && SDL_strcasecmp(c->fmv_locale, "auto") != 0) {
        return c->fmv_locale;
    }
    if (c->voice_locale[0] && SDL_strcasecmp(c->voice_locale, "en") != 0) {
        return c->voice_locale;
    }
    if (c->ui_locale[0] && SDL_strcasecmp(c->ui_locale, "en") != 0) {
        return c->ui_locale;
    }
    return "en";
}

void Host_ConfigSetVoiceLocale(AcConfig *c, const char *code) {
    if (!c) {
        return;
    }
    normalize_locale_code(c->voice_locale, sizeof(c->voice_locale), code, 0, "en");
    c->voice_lang = (strcmp(c->voice_locale, "en") != 0) ? 1 : 0;
}

void Host_ConfigSetSubLocale(AcConfig *c, const char *code) {
    if (!c) {
        return;
    }
    normalize_locale_code(c->sub_locale, sizeof(c->sub_locale), code, 1, "en");
    if (strcmp(c->sub_locale, "off") == 0) {
        c->sub_lang = 0;
    } else if (strcmp(c->sub_locale, "en") == 0) {
        c->sub_lang = 1;
    } else {
        c->sub_lang = 2;
    }
}

static const char *const k_kbm_ini_keys[AC_KBM_ACT_COUNT] = {
    "kb_forward",
    "kb_back",
    "kb_turn_left",
    "kb_turn_right",
    "kb_strafe_left",
    "kb_strafe_right",
    "kb_look_up",
    "kb_look_down",
    "kb_action",
    "kb_boost",
    "kb_change_weapon",
    "kb_fire",
    "kb_pause",
    "kb_camera",
};

void Host_KbmBindName(int code, char *out, size_t out_sz) {
    const char *s = NULL;
    size_t i = 0;

    if (!out || out_sz == 0) {
        return;
    }
    switch (code) {
    case AC_BIND_NONE:        snprintf(out, out_sz, "NONE"); return;
    case AC_BIND_MOUSE_LEFT:  snprintf(out, out_sz, "LMB"); return;
    case AC_BIND_MOUSE_MID:   snprintf(out, out_sz, "MMB"); return;
    case AC_BIND_MOUSE_RIGHT: snprintf(out, out_sz, "RMB"); return;
    case AC_BIND_MOUSE_X1:    snprintf(out, out_sz, "MB4"); return;
    case AC_BIND_MOUSE_X2:    snprintf(out, out_sz, "MB5"); return;
    case AC_BIND_WHEEL_UP:    snprintf(out, out_sz, "WHL UP"); return;
    case AC_BIND_WHEEL_DOWN:  snprintf(out, out_sz, "WHL DN"); return;
    case SDL_SCANCODE_RETURN:    snprintf(out, out_sz, "ENTER"); return;
    case SDL_SCANCODE_SPACE:     snprintf(out, out_sz, "SPACE"); return;
    case SDL_SCANCODE_TAB:       snprintf(out, out_sz, "TAB"); return;
    case SDL_SCANCODE_LSHIFT:    snprintf(out, out_sz, "LSHIFT"); return;
    case SDL_SCANCODE_RSHIFT:    snprintf(out, out_sz, "RSHIFT"); return;
    case SDL_SCANCODE_LCTRL:     snprintf(out, out_sz, "LCTRL"); return;
    case SDL_SCANCODE_RCTRL:     snprintf(out, out_sz, "RCTRL"); return;
    case SDL_SCANCODE_LALT:      snprintf(out, out_sz, "LALT"); return;
    case SDL_SCANCODE_RALT:      snprintf(out, out_sz, "RALT"); return;
    case SDL_SCANCODE_BACKSPACE: snprintf(out, out_sz, "BKSP"); return;
    case SDL_SCANCODE_UP:        snprintf(out, out_sz, "UP"); return;
    case SDL_SCANCODE_DOWN:      snprintf(out, out_sz, "DOWN"); return;
    case SDL_SCANCODE_LEFT:      snprintf(out, out_sz, "LEFT"); return;
    case SDL_SCANCODE_RIGHT:     snprintf(out, out_sz, "RIGHT"); return;
    default: break;
    }
    if (code > 0 && code < SDL_SCANCODE_COUNT) {
        s = SDL_GetScancodeName((SDL_Scancode)code);
    }
    if (!s || !s[0]) {
        snprintf(out, out_sz, "NONE");
        return;
    }
    while (s[i] && i + 1 < out_sz) {
        unsigned char ch = (unsigned char)s[i];
        if (ch >= 'a' && ch <= 'z') {
            ch = (unsigned char)(ch - 'a' + 'A');
        }
        out[i++] = (char)ch;
    }
    out[i] = '\0';
}

int Host_KbmParseBind(const char *s) {
    SDL_Scancode sc;
    if (!s || !s[0] || SDL_strcasecmp(s, "none") == 0) {
        return AC_BIND_NONE;
    }
    if (SDL_strcasecmp(s, "lmb") == 0 || SDL_strcasecmp(s, "mouse1") == 0) return AC_BIND_MOUSE_LEFT;
    if (SDL_strcasecmp(s, "mmb") == 0 || SDL_strcasecmp(s, "mouse2") == 0) return AC_BIND_MOUSE_MID;
    if (SDL_strcasecmp(s, "rmb") == 0 || SDL_strcasecmp(s, "mouse3") == 0) return AC_BIND_MOUSE_RIGHT;
    if (SDL_strcasecmp(s, "mb4") == 0 || SDL_strcasecmp(s, "mouse4") == 0) return AC_BIND_MOUSE_X1;
    if (SDL_strcasecmp(s, "mb5") == 0 || SDL_strcasecmp(s, "mouse5") == 0) return AC_BIND_MOUSE_X2;
    if (SDL_strcasecmp(s, "whl up") == 0 || SDL_strcasecmp(s, "wheelup") == 0 || SDL_strcasecmp(s, "mwheelup") == 0) return AC_BIND_WHEEL_UP;
    if (SDL_strcasecmp(s, "whl dn") == 0 || SDL_strcasecmp(s, "wheeldn") == 0 || SDL_strcasecmp(s, "wheeldown") == 0 || SDL_strcasecmp(s, "mwheeldown") == 0) return AC_BIND_WHEEL_DOWN;
    if (SDL_strcasecmp(s, "enter") == 0 || SDL_strcasecmp(s, "return") == 0) return SDL_SCANCODE_RETURN;
    if (SDL_strcasecmp(s, "space") == 0) return SDL_SCANCODE_SPACE;
    if (SDL_strcasecmp(s, "tab") == 0) return SDL_SCANCODE_TAB;
    if (SDL_strcasecmp(s, "lshift") == 0 || SDL_strcasecmp(s, "left shift") == 0) return SDL_SCANCODE_LSHIFT;
    if (SDL_strcasecmp(s, "rshift") == 0 || SDL_strcasecmp(s, "right shift") == 0) return SDL_SCANCODE_RSHIFT;
    if (SDL_strcasecmp(s, "lctrl") == 0 || SDL_strcasecmp(s, "left ctrl") == 0) return SDL_SCANCODE_LCTRL;
    if (SDL_strcasecmp(s, "rctrl") == 0 || SDL_strcasecmp(s, "right ctrl") == 0) return SDL_SCANCODE_RCTRL;
    if (SDL_strcasecmp(s, "lalt") == 0 || SDL_strcasecmp(s, "left alt") == 0) return SDL_SCANCODE_LALT;
    if (SDL_strcasecmp(s, "ralt") == 0 || SDL_strcasecmp(s, "right alt") == 0) return SDL_SCANCODE_RALT;
    if (SDL_strcasecmp(s, "bksp") == 0 || SDL_strcasecmp(s, "backspace") == 0) return SDL_SCANCODE_BACKSPACE;
    if (SDL_strcasecmp(s, "up") == 0) return SDL_SCANCODE_UP;
    if (SDL_strcasecmp(s, "down") == 0) return SDL_SCANCODE_DOWN;
    if (SDL_strcasecmp(s, "left") == 0) return SDL_SCANCODE_LEFT;
    if (SDL_strcasecmp(s, "right") == 0) return SDL_SCANCODE_RIGHT;
    sc = SDL_GetScancodeFromName(s);
    if (sc != SDL_SCANCODE_UNKNOWN && (int)sc > 0 && (int)sc < SDL_SCANCODE_COUNT) {
        return (int)sc;
    }
    return AC_BIND_NONE;
}

static const char *const k_stick_ini_keys[AC_STICK_ACT_COUNT] = {
    "stick_forward",
    "stick_back",
    "stick_turn_left",
    "stick_turn_right",
    "stick_strafe_left",
    "stick_strafe_right",
    "stick_look_up",
    "stick_look_down",
    "stick_action",
    "stick_boost",
    "stick_change_weapon",
    "stick_fire",
    "stick_pause",
    "stick_camera",
};

void Host_StickBindName(int code, char *out, size_t out_sz) {
    if (!out || out_sz == 0) {
        return;
    }
    if (code == AC_STICK_BIND_NONE) {
        snprintf(out, out_sz, "NONE");
        return;
    }
    if (code >= AC_STICK_BIND_BTN_BASE && code < AC_STICK_BIND_BTN_BASE + 32) {
        int btn = code - AC_STICK_BIND_BTN_BASE;
        switch (btn) {
        case 0: snprintf(out, out_sz, "TRIG"); return;
        case 1: snprintf(out, out_sz, "TOP C"); return;
        case 2: snprintf(out, out_sz, "TOP L"); return;
        case 3: snprintf(out, out_sz, "TOP R"); return;
        default: snprintf(out, out_sz, "BTN %d", btn + 1); return;
        }
    }
    if (code >= AC_STICK_BIND_AXIS_BASE && code < AC_STICK_BIND_AXIS_BASE + 16) {
        int idx = code - AC_STICK_BIND_AXIS_BASE;
        int axis = idx / 2;
        char sign = (idx % 2 == 0) ? '-' : '+';
        switch (axis) {
        case 0: snprintf(out, out_sz, "X%c", sign); return;
        case 1: snprintf(out, out_sz, "Y%c", sign); return;
        case 2: snprintf(out, out_sz, "RZ%c", sign); return;
        case 3: snprintf(out, out_sz, "THR%c", sign); return;
        default: snprintf(out, out_sz, "AX%d%c", axis, sign); return;
        }
    }
    switch (code) {
    case AC_STICK_BIND_HAT_UP:    snprintf(out, out_sz, "HAT UP"); return;
    case AC_STICK_BIND_HAT_DOWN:  snprintf(out, out_sz, "HAT DN"); return;
    case AC_STICK_BIND_HAT_LEFT:  snprintf(out, out_sz, "HAT LT"); return;
    case AC_STICK_BIND_HAT_RIGHT: snprintf(out, out_sz, "HAT RT"); return;
    default:                      snprintf(out, out_sz, "NONE"); return;
    }
}

int Host_StickParseBind(const char *s) {
    int n = 0;
    size_t len;
    if (!s || !s[0] || SDL_strcasecmp(s, "none") == 0) {
        return AC_STICK_BIND_NONE;
    }
    if (SDL_strcasecmp(s, "trig") == 0 || SDL_strcasecmp(s, "trigger") == 0) return AC_STICK_BTN(0);
    if (SDL_strcasecmp(s, "top c") == 0 || SDL_strcasecmp(s, "topc") == 0 || SDL_strcasecmp(s, "top_c") == 0) return AC_STICK_BTN(1);
    if (SDL_strcasecmp(s, "top l") == 0 || SDL_strcasecmp(s, "topl") == 0 || SDL_strcasecmp(s, "top_l") == 0) return AC_STICK_BTN(2);
    if (SDL_strcasecmp(s, "top r") == 0 || SDL_strcasecmp(s, "topr") == 0 || SDL_strcasecmp(s, "top_r") == 0) return AC_STICK_BTN(3);

    if (SDL_strcasecmp(s, "hat up") == 0 || SDL_strcasecmp(s, "hat_up") == 0 || SDL_strcasecmp(s, "hatup") == 0) return AC_STICK_BIND_HAT_UP;
    if (SDL_strcasecmp(s, "hat dn") == 0 || SDL_strcasecmp(s, "hat down") == 0 || SDL_strcasecmp(s, "hat_down") == 0 ||
        SDL_strcasecmp(s, "hat_dn") == 0 || SDL_strcasecmp(s, "hatdown") == 0 || SDL_strcasecmp(s, "hatdn") == 0) return AC_STICK_BIND_HAT_DOWN;
    if (SDL_strcasecmp(s, "hat lt") == 0 || SDL_strcasecmp(s, "hat left") == 0 || SDL_strcasecmp(s, "hat_left") == 0 ||
        SDL_strcasecmp(s, "hat_lt") == 0 || SDL_strcasecmp(s, "hatleft") == 0 || SDL_strcasecmp(s, "hatlt") == 0) return AC_STICK_BIND_HAT_LEFT;
    if (SDL_strcasecmp(s, "hat rt") == 0 || SDL_strcasecmp(s, "hat right") == 0 || SDL_strcasecmp(s, "hat_right") == 0 ||
        SDL_strcasecmp(s, "hat_rt") == 0 || SDL_strcasecmp(s, "hatright") == 0 || SDL_strcasecmp(s, "hatrt") == 0) return AC_STICK_BIND_HAT_RIGHT;

    if (SDL_strcasecmp(s, "x-") == 0) return AC_STICK_AXIS_NEG(0);
    if (SDL_strcasecmp(s, "x+") == 0) return AC_STICK_AXIS_POS(0);
    if (SDL_strcasecmp(s, "y-") == 0) return AC_STICK_AXIS_NEG(1);
    if (SDL_strcasecmp(s, "y+") == 0) return AC_STICK_AXIS_POS(1);
    if (SDL_strcasecmp(s, "rz-") == 0 || SDL_strcasecmp(s, "twist-") == 0) return AC_STICK_AXIS_NEG(2);
    if (SDL_strcasecmp(s, "rz+") == 0 || SDL_strcasecmp(s, "twist+") == 0) return AC_STICK_AXIS_POS(2);
    if (SDL_strcasecmp(s, "thr-") == 0 || SDL_strcasecmp(s, "throttle-") == 0) return AC_STICK_AXIS_NEG(3);
    if (SDL_strcasecmp(s, "thr+") == 0 || SDL_strcasecmp(s, "throttle+") == 0) return AC_STICK_AXIS_POS(3);

    len = strlen(s);
    if (len == 4 && (s[0] == 'a' || s[0] == 'A') && (s[1] == 'x' || s[1] == 'X') &&
        s[2] >= '0' && s[2] <= '7' && (s[3] == '-' || s[3] == '+')) {
        int axis = s[2] - '0';
        return (s[3] == '-') ? AC_STICK_AXIS_NEG(axis) : AC_STICK_AXIS_POS(axis);
    }
    if (SDL_strncasecmp(s, "btn", 3) == 0) {
        const char *p = s + 3;
        while (*p == ' ' || *p == '_') p++;
        n = atoi(p);
        if (n >= 1 && n <= 32) return AC_STICK_BTN(n - 1);
    }
    if ((s[0] == 'b' || s[0] == 'B') && s[1] >= '0' && s[1] <= '9') {
        n = atoi(s + 1);
        if (n >= 1 && n <= 32) return AC_STICK_BTN(n - 1);
    }
    return AC_STICK_BIND_NONE;
}

void Host_ConfigApplyStickPreset(AcConfig *c, int preset) {
    if (!c) {
        return;
    }
    c->stick_binds[AC_KBM_ACTION] = AC_STICK_BTN(1); /* Top Center */
    c->stick_binds[AC_KBM_BOOST]  = AC_STICK_BTN(2); /* Top Left */
    c->stick_binds[AC_KBM_CHANGE] = AC_STICK_BTN(3); /* Top Right */
    c->stick_binds[AC_KBM_FIRE]   = AC_STICK_BTN(0); /* Trigger */
    c->stick_binds[AC_KBM_PAUSE]  = AC_STICK_BTN(6); /* Base 7 */
    c->stick_binds[AC_KBM_CAMERA] = AC_STICK_BTN(4); /* Base 5 */

    switch (preset) {
    case AC_STICK_PRESET_SOLO_AIM:
        c->stick_binds[AC_KBM_FORWARD]  = AC_STICK_BIND_HAT_UP;
        c->stick_binds[AC_KBM_BACK]     = AC_STICK_BIND_HAT_DOWN;
        c->stick_binds[AC_KBM_TURN_L]   = AC_STICK_AXIS_NEG(0);
        c->stick_binds[AC_KBM_TURN_R]   = AC_STICK_AXIS_POS(0);
        c->stick_binds[AC_KBM_STRAFE_L] = AC_STICK_BIND_HAT_LEFT;
        c->stick_binds[AC_KBM_STRAFE_R] = AC_STICK_BIND_HAT_RIGHT;
        c->stick_binds[AC_KBM_LOOK_UP]  = AC_STICK_AXIS_NEG(1);
        c->stick_binds[AC_KBM_LOOK_DN]  = AC_STICK_AXIS_POS(1);
        break;
    case AC_STICK_PRESET_SOLO_MOV:
        c->stick_binds[AC_KBM_FORWARD]  = AC_STICK_AXIS_NEG(1);
        c->stick_binds[AC_KBM_BACK]     = AC_STICK_AXIS_POS(1);
        c->stick_binds[AC_KBM_TURN_L]   = AC_STICK_AXIS_NEG(2);
        c->stick_binds[AC_KBM_TURN_R]   = AC_STICK_AXIS_POS(2);
        c->stick_binds[AC_KBM_STRAFE_L] = AC_STICK_AXIS_NEG(0);
        c->stick_binds[AC_KBM_STRAFE_R] = AC_STICK_AXIS_POS(0);
        c->stick_binds[AC_KBM_LOOK_UP]  = AC_STICK_BIND_HAT_UP;
        c->stick_binds[AC_KBM_LOOK_DN]  = AC_STICK_BIND_HAT_DOWN;
        break;
    case AC_STICK_PRESET_CLASSIC:
        c->stick_binds[AC_KBM_FORWARD]  = AC_STICK_AXIS_NEG(1);
        c->stick_binds[AC_KBM_BACK]     = AC_STICK_AXIS_POS(1);
        c->stick_binds[AC_KBM_TURN_L]   = AC_STICK_AXIS_NEG(0);
        c->stick_binds[AC_KBM_TURN_R]   = AC_STICK_AXIS_POS(0);
        c->stick_binds[AC_KBM_STRAFE_L] = AC_STICK_AXIS_NEG(2);
        c->stick_binds[AC_KBM_STRAFE_R] = AC_STICK_AXIS_POS(2);
        c->stick_binds[AC_KBM_LOOK_UP]  = AC_STICK_BIND_HAT_UP;
        c->stick_binds[AC_KBM_LOOK_DN]  = AC_STICK_BIND_HAT_DOWN;
        break;
    case AC_STICK_PRESET_HOSAK:
    default:
        c->stick_binds[AC_KBM_FORWARD]  = AC_STICK_BIND_NONE;
        c->stick_binds[AC_KBM_BACK]     = AC_STICK_BIND_NONE;
        c->stick_binds[AC_KBM_TURN_L]   = AC_STICK_AXIS_NEG(0);
        c->stick_binds[AC_KBM_TURN_R]   = AC_STICK_AXIS_POS(0);
        c->stick_binds[AC_KBM_STRAFE_L] = AC_STICK_AXIS_NEG(2);
        c->stick_binds[AC_KBM_STRAFE_R] = AC_STICK_AXIS_POS(2);
        c->stick_binds[AC_KBM_LOOK_UP]  = AC_STICK_AXIS_NEG(1);
        c->stick_binds[AC_KBM_LOOK_DN]  = AC_STICK_AXIS_POS(1);
        break;
    }
}

void Host_ConfigApplyKbmPreset(AcConfig *c, int preset) {
    if (!c) {
        return;
    }
    if (preset == AC_KBM_PRESET_WASD_MOUSE) {
        c->mouse_aim = 1;
        c->kbm_binds[AC_KBM_FORWARD]  = SDL_SCANCODE_W;
        c->kbm_binds[AC_KBM_BACK]     = SDL_SCANCODE_S;
        c->kbm_binds[AC_KBM_TURN_L]   = SDL_SCANCODE_J;
        c->kbm_binds[AC_KBM_TURN_R]   = SDL_SCANCODE_L;
        c->kbm_binds[AC_KBM_STRAFE_L] = SDL_SCANCODE_A;
        c->kbm_binds[AC_KBM_STRAFE_R] = SDL_SCANCODE_D;
        c->kbm_binds[AC_KBM_LOOK_UP]  = SDL_SCANCODE_I;
        c->kbm_binds[AC_KBM_LOOK_DN]  = SDL_SCANCODE_K;
        c->kbm_binds[AC_KBM_ACTION]   = AC_BIND_MOUSE_RIGHT;
        c->kbm_binds[AC_KBM_BOOST]    = SDL_SCANCODE_SPACE;
        c->kbm_binds[AC_KBM_CHANGE]   = SDL_SCANCODE_E;
        c->kbm_binds[AC_KBM_FIRE]     = AC_BIND_MOUSE_LEFT;
        c->kbm_binds[AC_KBM_PAUSE]    = SDL_SCANCODE_RETURN;
        c->kbm_binds[AC_KBM_CAMERA]   = SDL_SCANCODE_TAB;
    } else if (preset == AC_KBM_PRESET_HOSAK) {
        c->mouse_aim = 0;
        c->kbm_binds[AC_KBM_FORWARD]  = SDL_SCANCODE_W;
        c->kbm_binds[AC_KBM_BACK]     = SDL_SCANCODE_S;
        c->kbm_binds[AC_KBM_TURN_L]   = SDL_SCANCODE_J;
        c->kbm_binds[AC_KBM_TURN_R]   = SDL_SCANCODE_L;
        c->kbm_binds[AC_KBM_STRAFE_L] = SDL_SCANCODE_A;
        c->kbm_binds[AC_KBM_STRAFE_R] = SDL_SCANCODE_D;
        c->kbm_binds[AC_KBM_LOOK_UP]  = SDL_SCANCODE_I;
        c->kbm_binds[AC_KBM_LOOK_DN]  = SDL_SCANCODE_K;
        c->kbm_binds[AC_KBM_ACTION]   = SDL_SCANCODE_Q;
        c->kbm_binds[AC_KBM_BOOST]    = SDL_SCANCODE_SPACE;
        c->kbm_binds[AC_KBM_CHANGE]   = SDL_SCANCODE_E;
        c->kbm_binds[AC_KBM_FIRE]     = SDL_SCANCODE_F;
        c->kbm_binds[AC_KBM_PAUSE]    = SDL_SCANCODE_RETURN;
        c->kbm_binds[AC_KBM_CAMERA]   = SDL_SCANCODE_TAB;
    } else {
        c->mouse_aim = 0;
        c->kbm_binds[AC_KBM_FORWARD]  = SDL_SCANCODE_UP;
        c->kbm_binds[AC_KBM_BACK]     = SDL_SCANCODE_DOWN;
        c->kbm_binds[AC_KBM_TURN_L]   = SDL_SCANCODE_LEFT;
        c->kbm_binds[AC_KBM_TURN_R]   = SDL_SCANCODE_RIGHT;
        c->kbm_binds[AC_KBM_STRAFE_L] = SDL_SCANCODE_Q;
        c->kbm_binds[AC_KBM_STRAFE_R] = SDL_SCANCODE_E;
        c->kbm_binds[AC_KBM_LOOK_UP]  = SDL_SCANCODE_TAB;
        c->kbm_binds[AC_KBM_LOOK_DN]  = SDL_SCANCODE_LSHIFT;
        c->kbm_binds[AC_KBM_ACTION]   = SDL_SCANCODE_X;
        c->kbm_binds[AC_KBM_BOOST]    = SDL_SCANCODE_Z;
        c->kbm_binds[AC_KBM_CHANGE]   = SDL_SCANCODE_S;
        c->kbm_binds[AC_KBM_FIRE]     = SDL_SCANCODE_A;
        c->kbm_binds[AC_KBM_PAUSE]    = SDL_SCANCODE_RETURN;
        c->kbm_binds[AC_KBM_CAMERA]   = SDL_SCANCODE_SPACE;
    }
}

void Host_ConfigDefaults(AcConfig *c) {
    if (!c) {
        return;
    }
    memset(c, 0, sizeof(*c));
    c->autosave = 0;
    c->post_ending_hplus = 0;
    c->cd_load_speed = AC_CD_SPEED_INSTANT;
    snprintf(c->ui_locale, sizeof(c->ui_locale), "en");
    snprintf(c->fmv_locale, sizeof(c->fmv_locale), "auto");
    c->gpu_renderer = 1;
    c->scale = 1;
    c->scale_filter = 0;
    c->movie_filter = 1;
    c->wide = 0;
    c->ui_aspect = AC_UI_ASPECT_AUTO;
    c->pgxp = 1;
    c->pgxp_tex = 1;
    c->pgxp_zbuf = 1;
    c->mipmaps = 0;
    c->anisotropy = 1;
    c->msaa = 1;
    c->hd_textures = 0;
    c->dump_textures = 0;
    c->true_color = 0;
    c->unlock_draw_distance = 0;
    c->sharpen = 0;
    c->scanlines = 0;
    c->framerate = AC_FPS_60;
    c->ps1_slowdown = 0;
    c->fullscreen = 0;
    c->vsync = 1;
    c->skip_startup_fmvs = 0;
    c->skip_startup_all = 0;
    c->skip_fmvs = 0;
    c->custom_cutscenes = 0;

    c->camera_step = 0;
    c->deadzone_pct = 10;
    c->analog_curve = 1;
    c->analog_360 = 1;
    c->vibration = 1;
    c->mouse_aim = 0;
    c->mouse_sens = 10;
    c->mouse_invert_y = 0;
    Host_ConfigApplyKbmPreset(c, AC_KBM_PRESET_CLASSIC);

    c->stick_enabled = 1;
    c->stick_deadzone_pct = 12;
    c->stick_twist_deadzone_pct = 15;
    c->stick_curve = 1;
    c->stick_invert_y = 1;
    c->stick_twist_enabled = 1;
    c->stick_throttle_mode = AC_STICK_THROTTLE_OFF;
    c->stick_sens = 10;
    Host_ConfigApplyStickPreset(c, AC_STICK_PRESET_HOSAK);

    c->master_volume = 100;
    c->hq_spu_audio = 0;
    c->voice_lang = 0;
    c->sub_lang = 1;
    snprintf(c->voice_locale, sizeof(c->voice_locale), "en");
    snprintf(c->sub_locale, sizeof(c->sub_locale), "en");
    c->custom_music = 0;
    c->music_volume = 50;
    c->music_shuffle = 0;
    c->music_loop = 1;
    c->music_include_orig = 0;
    c->music_live_reload = 0;
    c->music_seamless_loop = 0;
    c->music_crossfade = 0;
    c->music_finish_track = 0;
    c->music_normalize = 0;

    c->cheats_enabled = 0;
    c->cheat_flags = 0;

    c->lan_port = HOST_SIO_DEFAULT_PORT;
    snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "127.0.0.1");
    c->lan_rollback = AC_NETCODE_ROLLBACK;
    c->lan_input_delay = -1;
    c->lan_netgraph = AC_NETGRAPH_OFF;
    c->vs_auto_p2 = 1;
    c->vs_all_maps = 1;
    c->vs_autoload_save = 0;
    c->vs_link_map = 0;
    c->vs_stage_mode = 0;
    c->vs_time_limit = 0;

    c->emblem_tools = 1;
    c->emblem_undo = 1;
    c->emblem_mirror = 1;
    c->emblem_pick = 1;
    c->emblem_pan = 1;
    c->emblem_grid = 0;
    c->emblem_hint = 1;
    c->emblem_samples = 1;
    c->emblem_import = 1;
    c->emblem_library = 1;

    c->touch_controls = AC_TOUCH_AUTO;
    c->touch_look = 1;
    c->touch_haptics = 1;

    c->diag_log = 0;
    c->diag_input = 0;
    c->diag_collision = 0;
}

void Host_ConfigApplyPreset(AcConfig *c, int preset) {
    if (!c) {
        return;
    }
    if (preset == AC_PRESET_MODERN) {
        c->gpu_renderer = 1;
        c->scale = 0;
        c->scale_filter = 0;
        c->movie_filter = 1;
        c->wide = 1;
        c->ui_aspect = AC_UI_ASPECT_AUTO;
        c->pgxp = 1;
        c->pgxp_tex = 1;
        c->pgxp_zbuf = 1;
        c->mipmaps = 1;
        c->anisotropy = 16;
        c->msaa = 4;
        c->true_color = 1;
        c->unlock_draw_distance = 1;
        c->framerate = AC_FPS_60;
        c->ps1_slowdown = 0;
        c->cd_load_speed = AC_CD_SPEED_INSTANT;
        c->analog_curve = 1;
        c->analog_360 = 1;
        c->vibration = 1;
        c->hq_spu_audio = 0;
        c->autosave = 1;
        c->emblem_tools = 1;
        c->vs_all_maps = 1;
    } else if (preset == AC_PRESET_ORIGINAL) {
        c->gpu_renderer = 1;
        c->scale = 1;
        c->scale_filter = 0;
        c->movie_filter = 0;
        c->wide = 0;
        c->ui_aspect = AC_UI_ASPECT_4_3;
        c->pgxp = 0;
        c->pgxp_tex = 0;
        c->pgxp_zbuf = 0;
        c->mipmaps = 0;
        c->anisotropy = 1;
        c->msaa = 1;
        c->true_color = 0;
        c->unlock_draw_distance = 0;
        c->framerate = AC_FPS_ORIGINAL;
        c->ps1_slowdown = 1;
        c->cd_load_speed = AC_CD_SPEED_PS1;
        c->analog_curve = 0;
        c->analog_360 = 0;
        c->vibration = 0;
        c->hq_spu_audio = 0;
        c->autosave = 0;
        c->emblem_tools = 0;
        c->vs_all_maps = 0;
        c->vs_autoload_save = 0;
    }
}

AcConfig *Host_Config(void) {
    if (!g_cfg_init) {
        Host_ConfigDefaults(&g_cfg);
        g_cfg_init = 1;
    }
    return &g_cfg;
}

static void config_path(char *out, size_t out_sz) {
    const char *dir = Host_DataDir();
    snprintf(out, out_sz, "%ssettings.ini", dir ? dir : "");
}

static void trim_line(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = '\0';
    }
}

int Host_ConfigLoad(void) {
    AcConfig *c = Host_Config();
    char path[1200];
    char line[1024];
    FILE *fp;
    uint8_t seen[CFG_KEY_COUNT];
    int all_seen = 1;
    int legacy_smooth = -1;
    int legacy_lock30 = -1;

    memset(seen, 0, sizeof(seen));
    Host_ConfigDefaults(c);
    config_path(path, sizeof(path));
    fp = fopen(path, "r");
    if (!fp) {
        g_needs_write = 1;
        return 0;
    }
    while (fgets(line, sizeof(line), fp)) {
        char *eq;
        char *key;
        char *val;

        trim_line(line);
        if (!line[0] || line[0] == '#' || line[0] == ';' || line[0] == '[') {
            continue;
        }
        eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        key = line;
        val = eq + 1;
        while (*key == ' ' || *key == '\t') key++;
        trim_line(key);
        while (*val == ' ' || *val == '\t') val++;

        if (strcmp(key, "portable") == 0) {
            seen[CFG_KEY_PORTABLE] = 1;
        } else if (strcmp(key, "autosave") == 0) {
            c->autosave = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_AUTOSAVE] = 1;
        } else if (strcmp(key, "post_ending_hplus") == 0) {
            c->post_ending_hplus = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_POST_ENDING_HPLUS] = 1;
        } else if (strcmp(key, "cd_load_speed") == 0) {
            if (SDL_strcasecmp(val, "instant") == 0) {
                c->cd_load_speed = AC_CD_SPEED_INSTANT;
            } else if (SDL_strcasecmp(val, "fast") == 0 || SDL_strcasecmp(val, "4x") == 0) {
                c->cd_load_speed = AC_CD_SPEED_FAST;
            } else if (SDL_strcasecmp(val, "medium") == 0 || SDL_strcasecmp(val, "2x") == 0) {
                c->cd_load_speed = AC_CD_SPEED_MEDIUM;
            } else if (SDL_strcasecmp(val, "ps1") == 0 || SDL_strcasecmp(val, "original") == 0 ||
                       SDL_strcasecmp(val, "1x") == 0) {
                c->cd_load_speed = AC_CD_SPEED_PS1;
            } else {
                c->cd_load_speed = clamp_int(atoi(val), 0, AC_CD_SPEED_COUNT - 1);
            }
            seen[CFG_KEY_CD_LOAD_SPEED] = 1;
        } else if (strcmp(key, "disc_image") == 0) {
            snprintf(c->disc_image, sizeof(c->disc_image), "%s", val);
            seen[CFG_KEY_DISC_IMAGE] = 1;
        } else if (strcmp(key, "ui_lang") == 0) {
            Host_ConfigSetUiLocale(c, val);
            seen[CFG_KEY_UI_LANG] = 1;
        } else if (strcmp(key, "fmv_lang") == 0) {
            Host_ConfigSetFmvLocale(c, val);
            seen[CFG_KEY_FMV_LANG] = 1;
        } else if (strcmp(key, "gpu_renderer") == 0) {
            c->gpu_renderer = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_GPU_RENDERER] = 1;
        } else if (strcmp(key, "scale") == 0) {
            if (SDL_strcasecmp(val, "auto") == 0) {
                c->scale = 0;
            } else {
                c->scale = clamp_int(atoi(val), 0, 12);
            }
            seen[CFG_KEY_SCALE] = 1;
        } else if (strcmp(key, "scale_filter") == 0) {
            c->scale_filter = clamp_int(atoi(val), 0, 2);
            seen[CFG_KEY_SCALE_FILTER] = 1;
        } else if (strcmp(key, "movie_filter") == 0) {
            c->movie_filter = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MOVIE_FILTER] = 1;
        } else if (strcmp(key, "wide") == 0) {
            c->wide = clamp_int(atoi(val), 0, 3);
            seen[CFG_KEY_WIDE] = 1;
        } else if (strcmp(key, "ui_aspect") == 0) {
            if (SDL_strcasecmp(val, "auto") == 0) {
                c->ui_aspect = AC_UI_ASPECT_AUTO;
            } else if (strcmp(val, "4:3") == 0) {
                c->ui_aspect = AC_UI_ASPECT_4_3;
            } else if (strcmp(val, "16:10") == 0) {
                c->ui_aspect = AC_UI_ASPECT_16_10;
            } else if (strcmp(val, "16:9") == 0) {
                c->ui_aspect = AC_UI_ASPECT_16_9;
            } else if (strcmp(val, "21:9") == 0) {
                c->ui_aspect = AC_UI_ASPECT_21_9;
            } else {
                c->ui_aspect = clamp_int(atoi(val), 0, AC_UI_ASPECT_COUNT - 1);
            }
            seen[CFG_KEY_UI_ASPECT] = 1;
        } else if (strcmp(key, "pgxp") == 0) {
            c->pgxp = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_PGXP] = 1;
        } else if (strcmp(key, "pgxp_tex") == 0) {
            c->pgxp_tex = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_PGXP_TEX] = 1;
        } else if (strcmp(key, "pgxp_zbuf") == 0) {
            c->pgxp_zbuf = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_PGXP_ZBUF] = 1;
        } else if (strcmp(key, "mipmaps") == 0) {
            c->mipmaps = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MIPMAPS] = 1;
        } else if (strcmp(key, "anisotropy") == 0) {
            int av = atoi(val);
            if (av >= 16) c->anisotropy = 16;
            else if (av >= 8) c->anisotropy = 8;
            else if (av >= 4) c->anisotropy = 4;
            else if (av >= 2) c->anisotropy = 2;
            else c->anisotropy = 1;
            seen[CFG_KEY_ANISOTROPY] = 1;
        } else if (strcmp(key, "msaa") == 0) {
            int mv = atoi(val);
            if (mv >= 8) c->msaa = 8;
            else if (mv >= 4) c->msaa = 4;
            else if (mv >= 2) c->msaa = 2;
            else c->msaa = 1;
            seen[CFG_KEY_MSAA] = 1;
        } else if (strcmp(key, "hd_textures") == 0) {
            c->hd_textures = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_HD_TEXTURES] = 1;
        } else if (strcmp(key, "dump_textures") == 0) {
            c->dump_textures = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_DUMP_TEXTURES] = 1;
        } else if (strcmp(key, "true_color") == 0) {
            c->true_color = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_TRUE_COLOR] = 1;
        } else if (strcmp(key, "textures_dir") == 0) {
            snprintf(c->textures_dir, sizeof(c->textures_dir), "%s", val);
            seen[CFG_KEY_TEXTURES_DIR] = 1;
        } else if (strcmp(key, "unlock_draw_distance") == 0) {
            c->unlock_draw_distance = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_UNLOCK_DRAW_DISTANCE] = 1;
        } else if (strcmp(key, "sharpen") == 0) {
            c->sharpen = clamp_int(atoi(val), 0, 100);
            seen[CFG_KEY_SHARPEN] = 1;
        } else if (strcmp(key, "scanlines") == 0) {
            c->scanlines = clamp_int(atoi(val), 0, 3);
            seen[CFG_KEY_SCANLINES] = 1;
        } else if (strcmp(key, "filter_preset") == 0) {
            snprintf(c->filter_preset, sizeof(c->filter_preset), "%s", val);
            seen[CFG_KEY_FILTER_PRESET] = 1;
        } else if (strcmp(key, "filter_res") == 0) {
            c->filter_res = clamp_int(atoi(val), 0, AC_FILTER_RES_COUNT - 1);
            seen[CFG_KEY_FILTER_RES] = 1;
        } else if (strcmp(key, "filters_dir") == 0) {
            snprintf(c->filters_dir, sizeof(c->filters_dir), "%s", val);
            seen[CFG_KEY_FILTERS_DIR] = 1;
        } else if (strcmp(key, "framerate") == 0) {
            c->framerate = clamp_int(atoi(val), 0, AC_FPS_COUNT - 1);
            seen[CFG_KEY_FRAMERATE] = 1;
        } else if (strcmp(key, "ps1_slowdown") == 0) {
            c->ps1_slowdown = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_PS1_SLOWDOWN] = 1;
        } else if (strcmp(key, "smooth_60fps") == 0) {
            legacy_smooth = atoi(val) != 0;
        } else if (strcmp(key, "lock_30fps") == 0) {
            legacy_lock30 = atoi(val) != 0;
        } else if (strcmp(key, "fullscreen") == 0) {
            c->fullscreen = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_FULLSCREEN] = 1;
        } else if (strcmp(key, "vsync") == 0) {
            c->vsync = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_VSYNC] = 1;
        } else if (strcmp(key, "skip_startup_fmvs") == 0) {
            c->skip_startup_fmvs = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_SKIP_STARTUP_FMVS] = 1;
        } else if (strcmp(key, "skip_startup_all") == 0) {
            c->skip_startup_all = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_SKIP_STARTUP_ALL] = 1;
        } else if (strcmp(key, "skip_fmvs") == 0) {
            c->skip_fmvs = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_SKIP_FMVS] = 1;
        } else if (strcmp(key, "custom_cutscenes") == 0) {
            c->custom_cutscenes = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_CUSTOM_CUTSCENES] = 1;
        } else if (strcmp(key, "cutscenes_dir") == 0) {
            snprintf(c->cutscenes_dir, sizeof(c->cutscenes_dir), "%s", val);
            seen[CFG_KEY_CUTSCENES_DIR] = 1;
        } else if (strcmp(key, "camera_step") == 0) {
            c->camera_step = clamp_int(atoi(val), 0, 4);
            seen[CFG_KEY_CAMERA_STEP] = 1;
        } else if (strcmp(key, "deadzone_pct") == 0) {
            c->deadzone_pct = clamp_int(atoi(val), 0, 50);
            seen[CFG_KEY_DEADZONE_PCT] = 1;
        } else if (strcmp(key, "analog_curve") == 0) {
            c->analog_curve = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_ANALOG_CURVE] = 1;
        } else if (strcmp(key, "analog_360") == 0) {
            c->analog_360 = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_ANALOG_360] = 1;
        } else if (strcmp(key, "vibration") == 0) {
            c->vibration = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_VIBRATION] = 1;
        } else if (strcmp(key, "mouse_aim") == 0) {
            c->mouse_aim = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MOUSE_AIM] = 1;
        } else if (strcmp(key, "mouse_sens") == 0) {
            c->mouse_sens = clamp_int(atoi(val), 1, 30);
            seen[CFG_KEY_MOUSE_SENS] = 1;
        } else if (strcmp(key, "mouse_invert_y") == 0) {
            c->mouse_invert_y = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MOUSE_INVERT_Y] = 1;
        } else if (strncmp(key, "kb_", 3) == 0) {
            int bi;
            for (bi = 0; bi < AC_KBM_ACT_COUNT; bi++) {
                if (strcmp(key, k_kbm_ini_keys[bi]) == 0) {
                    c->kbm_binds[bi] = Host_KbmParseBind(val);
                    seen[CFG_KEY_KB_FORWARD + bi] = 1;
                    break;
                }
            }
        } else if (strcmp(key, "stick_enabled") == 0) {
            c->stick_enabled = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_STICK_ENABLED] = 1;
        } else if (strcmp(key, "stick_deadzone_pct") == 0) {
            c->stick_deadzone_pct = clamp_int(atoi(val), 0, 50);
            seen[CFG_KEY_STICK_DEADZONE_PCT] = 1;
        } else if (strcmp(key, "stick_twist_deadzone_pct") == 0) {
            c->stick_twist_deadzone_pct = clamp_int(atoi(val), 0, 50);
            seen[CFG_KEY_STICK_TWIST_DEADZONE_PCT] = 1;
        } else if (strcmp(key, "stick_curve") == 0) {
            c->stick_curve = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_STICK_CURVE] = 1;
        } else if (strcmp(key, "stick_invert_y") == 0) {
            c->stick_invert_y = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_STICK_INVERT_Y] = 1;
        } else if (strcmp(key, "stick_twist_enabled") == 0) {
            c->stick_twist_enabled = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_STICK_TWIST_ENABLED] = 1;
        } else if (strcmp(key, "stick_throttle_mode") == 0) {
            if (SDL_strcasecmp(val, "off") == 0) {
                c->stick_throttle_mode = AC_STICK_THROTTLE_OFF;
            } else if (SDL_strcasecmp(val, "move") == 0 || SDL_strcasecmp(val, "fwd/back") == 0) {
                c->stick_throttle_mode = AC_STICK_THROTTLE_MOVE;
            } else if (SDL_strcasecmp(val, "forward") == 0 || SDL_strcasecmp(val, "fwd") == 0) {
                c->stick_throttle_mode = AC_STICK_THROTTLE_FORWARD;
            } else {
                c->stick_throttle_mode = clamp_int(atoi(val), 0, AC_STICK_THROTTLE_COUNT - 1);
            }
            seen[CFG_KEY_STICK_THROTTLE_MODE] = 1;
        } else if (strcmp(key, "stick_sens") == 0) {
            c->stick_sens = clamp_int(atoi(val), 1, 20);
            seen[CFG_KEY_STICK_SENS] = 1;
        } else if (strncmp(key, "stick_", 6) == 0) {
            int si;
            for (si = 0; si < AC_STICK_ACT_COUNT; si++) {
                if (strcmp(key, k_stick_ini_keys[si]) == 0) {
                    c->stick_binds[si] = Host_StickParseBind(val);
                    seen[CFG_KEY_STICK_FORWARD + si] = 1;
                    break;
                }
            }
        } else if (strcmp(key, "master_volume") == 0) {
            c->master_volume = clamp_int(atoi(val), 0, 100);
            seen[CFG_KEY_MASTER_VOLUME] = 1;
        } else if (strcmp(key, "hq_spu_audio") == 0) {
            c->hq_spu_audio = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_HQ_SPU_AUDIO] = 1;
        } else if (strcmp(key, "voice_lang") == 0) {
            if ((val[0] >= '0' && val[0] <= '9') || val[0] == '-') {
                int vl = clamp_int(atoi(val), 0, 1);
                Host_ConfigSetVoiceLocale(c, vl ? "jp" : "en");
            } else {
                Host_ConfigSetVoiceLocale(c, val);
            }
            seen[CFG_KEY_VOICE_LANG] = 1;
        } else if (strcmp(key, "sub_lang") == 0) {
            if ((val[0] >= '0' && val[0] <= '9') || val[0] == '-') {
                int sl = clamp_int(atoi(val), 0, 2);
                Host_ConfigSetSubLocale(c, sl == 0 ? "off" : (sl == 1 ? "en" : "jp"));
            } else {
                Host_ConfigSetSubLocale(c, val);
            }
            seen[CFG_KEY_SUB_LANG] = 1;
        } else if (strcmp(key, "custom_music") == 0) {
            c->custom_music = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_CUSTOM_MUSIC] = 1;
        } else if (strcmp(key, "music_volume") == 0) {
            c->music_volume = clamp_int(atoi(val), 0, 100);
            seen[CFG_KEY_MUSIC_VOLUME] = 1;
        } else if (strcmp(key, "music_shuffle") == 0) {
            c->music_shuffle = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_SHUFFLE] = 1;
        } else if (strcmp(key, "music_loop") == 0) {
            c->music_loop = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_LOOP] = 1;
        } else if (strcmp(key, "music_include_orig") == 0) {
            c->music_include_orig = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_INCLUDE_ORIG] = 1;
        } else if (strcmp(key, "music_live_reload") == 0) {
            c->music_live_reload = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_LIVE_RELOAD] = 1;
        } else if (strcmp(key, "music_seamless_loop") == 0) {
            c->music_seamless_loop = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_SEAMLESS_LOOP] = 1;
        } else if (strcmp(key, "music_crossfade") == 0) {
            c->music_crossfade = clamp_int(atoi(val), 0, 5);
            seen[CFG_KEY_MUSIC_CROSSFADE] = 1;
        } else if (strcmp(key, "music_finish_track") == 0) {
            c->music_finish_track = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_FINISH_TRACK] = 1;
        } else if (strcmp(key, "music_normalize") == 0) {
            c->music_normalize = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_MUSIC_NORMALIZE] = 1;
        } else if (strcmp(key, "music_dir") == 0) {
            snprintf(c->music_dir, sizeof(c->music_dir), "%s", val);
            seen[CFG_KEY_MUSIC_DIR] = 1;
        } else if (strcmp(key, "cheats_enabled") == 0) {
            c->cheats_enabled = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_CHEATS_ENABLED] = 1;
        } else if (strcmp(key, "cheat_flags") == 0) {
            c->cheat_flags = (unsigned int)strtoul(val, NULL, 0);
        } else if (strcmp(key, "cheat_max_credits") == 0) {
            set_cheat_bit(c, AC_CHEAT_CREDITS, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_CREDITS] = 1;
        } else if (strcmp(key, "cheat_infinite_ap") == 0) {
            set_cheat_bit(c, AC_CHEAT_ARMOR, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_ARMOR] = 1;
        } else if (strcmp(key, "cheat_infinite_energy") == 0) {
            set_cheat_bit(c, AC_CHEAT_ENERGY, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_ENERGY] = 1;
        } else if (strcmp(key, "cheat_infinite_ammo") == 0) {
            set_cheat_bit(c, AC_CHEAT_AMMO, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_AMMO] = 1;
        } else if (strcmp(key, "cheat_unlock_all_parts") == 0) {
            set_cheat_bit(c, AC_CHEAT_PARTS, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_PARTS] = 1;
        } else if (strcmp(key, "cheat_human_plus") == 0) {
            set_cheat_bit(c, AC_CHEAT_PLUS, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_PLUS] = 1;
        } else if (strcmp(key, "cheat_unlimited_time") == 0) {
            set_cheat_bit(c, AC_CHEAT_TIME, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_TIME] = 1;
        } else if (strcmp(key, "cheat_weak_enemies") == 0) {
            set_cheat_bit(c, AC_CHEAT_WEAK, atoi(val) != 0);
            seen[CFG_KEY_CHEAT_WEAK] = 1;
        } else if (strcmp(key, "lan_port") == 0) {
            int p = atoi(val);
            c->lan_port = (p > 0 && p <= 65535) ? p : HOST_SIO_DEFAULT_PORT;
            seen[CFG_KEY_LAN_PORT] = 1;
        } else if (strcmp(key, "lan_host_ip") == 0) {
            snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "%s", val[0] ? val : "127.0.0.1");
            seen[CFG_KEY_LAN_HOST_IP] = 1;
        } else if (strcmp(key, "lan_rollback") == 0) {
            c->lan_rollback = clamp_int(atoi(val), 0, AC_NETCODE_COUNT - 1);
            seen[CFG_KEY_LAN_ROLLBACK] = 1;
        } else if (strcmp(key, "lan_input_delay") == 0) {
            if (SDL_strcasecmp(val, "auto") == 0) {
                c->lan_input_delay = -1;
            } else {
                c->lan_input_delay = clamp_int(atoi(val), -1, 4);
            }
            seen[CFG_KEY_LAN_INPUT_DELAY] = 1;
        } else if (strcmp(key, "lan_netgraph") == 0) {
            c->lan_netgraph = clamp_int(atoi(val), 0, AC_NETGRAPH_COUNT - 1);
            seen[CFG_KEY_LAN_NETGRAPH] = 1;
        } else if (strcmp(key, "vs_auto_p2") == 0) {
            c->vs_auto_p2 = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_VS_AUTO_P2] = 1;
        } else if (strcmp(key, "vs_all_maps") == 0) {
            c->vs_all_maps = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_VS_ALL_MAPS] = 1;
        } else if (strcmp(key, "vs_autoload_save") == 0) {
            c->vs_autoload_save = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_VS_AUTOLOAD_SAVE] = 1;
        } else if (strcmp(key, "vs_link_map") == 0) {
            c->vs_link_map = clamp_int(atoi(val), 0, 9);
            seen[CFG_KEY_VS_LINK_MAP] = 1;
        } else if (strcmp(key, "vs_stage_mode") == 0) {
            c->vs_stage_mode = clamp_int(atoi(val), 0, 2);
            seen[CFG_KEY_VS_STAGE_MODE] = 1;
        } else if (strcmp(key, "vs_time_limit") == 0) {
            c->vs_time_limit = clamp_int(atoi(val), 0, 2);
            seen[CFG_KEY_VS_TIME_LIMIT] = 1;
        } else if (strcmp(key, "emblem_tools") == 0) {
            c->emblem_tools = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_TOOLS] = 1;
        } else if (strcmp(key, "emblem_undo") == 0) {
            c->emblem_undo = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_UNDO] = 1;
        } else if (strcmp(key, "emblem_mirror") == 0) {
            c->emblem_mirror = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_MIRROR] = 1;
        } else if (strcmp(key, "emblem_pick") == 0) {
            c->emblem_pick = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_PICK] = 1;
        } else if (strcmp(key, "emblem_pan") == 0) {
            c->emblem_pan = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_PAN] = 1;
        } else if (strcmp(key, "emblem_grid") == 0) {
            c->emblem_grid = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_GRID] = 1;
        } else if (strcmp(key, "emblem_hint") == 0) {
            c->emblem_hint = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_HINT] = 1;
        } else if (strcmp(key, "emblem_samples") == 0) {
            c->emblem_samples = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_SAMPLES] = 1;
        } else if (strcmp(key, "emblem_import") == 0) {
            c->emblem_import = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_IMPORT] = 1;
        } else if (strcmp(key, "emblem_library") == 0) {
            c->emblem_library = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_EMBLEM_LIBRARY] = 1;
        } else if (strcmp(key, "emblem_folder") == 0) {
            snprintf(c->emblem_folder, sizeof(c->emblem_folder), "%s", val);
            seen[CFG_KEY_EMBLEM_FOLDER] = 1;
        } else if (strcmp(key, "touch_controls") == 0) {
            if (SDL_strcasecmp(val, "auto") == 0) {
                c->touch_controls = AC_TOUCH_AUTO;
            } else if (SDL_strcasecmp(val, "on") == 0) {
                c->touch_controls = AC_TOUCH_ON;
            } else if (SDL_strcasecmp(val, "off") == 0) {
                c->touch_controls = AC_TOUCH_OFF;
            } else {
                c->touch_controls = clamp_int(atoi(val), 0, AC_TOUCH_MODE_COUNT - 1);
            }
            seen[CFG_KEY_TOUCH_CONTROLS] = 1;
        } else if (strcmp(key, "touch_look") == 0) {
            c->touch_look = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_TOUCH_LOOK] = 1;
        } else if (strcmp(key, "touch_haptics") == 0) {
            c->touch_haptics = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_TOUCH_HAPTICS] = 1;
        } else if (strcmp(key, "diag_log") == 0) {
            c->diag_log = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_DIAG_LOG] = 1;
        } else if (strcmp(key, "diag_input") == 0) {
            c->diag_input = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_DIAG_INPUT] = 1;
        } else if (strcmp(key, "diag_collision") == 0) {
            c->diag_collision = clamp_int(atoi(val), 0, 1);
            seen[CFG_KEY_DIAG_COLLISION] = 1;
        }
    }
    fclose(fp);
    if (!seen[CFG_KEY_FRAMERATE]) {
        if (legacy_smooth == 1) {
            c->framerate = AC_FPS_60;
        } else if (legacy_smooth == 0) {
            c->framerate = (legacy_lock30 == 1) ? AC_FPS_30 : AC_FPS_ORIGINAL;
        }
    }
    {
        int k;
        for (k = 0; k < CFG_KEY_COUNT; k++) {
            if (!seen[k]) {
                all_seen = 0;
                break;
            }
        }
    }
    g_needs_write = !all_seen;
    printf("[config] loaded %s (scale=%d wide=%d pgxp=%d cam=%d dz=%d)\n",
           path, c->scale, c->wide, c->pgxp, c->camera_step, c->deadzone_pct);
    fflush(stdout);
    return 1;
}

int Host_ConfigSave(void) {
    AcConfig *c = Host_Config();
    char path[1200];
    FILE *fp;

    config_path(path, sizeof(path));
    fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }
    fprintf(fp, "# Armored Core PC settings\n");
    fprintf(fp, "\n[System]\n");
    fprintf(fp, "# Store settings, achievements, and saves next to the binary\n");
    fprintf(fp, "portable=%d\n", Host_IsPortable() ? 1 : 0);
    fprintf(fp, "# Autosave active save slot when returning to the Nest from submenus or missions (0/1)\n");
    fprintf(fp, "autosave=%d\n", c->autosave ? 1 : 0);
    fprintf(fp, "# Allow Human Plus -50,000 C debt resets after clearing the game (0/1)\n");
    fprintf(fp, "post_ending_hplus=%d\n", c->post_ending_hplus ? 1 : 0);
    fprintf(fp, "# CD / menu loading speed: 0 = Instant, 1 = Fast (4x), 2 = Medium (2x), 3 = PS1 (1x)\n");
    fprintf(fp, "cd_load_speed=%d\n", clamp_int(c->cd_load_speed, 0, AC_CD_SPEED_COUNT - 1));
    fprintf(fp, "# Optional direct disc image (.chd, .cue, or .bin) to read instead of extracted assets/ac1/\n");
    fprintf(fp, "disc_image=%s\n", c->disc_image);
    fprintf(fp, "# Menu/UI language code (en, jp, or installed assets/ac1/locale/<code>/)\n");
    fprintf(fp, "ui_lang=%s\n", c->ui_locale[0] ? c->ui_locale : "en");
    fprintf(fp, "# FMV movie language code (auto = match dub/UI, en, jp, or installed assets/ac1/locale/<code>/)\n");
    fprintf(fp, "fmv_lang=%s\n", c->fmv_locale[0] ? c->fmv_locale : "auto");

    fprintf(fp, "\n[Display]\n");
    fprintf(fp, "# GPU-accelerated Vulkan HD renderer for 2x+ or 16:9 (1 = Vulkan GPU, 0 = Software CPU)\n");
    fprintf(fp, "gpu_renderer=%d\n", c->gpu_renderer ? 1 : 0);
    fprintf(fp, "# Resolution scale (0 = Auto, 1..12)\n");
    fprintf(fp, "scale=%d\n", clamp_int(c->scale, 0, 12));
    fprintf(fp, "# Output scaling filter: 0 = Nearest, 1 = Pixel Art, 2 = Linear\n");
    fprintf(fp, "scale_filter=%d\n", clamp_int(c->scale_filter, 0, 2));
    fprintf(fp, "# Movie scaling filter: 0 = Nearest, 1 = Linear\n");
    fprintf(fp, "movie_filter=%d\n", c->movie_filter ? 1 : 0);
    fprintf(fp, "# Aspect ratio: 0 = 4:3, 1 = 16:9, 2 = 16:10, 3 = 21:9\n");
    fprintf(fp, "wide=%d\n", clamp_int(c->wide, 0, 3));
    fprintf(fp, "# UI/HUD aspect ratio: 0 = Auto (match screen), 1 = 4:3, 2 = 16:10, 3 = 16:9, 4 = 21:9\n");
    fprintf(fp, "ui_aspect=%d\n", clamp_int(c->ui_aspect, 0, AC_UI_ASPECT_COUNT - 1));
    fprintf(fp, "# PGXP geometry precision (0/1)\n");
    fprintf(fp, "pgxp=%d\n", c->pgxp ? 1 : 0);
    fprintf(fp, "# Perspective-correct 3D textures to fix PS1 texture warping (0/1)\n");
    fprintf(fp, "pgxp_tex=%d\n", c->pgxp_tex ? 1 : 0);
    fprintf(fp, "# Reversed-Z depth buffer for opaque 3D polygons to fix overlap flicker (0/1)\n");
    fprintf(fp, "pgxp_zbuf=%d\n", c->pgxp_zbuf ? 1 : 0);
    fprintf(fp, "# Generate Vulkan mipmaps for decoded 3D textures (0/1)\n");
    fprintf(fp, "mipmaps=%d\n", c->mipmaps ? 1 : 0);
    fprintf(fp, "# Hardware anisotropic filtering level: 1 (Off), 2, 4, 8, or 16\n");
    fprintf(fp, "anisotropy=%d\n", c->anisotropy >= 16 ? 16 : (c->anisotropy >= 8 ? 8 : (c->anisotropy >= 4 ? 4 : (c->anisotropy >= 2 ? 2 : 1))));
    fprintf(fp, "# Hardware MSAA (Vulkan GPU renderer): 1 (Off), 2, 4, or 8\n");
    fprintf(fp, "msaa=%d\n", c->msaa >= 8 ? 8 : (c->msaa >= 4 ? 4 : (c->msaa >= 2 ? 2 : 1)));
    fprintf(fp, "# Load hash-based HD replacement PNG packs from textures_dir or textures/ (0/1)\n");
    fprintf(fp, "hd_textures=%d\n", c->hd_textures ? 1 : 0);
    fprintf(fp, "# Dump seen VRAM textures as PNGs into <textures_dir>/dumps/ (0/1)\n");
    fprintf(fp, "dump_textures=%d\n", c->dump_textures ? 1 : 0);
    fprintf(fp, "# Color depth: 0 = PS1 15-bit (dithered), 1 = 24-bit true color\n");
    fprintf(fp, "true_color=%d\n", c->true_color ? 1 : 0);
    fprintf(fp, "# Optional override folder for HD texture packs (empty = companion textures/ or data dir)\n");
    fprintf(fp, "textures_dir=%s\n", c->textures_dir);
    fprintf(fp, "# Unlock draw distance to remove terrain, enemy, and object pop-in (0/1)\n");
    fprintf(fp, "unlock_draw_distance=%d\n", c->unlock_draw_distance ? 1 : 0);
    fprintf(fp, "# Sharpening (0..100)\n");
    fprintf(fp, "sharpen=%d\n", clamp_int(c->sharpen, 0, 100));
    fprintf(fp, "# Scanlines: 0 = Off, 1 = Light, 2 = Medium, 3 = Strong\n");
    fprintf(fp, "scanlines=%d\n", clamp_int(c->scanlines, 0, 3));
    fprintf(fp, "# RetroArch .slangp shader preset (relative to filters_dir or full path; empty = Off)\n");
    fprintf(fp, "filter_preset=%s\n", c->filter_preset);
    fprintf(fp, "# Shader input resolution: 0 = Native 1x (240p CRT), 1 = 2x (480p), 2 = Viewport\n");
    fprintf(fp, "filter_res=%d\n", clamp_int(c->filter_res, 0, AC_FILTER_RES_COUNT - 1));
    fprintf(fp, "# Optional override folder for .slangp shader presets (empty = companion filters/ or data dir)\n");
    fprintf(fp, "filters_dir=%s\n", c->filters_dir);
    fprintf(fp, "# Frame rate: 0 = Original, 1 = 30 FPS, 2 = 60 FPS, 3 = 120 FPS, 4 = Unlocked\n");
    fprintf(fp, "framerate=%d\n", clamp_int(c->framerate, 0, AC_FPS_COUNT - 1));
    fprintf(fp, "# Emulate PS1 hardware slowdown in Original framerate mode (0/1)\n");
    fprintf(fp, "ps1_slowdown=%d\n", c->ps1_slowdown ? 1 : 0);
    fprintf(fp, "# Fullscreen window (0/1)\n");
    fprintf(fp, "fullscreen=%d\n", c->fullscreen ? 1 : 0);
    fprintf(fp, "# VSync (0/1)\n");
    fprintf(fp, "vsync=%d\n", c->vsync ? 1 : 0);
    fprintf(fp, "# Skip startup intro FMVs only; title screen idle and ending FMVs still play (0/1)\n");
    fprintf(fp, "skip_startup_fmvs=%d\n", c->skip_startup_fmvs ? 1 : 0);
    fprintf(fp, "# Skip Agetec splash, startup FMVs, and Push Start screen straight to main menu (0/1)\n");
    fprintf(fp, "skip_startup_all=%d\n", c->skip_startup_all ? 1 : 0);
    fprintf(fp, "# Skip FMVs (0/1)\n");
    fprintf(fp, "skip_fmvs=%d\n", c->skip_fmvs ? 1 : 0);
    fprintf(fp, "# Load replacement cutscenes from cutscenes_dir or companion cutscenes/ (0/1)\n");
    fprintf(fp, "custom_cutscenes=%d\n", c->custom_cutscenes ? 1 : 0);
    fprintf(fp, "# Optional override folder for custom cutscenes (empty = companion cutscenes/)\n");
    fprintf(fp, "cutscenes_dir=%s\n", c->cutscenes_dir);
    fprintf(fp, "# Chase camera distance step: 0 = 100%%, 1 = 125%%, 2 = 150%%, 3 = 175%%, 4 = 200%%\n");
    fprintf(fp, "camera_step=%d\n", clamp_int(c->camera_step, 0, 4));

    fprintf(fp, "\n[Controls]\n");
    fprintf(fp, "# Stick deadzone percent (0..50)\n");
    fprintf(fp, "deadzone_pct=%d\n", clamp_int(c->deadzone_pct, 0, 50));
    fprintf(fp, "# Analog response curve: 0 = Linear, 1 = Blended quadratic\n");
    fprintf(fp, "analog_curve=%d\n", c->analog_curve ? 1 : 0);
    fprintf(fp, "# Analog movement mode: 0 = Original 8-way, 1 = 360-degree analog\n");
    fprintf(fp, "analog_360=%d\n", c->analog_360 ? 1 : 0);
    fprintf(fp, "# Controller vibration / rumble (0/1)\n");
    fprintf(fp, "vibration=%d\n", c->vibration ? 1 : 0);
    fprintf(fp, "# Decoupled mouse aim (0 = Off, 1 = On)\n");
    fprintf(fp, "mouse_aim=%d\n", c->mouse_aim ? 1 : 0);
    fprintf(fp, "# Mouse look sensitivity step (1..30 -> 10%%..300%%)\n");
    fprintf(fp, "mouse_sens=%d\n", clamp_int(c->mouse_sens, 1, 30));
    fprintf(fp, "# Invert mouse vertical look (0/1)\n");
    fprintf(fp, "mouse_invert_y=%d\n", c->mouse_invert_y ? 1 : 0);
    fprintf(fp, "# Remappable keyboard/mouse combat binds\n");
    {
        int bi;
        char bname[32];
        for (bi = 0; bi < AC_KBM_ACT_COUNT; bi++) {
            Host_KbmBindName(c->kbm_binds[bi], bname, sizeof(bname));
            fprintf(fp, "%s=%s\n", k_kbm_ini_keys[bi], bname);
        }
    }

    fprintf(fp, "\n[FlightStick]\n");
    fprintf(fp, "# Enable flight stick support for T.16000M / SDL flight sticks (0/1)\n");
    fprintf(fp, "stick_enabled=%d\n", c->stick_enabled ? 1 : 0);
    fprintf(fp, "# Main stick X/Y radial deadzone percent (0..50)\n");
    fprintf(fp, "stick_deadzone_pct=%d\n", clamp_int(c->stick_deadzone_pct, 0, 50));
    fprintf(fp, "# Twist rudder Rz deadzone percent (0..50)\n");
    fprintf(fp, "stick_twist_deadzone_pct=%d\n", clamp_int(c->stick_twist_deadzone_pct, 0, 50));
    fprintf(fp, "# Flight stick response curve: 0 = Linear, 1 = Blended quadratic\n");
    fprintf(fp, "stick_curve=%d\n", c->stick_curve ? 1 : 0);
    fprintf(fp, "# Invert pitch look on flight stick (0/1)\n");
    fprintf(fp, "stick_invert_y=%d\n", c->stick_invert_y ? 1 : 0);
    fprintf(fp, "# Enable twist rudder axis (0/1)\n");
    fprintf(fp, "stick_twist_enabled=%d\n", c->stick_twist_enabled ? 1 : 0);
    fprintf(fp, "# Throttle slider mode: 0 = Off, 1 = Fwd/Back (centered), 2 = Forward only\n");
    fprintf(fp, "stick_throttle_mode=%d\n", clamp_int(c->stick_throttle_mode, 0, AC_STICK_THROTTLE_COUNT - 1));
    fprintf(fp, "# Flight stick analog sensitivity step (1..20 -> 10%%..200%%)\n");
    fprintf(fp, "stick_sens=%d\n", clamp_int(c->stick_sens, 1, 20));
    fprintf(fp, "# Remappable flight stick combat binds\n");
    {
        int si;
        char sname[32];
        for (si = 0; si < AC_STICK_ACT_COUNT; si++) {
            Host_StickBindName(c->stick_binds[si], sname, sizeof(sname));
            fprintf(fp, "%s=%s\n", k_stick_ini_keys[si], sname);
        }
    }

    fprintf(fp, "\n[Audio]\n");
    fprintf(fp, "# Master volume (0..100)\n");
    fprintf(fp, "master_volume=%d\n", clamp_int(c->master_volume, 0, 100));
    fprintf(fp, "# High-quality cubic SPU interpolation: 0 = Retail PS1 Gaussian, 1 = HQ Cubic\n");
    fprintf(fp, "hq_spu_audio=%d\n", c->hq_spu_audio ? 1 : 0);
    fprintf(fp, "# Voice dub language code (en, jp, or installed assets/ac1/locale/<code>/)\n");
    fprintf(fp, "voice_lang=%s\n", c->voice_locale[0] ? c->voice_locale : (c->voice_lang ? "jp" : "en"));
    fprintf(fp, "# In-mission subtitle language code (off, en, jp, or installed assets/ac1/locale/<code>/)\n");
    fprintf(fp, "sub_lang=%s\n", c->sub_locale[0] ? c->sub_locale : (c->sub_lang == 0 ? "off" : (c->sub_lang == 2 ? "jp" : "en")));
    fprintf(fp, "# Load replacement music from music_dir or companion music/ (0/1)\n");
    fprintf(fp, "custom_music=%d\n", c->custom_music ? 1 : 0);
    fprintf(fp, "# Custom music volume (0..100)\n");
    fprintf(fp, "music_volume=%d\n", clamp_int(c->music_volume, 0, 100));
    fprintf(fp, "# Shuffle multi-track music pools (0/1)\n");
    fprintf(fp, "music_shuffle=%d\n", c->music_shuffle ? 1 : 0);
    fprintf(fp, "# Loop custom music tracks (0/1)\n");
    fprintf(fp, "music_loop=%d\n", c->music_loop ? 1 : 0);
    fprintf(fp, "# Include original disc/Nest track in random music rotation (0/1)\n");
    fprintf(fp, "music_include_orig=%d\n", c->music_include_orig ? 1 : 0);
    fprintf(fp, "# Reload active music file if added or modified while playing (0/1)\n");
    fprintf(fp, "music_live_reload=%d\n", c->music_live_reload ? 1 : 0);
    fprintf(fp, "# Crossfade loop seam when repeating a single music track (0/1)\n");
    fprintf(fp, "music_seamless_loop=%d\n", c->music_seamless_loop ? 1 : 0);
    fprintf(fp, "# Crossfade duration when switching music tracks in seconds (0..5)\n");
    fprintf(fp, "music_crossfade=%d\n", clamp_int(c->music_crossfade, 0, 5));
    fprintf(fp, "# Finish current replacement music track before switching slots (0/1)\n");
    fprintf(fp, "music_finish_track=%d\n", c->music_finish_track ? 1 : 0);
    fprintf(fp, "# RMS loudness normalization for replacement music tracks (0/1)\n");
    fprintf(fp, "music_normalize=%d\n", c->music_normalize ? 1 : 0);
    fprintf(fp, "# Optional override folder for custom music (empty = companion music/)\n");
    fprintf(fp, "music_dir=%s\n", c->music_dir);

    fprintf(fp, "\n[Cheats]\n");
    fprintf(fp, "# Single-player cheats master toggle, disabled in VS/LAN (0/1)\n");
    fprintf(fp, "cheats_enabled=%d\n", c->cheats_enabled ? 1 : 0);
    fprintf(fp, "cheat_max_credits=%d\n", (c->cheat_flags & AC_CHEAT_CREDITS) ? 1 : 0);
    fprintf(fp, "cheat_infinite_ap=%d\n", (c->cheat_flags & AC_CHEAT_ARMOR) ? 1 : 0);
    fprintf(fp, "cheat_infinite_energy=%d\n", (c->cheat_flags & AC_CHEAT_ENERGY) ? 1 : 0);
    fprintf(fp, "cheat_infinite_ammo=%d\n", (c->cheat_flags & AC_CHEAT_AMMO) ? 1 : 0);
    fprintf(fp, "cheat_unlock_all_parts=%d\n", (c->cheat_flags & AC_CHEAT_PARTS) ? 1 : 0);
    fprintf(fp, "cheat_human_plus=%d\n", (c->cheat_flags & AC_CHEAT_PLUS) ? 1 : 0);
    fprintf(fp, "cheat_unlimited_time=%d\n", (c->cheat_flags & AC_CHEAT_TIME) ? 1 : 0);
    fprintf(fp, "cheat_weak_enemies=%d\n", (c->cheat_flags & AC_CHEAT_WEAK) ? 1 : 0);

    fprintf(fp, "\n[LinkVS]\n");
    fprintf(fp, "# Default TCP port for LAN VS (1..65535); UDP rollback uses the same port when free\n");
    fprintf(fp, "lan_port=%d\n", (c->lan_port > 0 && c->lan_port <= 65535) ? c->lan_port : HOST_SIO_DEFAULT_PORT);
    fprintf(fp, "# Default host IP address for joining LAN VS\n");
    fprintf(fp, "lan_host_ip=%s\n", c->lan_host_ip[0] ? c->lan_host_ip : "127.0.0.1");
    fprintf(fp, "# Netcode mode: 0 = Original TCP lockstep, 1 = Rollback (UDP), 2 = Fast Rollback (no pacing nudge)\n");
    fprintf(fp, "lan_rollback=%d\n", clamp_int(c->lan_rollback, 0, AC_NETCODE_COUNT - 1));
    fprintf(fp, "# Local input delay in combat ticks: -1 = Auto (from probe RTT), 0..4 = Fixed (~45 ms each)\n");
    fprintf(fp, "lan_input_delay=%d\n", clamp_int(c->lan_input_delay, -1, 4));
    fprintf(fp, "# Link VS netgraph overlay: 0 = Off, 1 = Compact, 2 = Graph (F3 cycles in-game)\n");
    fprintf(fp, "lan_netgraph=%d\n", clamp_int(c->lan_netgraph, 0, AC_NETGRAPH_COUNT - 1));
    fprintf(fp, "# Assign the AC with fewer equipped parts to Player 2 in Link/Splitscreen VS (0/1)\n");
    fprintf(fp, "vs_auto_p2=%d\n", c->vs_auto_p2 ? 1 : 0);
    fprintf(fp, "# Merge Splitscreen and Link VS into a shared 10-map pool (0 = Original 5, 1 = All 10)\n");
    fprintf(fp, "vs_all_maps=%d\n", c->vs_all_maps ? 1 : 0);
    fprintf(fp, "# Autoload the first save slot when entering Link or Splitscreen VS (0/1)\n");
    fprintf(fp, "vs_autoload_save=%d\n", c->vs_autoload_save ? 1 : 0);
    fprintf(fp, "# Link VS stage index (0..9) used when VS STAGE is set to SELECT\n");
    fprintf(fp, "vs_link_map=%d\n", clamp_int(c->vs_link_map, 0, 9));
    fprintf(fp, "# VS stage selection mode: 0 = Select, 1 = Random, 2 = Turn\n");
    fprintf(fp, "vs_stage_mode=%d\n", clamp_int(c->vs_stage_mode, 0, 2));
    fprintf(fp, "# VS battle time limit: 0 = 2:00, 1 = 5:00, 2 = No Limit\n");
    fprintf(fp, "vs_time_limit=%d\n", clamp_int(c->vs_time_limit, 0, 2));

    fprintf(fp, "\n[Garage]\n");
    fprintf(fp, "# Enable garage emblem editor tools; 0 = original editor (0/1)\n");
    fprintf(fp, "emblem_tools=%d\n", c->emblem_tools ? 1 : 0);
    fprintf(fp, "# Undo and redo: right stick left/right or Ctrl+Z / Ctrl+Y (0/1)\n");
    fprintf(fp, "emblem_undo=%d\n", c->emblem_undo ? 1 : 0);
    fprintf(fp, "# Mirror drawing: R3 or M (0/1)\n");
    fprintf(fp, "emblem_mirror=%d\n", c->emblem_mirror ? 1 : 0);
    fprintf(fp, "# Pick color under cursor: L3 or N (0/1)\n");
    fprintf(fp, "emblem_pick=%d\n", c->emblem_pick ? 1 : 0);
    fprintf(fp, "# Pan zoomed canvas: right stick up/down (0/1)\n");
    fprintf(fp, "emblem_pan=%d\n", c->emblem_pan ? 1 : 0);
    fprintf(fp, "# Pixel grid at 4x and 8x zoom (0/1)\n");
    fprintf(fp, "emblem_grid=%d\n", c->emblem_grid ? 1 : 0);
    fprintf(fp, "# Show button hints below the emblem canvas (0/1)\n");
    fprintf(fp, "emblem_hint=%d\n", c->emblem_hint ? 1 : 0);
    fprintf(fp, "# Extra sample pages for Ravens and mission emblems (0/1)\n");
    fprintf(fp, "emblem_samples=%d\n", c->emblem_samples ? 1 : 0);
    fprintf(fp, "# Import image into emblem via IMPORT menu, Ctrl+O, or drag-and-drop (0/1)\n");
    fprintf(fp, "emblem_import=%d\n", c->emblem_import ? 1 : 0);
    fprintf(fp, "# SAVE menu row and saved emblems sample pages under emblems/ (0/1)\n");
    fprintf(fp, "emblem_library=%d\n", c->emblem_library ? 1 : 0);
    fprintf(fp, "# Last folder used by emblem image browser, under Desktop or Downloads\n");
    fprintf(fp, "emblem_folder=%s\n", c->emblem_folder);

    fprintf(fp, "\n[Touch]\n");
    fprintf(fp, "# On-screen touch controls: 0 = Auto (hide when gamepad connected), 1 = On, 2 = Off\n");
    fprintf(fp, "touch_controls=%d\n", clamp_int(c->touch_controls, 0, AC_TOUCH_MODE_COUNT - 1));
    fprintf(fp, "# Drag open right half of screen to look/aim (0/1)\n");
    fprintf(fp, "touch_look=%d\n", c->touch_look ? 1 : 0);
    fprintf(fp, "# Haptic feedback on touch button press (0/1)\n");
    fprintf(fp, "touch_haptics=%d\n", c->touch_haptics ? 1 : 0);

    fprintf(fp, "\n[Diagnostics]\n");
    fprintf(fp, "# Write diagnostic log file ac1.log next to the binary or data dir (0/1)\n");
    fprintf(fp, "diag_log=%d\n", c->diag_log ? 1 : 0);
    fprintf(fp, "# Log controller mappings, keymaps, and pad state transitions (0/1)\n");
    fprintf(fp, "diag_input=%d\n", c->diag_input ? 1 : 0);
    fprintf(fp, "# Log mission collision grid, spawns, and collision sweeps (0/1)\n");
    fprintf(fp, "diag_collision=%d\n", c->diag_collision ? 1 : 0);

    fclose(fp);
    g_needs_write = 0;
    return 0;
}

void Host_ConfigApply(void) {
    AcConfig *c = Host_Config();
    PsxHd_SetGpu(c->gpu_renderer);
    PsxHd_SetScale(c->scale == 0 ? Host_ResolveAutoScale() : c->scale);
    PsxHd_SetWide(c->wide);
    PsxHd_SetPgxp(c->pgxp);
    PsxHd_SetPgxpTex(c->pgxp_tex);
    PsxHd_SetPgxpZbuf(c->pgxp_zbuf);
    PsxHd_SetMipmaps(c->mipmaps);
    PsxHd_SetAnisotropy(c->anisotropy);
    PsxHd_SetMsaa(c->msaa);
    PsxHd_SetHdTextures(c->hd_textures);
    PsxHd_SetDumpTextures(c->dump_textures);
    PsxHd_SetTrueColor(c->true_color);
    if (c->textures_dir[0]) {
        PsxHd_SetTexturesDir(c->textures_dir);
    } else {
        char exe_tex[1024];
        SDL_PathInfo pi;
        const char *exe_dir = Host_ExeDir();
        const char *data_dir = Host_DataDir();
        snprintf(exe_tex, sizeof(exe_tex), "%stextures", exe_dir ? exe_dir : "");
        if (Host_IsPortable() || (SDL_GetPathInfo(exe_tex, &pi) && pi.type == SDL_PATHTYPE_DIRECTORY)) {
            PsxHd_SetTexturesDir(exe_tex);
        } else {
            char data_tex[1024];
            snprintf(data_tex, sizeof(data_tex), "%stextures", data_dir ? data_dir : "");
            PsxHd_SetTexturesDir(data_tex);
        }
    }
    Gte_PreciseHook = ((c->pgxp || c->pgxp_tex || c->pgxp_zbuf) && PsxHd_On()) ? Pgxp_Record : NULL;
    PsxHd_SetSharpen(c->sharpen);
    if (c->filters_dir[0]) {
        PsxFilter_SetDir(c->filters_dir);
    } else {
        char exe_flt[1024];
        SDL_PathInfo pi;
        const char *exe_dir = Host_ExeDir();
        const char *data_dir = Host_DataDir();
        snprintf(exe_flt, sizeof(exe_flt), "%sfilters", exe_dir ? exe_dir : "");
        if (Host_IsPortable() || (SDL_GetPathInfo(exe_flt, &pi) && pi.type == SDL_PATHTYPE_DIRECTORY)) {
            PsxFilter_SetDir(exe_flt);
        } else {
            char data_flt[1024];
            snprintf(data_flt, sizeof(data_flt), "%sfilters", data_dir ? data_dir : "");
            PsxFilter_SetDir(data_flt);
        }
    }
    PsxFilter_SetPreset(c->filter_preset);
    PsxSpu_SetHqAudio(c->hq_spu_audio);
    Host_InputSetDeadzonePct(c->deadzone_pct);
    Host_InputSetAnalogCurve(c->analog_curve);
    Host_InputSetVibration(c->vibration);
    Host_InputSetMouseAim(c->mouse_aim, c->mouse_sens, c->mouse_invert_y);
    Host_InputSetKbmBinds(c->kbm_binds, AC_KBM_ACT_COUNT);
    Host_InputSetFlightStickConfig(c->stick_enabled, c->stick_deadzone_pct,
                                   c->stick_twist_deadzone_pct, c->stick_curve,
                                   c->stick_invert_y, c->stick_twist_enabled,
                                   c->stick_throttle_mode, c->stick_sens);
    Host_InputSetStickBinds(c->stick_binds, AC_STICK_ACT_COUNT);
    Host_AudioSetMasterVolume(c->master_volume);
    {
        const char *vloc = c->voice_locale[0] ? c->voice_locale : (c->voice_lang ? "jp" : "en");
        const char *sloc = c->sub_locale[0] ? c->sub_locale : (c->sub_lang == 0 ? "off" : (c->sub_lang == 2 ? "jp" : "en"));
        const char *uloc = c->ui_locale[0] ? c->ui_locale : "en";
        const char *floc = Host_ConfigResolveFmvLocale(c);
        const char *vdir = (strcmp(vloc, "en") == 0) ? "" : Host_LocaleDir(vloc);
        const char *sdir = (strcmp(sloc, "off") == 0 || strcmp(sloc, "en") == 0) ? "" : Host_LocaleDir(sloc);
        const char *udir = (strcmp(uloc, "en") == 0) ? "" : Host_LocaleDir(uloc);
        const char *fdir = (strcmp(floc, "en") == 0) ? "" : Host_LocaleDir(floc);
        if (strcmp(Host_PakGetVoiceOverlayDir(), vdir) != 0) {
            Host_PakSetVoiceOverlayDir(vdir);
        }
        if (strcmp(Host_PakGetSubOverlayDir(), sdir) != 0) {
            Host_PakSetSubOverlayDir(sdir);
        }
        if (strcmp(Host_PakGetUiOverlayDir(), udir) != 0) {
            Host_PakSetUiOverlayDir(udir);
        }
        if (strcmp(Host_PakGetFmvOverlayDir(), fdir) != 0) {
            Host_PakSetFmvOverlayDir(fdir);
        }
        Host_PakSetVoiceLang(strcmp(vloc, "en") != 0 ? 1 : 0);
        Host_LocaleSetUi(uloc);
    }
    Host_MusicSetDir(c->music_dir);
    Host_MusicRefresh();
    Psyq_CdSetLoadSpeed(c->cd_load_speed);
    Host_ApplyWindowConfig();
    Host_LogSyncConfig();
}
