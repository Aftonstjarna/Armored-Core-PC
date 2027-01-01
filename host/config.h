#ifndef HOST_CONFIG_H
#define HOST_CONFIG_H

#include <stddef.h>

#define AC_CHEAT_CREDITS (1u << 0)
#define AC_CHEAT_ARMOR   (1u << 1)
#define AC_CHEAT_ENERGY  (1u << 2)
#define AC_CHEAT_AMMO    (1u << 3)
#define AC_CHEAT_PARTS   (1u << 4)
#define AC_CHEAT_PLUS    (1u << 5)
#define AC_CHEAT_TIME    (1u << 6)
#define AC_CHEAT_WEAK    (1u << 7)

enum {
    AC_PRESET_KEEP     = 0,
    AC_PRESET_MODERN   = 1,
    AC_PRESET_ORIGINAL = 2
};

enum {
    AC_CD_SPEED_INSTANT = 0,
    AC_CD_SPEED_FAST    = 1,
    AC_CD_SPEED_MEDIUM  = 2,
    AC_CD_SPEED_PS1     = 3,
    AC_CD_SPEED_COUNT   = 4
};

enum {
    AC_FPS_ORIGINAL = 0,
    AC_FPS_30       = 1,
    AC_FPS_60       = 2,
    AC_FPS_120      = 3,
    AC_FPS_UNLOCKED = 4,
    AC_FPS_COUNT    = 5
};

enum {
    AC_UI_ASPECT_AUTO  = 0,
    AC_UI_ASPECT_4_3   = 1,
    AC_UI_ASPECT_16_10 = 2,
    AC_UI_ASPECT_16_9  = 3,
    AC_UI_ASPECT_21_9  = 4,
    AC_UI_ASPECT_COUNT = 5
};

enum {
    AC_FILTER_RES_NATIVE   = 0,
    AC_FILTER_RES_2X       = 1,
    AC_FILTER_RES_VIEWPORT = 2,
    AC_FILTER_RES_COUNT    = 3
};

enum {
    AC_NETCODE_ORIGINAL = 0,
    AC_NETCODE_ROLLBACK = 1,
    AC_NETCODE_RB_FAST  = 2,
    AC_NETCODE_COUNT    = 3
};

#define AC_KBM_ACT_COUNT 14

enum {
    AC_KBM_FORWARD  = 0,
    AC_KBM_BACK     = 1,
    AC_KBM_TURN_L   = 2,
    AC_KBM_TURN_R   = 3,
    AC_KBM_STRAFE_L = 4,
    AC_KBM_STRAFE_R = 5,
    AC_KBM_LOOK_UP  = 6,
    AC_KBM_LOOK_DN  = 7,
    AC_KBM_ACTION   = 8,
    AC_KBM_BOOST    = 9,
    AC_KBM_CHANGE   = 10,
    AC_KBM_FIRE     = 11,
    AC_KBM_PAUSE    = 12,
    AC_KBM_CAMERA   = 13
};

enum {
    AC_BIND_NONE       = 0,
    AC_BIND_MOUSE_LEFT = 1001,
    AC_BIND_MOUSE_MID  = 1002,
    AC_BIND_MOUSE_RIGHT= 1003,
    AC_BIND_MOUSE_X1   = 1004,
    AC_BIND_MOUSE_X2   = 1005,
    AC_BIND_WHEEL_UP   = 1010,
    AC_BIND_WHEEL_DOWN = 1011
};

enum {
    AC_KBM_PRESET_CLASSIC    = 0,
    AC_KBM_PRESET_WASD_MOUSE = 1,
    AC_KBM_PRESET_HOSAK      = 2
};

#define AC_STICK_ACT_COUNT 14

enum {
    AC_STICK_BIND_NONE      = 0,
    AC_STICK_BIND_BTN_BASE  = 2000, /* 2000..2031 -> joystick buttons 0..31 */
    AC_STICK_BIND_AXIS_BASE = 2100, /* 2100..2115 -> joystick axes 0..7 neg/pos */
    AC_STICK_BIND_HAT_UP    = 2200,
    AC_STICK_BIND_HAT_DOWN  = 2201,
    AC_STICK_BIND_HAT_LEFT  = 2202,
    AC_STICK_BIND_HAT_RIGHT = 2203
};

