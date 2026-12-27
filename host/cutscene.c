#ifndef _WIN32
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <poll.h>
#else
#include <windows.h>
#endif

#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/cutscene.h"
#include "host/host.h"

#define CUTSCENE_AUDIO_RATE   44100
#define CUTSCENE_MAX_WIDTH    4096
#define CUTSCENE_MAX_HEIGHT   2160
#define CUTSCENE_MAX_FPS      60.0
#define CUTSCENE_MAX_PCM      (96u * 1024u * 1024u)
#define CUTSCENE_QUEUE_SLOTS  3
#define CUTSCENE_MAX_MOD_DIRS 32

static char g_mod_cutscene_dirs[CUTSCENE_MAX_MOD_DIRS][1024];
static int g_mod_cutscene_count;

typedef struct {
    int width;
    int height;
    int need_scale;
    int cap_fps;
    double fps;
    int has_audio;
} CutsceneInfo;

static int dir_exists(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static int is_video_ext(const char *ext) {
    if (!ext) {
        return 0;
    }
    return SDL_strcasecmp(ext, ".mp4") == 0 ||
           SDL_strcasecmp(ext, ".mkv") == 0 ||
           SDL_strcasecmp(ext, ".webm") == 0 ||
           SDL_strcasecmp(ext, ".mov") == 0 ||
           SDL_strcasecmp(ext, ".avi") == 0;
}

typedef struct {
    const char *dir;
    const char *sep;
    const char *stem;
    size_t stem_len;
    char *out;
    size_t out_sz;
    int found;
} FindCutsceneCtx;

static SDL_EnumerationResult SDLCALL find_cutscene_cb(void *userdata, const char *dirname, const char *fname) {
    FindCutsceneCtx *ctx = (FindCutsceneCtx *)userdata;
    const char *dot;
    size_t base_len;
    (void)dirname;
    if (!fname || fname[0] == '.') {
        return SDL_ENUM_CONTINUE;
    }
    dot = strrchr(fname, '.');
    if (!dot || !is_video_ext(dot)) {
        return SDL_ENUM_CONTINUE;
    }
    base_len = (size_t)(dot - fname);
    if (base_len == ctx->stem_len && SDL_strncasecmp(fname, ctx->stem, base_len) == 0) {
        snprintf(ctx->out, ctx->out_sz, "%s%s%s", ctx->dir, ctx->sep, fname);
        ctx->found = 1;
        return SDL_ENUM_SUCCESS;
    }
    return SDL_ENUM_CONTINUE;
}

static int find_in_dir(const char *dir, const char *stem, char *out, size_t out_sz) {
    FindCutsceneCtx ctx;
    size_t dlen;

    if (!dir || !dir[0] || !stem || !stem[0]) {
        return 0;
    }
    dlen = strlen(dir);
    ctx.dir = dir;
    ctx.sep = (dlen > 0 && (dir[dlen - 1] == '/' || dir[dlen - 1] == '\\')) ? "" : "/";
    ctx.stem = stem;
    ctx.stem_len = strlen(stem);
    ctx.out = out;
    ctx.out_sz = out_sz;
    ctx.found = 0;
    (void)SDL_EnumerateDirectory(dir, find_cutscene_cb, &ctx);
    return ctx.found;
}

static int find_in_dir_stem_or_lba(const char *dir, const char *stem, int lba, char *out, size_t out_sz) {
    if (stem && stem[0] && find_in_dir(dir, stem, out, out_sz)) {
        return 1;
    }
    if (lba >= 0) {
        char lba_str[32];
        snprintf(lba_str, sizeof(lba_str), "%d", lba);
        if (find_in_dir(dir, lba_str, out, out_sz)) {
            return 1;
        }
    }
    return 0;
}

static void resolve_cutscenes_dir(char *out, size_t out_sz) {
    AcConfig *c = Host_Config();
    char exe_dir_clean[1152];
    if (c->cutscenes_dir[0]) {
        snprintf(out, out_sz, "%s", c->cutscenes_dir);
        return;
    }
    snprintf(exe_dir_clean, sizeof(exe_dir_clean), "%scutscenes", Host_ExeDir());
    if (Host_IsPortable() || dir_exists(exe_dir_clean)) {
        snprintf(out, out_sz, "%s", exe_dir_clean);
    } else {
        snprintf(out, out_sz, "%scutscenes", Host_CardGetDir());
    }
}

void Host_CutsceneLogMovie(const char *stem, int lba, int replaced) {
    static struct { char stem[64]; int lba; int replaced; } seen[64];
    static int nseen;
    char dir[1152], log_path[1280];
    const char *s = (stem && stem[0]) ? stem : "unknown";
    FILE *fp;
    int i;

    for (i = 0; i < nseen; i++) {
        if (seen[i].lba == lba && seen[i].replaced == replaced && strcmp(seen[i].stem, s) == 0) {
            return;
        }
    }
    if (nseen < 64) {
        snprintf(seen[nseen].stem, sizeof(seen[nseen].stem), "%s", s);
        seen[nseen].lba = lba;
        seen[nseen].replaced = replaced;
        nseen++;
    }
    resolve_cutscenes_dir(dir, sizeof(dir));
    if (!dir[0]) {
        return;
    }
    if (Host_Config()->custom_cutscenes) {
        SDL_CreateDirectory(dir);
    } else if (!dir_exists(dir)) {
        return;
    }
    snprintf(log_path, sizeof(log_path), "%s/movies.log", dir);
    fp = fopen(log_path, "a");
    if (!fp) {
        return;
    }
    fprintf(fp, "stem=%s lba=%d files=%s.mp4,%d.mp4 status=%s\n",
            s, lba, s, lba, replaced ? "replaced" : "original");
    fclose(fp);
}

static int is_str_path(const char *path) {
    size_t n;
    if (!path) return 0;
    n = strlen(path);
    if (n >= 6 && SDL_strcasecmp(path + n - 6, ".str;1") == 0) return 1;
    if (n >= 4 && SDL_strcasecmp(path + n - 4, ".str") == 0) return 1;
    return 0;
}

static void extract_stem(const char *path, char *out, size_t out_sz) {
    const char *base = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    const char *dot;
    size_t len;
    if (bslash && (!base || bslash > base)) {
        base = bslash;
    }
    base = base ? (base + 1) : path;
    dot = strrchr(base, '.');
    len = dot ? (size_t)(dot - base) : strlen(base);
    if (len >= out_sz) {
        len = out_sz - 1;
    }
    memcpy(out, base, len);
    out[len] = '\0';
}

static int spawn_wait_quiet(const char *const *args) {
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Process *proc;
    int exitcode = -1;
    if (!props) {
        return -1;
    }
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, false);
    proc = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (!proc) {
        return -1;
    }
    SDL_WaitProcess(proc, true, &exitcode);
    SDL_DestroyProcess(proc);
    return exitcode;
}

