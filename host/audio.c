#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "backend/psxspu.h"
#include "host/audio.h"
#include "host/host.h"
#include "host/music.h"
#include "psyq/psyq_vblank.h"

#define AUDIO_RATE              44100
#define FRAME_BYTES             4 /* s16 stereo */
#define AUDIO_VBLANK_FRAMES     (AUDIO_RATE * 1001 / 60000 + 1)
#define AUDIO_MIN_TARGET_FRAMES (6 * AUDIO_VBLANK_FRAMES)
#define AUDIO_MAX_TARGET_FRAMES (12 * AUDIO_VBLANK_FRAMES)

static SDL_AudioStream *g_stream;
static int16_t g_mixbuf[1024 * 2];
static FILE *g_wav;
static uint32_t g_wav_bytes;
static int g_wav_checked;
static int g_master_vol = 100;
static int g_chime_pos = -1;
static int g_target_frames = AUDIO_MIN_TARGET_FRAMES;
static int g_expect_empty = 1;
static int g_paused;
static uint32_t g_underrun_count;
static const int k_chime_len = (AUDIO_RATE * 24) / 100; /* 240 ms */

int Host_AudioCalcTargetFrames(int dev_freq, int dev_sample_frames) {
    int target = AUDIO_MIN_TARGET_FRAMES;
    if (dev_freq > 0 && dev_sample_frames > 0) {
        int64_t dev_44k = ((int64_t)dev_sample_frames * AUDIO_RATE + dev_freq - 1) / dev_freq;
        int64_t need = dev_44k * 2 + 2 * AUDIO_VBLANK_FRAMES;
        if (need > target) {
            target = (int)need;
        }
    }
    if (target < AUDIO_MIN_TARGET_FRAMES) {
        target = AUDIO_MIN_TARGET_FRAMES;
    }
    if (target > AUDIO_MAX_TARGET_FRAMES) {
        target = AUDIO_MAX_TARGET_FRAMES;
    }
    return target;
}

void Host_AudioSetMasterVolume(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    g_master_vol = pct;
}

