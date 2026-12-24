#include <SDL3/SDL.h>
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "host/card.h"
#include "host/config.h"
#include "host/host.h"
#include "host/music.h"

#define MUSIC_RATE 44100
#define MUSIC_FADE_FRAMES 44100
#define MUSIC_MAX_POOL 64
#define MUSIC_SLOT_NEST 16

static char g_music_dir[1024];
static int g_dir_ready;
static int g_custom_dir;
static int g_companion_dir;

/* Audio-verified mapping from AC1 XA slots to official OST track titles. */
static const char *const k_slot_titles[MUSIC_SLOT_NEST + 1] = {
    "Circulation",         /* 0: BGM00_00 */
    "Dotted Line",         /* 1: BGM00_01 */
    "Junk Mail",           /* 2: BGM00_02 */
    "Integrity",           /* 3: BGM00_03 */
    "Fall Pipe",           /* 4: BGM00_04 */
    "High Fever",          /* 5: BGM00_05 */
    "A Pacifist",          /* 6: BGM00_06 */
    "Hoggishness",         /* 7: BGM00_07 */
    "Complete Physical",   /* 8: BGM01_00 */
    "Insurance Money",     /* 9: BGM01_01 */
    "Mai Tai",             /* 10: BGM01_02 */
    "Mercury",             /* 11: BGM01_03 */
    NULL,                  /* 12: BGM01_04 (short jingle, keep retail XA) */
    "Circulation",         /* 13: BGM01_05 */
    "Air",                 /* 14: BGM01_06 */
    NULL,                  /* 15: BGM01_07 (short jingle, keep retail XA) */
    "Shape Memory Alloys", /* 16: BGM02_00 (Nest / Garage) */
};

static int contains_ci(const char *haystack, const char *needle) {
    size_t nlen;
    const char *p;
    if (!haystack || !needle || !needle[0]) {
        return 0;
    }
    nlen = strlen(needle);
    for (p = haystack; *p != '\0'; p++) {
        size_t i;
        for (i = 0; i < nlen; i++) {
            if (p[i] == '\0' || tolower((unsigned char)p[i]) != tolower((unsigned char)needle[i])) {
                break;
            }
        }
        if (i == nlen) {
            return 1;
        }
    }
    return 0;
}

static int contains_ci_word(const char *haystack, const char *needle) {
    size_t nlen;
    const char *p;
    if (!haystack || !needle || !needle[0]) {
        return 0;
    }
    nlen = strlen(needle);
    for (p = haystack; *p != '\0'; p++) {
        size_t i;
        for (i = 0; i < nlen; i++) {
            if (p[i] == '\0' || tolower((unsigned char)p[i]) != tolower((unsigned char)needle[i])) {
                break;
            }
        }
        if (i == nlen) {
            int left_ok = (p == haystack) || !isalpha((unsigned char)p[-1]);
            int right_ok = (p[nlen] == '\0') || !isalpha((unsigned char)p[nlen]);
            if (left_ok && right_ok) {
                return 1;
            }
        }
    }
    return 0;
}

static int g_active_slot = -1;
static int g_active;
static int g_fade_pos;
static int g_game_mvol = 126;
static int g_game_bgm_vol = 62;
static int16_t *g_pcm;
static size_t g_pcm_frames;
static size_t g_pcm_pos;
static char g_last_path[1200];

