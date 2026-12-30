#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#define test_getpid _getpid
#else
#include <unistd.h>
#define test_getpid getpid
#endif

#include "backend/psxspu.h"
#include "host/audio.h"
#include "host/config.h"
#include "host/music.h"
#include "psyq/libsnd.h"

extern void Snd_HwVBlank(void);
extern int Snd_SamplesUntilSeqTick(void);
extern void Snd_StepSamples(int frames);

static AcConfig g_test_cfg = { .music_volume = 100 };

AcConfig *Host_Config(void) { return &g_test_cfg; }
const char *Host_CardGetDir(void) { return ""; }
const char *Host_ExeDir(void) { return ""; }
int Host_IsPortable(void) { return 0; }
void Host_Log(const char *fmt, ...) { (void)fmt; }

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static void wr_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void wr_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int peak_abs(const int16_t *buf, int frames) {
    int i, peak = 0;
    for (i = 0; i < frames * 2; i++) {
        int a = buf[i] < 0 ? -(int)buf[i] : (int)buf[i];
        if (a > peak) peak = a;
    }
    return peak;
}

static void build_test_vab(uint8_t *hdr, uint8_t *body) {
    uint8_t *prog0;
    uint8_t *tone0;
    uint8_t *sz_tbl;
    int i;

    memset(hdr, 0, 0x820 + 16 * 32 + 512);
    memcpy(hdr, "pBAV", 4);
    wr_le32(hdr + 4, 7u); /* v7 => vag_mul = 8 */
    wr_le16(hdr + 18, 1); /* ps = 1 prog */
    wr_le16(hdr + 20, 1); /* ts = 1 tone */
    wr_le16(hdr + 22, 1); /* vs = 1 vag */
    hdr[24] = 127;        /* mvol */
    hdr[25] = 64;         /* mpan */

    prog0 = hdr + 0x20;
    prog0[0] = 1;   /* tones */
    prog0[1] = 127; /* mvol */
    prog0[4] = 64;  /* mpan */

    tone0 = hdr + 0x820;
    tone0[2] = 127; /* vol */
    tone0[3] = 64;  /* pan (center) */
    tone0[4] = 60;  /* center note */
    tone0[5] = 0;   /* shift */
    tone0[6] = 0;   /* min_note */
    tone0[7] = 127; /* max_note */
    wr_le16(tone0 + 16, 0x00FFu); /* fast attack, max sustain level */
    wr_le16(tone0 + 18, 0x1FC0u); /* flat sustain */
    wr_le16(tone0 + 20, 0);       /* prog */
    wr_le16(tone0 + 22, 1);       /* vag index 1 */

    sz_tbl = hdr + 0x820 + 16 * 32;
    wr_le16(sz_tbl + 2, 2); /* 2 * 8 = 16 bytes (1 ADPCM block) */

    /* One looping ADPCM block with constant positive samples. */
    memset(body, 0, 16);
    body[0] = 0x00; /* shift = 0, filter = 0 */
    body[1] = 0x07; /* loop start | loop repeat | loop end */
    for (i = 2; i < 16; i++) {
        body[i] = 0x77;
    }
}

static void test_master_vol_spu_and_music(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[16];
    int16_t buf[512 * 2];
    short vabid;
    int p0, p63, p126;
    int g0, g63, g126;

    PsxSpu_Reset();
    SsInit();
    Host_Config()->music_volume = 100;
    Host_MusicSetGameBgmVol(126);

    build_test_vab(vab_hdr, vab_body);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "SsVabOpenHead succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "SsVabTransBody succeeded");

    SsUtKeyOn(vabid, 0, 0, 60, 0, 127, 127);

    SsSetMVol(126, 126);
    PsxSpu_Render(buf, 512);
    p126 = peak_abs(buf, 512);
    g126 = Host_MusicEffectiveGainQ12();

    SsSetMVol(63, 63);
    PsxSpu_Render(buf, 512);
    p63 = peak_abs(buf, 512);
    g63 = Host_MusicEffectiveGainQ12();

    SsSetMVol(0, 0);
    PsxSpu_Render(buf, 512);
    p0 = peak_abs(buf, 512);
    g0 = Host_MusicEffectiveGainQ12();

    printf("[audio_vol_test] MVol SPU peak: 0=%d 63=%d 126=%d\n", p0, p63, p126);
    printf("[audio_vol_test] MVol music gain Q12: 0=%d 63=%d 126=%d\n", g0, g63, g126);

    check(p126 > 0, "SPU peak at MVol 126 is non-zero");
    check(p0 == 0, "SPU peak at MVol 0 is zero");
    check(p63 > 0 && p63 < p126, "SPU peak at MVol 63 is between 0 and MVol 126");

    check(g0 == 0, "Music gain at MVol 0 is 0");
    check(g63 == 2048, "Music gain at MVol 63 is 2048");
    check(g126 == 4096, "Music gain at MVol 126 is 4096");

    SsVabClose(vabid);
    SsEnd();
}

static void test_bgm_vol_music(void) {
    int g0, g63, g126;

    Host_Config()->music_volume = 100;
    Host_MusicSetGameMasterVol(126);

    Host_MusicSetGameBgmVol(0);
    g0 = Host_MusicEffectiveGainQ12();
    Host_MusicSetGameBgmVol(63);
    g63 = Host_MusicEffectiveGainQ12();
    Host_MusicSetGameBgmVol(126);
    g126 = Host_MusicEffectiveGainQ12();

    printf("[audio_vol_test] BGM music gain Q12: 0=%d 63=%d 126=%d\n", g0, g63, g126);

    check(g0 == 0, "Music gain at BGM 0 is 0");
    check(g63 == 2048, "Music gain at BGM 63 is 2048");
    check(g126 == 4096, "Music gain at BGM 126 is 4096");

    Host_Config()->music_volume = 50;
    Host_MusicSetGameBgmVol(63);
    check(Host_MusicEffectiveGainQ12() == 2048, "Config music_volume does not double-scale BGM gain");
}

