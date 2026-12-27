#include <SDL3/SDL.h>
#include <ctype.h>
#include <math.h>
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
#define MUSIC_LOOP_XFADE (MUSIC_RATE * 15 / 100) /* 150 ms seamless loop crossfade */
#define MUSIC_ORIG_ROTATE_FRAMES (MUSIC_RATE * 120u) /* 2 minutes before rotating off original */
#define MUSIC_RELOAD_CHECK_FRAMES (MUSIC_RATE * 2u)
#define MUSIC_MAX_POOL 64
#define MUSIC_SLOT_NEST 16
#define MUSIC_MAX_MOD_DIRS 32

static char g_music_dir[1024];
static char g_mod_music_dirs[MUSIC_MAX_MOD_DIRS][1024];
static int g_mod_music_count;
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

typedef enum {
    MUSIC_JOB_NONE = 0,
    MUSIC_JOB_LOAD_SLOT,
    MUSIC_JOB_LIVE_RELOAD
} MusicJobKind;

typedef struct {
    MusicJobKind kind;
    uint64_t gen;
    int slot;
    int avoid_last;
    int allow_xfade;
    int shuffle;
    int include_orig;
    int playing_orig;
    char music_dir[1024];
    char mod_dirs[MUSIC_MAX_MOD_DIRS][1024];
    int mod_dir_count;
    char last_path[1200];
    Sint64 last_mtime;
    Uint64 last_size;
} MusicJob;

typedef enum {
    MUSIC_RES_NONE = 0,
    MUSIC_RES_TRACK,
    MUSIC_RES_ORIG,
    MUSIC_RES_EMPTY,
    MUSIC_RES_RELOAD_PCM,
    MUSIC_RES_RELOAD_MISSING
} MusicResKind;

typedef struct {
    MusicResKind kind;
    uint64_t gen;
    int slot;
    int allow_xfade;
    int16_t *pcm;
    size_t frames;
    int norm_q12;
    char path[1200];
    Sint64 mtime;
    Uint64 fsize;
} MusicResult;

static int g_active_slot = -1;
static int g_pending_slot = -1;
static int g_active;
static int g_playing_orig;
static size_t g_orig_frames_left;
static int g_fade_pos;
static int g_game_mvol = 126;
static int g_game_bgm_vol = 62;
static int16_t *g_pcm;
static size_t g_pcm_frames;
static size_t g_pcm_pos;
static int g_track_norm_q12 = 4096;
static char g_last_path[1200];
static Sint64 g_last_mtime;
static Uint64 g_last_size;
static size_t g_reload_check_frames;
static int16_t *g_old_pcm;
static size_t g_old_frames;
static size_t g_old_pos;
static int g_old_norm_q12 = 4096;
static size_t g_xfade_pos;
static size_t g_xfade_len;

static SDL_Thread *g_worker;
static SDL_Mutex *g_lock;
static SDL_Condition *g_cond;
static SDL_Condition *g_done_cond;
static int g_worker_quit;
static int g_worker_busy;
static uint64_t g_req_gen;
static SDL_AtomicInt g_atomic_gen;
static int g_load_in_flight;
static MusicJob g_pending_job;
static MusicResult g_ready_res;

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

static void clear_old_track(void) {
    free(g_old_pcm);
    g_old_pcm = NULL;
    g_old_frames = 0;
    g_old_pos = 0;
    g_old_norm_q12 = 4096;
    g_xfade_pos = 0;
    g_xfade_len = 0;
}

static void clear_track(void) {
    clear_old_track();
    free(g_pcm);
    g_pcm = NULL;
    g_pcm_frames = 0;
    g_pcm_pos = 0;
    g_track_norm_q12 = 4096;
    g_active = 0;
    g_playing_orig = 0;
    g_orig_frames_left = 0;
    g_fade_pos = 0;
    g_last_path[0] = '\0';
    g_last_mtime = 0;
    g_last_size = 0;
    g_reload_check_frames = 0;
}