static int dir_exists(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static void ensure_dir_path(void) {
    if (!g_dir_ready) {
        char exe_music[1152];
        snprintf(exe_music, sizeof(exe_music), "%smusic", Host_ExeDir());
        if (Host_IsPortable() || dir_exists(exe_music)) {
            snprintf(g_music_dir, sizeof(g_music_dir), "%smusic/", Host_ExeDir());
            g_companion_dir = 1;
        } else {
            const char *base = Host_CardGetDir();
            snprintf(g_music_dir, sizeof(g_music_dir), "%smusic/", base ? base : "");
            g_companion_dir = 0;
        }
        g_dir_ready = 1;
    }
}

static void slot_name(int slot, char *out, size_t out_sz) {
    if (slot == MUSIC_SLOT_NEST) {
        snprintf(out, out_sz, "BGM02_00");
    } else if (slot >= 0 && slot < 8) {
        snprintf(out, out_sz, "BGM00_%02d", slot);
    } else if (slot >= 8 && slot < 16) {
        snprintf(out, out_sz, "BGM01_%02d", slot - 8);
    } else {
        snprintf(out, out_sz, "BGM00_00");
    }
}

static int is_supported_ext(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    return SDL_strcasecmp(dot, ".wav") == 0 ||
           SDL_strcasecmp(dot, ".mp3") == 0 ||
           SDL_strcasecmp(dot, ".flac") == 0 ||
           SDL_strcasecmp(dot, ".ogg") == 0;
}

static int is_wav_file(const char *path) {
    const char *dot = strrchr(path, '.');
    return dot && SDL_strcasecmp(dot, ".wav") == 0;
}

static void clear_track(void) {
    free(g_pcm);
    g_pcm = NULL;
    g_pcm_frames = 0;
    g_pcm_pos = 0;
    g_active = 0;
    g_fade_pos = 0;
    g_last_path[0] = '\0';
}

static int load_wav_pcm(const char *path, int16_t **out_pcm, size_t *out_frames) {
    SDL_AudioSpec src_spec, dst_spec;
    Uint8 *raw = NULL;
    Uint32 raw_len = 0;
    Uint8 *conv = NULL;
    int conv_len = 0;

    if (!SDL_LoadWAV(path, &src_spec, &raw, &raw_len)) {
        return 0;
    }
    dst_spec.format = SDL_AUDIO_S16;
    dst_spec.channels = 2;
    dst_spec.freq = MUSIC_RATE;
    if (!SDL_ConvertAudioSamples(&src_spec, raw, (int)raw_len, &dst_spec, &conv, &conv_len) || conv_len < 4) {
        SDL_free(raw);
        if (conv) SDL_free(conv);
        return 0;
    }
    SDL_free(raw);
    *out_pcm = (int16_t *)malloc((size_t)conv_len);
    if (!*out_pcm) {
        SDL_free(conv);
        return 0;
    }
    memcpy(*out_pcm, conv, (size_t)conv_len);
    SDL_free(conv);
    *out_frames = (size_t)conv_len / 4u;
    return 1;
}

static SDL_Process *spawn_pipe_stdout(const char *const *args) {
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Process *proc;
    if (!props) {
        return NULL;
    }
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    proc = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    return proc;
}

static int load_ffmpeg_pcm(const char *path, int16_t **out_pcm, size_t *out_frames) {
    const char *args[13];
    SDL_Process *proc;
    SDL_IOStream *io;
    uint8_t *buf = NULL;
    size_t cap = 0, len = 0;
    int exitcode = -1;
    int capped = 0;

    args[0] = "ffmpeg";
    args[1] = "-loglevel";
    args[2] = "error";
    args[3] = "-i";
    args[4] = path;
    args[5] = "-f";
    args[6] = "s16le";
    args[7] = "-ac";
    args[8] = "2";
    args[9] = "-ar";
    args[10] = "44100";
    args[11] = "-";
    args[12] = NULL;

    proc = spawn_pipe_stdout(args);
    if (!proc) {
        return 0;
    }
    io = SDL_GetProcessOutput(proc);
    cap = 262144u;
    buf = (uint8_t *)malloc(cap);
    if (!io || !buf) {
        free(buf);
        SDL_KillProcess(proc, false);
        SDL_WaitProcess(proc, true, &exitcode);
        SDL_DestroyProcess(proc);
        return 0;
    }
    for (;;) {
        size_t n;
        if (len + 16384u > cap) {
            size_t ncap = cap * 2u;
            uint8_t *nb;
            if (ncap > 96u * 1024u * 1024u) {
                capped = 1;
                break;
            }
            nb = (uint8_t *)realloc(buf, ncap);
            if (!nb) {
                capped = 1;
                break;
            }
            buf = nb;
            cap = ncap;
        }
        n = SDL_ReadIO(io, buf + len, cap - len);
        if (n > 0) {
            len += n;
            continue;
        }
        if (SDL_GetIOStatus(io) == SDL_IO_STATUS_NOT_READY) {
            SDL_Delay(1);
            continue;
        }
        break;
    }
    if (capped) {
        SDL_KillProcess(proc, false);
    }
    SDL_WaitProcess(proc, true, &exitcode);
    SDL_DestroyProcess(proc);
    if (exitcode != 0 || len < 4) {
        free(buf);
        return 0;
    }
    *out_pcm = (int16_t *)buf;
    *out_frames = len / 4u;
    return 1;
}

typedef struct {
    const char *folder;
    char pool[MUSIC_MAX_POOL][1200];
    int count;
} SlotPoolCtx;

static SDL_EnumerationResult SDLCALL slot_pool_cb(void *userdata, const char *dirname, const char *fname) {
    SlotPoolCtx *ctx = (SlotPoolCtx *)userdata;
    (void)dirname;
    if (ctx->count >= MUSIC_MAX_POOL) {
        return SDL_ENUM_SUCCESS;
    }
    if (!fname || fname[0] == '.' || !is_supported_ext(fname)) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(ctx->pool[ctx->count], sizeof(ctx->pool[ctx->count]), "%s/%s", ctx->folder, fname);
    ctx->count++;
    return SDL_ENUM_CONTINUE;
}

typedef struct {
    const char *title;
    char std_pool[MUSIC_MAX_POOL][1200];
    char alb_pool[MUSIC_MAX_POOL][1200];
    int std_count;
    int alb_count;
} OstMatchCtx;

static SDL_EnumerationResult SDLCALL ost_match_cb(void *userdata, const char *dirname, const char *fname) {
    OstMatchCtx *ctx = (OstMatchCtx *)userdata;
    (void)dirname;
    if (!fname || fname[0] == '.' || !is_supported_ext(fname)) {
        return SDL_ENUM_CONTINUE;
    }
    if (!contains_ci_word(fname, ctx->title)) {
        return SDL_ENUM_CONTINUE;
    }
    if (contains_ci(fname, "Album Version")) {
        if (ctx->alb_count < MUSIC_MAX_POOL) {
            snprintf(ctx->alb_pool[ctx->alb_count], sizeof(ctx->alb_pool[ctx->alb_count]), "%s%s", g_music_dir, fname);
            ctx->alb_count++;
        }
    } else {
        if (ctx->std_count < MUSIC_MAX_POOL) {
            snprintf(ctx->std_pool[ctx->std_count], sizeof(ctx->std_pool[ctx->std_count]), "%s%s", g_music_dir, fname);
            ctx->std_count++;
        }
    }
    return SDL_ENUM_CONTINUE;
}

static int find_slot_file(int slot, char *out, size_t out_sz, int avoid_last) {
    static const char *const k_exts[4] = { ".wav", ".mp3", ".flac", ".ogg" };
    char name[32];
    char folder[1152];
    SlotPoolCtx pool_ctx;
    int i;

    ensure_dir_path();
    slot_name(slot, name, sizeof(name));

    /* 1. Random pool folder: <music_dir>/<SLOT>/ */
    snprintf(folder, sizeof(folder), "%s%s", g_music_dir, name);
    pool_ctx.folder = folder;
    pool_ctx.count = 0;
    if (SDL_EnumerateDirectory(folder, slot_pool_cb, &pool_ctx) && pool_ctx.count > 0) {
        int pick = 0;
        if (pool_ctx.count > 1 && (Host_Config()->music_shuffle || avoid_last)) {
            pick = rand() % pool_ctx.count;
            if (avoid_last && strcmp(pool_ctx.pool[pick], g_last_path) == 0) {
                pick = (pick + 1) % pool_ctx.count;
            }
        }
        snprintf(out, out_sz, "%s", pool_ctx.pool[pick]);
        return 1;
    }

    /* 2. Single file: <music_dir>/<SLOT>.{wav,mp3,flac,ogg} */
    for (i = 0; i < 4; i++) {
        FILE *fp;
        snprintf(out, out_sz, "%s%s%s", g_music_dir, name, k_exts[i]);
        fp = fopen(out, "rb");
        if (fp) {
            fclose(fp);
            return 1;
        }
    }
    /* 3. OST title match inside <music_dir> (read-only external OST folders). */
    if (slot >= 0 && slot <= MUSIC_SLOT_NEST && k_slot_titles[slot] != NULL) {
        OstMatchCtx match_ctx;
        match_ctx.title = k_slot_titles[slot];
        match_ctx.std_count = 0;
        match_ctx.alb_count = 0;
        (void)SDL_EnumerateDirectory(g_music_dir, ost_match_cb, &match_ctx);
        if (match_ctx.std_count > 0 || match_ctx.alb_count > 0) {
            char (*pool)[1200] = (match_ctx.std_count > 0) ? match_ctx.std_pool : match_ctx.alb_pool;
            int count = (match_ctx.std_count > 0) ? match_ctx.std_count : match_ctx.alb_count;
            int pick = 0;
            if (count > 1 && (Host_Config()->music_shuffle || avoid_last)) {
                pick = rand() % count;
                if (avoid_last && strcmp(pool[pick], g_last_path) == 0) {
                    pick = (pick + 1) % count;
                }
            } else if (count > 1) {
                int j;
                for (j = 1; j < count; j++) {
                    if (strcmp(pool[j], pool[pick]) < 0) {
                        pick = j;
                    }
                }
            }
            snprintf(out, out_sz, "%s", pool[pick]);
            return 1;
        }
    }
    return 0;
}

static int start_slot_track(int slot, int avoid_last) {
    char path[1200];
    int16_t *pcm = NULL;
    size_t frames = 0;
    int ok;

    if (!Host_Config()->custom_music) {
        clear_track();
        return 0;
    }
    if (!find_slot_file(slot, path, sizeof(path), avoid_last)) {
        clear_track();
        return 0;
    }
    ok = is_wav_file(path) ? load_wav_pcm(path, &pcm, &frames) : load_ffmpeg_pcm(path, &pcm, &frames);
    if (!ok || !pcm || frames == 0) {
        clear_track();
        return 0;
    }
    free(g_pcm);
    g_pcm = pcm;
    g_pcm_frames = frames;
    g_pcm_pos = 0;
    g_fade_pos = 0;
    g_active = 1;
    snprintf(g_last_path, sizeof(g_last_path), "%s", path);
    printf("[music] slot %d playing %s (%zu frames)\n", slot, path, frames);
    fflush(stdout);
    return 1;
}

void Host_MusicSetDir(const char *dir) {
    size_t n;
    if (!dir || !dir[0]) {
        g_custom_dir = 0;
        g_companion_dir = 0;
        g_dir_ready = 0;
        return;
    }
    n = strlen(dir);
    if (n >= sizeof(g_music_dir) - 16) {
        n = sizeof(g_music_dir) - 16;
    }
    memcpy(g_music_dir, dir, n);
    if (n > 0 && g_music_dir[n - 1] != '/' && g_music_dir[n - 1] != '\\') {
        g_music_dir[n++] = '/';
    }
    g_music_dir[n] = '\0';
    g_custom_dir = 1;
    g_companion_dir = 0;
    g_dir_ready = 1;
}

void Host_MusicRefresh(void) {
    if (!Host_Config()->custom_music) {
        clear_track();
        return;
    }
    if (g_active_slot >= 0 && !g_active) {
        start_slot_track(g_active_slot, 0);
    }
}

void Host_MusicInit(void) {
    ensure_dir_path();
    printf("[music] dir=%s (custom_music=%d, companion=%d)\n",
           g_music_dir, Host_Config()->custom_music ? 1 : 0, (!g_custom_dir && g_companion_dir) ? 1 : 0);
    fflush(stdout);
    srand((unsigned int)time(NULL) ^ (unsigned int)(SDL_GetTicksNS() & 0xFFFFFFFFu));
    if (Host_Config()->custom_music && !g_custom_dir && !g_companion_dir) {
        char tracks_path[1200];
        FILE *fp;
        int s;
        SDL_CreateDirectory(g_music_dir);
        for (s = 0; s <= MUSIC_SLOT_NEST; s++) {
            char name[32], sub[1152];
            slot_name(s, name, sizeof(name));
            snprintf(sub, sizeof(sub), "%s%s", g_music_dir, name);
            SDL_CreateDirectory(sub);
        }
        snprintf(tracks_path, sizeof(tracks_path), "%sTRACKS.txt", g_music_dir);
        fp = fopen(tracks_path, "r");
        if (fp) {
            fclose(fp);
        } else {
            fp = fopen(tracks_path, "w");
            if (fp) {
                fprintf(fp, "Armored Core PC - Custom Soundtrack\n\n");
                fprintf(fp, "Place single files (BGM00_00.wav/.mp3/.flac/.ogg) or random pools inside\n");
                fprintf(fp, "matching folders (e.g. BGM02_00/).\n");
                fprintf(fp, "BGM02_00 = Raven's Nest and Garage\n");
                fprintf(fp, "BGM00_00..07 = Mission XA bank 0\n");
                fprintf(fp, "BGM01_00..07 = Mission XA bank 1\n");
                fclose(fp);
            }
        }
    }
}

void Host_MusicShutdown(void) {
    clear_track();
    g_active_slot = -1;
}

void Host_MusicOnXaStart(int bank, int chan) {
    int slot = (bank ? 8 : 0) + (chan & 7);
    g_active_slot = slot;
    start_slot_track(slot, 0);
}

void Host_MusicOnXaStop(void) {
    if (g_active_slot >= 0 && g_active_slot < MUSIC_SLOT_NEST) {
        clear_track();
        g_active_slot = -1;
    }
}

void Host_MusicOnNestStart(void) {
    if (g_active_slot == MUSIC_SLOT_NEST && g_active) {
        return;
    }
    g_active_slot = MUSIC_SLOT_NEST;
    start_slot_track(MUSIC_SLOT_NEST, 0);
}

void Host_MusicOnNestStop(void) {
    if (g_active_slot == MUSIC_SLOT_NEST) {
        clear_track();
        g_active_slot = -1;
    }
}

int Host_MusicIsActive(void) {
    return g_active && Host_Config()->custom_music;
}

int Host_MusicIsCompanion(void) {
    ensure_dir_path();
    return !g_custom_dir && g_companion_dir;
}

int Host_MusicIsXaSlot(void) {
    return g_active_slot >= 0 && g_active_slot < MUSIC_SLOT_NEST;
}

void Host_MusicSetGameMasterVol(int vol127) {
    if (vol127 < 0) vol127 = 0;
    if (vol127 > 126) vol127 = 126;
    g_game_mvol = vol127;
}

void Host_MusicSetGameBgmVol(int vol127) {
    if (vol127 < 0) vol127 = 0;
    if (vol127 > 126) vol127 = 126;
    g_game_bgm_vol = vol127;
}

int Host_MusicEffectiveGainQ12(void) {
    int64_t gain;
    if (g_game_bgm_vol <= 0 || g_game_mvol <= 0) {
        return 0;
    }
    gain = ((int64_t)g_game_bgm_vol * g_game_mvol * 4096LL) / (126LL * 126LL);
    if (gain < 0) gain = 0;
    if (gain > 4096) gain = 4096;
    return (int)gain;
}

void Host_MusicMix(int16_t *stereo_buf, int frames) {
    int gain_q12, i;
    if (!stereo_buf || frames <= 0 || !Host_MusicIsActive() || !g_pcm || g_pcm_frames == 0) {
        return;
    }
    gain_q12 = Host_MusicEffectiveGainQ12();
    if (gain_q12 <= 0) {
        for (i = 0; i < frames; i++) {
            if (g_fade_pos < MUSIC_FADE_FRAMES) {
                g_fade_pos++;
            }
            if (g_pcm_pos >= g_pcm_frames) {
                if (!Host_Config()->music_loop) {
                    clear_track();
                    return;
                }
                if (!start_slot_track(g_active_slot, 1)) {
                    return;
                }
            }
            g_pcm_pos++;
        }
        return;
    }
    for (i = 0; i < frames; i++) {
        int32_t l, r, ml, mr;
        int sample_gain = gain_q12;
        if (g_fade_pos < MUSIC_FADE_FRAMES) {
            sample_gain = (int)(((int64_t)sample_gain * g_fade_pos) / MUSIC_FADE_FRAMES);
            g_fade_pos++;
        }
        if (g_pcm_pos >= g_pcm_frames) {
            if (!Host_Config()->music_loop) {
                clear_track();
                return;
            }
            if (!start_slot_track(g_active_slot, 1)) {
                return;
            }
        }
        l = ((int32_t)g_pcm[g_pcm_pos * 2u + 0u] * sample_gain) >> 12;
        r = ((int32_t)g_pcm[g_pcm_pos * 2u + 1u] * sample_gain) >> 12;
        g_pcm_pos++;
        ml = (int32_t)stereo_buf[i * 2 + 0] + l;
        mr = (int32_t)stereo_buf[i * 2 + 1] + r;
        if (ml > 32767) ml = 32767;
        if (ml < -32768) ml = -32768;
        if (mr > 32767) mr = 32767;
        if (mr < -32768) mr = -32768;
        stereo_buf[i * 2 + 0] = (int16_t)ml;
        stereo_buf[i * 2 + 1] = (int16_t)mr;
    }
}
