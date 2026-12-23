#include <SDL3/SDL.h>
#include <dirent.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/cutscene.h"
#include "host/host.h"

#define CUTSCENE_AUDIO_RATE 44100
#define CUTSCENE_MAX_WIDTH  960
#define CUTSCENE_MAX_PCM    (96u * 1024u * 1024u)

typedef struct {
    int width;
    int height;
    double fps;
    int has_audio;
} CutsceneInfo;

static int dir_exists(const char *path) {
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int is_video_ext(const char *ext) {
    if (!ext) {
        return 0;
    }
    return strcasecmp(ext, ".mp4") == 0 ||
           strcasecmp(ext, ".mkv") == 0 ||
           strcasecmp(ext, ".webm") == 0 ||
           strcasecmp(ext, ".mov") == 0 ||
           strcasecmp(ext, ".avi") == 0;
}

static int find_in_dir(const char *dir, const char *stem, char *out, size_t out_sz) {
    DIR *d;
    struct dirent *ent;
    size_t dlen;
    const char *sep;

    if (!dir || !dir[0] || !stem || !stem[0]) {
        return 0;
    }
    d = opendir(dir);
    if (!d) {
        return 0;
    }
    dlen = strlen(dir);
    sep = (dlen > 0 && (dir[dlen - 1] == '/' || dir[dlen - 1] == '\\')) ? "" : "/";
    while ((ent = readdir(d)) != NULL) {
        const char *dot;
        size_t base_len;
        if (ent->d_name[0] == '.') {
            continue;
        }
        dot = strrchr(ent->d_name, '.');
        if (!dot || !is_video_ext(dot)) {
            continue;
        }
        base_len = (size_t)(dot - ent->d_name);
        if (base_len == strlen(stem) && strncasecmp(ent->d_name, stem, base_len) == 0) {
            snprintf(out, out_sz, "%s%s%s", dir, sep, ent->d_name);
            closedir(d);
            return 1;
        }
    }
    closedir(d);
    return 0;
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

int Host_CutsceneFind(const char *stem, int lba, char *out, size_t out_sz) {
    AcConfig *c = Host_Config();
    char exe_dir_clean[1152];
    char save_cutscenes[1152];

    if (((!stem || !stem[0]) && lba < 0) || !out || out_sz == 0) {
        return 0;
    }
    out[0] = '\0';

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
    for (tok = strtok_r(copy, "|\r\n", &save); tok != NULL; tok = strtok_r(NULL, "|\r\n", &save)) {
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

static void probe_cutscene(const char *path, CutsceneInfo *info) {
    int pfd[2];
    pid_t pid;
    int status = 0;
    FILE *fp;
    char line[512];

    info->width = 640;
    info->height = 480;
    info->fps = 30.0;
    info->has_audio = 0;

    if (pipe(pfd) != 0) {
        return;
    }
    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return;
    }
    if (pid == 0) {
        char *args[] = {
            "ffprobe",
            "-v", "error",
            "-show_entries", "stream=codec_type,width,height,r_frame_rate",
            "-of", "compact=p=0:nk=0",
            (char *)path,
            NULL
        };
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[0]);
        close(pfd[1]);
        execvp("ffprobe", args);
        _exit(127);
    }
    close(pfd[1]);
    fp = fdopen(pfd[0], "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) != NULL) {
            parse_probe_line(line, info);
        }
        fclose(fp);
    } else {
        close(pfd[0]);
    }
    waitpid(pid, &status, 0);

    if (info->width > CUTSCENE_MAX_WIDTH) {
        info->height = (int)(((long long)info->height * CUTSCENE_MAX_WIDTH) / info->width);
        info->width = CUTSCENE_MAX_WIDTH;
    }
    info->width &= ~1;
    info->height &= ~1;
    if (info->width < 2) info->width = 2;
    if (info->height < 2) info->height = 2;
}

static int decode_audio_pcm(const char *path, int16_t **out_pcm, size_t *out_frames) {
    int pfd[2];
    pid_t pid;
    uint8_t *buf;
    size_t cap = 262144u, len = 0;
    int status = 0;
    int capped = 0;

    *out_pcm = NULL;
    *out_frames = 0;

    if (pipe(pfd) != 0) {
        return 0;
    }
    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return 0;
    }
    if (pid == 0) {
        char *args[] = {
            "ffmpeg",
            "-nostdin",
            "-loglevel", "error",
            "-i", (char *)path,
            "-vn",
            "-f", "s16le",
            "-ac", "2",
            "-ar", "44100",
            "-",
            NULL
        };
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[0]);
        close(pfd[1]);
        execvp("ffmpeg", args);
        _exit(127);
    }
    close(pfd[1]);
    buf = (uint8_t *)malloc(cap);
    if (!buf) {
        close(pfd[0]);
        kill(pid, SIGTERM);
        waitpid(pid, &status, 0);
        return 0;
    }
    for (;;) {
        ssize_t n;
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
        n = read(pfd[0], buf + len, cap - len);
        if (n <= 0) {
            break;
        }
        len += (size_t)n;
    }
    if (capped) {
        kill(pid, SIGTERM);
    }
    close(pfd[0]);
    waitpid(pid, &status, 0);
    if (len < 4u || (!capped && (!WIFEXITED(status) || WEXITSTATUS(status) != 0))) {
        free(buf);
        return 0;
    }
    *out_pcm = (int16_t *)buf;
    *out_frames = len / 4u;
    return 1;
}