#define AC_STICK_BTN(i)      (AC_STICK_BIND_BTN_BASE + (i))
#define AC_STICK_AXIS_NEG(a) (AC_STICK_BIND_AXIS_BASE + (a) * 2)
#define AC_STICK_AXIS_POS(a) (AC_STICK_BIND_AXIS_BASE + (a) * 2 + 1)

enum {
    AC_STICK_PRESET_HOSAK    = 0,
    AC_STICK_PRESET_SOLO_AIM = 1,
    AC_STICK_PRESET_SOLO_MOV = 2,
    AC_STICK_PRESET_CLASSIC  = 3,
    AC_STICK_PRESET_COUNT    = 4
};

enum {
    AC_STICK_THROTTLE_OFF     = 0,
    AC_STICK_THROTTLE_MOVE    = 1,
    AC_STICK_THROTTLE_FORWARD = 2,
    AC_STICK_THROTTLE_COUNT   = 3
};

enum {
    AC_NETGRAPH_OFF     = 0,
    AC_NETGRAPH_COMPACT = 1,
    AC_NETGRAPH_GRAPH   = 2,
    AC_NETGRAPH_COUNT   = 3
};

enum {
    AC_TOUCH_AUTO       = 0,
    AC_TOUCH_ON         = 1,
    AC_TOUCH_OFF        = 2,
    AC_TOUCH_MODE_COUNT = 3
};

