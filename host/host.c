#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "backend/psxgpu.h"
#include "host/host.h"
#include "psyq/ps1mem.h"
#include "psyq/psyq_vblank.h"

/* AC1 game entry point. */
extern void func_80011F28(void);

/* Dummy MMIO backing buffers for PS1 SIO and interrupt controller registers (kept in low BSS < 2 GB). */
static uint8_t g_sio_mmio[16];
static uint32_t g_sio_word_mmio;
static uint32_t g_irq_mmio[2];

#define MAX_SHOTS 32
#define VBLANK_PERIOD_NS 16683333ULL /* ~59.94 Hz */

static int g_no_window;
static int g_fast;
static unsigned long long g_max_vblanks;
static unsigned long long g_vblank_count;
static Uint64 g_clock_t0;
static const char *g_shot_dir;
static unsigned long long g_shot_at[MAX_SHOTS];
static int g_shot_count;

static SDL_Window *g_window;
static SDL_Renderer *g_renderer;
static SDL_Texture *g_texture;
static int g_tex_w, g_tex_h;
static uint32_t g_frame_buf[640 * 480];
static unsigned short g_pad0_buttons;

void Host_Quit(const char *why) {
    printf("[host] quitting: %s (vblanks=%llu)\n", why ? why : "exit", g_vblank_count);
    fflush(stdout);
    Host_PakClose();
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
    }
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
    }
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
    return g_no_window ? 0 : 1;
}

int Host_PadConnected(int port) {
    return port == 0 ? 1 : 0;
}

unsigned short Host_PadButtons(int port) {
    return port == 0 ? g_pad0_buttons : 0;
}

int Host_CardLoad(int port, unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 0;
}

int Host_CardStore(int port, const unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 1;
}

static void pump_events(void) {
    SDL_Event ev;
    unsigned short btns = 0;
    const bool *keys;

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            Host_Quit("window closed");
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE) {
            Host_Quit("escape pressed");
        }
    }
    if (!g_no_window) {
        keys = SDL_GetKeyboardState(NULL);
        if (keys) {
            /* PS1 digital pad bit order (active high here; libapi/libpad invert). */
            if (keys[SDL_SCANCODE_RETURN]) btns |= (1u << 3);  /* Start */
            if (keys[SDL_SCANCODE_SPACE])  btns |= (1u << 0);  /* Select */
            if (keys[SDL_SCANCODE_UP])     btns |= (1u << 4);
            if (keys[SDL_SCANCODE_RIGHT])  btns |= (1u << 5);
            if (keys[SDL_SCANCODE_DOWN])   btns |= (1u << 6);
            if (keys[SDL_SCANCODE_LEFT])   btns |= (1u << 7);
            if (keys[SDL_SCANCODE_Z])      btns |= (1u << 14); /* Cross */
            if (keys[SDL_SCANCODE_X])      btns |= (1u << 13); /* Circle */
            if (keys[SDL_SCANCODE_A])      btns |= (1u << 15); /* Square */
            if (keys[SDL_SCANCODE_S])      btns |= (1u << 12); /* Triangle */
        }
        g_pad0_buttons = btns;
    }
}

static void present_frame(void) {
    int w = 0, h = 0;
    if (g_no_window || !g_renderer) {
        return;
    }
    if (PsxGpu_ReadDisplay(g_frame_buf, &w, &h) && w > 0 && h > 0) {
        if (!g_texture || g_tex_w != w || g_tex_h != h) {
            if (g_texture) {
                SDL_DestroyTexture(g_texture);
            }
            g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
            g_tex_w = w;
            g_tex_h = h;
        }
        if (g_texture) {
            SDL_UpdateTexture(g_texture, NULL, g_frame_buf, w * 4);
            SDL_RenderClear(g_renderer);
            SDL_RenderTexture(g_renderer, g_texture, NULL, NULL);
            SDL_RenderPresent(g_renderer);
        }
    } else {
        SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
        SDL_RenderClear(g_renderer);
        SDL_RenderPresent(g_renderer);
    }
}

