#include <SDL3/SDL.h>
#ifdef __ANDROID__
#include <SDL3/SDL_main.h>
#include <android/log.h>
#include "host/android_bridge.h"
#endif
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <ctype.h>
#include <direct.h>
#include <process.h>
#define ac_getcwd _getcwd
#define ac_getpid _getpid
#else
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif
#ifdef __APPLE__
#include <limits.h>
#include <mach-o/dyld.h>
#endif
#define ac_getcwd getcwd
#define ac_getpid getpid
#endif

#include "backend/pgxp.h"
#include "backend/psxgpu.h"
#include "backend/psxgpu_filter.h"
#include "backend/psxgpu_hd.h"
#include "host/achievements.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/cutscene.h"
#include "host/emblem/emblem_host.h"
#include "host/host.h"
#include "host/input.h"
#include "host/locale.h"
#include "host/mod.h"
#ifdef AC_HAVE_INSTALLER
#include "host/installer.h"
#endif
#include "host/music.h"
#include "host/overlay.h"
#include "host/pacer.h"
#include "host/rollback.h"
#include "host/save.h"
#include "host/sio_lan.h"
#include "host/touch_controls.h"
#include "psyq/gte_core.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libsnd.h"
#include "psyq/ps1mem.h"
#include "psyq/psyq_vblank.h"

/* AC1 game entry point and overlay native-state reset hooks. */
extern void func_80011F28(void);
extern void Ac1_ResetFdat201State(void);
extern void Ac1_ResetFdat202State(void);
extern void Ac1_ResetFdat203State(void);
extern void Ac1_ResetFdat204State(void);

/* Standard PS1 soft-reset chord in Host_PadRawButtons(0) bit order:
 * L1 (0x0400) + L2 (0x0100) + R1 (0x0800) + R2 (0x0200) + Start (0x0008) + Select (0x0001). */
#define AC_SOFT_RESET_MASK 0x0F09u

static jmp_buf g_soft_reset_jmp;
static int g_soft_reset_jmp_valid;
static int g_soft_reset_latched;
static int g_soft_reset_skip_startup;
static int g_lan_disconnect_pending;

/* Dummy MMIO backing buffers for PS1 SIO and interrupt controller registers (kept in low BSS/data < 2 GB).
 * Offset 0x04 is SioPort.stat: bit 7 set means no link cable is attached, so VS mode picks split-screen
 * instead of spinning in the link handshake. */
static uint8_t g_sio_mmio[16] = { 0, 0, 0, 0, 0x80 };
static uint32_t g_sio_word_mmio;
static uint32_t g_irq_mmio[2];

#define MAX_SHOTS 32

static int g_no_window;
static int g_force_movies;
static int g_fast;
static int g_portable;
static char g_exe_dir[1024];
static int g_exe_dir_ready;
static char g_assets_dir[1024];
static char g_base_disc_path[1024];
static SDL_AtomicInt g_locale_rescan_pending;
static SDL_Mutex *g_locale_rescan_mu;
static char g_locale_toast_title[48];
static char g_locale_toast_desc[64];
static FILE *g_log_fp;
static volatile int g_log_fd = -1;
static char g_log_path[1200];
static char g_log_cli_path[1200];
static char g_crash_log_path[1200];
static const char * volatile g_crash_overlay = "boot";
static volatile int g_crash_mission_id = -1;
static char g_startup_disc_source[1200];
static int g_startup_direct_disc;
static int g_startup_nfiles;
static int g_startup_ready;
static int g_startup_logged;
static unsigned long long g_max_vblanks;
static unsigned long long g_vblank_count;
static Uint64 g_clock_t0;
static const char *g_shot_dir;
static unsigned long long g_shot_at[MAX_SHOTS];
static int g_shot_count;

static SDL_Window *g_window;
static SDL_Renderer *g_renderer;
static int g_win_minimized;
static int g_win_hidden;
static int g_win_occluded;
static int g_app_backgrounded;
static int g_win_focused = 1;
static int g_rel_mouse_active;
static int g_sdl_text_active;
static SDL_Texture *g_texture;
static int g_tex_w, g_tex_h;
static SDL_Texture *g_cutscene_tex;
static int g_cutscene_w, g_cutscene_h;
static uint32_t *g_frame_buf;
static size_t g_frame_cap;

static SDL_GPUDevice *g_gpu_dev;
static void *g_gpu_pic;
static int g_gpu_pic_w, g_gpu_pic_h;
static SDL_Texture *g_gpu_wrap;
static SDL_Texture *g_gpu_filter_wrap;
static void *g_filter_wrap_src;
static int g_filter_wrap_w, g_filter_wrap_h;
static uint32_t g_filter_frame;
static SDL_Texture *g_ovl_tex;
static uint32_t g_ovl_buf[640 * 480];
static int g_renderer_cli; /* 0 = auto/config, 1 = force soft, 2 = force gpu */

static int ensure_frame_buf(size_t words) {
    uint32_t *next;
    if (words <= g_frame_cap && g_frame_buf) {
        return 1;
    }
    next = (uint32_t *)realloc(g_frame_buf, words * sizeof(uint32_t));
    if (!next) {
        return 0;
    }
    g_frame_buf = next;
    g_frame_cap = words;
    return 1;
}

static int file_exists(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static int dir_exists_host(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static void normalize_slashes(char *path) {
    char *p;
    for (p = path; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
}

static int is_abs_path(const char *p) {
    if (!p || !p[0]) {
        return 0;
    }
    if (p[0] == '/') {
        return 1;
    }
#ifdef _WIN32
    if (p[0] == '\\' && p[1] == '\\') {
        return 1;
    }
    if (isalpha((unsigned char)p[0]) && p[1] == ':') {
        return 1;
    }
#endif
    return 0;
}

static void init_exe_dir(const char *argv0) {
    char abs[1024];
    char clean[1024];
    char *slash;
    const char *src;
    size_t out = 0;

    if (!argv0 || !argv0[0]) {
        return;
    }
    if (!strchr(argv0, '/') && !strchr(argv0, '\\')) {
        char cwd[1024];
        char cand[1200];
        if (!ac_getcwd(cwd, sizeof(cwd))) {
            return;
        }
        normalize_slashes(cwd);
        snprintf(cand, sizeof(cand), "%s/%s", cwd, argv0);
        if (file_exists(cand)) {
            size_t len = strlen(cwd);
            if (len > 0 && cwd[len - 1] != '/') {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s/", cwd);
            } else {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", cwd);
            }
            g_exe_dir_ready = 1;
        }
        return;
    }
    if (is_abs_path(argv0)) {
        snprintf(abs, sizeof(abs), "%s", argv0);
    } else {
        char cwd[1024];
        if (!ac_getcwd(cwd, sizeof(cwd))) {
            return;
        }
        snprintf(abs, sizeof(abs), "%s/%s", cwd, argv0);
    }
    normalize_slashes(abs);
    slash = strrchr(abs, '/');
    if (!slash) {
        return;
    }
    slash[1] = '\0';

    src = abs;
    while (*src && out + 1 < sizeof(clean)) {
        if (src[0] == '/' && src[1] == '.' && src[2] == '/') {
            src += 2;
            continue;
        }
        if (src[0] == '/' && src[1] == '/' && out > 0) {
            src += 1;
            continue;
        }
        clean[out++] = *src++;
    }
    clean[out] = '\0';
    if (out > 0 && clean[out - 1] != '/' && out + 1 < sizeof(clean)) {
        clean[out++] = '/';
        clean[out] = '\0';
    }
    if (dir_exists_host(clean)) {
        snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", clean);
        g_exe_dir_ready = 1;
    }
}

static AcPacer g_pacer;
static int g_vblank_vsync_unblocked;

void Host_ResetVBlankClock(void) {
    AcPacer_Invalidate(&g_pacer);
    g_vblank_vsync_unblocked = 0;
    g_clock_t0 = SDL_GetTicksNS() - g_vblank_count * AC_VBLANK_PERIOD_NS;
}

const char *Host_ExeDir(void) {
#ifdef __ANDROID__
    return Host_AndroidStorageRoot();
#else
    if (!g_exe_dir_ready) {
#ifdef __APPLE__
        char exe[PATH_MAX];
        uint32_t sz = (uint32_t)sizeof(exe);
        if (_NSGetExecutablePath(exe, &sz) == 0) {
            char resolved[PATH_MAX];
            const char *src = realpath(exe, resolved) ? resolved : exe;
            char *slash = strrchr(src, '/');
            if (slash) {
                size_t dir_len = (size_t)(slash - src + 1);
                if (dir_len >= sizeof(g_exe_dir)) {
                    dir_len = sizeof(g_exe_dir) - 1;
                }
                memcpy(g_exe_dir, src, dir_len);
                g_exe_dir[dir_len] = '\0';
            }
        }
#elif !defined(_WIN32)
        char exe[1024];
        ssize_t len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
        if (len > 0) {
            char *slash;
            exe[len] = '\0';
            slash = strrchr(exe, '/');
            if (slash) {
                slash[1] = '\0';
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", exe);
            }
        }
#endif
        if (!g_exe_dir[0]) {
            const char *base = SDL_GetBasePath();
            if (base && base[0]) {
                size_t n = strlen(base);
                if (n >= sizeof(g_exe_dir) - 2) {
                    n = sizeof(g_exe_dir) - 2;
                }
                memcpy(g_exe_dir, base, n);
                g_exe_dir[n] = '\0';
                normalize_slashes(g_exe_dir);
                if (n > 0 && g_exe_dir[n - 1] != '/') {
                    g_exe_dir[n++] = '/';
                }
                g_exe_dir[n] = '\0';
            } else {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "./");
            }
        }
        g_exe_dir_ready = 1;
    }
    return g_exe_dir;
#endif
}

const char *Host_DataDir(void) {
#ifdef __ANDROID__
    return Host_AndroidStorageRoot();
#else
    return g_portable ? Host_ExeDir() : Host_CardGetDir();
#endif
}

int Host_IsPortable(void) {
    return g_portable;
}

void Host_SetPortable(int on) {
    char marker[1200];
    snprintf(marker, sizeof(marker), "%sportable.txt", Host_ExeDir());
    if (on) {
        char saves[1200];
        char settings[1200];
        FILE *fp = fopen(marker, "w");
        if (fp) {
            fprintf(fp, "Armored Core PC portable mode\n");
            fclose(fp);
        }
        g_portable = 1;
        snprintf(saves, sizeof(saves), "%ssaves/", Host_ExeDir());
        SDL_CreateDirectory(saves);
        Host_CardSetDir(saves);
        snprintf(settings, sizeof(settings), "%ssettings.ini", Host_ExeDir());
        if (file_exists(settings)) {
            Host_ConfigLoad();
            Host_ConfigApply();
            if (Host_ConfigNeedsWrite()) {
                Host_ConfigSave();
            }
        } else {
            Host_ConfigSave();
        }
        Host_SaveRefresh();
    } else {
        remove(marker);
        g_portable = 0;
        Host_CardResetDir();
        Host_ConfigSave();
        Host_SaveRefresh();
    }
}

int Host_IsHeadless(void) {
    return g_no_window;
}

static void apply_texture_scale_mode(SDL_Texture *tex, int scale_filter) {
    SDL_ScaleMode mode = SDL_SCALEMODE_NEAREST;
    if (scale_filter == 1) {
        mode = SDL_SCALEMODE_PIXELART;
    } else if (scale_filter == 2) {
        mode = SDL_SCALEMODE_LINEAR;
    }
    if (!SDL_SetTextureScaleMode(tex, mode)) {
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
    }
}

static int host_window_can_present(void) {
    SDL_WindowFlags wf;
    int rw = 0, rh = 0;

    if (g_no_window || !g_window || !g_renderer || g_app_backgrounded ||
        g_win_minimized || g_win_hidden || g_win_occluded) {
        return 0;
    }
    wf = SDL_GetWindowFlags(g_window);
    if ((wf & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)) != 0) {
        return 0;
    }
    SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    if (rw <= 0 || rh <= 0) {
        return 0;
    }
    return 1;
}

void Host_PresentRgb32(const uint32_t *pixels, int w, int h) {
    static int logged_fail = 0;
    int rw = 0, rh = 0;
    float target_ar, win_ar;
    SDL_FRect dst;

    if (g_no_window || !g_renderer || !pixels || w <= 0 || h <= 0 || !host_window_can_present()) {
        return;
    }
    if (!g_cutscene_tex || g_cutscene_w != w || g_cutscene_h != h) {
        if (g_cutscene_tex) {
            SDL_DestroyTexture(g_cutscene_tex);
            g_cutscene_tex = NULL;
        }
        g_cutscene_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                           SDL_TEXTUREACCESS_STREAMING, w, h);
        if (g_cutscene_tex) {
            SDL_SetTextureBlendMode(g_cutscene_tex, SDL_BLENDMODE_NONE);
            g_cutscene_w = w;
            g_cutscene_h = h;
        } else {
            g_cutscene_w = 0;
            g_cutscene_h = 0;
            if (!logged_fail) {
                logged_fail = 1;
                Host_Log("[host] cutscene texture create failed (%dx%d): %s\n", w, h, SDL_GetError());
            }
        }
    }
    if (!g_cutscene_tex) {
        return;
    }
    target_ar = (float)w / (float)h;
    SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    if (rw > 0 && rh > 0) {
        win_ar = (float)rw / (float)rh;
        if (win_ar > target_ar) {
            dst.h = (float)rh;
            dst.w = dst.h * target_ar;
            dst.x = ((float)rw - dst.w) * 0.5f;
            dst.y = 0.0f;
        } else {
            dst.w = (float)rw;
            dst.h = dst.w / target_ar;
            dst.x = 0.0f;
            dst.y = ((float)rh - dst.h) * 0.5f;
        }
    } else {
        dst.x = 0.0f;
        dst.y = 0.0f;
        dst.w = (float)w;
        dst.h = (float)h;
    }
    apply_texture_scale_mode(g_cutscene_tex, Host_Config()->movie_filter ? 2 : 0);
    SDL_UpdateTexture(g_cutscene_tex, NULL, pixels, w * 4);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    SDL_RenderTexture(g_renderer, g_cutscene_tex, NULL, &dst);
    SDL_RenderPresent(g_renderer);
}

int Host_PollCutsceneSkip(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            return -1;
        }
        switch (ev.type) {
        case SDL_EVENT_WINDOW_MINIMIZED:
            g_win_minimized = 1;
            break;
        case SDL_EVENT_WINDOW_RESTORED:
            g_win_minimized = 0;
            g_win_occluded = 0;
            break;
        case SDL_EVENT_WINDOW_HIDDEN:
            g_win_hidden = 1;
            break;
        case SDL_EVENT_WINDOW_SHOWN:
            g_win_hidden = 0;
            g_win_occluded = 0;
            break;
        case SDL_EVENT_WINDOW_OCCLUDED:
            g_win_occluded = 1;
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
            g_win_occluded = 0;
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            g_win_minimized = 0;
            g_win_occluded = 0;
            break;
        default:
            break;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN) {
            SDL_Scancode sc = ev.key.scancode;
            if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK || sc == SDL_SCANCODE_RETURN ||
                sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE) {
                return 1;
            }
        }
        if (ev.type == SDL_EVENT_FINGER_DOWN) {
            return 1;
        }
        if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            SDL_GamepadButton btn = (SDL_GamepadButton)ev.gbutton.button;
            if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_EAST ||
                btn == SDL_GAMEPAD_BUTTON_START || btn == SDL_GAMEPAD_BUTTON_GUIDE) {
                return 1;
            }
        }
    }
    return 0;
}

