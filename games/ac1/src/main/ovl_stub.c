#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "host/card.h"
#include "host/host.h"
#include "main.h"
#include "psyq/libapi.h"

/* 1 KB PS1 Scratchpad RAM (0x1F800000..0x1F8003FF) backed by low BSS. */
u8 Ac1_Scratchpad[0x400] __attribute__((aligned(16)));

_Static_assert(sizeof(Elem80015D80) == 12, "Elem80015D80 must match PS1 size (12)");
_Static_assert(sizeof(Elem80015D80) == sizeof(Elem80015D80b), "Elem80015D80 layout mismatch");
_Static_assert(sizeof(Elem8004C840) == 8, "Elem8004C840 must match PS1 size (8)");
_Static_assert(sizeof(Elem80015580) == 0x28, "Elem80015580 must match PS1 size (0x28)");
_Static_assert(sizeof(CdQueue) == 8, "CdQueue must match PS1 size (8)");

/* PsyQ libc wrappers called by AC1 main and overlays. */
void *func_8002A480(void *dst, const void *src, unsigned int n) {
    return memcpy(dst, src, n);
}

void *func_8002A490(void *dst, int val, unsigned int n) {
    return memset(dst, val, n);
}

char *func_8002A470(char *dst, char *src) {
    return strcpy(dst, src);
}

/* Virtual memory-card / SIO open(): bu00:/bu10: go to host/card.c, others return -1. */
int psyq_open(const char *path, int flags) {
    return Host_CardOpen(path, flags);
}

/* PS1 BIOS A0:2F rand() / A0:30 srand() (15-bit LCG, range 0..0x7FFF). */
static u32 g_psx_rand_seed = 1u;

void psyq_srand(unsigned int seed) {
    g_psx_rand_seed = (u32)seed;
}

int psyq_rand(void) {
    g_psx_rand_seed = g_psx_rand_seed * 1103515245u + 12345u;
    return (int)((g_psx_rand_seed >> 16) & 0x7FFFu);
}

/* BIOS A0:30 srand(). */
void func_8002A4B0(u32 seed) {
    psyq_srand(seed);
}

/* BIOS B0:09 CloseEvent() — calling TestEvent here leaked all event slots and froze the Save/Load menu. */
s32 func_80029AD0(s32 ev) {
    return CloseEvent(ev);
}

s32 func_80029B70(s32 fd, u8 *buf, s32 len) {
    return Host_CardRead(fd, buf, len);
}

s32 func_80029B80(s32 fd, const u8 *buf, s32 len) {
    return Host_CardWrite(fd, buf, len);
}

void func_80029B90(s32 fd) {
    Host_CardClose(fd);
}

s32 func_80029BA0(char *dev) {
    return Host_CardFormat(dev);
}

void *func_80029BB0(char *name, void *dir) {
    return Host_CardFirstFile(name, dir);
}

void *func_80029BC0(void *dir) {
    return Host_CardNextFile(dir);
}

/* _card_info: report card present & ready (event spec 4 -> func_80068828 returns 0). */
void func_80016EE8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 4);
}

/* _card_load: report card present & ready (event spec 4 -> func_80068828 returns 0). */
void func_80016EF8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 4);
}

/* Forward declarations for compiled VS overlays. */
void Ac1_RelocateFdat204(void);
void Ac1_RelocateFdat160(void);
void Ac1_RelocateFdat162(void);
void Ac1_RelocateFdat164(void);
void Ac1_RelocateFdat166(void);
s32 func_8004BF3C(void);

/* Mission overlay relocations for compiled mission scripts. */
void Ac1_RelocateMission(u8 mission_id) {
    if (mission_id == 0) {
        Ac1_RelocateFdat000();
    } else if (mission_id == 0x46) {
        Ac1_RelocateFdat140();
    } else {
        printf("[ac1] WARNING: mission overlay 0x%02X not yet compiled\n", (unsigned)mission_id);
        fflush(stdout);
    }
}

/* VS arena overlay relocations (FDAT_168 is identical to FDAT_166). */
void Ac1_RelocateVsStage(u8 stage_id) {
    switch (stage_id) {
    case 0x50:
        Ac1_RelocateFdat160();
        break;
    case 0x51:
        Ac1_RelocateFdat162();
        break;
    case 0x52:
        Ac1_RelocateFdat164();
        break;
    case 0x53:
    case 0x54:
        Ac1_RelocateFdat166();
        break;
    default:
        printf("[ac1] WARNING: VS stage overlay 0x%02X not yet compiled\n", (unsigned)stage_id);
        fflush(stdout);
        break;
    }
}

/* Virtual carrier translation so analog stick bindings work without altering retail action bit tests. */
static u32 s_keymap_src[2][12];
static u16 s_keymap_carrier[2][12];
static u8 s_keymap_has_ls[2];
static u8 s_keymap_has_rs[2];
static u8 s_keymap_init[2];