static void test_live_seq_vol_and_cc7(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[16];
    /* pQES header (15 bytes): magic, version(4), res(BE16=480), tempo(BE24=500000), num/den.
     * Body:
     *   0x00, 0x90, 0x3C, 0x7F  (delta 0: Note On ch0, note 60, vel 127)
     *   0x40, 0xB0, 0x07, 0x00  (delta 64: CC7 ch0 = 0)
     *   0x40, 0xB0, 0x07, 0x7F  (delta 64: CC7 ch0 = 127)
     *   0x40, 0xFF, 0x2F, 0x00  (delta 64: End of Track)
     */
    static const uint8_t seq_data[] = {
        'p', 'Q', 'E', 'S',
        0x00, 0x00, 0x00, 0x01,
        0x01, 0xE0,
        0x07, 0xA1, 0x20,
        0x04, 0x04,
        0x00, 0x90, 0x3C, 0x7F,
        0x40, 0xB0, 0x07, 0x00,
        0x40, 0xB0, 0x07, 0x7F,
        0x40, 0xFF, 0x2F, 0x00
    };
    short vabid, seq;
    uint16_t vl_init, vr_init, vl_mute, vr_mute, vl_rest, vr_rest;
    uint16_t vl_cc0, vr_cc0, vl_cc127, vr_cc127;
    int i;

    PsxSpu_Reset();
    SsInit();
    Host_Config()->custom_music = 0;

    build_test_vab(vab_hdr, vab_body);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "SEQ test SsVabOpenHead succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "SEQ test SsVabTransBody succeeded");

    seq = SsSeqOpen((u_long *)(uintptr_t)seq_data, vabid);
    check(seq >= 0, "SsSeqOpen succeeded");

    SsSeqSetVol(seq, 126, 126);
    SsSeqPlay(seq, 1, 1);

    /* One vblank triggers Note On at delta 0. */
    Snd_HwVBlank();
    vl_init = PsxSpu_Read16(0);
    vr_init = PsxSpu_Read16(2);
    check(vl_init > 0 && vr_init > 0, "Active SEQ voice volume is non-zero after Note On");

    /* Live slider mute and restore via SsSeqSetVol. */
    SsSeqSetVol(seq, 0, 0);
    vl_mute = PsxSpu_Read16(0);
    vr_mute = PsxSpu_Read16(2);
    check(vl_mute == 0 && vr_mute == 0, "SsSeqSetVol(0, 0) immediately zeroes live voice volume");

    SsSeqSetVol(seq, 126, 126);
    vl_rest = PsxSpu_Read16(0);
    vr_rest = PsxSpu_Read16(2);
    check(vl_rest == vl_init && vr_rest == vr_init,
          "SsSeqSetVol(126, 126) restores exact live voice volume");

    /* Advance past delta 64 to trigger CC7 = 0 (16 ticks/vblank at 480 res / 500ms tempo). */
    for (i = 0; i < 4; i++) {
        Snd_HwVBlank();
    }
    vl_cc0 = PsxSpu_Read16(0);
    vr_cc0 = PsxSpu_Read16(2);
    check(vl_cc0 == 0 && vr_cc0 == 0, "MIDI CC7 = 0 immediately zeroes live voice volume");

    /* Advance past next delta 64 to trigger CC7 = 127. */
    for (i = 0; i < 4; i++) {
        Snd_HwVBlank();
    }
    vl_cc127 = PsxSpu_Read16(0);
    vr_cc127 = PsxSpu_Read16(2);
    check(vl_cc127 == vl_init && vr_cc127 == vr_init,
          "MIDI CC7 = 127 restores exact live voice volume");

    printf("[audio_vol_test] Live SEQ voice L/R: init=%u/%u mute=%u/%u rest=%u/%u cc0=%u/%u cc127=%u/%u\n",
           vl_init, vr_init, vl_mute, vr_mute, vl_rest, vr_rest,
           vl_cc0, vr_cc0, vl_cc127, vr_cc127);

    SsSeqStop(seq);
    SsSeqClose(seq);
    SsVabClose(vabid);
    SsEnd();
}