void Host_ApplyWindowConfig(void) {
    AcConfig *c = Host_Config();
#ifndef __ANDROID__
    if (g_window) {
        SDL_SetWindowFullscreen(g_window, c->fullscreen != 0);
    }
#endif
    if (g_renderer) {
        SDL_SetRenderVSync(g_renderer, c->vsync ? 1 : 0);
    }
    g_vblank_vsync_unblocked = 0;
}

int Host_ResolveAutoScale(void) {
    int rw = 0, rh = 0, s;
    if (g_renderer) {
        SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    } else if (g_window) {
        SDL_GetWindowSizeInPixels(g_window, &rw, &rh);
    }
    if (rh <= 0) {
        return 2;
    }
    s = (rh + 120) / 240;
    if (s < 1) s = 1;
    if (s > 12) s = 12;
    return s;
}

void Host_UpdateAutoScale(void) {
    AcConfig *c = Host_Config();
    if (c->scale == 0) {
        PsxHd_SetScale(Host_ResolveAutoScale());
    }
}

int Host_UiMargin(int w) {
    int screen_m = PsxHd_Margin(w);
    int ui_aspect = Host_Config()->ui_aspect;
    int ui_mode, ui_m;

    if (screen_m <= 0) {
        return 0;
    }
    switch (ui_aspect) {
    case AC_UI_ASPECT_4_3:   ui_mode = PSXHD_ASPECT_4_3;   break;
    case AC_UI_ASPECT_16_10: ui_mode = PSXHD_ASPECT_16_10; break;
    case AC_UI_ASPECT_16_9:  ui_mode = PSXHD_ASPECT_16_9;  break;
    case AC_UI_ASPECT_21_9:  ui_mode = PSXHD_ASPECT_21_9;  break;
    case AC_UI_ASPECT_AUTO:
    default:
        return screen_m;
    }
    ui_m = PsxHd_MarginForMode(ui_mode, w);
    if (ui_m < 0) ui_m = 0;
    if (ui_m > screen_m) ui_m = screen_m;
    return ui_m;
}

void Host_RequestLanDisconnect(void) {
    g_lan_disconnect_pending = 1;
}

int Host_CameraDistanceStep(void) {
    if (Host_SioIsEnabled()) {
        return 0;
    }
    return Host_Config()->camera_step;
}

static void host_log_open_in_dir(const char *dir, const char *name) {
    char cand[1200];
    size_t len;
    if (!dir || !dir[0] || g_log_fp) {
        return;
    }
    len = strlen(dir);
    if (dir[len - 1] == '/' || dir[len - 1] == '\\') {
        snprintf(cand, sizeof(cand), "%s%s", dir, name);
    } else {
        snprintf(cand, sizeof(cand), "%s/%s", dir, name);
    }
    g_log_fp = fopen(cand, "w");
    if (g_log_fp) {
        setvbuf(g_log_fp, NULL, _IOLBF, 0);
        g_log_fd = fileno(g_log_fp);
        snprintf(g_log_path, sizeof(g_log_path), "%s", cand);
    }
}

static void host_log_open(const char *explicit_path, int no_window) {
    if (g_log_fp) {
        return;
    }
    if (explicit_path && explicit_path[0]) {
        g_log_fp = fopen(explicit_path, "w");
        if (g_log_fp) {
            setvbuf(g_log_fp, NULL, _IOLBF, 0);
            g_log_fd = fileno(g_log_fp);
            snprintf(g_log_path, sizeof(g_log_path), "%s", explicit_path);
        }
        return;
    }
    if (no_window) {
        return;
    }
    host_log_open_in_dir(Host_ExeDir(), "ac1.log");
    if (!g_log_fp) {
        host_log_open_in_dir(Host_DataDir(), "ac1.log");
    }
}

static void host_log_close(void) {
    if (g_log_fp) {
        g_log_fd = -1;
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}

void Host_SetCrashContext(const char *overlay, int mission_id) {
    g_crash_overlay = (overlay && overlay[0]) ? overlay : "unknown";
    g_crash_mission_id = mission_id;
}

#ifndef _WIN32
static size_t crash_append_str(char *buf, size_t pos, size_t cap, const char *s) {
    if (!s) {
        s = "(null)";
    }
    while (*s && pos + 1 < cap) {
        buf[pos++] = *s++;
    }
    return pos;
}

static size_t crash_append_u64_dec(char *buf, size_t pos, size_t cap, unsigned long long v) {
    char tmp[32];
    size_t n = 0;
    if (v == 0) {
        if (pos + 1 < cap) {
            buf[pos++] = '0';
        }
        return pos;
    }
    while (v > 0 && n < sizeof(tmp)) {
        tmp[n++] = (char)('0' + (v % 10ULL));
        v /= 10ULL;
    }
    while (n > 0 && pos + 1 < cap) {
        buf[pos++] = tmp[--n];
    }
    return pos;
}

static size_t crash_append_i64_dec(char *buf, size_t pos, size_t cap, long long v) {
    unsigned long long uv;
    if (v < 0) {
        if (pos + 1 < cap) {
            buf[pos++] = '-';
        }
        uv = (unsigned long long)(-(v + 1)) + 1ULL;
    } else {
        uv = (unsigned long long)v;
    }
    return crash_append_u64_dec(buf, pos, cap, uv);
}

static size_t crash_append_hex(char *buf, size_t pos, size_t cap, unsigned long long v) {
    static const char k_hex[] = "0123456789abcdef";
    char tmp[32];
    size_t n = 0;
    pos = crash_append_str(buf, pos, cap, "0x");
    if (v == 0) {
        if (pos + 1 < cap) {
            buf[pos++] = '0';
        }
        return pos;
    }
    while (v > 0 && n < sizeof(tmp)) {
        tmp[n++] = k_hex[v & 0xFu];
        v >>= 4;
    }
    while (n > 0 && pos + 1 < cap) {
        buf[pos++] = tmp[--n];
    }
    return pos;
}

static void crash_write_all(int fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, buf + off, len - off);
        if (w <= 0) {
            break;
        }
        off += (size_t)w;
    }
}

static void host_crash_signal_handler(int sig, siginfo_t *info, void *ucontext) {
    char buf[512];
    size_t pos = 0;
    int mid = g_crash_mission_id;
    int fd = g_log_fd;
    (void)ucontext;

    pos = crash_append_str(buf, pos, sizeof(buf), "[crash] sig=");
    pos = crash_append_i64_dec(buf, pos, sizeof(buf), (long long)sig);
    pos = crash_append_str(buf, pos, sizeof(buf), " code=");
    pos = crash_append_i64_dec(buf, pos, sizeof(buf), info ? (long long)info->si_code : 0LL);
    pos = crash_append_str(buf, pos, sizeof(buf), " addr=");
    pos = crash_append_hex(buf, pos, sizeof(buf), info ? (unsigned long long)(uintptr_t)info->si_addr : 0ULL);
    pos = crash_append_str(buf, pos, sizeof(buf), " overlay=");
    pos = crash_append_str(buf, pos, sizeof(buf), g_crash_overlay);
    pos = crash_append_str(buf, pos, sizeof(buf), " mission=");
    if (mid < 0) {
        pos = crash_append_i64_dec(buf, pos, sizeof(buf), (long long)mid);
    } else {
        pos = crash_append_hex(buf, pos, sizeof(buf), (unsigned long long)(unsigned int)mid);
    }
    pos = crash_append_str(buf, pos, sizeof(buf), " vblanks=");
    pos = crash_append_u64_dec(buf, pos, sizeof(buf), (unsigned long long)g_vblank_count);
    pos = crash_append_str(buf, pos, sizeof(buf), " Ps1_Ram=");
    pos = crash_append_hex(buf, pos, sizeof(buf), (unsigned long long)(uintptr_t)Ps1_Ram);
    pos = crash_append_str(buf, pos, sizeof(buf), "\n");
    buf[pos] = '\0';

    crash_write_all(STDERR_FILENO, buf, pos);
#ifdef __ANDROID__
    __android_log_write(ANDROID_LOG_FATAL, "AC1", buf);
#endif
    if (fd >= 0) {
        crash_write_all(fd, buf, pos);
    } else if (g_crash_log_path[0]) {
        int cfd = open(g_crash_log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (cfd >= 0) {
            crash_write_all(cfd, buf, pos);
            close(cfd);
        }
    }
    raise(sig);
}

static void host_crash_init_path(void) {
    const char *dir = Host_DataDir();
    size_t len;
    if (!dir || !dir[0]) {
        dir = Host_ExeDir();
    }
    if (!dir || !dir[0]) {
        g_crash_log_path[0] = '\0';
        return;
    }
    len = strlen(dir);
    if (dir[len - 1] == '/' || dir[len - 1] == '\\') {
        snprintf(g_crash_log_path, sizeof(g_crash_log_path), "%sac1.log", dir);
    } else {
        snprintf(g_crash_log_path, sizeof(g_crash_log_path), "%s/ac1.log", dir);
    }
}

static void host_install_crash_handler(void) {
    static const int k_sigs[] = { SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE };
    struct sigaction sa;
    size_t i;

    host_crash_init_path();
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = host_crash_signal_handler;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    for (i = 0; i < sizeof(k_sigs) / sizeof(k_sigs[0]); i++) {
        sigaction(k_sigs[i], &sa, NULL);
    }
}
#else
static void host_install_crash_handler(void) {}
#endif

void Host_Log(const char *fmt, ...) {
    va_list ap;
#ifdef __ANDROID__
    char abuf[1024];
    va_start(ap, fmt);
    vsnprintf(abuf, sizeof(abuf), fmt, ap);
    va_end(ap);
    __android_log_write(ANDROID_LOG_INFO, "AC1", abuf);
#endif
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    fflush(stdout);
    if (g_log_fp) {
        va_list ap2;
        va_start(ap2, fmt);
        vfprintf(g_log_fp, fmt, ap2);
        va_end(ap2);
        fflush(g_log_fp);
    }
}

const char *Host_LogPath(void) {
    return g_log_path;
}

int Host_DiagInput(void) {
    return Host_Config()->diag_input != 0;
}

int Host_DiagCollision(void) {
    return Host_Config()->diag_collision != 0;
}

static void host_log_env_if_set(const char *name) {
    const char *val = getenv(name);
    if (val) {
        Host_Log("[host] env %s=%.200s\n", name, val);
    }
}

static void host_log_startup_info(const char *disc_source, int direct_disc_mode, int nfiles) {
    const AcConfig *c = Host_Config();
    int sdl_ver = SDL_GetVersion();
#ifdef _WIN32
    const char *plat = "win64";
#elif defined(__ANDROID__)
    const char *plat = "android-arm64";
#elif defined(__APPLE__)
    const char *plat = "macos-arm64";
#else
    const char *plat = "linux64";
#endif
    Host_Log("[host] startup: platform=%s sdl_compiled=%d.%d.%d sdl_runtime=%d.%d.%d\n",
             plat,
             SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION,
             SDL_VERSIONNUM_MAJOR(sdl_ver),
             SDL_VERSIONNUM_MINOR(sdl_ver),
             SDL_VERSIONNUM_MICRO(sdl_ver));
    Host_Log("[host] dirs: exe=%s data=%s saves=%s portable=%d log=%s\n",
             Host_ExeDir(), Host_DataDir(), Host_CardGetDir(), g_portable,
             g_log_path[0] ? g_log_path : "(none)");
    Host_Log("[host] arena: Ps1_Ram=%p Ps1_Heap=%p heap_end=%p\n",
             (void *)Ps1_Ram, (void *)Ps1_Heap,
             (void *)(Ps1_Heap + PS1_HEAP_SIZE));
    Host_Log("[host] disc: mode=%s source=%s files=%d\n",
             direct_disc_mode ? "direct" : "extracted",
             disc_source ? disc_source : "(none)", nfiles);
    Host_Log("[host] cfg: fps=%d ps1_slowdown=%d cd_load_speed=%d vsync=%d scale=%d filter=%d wide=%d ui_aspect=%d pgxp=%d pgxp_tex=%d pgxp_zbuf=%d mipmaps=%d aniso=%d msaa=%d hd_tex=%d dump_tex=%d true_color=%d draw_dist=%d ui_locale=%s fmv_locale=%s voice_locale=%s sub_locale=%s locales=%d voice_pack=%d sub_pack=%d fmv_pack=%d ui_pack=%d vs_auto_p2=%d vs_all_maps=%d vs_autoload=%d vs_stage=%d vs_time=%d deadzone=%d analog_curve=%d analog_360=%d diag_log=%d diag_input=%d diag_collision=%d\n",
             c->framerate, c->ps1_slowdown, c->cd_load_speed, c->vsync, c->scale, c->scale_filter, c->wide, c->ui_aspect,
             c->pgxp, c->pgxp_tex, c->pgxp_zbuf, c->mipmaps, c->anisotropy, c->msaa, c->hd_textures, c->dump_textures, c->true_color,
             c->unlock_draw_distance,
             c->ui_locale[0] ? c->ui_locale : "en",
             c->fmv_locale[0] ? c->fmv_locale : "auto",
             c->voice_locale[0] ? c->voice_locale : "en",
             c->sub_locale[0] ? c->sub_locale : "en",
             Host_LocaleCount(),
             Host_PakHasVoicePack(), Host_PakHasSubPack(), Host_PakHasFmvPack(), Host_PakHasUiPack(),
             c->vs_auto_p2, c->vs_all_maps, c->vs_autoload_save, c->vs_stage_mode, c->vs_time_limit,
             c->deadzone_pct, c->analog_curve,
             c->analog_360, c->diag_log, c->diag_input, c->diag_collision);
    host_log_env_if_set("SteamAppId");
    host_log_env_if_set("SteamGameId");
    host_log_env_if_set("SteamEnv");
    host_log_env_if_set("SteamOverlayGameId");
    host_log_env_if_set("SDL_GAMECONTROLLERCONFIG");
    host_log_env_if_set("SDL_GAMECONTROLLER_IGNORE_DEVICES");
    host_log_env_if_set("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT");
    host_log_env_if_set("SDL_JOYSTICK_HIDAPI");
    host_log_env_if_set("SDL_JOYSTICK_HIDAPI_STEAMDECK");
    host_log_env_if_set("SDL_JOYSTICK_RAWINPUT");
    host_log_env_if_set("SDL_JOYSTICK_GAMEINPUT");
    host_log_env_if_set("SDL_XINPUT_ENABLED");
}

void Host_LogSyncConfig(void) {
    const AcConfig *c = Host_Config();
    int want = (g_log_cli_path[0] != '\0') ||
               (!g_no_window && (c->diag_log || c->diag_input || c->diag_collision));
    if (want && !g_log_fp) {
        host_log_open(g_log_cli_path[0] ? g_log_cli_path : NULL, g_no_window);
        if (g_log_fp && g_startup_ready && !g_startup_logged) {
            host_log_startup_info(g_startup_disc_source[0] ? g_startup_disc_source : NULL,
                                  g_startup_direct_disc, g_startup_nfiles);
            g_startup_logged = 1;
            Host_InputResetLogBudget();
        }
    } else if (!want && g_log_fp) {
        host_log_close();
        g_log_path[0] = '\0';
        g_startup_logged = 0;
    }
}

static void host_destroy_renderer_only(void) {
    if (g_gpu_filter_wrap) {
        SDL_DestroyTexture(g_gpu_filter_wrap);
        g_gpu_filter_wrap = NULL;
        g_filter_wrap_src = NULL;
        g_filter_wrap_w = 0;
        g_filter_wrap_h = 0;
    }
    if (g_gpu_wrap) {
        SDL_DestroyTexture(g_gpu_wrap);
        g_gpu_wrap = NULL;
    }
    if (g_ovl_tex) {
        SDL_DestroyTexture(g_ovl_tex);
        g_ovl_tex = NULL;
    }
    if (g_cutscene_tex) {
        SDL_DestroyTexture(g_cutscene_tex);
        g_cutscene_tex = NULL;
    }
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
        g_texture = NULL;
    }
    g_tex_w = 0;
    g_tex_h = 0;
    g_cutscene_w = 0;
    g_cutscene_h = 0;
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = NULL;
    }
}