static int read_exact(int fd, void *buf, size_t bytes) {
    uint8_t *p = (uint8_t *)buf;
    size_t got = 0;
    while (got < bytes) {
        ssize_t n = read(fd, p + got, bytes - got);
        if (n <= 0) {
            return 0;
        }
        got += (size_t)n;
    }
    return 1;
}

int Host_CutscenePlay(const char *stem, int lba) {
    char path[1200];
    char scale_expr[64];
    CutsceneInfo info;
    int16_t *pcm = NULL;
    size_t audio_frames = 0;
    size_t frame_bytes;
    uint32_t *frame;
    int pfd[2];
    pid_t pid;
    int status = 0;
    int stopped_early = 0;
    unsigned long long vid_frames = 0;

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
    frame = (uint32_t *)malloc(frame_bytes);
    if (!frame) {
        free(pcm);
        return 0;
    }
    if (pipe(pfd) != 0) {
        free(frame);
        free(pcm);
        return 0;
    }
    snprintf(scale_expr, sizeof(scale_expr), "scale=%d:%d", info.width, info.height);

    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        free(frame);
        free(pcm);
        return 0;
    }
    if (pid == 0) {
        char *args[] = {
            "ffmpeg",
            "-nostdin",
            "-loglevel", "error",
            "-i", path,
            "-an",
            "-vf", scale_expr,
            "-pix_fmt", "bgra",
            "-f", "rawvideo",
            "-",
            NULL
        };
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[0]);
        close(pfd[1]);
        execvp("ffmpeg", args);
        _exit(127);
    }
    close(pfd[1]);

    if (Host_IsHeadless()) {
        int got = read_exact(pfd[0], frame, frame_bytes);
        kill(pid, SIGTERM);
        close(pfd[0]);
        waitpid(pid, &status, 0);
        free(frame);
        free(pcm);
        if (!got) {
            return 0;
        }
        printf("[cutscene] played %s (%dx%d @ %.2f fps, %zu audio frames, headless)\n",
               path, info.width, info.height, info.fps, audio_frames);
        fflush(stdout);
        return 1;
    }

    {
        Uint64 t0 = SDL_GetTicksNS();
        size_t audio_pos = 0;
        double frame_ns = 1000000000.0 / info.fps;

        Host_AudioClear();
        while (read_exact(pfd[0], frame, frame_bytes)) {
            Uint64 target;
            Uint64 now;

            if (Host_PollCutsceneSkip()) {
                stopped_early = 1;
                break;
            }
            Host_PresentRgb32(frame, info.width, info.height);
            if (pcm && audio_pos < audio_frames) {
                size_t want = (size_t)(((double)(vid_frames + 4ULL) * (double)CUTSCENE_AUDIO_RATE) / info.fps);
                if (want > audio_frames) {
                    want = audio_frames;
                }
                if (want > audio_pos) {
                    Host_AudioPushPcm(pcm + audio_pos * 2u, (int)(want - audio_pos));
                    audio_pos = want;
                }
            }
            vid_frames++;
            target = t0 + (Uint64)((double)vid_frames * frame_ns);
            now = SDL_GetTicksNS();
            if (target > now) {
                SDL_DelayNS(target - now);
            }
        }
        if (stopped_early) {
            kill(pid, SIGTERM);
        }
        close(pfd[0]);
        waitpid(pid, &status, 0);
        Host_AudioClear();
        Host_ResetVBlankClock();
    }

    free(frame);
    free(pcm);
    if (vid_frames == 0 && !stopped_early) {
        return 0;
    }
    printf("[cutscene] played %s (%dx%d @ %.2f fps, %llu video frames, %zu audio frames%s)\n",
           path, info.width, info.height, info.fps, vid_frames, audio_frames,
           stopped_early ? ", skipped" : "");
    fflush(stdout);
    return 1;
}
