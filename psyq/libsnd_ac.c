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
#define AC_SPU_RAM_END  0x6FF00u /* keep 0x70000..0x7FFFF clear for reverb if ever enabled */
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
static short g_reverb_l, g_reverb_r;
static int g_seq_sample_accum;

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
        uint32_t next_end = AC_SPU_RAM_END;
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
    /* Keep reverb master write (bit 7) off unless ESA is safely >= 0x70000 >> 3. */
    if ((v & 0x0080u) && PsxSpu_Read16(0x1A2) < (0x70000u >> 3)) {
        v &= (uint16_t)~0x0080u;
    }
    g_spucnt = v;
    PsxSpu_Write16(0x1AA, v);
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
    g_reverb_l = g_reverb_r = 0;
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
    PsxSpu_Write16(0x1A2, (uint16_t)(0x70000u >> 3)); /* keep reverb work area above VAB memory */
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
    PsxSpu_Write16(0x180, 0);
    PsxSpu_Write16(0x182, 0);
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

void SsSetMVol(short voll, short volr) {
    int l127 = clamp_int(voll, 0, 127);
    int r127 = clamp_int(volr, 0, 127);
    uint16_t l = (uint16_t)((l127 * 0x3FFF) / 127);
    uint16_t r = (uint16_t)((r127 * 0x3FFF) / 127);
    PsxSpu_Write16(0x180, l);
    PsxSpu_Write16(0x182, r);
    Host_MusicSetGameMasterVol((l127 + r127) / 2);
}

void SsSetRVol(short voll, short volr) {
    /* Reverb preset registers (0x1C0..0x1FE) are not configured, so nonzero reverb output volume
     * would pass raw SPU RAM through the APF and produce shrill noise on transitions. */
    g_reverb_l = voll;
    g_reverb_r = volr;
    PsxSpu_Write16(0x184, 0);
    PsxSpu_Write16(0x186, 0);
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
    g_reverb_type = type;
    return type;
}

short SsUtSetReverbDepth(short ldepth, short rdepth) {
    g_reverb_l = ldepth;
    g_reverb_r = rdepth;
    (void)g_reverb_type;
    return 0;
}

short SsUtSetReverbDelay(short delay) {
    (void)delay;
    return 0;
}

short SsUtSetReverbFeedback(short feedback) {
    (void)feedback;
    return 0;
}

void SsUtReverbOn(void) {
    /* Keep reverb write safely gated by spu_write_cnt so VAB data is never overwritten. */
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
    int i, oldest = 0;
    uint32_t best_age = 0xFFFFFFFFu;

    for (i = 0; i < AC_MAX_VOICES; i++) {
        if (!g_voices[i].active || (endx & (1u << i))) {
            return i;
        }
    }
    for (i = 0; i < AC_MAX_VOICES; i++) {
        if (g_voices[i].age < best_age) {
            best_age = g_voices[i].age;
            oldest = i;
        }
    }
    return oldest;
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