int Host_CutsceneDumpAll(int raw_str, int *out_dumped, int *out_skipped, char *out_dir, size_t out_dir_sz) {
    char base_dir[1152], dump_dir[1280];
    int total, i, dumped = 0, skipped = 0, failed = 0;

    if (out_dumped) *out_dumped = 0;
    if (out_skipped) *out_skipped = 0;
    resolve_cutscenes_dir(base_dir, sizeof(base_dir));
    if (!base_dir[0]) {
        return -1;
    }
    snprintf(dump_dir, sizeof(dump_dir), "%s/dump", base_dir);
    if (out_dir && out_dir_sz > 0) {
        snprintf(out_dir, out_dir_sz, "%s", dump_dir);
    }
    SDL_CreateDirectory(base_dir);
    if (!SDL_CreateDirectory(dump_dir)) {
        return -1;
    }
    total = Host_PakEntryCount();
    for (i = 0; i < total; i++) {
        int lba = 0, sectors = 0, is_xa = 0, s;
        char rel[512], stem[128], dst_path[1536], str_path[1536];
        unsigned char body[2336];
        SDL_PathInfo info;
        FILE *fp;

        if (Host_PakGetEntry(i, &lba, &sectors, &is_xa, rel, sizeof(rel)) != 0 || sectors <= 0 || !is_str_path(rel)) {
            continue;
        }
        sectors = Host_PakFileSectors(i);
        if (sectors <= 0) {
            continue;
        }
        extract_stem(rel, stem, sizeof(stem));
        if (!stem[0]) {
            continue;
        }
        snprintf(dst_path, sizeof(dst_path), "%s/%s.%s", dump_dir, stem, raw_str ? "str" : "mp4");
        if (SDL_GetPathInfo(dst_path, &info)) {
            skipped++;
            continue;
        }
        if (raw_str) {
            snprintf(str_path, sizeof(str_path), "%s", dst_path);
        } else {
            snprintf(str_path, sizeof(str_path), "%s/%s.str.tmp", dump_dir, stem);
        }
        fp = fopen(str_path, "wb");
        if (!fp) {
            failed++;
            continue;
        }
        for (s = 0; s < sectors; s++) {
            if (Host_PakFileSector(i, s, body) < 0) {
                break;
            }
            if (fwrite(body, 1, sizeof(body), fp) != sizeof(body)) {
                break;
            }
        }
        fclose(fp);
        if (s != sectors) {
            SDL_RemovePath(str_path);
            failed++;
            continue;
        }
        if (raw_str) {
            dumped++;
        } else {
            const char *args[] = {
                "ffmpeg", "-nostdin", "-loglevel", "error", "-y",
                "-f", "psxstr", "-i", str_path,
                "-c:v", "libx264", "-crf", "18", "-pix_fmt", "yuv420p",
                "-c:a", "aac", dst_path, NULL
            };
            if (spawn_wait_quiet(args) == 0) {
                SDL_RemovePath(str_path);
                dumped++;
            } else {
                char fallback_str[1536];
                snprintf(fallback_str, sizeof(fallback_str), "%s/%s.str", dump_dir, stem);
                SDL_RemovePath(dst_path);
                if (!SDL_GetPathInfo(fallback_str, &info) && SDL_RenamePath(str_path, fallback_str)) {
                    printf("[cutscene] ffmpeg unavailable/failed for %s; kept raw %s\n", stem, fallback_str);
                    dumped++;
                } else {
                    SDL_RemovePath(str_path);
                    failed++;
                }
            }
        }
    }
    if (out_dumped) *out_dumped = dumped;
    if (out_skipped) *out_skipped = skipped;
    printf("[cutscene] dump complete: %d dumped, %d skipped, %d failed (dir=%s)\n", dumped, skipped, failed, dump_dir);
    fflush(stdout);
    return (failed > 0 && dumped == 0) ? -1 : 0;
}