typedef struct {
    /* System */
    int autosave;      /* 0/1: autosave active slot on return to Nest (default 0) */
    int post_ending_hplus; /* 0/1: allow Human Plus debt resets after clearing the game (default 0) */
    int cd_load_speed; /* AC_CD_SPEED_*: 0 = Instant, 1 = Fast (4x), 2 = Medium (2x), 3 = PS1 (1x) (default 0) */
    char disc_image[1024]; /* optional direct .chd/.cue/.bin disc image path */
    char ui_locale[16];    /* menu/UI locale code: "en" (default) or installed locale code */
    char fmv_locale[16];   /* FMV movie locale code: "auto" (match dub/UI), "en", or installed locale code */

    /* Display */
    int gpu_renderer;  /* 0 = Software CPU, 1 = Vulkan GPU when available (default 1) */
    int scale;         /* 0 = AUTO, 1..12 (default 1) */
    int scale_filter;  /* 0 = Nearest, 1 = Pixel Art, 2 = Linear (default 0) */
    int movie_filter;  /* 0 = Nearest, 1 = Linear (default 1) */
    int wide;          /* 0 = 4:3, 1 = 16:9, 2 = 16:10, 3 = 21:9 (default 0) */
    int ui_aspect;     /* AC_UI_ASPECT_*: 0 = Auto (match screen), 1 = 4:3, 2 = 16:10, 3 = 16:9, 4 = 21:9 */
    int pgxp;          /* 0/1 (default 1) */
    int pgxp_tex;      /* 0/1: perspective-correct textures (default 1) */
    int pgxp_zbuf;     /* 0/1: reversed-Z depth buffer for opaque 3D polygons to fix overlap flicker (default 1) */
    int mipmaps;       /* 0/1: generate Vulkan mipmaps for decoded 3D textures (default 0) */
    int anisotropy;    /* 1, 2, 4, 8, or 16: hardware anisotropic filtering level (default 1) */
    int msaa;          /* 1 = Off, 2 = 2x, 4 = 4x, 8 = 8x: hardware MSAA (default 1) */
    int hd_textures;   /* 0/1: load hash-based HD replacement PNG packs (default 0) */
    int dump_textures; /* 0/1: dump seen VRAM textures to <textures_dir>/dumps/ (default 0) */
    int true_color;    /* 0 = PS1 15-bit (dithered), 1 = 24-bit true color (default 0) */
    char textures_dir[512]; /* empty = default <exe_dir>/textures/ or <data_dir>/textures/ */
    int unlock_draw_distance; /* 0 = Default, 1 = Unlocked (default 0) */
    int sharpen;       /* 0..100 (default 0) */
    int scanlines;     /* 0..3: Off/Light/Medium/Strong (default 0) */
    char filter_preset[256]; /* relative or absolute .slangp preset path (empty = Off) */
    int filter_res;          /* AC_FILTER_RES_*: 0 = Native 1x, 1 = 2x, 2 = Viewport (default 0) */
    char filters_dir[512];   /* empty = companion <exe_dir>/filters/ or <data_dir>/filters/ */
    int framerate;     /* AC_FPS_*: 0=Original, 1=30, 2=60, 3=120, 4=Unlocked (default 2) */
    int ps1_slowdown;  /* 0 = Off, 1 = PS1 hardware-budget slowdown at Original FPS (default 0) */
    int fullscreen;    /* 0/1 (default 0) */
    int vsync;         /* 0/1 (default 1) */
    int skip_startup_fmvs; /* 0/1 (default 0) */
    int skip_startup_all;  /* 0/1 (default 0) */
    int skip_fmvs;         /* 0/1 (default 0) */
    int custom_cutscenes;  /* 0/1 (default 0) */
    char cutscenes_dir[512]; /* empty = companion <exe_dir>/cutscenes/ or <save_dir>/cutscenes/ */

    /* Camera & Input */
    int camera_step;   /* 0..4 -> 100/125/150/175/200% (default 0) */
    int deadzone_pct;  /* 0..50 (default 10) */
    int analog_curve;  /* 0 = Linear, 1 = Blended quadratic (default 1) */
    int analog_360;    /* 0 = OG 8-way, 1 = 360 analog (default 1) */
    int vibration;     /* 0/1: DualShock-style controller rumble (default 1) */
    int mouse_aim;     /* 0/1: decoupled mouse aim (default 0) */
    int mouse_sens;    /* 1..30 -> 10%..300% (default 10) */
    int mouse_invert_y;/* 0/1: invert mouse vertical look (default 0) */
    int kbm_binds[AC_KBM_ACT_COUNT]; /* SDL_Scancode (1..511), AC_BIND_MOUSE_*, AC_BIND_WHEEL_*, or 0 */

    /* Flight Stick (T.16000M / SDL flight sticks) */
    int stick_enabled;              /* 0/1: enable flight stick input (default 1) */
    int stick_deadzone_pct;         /* 0..50: main X/Y radial deadzone percent (default 12) */
    int stick_twist_deadzone_pct;   /* 0..50: twist Rz axis deadzone percent (default 15) */
    int stick_curve;                /* 0 = Linear, 1 = Blended quadratic (default 1) */
    int stick_invert_y;             /* 0/1: invert look pitch on flight stick (default 0) */
    int stick_twist_enabled;        /* 0/1: enable twist rudder axis 2 (default 1) */
    int stick_throttle_mode;        /* AC_STICK_THROTTLE_* (default 0 = Off) */
    int stick_sens;                 /* 1..20 -> 10%..200% (default 10) */
    int stick_binds[AC_STICK_ACT_COUNT]; /* AC_STICK_BIND_* or 0 */

    /* Audio & Music */
    int master_volume;       /* 0..100 (default 100) */
    int hq_spu_audio;        /* 0 = Retail PS1 Gaussian, 1 = HQ Cubic (default 0) */
    int voice_lang;          /* 0 = English, 1 = non-English locale (synced with voice_locale) */
    int sub_lang;            /* 0 = Off, 1 = English, 2 = non-English locale (synced with sub_locale) */
    char voice_locale[16];   /* voice dub locale code: "en" (default), "jp", or installed locale code */
    char sub_locale[16];     /* subtitle locale code: "off", "en" (default), "jp", or installed locale code */
    int custom_music;        /* 0/1 (default 0) */
    int music_volume;        /* 0..100 (default 100) */
    int music_shuffle;       /* 0/1 (default 0) */
    int music_loop;          /* 0/1 (default 1) */
    int music_include_orig;  /* 0/1: include original disc/Nest track in random rotation (default 0) */
    int music_live_reload;   /* 0/1: reload changed active music files while playing (default 0) */
    int music_seamless_loop; /* 0/1: crossfade loop seam when repeating a track (default 0) */
    int music_crossfade;     /* 0..5 seconds crossfade when switching tracks (default 0) */
    int music_finish_track;  /* 0/1: finish current replacement track before switching slots (default 0) */
    int music_normalize;     /* 0/1: RMS loudness normalization for replacement tracks (default 0) */
    char music_dir[512];     /* empty = default <save_dir>/music/ */

    /* Single-player cheats (disabled in VS/LAN) */
    int cheats_enabled;
    unsigned int cheat_flags;

    /* Link VS defaults */
    int lan_port;
    char lan_host_ip[64];
    int lan_rollback;    /* AC_NETCODE_*: 0 = Original TCP, 1 = Rollback, 2 = Fast Rollback */
    int lan_input_delay; /* -1 = AUTO, 0..4 combat ticks (default -1) */
    int lan_netgraph;    /* AC_NETGRAPH_*: 0 = Off, 1 = Compact, 2 = Graph (default 0) */
    int vs_auto_p2;       /* 0 = Off, 1 = Assign AC with fewer equipped parts to P2 (default 1) */
    int vs_all_maps;      /* 0 = Original 5-map pool, 1 = All 10 VS maps in both modes (default 1) */
    int vs_autoload_save; /* 0 = Off (default), 1 = Autoload first save slot when entering VS */
    int vs_link_map;      /* 0..9: Link VS stage index when VS STAGE is SELECT (default 0) */
    int vs_stage_mode;    /* 0 = Select (default), 1 = Random, 2 = Turn */
    int vs_time_limit;    /* 0 = 2:00 (default), 1 = 5:00, 2 = No Limit */

    /* Garage: the emblem editor tools (docs/EMBLEM_TOOLS.md), each 0/1 (default 1, the grid 0) */
    int emblem_tools;
    int emblem_undo;
    int emblem_mirror;
    int emblem_pick;
    int emblem_pan;
    int emblem_grid;
    int emblem_hint;
    int emblem_samples;
    int emblem_import;
    int emblem_library;
    char emblem_folder[600]; /* the picture browser's last folder (empty = Desktop and Downloads) */

    /* Touch Controls (Android / RetroTouch) */
    int touch_controls;    /* AC_TOUCH_*: 0 = Auto (hide when pad connected), 1 = On, 2 = Off */
    int touch_look;        /* 0/1: drag open right half to aim (default 1) */
    int touch_haptics;     /* 0/1: haptic tick feedback on touch press (default 1) */

    /* Diagnostics */
    int diag_log;       /* 0/1: write ac1.log file (default 0) */
    int diag_input;     /* 0/1: log controller/keymap/pad state diagnostics (default 0) */
    int diag_collision; /* 0/1: log mission collision grid, spawns, and sweeps (default 0) */
} AcConfig;

