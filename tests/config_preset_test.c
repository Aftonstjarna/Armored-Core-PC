#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define test_mkdir(p) _mkdir(p)
#define test_rmdir(p) _rmdir(p)
#define test_pid() _getpid()
#else
#include <sys/stat.h>
#include <unistd.h>
#define test_mkdir(p) mkdir((p), 0755)
#define test_rmdir(p) rmdir(p)
#define test_pid() ((int)getpid())
#endif

#include <SDL3/SDL.h>
#include "host/config.h"

/* Minimal stubs so host/config.c links standalone for preset verification. */
void (*Gte_PreciseHook)(int, int, int, int, int, int) = NULL;
void PsxHd_SetGpu(int on) { (void)on; }
void PsxHd_SetScale(int scale) { (void)scale; }
void PsxHd_SetWide(int wide) { (void)wide; }
void PsxHd_SetPgxp(int on) { (void)on; }
void PsxHd_SetPgxpTex(int on) { (void)on; }
void PsxHd_SetPgxpZbuf(int on) { (void)on; }
void PsxHd_SetMipmaps(int on) { (void)on; }
void PsxHd_SetAnisotropy(int level) { (void)level; }
void PsxHd_SetMsaa(int samples) { (void)samples; }
void PsxHd_SetHdTextures(int on) { (void)on; }
void PsxHd_SetDumpTextures(int on) { (void)on; }
void PsxHd_SetTrueColor(int on) { (void)on; }
void PsxHd_SetTexturesDir(const char *dir) { (void)dir; }
void PsxHd_SetSharpen(int pct) { (void)pct; }
void PsxFilter_SetDir(const char *dir) { (void)dir; }
void PsxFilter_SetPreset(const char *rel_or_abs) { (void)rel_or_abs; }
int PsxHd_On(void) { return 0; }
void Pgxp_Record(int a, int b, int c, int d, int e, int f) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
}
void PsxSpu_SetHqAudio(int on) { (void)on; }
void Host_InputSetDeadzonePct(int pct) { (void)pct; }
void Host_InputSetAnalogCurve(int blended) { (void)blended; }
void Host_InputSetVibration(int enabled) { (void)enabled; }
void Host_InputSetMouseAim(int enabled, int sens, int invert_y) {
    (void)enabled; (void)sens; (void)invert_y;
}
void Host_InputSetKbmBinds(const int *binds, int count) { (void)binds; (void)count; }
void Host_InputSetFlightStickConfig(int enabled, int deadzone_pct, int twist_deadzone_pct,
                                    int curve, int invert_y, int twist_enabled,
                                    int throttle_mode, int sens) {
    (void)enabled; (void)deadzone_pct; (void)twist_deadzone_pct; (void)curve;
    (void)invert_y; (void)twist_enabled; (void)throttle_mode; (void)sens;
}
void Host_InputSetStickBinds(const int *binds, int count) { (void)binds; (void)count; }
void Host_AudioSetMasterVolume(int vol) { (void)vol; }
const char *Host_LocaleDir(const char *code) { (void)code; return ""; }
int Host_LocaleSetUi(const char *code) { (void)code; return 1; }
void Host_PakSetVoiceOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetSubOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetFmvOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetUiOverlayDir(const char *dir) { (void)dir; }
const char *Host_PakGetVoiceOverlayDir(void) { return ""; }
const char *Host_PakGetSubOverlayDir(void) { return ""; }
const char *Host_PakGetFmvOverlayDir(void) { return ""; }
const char *Host_PakGetUiOverlayDir(void) { return ""; }
void Host_PakSetVoiceLang(int lang) { (void)lang; }
void Host_MusicSetDir(const char *dir) { (void)dir; }
void Host_MusicRefresh(void) {}
void Psyq_CdSetLoadSpeed(int speed) { (void)speed; }
void Host_ApplyWindowConfig(void) {}
void Host_LogSyncConfig(void) {}
static char g_test_data_dir[384];
const char *Host_DataDir(void) { return g_test_data_dir; }
const char *Host_ExeDir(void) { return ""; }
int Host_IsPortable(void) { return 0; }
int Host_ResolveAutoScale(void) { return 2; }

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static void init_custom_sentinel(AcConfig *c) {
    Host_ConfigDefaults(c);
    snprintf(c->disc_image, sizeof(c->disc_image), "/games/ac1.chd");
    c->fullscreen = 1;
    c->vsync = 0;
    c->master_volume = 73;
    c->music_volume = 42;
    c->lan_port = 9999;
    snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "10.0.0.5");
    c->post_ending_hplus = 1;
    snprintf(c->filter_preset, sizeof(c->filter_preset), "crt/test.slangp");
    c->filter_res = AC_FILTER_RES_2X;
    snprintf(c->filters_dir, sizeof(c->filters_dir), "/shaders/filters");
}

static void check_untouched_fields(const AcConfig *c, const char *label) {
    char msg[128];
    snprintf(msg, sizeof(msg), "%s: disc_image untouched", label);
    check(strcmp(c->disc_image, "/games/ac1.chd") == 0, msg);
    snprintf(msg, sizeof(msg), "%s: fullscreen untouched", label);
    check(c->fullscreen == 1, msg);
    snprintf(msg, sizeof(msg), "%s: vsync untouched", label);
    check(c->vsync == 0, msg);
    snprintf(msg, sizeof(msg), "%s: master_volume untouched", label);
    check(c->master_volume == 73, msg);
    snprintf(msg, sizeof(msg), "%s: music_volume untouched", label);
    check(c->music_volume == 42, msg);
    snprintf(msg, sizeof(msg), "%s: lan_port untouched", label);
    check(c->lan_port == 9999, msg);
    snprintf(msg, sizeof(msg), "%s: lan_host_ip untouched", label);
    check(strcmp(c->lan_host_ip, "10.0.0.5") == 0, msg);
    snprintf(msg, sizeof(msg), "%s: post_ending_hplus untouched", label);
    check(c->post_ending_hplus == 1, msg);
    snprintf(msg, sizeof(msg), "%s: filter_preset untouched", label);
    check(strcmp(c->filter_preset, "crt/test.slangp") == 0, msg);
    snprintf(msg, sizeof(msg), "%s: filter_res untouched", label);
    check(c->filter_res == AC_FILTER_RES_2X, msg);
    snprintf(msg, sizeof(msg), "%s: filters_dir untouched", label);
    check(strcmp(c->filters_dir, "/shaders/filters") == 0, msg);
}