void Host_CutsceneClearModDirs(void) {
    g_mod_cutscene_count = 0;
}

int Host_CutsceneAddModDir(const char *dir) {
    size_t n;
    int idx;
    if (!dir || !dir[0] || g_mod_cutscene_count >= CUTSCENE_MAX_MOD_DIRS) {
        return -1;
    }
    idx = g_mod_cutscene_count;
    if (snprintf(g_mod_cutscene_dirs[idx], sizeof(g_mod_cutscene_dirs[idx]), "%s", dir) >=
        (int)sizeof(g_mod_cutscene_dirs[idx])) {
        g_mod_cutscene_dirs[idx][0] = '\0';
        return -1;
    }
    n = strlen(g_mod_cutscene_dirs[idx]);
    while (n > 1 && (g_mod_cutscene_dirs[idx][n - 1] == '/' || g_mod_cutscene_dirs[idx][n - 1] == '\\')) {
        g_mod_cutscene_dirs[idx][--n] = '\0';
    }
    g_mod_cutscene_count++;
    return idx;
}

int Host_CutsceneFind(const char *stem, int lba, char *out, size_t out_sz) {
    AcConfig *c = Host_Config();
    char exe_dir_clean[1152];
    char save_cutscenes[1152];
    int k;

    if (((!stem || !stem[0]) && lba < 0) || !out || out_sz == 0) {
        return 0;
    }
    out[0] = '\0';

    for (k = g_mod_cutscene_count - 1; k >= 0; k--) {
        if (find_in_dir_stem_or_lba(g_mod_cutscene_dirs[k], stem, lba, out, out_sz)) {
            return 1;
        }
    }
    if (c->cutscenes_dir[0] && find_in_dir_stem_or_lba(c->cutscenes_dir, stem, lba, out, out_sz)) {
        return 1;
    }
    snprintf(exe_dir_clean, sizeof(exe_dir_clean), "%scutscenes", Host_ExeDir());
    if (Host_IsPortable() || dir_exists(exe_dir_clean)) {
        if (find_in_dir_stem_or_lba(exe_dir_clean, stem, lba, out, out_sz)) {
            return 1;
        }
    } else {
        snprintf(save_cutscenes, sizeof(save_cutscenes), "%scutscenes", Host_CardGetDir());
        if (find_in_dir_stem_or_lba(save_cutscenes, stem, lba, out, out_sz)) {
            return 1;
        }
    }
    return 0;
}

