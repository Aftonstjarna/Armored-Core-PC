#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "backend/psxspu.h"
#include "host/audio.h"

#define AUDIO_RATE  44100
#define FRAME_BYTES 4 /* s16 stereo */
#define QUEUE_BYTES (4 * (AUDIO_RATE * 1001 / 60000 + 1) * FRAME_BYTES)

static SDL_AudioStream *g_stream;
static int16_t g_mixbuf[1024 * 2];
static FILE *g_wav;
static uint32_t g_wav_bytes;
static int g_wav_checked;
static int g_master_vol = 100;

void Host_AudioSetMasterVolume(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    g_master_vol = pct;
}

static void wav_header(void) {
    uint32_t h[11];
    h[0] = 0x46464952u; /* RIFF */
    h[1] = 36u + g_wav_bytes;
    h[2] = 0x45564157u; /* WAVE */
    h[3] = 0x20746D66u; /* fmt  */
    h[4] = 16u;
    h[5] = 0x00020001u; /* PCM, 2 channels */
    h[6] = AUDIO_RATE;
    h[7] = AUDIO_RATE * FRAME_BYTES;
    h[8] = 0x00100004u; /* block align 4, 16-bit */
    h[9] = 0x61746164u; /* data */
    h[10] = g_wav_bytes;
    fseek(g_wav, 0, SEEK_SET);
    fwrite(h, 4, 11, g_wav);
    fseek(g_wav, 0, SEEK_END);
}

static void render(int frames) {
    PsxSpu_Render(g_mixbuf, frames);
    if (g_master_vol < 100) {
        int i, count = frames * 2;
        int vol = g_master_vol;
        for (i = 0; i < count; i++) {
            g_mixbuf[i] = (int16_t)(((int)g_mixbuf[i] * vol) / 100);
        }
    }
    if (!g_wav_checked) {
        const char *path = getenv("AC_WAV");
        g_wav_checked = 1;
        if (path && path[0] && (g_wav = fopen(path, "wb")) != NULL) {
            wav_header();
            printf("[audio] writing %s\n", path);
            fflush(stdout);
        }
    }
    if (g_wav) {
        fwrite(g_mixbuf, FRAME_BYTES, (size_t)frames, g_wav);
        g_wav_bytes += (uint32_t)(frames * FRAME_BYTES);
    }
}

void Host_AudioOpen(int no_window) {
    SDL_AudioSpec spec;

    if (no_window) {
        return;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        printf("[audio] no audio: %s\n", SDL_GetError());
        fflush(stdout);
        return;
    }
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = AUDIO_RATE;
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!g_stream) {
        printf("[audio] no audio device: %s\n", SDL_GetError());
        fflush(stdout);
        return;
    }
    Host_AudioFeed();
    SDL_ResumeAudioStreamDevice(g_stream);
    printf("[audio] driver %s, device \"%s\", 44100 Hz stereo s16\n",
           SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "unknown",
           SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(g_stream))
               ? SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(g_stream))
               : "default");
    fflush(stdout);
}

void Host_AudioFeed(void) {
    int queued;

    if (!g_stream) {
        /* Headless / no audio device: keep SPU/XA advancing at ~59.94 Hz (735.735 frames/vblank). */
        static int frac;
        int n = 735;
        frac += 735;
        if (frac >= 1000) {
            frac -= 1000;
            n++;
        }
        render(n);
        return;
    }
    queued = SDL_GetAudioStreamQueued(g_stream);
    while (queued >= 0 && queued < QUEUE_BYTES) {
        int n = QUEUE_BYTES - queued;
        if (n > (int)sizeof(g_mixbuf)) {
            n = (int)sizeof(g_mixbuf);
        }
        n &= ~(FRAME_BYTES - 1);
        if (n <= 0) {
            break;
        }
        render(n / FRAME_BYTES);
        SDL_PutAudioStreamData(g_stream, g_mixbuf, n);
        queued += n;
    }
}

void Host_AudioClose(void) {
    if (g_wav) {
        wav_header();
        fclose(g_wav);
        g_wav = NULL;
    }
    if (g_stream) {
        SDL_DestroyAudioStream(g_stream);
        g_stream = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