void Host_VBlank(void) {
    int i;
    if (!g_fast) {
        Uint64 target = g_clock_t0 + (g_vblank_count + 1ULL) * VBLANK_PERIOD_NS;
        Uint64 now = SDL_GetTicksNS();
        if (target > now) {
            SDL_DelayNS(target - now);
        }
    }
    g_vblank_count++;
    Psyq_VBlank();
    pump_events();
    present_frame();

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

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int load_boot_exe(const char *assets_dir) {
    static const char *const candidates[] = { "SLUS_013.23", "SCUS_941.82" };
    char path[1200];
    FILE *fp = NULL;
    size_t i;
    long file_size;
    uint8_t *buf;
    uint32_t taddr, tsize;
    uint32_t *ram_words;
    uint32_t off;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        snprintf(path, sizeof(path), "%s/disc/%s", assets_dir, candidates[i]);
        fp = fopen(path, "rb");
        if (fp) {
            break;
        }
    }
    if (!fp) {
        fprintf(stderr, "[host] could not find SCUS_941.82 or SLUS_013.23 in %s/disc/\n", assets_dir);
        return -1;
    }
    fseek(fp, 0, SEEK_END);
    file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (file_size < 0x800) {
        fclose(fp);
        return -1;
    }
    buf = (uint8_t *)malloc((size_t)file_size);
    if (!buf || fread(buf, 1, (size_t)file_size, fp) != (size_t)file_size) {
        free(buf);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (memcmp(buf, "PS-X EXE", 8) != 0) {
        fprintf(stderr, "[host] %s is not a PS-X EXE\n", path);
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

    /* Ensure the low-window assumption holds so 32-bit pointer relocations inside Ps1_Ram stay exact. */
    if ((uintptr_t)Ps1_Ram >= 0x80000000ULL || (uintptr_t)g_sio_mmio >= 0x80000000ULL ||
        (uintptr_t)&g_sio_word_mmio >= 0x80000000ULL || (uintptr_t)g_irq_mmio >= 0x80000000ULL) {
        fprintf(stderr, "[host] FATAL: Ps1_Ram=%p or MMIO dummy is above 2 GB\n", (void *)Ps1_Ram);
        return -1;
    }

    /* Relocate known PS1 RAM pointer words inside main's .rodata / .sdata.
     * D_800112C8 holds the overlay load address (0x8004ADA0), and D_80039BD4/BD8/BEC point to MMIO. */
    ram_words = (uint32_t *)Ps1_Ram;
    off = (0x800112C8u & 0x1FFFFFu) / 4u;
    ram_words[off] = (uint32_t)(uintptr_t)PS1_RAM(ram_words[off]);
    ram_words[(0x80039BD4u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_sio_mmio;
    ram_words[(0x80039BD8u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)&g_sio_word_mmio;
    ram_words[(0x80039BECu & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_irq_mmio;

    printf("[host] loaded %s -> Ps1_Ram+0x%X (size=0x%X, Ps1_Ram=%p)\n",
           path, taddr & 0x1FFFFFu, tsize, (void *)Ps1_Ram);
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv) {
    const char *assets_dir = "assets/ac1";
    int i, nfiles;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            assets_dir = argv[++i];
        } else if (strcmp(argv[i], "--no-window") == 0) {
            g_no_window = 1;
        } else if (strcmp(argv[i], "--fast") == 0) {
            g_fast = 1;
        } else if (strcmp(argv[i], "--vblanks") == 0 && i + 1 < argc) {
            g_max_vblanks = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--shot-dir") == 0 && i + 1 < argc) {
            g_shot_dir = argv[++i];
        } else if (strcmp(argv[i], "--shot-at") == 0 && i + 1 < argc && g_shot_count < MAX_SHOTS) {
            g_shot_at[g_shot_count++] = strtoull(argv[++i], NULL, 10);
        } else {
            fprintf(stderr, "Usage: %s [--assets DIR] [--no-window] [--fast] [--vblanks N] [--shot-dir DIR] [--shot-at N]\n", argv[0]);
            return 1;
        }
    }

    if (g_shot_dir) {
        mkdir(g_shot_dir, 0755);
    }

    nfiles = Host_PakOpenDir(assets_dir);
    if (nfiles <= 0) {
        fprintf(stderr, "[host] failed to open extracted disc at %s (run tools/extract_rom.py first)\n", assets_dir);
        return 1;
    }
    printf("[host] opened %s (%d files)\n", assets_dir, nfiles);

    if (load_boot_exe(assets_dir) != 0) {
        return 1;
    }

    if (g_no_window) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    if (!g_no_window) {
        g_window = SDL_CreateWindow("Armored Core PC", 960, 720, SDL_WINDOW_RESIZABLE);
        if (g_window) {
            g_renderer = SDL_CreateRenderer(g_window, NULL);
        }
    }

    g_clock_t0 = SDL_GetTicksNS();
    printf("[host] entering Armored Core main (func_80011F28)...\n");
    fflush(stdout);
    func_80011F28();
    Host_Quit("main returned");
    return 0;
}
