#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "backend/psxspu.h"
#include "host/music.h"
#include "psyq/libsnd.h"
#include "psyq/psyq_log.h"
#include "psyq/psyq_vblank.h"

/* Clean, self-contained PsyQ libsnd/libspu runtime driving backend/psxspu.c directly.
 * Zero retail addresses or embedded blobs. */

#define AC_MAX_VABS     16
#define AC_MAX_SEQS     4
#define AC_MAX_VOICES   24
#define AC_SPU_RAM_BASE 0x1010u
#define AC_SPU_RAM_END  0x7FFF0u
#define AC_MAX_BLOCKS   64
#define AC_SEQ_TICK_SAMPLES 735 /* 44100 Hz / 60 Hz, exact */

typedef struct {
    uint8_t tones;
    uint8_t mvol;
    uint8_t prior;
    uint8_t mode;
    uint8_t mpan;
} VabProg;

typedef struct {
    uint8_t prior;
    uint8_t mode;
    uint8_t vol;
    uint8_t pan;
    uint8_t center;
    uint8_t shift;
    uint8_t min_note;
    uint8_t max_note;
    uint16_t adsr1;
    uint16_t adsr2;
    uint16_t prog;
    uint16_t vag;
} VabTone;

typedef struct {
    int used;
    uint16_t ps, ts, vs;
    uint8_t mvol, mpan;
    VabProg progs[128];
    VabTone tones[128][16];
    uint32_t vag_off[256]; /* byte offset from spu_base for VAG index 1..vs */
    uint32_t body_size;
    uint32_t trans_pos;
    uint32_t spu_base;
} VabSlot;

typedef struct {
    int used;
    uint32_t addr;
    uint32_t size;
} SpuBlock;

typedef struct {
    int active;
    short vabid;
    short prog;
    short tone;
    short note;
    short fine;
    short seq_id;
    short seq_ch;
    uint8_t note_vel;
    uint8_t prior;
    uint32_t age;
} VoiceState;

typedef struct {
    uint8_t prog;
    uint8_t vol;
    uint8_t pan;
    int16_t bend; /* -8192..8191 */
} MidiChan;

typedef struct {
    int used;
    int playing;
    short vabid;
    short loop_count;
    short voll, volr;
    const uint8_t *start;
    const uint8_t *cur;
    const uint8_t *loop_ptr;
    uint8_t running_status;
    uint32_t resolution;
    uint32_t tempo; /* microseconds per quarter note */
    double tick_accum;
    uint32_t wait_ticks;
    int need_delta;
    MidiChan ch[16];
} SeqSlot;

static VabSlot g_vabs[AC_MAX_VABS];
static SpuBlock g_spu_blocks[AC_MAX_BLOCKS];
static VoiceState g_voices[AC_MAX_VOICES];
static SeqSlot g_seqs[AC_MAX_SEQS];
static uint32_t g_voice_age;
static uint16_t g_spucnt;
static int g_reverb_type;
static uint32_t g_reverb_esa = AC_SPU_RAM_END;
static uint32_t g_eon_mask;
static short g_reverb_l, g_reverb_r;
static short g_mvol_l = 127, g_mvol_r = 127;
static int g_seq_sample_accum;

typedef struct {
    uint32_t work_size;
    uint16_t regs[32];
} SpuReverbPreset;

/* Standard psx-spx SPU reverb presets (modes 0..9). */
static const SpuReverbPreset k_reverb_presets[10] = {
    /* 0: OFF */
    { 0x00000u, { 0 } },
    /* 1: ROOM */
    { 0x026C0u, {
        0x007D, 0x005B, 0x6D80, 0x54B8, 0xBED0, 0x0000, 0x0000, 0xBA80,
        0x5800, 0x5300, 0x04D6, 0x0333, 0x03F0, 0x0227, 0x0374, 0x01EF,
        0x0334, 0x01B5, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x01B4, 0x0136, 0x00B8, 0x005C, 0x8000, 0x8000,
    } },
    /* 2: STUDIO_A */
    { 0x01F40u, {
        0x0033, 0x0025, 0x70F0, 0x4FA8, 0xBCE0, 0x4410, 0xC0F0, 0x9C00,
        0x5280, 0x4EC0, 0x03E4, 0x031B, 0x03A4, 0x02AF, 0x0372, 0x0266,
        0x031C, 0x025D, 0x025C, 0x018E, 0x022F, 0x0135, 0x01D2, 0x00B7,
        0x018F, 0x00B5, 0x00B4, 0x0080, 0x004C, 0x0026, 0x8000, 0x8000,
    } },
    /* 3: STUDIO_B */
    { 0x04840u, {
        0x00B1, 0x007F, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xB4C0,
        0x5280, 0x4EC0, 0x0904, 0x076B, 0x0824, 0x065F, 0x07A2, 0x0616,
        0x076C, 0x05ED, 0x05EC, 0x042E, 0x050F, 0x0305, 0x0462, 0x02B7,
        0x042F, 0x0265, 0x0264, 0x01B2, 0x0100, 0x0080, 0x8000, 0x8000,
    } },
    /* 4: STUDIO_C */
    { 0x06FE0u, {
        0x00E3, 0x00A9, 0x6F60, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0xA680,
        0x5680, 0x52C0, 0x0DFB, 0x0B58, 0x0D09, 0x0A3C, 0x0BD9, 0x0973,
        0x0B59, 0x08DA, 0x08D9, 0x05E9, 0x07EC, 0x04B0, 0x06EF, 0x03D2,
        0x05EA, 0x031D, 0x031C, 0x0238, 0x0154, 0x00AA, 0x8000, 0x8000,
    } },
    /* 5: HALL */
    { 0x0ADE0u, {
        0x01A5, 0x0139, 0x6000, 0x5000, 0x4C00, 0xB800, 0xBC00, 0xC000,
        0x6000, 0x5C00, 0x15BA, 0x11BB, 0x14C2, 0x10BD, 0x11BC, 0x0DC1,
        0x11C0, 0x0DC3, 0x0DC0, 0x09C1, 0x0BC4, 0x07C1, 0x0A00, 0x06CD,
        0x09C2, 0x05C1, 0x05C0, 0x041A, 0x0274, 0x013A, 0x8000, 0x8000,
    } },
    /* 6: SPACE */
    { 0x0F6C0u, {
        0x0333, 0x0231, 0x7E00, 0x5000, 0xB400, 0xB000, 0x4C00, 0xB000,
        0x6000, 0x5400, 0x1ED6, 0x1A31, 0x1D14, 0x183B, 0x1BC2, 0x16B2,
        0x1A32, 0x15EF, 0x15EE, 0x1055, 0x1334, 0x0F2D, 0x11F6, 0x0C5D,
        0x1056, 0x0AE1, 0x0AE0, 0x07A2, 0x0464, 0x0232, 0x8000, 0x8000,
    } },
    /* 7: ECHO */
    { 0x18040u, {
        0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x8100,
        0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000,
        0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000,
    } },
    /* 8: DELAY */
    { 0x18040u, {
        0x0001, 0x0001, 0x7FFF, 0x7FFF, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1FFF, 0x0FFF, 0x1005, 0x0005, 0x0000, 0x0000,
        0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000,
    } },
    /* 9: PIPE */
    { 0x03C00u, {
        0x0017, 0x0013, 0x70F0, 0x4FA8, 0xBCE0, 0x4510, 0xBEF0, 0x8500,
        0x5F80, 0x54C0, 0x0371, 0x02AF, 0x02E5, 0x01DF, 0x02B0, 0x01D7,
        0x0358, 0x026A, 0x01D6, 0x011E, 0x012D, 0x00B1, 0x011F, 0x0059,
        0x01A0, 0x00E3, 0x0058, 0x0040, 0x0028, 0x0014, 0x8000, 0x8000,
    } },
};