#ifdef __ANDROID__
static void host_create_renderer_for_window(void) {
    if (!g_window || g_renderer) {
        return;
    }
    if (g_gpu_dev) {
        g_renderer = SDL_CreateGPURenderer(g_gpu_dev, g_window);
    } else {
        g_renderer = SDL_CreateRenderer(g_window, NULL);
    }
    if (g_renderer) {
        SDL_SetRenderVSync(g_renderer, Host_Config()->vsync ? 1 : 0);
    }
}

static bool SDLCALL android_lifecycle_watch(void *userdata, SDL_Event *ev) {
    (void)userdata;
    if (!ev) {
        return true;
    }
    switch (ev->type) {
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
        g_app_backgrounded = 1;
        g_win_minimized = 1;
        g_win_occluded = 1;
        Host_AudioSetPaused(1);
        Host_TouchResetState();
        Host_InputSetTouchState(0, 0, 0, 0, 0);
        Host_InputOnFocusLost();
        host_destroy_renderer_only();
        Host_Log("[host] android background: released renderer/surface\n");
        break;
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        if (g_window && !g_renderer) {
            host_create_renderer_for_window();
            Host_Log("[host] android foreground: recreated renderer (%s)\n",
                     g_renderer && SDL_GetRendererName(g_renderer) ? SDL_GetRendererName(g_renderer) : "none");
        }
        g_app_backgrounded = 0;
        g_win_minimized = 0;
        g_win_hidden = 0;
        g_win_occluded = 0;
        Host_AudioSetPaused(0);
        Host_InputOnFocusGained();
        Host_ResetVBlankClock();
        Host_UpdateAutoScale();
        break;
    case SDL_EVENT_TERMINATING:
        host_destroy_renderer_only();
        break;
    default:
        break;
    }
    return true;
}
#endif

void Host_Quit(const char *why) {
    Host_Log("[host] quitting: %s (vblanks=%llu)\n", why ? why : "exit", g_vblank_count);
    if (Host_ConfigNeedsWrite()) {
        Host_ConfigSave();
    }
#ifdef __ANDROID__
    SDL_RemoveEventWatch(android_lifecycle_watch, NULL);
#endif
    if (g_window && g_rel_mouse_active) {
        SDL_SetWindowRelativeMouseMode(g_window, false);
        g_rel_mouse_active = 0;
        Host_InputSetMouseCaptured(0);
    }
    if (g_window && g_sdl_text_active) {
        SDL_StopTextInput(g_window);
        g_sdl_text_active = 0;
    }
    Host_ModShutdown();
    Host_InputShutdown();
    Host_SioShutdown();
    Host_MusicShutdown();
    Host_AudioClose();
    Host_PakClose();
    host_destroy_renderer_only();
    if (g_gpu_pic) {
        PsxHw_Release(g_gpu_pic);
        g_gpu_pic = NULL;
    }
    if (g_gpu_dev) {
        PsxHd_SetGpu(0);
        PsxFilter_Shutdown();
        PsxHw_Shutdown();
    }
    if (g_gpu_dev) {
        SDL_DestroyGPUDevice(g_gpu_dev);
        g_gpu_dev = NULL;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = NULL;
    }
    free(g_frame_buf);
    g_frame_buf = NULL;
    g_frame_cap = 0;
    host_log_close();
    SDL_Quit();
    exit(0);
}

void Host_DisplayOn(void) {
    static int first = 1;
    if (first) {
        first = 0;
        printf("[host] display enabled (vblank=%llu)\n", g_vblank_count);
        fflush(stdout);
    }
}

unsigned long long Host_VBlankCount(void) {
    return g_vblank_count;
}

int Host_MoviesOn(void) {
    if (g_force_movies) {
        return 1;
    }
    if (g_no_window || Host_Config()->skip_fmvs) {
        return 0;
    }
    return 1;
}

int Host_SkipStartupFmvs(void) {
    return Host_Config()->skip_startup_fmvs != 0;
}

int Host_SkipStartupAll(void) {
    return Host_Config()->skip_startup_all != 0;
}

int Host_SoftResetConsumeSkipStartup(void) {
    int v = g_soft_reset_skip_startup;
    g_soft_reset_skip_startup = 0;
    return v;
}

static void host_check_soft_reset(void) {
    unsigned short raw;
    if (g_lan_disconnect_pending) {
        g_lan_disconnect_pending = 0;
        if (g_soft_reset_jmp_valid) {
            Host_RollbackEndMatch(-1);
            Host_NetEndLockstep();
            Host_SioShutdown();
            longjmp(g_soft_reset_jmp, 1);
        }
    }
    raw = Host_PadRawButtons(0);
    if ((raw & AC_SOFT_RESET_MASK) == AC_SOFT_RESET_MASK) {
        if (!g_soft_reset_latched && g_soft_reset_jmp_valid) {
            g_soft_reset_latched = 1;
            longjmp(g_soft_reset_jmp, 1);
        }
    } else {
        g_soft_reset_latched = 0;
    }
}

int Host_CardLoad(int port, unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 0;
}

int Host_CardStore(int port, const unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 1;
}

static void handle_lifecycle_event(const SDL_Event *ev) {
    switch (ev->type) {
    case SDL_EVENT_TERMINATING:
        Host_Quit("app terminating");
        break;
#ifdef __ANDROID__
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        g_app_backgrounded = 1;
        g_win_minimized = 1;
        g_win_occluded = 1;
        break;
    case SDL_EVENT_WILL_ENTER_FOREGROUND:
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        if (g_window && !g_renderer) {
            host_create_renderer_for_window();
            Host_Log("[host] android foreground fallback: recreated renderer (%s)\n",
                     g_renderer && SDL_GetRendererName(g_renderer) ? SDL_GetRendererName(g_renderer) : "none");
        }
        g_app_backgrounded = 0;
        g_win_minimized = 0;
        g_win_hidden = 0;
        g_win_occluded = 0;
        Host_ResetVBlankClock();
        Host_UpdateAutoScale();
        break;
#else
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        if (!g_app_backgrounded) {
            Host_Log("[host] entering background\n");
        }
        g_app_backgrounded = 1;
        g_win_minimized = 1;
        g_win_occluded = 1;
        Host_AudioSetPaused(1);
        Host_TouchResetState();
        Host_InputSetTouchState(0, 0, 0, 0, 0);
        Host_InputOnFocusLost();
        break;
    case SDL_EVENT_WILL_ENTER_FOREGROUND:
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        if (g_app_backgrounded) {
            Host_Log("[host] returning to foreground\n");
        }
        g_app_backgrounded = 0;
        g_win_minimized = 0;
        g_win_hidden = 0;
        g_win_occluded = 0;
        Host_AudioSetPaused(0);
        Host_InputOnFocusGained();
        Host_ResetVBlankClock();
        Host_UpdateAutoScale();
        break;
#endif
    default:
        break;
    }
}

static void host_wait_while_backgrounded(void) {
    SDL_Event ev;
    while (g_app_backgrounded && !g_no_window) {
        if (SDL_WaitEventTimeout(&ev, 50)) {
            if (ev.type == SDL_EVENT_QUIT) {
                Host_Quit("window closed");
            }
            handle_lifecycle_event(&ev);
        }
    }
}

static int host_is_overlay_paused(void) {
    return (Host_OverlayIsOpen() || Host_TouchIsEditing()) ? 1 : 0;
}

static void host_render_touch_and_overlay(void) {
    if (!g_renderer) {
        return;
    }
    if (Host_OverlayIsOpen()) {
        Host_OverlayRenderSdl(g_renderer);
    }
}

static void pump_events(void) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            Host_Quit("window closed");
        }
        if (ev.type == SDL_EVENT_TERMINATING ||
            ev.type == SDL_EVENT_WILL_ENTER_BACKGROUND ||
            ev.type == SDL_EVENT_DID_ENTER_BACKGROUND ||
            ev.type == SDL_EVENT_WILL_ENTER_FOREGROUND ||
            ev.type == SDL_EVENT_DID_ENTER_FOREGROUND) {
            handle_lifecycle_event(&ev);
            continue;
        }
        if (ev.type == SDL_EVENT_WINDOW_RESIZED || ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            Host_UpdateAutoScale();
        }
        switch (ev.type) {
        case SDL_EVENT_WINDOW_MINIMIZED:
            g_win_minimized = 1;
            Host_Log("[host] window minimized\n");
            break;
        case SDL_EVENT_WINDOW_RESTORED:
            g_win_minimized = 0;
            g_win_occluded = 0;
            Host_ResetVBlankClock();
            Host_Log("[host] window restored\n");
            break;
        case SDL_EVENT_WINDOW_HIDDEN:
            g_win_hidden = 1;
            break;
        case SDL_EVENT_WINDOW_SHOWN:
            g_win_hidden = 0;
            g_win_occluded = 0;
            Host_ResetVBlankClock();
            break;
        case SDL_EVENT_WINDOW_OCCLUDED:
            g_win_occluded = 1;
            Host_Log("[host] window occluded\n");
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
            g_win_occluded = 0;
            Host_ResetVBlankClock();
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            g_win_focused = 0;
            Host_TouchResetState();
            Host_InputSetTouchState(0, 0, 0, 0, 0);
            Host_InputOnFocusLost();
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            g_win_focused = 1;
            g_win_minimized = 0;
            g_win_occluded = 0;
            Host_InputOnFocusGained();
            Host_ResetVBlankClock();
            break;
        default:
            break;
        }
        if (!Host_InputIsRebinding() && !Host_TextInputCapturesEscape() &&
            ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
            (ev.key.scancode == SDL_SCANCODE_ESCAPE || ev.key.scancode == SDL_SCANCODE_AC_BACK)) {
            Host_TouchResetState();
            Host_InputSetTouchState(0, 0, 0, 0, 0);
            Host_OverlayToggle();
            continue;
        }
        if (!Host_InputIsRebinding() && !host_is_overlay_paused() && ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
            ev.key.scancode == SDL_SCANCODE_F3) {
            AcConfig *c = Host_Config();
            c->lan_netgraph = (c->lan_netgraph + 1) % AC_NETGRAPH_COUNT;
            continue;
        }
        if (Host_OverlayIsOpen()) {
            switch (ev.type) {
            case SDL_EVENT_GAMEPAD_ADDED:
            case SDL_EVENT_GAMEPAD_REMOVED:
            case SDL_EVENT_GAMEPAD_REMAPPED:
            case SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED:
            case SDL_EVENT_JOYSTICK_ADDED:
            case SDL_EVENT_JOYSTICK_REMOVED:
                Host_InputHandleEvent(&ev);
                break;
            default:
                break;
            }
            Host_OverlayHandleEvent(&ev);
            continue;
        }
        if (!Host_InputIsRebinding() && Host_EmblemHandleEvent(&ev)) {
            continue;
        }
        Host_InputHandleEvent(&ev);
    }
    if (g_app_backgrounded && !g_no_window) {
        host_wait_while_backgrounded();
    }
    {
        int want_capture = (!g_no_window && g_window && g_win_focused &&
                            !g_win_minimized && !g_win_hidden &&
                            !host_is_overlay_paused() && !Host_InputIsRebinding() &&
                            Host_InputShouldCaptureMouse());
        if (want_capture != g_rel_mouse_active) {
            if (g_window) {
                SDL_SetWindowRelativeMouseMode(g_window, want_capture ? true : false);
            }
            g_rel_mouse_active = want_capture;
            Host_InputSetMouseCaptured(g_rel_mouse_active);
        }
        {
            int want_text = (!g_no_window && g_window && g_win_focused &&
                             !g_win_minimized && !g_win_hidden &&
                             !host_is_overlay_paused() && !Host_InputIsRebinding() &&
                             Host_TextInputIsActive());
            if (want_text != g_sdl_text_active) {
                if (g_window) {
                    if (want_text) {
                        SDL_StartTextInput(g_window);
                    } else {
                        SDL_StopTextInput(g_window);
                    }
                }
                g_sdl_text_active = want_text;
            }
        }
    }
    Host_TouchSyncOverlay(Host_OverlayIsOpen(), Host_TextInputIsActive());
    if (!host_is_overlay_paused()) {
        unsigned short tbtns = 0;
        int tlx = 0, tly = 0, trx = 0, try_ = 0;
        Host_TouchTick();
        Host_TouchGetState(&tbtns, &tlx, &tly, &trx, &try_);
        Host_InputSetTouchState(tbtns, tlx, tly, trx, try_);
        Host_InputPoll(g_no_window);
        host_check_soft_reset();
    }
}

static void compute_dst_rect(int w, int h, int wide_mode, SDL_FRect *dst) {
    int rw = 0, rh = 0;
    float target_ar = (wide_mode == PSXHD_ASPECT_21_9) ? (21.0f / 9.0f)
                    : (wide_mode == PSXHD_ASPECT_16_9) ? (16.0f / 9.0f)
                    : (wide_mode == PSXHD_ASPECT_16_10) ? (16.0f / 10.0f)
                    : (4.0f / 3.0f);

    SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    if (rw > 0 && rh > 0) {
        float win_ar = (float)rw / (float)rh;
        if (win_ar > target_ar) {
            dst->h = (float)rh;
            dst->w = dst->h * target_ar;
            dst->x = ((float)rw - dst->w) * 0.5f;
            dst->y = 0.0f;
        } else {
            dst->w = (float)rw;
            dst->h = dst->w / target_ar;
            dst->x = 0.0f;
            dst->y = ((float)rh - dst->h) * 0.5f;
        }
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->w = (float)w;
        dst->h = (float)h;
    }
}