static void parse_probe_line(const char *line, CutsceneInfo *info) {
    char copy[512];
    char *tok;
    char *save = NULL;
    int is_video = 0;
    int is_audio = 0;
    int w = 0, h = 0;
    double fps = 0.0;

    snprintf(copy, sizeof(copy), "%s", line);
    for (tok = SDL_strtok_r(copy, "|\r\n", &save); tok != NULL; tok = SDL_strtok_r(NULL, "|\r\n", &save)) {
        if (strcmp(tok, "codec_type=video") == 0) {
            is_video = 1;
        } else if (strcmp(tok, "codec_type=audio") == 0) {
            is_audio = 1;
        } else if (strncmp(tok, "width=", 6) == 0) {
            w = atoi(tok + 6);
        } else if (strncmp(tok, "height=", 7) == 0) {
            h = atoi(tok + 7);
        } else if (strncmp(tok, "r_frame_rate=", 13) == 0) {
            const char *slash = strchr(tok + 13, '/');
            if (slash) {
                double num = atof(tok + 13);
                double den = atof(slash + 1);
                if (den > 0.0) {
                    fps = num / den;
                }
            } else {
                fps = atof(tok + 13);
            }
        }
    }
    if (is_video && w > 0 && h > 0) {
        info->width = w;
        info->height = h;
        if (fps >= 1.0 && fps <= 120.0) {
            info->fps = fps;
        }
    }
    if (is_audio) {
        info->has_audio = 1;
    }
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
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, false);
    proc = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    return proc;
}

static void probe_cutscene(const char *path, CutsceneInfo *info) {
    const char *args[] = {
        "ffprobe",
        "-v", "error",
        "-show_entries", "stream=codec_type,width,height,r_frame_rate",
        "-of", "compact=p=0:nk=0",
        path,
        NULL
    };
    SDL_Process *proc;
    size_t datasize = 0;
    int exitcode = -1;
    char *data;

    info->width = 640;
    info->height = 480;
    info->need_scale = 0;
    info->cap_fps = 0;
    info->fps = 30.0;
    info->has_audio = 0;

    proc = spawn_pipe_stdout(args);
    if (!proc) {
        return;
    }
    data = (char *)SDL_ReadProcess(proc, &datasize, &exitcode);
    SDL_DestroyProcess(proc);
    if (data && exitcode == 0) {
        char *line;
        char *save = NULL;
        for (line = SDL_strtok_r(data, "\r\n", &save); line != NULL; line = SDL_strtok_r(NULL, "\r\n", &save)) {
            parse_probe_line(line, info);
        }
    }
    SDL_free(data);

    if (info->fps > CUTSCENE_MAX_FPS) {
        info->fps = CUTSCENE_MAX_FPS;
        info->cap_fps = 1;
    }
    if (info->width > CUTSCENE_MAX_WIDTH) {
        info->height = (int)(((long long)info->height * CUTSCENE_MAX_WIDTH) / info->width);
        info->width = CUTSCENE_MAX_WIDTH;
        info->need_scale = 1;
    }
    if (info->height > CUTSCENE_MAX_HEIGHT) {
        info->width = (int)(((long long)info->width * CUTSCENE_MAX_HEIGHT) / info->height);
        info->height = CUTSCENE_MAX_HEIGHT;
        info->need_scale = 1;
    }
    if ((info->width & 1) || (info->height & 1)) {
        info->width &= ~1;
        info->height &= ~1;
        info->need_scale = 1;
    }
    if (info->width < 2) info->width = 2;
    if (info->height < 2) info->height = 2;
}