static void test_seq_sample_clock_tempo(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[16];
    /* pQES header matching MENU_VAB.T: res=480 (0x01E0), tempo=476190 (0x07441E = 126.000 BPM).
     * Body:
     *   delta 0:   Note On ch0, note 60, vel 127
     *   delta 480 (VLQ 0x83 0x60): CC7 ch0 = 0 (1 quarter note = 0.47619 s = 21000 samples @ 44.1 kHz)
     *   delta 528 (VLQ 0x84 0x10): End of Track (total 1008 ticks = 1.000 s = 60 ticks @ 60 Hz)
     */
    static const uint8_t seq_data[] = {
        'p', 'Q', 'E', 'S',
        0x00, 0x00, 0x00, 0x01,
        0x01, 0xE0,
        0x07, 0x44, 0x1E,
        0x04, 0x02,
        0x00, 0x90, 0x3C, 0x7F,
        0x83, 0x60, 0xB0, 0x07, 0x00,
        0x84, 0x10, 0xFF, 0x2F, 0x00
    };
    static const int chunks[] = { 128, 512, 735, 1024 };
    short vabid, seq;
    int total = 0, ci = 0, cc0_at = -1;
    uint16_t vl_init, vr_init;

    PsxSpu_Reset();
    SsInit();
    Host_Config()->custom_music = 0;

    build_test_vab(vab_hdr, vab_body);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "Tempo test SsVabOpenHead succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "Tempo test SsVabTransBody succeeded");

    seq = SsSeqOpen((u_long *)(uintptr_t)seq_data, vabid);
    check(seq >= 0, "Tempo test SsSeqOpen succeeded");
    SsSeqSetVol(seq, 126, 126);
    SsSeqPlay(seq, 1, 1);

    /* First 735 samples trigger tick 1 (Note On at delta 0). */
    Snd_StepSamples(735);
    total = 735;
    vl_init = PsxSpu_Read16(0);
    vr_init = PsxSpu_Read16(2);
    check(vl_init > 0 && vr_init > 0, "Tempo test voice active after first 735-sample tick");

    while (total < 44100) {
        int step = chunks[ci++ & 3];
        if (total + step > 44100) {
            step = 44100 - total;
        }
        while (step > 0) {
            int to_tick = Snd_SamplesUntilSeqTick();
            int part = step < to_tick ? step : to_tick;
            Snd_StepSamples(part);
            total += part;
            step -= part;
            if (cc0_at < 0 && PsxSpu_Read16(0) == 0 && PsxSpu_Read16(2) == 0) {
                cc0_at = total;
            }
        }
    }

    printf("[audio_vol_test] Sample-clocked 126 BPM CC7=0 at sample %d / 44100 (expected ~21000)\n", cc0_at);
    check(cc0_at >= 20500 && cc0_at <= 21500,
          "126 BPM quarter-note event fires within [20500..21500] samples (1 tick of 21000)");
    check(Snd_SamplesUntilSeqTick() == 735,
          "44100 samples lands cleanly on exact 60-tick boundary");

    SsSeqStop(seq);
    SsSeqClose(seq);
    SsVabClose(vabid);
    SsEnd();
}

static void test_hq_spu_audio(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[16];
    int16_t buf_gauss[512 * 2];
    int16_t buf_cubic[512 * 2];
    short vabid;
    int i, diffs = 0, pg, pc;

    build_test_vab(vab_hdr, vab_body);
    /* Alternating ADPCM nibbles so pitch-shifted interpolation differs between Gaussian and cubic. */
    for (i = 2; i < 16; i++) {
        vab_body[i] = (i & 1) ? 0x99u : 0x66u;
    }

    PsxSpu_SetHqAudio(0);
    check(PsxSpu_GetHqAudio() == 0, "PsxSpu_GetHqAudio returns 0 after SetHqAudio(0)");
    PsxSpu_Reset();
    SsInit();
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "HQ SPU test SsVabOpenHead succeeded (gauss)");
    check(SsVabTransBody(vab_body, vabid) == vabid, "HQ SPU test SsVabTransBody succeeded (gauss)");
    SsSetMVol(126, 126);
    SsUtKeyOn(vabid, 0, 0, 65, 0, 127, 127);
    PsxSpu_Render(buf_gauss, 512);
    SsVabClose(vabid);
    SsEnd();

    PsxSpu_SetHqAudio(1);
    check(PsxSpu_GetHqAudio() == 1, "PsxSpu_GetHqAudio returns 1 after SetHqAudio(1)");
    PsxSpu_Reset();
    check(PsxSpu_GetHqAudio() == 1, "PsxSpu_GetHqAudio persists across PsxSpu_Reset");
    SsInit();
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "HQ SPU test SsVabOpenHead succeeded (cubic)");
    check(SsVabTransBody(vab_body, vabid) == vabid, "HQ SPU test SsVabTransBody succeeded (cubic)");
    SsSetMVol(126, 126);
    SsUtKeyOn(vabid, 0, 0, 65, 0, 127, 127);
    PsxSpu_Render(buf_cubic, 512);
    SsVabClose(vabid);
    SsEnd();

    pg = peak_abs(buf_gauss, 512);
    pc = peak_abs(buf_cubic, 512);
    for (i = 0; i < 512 * 2; i++) {
        if (buf_gauss[i] != buf_cubic[i]) {
            diffs++;
        }
    }
    printf("[audio_vol_test] HQ SPU gauss_peak=%d cubic_peak=%d diffs=%d\n", pg, pc, diffs);
    check(pg > 0 && pc > 0, "Both Gaussian and cubic SPU paths produce non-zero output");
    check(diffs > 0, "HQ cubic SPU output differs from retail Gaussian output");
    PsxSpu_SetHqAudio(0);
}

static void test_music_norm_gain(void) {
    static int16_t pcm[4096 * 2];
    int i, g_sil, g_quiet, g_loud, g_vquiet, g_vloud;

    memset(pcm, 0, sizeof(pcm));
    g_sil = Host_MusicComputeNormGainQ12(pcm, 4096);
    check(g_sil == 4096, "Norm gain for silence is unity (4096)");

    for (i = 0; i < 4096 * 2; i++) pcm[i] = 2000;
    g_quiet = Host_MusicComputeNormGainQ12(pcm, 4096);
    check(g_quiet > 4096 && g_quiet <= 10240, "Norm gain boosts quiet PCM");

    for (i = 0; i < 4096 * 2; i++) pcm[i] = 20000;
    g_loud = Host_MusicComputeNormGainQ12(pcm, 4096);
    check(g_loud < 4096 && g_loud >= 1024, "Norm gain attenuates loud PCM");

    for (i = 0; i < 4096 * 2; i++) pcm[i] = 100;
    g_vquiet = Host_MusicComputeNormGainQ12(pcm, 4096);
    check(g_vquiet == 10240, "Norm gain clamps boost at 10240 (2.5x)");

    for (i = 0; i < 4096 * 2; i++) pcm[i] = 32000;
    g_vloud = Host_MusicComputeNormGainQ12(pcm, 4096);
    check(g_vloud == 1024, "Norm gain clamps attenuation at 1024 (0.25x)");

    printf("[audio_vol_test] Norm Q12: sil=%d quiet=%d loud=%d vquiet=%d vloud=%d\n",
           g_sil, g_quiet, g_loud, g_vquiet, g_vloud);
}