static int clamp_int(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static uint16_t rd_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t rd_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint16_t rd_be16(const uint8_t *p) {
    return ((uint16_t)p[0] << 8) | (uint16_t)p[1];
}

static uint32_t spu_alloc(uint32_t size) {
    uint32_t aligned = (size + 15u) & ~15u;
    uint32_t cursor = AC_SPU_RAM_BASE;
    int i, free_idx = -1;

    if (aligned == 0) {
        aligned = 16u;
    }
    /* Simple sorted-interval first-fit over allocated blocks. */
    for (;;) {
        uint32_t next_end = (g_reverb_type > 0 && g_reverb_esa < AC_SPU_RAM_END) ? g_reverb_esa : AC_SPU_RAM_END;
        int conflict = 0;
        for (i = 0; i < AC_MAX_BLOCKS; i++) {
            if (!g_spu_blocks[i].used) {
                if (free_idx < 0) free_idx = i;
                continue;
            }
            if (cursor < g_spu_blocks[i].addr + g_spu_blocks[i].size &&
                cursor + aligned > g_spu_blocks[i].addr) {
                uint32_t end = (g_spu_blocks[i].addr + g_spu_blocks[i].size + 15u) & ~15u;
                if (end > cursor) {
                    cursor = end;
                    conflict = 1;
                }
            }
        }
        if (cursor + aligned > next_end) {
            return 0;
        }
        if (!conflict) {
            break;
        }
    }
    if (free_idx < 0) {
        return 0;
    }
    g_spu_blocks[free_idx].used = 1;
    g_spu_blocks[free_idx].addr = cursor;
    g_spu_blocks[free_idx].size = aligned;
    return cursor;
}

static void spu_free(uint32_t addr) {
    int i;
    if (!addr) {
        return;
    }
    for (i = 0; i < AC_MAX_BLOCKS; i++) {
        if (g_spu_blocks[i].used && g_spu_blocks[i].addr == addr) {
            g_spu_blocks[i].used = 0;
            g_spu_blocks[i].addr = 0;
            g_spu_blocks[i].size = 0;
            return;
        }
    }
}

static uint16_t calc_pitch(uint8_t center, uint8_t shift, int note, int fine) {
    double semi = (double)(note - (int)center) + (double)(fine + (int)shift) / 128.0;
    double p = 4096.0 * pow(2.0, semi / 12.0);
    if (p < 1.0) p = 1.0;
    if (p > 16383.0) p = 16383.0;
    return (uint16_t)(p + 0.5);
}

static void spu_write_cnt(uint16_t v) {
    /* Keep reverb master write (bit 7) off unless a preset is active with a valid ESA. */
    if ((v & 0x0080u) && (g_reverb_type <= 0 || g_reverb_esa < AC_SPU_RAM_BASE || g_reverb_esa >= AC_SPU_RAM_END)) {
        v &= (uint16_t)~0x0080u;
    }
    g_spucnt = v;
    PsxSpu_Write16(0x1AA, v);
}

static void set_voice_reverb(int voice, int on) {
    if (voice < 0 || voice >= AC_MAX_VOICES) {
        return;
    }
    if (on) {
        g_eon_mask |= (1u << voice);
    } else {
        g_eon_mask &= ~(1u << voice);
    }
    if (voice < 16) {
        PsxSpu_Write16(0x198, (uint16_t)(g_eon_mask & 0xFFFFu));
    } else {
        PsxSpu_Write16(0x19A, (uint16_t)((g_eon_mask >> 16) & 0xFFFFu));
    }
}

void SsInit(void) {
    PSYQ_LOG("");
    PsxSpu_Reset();
    memset(g_vabs, 0, sizeof(g_vabs));
    memset(g_spu_blocks, 0, sizeof(g_spu_blocks));
    memset(g_voices, 0, sizeof(g_voices));
    memset(g_seqs, 0, sizeof(g_seqs));
    g_voice_age = 0;
    g_reverb_type = 0;
    g_reverb_esa = AC_SPU_RAM_END;
    g_eon_mask = 0;
    g_reverb_l = g_reverb_r = 0;
    g_mvol_l = g_mvol_r = 127;
    g_seq_sample_accum = 0;

    PsxSpu_Write16(0x180, 0x3FFF);
    PsxSpu_Write16(0x182, 0x3FFF);
    Host_MusicSetGameMasterVol(126);
    PsxSpu_Write16(0x184, 0);
    PsxSpu_Write16(0x186, 0);
    PsxSpu_Write16(0x198, 0);
    PsxSpu_Write16(0x19A, 0);
    PsxSpu_Write16(0x1B0, 0x7FFF);
    PsxSpu_Write16(0x1B2, 0x7FFF);
    PsxSpu_Write16(0x1A2, (uint16_t)(AC_SPU_RAM_END >> 3));
    spu_write_cnt(0xC001); /* SPU enable + unmute + CD audio mix */
}

void SsStart(void) {
    PSYQ_LOG("");
    spu_write_cnt((uint16_t)(g_spucnt | 0xC000u));
}

void SsStart2(void) {
    PSYQ_LOG("");
    spu_write_cnt((uint16_t)(g_spucnt | 0xC000u));
}

void SsEnd(void) {
    int i;
    SsUtAllKeyOff(0);
    for (i = 0; i < AC_MAX_SEQS; i++) {
        g_seqs[i].playing = 0;
    }
    g_mvol_l = g_mvol_r = 0;
    PsxSpu_Write16(0x180, 0);
    PsxSpu_Write16(0x182, 0);
    PsxSpu_Write16(0x184, 0);
    PsxSpu_Write16(0x186, 0);
    Host_MusicSetGameMasterVol(0);
    g_seq_sample_accum = 0;
}

void SsSetTableSize(char *table, short s_max, short t_max) {
    (void)table; (void)s_max; (void)t_max;
}

void SsSetTickMode(int tick_mode) {
    (void)tick_mode;
}

void SsSeqCalledTbyT(void) {}

static void apply_reverb_vol(void) {
    int64_t sl, sr;
    int16_t vl, vr;
    if (g_reverb_type <= 0) {
        PsxSpu_Write16(0x184, 0);
        PsxSpu_Write16(0x186, 0);
        return;
    }
    sl = ((int64_t)clamp_int(g_reverb_l, -128, 127) * (int64_t)g_mvol_l * 0x7FFF) / (127LL * 127);
    sr = ((int64_t)clamp_int(g_reverb_r, -128, 127) * (int64_t)g_mvol_r * 0x7FFF) / (127LL * 127);
    vl = (int16_t)clamp_int((int)sl, -32768, 32767);
    vr = (int16_t)clamp_int((int)sr, -32768, 32767);
    PsxSpu_Write16(0x184, (uint16_t)vl);
    PsxSpu_Write16(0x186, (uint16_t)vr);
}

static void set_reverb_vol(short l, short r) {
    g_reverb_l = l;
    g_reverb_r = r;
    apply_reverb_vol();
}

void SsSetMVol(short voll, short volr) {
    int l127 = clamp_int(voll, 0, 127);
    int r127 = clamp_int(volr, 0, 127);
    uint16_t l = (uint16_t)((l127 * 0x3FFF) / 127);
    uint16_t r = (uint16_t)((r127 * 0x3FFF) / 127);
    g_mvol_l = (short)l127;
    g_mvol_r = (short)r127;
    PsxSpu_Write16(0x180, l);
    PsxSpu_Write16(0x182, r);
    apply_reverb_vol();
    Host_MusicSetGameMasterVol((l127 + r127) / 2);
}

static void upload_spu_zeros(uint32_t spu_addr, uint32_t bytes);

void SsSetRVol(short voll, short volr) {
    set_reverb_vol(voll, volr);
}

void SsSetSerialAttr(char s_num, char attr, char mode) {
    if (s_num != 0) {
        return;
    }
    if (attr == 0) {
        spu_write_cnt(mode ? (uint16_t)(g_spucnt | 0x0001u) : (uint16_t)(g_spucnt & ~0x0001u));
    } else if (attr == 1) {
        spu_write_cnt(mode ? (uint16_t)(g_spucnt | 0x0004u) : (uint16_t)(g_spucnt & ~0x0004u));
    }
}

void SsSetSerialVol(char s_num, short voll, short volr) {
    int l127, r127;
    if (s_num != 0) {
        return;
    }
    l127 = clamp_int(voll, 0, 127);
    r127 = clamp_int(volr, 0, 127);
    PsxSpu_Write16(0x1B0, (uint16_t)((l127 * 0x7FFF) / 127));
    PsxSpu_Write16(0x1B2, (uint16_t)((r127 * 0x7FFF) / 127));
    if (Host_MusicIsXaSlot()) {
        Host_MusicSetGameBgmVol((l127 + r127) / 2);
    }
}

short SsUtSetReverbType(short type) {
    int mode = (type < 0) ? -(int)type : (int)type;
    int i, was_on;
    uint32_t esa;

    if (mode < 0 || mode >= 10) {
        return -1;
    }
    if (mode == 0) {
        spu_write_cnt((uint16_t)(g_spucnt & ~0x0080u));
        g_reverb_l = g_reverb_r = 0;
        PsxSpu_Write16(0x184, 0);
        PsxSpu_Write16(0x186, 0);
        for (i = 0; i < 32; i++) {
            PsxSpu_Write16((uint32_t)(0x1C0 + i * 2), 0);
        }
        g_reverb_type = 0;
        g_reverb_esa = AC_SPU_RAM_END;
        PsxSpu_Write16(0x1A2, (uint16_t)(AC_SPU_RAM_END >> 3));
        return 0;
    }

    esa = 0x80000u - k_reverb_presets[mode].work_size;
    for (i = 0; i < AC_MAX_BLOCKS; i++) {
        if (g_spu_blocks[i].used && g_spu_blocks[i].addr + g_spu_blocks[i].size > esa) {
            return -1;
        }
    }

    was_on = (g_spucnt & 0x0080u) != 0;
    spu_write_cnt((uint16_t)(g_spucnt & ~0x0080u));
    g_reverb_l = g_reverb_r = 0;
    PsxSpu_Write16(0x184, 0);
    PsxSpu_Write16(0x186, 0);
    for (i = 0; i < 32; i++) {
        PsxSpu_Write16((uint32_t)(0x1C0 + i * 2), k_reverb_presets[mode].regs[i]);
    }
    upload_spu_zeros(esa, 0x80000u - esa);
    g_reverb_type = mode;
    g_reverb_esa = esa;
    PsxSpu_Write16(0x1A2, (uint16_t)(esa >> 3));
    if (was_on) {
        spu_write_cnt((uint16_t)(g_spucnt | 0x0080u));
    }
    return (short)mode;
}

short SsUtSetReverbDepth(short ldepth, short rdepth) {
    set_reverb_vol(ldepth, rdepth);
    return 0;
}

short SsUtSetReverbDelay(short delay) {
    const uint16_t *base;
    int d;
    uint16_t q1, q2;
    if (g_reverb_type != 7 && g_reverb_type != 8) {
        return 0;
    }
    base = k_reverb_presets[g_reverb_type].regs;
    d = clamp_int(delay, 0, 127);
    q1 = (uint16_t)((d * 0x2000) / 127);
    q2 = (uint16_t)((d * 0x1000) / 127);
    PsxSpu_Write16(0x1C0 + 2 * 0x0A, (uint16_t)(q1 - base[0]));
    PsxSpu_Write16(0x1C0 + 2 * 0x0B, (uint16_t)(q2 - base[1]));
    PsxSpu_Write16(0x1C0 + 2 * 0x0C, (uint16_t)(base[0x0D] + q2));
    PsxSpu_Write16(0x1C0 + 2 * 0x10, (uint16_t)(base[0x11] + q2));
    PsxSpu_Write16(0x1C0 + 2 * 0x1A, (uint16_t)(base[0x1C] + q2));
    PsxSpu_Write16(0x1C0 + 2 * 0x1B, (uint16_t)(base[0x1D] + q2));
    return 0;
}

short SsUtSetReverbFeedback(short feedback) {
    int fb;
    if (g_reverb_type != 7 && g_reverb_type != 8) {
        return 0;
    }
    fb = clamp_int(feedback, 0, 127);
    PsxSpu_Write16(0x1C0 + 2 * 7, (uint16_t)((fb * 0x8100) / 127));
    return 0;
}

void SsUtReverbOn(void) {
    spu_write_cnt((uint16_t)(g_spucnt | 0x0080u));
}

void func_800228E4(void) {
    SsUtReverbOn();
}

static void upload_spu_zeros(uint32_t spu_addr, uint32_t bytes) {
    static const uint32_t zero_buf[4096];
    uint32_t offset = 0;
    while (offset < bytes) {
        uint32_t chunk = bytes - offset;
        uint32_t words;
        if (chunk > sizeof(zero_buf)) {
            chunk = sizeof(zero_buf);
        }
        words = (chunk + 3u) >> 2;
        PsxSpu_Write16(0x1A6, (uint16_t)((spu_addr + offset) >> 3));
        PsxSpu_DmaWrite(zero_buf, words);
        offset += chunk;
    }
}

short SsVabOpenHead(u_char *addr, short vabid) {
    int slot = -1;
    int i, p, t, k;
    uint32_t ver, vag_mul, alloc_size;
    uint16_t ps, ts, vs;
    const uint8_t *vag_base;
    const uint8_t *sz_base;
    uint32_t off;
    VabSlot *v;

    if (!addr || memcmp(addr, "pBAV", 4) != 0) {
        return -1;
    }
    if (vabid >= 0 && vabid < AC_MAX_VABS && !g_vabs[vabid].used) {
        slot = vabid;
    } else {
        for (i = 0; i < AC_MAX_VABS; i++) {
            if (!g_vabs[i].used) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) {
        return -1;
    }

    ver = rd_le32(addr + 4);
    vag_mul = (ver < 5u) ? 4u : 8u;
    ps = rd_le16(addr + 18);
    ts = rd_le16(addr + 20);
    vs = rd_le16(addr + 22);
    if (ps > 128) ps = 128;
    if (vs > 255) vs = 255;

    v = &g_vabs[slot];
    memset(v, 0, sizeof(*v));
    v->used = 1;
    v->ps = ps;
    v->ts = ts;
    v->vs = vs;
    v->mvol = addr[24];
    v->mpan = addr[25];

    for (p = 0; p < 128; p++) {
        const uint8_t *pa = addr + 0x20 + p * 16;
        v->progs[p].tones = pa[0];
        v->progs[p].mvol = pa[1];
        v->progs[p].prior = pa[2];
        v->progs[p].mode = pa[3];
        v->progs[p].mpan = pa[4];
    }

    vag_base = addr + 0x820;
    k = 0;
    for (p = 0; p < 128 && k < (int)ps; p++) {
        if (v->progs[p].tones == 0) {
            continue;
        }
        const uint8_t *blk = vag_base + k * 16 * 32;
        for (t = 0; t < 16; t++) {
            const uint8_t *ta = blk + t * 32;
            VabTone *vt = &v->tones[p][t];
            vt->prior = ta[0];
            vt->mode = ta[1];
            vt->vol = ta[2];
            vt->pan = ta[3];
            vt->center = ta[4];
            vt->shift = ta[5];
            vt->min_note = ta[6];
            vt->max_note = ta[7];
            vt->adsr1 = rd_le16(ta + 16);
            vt->adsr2 = rd_le16(ta + 18);
            vt->prog = rd_le16(ta + 20);
            vt->vag = rd_le16(ta + 22);
        }
        k++;
    }

    sz_base = vag_base + (size_t)ps * 16u * 32u;
    off = 0;
    v->vag_off[0] = 0;
    for (i = 1; i <= (int)vs; i++) {
        uint32_t sz = (uint32_t)rd_le16(sz_base + i * 2) * vag_mul;
        v->vag_off[i] = off;
        off += sz;
    }
    v->body_size = off;
    v->trans_pos = 0;
    v->spu_base = spu_alloc(off);
    if (!v->spu_base) {
        printf("[snd] SsVabOpenHead: SPU RAM full (need %u bytes, slot=%d)\n", off, slot);
        fflush(stdout);
        v->used = 0;
        return -1;
    }
    alloc_size = off ? ((off + 15u) & ~15u) : 16u;
    upload_spu_zeros(v->spu_base, alloc_size);
    return (short)slot;
}

static void upload_spu_bytes(uint32_t spu_addr, const uint8_t *src, uint32_t bytes) {
    static uint32_t aligned_buf[16384];
    uint32_t offset = 0;
    while (offset < bytes) {
        uint32_t chunk = bytes - offset;
        uint32_t words;
        if (chunk > sizeof(aligned_buf)) {
            chunk = sizeof(aligned_buf);
        }
        words = (chunk + 3u) >> 2;
        if (chunk & 3u) {
            memset(aligned_buf, 0, words * 4u);
        }
        memcpy(aligned_buf, src + offset, chunk);
        PsxSpu_Write16(0x1A6, (uint16_t)((spu_addr + offset) >> 3));
        PsxSpu_DmaWrite(aligned_buf, words);
        offset += chunk;
    }
}

short SsVabTransBody(u_char *addr, short vabid) {
    VabSlot *v;
    if (vabid < 0 || vabid >= AC_MAX_VABS || !g_vabs[vabid].used || !addr) {
        return -1;
    }
    v = &g_vabs[vabid];
    if (v->body_size > 0) {
        upload_spu_bytes(v->spu_base, addr, v->body_size);
    }
    v->trans_pos = v->body_size;
    return vabid;
}

short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid) {
    VabSlot *v;
    uint32_t rem, chunk;
    if (vabid < 0 || vabid >= AC_MAX_VABS || !g_vabs[vabid].used || !addr) {
        return -1;
    }
    v = &g_vabs[vabid];
    if (v->trans_pos >= v->body_size) {
        return vabid;
    }
    rem = v->body_size - v->trans_pos;
    chunk = (uint32_t)bufsize;
    if (chunk > rem) {
        chunk = rem;
    }
    if (chunk > 0) {
        upload_spu_bytes(v->spu_base + v->trans_pos, addr, chunk);
        v->trans_pos += chunk;
    }
    return (v->trans_pos >= v->body_size) ? vabid : -2;
}

short SsVabTransCompleted(short immediateFlag) {
    (void)immediateFlag;
    return 1;
}

static void silence_voice(int voice) {
    uint32_t off;
    if (voice < 0 || voice >= AC_MAX_VOICES) {
        return;
    }
    off = (uint32_t)voice * 16u;
    PsxSpu_Write16(off + 0, 0);
    PsxSpu_Write16(off + 2, 0);
    PsxSpu_Write16(off + 12, 0);
    if (voice < 16) {
        PsxSpu_Write16(0x18C, (uint16_t)(1u << voice));
    } else {
        PsxSpu_Write16(0x18E, (uint16_t)(1u << (voice - 16)));
    }
    set_voice_reverb(voice, 0);
    g_voices[voice].active = 0;
    g_voices[voice].seq_id = -1;
}

void SsVabClose(short vab_id) {
    int i;
    if (vab_id < 0 || vab_id >= AC_MAX_VABS || !g_vabs[vab_id].used) {
        return;
    }
    for (i = 0; i < AC_MAX_VOICES; i++) {
        if (g_voices[i].vabid == vab_id) {
            silence_voice(i);
            g_voices[i].vabid = -1;
        }
    }
    spu_free(g_vabs[vab_id].spu_base);
    memset(&g_vabs[vab_id], 0, sizeof(g_vabs[vab_id]));
}

static uint32_t read_endx(void) {
    return (uint32_t)PsxSpu_Read16(0x19C) | ((uint32_t)PsxSpu_Read16(0x19E) << 16);
}

static int pick_voice(void) {
    uint32_t endx = read_endx();
    uint16_t envx[AC_MAX_VOICES];
    int i;
    int best = -1;
    uint16_t best_env = 0xFFFFu;
    uint8_t best_prior = 0xFFu;
    uint32_t best_age = 0xFFFFFFFFu;

    for (i = 0; i < AC_MAX_VOICES; i++) {
        envx[i] = PsxSpu_Read16((uint32_t)i * 16u + 0xCu);
    }
    /* Pass 1: completely silent/free voices (never steal releasing or looping voices with ENVX > 0,
     * and never steal newly keyed active voices whose ENDX is not yet set). */
    for (i = 0; i < AC_MAX_VOICES; i++) {
        if ((!g_voices[i].active && envx[i] == 0) ||
            (g_voices[i].active && (endx & (1u << i)) && envx[i] == 0)) {
            return i;
        }
    }
    /* Pass 2: releasing voices (lowest ENVX, tie-break oldest). */
    for (i = 0; i < AC_MAX_VOICES; i++) {
        if (g_voices[i].active) {
            continue;
        }
        if (best < 0 || envx[i] < best_env ||
            (envx[i] == best_env && g_voices[i].age < best_age)) {
            best = i;
            best_env = envx[i];
            best_age = g_voices[i].age;
        }
    }
    if (best >= 0) {
        return best;
    }
    /* Pass 3: all 24 voices active (lowest priority, then lowest ENVX, then oldest). */
    for (i = 0; i < AC_MAX_VOICES; i++) {
        if (best < 0 || g_voices[i].prior < best_prior ||
            (g_voices[i].prior == best_prior && envx[i] < best_env) ||
            (g_voices[i].prior == best_prior && envx[i] == best_env && g_voices[i].age < best_age)) {
            best = i;
            best_prior = g_voices[i].prior;
            best_env = envx[i];
            best_age = g_voices[i].age;
        }
    }
    return best >= 0 ? best : 0;
}

static void calc_voice_spu_vols(const VabSlot *v, short prog, const VabTone *vt,
                                short voll, short volr, uint16_t *out_vl, uint16_t *out_vr) {
    int64_t base_scale = (int64_t)v->mvol * (int64_t)v->progs[prog].mvol * (int64_t)vt->vol;
    int pan = clamp_int((int)vt->pan, 0, 127);
    int lp = (pan <= 64) ? 127 : (127 - pan) * 2;
    int rp = (pan >= 64) ? 127 : pan * 2;
    *out_vl = (uint16_t)clamp_int((int)((int64_t)clamp_int(voll, 0, 127) * base_scale * lp * 0x3FFF /
                                        (127LL * 127 * 127 * 127 * 127)),
                                  0, 0x3FFF);
    *out_vr = (uint16_t)clamp_int((int)((int64_t)clamp_int(volr, 0, 127) * base_scale * rp * 0x3FFF /
                                        (127LL * 127 * 127 * 127 * 127)),
                                  0, 0x3FFF);
}

static long key_on_voice(int voice, short vabid, short prog, short tone,
                         short note, short fine, short voll, short volr,
                         short seq_id, short seq_ch) {
    VabSlot *v;
    VabTone *vt = NULL;
    int t;
    uint32_t start_addr;
    uint16_t pitch;
    uint16_t vl, vr;
    uint32_t off;

    if (voice < 0 || voice >= AC_MAX_VOICES) return -1;
    if (vabid < 0 || vabid >= AC_MAX_VABS || !g_vabs[vabid].used) return -1;
    if (prog < 0 || prog >= 128) return -1;

    v = &g_vabs[vabid];
    if (v->progs[prog].tones == 0) {
        return -1;
    }
    if (tone >= 0 && tone < 16) {
        vt = &v->tones[prog][tone];
    } else {
        for (t = 0; t < v->progs[prog].tones && t < 16; t++) {
            VabTone *cand = &v->tones[prog][t];
            if (cand->vag > 0 && cand->vag <= v->vs &&
                note >= cand->min_note && note <= cand->max_note) {
                vt = cand;
                tone = (short)t;
                break;
            }
        }
        if (!vt) {
            for (t = 0; t < v->progs[prog].tones && t < 16; t++) {
                if (v->tones[prog][t].vag > 0 && v->tones[prog][t].vag <= v->vs) {
                    vt = &v->tones[prog][t];
                    tone = (short)t;
                    break;
                }
            }
        }
    }
    if (!vt || vt->vag == 0 || vt->vag > v->vs) {
        return -1;
    }

    start_addr = v->spu_base + v->vag_off[vt->vag];
    if (start_addr >= PSXSPU_RAM_SIZE) {
        return -1;
    }

    pitch = calc_pitch(vt->center, vt->shift, note, fine);
    calc_voice_spu_vols(v, prog, vt, voll, volr, &vl, &vr);

    off = (uint32_t)voice * 16u;
    PsxSpu_Write16(off + 0, vl);
    PsxSpu_Write16(off + 2, vr);
    PsxSpu_Write16(off + 4, pitch);
    PsxSpu_Write16(off + 6, (uint16_t)(start_addr >> 3));
    PsxSpu_Write16(off + 8, vt->adsr1);
    PsxSpu_Write16(off + 10, vt->adsr2);

    set_voice_reverb(voice, (vt->mode & 4) ? 1 : 0);

    if (voice < 16) {
        PsxSpu_Write16(0x188, (uint16_t)(1u << voice));
    } else {
        PsxSpu_Write16(0x18A, (uint16_t)(1u << (voice - 16)));
    }

    g_voices[voice].active = 1;
    g_voices[voice].vabid = vabid;
    g_voices[voice].prog = prog;
    g_voices[voice].tone = tone;
    g_voices[voice].note = note;
    g_voices[voice].fine = fine;
    g_voices[voice].seq_id = seq_id;
    g_voices[voice].seq_ch = seq_ch;
    g_voices[voice].prior = vt->prior;
    g_voices[voice].age = ++g_voice_age;
    return voice;
}

long SsUtKeyOn(short vabid, short prog, short tone, short note, short fine, short voll, short volr) {
    int voice = pick_voice();
    return key_on_voice(voice, vabid, prog, tone, note, fine, voll, volr, -1, -1);
}

long SsUtKeyOnV(short voice, short vabid, short prog, short tone, short note, short fine, short voll, short volr) {
    return key_on_voice(voice, vabid, prog, tone, note, fine, voll, volr, -1, -1);
}

short SsUtKeyOffV(short voice) {
    if (voice < 0 || voice >= AC_MAX_VOICES) {
        return -1;
    }
    if (voice < 16) {
        PsxSpu_Write16(0x18C, (uint16_t)(1u << voice));
    } else {
        PsxSpu_Write16(0x18E, (uint16_t)(1u << (voice - 16)));
    }
    g_voices[voice].active = 0;
    g_voices[voice].seq_id = -1;
    return 0;
}

short SsUtSetVVol(short voice, short voll, short volr) {
    uint16_t l, r;
    if (voice < 0 || voice >= AC_MAX_VOICES) {
        return -1;
    }
    l = (uint16_t)((clamp_int(voll, 0, 127) * 0x3FFF) / 127);
    r = (uint16_t)((clamp_int(volr, 0, 127) * 0x3FFF) / 127);
    PsxSpu_Write16((uint32_t)voice * 16u + 0, l);
    PsxSpu_Write16((uint32_t)voice * 16u + 2, r);
    return 0;
}

short SsUtChangePitch(short voice, short vabid, short prog, short old_note, short old_fine, short new_note, short new_fine) {
    VabTone *vt;
    (void)old_note; (void)old_fine;
    if (voice < 0 || voice >= AC_MAX_VOICES) return -1;
    if (vabid < 0 || vabid >= AC_MAX_VABS || !g_vabs[vabid].used) return -1;
    if (prog < 0 || prog >= 128) return -1;
    if (!g_voices[voice].active || g_voices[voice].vabid != vabid || g_voices[voice].prog != prog) return -1;
    if (g_voices[voice].tone < 0 || g_voices[voice].tone >= 16) return -1;
    vt = &g_vabs[vabid].tones[prog][g_voices[voice].tone];
    PsxSpu_Write16((uint32_t)voice * 16u + 4, calc_pitch(vt->center, vt->shift, new_note, new_fine));
    g_voices[voice].note = new_note;
    g_voices[voice].fine = new_fine;
    return 0;
}

void SsUtAllKeyOff(short mode) {
    int i;
    (void)mode;
    for (i = 0; i < AC_MAX_VOICES; i++) {
        silence_voice(i);
        g_voices[i].vabid = -1;
    }
}

void SpuGetAllKeysStatus(char *status) {
    uint32_t endx = read_endx();
    int i;
    if (!status) {
        return;
    }
    for (i = 0; i < AC_MAX_VOICES; i++) {
        uint16_t envx = PsxSpu_Read16((uint32_t)i * 16u + 0xCu);
        int ended = (endx & (1u << i)) != 0;
        if (g_voices[i].active) {
            if (ended && envx == 0) {
                g_voices[i].active = 0;
                status[i] = 0;
            } else {
                status[i] = 1;
            }
        } else {
            status[i] = (envx > 0) ? 2 : 0;
        }
    }
}

/* --- Minimal pQES MIDI sequencer --- */

static uint32_t seq_read_vlq(SeqSlot *s) {
    uint32_t v = 0;
    int guard = 0;
    while (guard++ < 4) {
        uint8_t b = *s->cur++;
        v = (v << 7) | (b & 0x7Fu);
        if (!(b & 0x80u)) {
            break;
        }
    }
    return v;
}

static void seq_key_off_note(short seq_id, int ch, int note) {
    int v;
    for (v = 0; v < AC_MAX_VOICES; v++) {
        if (g_voices[v].active && g_voices[v].seq_id == seq_id &&
            g_voices[v].seq_ch == ch && g_voices[v].note == note) {
            SsUtKeyOffV((short)v);
        }
    }
}

static void seq_stop_voices(short seq_id) {
    int v;
    for (v = 0; v < AC_MAX_VOICES; v++) {
        if (g_voices[v].active && g_voices[v].seq_id == seq_id) {
            SsUtKeyOffV((short)v);
        }
    }
}

short SsSeqOpen(u_long *addr, short vab_id) {
    const uint8_t *p = (const uint8_t *)addr;
    int i, slot = -1;
    SeqSlot *s;

    if (!p || memcmp(p, "pQES", 4) != 0) {
        return -1;
    }
    for (i = 0; i < AC_MAX_SEQS; i++) {
        if (!g_seqs[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return -1;
    }
    s = &g_seqs[slot];
    memset(s, 0, sizeof(*s));
    s->used = 1;
    s->vabid = vab_id;
    s->voll = 127;
    s->volr = 127;
    s->resolution = rd_be16(p + 8);
    if (s->resolution == 0) s->resolution = 480;
    s->tempo = ((uint32_t)p[10] << 16) | ((uint32_t)p[11] << 8) | (uint32_t)p[12];
    if (s->tempo == 0) s->tempo = 500000;
    s->start = p + 15;
    s->cur = s->start;
    s->loop_ptr = s->start;
    s->need_delta = 1;
    for (i = 0; i < 16; i++) {
        s->ch[i].prog = (uint8_t)i;
        s->ch[i].vol = 127;
        s->ch[i].pan = 64;
        s->ch[i].bend = 0;
    }
    return (short)slot;
}

void SsSeqClose(short seq) {
    if (seq < 0 || seq >= AC_MAX_SEQS || !g_seqs[seq].used) {
        return;
    }
    seq_stop_voices(seq);
    memset(&g_seqs[seq], 0, sizeof(g_seqs[seq]));
}

void SsSeqPlay(short seq, char mode, short count) {
    SeqSlot *s;
    if (seq < 0 || seq >= AC_MAX_SEQS || !g_seqs[seq].used) {
        return;
    }
    s = &g_seqs[seq];
    if (mode == 0) {
        s->playing = 0;
        seq_stop_voices(seq);
        return;
    }
    s->loop_count = count;
    s->playing = 1;
    s->cur = s->start;
    s->loop_ptr = s->start;
    s->running_status = 0;
    s->tick_accum = 0.0;
    s->wait_ticks = 0;
    s->need_delta = 1;
}

void SsSeqStop(short seq) {
    if (seq < 0 || seq >= AC_MAX_SEQS || !g_seqs[seq].used) {
        return;
    }
    g_seqs[seq].playing = 0;
    seq_stop_voices(seq);
}

static void seq_update_voice_vols(short seq_id) {
    int v;
    SeqSlot *s;
    if (seq_id < 0 || seq_id >= AC_MAX_SEQS || !g_seqs[seq_id].used) {
        return;
    }
    s = &g_seqs[seq_id];
    for (v = 0; v < AC_MAX_VOICES; v++) {
        VoiceState *vs = &g_voices[v];
        int ch, pan, lp, rp;
        short voll, volr;
        uint16_t vl, vr;
        uint32_t off;
        VabSlot *vb;
        if (!vs->active || vs->seq_id != seq_id) {
            continue;
        }
        if (vs->vabid < 0 || vs->vabid >= AC_MAX_VABS || !g_vabs[vs->vabid].used) {
            continue;
        }
        if (vs->prog < 0 || vs->prog >= 128 || vs->tone < 0 || vs->tone >= 16) {
            continue;
        }
        ch = vs->seq_ch;
        if (ch < 0 || ch >= 16) {
            continue;
        }
        vb = &g_vabs[vs->vabid];
        pan = s->ch[ch].pan;
        lp = (pan <= 64) ? 127 : (127 - pan) * 2;
        rp = (pan >= 64) ? 127 : pan * 2;
        voll = (short)((int64_t)vs->note_vel * s->ch[ch].vol * s->voll * lp / (127LL * 127 * 127));
        volr = (short)((int64_t)vs->note_vel * s->ch[ch].vol * s->volr * rp / (127LL * 127 * 127));
        calc_voice_spu_vols(vb, vs->prog, &vb->tones[vs->prog][vs->tone], voll, volr, &vl, &vr);
        off = (uint32_t)v * 16u;
        PsxSpu_Write16(off + 0, vl);
        PsxSpu_Write16(off + 2, vr);
    }
}

void SsSeqSetVol(short seq, short voll, short volr) {
    if (seq < 0 || seq >= AC_MAX_SEQS || !g_seqs[seq].used) {
        return;
    }
    g_seqs[seq].voll = (short)clamp_int(voll, 0, 127);
    g_seqs[seq].volr = (short)clamp_int(volr, 0, 127);
    seq_update_voice_vols(seq);
}

static void seq_tick(short idx) {
    SeqSlot *s = &g_seqs[idx];
    double add_ticks;
    int events = 0;

    if (!s->used || !s->playing || !s->start) {
        return;
    }
    if (Host_MusicShouldMuteOrig()) {
        seq_stop_voices(idx);
        return;
    }
    add_ticks = ((1000000.0 / 60.0) * (double)s->resolution) / (double)(s->tempo ? s->tempo : 500000u);
    s->tick_accum += add_ticks;

    while (s->playing && events++ < 256) {
        uint8_t status, ev, ch;

        if (s->need_delta) {
            s->wait_ticks += seq_read_vlq(s);
            s->need_delta = 0;
        }
        if (s->tick_accum < (double)s->wait_ticks) {
            break;
        }
        s->tick_accum -= (double)s->wait_ticks;
        s->wait_ticks = 0;
        s->need_delta = 1;

        status = *s->cur;
        if (status & 0x80u) {
            s->cur++;
            if (status < 0xF0u) {
                s->running_status = status;
            }
        } else {
            status = s->running_status;
        }

        if (status == 0xFFu) {
            uint8_t meta = *s->cur++;
            if (meta == 0x2Fu) {
                (void)*s->cur++;
                if (s->loop_count == 0) {
                    s->cur = s->loop_ptr ? s->loop_ptr : s->start;
                    s->running_status = 0;
                    s->wait_ticks = 0;
                    s->need_delta = 1;
                    continue;
                } else if (s->loop_count > 1) {
                    s->loop_count--;
                    s->cur = s->loop_ptr ? s->loop_ptr : s->start;
                    s->running_status = 0;
                    s->wait_ticks = 0;
                    s->need_delta = 1;
                    continue;
                } else {
                    s->playing = 0;
                    seq_stop_voices(idx);
                    break;
                }
            } else if (meta == 0x51u) {
                s->tempo = ((uint32_t)s->cur[0] << 16) | ((uint32_t)s->cur[1] << 8) | (uint32_t)s->cur[2];
                if (s->tempo == 0) s->tempo = 500000;
                s->cur += 3;
            } else {
                uint32_t len = seq_read_vlq(s);
                s->cur += len;
            }
            continue;
        }

        ev = (uint8_t)(status & 0xF0u);
        ch = (uint8_t)(status & 0x0Fu);
        switch (ev) {
        case 0x80u: {
            uint8_t note = *s->cur++;
            (void)*s->cur++;
            seq_key_off_note(idx, ch, note);
            break;
        }
        case 0x90u: {
            uint8_t note = *s->cur++;
            uint8_t vel = *s->cur++;
            if (vel == 0) {
                seq_key_off_note(idx, ch, note);
            } else {
                int pan = s->ch[ch].pan;
                int lp = (pan <= 64) ? 127 : (127 - pan) * 2;
                int rp = (pan >= 64) ? 127 : pan * 2;
                short vl = (short)((int64_t)vel * s->ch[ch].vol * s->voll * lp / (127LL * 127 * 127));
                short vr = (short)((int64_t)vel * s->ch[ch].vol * s->volr * rp / (127LL * 127 * 127));
                int prog = s->ch[ch].prog;
                if (s->vabid >= 0 && s->vabid < AC_MAX_VABS && g_vabs[s->vabid].used && prog < 128) {
                    VabSlot *vb = &g_vabs[s->vabid];
                    int t, max_t = vb->progs[prog].tones;
                    if (max_t > 16) max_t = 16;
                    for (t = 0; t < max_t; t++) {
                        VabTone *vt = &vb->tones[prog][t];
                        if (vt->vag > 0 && vt->vag <= vb->vs &&
                            note >= vt->min_note && note <= vt->max_note) {
                            int v = pick_voice();
                            if (key_on_voice(v, s->vabid, (short)prog, (short)t, note, 0, vl, vr, idx, ch) >= 0) {
                                g_voices[v].note_vel = vel;
                            }
                        }
                    }
                }
            }
            break;
        }
        case 0xA0u:
            s->cur += 2;
            break;
        case 0xB0u: {
            uint8_t cc = *s->cur++;
            uint8_t val = *s->cur++;
            if (cc == 7) {
                s->ch[ch].vol = val;
                seq_update_voice_vols(idx);
            } else if (cc == 10) {
                s->ch[ch].pan = val;
                seq_update_voice_vols(idx);
            } else if (cc == 99) s->loop_ptr = s->cur;
            else if (cc == 100 && s->loop_ptr) {
                if (s->loop_count == 0) {
                    s->cur = s->loop_ptr;
                    s->running_status = 0;
                    s->wait_ticks = 0;
                    s->need_delta = 1;
                }
            }
            break;
        }
        case 0xC0u:
            s->ch[ch].prog = *s->cur++;
            break;
        case 0xD0u:
            s->cur += 1;
            break;
        case 0xE0u: {
            uint8_t lsb = *s->cur++;
            uint8_t msb = *s->cur++;
            s->ch[ch].bend = (int16_t)(((int)msb << 7 | lsb) - 8192);
            break;
        }
        default:
            s->playing = 0;
            break;
        }
    }
    (void)rd_be32;
}

short SsSepOpen(u_long *addr, short vab_id, short seq_num) {
    (void)seq_num;
    return SsSeqOpen(addr, vab_id);
}
void SsSepClose(short sep_access_num) { SsSeqClose(sep_access_num); }
void SsSepPlay(short sep_access_num, short seq_num, char play_mode, short l_count) {
    (void)seq_num;
    SsSeqPlay(sep_access_num, play_mode, l_count);
}
void SsSepStop(short sep_access_num, short seq_num) {
    (void)seq_num;
    SsSeqStop(sep_access_num);
}
void SsSepSetVol(short sep_access_num, short seq_num, short voll, short volr) {
    (void)seq_num;
    SsSeqSetVol(sep_access_num, voll, volr);
}

void Snd_HwVBlank(void) {
    short i;
    for (i = 0; i < AC_MAX_SEQS; i++) {
        if (g_seqs[i].used && g_seqs[i].playing) {
            seq_tick(i);
        }
    }
}

int Snd_SamplesUntilSeqTick(void) {
    int rem = AC_SEQ_TICK_SAMPLES - g_seq_sample_accum;
    return rem > 0 ? rem : 1;
}

void Snd_StepSamples(int frames) {
    if (frames <= 0) {
        return;
    }
    g_seq_sample_accum += frames;
    while (g_seq_sample_accum >= AC_SEQ_TICK_SAMPLES) {
        g_seq_sample_accum -= AC_SEQ_TICK_SAMPLES;
        Snd_HwVBlank();
    }
}