static void draw_scanlines(const SDL_FRect *dst, int scanlines) {
    static const Uint8 k_alpha[4] = { 0, 40, 80, 120 };
    int sl;
    float step, y;

    if (scanlines <= 0) {
        return;
    }
    sl = scanlines < 3 ? scanlines : 3;
    step = floorf(dst->h / 240.0f);
    if (step < 2.0f) {
        step = 2.0f;
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, k_alpha[sl]);
    for (y = floorf(dst->y) + 1.0f; y < dst->y + dst->h; y += step) {
        SDL_FRect line = { dst->x, y, dst->w, 1.0f };
        SDL_RenderFillRect(g_renderer, &line);
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
}

static void present_frame(void) {
    AcConfig *c = Host_Config();
    int w = 0, h = 0, ok = 0, wide_mode = PSXHD_ASPECT_4_3;

    if (g_no_window) {
        if (PsxHd_Gpu()) {
            void *tex = NULL;
            int tw = 0, th = 0, sx = 0, sy = 0, sw = 0, sh = 0;
            PsxGpu_DisplayTexture(&tex, &tw, &th, &sx, &sy, &sw, &sh);
        }
        return;
    }
    if (!g_renderer || !host_window_can_present()) {
        return;
    }
    if (PsxHd_Gpu()) {
        void *tex = NULL;
        int tw = 0, th = 0, sx = 0, sy = 0, sw = 0, sh = 0;
        if (PsxGpu_DisplayTexture(&tex, &tw, &th, &sx, &sy, &sw, &sh) && tex && sw > 0 && sh > 0) {
            if (!g_gpu_pic || !g_gpu_wrap || g_gpu_pic_w != sw || g_gpu_pic_h != sh) {
                SDL_PropertiesID props;
                if (g_gpu_wrap) {
                    SDL_DestroyTexture(g_gpu_wrap);
                    g_gpu_wrap = NULL;
                }
                if (g_gpu_pic) {
                    PsxHw_Release(g_gpu_pic);
                    g_gpu_pic = NULL;
                }
                g_gpu_pic = PsxHw_Create(sw, sh);
                g_gpu_pic_w = sw;
                g_gpu_pic_h = sh;
                if (g_gpu_pic) {
                    props = SDL_CreateProperties();
                    SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, g_gpu_pic);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_TARGET);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, sw);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, sh);
                    g_gpu_wrap = SDL_CreateTextureWithProperties(g_renderer, props);
                    SDL_DestroyProperties(props);
                    if (g_gpu_wrap) {
                        SDL_SetTextureBlendMode(g_gpu_wrap, SDL_BLENDMODE_NONE);
                        apply_texture_scale_mode(g_gpu_wrap, c->scale_filter);
                    }
                }
            }
            if (g_gpu_pic && g_gpu_wrap) {
                SDL_FRect dst;
                if (PsxHd_SharpenActive()) {
                    PsxHw_Sharpen(tex, sx, sy, sw, sh, g_gpu_pic, PsxHd_SharpenActive());
                } else {
                    PsxHw_Copy(tex, sx, sy, sw, sh, g_gpu_pic);
                }
                wide_mode = (PsxHd_LastMargin() > 0) ? PsxHd_Wide() : PSXHD_ASPECT_4_3;
                compute_dst_rect(sw, sh, wide_mode, &dst);
                {
                    SDL_Texture *draw_tex = g_gpu_wrap;
                    if (PsxFilter_IsActive() && dst.w >= 1.0f && dst.h >= 1.0f) {
                        int dw = (int)dst.w;
                        int dh = (int)dst.h;
                        int scale = PsxHd_Scale();
                        int nat_w, nat_h, in_w, in_h;
                        void *ftex;
                        if (scale < 1) scale = 1;
                        nat_w = (sw + scale / 2) / scale;
                        nat_h = (sh + scale / 2) / scale;
                        if (nat_w < 1) nat_w = 1;
                        if (nat_h < 1) nat_h = 1;
                        if (c->filter_res == AC_FILTER_RES_NATIVE) {
                            in_w = nat_w;
                            in_h = nat_h;
                        } else if (c->filter_res == AC_FILTER_RES_2X) {
                            in_w = nat_w * 2;
                            in_h = nat_h * 2;
                        } else {
                            in_w = sw > dw ? dw : sw;
                            in_h = sh > dh ? dh : sh;
                        }
                        if (in_w > sw) in_w = sw;
                        if (in_h > sh) in_h = sh;
                        if (g_gpu_filter_wrap && (g_filter_wrap_w != dw || g_filter_wrap_h != dh)) {
                            SDL_DestroyTexture(g_gpu_filter_wrap);
                            g_gpu_filter_wrap = NULL;
                            g_filter_wrap_src = NULL;
                            g_filter_wrap_w = 0;
                            g_filter_wrap_h = 0;
                        }
                        ftex = PsxFilter_Apply(g_gpu_pic, sw, sh, in_w, in_h, dw, dh, g_filter_frame++);
                        if (ftex) {
                            if (!g_gpu_filter_wrap || g_filter_wrap_src != ftex ||
                                g_filter_wrap_w != dw || g_filter_wrap_h != dh) {
                                SDL_PropertiesID props;
                                if (g_gpu_filter_wrap) {
                                    SDL_DestroyTexture(g_gpu_filter_wrap);
                                    g_gpu_filter_wrap = NULL;
                                }
                                props = SDL_CreateProperties();
                                SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, ftex);
                                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
                                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_TARGET);
                                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, dw);
                                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, dh);
                                g_gpu_filter_wrap = SDL_CreateTextureWithProperties(g_renderer, props);
                                SDL_DestroyProperties(props);
                                if (g_gpu_filter_wrap) {
                                    SDL_SetTextureBlendMode(g_gpu_filter_wrap, SDL_BLENDMODE_NONE);
                                    SDL_SetTextureScaleMode(g_gpu_filter_wrap, SDL_SCALEMODE_NEAREST);
                                    g_filter_wrap_src = ftex;
                                    g_filter_wrap_w = dw;
                                    g_filter_wrap_h = dh;
                                }
                            }
                            if (g_gpu_filter_wrap) {
                                draw_tex = g_gpu_filter_wrap;
                            }
                        }
                    }
                    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
                    SDL_RenderClear(g_renderer);
                    if (draw_tex == g_gpu_wrap) {
                        apply_texture_scale_mode(g_gpu_wrap,
                                                 (Psyq_CdStreaming() == 2) ? (c->movie_filter ? 2 : 0) : c->scale_filter);
                    }
                    SDL_RenderTexture(g_renderer, draw_tex, NULL, &dst);
                }
                draw_scanlines(&dst, c->scanlines);
                if (Host_OverlayIsHudVisible()) {
                    if (!g_ovl_tex) {
                        g_ovl_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                      SDL_TEXTUREACCESS_STREAMING, 640, 480);
                        if (g_ovl_tex) {
                            SDL_SetTextureBlendMode(g_ovl_tex, SDL_BLENDMODE_BLEND);
                            SDL_SetTextureScaleMode(g_ovl_tex, SDL_SCALEMODE_NEAREST);
                        }
                    }
                    if (g_ovl_tex) {
                        memset(g_ovl_buf, 0, sizeof(g_ovl_buf));
                        Host_OverlayRenderArgb(g_ovl_buf, 640, 480);
                        SDL_UpdateTexture(g_ovl_tex, NULL, g_ovl_buf, 640 * 4);
                        SDL_RenderTexture(g_renderer, g_ovl_tex, NULL, &dst);
                    }
                }
                host_render_touch_and_overlay();
                SDL_RenderPresent(g_renderer);
                return;
            }
        }
    }
    if (PsxHd_On() && PsxGpu_ReadDisplayHd(NULL, &w, &h) && w > 0 && h > 0) {
        if (ensure_frame_buf((size_t)w * (size_t)h) &&
            PsxGpu_ReadDisplayHd(g_frame_buf, &w, &h) && w > 0 && h > 0) {
            ok = 1;
            wide_mode = (PsxHd_LastMargin() > 0) ? PsxHd_Wide() : PSXHD_ASPECT_4_3;
        }
    }
    if (!ok) {
        if (ensure_frame_buf(640u * 480u) &&
            PsxGpu_ReadDisplay(g_frame_buf, &w, &h) && w > 0 && h > 0) {
            ok = 1;
            wide_mode = PSXHD_ASPECT_4_3;
        }
    }
    if (ok) {
        SDL_FRect dst;

        if (!g_texture || g_tex_w != w || g_tex_h != h) {
            if (g_texture) {
                SDL_DestroyTexture(g_texture);
            }
            g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
            g_tex_w = w;
            g_tex_h = h;
        }
        compute_dst_rect(w, h, wide_mode, &dst);
        if (g_texture) {
            apply_texture_scale_mode(g_texture,
                                     (Psyq_CdStreaming() == 2) ? (c->movie_filter ? 2 : 0) : c->scale_filter);
            Host_OverlayComposite(g_frame_buf, w, h);
            SDL_UpdateTexture(g_texture, NULL, g_frame_buf, w * 4);
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderClear(g_renderer);
            SDL_RenderTexture(g_renderer, g_texture, NULL, &dst);
            draw_scanlines(&dst, c->scanlines);
            host_render_touch_and_overlay();
            SDL_RenderPresent(g_renderer);
        }
    } else {
        SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
        SDL_RenderClear(g_renderer);
        host_render_touch_and_overlay();
        SDL_RenderPresent(g_renderer);
    }
}

static float host_display_hz(void) {
    if (g_window) {
        SDL_DisplayID did = SDL_GetDisplayForWindow(g_window);
        if (did != 0) {
            const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(did);
            if (dm) {
                if (dm->refresh_rate_numerator > 0 && dm->refresh_rate_denominator > 0) {
                    return (float)dm->refresh_rate_numerator / (float)dm->refresh_rate_denominator;
                }
                if (dm->refresh_rate > 1.0f) {
                    return dm->refresh_rate;
                }
            }
        }
    }
    return 60.0f;
}

static void host_vblank_tick_core(void) {
    g_vblank_count++;
    Host_OverlayTick();
    Host_SioPoll(0);
    Host_RollbackPollRx();
    Psyq_CdSetBypass(g_fast || Host_SioIsEnabled());
    Psyq_VBlank();
    Host_AudioFeed();
}

static void host_vblank_post(void) {
    int i;
    if (g_shot_dir && g_shot_count > 0) {
        for (i = 0; i < g_shot_count; i++) {
            if (g_shot_at[i] == g_vblank_count) {
                char tag[64];
                snprintf(tag, sizeof(tag), "shot_%04llu", g_vblank_count);
                Host_SaveShot(g_shot_dir, tag);
            }
        }
    }
    if (g_max_vblanks > 0 && g_vblank_count >= g_max_vblanks) {
        Host_Quit("reached --vblanks");
    }
}

static void host_fire_vblanks(int n) {
    int i;
    for (i = 0; i < n; i++) {
        host_vblank_tick_core();
        host_vblank_post();
    }
}

static void host_sleep_ns(uint64_t ns) {
    Host_AudioTopUp();
    if (ns == 0) {
        return;
    }
    if (ns <= 8000000ULL || !Host_AudioIsOpen()) {
        SDL_DelayPrecise(ns);
        return;
    }
    {
        uint64_t end_ns = SDL_GetTicksNS() + ns;
        for (;;) {
            uint64_t now = SDL_GetTicksNS();
            if (now >= end_ns) {
                break;
            }
            {
                uint64_t rem = end_ns - now;
                SDL_DelayPrecise(rem > 8000000ULL ? 8000000ULL : rem);
            }
            Host_AudioTopUp();
        }
    }
}