int main(void) {
    AcConfig c;
    AcConfig before;

    init_custom_sentinel(&c);
    Host_ConfigApplyPreset(&c, AC_PRESET_MODERN);
    check(c.gpu_renderer == 1, "modern: gpu_renderer == 1");
    check(c.scale == 0, "modern: scale == 0 (auto)");
    check(c.scale_filter == 0, "modern: scale_filter == 0 (nearest)");
    check(c.movie_filter == 1, "modern: movie_filter == 1 (linear)");
    check(c.wide == 1, "modern: wide == 1 (16:9)");
    check(c.ui_aspect == AC_UI_ASPECT_AUTO, "modern: ui_aspect == AUTO");
    check(c.pgxp == 1 && c.pgxp_tex == 1 && c.pgxp_zbuf == 1, "modern: pgxp flags all on");
    check(c.mipmaps == 1 && c.anisotropy == 16 && c.msaa == 4, "modern: mipmaps + 16x AF + 4x MSAA");
    check(c.true_color == 1, "modern: true_color == 1");
    check(c.unlock_draw_distance == 1, "modern: unlock_draw_distance == 1");
    check(c.framerate == AC_FPS_60, "modern: framerate == 60");
    check(c.ps1_slowdown == 0, "modern: ps1_slowdown == 0");
    check(c.cd_load_speed == AC_CD_SPEED_INSTANT, "modern: cd_load_speed == INSTANT");
    check(c.analog_curve == 1 && c.analog_360 == 1, "modern: analog curve+360 on");
    check(c.hq_spu_audio == 0, "modern: hq_spu_audio == 0");
    check(c.autosave == 1, "modern: autosave == 1");
    check(c.emblem_tools == 1, "modern: emblem_tools == 1");
    check_untouched_fields(&c, "modern");

    init_custom_sentinel(&c);
    Host_ConfigApplyPreset(&c, AC_PRESET_ORIGINAL);
    check(c.gpu_renderer == 1, "original: gpu_renderer == 1");
    check(c.scale == 1, "original: scale == 1 (1x)");
    check(c.scale_filter == 0, "original: scale_filter == 0 (nearest)");
    check(c.movie_filter == 0, "original: movie_filter == 0 (nearest)");
    check(c.wide == 0, "original: wide == 0 (4:3)");
    check(c.ui_aspect == AC_UI_ASPECT_4_3, "original: ui_aspect == 4:3");
    check(c.pgxp == 0 && c.pgxp_tex == 0 && c.pgxp_zbuf == 0, "original: pgxp flags all off");
    check(c.mipmaps == 0 && c.anisotropy == 1 && c.msaa == 1, "original: mipmaps off + 1x AF + MSAA off");
    check(c.true_color == 0, "original: true_color == 0");
    check(c.unlock_draw_distance == 0, "original: unlock_draw_distance == 0");
    check(c.framerate == AC_FPS_ORIGINAL, "original: framerate == ORIGINAL");
    check(c.ps1_slowdown == 1, "original: ps1_slowdown == 1");
    check(c.cd_load_speed == AC_CD_SPEED_PS1, "original: cd_load_speed == PS1");
    check(c.analog_curve == 0 && c.analog_360 == 0, "original: analog curve+360 off");
    check(c.hq_spu_audio == 0, "original: hq_spu_audio == 0");
    check(c.autosave == 0, "original: autosave == 0");
    check(c.emblem_tools == 0, "original: emblem_tools == 0");
    check_untouched_fields(&c, "original");

    before = c;
    Host_ConfigApplyPreset(&c, AC_PRESET_KEEP);
    check(memcmp(&c, &before, sizeof(c)) == 0, "keep: config unchanged");

    Host_ConfigApplyPreset(&c, 99);
    check(memcmp(&c, &before, sizeof(c)) == 0, "unknown preset: config unchanged");

    Host_ConfigApplyPreset(NULL, AC_PRESET_MODERN);

    /* Auto P2 (Fewer Parts) and voice/subtitle defaults and preset persistence. */
    Host_ConfigDefaults(&c);
    check(c.vs_auto_p2 == 1, "defaults: vs_auto_p2 == 1");
    check(c.voice_lang == 0, "defaults: voice_lang == 0 (English)");
    check(c.sub_lang == 1, "defaults: sub_lang == 1 (English)");
    c.voice_lang = 1;
    c.sub_lang = 0;
    Host_ConfigApplyPreset(&c, AC_PRESET_MODERN);
    check(c.vs_auto_p2 == 1, "modern: vs_auto_p2 stays 1");
    check(c.voice_lang == 1 && c.sub_lang == 0, "modern: voice_lang/sub_lang preserved");
    Host_ConfigApplyPreset(&c, AC_PRESET_ORIGINAL);
    check(c.vs_auto_p2 == 1, "original: vs_auto_p2 stays 1");
    check(c.voice_lang == 1 && c.sub_lang == 0, "original: voice_lang/sub_lang preserved");

    /* Ac1_CountEquippedParts matches fdat201.c CD part loads (range 4..9).
     * Note: ac_spec[0x84] counts R arm, weapon arms, and non-radar back weapons (NOT L arm blade). */
    {
        unsigned char spec[0x90];
        /* Full 9-part AC (normal arms, booster, R/L arms, R/L back weapons) */
        memset(spec, 0, sizeof(spec));
        spec[0x2C] = 0;    /* normal arms (< 8) */
        spec[0x2D] = 1;    /* booster equipped */
        spec[0x2F] = 2;    /* back R weapon */
        spec[0x30] = 3;    /* back L weapon */
        spec[0x31] = 4;    /* arm L blade */
        spec[0x84] = 3;    /* wpn_cnt: R arm + R back + L back = 3 */
        check(Ac1_CountEquippedParts(spec) == 9, "parts: full 9-part AC");

        /* Dropped back L weapon => 8 parts */
        spec[0x30] = 0xFF;
        spec[0x84] = 2;    /* R arm + R back = 2 */
        check(Ac1_CountEquippedParts(spec) == 8, "parts: dropped back L weapon");

        /* Back R radar (0x18..0x1E) + empty back L => 8 parts (radar counts as part, not wpn) */
        spec[0x2F] = 0x18;
        spec[0x30] = 0xFF;
        spec[0x84] = 1;    /* R arm only = 1; radar excluded from wpn_cnt */
        check(Ac1_CountEquippedParts(spec) == 8, "parts: back radar + empty back L");

        /* Dropped right arm (encoded as 0 in x2E, detected via wpn_cnt) => 8 parts */
        spec[0x2F] = 2;
        spec[0x30] = 3;
        spec[0x2E] = 0;
        spec[0x84] = 2;    /* R back + L back = 2 (no R arm) */
        check(Ac1_CountEquippedParts(spec) == 8, "parts: dropped right arm");

        /* Weapon arms (arms >= 8, no L/R arm weapons) => 7 parts */
        spec[0x2C] = 8;
        spec[0x31] = 0xFF;
        spec[0x2E] = 0;
        spec[0x2F] = 2;
        spec[0x30] = 3;
        spec[0x84] = 3;    /* weapon arms (1) + R back + L back = 3 */
        check(Ac1_CountEquippedParts(spec) == 7, "parts: weapon arms with both backs");

        /* Tank legs (booster == 0xFF) => 8 parts */
        spec[0x2C] = 0;
        spec[0x2D] = 0xFF;
        spec[0x31] = 4;
        spec[0x2F] = 2;
        spec[0x30] = 3;
        spec[0x84] = 3;    /* R arm + R back + L back = 3 */
        check(Ac1_CountEquippedParts(spec) == 8, "parts: tank legs (no booster)");

        /* Naked tank (4 frame parts only) => 4 parts */
        spec[0x2C] = 0;
        spec[0x2D] = 0xFF;
        spec[0x2F] = 0xFF;
        spec[0x30] = 0xFF;
        spec[0x31] = 0xFF;
        spec[0x2E] = 0;
        spec[0x84] = 0;
        check(Ac1_CountEquippedParts(spec) == 4, "parts: naked tank (4 frame parts)");
        check(Ac1_CountEquippedParts(NULL) == 0, "parts: NULL spec returns 0");
    }

    /* Ac1_ResolveLinkAutoP2 matches identically on both host and guest. */
    {
        unsigned short host_on  = 0xA203u; /* magic | host | auto_p2=1 */
        unsigned short host_off = 0xA202u; /* magic | host | auto_p2=0 */
        unsigned short cli_on   = 0xA201u; /* magic | cli  | auto_p2=1 */
        unsigned short cli_off  = 0xA200u; /* magic | cli  | auto_p2=0 */
        unsigned short old_peer = 0x0000u;

        check(Ac1_ResolveLinkAutoP2(host_on, cli_off, 1) == 1 &&
              Ac1_ResolveLinkAutoP2(cli_off, host_on, 0) == 1,
              "auto_p2 resolve: host ON + client OFF => 1");
        check(Ac1_ResolveLinkAutoP2(host_on, cli_off, 0) == 1 &&
              Ac1_ResolveLinkAutoP2(cli_off, host_on, 1) == 1,
              "auto_p2 resolve: host ON + client OFF (swapped M/S) => 1");
        check(Ac1_ResolveLinkAutoP2(host_off, cli_on, 1) == 0 &&
              Ac1_ResolveLinkAutoP2(cli_on, host_off, 0) == 0,
              "auto_p2 resolve: host OFF + client ON => 0");
        check(Ac1_ResolveLinkAutoP2(host_on, old_peer, 1) == 0 &&
              Ac1_ResolveLinkAutoP2(cli_on, old_peer, 0) == 0,
              "auto_p2 resolve: legacy peer without magic => 0");
        /* Fallback tie (neither reports host bit) uses Master's preference. */
        check(Ac1_ResolveLinkAutoP2(cli_on, cli_off, 1) == 1 &&
              Ac1_ResolveLinkAutoP2(cli_off, cli_on, 0) == 1,
              "auto_p2 resolve: tie fallback uses master (ON)");
        check(Ac1_ResolveLinkAutoP2(cli_off, cli_on, 1) == 0 &&
              Ac1_ResolveLinkAutoP2(cli_on, cli_off, 0) == 0,
              "auto_p2 resolve: tie fallback uses master (OFF)");
    }

    /* VS map pool config defaults, presets, and pure stage helpers. */
    {
        unsigned char list[10];
        int i, seen_mask, rb;
        Host_ConfigDefaults(&c);
        check(c.vs_all_maps == 1, "defaults: vs_all_maps == 1");
        check(c.vs_link_map == 0, "defaults: vs_link_map == 0");
        check(c.vs_stage_mode == 0, "defaults: vs_stage_mode == 0");
        check(c.vs_time_limit == 0, "defaults: vs_time_limit == 0");
        check(c.vs_autoload_save == 0, "defaults: vs_autoload_save == 0");
        Host_ConfigApplyPreset(&c, AC_PRESET_MODERN);
        check(c.vs_all_maps == 1, "modern: vs_all_maps == 1");
        check(c.vs_autoload_save == 0, "modern: vs_autoload_save stays 0 from defaults");
        c.vs_autoload_save = 1;
        c.vs_stage_mode = 2;
        c.vs_time_limit = 1;
        Host_ConfigApplyPreset(&c, AC_PRESET_MODERN);
        check(c.vs_autoload_save == 1, "modern: vs_autoload_save preserves user choice");
        check(c.vs_stage_mode == 2 && c.vs_time_limit == 1, "modern: vs_stage_mode/vs_time_limit preserve user choice");
        Host_ConfigApplyPreset(&c, AC_PRESET_ORIGINAL);
        check(c.vs_all_maps == 0, "original: vs_all_maps == 0");
        check(c.vs_autoload_save == 0, "original: vs_autoload_save reset to 0");
        check(c.vs_stage_mode == 2 && c.vs_time_limit == 1, "original: vs_stage_mode/vs_time_limit preserve user choice");

        check(Ac1_IsValidVsStage(0x50) && Ac1_IsValidVsStage(0x54) &&
              Ac1_IsValidVsStage(0x5A) && Ac1_IsValidVsStage(0x5E),
              "vs stages: all 10 valid");
        check(!Ac1_IsValidVsStage(0x4F) && !Ac1_IsValidVsStage(0x55) &&
              !Ac1_IsValidVsStage(0x59) && !Ac1_IsValidVsStage(0x5F),
              "vs stages: out-of-range invalid");

        check(Ac1_VsStagePreviewTim(0x50) == 0x39 && Ac1_VsStagePreviewTim(0x54) == 0x3D &&
              Ac1_VsStagePreviewTim(0x5A) == 0x34 && Ac1_VsStagePreviewTim(0x5E) == 0x38,
              "vs stages: preview TIM indices match MENU_TIM.T");

        check(Ac1_VsStageList(0, 0, list) == 5 && list[0] == 0x50 && list[4] == 0x54,
              "vs list: split original 5");
        check(Ac1_VsStageList(1, 0, list) == 5 && list[0] == 0x5A && list[4] == 0x5E,
              "vs list: link original 5");
        check(Ac1_VsStageList(0, 1, list) == 10 && list[0] == 0x50 && list[5] == 0x5A && list[9] == 0x5E,
              "vs list: split all 10");
        check(Ac1_VsStageList(1, 1, list) == 10 && list[0] == 0x5A && list[5] == 0x50 && list[9] == 0x54,
              "vs list: link all 10");

        check(Ac1_VsStageInPool(0x5A, 0, 0) == 0 && Ac1_VsStageInPool(0x5A, 0, 1) == 1,
              "vs in pool: cross-mode membership (split)");
        check(Ac1_VsStageInPool(0x50, 1, 0) == 0 && Ac1_VsStageInPool(0x50, 1, 1) == 1,
              "vs in pool: cross-mode membership (link)");

        check(Ac1_VsStageStep(0x54, 1, 0, 0) == 0x50, "vs step: split orig wrap fwd");
        check(Ac1_VsStageStep(0x50, -1, 0, 0) == 0x54, "vs step: split orig wrap back");
        check(Ac1_VsStageStep(0x54, 1, 0, 1) == 0x5A, "vs step: split all cross to link");
        check(Ac1_VsStageStep(0x5E, 1, 0, 1) == 0x50, "vs step: split all wrap fwd");
        check(Ac1_VsStageStep(0x50, -1, 0, 1) == 0x5E, "vs step: split all wrap back");
        check(Ac1_VsStageStep(0x5E, 1, 1, 1) == 0x50, "vs step: link all cross to split");
        check(Ac1_VsStageStep(0x5A, 1, 0, 0) == 0x50, "vs step: out-of-pool resets to list[0]");

        /* Retail 5-map random thresholds */
        check(Ac1_VsStagePickRandom(0xCD, 0, 0) == 0x50 &&
              Ac1_VsStagePickRandom(0x9A, 0, 0) == 0x51 &&
              Ac1_VsStagePickRandom(0x67, 0, 0) == 0x52 &&
              Ac1_VsStagePickRandom(0x34, 0, 0) == 0x53 &&
              Ac1_VsStagePickRandom(0x00, 0, 0) == 0x54,
              "vs random: retail 5-map thresholds");

        /* All 10 maps reachable across 0..255 */
        seen_mask = 0;
        Ac1_VsStageList(0, 1, list);
        for (rb = 0; rb < 256; rb++) {
            unsigned char s = Ac1_VsStagePickRandom((unsigned char)rb, 0, 1);
            for (i = 0; i < 10; i++) {
                if (list[i] == s) seen_mask |= (1 << i);
            }
        }
        check(seen_mask == 0x3FF, "vs random: all 10 maps covered");

        /* All 10 names non-empty and <= 15 chars */
        for (i = 0; i < 10; i++) {
            const char *name = Ac1_VsStageName(list[i]);
            check(name && name[0] != '\0' && strlen(name) <= 15, "vs name: non-empty <= 15 chars");
        }
    }

    /* sub_lang=2 / sub_lang=jp roundtrip and clamping in isolated temp dir. */
    {
        char base_dir[256], dir[320], ini[384];
        const char *env_tmp;
        size_t blen;
        FILE *fp;
        env_tmp = getenv("TEMP");
        if (!env_tmp || !env_tmp[0]) {
            env_tmp = getenv("TMP");
        }
        if (!env_tmp || !env_tmp[0]) {
            env_tmp = "/tmp";
        }
        snprintf(base_dir, sizeof(base_dir), "%s", env_tmp);
        blen = strlen(base_dir);
        while (blen > 1 && (base_dir[blen - 1] == '/' || base_dir[blen - 1] == '\\')) {
            base_dir[--blen] = '\0';
        }
        snprintf(dir, sizeof(dir), "%s/ac_cfg_test_%d", base_dir, test_pid());
        test_mkdir(dir);
        snprintf(g_test_data_dir, sizeof(g_test_data_dir), "%s/", dir);
        snprintf(ini, sizeof(ini), "%ssettings.ini", g_test_data_dir);

        fp = fopen(ini, "w");
        if (fp) {
            fprintf(fp, "sub_lang=jp\n");
            fclose(fp);
        }
        Host_ConfigLoad();
        check(Host_Config()->sub_lang == 2, "config: sub_lang=jp loads 2");
        Host_ConfigSave();
        Host_Config()->sub_lang = 0;
        Host_ConfigLoad();
        check(Host_Config()->sub_lang == 2, "config: sub_lang=2 roundtrips through save/load");

        fp = fopen(ini, "w");
        if (fp) {
            fprintf(fp, "sub_lang=99\n");
            fclose(fp);
        }
        Host_ConfigLoad();
        check(Host_Config()->sub_lang == 2, "config: sub_lang=99 clamps to 2");

        fp = fopen(ini, "w");
        if (fp) {
            fprintf(fp, "sub_lang=-3\n");
            fclose(fp);
        }
        Host_ConfigLoad();
        check(Host_Config()->sub_lang == 0, "config: sub_lang=-3 clamps to 0");

        /* Multi-locale string codes roundtrip cleanly. */
        fp = fopen(ini, "w");
        if (fp) {
            fprintf(fp, "ui_lang=ES\nfmv_lang=auto\nvoice_lang=JP\nsub_lang=fr\n");
            fclose(fp);
        }
        Host_ConfigLoad();
        check(strcmp(Host_Config()->ui_locale, "es") == 0, "config: ui_lang=ES loads es");
        check(strcmp(Host_Config()->fmv_locale, "auto") == 0, "config: fmv_lang=auto loads auto");
        check(strcmp(Host_ConfigResolveFmvLocale(Host_Config()), "jp") == 0, "config: auto FMV follows voice dub jp");
        check(strcmp(Host_Config()->voice_locale, "jp") == 0 && Host_Config()->voice_lang == 1,
              "config: voice_lang=JP loads jp");
        check(strcmp(Host_Config()->sub_locale, "fr") == 0 && Host_Config()->sub_lang == 2,
              "config: sub_lang=fr loads fr");
        Host_ConfigSetVoiceLocale(Host_Config(), "en");
        check(strcmp(Host_ConfigResolveFmvLocale(Host_Config()), "es") == 0, "config: auto FMV falls back to ui_locale es");
        Host_ConfigSetFmvLocale(Host_Config(), "de");
        check(strcmp(Host_ConfigResolveFmvLocale(Host_Config()), "de") == 0, "config: explicit fmv_lang overrides auto");
        Host_ConfigSetVoiceLocale(Host_Config(), "jp");
        Host_ConfigSave();
        Host_ConfigDefaults(Host_Config());
        Host_ConfigLoad();
        check(strcmp(Host_Config()->ui_locale, "es") == 0, "config: ui_locale roundtrips");
        check(strcmp(Host_Config()->fmv_locale, "de") == 0, "config: fmv_locale roundtrips");
        check(strcmp(Host_Config()->voice_locale, "jp") == 0, "config: voice_locale roundtrips");
        check(strcmp(Host_Config()->sub_locale, "fr") == 0, "config: sub_locale roundtrips");

        /* KB & Mouse defaults, presets, bind name/parse round-trip, and INI persistence. */
        {
            static const int k_roundtrip_codes[] = {
                AC_BIND_NONE,
                AC_BIND_MOUSE_LEFT, AC_BIND_MOUSE_MID, AC_BIND_MOUSE_RIGHT,
                AC_BIND_MOUSE_X1, AC_BIND_MOUSE_X2,
                AC_BIND_WHEEL_UP, AC_BIND_WHEEL_DOWN,
                SDL_SCANCODE_W, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D,
                SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, SDL_SCANCODE_TAB,
                SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT,
                SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL,
                SDL_SCANCODE_LALT, SDL_SCANCODE_RALT,
                SDL_SCANCODE_BACKSPACE,
                SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT
            };
            char name_buf[32];
            size_t bi;
            int act;
            AcConfig kc;

            Host_ConfigDefaults(&kc);
            check(kc.mouse_aim == 0 && kc.mouse_sens == 10 && kc.mouse_invert_y == 0,
                  "kbm defaults: mouse_aim=0 sens=10 invert_y=0");
            check(kc.kbm_binds[AC_KBM_FORWARD] == SDL_SCANCODE_UP &&
                  kc.kbm_binds[AC_KBM_FIRE] == SDL_SCANCODE_A &&
                  kc.kbm_binds[AC_KBM_ACTION] == SDL_SCANCODE_X &&
                  kc.kbm_binds[AC_KBM_BOOST] == SDL_SCANCODE_Z,
                  "kbm defaults: classic keyboard binds");

            for (bi = 0; bi < sizeof(k_roundtrip_codes) / sizeof(k_roundtrip_codes[0]); bi++) {
                int code = k_roundtrip_codes[bi];
                Host_KbmBindName(code, name_buf, sizeof(name_buf));
                check(Host_KbmParseBind(name_buf) == code, "kbm bind name/parse roundtrip");
            }
            check(Host_KbmParseBind("mouse1") == AC_BIND_MOUSE_LEFT &&
                  Host_KbmParseBind("mouse3") == AC_BIND_MOUSE_RIGHT &&
                  Host_KbmParseBind("wheelup") == AC_BIND_WHEEL_UP &&
                  Host_KbmParseBind("wheeldown") == AC_BIND_WHEEL_DOWN &&
                  Host_KbmParseBind("NONE") == AC_BIND_NONE,
                  "kbm parse aliases");

            Host_ConfigApplyKbmPreset(&kc, AC_KBM_PRESET_WASD_MOUSE);
            check(kc.mouse_aim == 1 &&
                  kc.kbm_binds[AC_KBM_FORWARD] == SDL_SCANCODE_W &&
                  kc.kbm_binds[AC_KBM_BACK] == SDL_SCANCODE_S &&
                  kc.kbm_binds[AC_KBM_STRAFE_L] == SDL_SCANCODE_A &&
                  kc.kbm_binds[AC_KBM_STRAFE_R] == SDL_SCANCODE_D &&
                  kc.kbm_binds[AC_KBM_FIRE] == AC_BIND_MOUSE_LEFT &&
                  kc.kbm_binds[AC_KBM_ACTION] == AC_BIND_MOUSE_RIGHT &&
                  kc.kbm_binds[AC_KBM_BOOST] == SDL_SCANCODE_SPACE &&
                  kc.kbm_binds[AC_KBM_CHANGE] == SDL_SCANCODE_E &&
                  kc.kbm_binds[AC_KBM_CAMERA] == SDL_SCANCODE_TAB,
                  "kbm preset: WASD + Mouse");

            Host_ConfigApplyKbmPreset(&kc, AC_KBM_PRESET_CLASSIC);
            check(kc.mouse_aim == 0 &&
                  kc.kbm_binds[AC_KBM_FORWARD] == SDL_SCANCODE_UP &&
                  kc.kbm_binds[AC_KBM_CHANGE] == SDL_SCANCODE_S &&
                  kc.kbm_binds[AC_KBM_CAMERA] == SDL_SCANCODE_SPACE,
                  "kbm preset: Classic");

            Host_ConfigDefaults(Host_Config());
            Host_ConfigApplyKbmPreset(Host_Config(), AC_KBM_PRESET_WASD_MOUSE);
            Host_Config()->mouse_sens = 22;
            Host_Config()->mouse_invert_y = 1;
            Host_Config()->kbm_binds[AC_KBM_CHANGE] = AC_BIND_WHEEL_UP;
            Host_Config()->kbm_binds[AC_KBM_LOOK_UP] = AC_BIND_NONE;
            Host_ConfigSave();

            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->mouse_aim == 1 &&
                  Host_Config()->mouse_sens == 22 &&
                  Host_Config()->mouse_invert_y == 1,
                  "kbm ini roundtrip: mouse fields");
            check(Host_Config()->kbm_binds[AC_KBM_CHANGE] == AC_BIND_WHEEL_UP &&
                  Host_Config()->kbm_binds[AC_KBM_LOOK_UP] == AC_BIND_NONE &&
                  Host_Config()->kbm_binds[AC_KBM_FIRE] == AC_BIND_MOUSE_LEFT &&
                  Host_Config()->kbm_binds[AC_KBM_ACTION] == AC_BIND_MOUSE_RIGHT,
                  "kbm ini roundtrip: special binds");
            for (act = 0; act < AC_KBM_ACT_COUNT; act++) {
                int exp_code = (act == AC_KBM_CHANGE) ? AC_BIND_WHEEL_UP :
                               (act == AC_KBM_LOOK_UP) ? AC_BIND_NONE : kc.kbm_binds[act];
                if (act != AC_KBM_CHANGE && act != AC_KBM_LOOK_UP) {
                    Host_ConfigApplyKbmPreset(&kc, AC_KBM_PRESET_WASD_MOUSE);
                    exp_code = kc.kbm_binds[act];
                }
                check(Host_Config()->kbm_binds[act] == exp_code, "kbm ini roundtrip: all 14 actions");
            }

            fp = fopen(ini, "w");
            if (fp) {
                fprintf(fp, "mouse_sens=0\n");
                fclose(fp);
            }
            Host_ConfigLoad();
            check(Host_Config()->mouse_sens == 1, "kbm ini clamp: mouse_sens=0 -> 1");

            fp = fopen(ini, "w");
            if (fp) {
                fprintf(fp, "mouse_sens=99\n");
                fclose(fp);
            }
            Host_ConfigLoad();
            check(Host_Config()->mouse_sens == 30, "kbm ini clamp: mouse_sens=99 -> 30");

            /* MSAA default, save/load round-trip, and normalization. */
            Host_ConfigDefaults(Host_Config());
            check(Host_Config()->msaa == 1, "msaa default == 1");
            Host_Config()->msaa = 8;
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->msaa == 8, "msaa ini roundtrip: 8");
            {
                static const int k_in[5]  = { 0, 3, 4, 8, 16 };
                static const int k_exp[5] = { 1, 2, 4, 8, 8 };
                size_t mi;
                for (mi = 0; mi < 5; mi++) {
                    fp = fopen(ini, "w");
                    if (fp) {
                        fprintf(fp, "msaa=%d\n", k_in[mi]);
                        fclose(fp);
                    }
                    Host_ConfigLoad();
                    check(Host_Config()->msaa == k_exp[mi], "msaa ini clamp");
                }
            }

            /* post_ending_hplus default and save/load round-trip. */
            Host_ConfigDefaults(Host_Config());
            check(Host_Config()->post_ending_hplus == 0, "post_ending_hplus default == 0");
            Host_Config()->post_ending_hplus = 1;
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->post_ending_hplus == 1, "post_ending_hplus ini roundtrip: 1");

            /* Touch defaults, preset non-overwrite, and roundtrip. */
            Host_ConfigDefaults(Host_Config());
            check(Host_Config()->touch_controls == AC_TOUCH_AUTO, "touch default: auto");
            check(Host_Config()->touch_look == 1, "touch default: look on");
            check(Host_Config()->touch_haptics == 1, "touch default: haptics on");

            Host_Config()->touch_controls = AC_TOUCH_ON;
            Host_Config()->touch_look = 0;
            Host_Config()->touch_haptics = 0;
            Host_ConfigApplyPreset(Host_Config(), AC_PRESET_ORIGINAL);
            check(Host_Config()->touch_controls == AC_TOUCH_ON, "preset original leaves touch_controls untouched");
            check(Host_Config()->touch_look == 0, "preset original leaves touch_look untouched");
            check(Host_Config()->touch_haptics == 0, "preset original leaves touch_haptics untouched");

            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->touch_controls == AC_TOUCH_ON, "touch ini roundtrip: controls");
            check(Host_Config()->touch_look == 0, "touch ini roundtrip: look");
            check(Host_Config()->touch_haptics == 0, "touch ini roundtrip: haptics");

            fp = fopen(ini, "w");
            if (fp) {
                fprintf(fp, "touch_controls=off\ntouch_look=1\ntouch_haptics=0\n");
                fclose(fp);
            }
            Host_ConfigLoad();
            check(Host_Config()->touch_controls == AC_TOUCH_OFF, "touch ini parse: off");
            check(Host_Config()->touch_look == 1, "touch ini parse: look 1");
            check(Host_Config()->touch_haptics == 0, "touch ini parse: haptics 0");

            /* filter_preset, filter_res, and filters_dir defaults and round-trip through settings.ini. */
            Host_ConfigDefaults(Host_Config());
            check(Host_Config()->filter_preset[0] == '\0', "filter_preset default empty");
            check(Host_Config()->filter_res == AC_FILTER_RES_NATIVE, "filter_res default native");
            check(Host_Config()->filters_dir[0] == '\0', "filters_dir default empty");
            snprintf(Host_Config()->filter_preset, sizeof(Host_Config()->filter_preset), "crt/crt-guest-advanced-ntsc.slangp");
            Host_Config()->filter_res = AC_FILTER_RES_VIEWPORT;
            snprintf(Host_Config()->filters_dir, sizeof(Host_Config()->filters_dir), "/opt/shaders");
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(strcmp(Host_Config()->filter_preset, "crt/crt-guest-advanced-ntsc.slangp") == 0,
                  "filter_preset ini roundtrip");
            check(Host_Config()->filter_res == AC_FILTER_RES_VIEWPORT,
                  "filter_res ini roundtrip");
            check(strcmp(Host_Config()->filters_dir, "/opt/shaders") == 0,
                  "filters_dir ini roundtrip");

            /* vibration defaults, presets, and settings.ini roundtrip. */
            Host_ConfigDefaults(Host_Config());
            check(Host_Config()->vibration == 1, "vibration default: 1");
            Host_ConfigApplyPreset(Host_Config(), AC_PRESET_ORIGINAL);
            check(Host_Config()->vibration == 0, "preset original sets vibration=0");
            Host_ConfigApplyPreset(Host_Config(), AC_PRESET_MODERN);
            check(Host_Config()->vibration == 1, "preset modern sets vibration=1");
            Host_Config()->vibration = 0;
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->vibration == 0, "vibration ini roundtrip: 0");
            Host_Config()->vibration = 1;
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->vibration == 1, "vibration ini roundtrip: 1");

            /* Flight stick bind name <-> parse roundtrips and aliases. */
            {
                char name[32];
                static const int k_codes[] = {
                    AC_STICK_BIND_NONE,
                    AC_STICK_BTN(0), AC_STICK_BTN(1), AC_STICK_BTN(2), AC_STICK_BTN(3),
                    AC_STICK_BTN(4), AC_STICK_BTN(15), AC_STICK_BTN(31),
                    AC_STICK_AXIS_NEG(0), AC_STICK_AXIS_POS(0),
                    AC_STICK_AXIS_NEG(1), AC_STICK_AXIS_POS(1),
                    AC_STICK_AXIS_NEG(2), AC_STICK_AXIS_POS(2),
                    AC_STICK_AXIS_NEG(3), AC_STICK_AXIS_POS(3),
                    AC_STICK_AXIS_NEG(7), AC_STICK_AXIS_POS(7),
                    AC_STICK_BIND_HAT_UP, AC_STICK_BIND_HAT_DOWN,
                    AC_STICK_BIND_HAT_LEFT, AC_STICK_BIND_HAT_RIGHT,
                };
                size_t ci;
                for (ci = 0; ci < sizeof(k_codes) / sizeof(k_codes[0]); ci++) {
                    Host_StickBindName(k_codes[ci], name, sizeof(name));
                    check(Host_StickParseBind(name) == k_codes[ci], "stick bind roundtrip");
                }
                check(Host_StickParseBind("trigger") == AC_STICK_BTN(0), "stick alias trigger");
                check(Host_StickParseBind("b1") == AC_STICK_BTN(0), "stick alias b1");
                check(Host_StickParseBind("btn16") == AC_STICK_BTN(15), "stick alias btn16");
                check(Host_StickParseBind("twist-") == AC_STICK_AXIS_NEG(2), "stick alias twist-");
                check(Host_StickParseBind("twist+") == AC_STICK_AXIS_POS(2), "stick alias twist+");
                check(Host_StickParseBind("throttle-") == AC_STICK_AXIS_NEG(3), "stick alias throttle-");
                check(Host_StickParseBind("hat_down") == AC_STICK_BIND_HAT_DOWN, "stick alias hat_down");
                check(Host_StickParseBind("hatleft") == AC_STICK_BIND_HAT_LEFT, "stick alias hatleft");
                check(Host_StickParseBind("ax2+") == AC_STICK_AXIS_POS(2), "stick alias ax2+");
            }

            /* Flight stick presets and AC_KBM_PRESET_HOSAK. */
            {
                AcConfig sc;
                Host_ConfigDefaults(&sc);
                check(sc.stick_enabled == 1, "stick default enabled");
                check(sc.stick_deadzone_pct == 12, "stick default dz 12");
                check(sc.stick_twist_deadzone_pct == 15, "stick default twist dz 15");
                check(sc.stick_invert_y == 1, "stick default invert_y 1");
                check(sc.stick_throttle_mode == AC_STICK_THROTTLE_OFF, "stick default throttle off");
                check(sc.stick_binds[AC_KBM_FORWARD] == AC_STICK_BIND_NONE, "HOSAK fwd none");
                check(sc.stick_binds[AC_KBM_TURN_L] == AC_STICK_AXIS_NEG(0), "HOSAK turn L X-");
                check(sc.stick_binds[AC_KBM_LOOK_UP] == AC_STICK_AXIS_NEG(1), "HOSAK look up Y-");
                check(sc.stick_binds[AC_KBM_STRAFE_L] == AC_STICK_AXIS_NEG(2), "HOSAK strafe L RZ-");
                check(sc.stick_binds[AC_KBM_FIRE] == AC_STICK_BTN(0), "HOSAK fire TRIG");

                Host_ConfigApplyStickPreset(&sc, AC_STICK_PRESET_SOLO_AIM);
                check(sc.stick_binds[AC_KBM_FORWARD] == AC_STICK_BIND_HAT_UP, "SOLO_AIM fwd hat up");
                check(sc.stick_binds[AC_KBM_STRAFE_L] == AC_STICK_BIND_HAT_LEFT, "SOLO_AIM strafe L hat lt");

                Host_ConfigApplyStickPreset(&sc, AC_STICK_PRESET_SOLO_MOV);
                check(sc.stick_binds[AC_KBM_FORWARD] == AC_STICK_AXIS_NEG(1), "SOLO_MOV fwd Y-");
                check(sc.stick_binds[AC_KBM_TURN_L] == AC_STICK_AXIS_NEG(2), "SOLO_MOV turn L RZ-");

                Host_ConfigApplyStickPreset(&sc, AC_STICK_PRESET_CLASSIC);
                check(sc.stick_binds[AC_KBM_TURN_R] == AC_STICK_AXIS_POS(0), "CLASSIC turn R X+");
                check(sc.stick_binds[AC_KBM_STRAFE_R] == AC_STICK_AXIS_POS(2), "CLASSIC strafe R RZ+");

                Host_ConfigApplyKbmPreset(&sc, AC_KBM_PRESET_HOSAK);
                check(sc.mouse_aim == 0, "KBM HOSAK disables mouse_aim");
                check(sc.kbm_binds[AC_KBM_FORWARD] == SDL_SCANCODE_W, "KBM HOSAK fwd W");
                check(sc.kbm_binds[AC_KBM_STRAFE_L] == SDL_SCANCODE_A, "KBM HOSAK strafe L A");
                check(sc.kbm_binds[AC_KBM_BOOST] == SDL_SCANCODE_SPACE, "KBM HOSAK boost SPACE");
                check(sc.kbm_binds[AC_KBM_ACTION] == SDL_SCANCODE_Q, "KBM HOSAK action Q");
            }

            /* [FlightStick] INI save/load roundtrip. */
            Host_ConfigDefaults(Host_Config());
            Host_Config()->stick_enabled = 0;
            Host_Config()->stick_deadzone_pct = 20;
            Host_Config()->stick_twist_deadzone_pct = 25;
            Host_Config()->stick_curve = 0;
            Host_Config()->stick_invert_y = 0;
            Host_Config()->stick_twist_enabled = 0;
            Host_Config()->stick_throttle_mode = AC_STICK_THROTTLE_FORWARD;
            Host_Config()->stick_sens = 15;
            Host_Config()->stick_binds[AC_KBM_FIRE] = AC_STICK_BTN(5);
            Host_Config()->stick_binds[AC_KBM_FORWARD] = AC_STICK_BIND_HAT_UP;
            Host_Config()->stick_binds[AC_KBM_TURN_L] = AC_STICK_AXIS_NEG(2);
            Host_ConfigSave();
            Host_ConfigDefaults(Host_Config());
            Host_ConfigLoad();
            check(Host_Config()->stick_enabled == 0, "stick ini roundtrip: enabled");
            check(Host_Config()->stick_deadzone_pct == 20, "stick ini roundtrip: dz");
            check(Host_Config()->stick_twist_deadzone_pct == 25, "stick ini roundtrip: twist dz");
            check(Host_Config()->stick_curve == 0, "stick ini roundtrip: curve");
            check(Host_Config()->stick_invert_y == 0, "stick ini roundtrip: invert_y");
            check(Host_Config()->stick_twist_enabled == 0, "stick ini roundtrip: twist_enabled");
            check(Host_Config()->stick_throttle_mode == AC_STICK_THROTTLE_FORWARD, "stick ini roundtrip: throttle");
            check(Host_Config()->stick_sens == 15, "stick ini roundtrip: sens");
            check(Host_Config()->stick_binds[AC_KBM_FIRE] == AC_STICK_BTN(5), "stick ini roundtrip: fire");
            check(Host_Config()->stick_binds[AC_KBM_FORWARD] == AC_STICK_BIND_HAT_UP, "stick ini roundtrip: fwd");
            check(Host_Config()->stick_binds[AC_KBM_TURN_L] == AC_STICK_AXIS_NEG(2), "stick ini roundtrip: turn_l");
        }

        remove(ini);
        test_rmdir(dir);
        g_test_data_dir[0] = '\0';
    }

    if (g_fails != 0) {
        fprintf(stderr, "config_preset_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("config_preset_test: all checks passed\n");
    return 0;
}