static int write_test_wav(const char *path, size_t frames, int16_t head_val, size_t head_frames, int16_t body_val) {
    FILE *fp = fopen(path, "wb");
    uint8_t hdr[44];
    uint32_t data_bytes = (uint32_t)(frames * 4u);
    size_t i;
    if (!fp) return 0;

    memcpy(hdr + 0, "RIFF", 4);
    wr_le32(hdr + 4, 36u + data_bytes);
    memcpy(hdr + 8, "WAVEfmt ", 8);
    wr_le32(hdr + 16, 16u);
    wr_le16(hdr + 20, 1u);     /* PCM */
    wr_le16(hdr + 22, 2u);     /* stereo */
    wr_le32(hdr + 24, 44100u); /* rate */
    wr_le32(hdr + 28, 44100u * 4u);
    wr_le16(hdr + 32, 4u);
    wr_le16(hdr + 34, 16u);
    memcpy(hdr + 36, "data", 4);
    wr_le32(hdr + 40, data_bytes);
    if (fwrite(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) {
        fclose(fp);
        return 0;
    }
    for (i = 0; i < frames; i++) {
        int16_t v = (i < head_frames) ? head_val : body_val;
        int16_t lr[2] = { v, v };
        if (fwrite(lr, sizeof(int16_t), 2, fp) != 2) {
            fclose(fp);
            return 0;
        }
    }
    fclose(fp);
    return 1;
}

static void mix_discard(int frames) {
    static int16_t scratch[4096 * 2];
    while (frames > 0) {
        int n = frames > 4096 ? 4096 : frames;
        memset(scratch, 0, (size_t)n * 2u * sizeof(int16_t));
        Host_MusicMix(scratch, n);
        frames -= n;
    }
}

static void test_music_modes_with_temp_wavs(void) {
    const char *tmp_base = getenv("TMPDIR");
    char dir[256], wav0[320], wav1[320], np[64];
    static int16_t buf[1024 * 2];
    AcConfig *c = Host_Config();
    int p_raw, p_norm, i, saw_orig = 0;

    if (!tmp_base || !tmp_base[0]) {
#ifdef _WIN32
        tmp_base = getenv("TEMP");
        if (!tmp_base || !tmp_base[0]) tmp_base = ".";
#else
        tmp_base = "/tmp";
#endif
    }
    snprintf(dir, sizeof(dir), "%s/ac1-audio-vol-test-%lu", tmp_base, (unsigned long)test_getpid());
    snprintf(wav0, sizeof(wav0), "%s/BGM00_00.wav", dir);
    snprintf(wav1, sizeof(wav1), "%s/BGM00_01.wav", dir);
    SDL_CreateDirectory(dir);

    /* 1.5s = 66150 frames (> 1s fade-in and > 3 * 150ms seamless loop seam). */
    check(write_test_wav(wav0, 66150, 12000, 6615, -2000), "Write temp BGM00_00.wav");
    check(write_test_wav(wav1, 66150, 10000, 66150, 10000), "Write temp BGM00_01.wav");

    c->custom_music = 1;
    c->music_volume = 100;
    c->music_loop = 1;
    c->music_shuffle = 0;
    c->music_include_orig = 0;
    c->music_live_reload = 0;
    c->music_seamless_loop = 0;
    c->music_crossfade = 0;
    c->music_finish_track = 0;
    c->music_normalize = 0;
    Host_MusicSetGameMasterVol(126);
    Host_MusicSetGameBgmVol(126);
    Host_MusicSetDir(dir);
    Host_MusicRefresh();
    Host_MusicInit();

    /* 1. Normalization: compare unnormalized vs normalized amplitude after fade-in. */
    Host_MusicOnXaStart(0, 0);
    Host_MusicWaitIdle();
    check(Host_MusicIsActive() == 1, "Custom track BGM00_00 started");
    mix_discard(45000);
    c->music_normalize = 0;
    memset(buf, 0, sizeof(buf));
    Host_MusicMix(buf, 1024);
    p_raw = peak_abs(buf, 1024);
    c->music_normalize = 1;
    memset(buf, 0, sizeof(buf));
    Host_MusicMix(buf, 1024);
    p_norm = peak_abs(buf, 1024);
    printf("[audio_vol_test] Music normalize peak: raw=%d norm=%d\n", p_raw, p_norm);
    check(p_raw > 0 && p_norm > p_raw, "music_normalize increases quiet track output");

    /* 2. Seamless loop: head is +12000, body is -2000; tail crossfades up to positive. */
    c->music_normalize = 0;
    c->music_seamless_loop = 1;
    mix_discard(66150 - 47048 - 1024); /* land near end of tail seam (65126..66150) */
    memset(buf, 0, sizeof(buf));
    Host_MusicMix(buf, 1024);
    check(buf[1023 * 2] > 0, "music_seamless_loop blends tail toward positive track head");

    /* 3. Crossfade: switch from negative-body track 0 to positive track 1 with 1s crossfade. */
    c->music_seamless_loop = 0;
    c->music_crossfade = 1;
    Host_MusicOnXaStart(0, 0);
    Host_MusicWaitIdle();
    mix_discard(45000);
    Host_MusicOnXaStart(0, 1);
    Host_MusicWaitIdle();
    check(Host_MusicIsActive() == 1, "Crossfade switch keeps music active");
    mix_discard(22050); /* halfway through 1s crossfade */
    memset(buf, 0, sizeof(buf));
    Host_MusicMix(buf, 256);
    check(peak_abs(buf, 256) > 0, "Crossfade produces audio mid-transition");

    /* 4. Finish track: requesting slot 1 defers until track 0 ends. */
    c->music_crossfade = 0;
    c->music_finish_track = 0;
    Host_MusicOnXaStart(0, 0);
    Host_MusicWaitIdle();
    c->music_finish_track = 1;
    Host_MusicGetNowPlaying(np, sizeof(np));
    check(strstr(np, "BGM00_00") != NULL, "Now playing reports BGM00_00 before deferred switch");
    Host_MusicOnXaStart(0, 1);
    Host_MusicWaitIdle();
    Host_MusicGetNowPlaying(np, sizeof(np));
    check(strstr(np, "BGM00_00") != NULL, "music_finish_track keeps BGM00_00 playing immediately");
    mix_discard(66200);
    Host_MusicWaitIdle();
    Host_MusicGetNowPlaying(np, sizeof(np));
    check(strstr(np, "BGM00_01") != NULL, "music_finish_track switches to BGM00_01 at track end");

    /* 5. Include original in random rotation: verify path runs cleanly and can select orig. */
    c->music_finish_track = 0;
    c->music_include_orig = 1;
    c->music_shuffle = 1;
    for (i = 0; i < 64; i++) {
        Host_MusicOnXaStop();
        Host_MusicOnXaStart(0, 0);
        Host_MusicWaitIdle();
        if (!Host_MusicIsActive()) {
            saw_orig = 1;
            break;
        }
    }
    printf("[audio_vol_test] music_include_orig selected orig within 64 tries: %d\n", saw_orig);
    check(saw_orig == 1, "music_include_orig allows selecting original track in rotation");

    /* 6. Async live reload: modifying the playing WAV triggers an off-thread reload. */
    c->music_include_orig = 0;
    c->music_shuffle = 0;
    c->music_normalize = 0;
    c->music_seamless_loop = 1;
    c->music_live_reload = 1;
    Host_MusicOnXaStop();
    Host_MusicOnXaStart(0, 0);
    Host_MusicWaitIdle();
    check(Host_MusicIsActive() == 1, "Live reload test BGM00_00 started");
    check(write_test_wav(wav0, 66154, 9000, 66154, 9000), "Rewrite temp BGM00_00.wav for live reload");
    mix_discard(90000); /* > 2s MUSIC_RELOAD_CHECK_FRAMES */
    Host_MusicWaitIdle();
    mix_discard(45000); /* past 1s fade-in */
    memset(buf, 0, sizeof(buf));
    Host_MusicMix(buf, 1024);
    p_raw = peak_abs(buf, 1024);
    printf("[audio_vol_test] music_live_reload peak=%d (expected ~9000)\n", p_raw);
    check(p_raw > 6000, "music_live_reload swaps in updated WAV asynchronously");

    c->music_live_reload = 0;
    c->music_seamless_loop = 0;
    Host_MusicShutdown();
    c->custom_music = 0;
    c->music_include_orig = 0;
    c->music_shuffle = 0;
    SDL_RemovePath(wav0);
    SDL_RemovePath(wav1);
    SDL_RemovePath(dir);
}

static void test_audio_target_frames(void) {
    int base = Host_AudioCalcTargetFrames(0, 0);
    int f_1024 = Host_AudioCalcTargetFrames(48000, 1024);
    int f_2048 = Host_AudioCalcTargetFrames(48000, 2048);
    int f_8192 = Host_AudioCalcTargetFrames(48000, 8192);
    int dev_44k_2048 = (int)(((int64_t)2048 * 44100 + 47999) / 48000);

    printf("[audio_vol_test] target_frames: base=%d 48k/1024=%d 48k/2048=%d 48k/8192=%d\n",
           base, f_1024, f_2048, f_8192);
    check(base == 4416, "Host_AudioCalcTargetFrames(0, 0) returns 6 VBlanks (4416)");
    check(f_1024 >= 4416, "Host_AudioCalcTargetFrames(48000, 1024) >= 4416");
    check(f_2048 >= dev_44k_2048 * 2 + 1472,
          "Host_AudioCalcTargetFrames(48000, 2048) scales for device period");
    check(f_8192 == 8832, "Host_AudioCalcTargetFrames(48000, 8192) clamps at 12 VBlanks (8832)");
}

static void build_key_status_vab(uint8_t *hdr, uint8_t *body) {
    uint8_t *prog0;
    uint8_t *tone0;
    uint8_t *tone1;
    uint8_t *sz_tbl;
    int i;

    memset(hdr, 0, 0x820 + 16 * 32 + 512);
    memcpy(hdr, "pBAV", 4);
    wr_le32(hdr + 4, 7u); /* v7 => vag_mul = 8 */
    wr_le16(hdr + 18, 1); /* ps = 1 prog */
    wr_le16(hdr + 20, 2); /* ts = 2 tones */
    wr_le16(hdr + 22, 2); /* vs = 2 vags */
    hdr[24] = 127;
    hdr[25] = 64;

    prog0 = hdr + 0x20;
    prog0[0] = 2;   /* tones */
    prog0[1] = 127; /* mvol */
    prog0[4] = 64;  /* mpan */

    /* Tone 0: one-shot VAG 1 (1 block = 16 bytes) */
    tone0 = hdr + 0x820;
    tone0[2] = 127;
    tone0[3] = 64;
    tone0[4] = 60;
    tone0[6] = 0;
    tone0[7] = 127;
    wr_le16(tone0 + 16, 0x00FFu); /* fast attack, max sustain level */
    wr_le16(tone0 + 18, 0x1FC0u); /* flat sustain, fast release */
    wr_le16(tone0 + 20, 0);
    wr_le16(tone0 + 22, 1);

    /* Tone 1: looping VAG 2 (2 blocks = 32 bytes), slower release */
    tone1 = hdr + 0x820 + 32;
    tone1[2] = 127;
    tone1[3] = 64;
    tone1[4] = 60;
    tone1[6] = 0;
    tone1[7] = 127;
    wr_le16(tone1 + 16, 0x00FFu); /* fast attack, max sustain level */
    wr_le16(tone1 + 18, 0x1FC8u); /* flat sustain, release shift=8 (~512 samples) */
    wr_le16(tone1 + 20, 0);
    wr_le16(tone1 + 22, 2);

    sz_tbl = hdr + 0x820 + 16 * 32;
    wr_le16(sz_tbl + 2, 2); /* VAG 1: 2 * 8 = 16 bytes (1 block) */
    wr_le16(sz_tbl + 4, 4); /* VAG 2: 4 * 8 = 32 bytes (2 blocks) */

    memset(body, 0, 48);
    /* VAG 1: one-shot end flag */
    body[0] = 0x00;
    body[1] = 0x01;
    for (i = 2; i < 16; i++) body[i] = 0x77;

    /* VAG 2 block 0: loop start */
    body[16] = 0x00;
    body[17] = 0x04;
    for (i = 18; i < 32; i++) body[i] = 0x77;

    /* VAG 2 block 1: loop end + repeat */
    body[32] = 0x00;
    body[33] = 0x03;
    for (i = 34; i < 48; i++) body[i] = 0x77;
}

static void test_spu_key_status(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[48];
    int16_t buf[1024 * 2];
    char status[24];
    short vabid;
    long v0, v1;
    uint32_t endx;

    PsxSpu_Reset();
    SsInit();
    build_key_status_vab(vab_hdr, vab_body);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "key_status VAB open succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "key_status VAB body upload succeeded");

    v0 = SsUtKeyOnV(0, vabid, 0, 0, 60, 0, 127, 127);
    v1 = SsUtKeyOnV(1, vabid, 0, 1, 60, 0, 127, 127);
    check(v0 == 0 && v1 == 1, "SsUtKeyOnV keyed voices 0 and 1");

    /* Before first render: active=1, endx=0, envx=0 -> must report 1 (SPU_ON). */
    SpuGetAllKeysStatus(status);
    check(status[0] == 1 && status[1] == 1, "SpuGetAllKeysStatus reports 1 immediately after key-on");

    /* Render past end of both VAGs (28 samples for VAG 1, 56 samples for VAG 2). */
    PsxSpu_Render(buf, 256);
    endx = (uint32_t)PsxSpu_Read16(0x19C) | ((uint32_t)PsxSpu_Read16(0x19E) << 16);
    check((endx & 0x3u) == 0x3u, "Both one-shot and looping VAG set ENDX after first pass");

    SpuGetAllKeysStatus(status);
    check(status[0] == 0, "One-shot voice reports 0 (SPU_OFF) after ENDX and ENVX==0");
    check(status[1] == 1, "Looping voice stays 1 (SPU_ON) despite ENDX while ENVX>0");

    /* Key off looping voice: releasing with ENVX>0 must report 2 (SPU_OFF_ENV_ON). */
    check(SsUtKeyOffV(1) == 0, "SsUtKeyOffV succeeded on looping voice");
    SpuGetAllKeysStatus(status);
    check(status[1] == 2, "Keyed-off voice with ENVX>0 reports 2 (SPU_OFF_ENV_ON)");

    PsxSpu_Render(buf, 1024);
    SpuGetAllKeysStatus(status);
    check(status[1] == 0, "Keyed-off voice drops to 0 (SPU_OFF) after release finishes");

    /* Also confirm SsUtAllKeyOff clears immediately or after release. */
    v1 = SsUtKeyOnV(1, vabid, 0, 1, 60, 0, 127, 127);
    PsxSpu_Render(buf, 128);
    SsUtAllKeyOff(0);
    SpuGetAllKeysStatus(status);
    check(status[1] == 0, "SsUtAllKeyOff clears ENVX and reports 0");

    SsVabClose(vabid);
    SsEnd();
}

static void build_reverb_test_vab(uint8_t *hdr, uint8_t *body, uint8_t tone_mode) {
    uint8_t *prog0;
    uint8_t *tone0;
    uint8_t *sz_tbl;
    int i;

    memset(hdr, 0, 0x820 + 16 * 32 + 512);
    memcpy(hdr, "pBAV", 4);
    wr_le32(hdr + 4, 7u);
    wr_le16(hdr + 18, 1);
    wr_le16(hdr + 20, 1);
    wr_le16(hdr + 22, 1);
    hdr[24] = 127;
    hdr[25] = 64;

    prog0 = hdr + 0x20;
    prog0[0] = 1;
    prog0[1] = 127;
    prog0[4] = 64;

    tone0 = hdr + 0x820;
    tone0[1] = tone_mode; /* bit 2 = reverb send */
    tone0[2] = 127;
    tone0[3] = 64;
    tone0[4] = 60;
    tone0[6] = 0;
    tone0[7] = 127;
    wr_le16(tone0 + 16, 0x00FFu); /* fast attack, max sustain */
    wr_le16(tone0 + 18, 0x1FC0u); /* flat sustain, fast release */
    wr_le16(tone0 + 22, 1);

    sz_tbl = hdr + 0x820 + 16 * 32;
    wr_le16(sz_tbl + 2, 2); /* 16 bytes = 1 one-shot ADPCM block */

    memset(body, 0, 16);
    body[0] = 0x00;
    body[1] = 0x01; /* loop end, no repeat (one-shot) */
    for (i = 2; i < 16; i++) {
        body[i] = (i & 1) ? 0x99 : 0x66;
    }
}

static void test_spu_reverb(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[16];
    int16_t buf[2048 * 2];
    short vabid;
    int i, wet_peak = 0, dry_peak = 0, off_peak = 0;

    /* 1. Reverb-enabled tone (mode=0x04) produces non-zero wet tail after ENVX==0. */
    PsxSpu_Reset();
    SsInit();
    check(SsUtSetReverbType(4) == 4, "reverb: Studio C (type 4) accepted");
    SsUtSetReverbDepth(0x28, 0x28);
    SsUtReverbOn();
    build_reverb_test_vab(vab_hdr, vab_body, 0x04);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "reverb: wet VAB open succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "reverb: wet VAB upload succeeded");
    SsSetMVol(126, 126);
    check(SsUtKeyOnV(0, vabid, 0, 0, 60, 0, 127, 127) == 0, "reverb: wet key-on succeeded");
    check((PsxSpu_Read16(0x198) & 1u) == 1u, "reverb: EON bit set for mode=0x04 voice");
    PsxSpu_Render(buf, 256);
    check(PsxSpu_Read16(0x0C) == 0, "reverb: one-shot voice finished (ENVX==0)");
    for (i = 0; i < 8; i++) {
        PsxSpu_Render(buf, 2048);
        int p = peak_abs(buf, 2048);
        if (p > wet_peak) wet_peak = p;
    }
    printf("[audio_vol_test] SPU reverb Studio C wet tail peak=%d\n", wet_peak);
    check(wet_peak > 0, "reverb: Studio C produces non-zero wet tail after dry voice ends");

    /* Verify reverb return volume (0x184/0x186) scales with SsSetMVol and mutes at 0. */
    {
        uint16_t evol_126 = PsxSpu_Read16(0x184);
        uint16_t evol_63_l, evol_63_r;
        int mvol0_peak = 0;

        check(evol_126 > 0, "reverb: EVOL at MVol 126 is non-zero");
        SsSetMVol(63, 63);
        evol_63_l = PsxSpu_Read16(0x184);
        evol_63_r = PsxSpu_Read16(0x186);
        check(evol_63_l > 0 && evol_63_l < evol_126, "reverb: EVOL L at MVol 63 is scaled below MVol 126");
        check(evol_63_r > 0 && evol_63_r < evol_126, "reverb: EVOL R at MVol 63 is scaled below MVol 126");

        SsSetMVol(126, 126);
        check(SsUtKeyOnV(0, vabid, 0, 0, 60, 0, 127, 127) == 0, "reverb: re-key voice 0 for MVol 0 test");
        PsxSpu_Render(buf, 256);
        SsSetMVol(0, 0);
        check(PsxSpu_Read16(0x184) == 0 && PsxSpu_Read16(0x186) == 0,
              "reverb: EVOL zeroes at SsSetMVol(0, 0)");
        for (i = 0; i < 4; i++) {
            PsxSpu_Render(buf, 2048);
            int p = peak_abs(buf, 2048);
            if (p > mvol0_peak) mvol0_peak = p;
        }
        printf("[audio_vol_test] SPU reverb active tail peak at MVol 0=%d\n", mvol0_peak);
        check(mvol0_peak == 0, "reverb: complete silence at SsSetMVol(0, 0) even with active reverb");

        SsSetMVol(126, 126);
        check(PsxSpu_Read16(0x184) == evol_126, "reverb: EVOL restored at SsSetMVol(126, 126)");
    }

    SsVabClose(vabid);

    /* 2. Dry tone (mode=0x00) produces zero wet tail after ENVX==0. */
    PsxSpu_Reset();
    SsInit();
    check(SsUtSetReverbType(4) == 4, "reverb: Studio C (type 4) accepted for dry test");
    SsUtSetReverbDepth(0x28, 0x28);
    SsUtReverbOn();
    build_reverb_test_vab(vab_hdr, vab_body, 0x00);
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "reverb: dry VAB open succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "reverb: dry VAB upload succeeded");
    SsSetMVol(126, 126);
    check(SsUtKeyOnV(0, vabid, 0, 0, 60, 0, 127, 127) == 0, "reverb: dry key-on succeeded");
    check((PsxSpu_Read16(0x198) & 1u) == 0u, "reverb: EON bit clear for mode=0x00 voice");
    PsxSpu_Render(buf, 256);
    check(PsxSpu_Read16(0x0C) == 0, "reverb: dry one-shot finished (ENVX==0)");
    for (i = 0; i < 8; i++) {
        PsxSpu_Render(buf, 2048);
        int p = peak_abs(buf, 2048);
        if (p > dry_peak) dry_peak = p;
    }
    printf("[audio_vol_test] SPU reverb dry tone tail peak=%d\n", dry_peak);
    check(dry_peak == 0, "reverb: mode=0x00 tone produces zero wet tail");

    /* 3. Mode 7 (ECHO) delay/feedback params and mode 0 (OFF) silencing. */
    check(SsUtSetReverbType(7) == 7, "reverb: ECHO (type 7) accepted");
    check(SsUtSetReverbDelay(64) == 0, "reverb: delay=64 accepted");
    check(SsUtSetReverbFeedback(64) == 0, "reverb: feedback=64 accepted");
    check(PsxSpu_Read16(0x1C0 + 2 * 7) == (uint16_t)((64 * 0x8100) / 127), "reverb: feedback wrote vWALL");
    check(SsUtSetReverbType(0) == 0, "reverb: OFF (type 0) accepted");
    check(PsxSpu_Read16(0x184) == 0 && PsxSpu_Read16(0x186) == 0, "reverb: OFF zeroes output volume");
    PsxSpu_Render(buf, 2048);
    off_peak = peak_abs(buf, 2048);
    check(off_peak == 0, "reverb: OFF produces silent output");
    SsVabClose(vabid);
    SsEnd();
}

static void test_voice_release_and_loop_alloc(void) {
    static uint8_t vab_hdr[0x820 + 16 * 32 + 512];
    static uint8_t vab_body[32];
    uint8_t *prog0, *tone0, *tone1, *sz_tbl;
    int16_t buf[512 * 2];
    short vabid;
    long v_rel, v_loop, v_next;
    int i;

    memset(vab_hdr, 0, sizeof(vab_hdr));
    memcpy(vab_hdr, "pBAV", 4);
    wr_le32(vab_hdr + 4, 7u);
    wr_le16(vab_hdr + 18, 1);
    wr_le16(vab_hdr + 20, 2);
    wr_le16(vab_hdr + 22, 2);
    vab_hdr[24] = 127;
    vab_hdr[25] = 64;

    prog0 = vab_hdr + 0x20;
    prog0[0] = 2;
    prog0[1] = 127;
    prog0[4] = 64;

    /* Tone 0: long-release one-shot (adsr2 = 0xDFED like MENU_VAB.T). */
    tone0 = vab_hdr + 0x820;
    tone0[2] = 127;
    tone0[3] = 64;
    tone0[4] = 60;
    tone0[6] = 0;
    tone0[7] = 127;
    wr_le16(tone0 + 16, 0x80FFu);
    wr_le16(tone0 + 18, 0xDFEDu);
    wr_le16(tone0 + 22, 1);

    /* Tone 1: looping sustain tone. */
    tone1 = vab_hdr + 0x820 + 32;
    tone1[2] = 127;
    tone1[3] = 64;
    tone1[4] = 60;
    tone1[6] = 0;
    tone1[7] = 127;
    wr_le16(tone1 + 16, 0x80FFu);
    wr_le16(tone1 + 18, 0x5FCDu);
    wr_le16(tone1 + 22, 2);

    sz_tbl = vab_hdr + 0x820 + 16 * 32;
    wr_le16(sz_tbl + 2, 2);
    wr_le16(sz_tbl + 4, 2);

    memset(vab_body, 0, sizeof(vab_body));
    vab_body[0] = 0x00;
    vab_body[1] = 0x07; /* loop start | repeat | end */
    for (i = 2; i < 16; i++) vab_body[i] = 0x77;
    vab_body[16] = 0x00;
    vab_body[17] = 0x07;
    for (i = 18; i < 32; i++) vab_body[i] = 0x77;

    PsxSpu_Reset();
    SsInit();
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "voice alloc: VAB open succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "voice alloc: VAB upload succeeded");

    /* Releasing voice with ENVX > 0 must not be stolen while silent voices are free. */
    v_rel = SsUtKeyOn(vabid, 0, 0, 60, 0, 127, 127);
    check(v_rel == 0, "voice alloc: first note took voice 0");
    PsxSpu_Render(buf, 512);
    check(PsxSpu_Read16(0x0C) > 0, "voice alloc: voice 0 has ENVX > 0");
    check(SsUtKeyOffV((short)v_rel) == 0, "voice alloc: key off voice 0");
    v_next = SsUtKeyOn(vabid, 0, 0, 62, 0, 127, 127);
    check(v_next >= 0 && v_next != v_rel, "voice alloc: did not steal releasing voice 0");
    check(PsxSpu_Read16(0x0C) > 0, "voice alloc: releasing voice 0 kept ENVX > 0");
    SsUtKeyOffV((short)v_next);

    /* Looping active voice with ENDX set and ENVX > 0 must not be stolen. */
    PsxSpu_Reset();
    SsInit();
    vabid = SsVabOpenHead(vab_hdr, 0);
    check(vabid >= 0, "voice alloc loop: VAB open succeeded");
    check(SsVabTransBody(vab_body, vabid) == vabid, "voice alloc loop: VAB upload succeeded");
    v_loop = SsUtKeyOn(vabid, 0, 1, 60, 0, 127, 127);
    check(v_loop == 0, "voice alloc loop: looping note took voice 0");
    PsxSpu_Render(buf, 256);
    check((PsxSpu_Read16(0x19C) & 1u) == 1u, "voice alloc loop: ENDX set after first wrap");
    check(PsxSpu_Read16(0x0C) > 0, "voice alloc loop: looping voice has ENVX > 0");
    v_next = SsUtKeyOn(vabid, 0, 0, 64, 0, 127, 127);
    check(v_next >= 0 && v_next != v_loop, "voice alloc loop: did not steal active looping voice 0");

    SsVabClose(vabid);
    SsEnd();
}

int main(void) {
    test_master_vol_spu_and_music();
    test_bgm_vol_music();
    test_live_seq_vol_and_cc7();
    test_seq_sample_clock_tempo();
    test_hq_spu_audio();
    test_music_norm_gain();
    test_music_modes_with_temp_wavs();
    test_audio_target_frames();
    test_spu_key_status();
    test_spu_reverb();
    test_voice_release_and_loop_alloc();

    if (g_fails != 0) {
        fprintf(stderr, "audio_vol_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("audio_vol_test: PASS\n");
    return 0;
}