void Host_CombatTickWait(void) {
    uint64_t sleep_ns = 0;
    uint64_t gpu_cycles = PsxGpu_TakeCycles();
    uint64_t gte_cycles = Gte_TakeCycles();
    int vbs;

    if (!g_fast && Host_Config()->ps1_slowdown &&
        Host_Config()->framerate == AC_FPS_ORIGINAL && !Host_RollbackIsActive()) {
        uint64_t prev_gpu = g_pacer.clock_valid ? gpu_cycles : 0ULL;
        AcPacer_SetCombatTickNs(&g_pacer, AcPacer_EstimatePs1TickNs(gte_cycles, prev_gpu));
    } else {
        AcPacer_SetCombatTickNs(&g_pacer, 0);
    }

    vbs = AcPacer_CombatTickWaitBegin(&g_pacer, SDL_GetTicksNS(), g_fast, &sleep_ns);
    if (g_fast) {
        host_fire_vblanks(vbs);
        pump_events();
        present_frame();
        return;
    }
    if (sleep_ns > 0) {
        host_sleep_ns(sleep_ns);
    }
    vbs = AcPacer_DrainVBlanks(&g_pacer, g_pacer.tick_end_ns);
    host_fire_vblanks(vbs);
    pump_events();
    Host_AudioTopUp();
    present_frame();
    Host_AudioTopUp();
    AcPacer_SubframeRecordPresent(&g_pacer, SDL_GetTicksNS());
    Host_RollbackPollRx();

    if (!g_no_window && host_is_overlay_paused()) {
        while (!g_no_window && host_is_overlay_paused()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Host_ResetVBlankClock();
        Host_AudioClear();
        Host_AudioTopUp();
    }
}

void Host_SubframeBegin(int fps_mode) {
    AcPacer_SubframeBegin(&g_pacer, fps_mode, g_fast,
                          Host_Config()->vsync != 0 && host_window_can_present(),
                          host_display_hz(), SDL_GetTicksNS());
}

int Host_SubframeNext(int *out_num, int *out_den) {
    return AcPacer_SubframeNext(&g_pacer, SDL_GetTicksNS(), out_num, out_den);
}

void Host_SubframeSync(void) {
    uint64_t pre_sleep_ns;
    uint64_t post_sleep_ns;
    int vbs = 0;

    pre_sleep_ns = AcPacer_SubframePreSleepNs(&g_pacer, SDL_GetTicksNS());
    if (pre_sleep_ns > 0) {
        if (pre_sleep_ns > AC_COMBAT_TICK_NS) {
            pre_sleep_ns = AC_COMBAT_TICK_NS;
        }
        host_sleep_ns(pre_sleep_ns);
    }
    pump_events();
    Host_AudioTopUp();
    present_frame();
    Host_RollbackPollRx();
    post_sleep_ns = AcPacer_SubframeAfterPresent(&g_pacer, SDL_GetTicksNS(), &vbs);
    if (post_sleep_ns > 0) {
        if (post_sleep_ns > AC_COMBAT_TICK_NS) {
            post_sleep_ns = AC_COMBAT_TICK_NS;
        }
        host_sleep_ns(post_sleep_ns);
        AcPacer_SubframeRecordPresent(&g_pacer, SDL_GetTicksNS());
        vbs = AcPacer_DrainVBlanks(&g_pacer, SDL_GetTicksNS());
    }
    host_fire_vblanks(vbs);
    Host_AudioTopUp();

    if (!g_no_window && host_is_overlay_paused()) {
        while (!g_no_window && host_is_overlay_paused()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Host_ResetVBlankClock();
        Host_AudioClear();
        Host_AudioTopUp();
        g_pacer.tick_end_ns = SDL_GetTicksNS();
        g_pacer.sub_count = g_pacer.max_subs;
    }
}

void Host_SubframeFinish(void) {
    int vbs;
    if (g_pacer.sub_count == 0) {
        pump_events();
    }
    vbs = AcPacer_SubframeFinish(&g_pacer, SDL_GetTicksNS());
    host_fire_vblanks(vbs);
    Host_AudioTopUp();
}

void Host_PacerSetNudgeNs(int64_t nudge_ns) {
    AcPacer_SetNudgeNs(&g_pacer, nudge_ns);
}

void Host_PumpNetworkTick(void) {
    pump_events();
    Host_SioPoll(0);
    Host_AudioFeed();
}

static void host_apply_locale_overlays(void) {
    AcConfig *cfg = Host_Config();
    const char *floc;
    Host_LocaleSetUi(cfg->ui_locale);
    Host_PakSetVoiceOverlayDir(strcmp(cfg->voice_locale, "en") == 0 ? "" : Host_LocaleDir(cfg->voice_locale));
    Host_PakSetSubOverlayDir((strcmp(cfg->sub_locale, "off") == 0 || strcmp(cfg->sub_locale, "en") == 0) ? "" : Host_LocaleDir(cfg->sub_locale));
    Host_PakSetUiOverlayDir(strcmp(cfg->ui_locale, "en") == 0 ? "" : Host_LocaleDir(cfg->ui_locale));
    floc = Host_ConfigResolveFmvLocale(cfg);
    Host_PakSetFmvOverlayDir(strcmp(floc, "en") == 0 ? "" : Host_LocaleDir(floc));
    Host_PakSetVoiceLang(strcmp(cfg->voice_locale, "en") != 0 ? 1 : 0);
}

const char *Host_AssetsDir(void) {
    return g_assets_dir;
}

const char *Host_BaseDiscPath(void) {
    if (g_base_disc_path[0]) {
        return g_base_disc_path;
    }
    return Host_Config()->disc_image;
}

void Host_RescanLocales(void) {
    if (!g_assets_dir[0]) {
        return;
    }
    Host_LocaleScan(g_assets_dir, Host_ExeDir(), Host_DataDir());
    host_apply_locale_overlays();
    Host_Log("[host] rescanned locales (%d locale(s))\n", Host_LocaleCount());
}

void Host_RequestLocaleRescan(const char *toast_title, const char *toast_desc) {
    if (g_locale_rescan_mu) {
        SDL_LockMutex(g_locale_rescan_mu);
    }
    snprintf(g_locale_toast_title, sizeof(g_locale_toast_title), "%s", toast_title ? toast_title : "");
    snprintf(g_locale_toast_desc, sizeof(g_locale_toast_desc), "%s", toast_desc ? toast_desc : "");
    if (g_locale_rescan_mu) {
        SDL_UnlockMutex(g_locale_rescan_mu);
    }
    SDL_SetAtomicInt(&g_locale_rescan_pending, 1);
}

static void host_drain_locale_rescan(void) {
    char title[48];
    char desc[64];
    if (SDL_CompareAndSwapAtomicInt(&g_locale_rescan_pending, 1, 0)) {
        title[0] = '\0';
        desc[0] = '\0';
        if (g_locale_rescan_mu) {
            SDL_LockMutex(g_locale_rescan_mu);
        }
        snprintf(title, sizeof(title), "%s", g_locale_toast_title);
        snprintf(desc, sizeof(desc), "%s", g_locale_toast_desc);
        g_locale_toast_title[0] = '\0';
        g_locale_toast_desc[0] = '\0';
        if (g_locale_rescan_mu) {
            SDL_UnlockMutex(g_locale_rescan_mu);
        }
        Host_RescanLocales();
        if (title[0] || desc[0]) {
            Host_OverlayToast(title, desc);
        }
    }
}

void Host_VBlank(void) {
    int use_vsync_60 = 0;

    host_drain_locale_rescan();

    if (g_pacer.clock_valid) {
        AcPacer_Invalidate(&g_pacer);
        PsxGpu_ResetCycles();
        Gte_ResetCycles();
        Host_ResetVBlankClock();
    }
    if (!g_fast) {
        float disp_hz = host_display_hz();
        use_vsync_60 = (host_window_can_present() && Host_Config()->vsync != 0 &&
                        disp_hz >= 58.5f && disp_hz <= 61.5f &&
                        g_vblank_vsync_unblocked < 2);
        if (!use_vsync_60) {
            Uint64 target = g_clock_t0 + (g_vblank_count + 1ULL) * AC_VBLANK_PERIOD_NS;
            Uint64 now = SDL_GetTicksNS();
            if (now > target + 2ULL * AC_VBLANK_PERIOD_NS) {
                Host_ResetVBlankClock();
            } else if (target > now) {
                Uint64 wait = target - now;
                if (wait > 2ULL * AC_VBLANK_PERIOD_NS) {
                    Host_ResetVBlankClock();
                    wait = AC_VBLANK_PERIOD_NS;
                }
                host_sleep_ns(wait);
            }
        }
    }
    host_vblank_tick_core();
    pump_events();
    if (use_vsync_60) {
        Uint64 target = g_clock_t0 + g_vblank_count * AC_VBLANK_PERIOD_NS;
        Uint64 now;
        present_frame();
        Host_AudioTopUp();
        now = SDL_GetTicksNS();
        if (now + 500000ULL < target) {
            if (now + 2000000ULL < target) {
                g_vblank_vsync_unblocked++;
                if (g_vblank_vsync_unblocked >= 2) {
                    g_clock_t0 = now - g_vblank_count * AC_VBLANK_PERIOD_NS;
                } else {
                    Uint64 wait = target - now;
                    if (wait > 2ULL * AC_VBLANK_PERIOD_NS) {
                        Host_ResetVBlankClock();
                        wait = AC_VBLANK_PERIOD_NS;
                    }
                    host_sleep_ns(wait);
                }
            } else {
                Uint64 wait = target - now;
                g_vblank_vsync_unblocked = 0;
                if (wait > 2ULL * AC_VBLANK_PERIOD_NS) {
                    Host_ResetVBlankClock();
                    wait = AC_VBLANK_PERIOD_NS;
                }
                host_sleep_ns(wait);
            }
        } else if (now > target + 2ULL * AC_VBLANK_PERIOD_NS) {
            Host_ResetVBlankClock();
        } else if (now >= target) {
            g_vblank_vsync_unblocked = 0;
            g_clock_t0 = now - g_vblank_count * AC_VBLANK_PERIOD_NS;
        }
    } else {
        present_frame();
        Host_AudioTopUp();
    }

    if (!g_no_window && host_is_overlay_paused()) {
        while (!g_no_window && host_is_overlay_paused()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Host_ResetVBlankClock();
        Host_AudioClear();
        Host_AudioTopUp();
    }

    host_vblank_post();
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int load_boot_exe(void) {
    static const char *const candidates[] = { "\\SLUS_013.23;1", "\\SCUS_941.82;1" };
    const char *found_name = NULL;
    int lba = 0, file_size = 0;
    int nsecs, s;
    size_t i;
    uint8_t *buf;
    uint8_t sec_body[2336];
    uint32_t taddr, tsize;
    uint32_t *ram_words;
    uint32_t off;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (Host_PakFind(candidates[i], &lba, &file_size) >= 0) {
            found_name = candidates[i];
            break;
        }
    }
    if (!found_name) {
        fprintf(stderr, "[host] could not find SCUS_941.82 or SLUS_013.23 on disc\n");
        return -1;
    }
    if (file_size < 0x800) {
        fprintf(stderr, "[host] invalid boot EXE size %d for %s\n", file_size, found_name);
        return -1;
    }
    nsecs = (file_size + 2047) / 2048;
    buf = (uint8_t *)malloc((size_t)nsecs * 2048u);
    if (!buf) {
        return -1;
    }
    for (s = 0; s < nsecs; s++) {
        if (Host_PakSector(lba + s, sec_body) < 0) {
            fprintf(stderr, "[host] failed reading boot EXE %s sector %d (LBA %d)\n", found_name, s, lba + s);
            free(buf);
            return -1;
        }
        memcpy(buf + (size_t)s * 2048u, sec_body + 8, 2048u);
    }
    if (memcmp(buf, "PS-X EXE", 8) != 0) {
        fprintf(stderr, "[host] %s is not a PS-X EXE\n", found_name);
        free(buf);
        return -1;
    }
    taddr = read_le32(buf + 0x18);
    tsize = read_le32(buf + 0x1C);
    if (taddr < 0x80010000u || (taddr & 0x1FFFFFu) + tsize > PS1_RAM_SIZE) {
        fprintf(stderr, "[host] invalid EXE text range 0x%08X..+0x%X\n", taddr, tsize);
        free(buf);
        return -1;
    }
    memset(Ps1_Ram, 0, PS1_RAM_SIZE);
    memcpy(Ps1_Ram + (taddr & 0x1FFFFFu), buf + 0x800, tsize);
    free(buf);

    /* Ensure the 16 MB OT window assumption holds so 24-bit OT links stay exact.
     * Under AC_PIE, Ps1_PtrTo32() encodes arena pointers relative to Ps1_Ram, so
     * Ps1_Ram may be mapped anywhere in 64-bit space (including > 4 GB on macOS ARM64). */
#ifndef AC_PIE
    if ((uintptr_t)Ps1_Ram >= 0x80000000ULL || (uintptr_t)Ps1_Heap >= 0x80000000ULL ||
        (uintptr_t)g_sio_mmio >= 0x80000000ULL || (uintptr_t)&g_sio_word_mmio >= 0x80000000ULL ||
        (uintptr_t)g_irq_mmio >= 0x80000000ULL) {
        fprintf(stderr, "[host] FATAL: Ps1_Ram=%p / Ps1_Heap=%p or MMIO dummy is above 2 GB\n",
                (void *)Ps1_Ram, (void *)Ps1_Heap);
        return -1;
    }
#endif
    {
        uintptr_t ot_win = (uintptr_t)Ps1_Ram & ~(uintptr_t)0xFFFFFFULL;
        if ((((uintptr_t)Ps1_Ram + PS1_RAM_SIZE - 1u) & ~(uintptr_t)0xFFFFFFULL) != ot_win ||
            ((uintptr_t)Ps1_Heap & ~(uintptr_t)0xFFFFFFULL) != ot_win ||
            (((uintptr_t)Ps1_Heap + PS1_HEAP_SIZE - 1u) & ~(uintptr_t)0xFFFFFFULL) != ot_win) {
            fprintf(stderr, "[host] FATAL: Ps1_Ram=%p and Ps1_Heap=%p do not share one 16 MB OT window\n",
                    (void *)Ps1_Ram, (void *)Ps1_Heap);
            return -1;
        }
    }

    /* Relocate known PS1 RAM pointer words inside main's .rodata / .sdata.
     * D_800112C8 holds the overlay load address (0x8004ADA0), and D_80039BD4/BD8/BEC point to MMIO. */
    ram_words = (uint32_t *)Ps1_Ram;
    off = (0x800112C8u & 0x1FFFFFu) / 4u;
#ifdef AC_PIE
    ram_words[off] = Ps1_PtrTo32(PS1_RAM(ram_words[off]));
    ram_words[(0x80039BD4u & 0x1FFFFFu) / 4u] = Ps1_PtrTo32(Ps1_MmioSio());
    ram_words[(0x80039BD8u & 0x1FFFFFu) / 4u] = Ps1_PtrTo32(Ps1_MmioSioWord());
    ram_words[(0x80039BECu & 0x1FFFFFu) / 4u] = Ps1_PtrTo32(Ps1_MmioIrq());
#else
    ram_words[off] = (uint32_t)(uintptr_t)PS1_RAM(ram_words[off]);
    ram_words[(0x80039BD4u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_sio_mmio;
    ram_words[(0x80039BD8u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)&g_sio_word_mmio;
    ram_words[(0x80039BECu & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_irq_mmio;
#endif

    Host_Log("[host] loaded %s -> Ps1_Ram+0x%X (size=0x%X, Ps1_Ram=%p)\n",
             found_name, taddr & 0x1FFFFFu, tsize, (void *)Ps1_Ram);
    return 0;
}

static int copy_file_host(const char *src, const char *dst) {
    FILE *in, *out;
    unsigned char buf[8192];
    size_t n;
    in = fopen(src, "rb");
    if (!in) {
        return -1;
    }
    out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return -1;
        }
    }
    fclose(in);
    fclose(out);
    return 0;
}

typedef struct {
    const char *src_dir;
    const char *dst_dir;
    int depth;
    int copied;
} CloneDirCtx;

static int clone_dir_recursive(const char *src_dir, const char *dst_dir, int depth);

static SDL_EnumerationResult SDLCALL clone_dir_cb(void *userdata, const char *dirname, const char *fname) {
    CloneDirCtx *ctx = (CloneDirCtx *)userdata;
    char src_path[1400];
    char dst_path[1400];
    SDL_PathInfo info;
    size_t dlen;
    const char *sep;
    (void)dirname;

    if (!fname || strcmp(fname, ".") == 0 || strcmp(fname, "..") == 0) {
        return SDL_ENUM_CONTINUE;
    }
    dlen = strlen(ctx->src_dir);
    sep = (dlen > 0 && (ctx->src_dir[dlen - 1] == '/' || ctx->src_dir[dlen - 1] == '\\')) ? "" : "/";
    snprintf(src_path, sizeof(src_path), "%s%s%s", ctx->src_dir, sep, fname);
    dlen = strlen(ctx->dst_dir);
    sep = (dlen > 0 && (ctx->dst_dir[dlen - 1] == '/' || ctx->dst_dir[dlen - 1] == '\\')) ? "" : "/";
    snprintf(dst_path, sizeof(dst_path), "%s%s%s", ctx->dst_dir, sep, fname);

    if (!SDL_GetPathInfo(src_path, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (ctx->depth < 8) {
            ctx->copied += clone_dir_recursive(src_path, dst_path, ctx->depth + 1);
        }
    } else if (info.type == SDL_PATHTYPE_FILE) {
        if (copy_file_host(src_path, dst_path) == 0) {
            ctx->copied++;
        }
    }
    return SDL_ENUM_CONTINUE;
}

static int clone_dir_recursive(const char *src_dir, const char *dst_dir, int depth) {
    CloneDirCtx ctx;
    SDL_CreateDirectory(dst_dir);
    ctx.src_dir = src_dir;
    ctx.dst_dir = dst_dir;
    ctx.depth = depth;
    ctx.copied = 0;
    SDL_EnumerateDirectory(src_dir, clone_dir_cb, &ctx);
    return ctx.copied;
}

static int setup_cloned_save_dir(void) {
    const char *src = Host_CardGetDir();
    const char *tmp = getenv("TMPDIR");
    char dst[1200];
    int copied;
#ifdef _WIN32
    if (!tmp || !tmp[0]) tmp = getenv("TEMP");
    if (!tmp || !tmp[0]) tmp = getenv("TMP");
    if (!tmp || !tmp[0]) tmp = ".";
#else
    if (!tmp || !tmp[0]) tmp = "/tmp";
#endif
    snprintf(dst, sizeof(dst), "%s/ac1-lan-clone-%lu/saves/", tmp, (unsigned long)ac_getpid());
    if (src && src[0] && dir_exists_host(src)) {
        copied = clone_dir_recursive(src, dst, 0);
    } else {
        SDL_CreateDirectory(dst);
        copied = 0;
    }
    Host_CardSetDir(dst);
    printf("[host] cloned %d save file(s) from %s -> %s\n",
           copied, (src && src[0]) ? src : "(none)", dst);
    fflush(stdout);
    return 0;
}

#ifdef AC_HAVE_INSTALLER
static void apply_installer_options(AcConfig *cfg, const AcInstallerOptions *opts,
                                    int launching, int launch_dir, const char *chosen_path) {
    char marker[1200];
    if (!opts || !opts->apply_options) {
        return;
    }
    snprintf(marker, sizeof(marker), "%sportable.txt", Host_ExeDir());
    if (opts->portable) {
        if (!Host_IsPortable() || !file_exists(marker)) {
            Host_SetPortable(1);
        }
    } else if (Host_IsPortable()) {
        Host_SetPortable(0);
    }
    if (opts->preset == AC_INSTALLER_PRESET_MODERN ||
        opts->preset == AC_INSTALLER_PRESET_ORIGINAL) {
        Host_ConfigApplyPreset(cfg, opts->preset);
    }
    if (launching) {
        if (launch_dir) {
            cfg->disc_image[0] = '\0';
        } else if (chosen_path && chosen_path[0]) {
            snprintf(cfg->disc_image, sizeof(cfg->disc_image), "%s", chosen_path);
        }
    }
    if (!g_no_window) {
        Host_ConfigSave();
    }
}
#endif

static void host_mod_apply_cb(void) {
    int i, n;
    char sub[1280];
    Host_MusicClearModDirs();
    Host_CutsceneClearModDirs();
    n = Host_ModCount();
    for (i = 0; i < n; i++) {
        const AcModInfo *m = Host_ModGet(i);
        if (!m || !m->active) {
            continue;
        }
        if (m->has_music && snprintf(sub, sizeof(sub), "%s/music", m->dir) < (int)sizeof(sub)) {
            Host_MusicAddModDir(sub);
        }
        if (m->has_cutscenes && snprintf(sub, sizeof(sub), "%s/cutscenes", m->dir) < (int)sizeof(sub)) {
            Host_CutsceneAddModDir(sub);
        }
    }
}

int main(int argc, char **argv) {
    const char *assets_dir = "assets/ac1";
    const char *exe_dir;
    char exe_assets[1200];
    char exe_assets_idx[1240];
    char default_assets_idx[1200];
    char portable_marker[1200];
    char exe_settings[1200];
    char exe_saves[1200];
    int has_save_dir = 0;
    int force_portable = 0;
    int clone_saves = 0;
    int dump_fmvs = 0;
    int dump_fmvs_raw = 0;
    int assets_explicit = 0;
    const char *log_path_cli = NULL;
    const char *disc_image_cli = NULL;
    int open_installer = 0;
    const char *install_image = NULL;
    const char *install_undub = NULL;
    const char *verify_image = NULL;
    const char *extract_chd_image = NULL;
    const char *installer_out = NULL;
    const char *mods_dir_cli = NULL;
    int no_mods = 0;
    char chosen_path[1200];
    int direct_disc_mode = 0;
    const char *disc_source = NULL;
    AcConfig *cfg;
    int split_pads = 0;
    int i, nfiles;

    /* Verify Ps1_Ram and Ps1_Heap share a single 16 MB OT link window (< 2 GB unless AC_PIE). */
#ifdef AC_PIE
    if (Ps1_ArenaInit() != 0) {
        fprintf(stderr, "[host] FATAL: Ps1_ArenaInit failed\n");
        return 1;
    }
#endif
    {
        uintptr_t ram_addr = (uintptr_t)Ps1_Ram;
        uintptr_t heap_end = (uintptr_t)Ps1_Heap + PS1_HEAP_SIZE;
#ifdef AC_PIE
        if (ram_addr == 0u ||
            (ram_addr & ~(uintptr_t)0xFFFFFFu) != ((heap_end - 1u) & ~(uintptr_t)0xFFFFFFu)) {
            fprintf(stderr,
                    "[host] invalid PS1 arena layout: Ps1_Ram=%p Ps1_Heap=%p heap_end=0x%llX "
                    "(must share one 16 MB window)\n",
                    (void *)Ps1_Ram, (void *)Ps1_Heap, (unsigned long long)heap_end);
            return 1;
        }
#else
        if (ram_addr >= 0x80000000ULL || heap_end > 0x80000000ULL ||
            (ram_addr & ~(uintptr_t)0xFFFFFFu) != ((heap_end - 1u) & ~(uintptr_t)0xFFFFFFu)) {
            fprintf(stderr,
                    "[host] invalid PS1 arena layout: Ps1_Ram=%p Ps1_Heap=%p heap_end=0x%llX "
                    "(must be < 2 GB in one 16 MB window)\n",
                    (void *)Ps1_Ram, (void *)Ps1_Heap, (unsigned long long)heap_end);
            return 1;
        }
#endif
    }

    init_exe_dir(argc > 0 ? argv[0] : NULL);
    exe_dir = Host_ExeDir();

    /* First pass: pick up --save-dir, --portable, and --no-window before loading settings.ini. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) {
            Host_CardSetDir(argv[++i]);
            has_save_dir = 1;
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            log_path_cli = argv[++i];
            snprintf(g_log_cli_path, sizeof(g_log_cli_path), "%s", log_path_cli);
        } else if (strcmp(argv[i], "--portable") == 0) {
            force_portable = 1;
        } else if (strcmp(argv[i], "--clone-saves") == 0) {
            clone_saves = 1;
        } else if (strcmp(argv[i], "--no-window") == 0) {
            g_no_window = 1;
        } else if (strcmp(argv[i], "--renderer") == 0 && i + 1 < argc) {
            const char *r = argv[++i];
            if (strcmp(r, "gpu") == 0) {
                g_renderer_cli = 2;
            } else if (strcmp(r, "soft") == 0) {
                g_renderer_cli = 1;
            }
        }
    }
#ifndef __ANDROID__
    snprintf(portable_marker, sizeof(portable_marker), "%sportable.txt", exe_dir);
    snprintf(exe_settings, sizeof(exe_settings), "%ssettings.ini", exe_dir);
    snprintf(exe_saves, sizeof(exe_saves), "%ssaves", exe_dir);
    if (force_portable || file_exists(portable_marker) ||
        (!has_save_dir && (file_exists(exe_settings) || dir_exists_host(exe_saves)))) {
        g_portable = 1;
        if (!has_save_dir) {
            char portable_saves[1200];
            snprintf(portable_saves, sizeof(portable_saves), "%ssaves/", exe_dir);
            SDL_CreateDirectory(portable_saves);
            Host_CardSetDir(portable_saves);
        }
        printf("[host] portable mode enabled (data=%s, saves=%s)\n", Host_DataDir(), Host_CardGetDir());
        fflush(stdout);
    }
#else
    (void)portable_marker;
    (void)exe_settings;
    (void)exe_saves;
    (void)force_portable;
    (void)has_save_dir;
#endif
    Host_ConfigLoad();
    if (clone_saves) {
        setup_cloned_save_dir();
    }
    cfg = Host_Config();

#ifdef AC_HAVE_INSTALLER
    {
        static const HostPakImageOps img_ops = {
            ac_disc_open,
            ac_disc_close,
            ac_disc_file_count,
            ac_disc_get_file,
            ac_disc_read_sector
        };
        Host_PakRegisterImageOps(&img_ops);
    }
#endif

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            assets_dir = argv[++i];
            assets_explicit = 1;
        } else if (strcmp(argv[i], "--disc") == 0 && i + 1 < argc) {
            disc_image_cli = argv[++i];
        } else if (strcmp(argv[i], "--installer") == 0) {
            open_installer = 1;
        } else if (strcmp(argv[i], "--install") == 0 && i + 1 < argc) {
            install_image = argv[++i];
        } else if ((strcmp(argv[i], "--install-undub") == 0 || strcmp(argv[i], "--install-locale") == 0) && i + 1 < argc) {
            install_undub = argv[++i];
        } else if (strcmp(argv[i], "--ui-lang") == 0 && i + 1 < argc) {
            Host_ConfigSetUiLocale(cfg, argv[++i]);
        } else if (strcmp(argv[i], "--fmv-lang") == 0 && i + 1 < argc) {
            Host_ConfigSetFmvLocale(cfg, argv[++i]);
        } else if (strcmp(argv[i], "--voice-lang") == 0 && i + 1 < argc) {
            const char *vl = argv[++i];
            if (strcmp(vl, "1") == 0) {
                Host_ConfigSetVoiceLocale(cfg, "jp");
            } else if (strcmp(vl, "0") == 0) {
                Host_ConfigSetVoiceLocale(cfg, "en");
            } else {
                Host_ConfigSetVoiceLocale(cfg, vl);
            }
        } else if (strcmp(argv[i], "--subtitles") == 0 && i + 1 < argc) {
            const char *sl = argv[++i];
            if (strcmp(sl, "0") == 0) {
                Host_ConfigSetSubLocale(cfg, "off");
            } else if (strcmp(sl, "1") == 0) {
                Host_ConfigSetSubLocale(cfg, "en");
            } else if (strcmp(sl, "2") == 0) {
                Host_ConfigSetSubLocale(cfg, "jp");
            } else {
                Host_ConfigSetSubLocale(cfg, sl);
            }
        } else if (strcmp(argv[i], "--verify-disc") == 0 && i + 1 < argc) {
            verify_image = argv[++i];
        } else if (strcmp(argv[i], "--extract-cd") == 0 && i + 1 < argc) {
            extract_chd_image = argv[++i];
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            installer_out = argv[++i];
        } else if (strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) {
            Host_CardSetDir(argv[++i]);
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            ++i; /* handled in first pass */
        } else if (strcmp(argv[i], "--diag") == 0) {
            cfg->diag_log = 1;
            cfg->diag_input = 1;
            cfg->diag_collision = 1;
        } else if (strcmp(argv[i], "--diag-log") == 0) {
            cfg->diag_log = 1;
        } else if (strcmp(argv[i], "--diag-input") == 0) {
            cfg->diag_input = 1;
        } else if (strcmp(argv[i], "--diag-collision") == 0) {
            cfg->diag_collision = 1;
        } else if (strcmp(argv[i], "--portable") == 0) {
            /* handled in first pass */
        } else if (strcmp(argv[i], "--clone-saves") == 0) {
            /* handled in first pass */
        } else if (strcmp(argv[i], "--dump-fmvs") == 0) {
            dump_fmvs = 1;
        } else if (strcmp(argv[i], "--dump-fmvs-raw") == 0) {
            dump_fmvs = 1;
            dump_fmvs_raw = 1;
        } else if (strcmp(argv[i], "--music-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->music_dir, sizeof(cfg->music_dir), "%s", argv[++i]);
            cfg->custom_music = 1;
        } else if (strcmp(argv[i], "--custom-music") == 0) {
            cfg->custom_music = 1;
        } else if (strcmp(argv[i], "--no-mods") == 0) {
            no_mods = 1;
        } else if (strcmp(argv[i], "--mods-dir") == 0 && i + 1 < argc) {
            mods_dir_cli = argv[++i];
        } else if (strcmp(argv[i], "--cutscenes-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->cutscenes_dir, sizeof(cfg->cutscenes_dir), "%s", argv[++i]);
            cfg->custom_cutscenes = 1;
        } else if (strcmp(argv[i], "--custom-cutscenes") == 0) {
            cfg->custom_cutscenes = 1;
        } else if (strcmp(argv[i], "--no-window") == 0) {
            g_no_window = 1;
        } else if (strcmp(argv[i], "--renderer") == 0 && i + 1 < argc) {
            const char *r = argv[++i];
            if (strcmp(r, "gpu") == 0) {
                g_renderer_cli = 2;
                cfg->gpu_renderer = 1;
            } else if (strcmp(r, "soft") == 0) {
                g_renderer_cli = 1;
                cfg->gpu_renderer = 0;
            } else {
                fprintf(stderr, "[host] invalid --renderer value (expected gpu or soft): %s\n", r);
                return 1;
            }
        } else if (strcmp(argv[i], "--movies") == 0) {
            g_force_movies = 1;
        } else if (strcmp(argv[i], "--skip-startup-movies") == 0) {
            cfg->skip_startup_fmvs = 1;
        } else if (strcmp(argv[i], "--skip-startup-all") == 0) {
            cfg->skip_startup_all = 1;
        } else if (strcmp(argv[i], "--skip-movies") == 0) {
            cfg->skip_fmvs = 1;
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            const char *sv = argv[++i];
            if (SDL_strcasecmp(sv, "auto") == 0 || strcmp(sv, "0") == 0) {
                cfg->scale = 0;
            } else {
                int s = atoi(sv);
                cfg->scale = s < 1 ? 1 : (s > 12 ? 12 : s);
            }
        } else if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc) {
            const char *f = argv[++i];
            if (strcmp(f, "nearest") == 0 || strcmp(f, "0") == 0) {
                cfg->scale_filter = 0;
            } else if (strcmp(f, "pixelart") == 0 || strcmp(f, "1") == 0) {
                cfg->scale_filter = 1;
            } else if (strcmp(f, "linear") == 0 || strcmp(f, "2") == 0) {
                cfg->scale_filter = 2;
            } else {
                fprintf(stderr, "[host] invalid --filter value (expected nearest, pixelart, or linear): %s\n", f);
                return 1;
            }
        } else if (strcmp(argv[i], "--wide") == 0) {
            cfg->wide = PSXHD_ASPECT_16_9;
        } else if (strcmp(argv[i], "--no-wide") == 0) {
            cfg->wide = PSXHD_ASPECT_4_3;
        } else if (strcmp(argv[i], "--aspect") == 0 && i + 1 < argc) {
            const char *a = argv[++i];
            if (strcmp(a, "4:3") == 0 || strcmp(a, "0") == 0) {
                cfg->wide = PSXHD_ASPECT_4_3;
            } else if (strcmp(a, "16:9") == 0 || strcmp(a, "1") == 0) {
                cfg->wide = PSXHD_ASPECT_16_9;
            } else if (strcmp(a, "16:10") == 0 || strcmp(a, "2") == 0) {
                cfg->wide = PSXHD_ASPECT_16_10;
            } else if (strcmp(a, "21:9") == 0 || strcmp(a, "3") == 0) {
                cfg->wide = PSXHD_ASPECT_21_9;
            } else {
                fprintf(stderr, "[host] invalid --aspect value (expected 4:3, 16:10, 16:9, or 21:9): %s\n", a);
                return 1;
            }
        } else if (strcmp(argv[i], "--ui-aspect") == 0 && i + 1 < argc) {
            const char *a = argv[++i];
            if (SDL_strcasecmp(a, "auto") == 0 || strcmp(a, "0") == 0) {
                cfg->ui_aspect = AC_UI_ASPECT_AUTO;
            } else if (strcmp(a, "4:3") == 0 || strcmp(a, "1") == 0) {
                cfg->ui_aspect = AC_UI_ASPECT_4_3;
            } else if (strcmp(a, "16:10") == 0 || strcmp(a, "2") == 0) {
                cfg->ui_aspect = AC_UI_ASPECT_16_10;
            } else if (strcmp(a, "16:9") == 0 || strcmp(a, "3") == 0) {
                cfg->ui_aspect = AC_UI_ASPECT_16_9;
            } else if (strcmp(a, "21:9") == 0 || strcmp(a, "4") == 0) {
                cfg->ui_aspect = AC_UI_ASPECT_21_9;
            } else {
                fprintf(stderr, "[host] invalid --ui-aspect value (expected auto, 4:3, 16:10, 16:9, or 21:9): %s\n", a);
                return 1;
            }
        } else if (strcmp(argv[i], "--pgxp") == 0) {
            cfg->pgxp = 1;
        } else if (strcmp(argv[i], "--no-pgxp") == 0) {
            cfg->pgxp = 0;
        } else if (strcmp(argv[i], "--pgxp-tex") == 0) {
            cfg->pgxp_tex = 1;
        } else if (strcmp(argv[i], "--no-pgxp-tex") == 0) {
            cfg->pgxp_tex = 0;
        } else if (strcmp(argv[i], "--pgxp-zbuf") == 0) {
            cfg->pgxp_zbuf = 1;
        } else if (strcmp(argv[i], "--no-pgxp-zbuf") == 0) {
            cfg->pgxp_zbuf = 0;
        } else if (strcmp(argv[i], "--true-color") == 0) {
            cfg->true_color = 1;
        } else if (strcmp(argv[i], "--no-true-color") == 0) {
            cfg->true_color = 0;
        } else if (strcmp(argv[i], "--mipmaps") == 0) {
            cfg->mipmaps = 1;
        } else if (strcmp(argv[i], "--no-mipmaps") == 0) {
            cfg->mipmaps = 0;
        } else if (strcmp(argv[i], "--anisotropy") == 0 && i + 1 < argc) {
            int av = atoi(argv[++i]);
            if (av >= 16) cfg->anisotropy = 16;
            else if (av >= 8) cfg->anisotropy = 8;
            else if (av >= 4) cfg->anisotropy = 4;
            else if (av >= 2) cfg->anisotropy = 2;
            else cfg->anisotropy = 1;
        } else if (strcmp(argv[i], "--msaa") == 0 && i + 1 < argc) {
            const char *ms = argv[++i];
            if (SDL_strcasecmp(ms, "off") == 0 || strcmp(ms, "0") == 0 || strcmp(ms, "1") == 0) {
                cfg->msaa = 1;
            } else if (SDL_strcasecmp(ms, "2") == 0 || SDL_strcasecmp(ms, "2x") == 0) {
                cfg->msaa = 2;
            } else if (SDL_strcasecmp(ms, "4") == 0 || SDL_strcasecmp(ms, "4x") == 0) {
                cfg->msaa = 4;
            } else if (SDL_strcasecmp(ms, "8") == 0 || SDL_strcasecmp(ms, "8x") == 0) {
                cfg->msaa = 8;
            } else {
                int mv = atoi(ms);
                cfg->msaa = mv >= 8 ? 8 : (mv >= 4 ? 4 : (mv >= 2 ? 2 : 1));
            }
        } else if (strcmp(argv[i], "--hd-textures") == 0) {
            cfg->hd_textures = 1;
        } else if (strcmp(argv[i], "--no-hd-textures") == 0) {
            cfg->hd_textures = 0;
        } else if (strcmp(argv[i], "--textures-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->textures_dir, sizeof(cfg->textures_dir), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--dump-textures") == 0) {
            cfg->dump_textures = 1;
        } else if (strcmp(argv[i], "--no-dump-textures") == 0) {
            cfg->dump_textures = 0;
        } else if (strcmp(argv[i], "--unlock-draw-distance") == 0) {
            cfg->unlock_draw_distance = 1;
        } else if (strcmp(argv[i], "--no-unlock-draw-distance") == 0) {
            cfg->unlock_draw_distance = 0;
        } else if (strcmp(argv[i], "--sharpen") == 0 && i + 1 < argc) {
            int sh = atoi(argv[++i]);
            cfg->sharpen = sh < 0 ? 0 : (sh > 100 ? 100 : sh);
        } else if (strcmp(argv[i], "--scanlines") == 0 && i + 1 < argc) {
            int sl = atoi(argv[++i]);
            cfg->scanlines = sl < 0 ? 0 : (sl > 3 ? 3 : sl);
        } else if (strcmp(argv[i], "--filter-preset") == 0 && i + 1 < argc) {
            snprintf(cfg->filter_preset, sizeof(cfg->filter_preset), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--filters-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->filters_dir, sizeof(cfg->filters_dir), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--filter-res") == 0 && i + 1 < argc) {
            const char *rv = argv[++i];
            if (strcmp(rv, "native") == 0 || strcmp(rv, "1x") == 0 || strcmp(rv, "0") == 0) {
                cfg->filter_res = AC_FILTER_RES_NATIVE;
            } else if (strcmp(rv, "2x") == 0 || strcmp(rv, "1") == 0) {
                cfg->filter_res = AC_FILTER_RES_2X;
            } else if (strcmp(rv, "viewport") == 0 || strcmp(rv, "2") == 0) {
                cfg->filter_res = AC_FILTER_RES_VIEWPORT;
            } else {
                fprintf(stderr, "[host] invalid --filter-res value (expected native, 2x, or viewport): %s\n", rv);
                host_log_close();
                return 1;
            }
        } else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) {
            const char *fv = argv[++i];
            if (strcmp(fv, "original") == 0 || strcmp(fv, "0") == 0) {
                cfg->framerate = AC_FPS_ORIGINAL;
            } else if (strcmp(fv, "30") == 0 || strcmp(fv, "1") == 0) {
                cfg->framerate = AC_FPS_30;
            } else if (strcmp(fv, "60") == 0 || strcmp(fv, "2") == 0) {
                cfg->framerate = AC_FPS_60;
            } else if (strcmp(fv, "120") == 0 || strcmp(fv, "3") == 0) {
                cfg->framerate = AC_FPS_120;
            } else if (strcmp(fv, "unlocked") == 0 || strcmp(fv, "4") == 0) {
                cfg->framerate = AC_FPS_UNLOCKED;
            } else {
                fprintf(stderr, "[host] invalid --fps value (expected original, 30, 60, 120, or unlocked): %s\n", fv);
                return 1;
            }
        } else if (strcmp(argv[i], "--lock-30fps") == 0) {
            cfg->framerate = AC_FPS_30;
        } else if (strcmp(argv[i], "--smooth-60") == 0) {
            cfg->framerate = AC_FPS_60;
        } else if (strcmp(argv[i], "--no-smooth-60") == 0) {
            cfg->framerate = AC_FPS_ORIGINAL;
        } else if (strcmp(argv[i], "--ps1-slowdown") == 0) {
            cfg->ps1_slowdown = 1;
        } else if (strcmp(argv[i], "--no-ps1-slowdown") == 0) {
            cfg->ps1_slowdown = 0;
        } else if (strcmp(argv[i], "--cd-load-speed") == 0 && i + 1 < argc) {
            const char *sv = argv[++i];
            if (SDL_strcasecmp(sv, "instant") == 0 || strcmp(sv, "0") == 0) {
                cfg->cd_load_speed = AC_CD_SPEED_INSTANT;
            } else if (SDL_strcasecmp(sv, "fast") == 0 || SDL_strcasecmp(sv, "4x") == 0 || strcmp(sv, "1") == 0) {
                cfg->cd_load_speed = AC_CD_SPEED_FAST;
            } else if (SDL_strcasecmp(sv, "medium") == 0 || SDL_strcasecmp(sv, "2x") == 0 || strcmp(sv, "2") == 0) {
                cfg->cd_load_speed = AC_CD_SPEED_MEDIUM;
            } else if (SDL_strcasecmp(sv, "ps1") == 0 || SDL_strcasecmp(sv, "original") == 0 ||
                       SDL_strcasecmp(sv, "1x") == 0 || strcmp(sv, "3") == 0) {
                cfg->cd_load_speed = AC_CD_SPEED_PS1;
            } else {
                fprintf(stderr, "[host] invalid --cd-load-speed value (expected instant, fast, medium, ps1, or 0..3): %s\n", sv);
                return 1;
            }
        } else if (strcmp(argv[i], "--camera-dist") == 0 && i + 1 < argc) {
            int v = atoi(argv[++i]);
            if (v <= 4 && v >= 0) cfg->camera_step = v;
            else if (v <= 112) cfg->camera_step = 0;
            else if (v <= 137) cfg->camera_step = 1;
            else if (v <= 162) cfg->camera_step = 2;
            else if (v <= 187) cfg->camera_step = 3;
            else cfg->camera_step = 4;
        } else if (strcmp(argv[i], "--deadzone") == 0 && i + 1 < argc) {
            int dz = atoi(argv[++i]);
            cfg->deadzone_pct = dz < 0 ? 0 : (dz > 50 ? 50 : dz);
        } else if (strcmp(argv[i], "--touch-controls") == 0 && i + 1 < argc) {
            const char *tv = argv[++i];
            if (SDL_strcasecmp(tv, "auto") == 0 || strcmp(tv, "0") == 0) {
                cfg->touch_controls = AC_TOUCH_AUTO;
            } else if (SDL_strcasecmp(tv, "on") == 0 || strcmp(tv, "1") == 0) {
                cfg->touch_controls = AC_TOUCH_ON;
            } else if (SDL_strcasecmp(tv, "off") == 0 || strcmp(tv, "2") == 0) {
                cfg->touch_controls = AC_TOUCH_OFF;
            } else {
                fprintf(stderr, "[host] invalid --touch-controls mode (expected auto, on, or off): %s\n", tv);
                return 1;
            }
        } else if (strcmp(argv[i], "--volume") == 0 && i + 1 < argc) {
            int vol = atoi(argv[++i]);
            cfg->master_volume = vol < 0 ? 0 : (vol > 100 ? 100 : vol);
        } else if (strcmp(argv[i], "--press") == 0 && i + 1 < argc) {
            if (Host_InputAddPress(argv[++i]) != 0) {
                fprintf(stderr, "[host] invalid --press spec (expected VBLANK:BTN:LEN): %s\n", argv[i]);
                return 1;
            }
        } else if (strcmp(argv[i], "--fast") == 0) {
            g_fast = 1;
        } else if (strcmp(argv[i], "--split-pads") == 0) {
            split_pads = 1;
        } else if (strcmp(argv[i], "--lan-host") == 0) {
            int port = HOST_SIO_DEFAULT_PORT;
            if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                port = atoi(argv[++i]);
            }
            if (Host_SioConfigureHost(port) != 0) {
                return 1;
            }
        } else if (strcmp(argv[i], "--lan-join") == 0 && i + 1 < argc) {
            if (Host_SioConfigureJoin(argv[++i]) != 0) {
                return 1;
            }
        } else if (strcmp(argv[i], "--lan-rollback") == 0) {
            cfg->lan_rollback = AC_NETCODE_ROLLBACK;
        } else if (strcmp(argv[i], "--lan-rollback-fast") == 0) {
            cfg->lan_rollback = AC_NETCODE_RB_FAST;
        } else if (strcmp(argv[i], "--lan-lockstep") == 0) {
            cfg->lan_rollback = AC_NETCODE_ORIGINAL;
        } else if (strcmp(argv[i], "--lan-delay") == 0 && i + 1 < argc) {
            const char *dv = argv[++i];
            if (SDL_strcasecmp(dv, "auto") == 0) {
                cfg->lan_input_delay = -1;
            } else {
                int d = atoi(dv);
                cfg->lan_input_delay = d < -1 ? -1 : (d > 4 ? 4 : d);
            }
        } else if (strcmp(argv[i], "--lan-netgraph") == 0 && i + 1 < argc) {
            const char *nv = argv[++i];
            if (SDL_strcasecmp(nv, "off") == 0 || strcmp(nv, "0") == 0) {
                cfg->lan_netgraph = AC_NETGRAPH_OFF;
            } else if (SDL_strcasecmp(nv, "compact") == 0 || strcmp(nv, "1") == 0) {
                cfg->lan_netgraph = AC_NETGRAPH_COMPACT;
            } else if (SDL_strcasecmp(nv, "graph") == 0 || strcmp(nv, "2") == 0) {
                cfg->lan_netgraph = AC_NETGRAPH_GRAPH;
            } else {
                fprintf(stderr, "[host] invalid --lan-netgraph mode: %s\n", nv);
                return 1;
            }
        } else if (strcmp(argv[i], "--vs-auto-p2") == 0) {
            cfg->vs_auto_p2 = 1;
        } else if (strcmp(argv[i], "--no-vs-auto-p2") == 0) {
            cfg->vs_auto_p2 = 0;
        } else if (strcmp(argv[i], "--vs-all-maps") == 0) {
            cfg->vs_all_maps = 1;
        } else if (strcmp(argv[i], "--no-vs-all-maps") == 0) {
            cfg->vs_all_maps = 0;
        } else if (strcmp(argv[i], "--vs-autoload-save") == 0) {
            cfg->vs_autoload_save = 1;
        } else if (strcmp(argv[i], "--no-vs-autoload-save") == 0) {
            cfg->vs_autoload_save = 0;
        } else if (strcmp(argv[i], "--vblanks") == 0 && i + 1 < argc) {
            g_max_vblanks = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--shot-dir") == 0 && i + 1 < argc) {
            g_shot_dir = argv[++i];
        } else if (strcmp(argv[i], "--shot-at") == 0 && i + 1 < argc && g_shot_count < MAX_SHOTS) {
            g_shot_at[g_shot_count++] = strtoull(argv[++i], NULL, 10);
        } else {
            fprintf(stderr, "Usage: %s [--assets DIR] [--disc IMAGE] [--installer] [--install DISC] [--install-locale PATCH_OR_DISC] [--install-undub PATCH_OR_DISC] [--verify-disc DISC] [--extract-cd CHD] [--out PATH] [--save-dir DIR] [--clone-saves] [--log PATH] [--diag] [--diag-log] [--diag-input] [--diag-collision] [--portable] [--no-window] [--renderer gpu|soft] [--movies] [--skip-startup-movies] [--skip-startup-all] [--skip-movies] [--dump-fmvs|--dump-fmvs-raw] [--scale auto|1..12] [--filter nearest|pixelart|linear] [--wide|--no-wide] [--aspect 4:3|16:10|16:9|21:9] [--ui-aspect auto|4:3|16:10|16:9|21:9] [--pgxp|--no-pgxp] [--pgxp-tex|--no-pgxp-tex] [--pgxp-zbuf|--no-pgxp-zbuf] [--true-color|--no-true-color] [--msaa off|2|4|8] [--unlock-draw-distance|--no-unlock-draw-distance] [--sharpen 0..100] [--scanlines 0..3] [--filter-preset PATH] [--filters-dir DIR] [--filter-res native|2x|viewport] [--fps original|30|60|120|unlocked] [--lock-30fps] [--smooth-60|--no-smooth-60] [--ps1-slowdown|--no-ps1-slowdown] [--camera-dist 100..200] [--deadzone 0..50] [--touch-controls auto|on|off] [--volume 0..100] [--ui-lang CODE] [--fmv-lang auto|CODE] [--voice-lang CODE] [--subtitles off|CODE] [--custom-music] [--music-dir DIR] [--custom-cutscenes] [--cutscenes-dir DIR] [--no-mods] [--mods-dir DIR] [--press V:BTN:L] [--fast] [--split-pads] [--lan-host [PORT]] [--lan-join HOST[:PORT]] [--lan-rollback|--lan-rollback-fast|--lan-lockstep] [--lan-delay auto|0..4] [--lan-netgraph off|compact|graph|0..2] [--vs-auto-p2|--no-vs-auto-p2] [--vs-all-maps|--no-vs-all-maps] [--vs-autoload-save|--no-vs-autoload-save] [--vblanks N] [--shot-dir DIR] [--shot-at N]\n", argv[0]);
            host_log_close();
            return 1;
        }
    }

    Host_LogSyncConfig();
    host_install_crash_handler();

    snprintf(exe_assets, sizeof(exe_assets), "%sassets/ac1", exe_dir);
#ifdef __ANDROID__
    if (!assets_explicit) {
        assets_dir = exe_assets;
    }
#else
    if (!assets_explicit) {
        snprintf(default_assets_idx, sizeof(default_assets_idx), "%s/disc_index.txt", assets_dir);
        snprintf(exe_assets_idx, sizeof(exe_assets_idx), "%s/disc_index.txt", exe_assets);
        if (file_exists(exe_assets_idx)) {
            assets_dir = exe_assets;
        } else if (!file_exists(default_assets_idx)) {
            assets_dir = exe_assets;
        }
    }
#endif

    if (install_image || install_undub || verify_image || extract_chd_image) {
#ifdef AC_HAVE_INSTALLER
        if (install_image) {
            return ac_installer_extract_cli(install_image, installer_out ? installer_out : assets_dir, 0);
        }
        if (install_undub) {
            char undub_out[1200];
            const char *out_p = installer_out;
            const char *ext = strrchr(install_undub, '.');
            int is_patch = (ext && (SDL_strcasecmp(ext, ".xdelta") == 0 || SDL_strcasecmp(ext, ".vcdiff") == 0));
            if (!out_p) {
                snprintf(undub_out, sizeof(undub_out), "%s/locale", assets_dir);
                out_p = undub_out;
            }
            const char *base_disc = disc_image_cli ? disc_image_cli : (cfg->disc_image[0] ? cfg->disc_image : NULL);
            if (is_patch) {
                if (!base_disc) {
                    fprintf(stderr, "[host] --install-locale with a patch requires --disc <USA_DISC>\n");
                    return 1;
                }
                return ac_installer_install_undub_cli(base_disc, install_undub, NULL, out_p);
            }
            return ac_installer_install_undub_cli(install_undub, NULL, base_disc, out_p);
        }
        if (verify_image) {
            return ac_installer_extract_cli(verify_image, NULL, 1);
        }
        return ac_installer_extract_chd_cli(extract_chd_image, installer_out ? installer_out : (assets_explicit ? assets_dir : NULL));
#else
        fprintf(stderr, "[host] built without embedded installer (reconfigure with -DAC_EMBED_INSTALLER=ON)\n");
        return 1;
#endif
    }

    if (open_installer) {
#ifdef AC_HAVE_INSTALLER
        AcInstallerOptions inst_opts;
        int irc;
        inst_opts.preset = AC_INSTALLER_PRESET_KEEP;
        inst_opts.portable = Host_IsPortable() ? 1 : 0;
        inst_opts.apply_options = 0;
        inst_opts.game_id = AC_GAME_ID;
        inst_opts.exe_dir = exe_dir;
        inst_opts.data_dir = Host_DataDir();
        chosen_path[0] = '\0';
        irc = ac_installer_run_gui(installer_out ? installer_out : assets_dir, 0,
                                   chosen_path, sizeof(chosen_path), &inst_opts);
        if (irc == AC_INSTALLER_LAUNCH_DIR) {
            if (chosen_path[0]) {
                assets_dir = chosen_path;
            }
            apply_installer_options(cfg, &inst_opts, 1, 1, chosen_path);
            direct_disc_mode = 0;
        } else if (irc == AC_INSTALLER_LAUNCH_DISC && chosen_path[0]) {
            apply_installer_options(cfg, &inst_opts, 1, 0, chosen_path);
            disc_image_cli = cfg->disc_image;
            direct_disc_mode = 1;
        } else if (irc == AC_INSTALLER_CANCELLED) {
            if (inst_opts.apply_options) {
                apply_installer_options(cfg, &inst_opts, 0, 0, NULL);
            }
            return 0;
        } else {
            return 1;
        }
#else
        fprintf(stderr, "[host] built without embedded installer (reconfigure with -DAC_EMBED_INSTALLER=ON)\n");
        return 1;
#endif
    }

    Host_CardImportMcds();

    if (g_shot_dir) {
        SDL_CreateDirectory(g_shot_dir);
    }

    nfiles = -1;
    if (disc_image_cli) {
        nfiles = Host_PakOpenImage(disc_image_cli);
        if (nfiles <= 0) {
            fprintf(stderr, "[host] failed to open disc image %s\n", disc_image_cli);
            return 1;
        }
        direct_disc_mode = 1;
        disc_source = disc_image_cli;
    } else if (assets_explicit) {
        nfiles = Host_PakOpenDir(assets_dir);
        disc_source = assets_dir;
    } else {
        nfiles = Host_PakOpenDir(assets_dir);
        if (nfiles > 0) {
            disc_source = assets_dir;
        } else if (cfg->disc_image[0]) {
            nfiles = Host_PakOpenImage(cfg->disc_image);
            if (nfiles > 0) {
                direct_disc_mode = 1;
                disc_source = cfg->disc_image;
            } else {
                fprintf(stderr, "[host] saved disc_image unavailable (%s); opening setup\n", cfg->disc_image);
            }
        }
    }

#ifdef AC_HAVE_INSTALLER
    if (nfiles <= 0 && !g_no_window && !assets_explicit) {
#ifdef __ANDROID__
        int android_preset = AC_INSTALLER_PRESET_MODERN;
        int arc;
        chosen_path[0] = '\0';
        arc = Host_AndroidPickDisc(exe_assets, chosen_path, sizeof(chosen_path), &android_preset);
        if (arc == 1 && chosen_path[0]) {
            Host_ConfigApplyPreset(cfg,
                android_preset == 2 ? AC_INSTALLER_PRESET_ORIGINAL : AC_INSTALLER_PRESET_MODERN);
            nfiles = Host_PakOpenImage(chosen_path);
            if (nfiles > 0) {
                snprintf(cfg->disc_image, sizeof(cfg->disc_image), "%s", chosen_path);
                direct_disc_mode = 1;
                disc_source = cfg->disc_image;
                Host_ConfigSave();
            } else {
                nfiles = Host_PakOpenDir(chosen_path);
                if (nfiles > 0) {
                    assets_dir = chosen_path;
                    cfg->disc_image[0] = '\0';
                    direct_disc_mode = 0;
                    disc_source = assets_dir;
                    Host_ConfigSave();
                } else {
                    Host_Log("[host] failed to open picked disc/directory: %s\n", chosen_path);
                    return 1;
                }
            }
        } else if (arc == 0) {
            return 0;
        } else {
            return 1;
        }
#else
        AcInstallerOptions inst_opts;
        int irc;
        inst_opts.preset = AC_INSTALLER_PRESET_MODERN;
        inst_opts.portable = Host_IsPortable() ? 1 : 0;
        inst_opts.apply_options = 0;
        inst_opts.game_id = AC_GAME_ID;
        inst_opts.exe_dir = exe_dir;
        inst_opts.data_dir = Host_DataDir();
        chosen_path[0] = '\0';
        irc = ac_installer_run_gui(exe_assets, 1, chosen_path, sizeof(chosen_path), &inst_opts);
        if (irc == AC_INSTALLER_LAUNCH_DIR) {
            if (chosen_path[0]) {
                assets_dir = chosen_path;
            }
            apply_installer_options(cfg, &inst_opts, 1, 1, chosen_path);
            nfiles = Host_PakOpenDir(assets_dir);
            direct_disc_mode = 0;
            disc_source = assets_dir;
        } else if (irc == AC_INSTALLER_LAUNCH_DISC && chosen_path[0]) {
            apply_installer_options(cfg, &inst_opts, 1, 0, chosen_path);
            nfiles = Host_PakOpenImage(cfg->disc_image);
            direct_disc_mode = 1;
            disc_source = cfg->disc_image;
        } else if (irc == AC_INSTALLER_CANCELLED) {
            if (inst_opts.apply_options) {
                apply_installer_options(cfg, &inst_opts, 0, 0, NULL);
            }
            return 0;
        } else {
            return 1;
        }
#endif
    }
#endif
    if (nfiles <= 0) {
        fprintf(stderr, "[host] failed to open extracted disc at %s (run without --no-window for first-time setup, or pass --install <disc> / --disc <image>)\n", assets_dir);
        host_log_close();
        return 1;
    }
    snprintf(g_assets_dir, sizeof(g_assets_dir), "%s", assets_dir);
    if (direct_disc_mode && disc_source) {
        snprintf(g_base_disc_path, sizeof(g_base_disc_path), "%s", disc_source);
    } else if (cfg->disc_image[0]) {
        snprintf(g_base_disc_path, sizeof(g_base_disc_path), "%s", cfg->disc_image);
    } else {
        g_base_disc_path[0] = '\0';
    }
    if (!g_locale_rescan_mu) {
        g_locale_rescan_mu = SDL_CreateMutex();
    }
    Host_LocaleScan(assets_dir, exe_dir, Host_DataDir());
    host_apply_locale_overlays();
    Host_ModSetApplyCallback(host_mod_apply_cb);
    Host_ModInit(AC_GAME_ID, AC_PORT_VERSION, exe_dir, Host_DataDir(), mods_dir_cli, no_mods);
    Host_ModApply();
    if (!g_no_window && Host_ConfigNeedsWrite()) {
        Host_ConfigSave();
    }
    Host_Log("[host] opened %s%s (%d files, %d locale(s), %d mod(s)%s%s)\n",
             direct_disc_mode ? "disc image " : "",
             disc_source ? disc_source : assets_dir,
             nfiles,
             Host_LocaleCount(),
             Host_ModCount(),
             Host_ModHasGameplayMods() ? ", gameplay mods active" : "",
             Host_PakHasVoicePack() ? ", voice pack ready" : "");

    if (dump_fmvs) {
        int dumped = 0, skipped = 0;
        char out_dir[1024];
        int rc;
        out_dir[0] = '\0';
        rc = Host_CutsceneDumpAll(dump_fmvs_raw, &dumped, &skipped, out_dir, sizeof(out_dir));
        printf("[host] FMV dump %s: %d dumped, %d skipped -> %s\n",
               rc == 0 ? "done" : "failed", dumped, skipped, out_dir[0] ? out_dir : "(none)");
        host_log_close();
        return rc == 0 ? 0 : 1;
    }

    if (load_boot_exe() != 0) {
        host_log_close();
        return 1;
    }

    if (g_no_window) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, g_renderer_cli == 2 ? "offscreen" : "dummy");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
            host_log_close();
            return 1;
        }
        if (g_renderer_cli == 2) {
            g_gpu_dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL, false, NULL);
            if (g_gpu_dev && !PsxHw_Init(g_gpu_dev)) {
                SDL_DestroyGPUDevice(g_gpu_dev);
                g_gpu_dev = NULL;
            } else if (g_gpu_dev) {
                PsxFilter_Init(g_gpu_dev);
            }
            if (!g_gpu_dev) {
                Host_Log("[host] GPU renderer unavailable (%s), software HD output\n", SDL_GetError());
            }
        }
    } else {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
#ifdef __ANDROID__
        SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
        SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
#endif
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK)) {
            fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
            host_log_close();
            return 1;
        }
    }
    Host_AudioOpen(g_no_window);
    if (!g_no_window) {
#ifdef __ANDROID__
        SDL_WindowFlags win_flags = SDL_WINDOW_FULLSCREEN | SDL_WINDOW_RESIZABLE |
                                    (g_renderer_cli != 1 ? SDL_WINDOW_VULKAN : 0);
        g_window = SDL_CreateWindow("Armored Core PC", 960, 720, win_flags);
#else
        g_window = SDL_CreateWindow("Armored Core PC", 960, 720, SDL_WINDOW_RESIZABLE);
#endif
        if (g_window) {
            if (g_renderer_cli != 1) {
                g_gpu_dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL, false, NULL);
                if (!g_gpu_dev) {
                    Host_Log("[host] GPU renderer unavailable (%s), software HD output\n", SDL_GetError());
                } else if (!PsxHw_Init(g_gpu_dev)) {
                    SDL_DestroyGPUDevice(g_gpu_dev);
                    g_gpu_dev = NULL;
                } else {
                    PsxFilter_Init(g_gpu_dev);
                    g_renderer = SDL_CreateGPURenderer(g_gpu_dev, g_window);
                    if (!g_renderer) {
                        Host_Log("[host] SDL_CreateGPURenderer failed (%s), falling back to software\n", SDL_GetError());
                        PsxFilter_Shutdown();
                        PsxHw_Shutdown();
                        SDL_DestroyGPUDevice(g_gpu_dev);
                        g_gpu_dev = NULL;
                    }
                }
            }
            if (!g_renderer) {
#ifdef __ANDROID__
                if (g_renderer_cli != 1) {
                    SDL_DestroyWindow(g_window);
                    g_window = SDL_CreateWindow("Armored Core PC", 960, 720,
                                                SDL_WINDOW_FULLSCREEN | SDL_WINDOW_RESIZABLE);
                }
#endif
                if (g_window) {
                    g_renderer = SDL_CreateRenderer(g_window, NULL);
                }
            }
#ifdef __ANDROID__
            SDL_AddEventWatch(android_lifecycle_watch, NULL);
#endif
            Host_Log("[host] renderer: %s (gpu=%s, disp_hz=%.2f)\n",
                     g_renderer && SDL_GetRendererName(g_renderer) ? SDL_GetRendererName(g_renderer) : "none",
                     g_gpu_dev && SDL_GetGPUDeviceDriver(g_gpu_dev) ? SDL_GetGPUDeviceDriver(g_gpu_dev) : "software",
                     host_display_hz());
        }
        Host_InputInit(split_pads);
    }
    snprintf(g_startup_disc_source, sizeof(g_startup_disc_source), "%s", disc_source ? disc_source : "");
    g_startup_direct_disc = direct_disc_mode;
    g_startup_nfiles = nfiles;
    g_startup_ready = 1;
    if (g_log_fp) {
        host_log_startup_info(disc_source, direct_disc_mode, nfiles);
        g_startup_logged = 1;
    }

    PsxHd_SetThreads(0);
    Psyq_CdSetBypass(g_fast ? 1 : 0);
    Host_ConfigApply();
    Host_TouchSyncOverlay(Host_OverlayIsOpen(), Host_TextInputIsActive());
    Host_AchLoad();
    Host_MusicInit();

    g_clock_t0 = SDL_GetTicksNS();
    Host_EmblemInit();
    g_soft_reset_jmp_valid = 1;
    if (setjmp(g_soft_reset_jmp) != 0) {
        Host_Log("[host] soft reset (vblanks=%llu)\n", g_vblank_count);
        VSyncCallback(NULL);
        SsEnd();
        Host_MusicOnXaStop();
        Host_MusicOnNestStop();
        Host_AudioClear();
        Psyq_CdReset();
        Psyq_ApiReset();
        Pgxp_SetNoZbuf(0);
        Host_SaveClearActiveRun();
        Host_AchClearSlot();
        Host_EmblemReset();
        Ac1_ResetFdat201State();
        Ac1_ResetFdat202State();
        Ac1_ResetFdat203State();
        Ac1_ResetFdat204State();
        AcPacer_Invalidate(&g_pacer);
        Host_ResetVBlankClock();
        if (load_boot_exe() != 0) {
            Host_Quit("soft reset boot reload failed");
        }
        g_soft_reset_skip_startup = 1;
    }
    Host_Log("[host] entering Armored Core main (func_80011F28)...\n");
    func_80011F28();
    g_soft_reset_jmp_valid = 0;
    Host_Quit("main returned");
    return 0;
}
