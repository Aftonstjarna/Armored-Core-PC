#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/pgxp.h"
#include "backend/psxgpu_hd.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/host.h"
#include "host/input.h"
#include "host/music.h"
#include "host/sio_lan.h"
#include "psyq/gte_core.h"

static AcConfig g_cfg;
static int g_cfg_init;

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Host_ConfigDefaults(AcConfig *c) {
    if (!c) {
        return;
    }
    memset(c, 0, sizeof(*c));
    c->scale = 1;
    c->wide = 0;
    c->pgxp = 1;
    c->sharpen = 0;
    c->scanlines = 0;
    c->lock_30fps = 0;
    c->smooth_60fps = 1;
    c->fullscreen = 0;
    c->vsync = 1;
    c->skip_fmvs = 0;
    c->custom_cutscenes = 0;

    c->camera_step = 0;
    c->deadzone_pct = 10;
    c->analog_curve = 1;

    c->master_volume = 100;
    c->custom_music = 0;
    c->music_volume = 100;
    c->music_shuffle = 0;
    c->music_loop = 1;

    c->cheats_enabled = 0;
    c->cheat_flags = 0;

    c->lan_port = HOST_SIO_DEFAULT_PORT;
    snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "127.0.0.1");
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

    Host_ConfigDefaults(c);
    config_path(path, sizeof(path));
    fp = fopen(path, "r");
    if (!fp) {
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

        if (strcmp(key, "scale") == 0)              c->scale = clamp_int(atoi(val), 1, 8);
        else if (strcmp(key, "wide") == 0)          c->wide = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "pgxp") == 0)          c->pgxp = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "sharpen") == 0)       c->sharpen = clamp_int(atoi(val), 0, 100);
        else if (strcmp(key, "scanlines") == 0)     c->scanlines = clamp_int(atoi(val), 0, 3);
        else if (strcmp(key, "lock_30fps") == 0)    c->lock_30fps = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "smooth_60fps") == 0)  c->smooth_60fps = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "fullscreen") == 0)    c->fullscreen = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "vsync") == 0)         c->vsync = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "skip_fmvs") == 0)     c->skip_fmvs = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "custom_cutscenes") == 0) c->custom_cutscenes = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "cutscenes_dir") == 0) {
            snprintf(c->cutscenes_dir, sizeof(c->cutscenes_dir), "%s", val);
        }
        else if (strcmp(key, "camera_step") == 0)   c->camera_step = clamp_int(atoi(val), 0, 4);
        else if (strcmp(key, "deadzone_pct") == 0)  c->deadzone_pct = clamp_int(atoi(val), 0, 50);
        else if (strcmp(key, "analog_curve") == 0)  c->analog_curve = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "master_volume") == 0) c->master_volume = clamp_int(atoi(val), 0, 100);
        else if (strcmp(key, "custom_music") == 0)  c->custom_music = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "music_volume") == 0)  c->music_volume = clamp_int(atoi(val), 0, 100);
        else if (strcmp(key, "music_shuffle") == 0) c->music_shuffle = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "music_loop") == 0)    c->music_loop = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "music_dir") == 0) {
            snprintf(c->music_dir, sizeof(c->music_dir), "%s", val);
        }
        else if (strcmp(key, "cheats_enabled") == 0) c->cheats_enabled = clamp_int(atoi(val), 0, 1);
        else if (strcmp(key, "cheat_flags") == 0)   c->cheat_flags = (unsigned int)strtoul(val, NULL, 0);
        else if (strcmp(key, "lan_port") == 0) {
            int p = atoi(val);
            c->lan_port = (p > 0 && p <= 65535) ? p : HOST_SIO_DEFAULT_PORT;
        } else if (strcmp(key, "lan_host_ip") == 0) {
            snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "%s", val[0] ? val : "127.0.0.1");
        }
    }
    fclose(fp);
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
    fprintf(fp, "scale=%d\n", clamp_int(c->scale, 1, 8));
    fprintf(fp, "wide=%d\n", c->wide ? 1 : 0);
    fprintf(fp, "pgxp=%d\n", c->pgxp ? 1 : 0);
    fprintf(fp, "sharpen=%d\n", clamp_int(c->sharpen, 0, 100));
    fprintf(fp, "scanlines=%d\n", clamp_int(c->scanlines, 0, 3));
    fprintf(fp, "lock_30fps=%d\n", c->lock_30fps ? 1 : 0);
    fprintf(fp, "smooth_60fps=%d\n", c->smooth_60fps ? 1 : 0);
    fprintf(fp, "fullscreen=%d\n", c->fullscreen ? 1 : 0);
    fprintf(fp, "vsync=%d\n", c->vsync ? 1 : 0);
    fprintf(fp, "skip_fmvs=%d\n", c->skip_fmvs ? 1 : 0);
    fprintf(fp, "custom_cutscenes=%d\n", c->custom_cutscenes ? 1 : 0);
    fprintf(fp, "cutscenes_dir=%s\n", c->cutscenes_dir);
    fprintf(fp, "camera_step=%d\n", clamp_int(c->camera_step, 0, 4));
    fprintf(fp, "deadzone_pct=%d\n", clamp_int(c->deadzone_pct, 0, 50));
    fprintf(fp, "analog_curve=%d\n", c->analog_curve ? 1 : 0);
    fprintf(fp, "master_volume=%d\n", clamp_int(c->master_volume, 0, 100));
    fprintf(fp, "custom_music=%d\n", c->custom_music ? 1 : 0);
    fprintf(fp, "music_volume=%d\n", clamp_int(c->music_volume, 0, 100));
    fprintf(fp, "music_shuffle=%d\n", c->music_shuffle ? 1 : 0);
    fprintf(fp, "music_loop=%d\n", c->music_loop ? 1 : 0);
    fprintf(fp, "music_dir=%s\n", c->music_dir);
    fprintf(fp, "cheats_enabled=%d\n", c->cheats_enabled ? 1 : 0);
    fprintf(fp, "cheat_flags=0x%X\n", c->cheat_flags);
    fprintf(fp, "lan_port=%d\n", (c->lan_port > 0 && c->lan_port <= 65535) ? c->lan_port : HOST_SIO_DEFAULT_PORT);
    fprintf(fp, "lan_host_ip=%s\n", c->lan_host_ip[0] ? c->lan_host_ip : "127.0.0.1");
    fclose(fp);
    return 0;
}

void Host_ConfigApply(void) {
    AcConfig *c = Host_Config();
    PsxHd_SetScale(c->scale);
    PsxHd_SetWide(c->wide);
    PsxHd_SetPgxp(c->pgxp);
    Gte_PreciseHook = (c->pgxp && PsxHd_On()) ? Pgxp_Record : NULL;
    PsxHd_SetSharpen(c->sharpen);
    Host_InputSetDeadzonePct(c->deadzone_pct);
    Host_InputSetAnalogCurve(c->analog_curve);
    Host_AudioSetMasterVolume(c->master_volume);
    Host_MusicSetDir(c->music_dir);
    Host_MusicRefresh();
    Host_ApplyWindowConfig();
}