static u16 ac1_phys_buttons(int player) {
    u16 raw = Host_PadRawButtons(player);
    return (u16)((raw << 8) | (raw >> 8));
}

static s32 ac1_isqrt(u32 n) {
    u32 x = n;
    u32 c = 0;
    u32 d = 1u << 30;

    while (d > x) {
        d >>= 2;
    }
    while (d != 0) {
        if (x >= c + d) {
            x -= c + d;
            c = (c >> 1) + d;
        } else {
            c >>= 1;
        }
        d >>= 2;
    }
    return (s32)c;
}

void Ac1_ApplyKeymap(int player, const u32 src[12], u16 dst[12]) {
    static const u8 k_cfg_for_slot[12] = { 0, 1, 2, 3, 10, 9, 11, 8, 4, 6, 5, 7 };
    static const u16 k_pool[14] = {
        0x0200u, 0x0400u, 0x0001u, 0x0002u, 0x0004u, 0x0008u, 0x0010u,
        0x0020u, 0x0040u, 0x0080u, 0x1000u, 0x2000u, 0x4000u, 0x8000u,
    };
    u16 used = 0;
    u8 has_ls = 0;
    u8 has_rs = 0;
    int i;

    if (player != 0 && player != 1) {
        return;
    }
    for (i = 0; i < 12; i++) {
        s_keymap_src[player][i] = src[i];
        s_keymap_carrier[player][i] = 0;
        if (src[i] & 0xFFFFu) {
            u16 bit = (u16)(src[i] & 0xFFFFu);
            s_keymap_carrier[player][i] = bit;
            used |= bit;
        }
    }
    for (i = 0; i < 12; i++) {
        if (src[i] & AC_KEY_ANALOG_MASK) {
            int k;
            if (src[i] & AC_KEY_LS_MASK) {
                has_ls = 1;
            }
            if (src[i] & AC_KEY_RS_MASK) {
                has_rs = 1;
            }
            for (k = 0; k < 14; k++) {
                if (!(used & k_pool[k])) {
                    s_keymap_carrier[player][i] = k_pool[k];
                    used |= k_pool[k];
                    break;
                }
            }
        }
    }
    for (i = 0; i < 12; i++) {
        dst[i] = s_keymap_carrier[player][k_cfg_for_slot[i]];
    }
    s_keymap_has_ls[player] = has_ls;
    s_keymap_has_rs[player] = has_rs;
    s_keymap_init[player] = 1;
}

u16 Ac1_TranslatePad(int player, u16 raw_btns) {
    u16 phys;
    u32 ls, rs;
    u16 out;
    int i;

    if ((player != 0 && player != 1) || !s_keymap_init[player]) {
        return raw_btns;
    }
    if (raw_btns & 0x0800u) {
        return raw_btns;
    }
    phys = ac1_phys_buttons(player);
    ls = Host_PadLeftStick(player);
    rs = Host_PadRightStick(player);
    if (!s_keymap_has_ls[player]) {
        if (ls & AC_KEY_LS_UP)    phys |= 0x1000u;
        if (ls & AC_KEY_LS_RIGHT) phys |= 0x2000u;
        if (ls & AC_KEY_LS_DOWN)  phys |= 0x4000u;
        if (ls & AC_KEY_LS_LEFT)  phys |= 0x8000u;
    }
    out = (u16)(phys & 0x0900u);
    for (i = 0; i < 12; i++) {
        u32 bind = s_keymap_src[player][i];
        if ((bind & 0xFFFFu) && (phys & (u16)bind)) {
            out |= s_keymap_carrier[player][i];
        } else if ((bind & AC_KEY_LS_MASK) && (ls & bind)) {
            out |= s_keymap_carrier[player][i];
        } else if ((bind & AC_KEY_RS_MASK) && (rs & bind)) {
            out |= s_keymap_carrier[player][i];
        }
    }
    return out;
}

