#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/psxspu.h"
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

int main(void) {
    test_master_vol_spu_and_music();
    test_bgm_vol_music();
    test_live_seq_vol_and_cc7();
    test_seq_sample_clock_tempo();

    if (g_fails != 0) {
        fprintf(stderr, "audio_vol_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("audio_vol_test: PASS\n");
    return 0;
}