static void prepare_pipe_io(SDL_IOStream *io, int *out_fd) {
    if (out_fd) {
        *out_fd = -1;
    }
    if (!io) {
        return;
    }
#ifndef _WIN32
    {
        SDL_PropertiesID props = SDL_GetIOProperties(io);
        if (props) {
            Sint64 fd = SDL_GetNumberProperty(props, SDL_PROP_IOSTREAM_FILE_DESCRIPTOR_NUMBER, -1);
            if (fd >= 0) {
                if (out_fd) {
                    *out_fd = (int)fd;
                }
#ifdef F_SETPIPE_SZ
                (void)fcntl((int)fd, F_SETPIPE_SZ, 1048576);
#endif
            }
        }
    }
#endif
}

static size_t read_pipe_some(SDL_IOStream *io, int fd, void *buf, size_t max_bytes, int *out_eof) {
    size_t n;
    SDL_IOStatus st;

    *out_eof = 0;
#ifdef _WIN32
    {
        SDL_PropertiesID props = SDL_GetIOProperties(io);
        HANDLE h = props ? (HANDLE)SDL_GetPointerProperty(props, SDL_PROP_IOSTREAM_WINDOWS_HANDLE_POINTER, NULL) : NULL;
        if (h && h != INVALID_HANDLE_VALUE) {
            DWORD want = (max_bytes > 65536u) ? 65536u : (DWORD)max_bytes;
            DWORD got = 0;
            if (ReadFile(h, buf, want, &got, NULL) && got > 0) {
                return (size_t)got;
            }
            *out_eof = 1;
            return 0;
        }
    }
#endif
    n = SDL_ReadIO(io, buf, max_bytes);
    if (n > 0) {
        return n;
    }
    st = SDL_GetIOStatus(io);
    if (st == SDL_IO_STATUS_NOT_READY) {
#ifndef _WIN32
        if (fd >= 0) {
            struct pollfd pfd;
            pfd.fd = fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            (void)poll(&pfd, 1, 5);
            return 0;
        }
#else
        (void)fd;
#endif
        SDL_Delay(1);
        return 0;
    }
    *out_eof = 1;
    return 0;
}