s32 Ac1_ActionStrength(int player, int slot, u16 active_btns) {
    u32 bind;
    int ax = 0, ay = 0;
    s32 val = 0;

    if ((player != 0 && player != 1) || slot < 0 || slot >= 12 || !s_keymap_init[player]) {
        return 0;
    }
    if (!(active_btns & s_keymap_carrier[player][slot])) {
        return 0;
    }
    bind = s_keymap_src[player][slot];
    if (bind & AC_KEY_LS_MASK) {
        Host_PadStickAxes(player, 0, &ax, &ay);
        if (bind == AC_KEY_LS_UP)         val = -ay;
        else if (bind == AC_KEY_LS_DOWN)  val = ay;
        else if (bind == AC_KEY_LS_LEFT)  val = -ax;
        else if (bind == AC_KEY_LS_RIGHT) val = ax;
        return (val > 0) ? val : 0;
    }
    if (bind & AC_KEY_RS_MASK) {
        Host_PadStickAxes(player, 1, &ax, &ay);
        if (bind == AC_KEY_RS_UP)         val = -ay;
        else if (bind == AC_KEY_RS_DOWN)  val = ay;
        else if (bind == AC_KEY_RS_LEFT)  val = -ax;
        else if (bind == AC_KEY_RS_RIGHT) val = ax;
        return (val > 0) ? val : 0;
    }
    if (!s_keymap_has_ls[player] && (bind & 0xF000u)) {
        if (ac1_phys_buttons(player) & (u16)bind) {
            return 4096;
        }
        Host_PadStickAxes(player, 0, &ax, &ay);
        if (bind == 0x1000u)      val = -ay;
        else if (bind == 0x4000u) val = ay;
        else if (bind == 0x8000u) val = -ax;
        else if (bind == 0x2000u) val = ax;
        return (val > 0) ? val : 0;
    }
    return 4096;
}

s32 Ac1_ActionAxis(int player, int pos_slot, int neg_slot, u16 active_btns) {
    s32 v = Ac1_ActionStrength(player, pos_slot, active_btns)
          - Ac1_ActionStrength(player, neg_slot, active_btns);
    if (v > 4096) v = 4096;
    if (v < -4096) v = -4096;
    return v;
}

s32 Ac1_MoveVector(int player, u16 active_btns, s32 *out_fwd, s32 *out_left, int *out_analog) {
    static const int k_move_slots[4] = { 0, 1, 4, 5 };
    s32 fwd = Ac1_ActionAxis(player, 0, 1, active_btns);
    s32 left = Ac1_ActionAxis(player, 4, 5, active_btns);
    u32 mag_sq = (u32)(fwd * fwd + left * left);
    s32 mag = ac1_isqrt(mag_sq);
    int is_analog = 0;
    u16 phys = 0;
    int i;

    if (player == 0 || player == 1) {
        phys = ac1_phys_buttons(player);
        for (i = 0; i < 4; i++) {
            int s = k_move_slots[i];
            u32 bind = s_keymap_src[player][s];
            if (!(active_btns & s_keymap_carrier[player][s])) {
                continue;
            }
            if (bind & AC_KEY_ANALOG_MASK) {
                is_analog = 1;
                break;
            }
            if (!s_keymap_has_ls[player] && (bind & 0xF000u) && !(phys & (u16)bind)) {
                is_analog = 1;
                break;
            }
        }
    }
    if (mag > 4096) {
        fwd = (fwd * 4096) / mag;
        left = (left * 4096) / mag;
        mag = 4096;
    }
    if (out_fwd) *out_fwd = fwd;
    if (out_left) *out_left = left;
    if (out_analog) *out_analog = is_analog;
    return mag;
}

void Ac1_SwapKeymaps(void) {
    int i;
    u8 tmp;

    for (i = 0; i < 12; i++) {
        u32 ts = s_keymap_src[0][i];
        u16 tc = s_keymap_carrier[0][i];
        s_keymap_src[0][i] = s_keymap_src[1][i];
        s_keymap_src[1][i] = ts;
        s_keymap_carrier[0][i] = s_keymap_carrier[1][i];
        s_keymap_carrier[1][i] = tc;
    }
    tmp = s_keymap_has_ls[0];
    s_keymap_has_ls[0] = s_keymap_has_ls[1];
    s_keymap_has_ls[1] = tmp;
    tmp = s_keymap_has_rs[0];
    s_keymap_has_rs[0] = s_keymap_has_rs[1];
    s_keymap_has_rs[1] = tmp;
    tmp = s_keymap_init[0];
    s_keymap_init[0] = s_keymap_init[1];
    s_keymap_init[1] = tmp;
}

/* Mode overlays: FDAT_202 (mode 0) runs missions; FDAT_204 (mode 2) runs split-screen 2P VS. */
s32 Ac1_RunModeOverlay(s32 mode) {
    u8 mission_id = D_800411F8;
    if (mode == 0 && (mission_id == 0 || mission_id == 0x46)) {
        const char *name = (mission_id == 0x46) ? "AC Test" : "Raven Test";
        printf("[ac1] launching FDAT_202 (mission 0x%02X: %s)\n", (unsigned)mission_id, name);
        fflush(stdout);
        Ac1_RelocateFdat202();
        return func_8004C340();
    }
    if (mode == 2 && mission_id >= 0x50 && mission_id <= 0x54) {
        printf("[ac1] launching FDAT_204 (split-screen VS stage 0x%02X)\n", (unsigned)mission_id);
        fflush(stdout);
        Ac1_RelocateFdat204();
        return func_8004BF3C();
    }
    printf("[ac1] mode overlay %d (mission 0x%02X) not yet compiled; returning to menu\n",
           mode, (unsigned)mission_id);
    fflush(stdout);
    return 0;
}