void Host_AudioPlayChime(void) {
    g_chime_pos = 0;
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

static void render_spu_clocked(int16_t *out, int frames) {
    int done = 0;
    while (done < frames) {
        int to_tick = Snd_SamplesUntilSeqTick();
        int chunk = frames - done;
        if (chunk > to_tick) {
            chunk = to_tick;
        }
        PsxSpu_Render(out + done * 2, chunk);
        Snd_StepSamples(chunk);
        done += chunk;
    }
}

static void render(int frames) {
    render_spu_clocked(g_mixbuf, frames);
    Host_MusicMix(g_mixbuf, frames);
    if (g_chime_pos >= 0) {
        int i;
        for (i = 0; i < frames && g_chime_pos < k_chime_len; i++, g_chime_pos++) {
            int split = (AUDIO_RATE * 9) / 100;
            double freq = (g_chime_pos < split) ? 880.0 : 1320.0;
            int local = (g_chime_pos < split) ? g_chime_pos : (g_chime_pos - split);
            int seg_len = (g_chime_pos < split) ? split : (k_chime_len - split);
            double env = (local < 220) ? ((double)local / 220.0) : (1.0 - (double)(local - 220) / (double)(seg_len - 220));
            int32_t s = (int32_t)(sin(2.0 * 3.141592653589793 * freq * (double)g_chime_pos / (double)AUDIO_RATE) * 4200.0 * env);
            s = (s * g_master_vol) / 100;
            int32_t l = (int32_t)g_mixbuf[i * 2 + 0] + s;
            int32_t r = (int32_t)g_mixbuf[i * 2 + 1] + s;
            if (l > 32767) l = 32767;
            if (l < -32768) l = -32768;
            if (r > 32767) r = 32767;
            if (r < -32768) r = -32768;
            g_mixbuf[i * 2 + 0] = (int16_t)l;
            g_mixbuf[i * 2 + 1] = (int16_t)r;
        }
        if (g_chime_pos >= k_chime_len) {
            g_chime_pos = -1;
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
    SDL_AudioSpec dev_spec;
    SDL_AudioDeviceID dev_id;
    int dev_frames = 0;
    bool fmt_ok;

    if (no_window) {
        return;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        Host_Log("[audio] no audio: %s\n", SDL_GetError());
        return;
    }
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = AUDIO_RATE;
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!g_stream) {
        Host_Log("[audio] no audio device: %s\n", SDL_GetError());
        return;
    }
    dev_id = SDL_GetAudioStreamDevice(g_stream);
    SDL_zero(dev_spec);
    fmt_ok = SDL_GetAudioDeviceFormat(dev_id, &dev_spec, &dev_frames);
    g_target_frames = Host_AudioCalcTargetFrames(fmt_ok ? dev_spec.freq : 0, fmt_ok ? dev_frames : 0);
    g_expect_empty = 1;
    g_paused = 0;
    g_underrun_count = 0;
    Host_AudioFeed();
    SDL_ResumeAudioStreamDevice(g_stream);
    Host_Log("[audio] driver %s, device \"%s\", 44100 Hz stereo s16 (device=%dHz/%dfr, target=%dfr ~%dms)\n",
             SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "unknown",
             SDL_GetAudioDeviceName(dev_id) ? SDL_GetAudioDeviceName(dev_id) : "default",
             fmt_ok ? dev_spec.freq : 0,
             fmt_ok ? dev_frames : 0,
             g_target_frames,
             (g_target_frames * 1000) / AUDIO_RATE);
}

void Host_AudioFeed(void) {
    int queued, target_bytes;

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
    if (g_stream && g_paused) {
        return;
    }
    queued = SDL_GetAudioStreamQueued(g_stream);
    if (queued == 0) {
        if (g_expect_empty) {
            g_expect_empty = 0;
        } else {
            g_underrun_count++;
            if (g_target_frames < AUDIO_MAX_TARGET_FRAMES) {
                g_target_frames += AUDIO_VBLANK_FRAMES;
                if (g_target_frames > AUDIO_MAX_TARGET_FRAMES) {
                    g_target_frames = AUDIO_MAX_TARGET_FRAMES;
                }
            }
            if (g_underrun_count <= 8u || (g_underrun_count & (g_underrun_count - 1u)) == 0u) {
                Host_Log("[audio] underrun #%u, raised target to %dfr (~%dms)\n",
                         g_underrun_count, g_target_frames, (g_target_frames * 1000) / AUDIO_RATE);
            }
        }
    } else if (queued > 0) {
        g_expect_empty = 0;
    }
    target_bytes = g_target_frames * FRAME_BYTES;
    while (queued >= 0 && queued < target_bytes) {
        int n = target_bytes - queued;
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

void Host_AudioTopUp(void) {
    if (g_stream) {
        Host_AudioFeed();
    }
}

int Host_AudioIsOpen(void) {
    return g_stream != NULL ? 1 : 0;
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
    g_target_frames = AUDIO_MIN_TARGET_FRAMES;
    g_expect_empty = 1;
    g_paused = 0;
    g_underrun_count = 0;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void Host_AudioClear(void) {
    if (g_stream) {
        SDL_ClearAudioStream(g_stream);
        g_expect_empty = 1;
    }
}

void Host_AudioSetPaused(int paused) {
    if (paused) {
        g_paused = 1;
        if (g_stream) {
            SDL_PauseAudioStreamDevice(g_stream);
        }
    } else {
        g_paused = 0;
        if (g_stream) {
            g_expect_empty = 1;
            Host_AudioFeed();
            SDL_ResumeAudioStreamDevice(g_stream);
        }
    }
}

void Host_AudioPushPcm(const int16_t *stereo, int frames) {
    int offset = 0;
    if (!g_stream || !stereo || frames <= 0) {
        return;
    }
    while (offset < frames) {
        int chunk = frames - offset;
        int vol = g_master_vol;
        if (chunk > 1024) {
            chunk = 1024;
        }
        if (vol < 100) {
            int i;
            int samples = chunk * 2;
            const int16_t *src = stereo + (size_t)offset * 2u;
            for (i = 0; i < samples; i++) {
                g_mixbuf[i] = (int16_t)(((int)src[i] * vol) / 100);
            }
            SDL_PutAudioStreamData(g_stream, g_mixbuf, chunk * FRAME_BYTES);
        } else {
            SDL_PutAudioStreamData(g_stream, stereo + (size_t)offset * 2u, chunk * FRAME_BYTES);
        }
        offset += chunk;
    }
}