int Host_MusicComputeNormGainQ12(const int16_t *pcm, size_t frames) {
    size_t max_frames = (size_t)MUSIC_RATE * 30u;
    size_t n = frames < max_frames ? frames : max_frames;
    size_t i, count = 0;
    double sum_sq = 0.0, rms, gain;
    int q12;

    if (!pcm || n == 0) {
        return 4096;
    }
    for (i = 0; i < n; i += 4) {
        double l = (double)pcm[i * 2u + 0u];
        double r = (double)pcm[i * 2u + 1u];
        sum_sq += l * l + r * r;
        count += 2u;
    }
    if (count == 0) {
        return 4096;
    }
    rms = sqrt(sum_sq / (double)count);
    if (rms < 64.0) {
        return 4096;
    }
    gain = 6500.0 / rms;
    q12 = (int)(gain * 4096.0 + 0.5);
    if (q12 < 1024) q12 = 1024;
    if (q12 > 10240) q12 = 10240;
    return q12;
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

static uint32_t worker_rand_u32(uint32_t *state) {
    uint32_t x = *state;
    if (x == 0) {
        x = 0x9E3779B9u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int load_ffmpeg_pcm(const char *path, uint64_t expected_gen, int16_t **out_pcm, size_t *out_frames) {
    const char *args[13];
    SDL_Process *proc;
    SDL_IOStream *io;
    uint8_t *buf = NULL;
    size_t cap = 0, len = 0;
    int exitcode = -1;
    int aborted = 0;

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
        if (SDL_GetAtomicInt(&g_atomic_gen) != (int)expected_gen) {
            aborted = 1;
            break;
        }
        if (len + 16384u > cap) {
            size_t ncap = cap * 2u;
            uint8_t *nb;
            if (ncap > 96u * 1024u * 1024u) {
                aborted = 1;
                break;
            }
            nb = (uint8_t *)realloc(buf, ncap);
            if (!nb) {
                aborted = 1;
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
    if (aborted) {
        SDL_KillProcess(proc, false);
    }
    SDL_WaitProcess(proc, true, &exitcode);
    SDL_DestroyProcess(proc);
    if (aborted || exitcode != 0 || len < 4) {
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
    const char *music_dir;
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
            snprintf(ctx->alb_pool[ctx->alb_count], sizeof(ctx->alb_pool[ctx->alb_count]), "%s%s", ctx->music_dir, fname);
            ctx->alb_count++;
        }
    } else {
        if (ctx->std_count < MUSIC_MAX_POOL) {
            snprintf(ctx->std_pool[ctx->std_count], sizeof(ctx->std_pool[ctx->std_count]), "%s%s", ctx->music_dir, fname);
            ctx->std_count++;
        }
    }
    return SDL_ENUM_CONTINUE;
}

static int find_slot_file_in_dir(const MusicJob *job, const char *base_dir, uint32_t *rng, char *out, size_t out_sz) {
    static const char *const k_exts[4] = { ".wav", ".mp3", ".flac", ".ogg" };
    char name[32];
    char folder[1152];
    SlotPoolCtx pool_ctx;
    int i;

    if (!base_dir || !base_dir[0]) {
        return 0;
    }
    slot_name(job->slot, name, sizeof(name));

    /* 1. Random pool folder: <base_dir>/<SLOT>/ */
    snprintf(folder, sizeof(folder), "%s%s", base_dir, name);
    pool_ctx.folder = folder;
    pool_ctx.count = 0;
    if (SDL_EnumerateDirectory(folder, slot_pool_cb, &pool_ctx) && pool_ctx.count > 0) {
        int allow_orig = job->include_orig && (job->shuffle || job->avoid_last);
        int choices = allow_orig ? (pool_ctx.count + 1) : pool_ctx.count;
        int pick = 0;
        if (choices > 1 && (job->shuffle || job->avoid_last)) {
            pick = (int)(worker_rand_u32(rng) % (uint32_t)choices);
            if (job->avoid_last && pick == pool_ctx.count && job->playing_orig) {
                pick = 0;
            } else if (job->avoid_last && pick < pool_ctx.count && strcmp(pool_ctx.pool[pick], job->last_path) == 0) {
                pick = (pick + 1) % choices;
            }
        }
        if (pick == pool_ctx.count) {
            return 2;
        }
        snprintf(out, out_sz, "%s", pool_ctx.pool[pick]);
        return 1;
    }

    /* 2. Single file: <base_dir>/<SLOT>.{wav,mp3,flac,ogg} */
    for (i = 0; i < 4; i++) {
        FILE *fp;
        snprintf(out, out_sz, "%s%s%s", base_dir, name, k_exts[i]);
        fp = fopen(out, "rb");
        if (fp) {
            fclose(fp);
            if (job->include_orig && (job->shuffle || job->avoid_last)) {
                if (!job->avoid_last || !job->playing_orig) {
                    if ((worker_rand_u32(rng) & 1u) == 1u) {
                        return 2;
                    }
                }
            }
            return 1;
        }
    }
    /* 3. OST title match inside <base_dir> (read-only external OST folders). */
    if (job->slot >= 0 && job->slot <= MUSIC_SLOT_NEST && k_slot_titles[job->slot] != NULL) {
        OstMatchCtx match_ctx;
        match_ctx.music_dir = base_dir;
        match_ctx.title = k_slot_titles[job->slot];
        match_ctx.std_count = 0;
        match_ctx.alb_count = 0;
        (void)SDL_EnumerateDirectory(base_dir, ost_match_cb, &match_ctx);
        if (match_ctx.std_count > 0 || match_ctx.alb_count > 0) {
            char (*pool)[1200] = (match_ctx.std_count > 0) ? match_ctx.std_pool : match_ctx.alb_pool;
            int count = (match_ctx.std_count > 0) ? match_ctx.std_count : match_ctx.alb_count;
            int allow_orig = job->include_orig && (job->shuffle || job->avoid_last);
            int choices = allow_orig ? (count + 1) : count;
            int pick = 0;
            if (choices > 1 && (job->shuffle || job->avoid_last)) {
                pick = (int)(worker_rand_u32(rng) % (uint32_t)choices);
                if (job->avoid_last && pick == count && job->playing_orig) {
                    pick = 0;
                } else if (job->avoid_last && pick < count && strcmp(pool[pick], job->last_path) == 0) {
                    pick = (pick + 1) % choices;
                }
            } else if (count > 1) {
                int j;
                for (j = 1; j < count; j++) {
                    if (strcmp(pool[j], pool[pick]) < 0) {
                        pick = j;
                    }
                }
            }
            if (pick == count) {
                return 2;
            }
            snprintf(out, out_sz, "%s", pool[pick]);
            return 1;
        }
    }
    return 0;
}

static int find_slot_file_job(const MusicJob *job, uint32_t *rng, char *out, size_t out_sz) {
    int k;
    for (k = job->mod_dir_count - 1; k >= 0; k--) {
        int r = find_slot_file_in_dir(job, job->mod_dirs[k], rng, out, out_sz);
        if (r != 0) {
            return r;
        }
    }
    return find_slot_file_in_dir(job, job->music_dir, rng, out, out_sz);
}

static int load_pcm_path(const char *path, uint64_t expected_gen, int16_t **out_pcm, size_t *out_frames, Sint64 *out_mtime, Uint64 *out_size) {
    SDL_PathInfo info;
    int ok = is_wav_file(path) ? load_wav_pcm(path, out_pcm, out_frames) : load_ffmpeg_pcm(path, expected_gen, out_pcm, out_frames);
    if (!ok || !*out_pcm || *out_frames == 0) {
        return 0;
    }
    if (SDL_GetPathInfo(path, &info)) {
        if (out_mtime) *out_mtime = info.modify_time;
        if (out_size) *out_size = info.size;
    } else {
        if (out_mtime) *out_mtime = 0;
        if (out_size) *out_size = 0;
    }
    return 1;
}

static int SDLCALL music_worker_main(void *unused) {
    uint32_t rng_state;
    (void)unused;
    rng_state = (uint32_t)(SDL_GetTicksNS() ^ (uint64_t)(uintptr_t)&rng_state);
    if (rng_state == 0) {
        rng_state = 0x12345678u;
    }

    for (;;) {
        MusicJob job;
        MusicResult res;

        SDL_LockMutex(g_lock);
        while (!g_worker_quit && g_pending_job.kind == MUSIC_JOB_NONE) {
            SDL_WaitCondition(g_cond, g_lock);
        }
        if (g_worker_quit) {
            SDL_BroadcastCondition(g_done_cond);
            SDL_UnlockMutex(g_lock);
            break;
        }
        job = g_pending_job;
        g_pending_job.kind = MUSIC_JOB_NONE;
        g_worker_busy = 1;
        SDL_UnlockMutex(g_lock);

        memset(&res, 0, sizeof(res));
        res.gen = job.gen;
        res.slot = job.slot;
        res.allow_xfade = job.allow_xfade;

        if (job.kind == MUSIC_JOB_LOAD_SLOT) {
            char path[1200];
            int find_rc = find_slot_file_job(&job, &rng_state, path, sizeof(path));
            if (find_rc == 2) {
                res.kind = MUSIC_RES_ORIG;
            } else if (find_rc == 1) {
                int16_t *pcm = NULL;
                size_t frames = 0;
                Sint64 mtime = 0;
                Uint64 fsize = 0;
                if (load_pcm_path(path, job.gen, &pcm, &frames, &mtime, &fsize)) {
                    res.kind = MUSIC_RES_TRACK;
                    res.pcm = pcm;
                    res.frames = frames;
                    res.norm_q12 = Host_MusicComputeNormGainQ12(pcm, frames);
                    snprintf(res.path, sizeof(res.path), "%s", path);
                    res.mtime = mtime;
                    res.fsize = fsize;
                } else {
                    res.kind = MUSIC_RES_EMPTY;
                }
            } else {
                res.kind = MUSIC_RES_EMPTY;
            }
        } else if (job.kind == MUSIC_JOB_LIVE_RELOAD) {
            SDL_PathInfo info;
            if (!SDL_GetPathInfo(job.last_path, &info)) {
                res.kind = MUSIC_RES_RELOAD_MISSING;
            } else if (info.modify_time != job.last_mtime || info.size != job.last_size) {
                int16_t *pcm = NULL;
                size_t frames = 0;
                Sint64 mtime = 0;
                Uint64 fsize = 0;
                if (load_pcm_path(job.last_path, job.gen, &pcm, &frames, &mtime, &fsize)) {
                    res.kind = MUSIC_RES_RELOAD_PCM;
                    res.pcm = pcm;
                    res.frames = frames;
                    res.norm_q12 = Host_MusicComputeNormGainQ12(pcm, frames);
                    snprintf(res.path, sizeof(res.path), "%s", job.last_path);
                    res.mtime = mtime;
                    res.fsize = fsize;
                }
            }
        }

        SDL_LockMutex(g_lock);
        if (res.kind != MUSIC_RES_NONE) {
            if (job.gen == g_req_gen && !g_worker_quit) {
                free(g_ready_res.pcm);
                g_ready_res = res;
            } else {
                free(res.pcm);
            }
        }
        g_worker_busy = 0;
        SDL_BroadcastCondition(g_done_cond);
        SDL_UnlockMutex(g_lock);
    }
    return 0;
}

static int ensure_worker_started(void) {
    if (g_worker) {
        return 1;
    }
    if (!g_lock) {
        g_lock = SDL_CreateMutex();
        if (!g_lock) {
            return 0;
        }
    }
    if (!g_cond) {
        g_cond = SDL_CreateCondition();
        if (!g_cond) {
            SDL_DestroyMutex(g_lock);
            g_lock = NULL;
            return 0;
        }
    }
    if (!g_done_cond) {
        g_done_cond = SDL_CreateCondition();
        if (!g_done_cond) {
            SDL_DestroyCondition(g_cond);
            SDL_DestroyMutex(g_lock);
            g_cond = NULL;
            g_lock = NULL;
            return 0;
        }
    }
    g_worker_quit = 0;
    g_worker_busy = 0;
    memset(&g_pending_job, 0, sizeof(g_pending_job));
    memset(&g_ready_res, 0, sizeof(g_ready_res));
    g_worker = SDL_CreateThread(music_worker_main, "ac1_music", NULL);
    if (!g_worker) {
        SDL_DestroyCondition(g_done_cond);
        SDL_DestroyCondition(g_cond);
        SDL_DestroyMutex(g_lock);
        g_done_cond = NULL;
        g_cond = NULL;
        g_lock = NULL;
        return 0;
    }
    return 1;
}

static void cancel_async_jobs(void) {
    if (g_lock) {
        SDL_LockMutex(g_lock);
        g_req_gen++;
        SDL_SetAtomicInt(&g_atomic_gen, (int)g_req_gen);
        g_pending_job.kind = MUSIC_JOB_NONE;
        free(g_ready_res.pcm);
        memset(&g_ready_res, 0, sizeof(g_ready_res));
        SDL_UnlockMutex(g_lock);
    }
    g_load_in_flight = 0;
}

static void queue_slot_load(int slot, int avoid_last, int allow_xfade) {
    MusicJob job;
    AcConfig *cfg = Host_Config();

    if (!cfg->custom_music) {
        cancel_async_jobs();
        clear_track();
        return;
    }
    ensure_dir_path();
    if (!ensure_worker_started()) {
        clear_track();
        return;
    }
    memset(&job, 0, sizeof(job));
    job.kind = MUSIC_JOB_LOAD_SLOT;
    job.slot = slot;
    job.avoid_last = avoid_last;
    job.allow_xfade = allow_xfade;
    job.shuffle = cfg->music_shuffle ? 1 : 0;
    job.include_orig = cfg->music_include_orig ? 1 : 0;
    job.playing_orig = g_playing_orig ? 1 : 0;
    snprintf(job.music_dir, sizeof(job.music_dir), "%s", g_music_dir);
    job.mod_dir_count = g_mod_music_count;
    if (job.mod_dir_count > 0) {
        memcpy(job.mod_dirs, g_mod_music_dirs, (size_t)job.mod_dir_count * sizeof(job.mod_dirs[0]));
    }
    snprintf(job.last_path, sizeof(job.last_path), "%s", g_last_path);

    SDL_LockMutex(g_lock);
    g_req_gen++;
    SDL_SetAtomicInt(&g_atomic_gen, (int)g_req_gen);
    job.gen = g_req_gen;
    free(g_ready_res.pcm);
    memset(&g_ready_res, 0, sizeof(g_ready_res));
    g_pending_job = job;
    SDL_SignalCondition(g_cond);
    SDL_UnlockMutex(g_lock);
    g_load_in_flight = 1;
}

static void queue_live_reload_check(void) {
    if (!g_active || !g_last_path[0] || !g_lock || g_load_in_flight) {
        return;
    }
    SDL_LockMutex(g_lock);
    if (g_pending_job.kind != MUSIC_JOB_NONE || g_worker_busy) {
        SDL_UnlockMutex(g_lock);
        return;
    }
    memset(&g_pending_job, 0, sizeof(g_pending_job));
    g_pending_job.kind = MUSIC_JOB_LIVE_RELOAD;
    g_pending_job.gen = g_req_gen;
    g_pending_job.slot = g_active_slot;
    snprintf(g_pending_job.last_path, sizeof(g_pending_job.last_path), "%s", g_last_path);
    g_pending_job.last_mtime = g_last_mtime;
    g_pending_job.last_size = g_last_size;
    SDL_SignalCondition(g_cond);
    SDL_UnlockMutex(g_lock);
}

static void poll_async_result(void) {
    MusicResult res;
    int xfade_sec;

    if (!g_lock) {
        return;
    }
    SDL_LockMutex(g_lock);
    if (g_ready_res.kind == MUSIC_RES_NONE) {
        SDL_UnlockMutex(g_lock);
        return;
    }
    res = g_ready_res;
    memset(&g_ready_res, 0, sizeof(g_ready_res));
    SDL_UnlockMutex(g_lock);

    if (res.gen != g_req_gen || !Host_Config()->custom_music) {
        if (!Host_Config()->custom_music && res.gen == g_req_gen) {
            g_load_in_flight = 0;
        }
        free(res.pcm);
        return;
    }

    switch (res.kind) {
    case MUSIC_RES_TRACK:
        g_load_in_flight = 0;
        xfade_sec = Host_Config()->music_crossfade;
        if (res.allow_xfade && xfade_sec > 0 && g_active && g_pcm && g_pcm_pos < g_pcm_frames) {
            size_t want = (size_t)xfade_sec * MUSIC_RATE;
            size_t rem = g_pcm_frames - g_pcm_pos;
            if (want > rem) want = rem;
            if (want > res.frames) want = res.frames;
            clear_old_track();
            g_old_pcm = g_pcm;
            g_old_frames = g_pcm_frames;
            g_old_pos = g_pcm_pos;
            g_old_norm_q12 = g_track_norm_q12;
            g_xfade_pos = 0;
            g_xfade_len = want;
            g_fade_pos = MUSIC_FADE_FRAMES;
        } else {
            clear_old_track();
            free(g_pcm);
            g_fade_pos = 0;
        }
        g_pcm = res.pcm;
        g_pcm_frames = res.frames;
        g_pcm_pos = 0;
        g_track_norm_q12 = res.norm_q12;
        g_active = 1;
        g_playing_orig = 0;
        g_orig_frames_left = 0;
        g_reload_check_frames = 0;
        g_last_mtime = res.mtime;
        g_last_size = res.fsize;
        snprintf(g_last_path, sizeof(g_last_path), "%s", res.path);
        printf("[music] slot %d playing %s (%zu frames, norm_q12=%d)\n", res.slot, res.path, res.frames, res.norm_q12);
        fflush(stdout);
        break;
    case MUSIC_RES_ORIG:
        g_load_in_flight = 0;
        clear_track();
        g_playing_orig = 1;
        g_orig_frames_left = MUSIC_ORIG_ROTATE_FRAMES;
        printf("[music] slot %d playing original track (rotate in 120s)\n", res.slot);
        fflush(stdout);
        break;
    case MUSIC_RES_EMPTY:
        g_load_in_flight = 0;
        clear_track();
        break;
    case MUSIC_RES_RELOAD_PCM:
        if (g_active && strcmp(g_last_path, res.path) == 0) {
            clear_old_track();
            free(g_pcm);
            g_pcm = res.pcm;
            g_pcm_frames = res.frames;
            g_pcm_pos = 0;
            g_track_norm_q12 = res.norm_q12;
            g_fade_pos = 0;
            g_last_mtime = res.mtime;
            g_last_size = res.fsize;
            printf("[music] live reloaded %s (%zu frames)\n", g_last_path, res.frames);
            fflush(stdout);
        } else {
            free(res.pcm);
        }
        break;
    case MUSIC_RES_RELOAD_MISSING:
        if (g_active && g_active_slot >= 0) {
            queue_slot_load(g_active_slot, 0, 1);
        }
        break;
    case MUSIC_RES_NONE:
    default:
        free(res.pcm);
        break;
    }
}

void Host_MusicClearModDirs(void) {
    g_mod_music_count = 0;
}

int Host_MusicAddModDir(const char *dir) {
    size_t n;
    int idx;
    if (!dir || !dir[0] || g_mod_music_count >= MUSIC_MAX_MOD_DIRS) {
        return -1;
    }
    idx = g_mod_music_count;
    n = strlen(dir);
    if (n >= sizeof(g_mod_music_dirs[idx]) - 2) {
        n = sizeof(g_mod_music_dirs[idx]) - 2;
    }
    memcpy(g_mod_music_dirs[idx], dir, n);
    if (n > 0 && g_mod_music_dirs[idx][n - 1] != '/' && g_mod_music_dirs[idx][n - 1] != '\\') {
        g_mod_music_dirs[idx][n++] = '/';
    }
    g_mod_music_dirs[idx][n] = '\0';
    g_mod_music_count++;
    return idx;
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
        cancel_async_jobs();
        clear_track();
        g_pending_slot = -1;
        return;
    }
    if (g_active_slot >= 0 && !g_active && !g_playing_orig && !g_load_in_flight) {
        queue_slot_load(g_active_slot, 0, 0);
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
    if (g_lock) {
        SDL_LockMutex(g_lock);
        g_req_gen++;
        SDL_SetAtomicInt(&g_atomic_gen, (int)g_req_gen);
        g_pending_job.kind = MUSIC_JOB_NONE;
        g_worker_quit = 1;
        SDL_SignalCondition(g_cond);
        SDL_UnlockMutex(g_lock);
    }
    if (g_worker) {
        SDL_WaitThread(g_worker, NULL);
        g_worker = NULL;
    }
    free(g_ready_res.pcm);
    memset(&g_ready_res, 0, sizeof(g_ready_res));
    memset(&g_pending_job, 0, sizeof(g_pending_job));
    if (g_done_cond) {
        SDL_DestroyCondition(g_done_cond);
        g_done_cond = NULL;
    }
    if (g_cond) {
        SDL_DestroyCondition(g_cond);
        g_cond = NULL;
    }
    if (g_lock) {
        SDL_DestroyMutex(g_lock);
        g_lock = NULL;
    }
    g_worker_quit = 0;
    g_worker_busy = 0;
    g_load_in_flight = 0;
    clear_track();
    g_active_slot = -1;
    g_pending_slot = -1;
}

void Host_MusicOnXaStart(int bank, int chan) {
    int slot = (bank ? 8 : 0) + (chan & 7);
    poll_async_result();
    if (Host_Config()->music_finish_track && g_active && g_pcm && g_pcm_pos < g_pcm_frames && slot != g_active_slot) {
        g_pending_slot = slot;
        return;
    }
    g_pending_slot = -1;
    g_active_slot = slot;
    queue_slot_load(slot, 0, 1);
}

void Host_MusicOnXaStop(void) {
    if (g_active_slot >= 0 && g_active_slot < MUSIC_SLOT_NEST) {
        cancel_async_jobs();
        clear_track();
        g_active_slot = -1;
        g_pending_slot = -1;
    }
}

void Host_MusicOnNestStart(void) {
    poll_async_result();
    if (g_active_slot == MUSIC_SLOT_NEST && (g_active || g_playing_orig || g_load_in_flight)) {
        return;
    }
    if (Host_Config()->music_finish_track && g_active && g_pcm && g_pcm_pos < g_pcm_frames && g_active_slot != MUSIC_SLOT_NEST) {
        g_pending_slot = MUSIC_SLOT_NEST;
        return;
    }
    g_pending_slot = -1;
    g_active_slot = MUSIC_SLOT_NEST;
    queue_slot_load(MUSIC_SLOT_NEST, 0, 1);
}

void Host_MusicOnNestStop(void) {
    if (g_active_slot == MUSIC_SLOT_NEST) {
        cancel_async_jobs();
        clear_track();
        g_active_slot = -1;
        g_pending_slot = -1;
    }
}

void Host_MusicNextTrack(void) {
    int slot = g_active_slot >= 0 ? g_active_slot : MUSIC_SLOT_NEST;
    poll_async_result();
    g_pending_slot = -1;
    g_active_slot = slot;
    queue_slot_load(slot, 1, 1);
}

void Host_MusicGetNowPlaying(char *out, size_t out_sz) {
    if (!out || out_sz == 0) {
        return;
    }
    poll_async_result();
    if (g_active && g_last_path[0]) {
        const char *slash = strrchr(g_last_path, '/');
        const char *bslash = strrchr(g_last_path, '\\');
        const char *base = slash;
        if (bslash && (!base || bslash > base)) {
            base = bslash;
        }
        snprintf(out, out_sz, "%s", base ? base + 1 : g_last_path);
    } else if (g_playing_orig) {
        snprintf(out, out_sz, "Original track");
    } else {
        snprintf(out, out_sz, "None");
    }
}

int Host_MusicIsActive(void) {
    poll_async_result();
    return g_active && Host_Config()->custom_music;
}

int Host_MusicShouldMuteOrig(void) {
    poll_async_result();
    return (g_active || g_load_in_flight) && Host_Config()->custom_music;
}

void Host_MusicWaitIdle(void) {
    if (g_lock) {
        SDL_LockMutex(g_lock);
        while (g_pending_job.kind != MUSIC_JOB_NONE || g_worker_busy) {
            SDL_WaitCondition(g_done_cond, g_lock);
        }
        SDL_UnlockMutex(g_lock);
    }
    poll_async_result();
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
    AcConfig *cfg = Host_Config();
    int gain_q12, i;
    int use_seamless;

    if (!stereo_buf || frames <= 0 || !cfg->custom_music) {
        return;
    }
    poll_async_result();
    if (!g_active) {
        if (g_playing_orig && cfg->music_loop && g_active_slot >= 0) {
            if ((size_t)frames >= g_orig_frames_left) {
                g_orig_frames_left = 0;
                if (!g_load_in_flight) {
                    queue_slot_load(g_active_slot, 1, 1);
                }
            } else {
                g_orig_frames_left -= (size_t)frames;
            }
        }
        return;
    }
    if (!g_pcm || g_pcm_frames == 0) {
        return;
    }
    if (cfg->music_live_reload) {
        g_reload_check_frames += (size_t)frames;
        if (g_reload_check_frames >= MUSIC_RELOAD_CHECK_FRAMES) {
            g_reload_check_frames = 0;
            queue_live_reload_check();
        }
    }
    gain_q12 = Host_MusicEffectiveGainQ12();
    use_seamless = cfg->music_loop && cfg->music_seamless_loop &&
                   !cfg->music_shuffle && !cfg->music_include_orig &&
                   g_pending_slot < 0 && g_pcm_frames > (size_t)MUSIC_LOOP_XFADE * 3u;
    for (i = 0; i < frames; i++) {
        int32_t l, r, ml, mr;
        int cur_norm = cfg->music_normalize ? g_track_norm_q12 : 4096;
        int sample_gain = gain_q12;
        int in_l = 0, in_r = 0;

        if (g_pending_slot >= 0) {
            size_t trigger = (cfg->music_crossfade > 0) ? ((size_t)cfg->music_crossfade * MUSIC_RATE) : 0u;
            size_t rem = (g_pcm_pos < g_pcm_frames) ? (g_pcm_frames - g_pcm_pos) : 0u;
            if (rem <= trigger) {
                int next_slot = g_pending_slot;
                g_pending_slot = -1;
                g_active_slot = next_slot;
                queue_slot_load(next_slot, 0, 1);
                if (g_pcm_pos >= g_pcm_frames) {
                    return;
                }
            }
        }
        if (g_fade_pos < MUSIC_FADE_FRAMES) {
            sample_gain = (int)(((int64_t)sample_gain * g_fade_pos) / MUSIC_FADE_FRAMES);
            g_fade_pos++;
        }
        if (g_pcm_pos >= g_pcm_frames) {
            if (!cfg->music_loop) {
                cancel_async_jobs();
                clear_track();
                return;
            }
            if (use_seamless) {
                g_pcm_pos = MUSIC_LOOP_XFADE;
            } else {
                if (!g_load_in_flight) {
                    queue_slot_load(g_active_slot, 1, 1);
                }
                return;
            }
            cur_norm = cfg->music_normalize ? g_track_norm_q12 : 4096;
        }
        if (gain_q12 <= 0) {
            if (g_old_pcm && g_xfade_pos < g_xfade_len) {
                g_old_pos++;
                g_xfade_pos++;
                if (g_xfade_pos >= g_xfade_len || g_old_pos >= g_old_frames) {
                    clear_old_track();
                }
            }
            g_pcm_pos++;
            continue;
        }
        if (use_seamless && g_pcm_pos >= g_pcm_frames - MUSIC_LOOP_XFADE) {
            size_t seam = g_pcm_pos - (g_pcm_frames - MUSIC_LOOP_XFADE);
            int32_t w_in = (int32_t)((seam * 4096u) / MUSIC_LOOP_XFADE);
            int32_t w_out = 4096 - w_in;
            in_l = (g_pcm[g_pcm_pos * 2u + 0u] * w_out + g_pcm[seam * 2u + 0u] * w_in) >> 12;
            in_r = (g_pcm[g_pcm_pos * 2u + 1u] * w_out + g_pcm[seam * 2u + 1u] * w_in) >> 12;
        } else {
            in_l = g_pcm[g_pcm_pos * 2u + 0u];
            in_r = g_pcm[g_pcm_pos * 2u + 1u];
        }
        l = (int32_t)(((int64_t)in_l * cur_norm * sample_gain) >> 24);
        r = (int32_t)(((int64_t)in_r * cur_norm * sample_gain) >> 24);
        if (g_old_pcm && g_xfade_pos < g_xfade_len && g_old_pos < g_old_frames) {
            int old_norm = cfg->music_normalize ? g_old_norm_q12 : 4096;
            int32_t w_in = (int32_t)((g_xfade_pos * 4096u) / g_xfade_len);
            int32_t w_out = 4096 - w_in;
            int32_t ol = (int32_t)(((int64_t)g_old_pcm[g_old_pos * 2u + 0u] * old_norm * gain_q12) >> 24);
            int32_t or_ = (int32_t)(((int64_t)g_old_pcm[g_old_pos * 2u + 1u] * old_norm * gain_q12) >> 24);
            l = (l * w_in + ol * w_out) >> 12;
            r = (r * w_in + or_ * w_out) >> 12;
            g_old_pos++;
            g_xfade_pos++;
            if (g_xfade_pos >= g_xfade_len || g_old_pos >= g_old_frames) {
                clear_old_track();
            }
        }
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