AcConfig *Host_Config(void);
void Host_ConfigDefaults(AcConfig *c);
void Host_ConfigApplyPreset(AcConfig *c, int preset);
void Host_ConfigApplyKbmPreset(AcConfig *c, int preset);
void Host_KbmBindName(int code, char *out, size_t out_sz);
int Host_KbmParseBind(const char *s);
void Host_ConfigApplyStickPreset(AcConfig *c, int preset);
void Host_StickBindName(int code, char *out, size_t out_sz);
int Host_StickParseBind(const char *s);
void Host_ConfigSetUiLocale(AcConfig *c, const char *code);
void Host_ConfigSetFmvLocale(AcConfig *c, const char *code);
const char *Host_ConfigResolveFmvLocale(const AcConfig *c);
void Host_ConfigSetVoiceLocale(AcConfig *c, const char *code);
void Host_ConfigSetSubLocale(AcConfig *c, const char *code);
int Host_ConfigLoad(void);
int Host_ConfigSave(void);
int Host_ConfigNeedsWrite(void);
void Host_ConfigApply(void);

int Ac1_CountEquippedParts(const unsigned char *ac_spec);
int Ac1_ResolveLinkAutoP2(unsigned short local_tag, unsigned short peer_tag, int is_master);
int Ac1_IsValidVsStage(unsigned char stage_id);
int Ac1_VsStagePreviewTim(unsigned char stage_id);
int Ac1_VsStageList(int is_link, int all_maps, unsigned char *out_ids);
int Ac1_VsStageInPool(unsigned char stage_id, int is_link, int all_maps);
unsigned char Ac1_VsStageStep(unsigned char cur, int delta, int is_link, int all_maps);
unsigned char Ac1_VsStagePickRandom(unsigned char rand_byte, int is_link, int all_maps);
const char *Ac1_VsStageName(unsigned char stage_id);

#endif /* HOST_CONFIG_H */
