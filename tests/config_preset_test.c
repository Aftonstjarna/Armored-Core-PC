#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
void PsxHd_SetHdTextures(int on) { (void)on; }
void PsxHd_SetDumpTextures(int on) { (void)on; }
void PsxHd_SetTexturesDir(const char *dir) { (void)dir; }
void PsxHd_SetSharpen(int pct) { (void)pct; }
int PsxHd_On(void) { return 0; }
void Pgxp_Record(int a, int b, int c, int d, int e, int f) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
}
void PsxSpu_SetHqAudio(int on) { (void)on; }
void Host_InputSetDeadzonePct(int pct) { (void)pct; }
void Host_InputSetAnalogCurve(int blended) { (void)blended; }
void Host_AudioSetMasterVolume(int vol) { (void)vol; }
void Host_MusicSetDir(const char *dir) { (void)dir; }
void Host_MusicRefresh(void) {}
void Psyq_CdSetLoadSpeed(int speed) { (void)speed; }
void Host_ApplyWindowConfig(void) {}
void Host_LogSyncConfig(void) {}
const char *Host_DataDir(void) { return ""; }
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
    check(c.mipmaps == 1 && c.anisotropy == 16, "modern: mipmaps + 16x AF");
    check(c.unlock_draw_distance == 1, "modern: unlock_draw_distance == 1");
    check(c.framerate == AC_FPS_60, "modern: framerate == 60");
    check(c.ps1_slowdown == 0, "modern: ps1_slowdown == 0");
    check(c.cd_load_speed == AC_CD_SPEED_INSTANT, "modern: cd_load_speed == INSTANT");
    check(c.analog_curve == 1 && c.analog_360 == 1, "modern: analog curve+360 on");
    check(c.hq_spu_audio == 1, "modern: hq_spu_audio == 1");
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
    check(c.mipmaps == 0 && c.anisotropy == 1, "original: mipmaps off + 1x AF");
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

    if (g_fails != 0) {
        fprintf(stderr, "config_preset_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("config_preset_test: all checks passed\n");
    return 0;
}