static int decode_audio_pcm(const char *path, int16_t **out_pcm, size_t *out_frames) {
    const char *args[] = {
        "ffmpeg",
        "-nostdin",
        "-loglevel", "error",
        "-i", path,
        "-vn",
        "-f", "s16le",
        "-ac", "2",
        "-ar", "44100",
        "-",
        NULL
    };
    SDL_Process *proc;
    SDL_IOStream *io;
    uint8_t *buf;
    size_t cap = 262144u, len = 0;
    int fd = -1;
    int exitcode = -1;
    int capped = 0;

    *out_pcm = NULL;
    *out_frames = 0;

    proc = spawn_pipe_stdout(args);
    if (!proc) {
        return 0;
    }
    io = SDL_GetProcessOutput(proc);
    buf = (uint8_t *)malloc(cap);
    if (!io || !buf) {
        free(buf);
        SDL_KillProcess(proc, false);
        SDL_WaitProcess(proc, true, &exitcode);
        SDL_DestroyProcess(proc);
        return 0;
    }
    prepare_pipe_io(io, &fd);
    for (;;) {
        size_t n;
        int eof = 0;
        if (len + 16384u > cap) {
            size_t ncap = cap * 2u;
            uint8_t *nb;
            if (ncap > CUTSCENE_MAX_PCM) {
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
        n = read_pipe_some(io, fd, buf + len, cap - len, &eof);
        if (n > 0) {
            len += n;
            continue;
        }
        if (eof) {
            break;
        }
    }
    if (capped) {
        SDL_KillProcess(proc, false);
    }
    SDL_WaitProcess(proc, true, &exitcode);
    SDL_DestroyProcess(proc);
    if (len < 4u || (!capped && exitcode != 0)) {
        free(buf);
        return 0;
    }
    *out_pcm = (int16_t *)buf;
    *out_frames = len / 4u;
    return 1;
}

static int read_exact_cancel(SDL_IOStream *io, int fd, void *buf, size_t bytes, SDL_AtomicInt *cancel) {
    uint8_t *p = (uint8_t *)buf;
    size_t got = 0;
    while (got < bytes) {
        int eof = 0;
        size_t n;
        if (cancel && SDL_GetAtomicInt(cancel)) {
            return 0;
        }
        n = read_pipe_some(io, fd, p + got, bytes - got, &eof);
        if (n > 0) {
            got += n;
            continue;
        }
        if (eof) {
            return 0;
        }
    }
    return 1;
}

typedef struct {
    SDL_Mutex *mu;
    SDL_Condition *cv_data;
    SDL_Condition *cv_space;
    SDL_IOStream *io;
    int fd;
    size_t frame_bytes;
    uint32_t *slots[CUTSCENE_QUEUE_SLOTS];
    int head;
    int tail;
    int count;
    int eof;
    SDL_AtomicInt cancel;
} CutsceneQueue;

static int SDLCALL cutscene_reader_thread(void *userdata) {
    CutsceneQueue *q = (CutsceneQueue *)userdata;
    for (;;) {
        uint32_t *dst;
        SDL_LockMutex(q->mu);
        while (q->count == CUTSCENE_QUEUE_SLOTS && !SDL_GetAtomicInt(&q->cancel)) {
            SDL_WaitCondition(q->cv_space, q->mu);
        }
        if (SDL_GetAtomicInt(&q->cancel)) {
            q->eof = 1;
            SDL_BroadcastCondition(q->cv_data);
            SDL_UnlockMutex(q->mu);
            return 0;
        }
        dst = q->slots[q->tail];
        SDL_UnlockMutex(q->mu);

        if (!read_exact_cancel(q->io, q->fd, dst, q->frame_bytes, &q->cancel)) {
            SDL_LockMutex(q->mu);
            q->eof = 1;
            SDL_BroadcastCondition(q->cv_data);
            SDL_UnlockMutex(q->mu);
            return 0;
        }

        SDL_LockMutex(q->mu);
        q->tail = (q->tail + 1) % CUTSCENE_QUEUE_SLOTS;
        q->count++;
        SDL_BroadcastCondition(q->cv_data);
        SDL_UnlockMutex(q->mu);
    }
}

static void push_cutscene_audio(const int16_t *pcm, size_t audio_frames,
                                size_t *audio_pos, double elapsed_s) {
    size_t want;
    if (!pcm || *audio_pos >= audio_frames) {
        return;
    }
    want = (size_t)((elapsed_s + 0.25) * (double)CUTSCENE_AUDIO_RATE);
    if (want > audio_frames) {
        want = audio_frames;
    }
    if (want > *audio_pos) {
        Host_AudioPushPcm(pcm + (*audio_pos) * 2u, (int)(want - *audio_pos));
        *audio_pos = want;
    }
}

static int poll_skip_or_quit(int *quit_requested) {
    int r = Host_PollCutsceneSkip();
    if (r < 0) {
        *quit_requested = 1;
        return 1;
    }
    return r > 0;
}

int Host_CutscenePlay(const char *stem, int lba) {
    char path[1200];
    char scale_expr[64];
    CutsceneInfo info;
    int16_t *pcm = NULL;
    size_t audio_frames = 0;
    size_t frame_bytes;
    SDL_Process *proc;
    SDL_IOStream *io;
    int fd = -1;
    int exitcode = -1;
    int stopped_early = 0;
    int quit_requested = 0;
    unsigned long long vid_frames = 0;
    unsigned long long dropped_frames = 0;

    if (!Host_Config()->custom_cutscenes) {
        return 0;
    }
    if (!Host_CutsceneFind(stem, lba, path, sizeof(path))) {
        return 0;
    }

    probe_cutscene(path, &info);
    if (info.has_audio) {
        decode_audio_pcm(path, &pcm, &audio_frames);
    }

    frame_bytes = (size_t)info.width * (size_t)info.height * 4u;
    snprintf(scale_expr, sizeof(scale_expr), "scale=%d:%d", info.width, info.height);
    {
        const char *args[16];
        int argc = 0;
        args[argc++] = "ffmpeg";
        args[argc++] = "-nostdin";
        args[argc++] = "-loglevel";
        args[argc++] = "error";
        args[argc++] = "-i";
        args[argc++] = path;
        args[argc++] = "-an";
        if (info.need_scale) {
            args[argc++] = "-vf";
            args[argc++] = scale_expr;
        }
        if (info.cap_fps) {
            args[argc++] = "-r";
            args[argc++] = "60";
        }
        args[argc++] = "-pix_fmt";
        args[argc++] = "bgra";
        args[argc++] = "-f";
        args[argc++] = "rawvideo";
        args[argc++] = "-";
        args[argc] = NULL;
        proc = spawn_pipe_stdout(args);
    }
    if (!proc) {
        free(pcm);
        return 0;
    }
    io = SDL_GetProcessOutput(proc);
    if (!io) {
        SDL_KillProcess(proc, false);
        SDL_WaitProcess(proc, true, &exitcode);
        SDL_DestroyProcess(proc);
        free(pcm);
        return 0;
    }
    prepare_pipe_io(io, &fd);

    if (Host_IsHeadless()) {
        uint32_t *frame = (uint32_t *)malloc(frame_bytes);
        int got = 0;
        if (frame) {
            got = read_exact_cancel(io, fd, frame, frame_bytes, NULL);
        }
        SDL_KillProcess(proc, true);
        SDL_WaitProcess(proc, true, &exitcode);
        SDL_DestroyProcess(proc);
        free(frame);
        free(pcm);
        if (!got) {
            return 0;
        }
        Host_Log("[cutscene] played %s (%dx%d @ %.2f fps, %zu audio frames, headless)\n",
                 path, info.width, info.height, info.fps, audio_frames);
        return 1;
    }

    {
        CutsceneQueue q;
        SDL_Thread *reader;
        Uint64 t0 = 0;
        int started = 0;
        int consecutive_drops = 0;
        size_t audio_pos = 0;
        double frame_ns = 1000000000.0 / info.fps;
        int i;

        memset(&q, 0, sizeof(q));
        q.io = io;
        q.fd = fd;
        q.frame_bytes = frame_bytes;
        SDL_SetAtomicInt(&q.cancel, 0);
        q.mu = SDL_CreateMutex();
        q.cv_data = SDL_CreateCondition();
        q.cv_space = SDL_CreateCondition();
        for (i = 0; i < CUTSCENE_QUEUE_SLOTS; i++) {
            q.slots[i] = (uint32_t *)malloc(frame_bytes);
        }
        if (!q.mu || !q.cv_data || !q.cv_space ||
            !q.slots[0] || !q.slots[1] || !q.slots[2]) {
            SDL_KillProcess(proc, true);
            SDL_WaitProcess(proc, true, &exitcode);
            SDL_DestroyProcess(proc);
            if (q.cv_space) SDL_DestroyCondition(q.cv_space);
            if (q.cv_data) SDL_DestroyCondition(q.cv_data);
            if (q.mu) SDL_DestroyMutex(q.mu);
            for (i = 0; i < CUTSCENE_QUEUE_SLOTS; i++) {
                free(q.slots[i]);
            }
            free(pcm);
            return 0;
        }

        Host_Log("[cutscene] start %s (%dx%d @ %.2f fps, %zu audio frames)\n",
                 path, info.width, info.height, info.fps, audio_frames);
        Host_AudioClear();

        reader = SDL_CreateThread(cutscene_reader_thread, "cutscene_reader", &q);
        if (!reader) {
            SDL_KillProcess(proc, true);
            SDL_WaitProcess(proc, true, &exitcode);
            SDL_DestroyProcess(proc);
            SDL_DestroyCondition(q.cv_space);
            SDL_DestroyCondition(q.cv_data);
            SDL_DestroyMutex(q.mu);
            for (i = 0; i < CUTSCENE_QUEUE_SLOTS; i++) {
                free(q.slots[i]);
            }
            free(pcm);
            return 0;
        }

        for (;;) {
            uint32_t *cur = NULL;
            for (;;) {
                SDL_LockMutex(q.mu);
                if (q.count > 0) {
                    cur = q.slots[q.head];
                    SDL_UnlockMutex(q.mu);
                    break;
                }
                if (q.eof) {
                    SDL_UnlockMutex(q.mu);
                    break;
                }
                SDL_WaitConditionTimeout(q.cv_data, q.mu, 16);
                SDL_UnlockMutex(q.mu);
                if (started) {
                    Uint64 now_wait = SDL_GetTicksNS();
                    double elapsed_s = (now_wait > t0) ? ((double)(now_wait - t0) / 1000000000.0) : 0.0;
                    push_cutscene_audio(pcm, audio_frames, &audio_pos, elapsed_s);
                }
                if (poll_skip_or_quit(&quit_requested)) {
                    stopped_early = 1;
                    break;
                }
            }
            if (stopped_early || !cur) {
                break;
            }

            if (!started) {
                started = 1;
                t0 = SDL_GetTicksNS();
            }
            if (poll_skip_or_quit(&quit_requested)) {
                stopped_early = 1;
                break;
            }

            {
                Uint64 target = t0 + (Uint64)((double)vid_frames * frame_ns);
                Uint64 now = SDL_GetTicksNS();
                double elapsed_s = (now > t0) ? ((double)(now - t0) / 1000000000.0) : 0.0;
                int drop = (vid_frames > 0 && (double)now > (double)target + frame_ns && consecutive_drops < 3);

                push_cutscene_audio(pcm, audio_frames, &audio_pos, elapsed_s);
                if (drop) {
                    dropped_frames++;
                    consecutive_drops++;
                } else {
                    Host_PresentRgb32(cur, info.width, info.height);
                    consecutive_drops = 0;
                }
            }

            SDL_LockMutex(q.mu);
            q.head = (q.head + 1) % CUTSCENE_QUEUE_SLOTS;
            q.count--;
            SDL_SignalCondition(q.cv_space);
            SDL_UnlockMutex(q.mu);

            vid_frames++;

            {
                Uint64 next_target = t0 + (Uint64)((double)vid_frames * frame_ns);
                for (;;) {
                    Uint64 now = SDL_GetTicksNS();
                    double elapsed_s = (now > t0) ? ((double)(now - t0) / 1000000000.0) : 0.0;
                    Uint64 rem;
                    if (now >= next_target) {
                        break;
                    }
                    push_cutscene_audio(pcm, audio_frames, &audio_pos, elapsed_s);
                    if (poll_skip_or_quit(&quit_requested)) {
                        stopped_early = 1;
                        break;
                    }
                    rem = next_target - now;
                    if (rem > 4000000ULL) {
                        SDL_DelayNS(4000000ULL);
                    } else {
                        SDL_DelayNS(rem);
                    }
                }
                if (stopped_early) {
                    break;
                }
            }
        }

        SDL_SetAtomicInt(&q.cancel, 1);
        SDL_LockMutex(q.mu);
        SDL_BroadcastCondition(q.cv_space);
        SDL_UnlockMutex(q.mu);
        if (stopped_early) {
            SDL_KillProcess(proc, true);
        }
        SDL_WaitThread(reader, NULL);
        SDL_WaitProcess(proc, true, &exitcode);
        SDL_DestroyProcess(proc);
        SDL_DestroyCondition(q.cv_space);
        SDL_DestroyCondition(q.cv_data);
        SDL_DestroyMutex(q.mu);
        for (i = 0; i < CUTSCENE_QUEUE_SLOTS; i++) {
            free(q.slots[i]);
        }
        Host_AudioClear();
        Host_ResetVBlankClock();
    }

    free(pcm);
    if (vid_frames == 0 && !stopped_early) {
        return 0;
    }
    Host_Log("[cutscene] played %s (%dx%d @ %.2f fps, %llu video frames, %llu dropped, %zu audio frames%s)\n",
             path, info.width, info.height, info.fps, vid_frames, dropped_frames, audio_frames,
             quit_requested ? ", quit" : (stopped_early ? ", skipped" : ""));
    if (quit_requested) {
        Host_Quit("window closed");
    }
    return 1;
}
