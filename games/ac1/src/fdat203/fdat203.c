#include "common.h"
#include "fdat203.h"
#include "psyq_gte.h"
#include "gte.h"
#include "render.h"
#ifdef AC_PIE
#define AC1_DSCRATCH_OT ((u32 *)Ps1_PtrUnwrap(DSCRATCH->ot))
#else
#define AC1_DSCRATCH_OT (DSCRATCH->ot)
#endif
#ifdef AC_NATIVE
#include <stdarg.h>
#include "host/config.h"
#include "host/host.h"
#include "host/interp.h"
#include "host/rollback.h"
#include "host/sio_lan.h"
#include "psyq/libapi.h"
#include "psyq/ps1mem.h"
#include "backend/psxgpu_hd.h"
#include "ac1_pgxp_vtx.h"
#include "ac1_mods.h"
static inline int fdat203_unlock_draw_dist(void) {
    return Host_Config()->unlock_draw_distance != 0;
}
static inline void *fdat203_safe_ot(void *slot) {
    u32 *base = gRenderGlobal.ot;
    u32 *p = (u32 *)slot;
    if (base == NULL) return slot;
    if (p < base) return base;
    if (p > base + 0x1FFF) return base + 0x1FFE;
    return slot;
}
static inline void fdat203_add_prim(void *ot, void *p) {
    void *safe_ot = fdat203_safe_ot(ot);
    setaddr(p, getaddr(safe_ot));
    setaddr(safe_ot, p);
    Pgxp_TagPacket(safe_ot, p);
}
#undef addPrim
#define addPrim(ot, p) fdat203_add_prim((ot), (p))
u32 psyq_rand_get_seed(void);
void psyq_rand_set_seed(u32 seed);
static inline s32 fdat203_wide_margin(void) {
    return PsxHd_Margin(320);
}
static inline s32 fdat203_ui_margin(void) {
    return Host_UiMargin(320);
}
static inline Vec2s fdat203_ui_pos(const void *pos, s32 dx) {
    Vec2s p = *(const Vec2s *)pos;
    p.x = (s16)(p.x + dx);
    return p;
}
static int g_fdat203_subframe;
static int g_fdat203_flush_sfx = 1;
static int g_fdat203_end_tick = 1;
static int g_fdat203_vsync_mode = 0;
static int g_fdat203_compass_preupdated;
static int g_fdat203_rb_active;
static int g_fdat203_resim;
static AcRbInput g_fdat203_rb_local_in;
static AcRbInput g_fdat203_rb_remote_in;
static s32 g_fdat203_walk_speed_q8[2];
static u8 g_fdat203_walk_analog[2];
static void fdat203_reset_interp(void);
static void fdat203_resim_render_bookkeeping(CamPose *cam, int commit_interp);
#ifdef AC_PIE
#ifndef Ac1_Scratchpad
#define Ac1_Scratchpad (*(u8 (*)[0x400])Ps1_Scratchpad)
#endif
#else
extern u8 Ac1_Scratchpad[];
#endif
void Ac1_RelocateLinkStage(u8 stage_id);
u16 Ac1_TranslatePad(int player, u16 raw_btns);
s32 Ac1_ActionAxis(int player, int pos_slot, int neg_slot, u16 active_btns);
s32 Ac1_MoveVector(int player, u16 active_btns, s32 *out_fwd, s32 *out_left, int *out_analog);
void func_80062020(CamPose *cam);
void func_8004C938(void);
void func_8004D184(SVECTOR *cam);
void func_8004D1D0(s32 arg0, s32 arg1);
void func_8004FE84(void);
void func_80050AF0(SVECTOR *pos, u8 *up, u8 *base, u8 *down, s32 sn, s32 cs);
void func_80053244(s32 arg0, s32 *arg1);
void func_80056354(void);
void func_80056450(void);
void func_800564CC(u8 *src);
void func_80056668(s32 x, s32 y, s32 arg2, s32 arg3, s32 mode, s32 w, s32 h);
void func_80056D5C(void);
void func_80057390(u16 arg0, Sub80053304 *arg1);
void func_80057964(s32 n);
void func_8005ABC0(TmdObj *obj, s32 palette, s32 otOfs);
void func_8005DFF8(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *col, s32 z, s32 abr);
void func_80060374(void *pos, SprTex *tex, s32 flip, s32 *rgb, s32 depth, s32 arg5);
void func_800614C8(s32 view);
void func_80062E78(DrawPart *p);
void func_80063088(TmdObj *obj, s32 palette, s32 otOfs);
void func_80063AC8(long *opz, long sxy0, long sxy1, long sxy2);
void func_80063AEC(SVECTOR *v0, CVECTOR *rgb);
void func_80063B0C(long p);
void func_80063B24(u16 idx, s32 otOfs);
void func_800640DC(u16 arg0, s32 arg1, s32 arg2, u16 arg3, s32 arg4);
void func_80064E8C(ModelInst *model, ModelInfo *info, s32 otOfs, s32 lights, u16 mask, s32 extra, s32 base);
s32 func_80066950(VolObj *obj, s32 n);
s32 func_80066F54(SVECTOR *p, s32 rxz, s32 ry);
void func_8006735C(u16 idx);
void func_800681B8(u16 idx, s32 palette);
void func_800693A4(DivEntry *e);
void func_80069C8C(DivEntry *e);
void func_8006A55C(DivEntry *e);
void func_8006B0D0(DivEntry *e);
void func_8006BA20(DivEntry *e);
void func_8006C560(DivEntry *e);
void func_8006CE7C(void);
void func_8006CF18(void);
void func_8006D1A0(Obj8006D0DC *arg0, s32 arg1);
void func_8006E3AC(long sxy0, long sxy1, long sxy2, long *opz);
void func_8006E684(s32 code, BoxObj *o);
void func_8006E764(Obj8006E5B8 *arg0);
s32 func_8006EB24(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006EBC0(BoxObj *q, SVECTOR *box, SVECTOR *dir);
void func_8006EDB4(Sub8004F1D4 *arg0, Sub8004F1D4 *arg1, s32 arg2);
void func_8006EE98(Obj8006FB14 *arg0);
s32 func_8006EEF0(u32 *bits, ...);
u32 func_8006FDDC(Obj8006FD84 *g, s32 *a, SVECTOR *box);
void func_80071198(u8 *data, u32 size);
void func_80072488(void);
void func_8007256C(u16 *arg0);
void func_800726D0(s32 *arg0);
void func_80072A30(void);
void func_80072B40(BlockSlot *slot, s32 *src, s32 i);
void func_80072BDC(u16 *src);
void func_80072C34(void);
void func_800781BC(void);
void func_8007D704(Actor *a);
void func_8007F958(Obj800732FC *arg0);
void func_8008182C(Obj800732FC *arg0);
void func_800818C0(void);
void func_80081C9C(s16 *out);
void func_8008223C(void);
Obj80085500 * func_800846C0(uptr arg0, uptr arg1, SVECTOR *arg2, s32 arg3, Vec2s *arg4, s32 arg5);
Obj80085500 * func_80084B44(s32 arg0, Vec3s *pos, SVECTOR *arg2, SVECTOR *dir, s32 speed, s32 arg5, s32 arg6, CVECTOR *col, s32 arg8, s32 arg9, s32 arg10, s32 *arg11, s32 *arg12, s32 jitter, s32 snd);
Obj80085500 * func_80084D98(s32 arg0, Vec3s *pos, Sub8004F1D4 *arg2, SVECTOR *dir, s32 speed, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 *arg10, s32 *arg11, s32 jitter, s32 snd);
Obj80085500 * func_80084F94(uptr arg0, Vec3s *pos, uptr arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind, s32 arg7, void *target);
Obj80085500 * func_800850F4(s32 arg0, Vec3s *pos, Sub8004F1D4 *arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind, s32 life);
void * func_8008539C(s32 arg0, void *arg1, SVECTOR *arg2, s32 arg3, s32 arg4, CVECTOR *arg5, CVECTOR *arg6, SVECTOR *arg7, SVECTOR *arg8, s32 arg9);
void func_8008569C(s32 arg0, SVECTOR *pos, s32 spread, s32 n, s32 *spec);
Obj80085500 * func_80085784(uptr arg0, uptr arg1, s32 arg2, s32 row, s32 scale);
Obj80085500 * func_80085870(uptr arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
Obj80085500 * func_80085BCC(uptr arg0, uptr arg1, s32 arg2, s32 angle, s32 rate, SVECTOR *vel, SVECTOR *acc, CVECTOR *col, CVECTOR *dcol);
void func_800865D8(void);
Obj80085500 * func_80086A98(uptr arg0, Sub8004F1D4 *at, uptr arg2, Vec3s *pos, s32 kind, s32 arg5, SVECTOR *rot);
Obj80085500 * func_800870B8(s32 arg0, Sub8004F1D4 *at, SVECTOR *dir, Vec3s *pos, s32 arg4, s32 kind);
Obj80085500 * func_80087660(s32 arg0, Sub8004F1D4 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind);
Obj80085500 * func_80087E08(s32 arg0, Sub8004F1D4 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind, s32 arg6, SVECTOR *arg7);
Obj80085500 * func_80088A90(uptr pos, SVECTOR *v);
void func_80088C28(Obj8007618C *arg0, s32 arg1, ...);
void func_80088F84(void);
s32 func_8008920C(SVECTOR *pos, SVECTOR *rot);
void func_80089558(void);
#endif

s32 func_8004BE10(void) {
    if (func_80016278(D_800895C4) >= 300) {
        D_800895C8 = 1;
        return 0;
    }
    return 1;
}

void func_8004BE54(void) {
    D_800895C8 = 0;
    func_800309A8(4, 0, func_8004BE10);
}

void func_8004BE88(void) {
    func_800309A8(4, 0, NULL);
}

s32 func_8004BEB0(void) {
    volatile u8 *st;
    volatile u8 *q;

    D_800895C4 = func_8001628C();
    st = &D_8004A28C;
    if (*st != 'R') {
        q = st + 7;
        do {
            if (*q == 'C') {
                return 1;
            }
            if (func_80016278(D_800895C4) >= 300) {
                D_800895C8 = 1;
                return 0;
            }
        } while (q[-7] != 'R');
    }
    return 1;
}

void func_8004BF6C(s32 arg0) {
    D_8019B48C = arg0;
    if (D_8019B490 == 0) {
        D_8019B490 = 0x5A;
    }
}

/* A player's flags (the u16 at 0x10, written as element 8 of its u16s, as in FDAT_204's main loop), the rounds it has
   won (bits at 0x390) and its AC (0x394). PL_ takes D_80040FA0[]'s index, P_ a player pointer. */
#define PL_FLAGS(i) (((u16 *)&D_80040FA0[i])[8])
#define PL_PAD(i) (((s32 *)&D_80040FA0[i])[0])
#define PL_PADOLD(i) (((s32 *)&D_80040FA0[i])[1])
#define P_FLAGS(p) (((u16 *)(p))[8])
#define P_ROUNDS(p) (((u8 *)(p))[0x390])
#ifdef AC_PIE
#define P_AC(p) ((Actor *)Ps1_PtrUnwrap(((Obj800781F0 *)(p))->unk394))
#else
#define P_AC(p) ((Actor *)((Obj800781F0 *)(p))->unk394)
#endif
#define P1 ((Obj800781F0 *)D_80039D30)
#define P2 ((Obj800781F0 *)D_80039D34)

#ifdef AC_NATIVE
typedef struct {
    u8 ps1_ram[PS1_RAM_SIZE];
    u32 rand_seed;
    s32 loop_t;
    s32 loop_ret;
    SVECTOR loop_cam[2];
    s32 walk_speed_q8[2];
    u8 walk_analog[2];
    u8 scratchpad[0x400];
} Fdat203Snapshot;

static void fdat203_save_snapshot(void *dst, s32 loop_t, s32 loop_ret, const SVECTOR cam[2]) {
    Fdat203Snapshot *s = (Fdat203Snapshot *)dst;
    if (!s) {
        return;
    }
    memcpy(s->ps1_ram, Ps1_Ram, PS1_RAM_SIZE);
    s->rand_seed = psyq_rand_get_seed();
    s->loop_t = loop_t;
    s->loop_ret = loop_ret;
    s->loop_cam[0] = cam[0];
    s->loop_cam[1] = cam[1];
    s->walk_speed_q8[0] = g_fdat203_walk_speed_q8[0];
    s->walk_speed_q8[1] = g_fdat203_walk_speed_q8[1];
    s->walk_analog[0] = g_fdat203_walk_analog[0];
    s->walk_analog[1] = g_fdat203_walk_analog[1];
    memcpy(s->scratchpad, Ac1_Scratchpad, sizeof(s->scratchpad));
}

static void fdat203_restore_snapshot(const void *src, s32 *loop_t, s32 *loop_ret, SVECTOR cam[2]) {
    const Fdat203Snapshot *s = (const Fdat203Snapshot *)src;
    u8 keep_vblank[4];
    u8 keep_pad[16];
    u8 keep_audio_ctrl[0x30];
    u8 keep_snd_slots[23 * sizeof(SndSlot)];
    u8 keep_rcnt[4];
    if (!s) {
        return;
    }
    memcpy(keep_vblank, PS1_RAM(0x49F94u), sizeof(keep_vblank));
    memcpy(keep_pad, PS1_RAM(0x4A268u), sizeof(keep_pad));
    memcpy(keep_audio_ctrl, PS1_RAM(0x41BA0u), sizeof(keep_audio_ctrl));
    memcpy(keep_snd_slots, D_80041DE0, sizeof(keep_snd_slots));
    memcpy(keep_rcnt, &D_801A3D98, sizeof(keep_rcnt));

    memcpy(Ps1_Ram, s->ps1_ram, PS1_RAM_SIZE);

    memcpy(PS1_RAM(0x49F94u), keep_vblank, sizeof(keep_vblank));
    memcpy(PS1_RAM(0x4A268u), keep_pad, sizeof(keep_pad));
    memcpy(PS1_RAM(0x41BA0u), keep_audio_ctrl, sizeof(keep_audio_ctrl));
    memcpy(D_80041DE0, keep_snd_slots, sizeof(keep_snd_slots));
    memcpy(&D_801A3D98, keep_rcnt, sizeof(keep_rcnt));

    psyq_rand_set_seed(s->rand_seed);
    *loop_t = s->loop_t;
    *loop_ret = s->loop_ret;
    cam[0] = s->loop_cam[0];
    cam[1] = s->loop_cam[1];
    g_fdat203_walk_speed_q8[0] = s->walk_speed_q8[0];
    g_fdat203_walk_speed_q8[1] = s->walk_speed_q8[1];
    g_fdat203_walk_analog[0] = s->walk_analog[0];
    g_fdat203_walk_analog[1] = s->walk_analog[1];
    memcpy(Ac1_Scratchpad, s->scratchpad, sizeof(s->scratchpad));
}

static u32 fnv1a_mix(u32 h, const void *data, size_t len) {
    const u8 *p = (const u8 *)data;
    size_t i;
    for (i = 0; i < len; i++) {
        h ^= (u32)p[i];
        h *= 16777619u;
    }
    return h;
}

static u32 fdat203_compute_sync_hash(s32 loop_t, int round_exiting) {
    u32 h = 2166136261u;
    u32 seed = psyq_rand_get_seed();
    int i;

    h = fnv1a_mix(h, &seed, sizeof(seed));
    h = fnv1a_mix(h, &D_8008A21C, sizeof(D_8008A21C));
    h = fnv1a_mix(h, &gMission.time, sizeof(gMission.time));
    h = fnv1a_mix(h, &gMission.hold, sizeof(gMission.hold));
    h = fnv1a_mix(h, &gMission.fade, sizeof(gMission.fade));
    h = fnv1a_mix(h, &gMission.flags, sizeof(gMission.flags));
    h = fnv1a_mix(h, &D_8019B48C, sizeof(D_8019B48C));
    h = fnv1a_mix(h, &D_8019B490, sizeof(D_8019B490));
    h = fnv1a_mix(h, &D_8019B492, sizeof(D_8019B492));
    h = fnv1a_mix(h, &D_8019D83C, sizeof(D_8019D83C));
    h = fnv1a_mix(h, &loop_t, sizeof(loop_t));
    for (i = 0; i < 2; i++) {
        s32 pad0 = PL_PAD(i);
        s32 pad2 = ((s32 *)&D_80040FA0[i])[2];
        u16 fl = PL_FLAGS(i);
        u8 rds = P_ROUNDS(&D_80040FA0[i]);
        Actor *ac = P_AC(&D_80040FA0[i]);
        h = fnv1a_mix(h, &pad0, sizeof(pad0));
        h = fnv1a_mix(h, &pad2, sizeof(pad2));
        h = fnv1a_mix(h, &fl, sizeof(fl));
        h = fnv1a_mix(h, &rds, sizeof(rds));
        if (ac != NULL) {
            h = fnv1a_mix(h, &ac->unk8, sizeof(ac->unk8));
            h = fnv1a_mix(h, &ac->unk10, sizeof(ac->unk10));
            h = fnv1a_mix(h, &ac->hp, sizeof(ac->hp));
            h = fnv1a_mix(h, &ac->unk40, sizeof(ac->unk40));
        }
        if (D_8019B490 == 0 && gMission.fade == 0 && !round_exiting) {
            s16 pitch = ((Obj800781F0 *)&D_80040FA0[i])->unk220;
            h = fnv1a_mix(h, &pitch, sizeof(pitch));
        }
    }
    return h;
}

static AcRbInput fdat203_capture_local_input(u16 pad) {
    AcRbInput in;
    s32 fwd = 0, left = 0, mag;
    int is_analog = 0;

    memset(&in, 0, sizeof(in));
    in.buttons = pad;
    mag = Ac1_MoveVector(0, pad, &fwd, &left, &is_analog);
    if (mag > 0) {
        in.move_fwd = AcRb_QuantizeAxis(fwd);
        in.move_left = AcRb_QuantizeAxis(left);
        if (is_analog) {
            in.flags |= AC_RB_IN_ANALOG_MOVE;
        }
    }
    in.yaw = AcRb_QuantizeAxis(Ac1_ActionAxis(0, 2, 3, pad));
    in.pitch = AcRb_QuantizeAxis(Ac1_ActionAxis(0, 7, 6, pad));
    if (Ac1_HasAnalogTurn(0)) {
        in.flags |= AC_RB_IN_ANALOG_TURN;
    }
    return in;
}

static const AcRbInput *fdat203_cur_rb_input(void) {
    if (D_80039D18 == D_80039D34) {
        return &g_fdat203_rb_remote_in;
    }
    return &g_fdat203_rb_local_in;
}

static s32 fdat203_pitch_axis(void) {
    u16 mask_dn = (u16)PLAYER->unk2A6;
    u16 mask_up = (u16)PLAYER->unk2A2;
    u16 held = (u16)PLAYER->unk8;
    if (g_fdat203_rb_active) {
        s32 p = AcRb_DequantizeAxis(fdat203_cur_rb_input()->pitch);
        if ((held & mask_dn) && p > 0) return p;
        if ((held & mask_up) && p < 0) return p;
        return 0;
    }
    return ((held & mask_dn) ? 4096 : 0) - ((held & mask_up) ? 4096 : 0);
}

static s32 fdat203_yaw_axis(void) {
    u16 mask_l = (u16)D_80039D18->unk294;
    u16 mask_r = (u16)D_80039D18->unk296;
    u16 held = (u16)D_80039D18->unk8;
    if (g_fdat203_rb_active) {
        s32 y = AcRb_DequantizeAxis(fdat203_cur_rb_input()->yaw);
        if ((held & mask_l) && y > 0) return y;
        if ((held & mask_r) && y < 0) return y;
        return 0;
    }
    return ((held & mask_l) ? 4096 : 0) - ((held & mask_r) ? 4096 : 0);
}

static s32 fdat203_turn_strength(int dir_left) {
    u16 held = (u16)D_80039D18->unk8;
    u16 mask = dir_left ? (u16)D_80039D18->unk294 : (u16)D_80039D18->unk296;
    if (!(held & mask)) {
        return 0;
    }
    if (g_fdat203_rb_active) {
        s32 y = AcRb_DequantizeAxis(fdat203_cur_rb_input()->yaw);
        s32 s = dir_left ? y : -y;
        return (s > 0) ? s : 0;
    }
    return 4096;
}

static int fdat203_has_analog_turn(void) {
    return (g_fdat203_rb_active && (fdat203_cur_rb_input()->flags & AC_RB_IN_ANALOG_TURN)) ? 1 : 0;
}

static s32 fdat203_move_vector(s32 *out_fwd, s32 *out_left, int *out_analog) {
    u16 held = (u16)PLAYER->unk8;
    u16 move_mask = (u16)(PLAYER->unk290 | PLAYER->unk292 | PLAYER->unk2A0 | PLAYER->unk2A4);
    s32 fwd = 0, left = 0, mag = 0;
    int is_analog = 0;

    if ((held & move_mask) && g_fdat203_rb_active) {
        const AcRbInput *in = fdat203_cur_rb_input();
        if (in->move_fwd != 0 || in->move_left != 0) {
            fwd = AcRb_DequantizeAxis(in->move_fwd);
            left = AcRb_DequantizeAxis(in->move_left);
        } else {
            if (held & PLAYER->unk290) fwd += 4096;
            if (held & PLAYER->unk292) fwd -= 4096;
            if (held & PLAYER->unk2A0) left += 4096;
            if (held & PLAYER->unk2A4) left -= 4096;
        }
        is_analog = (in->flags & AC_RB_IN_ANALOG_MOVE) ? 1 : 0;
    } else if (held & move_mask) {
        if (held & PLAYER->unk290) fwd += 4096;
        if (held & PLAYER->unk292) fwd -= 4096;
        if (held & PLAYER->unk2A0) left += 4096;
        if (held & PLAYER->unk2A4) left -= 4096;
    }
    mag = SquareRoot0(fwd * fwd + left * left);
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

static inline int fdat203_in_continue_prompt(void) {
    return (gMission.fade >= 0x1Eu && gMission.fade <= 0x23u);
}

static int fdat203_sim_step(SVECTOR cam[2], s32 *t_io, s32 *ret_io, int resim) {
    s32 t = *t_io;
    u32 n;

    g_fdat203_resim = resim ? 1 : 0;
    PL_FLAGS(0) &= 0xFFF8;
    PL_FLAGS(1) &= 0xFFF8;
    func_80089558();
    func_80072488();
    func_80072A30();
    func_800781BC();
    if (!resim) {
        Host_RumbleTick();
    }
    func_800865D8();
    ((void (* __ptr32 *)(void))D_8019B484)[0]();
    if (gMission.fade != 0) {
        if (gMission.fade == 0x5A && (gMission.flags & 0xB0)) {
            gMission.flags &= ~0x40;
        } else if (gMission.fade == 0x1E && D_800895C8 == 0) {
            gMission.flags &= ~0x80;
            PL_FLAGS(0) |= 0x30;
            PL_FLAGS(1) |= 0x30;
            if (((u32)PL_PADOLD(0) & 0x60u) == 0) {
                if (((u32)PL_PAD(0) & 0x60u) == 0x40u) {
                leave:
                    if (!resim) {
                        func_8004D1D0(0x37, 0x64);
                    }
                    PL_FLAGS(0) &= ~0x30;
                    PL_FLAGS(1) &= ~0x30;
                    *ret_io = 1;
                    *t_io = t;
                    g_fdat203_resim = 0;
                    return 1;
                }
                if (((u32)PL_PAD(0) & 0x60u) == 0x20u) {
                    goto again;
                }
            }
            if (((u32)PL_PADOLD(1) & 0x60u) != 0) {
                goto next;
            }
            if (((u32)PL_PAD(1) & 0x60u) == 0x40u) {
                goto leave;
            }
            if (((u32)PL_PAD(1) & 0x60u) != 0x20u) {
                goto next;
            }
        again:
            if (!resim) {
                func_8004D1D0(0x36, 0x64);
            }
        }
        if (gMission.fade < 0x14 && !resim) {
            u8 *vol = &D_80041BBB;

            *vol -= 6;
            if (*vol > 0x80) {
                *vol = 0;
            }
            SsSetMVol(*vol, *vol);
        }
        n = gMission.fade;
        gMission.fade = n - 1;
        if (n == 1) {
            *t_io = t;
            g_fdat203_resim = 0;
            return 2;
        }
    } else {
        if (gMission.time >= 0x10 && gMission.hold >= 2) {
            gMission.hold--;
        }
        if (gMission.hold == 1) {
            gMission.fade = 0x1E;
            gMission.flags |= 0x40;
            if (P_AC(P1)->hp > P_AC(P2)->hp) {
                goto win0;
            }
            if (P_AC(P1)->hp < P_AC(P2)->hp) {
                goto win1;
            }
        draw:
            gMission.hold = 0;
            gMission.flags |= 0x80;
            gMission.fade += 0x5A;
        } else if ((P_FLAGS(P1) & 7) == 1) {
            if ((P_FLAGS(P2) & 7) == 1) {
                goto draw;
            }
        win1:
            gMission.hold = 0;
            gMission.flags |= 0x30;
            gMission.fade += 0x5A;
            P_FLAGS(P1) |= 0x20;
            P_FLAGS(P2) |= 0x10;
            P_ROUNDS(P2) |= 1 << D_80039D2A;
            if (++D_80039D0A[0] >= 1000) {
                D_80039D0A[0] = 999;
            }
            if (++D_80039D0A[1] >= 1000) {
                D_80039D0A[1] = 999;
            }
            goto round;
        } else if ((P_FLAGS(P2) & 7) == 1) {
        win0:
            gMission.hold = 0;
            gMission.flags |= 0x30;
            gMission.fade += 0x5A;
            P_FLAGS(P1) |= 0x10;
            P_FLAGS(P2) |= 0x20;
            P_ROUNDS(P1) |= 1 << D_80039D2A;
            {
                u16 *w = &D_80039D0E;

                if (++*w >= 1000) {
                    *w = 999;
                }
            }
            if (++D_80039D08 >= 1000) {
                D_80039D08 = 999;
            }
        round:
            D_80039D2A++;
        } else if (t == 0) {
            if (P_AC(P1)->unk40 == 0 || P_AC(P1)->unk40 == 0xFE || P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                t = 12;
            }
        } else if (--t == 0) {
            if (P_AC(P1)->unk40 == 0 || P_AC(P1)->unk40 == 0xFE) {
                if (P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                    goto draw;
                }
                goto win1;
            }
            if (P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                goto win0;
            }
        }
    }
next:
    D_80039D18 = D_80039D30;
    func_80081C9C(cam);
    if (resim) {
        fdat203_resim_render_bookkeeping((CamPose *)cam, resim == 2);
    } else {
        func_80062020((CamPose *)cam);
    }
    func_8004D184(cam);
    if (gMission.time < 0x4000) {
        gMission.time++;
    }
    *t_io = t;
    g_fdat203_resim = 0;
    return 0;
}
#endif

/* The match over the link: saves this machine's player and sets everything up, then shakes hands with the other machine
   (0x708 ticks at most, else the link counts as lost) and runs frames until the fade that ends the round runs out. Rounds
   end as in FDAT_204's func_8004BF3C, between this machine's player (D_80039D30) and the other's (D_80039D34); the pause
   after a round waits while the link is lost. The player is restored at the end, and a lost link is reported. */
s32 func_8004BF94(void) {
    SVECTOR cam[2];
    s32 ret;
    s32 t;
    u32 n;

    ret = 0;
    t = 0;
    D_8008C490 = D_80040FA0[0];
    SsSetMVol(0, 0);
    DrawSync(0);
    func_80015538(D_801B40C8, 0, 0x1000);
    InitHeap2(D_801B40C8, 0x4000);
    SsUtAllKeyOff(0);
    func_80056D5C();
    func_8004BE54();
    func_8006CF18();
    func_80072C34();
    func_80016E64();
#ifdef AC_NATIVE
    *(u32 *)((u8 *)&D_80040FA0[0] + 0x390) = 0;
    *(u32 *)((u8 *)&D_80040FA0[1] + 0x390) = 0;
#endif
    func_8004FE84();
    func_8008223C();
    func_80088F84();
    func_800818C0();
    func_80056668(0x200, 0x140, 0, 1, 1, 0x40, 0x40);
    func_8002A4B0(1);
    func_8004C938();
    if (D_800895C8 == 0) {
        D_8004A28C = D_8004A293 = 0;
        D_8004A298 = 'R';
        D_8004A29F = 'C';
        func_80029B70(D_8004A284, &D_8004A28C, 8);
        D_800895C4 = func_8001628C();
        while (((s32 (*)())func_800309A8)(3, 1, 0) == 0) {
            if (func_80016278(D_800895C4) >= 0x708) {
#ifdef AC_NATIVE
                Host_Log("[vs] link post-load handshake timeout (waiting for peer ready, connected=%d)\n",
                         Host_SioIsConnected());
#endif
                D_800895C8 = 1;
                goto out;
            }
        }
        D_800895C4 = func_8001628C();
        func_80029B80(D_80049F90[0].wfd, D_80049F90[0].tx, 8);
        if (D_800895C8 != 0) {
#ifdef AC_NATIVE
            Host_Log("[vs] link post-load handshake aborted during tx (connected=%d)\n",
                     Host_SioIsConnected());
#endif
            goto out;
        }
        if (func_8004BEB0() == 0) {
#ifdef AC_NATIVE
            Host_Log("[vs] link post-load handshake rx timeout (connected=%d)\n",
                     Host_SioIsConnected());
#endif
            goto out;
        }
        gLinkWord8C = D_8004A290 = D_8004A294 = *(volatile s32 *)D_80049F90[0].tx = gLinkWord9C = D_8004A2A0 = 0;
        D_8004A28C = *(volatile u8 *)D_80049F90[0].tx = 'R';
        D_8004A293 = D_8004A29F = 'C';
        SsSetMVol(D_80041BBB, D_80041BBB);
        func_80012298();
#ifdef AC_NATIVE
        g_fdat203_rb_active = Host_RollbackBeginMatch(Host_SioIsHost(), sizeof(Fdat203Snapshot));
        g_fdat203_resim = 0;
        if (g_fdat203_rb_active) {
            func_8002A4B0(1);
            fdat203_reset_interp();
            Host_InputSetCombatMode(2);
            while (1) {
                int32_t rb_from;
                int exit_code;
                u16 raw_pad;
                AcRbInput raw_in, li, ri;
                int32_t sim_frame;

                if (Host_RollbackPoll() < 0) {
                    D_800895C8 = 1;
                    break;
                }
                rb_from = Host_RollbackNeedsResim();
                if (rb_from >= 0) {
                    const void *snap = Host_RollbackGetSnapshot(rb_from);
                    int32_t cur_f = Host_RollbackCurrentFrame();
                    int32_t rf;
                    int resim_exit = 0;
                    if (snap != NULL) {
                        Host_RollbackBeginResim();
                        fdat203_restore_snapshot(snap, &t, &ret, cam);
                        for (rf = rb_from; rf < cur_f; rf++) {
                            if (rf > rb_from) {
                                void *ws = Host_RollbackAllocSnapshot(rf);
                                fdat203_save_snapshot(ws, t, ret, cam);
                            }
                            Host_RollbackPrepareResimFrame(rf, &g_fdat203_rb_local_in, &g_fdat203_rb_remote_in);
                            resim_exit = fdat203_sim_step(cam, &t, &ret, (rf == cur_f - 1) ? 2 : 1);
                            Host_RollbackRecordHash(rf, fdat203_compute_sync_hash(t, resim_exit != 0));
                            if (resim_exit != 0) {
                                break;
                            }
                        }
                        Host_RollbackFinishResim(rb_from);
                        if (resim_exit != 0) {
                            int32_t end_f = (rf < cur_f) ? rf : (cur_f - 1);
                            if (Host_RollbackConfirmFrame(end_f) < 0) {
                                D_800895C8 = 1;
                            } else if (resim_exit == 1) {
                                func_80062020(0);
                                func_80062020(0);
                            }
                            break;
                        }
                    } else {
                        Host_Log("[rollback] missing snapshot for frame %d; aborting match\n", rb_from);
                        D_800895C8 = 1;
                        break;
                    }
                }
                if (Host_RollbackWaitToAdvance() < 0) {
                    D_800895C8 = 1;
                    break;
                }
                /* If wait broke early because a packet triggered a rollback, loop and resimulate first. */
                Host_RollbackPollRx();
                if (Host_RollbackNeedsResim() >= 0) {
                    continue;
                }
                sim_frame = Host_RollbackCurrentFrame();
                fdat203_save_snapshot(Host_RollbackAllocSnapshot(sim_frame), t, ret, cam);
                if (fdat203_in_continue_prompt()) {
                    Host_InputSetCombatMode(0);
                    raw_pad = (u16)(func_80016A84(1) & 0x0060u);
                    memset(&raw_in, 0, sizeof(raw_in));
                    raw_in.buttons = raw_pad;
                } else {
                    Host_InputSetCombatMode(2);
                    raw_pad = (u16)(Ac1_TranslatePad(0, (u16)func_80016A84(1)) & ~RB_START_BTN_MASK);
                    raw_in = fdat203_capture_local_input(raw_pad);
                }
                Host_RollbackAdvanceInput(&raw_in, &li, &ri);
                g_fdat203_rb_local_in = li;
                g_fdat203_rb_remote_in = ri;
                Host_RollbackSendInputs();
                Host_PacerSetNudgeNs(Host_RollbackSuggestedNudgeNs());
                exit_code = fdat203_sim_step(cam, &t, &ret, 0);
                Host_RollbackRecordHash(sim_frame, fdat203_compute_sync_hash(t, exit_code != 0));
                if (exit_code != 0) {
                    int confirm_ok = (Host_RollbackConfirmFrame(sim_frame) == 0);
                    if (!confirm_ok) {
                        D_800895C8 = 1;
                        break;
                    }
                    rb_from = Host_RollbackNeedsResim();
                    if (rb_from >= 0) {
                        const void *snap = Host_RollbackGetSnapshot(rb_from);
                        int32_t cur_f = Host_RollbackCurrentFrame();
                        int32_t rf;
                        exit_code = 0;
                        if (snap != NULL) {
                            Host_RollbackBeginResim();
                            fdat203_restore_snapshot(snap, &t, &ret, cam);
                            for (rf = rb_from; rf < cur_f; rf++) {
                                if (rf > rb_from) {
                                    void *ws = Host_RollbackAllocSnapshot(rf);
                                    fdat203_save_snapshot(ws, t, ret, cam);
                                }
                                Host_RollbackPrepareResimFrame(rf, &g_fdat203_rb_local_in, &g_fdat203_rb_remote_in);
                                exit_code = fdat203_sim_step(cam, &t, &ret, (rf == cur_f - 1) ? 2 : 1);
                                Host_RollbackRecordHash(rf, fdat203_compute_sync_hash(t, exit_code != 0));
                                if (exit_code != 0) {
                                    break;
                                }
                            }
                            Host_RollbackFinishResim(rb_from);
                        }
                    }
                    if (exit_code != 0) {
                        if (exit_code == 1) {
                            func_80062020(0);
                            func_80062020(0);
                        }
                        break;
                    }
                }
            }
            Host_InputSetCombatMode(0);
            Host_RollbackEndMatch(Host_RollbackCurrentFrame() - 1);
            Host_PacerSetNudgeNs(0);
            g_fdat203_rb_active = 0;
            g_fdat203_resim = 0;
        } else {
            Host_NetBeginLockstep(Host_Config()->lan_rollback != 0);
            Host_InputSetCombatMode(2);
#endif
        while (1) {
#ifdef AC_NATIVE
            Host_InputSetCombatMode((gMission.fade == 0x1E && D_800895C8 == 0) ? 0 : 2);
#endif
            PL_FLAGS(0) &= 0xFFF8;
            PL_FLAGS(1) &= 0xFFF8;
            func_80089558();
            func_80072488();
            func_80072A30();
            func_800781BC();
#ifdef AC_NATIVE
            Host_RumbleTick();
#endif
            func_800865D8();
            ((void (* __ptr32 *)(void))D_8019B484)[0]();
            if (gMission.fade != 0) {
                if (gMission.fade == 0x5A && (gMission.flags & 0xB0)) {
                    gMission.flags &= ~0x40;
                } else if (gMission.fade == 0x1E && D_800895C8 == 0) {
                    gMission.flags &= ~0x80;
                    PL_FLAGS(0) |= 0x30;
                    PL_FLAGS(1) |= 0x30;
#ifdef AC_NATIVE
                    if (((u32)PL_PADOLD(0) & 0x60u) == 0) {
                        if (((u32)PL_PAD(0) & 0x60u) == 0x40u) {
                        leave:
                            func_8004D1D0(0x37, 0x64);
                            PL_FLAGS(0) &= ~0x30;
                            PL_FLAGS(1) &= ~0x30;
                            func_80062020(0);
                            ret = 1;
                            func_80062020(0);
                            break;
                        }
                        if (((u32)PL_PAD(0) & 0x60u) == 0x20u) {
                            goto again;
                        }
                    }
                    if (((u32)PL_PADOLD(1) & 0x60u) != 0) {
                        goto next;
                    }
                    if (((u32)PL_PAD(1) & 0x60u) == 0x40u) {
                        goto leave;
                    }
                    if (((u32)PL_PAD(1) & 0x60u) != 0x20u) {
                        goto next;
                    }
#else
                    if (PL_PADOLD(0) == 0) {
                        if (PL_PAD(0) == 0x40) {
                        leave:
                            func_8004D1D0(0x37, 0x64);
                            PL_FLAGS(0) &= ~0x30;
                            PL_FLAGS(1) &= ~0x30;
                            func_80062020(0);
                            ret = 1;
                            func_80062020(0);
                            break;
                        }
                        if (PL_PAD(0) == 0x20) {
                            goto again;
                        }
                    }
                    if (PL_PADOLD(1) != 0) {
                        goto next;
                    }
                    if (PL_PAD(1) == 0x40) {
                        goto leave;
                    }
                    if (PL_PAD(1) != 0x20) {
                        goto next;
                    }
#endif
                again:
                    func_8004D1D0(0x36, 0x64);
                }
                if (gMission.fade < 0x14) {
                    u8 *vol = &D_80041BBB;

                    *vol -= 6;
                    if (*vol > 0x80) {
                        *vol = 0;
                    }
                    SsSetMVol(*vol, *vol);
                }
                n = gMission.fade;
                gMission.fade = n - 1;
                if (n == 1) {
                    break;
                }
            } else {
                if (gMission.time >= 0x10 && gMission.hold >= 2) {
                    gMission.hold--;
                }
                if (gMission.hold == 1) {
                    gMission.fade = 0x1E;
                    gMission.flags |= 0x40;
                    if (P_AC(P1)->hp > P_AC(P2)->hp) {
                        goto win0;
                    }
                    if (P_AC(P1)->hp < P_AC(P2)->hp) {
                        goto win1;
                    }
                draw:
                    gMission.hold = 0;
                    gMission.flags |= 0x80;
                    gMission.fade += 0x5A;
                } else if ((P_FLAGS(P1) & 7) == 1) {
                    if ((P_FLAGS(P2) & 7) == 1) {
                        goto draw;
                    }
                win1:
                    gMission.hold = 0;
                    gMission.flags |= 0x30;
                    gMission.fade += 0x5A;
                    P_FLAGS(P1) |= 0x20;
                    P_FLAGS(P2) |= 0x10;
                    P_ROUNDS(P2) |= 1 << D_80039D2A;
                    if (++D_80039D0A[0] >= 1000) {
                        D_80039D0A[0] = 999;
                    }
                    if (++D_80039D0A[1] >= 1000) {
                        D_80039D0A[1] = 999;
                    }
                    goto round;
                } else if ((P_FLAGS(P2) & 7) == 1) {
                win0:
                    gMission.hold = 0;
                    gMission.flags |= 0x30;
                    gMission.fade += 0x5A;
                    P_FLAGS(P1) |= 0x10;
                    P_FLAGS(P2) |= 0x20;
                    P_ROUNDS(P1) |= 1 << D_80039D2A;
                    {
                        u16 *w = &D_80039D0E;

                        if (++*w >= 1000) {
                            *w = 999;
                        }
                    }
                    if (++D_80039D08 >= 1000) {
                        D_80039D08 = 999;
                    }
                round:
                    D_80039D2A++;
                } else if (t == 0) {
                    if (P_AC(P1)->unk40 == 0 || P_AC(P1)->unk40 == 0xFE || P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                        t = 12;
                    }
                } else if (--t == 0) {
                    if (P_AC(P1)->unk40 == 0 || P_AC(P1)->unk40 == 0xFE) {
                        if (P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                            goto draw;
                        }
                        goto win1;
                    }
                    if (P_AC(P2)->unk40 == 0 || P_AC(P2)->unk40 == 0xFE) {
                        goto win0;
                    }
                }
            }
        next:
            D_80039D18 = D_80039D30;
            func_80081C9C(cam);
            func_80062020(cam);
            func_8004D184(cam);
            if (gMission.time < 0x4000) {
                gMission.time++;
            }
#ifdef AC_NATIVE
            Host_NetLockstepTick();
#endif
        }
#ifdef AC_NATIVE
            Host_RumbleStopAll();
            Host_InputSetCombatMode(0);
            Host_NetEndLockstep();
        }
#endif
    }
out:
#ifdef AC_NATIVE
    Host_InputSetCombatMode(0);
    Host_NetEndLockstep();
#endif
    if (gCdSyncCb != 0) {
        CdSyncCallback(gCdSyncCb);
    }
    SsSetMVol(0, 0);
    func_8004DD34(0xFFFF);
    func_80016D64();
    func_80016DA8();
    func_8004BE88();
    D_80040FA0[0] = D_8008C490;
    if (D_800895C8 != 0) {
        func_800309A8(2, 3, 0);
        D_80039CAC = 1;
    }
    DrawSync(0);
    VSync(0);
    return ret;
}

#undef PL_FLAGS
#undef PL_PAD
#undef PL_PADOLD
#undef P_FLAGS
#undef P_ROUNDS
#undef P_AC
#undef P1
#undef P2

void func_8004C938(void) {
    s32 ff;
    s32 f0;

    ff = 0xFF;
    D_80041BCE = ff;
    D_80041BCD = ff;
    D_80041BCC = ff;
    D_80041BCB = ff;
    D_80041BCA = ff;
    D_80041BC9 = ff;
    f0 = 0xF0;
    D_80041BC8 = ff;
    D_80041BA0 = 0;
    D_80041BC2 = f0;
    D_80041BBB = D_80041BB8;
    D_80041BBD = D_80041BBA;
}

void func_8004C9B0(s32 arg0, u32 *arg1, u8 *arg2) {
    Elem8004C840 *vab;
    s16 id;

    vab = &D_80041BD0[arg0];
    id = SsVabOpenHead(arg1, -1);
    vab->unk0 = id;
    if (id != -1) {
        vab->unk4 = arg1;
        while (SsVabTransBodyPartly(arg2, 0x800, vab->unk0) != vab->unk0) {
            SsVabTransCompleted(1);
            arg2 += 0x800;
        }
        SsVabTransCompleted(1);
    }
}

s32 *func_8004CA5C(s32 *arg0) {
    s32 n = *arg0;
    s32 *hdr;
    s32 *body;
    s32 *end;
    s32 i;

    if (n == 0) {
        return arg0;
    }
    hdr = ++arg0;
    end = arg0;
    i = n;
    while (--i != -1) {
        end = (s32 *)((u8 *)end + (*end + 4));
    }
    body = end;
    i = n;
    while (--i != -1) {
        s32 *h = hdr + 1;
        s32 *b = body + 1;

        hdr = (s32 *)((u8 *)hdr + (*hdr + 4));
        body = (s32 *)((u8 *)body + (*body + 4));
        func_8004C9B0(*b, (u32 *)h, (u8 *)(b + 1));
    }
    return end;
}

void func_8004CB24(s32 arg0) {
    s16 id;

    id = D_80041BD0[arg0].unk0;
    if (id != -1) {
        SsVabClose(id);
    }
}

void func_8004CB60(void) {
    SsSetMVol(0, 0);
    func_80016DA8();
    SsEnd();
}

s32 func_8004CB94(s32 id, s32 prog, SVECTOR *pos, SVECTOR *vel, s32 vol, s32 range, s32 falloff,
                  s32 pitch, s32 doppler) {
    VECTOR *d = SND_D;
    VECTOR *sq = SND_SQ;
    s32 dist;
    s32 v;
    s32 ang;
    s32 l;
    s32 r;

    id &= 0xFFF;
    d->vx = (pos->vx - D_80041B90.vx) >> 1;
    d->vy = (pos->vy - D_80041B90.vy) >> 1;
    d->vz = (pos->vz - D_80041B90.vz) >> 1;
    gte_ldlvl(d);
    gte_sqr0();
    gte_stlvnl(sq);
    dist = SquareRoot0(sq->vx + sq->vy + sq->vz);
    if (dist != 0) {
        pitch -= (((d->vx * vel->vx + d->vy * vel->vy + d->vz * vel->vz) / dist) * doppler) >> 12;
    }
    dist *= 2;
    if (dist >= range) {
        return 0;
    }
    dist = ((falloff - dist) << 7) / falloff;
    v = (dist * vol) >> 7;
    if (v < 10) {
        return 0;
    }
    if (v >= 128) {
        v = 127;
    }
    ang = (0x400 - ratan2(d->vx, d->vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang >>= 1;
    v = v * 64 + v * 8 + v * 4 + v; /* 77 * v, spelled as retail's shift-adds */
    l = (v * rsin(ang)) >> 18;
    if (l >= 128) {
        l = 127;
    }
    r = (v * rcos(ang)) >> 18;
    if (r >= 128) {
        r = 127;
    }
    func_8004D394(id, prog, l, r, pitch);
    return 1;
}

s32 func_8004CE38(s32 arg0, s32 arg1, Sub8004F1D4 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    VECTOR *d = SND_D;
    VECTOR *sq = SND_SQ;
    s32 dist;
    s32 d2;
    s32 v;
    s32 ang;
    s32 l;
    s32 r;

    arg0 &= 0xFFF;
    d->vx = (arg2->unk0 - D_80041B90.vx) >> 1;
    d->vy = (arg2->unk2 - D_80041B90.vy) >> 1;
    d->vz = (arg2->unk4 - D_80041B90.vz) >> 1;
    gte_ldlvl(d);
    gte_sqr0();
    gte_stlvnl(sq);
    dist = SquareRoot0(sq->vx + sq->vy + sq->vz);
    d2 = dist * 2;
    if (d2 >= arg4) {
        return 0;
    }
    d2 = ((arg5 - d2) << 7) / arg5;
    v = (d2 * arg3) >> 7;
    if (v < 30) {
        return 0;
    }
    if (v >= 128) {
        v = 127;
    }
    ang = (0x400 - ratan2(d->vx, d->vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang >>= 1;
    v = v * 64 + v * 8 + v * 4 + v; /* 77 * v, spelled as retail's shift-adds */
    l = (v * rsin(ang)) >> 18;
    if (l >= 128) {
        l = 127;
    }
    r = (v * rcos(ang)) >> 18;
    if (r >= 128) {
        r = 127;
    }
    func_8004D394(arg0, (s32)arg1, l, r, arg6);
    return 1;
}

void func_8004D04C(s32 arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3) {
    func_8004CE38(arg0, 0, arg1, (s16)arg2, 0x1F40, 0x2710, arg3);
}

void func_8004D090(void) {
    u8 *status = (u8 *)Ac1_Scratchpad;
    SndSlot *p;
    s32 i;

    SpuGetAllKeysStatus((char *)Ac1_Scratchpad);
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; p++, i--) {
        if (p->voice != -1 && p->unk0 == 0 && status[p->voice] == 0) {
            p->voice = -1;
        }
    }
}

void func_8004D114(Elem8004CF0C *arg0) {
    s32 unused[2];
    s16 id;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    id = D_80041BD0[D_80042086[arg0->unk6].unk0].unk0;
    if (id != -1 && id != 0xFE) {
        arg0->unk0 = 0;
        SsUtKeyOffV(arg0->unk2);
    }
}

void func_8004D184(SVECTOR *cam) {
    D_80041B90 = cam[0];
    func_80014B74(&cam[0], &cam[1], &(&D_80041B90)[1]);
}

void func_8004D1D0(s32 arg0, s32 arg1) {
    func_8004D394(arg0, 0, arg1, arg1, 0);
}

void func_8004D1FC(s32 arg0, s32 arg1) {
    if (D_80039D18 == D_80039D30) {
        func_8004D394(arg0, 0, arg1, arg1, 0);
    }
}

void func_8004D23C(s32 arg0, s32 arg1, s32 arg2) {
    func_8004D394(arg0, arg1, arg2, arg2, 0);
}

/* A sound slot for sound id: a free one, else the one already playing it (stopped), else the
   unheld one of lowest priority below the sound's. The louder of l and r goes into best and is
   then lost to best = 0, so the tie on sub never fires. NULL when none. */
SndSlot *func_8004D260(s32 id, s32 l, s32 r) {
    SndSlot *p;
    SndSlot *q;
    s32 i;
    s32 prio;
    s32 best;

    p = (SndSlot *)D_80041DE0;
    for (i = 0; i < 23; i++, p++) {
        if (p->voice == -1) {
            return p;
        }
    }
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; i--, p++) {
        if (p->id == id) {
            func_8004D114((void *)p);
            return p;
        }
    }
    prio = D_8004208E[id].prio;
    best = l;
    if (l < r) {
        best = r;
    }
    best = 0;
    q = NULL;
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; p++, i--) {
        if (p->unk0 == 0) {
            if (p->prio < prio) {
                prio = p->prio;
                q = p;
            } else if (p->prio == prio && p->sub < best) {
                best = p->sub;
                q = p;
            }
        }
    }
    if (q == NULL) {
        return NULL;
    }
    func_8004D114((void *)q);
    return q;
}

void func_8004D394(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    SndDef *def;
    Elem8004C840 *bank;
    s32 note;
    s32 fine;
    SndSlot *p;
    s32 n;
    s32 i;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    if (arg0 == 0xFF) {
        return;
    }
    def = &SND_DEF[arg0 & 0xFF];
    if (def->vab == -1) {
        return;
    }
    bank = &D_80041BD0[def->vab];
    if (bank->unk0 == -1 || bank->unk0 == 0xFE) {
        return;
    }
    arg4 += def->note << 4;
    note = arg4 >> 4;
    if (note < 0) {
        note = 0;
    } else if (note >= 0x80) {
        note = 0x7F;
    }
    fine = (arg4 & 0xF) * 8;
    if (arg1 != 0) {
        p = (SndSlot *)D_80041DE0;
        for (n = 0x16; n != -1; n--, p++) {
            if (p->voice != -1 && (p->unk0 & ~0x8000) == arg1) {
                goto found;
            }
        }
        p = func_8004D260(arg0, arg2, arg3);
        if (p == NULL) {
            return;
        }
        p->unk0 = arg1 | 0x8000;
    } else {
        p = func_8004D260(arg0, arg2, arg3);
        if (p == NULL) {
            return;
        }
        p->unk0 = 0;
    }
    i = p - (SndSlot *)D_80041DE0;
    p->voice = SsUtKeyOnV(i, bank->unk0, def->prog, def->tone, note, fine, arg2, arg3);
    if (i == p->voice) {
        goto keyed;
    }
    p->voice = -1;
    return;
found:
    SsUtSetVVol(p->voice, arg2, arg3);
    SsUtChangePitch(p->voice, bank->unk0, def->prog, p->unk4[0], p->unk4[1], note, fine);
    p->unk0 |= 0x8000;
    goto prio;
keyed:
    n = arg2;
    if (arg2 < arg3) {
        n = arg3;
    }
    p->sub = n;
    p->unk4[0] = note;
    p->unk4[1] = fine;
    p->id = arg0;
prio:
    p->prio = (def->prio * (arg2 + arg3)) >> 8;
}

void func_8004D640(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 note;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    arg3 += 0x3C0;
    note = arg3 >> 4;
    if (note < 0) {
        note = 0;
    } else if (note >= 0x80) {
        note = 0x7F;
    }
    SsUtKeyOnV(0x17, D_80041BD0[arg4].unk0, (arg0 >> 4) + 4, arg0 & 0xF, note, (arg3 & 0xF) * 8, arg1, arg2);
}

void func_8004D6E4(void) {
    Elem8004D6E4 *p;
    s32 i;
    u16 v;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    p = D_80041DE0;
    for (i = 22; i != -1; i--) {
        if (p->unk2 != -1 && (v = p->unk0) != 0) {
            if (!(v & 0x8000)) {
                func_8004D114(p);
            } else {
                p->unk0 = v & 0x7FFF;
            }
        }
        p++;
    }
    func_8004D090();
}

void func_8004D774(s32 id, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    SndReq *p;
    s32 i;
    s32 n = arg2 + arg3;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    p = D_80042A86;
    i = 4;
    do {
        if (p->id == id && p->unk2 == arg1) {
            if (p->unk4 + p->unk5 < n) {
                goto set;
            }
            return;
        }
        p++;
    } while (--i != 0);
    p = D_80042A86;
    i = 4;
    do {
        if (p->id == -1) {
            p->id = id;
            p->unk2 = arg1;
            goto set;
        }
        p++;
    } while (--i != 0);
    return;
set:
    p->unk4 = arg2;
    p->unk5 = arg3;
    p->unk6 = arg4;
}

void func_8004D82C(SVECTOR *min, SVECTOR *max, s32 range, s32 id, s32 key, s32 vol, s32 pitch, s32 wobble) {
    s32 d[6]; /* from min, then from max */
    s32 *pd;
    s32 *pe;
    s32 m;
    s32 v;
    s32 w;
    s32 i;
    s32 l;
    s32 r;
    s32 ang;
    s32 *tick;

    if (key == 0xFF) {
        key = 0;
    } else {
        key += 0x4000;
    }
    d[0] = D_80041B90.vx - min->vx;
    d[1] = D_80041B90.vy - min->vy;
    d[2] = D_80041B90.vz - min->vz;
    d[3] = D_80041B90.vx - max->vx;
    d[4] = D_80041B90.vy - max->vy;
    d[5] = D_80041B90.vz - max->vz;
    if (d[0] < 0 || d[1] < 0 || d[2] < 0 || d[3] > 0 || d[4] > 0 || d[5] > 0) {
        goto outside;
    }
    l = vol;
    r = l;
play:
    if (wobble == 1) {
        tick = &D_8019D83C;
        pitch += rsin((*tick & 0x7F) << 5) >> 6;
        pitch += rsin(*(u8 *)tick << 4) >> 7;
    }
    func_8004D774(id + 0x6E, key, l, r, pitch);
    return;
outside:
    if (d[0] < -range || d[1] < -range || d[2] < -range || range < d[3] || range < d[4] || range < d[5]) {
        return;
    }
    m = 0;
    pd = d;
    pe = &d[3];
    for (i = 3; i != 0; i--) {
        v = *pd++;
        w = *pe++;
        if (v < 0) {
            w = -v;
        } else if (w <= 0) {
            continue;
        }
        if (m < w) {
            m = w;
        }
    }
    vol = ((range - m) * vol) / range;
    if (vol < 10) {
        return;
    }
    ang = (0x400 - ratan2(((min->vx + max->vx) >> 1) - D_80041B90.vx,
                          ((min->vz + max->vz) >> 1) - D_80041B90.vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang = (((ang >> 1) - 0x200) * m) / range + 0x200;
    l = (vol * rsin(ang)) >> 12;
    r = (vol * rcos(ang)) >> 12;
    goto play;
}

void func_8004DB64(s16 arg0) {
    SsSetSerialVol(0, arg0, arg0);
}

void func_8004DB90(void) {
    u16 *p;

    p = &D_80041BBE;
    if (*p != 0xFFFF && D_80041BC2 == 0 && D_80041BC4 - func_8001628C() < 0) {
        if (!(D_80041BC1 & 1)) {
            func_8004DD34(*p);
            return;
        }
        D_80041BC2 = 0xF0;
        func_8004DB64(0);
    }
}

void func_8004DC38(u8 status) {
    if (status == 2) {
        ++D_80041BC2;
        if (D_80041BC2 == 0) {
            u16 idx;
            u16 *len;

            CdSyncCallback(D_800895CC);
            D_800895CC = NULL;
            while (CdRead2(0xC8) == 0) {
            }
            func_8004DB64(D_80041BBD);
            idx = D_80041BBE;
            len = D_80031764[idx >> 4];
            idx &= 0xF;
            D_80041BC4 = func_8001628C() + (len[idx] & 0xFFF) * 6;
        }
    }
}

void func_8004DD34(s32 arg0) {
    u8 filter[4];
    u16 *row;
    s32 chan;
    s32 file;
    u8 vol;

    gCdState.track = arg0;
    gCdState.flags = 0;
    if (arg0 == 0xFFFF) {
        gCdState.playing = 0;
        return;
    }
    while (gCdState.status == 0xFF) {
    }
    file = arg0 >> 4;
    chan = arg0 & 0xF;
    row = D_80031764[file];
    if ((s16)row[chan] & 0x8000) {
        gCdState.flags |= 1;
    }
    filter[0] = 1;
    filter[1] = chan;
    gCdState.status = 0xFF;
    func_8004DB64(0);
    while (CdControl(0xD, filter, 0) == 0) {
    }
    while (CdControl(2, (u8 *)&row[16], 0) == 0) {
    }
    if (D_800895CC == NULL) {
        D_800895CC = CdSyncCallback(func_8004DC38);
    }
    while (CdControl(0x16, (u8 *)&row[16], 0) == 0) {
    }
    if (row[chan] & 0x2000) {
        vol = 0x7F;
    } else {
        vol = D_80041BBA;
    }
    D_80041BBD = vol;
    gCdState.playing = 1;
}

void func_8004DED8(void) {
    if (D_80041BC0 == 0) {
        func_8004DB64(0);
    } else {
        func_8004DB90();
    }
}

void func_8004DF14(void) {
    RoomInfo *room;
    Reverb *r;
    SndReq *p;
    s32 i;
    s32 type;
#ifdef AC_NATIVE
    if (g_fdat203_resim) {
        return;
    }
#endif

    func_8004DED8();
    room = (RoomInfo *)D_801A4BF0;
    if (room != (RoomInfo *)D_80041BA0) {
        if (D_80041BA0 != 0) {
            goto check;
        }
    set:
            r = &D_80041EC6[(room->flags >> 18) & 0x3F];
            type = r->type;
            if ((u8)D_80041BC8 != type) {
                SsUtSetReverbType(type);
                func_800228E4();
            }
            SsUtSetReverbDepth(r->depth[0], r->depth[1]);
            SsUtSetReverbFeedback(r->feedback);
            SsUtSetReverbDelay(r->delay);
            SsSetRVol(r->vol[0], r->vol[1]);
            *(Reverb *)&D_80041BC8 = *r;
        goto done;
    check:
        if ((room->flags & 0xFC0000) != (((RoomInfo *)D_80041BA0)->flags & 0xFC0000)) {
            goto set;
        }
    done:
        D_80041BA0 = (s32)room;
    }
    p = D_80042A86;
    i = 4;
    do {
        if (p->id != -1) {
            func_8004D394(p->id, p->unk2, p->unk4, p->unk5, p->unk6);
        }
        p->id = -1;
        p++;
    } while (--i != 0);
}

void func_8004E0A4(Obj8004DE88 *arg0, Sub8004DE88 *arg1) {
    arg1->unk0 = arg0->unk20.unk0;
    arg1->unk2 = arg0->unk28.unk0;
    arg1->unk4 = arg0->unk30.unk0;
}

void func_8004E0C8(Sub8007618C_fdat202 *arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3) {
    u8 temp = arg1;

    arg0->unk2 = temp;
    arg0->unk3 = temp;
    func_800131D0(&arg0->unk20, temp, arg2->unk0);
    func_800131D0(&arg0->unk28, arg0->unk3, arg2->unk2);
    func_800131D0(&arg0->unk30, arg0->unk3, arg2->unk4);
    func_800131D0(&arg0->unk38, arg0->unk3, arg3->unk0);
    func_800131D0(&arg0->unk40, arg0->unk3, arg3->unk2);
    func_800131D0(&arg0->unk48, arg0->unk3, arg3->unk4);
}

void func_8004E170(Sub8007618C_fdat202 *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2) {
    arg0->unk3 = arg0->unk2;
    func_800131D0(&arg0->unk20, arg0->unk3, arg1->unk0);
    func_800131D0(&arg0->unk28, arg0->unk3, arg1->unk2);
    func_800131D0(&arg0->unk30, arg0->unk3, arg1->unk4);
    func_800131D0(&arg0->unk38, arg0->unk3, arg2->unk0);
    func_800131D0(&arg0->unk40, arg0->unk3, arg2->unk2);
    func_800131D0(&arg0->unk48, arg0->unk3, arg2->unk4);
}

void func_8004E214(MotionCh *m, s32 n, SVECTOR *v) {
    m->unk3 = m->unk2 = n;
    func_800131D0((Sub8004EFB8 *)&m->osc[0], n, v->vx);
    func_800131D0((Sub8004EFB8 *)&m->osc[1], n, v->vy);
    func_800131D0((Sub8004EFB8 *)&m->osc[2], n, v->vz);
}

s32 func_8004E288(SVECTOR *v, SVECTOR *out, s32 w, s32 h, s32 max) {
    s32 nx;
    s32 nz;
    s32 ny;
    s32 n;

    if (v->vx == 0) {
        nx = 0xFFFF;
    } else {
        nx = w / v->vx;
        if (nx < 0) {
            nx = -nx;
        }
    }
    nz = 0xFFFF;
    if (v->vz != 0) {
        nz = w / v->vz;
        if (nz < 0) {
            nz = -nz;
        }
    }
    ny = 0xFFFF;
    if (v->vy != 0) {
        ny = h / v->vy;
        if (ny < 0) {
            ny = -ny;
        }
    }
    if (nx < nz) {
        n = nx;
    } else {
        n = nz;
    }
    if (ny < n) {
        n = ny;
    }
    if (n == 0) {
        *out = *v;
        if (nx == 0) {
            if (out->vx > 0) {
                out->vx = w;
            } else if (out->vx < 0) {
                out->vx = -w;
            } else {
                out->vx = 0;
            }
        }
        if (nz == 0) {
            if (out->vz > 0) {
                out->vz = w;
            } else if (out->vz < 0) {
                out->vz = -w;
            } else {
                out->vz = 0;
            }
        }
        if (ny == 0) {
            if (out->vy > 0) {
                out->vy = h;
            } else if (out->vy < 0) {
                out->vy = -h;
            } else {
                out->vy = 0;
            }
        }
        n = 1;
    } else {
        if (max < n) {
            n = max;
        }
        out->vx = v->vx * n;
        out->vy = v->vy * n;
        out->vz = v->vz * n;
    }
    return n;
}

/* A motion channel's root step for this frame by its mode's key list (FDAT_202's func_8004E22C). */
s32 func_8004E448(Obj8004EE14 *arg0, Sub8004F1D4 *arg1, Sub8004F1D4 *arg2, Sub8004DE88 *arg3, Sub8004DE88 *arg4) {
    SVECTOR d;
    SVECTOR d2;
    SVECTOR r;
    MATRIX mat;
    SVECTOR save;
    MotionClip *c;
    u16 *p;
    MotionMark *k;
    MotionMark *kp;
    Vec3s *tr;
    Vec3s *q;
    s32 n;
    s32 two;
    s32 t;
    s32 i;
    s32 prev;
    s32 lim;
    s32 limy;
    s32 clamped;
    s32 l0;

    c = ((MotionCh *)arg0)->clip;
    p = (u16 *)((u8 *)c + (c->anims[((MotionCh *)arg0)->mode] + 0xC));
    n = p[3];
    k = (MotionMark *)(p + 4);
    two = n & 0x8000;
    n &= 0x7FFF;
    tr = (Vec3s *)(k + n);
    if (((MotionCh *)arg0)->val >= 0) {
        if (((MotionCh *)arg0)->frame == 0) {
            d.vx = k->x;
            d.vy = k->y;
            d.vz = k->z;
            if (two) {
                *(Sub8004DE88 *)arg1 = *(Sub8004DE88 *)arg2;
                d2.vx = tr->x;
                d2.vy = tr->y;
                d2.vz = tr->z;
            }
            t = k->frame;
            goto turn;
        }
    } else if (((MotionCh *)arg0)->frame == 0) {
        d.vx = k[n - 1].x;
        d.vy = k[n - 1].y;
        d.vz = k[n - 1].z;
        if (two) {
            *(Sub8004DE88 *)arg1 = *(Sub8004DE88 *)arg2;
            q = tr + n - 1;
            d2.vx = q->x;
            d2.vy = q->y;
            d2.vz = q->z;
        }
        kp = (MotionMark *)tr - 2;
        goto delta;
    } else if (k->frame >= ((MotionCh *)arg0)->frame) {
        d.vx = -k->x;
        d.vy = -k->y;
        d.vz = -k->z;
        if (two) {
            d2.vx = -tr->x;
            d2.vy = -tr->y;
            d2.vz = -tr->z;
        }
        t = -k->frame;
        goto turn;
    }
    kp = k;
    for (i = 0; i < n; kp++, i++) {
        if (kp->frame >= ((MotionCh *)arg0)->frame) {
            if (((MotionCh *)arg0)->frame == kp->frame) {
                t = ((MotionCh *)arg0)->frame;
                d.vx = kp->x;
                d.vy = kp->y;
                d.vz = kp->z;
                if (two) {
                    q = &tr[i];
                    d2.vx = q->x;
                    d2.vy = q->y;
                    d2.vz = q->z;
                }
                goto next;
            }
            if (i >= n - 1) {
                kp--;
            }
            t = ((MotionCh *)arg0)->frame;
            prev = kp->frame;
            d.vx = kp->x;
            d.vy = kp->y;
            d.vz = kp->z;
            if (two) {
                q = &tr[i];
                d2.vx = q->x;
                d2.vy = q->y;
                d2.vz = q->z;
            }
            if (((MotionCh *)arg0)->val >= 0) {
                kp++;
            } else {
                kp--;
            }
            t = kp->frame - t;
            prev = kp->frame - prev;
            d.vx = kp->x - d.vx;
            d.vy = kp->y - d.vy;
            d.vz = kp->z - d.vz;
            d.vx = d.vx * t / prev;
            d.vy = d.vy * t / prev;
            d.vz = d.vz * t / prev;
            if (two) {
                q = &tr[i];
                d2.vx = q->x - d2.vx;
                d2.vy = q->y - d2.vy;
                d2.vz = q->z - d2.vz;
                d2.vx = d2.vx * t / prev;
                d2.vy = d2.vy * t / prev;
                d2.vz = d2.vz * t / prev;
            }
            save = d;
            lim = ((MotionCh *)arg0)->unk6 * 4;
            limy = ((MotionCh *)arg0)->unk8 * 2;
            clamped = 0;
            if (d.vx > lim) {
                d.vx = lim;
                clamped = 1;
            } else if (d.vx < -lim) {
                d.vx = -lim;
                clamped = 1;
            }
            if (d.vz > lim) {
                d.vz = lim;
                clamped = 1;
            } else if (d.vz < -lim) {
                d.vz = -lim;
                clamped = 1;
            }
            if (d.vy > limy) {
                d.vy = limy;
                clamped = 1;
            } else if (d.vy < -limy) {
                d.vy = -limy;
                clamped = 1;
            }
            if (clamped) {
                l0 = SquareRoot0(save.vx * save.vx + save.vy * save.vy + save.vz * save.vz);
                t = t * SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) / l0;
            }
            goto turn;
        }
    }
next:
    if (((MotionCh *)arg0)->val >= 0) {
        kp++;
    } else {
        kp--;
    }
delta:
    d.vx = kp->x - d.vx;
    d.vy = kp->y - d.vy;
    d.vz = kp->z - d.vz;
    if (two) {
        q = &tr[i];
        d2.vx = q->x - d2.vx;
        d2.vy = q->y - d2.vy;
        d2.vz = q->z - d2.vz;
    }
    t = kp->frame - t;
turn:
    r.vx = arg1->unk0;
    r.vy = 0x800 - arg1->unk2;
    r.vz = arg1->unk4;
    RotMatrixYXZ(&r, &mat);
    ApplyMatrixSV(&mat, &d, (SVECTOR *)arg3);
    arg3->unk0 >>= 2;
    arg3->unk2 >>= 2;
    arg3->unk4 >>= 2;
    *(SVECTOR *)arg4 = d2;
    if (t == 0) {
        t = 1;
    }
    return t;
}

void func_8004EBA8(Obj8004EE14 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u16 *p;

    if (((MotionCh *)arg0)->mode != arg1) {
        p = (u16 *)((u8 *)((MotionCh *)arg0)->clip + (((MotionCh *)arg0)->clip->anims[arg1] + 0xC));
        ((MotionCh *)arg0)->unk6 = p[0] >> 2;
        ((MotionCh *)arg0)->unk8 = p[1] >> 2;
        ((MotionCh *)arg0)->aux = arg3;
    set:
        ((MotionCh *)arg0)->mode = arg1;
        ((MotionCh *)arg0)->val = arg2;
        if (arg2 >= 0) {
            ((MotionCh *)arg0)->frame = 0;
        } else {
            ((MotionCh *)arg0)->frame = ((MotionAnim *)(((MotionCh *)arg0)->clip->anims[((MotionCh *)arg0)->mode] + (s32)((MotionCh *)arg0)->clip))->nframes - 1;
        }
        ((MotionCh *)arg0)->key = 0;
        ((MotionCh *)arg0)->nkeys = 0;
        return;
    }
    if (((MotionCh *)arg0)->val != arg2) {
        goto set;
    }
}

#ifdef AC_PIE
void func_8004EC58(Obj8004EE14 *arg0, s32 arg1, uptr arg2) {
#else
void func_8004EC58(Obj8004EE14 *arg0, s32 arg1, s32 arg2) {
#endif
    MotionKey *dst = ((MotionCh *)arg0)->keys;
#ifdef AC_PIE
    MotionKey *src = (MotionKey *)Ps1_PtrFromUptr(arg2);
#else
    MotionKey *src = (MotionKey *)arg2;
#endif

    ((MotionCh *)arg0)->nkeys = arg1;
    ((MotionCh *)arg0)->key = 0;
    if (arg1 == 0xFF) {
        arg1 = 1;
    }
    while (--arg1 != -1) {
        *dst++ = *src++;
    }
}

void func_8004ECB4(Obj8004EE14 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (((MotionCh *)arg0)->mode != arg1) {
        ((MotionCh *)arg0)->aux = arg3;
    set:
        ((MotionCh *)arg0)->mode = arg1;
        ((MotionCh *)arg0)->val = arg2;
        return;
    }
    if (((MotionCh *)arg0)->val != arg2) {
        goto set;
    }
}

s32 func_8004ECEC(Sub8007618C_fdat202 *arg0) {
    return arg0->unkA == 0;
}

s32 func_8004ECF8(Sub8007618C *arg0) {
    MotionClip *c = ((MotionCh *)arg0)->clip;
    u16 *p = (u16 *)((u8 *)c + (c->anims[((MotionCh *)arg0)->mode] + 0xC));
    MotionMarks *h = (MotionMarks *)(p + 2);
    s32 n = h->nframes;
    s32 half = (n + 1) >> 1;
    s32 nmarks = h->nmarks;
    s32 f;
    MotionMark *k;
    s32 prev;
    s32 i;

    if (((MotionCh *)arg0)->val > 0) {
        k = h->marks;
        prev = 0;
        for (i = 0; i < nmarks; i++, k++) {
            f = k->frame;
            if (f >= half) {
                return ((MotionCh *)arg0)->frame >= prev && f >= ((MotionCh *)arg0)->frame;
            }
            prev = f;
        }
    } else if (((MotionCh *)arg0)->val < 0) {
        k = h->marks + nmarks - 1;
        prev = n;
        for (i = 0; i < nmarks; i++, k--) {
            f = k->frame;
            if (f <= n) {
                return prev >= ((MotionCh *)arg0)->frame && f <= ((MotionCh *)arg0)->frame;
            }
            prev = f;
        }
    }
    return 0;
}

s32 func_8004EE14(Obj8004EE14 *arg0) {
    s32 tbl;

    if (arg0->unkC > 0) {
        tbl = (s32)arg0->unk1C;
        return arg0->unkA >= ((Elem8004EE14 *)(((Sub8004EE14 *)tbl)->unkC[arg0->unk0] + tbl))->unk10 - 1;
    }
    return arg0->unkA < 1;
}

s32 func_8004EE68(Obj8004EE14 *arg0) {
    Sub8004ECA8 *tbl = arg0->unk1C;
    s32 len = ((Elem8004ECA8 *)(tbl->unkC[arg0->unk0] + (s32)tbl))->unk10;

    arg0->unkA += arg0->unkC;
    if (arg0->unkA >= len) {
        arg0->unkA -= len;
    } else if (arg0->unkA < 0) {
        arg0->unkA += len;
    }
#ifdef AC_NATIVE
    return 0;
#endif
}

void func_8004EEC4(Obj8004EE14 *arg0) {
    s32 tbl;
    s16 step;
    s16 pos;
    s16 pos2;

    step = arg0->unkC;
    if (step > 0) {
        tbl = (s32)arg0->unk1C;
        pos = arg0->unkA;
        if (pos < ((Elem8004EE14 *)(((Sub8004EE14 *)tbl)->unkC[arg0->unk0] + tbl))->unk10 - 1) {
            arg0->unkA = pos + step;
        }
    } else {
        pos2 = arg0->unkA;
        if (pos2 > 0) {
            arg0->unkA = pos2 + step;
        }
    }
}

s32 func_8004EF38(Sub8007618C_fdat202 *arg0) {
    Sub8004ECA8 *tbl;

    if (arg0->unkC > 0) {
        tbl = arg0->unk1C;
        return ((Elem8004ECA8 *)(tbl->unkC[arg0->unk0] + (s32)tbl))->unk10 - 1;
    }
    return 0;
}

s32 func_8004EF78(Obj8004EE14 *arg0) {
#define M ((MotionCh *)arg0)
    s32 n;
    s32 t;

    t = ++M->time;
    n = *(u16 *)((u8 *)M->clip + M->clip->lenOff);
    n += M->unk1;
    if ((s16)t >= n) {
        M->unk1 = 0xFF;
        return 1;
    }
    return 0;
#undef M
}

/* A motion's sound keys (FDAT_202's func_8004EDAC). */
void func_8004EFC8(arg0, arg1) Sub8007618C *arg0; Sub8004F1D4 *arg1; {
    MotionCh *m = (MotionCh *)arg0;
    MotionKey *k;
    s32 v;

    if (m->nkeys == 0) {
        return;
    }
    k = &m->keys[m->key];
    if (m->nkeys == 0xFF) {
        if (k->unk3 < 0x40) {
            u8 *b;

            func_8004CE38(k->unk1, (u8 *)((k->unk0 << 8) + (s32)(b = (u8 *)D_8019D838 + 0x1000)), arg1, k->unk2, 0x1F40, 0x2710, k->unk3);
        } else {
            u8 *b;

            v = k->unk3 - 0x40;
            func_8004CE38(k->unk1, (u8 *)((k->unk0 << 8) + (s32)(b = (u8 *)D_8019D838 + 0x1000)), arg1, k->unk2, v * 250, (v * 625) >> 1, 0);
        }
        return;
    }
    if (m->frame == k->unk0) {
        if (k->unk3 < 0x40) {
            func_8004D04C(k->unk1, arg1, k->unk2, k->unk3);
        } else {
            v = k->unk3 - 0x40;
            func_8004CE38(k->unk1, NULL, arg1, k->unk2, v * 250, (v * 625) >> 1, 0);
        }
        if (++m->key >= m->nkeys) {
            m->key = 0;
        }
    }
}

s32 func_8004F190(Elem8004F1D4 *arg0, s32 arg1, s32 arg2) {
    Osc *o = (Osc *)arg0;
    s32 r;

    o->timer -= o->step;
    if ((s16)o->timer <= 0) {
        o->timer += arg2;
        r = arg1 + o->b;
    } else {
        r = arg1 + o->a;
    }
    return r;
}

s32 func_8004F1D4(Obj8004EE14 *arg0, Sub8004F1D4 *arg1) {
    arg1->unk0 = func_8004F190(&arg0->unk20[0], arg1->unk0, arg0->unk3);
    arg1->unk2 = func_8004F190(&arg0->unk20[1], arg1->unk2, arg0->unk3);
    arg1->unk4 = func_8004F190(&arg0->unk20[2], arg1->unk4, arg0->unk3);
#ifdef AC_NATIVE
    return 0;
#endif
}

s32 func_8004F240(Obj8004EE14 *arg0, Sub8004F1D4 *arg1) {
    u8 count;

    func_8004EFC8();
    func_8004EE68(arg0);
    func_8004F1D4(arg0, arg1);
    count = arg0->unk2 - 1;
    arg0->unk2 = count;
    return count;
}

s32 func_8004F29C(Obj8004EE14 *arg0, Sub8004F1D4 *arg1) {
    u8 count;

    func_8004EEC4(arg0);
    func_8004F1D4(arg0, arg1);
    count = arg0->unk2 - 1;
    arg0->unk2 = count;
    return count;
}

s32 func_8004F2F0(Obj8004EE14 *arg0, Sub8004F1D4 *arg1, Sub8004F1D4 *arg2) {
    u8 count;

    func_8004EE68(arg0);
    arg1->unk0 = func_8004F190(&arg0->unk20[0], arg1->unk0, arg0->unk3);
    arg1->unk2 = func_8004F190(&arg0->unk20[1], arg1->unk2, arg0->unk3);
    arg1->unk4 = func_8004F190(&arg0->unk20[2], arg1->unk4, arg0->unk3);
    arg2->unk0 = func_8004F190(&arg0->unk20[3], arg2->unk0, arg0->unk3);
    arg2->unk2 = func_8004F190(&arg0->unk20[4], arg2->unk2, arg0->unk3);
    arg2->unk4 = func_8004F190(&arg0->unk20[5], arg2->unk4, arg0->unk3);
    count = arg0->unk2 - 1;
    arg0->unk2 = count;
    return count;
}

void func_8004F3BC(void) {
}

/* Reads n sectors' pairs over the serial link (the link cable, not the memory card): each exchange sends 'R', 'C' and the next two words and
   stores the two words it gets back; stops early on an error or a failed wait. */
void func_8004F3C4(u16 *in, u16 *out, s32 n) {
    CardLink *s;

    if (--n != -1) {
        s = D_80049F90;
        do {
            D_8004A28C = D_8004A293 = 0;
            D_8004A298 = 0x52;
            D_8004A29F = 0x43;
            D_8004A29A = *in++;
            D_8004A29C = *in;
            func_80029B70(s->rfd, s->rx, 8);
            D_800895C4 = func_8001628C();
            func_80029B80(s->wfd, s->tx, 8);
            in++;
            if (D_800895C8 != 0) {
                return;
            }
            if (func_8004BEB0() == 0) {
                return;
            }
            *out++ = s->rx[1];
            *out++ = s->rx[2];
        } while (--n != -1);
    }
}

/* The link's handshake: each side offers to be 'S', or 'M' if it has waited with nothing back, until they agree on
   different roles. The master's player is the first of the pair, the slave's the second (with the first copied to it). They
   swap their builds, and the packets are cleared for the game. */
void func_8004F4E0(void) {
#ifdef AC_NATIVE
    u16 local_tag = (u16)(0xA200u | (Host_Config()->vs_auto_p2 ? 1u : 0u) | (Host_SioIsHost() ? 2u : 0u));
    u16 peer_tag = 0;
#endif
top:
    D_8004A28D = 0;
    D_8004A28C = D_8004A293 = 0;
    D_8004A299 = 'S';
    D_8004A298 = 'R';
    D_8004A29F = 'C';
#ifdef AC_NATIVE
    D_8004A29A = local_tag;
    D_80049F90[0].rx[1] = 0;
#endif
    func_80029B70(D_8004A284, &D_8004A28C, 8);
    D_800895C4 = func_8001628C();
    while (((s32 (*)())func_800309A8)(3, 1, 0) == 0) {
        if (func_80016278(D_800895C4) >= 0x708) {
#ifdef AC_NATIVE
            Host_Log("[vs] link handshake timeout (waiting for peer ready, connected=%d)\n",
                     Host_SioIsConnected());
#endif
            D_800895C8 = 1;
            return;
        }
        D_8004A299 = 'M';
    }
    D_800895C4 = func_8001628C();
    func_80029B80(D_80049F90[0].wfd, D_80049F90[0].tx, 8);
    if (D_800895C8 != 0) {
#ifdef AC_NATIVE
        Host_Log("[vs] link handshake aborted during tx (connected=%d)\n",
                 Host_SioIsConnected());
#endif
        return;
    }
    if (func_8004BEB0() == 0) {
#ifdef AC_NATIVE
        Host_Log("[vs] link handshake rx timeout (connected=%d)\n",
                 Host_SioIsConnected());
#endif
        return;
    }
    if ((D_8004A28D == 'M' || D_8004A28D == 'S') && D_8004A28D != D_8004A299) {
        goto agreed;
    }
#ifdef AC_NATIVE
    VSync(((rand() + (Host_SioIsHost() ? 0 : 7)) & 0xF) + 3);
#else
    VSync((rand() & 0xF) + 3);
#endif
    goto top;
agreed:
#ifdef AC_NATIVE
    peer_tag = D_80049F90[0].rx[1];
#endif
    if (D_8004A299 == 'M') {
        D_80039D30 = (void *)&D_80040FA0[0];
        D_80039D34 = (uptr)&D_80040FA0[1];
        D_8019B481 = 1;
    } else {
        D_80039D30 = (void *)&D_80040FA0[1];
        D_80039D34 = (uptr)&D_80040FA0[0];
        D_80040FA0[1] = D_80040FA0[0];
        D_8019B481 = 0;
    }
    func_8004F3C4((u16 *)((u8 *)D_80039D30 + 0x254), (u16 *)(D_80039D34 + 0x254), 0x4F);
#ifdef AC_NATIVE
    if (D_800895C8 == 0) {
        int use_auto_p2 = Ac1_ResolveLinkAutoP2(local_tag, peer_tag, D_8019B481 != 0);
        int parts0 = Ac1_CountEquippedParts((const u8 *)&D_80040FA0[0] + 0x254);
        int parts1 = Ac1_CountEquippedParts((const u8 *)&D_80040FA0[1] + 0x254);
        int swapped = 0;
        if (use_auto_p2 && parts0 < parts1) {
            Obj800781F0 tmp_ac = D_80040FA0[0];
            void *tmp_ptr = D_80039D30;
            D_80040FA0[0] = D_80040FA0[1];
            D_80040FA0[1] = tmp_ac;
            D_80039D30 = (void *)D_80039D34;
            D_80039D34 = (uptr)tmp_ptr;
            swapped = 1;
        }
        Host_Log("[vs] link auto_p2=%d parts=(p1:%d, p2:%d) swapped=%d local_slot=%d\n",
                 use_auto_p2, parts0, parts1, swapped,
                 (D_80039D30 == (void *)&D_80040FA0[1]) ? 2 : 1);
    } else {
        Host_Log("[vs] link build exchange aborted (connected=%d)\n",
                 Host_SioIsConnected());
    }
#endif
    gLinkWord8C = D_8004A290 = D_8004A294 = gLinkWord98 = gLinkWord9C = D_8004A2A0 = 0;
    D_8004A28C = 'R';
    D_8004A293 = 'C';
}

/* Loads the player's model into slot's model (0x80 up): its file, named from the build's number at 0x27B
   ("P0\PA00.T": over 20, tens, units), then each part it wears (0x27D-0x284, 0xFF: none), into the
   heap at D_8019B488. Parts of the fourth kind 8-15 leave out the sixth. */
void func_8004F7C8(s32 slot) {
    s32 saved;
    s32 model;
    s32 base;

    D_800895D1[0] = PLAYER->unk27B / 20 + '0';
    D_800895D1[4] = PLAYER->unk27B / 10 + '0';
    D_800895D1[5] = PLAYER->unk27B % 10 + '0';
    saved = D_8004A394;
    func_80016678(0, &D_800895D1[-1]);
    func_800165E4(0, 1, (u32 *)*D_8019B488);
    func_80072B40((BlockSlot *)&D_8019B4A0[slot], (s32 *)*D_8019B488, slot);
    model = slot + 0x80;
    *D_8019B488 += func_80053008(*D_8019B488, 0, 0, model);
    base = slot * 16;
    if (PLAYER->unk27D[0] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[0] + 2, model, base + 0xE0);
    }
    if (PLAYER->unk27D[1] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[1] + 0xA, model, base + 0xE1);
    }
    if (PLAYER->unk27D[2] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[2] + 0x2C, model, base + 0xE2);
    }
    if (PLAYER->unk27D[3] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[3] + 0x58, model, base + 0xE3);
    }
    if (PLAYER->unk27D[4] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[4] + 0x3C, model, base + 0xE4);
    }
    if (!(PLAYER->unk27D[3] >= 8 && PLAYER->unk27D[3] < 0x10) && PLAYER->unk27D[5] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[5] + 0x46, model, base + 0xE5);
    }
    if (PLAYER->unk27D[6] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[6] + 0x6C, model, base + 0xE6);
    }
    if (PLAYER->unk27D[7] != 0xFF) {
        *D_8019B488 += func_800531F8(*D_8019B488, 0, PLAYER->unk27D[7] + 0x8E, model, base + 0xE7);
    }
    *(s32 *)((u8 *)D_8019D96C[model] + D_8019D96C[model]->unk8 + 4) |= 1;
    D_8004A394 = saved;
}

void func_8004FB8C(u16 *arg0, u16 *arg1) {
    u16 a;
    u16 b;

    a = *arg0;
    b = *arg1;
    if (a >= 0x7980 && a <= 0x7B80) {
        *arg0 = a + 0x240;
    } else if (a == 0x7F90) {
        *arg0 = a + 0x40;
    }
    if ((b & 0x1F) == 0x1B || (b & 0x1F) == 0x1C) {
        *arg1 = b & 0xFFEF;
    }
}

/* func_8004FB8C, then a brighter colour (+0x40 each) for texture pages whose low bits are 0x18. */
void func_8004FBDC(u16 *clut, u16 *tpage, u8 *r, u8 *g, u8 *b) {
    func_8004FB8C(clut, tpage);
    if ((*tpage & 0x1F) == 0x18) {
        *r += 0x40;
        *g += 0x40;
        *b += 0x40;
    }
}

/* func_8004FBDC with a fourth byte to brighten. */
void func_8004FC6C(u16 *clut, u16 *tpage, u8 *a, u8 *b, u8 *c, u8 *d) {
    func_8004FB8C(clut, tpage);
    if ((*tpage & 0x1F) == 0x18) {
        *a += 0x40;
        *b += 0x40;
        *c += 0x40;
        *d += 0x40;
    }
}

/* Applies the texture tweaks to a TMD's textured flat primitives: func_8004FBDC to the three-point
   ones (modes 0x24, 0x34, 0xA4, 0xB4 under mask 0xBC), func_8004FC6C to the four-point ones, in
   every object's primitives and its extra ones (TmdObj's unkE). The header word is read before
   the pointer moves on, so its mode is shifted from the word rather than loaded as a byte. */
void func_8004FD18(u8 *tmd) {
    TmdObj *o;
    s32 n;
    u32 *p;
    s32 cnt;
    u8 *pk;
    u32 w;
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches */

    n = *(s32 *)(tmd + 8);
    o = (TmdObj *)(tmd + 0xC);
    while (--n != -1) {
        cnt = o->nprim + (o->unkE & 0x1FF);
        p = o->prim;
        while (--cnt != -1) {
            pk = (u8 *)(p + 1);
            w = *p;
            p = (u32 *)(pk + ((u8 *)p)[1] * 4);
            switch ((s32)(w >> 24) & 0xBC) {
            case 0x24:
            case 0x34:
            case 0xA4:
            case 0xB4:
                func_8004FBDC((u16 *)(pk + 2), (u16 *)(pk + 6), pk, pk + 4, pk + 8);
                break;
            case 0x2C:
            case 0x3C:
            case 0xAC:
            case 0xBC:
                func_8004FC6C((u16 *)(pk + 2), (u16 *)(pk + 6), pk, pk + 4, pk + 8, pk + 0xC);
                break;
            }
        }
        o++;
    }
}

/* Loads a two-player mission once the link has agreed: the arena's file, split by size-prefixed blocks into the map's
   tables, lights, models and motions, then the two players' builds and actors. */
void func_8004FE84(void) {
    s32 *p;
    u8 *r;
    u8 *b;
    Actor *a;
    Actor *c;
    s32 k;
    s32 *q;

    D_8019B484 = (Obj80077A7C *)D_801B80C8;
    func_8004F4E0();
    if (D_800895C8 == 0) {
        if (!(D_80039D2A & 1)) {
            D_8019B480 = D_800411F8;
        } else {
            D_8019B480 = D_80041594;
        }
        D_8019B496.vx = 0x80;
        D_8019B496.vz = 0x40;
        k = D_80039D00;
        q = (s32 *)D_800AD730;
        D_8019B490 = 0;
        D_8019B492 = 0;
        D_8019B48C = 0;
        D_8019B496.vy = 0;
        gHeapTop = (u8 *)q;
        if (k == 0) {
            func_800165E4(1, 0x64, q);
            func_80011FD8(q);
        }
        func_800165E4(1, D_8019B480, q);
#ifdef AC_NATIVE
        if (D_8019B480 >= 0x50u && D_8019B480 <= 0x54u) {
            extern void Ac1_LoadTimsSkipFirst(u32 *arg0);
            Ac1_LoadTimsSkipFirst((u32 *)q);
        } else {
            func_80011FD8(q);
        }
#else
        func_80011FD8(q);
#endif
        p = (s32 *)gHeapTop;
        func_800165E4(2, 0xC8, p);
        func_80053244(0x28, p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        gHeapTop = (u8 *)(p + 1);
        r = (u8 *)(p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_8004C9B0(0, (u32 *)r, (u8 *)(p + 1));
        gHeapTop = (u8 *)p;
        p = (s32 *)((u8 *)p + (*p + 4));
        func_80015508(D_80041EC6, p + 1, (u32)*p >> 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800154D8((u8 *)D_800AD1B0, (u8 *)(p + 1), (u32)*p >> 2);
        func_80056354();
        func_80056450();
        func_800165E4(2, D_8019B480 * 2, D_801B80C8);
#ifdef AC_NATIVE
        Ac1_RelocateLinkStage(D_8019B480);
#endif
        p = (s32 *)gHeapTop;
        func_800165E4(2, (D_8019B480 * 2) | 1, p);
        func_80053244(0x104, p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_80053244(0x80, p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_80053244(0xA0, p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_80057390(0, (Sub80053304 *)(p + 1));
        p = (s32 *)((u8 *)p + (*p + 4));
        D_801C40EC = p + 1;
        p = (s32 *)((u8 *)p + (*p + 4));
        gHeapTop = (u8 *)func_8004CA5C(p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800154D8((u8 *)D_8008D190, (u8 *)(p + 1), (u32)*p >> 2);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_8006CE7C();
        func_80071198((u8 *)(p + 1), *p);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800726D0(p + 1);
        p = (s32 *)((u8 *)p + (*p + 4));
        func_8007256C((u16 *)(p + 1));
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800564CC((u8 *)(p + 1));
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        func_80072BDC((u16 *)(p + 1));
        ((void (* __ptr32 *)(void))D_8019B484)[5]();
        {
            u16 y = *(u16 *)((Player80039D18 *)&D_80040FA0[1])->unk254;
            u16 m = *(u16 *)((Player80039D18 *)&D_80040FA0[0])->unk254;

            if (m < y) {
                m = y;
            }
            D_8019B494 = m * 22;
        }
        D_80039D18 = &D_80040FA0[0];
        func_8004F7C8(0);
        b = (u8 *)D_8019B4F8;
        a = (Actor *)(b + 0x58);
        ((MissionPair *)b)->rec[0].id = 0;
        func_80077894((Obj80077854 *)a, b);
        func_8007D704(a);
        {
            void *q = D_80039D18;

            D_80039D18 = &D_80040FA0[1];
            ((Obj800781F0 *)q)->unk394 = (void *)a;
        }
        ((MissionPair *)D_8019B4F8)->actor[0].unk36 = 1;
        func_8004F7C8(1);
        c = (Actor *)(b + 0x1C8);
        ((MissionPair *)D_8019B4F8)->rec[1].id = 1;
        func_80077894((Obj80077854 *)c, b + 0x2C);
        func_8007D704(c);
        ((Obj800781F0 *)D_80039D18)->unk394 = (void *)c;
        ((MissionPair *)D_8019B4F8)->actor[1].unk36 = 2;
        {
            ModelInfo *m = D_8019DB6C[((Actor *)D_80039D30->unk394)->unk8.pad];

            func_8004FD18((u8 *)m + ((s32 *)m)[2]);
        }
    }
}

/* The part of a segment inside a circle (radius squared r2), in the plane: solved along the longer\n   axis as a line through its slope m (6.6 fixed point), the crossings clamped to the segment's ends.\n   The ends go to ox0, oz0, ox1, oz1; 0 when the line misses the circle or the segment is a point. */
s32 func_8005034C(s32 x0, s32 z0, s32 x1, s32 z1, s32 r2, s32 *ox0, s32 *oz0, s32 *ox1, s32 *oz1) {
    s32 dx;
    s32 dz;
    s32 adx;
    s32 adz;
    s32 m;
    s32 c;
    s32 a2;
    s32 b2;
    s32 d;
    s32 s;
    s32 t;
    s32 rx0;
    s32 rz0;
    s32 rx1;
    s32 rz1;

    dx = x1 - x0;
    adx = abs(dx);
    dz = z1 - z0;
    adz = abs(dz);
    if (adz < adx) {
    xmajor:
        m = (dz << 6) / dx;
        c = ((-m * x0) >> 6) + z0;
        a2 = m * m + 0x1000;
        b2 = (m * c) << 1;
        t = c * c - r2;
        d = (b2 >> 6) * (b2 >> 6) - (a2 >> 4) * (t >> 6);
        if (d < 0) {
            return 0;
        }
        s = SquareRoot0(d) << 6;
        rx0 = ((-b2 + s) << 5) / a2;
        rx1 = ((-b2 - s) << 5) / a2;
        if (dx < 0) {
            t = x0;
            x0 = x1;
            x1 = t;
            t = z0;
            z0 = z1;
            z1 = t;
        }
        if (rx0 < x0) {
            rx0 = x0;
            rz0 = z0;
        } else if (x1 < rx0) {
            rx0 = x1;
            rz0 = z1;
        } else {
            rz0 = ((m * rx0) >> 6) + c;
        }
        if (rx1 < x0) {
            rx1 = x0;
            rz1 = z0;
        } else if (x1 < rx1) {
            rx1 = x1;
            rz1 = z1;
        } else {
            rz1 = ((m * rx1) >> 6) + c;
        }
    } else if (adx < adz) {
        m = (dx << 6) / dz;
        c = ((-m * z0) >> 6) + x0;
        a2 = m * m + 0x1000;
        b2 = (m * c) << 1;
        t = c * c - r2;
        d = (b2 >> 6) * (b2 >> 6) - (a2 >> 4) * (t >> 6);
        if (d < 0) {
            return 0;
        }
        s = SquareRoot0(d) << 6;
        rz0 = ((-b2 + s) << 5) / a2;
        rz1 = ((-b2 - s) << 5) / a2;
        if (dz < 0) {
            t = z0;
            z0 = z1;
            z1 = t;
            t = x0;
            x0 = x1;
            x1 = t;
        }
        if (rz0 < z0) {
            rx0 = x0;
            rz0 = z0;
        } else if (z1 < rz0) {
            rx0 = x1;
            rz0 = z1;
        } else {
            rx0 = ((m * rz0) >> 6) + c;
        }
        if (rz1 < z0) {
            rx1 = x0;
            rz1 = z0;
        } else if (z1 < rz1) {
            rx1 = x1;
            rz1 = z1;
        } else {
            rx1 = ((m * rz1) >> 6) + c;
        }
    } else {
        if (dx != 0) {
            goto xmajor;
        }
        return 0;
    }
    *ox0 = rx0;
    *oz0 = rz0;
    *ox1 = rx1;
    *oz1 = rz1;
    return 1;
}

/* For each homing projectile (func_80082FC0) in flight that the player did not fire,
   func_80050AF0 with D_800895DC and arg0 / arg1. */
void func_800506A4(s32 arg0, s32 arg1) {
    s32 mine = ((s32 *)D_80039D18)[0x394 / 4] & 0x7FFFFFFF;
    Elem8008223C *p = D_801A60C4;
    s32 i = 0x100;

    do {
        if (((EffHead *)p)->pos.pad == 0 && ((EffHead *)p)->tick == func_80082FC0
            && ((EffHead *)p)->life > 0 && (((EffHead *)p)->unk8 & 0x7FFFFFFF) != mine) {
            func_80050AF0(p, &D_800895DC, &D_800895DC, &D_800895DC, arg0, arg1);
        }
        p++;
    } while (--i != 0);
}

void func_800507B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3, Sub800507B8 *arg4) {
    arg4->unk0 = (((-arg1 * arg2 - arg0 * arg3) >> 12) * 23) / D_80039D18->unk270;
    arg4->unk2 = (((arg1 * arg3 - arg0 * arg2) >> 12) * 23) / D_80039D18->unk270;
}

/* Draws the radar segment (x0, z0)-(x1, z1), clipped to its circle (radius squared 0x1E4, by
   func_8005034C), as a LINE_F2 in *col around the radar's centre (0x11A, 0x50), at depth 10.
   Retail sets the length and code twice. */
void func_80050858(s32 x0, s32 z0, s32 x1, s32 z1, s32 *col) {
    LineF2 *p;

    if (func_8005034C(x0, z0, x1, z1, 0x1E4, &x0, &z0, &x1, &z1) != 0) {
        p = (LineF2 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)p + sizeof(LineF2);
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        *(u32 *)&p->r0 = *col;
#ifdef AC_NATIVE
        {
            const s32 ui_m = fdat203_ui_margin();
            p->x0 = x0 + 0x11A + ui_m;
            p->y0 = z0 + 0x50;
            p->x1 = x1 + 0x11A + ui_m;
            p->y1 = z1 + 0x50;
        }
#else
        p->x0 = x0 + 0x11A;
        p->y0 = z0 + 0x50;
        p->x1 = x1 + 0x11A;
        p->y1 = z1 + 0x50;
#endif
        setlen(p, 3);
        setcode(p, 0x40);
        setlen(p, 3);
        setcode(p, 0x40);
#ifdef AC_PIE
        addPrim((u32 *)Ps1_PtrUnwrap(gRenderGlobal.ot) + 10, p);
#else
        addPrim(gRenderGlobal.ot + 10, p);
#endif
    }
}

/* Draws a box on the radar: the corners box[0]-box[1] (x and z) relative to the player's actor,
   turned by sn / cs into radar points (func_800507B8), joined by four lines in *col. */
void func_80050998(SVECTOR *box, s32 *col, s32 sn, s32 cs) {
    Sub800507B8 a;
    Sub800507B8 b;
    Sub800507B8 c;
    Sub800507B8 d;
    s32 x0;
    s32 z0;
    s32 x1;
    s32 z1;

    x0 = D_80039D18->unk394->unk8.unk0 - box[0].vx;
    x1 = D_80039D18->unk394->unk8.unk0 - box[1].vx;
    z0 = D_80039D18->unk394->unk8.unk4 - box[0].vz;
    z1 = D_80039D18->unk394->unk8.unk4 - box[1].vz;
    func_800507B8(x0, z0, sn, cs, &a);
    func_800507B8(x1, z0, sn, cs, &b);
    func_800507B8(x1, z1, sn, cs, &c);
    func_800507B8(x0, z1, sn, cs, &d);
    func_80050858(a.unk0, a.unk2, b.unk0, b.unk2, col);
    func_80050858(b.unk0, b.unk2, c.unk0, c.unk2, col);
    func_80050858(c.unk0, c.unk2, d.unk0, d.unk2, col);
    func_80050858(d.unk0, d.unk2, a.unk0, a.unk2, col);
}

/* FDAT_202's func_800501DC (a radar dot) for this unit: around its player's unit. */
void func_80050AF0(SVECTOR *pos, u8 *up, u8 *base, u8 *down, s32 sn, s32 cs) {
    s32 dx;
    s32 dz;
    s32 y;
    LineF3 *p;
    Obj800781F0 *P = D_80039D18;
    s32 unused[2];

    dx = ((Actor *)P->unk394)->unk8.vx - pos->vx;
    if (dx > ((Player80039D18 *)P)->unk270 || dx < -((Player80039D18 *)P)->unk270) {
        return;
    }
    dz = ((Actor *)P->unk394)->unk8.vz - pos->vz;
    if (dz > ((Player80039D18 *)P)->unk270 || dz < -((Player80039D18 *)P)->unk270) {
        return;
    }
    if (dx * dx + dz * dz > (s32)((Player80039D18 *)P)->unk204) {
        return;
    }
    p = (LineF3 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)p + sizeof(LineF3);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    y = ((Actor *)P->unk394)->unk8.vy - pos->vy;
    func_800507B8(dx, dz, sn, cs, &p->x0);
    if (y >= 0) {
        if (y > 0x1000) {
            y = 0x1000;
        }
        LoadAverageCol(base, up, 0x1000 - y, y, &p->r0);
#ifdef AC_NATIVE
        p->x0 += 0x11A + fdat203_ui_margin();
#else
        p->x0 += 0x11A;
#endif
        p->y0 += 0x4F;
        p->x1 = p->x0 - 1;
        p->y1 = p->y0 + 1;
        p->x2 = p->x0 + 1;
        p->y2 = p->y0 + 1;
    } else {
        y = -y;
        if (y > 0x1000) {
            y = 0x1000;
        }
        LoadAverageCol(base, down, 0x1000 - y, y, &p->r0);
#ifdef AC_NATIVE
        p->x0 += 0x11A + fdat203_ui_margin();
#else
        p->x0 += 0x11A;
#endif
        p->y0 += 0x51;
        p->x1 = p->x0 - 1;
        p->y1 = p->y0 - 1;
        p->x2 = p->x0 + 1;
        p->y2 = p->y0 - 1;
    }
    setlen(p, 5);
    setcode(p, 0x48);
    p->pad = 0x55555555;
#ifdef AC_PIE
    addPrim((u32 *)Ps1_PtrUnwrap(gRenderGlobal.ot) + 10, p);
#else
    addPrim(gRenderGlobal.ot + 10, p);
#endif
}

INCLUDE_RODATA("asm/USA/fdat203/nonmatchings/fdat203", D_8004ADA0);

/* The status display, each part from its own frame of the mission's opening: the energy bar and its warnings, hit points, the
   mission timer, the flashes of what hit the player, the lock warning, low hit points, overheating, the radar with every actor on
   it, the weapon rows and the compass. */
void func_80050D78(void) {
    char hp[16];
    char tb[16];
    char eb[16];
    s32 e;
    s32 t;
    s32 low;
    s32 k;
    s32 sn;
    s32 cs;
    s32 w;

    low = 0;
#ifdef AC_NATIVE
    const s32 ui_m = fdat203_ui_margin();
#else
    const s32 ui_m = 0;
#endif
    if (((MissionState *)&D_8019B480)->time >= 6) {
#ifdef AC_NATIVE
        Vec2s en_pos = fdat203_ui_pos(&D_80089628, -ui_m);
        func_80060374(&en_pos, &D_8008961C, 0, D_80089744, 0xA, 0);
#else
        func_80060374(&D_80089628, &D_8008961C, 0, D_80089744, 0xA, 0);
#endif
        func_80051E1C(8 - ui_m, 0x1C, 0xA, 0x38, 0, "ENERGY");
        e = 157 - ((Player80039D18 *)D_80039D30)->unk1E * 157 / ((Player80039D18 *)D_80039D30)->unk264;
        t = 157 - ((Player80039D18 *)D_80039D30)->unk26A * 157 / ((Player80039D18 *)D_80039D30)->unk264;
        if (e != 0) {
            func_8005DFF8(8 - ui_m, 0x25, 0xF - ui_m, e + 0x25, (CVECTOR *)&D_8008962C, 0xA, 2);
        }
        if (e != 157) {
            if (PLAYER->unk20 & 1) {
                func_8005DFF8(8 - ui_m, e + 0x25, 0xF - ui_m, 0xC2, (CVECTOR *)&D_80089744[10], 0xA, -1);
            } else {
                if (e < t) {
                    s32 u = t + 0x25;

                    func_8005DFF8(8 - ui_m, e + 0x25, 0xF - ui_m, u, (CVECTOR *)&D_80089744[9], 0xA, -1);
                    func_8005DFF8(8 - ui_m, u, 0xF - ui_m, 0xC2, (CVECTOR *)&D_80089744[10], 0xA, -1);
#ifdef AC_NATIVE
                    if (!g_fdat203_subframe) {
                        ((Player80039D18 *)D_80039D30)->unk246 = 0;
                    }
#else
                    ((Player80039D18 *)D_80039D30)->unk246 = 0;
#endif
                } else {
#ifdef AC_NATIVE
                    if (!g_fdat203_subframe && ((Player80039D18 *)D_80039D30)->unk248 < e) {
                        ((Player80039D18 *)D_80039D30)->unk246 -= e - t;
                        if (((Player80039D18 *)D_80039D30)->unk246 <= 0) {
                            func_8004D1D0(0x29, 0x64);
                            ((Player80039D18 *)D_80039D30)->unk246 = (157 - t) * 2;
                        }
                    }
#else
                    if (((Player80039D18 *)D_80039D30)->unk248 < e) {
                        ((Player80039D18 *)D_80039D30)->unk246 -= e - t;
                        if (((Player80039D18 *)D_80039D30)->unk246 <= 0) {
                            func_8004D1D0(0x29, 0x64);
                            ((Player80039D18 *)D_80039D30)->unk246 = (157 - t) * 2;
                        }
                    }
#endif
                    func_8005DFF8(8 - ui_m, e + 0x25, 0xF - ui_m, 0xC2, (CVECTOR *)&D_80089744[10], 0xA, -1);
                }
#ifdef AC_NATIVE
                if (!g_fdat203_subframe) {
                    ((Player80039D18 *)D_80039D30)->unk248 = e;
                }
#else
                ((Player80039D18 *)D_80039D30)->unk248 = e;
#endif
            }
        }
#ifdef AC_NATIVE
        {
            Vec2s bp = fdat203_ui_pos(&D_8008963C, -ui_m);
            func_80060374(&bp, &D_80089630, 0, (s32 *)&D_80089630.rgb, 4, 2);
        }
#else
        func_80060374(&D_8008963C, &D_80089630, 0, (s32 *)&D_80089630.rgb, 4, 2);
#endif
    }
    if (((MissionState *)&D_8019B480)->time >= 0xB) {
        Actor *o = (Actor *)D_80039D18->unk394;
        s32 h = o->hp;

        if (h * 10 <= o->unk162) {
            low = 1;
        }
        w = (h + 3) >> 2;
        func_80012670((u8 *)hp, w, 4);
        func_80051E1C(0x20 - ui_m, 0x16, 0xA, 0xDC, low, hp);
    }
    if (((MissionState *)&D_8019B480)->time >= 0x10 && ((MissionState *)&D_8019B480)->hold != 0) {
        s32 v;
        s32 m;

        func_80051E1C(0xEE + ui_m, 0x10, 0xA, 0x38, 0, "MISSION TIMER");
        v = ((MissionState *)&D_8019B480)->hold * 100 / 22;
        m = v / 6000;
        func_80012670((u8 *)tb, m, 2);
        func_80012670((u8 *)tb + 3, v - m * 6000, 4);
        tb[8] = 0;
        tb[7] = tb[6];
        tb[6] = tb[5];
        tb[5] = 0;
        tb[2] = 'A';
        func_80051E1C(0xE0 + ui_m, 0x18, 0xA, 0xDC, 0, tb);
        func_80051E1C(0x128 + ui_m, 0x28, 0xA, 0x80, 0, tb + 6);
    }
    func_80051E1C(0x28 - ui_m, 0x32, 0xA, 0x38, 0, "ENEMY LIMIT");
    {
        s32 c = func_800125D0(eb, (((Actor *)((Obj800781F0 *)D_80039D34)->unk394)->hp + 3) >> 2);

        func_80051E1C(c * 8 + 0x28 - ui_m, 0x38, 0xA, 0x80, 0, eb);
    }
    if (((Player80039D18 *)D_80039D30)->unk24E != 0) {
        if ((((Player80039D18 *)D_80039D30)->unk24E >> 2) & 3) {
#ifdef AC_NATIVE
            Vec2s wp = fdat203_ui_pos(&D_8008964C, ui_m);
            func_80060374(&wp, &D_80089640, 0, D_80089744, 0xA, 2);
#else
            func_80060374(&D_8008964C, &D_80089640, 0, D_80089744, 0xA, 2);
#endif
        }
#ifdef AC_NATIVE
        if (!g_fdat203_subframe) {
            ((Player80039D18 *)D_80039D30)->unk24E--;
        }
#else
        ((Player80039D18 *)D_80039D30)->unk24E--;
#endif
    }
    if (((Player80039D18 *)D_80039D30)->unk250 != 0) {
        if ((((Player80039D18 *)D_80039D30)->unk250 >> 2) & 3) {
#ifdef AC_NATIVE
            Vec2s wp = fdat203_ui_pos(&D_8008965C, ui_m);
            func_80060374(&wp, &D_80089650, 0, &D_80089744[1], 0xA, 2);
#else
            func_80060374(&D_8008965C, &D_80089650, 0, &D_80089744[1], 0xA, 2);
#endif
        }
#ifdef AC_NATIVE
        if (!g_fdat203_subframe) {
            ((Player80039D18 *)D_80039D30)->unk250--;
        }
#else
        ((Player80039D18 *)D_80039D30)->unk250--;
#endif
    }
    if ((*(u16 *)((Player80039D18 *)D_80039D30)->unk10 & 3) == 1) {
        if (((Player80039D18 *)D_80039D30)->unk24A >= ((Player80039D18 *)D_80039D30)->unk24C) {
#ifdef AC_NATIVE
            Vec2s wp = fdat203_ui_pos(&D_8008966C, ui_m);
            func_80060374(&wp, &D_80089660, 0, &D_80089744[1], 0xA, 2);
#else
            func_80060374(&D_8008966C, &D_80089660, 0, &D_80089744[1], 0xA, 2);
#endif
        }
#ifdef AC_NATIVE
        if (!g_fdat203_subframe && --((Player80039D18 *)D_80039D30)->unk24A == -1) {
#else
        if (--((Player80039D18 *)D_80039D30)->unk24A == -1) {
#endif
            Player80039D18 *p;
            Actor *o;
            s32 x;
            s32 z;
            s32 d;
            s32 m;

            func_8004D1D0(8, 0x5A);
            o = (Actor *)D_80039D18->unk394;
            p = ((Player80039D18 *)D_80039D30);
            x = o->unk8.vx;
            m = p->unk226[2].vx - x;
            if (m < 0) {
                m = x - p->unk226[2].vx;
            }
            {
                s32 q = p->unk226[2].vz;

                z = o->unk8.vz;
                d = q - z;
                if (d < 0) {
                    d = z - q;
                }
            }
            if (d < m) {
                m = d;
            }
            d = p->unk226[3].vx - x;
            if (d < 0) {
                d = x - p->unk226[3].vx;
            }
            if (d < m) {
                m = d;
            }
            d = p->unk226[3].vz - z;
            if (d < 0) {
                d = z - p->unk226[3].vz;
            }
            if (d < m) {
                m = d;
            }
            m >>= 8;
            if (m < 3) {
                m = 3;
            }
            p->unk24A = m;
            p->unk24C = (m >> 1) - (m >> 3);
        }
    } else {
#ifdef AC_NATIVE
        if (!g_fdat203_subframe) {
            ((Player80039D18 *)D_80039D30)->unk24C = 0;
            ((Player80039D18 *)D_80039D30)->unk24A = 0;
        }
#else
        ((Player80039D18 *)D_80039D30)->unk24C = 0;
        ((Player80039D18 *)D_80039D30)->unk24A = 0;
#endif
    }
    if (low) {
        k = D_801A3DA4 & 7;
        if (k == 0) {
#ifdef AC_NATIVE
            if (!g_fdat203_subframe) {
                func_8004D1D0(9, 0x5A);
            }
#else
            func_8004D1D0(9, 0x5A);
#endif
        }
        if (k < 5) {
#ifdef AC_NATIVE
            Vec2s wp = fdat203_ui_pos(&D_8008967C, ui_m);
            func_80060374(&wp, &D_80089670, 0, &D_80089744[1], 0xA, 2);
#else
            func_80060374(&D_8008967C, &D_80089670, 0, &D_80089744[1], 0xA, 2);
#endif
        }
    }
    if (PLAYER->unk20 & 1) {
        k = (D_801A3DA4 + 3) & 7;
        if (k < 5) {
#ifdef AC_NATIVE
            Vec2s wp = fdat203_ui_pos(&D_8008968C, ui_m);
            func_80060374(&wp, &D_80089680, 0, &D_80089744[1], 0xA, 2);
#else
            func_80060374(&D_8008968C, &D_80089680, 0, &D_80089744[1], 0xA, 2);
#endif
            if (k == 0) {
#ifdef AC_NATIVE
                if (!g_fdat203_subframe) {
                    func_8004D1D0(0x28, 0x5A);
                }
#else
                func_8004D1D0(0x28, 0x5A);
#endif
            }
        }
    }
    if (((MissionState *)&D_8019B480)->time >= 0x15) {
        sn = rsin(((Actor *)D_80039D18->unk394)->unk10.vy);
        cs = rcos(((Actor *)D_80039D18->unk394)->unk10.vy);
        if (PLAYER->unk270 != 0) {
            Sub8005218C pts[5];
            s32 h = 80000 / PLAYER->unk270;
            s32 x0 = 0x11A + ui_m - h;
            s32 y0 = 0x4F - h;
            s32 x1 = h + 0x11B + ui_m;
            s32 y1 = h + 0x4F;

            pts[0].unk0 = x0;
            pts[0].unk2 = y0;
            pts[1].unk0 = x1;
            pts[1].unk2 = y0;
            pts[2].unk0 = x1;
            pts[2].unk2 = y1;
            pts[3].unk0 = x0;
            pts[3].unk2 = y1;
            pts[4] = pts[0];
            func_800608C4(pts, D_800896A4, 4, 3, 0);
#ifdef AC_NATIVE
            {
                Vec2s rp = fdat203_ui_pos(&D_80089690, ui_m);
                func_80060374(&rp, &D_800895E0[PLAYER->unk277[2]], 0, D_80089694, 0xF, 2);
            }
#else
            func_80060374(&D_80089690, &D_800895E0[PLAYER->unk277[2]], 0, D_80089694, 0xF, 2);
#endif
            func_80050AF0(&((Actor *)((Obj800781F0 *)D_80039D34)->unk394)->unk8, D_80089698, D_8008969C, D_800896A0, sn, cs);
            if (PLAYER->unk277[0] & 1) {
                func_800506A4(sn, cs);
            }
            if (*(u16 *)((Player80039D18 *)D_80039D30)->unk10 & 1) {
                func_80050998(&((Player80039D18 *)D_80039D30)->unk226[0], D_800896A8, sn, cs);
                func_80050998(&((Player80039D18 *)D_80039D30)->unk226[2], D_800896AC, sn, cs);
            }
        } else {
#ifdef AC_NATIVE
            Vec2s rp = fdat203_ui_pos(&D_80089690, ui_m);
            func_80060374(&rp, &D_80089610, 0, D_80089694, 0xF, 2);
#else
            func_80060374(&D_80089690, &D_80089610, 0, D_80089694, 0xF, 2);
#endif
            if (*(u16 *)((Player80039D18 *)D_80039D30)->unk10 & 1) {
                PLAYER->unk270 = 5000;
                func_80050998(&((Player80039D18 *)D_80039D30)->unk226[0], D_800896B0, sn, cs);
                func_80050998(&((Player80039D18 *)D_80039D30)->unk226[2], D_800896B4, sn, cs);
                PLAYER->unk270 = 0;
            }
        }
    }
    if (((MissionState *)&D_8019B480)->time >= 0x1A) {
        if (PLAYER->unk2D8 != 0) {
            char buf[16];
            PlayerRow *r = &PLAYER->rows[PLAYER->unk19];
            s32 col;
            s32 y;
            s32 n;
            s32 j;

            col = 8;
            if (r->unk10 == 0) {
                col = 1;
            }
            func_80051E1C(0xD6 + ui_m, 0x70, 0xA, 0x80, col, (char *)r->unk20 + 0xA);
            w = func_800125D0(buf, r->unk10);
            y = 0x82;
            buf[w] = '/';
            buf[w + 1] = 0;
            func_80051E1C((4 - w) * 6 + 0x100 + ui_m, 0x78, 0xA, 0x80, col, buf);
            {
                s32 v = 4 - func_800125D0(buf, r->unkE);

                r++;
                func_80051E1C(v * 6 + 0x11E + ui_m, 0x78, 0xA, 0x80, col, buf);
            }
            j = PLAYER->unk19 + 1;
            n = PLAYER->unk2D8;
            n--;
            for (; n > 0; n--) {
                if (j >= PLAYER->unk2D8) {
                    r = PLAYER->rows;
                    j = 0;
                }
                col = r->unk10 == 0;
                func_80051E1C(0xE2 + ui_m, y, 0xA, 0x38, col, (char *)r->unk20 + 0xA);
                {
                    s32 u = func_800125D0(buf, r->unk10) * 4;

                    r++;
                    func_80051E1C(0x136 + ui_m - u, y, 0xA, 0x38, col, buf);
                }
                y += 8;
                j++;
            }
        }
    }
    if (((MissionState *)&D_8019B480)->time >= 0x1F) {
        u8 *c;
        s32 d;

        func_8005DFF8(0x60, 0x10, 0xE0, 0x1E, (CVECTOR *)&D_800896B8, 0xA, 2);
#ifdef AC_NATIVE
        if (!g_fdat203_subframe && !g_fdat203_compass_preupdated) {
            D_8008C840 = func_800132CC(D_8008C840, ((Actor *)D_80039D18->unk394)->unk10.vy, 0x20);
        }
#else
        D_8008C840 = func_800132CC(D_8008C840, ((Actor *)D_80039D18->unk394)->unk10.vy, 0x20);
#endif
        c = &D_800896BC.u;
        d = ((0x400 - D_8008C840) & 0xFFF) >> 4;
        *c = d;
        if (d < 0x81) {
            D_800896BC.w = 0x7F;
            func_80060374(&D_800896C8, (SprTex *)(c - 4), 0, D_80089744, 0xA, 0);
        } else {
            SprTex *s = (SprTex *)(c - 4);
            s32 *rgb = D_80089744;

            D_800896BC.w = ~d;
            func_80060374(&D_800896C8, s, 0, rgb, 0xA, 0);
            *c = 0;
            D_800896CC.vx = D_800896BC.w + 0x60;
            D_800896BC.w = d & 0x7F;
            func_80060374(&D_800896CC, s, 0, rgb, 0xA, 0);
        }
    } else {
#ifdef AC_NATIVE
        if (!g_fdat203_subframe && !g_fdat203_compass_preupdated) {
            D_8008C840 = ((Actor *)D_80039D18->unk394)->unk10.vy;
        }
#else
        D_8008C840 = ((Actor *)D_80039D18->unk394)->unk10.vy;
#endif
    }
}

/* The link's status over the frame: a dark screen and its error while the link is down, the state of this
   player's unit, then the win / lose sign. */
void func_80051B84(void) {
    u32 *f = (u32 *)&D_8019B48C;
    s32 k;

    if (*f & 0x300) {
        func_8005DFF8(0, 0, 0x13F, 0xEF, (CVECTOR *)&D_800896D0, 0xA, 2);
        switch (*f & 0x300) {
        case 0x100:
            func_80051E1C(0x7C, 0x6E, 0xA, 0x38, 4, "REMOTE:ERROR:FRAME");
            break;
        case 0x200:
            func_80051E1C(0x7E, 0x78, 0xA, 0x38, 8, "REMOTE:ERROR:RAND");
            break;
        case 0x300:
            func_80051E1C(0x80, 0x82, 0xA, 0x38, 0xF, "LINK CABLE ERROR");
            break;
        }
    }
    if (!(D_8019B48C & 0x40)) {
        switch (*(u16 *)((u8 *)D_80039D30 + 0x10) & 0x30) {
        case 0x30:
            func_80060374(&D_800896E0, &D_800896D4, 0, &D_80089758, 9, 2);
            break;
        case 0x10:
            func_80060374(&D_800896E4, &D_800896E8, 0, &D_80089758, 9, 2);
            break;
        case 0x20:
            func_80060374(&D_800896F4, &D_800896F8, 0, &D_8008975C, 9, 2);
            break;
        }
    }
    k = D_8019B48C;
    if (k & 0x1000) {
        if (D_8019B492 < 0x17) {
            func_80060374(&D_80089710, &D_80089704, 0, &D_80089758, 9, 2);
        } else {
            func_80060374(&D_80089720, &D_80089714, 0, &D_80089758, 9, 2);
        }
    } else if (k & 0x40) {
        func_80060374(&D_80089730, &D_80089724, 0, &D_80089758, 9, 2);
    } else if (k & 0x80) {
        func_80060374(&D_80089740, &D_80089734, 0, &D_80089758, 9, 2);
    }
}

/* FDAT_202's func_80051150 (HUD text) for this unit's tables: glyphs from D_8008AA58, colours from
   D_80089744. Returns the width drawn. */
s32 func_80051E1C(s32 x, s32 y, s32 depth, s32 font, s32 col, char *str) {
    s32 *rgb;
    s32 w;
    u8 c;
    s32 g;
    POLY_FT4 *p;
    SprTex *e;

    w = 0;
    rgb = &D_80089744[col];
    while ((c = *str++) != 0) {
        if (c == '\\') {
            c = *str++;
            if (c >= '0' && c <= '9') {
                rgb = &D_80089744[c - '0'];
            }
        } else if (c >= '!' && c <= 0x7F) {
            g = D_80089764[c];
            if (g != -1) {
                p = (POLY_FT4 *)D_8019D95C[0]->unk8;
                D_8019D95C[0]->unk8 = (s32)p + sizeof(POLY_FT4);
                if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
                    return w;
                }
                g += font;
                e = &D_8008AA58[g];
                *(u32 *)&p->r0 = *rgb;
                p->clut = e->clut;
                p->tpage = e->tpage;
                p->x0 = x;
                p->y0 = y;
                p->x1 = x + e->w;
                p->y1 = y;
                p->x2 = x;
                p->y2 = y + e->h;
                p->x3 = x + e->w;
                p->y3 = y + e->h;
                p->u0 = e->u;
                p->v0 = e->v;
                p->u1 = e->u + e->w;
                p->v1 = e->v;
                p->u2 = e->u;
                p->v2 = e->v + e->h;
                p->u3 = e->u + e->w;
                p->v3 = e->v + e->h;
                setlen(p, 9);
                setcode(p, 0x2C);
#ifdef AC_PIE
                addPrim((u32 *)Ps1_PtrUnwrap(gRenderGlobal.ot) + depth, p);
#else
                addPrim(gRenderGlobal.ot + depth, p);
#endif
                x += e->w + 1;
                w += e->w + 1;
            }
        } else if (c == ' ') {
            x += D_8008AA58[font + 10].w + 1;
            w += D_8008AA58[font + 10].w + 1;
        }
    }
    return w;
}

void func_800520B8(s32 arg0, s32 arg1, s32 arg2, Elem800529A8 *arg3) {
    SVECTOR p;
    SprItem *e = (SprItem *)arg3;
    s32 i = arg2;

    while (--i != -1) {
        p.vx = e->dx + arg0;
        p.vy = e->dy + arg1;
        func_80060374(&p, &D_8008AA58[e->tex], e->flip, &D_80089744[e->col], 16, 2);
        e++;
    }
}

void func_8005218C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, ...) {
    Sub8005218C pts[16];
    Sub8005218C *pt;
    s32 *p;
    s32 *tbl;
    s32 i;

    tbl = &D_80089744[arg0];
#ifdef AC_NATIVE
    {
        va_list ap;
        va_start(ap, arg3);
        pt = pts;
        for (i = arg3; i != -1; i--) {
            pt->unk0 = arg1 + va_arg(ap, s32);
            pt->unk2 = arg2 + va_arg(ap, s32);
            pt++;
        }
        va_end(ap);
    }
#else
    p = &arg3;
    pt = pts;
    for (i = arg3; i != -1; i--) {
        pt->unk0 = arg1 + *++p;
        pt->unk2 = arg2 + *++p;
        pt++;
    }
#endif
    func_800608C4(pts, tbl, arg3, 0x10, 1);
}

void func_80052218(SVECTOR *v0, long *sxy) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
}

/* The cockpit's sight. A square bracket a fixed way ahead of the actor, squeezed by two waves; and, when it has a
   target, a beam of three flickering dashes along the line toward it. */
void func_80052238(PlayerRow *r, Marker *t) {
    SVECTOR ang;
    SVECTOR rel;
    SVECTOR pts[8];
    Sub8005218C scr[9];
    MATRIX m;
    SVECTOR dir;
    SVECTOR rot;
    Actor *a;
    s32 c;
    s32 d;
    s32 i;

    a = (Actor *)D_80039D18->unk394;
    if (r->unkA[2] != 0) {
        rel.vx = a->unk8.vx - gRenderGlobal.view.t[0];
        rel.vy = a->unk8.vy - gRenderGlobal.view.t[1];
        rel.vz = a->unk8.vz - gRenderGlobal.view.t[2];
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)m.t);
        ang.vy = -a->unk10.vy;
        ang.vx = -PLAYER->unk220;
        ang.vz = 0;
        RotMatrixYXZ(&ang, &m);
        MulMatrix2(&gRenderGlobal.view, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        if (r->unkA[2] & 1) {
            c = rsin(r->unk1E) * 4;
            d = rsin(r->unk1C) * 4;
            pts[0].vx = pts[5].vx = -c + 0x200;
            pts[1].vx = pts[4].vx = c - 0x200;
            pts[2].vx = pts[3].vx = c;
            pts[6].vx = pts[7].vx = -c;
            pts[0].vy = pts[1].vy = -d;
            pts[2].vy = pts[7].vy = -d + 0x200;
            pts[3].vy = pts[6].vy = d - 0x200;
            pts[4].vy = pts[5].vy = d;
            pts[0].vz = pts[1].vz = pts[2].vz = pts[3].vz = pts[4].vz = pts[5].vz = pts[6].vz = pts[7].vz = 0x4000;
            func_80052218(&pts[0], (long *)&scr[0]);
            func_80052218(&pts[1], (long *)&scr[1]);
            func_80052218(&pts[2], (long *)&scr[2]);
            func_80052218(&pts[3], (long *)&scr[3]);
            func_80052218(&pts[4], (long *)&scr[4]);
            func_80052218(&pts[5], (long *)&scr[5]);
            func_80052218(&pts[6], (long *)&scr[6]);
            func_80052218(&pts[7], (long *)&scr[7]);
            scr[8] = scr[0];
            func_800608C4(scr, D_8008976C, 8, 0x10, -1);
        }
        if ((r->unkA[2] & 2) && t != NULL) {
            i = (D_8019476C & 3) + 1;
            if (t->target != NULL) {
                ang.vy = -a->unk10.vy;
                ang.vx = 0;
                RotMatrixYXZ(&ang, &m);
                MulMatrix2(&gRenderGlobal.view, &m);
                SetRotMatrix(&m);
                rot.vy = t->rel.vy;
                rot.vx = -t->rel.vx - PLAYER->unk220;
                func_80014774(&rot, &dir);
            } else {
                dir.vx = dir.vy = 0;
                dir.vz = 0x1000;
            }
            pts[0].vx = pts[1].vx = (dir.vx * i) >> 2;
            pts[0].vy = pts[1].vy = (dir.vy * i) >> 2;
            pts[0].vz = pts[1].vz = ((dir.vz * i) >> 2) + 0x400;
            pts[0].vx -= 0x96;
            pts[1].vx += 0x96;
            dir.vx >>= 1;
            dir.vy >>= 1;
            dir.vz >>= 1;
            for (i = 0; i < 3; i++) {
                func_80052218(&pts[0], (long *)&scr[0]);
                func_80052218(&pts[1], (long *)&scr[1]);
                func_800608C4(scr, D_80089774, 1, 0x10, 1);
                pts[0].vx += dir.vx;
                pts[0].vy += dir.vy;
                pts[0].vz += dir.vz;
                pts[1].vx += dir.vx;
                pts[1].vy += dir.vy;
                pts[1].vz += dir.vz;
            }
            while (--i != 0) {
            }
        }
    }
}

/* FDAT_202's func_800519B0 (a marker frame, eight sprites before D_80089834) for this unit. */
void func_8005267C(s32 x, s32 y, s32 col) {
    D_80089834[-8].unk8 = D_80089834[-7].unk8 = D_80089834[-6].unk8 = D_80089834[-5].unk8 = col;
    func_800520B8(x, y, 4, &D_80089834[-8]);
}

/* FDAT_202's func_800519F8 (a marker with its labels above it) for this unit. */
void func_800526C4(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat203_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat203_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if (x >= -0xBC - wide_m && x <= 0xBC + wide_m && y >= -0x86 && y <= 0x86) {
#else
    if (x >= -0xBC && x <= 0xBC && y >= -0x86 && y <= 0x86) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_8005267C(x, y, 0xC);
            func_80051E1C(x + 0xE, y - 0xF, 0x10, 0x38, 0, D_8004AE08);
            func_8005218C(0xE, x, y, 2, 8, -6, 0xE, -0xA, 0x1E, -0xA);
        } else {
            char buf[0x10];
            s32 k;

            func_8005267C(x, y, 0xB);
            func_800125D0(buf, m->val);
            func_8005218C(0xD, x, y, 2, 8, -6, 0xE, -0xA,
                          func_80051E1C(x + 0xF, y - 0xF, 0x10, 0x38, 0, buf) + 0xE, -0xA);
            if (m->pos.pad & 4) {
                k = func_800125D0(buf, m->unk26) * 4 + 0xD;
                func_8005218C(0xD, x, y, 2, -8, 6, -0xE, 0xA,
                              -0xE - func_80051E1C(x - k, y + 5, 0x10, 0x38, 0, buf), 0xA);
            }
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

/* FDAT_202's func_80051C94 (a marker frame, four sprites before D_80089834) for this unit. */
void func_80052960(s32 x, s32 y, s32 col) {
    D_80089834[-4].unk8 = D_80089834[-3].unk8 = D_80089834[-2].unk8 = D_80089834[-1].unk8 = col;
    func_800520B8(x, y, 4, &D_80089834[-4]);
}

void func_800529A8(s32 arg0, s32 arg1, s32 arg2) {
    func_800520B8(arg0, arg1, arg2 * 2, D_80089834);
}

/* FDAT_202's func_80051D04 (a HUD target marker) for this unit. */
void func_800529D0(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat203_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat203_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if (x >= -0xBC - wide_m && x <= 0xBC + wide_m && y >= -0x86 && y <= 0x86) {
#else
    if (x >= -0xBC && x <= 0xBC && y >= -0x86 && y <= 0x86) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_80052960(x, y, 0xC);
            func_80051E1C(x + 0x16, y + 7, 0x10, 0x38, 0, D_8004AE08);
            func_8005218C(0xE, x, y, 2, 0x10, 4, 0x16, 0xC, 0x26, 0xC);
            func_800529A8(x, y, m->unk26);
        } else {
            char buf[0x10];

            func_80052960(x, y, 0xB);
            func_800125D0(buf, m->val);
            func_8005218C(0xD, x, y, 2, 0x10, 4, 0x16, 0xC,
                          func_80051E1C(x + 0x17, y + 7, 0x10, 0x38, 0, buf) + 0x16, 0xC);
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

/* Draws the sight at the player's aim point when there is one in front of the camera, on screen. */
void func_80052BF4(s32 *a) {
    SVECTOR unused;
    VECTOR v;
    s32 flag[2];
    Vec2s pos;
    s32 x;
    s32 y;

#ifdef AC_NATIVE
    if (a == NULL || *a == 0) {
        return;
    }
#else
    if (*a == 0) {
        return;
    }
#endif
    if (PLAYER->aim.pad == 0) {
        return;
    }
    RotTrans(&PLAYER->aimAt, &v, flag);
    if (v.vz <= 0) {
        return;
    }
    x = (v.vx * 320) / v.vz;
    y = (v.vy * 320) / v.vz;
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if ((u32)(x + 0xA8 + wide_m) < (u32)(0x151 + 2 * wide_m) && (u32)(y + 0x80) < 0x101) {
            pos.x = x + 0x98;
            pos.y = y + 0x70;
            func_80060374(&pos, &D_8008ACEC, 0, &D_80089748, 0x10, 2);
        }
    }
#else
    if ((u32)(x + 0xA8) < 0x151 && (u32)(y + 0x80) < 0x101) {
        pos.x = x + 0x98;
        pos.y = y + 0x70;
        func_80060374(&pos, &D_8008ACEC, 0, &D_80089748, 0x10, 2);
    }
#endif
}

void func_80052CE0(s32 arg0, s32 arg1, s32 arg2) {
    D_80089834[12].unk8 = D_80089834[13].unk8 = arg2;
    func_800520B8(arg0, arg1, 2, &D_80089834[12]);
}

/* FDAT_202's func_80052048 (a marker with its label centred above it) for this unit. */
void func_80052D18(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat203_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat203_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if (x >= -0xB5 - wide_m && x <= 0xB5 + wide_m && y >= -0x88 && y <= 0x88) {
#else
    if (x >= -0xB5 && x <= 0xB5 && y >= -0x88 && y <= 0x88) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_80052CE0(x, y, 0xC);
            func_80051E1C(x - 8, y - 0x12, 0x10, 0x38, 0, D_8004AE08);
            func_8005218C(0xE, x, y, 1, -8, -0xD, 8, -0xD);
            func_8005218C(0xE, x, y, 1, 0, -0xA, 0, -0xC);
        } else {
            char buf[0x10];
            s32 w;
            s32 k;
            s32 j;

            func_80052CE0(x, y, 0xB);
            w = (func_800125D0(buf, m->val) * 4) >> 1;
            k = w - 1;
            func_80051E1C(x - k, y - 0x12, 0x10, 0x38, 0, buf);
            func_8005218C(0xD, x, y, 1, -w, -0xD, w, -0xD);
            func_8005218C(0xD, x, y, 1, 0, -0xA, 0, -0xC);
            if (m->pos.pad & 4) {
                w = (func_800125D0(buf, m->unk26) * 4) >> 1;
                j = w - 1;
                func_80051E1C(x - j, y + 0xE, 0x10, 0x38, 0, buf);
                func_8005218C(0xD, x, y, 1, -w, 0xD, w, 0xD);
                func_8005218C(0xD, x, y, 1, 0, 0xA, 0, 0xC);
            }
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

/* Installs a loaded model: records data in the table, uploads its textures (func_800165E4) and sets
   its materials up. Returns func_80015D80's result. */
s32 func_80053008(u8 *data, s32 arg1, s32 arg2, s32 model) {
    s32 a = (u16)arg1;
    s32 b = (u16)arg2;
    s32 r;

    D_8019D96C[model] = (Sub80053304 *)data;
    r = func_80015D80(a, b);
    func_800165E4(a, b, data);
    func_80056ED4((Sub80053304 *)(data + ((s32 *)data)[2]));
    return r;
}

void func_80053084(s32 arg0, s32 arg1) {
    u8 *src;
    u8 *dst;
    u32 nrows;
    u32 n;
    s32 base;
    TmdObj *s;
    TmdObj *col;
    TmdObj *d;

    src = (u8 *)D_8019D96C[arg1] + D_8019D96C[arg1]->unk8;
    nrows = ((u32 *)src)[2] / ((u32 *)src)[0];
    dst = (u8 *)D_8019D96C[arg0] + D_8019D96C[arg0]->unk8;
    base = 0;
    s = (TmdObj *)(src + 0xC);
    while (nrows-- != 0) {
        col = (TmdObj *)(src + 0xC);
        n = ((u32 *)src)[0];
        while (n-- != 0) {
            d = (TmdObj *)(dst + 0xC) + col->pad16 + base;
            col++;
            func_800154D8((u8 *)d, (u8 *)s, 7);
            s->unkE |= 0x2000;
            d->unkE |= 0x8000;
            d->pad16 = arg1;
            s++;
        }
        base += ((u32 *)dst)[0];
    }
}

/* func_80053008, then func_80053084 on the model; returns the former's result. */
s32 func_800531F8(u8 *data, s32 arg1, s32 part, s32 model, s32 arg4) {
    s32 r = func_80053008(data, arg1, part, arg4);

    func_80053084(model, arg4);
    return r;
}

void func_80053244(s32 arg0, s32 *arg1) {
    u16 idx = arg0;
    u16 n = *arg1++;

    while (n-- != 0) {
        u32 size = *arg1;

        if (size >= 5) {
            s32 tmd;

            D_8019D964[idx + 2] = (s32)arg1;
            tmd = (s32)arg1 + arg1[2];
            D_8019D964[1] = tmd;
            func_80056ED4((Sub80053304 *)tmd);
        }
        arg1 = (s32 *)((u8 *)arg1 + size);
        idx++;
    }
}

void func_80053304(u16 arg0, Sub80053304 *arg1) {
    D_8019D96C[arg0] = arg1;
    arg1 = (Sub80053304 *)((u8 *)arg1 + arg1->unk8);
    D_8019D968 = (s32)arg1;
    func_80056ED4(arg1);
}

void func_8005334C(void *pose, AnimPart *parts) {
    u16 *s = pose;
    s32 n = *s++;

    while (--n != -1) {
        s32 cmd = *s++;
        s32 i = cmd >> 8;
        s32 sub = (cmd >> 4) & 0xF;
        AnimPart *p = &parts[i];

        cmd &= 0xF;

        switch (cmd) {
        case 2:
            p->obj = *s++;
            break;
        case 3: {
            s32 v = *s++;

            if (v != 0xFFFF) {
                p->parent = &parts[v];
            }
            break;
        }
        case 8:
            switch (sub) {
            case 0:
                p->obj = -2;
                p->parent = NULL;
                p->flags &= ~3;
                break;
            case 1:
                p->obj = -1;
                p->flags = 0;
                break;
            }
            break;
        }
    }
}

u16 *func_80053450(u16 *stream, AnimPart *parts, s32 from, s32 to, s32 mask) {
    s32 n;
    s32 cmd;
    s32 k;
    AnimPart *p;

    for (; from <= to; from++) {
        n = *stream++;
        while (--n != -1) {
            cmd = *stream++;
            p = &parts[cmd >> 8];
            if (cmd & 1) {
                if (p->flags & mask) {
                    goto skip;
                }
                k = cmd & 0xC;
                if (k != 0) {
                    if (k == 4) {
                        p->brot[0] += *stream++;
                        p->brot[1] += *stream++;
                        p->brot[2] += *stream++;
                    } else if (k == 8) {
                        p->brot[0] += ((s8 *)stream)[0];
                        p->brot[1] += ((s8 *)stream)[1];
                        p->brot[2] += ((s8 *)stream)[2];
                        stream += 2;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0x30;
                if (k != 0) {
                    if (k == 0x10) {
                        p->bscale[0] = (p->bscale[0] * *stream++) >> 12;
                        p->bscale[1] = (p->bscale[1] * *stream++) >> 12;
                        p->bscale[2] = (p->bscale[2] * *stream++) >> 12;
                    } else if (k == 0x20) {
                        p->bscale[0] = (p->bscale[0] * ((s8 *)stream)[0]) >> 12;
                        p->bscale[1] = (p->bscale[1] * ((s8 *)stream)[1]) >> 12;
                        p->bscale[2] = (p->bscale[2] * ((s8 *)stream)[2]) >> 12;
                        stream += 2;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0xC0;
                if (k != 0) {
                    if (k == 0x40) {
                        p->btrans[0] += *stream++;
                        p->btrans[1] += *stream++;
                        p->btrans[2] += *stream++;
                    } else if (k == 0x80) {
                        p->btrans[0] += ((s8 *)stream)[0];
                        p->btrans[1] += ((s8 *)stream)[1];
                        p->btrans[2] += ((s8 *)stream)[2];
                        stream += 2;
                    }
                }
            } else {
                if (p->flags & mask) {
                    goto skip;
                }
                k = cmd & 0xC;
                if (k != 0) {
                    if (k == 4) {
                        p->brot[0] = *stream++;
                        p->brot[1] = *stream++;
                        p->brot[2] = *stream++;
                    } else if (k == 8) {
                        p->brot[0] = ((s8 *)stream)[0];
                        p->brot[1] = ((s8 *)stream)[1];
                        p->brot[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0xC) {
                        p->brot[0] = p->brot[1] = p->brot[2] = 0;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0x30;
                if (k != 0) {
                    if (k == 0x10) {
                        p->bscale[0] = *stream++;
                        p->bscale[1] = *stream++;
                        p->bscale[2] = *stream++;
                    } else if (k == 0x20) {
                        p->bscale[0] = ((s8 *)stream)[0];
                        p->bscale[1] = ((s8 *)stream)[1];
                        p->bscale[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0x30) {
                        p->bscale[0] = p->bscale[1] = p->bscale[2] = 0x1000;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0xC0;
                if (k != 0) {
                    if (k == 0x40) {
                        p->btrans[0] = *stream++;
                        p->btrans[1] = *stream++;
                        p->btrans[2] = *stream++;
                    } else if (k == 0x80) {
                        p->btrans[0] = ((s8 *)stream)[0];
                        p->btrans[1] = ((s8 *)stream)[1];
                        p->btrans[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0xC0) {
                        p->btrans[0] = p->btrans[1] = p->btrans[2] = 0;
                    }
                }
            }
            continue;
        skip:
            k = cmd & 0xC;
            if (k != 0) {
                if (k == 4) {
                    stream += 3;
                } else if (k == 8) {
                    stream += 2;
                }
            }
            k = cmd & 0x30;
            if (k != 0) {
                if (k == 0x10) {
                    stream += 3;
                } else if (k == 0x20) {
                    stream += 2;
                }
            }
            k = cmd & 0xC0;
            if (k != 0) {
                if (k == 0x40) {
                    stream += 3;
                } else if (k == 0x80) {
                    stream += 2;
                }
            }
        }
    }
    return stream;
}

void func_800539A8(u16 *p, AnimPart *parts, s32 blend, s32 mask) {
    AnimPart *part;
    s32 e;
    s32 t;
    AnimScratch *sp;

    sp = (AnimScratch *)Ac1_Scratchpad;
    gte_lddp(blend);
    for (sp->n = *p++ - 1; sp->n != -1; sp->n--) {
        e = *p++;
        part = &parts[e >> 8];
        if ((e & 1) && !(part->flags & mask)) {
            t = e & 0xC;
            if (t != 0) {
                if (t == 4) {
                    sp->d[0] = *p++;
                    sp->d[1] = *p++;
                    sp->d[2] = *p++;
                pos:
                    gte_ldsv(sp->d);
                    gte_gpf12();
                    gte_stsv(sp->d);
                    part->rot[0] += sp->d[0];
                    part->rot[1] += sp->d[1];
                    part->rot[2] += sp->d[2];
                } else if (t == 8) {
                    sp->d[0] = (s8)((u8 *)p)[0];
                    sp->d[1] = (s8)((u8 *)p)[1];
                    sp->d[2] = (s8)((u8 *)p)[2];
                    p += 2;
                    goto pos;
                }
                part->flags |= 1;
            }
            t = e & 0x30;
            if (t != 0) {
                if (t == 0x10) {
                    part->scale[0] = (part->scale[0] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                    part->scale[1] = (part->scale[1] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                    part->scale[2] = (part->scale[2] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                } else if (t == 0x20) {
                    part->scale[0] = (part->scale[0] * (((((s8 *)p)[0] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    part->scale[1] = (part->scale[1] * (((((s8 *)p)[1] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    part->scale[2] = (part->scale[2] * (((((s8 *)p)[2] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    p += 2;
                }
                part->flags |= 1;
            }
            t = e & 0xC0;
            if (t != 0) {
                if (t == 0x40) {
                    sp->d[0] = *p++;
                    sp->d[1] = *p++;
                    sp->d[2] = *p++;
                rot:
                    gte_ldsv(sp->d);
                    gte_gpf12();
                    gte_stsv(sp->d);
                    part->trans[0] += sp->d[0];
                    part->trans[1] += sp->d[1];
                    part->trans[2] += sp->d[2];
                } else if (t == 0x80) {
                    sp->d[0] = (s8)((u8 *)p)[0];
                    sp->d[1] = (s8)((u8 *)p)[1];
                    sp->d[2] = (s8)((u8 *)p)[2];
                    p += 2;
                    goto rot;
                }
            }
        } else {
            t = e & 0xC;
            if (t != 0) {
                if (t == 4) {
                    p += 3;
                } else if (t == 8) {
                    p += 2;
                }
            }
            t = e & 0x30;
            if (t != 0) {
                if (t == 0x10) {
                    p += 3;
                } else if (t == 0x20) {
                    p += 2;
                }
            }
            t = e & 0xC0;
            if (t != 0) {
                if (t == 0x40) {
                    p += 3;
                } else if (t == 0x80) {
                    p += 2;
                }
            }
        }
    }
}

void func_80053DEC(Elem80054008 *arg0) {
    AnimPart *p = (AnimPart *)arg0;
    AnimPart *parent;

    if (!(p->flags & 2)) {
        return;
    }
    parent = p->parent;
    if (parent == NULL) {
        p->world.t[0] = (s16)p->trans[0];
        p->world.t[1] = (s16)p->trans[1];
        p->world.t[2] = (s16)p->trans[2];
        {
            u32 *s;
            u32 *d;
            s32 i;
            s = (u32 *)p->m;
            d = (u32 *)&p->world;
            for (i = 5; i != 0; i--) {
                *d++ = *s++;
            }
        }
    } else {
        func_80053DEC((Elem8005460C *)parent);
        gte_SetRotMatrix(&parent->world);
        gte_SetTransMatrix(&parent->world);
        gte_ldv0(p->trans);
        gte_rtv0tr();
        gte_stlvnl(p->world.t);
        if (p->flags & 0x20) {
            {
                u32 *s;
                u32 *d;
                s32 i;
                s = (u32 *)p->m;
                d = (u32 *)&p->world;
                for (i = 5; i != 0; i--) {
                    *d++ = *s++;
                }
            }
        } else {
            gte_ldclmv(&p->m[0][0]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][0]);
            gte_ldclmv(&p->m[0][1]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][1]);
            gte_ldclmv(&p->m[0][2]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][2]);
        }
    }
    p->flags &= ~2;
}

void func_80054008(Elem80054008 *arg0, s32 arg1) {
    s32 unused[2];
    Elem80054008 *p;
    s32 i;

    p = arg0;
    i = arg1 - 1;
    if (arg1 != 0) {
        do {
            func_80053DEC(p);
            i--;
            p++;
        } while (i != -1);
    }
}

void func_8005405C(s16 *anim, s32 time, s32 *frame, s32 *arg3) {
    u8 unused[1]; /* retail keeps an 8-byte frame it never touches */
    s32 n;
    s32 sum;
    s32 i;

    anim++;
    n = *anim++;
    sum = 0;
    for (i = 0; i < n; i++) {
        s32 len = *anim++;

        sum += len;
        if (time < sum) {
            *frame = i - 1;
            *arg3 = (((time - (sum - len)) << 12) + 0x800) / len;
            return;
        }
    }
    *frame = 0;
    *arg3 = 0;
}

s32 func_800540DC(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 d1;
    s32 d2;

    arg3 += arg0;
    d1 = (arg3 - arg1) & 0xFFF;
    if (((arg2 - arg1) & 0xFFF) < d1) {
        if (d1 > 0x800) {
            d1 = 0x1000 - d1;
        }
        d2 = (arg3 - arg2) & 0xFFF;
        if (d2 > 0x800) {
            d2 = 0x1000 - d2;
        }
        if (d1 < d2) {
            return arg1 - arg0;
        }
        return arg2 - arg0;
    }
    return d1 + arg1 - arg0;
}

struct ModelInst *func_8005414C(struct ModelInst * __ptr32 *slot, s32 idx, s32 anim, s32 time, s32 blendStep, s32 ovl,
                                s32 ovlTime, SVECTOR *aim) {
    SVECTOR ang;
    s32 frame;
    s32 x;
    s32 oframe;
    s32 ox;
    ModelInst *inst;
    ModelInfo *model;
    AnimPart *p;
    AnimChain *c;
    AnimChain *e;
    s16 *a;
    u16 *o;
    s32 n;
    s32 changed;
    s32 ovlChanged;
    s32 f;
    s32 g;

    ovlChanged = 0;
    inst = *slot;
    changed = 0;
    if (inst != NULL && inst->state == 2) {
        return inst;
    }
    model = (ModelInfo *)D_8019D96C[idx];
    if (inst == NULL) {
        inst = (ModelInst *)func_800553CC();
        if (inst == NULL) {
            return NULL;
        }
    init:
        inst->model = idx;
        inst->slot = slot;
        {
            AnimPart *t;

            while ((t = inst->parts = func_8001606C(D_8009D190, model->nparts * sizeof(AnimPart), &inst->parts, 0)) == NULL) {
                func_800552F0();
            }
            p = t;
        }
        func_80015538(p, 0, model->nparts * (sizeof(AnimPart) / 4));
        {
            s32 i = model->nparts;
            while (--i != -1) {
                p->flags = 0;
                p++;
            }
        }
        func_8005334C((u8 *)model + model->init, inst->parts);
        *slot = inst;
        if (aim->pad != -1) {
            c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[aim->pad]);
            ang = *aim;
            n = c->n;
            e = c + 1;
            ang.vx = func_800540DC(c->a[0], c->lo[0], c->hi[0], aim->vx);
            ang.vy = func_800540DC(c->a[1], c->lo[1], c->hi[1], aim->vy);
            ang.vz = func_800540DC(c->a[2], c->lo[2], c->hi[2], aim->vz);
            while (--n != -1) {
                /* tested through t, used through its copy q: the copy is what gives retail's registers */
                AnimPart *t = &inst->parts[e->n];
                AnimPart *q;

                if (!(t->flags & 0x40)) {
                    q = t;
                    if ((g = ang.vx) < 0) {
                        f = e->lo[0];
                    } else {
                        f = e->hi[0];
                    }
                    q->smooth[0] = q->rot[0] = e->a[0] + ((g * f) >> 12);
                    if ((g = ang.vy) < 0) {
                        f = e->lo[1];
                    } else {
                        f = e->hi[1];
                    }
                    q->smooth[1] = q->rot[1] = e->a[1] + ((g * f) >> 12);
                    if ((g = ang.vz) < 0) {
                        f = e->lo[2];
                    } else {
                        f = e->hi[2];
                    }
                    q->smooth[2] = q->rot[2] = e->a[2] + ((g * f) >> 12);
                }
                e++;
            }
        }
        inst->chain = aim->pad;
        inst->info = NULL;
    } else if (inst->model != idx) {
        func_800552A4((Obj800558A8 *)inst);
        inst->anim = 0xFF;
        changed = 1;
        goto init;
    } else {
        if (inst->chain != aim->pad) {
            if (inst->chain != -1) {
                AnimChain *c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[inst->chain]);
                p = &inst->parts[c[1].n];
                n = c->n;
                e = c + 1;
                if (p->parent != NULL) {
                    func_800144FC(&p->parent->world, &ang);
                    p->smooth[0] = p->rot[0] -= ang.vx;
                    p->smooth[1] = p->rot[1] -= ang.vy;
                    p->smooth[2] = p->rot[2] -= ang.vz;
                } else {
                    p->smooth[0] = p->rot[0];
                    p->smooth[1] = p->rot[1];
                    p->smooth[2] = p->rot[2];
                }
                while (--n != -1) {
                    p = &inst->parts[e->n];
                    e++;
                    p->flags = (p->flags & ~0x38) | 4;
                }
                inst->chain = -1;
                changed = 1;
            }
            if (aim->pad != -1) {
                AnimChain *c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[aim->pad]);

                e = c + 1;
                n = c->n;
                p = &inst->parts[e->n];
                func_800144FC(&p->world, (SVECTOR *)p->rot);
                for (;;) {
                    p->smooth[0] = p->rot[0];
                    p->smooth[1] = p->rot[1];
                    p->smooth[2] = p->rot[2];
                    if (--n == 0) {
                        break;
                    }
                    e++;
                    p = &inst->parts[e->n];
                }
            }
            inst->chain = aim->pad;
        }
        if (inst->ovl != ovl) {
            if (inst->ovl != 0xFF) {
                u16 *l = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[inst->ovl]);
                s32 i = *l++;

                while (--i != -1) {
                    AnimPart *q = &inst->parts[*l++];

                    q->flags = (q->flags & ~0x48) | 4;
                }
                changed = 1;
            }
            if (ovl != 0xFF) {
                u16 *l = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[ovl]);
                s32 i = *l++;

                while (--i != -1) {
                    AnimPart *q = &inst->parts[*l++];

                    q->flags = (q->flags & ~4) | 0x48;
                    q->brot[0] = q->smooth[0] = q->rot[0];
                    q->brot[1] = q->smooth[1] = q->rot[1];
                    q->brot[2] = q->smooth[2] = q->rot[2];
                }
            } else {
                inst->ovl = 0xFF;
            }
            inst->ovl = ovl;
            ovlChanged = 1;
        }
        if (inst->anim != anim) {
            inst->blendStep = 0;
            if (blendStep != 0) {
                AnimPart *q = inst->parts;
                s32 i = model->nparts;

                while (--i != -1) {
                    if (!(q->flags & 0x50)) {
                        q->flags = (q->flags | 0x80) & ~0xC;
                        q->smooth[0] = q->rot[0];
                        q->smooth[1] = q->rot[1];
                        q->smooth[2] = q->rot[2];
                        q->tsnap[0] = q->trans[0];
                        q->tsnap[1] = q->trans[1];
                        q->tsnap[2] = q->trans[2];
                    }
                    q++;
                }
                inst->blendStep = blendStep;
                inst->blend = 0x1000;
            }
        }
    }
    {
        s32 *tbl = (s32 *)((u8 *)model + model->anims);

        a = (s16 *)((u8 *)tbl + tbl[anim]);
    }
    func_8005405C(a, time, &frame, &x);
    a += a[1] + 2;
    if (changed || inst->anim != anim || frame < inst->frame || inst->info != model) {
        AnimPart *q = inst->parts;
        s32 i = model->nparts;

        while (--i != -1) {
            q->flags &= ~3;
            q++;
        }
        inst->stream = (u16 *)a;
        inst->stream = func_80053450(inst->stream, inst->parts, 0, frame, 8);
    } else if (inst->frame < frame) {
        inst->stream = func_80053450(inst->stream, inst->parts, inst->frame + 1, frame, 8);
    }
    inst->anim = anim;
    inst->frame = frame;
    inst->unk8 = x;
    if (inst->ovl != 0xFF) {
        o = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[inst->ovl]);
        o += *o + 1;
        func_8005405C(o, ovlTime, &oframe, &ox);
        o += o[1] + 2;
        if (ovlChanged || oframe < inst->ovlFrame || inst->info != model) {
            inst->ovlStream = o;
            inst->ovlStream = func_80053450(inst->ovlStream, inst->parts, 0, oframe, 0);
        } else if (inst->ovlFrame < oframe) {
            inst->ovlStream = func_80053450(inst->ovlStream, inst->parts, inst->ovlFrame + 1, oframe, 0);
        }
        inst->ovlFrame = oframe;
    }
    {
        AnimPart *q = inst->parts;
        s32 i = model->nparts;

        while (--i != -1) {
            *(s32 *)&q->trans[0] = *(s32 *)&q->btrans[0];
            *(s32 *)&q->trans[2] = *(s32 *)&q->btrans[2];
            *(s32 *)&q->rot[1] = *(s32 *)&q->brot[1];
            *(s32 *)&q->scale[0] = *(s32 *)&q->bscale[0];
            q->scale[2] = q->bscale[2];
            q++;
        }
    }
    func_800539A8(inst->stream, inst->parts, x, 8);
    if (inst->chain != -1) {
        SVECTOR pang;

        c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[inst->chain]);
        ang = *aim;
        n = c->n;
        e = c + 1;
        if (inst->parts[e->n].parent != NULL) {
            func_800144FC(&inst->parts[e->n].parent->world, &pang);
            ang.vx = func_800540DC(c->a[0], c->lo[0] + pang.vx, c->hi[0] + pang.vx, aim->vx);
            ang.vy = func_800540DC(c->a[1], c->lo[1] + pang.vy, c->hi[1] + pang.vy, aim->vy);
            ang.vz = func_800540DC(c->a[2], c->lo[2] + pang.vz, c->hi[2] + pang.vz, aim->vz);
        } else {
            ang.vx = func_800540DC(c->a[0], c->lo[0], c->hi[0], aim->vx);
            ang.vy = func_800540DC(c->a[1], c->lo[1], c->hi[1], aim->vy);
            ang.vz = func_800540DC(c->a[2], c->lo[2], c->hi[2], aim->vz);
        }
        inst->parts[e->n].flags |= 0x20;
        while (--n != -1) {
            AnimPart *q = &inst->parts[e->n];

            if (!(q->flags & 0x40)) {
                q->flags |= 0x1C;
                if ((g = ang.vx) < 0) {
                    f = e->lo[0];
                } else {
                    f = e->hi[0];
                }
                q->rot[0] = e->a[0] + ((g * f) >> 12);
                if ((g = ang.vy) < 0) {
                    f = e->lo[1];
                } else {
                    f = e->hi[1];
                }
                q->rot[1] = e->a[1] + ((g * f) >> 12);
                if ((g = ang.vz) < 0) {
                    f = e->lo[2];
                } else {
                    f = e->hi[2];
                }
                q->rot[2] = e->a[2] + ((g * f) >> 12);
            }
            e++;
        }
    }
    if (inst->ovl != 0xFF) {
        func_800539A8(inst->ovlStream, inst->parts, ox, 0);
    }
    if (inst->blendStep != 0) {
        s32 b;

        if ((b = inst->blend -= inst->blendStep) <= 0) {
            AnimPart *q;
            s32 i;

            inst->blendStep = 0;
            q = inst->parts;
            i = model->nparts;
            while (--i != -1) {
                if (q->flags & 0x80) {
                    q->flags = (q->flags & ~0x80) | 1;
                }
                q++;
            }
        } else {
            SVECTOR *sv = (SVECTOR *)Ac1_Scratchpad;
            AnimPart *q;
            s32 i;

            q = inst->parts;
            gte_lddp(b);
            i = model->nparts;
            while (--i != -1) {
                if (q->flags & 0x80) {
                    sv->vx = q->tsnap[0] - q->trans[0];
                    sv->vy = q->tsnap[1] - q->trans[1];
                    sv->vz = q->tsnap[2] - q->trans[2];
                    if (sv->vx != 0 || sv->vy != 0 || sv->vz != 0) {
                        gte_ldsv(sv);
                        gte_gpf12();
                        gte_stsv(sv);
                        q->trans[0] += sv->vx;
                        q->trans[1] += sv->vy;
                        q->trans[2] += sv->vz;
                    }
                    sv->vx = q->smooth[0] - q->rot[0];
                    sv->vy = q->smooth[1] - q->rot[1];
                    sv->vz = q->smooth[2] - q->rot[2];
                    if (sv->vx != 0 || sv->vy != 0 || sv->vz != 0) {
                        gte_ldsv(sv);
                        gte_gpf12();
                        gte_stsv(sv);
                        q->rot[0] += sv->vx;
                        q->rot[1] += sv->vy;
                        q->rot[2] += sv->vz;
                        q->flags |= 1;
                    }
                }
                q++;
            }
        }
    }
    {
    AnimPart *q = inst->parts;
    s32 i = model->nparts;

    while (--i != -1) {
        if (q->obj != -1) {
            if (q->flags & 4) {
                q->flags &= ~4;
                {
                    s32 d = (s16)q->rot[0] - q->smooth[0];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[0] = q->rot[0];
                    } else {
                        q->smooth[0] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[0] = q->smooth[0];
                }
                {
                    s32 d = (s16)q->rot[1] - q->smooth[1];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[1] = q->rot[1];
                    } else {
                        q->smooth[1] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[1] = q->smooth[1];
                }
                {
                    s32 d = (s16)q->rot[2] - q->smooth[2];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[2] = q->rot[2];
                    } else {
                        q->smooth[2] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[2] = q->smooth[2];
                }
                goto mat;
            }
            if (q->flags & 1) {
            mat:
                RotMatrix((SVECTOR *)q->rot, (MATRIX *)q->m);
                if (q->scale[0] != 0x1000) {
                    q->m[0][0] = (q->m[0][0] * q->scale[0]) >> 12;
                    q->m[1][0] = (q->m[1][0] * q->scale[0]) >> 12;
                    q->m[2][0] = (q->m[2][0] * q->scale[0]) >> 12;
                }
                if (q->scale[1] != 0x1000) {
                    q->m[0][1] = (q->m[0][1] * q->scale[1]) >> 12;
                    q->m[1][1] = (q->m[1][1] * q->scale[1]) >> 12;
                    q->m[2][1] = (q->m[2][1] * q->scale[1]) >> 12;
                }
                if (q->scale[2] != 0x1000) {
                    q->m[0][2] = (q->m[0][2] * q->scale[2]) >> 12;
                    q->m[1][2] = (q->m[1][2] * q->scale[2]) >> 12;
                    q->m[2][2] = (q->m[2][2] * q->scale[2]) >> 12;
                }
                q->flags &= ~1;
            }
            q->flags |= 2;
        }
        q++;
    }
    }
    func_80054008((Elem8005460C *)inst->parts, model->nparts);
    inst->state = 2;
    inst->info = model;
    return inst;
}

void func_80055238(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_8019DF80;
    i = 2;
    do {
        p->unk0 = 0;
        p->unk20 = NULL;
        p++;
    } while (--i != 0);
}

void func_80055268(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_8019DF80;
    i = 2;
    do {
        if (p->unk0 != 0) {
            p->unk0 = 1;
        }
        p++;
    } while (--i != 0);
}

void func_800552A4(Obj800558A8 *arg0) {
    arg0->unk0 = 0;
    *arg0->unk24 = 0;
    if (arg0->unk20 != NULL) {
        func_80016114(arg0->unk20);
        arg0->unk20 = NULL;
    }
}

void func_800552F0(void) {
    Obj800558A8 *p;
    s16 i;

    p = D_8019DF80;
    for (i = 1; i != -1; i--) {
        if (p->unk0 != 0) {
            func_800552A4(p);
        }
        p++;
    }
}

void func_80055360(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_8019DF80;
    i = 2;
    do {
        if (p->unk0 == 1) {
            func_800552A4(p);
        }
        p++;
    } while (--i != 0);
}

/* A free model instance (of 2): reset to no animation, no overlay and no chain. NULL when none. */
Obj800558A8 *func_800553CC(void) {
    ModelInst *p = (ModelInst *)D_8019DF80;
    u16 i = 2;

    do {
        if (p->state == 0) {
            p->anim = 0xFF;
            p->chain = -1;
            p->ovl = 0xFF;
            return (Obj800558A8 *)p;
        }
        p++;
    } while (--i != 0);
    return NULL;
}

s32 func_80055420(s32 arg0, s32 arg1, Sub8004F1D4 *arg2, Sub8004F1D4 *arg3, uptr arg4, s32 arg5, s32 arg6, s32 arg7, s32 *arg8) {
    VECTOR t;
    MATRIX m;
    VECTOR o;
    u8 *model;
    u8 *pts;
    s32 k;

    model = (u8 *)D_8019D96C[arg1];
    pts = (u8 *)((TmdObj *)(model + ((s32 *)model)[2] + (arg6 * 32 + 0xC) - arg6 * 4))->scale;
    if (arg0 != 0) {
        AnimPart *p = ((ModelInst *)arg0)->parts + arg5;

        func_80013AFC(0x800 - arg3->unk2, &m);
        m.m[0][0] >>= 2;
        m.m[0][2] >>= 2;
        m.m[1][1] >>= 2;
        m.m[2][0] >>= 2;
        m.m[2][2] >>= 2;
        m.t[0] = arg2->unk0;
        m.t[1] = arg2->unk2;
        m.t[2] = arg2->unk4;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        gte_ldlv0(p->world.t);
        gte_rtv0tr();
        gte_stlvnl(&t);
        gte_ldclmv(&p->world.m[0][0]);
        gte_rtir();
        gte_stclmv(&m.m[0][0]);
        gte_ldclmv(&p->world.m[0][1]);
        gte_rtir();
        gte_stclmv(&m.m[0][1]);
        gte_ldclmv(&p->world.m[0][2]);
        gte_rtir();
        gte_stclmv(&m.m[0][2]);
        SetRotMatrix(&m);
        SetTransMatrix((MATRIX *)((u8 *)&t - 0x14));
        k = 1;
    } else {
        func_80013AFC(0x800 - arg3->unk2, &m);
        m.m[0][0] >>= 2;
        m.m[0][2] >>= 2;
        m.m[1][1] >>= 2;
        m.m[2][0] >>= 2;
        m.m[2][2] >>= 2;
        m.t[0] = arg2->unk0;
        m.t[1] = arg2->unk2;
        m.t[2] = arg2->unk4;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        k = 2;
    }
    for (arg7--; arg7 != -1; arg7--) {
        SVECTOR *v = (SVECTOR *)(pts + (*arg8++ << 4) + (k << 3));

        gte_ldv0(v);
        gte_rtv0tr();
        gte_stlvnl(&o);
        ((SVECTOR *)arg4)->vx = o.vx;
        ((SVECTOR *)arg4)->vy = o.vy;
        ((SVECTOR *)arg4)->vz = o.vz;
        arg4 += sizeof(SVECTOR);
    }
    return 1;
}

void func_800557B4(ModelInst *inst) {
    u8 unused[0x1];
    s32 n;
    AnimPart *p;

    if (inst != NULL && inst->info != NULL) {
        n = inst->info->nparts;
        p = inst->parts;
        while (--n != -1) {
            if (p->obj < -0x7FF) {
                p->obj += 0x1000;
            }
            p++;
        }
    }
}

void func_8005581C(Obj80055E20 *arg0, u8 *arg1) {
    u32 idx;
    s16 v;
    Elem8005460C *e;

    if (arg0 != NULL) {
        idx = *arg1++;
        if (idx != 0xFF) {
            do {
                e = &arg0->unk20[idx];
                v = e->unk12;
                if (v >= 0) {
                    e->unk12 = v - 0x1000;
                }
                idx = *arg1++;
            } while (idx != 0xFF);
        }
    }
}

void func_80055880(SVECTOR *v0, SVECTOR *v1) {
    gte_ldv0(v0);
    gte_rtv0tr();
    gte_stsv(v1);
}

void func_800558B4(Obj800563DC *o, SVECTOR *out, s32 a, s32 b, s32 c) {
    func_80055880((SVECTOR *)(o->vtx + (a >> 1)), &o->quad[0]);
    func_80055880((SVECTOR *)(o->vtx + (b >> 1)), &o->quad[1]);
    func_80055880((SVECTOR *)(o->vtx + (c >> 1)), &o->quad[2]);
    out->vx = ((o->quad[0].vx + o->quad[1].vx + o->quad[2].vx) * 0x5555) >> 16;
    out->vy = ((o->quad[0].vy + o->quad[1].vy + o->quad[2].vy) * 0x5555) >> 16;
    out->vz = ((o->quad[0].vz + o->quad[1].vz + o->quad[2].vz) * 0x5555) >> 16;
}

void func_800559D4(Obj800563DC *o, SVECTOR *out, s32 a, s32 b, s32 c, s32 d) {
    func_80055880((SVECTOR *)(o->vtx + (a >> 1)), &o->quad[0]);
    func_80055880((SVECTOR *)(o->vtx + (b >> 1)), &o->quad[1]);
    func_80055880((SVECTOR *)(o->vtx + (c >> 1)), &o->quad[2]);
    func_80055880((SVECTOR *)(o->vtx + (d >> 1)), &o->quad[3]);
    out->vx = (o->quad[0].vx + o->quad[1].vx + o->quad[2].vx + o->quad[3].vx) >> 2;
    out->vy = (o->quad[0].vy + o->quad[1].vy + o->quad[2].vy + o->quad[3].vy) >> 2;
    out->vz = (o->quad[0].vz + o->quad[1].vz + o->quad[2].vz + o->quad[3].vz) >> 2;
}

void func_80055AF0(s32 i) {
    Obj800563DC *sp = (Obj800563DC *)Ac1_Scratchpad;
    PartTime *e;
    TmdObj *t;
    u32 *p;
    s32 n;

    e = (PartTime *)sp->unk88;
    t = (TmdObj *)sp->unk54 + i;
    sp->vtx = (u8 *)t->vert;
    n = t->nprim;
    p = t->prim;
    while (--n != -1) {
    again:
        sp->hdr.word = *p;
        if (e->t == sp->unk84) {
            e->prim = p;
            switch (sp->hdr.b.mode & 0xBC) {
            case 0x24: {
                PktFT3 *k = (PktFT3 *)(p + 1);

                func_800558B4(sp, &e->centre, k->v[0], k->v[1], k->v[2]);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->tri = 1;
                break;
            }
            case 0x2C: {
                PktFT4 *k = (PktFT4 *)(p + 1);

                func_800559D4(sp, &e->centre, k->v[0], k->v[1], k->v[2], k->v[3]);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->uv3 = k->uv3;
                e->tri = 0;
                break;
            }
            case 0x34: {
                PktGT3 *k = (PktGT3 *)(p + 1);

                func_800558B4(sp, &e->centre, k->nv[0].v, k->nv[1].v, k->nv[2].v);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->tri = 1;
                break;
            }
            case 0x3C: {
                PktGT4 *k = (PktGT4 *)(p + 1);

                func_800559D4(sp, &e->centre, k->nv[0].v, k->nv[1].v, k->nv[2].v, k->nv[3].v);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->uv3 = k->uv3;
                e->tri = 0;
                break;
            }
            default:
                e->t = -1;
                break;
            }
            e++;
            goto again;
        }
        p += sp->hdr.b.ilen + 1;
        sp->unk84++;
    }
    sp->unk88 = (uptr)e;
}

void func_80055D00(Obj800563DC *obj, s32 n) {
    s32 cnt = obj->unk80;
    PartTime *e = (PartTime *)obj->unk88;
    s32 err = cnt >> 1;
    s32 acc;

    if (cnt < n) {
        s32 step = n / cnt;

        acc = 0;
        while (--cnt != -1) {
            e->t = acc + func_80014D78(step);
            acc += step;
            e++;
        }
    } else {
        acc = 0;
        while (--cnt != -1) {
            e->t = acc;
            err -= n;
            if (err <= 0) {
                acc++;
                err += obj->unk80;
            }
            e++;
        }
    }
    e->t = -1;
}

void func_80055DD8(Obj800563DC *obj, s32 n) {
    Elem800563DC *e;
    s32 sum = 0;
    s32 i;

    obj->unk54 += 0xC;
    e = (Elem800563DC *)obj->unk54;
    for (i = n - 1; i != 0; i--) {
        sum += e->unk14;
        e++;
    }
    func_80055D00(obj, sum);
    gte_SetRotMatrix(obj);
    gte_SetTransMatrix(obj);
    for (i = 0; i < n; i++) {
        func_80055AF0(i);
    }
}

s32 func_80055EA8(ModelInst *inst, s32 slot, Sub8004DE88 *pos, Sub8004DE88 *rot, s32 arg4, uptr arg5) {
    Obj800563DC *sp = (Obj800563DC *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 o;
    s32 sum;

    sp->model = (u8 *)D_8019D96C[slot];
    if (sp->model == NULL) {
        return 0;
    }
    sp->unk80 = arg4;
    sp->unk88 = arg5;
    sp->unk84 = 0;
    if (sp->model[5] != 0) {
        func_80013AFC(0x800 - rot->unk2, &sp->m);
        sp->m.m[0][0] >>= 2;
        sp->m.m[0][2] >>= 2;
        sp->m.m[1][1] >>= 2;
        sp->m.m[2][0] >>= 2;
        sp->m.m[2][2] >>= 2;
        sp->m.t[0] = pos->unk0;
        sp->m.t[1] = pos->unk2;
        sp->m.t[2] = pos->unk4;
        sp->unk54 = sp->model + ((s32 *)sp->model)[2];
        if (inst == NULL) {
            func_80055DD8(sp, *(s32 *)sp->unk54);
            return 1;
        }
        sp->unk54 += 0xC;
        sum = 0;
        p = inst->parts;
        n = sp->model[5];
        while (--n != -1) {
            o = p->obj;
            if (o >= 0) {
            add:
                {
                    TmdObj *t = (TmdObj *)sp->unk54 + o;

                    sum += t->nprim;
                }
            } else if (o < -0x800) {
                o += 0x1000;
                goto add;
            }
            p++;
        }
        func_80055D00(sp, sum);
        p = inst->parts;
        n = sp->model[5];
        while (--n != -1) {
            o = p->obj;
            if (o >= 0) {
            draw:
                gte_SetRotMatrix(&sp->m);
                gte_SetTransMatrix(&sp->m);
                gte_ldlv0(p->world.t);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                gte_ldclmv(&p->world.m[0][0]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][0]);
                gte_ldclmv(&p->world.m[0][1]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][1]);
                gte_ldclmv(&p->world.m[0][2]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][2]);
                gte_SetRotMatrix(&sp->r);
                gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
                func_80055AF0(o);
            } else if (o < -0x800) {
                o += 0x1000;
                goto draw;
            }
            p++;
        }
        return 1;
    }
    func_80013AFC(0x800 - rot->unk2, &sp->m);
    sp->m.m[0][0] >>= 2;
    sp->m.m[0][2] >>= 2;
    sp->m.m[1][1] >>= 2;
    sp->m.m[2][0] >>= 2;
    sp->m.m[2][2] >>= 2;
    sp->m.t[0] = pos->unk0;
    sp->m.t[1] = pos->unk2;
    sp->m.t[2] = pos->unk4;
    sp->unk54 = sp->model + ((s32 *)sp->model)[2];
    func_80055DD8(sp, 1);
    return 1;
}

void func_80056354(void) {
    Tmpl80056958 *s = D_800AD1B0;
    Slot80056958 *d = (Slot80056958 *)D_801A3EEC;
    s32 i = 0x1F;

    do {
        d->r = s->r;
        d->m = s->m;
        d->d = s->d;
        d->e = s->e;
        s++;
        d++;
        i--;
    } while (i != -1);
}

void func_80056450(void) {
    Elem80056450 *p;
    s32 i;

    p = D_801A3EEC;
    for (i = 0x1F; i != -1; i--) {
        func_800135E8(p, &p->unk14, 1);
        func_800135E8(p, &p->unk28, 2);
        func_800135E8(p, &p->unk3C, 3);
        p++;
    }
}

void func_800564CC(u8 *src) {
    Elem80056AD0 *d = D_801A4DB4;
    s32 i = 0x100;
    u8 *p = src;

    do {
        d->unk0 = *(SVECTOR *)p;
        p += 8;
        d->unk8 = *(u16 *)p;
        p += 2;
        d->unkA = *p++;
        d->unkB = *p++;
        d->unkC = *p;
        p += 2;
        d->unkD = 0;
        d++;
    } while (--i != 0);
}

/* Adds a light to the render global's list when there is room and its area is marked: r 0 is a\n   point light of the given strength, none when that is 0. Retail reads col and strength from their\n   stack slots where it uses them, as for parameters whose address is taken. */
void func_80056550(s32 arg0, Obj8008422C *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6) {
    VolLight *l;

    (void)&arg5;
    (void)&arg6;
    if (gRenderGlobal.nvlight >= 16) {
        return;
    }
    if (!(((u32 *)gRenderGlobal.unkFrame)[arg3 >> 5] & (1 << (arg3 & 0x1F)))) {
        return;
    }
    l = gRenderGlobal.vlnext;
    if (arg2 == 0) {
        if ((l->radius = arg6) == 0) {
            return;
        }
    }
    l->owner = (void *)arg0;
    *(SVECTOR *)&l->x = *(SVECTOR *)arg1;
    l->unkA = arg2;
    l->flags = arg4;
    l->col = *(CVECTOR *)arg5;
    gRenderGlobal.vlnext++;
    gRenderGlobal.nvlight++;
}

Elem80056B30 *func_8005662C(void) {
    Elem80056B30 *p = D_801A3E2C;
    s32 i = 8;

    do {
        if ((u8)p->unk0 == 0xFF) {
            return p;
        }
        p++;
    } while (--i);
    return NULL;
}

void func_80056668(s32 x, s32 y, s32 arg2, s32 arg3, s32 mode, s32 w, s32 h) {
    CapSlot *s = (CapSlot *)func_8005662C();

    (void)&mode; /* retail keeps mode, w and h in their stack slots */
    (void)&w;
    (void)&h;
    if (s == NULL) {
        return;
    }
    s->mode = mode;
    s->unkC = 0;
    s->unk1 = arg2;
    s->unk3 = arg3;
    s->unk2 = 0;
    s->rect.x = x;
    s->rect.y = y;
    switch (mode) {
    case 1:
        s->rect.w = w >> 2;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    case 2:
        s->rect.w = w;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    case 3:
        s->rect.w = w >> 1;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        s->buf2 = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    }
    StoreImage(&s->rect, s->buf);
    DrawSync(0);
}

void func_800567D0(void) {
    CapSlot *s;
    s32 i;
    VramRect r;
    u32 *img;
    s32 step;
    s32 ph;
    s32 n;
    s32 rows;
    u8 *src;
    u8 *dst;
    u8 *p;
    u8 *q;
    s32 k;

    s = (CapSlot *)D_801A3E2C;
    for (i = 7; i != -1; s++, i--) {
        if (s->unk2 == 0) {
            s->unk2 = s->unk1;
            switch (s->mode) {
            case 1:
                s->unkC += (s8)s->unk3;
                if (s->unkC >= s->rect.h) {
                    s->unkC -= s->rect.h;
                }
                r.x = s->rect.x;
                r.y = s->rect.y + s->unkC;
                r.w = s->rect.w;
                r.h = s->rect.h - s->unkC;
                LoadImage(&r, s->buf);
                if (s->unkC != 0) {
                    img = s->buf + ((r.w * r.h) >> 1);
                    r.y = s->rect.y;
                    r.h = s->unkC;
                    LoadImage(&r, img);
                }
                break;
            case 2:
                r.x = s->rect.x + s->unkC;
                r.y = s->rect.y;
                r.w = s->rect.w - s->unkC;
                r.h = s->rect.h;
                LoadImage(&r, s->buf);
                if (s->unkC != 0) {
                    img = s->buf + (r.w >> 1);
                    r.x = s->rect.x;
                    r.w = s->unkC;
                    LoadImage(&r, img);
                }
                if ((s8)s->unk3 > 0) {
                    if (s->unkC >= s->rect.w) {
                        s->unk3 = -(s8)s->unk3;
                    }
                } else if (s->unkC == 0) {
                    s->unk3 = -(s8)s->unk3;
                }
                s->unkC += (s8)s->unk3;
                break;
            case 3:
                s->unkC += (s8)s->unk3;
                ph = s->unkC;
                r.y = s->rect.y;
                r.x = s->rect.x;
                r.w = s->rect.w;
                r.h = 1;
                n = r.w * 2;
                src = (u8 *)s->buf;
                dst = (u8 *)s->buf2;
                rows = s->rect.h;
                do {
                    p = src + (rsin(ph) >> 10) + 4;
                    q = dst;
                    k = n;
                    do {
                        *q++ = *p++;
                    } while (--k != 0);
                    ph += 0x20;
                    src += s->rect.w * 2;
                    dst += s->rect.w * 2;
                    r.y++;
                } while (--rows != 0);
                LoadImage(&s->rect, s->buf2);
                break;
            }
        } else {
            s->unk2--;
        }
    }
}

void func_80056B30(void) {
    s32 i;
    Elem80056B30 *p;

    i = 8;
    p = D_801A3E2C;
    do {
        p->unk0 = 0xFF;
        i--;
        p++;
    } while (i != 0);
}

/* Starts a frame: flips the draw buffer, clears its ordering table and rewinds its packet area. */
void func_80056B58(void) {
    Obj80056B58 *db;
    Elem80056B58 *e;

    db = (Obj80056B58 *)&D_8019D850;
    db->cur = db->cur == 0;
    e = &((Obj80056B58 *)&D_8019D850)->unk4[db->cur];
    D_8019D954[0] = (Obj80056BEC *)e;
    D_8019D95C[0] = &e->buf;
    D_8019D960 = e->ot;
    ClearOTagR(D_8019D960, 0x2000);
    D_8019D95C[0]->unk8 = D_8019D95C[0]->unk0;
    D_801A3DA0[0] = 0;
    D_801A3D9C[0] = 0;
#ifdef AC_NATIVE
    if (g_fdat203_flush_sfx) {
        func_8004DF14();
    }
#else
    func_8004DF14();
#endif
}

void func_80056BEC(void) {
    Obj80056BEC * __ptr32 *p;

    DrawSync(0);
#ifdef AC_NATIVE
    if (g_fdat203_end_tick) {
        func_8004D6E4();
    }
    if (g_fdat203_vsync_mode < 0) {
        Host_SubframeSync();
    } else {
        Host_CombatTickWait();
    }
#else
    func_8004D6E4();
    while (func_800162A0(D_801A3D98) < 0x2CB) {
    }
#endif
    p = D_8019D954; /* fork: D_8019D954 is an array (was &D_8019D954) */
    PutDispEnv((*p)->unk60);
    PutDrawEnv((*p)->unk4);
    DrawOTag(&D_8019D960[0x1FFF]);
    D_801A3D98 = GetRCnt(0xF2000001);
#ifdef AC_NATIVE
    if (g_fdat203_end_tick) {
        func_80056C84();
    }
#else
    func_80056C84();
#endif
}

void func_80056C84(void) {
    gRenderGlobal.vlnext = gRenderGlobal.vlight;
    gRenderGlobal.nvlight = 0;
}

/* Sets up the two draw buffers: packet areas of 0x1C000 bytes, 0x1E000 apart, in D_80148730 (also
   D_8019D958), their ordering tables, and dithering and background clearing in both draw
   environments; then func_8001604C on D_8009D190 (0x10000 bytes). */
void func_80056CA4(void) {
    u8 *p;
    s32 size;
    s32 step;

    size = 0x1C000;
    step = 0x1E000;
    p = D_80148730;
#ifdef AC_NATIVE
    {
        u8 *pool = (u8 *)malloc2(0x100000);
        if (pool != NULL) {
            p = pool;
            size = 0x7E000;
            step = 0x80000;
        }
    }
#endif
    D_8019D958 = p;
    D_8019D8C8 = p;
    D_8019D8CC = p + size;
    p += step;
    D_8019D948 = p;
    D_8019D94C = p + size;
    D_8019D854 = D_80184730;
    D_8019D8D4 = D_8018C730;
    D_8019D8EE = 1;
    D_8019D86E = 1;
    D_8019D8F0 = 1;
    D_8019D870 = 1;
    func_8001604C(D_8009D190, 0x10000);
}

void func_80056D5C(void) {
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x140);
    SetDefDrawEnv(D_8019D858[0].unk0, 0, 0, 0x140, 0xF0);
    SetDefDispEnv(D_8019D858[0].unk5C, 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(D_8019D858[1].unk0, 0, 0xF0, 0x140, 0xF0);
    SetDefDispEnv(D_8019D858[1].unk5C, 0, 0, 0x140, 0xF0);
    D_8019D871 = 0;
    D_8019D872 = 0;
    D_8019D873 = 0;
    D_8019D8F1 = 0;
    D_8019D8F2 = 0;
    D_8019D8F3 = 0;
    func_80056CA4();
    SetGeomScreen(0x140);
    SetFarColor(0, 0, 0);
    D_8019D850 = -1;
    func_80055238();
    func_80056B30();
    D_801A4BF0 = 0;
    D_801A3E2B = 0;
    D_801A3E2A = 0;
    D_801A3E29 = 0;
    D_801A3E28 = 0;
    D_801A3DA4 = 0;
    D_801A3D98 = 0;
    func_800154D8(D_8008C990, D_80089990, 0x200);
    func_80056C84();
    D_801A3D94 = 1;
}

INCLUDE_RODATA("asm/USA/fdat203/nonmatchings/fdat203", D_8004AE08);

/* Relocates a TMD: its objects' offsets become pointers, and each primitive's vertex and normal
   indices become byte offsets (x16 and x8), found by its mode. */
void func_80056ED4(Sub80053304 *arg0) {
    u8 *tmd = (u8 *)arg0;
    TmdObj *o;
    s32 n;
    u32 *p;
    s32 cnt;
    u16 *h;
    u32 w;
    s32 t0;
    s32 t1;
    s32 t2;
    s32 t3;
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches */

    n = *(s32 *)(tmd + 8);
    o = (TmdObj *)(tmd + 0xC);
    while (--n != -1) {
        if (o->unkE & 0x8000) {
            o->pad16 = 0xFFFF;
        } else {
            t0 = *(s32 *)&o->vert + 0xC;
            *(s32 *)&o->vert = t0 + (s32)tmd;
            t1 = *(s32 *)&o->normal + 0xC;
            *(s32 *)&o->normal = t1 + (s32)tmd;
            t2 = *(s32 *)&o->prim + 0xC;
            *(s32 *)&o->prim = t2 + (s32)tmd;
            t3 = o->scale + 0xC;
            o->scale = t3 + (s32)tmd;
            if (!(o->unkE & 0x4000)) {
                cnt = o->nprim + (o->unkE & 0x1FF);
                p = o->prim;
                while (--cnt != -1) {
                    h = (u16 *)(p + 1);
                    w = *p;
                    p = (u32 *)((u8 *)h + ((u8 *)p)[1] * 4);
                    switch ((s32)(w >> 24) & 0xBC) {
                    case 0x20:
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        h[2] <<= 3;
                        break;
                    case 0x30:
                        h[3] <<= 4;
                        h[5] <<= 4;
                        h[7] <<= 4;
                        h[2] <<= 3;
                        h[4] <<= 3;
                        h[6] <<= 3;
                        break;
                    case 0x24:
                        h[7] <<= 4;
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[6] <<= 3;
                        break;
                    case 0x34:
                        h[7] <<= 4;
                        h[9] <<= 4;
                        h[11] <<= 4;
                        h[6] <<= 3;
                        h[8] <<= 3;
                        h[10] <<= 3;
                        break;
                    case 0x28:
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        h[6] <<= 4;
                        h[2] <<= 3;
                        break;
                    case 0x38:
                        h[3] <<= 4;
                        h[5] <<= 4;
                        h[7] <<= 4;
                        h[9] <<= 4;
                        h[2] <<= 3;
                        h[4] <<= 3;
                        h[6] <<= 3;
                        h[8] <<= 3;
                        break;
                    case 0x2C:
                        h[9] <<= 4;
                        h[10] <<= 4;
                        h[11] <<= 4;
                        h[12] <<= 4;
                        h[8] <<= 3;
                        break;
                    case 0x3C:
                        h[9] <<= 4;
                        h[11] <<= 4;
                        h[13] <<= 4;
                        h[15] <<= 4;
                        h[8] <<= 3;
                        h[10] <<= 3;
                        h[12] <<= 3;
                        h[14] <<= 3;
                        break;
                    case 0xA0:
                        h[2] <<= 4;
                        h[3] <<= 4;
                        h[4] <<= 4;
                        break;
                    case 0xB0:
                        h[6] <<= 4;
                        h[7] <<= 4;
                        h[8] <<= 4;
                        break;
                    case 0xA4:
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[10] <<= 4;
                        break;
                    case 0xB4:
                        h[12] <<= 4;
                        h[13] <<= 4;
                        h[14] <<= 4;
                        break;
                    case 0xA8:
                        h[2] <<= 4;
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        break;
                    case 0xB8:
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[10] <<= 4;
                        h[11] <<= 4;
                        break;
                    case 0xAC:
                        h[10] <<= 4;
                        h[11] <<= 4;
                        h[12] <<= 4;
                        h[13] <<= 4;
                        break;
                    case 0xBC:
                        h[16] <<= 4;
                        h[17] <<= 4;
                        h[18] <<= 4;
                        h[19] <<= 4;
                        break;
                    }
                }
            }
        }
        o++;
    }
}

void func_80057390(u16 arg0, Sub80053304 *arg1) {
    s32 *t = &D_8019D964[1];

    D_8019D964[arg0] = (s32)arg1;
    *t = (s32)arg1;
    func_80056ED4(arg1);
}

void func_800573D0(u16 arg0) {
    s32 unused[2];
    D_8019D968 = D_8019D964[arg0];
}

void func_800573FC(TmdObj *obj, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 10;
    sp->near = 0;
    sp->obj = obj;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80057964(obj->nvert);
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        if ((sp->hdr.b.mode & 0xFC) == 0x28) {
            PktF4N *k = (PktF4N *)pkt;

            prim = sp->prim;
            sp->prim += sizeof(POLY_F4);
            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            *(u32 *)&((POLY_F4 *)prim)->x0 = v0->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x1 = v1->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x2 = v2->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x3 = v3->sxy;
            *(u32 *)&((POLY_F4 *)prim)->r0 = *(u32 *)&sp->col;
            ((POLY_F4 *)prim)->code = sp->hdr.b.mode;
            setlen(prim, 5);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (otz >= 0) {
                addPrim(sp->ot + otz, prim);
                AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

/*
 * Draws a model's planar shadow when the TMD's flag bit 0 is set: every part with a TMD object is
 * flattened onto y = 0 (its world rotation's middle row and its height zeroed), put under the
 * base matrix D_8019D968 as func_80058B04 does, and drawn by func_800573FC.
 */
void func_80057640(ModelInst *model, ModelInfo *info, s32 arg2) {
    ModelScratch *sp = (ModelScratch *)Ac1_Scratchpad;
    AnimPart *p;
    TmdObj *obj;
    s32 n;
    s32 base;
    s32 idx;
    s32 *hdr;

    p = model->parts;
    n = info->nparts;
    hdr = (s32 *)gRenderGlobal.tmd;
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800AD190;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    n--;
    sp->F.m[1][0] = sp->F.m[1][1] = sp->F.m[1][2] = 0;
    sp->v.vy = 0;
    sp->S.t[0] = D_800AD190.t[0];
    sp->S.t[1] = D_800AD190.t[1];
    sp->S.t[2] = D_800AD190.t[2];
    base = hdr[0];
    for (; n != -1; n--, p++) {
        if (p->obj >= 0) {
            idx = p->obj + base;
            obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
            if (obj->nprim != 0) {
                gte_SetRotMatrix(&sp->S);
                gte_SetTransMatrix(&sp->S);
                sp->v.vx = p->world.t[0];
                sp->v.vz = p->world.t[2];
                gte_ldlv0(&sp->v);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                sp->F.m[0][0] = p->world.m[0][0];
                sp->F.m[0][1] = p->world.m[0][1];
                sp->F.m[0][2] = p->world.m[0][2];
                sp->F.m[2][0] = p->world.m[2][0];
                sp->F.m[2][1] = p->world.m[2][1];
                sp->F.m[2][2] = p->world.m[2][2];
                gte_ldclmv(&sp->F.m[0][0]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][0]);
                gte_ldclmv(&sp->F.m[0][1]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][1]);
                gte_ldclmv(&sp->F.m[0][2]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][2]);
                gte_SetRotMatrix(&sp->R);
                gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
                gRenderGlobal.vtxSrc = obj->vert;
                func_800573FC(obj, arg2);
            }
        }
    }
}

void func_80057964(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;

    if (gRenderGlobal.depthCue != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            p->p = 0;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
}

void func_80057A18(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_80057A3C(u16 idx, s32 otOfs, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    gte_ldrgb(&sp->col);
    sp->near = 0;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    if (extra != 0) {
        func_80057964(sp->obj->nvert + sp->obj->nextra);
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        func_80057964(sp->obj->nvert);
        sp->nprim = sp->obj->nprim;
    }
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            gte_lddp(v0->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_800584F4(ModelInst *model, ModelInfo *info, s32 otOfs, u16 mask, s32 extra, s32 base) {
    ModelScratch *sp = (ModelScratch *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 idx;

    p = model->parts;
    n = info->nparts;
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800AD190;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->S.t[0] = D_800AD190.t[0];
    sp->S.t[1] = D_800AD190.t[1];
    sp->S.t[2] = D_800AD190.t[2];
    for (n--; n != -1; p++, n--) {
        if (p->obj >= 0) {
            gte_SetRotMatrix(&sp->S);
            gte_SetTransMatrix(&sp->S);
            gte_ldlv0(p->world.t);
            gte_rtv0tr();
            gte_stlvnl(&sp->t);
            gte_ldclmv(&p->world.m[0][0]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][0]);
            gte_ldclmv(&p->world.m[0][1]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][1]);
            gte_ldclmv(&p->world.m[0][2]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][2]);
            gte_SetRotMatrix(&sp->R);
            gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
            idx = p->obj + base;
            gRenderGlobal.vtxSrc = ((TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4))->vert;
            if (mask == 0) {
                func_80057A3C(idx, otOfs, (1 << p->obj) & extra);
            } else {
                func_80058B88(idx, otOfs, mask, (1 << p->obj) & extra);
            }
        }
    }
}

void func_800587F4(ColorObj *o, u16 mask, s32 extra) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    s32 n = o->mesh->nvert;
    CVECTOR *ramp;
    CVECTOR *e;
    s32 shift;
    s32 f;
    s32 k;
    s8 nib;
    s32 r;
    s32 g;
    s32 b;
    u32 c;

    if (mask == 0xF) {
        ramp = D_8008C890;
        shift = 0;
    single:
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                e = &ramp[f >> shift];
                c = *(u32 *)e + 0x404040;
            } else {
                c = *(u32 *)&o->col;
            }
            *(u32 *)&p->col = c;
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else if (mask == 0xF0) {
        ramp = D_8008C8D0;
        shift = 4;
        goto single;
    } else if (mask == 0xF00) {
        ramp = D_8008C910;
        shift = 8;
        goto single;
    } else if (mask == 0xF000) {
        ramp = D_8008C950;
        shift = 12;
        goto single;
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                k = 4;
                b = 0x40;
                g = 0x40;
                r = 0x40;
                ramp = D_8008C890;
                for (; k != 0; k--) {
                    nib = f & 0xF;
                    f >>= 4;
                    if (nib != 0) {
                        e = &ramp[nib];
                        r += e->r;
                        g += e->g;
                        b += e->b;
                    }
                    ramp += 0x10;
                }
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->col;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
    if (gRenderGlobal.depthCue == 0) {
        p = gRenderGlobal.vtx;
        n = o->mesh->nvert;
        do {
            p->p = 0;
            p++;
        } while (--n);
    }
    if (extra != 0) {
        n = o->mesh->nextra;
        while (--n != -1) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p++;
        }
    }
}

void func_80058AB4(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_80058AD8(SVECTOR *v, CVECTOR *rgb, long p) {
    gte_ldsv(v);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_dpcl();
}

void func_80058B0C(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80058B30(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, CVECTOR *rgb, long p) {
    gte_ldv3(v0, v1, v2);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncdt();
}

void func_80058B68(SVECTOR *v) {
    gte_stsv(v);
}

void func_80058B88(u16 idx, s32 otOfs, u16 mask, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->near = 0;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_800587F4((ColorObj *)sp, mask, extra);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    if (extra != 0) {
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        sp->nprim = sp->obj->nprim;
    }
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x25: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            func_80058B68(&sp->lit);
            func_80058AD8(&sp->lit, &v0->col, v0->p);
            gte_strgb(&GT3P->r0);
            func_80058AD8(&sp->lit, &v1->col, v1->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            gte_strgb(&GT3P->r1);
            func_80058AD8(&sp->lit, &v2->col, v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            func_80058B68(&sp->lit);
            func_80058AD8(&sp->lit, &v0->col, v0->p);
            gte_strgb(&GT4P->r0);
            func_80058AD8(&sp->lit, &v1->col, v1->p);
            gte_strgb(&GT4P->r1);
            func_80058AD8(&sp->lit, &v2->col, v2->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            gte_strgb(&GT4P->r2);
            func_80058AD8(&sp->lit, &v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x35: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            gte_strgb(&GT3P->r1);
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x3D: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            gte_strgb(&GT4P->r2);
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[3].n), &v3->col, v3->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B0C((SVECTOR *)(sp->normal + k->n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B0C((SVECTOR *)(sp->normal + k->n), &sp->col, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B30((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058AB4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80058B30((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->col, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            func_80058B0C((SVECTOR *)(sp->normal + k->nv[3].n), &sp->col, v0->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80059D20(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

void func_80059D54(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    RenderScratchE *sp = (RenderScratchE *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat203_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_80059D20(v, &sp->sxy.w, &sp->dq, &sp->sz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    while (--n != 0) {
        gte_ldv0(v);
        gte_rtps();
#ifdef AC_NATIVE
        ac1_pgxp_capture_last(&next_pv);
        AC1_PGXP_PUT(p, cur_pv);
        cur_pv = next_pv;
#endif
        p->p = sp->dq;
        p->sz = sp->sz;
        p->sxy = sp->sxy.w;
#ifdef AC_NATIVE
        if (sp->sxy.h.x < -wide_m) {
            p->clip = 1;
        } else if (sp->sxy.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if (sp->sxy.h.x < 0) {
            p->clip = 1;
        } else if (sp->sxy.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if (sp->sxy.h.y < 0) {
            p->clip |= 4;
        } else if (sp->sxy.h.y > 240) {
            p->clip |= 8;
        }
        v++;
        p++;
        gte_stsxy(&sp->sxy.w);
        gte_stdp(&sp->dq);
        gte_stszotz(&sp->sz);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    p->p = sp->dq;
    p->sz = sp->sz;
    p->sxy = sp->sxy.w;
#ifdef AC_NATIVE
    if (sp->sxy.h.x < -wide_m) {
        p->clip = 1;
    } else if (sp->sxy.h.x > 320 + wide_m) {
        p->clip = 2;
    } else {
        p->clip = 0;
    }
#else
    if (sp->sxy.h.x < 0) {
        p->clip = 1;
    } else if (sp->sxy.h.x > 320) {
        p->clip = 2;
    } else {
        p->clip = 0;
    }
#endif
    if (sp->sxy.h.y < 0) {
        p->clip |= 4;
    } else if (sp->sxy.h.y > 240) {
        p->clip |= 8;
    }
}

void func_80059F6C(u16 idx, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    DrawBuf *db;
    RenderScratchE *sp = (RenderScratchE *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    gte_ldrgb(&sp->col);
    sp->shift3 = 23;
    sp->shift4 = 11;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_80059D54(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    db = (DrawBuf *)D_8019D95C[0];
    sp->prim = (u8 *)db->unk8;
    sp->primEnd = db->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            goto quad;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
        tri:
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_ncct();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            goto tri;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            func_80057A18(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_ncct();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            gte_nccs();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            gte_strgb(&GT4P->r3);
        quad:
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            *(u32 *)&FT3P->r0 = k->rgb;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            goto tri;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            *(u32 *)&FT4P->r0 = k->rgb;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            goto quad;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_8005A980(DrawPart *p) {
    Material *cur;
    void *e;

    cur = NULL;
    for (; p->mtx != -1; p++) {
        if (cur != p->mat) {
            cur = p->mat;
            SetColorMatrix((MATRIX *)cur->color);
            SetBackColor(cur->back[0], cur->back[1], cur->back[2]);
            if (cur->fog != 0) {
                u32 f = cur->fog * 2;
                SetFogNearFar(f >> 5, f >> 3, 160);
            }
            gRenderGlobal.depthCue = cur->fog;
        }
        gte_SetLightMatrix(&cur->light[p->mtx]);
        gte_SetRotMatrix(&gRenderGlobal.mats[p->mtx]);
        gte_SetTransMatrix((MATRIX *)((u8 *)p - 0x14));
#ifdef AC_NATIVE
        {
            Area *ta = (Area *)p->model;
            VECTOR trel = { (ta->unk10 - gRenderGlobal.view.t[0]) << 2,
                            (ta->unk12 - gRenderGlobal.view.t[1]) << 2,
                            (ta->unk14 - gRenderGlobal.view.t[2]) << 2 };
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + p->mtx], &trel, 0.125);
        }
#endif
        e = gRenderGlobal.modelTable[p->model->unk1E];
        func_8005ABC0((u8 *)e + ((s32 *)e)[2] + 0xC, p->model->unk30 >> 28, 120);
#ifdef AC_NATIVE
        Gte_ClearPreciseTransform();
#endif
    }
}

void func_8005AB14(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    if (gRenderGlobal.depthCue != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p->p = 0;
            p++;
        } while (--n);
    }
}

void func_8005ABC0(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    PktFT3 *t;
    PktFT4 *q;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_8005AB14(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_8008C990 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x2C: {
            POLY_FT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            func_8005B7D0((SVECTOR *)(sp->normal + q->n), &sp->col, v0->p);
            prim = (POLY_FT4 *)sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode;
            break;
        }
        case 0x24: {
            POLY_FT3 *prim;

            t = (PktFT3 *)pkt;
            v0 = (ProjVtx *)(vbase + t->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + t->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + t->v[2]);
            if (v2->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            func_8005B7D0((SVECTOR *)(sp->normal + t->n), &sp->col, v0->p);
            prim = (POLY_FT3 *)sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->u0 = t->uv0;
            *(u32 *)&prim->u1 = t->uv1;
            *(u16 *)&prim->u2 = t->uv2;
            setlen(prim, 7);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode;
            break;
        }
        case 0x2D: {
            POLY_GT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = (POLY_GT4 *)sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&prim->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            gte_strgb(&prim->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            gte_strgb(&prim->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            prim->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r3);
            break;
        }
        case 0x25: {
            POLY_GT3 *prim;

            t = (PktFT3 *)pkt;
            v0 = (ProjVtx *)(vbase + t->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + t->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + t->v[2]);
            if (v2->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = (POLY_GT3 *)sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&prim->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            gte_strgb(&prim->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&prim->u0 = t->uv0;
            *(u32 *)&prim->u1 = t->uv1;
            *(u16 *)&prim->u2 = t->uv2;
            setlen(prim, 9);
            prim->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r2);
            break;
        }
        case 0x6C: {
            POLY_FT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            func_8005B7D0((SVECTOR *)(sp->normal + q->n), &sp->col, v0->p);
            prim = (POLY_FT4 *)sp->prim;
            sp->prim += sizeof(POLY_FT4);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode & 0xBF;
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_8005B7AC(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8005B7D0(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8005B7F4(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8005B810(u16 idx, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    s32 otz;
    RenderScratchB *sp = (RenderScratchB *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_8005AB14(sp->obj->vert, sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vert = gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x2C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v3->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                func_8005B7D0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &sp->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_FT4);
                *(u32 *)&FT4P->x0 = v0->sxy;
                *(u32 *)&FT4P->x1 = v1->sxy;
                *(u32 *)&FT4P->x2 = v2->sxy;
                *(u32 *)&FT4P->x3 = v3->sxy;
                *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
                *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
                *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
                *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
                setlen(prim, 9);
                gte_strgb(&FT4P->r0);
                FT4P->code = sp->hdr.b.mode & 0xFE;
            } else {
            quad_gt:
                func_8005B7D0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &v0->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_GT4);
                gte_strgb(&GT4P->r0);
                func_8005B7F4(&v1->col, v1->p);
                *(u32 *)&GT4P->x0 = v0->sxy;
                *(u32 *)&GT4P->x1 = v1->sxy;
                *(u32 *)&GT4P->x2 = v2->sxy;
                *(u32 *)&GT4P->x3 = v3->sxy;
                gte_strgb(&GT4P->r1);
                func_8005B7F4(&v2->col, v2->p);
                *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
                *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
                *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
                *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
                gte_strgb(&GT4P->r2);
                func_8005B7F4(&v3->col, v3->p);
                setlen(prim, 12);
                GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
                gte_strgb(&GT4P->r3);
            }
        quad_otz:
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        case 0x24:
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            func_8005B7AC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd) == 0) {
                func_8005B7D0((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &sp->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_FT3);
                *(u32 *)&FT3P->x0 = v0->sxy;
                *(u32 *)&FT3P->x1 = v1->sxy;
                *(u32 *)&FT3P->x2 = v2->sxy;
                *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
                *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
                *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
                setlen(prim, 7);
                gte_strgb(&FT3P->r0);
                FT3P->code = sp->hdr.b.mode & 0xFE;
            } else {
                func_8005B7D0((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &v0->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_GT3);
                gte_strgb(&GT3P->r0);
                func_8005B7F4(&v1->col, v1->p);
                *(u32 *)&GT3P->x0 = v0->sxy;
                *(u32 *)&GT3P->x1 = v1->sxy;
                *(u32 *)&GT3P->x2 = v2->sxy;
                gte_strgb(&GT3P->r1);
                func_8005B7F4(&v2->col, v2->p);
                *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
                *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
                *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
                setlen(prim, 9);
                GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
                gte_strgb(&GT3P->r2);
            }
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        case 0x6C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v3->sz == 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) != 0) {
            goto quad_gt;
            }
            func_8005B7D0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBE;
            goto quad_otz;
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

s32 func_8005C020(SVECTOR *v) {
    u16 *sp = (u16 *)Ac1_Scratchpad;
    s32 clip;
#ifdef AC_NATIVE
    s32 *sz;
#else
    long *sz;
#endif

    gte_ldv0(v);
    gte_rtps();
#ifdef AC_NATIVE
    gte_stsxy((s32 *)(Ac1_Scratchpad + 0x50));
    sz = (s32 *)(Ac1_Scratchpad + 0x54);
#else
    gte_stsxy((long *)(Ac1_Scratchpad + 0x50));
    sz = (long *)(Ac1_Scratchpad + 0x54);
#endif
    gte_stszotz(sz);
    clip = 0;
    if (*sz == 0) {
#ifdef AC_NATIVE
        gte_stlvnl((s32 *)(Ac1_Scratchpad + 0x40));
#else
        gte_stlvnl((long *)(Ac1_Scratchpad + 0x40));
#endif
        if (*(s32 *)(Ac1_Scratchpad + 0x48) < -0x2800) {
            return -1;
        }
        clip = 0x10;
    }

#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if ((s16)sp[0x28] < -wide_m) {
            clip |= 1;
        } else if ((s16)sp[0x28] >= 320 + wide_m) {
            clip |= 2;
        }
    }
#else
    if ((s16)sp[0x28] < 0) {
        clip |= 1;
    } else if ((s16)sp[0x28] >= 320) {
        clip |= 2;
    }
#endif

    if ((s16)sp[0x29] < 0) {
        clip |= 4;
    } else if ((s16)sp[0x29] >= 240) {
        clip |= 8;
    }
    return clip;
}

s32 func_8005C100(SVECTOR *a, SVECTOR *b) {
    SVECTOR *v = (SVECTOR *)Ac1_Scratchpad;
    s32 r;
    s32 all;
    s16 t;

    t = a->vz;
    v[3].vz = t;
    v[2].vz = t;
    v[1].vz = t;
    v[0].vz = t;
    t = a->vx;
    v[0].vx = t;
    v[4].vx = t;
    t = a->vy;
    v[0].vy = t;
    v[4].vy = t;
    if ((r = func_8005C020(&v[0])) < 0) {
        return 0;
    }
    all = r;
    if (all == 0) {
        return 1;
    }
    t = b->vx;
    v[1].vx = t;
    v[5].vx = t;
    t = b->vy;
    v[1].vy = t;
    v[5].vy = t;
    if ((r = func_8005C020(&v[1])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = a->vx;
    v[2].vx = t;
    v[6].vx = t;
    t = b->vy;
    v[2].vy = t;
    v[6].vy = t;
    if ((r = func_8005C020(&v[2])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = b->vx;
    v[3].vx = t;
    v[7].vx = t;
    t = a->vy;
    v[3].vy = t;
    v[7].vy = t;
    if ((r = func_8005C020(&v[3])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = b->vz;
    v[7].vz = t;
    v[6].vz = t;
    v[5].vz = t;
    v[4].vz = t;
    if ((r = func_8005C020(&v[4])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C020(&v[5])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C020(&v[6])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C020(&v[7])) < 0) {
        return 0;
    }
    all &= r;
    return all == 0;
}

/* An area the camera can see: marks it seen; its lights and level of detail by how near the camera is (flag: far); with lamps
   near, it draws at once, inside its box at full scale, else at a quarter; without, it joins a list, near or far. */
void func_8005C2F4(Area *a, s32 flag, DrawPart **pA, DrawPart **pB, SVECTOR *cam) {
    VECTOR out;
    VECTOR rel;
    Material *mat;
    s32 m;
    s32 lod;
    s32 lights;
    s32 d;
    SVECTOR * __ptr32 *o;
    s32 n;
    s32 k;
    u16 u;

    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    if (func_8005C100((SVECTOR *)&a->unk18, (SVECTOR *)&a->unk20) != 0) {
        a->unk34 |= 0x1000000;
        mat = &gRenderGlobal.areas[*(u8 *)&a->flags];
        m = -a->unk16 & 3;
        rel.vx = (a->unk10 - cam->vx) << 2;
        rel.vy = (a->unk12 - cam->vy) << 2;
        rel.vz = (a->unk14 - cam->vz) << 2;
#ifdef AC_NATIVE
        if (!fdat203_unlock_draw_dist() && flag == 0 && (a->flags & 0x2000)) {
#else
        if (flag == 0 && (a->flags & 0x2000)) {
#endif
            d = (a->unk34 >> 8) & 0xFFF0;
            if (!(a->unk18 - d < cam->vx && cam->vx < a->unk20 + d && a->unk1A - d < cam->vy && cam->vy < a->unk22 + d
                  && a->unk1C - d < cam->vz && cam->vz < a->unk24 + d)) {
                flag = 1;
            }
        }
        n = a->tmd + 0x104;
        gRenderGlobal.tmd = (u8 *)D_8019D96C[n] + ((s32 *)D_8019D96C[n])[2];
        lod = flag;
        if (((u32 *)gRenderGlobal.tmd)[2] < 2) {
            lod = 0;
        }
        o = (SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + lod * 8 - lod;
        gRenderGlobal.vtxSrc = o[0];
        lights = func_80066950((VolObj *)a, *(u16 *)&o[1]);
                if (flag == 0 && a->unk18 - 0x514 < cam->vx && cam->vx < a->unk20 + 0x514 && a->unk1A - 0x514 < cam->vy
            && cam->vy < a->unk22 + 0x514 && a->unk1C - 0x514 < cam->vz && cam->vz < a->unk24 + 0x514) {
            SetColorMatrix((MATRIX *)mat->color);
            SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
            SetLightMatrix(&mat->light[m]);
            ApplyMatrixLV(&gRenderGlobal.mats[4], &rel, &out);
            SetRotMatrix(&gRenderGlobal.mats[4 + m]);
            SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 1.0);
#endif
            PGXP_SET_ZSCALE(4.0f);
            if (lights != 0) {
                func_8006735C((u16)lod);
            } else {
                func_800681B8((u16)lod, a->flags >> 28);
            }
#ifdef AC_NATIVE
            Gte_ClearPreciseTransform();
#endif
            PGXP_SET_ZSCALE(0.5f);
            return;
        }
        ApplyMatrixLV(&gRenderGlobal.mats[0], &rel, &out);
        if (flag == 0) {
            if (lights != 0) {
                SetColorMatrix((MATRIX *)mat->color);
                SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
                SetLightMatrix(&mat->light[m]);
                if (mat->fog != 0) {
                    u32 f = mat->fog * 2;

                    SetFogNearFar(f >> 5, f >> 3, 160);
                }
                gRenderGlobal.depthCue = mat->fog;
                SetRotMatrix(&gRenderGlobal.mats[m]);
                SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
                ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 0.125);
#endif
                func_8005B810((u16)lod, 0x78);
#ifdef AC_NATIVE
                Gte_ClearPreciseTransform();
#endif
            } else {
                DrawPart *p = *pA;

                p->t[0] = out.vx;
                p->t[1] = out.vy;
                p->t[2] = out.vz;
                p->mtx = m;
                p->mat = mat;
                p->model = (PartModel *)a;
                *pA = p + 1;
            }
            /* dead closing test: keeps cam (and an unset u16) live to here, so cam conflicts with the mats[0]
               address and takes s6; jump2 deletes it after allocation, and u's stack slot is the frame's gap */
            k = (s32)cam;
            if ((s32)cam != u) {
                k = 0;
            }
            k = 0;
        } else {
            if (lights != 0) {
                SetColorMatrix((MATRIX *)mat->color);
                SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
                SetLightMatrix(&mat->light[m]);
                SetRotMatrix(&gRenderGlobal.mats[m]);
                if (mat->fog != 0) {
                    u32 f = mat->fog * 2;

                    SetFogNearFar(f >> 5, f >> 3, 160);
                }
                gRenderGlobal.depthCue = mat->fog;
                SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
                ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 0.125);
#endif
                func_80063B24((u16)lod, 0x78);
#ifdef AC_NATIVE
                Gte_ClearPreciseTransform();
#endif
            } else {
                DrawPart *p = *pB;

                p->t[0] = out.vx;
                p->t[1] = out.vy;
                p->t[2] = out.vz;
                p->mtx = m;
                if (lod != 0) {
                    p->objOfs = 0x28;
                } else {
                    p->objOfs = 0xC;
                }
                p->mat = mat;
                p->model = (PartModel *)a;
                *pB = ++p;
            }
        }
    }
}

/* FDAT_202's func_8005CE3C (what the camera's area sees) for this unit. */
void func_8005C82C(void) {
    SVECTOR cam;
    u8 unused[0x20];
#ifdef AC_NATIVE
    DrawPart listA[513];
    DrawPart listB[513];
    const int unlock_dist = fdat203_unlock_draw_dist();
#else
    DrawPart listA[129];
    DrawPart listB[193];
#endif
    DrawPart *pA;
    DrawPart *pB;
    Area *a;
    s32 n;
    u16 *links;
    u16 *extra;
    s32 l;
    s32 f;

    pA = listA;
    pB = listB;
    a = (Area *)gRenderGlobal.area;
    if (a == NULL) {
        return;
    }
    cam.vx = gRenderGlobal.view.t[0];
    cam.vy = gRenderGlobal.view.t[1];
    cam.vz = gRenderGlobal.view.t[2];
    D_80194734 = -1;
    D_80194730 = 2;
    PGXP_SET_ZSCALE(0.5f);
    func_8005C2F4(a, 0, &pA, &pB, &cam);
    l = a - (Area *)D_801C40F0;
    ((u32 *)gRenderGlobal.unkFrame)[l >> 5] = gRenderGlobal.visible[l >> 5] = 1 << (l & 0x1F);
    n = a->nlinks;
    links = a->links;
    extra = links + n - 1;
    while (--n != -1) {
        l = *links++;
        a = (Area *)&D_801C40F0[l & 0x1FF];
#ifdef AC_NATIVE
        if (!unlock_dist && (a->flags & 0x1000)) {
#else
        if (a->flags & 0x1000) {
#endif
            VSCRATCH->vx = (cam.vx - a->unk10) >> 1;
            VSCRATCH->vy = (cam.vy - a->unk12) >> 1;
            VSCRATCH->vz = (cam.vz - a->unk14) >> 1;
            Square0(VSCRATCH, VSCRATCH);
            if ((VSCRATCH->vx + VSCRATCH->vy + VSCRATCH->vz) >> 18 >= (s32)(a->unk34 & 0xFFF)) {
                continue;
            }
        }
        ((u32 *)gRenderGlobal.unkFrame)[(l & 0x1FF) >> 5] |= 1 << (l & 0x1F);
        if ((l & 0x3800) && (((Area *)&D_801C40F0[extra[(l & 0x3800) >> 11]])->flags & 0x100)) {
            continue;
        }
        gRenderGlobal.visible[(l & 0x1FF) >> 5] |= 1 << (l & 0x1F);
#ifdef AC_NATIVE
        f = unlock_dist ? 0 : (l & 0x4000);
        if ((pA - listA) < 512 && (pB - listB) < 512) {
            func_8005C2F4(a, f != 0, &pA, &pB, &cam);
        }
#else
        f = l & 0x4000;
        func_8005C2F4(a, f != 0, &pA, &pB, &cam);
#endif
    }
    pA->mtx = pB->mtx = -1;
    func_8005A980(listA);
    func_80062E78(listB);
    PGXP_SET_ZSCALE(1.0f);
}

void func_8005CAE0(ColorRampSrc *src) {
    s32 flags = src->flags;
    CVECTOR *col = src->col;
    CVECTOR *dst = D_8008C890;
    s32 i, j, t;

    for (i = 4; i != 0; i--) {
        if (flags & 0xF) {
            dst++;
            for (t = 0, j = 15; j != 0; j--) {
                gte_lddp(0x1000 - t);
                gte_ldcv(col);
                gte_gpf12();
                gte_stcv(dst);
                dst++;
                t += 6 + (t >> 1);
            }
        } else {
            dst += 16;
        }
        flags >>= 4;
        col++;
    }
}

/* Draws a part of a model at a world position in an area's light. A part with bit 7 draws under the view's own
   rotations (full, or halved within 0x1000); otherwise its rotation under the view's, as in func_8005D8B4. A model with
   skinning goes through func_8005414C and then the walks over the whole model, others straight to their part. Returns
   the scale it used. */
s32 func_8005CB8C(u16 tmd, SVECTOR *pos, SVECTOR *rot, ModelInst * __ptr32 *model, s32 part, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                  ColorRampSrc *ramp, s32 mask, s32 area, s32 a13, s32 a14, s32 rxz, s32 ry) {
    SVECTOR rel;
    SVECTOR ang;
    MATRIX unused;
    VECTOR unused2;
    MATRIX m;
    s32 d;
    u8 *t;
    Material *mat;
    s32 ret;
    s32 lights;

    d = a13;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a14;
    }
    mat = &gRenderGlobal.areas[D_801C4120[area].area];
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800AD190.t);
    if (part & 0x80) {
        part &= 0x7F;
        SetLightMatrix(mat);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            s32 *src = (s32 *)&gRenderGlobal.mats[8];
            s32 *dst = (s32 *)&D_800AD190;
            s32 i;

            for (i = 5; i != 0; i--) {
                *dst++ = *src++;
            }
            D_80194734 = 1;
            ret = 1;
            D_800AD190.t[0] <<= 1;
            D_800AD190.t[1] <<= 1;
            D_800AD190.t[2] <<= 1;
        } else {
            s32 *src = (s32 *)&gRenderGlobal.mats[9];
            s32 *dst = (s32 *)&D_800AD190;
            s16 *h;
            s32 i;
            s32 j;

            for (i = 5; i != 0; i--) {
                *dst++ = *src++;
            }
            h = D_800AD190.m[0];
            for (j = 9; j != 0; j--) {
                *h >>= 1;
                h++;
            }
            D_80194734 = 2;
            ret = 2;
            D_800AD190.t[0] <<= 2;
            D_800AD190.t[1] <<= 2;
            D_800AD190.t[2] <<= 2;
        }
    } else {
        if (ramp->flags != 0) {
            func_8005CAE0(ramp);
        }
        ang.vx = rot->vx;
        ang.vz = rot->vz;
        ang.vy = 0x800 - rot->vy;
        RotMatrixYXZ(&ang, &D_800AD190);
        MulMatrix0((MATRIX *)mat, &D_800AD190, &m);
        SetLightMatrix(&m);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            if (mat->fog != 0) {
                u32 f = mat->fog * 2;

                SetFogNearFar(f >> 4, f >> 2, 160);
            }
            gRenderGlobal.depthCue = mat->fog;
            MulMatrix2(&gRenderGlobal.viewQ, &D_800AD190);
            ret = 1;
            D_80194734 = 0;
        } else {
            if (mat->fog != 0) {
                u32 f = mat->fog * 2;

                SetFogNearFar(f >> 2, f, 160);
            }
            gRenderGlobal.depthCue = mat->fog;
            MulMatrix2(&gRenderGlobal.view, &D_800AD190);
            ret = 1;
            D_80194734 = 2;
            D_800AD190.t[0] <<= 2;
            D_800AD190.t[1] <<= 2;
            D_800AD190.t[2] <<= 2;
        }
    }
    PGXP_SET_ZSCALE_SHIFT(D_80194734);
    if (t[5] != 0) {
        lights = func_80066F54(pos, rxz, ry);
        if (func_8005414C(model, tmd, part, a5, a6, a7, a8, a9) != 0) {
            if (lights == 0) {
                func_800584F4(*model, (ModelInfo *)t, d, ramp->flags, mask, 0);
            } else {
                func_80064E8C(*model, (ModelInfo *)t, d, lights, ramp->flags, mask, 0);
            }
        }
    } else {
        lights = func_80066F54(pos, rxz, ry);
        SetRotMatrix(&D_800AD190);
        SetTransMatrix(&D_800AD190);
        gRenderGlobal.vtxSrc = *((SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + part * 8 - part);
        if (lights == 0) {
            if (ramp->flags == 0) {
                func_80057A3C((u16)part, d, mask & (1 << part));
            } else {
                func_80058B88((u16)part, d, ramp->flags, mask & (1 << part));
            }
        } else {
            func_800640DC((u16)part, d, lights, ramp->flags, mask & (1 << part));
        }
    }
    PGXP_SET_ZSCALE(1.0f);
    return ret;
}

/* Draws object idx of the current TMD unlit in one colour: its unlit textured packets (modes 0xA4, 0xAC)
   and its extra ones, on already projected vertices, with no back-face test. */
void func_8005D15C(s32 idx, CVECTOR *col, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col = *col;
    sp->near = 0;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_80057964(sp->obj->nvert + sp->obj->nextra);
    sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0xA4: {
            PktUT3 *k = (PktUT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = *(u32 *)&sp->col;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktUT4 *k = (PktUT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = *(u32 *)&sp->col;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

/* Draws a model's part at a world position: its rotation under the view's, the depth by which side of the
   camera's height it is on, its vertices from the TMD's object table. */
void func_8005D500(s32 tmd, s32 part, SVECTOR *pos, SVECTOR *rot, uptr a4, uptr a5, s32 a6, s32 a7) {
    SVECTOR rel;
    SVECTOR ang;
    MATRIX m;
    VECTOR v;
    s32 d;
    u8 *t;

    d = a6;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a7;
    }
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800AD190.t);
    ang.vx = rot->vx;
    ang.vz = rot->vz;
    ang.vy = 0x800 - rot->vy;
    RotMatrixYXZ(&ang, &D_800AD190);
    func_8001462C(&D_800AD190, a4);
    MulMatrix2(&gRenderGlobal.viewQ, &D_800AD190);
    D_80194734 = 0;
    PGXP_SET_ZSCALE(1.0f);
    SetRotMatrix(&D_800AD190);
    SetTransMatrix(&D_800AD190);
    gRenderGlobal.vtxSrc = *((SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + part * 8 - part);
    func_8005D15C(part, a5, d);
}

/* Sets up the matrices for a model drawn at a world position, or (flag) only a new position under the old rotation:
   the rotation under the view's, at a quarter scale when the object is within 0x1000 of the camera, the scale's
   shift kept in D_80194734; then draws it (a4) with the depth by which side of the camera's height it is on. */
void func_8005D66C(s8 flag, u16 tmd, SVECTOR *pos, SVECTOR *rot, uptr a4, s32 a5, s32 a6) {
    SVECTOR rel;
    SVECTOR ang;
    VECTOR unused;
    s32 d;
    u8 *t;

    d = a5;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a6;
    }
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    if (flag == 0) {
        gRenderGlobal.tmd = t + ((s32 *)t)[2];
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800AD190.t);
        ang.vx = rot->vx;
        ang.vz = rot->vz;
        ang.vy = 0x800 - rot->vy;
        RotMatrixYXZ(&ang, &D_800AD190);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            MulMatrix2(&gRenderGlobal.viewQ, &D_800AD190);
            D_80194734 = 0;
        } else {
            MulMatrix2(&gRenderGlobal.view, &D_800AD190);
            D_80194734 = 2;
            D_800AD190.t[0] <<= 2;
            D_800AD190.t[1] <<= 2;
            D_800AD190.t[2] <<= 2;
        }
    } else {
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800AD190.t);
        D_800AD190.t[0] <<= D_80194734;
        D_800AD190.t[1] <<= D_80194734;
        D_800AD190.t[2] <<= D_80194734;
    }
    if (a4 != 0) {
        PGXP_SET_ZSCALE_SHIFT(D_80194734);
        PGXP_SET_NO_ZBUF(1);
        func_80057640(a4, t, d);
        PGXP_SET_NO_ZBUF(0);
        PGXP_SET_ZSCALE(1.0f);
    }
}

/* Draws a model at a world position in an area's light: the area's colours and lights, a colour ramp if it has one,
   the rotation under the view's (at a quarter scale when within 0x1000 of the camera, the fog pushed in to match), the
   depth by which side of the camera's height it is on, and either the plain walk or, with lights near, the lit one. */
void func_8005D8B4(u16 tmd, SVECTOR *pos, SVECTOR *rot, ModelInst *model, ColorRampSrc *ramp, s32 extra, s32 area, s32 a7, s32 a8,
                   s32 rxz, s32 ry) {
    SVECTOR rel;
    SVECTOR ang;
    VECTOR unused;
    MATRIX m;
    s32 d;
    u8 *t;
    Material *mat;
    s32 base;
    s32 lights;

    d = a7;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a8;
    }
    mat = &gRenderGlobal.areas[D_801C4120[area].area];
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800AD190.t);
    if (ramp->flags != 0) {
        func_8005CAE0(ramp);
    }
    ang.vx = rot->vx;
    ang.vz = rot->vz;
    ang.vy = 0x800 - rot->vy;
    RotMatrixYXZ(&ang, &D_800AD190);
    MulMatrix0((MATRIX *)mat, &D_800AD190, &m);
    SetLightMatrix(&m);
    if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
        || rel.vz < -0x1000) {
        if (mat->fog != 0) {
            u32 f = mat->fog * 2;

            SetFogNearFar(f >> 4, f >> 2, 160);
        }
        gRenderGlobal.depthCue = mat->fog;
        MulMatrix2(&gRenderGlobal.viewQ, &D_800AD190);
        D_80194734 = 0;
        if (((s32 *)gRenderGlobal.tmd)[1] & 2) {
            if (((s32 *)gRenderGlobal.tmd)[1] & 1) {
                base = ((s32 *)gRenderGlobal.tmd)[0] * 2;
            } else {
                base = ((s32 *)gRenderGlobal.tmd)[0];
            }
        } else {
            base = 0;
        }
    } else {
        if (mat->fog != 0) {
            u32 f = mat->fog * 2;

            SetFogNearFar(f >> 2, f, 160);
        }
        gRenderGlobal.depthCue = mat->fog;
        MulMatrix2(&gRenderGlobal.view, &D_800AD190);
        base = 0;
        D_80194734 = 2;
        D_800AD190.t[0] <<= 2;
        D_800AD190.t[1] <<= 2;
        D_800AD190.t[2] <<= 2;
    }
    lights = func_80066F54(pos, rxz, ry);
    PGXP_SET_ZSCALE_SHIFT(D_80194734);
    if (lights == 0) {
        func_800584F4(model, (ModelInfo *)t, d, ramp->flags, extra, base);
    } else {
        func_80064E8C(model, (ModelInfo *)t, d, lights, ramp->flags, extra, base);
    }
    PGXP_SET_ZSCALE(1.0f);
}

/* Sets up the lighting and matrices for a model drawn at the view's rotation and 0x1F4 ahead (rot, then
   the view), and draws TMD object 0 of tmd with depth 0x1F00. */
void func_8005DC1C(u16 tmd, SVECTOR *rot, Material *mat) {
    MATRIX m;
    u8 *t;

    func_80013BE8(rot, &m);
    MulMatrix2(&gRenderGlobal.view, &m);
    SetRotMatrix(&m);
    m.t[0] = 0;
    m.t[1] = 0x1F4;
    m.t[2] = 0;
    SetTransMatrix(&m);
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    SetLightMatrix(mat);
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    gRenderGlobal.vtxSrc = ((SVECTOR * __ptr32 *)gRenderGlobal.tmd)[3];
    func_80059F6C(0, 0x1F00);
}

void func_8005DCF0(u16 tmd, SVECTOR *pos, Material *mat) {
    MATRIX rm;
    VECTOR v;
    s32 flag[3];
    u16 *s;
    s16 *d;
    s32 i;

    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    RotTrans(pos, &v, flag);
    v.vx >>= 2;
    v.vy >>= 2;
    v.vz >>= 2;
    SetTransMatrix((MATRIX *)((u8 *)&v - 0x14));
    s = (u16 *)gRenderGlobal.view.m[0];
    d = rm.m[0];
    i = 9;
    do {
        *d++ = *s++ * 2;
    } while (--i != 0);
    SetRotMatrix(&rm);
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    SetLightMatrix(mat);
    gRenderGlobal.tmd = (u8 *)D_8019D96C[tmd] + ((s32 *)D_8019D96C[tmd])[2];
    gRenderGlobal.vtxSrc = ((SVECTOR * __ptr32 *)gRenderGlobal.tmd)[3];
    func_80059F6C(0, 0x1E00);
}

void func_8005DE24(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *c0, CVECTOR *c1, CVECTOR *c2, CVECTOR *c3, s32 z,
                   s32 abr) {
    POLY_G4 *p;
    DR_MODE *dm;
    u32 *ot;

    p = (POLY_G4 *)D_8019D95C[0]->unk8;
    ot = gRenderGlobal.ot + z;
    D_8019D95C[0]->unk8 = (s32)p + sizeof(POLY_G4);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)c0;
    *(u32 *)&p->r1 = *(u32 *)c1;
    *(u32 *)&p->r2 = *(u32 *)c2;
    *(u32 *)&p->r3 = *(u32 *)c3;
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setlen(p, 8);
    setcode(p, 0x38);
    if (abr != -1) {
        setcode(p, 0x3A);
    }
    addPrim(ot, p);
    if (abr == -1) {
        return;
    }
    dm = (DR_MODE *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)dm + sizeof(DR_MODE);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    SetDrawMode(dm, 0, 0, (abr & 3) << 5, NULL);
    addPrim(ot, dm);
}

void func_8005DFF8(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *col, s32 z, s32 abr) {
    POLY_F4 *p;
    DR_MODE *dm;
    u32 *ot;

    p = (POLY_F4 *)D_8019D95C[0]->unk8;
    ot = gRenderGlobal.ot + z;
    D_8019D95C[0]->unk8 = (s32)p + sizeof(POLY_F4);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)col;
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setlen(p, 5);
    setcode(p, 0x28);
    if (abr != -1) {
        setcode(p, 0x2A);
    }
    addPrim(ot, p);
    if (abr == -1) {
        return;
    }
    dm = (DR_MODE *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)dm + sizeof(DR_MODE);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    SetDrawMode(dm, 0, 0, (abr & 3) << 5, NULL);
    addPrim(ot, dm);
}

u8 *func_8005E19C(u8 *s, CVECTOR *c) {
    c->r = *s++;
    c->g = *s++;
    c->b = *s++;
    return s;
}

void func_8005E1C8(s16 *pos, SprTex *t, CVECTOR *col, s32 z, s32 flags, s32 w, s32 h) {
    POLY_FT4 *p;
    u32 *ot;

    ot = gRenderGlobal.ot + z;
    p = (POLY_FT4 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)p + sizeof(POLY_FT4);
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)col;
    p->clut = t->clut;
    p->tpage = t->tpage;
    p->x0 = pos[0];
    p->y0 = pos[1];
    p->x1 = pos[0] + w;
    p->y1 = pos[1];
    p->x2 = pos[0];
    p->y2 = pos[1] + h;
    p->x3 = pos[0] + w;
    p->y3 = pos[1] + h;
    p->u0 = t->u;
    p->v0 = t->v;
    p->u1 = t->u + t->w;
    p->v1 = t->v;
    p->u2 = t->u;
    p->v2 = t->v + t->h;
    p->u3 = t->u + t->w;
    p->v3 = t->v + t->h;
    setlen(p, 9);
    setcode(p, flags | 0x2C);
    addPrim(ot, p);
}

/* Paints the sky behind everything (FDAT_202's func_8005EB50). */
void func_8005E370(s32 arg0, u8 flags, u8 *colors) {
    VECTOR out;
    CVECTOR c0;
    CVECTOR c1;
    CVECTOR c2;
    s16 pos[2];
    s32 y;
    s32 horizon;
    s32 h;
    SprTex *t;
    s32 g;
    u8 *row;
    s32 frac;
    s32 ang;
    s32 k;
    s16 *p;
    CVECTOR *col;

    colors = func_8005E19C(colors, &c0);
    colors = func_8005E19C(colors, &c1);
    func_8005E19C(colors, &c2);
    ApplyMatrix(&gRenderGlobal.mats[9], &D_8008A1DC, &out);
    arg0 >>= 9;
    if (out.vz < 0x400) {
        y = -0x100;
        if (out.vy > 0) {
            y = 0x100;
        }
    } else {
        y = (out.vy * 320) / out.vz;
    }
    k = y + 0x7A;
    horizon = k + arg0;
    y = horizon;
    if (flags & 2) {
        if (flags & 8) {
            h = 0x40;
            t = &D_8008A1F0;
            y = horizon - 0x3F;
        } else {
            h = 0x20;
            t = &D_8008A1E4;
        }
    }
    g = y - 0x180;
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat203_wide_margin();
        if (g > 0 && (flags & 1)) {
            if (g >= 0x200) {
                g = 0x1FF;
            }
            func_8005DFF8(-wide_m, 0, 0x140 + wide_m, g, &c0, 0x1FFF, -1);
        }
        if (horizon > 0) {
            if (horizon - h < 0xF0 && (flags & 2)) {
                pos[1] = horizon - h;
                ang = ratan2(gRenderGlobal.cam.ang.vx - gRenderGlobal.cam.pos.vx,
                             gRenderGlobal.cam.ang.vz - gRenderGlobal.cam.pos.vz) >> 1;
                if (wide_m > 0) {
                    s32 ang_start = (ang - wide_m) & 0x1FF;
                    s32 idx = ang_start >> 7;
                    s32 u = ang_start & 0x7F;
                    s32 rem = 0x140 + 2 * wide_m;
                    pos[0] = (s16)(-wide_m);
                    p = pos;
                    col = &D_8008A1FC;
                    while (rem > 0) {
                        s32 sw = 0x80 - u;
                        if (sw > rem) {
                            sw = rem;
                        }
                        t->u = (u8)u;
                        t->w = (u8)sw;
                        t->v = D_8008A200[idx & 3];
                        func_8005E1C8(p, t, col, 0x1FFF, 0, sw, h);
                        pos[0] += (s16)sw;
                        rem -= sw;
                        u = 0;
                        idx++;
                    }
                } else {
                    frac = ang & 0x1FF;
                    row = &D_8008A200[frac >> 7];
                    frac = ang & 0x7F;
                    pos[0] = 0;
                    t->u = frac;
                    t->w = -0x80 - frac;
                    t->v = *row++;
                    p = pos;
                    col = &D_8008A1FC;
                    func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                    pos[0] += t->w;
                    t->u = 0;
                    t->w = 0x80;
                    t->v = *row;
                    func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                    pos[0] += 0x80;
                    row++;
                    if (frac < 0x40) {
                        t->w = frac + 0x40;
                        t->v = *row;
                        func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                    } else {
                        t->v = *row++;
                        func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                        pos[0] += 0x80;
                        t->w = frac - 0x40;
                        t->v = *row;
                        func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                    }
                }
            }
            if (g < 0xF0 && (flags & 1)) {
                if (g < 0) {
                    g = 0;
                }
                func_8005DE24(-wide_m, g, 0x140 + wide_m, y, &c0, &c0, &c1, &c1, 0x1FFF, -1);
            }
        }
        if (horizon < 0xF0 && (flags & 4)) {
            if (horizon < 0) {
                horizon = 0;
            }
            func_8005DFF8(-wide_m, horizon, 0x140 + wide_m, 0xF0, &c2, 0x1FFF, -1);
        }
    }
#else
    if (g > 0 && (flags & 1)) {
        if (g >= 0x200) {
            g = 0x1FF;
        }
        func_8005DFF8(0, 0, 0x140, g, &c0, 0x1FFF, -1);
    }
    if (horizon > 0) {
        if (horizon - h < 0xF0 && (flags & 2)) {
            pos[1] = horizon - h;
            ang = ratan2(gRenderGlobal.cam.ang.vx - gRenderGlobal.cam.pos.vx,
                         gRenderGlobal.cam.ang.vz - gRenderGlobal.cam.pos.vz) >> 1;
            frac = ang & 0x1FF;
            row = &D_8008A200[frac >> 7];
            frac = ang & 0x7F;
            pos[0] = 0;
            t->u = frac;
            t->w = -0x80 - frac;
            t->v = *row++;
            p = pos;
            col = &D_8008A1FC;
            func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
            pos[0] += t->w;
            t->u = 0;
            t->w = 0x80;
            t->v = *row;
            func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
            pos[0] += 0x80;
            row++;
            if (frac < 0x40) {
                t->w = frac + 0x40;
                t->v = *row;
                func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
            } else {
                t->v = *row++;
                func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
                pos[0] += 0x80;
                t->w = frac - 0x40;
                t->v = *row;
                func_8005E1C8(p, t, col, 0x1FFF, 0, t->w, h);
            }
        }
        if (g < 0xF0 && (flags & 1)) {
            if (g < 0) {
                g = 0;
            }
            func_8005DE24(0, g, 0x140, y, &c0, &c0, &c1, &c1, 0x1FFF, -1);
        }
    }
    if (horizon < 0xF0 && (flags & 4)) {
        if (horizon < 0) {
            horizon = 0;
        }
        func_8005DFF8(0, horizon, 0x140, 0xF0, &c2, 0x1FFF, -1);
    }
#endif
}

void func_8005E758(LineNode *n) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    LineNode *c;
    u8 *prim;
    s32 otz;

    if (sp->reuse == 0) {
        n->sxy = sp->sxyB;
        n->sz = sp->szB;
        gte_ldv0(&n->b);
        gte_rtps();
        gte_stsxy(&sp->sxyB);
        gte_stszotz(&sp->szB);
    } else {
        sp->sxyA = sp->sxyB;
        sp->szA = sp->szB;
        {
            s32 a = n->sxy;
            s32 b = n->sz;

            sp->sxyB = a;
            sp->szB = b;
        }
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        if (sp->depth == 0) {
            if (sp->szA >= 0x10 && sp->szB >= 0x10) {
                goto draw;
            }
            return;
        }
        sp->depth--;
        c = n + 1;
        c->a = n->a;
        c->b.vx = (n->a.vx + n->b.vx) >> 1;
        c->b.vy = (n->a.vy + n->b.vy) >> 1;
        c->b.vz = (n->a.vz + n->b.vz) >> 1;
        sp->reuse = 0;
        func_8005E758(c);
        c->a = c->b;
        c->b = n->b;
        sp->reuse = 1;
        func_8005E758(c);
        sp->depth++;
        return;
    }
draw:
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(LINE_F2));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    ((LINE_F2 *)prim)->xy0 = sp->sxyA;
    ((LINE_F2 *)prim)->xy1 = sp->sxyB;
    *(u32 *)&((LINE_F2 *)prim)->r0 = sp->rgb;
    setlen(prim, 3);
    ((LINE_F2 *)prim)->code = 0x42;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
    {
        u8 *dm;

        dm = (u8 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)(dm + sizeof(DR_MODE));
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        SetDrawMode((DR_MODE *)dm, 0, 1, sp->tpage, NULL);
        if (otz >= 0) {
            addPrim(sp->ot + otz, dm);
        }
    }
}

void func_8005EAEC(SVECTOR *a, SVECTOR *b, SprTex *tex, u32 *rgb) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 otz;

    if (sp->szA < 0x141 || sp->szB < 0x141) {
        sp->depth = 2;
        sp->rgb = *rgb;
        sp->node[0].a = *a;
        sp->node[0].b.vx = (a->vx + b->vx) >> 1;
        sp->node[0].b.vy = (a->vy + b->vy) >> 1;
        sp->node[0].b.vz = (a->vz + b->vz) >> 1;
        sp->tpage = tex->tpage;
        sp->reuse = 0;
        func_8005E758(&sp->node[0]);
        sp->node[0].a = sp->node[0].b;
        sp->node[0].b = *b;
        sp->reuse = 1;
        func_8005E758(&sp->node[0]);
        return;
    }
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(LINE_F2));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    ((LINE_F2 *)prim)->xy0 = sp->sxyA;
    ((LINE_F2 *)prim)->xy1 = sp->sxyB;
    *(u32 *)&((LINE_F2 *)prim)->r0 = *rgb;
    setlen(prim, 3);
    ((LINE_F2 *)prim)->code = 0x42;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
    {
        u8 *dm;

        dm = (u8 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)(dm + sizeof(DR_MODE));
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        SetDrawMode((DR_MODE *)dm, 0, 1, tex->tpage, NULL);
        if (otz >= 0) {
            addPrim(sp->ot + otz, dm);
        }
    }
}

void func_8005EDFC(LineNode *n) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    LineNode *c;
    u8 *prim;
    s32 dx;
    s32 dy;
    s32 len;
    s32 px;
    s32 py;
    s32 qx;
    s32 qy;
    s32 rx;
    s32 ry;
    s32 sx;
    s32 sy;
    s32 otz;

    if (sp->reuse == 0) {
        n->sxy = sp->sxyB;
        n->sz = sp->szB;
        gte_ldv0(&n->b);
        gte_rtps();
        gte_stsxy(&sp->sxyB);
        gte_stszotz(&sp->szB);
    } else {
        sp->sxyA = sp->sxyB;
        sp->szA = sp->szB;
        {
            s32 a = n->sxy;
            s32 b = n->sz;

            sp->sxyB = a;
            sp->szB = b;
        }
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        if (sp->depth == 0) {
            if (sp->szA >= 0x10 && sp->szB >= 0x10) {
                goto draw;
            }
            return;
        }
        sp->depth--;
        c = n + 1;
        c->a = n->a;
        c->b.vx = (n->a.vx + n->b.vx) >> 1;
        c->b.vy = (n->a.vy + n->b.vy) >> 1;
        c->ca = n->ca;
        c->b.vz = (n->a.vz + n->b.vz) >> 1;
        c->cb = (n->ca + n->cb) >> 1;
        sp->reuse = 0;
        func_8005EDFC(c);
        c->a = c->b;
        c->b = n->b;
        c->ca = c->cb;
        c->cb = n->cb;
        sp->reuse = 1;
        func_8005EDFC(c);
        sp->depth++;
        return;
    }
draw:
    dx = (s16)LINE_X(sp->sxyB) - (s16)LINE_X(sp->sxyA);
    dy = (s16)LINE_Y(sp->sxyB) - (s16)LINE_Y(sp->sxyA);
    len = SquareRoot0(dx * dx + dy * dy);
    if (len == 0) {
        len = 1;
    }
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    if (sp->prev == NULL) {
        px = (dx * (((s16)sp->width * 80) / sp->szA)) / len;
        py = (dy * (((s16)sp->width * 80) / sp->szA)) / len;
        if (px > 0) {
            qx = px - 1;
        } else {
            qx = px;
            if (qx < 0) {
                qx++;
            }
        }
        if (py <= 0) {
            if (py < 0) {
                qy = py + 1;
            } else {
                qy = py;
            }
        } else {
            qy = py - 1;
        }
        FT4P->x0 = LINE_X(sp->sxyA) - qy;
        FT4P->y0 = LINE_Y(sp->sxyA) + px;
        FT4P->x1 = LINE_X(sp->sxyA) + py;
        FT4P->y1 = LINE_Y(sp->sxyA) - qx;
    } else {
        *(u32 *)&FT4P->x0 = *(u32 *)&((POLY_FT4 *)sp->prev)->x2;
        *(u32 *)&FT4P->x1 = *(u32 *)&((POLY_FT4 *)sp->prev)->x3;
    }
    rx = (dx * (((s16)sp->width * 80) / sp->szB)) / len;
    ry = (dy * (((s16)sp->width * 80) / sp->szB)) / len;
    sp->prev = prim;
    if (rx <= 0) {
        if (rx < 0) {
            sx = rx + 1;
        } else {
            sx = rx;
        }
    } else {
        sx = rx - 1;
    }
    if (ry <= 0) {
        if (ry < 0) {
            sy = ry + 1;
        } else {
            sy = ry;
        }
    } else {
        sy = ry - 1;
    }
    FT4P->x2 = LINE_X(sp->sxyB) - sy;
    FT4P->y2 = LINE_Y(sp->sxyB) + rx;
    FT4P->x3 = LINE_X(sp->sxyB) + ry;
    FT4P->y3 = LINE_Y(sp->sxyB) - sx;
    *(u32 *)&FT4P->r0 = sp->rgb;
    FT4P->clut = sp->clut;
    FT4P->tpage = sp->tpage;
    FT4P->u0 = FT4P->u2 = sp->u0;
    FT4P->u1 = FT4P->u3 = sp->u1;
    FT4P->v0 = FT4P->v1 = n->ca;
    FT4P->v2 = FT4P->v3 = n->cb;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
}

void func_8005F3B0(SVECTOR *a, SVECTOR *b, SprTex *tex, u32 *rgb, s32 width) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 dx;
    s32 dy;
    s32 len;
    s32 px;
    s32 py;
    s32 qx;
    s32 qy;
    s32 rx;
    s32 ry;
    s32 sx;
    s32 sy;
    s32 otz;

    if (gRenderGlobal.view.t[1] >= ((a->vy + b->vy) >> 1)) {
        sp->ot = gRenderGlobal.ot + 120;
    } else {
        sp->ot = gRenderGlobal.ot + 100;
    }
    gte_ldv0(a);
    gte_rtps();
    gte_stsxy(&sp->sxyA);
    gte_stszotz(&sp->szA);
    gte_ldv0(b);
    gte_rtps();
    gte_stsxy(&sp->sxyB);
    gte_stszotz(&sp->szB);
    if (sp->szA == 0 && sp->szB == 0) {
        return;
    }
    if (width == 0) {
        func_8005EAEC(a, b, tex, rgb);
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        sp->prev = NULL;
        sp->depth = 2;
        sp->width = width;
        sp->clut = tex->clut;
        sp->tpage = tex->tpage;
        sp->u0 = tex->u;
        sp->u1 = tex->u + tex->w;
        sp->node[0].ca = tex->v;
        sp->node[0].cb = tex->v + (tex->h >> 1);
        sp->rgb = *rgb;
        sp->node[0].a = *a;
        sp->node[0].b.vx = (a->vx + b->vx) >> 1;
        sp->node[0].b.vy = (a->vy + b->vy) >> 1;
        sp->node[0].b.vz = (a->vz + b->vz) >> 1;
        sp->reuse = 0;
        func_8005EDFC(&sp->node[0]);
        sp->node[0].ca = sp->node[0].cb;
        sp->node[0].cb = tex->v + tex->h;
        sp->node[0].a = sp->node[0].b;
        sp->node[0].b = *b;
        sp->reuse = 1;
        func_8005EDFC(&sp->node[0]);
        return;
    }
    dx = (s16)LINE_X(sp->sxyB) - (s16)LINE_X(sp->sxyA);
    dy = (s16)LINE_Y(sp->sxyB) - (s16)LINE_Y(sp->sxyA);
    len = SquareRoot0(dx * dx + dy * dy);
    if (len == 0) {
        len = 1;
    }
    px = (dx * ((width * 80) / sp->szA)) / len;
    py = (dy * ((width * 80) / sp->szA)) / len;
    if (px == 0 && py == 0) {
        if (ABS(dx) > ABS(dy)) {
            if (dx >= 0) {
                px = 1;
            } else {
                px = -1;
            }
        } else {
            if (dy >= 0) {
                py = 1;
            } else {
                py = -1;
            }
        }
    }
    if (px > 0) {
        qx = px - 1;
    } else {
        qx = px;
        if (qx < 0) {
            qx++;
        }
    }
    if (py <= 0) {
        if (py < 0) {
            qy = py + 1;
        } else {
            qy = py;
        }
    } else {
        qy = py - 1;
    }
    rx = (dx * ((width * 80) / sp->szB)) / len;
    ry = (dy * ((width * 80) / sp->szB)) / len;
    if (rx == 0 && ry == 0) {
        if (ABS(dx) > ABS(dy)) {
            if (dx >= 0) {
                rx = 1;
            } else {
                rx = -1;
            }
        } else {
            if (dy >= 0) {
                ry = 1;
            } else {
                ry = -1;
            }
        }
    }
    if (rx > 0) {
        sx = rx - 1;
    } else {
        sx = rx;
        if (sx < 0) {
            sx++;
        }
    }
    if (ry <= 0) {
        if (ry < 0) {
            sy = ry + 1;
        } else {
            sy = ry;
        }
    } else {
        sy = ry - 1;
    }
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    FT4P->x0 = LINE_X(sp->sxyA) - qy;
    FT4P->y0 = LINE_Y(sp->sxyA) + px;
    FT4P->x1 = LINE_X(sp->sxyA) + py;
    FT4P->y1 = LINE_Y(sp->sxyA) - qx;
    FT4P->x2 = LINE_X(sp->sxyB) - sy;
    FT4P->y2 = LINE_Y(sp->sxyB) + rx;
    FT4P->x3 = LINE_X(sp->sxyB) + ry;
    FT4P->y3 = LINE_Y(sp->sxyB) - sx;
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
}

void func_8005FA5C(SVECTOR *pos, SprTex *tex, u32 *rgb, u32 size, s32 otOfs) {
    QuadScratch *sp = (QuadScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 w;
    s32 h;
    s32 otz;

    sp->ot = gRenderGlobal.ot + otOfs;
    gte_ldv0(pos);
    gte_rtps();
    gte_stsxy(&sp->sx);
    gte_stszotz(&sp->sz);
    if (sp->sz == 0) {
        return;
    }
    if (size & 0x800) {
        w = (s32)((size & 0x7FF) * 80) / sp->sz;
        h = w >> 1;
    } else {
        h = (s32)(size * 80) / sp->sz;
        w = h;
    }
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    FT4P->x0 = sp->sx - w;
    FT4P->y0 = sp->sy - h;
    FT4P->x1 = sp->sx + w;
    FT4P->y1 = sp->sy - h;
    FT4P->x2 = sp->sx - w;
    FT4P->y2 = sp->sy + h;
    FT4P->x3 = sp->sx + w;
    FT4P->y3 = sp->sy + h;
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = sp->sz >> 1;
    if (otz < 0) {
        return;
    }
    addPrim(sp->ot + otz, prim);
}

void func_8005FCD8(SVECTOR *pos, SprTex *tex, s32 w, s32 h, s32 otOfs) {
    BoardScratch *sp = (BoardScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 otz;

    sp->ot = gRenderGlobal.ot + otOfs;
    RotTrans(pos, &sp->t, &sp->flag);
    SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
    SetRotMatrix(&gRenderGlobal.mats[8]);
    prim = (u8 *)D_8019D95C[0]->unk8;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    sp->c[0].vx = sp->c[2].vx = -w;
    sp->c[1].vx = sp->c[3].vx = w;
    sp->c[0].vy = sp->c[1].vy = -h;
    sp->c[0].vz = sp->c[1].vz = sp->c[2].vz = sp->c[3].vz = 0;
    sp->c[2].vy = sp->c[3].vy = 0;
    gte_ldv3(&sp->c[0], &sp->c[1], &sp->c[2]);
    gte_rtpt();
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    gte_stszotz(&otz);
    if (otz != 0) {
        gte_stsxy3(&FT4P->x0, &FT4P->x1, &FT4P->x2);
        gte_ldv0(&sp->c[3]);
        gte_rtps();
        *(u32 *)&FT4P->r0 = tex->rgb;
        FT4P->clut = tex->clut;
        FT4P->tpage = tex->tpage;
        gte_stsxy(&FT4P->x3);
        setlen(prim, 9);
        FT4P->code = 0x2E;
        otz >>= 1;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    } else {
        D_8019D95C[0]->unk8 -= sizeof(POLY_FT4);
    }
}

s32 func_8005FFE4(SVECTOR *v0, s32 *sxy) {
    s32 otz;

    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stszotz(&otz);
    return otz;
}

void func_80060020(SVECTOR *pos, SVECTOR *rot, FaceTex *tex, s32 s) {
    FaceScratch *sp = (FaceScratch *)Ac1_Scratchpad;
    s32 otz;

    sp->ot = gRenderGlobal.ot + 100;
    gte_ldv0(pos);
    gte_rtv0tr();
    gte_stlvnl(sp->m.t);
    RotMatrixYXZ(rot, &sp->m);
    MulMatrix2(&gRenderGlobal.view, &sp->m);
    SetRotMatrix(&sp->m);
    SetTransMatrix(&sp->m);
    if (tex->tri == 0) {
        u8 *prim;

        prim = (u8 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        *(u32 *)&FT4P->u0 = tex->uv0;
        *(u32 *)&FT4P->u1 = tex->uv1;
        *(u16 *)&FT4P->u2 = tex->uv2;
        *(u16 *)&FT4P->u3 = tex->uv3;
        *(u32 *)&FT4P->r0 = 0x808080;
        sp->v.vz = 0;
        sp->v.vx = sp->v.vy = -s;
        otz = func_8005FFE4(&sp->v, (s32 *)&FT4P->x0) >> 1;
        sp->v.vx = s;
        func_8005FFE4(&sp->v, (s32 *)&FT4P->x1);
        sp->v.vy = s;
        func_8005FFE4(&sp->v, (s32 *)&FT4P->x3);
        sp->v.vx = -s;
        func_8005FFE4(&sp->v, (s32 *)&FT4P->x2);
        setlen(prim, 9);
        FT4P->code = 0x2C;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    } else {
        u8 *prim;

        prim = (u8 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT3));
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        *(u32 *)&FT3P->u0 = tex->uv0;
        *(u32 *)&FT3P->u1 = tex->uv1;
        *(u16 *)&FT3P->u2 = tex->uv2;
        *(u32 *)&FT3P->r0 = 0x808080;
        sp->v.vz = 0;
        sp->v.vx = 0;
        sp->v.vy = -s;
        otz = func_8005FFE4(&sp->v, (s32 *)&FT3P->x0) >> 1;
        sp->v.vx = -s;
        sp->v.vy = s;
        func_8005FFE4(&sp->v, (s32 *)&FT3P->x1);
        sp->v.vx = s;
        func_8005FFE4(&sp->v, (s32 *)&FT3P->x2);
        setlen(prim, 7);
        FT3P->code = 0x24;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    }
}

/* A sprite frame as a screen-space quad at pos: flip turns or mirrors its corners' UVs (0-3), rgb
   and arg5 set the colour and code, and it goes into the ordering table at depth. */
void func_80060374(void *pos, SprTex *tex, s32 flip, s32 *rgb, s32 depth, s32 arg5) {
    Vec2s *p = (Vec2s *)pos;
    u8 *prim;
    u32 *ot;

    prim = (u8 *)D_8019D95C[0]->unk8;
    ot = gRenderGlobal.ot + depth;
    D_8019D95C[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
        return;
    }
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    switch (flip) {
    case 0:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->w;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->h;
        FT4P->x3 = p->x + tex->w;
        FT4P->y3 = p->y + tex->h;
        FT4P->u0 = tex->u;
        FT4P->v0 = tex->v;
        FT4P->u1 = tex->u + tex->w;
        FT4P->v1 = tex->v;
        FT4P->u2 = tex->u;
        FT4P->v2 = tex->v + tex->h;
        FT4P->u3 = tex->u + tex->w;
        FT4P->v3 = tex->v + tex->h;
        break;
    case 1:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->h;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->w;
        FT4P->x3 = p->x + tex->h;
        FT4P->y3 = p->y + tex->w;
        FT4P->u2 = tex->u - 1;
        FT4P->v2 = tex->v;
        FT4P->u0 = tex->u + tex->w - 1;
        FT4P->v0 = tex->v;
        FT4P->u3 = tex->u - 1;
        FT4P->v3 = tex->v + tex->h;
        FT4P->u1 = tex->u + tex->w - 1;
        FT4P->v1 = tex->v + tex->h;
        break;
    case 2:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->w;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->h;
        FT4P->x3 = p->x + tex->w;
        FT4P->y3 = p->y + tex->h;
        FT4P->u3 = tex->u - 1;
        FT4P->v3 = tex->v - 1;
        FT4P->u2 = tex->u + tex->w - 1;
        FT4P->v2 = tex->v - 1;
        FT4P->u1 = tex->u - 1;
        FT4P->v1 = tex->v + tex->h - 1;
        FT4P->u0 = tex->u + tex->w - 1;
        FT4P->v0 = tex->v + tex->h - 1;
        break;
    case 3:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->h;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->w;
        FT4P->x3 = p->x + tex->h;
        FT4P->y3 = p->y + tex->w;
        FT4P->u1 = tex->u;
        FT4P->v1 = tex->v - 1;
        FT4P->u3 = tex->u + tex->w;
        FT4P->v3 = tex->v - 1;
        FT4P->u0 = tex->u;
        FT4P->v0 = tex->v + tex->h - 1;
        FT4P->u2 = tex->u + tex->w;
        FT4P->v2 = tex->v + tex->h - 1;
        break;
    }
    setlen(prim, 9);
    FT4P->code = arg5 | 0x2C;
    addPrim(ot, prim);
}

void func_800608C4(Sub8005218C *arg0, s32 *arg1, s32 arg2, s32 arg3, s32 arg4) {
    LINE_F3 *p;
    LINE_F2 *q;
    DR_MODE *dm;
    u32 *ot;
    s32 semi;
    s32 i;

    ot = gRenderGlobal.ot + arg3;
    semi = (arg4 != -1) << 1;
    i = arg2 >> 1;
    while (--i != -1) {
        p = (LINE_F3 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)p + sizeof(LINE_F3);
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        *(s32 *)&p->r0 = *arg1;
        p->xy0 = *(s32 *)&arg0[0];
        p->xy1 = *(s32 *)&arg0[1];
        p->xy2 = *(s32 *)&arg0[2];
        arg0 += 2;
        setlen(p, 5);
        setcode(p, 0x48 | semi);
        p->pad = 0x55555555;
        addPrim(ot, p);
    }
    if (arg2 & 1) {
        q = (LINE_F2 *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)q + sizeof(LINE_F2);
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        *(s32 *)&q->r0 = *arg1;
        q->xy0 = *(s32 *)&arg0[0];
        q->xy1 = *(s32 *)&arg0[1];
        setlen(q, 3);
        setcode(q, 0x40 | semi);
        addPrim(ot, q);
    }
    if (arg4 != -1) {
        dm = (DR_MODE *)D_8019D95C[0]->unk8;
        D_8019D95C[0]->unk8 = (s32)dm + sizeof(DR_MODE);
        if ((u32)D_8019D95C[0]->unk8 > (u32)D_8019D95C[0]->unk4) {
            return;
        }
        SetDrawMode(dm, 0, 0, (arg4 & 3) << 5, NULL);
        addPrim(ot, dm);
    }
}

void func_80060B3C(void) {
    SVECTOR rel;
    SVECTOR unused;
    s32 range;
    s32 i;
    Actor *a;
    WorldObj *o;
    EffDraw *e;
    s32 k;
    s32 seen;
    s16 n;
    s32 x;

    if (D_801A4BF0 != 0) {
        range = 0xFFFF;
#ifdef AC_NATIVE
        if (!fdat203_unlock_draw_dist() && (((Area *)gRenderGlobal.area)->flags & 0x4000)) {
#else
        if (((Area *)gRenderGlobal.area)->flags & 0x4000) {
#endif
            range = (((Area *)gRenderGlobal.area)->unk34 & 0xFFF) << 4;
        }
        a = (Actor *)D_8019B550;
        for (i = 2; i != 0; i--) {
            if (a->rec != NULL) {
                k = a->unk10.pad;
                seen = 0;
                if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    if (func_8006137C(range, &a->unk8, a->motion.unk6, a->motion.unk8) != 0) {
                        func_8005D8B4(a->unk8.pad + 0x80, &a->unk8, &a->unk10, a->model, (ColorRampSrc *)&a->unk148, a->unk15C, k, 100, 120,
                                      a->motion.unk6, a->motion.unk8);
                        seen = 1;
                    }
                }
                n = a->unk30;
                if (n != -1 && (gRenderGlobal.visible[n >> 5] & (1 << (n & 0x1F)))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    rel.vy = a->unk2C;
                    rel.vx = a->unk8.vx;
                    rel.vz = a->unk8.vz;
                    if (func_8006137C(range, &rel, a->motion.unk6, (u32)a->motion.unk8 >> 2) != 0) {
                        func_8005D66C(seen, a->unk8.pad + 0x80, &rel, &a->unk10, (uptr)a->model, 100, 120);
                    }
                }
            }
            a++;
        }
        o = (WorldObj *)D_80194A70;
        for (i = 0x200; i != 0; i--) {
            s32 tmd;

            x = o->pos.pad;
            tmd = x;
            if (x == -1) {
                goto next;
            }
            if (!(o->flags & 0x8000)) {
                if (o->flags & 1) {
                    x = o->pos.vx;
                    if (gRenderGlobal.view.t[0] >= x + (o->box[0] << 8)
                        && x + (o->box[3] << 8) >= gRenderGlobal.view.t[0]
                        && gRenderGlobal.view.t[1] >= o->pos.vy + (o->box[1] << 8)
                        && o->pos.vy + (o->box[4] << 8) >= gRenderGlobal.view.t[1]
                        && gRenderGlobal.view.t[2] >= o->pos.vz + (o->box[2] << 8)
                        && o->pos.vz + (o->box[5] << 8) >= gRenderGlobal.view.t[2]) {
                        if (o->flags & 2) {
                            func_8005E370(o->pos.vy - gRenderGlobal.view.t[1], o->unk28, o->unk29);
                        } else if (o->flags & 8) {
                            func_8005DCF0(tmd + 0xA0, &o->pos, &gRenderGlobal.areas[D_801C4120[o->rot.pad].area]);
                        } else if (o->flags & 0x20) {
                            k = o->rot.pad;
                            goto draw;
                        } else {
                            func_8005DC1C(tmd + 0xA0, &o->rot, &gRenderGlobal.areas[D_801C4120[o->rot.pad].area]);
                        }
                    }
                } else {
                    k = o->rot.pad;
                    if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                        SetRotMatrix(&gRenderGlobal.view);
                        SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                        if (func_8006137C(range, &o->pos, 500, 500) != 0) {
                        draw:
                            func_8005CB8C(o->pos.pad + 0xA0, &o->pos, &o->rot, (ModelInst * __ptr32 *)&o->model, o->part, o->unk1A, 0, 0xFF, 0, D_80039C70,
                                          (ColorRampSrc *)D_8008A1C8, 0, k, o->dz + 100, o->dz + 120, 0, 0);
                        }
                    }
                }
            }
        next:
            o++;
        }
        func_800614C8(range);
        range <<= 1;
        e = (EffDraw *)D_801A60C4;
        for (i = 0x100; i != 0; i--) {
            if (e->pos.pad == 0) {
                k = e->area;
                if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    x = e->kind;
                    switch (x) {
                    case 0:
                        if (func_8006137C(range, &e->pos, 500, 500) != 0) {
                            func_8005CB8C(e->unkC0, &e->pos, (SVECTOR *)&e->unkB8, (ModelInst * __ptr32 *)e->unkDC, e->unkC2, e->unkC4, 0, 0xFF, 0, D_80039C70,
                                          (ColorRampSrc *)e->unkC8, e->unkC6, k, 100, 120, 0, 0);
                        }
                        break;
                    case 1:
                        if (!(func_8005C020(&e->pos) & func_8005C020((SVECTOR *)&e->unkB8))) {
                            func_8005F3B0(&e->pos, (SVECTOR *)&e->unkB8, &D_8008AA58[(u16)e->unkC4], (u32 *)&e->unkC0, (s16)e->unkC6);
                        }
                        break;
                    case 2:
                        if (func_8006137C(range, &e->pos, e->unkBA, e->unkBA) != 0) {
                            func_8005FA5C(&e->pos, &D_8008AA58[e->unkB8], &D_8008AA58[e->unkB8].rgb, e->unkBA, e->unkBC);
                        }
                        break;
                    case 3:
                        if (func_8006137C(range, &e->pos, e->unkCE, e->unkCE) != 0) {
                            func_80060020(&e->pos, (SVECTOR *)&e->unkC6, (FaceTex *)&e->unkB8, e->unkCE);
                        }
                        break;
                    case 4:
                        if (func_8006137C(range, &e->pos, 500, 500) != 0) {
                            func_8005D500(e->unkB8, (u16)e->unkBA, &e->pos, (SVECTOR *)&e->unkBC, (uptr)&e->unkC4, (uptr)e->unkCC, 100, 120);
                        }
                        break;
                    case 5:
                        if (func_8006137C(range, &e->pos, e->unkBA, e->unkBC) != 0) {
                            func_8005FCD8(&e->pos, &D_8008AA58[e->unkB8], e->unkBA, e->unkBC, e->unkBE);
                        }
                        break;
                    case 6:
                        if (func_8006137C(range, &e->pos, e->unkBE, e->unkBE) != 0) {
                            func_8005FA5C(&e->pos, &D_8008AA58[(u16)e->unkBC], (u32 *)&e->unkB8, e->unkBE, (s16)e->unkC0);
                        }
                        break;
                    }
                }
            }
            e++;
        }
    }
}

s32 func_80061338(s32 arg0, s32 arg1) {
    s32 flags;
#ifdef AC_NATIVE
    const s32 wide_m = fdat203_wide_margin();

    flags = 1;
    if (arg0 >= -0xA0 - wide_m) {
        flags = (arg0 >= 0xA0 + wide_m) * 2;
    }
#else
    flags = 1;
    if (arg0 >= -0xA0) {
        flags = (arg0 >= 0xA0) * 2;
    }
#endif
    if (arg1 < -0x78) {
        flags |= 4;
    } else if (arg1 >= 0x78) {
        flags |= 8;
    }
    return flags;
}

s32 func_8006137C(s32 far, SVECTOR *pos, s32 w, s32 h) {
    VECTOR *t = (VECTOR *)(Ac1_Scratchpad + 0x300);
    s32 k;
    s32 x;
    s32 y;
    s32 sw;
    s32 sh;
    s32 out;

    gte_ldv0(pos);
    gte_rtv0tr();
    gte_stlvnl(t);
    t->vz += w;
    if (t->vz > 0 && far >= t->vz) {
        k = 0x1400000 / t->vz;
        x = (t->vx * k) >> 16;
        y = (t->vy * k) >> 16;
        sw = (w * k) >> 16;
        sh = (h * k) >> 16;
        out = func_80061338(x - sw, y);
        out &= func_80061338(x + sw, y);
        out &= func_80061338(x - sw, y - sh);
        out &= func_80061338(x + sw, y - sh);
        return out == 0;
    }
    return 0;
}

void func_800614C8(s32 view) {
    SprEntry *e;
    SprFrame *f;
    Material *area;
    u8 *prim;
    s32 last;
    s32 otz;
    s32 id;
    SprScratch *sp = (SprScratch *)Ac1_Scratchpad;

    last = -1;
    sp->ot = gRenderGlobal.ot;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&gRenderGlobal.mats[8];
        d = (u32 *)&sp->local;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&gRenderGlobal.view;
        d = (u32 *)&sp->view;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->unit.vx = 0x1000;
    sp->unit.vy = sp->unit.vz = 0;
    sp->view.t[0] = gRenderGlobal.viewTrans.vx;
    sp->view.t[1] = gRenderGlobal.viewTrans.vy;
    sp->view.t[2] = gRenderGlobal.viewTrans.vz;
    sp->count = 256;
    sp->cam.vx = gRenderGlobal.view.t[0];
    sp->cam.vy = gRenderGlobal.view.t[1];
    sp->cam.vz = gRenderGlobal.view.t[2];
    e = gRenderGlobal.spr;
    do {
        if (e->type == -1) goto next;
        id = (s16)e->id;
        if (!(gRenderGlobal.visible[id >> 5] & (1 << (id & 0x1F)))) goto next;
        gte_SetRotMatrix(&sp->view);
        gte_SetTransMatrix(&sp->view);
        if (func_8006137C(view, (SVECTOR *)e, 500, 500) == 0) goto next;
        if (D_801C4120[(s16)e->id].area != last) {
            last = D_801C4120[(s16)e->id].area;
            area = &gRenderGlobal.areas[last];
            SetBackColor(area->back[0], area->back[1], area->back[2]);
            sp->fog = area->fog;
            if (sp->fog != 0) {
                u32 fg = sp->fog * 2;
                SetFogNearFar(fg >> 4, fg >> 2, 160);
            }
        }
        sp->rel.vx = e->x - sp->cam.vx;
        sp->rel.vy = e->y - sp->cam.vy;
        sp->rel.vz = e->z - sp->cam.vz;
        gte_ldv0(&sp->rel);
        gte_rtv0();
        gte_stlvnl(sp->local.t);
        gte_SetRotMatrix(&sp->local);
        gte_SetTransMatrix(&sp->local);
        prim = sp->prim;
        sp->prim += sizeof(POLY_FT4);
        f = D_80089980[e->type] + e->base + e->frame;
        gte_ldv3(&f->v[0], &f->v[1], &f->v[2]);
        gte_rtpt();
        *(u32 *)&FT4P->u0 = f->uv0;
        *(u32 *)&FT4P->u1 = f->uv1;
        gte_stsxy3(&FT4P->x0, &FT4P->x1, &FT4P->x2);
        gte_stszotz(&otz);
        if (otz != 0) {
            if (sp->fog == 0) {
                sp->dq = 0;
            } else {
                gte_stdp(&sp->dq);
            }
            gte_ldv0(&f->v[3]);
            gte_rtps();
            *(u16 *)&FT4P->u2 = f->uv2;
            *(u16 *)&FT4P->u3 = f->uv3;
            setlen(prim, 9);
            gte_stsxy(&FT4P->x3);
            gte_ldv0(&sp->unit);
            gte_ldrgb(&f->col);
            gte_lddp(sp->dq);
            gte_ncds();
            gte_strgb(&FT4P->r0);
            otz >>= 1;
            if (sp->rel.vy <= 0) {
                otz += 120;
            } else {
                otz += 100;
            }
#ifdef AC_NATIVE
            if (otz > 0x1FFE) {
                otz = 0x1FFE;
            }
#endif
            addPrim(sp->ot + otz, prim);
#ifdef AC_NATIVE
            if (!g_fdat203_subframe && e->period != 0 && gRenderGlobal.frame % e->period == 0) {
                if (++e->frame >= e->nframes) {
                    e->frame = 0;
                }
            }
#else
            if (e->period != 0 && gRenderGlobal.frame % e->period == 0) {
                if (++e->frame >= e->nframes) {
                    e->frame = 0;
                }
            }
#endif
        } else {
            sp->prim -= sizeof(POLY_FT4);
        }
    next:
        e++;
    } while (--sp->count);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

/* The HUD's frame: the screen's fade, the status mark and the radar, then what the player's current weapon row draws: the markers
   and their locks, every marker and the sight, or the blade's mark. */
void func_80061A44(void) {
    PlayerRow *r;
    Marker *m;
    s32 i;
    s32 k;
    Actor *u;

    if (*((u8 *)gRenderGlobal.visible + 0x43) != 0) {
#ifdef AC_NATIVE
        const s32 wide_m = fdat203_wide_margin();
        func_8005DFF8(-wide_m, 0, 0x140 + wide_m, 0xF0, (CVECTOR *)((u8 *)gRenderGlobal.visible + 0x40), 1,
                      *((u8 *)gRenderGlobal.visible + 0x43));
#else
        func_8005DFF8(0, 0, 0x140, 0xF0, (CVECTOR *)((u8 *)gRenderGlobal.visible + 0x40), 1,
                      *((u8 *)gRenderGlobal.visible + 0x43));
#endif
    }
    func_80051B84();
    if (D_801A3D94 == 0) {
        return;
    }
    func_80050D78();
    if (PLAYER->unk2D8 == 0 || ((Actor *)D_80039D18->unk394)->unk3C == 0x20) {
        return;
    }
    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    r = &PLAYER->rows[PLAYER->unk18];
    switch (r->unk0[0]) {
    case 0:
        if (!(r->unkA[2] & 4)) {
            func_800526C4(PLAYER->marks);
        }
        break;
    case 1:
        i = 8;
        m = PLAYER->marks;
        do {
            func_800529D0(m);
            m++;
        } while (--i != 0);
        func_80052BF4((s32 *)PLAYER->unk80);
        func_80052238(r, 0);
        return;
    case 2:
        u = (Actor *)D_80039D18->unk394;
        if (u->unk3C != 0x22) {
            k = PLAYER->unk27A;
            if (k != 1 && k != 3 && (k != 2 || u->unk3D == 0xC0)) {
                return;
            }
        }
        func_80052D18(PLAYER->marks);
        break;
    default:
        return;
    }
    func_80052238(r, PLAYER->marks);
}

void func_80061C54(s32 arg0, s32 arg1, s32 arg2) {
    CVECTOR *dst = (CVECTOR *)&D_8008C990[arg0 * 128] + arg1;
    CVECTOR *src = (CVECTOR *)&D_80089990[arg0 * 128] + arg1;

    do {
        *dst++ = *src++;
    } while (--arg2 != 0);
}

/* Scales n colours of row `row` from column col of the table at D_80089990 into D_8008C990's: each
   component times scale (>> 12) plus 0x40, at most 0xFF. */
void func_80061CA8(s32 row, s32 col, s32 n, s32 scale) {
    CVECTOR *d = (CVECTOR *)(D_8008C990 + row * 128) + col;
    CVECTOR *s = (CVECTOR *)(D_80089990 + row * 128) + col;
    s32 v;

    do {
        v = ((s->r * scale) >> 12) + 0x40;
        if (v >= 0x100) {
            v = 0xFF;
        }
        d->r = v;
        v = ((s->g * scale) >> 12) + 0x40;
        if (v >= 0x100) {
            v = 0xFF;
        }
        d->g = v;
        v = ((s->b * scale) >> 12) + 0x40;
        if (v >= 0x100) {
            v = 0xFF;
        }
        d->b = v;
        d++;
        s++;
    } while (--n != 0);
}

void func_80061D7C(void) {
    func_80061CA8(0, 1, 8, (rsin(D_801A3DA4 << 9) + 0x1400) >> 1);
}

/* The area's lamps: a's flags mark which of the four the current TMD (loaded for a->tmd) lists are lit;\n   each is turned by a's rotation, placed about a's position and added to the render global's list. */
void func_80061DBC(Area *a, s32 arg1) {
    AreaLamp *e;
    SVECTOR p;
    u8 unused[8]; /* retail's frame has 8 more bytes it never touches */
    s32 n;
    s32 bits;
    s32 turns;
    s32 i;

    if (!(a->flags & 0xF000000)) {
        return;
    }
    bits = a->flags >> 24;
    turns = a->unk16;
    n = a->tmd + 0x104;
    gRenderGlobal.tmd = (u8 *)D_8019D96C[n] + ((s32 *)D_8019D96C[n])[2];
    e = ((AreaLamp * __ptr32 *)gRenderGlobal.tmd)[9];
    bits &= 0xF;
    for (i = 4; i != 0; e++, i--) {
        if (bits & 1) {
            func_8001380C(&e->pos, &p, turns);
            p.vx = a->unk10 + (p.vx >> 2);
            p.vy = a->unk12 + (p.vy >> 2);
            p.vz = a->unk14 + (p.vz >> 2);
            func_80056550((s32)a, (Obj8008422C *)&p, e->kind & 0xFF, arg1, (e->kind & 0x8000) ? 0xFFFF : -2,
                          D_8008A190[((u8 *)&a->flags)[3] >> 4][e->col], e->pos.pad >> 2);
        }
        bits >>= 1;
    }
}

/* The area lamps of the camera's room and of each area it links to whose bit is set in the visibility\n   mask 0xE08 bytes below the room pointer (func_80062974). */
void func_80061F4C(void) {
    s32 *room = &D_801A4BF0;
    Area *a = *(Area * __ptr32 *)room;
    u16 *link;
    s32 n;
    s32 k;
    s32 x;

    if (a == NULL) {
        return;
    }
    func_80061DBC(a, a - (Area *)D_801C40F0);
    n = a->nlinks;
    link = a->links;
    while (--n != -1) {
        x = *link++;
        k = x & 0x1FF;
        if (((u32 *)((u8 *)&D_801A4BF0 - 0xE08))[k >> 5] & (1 << (x & 0x1F))) {
            func_80061DBC((Area *)D_801C40F0 + k, k);
        }
    }
}

#ifdef AC_NATIVE
static Ac1InterpState g_fdat203_interp;

static void fdat203_get_part(void *parts, int idx, Ac1InterpPartPtrs *out) {
    AnimPart *p = &((AnimPart *)parts)[idx];
    out->trans = p->trans;
    out->rot = p->rot;
    out->scale = p->scale;
    out->m = &p->m[0][0];
    out->world_m = &p->world.m[0][0];
    out->world_t = p->world.t;
    out->flags = &p->flags;
}

static void fdat203_compose_parts(void *parts, int nparts) {
    func_80054008((Elem80054008 *)parts, nparts);
}

static void fdat203_build_interp_desc(Ac1InterpDesc *d) {
    Actor *a;
    WorldObj *wo;
    EffDraw *ef;
    ModelInst *insts;
    s32 i;

    d->cam_count = 1;
    d->cams[0].pos = &gRenderGlobal.cam.pos.vx;
    d->cams[0].ang = &gRenderGlobal.cam.ang.vx;
    d->cams[0].sight_pitch = &PLAYER->unk220;

    d->actor_count = 2;
    a = (Actor *)D_8019B550;
    for (i = 0; i < 2; i++, a++) {
        d->actors[i].key = a->rec;
        d->actors[i].pos = &a->unk8.vx;
        d->actors[i].rot = &a->unk10.vx;
        d->actors[i].shadow_y = &a->unk2C;
        d->actors[i].tmd = a->unk8.pad;
    }

    d->inst_count = 2;
    d->get_part = fdat203_get_part;
    d->compose_fn = fdat203_compose_parts;
    insts = (ModelInst *)D_8019DF80;
    for (i = 0; i < 2; i++) {
        ModelInst *inst = &insts[i];
        d->insts[i].slot = inst->slot;
        d->insts[i].model = inst->model;
        d->insts[i].parts = inst->parts;
        if (inst->state != 0 && inst->info != NULL && inst->parts != NULL) {
            d->insts[i].valid = 1;
            d->insts[i].nparts = inst->info->nparts;
        } else {
            d->insts[i].valid = 0;
            d->insts[i].nparts = 0;
        }
    }

    d->wobj_count = 0x200;
    wo = (WorldObj *)D_80194A70;
    for (i = 0; i < 0x200; i++, wo++) {
        d->wobjs[i].active = (wo->pos.pad != -1 && !(wo->flags & 0x8000));
        d->wobjs[i].tmd = wo->pos.pad;
        d->wobjs[i].pos = &wo->pos.vx;
        d->wobjs[i].rot = &wo->rot.vx;
    }

    d->eff_count = 0x100;
    ef = (EffDraw *)D_801A60C4;
    for (i = 0; i < 0x100; i++, ef++) {
        d->effs[i].active = (ef->pos.pad == 0);
        d->effs[i].kind = ef->kind;
        d->effs[i].pos = &ef->pos.vx;
        d->effs[i].vec = NULL;
        d->effs[i].has_vec = 0;
        d->effs[i].vec_is_angle = 0;
        if (ef->kind == 0) {
            d->effs[i].vec = (int16_t *)&ef->unkB8;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 1;
        } else if (ef->kind == 1) {
            d->effs[i].vec = (int16_t *)&ef->unkB8;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 0;
        } else if (ef->kind == 4) {
            d->effs[i].vec = (int16_t *)&ef->unkBC;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 1;
        }
    }

    d->spr_count = 256;
    for (i = 0; i < 256; i++) {
        d->sprs[i].type = gRenderGlobal.spr[i].type;
        d->sprs[i].id = gRenderGlobal.spr[i].id;
        d->sprs[i].pos = &gRenderGlobal.spr[i].x;
    }

    d->mark_count = 8;
    for (i = 0; i < 8; i++) {
        d->marks[i].target = PLAYER->marks[i].target;
        d->marks[i].pos = &PLAYER->marks[i].pos.vx;
    }

    d->compass = &D_8008C840;
}

static void fdat203_draw_pass(void) {
    CamScratch *sp = (CamScratch *)(Ac1_Scratchpad + 0x200);
    VolLight *l;
    s32 n;

    func_80013F5C(&gRenderGlobal.cam.pos, &gRenderGlobal.cam.ang, &gRenderGlobal.mats[9], sp->unk10,
                  &gRenderGlobal.view);
    {
        s16 *s = &gRenderGlobal.mats[9].m[0][0];
        s16 *d = &gRenderGlobal.mats[8].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.viewQ.m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.mats[0].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 3;
        } while (--i);
    }
    func_800135E8((void *)&gRenderGlobal.mats[0], (void *)&gRenderGlobal.mats[1], 1);
    func_800135E8((void *)&gRenderGlobal.mats[1], (void *)&gRenderGlobal.mats[2], 1);
    func_800135E8((void *)&gRenderGlobal.mats[2], (void *)&gRenderGlobal.mats[3], 1);
    gRenderGlobal.mats[4] = gRenderGlobal.view;
    func_800135E8((void *)&gRenderGlobal.mats[4], (void *)&gRenderGlobal.mats[5], 1);
    func_800135E8((void *)&gRenderGlobal.mats[5], (void *)&gRenderGlobal.mats[6], 1);
    func_800135E8((void *)&gRenderGlobal.mats[6], (void *)&gRenderGlobal.mats[7], 1);
    func_80061D7C();
    sp->p.vx = gRenderGlobal.view.t[0] = gRenderGlobal.cam.pos.vx;
    sp->p.vy = gRenderGlobal.view.t[1] = gRenderGlobal.cam.pos.vy;
    sp->p.vz = gRenderGlobal.view.t[2] = gRenderGlobal.cam.pos.vz;
    sp->n.vx = -sp->p.vx;
    sp->n.vy = -sp->p.vy;
    sp->n.vz = -sp->p.vz;
    ApplyMatrix(&gRenderGlobal.view, &sp->n, &gRenderGlobal.viewTrans);
    gRenderGlobal.area = func_8006D820(gRenderGlobal.area, &sp->p);
    func_80061F4C();
    SetTransMatrix(&D_800315B4);
    l = gRenderGlobal.vlight;
    n = gRenderGlobal.nvlight;
    while (--n != -1) {
        sp->n.vx = l->x - sp->p.vx;
        sp->n.vy = l->y - sp->p.vy;
        sp->n.vz = l->z - sp->p.vz;
        gte_ldv0(&sp->n);
        gte_rtv0tr();
        gte_stsv(&l->cpos);
        l->min.vx = l->cpos.vx - l->radius;
        l->max.vx = l->cpos.vx + l->radius;
        l->min.vy = l->cpos.vy - l->radius;
        l->max.vy = l->cpos.vy + l->radius;
        l->min.vz = l->cpos.vz - l->radius;
        l->max.vz = l->cpos.vz + l->radius;
        l++;
    }
    func_80015538(gRenderGlobal.unkFrame, 0, 0x10);
    func_80015538(gRenderGlobal.visible, 0, 0x10);
    func_80056B58();
    func_80061A44();
    func_8005C82C();
    func_80060B3C();
    if (!g_fdat203_subframe) {
        func_800567D0();
    }
    func_80056BEC();
}

void func_80062020(CamPose *cam) {
    AnimObj *o;
    s32 i;

    if (!Host_InterpIsEnabled() || cam == NULL) {
        Ac1Interp_Reset(&g_fdat203_interp);
        g_fdat203_compass_preupdated = 0;
        g_fdat203_subframe = 0;
        g_fdat203_flush_sfx = 1;
        g_fdat203_end_tick = 1;
        g_fdat203_vsync_mode = 0;
        if (cam != NULL) {
            gRenderGlobal.cam = *cam;
        }
        func_80055268();
        o = (AnimObj *)D_8019B550;
        for (i = 2; i != 0; i--, o++) {
            if (o->active) {
                func_8005414C(&o->inst, o->model + 0x80, o->anim, o->time, o->blendStep, o->ovl, o->ovlTime,
                              &o->aim);
            }
        }
        fdat203_draw_pass();
        func_80055360();
        gRenderGlobal.frame++;
        return;
    }

    {
        Ac1InterpDesc desc;
        s32 base_nvlight;
        VolLight *base_vlnext;

        gRenderGlobal.cam = *cam;
        func_80055268();
        o = (AnimObj *)D_8019B550;
        for (i = 2; i != 0; i--, o++) {
            if (o->active) {
                func_8005414C(&o->inst, o->model + 0x80, o->anim, o->time, o->blendStep, o->ovl, o->ovlTime,
                              &o->aim);
            }
        }

        base_nvlight = gRenderGlobal.nvlight;
        base_vlnext = gRenderGlobal.vlnext;

        if (D_80039D18 != NULL && D_80039D18->unk394 != NULL) {
            if (((MissionState *)&D_8019B480)->time >= 0x1F) {
                D_8008C840 = func_800132CC(D_8008C840, ((Actor *)D_80039D18->unk394)->unk10.vy, 0x20);
            } else {
                D_8008C840 = ((Actor *)D_80039D18->unk394)->unk10.vy;
            }
            g_fdat203_compass_preupdated = 1;
        } else {
            g_fdat203_compass_preupdated = 0;
        }

        fdat203_build_interp_desc(&desc);
        Ac1Interp_Capture(&g_fdat203_interp, &desc, (uint32_t)gRenderGlobal.frame);

        if (!g_fdat203_interp.can_interp) {
            g_fdat203_subframe = 0;
            g_fdat203_flush_sfx = 1;
            g_fdat203_end_tick = 1;
            g_fdat203_vsync_mode = 0;
            fdat203_draw_pass();
        } else {
            int fps_mode = Host_InterpMode();
            int num = 0, den = 1, first = 1;
            Host_SubframeBegin(fps_mode);
            while (Host_SubframeNext(&num, &den)) {
                Ac1Interp_Apply(&g_fdat203_interp, &desc, num, den);
                gRenderGlobal.nvlight = base_nvlight;
                gRenderGlobal.vlnext = base_vlnext;
                g_fdat203_subframe = first ? 0 : 1;
                g_fdat203_flush_sfx = first;
                g_fdat203_end_tick = 0;
                g_fdat203_vsync_mode = -1;
                fdat203_draw_pass();
                first = 0;
            }
            Host_SubframeFinish();

            Ac1Interp_Restore(&g_fdat203_interp, &desc);
            if (first) {
                func_8004DF14();
                func_800567D0();
            }
            func_8004D6E4();
            func_80056C84();

            g_fdat203_vsync_mode = 0;
            g_fdat203_flush_sfx = 1;
            g_fdat203_end_tick = 1;
            g_fdat203_subframe = 0;
        }

        g_fdat203_compass_preupdated = 0;
        func_80055360();
        Ac1Interp_Commit(&g_fdat203_interp, (uint32_t)gRenderGlobal.frame);
        gRenderGlobal.frame++;
    }
}

static void fdat203_reset_interp(void) {
    Ac1Interp_Reset(&g_fdat203_interp);
}

static void fdat203_resim_render_bookkeeping(CamPose *cam, int commit_interp) {
    AnimObj *o;
    s32 i;

    if (cam != NULL) {
        gRenderGlobal.cam = *cam;
    }
    func_80055268();
    o = (AnimObj *)D_8019B550;
    for (i = 2; i != 0; i--, o++) {
        if (o->active) {
            func_8005414C(&o->inst, o->model + 0x80, o->anim, o->time, o->blendStep, o->ovl, o->ovlTime,
                          &o->aim);
        }
    }
    if (D_80039D18 != NULL && D_80039D18->unk394 != NULL) {
        if (((MissionState *)&D_8019B480)->time >= 0x1F) {
            D_8008C840 = func_800132CC(D_8008C840, ((Actor *)D_80039D18->unk394)->unk10.vy, 0x20);
        } else {
            D_8008C840 = ((Actor *)D_80039D18->unk394)->unk10.vy;
        }
    }
    if (commit_interp && Host_InterpIsEnabled() && cam != NULL) {
        Ac1InterpDesc desc;
        fdat203_build_interp_desc(&desc);
        Ac1Interp_Capture(&g_fdat203_interp, &desc, (uint32_t)gRenderGlobal.frame);
        Ac1Interp_Commit(&g_fdat203_interp, (uint32_t)gRenderGlobal.frame);
    }
    func_80055360();
    func_80056C84();
    gRenderGlobal.frame++;
}
#else
void func_80062020(CamPose *cam) {
    CamScratch *sp = (CamScratch *)(Ac1_Scratchpad + 0x200);
    VolLight *l;
    s32 n;

    if (cam != NULL) {
        gRenderGlobal.cam = *cam;
    }
    func_80013F5C(&gRenderGlobal.cam.pos, &gRenderGlobal.cam.ang, &gRenderGlobal.mats[9], sp->unk10,
                  &gRenderGlobal.view);
    {
        s16 *s = &gRenderGlobal.mats[9].m[0][0];
        s16 *d = &gRenderGlobal.mats[8].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.viewQ.m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.mats[0].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 3;
        } while (--i);
    }
    func_800135E8((void *)&gRenderGlobal.mats[0], (void *)&gRenderGlobal.mats[1], 1);
    func_800135E8((void *)&gRenderGlobal.mats[1], (void *)&gRenderGlobal.mats[2], 1);
    func_800135E8((void *)&gRenderGlobal.mats[2], (void *)&gRenderGlobal.mats[3], 1);
    gRenderGlobal.mats[4] = gRenderGlobal.view;
    func_800135E8((void *)&gRenderGlobal.mats[4], (void *)&gRenderGlobal.mats[5], 1);
    func_800135E8((void *)&gRenderGlobal.mats[5], (void *)&gRenderGlobal.mats[6], 1);
    func_800135E8((void *)&gRenderGlobal.mats[6], (void *)&gRenderGlobal.mats[7], 1);
    func_80061D7C();
    sp->p.vx = gRenderGlobal.view.t[0] = gRenderGlobal.cam.pos.vx;
    sp->p.vy = gRenderGlobal.view.t[1] = gRenderGlobal.cam.pos.vy;
    sp->p.vz = gRenderGlobal.view.t[2] = gRenderGlobal.cam.pos.vz;
    sp->n.vx = -sp->p.vx;
    sp->n.vy = -sp->p.vy;
    sp->n.vz = -sp->p.vz;
    ApplyMatrix(&gRenderGlobal.view, &sp->n, &gRenderGlobal.viewTrans);
    gRenderGlobal.area = func_8006D820(gRenderGlobal.area, &sp->p);
    func_80061F4C();
    SetTransMatrix(&D_800315B4);
    l = gRenderGlobal.vlight;
    n = gRenderGlobal.nvlight;
    while (--n != -1) {
        sp->n.vx = l->x - sp->p.vx;
        sp->n.vy = l->y - sp->p.vy;
        sp->n.vz = l->z - sp->p.vz;
        gte_ldv0(&sp->n);
        gte_rtv0tr();
        gte_stsv(&l->cpos);
        l->min.vx = l->cpos.vx - l->radius;
        l->max.vx = l->cpos.vx + l->radius;
        l->min.vy = l->cpos.vy - l->radius;
        l->max.vy = l->cpos.vy + l->radius;
        l->min.vz = l->cpos.vz - l->radius;
        l->max.vz = l->cpos.vz + l->radius;
        l++;
    }
    func_80015538(gRenderGlobal.unkFrame, 0, 0x10);
    func_80015538(gRenderGlobal.visible, 0, 0x10);
    func_80056B58();
    func_80055268();
    {
        AnimObj *o = (AnimObj *)D_8019B550;
        s32 i = 2;

        do {
            if (o->active) {
                func_8005414C(&o->inst, o->model + 0x80, o->anim, o->time, o->blendStep, o->ovl, o->ovlTime,
                              &o->aim);
            }
            o++;
        } while (--i);
    }
    func_80061A44();
    func_8005C82C();
    func_80060B3C();
    func_800567D0();
    func_80056BEC();
    func_80055360();
    gRenderGlobal.frame++;
}
#endif

void func_8006249C(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        gte_stsxy(&p->sxy);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_800624E8(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006250C(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006252C(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_8006249C(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_8008C990 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_800624E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006250C((SVECTOR *)(sp->normal + t->n), &sp->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = t->uv0;
            *(u32 *)&FT3P->u1 = t->uv1;
            *(u16 *)&FT3P->u2 = t->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            FT3P->code = (sp->hdr.b.mode & 2) | 0x24;
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_800624E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006250C((SVECTOR *)(sp->normal + q->n), &sp->col);
        ft4:
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            FT4P->code = (sp->hdr.b.mode & 2) | 0x2C;
            break;
        }
        case 0x25: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_800624E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_800624E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            v3 = (ProjVtx *)(vbase + q->v[3]);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = q->uv0;
            *(u32 *)&GT4P->u1 = q->uv1;
            *(u16 *)&GT4P->u2 = q->uv2;
            *(u16 *)&GT4P->u3 = q->uv3;
            gte_strgb(&GT4P->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            func_8006250C((SVECTOR *)(sp->normal + q->n), &sp->col);
            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto ft4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80062E78(DrawPart *p) {
    Material *cur;
    void *e;
    TmdObj *obj;

    cur = NULL;
    for (; p->mtx != -1; p++) {
        if (cur != p->mat) {
            cur = p->mat;
            SetColorMatrix((MATRIX *)cur->color);
            SetBackColor(cur->back[0], cur->back[1], cur->back[2]);
            {
                u32 f = cur->fog * 2;
                SetFogNearFar(f >> 5, f >> 3, 160);
            }
        }
        gte_SetLightMatrix(&cur->light[p->mtx]);
        gte_SetRotMatrix(&gRenderGlobal.mats[p->mtx]);
        gte_SetTransMatrix((MATRIX *)((u8 *)p - 0x14));
#ifdef AC_NATIVE
        {
            Area *ta = (Area *)p->model;
            VECTOR trel = { (ta->unk10 - gRenderGlobal.view.t[0]) << 2,
                            (ta->unk12 - gRenderGlobal.view.t[1]) << 2,
                            (ta->unk14 - gRenderGlobal.view.t[2]) << 2 };
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + p->mtx], &trel, 0.125);
        }
#endif
        e = gRenderGlobal.modelTable[p->model->unk1E];
        obj = (TmdObj *)((u8 *)e + ((s32 *)e)[2] + p->objOfs);
        if (cur->fog == 0) {
            func_8006252C(obj, p->model->unk30 >> 28, 120);
        } else {
            func_80063088(obj, p->model->unk30 >> 28, 120);
        }
#ifdef AC_NATIVE
        Gte_ClearPreciseTransform();
#endif
    }
}

void func_80063034(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        gte_stsxy(&p->sxy);
        gte_stdp(&p->p);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_80063088(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80063034(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_8008C990 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80063AEC((SVECTOR *)(sp->normal + t->n), &sp->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&sp->lit);
            gte_ldrgb(&sp->lit);
            func_80063B0C(v0->p);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_80063B0C(v1->p);
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            gte_strgb(&GT3P->r1);
            func_80063B0C(v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80063AEC((SVECTOR *)(sp->normal + q->n), &sp->col);
        ft4:
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            gte_strgb(&sp->lit);
            gte_ldrgb(&sp->lit);
            func_80063B0C(v0->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r0);
            func_80063B0C(v1->p);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r1);
            func_80063B0C(v2->p);
            setlen(prim, 12);
            gte_strgb(&GT4P->r2);
            func_80063B0C(v3->p);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x25: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            v3 = (ProjVtx *)(vbase + q->v[3]);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = q->uv0;
            *(u32 *)&GT4P->u1 = q->uv1;
            *(u16 *)&GT4P->u2 = q->uv2;
            *(u16 *)&GT4P->u3 = q->uv3;
            gte_strgb(&GT4P->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            func_80063AEC((SVECTOR *)(sp->normal + q->n), &sp->col);
            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto ft4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80063A88(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80063AAC(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80063AC8(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_80063AEC(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80063B0C(long p) {
    gte_lddp(p);
    gte_dpcs();
}

void func_80063B24(u16 idx, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    s32 otz;
    RenderScratchB *sp = (RenderScratchB *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    if (gRenderGlobal.depthCue == 0) {
        func_80064088(sp->obj->vert, sp->obj->nvert);
    } else {
        func_80063034(sp->obj->vert, sp->obj->nvert);
    }
    sp->normal = sp->obj->normal;
    sp->vert = gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80063A88((SVECTOR *)(sp->normal + t->n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_80063AAC(&v1->col, v1->p);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_80063AAC(&v2->col, v2->p);
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80063AC8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80063A88((SVECTOR *)(sp->normal + q->n), &v0->col, v0->p);
        gt4:
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80063AAC(&v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80063AAC(&v2->col, v2->p);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_80063AAC(&v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            func_80063A88((SVECTOR *)(sp->normal + q->n), &v0->col, v0->p);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto gt4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80064088(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        p->p = 0;
        gte_stsxy(&p->sxy);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_800640DC(u16 arg0, s32 arg1, s32 arg2, u16 arg3, s32 arg4) {
    func_80064D58(arg2);
    if (arg3 == 0) {
        func_80064268(arg0, arg1, arg4);
        return;
    }
    func_800655BC(arg0, arg1, arg3, arg4);
}

void func_80064158(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjVtx *q;

    do {
        if (gRenderGlobal.depthCue != 0) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
        } else {
            q = p;
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            q->p = 0;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
        }
        do {
            p++;
        } while (0);
    } while (--n);
}

void func_80064204(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_80064228(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8006424C(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80064268(u16 arg0, s32 arg1, s32 arg2) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchL *sp = (RenderScratchL *)Ac1_Scratchpad;

    sp->near = 0;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + arg1;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (arg0 * 32 + 0xC) - arg0 * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_8006676C();
    gte_ldrgb(&sp->acc);
    if (arg2 != 0) {
        func_80064158(sp->obj->nvert + sp->obj->nextra);
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        func_80064158(sp->obj->nvert);
        sp->nprim = sp->obj->nprim;
    }
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    if (arg2 != 0) {
        sp->nprim += sp->obj->unkE & 0x1FF;
    }
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80064204(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80064204(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80064204(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80064204(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            gte_lddp(v0->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80064D58(u32 arg0) {
    LightScratch *sc = (LightScratch *)Ac1_Scratchpad;
    PointLight *sl = sc->light;
    VolLight *l = gRenderGlobal.vlight;
    s32 i = gRenderGlobal.nvlight;

    sc->nlights = 0;
    while (--i != -1) {
        if (arg0 & 1) {
            sl->x = l->cpos.vx << D_80194734;
            sl->y = l->cpos.vy << D_80194734;
            sl->z = l->cpos.vz << D_80194734;
            sl->min.vx = l->min.vx << D_80194734;
            sl->max.vx = l->max.vx << D_80194734;
            sl->min.vy = l->min.vy << D_80194734;
            sl->max.vy = l->max.vy << D_80194734;
            sl->min.vz = l->min.vz << D_80194734;
            sl->max.vz = l->max.vz << D_80194734;
            *(u32 *)&sl->col = *(u32 *)&l->col;
            sl->radius = l->radius << D_80194734;
            sl++;
            if (++sc->nlights >= 4) {
                return;
            }
        }
        arg0 >>= 1;
        l++;
    }
}

void func_80064E8C(ModelInst *model, ModelInfo *info, s32 otOfs, s32 lights, u16 mask, s32 extra,
                   s32 base) {
    ModelScratchL *sp = (ModelScratchL *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 idx;

    p = model->parts;
    n = info->nparts;
    func_80064D58(lights);
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800AD190;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->S.t[0] = D_800AD190.t[0];
    sp->S.t[1] = D_800AD190.t[1];
    sp->S.t[2] = D_800AD190.t[2];
    for (n--; n != -1; p++, n--) {
        if (p->obj >= 0) {
            gte_SetRotMatrix(&sp->S);
            gte_SetTransMatrix(&sp->S);
            gte_ldlv0(p->world.t);
            gte_rtv0tr();
            gte_stlvnl(&sp->t);
            gte_ldclmv(&p->world.m[0][0]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][0]);
            gte_ldclmv(&p->world.m[0][1]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][1]);
            gte_ldclmv(&p->world.m[0][2]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][2]);
            gte_SetRotMatrix(&sp->R);
            gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
            idx = p->obj + base;
            gRenderGlobal.vtxSrc = ((TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4))->vert;
            if (mask == 0) {
                func_80064268(idx, otOfs, (1 << p->obj) & extra);
            } else {
                func_800655BC(idx, otOfs, mask, (1 << p->obj) & extra);
            }
        }
    }
}

void func_80065198(ColorObj *o, u16 mask, s32 extra) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    s32 n = o->mesh->nvert;
    CVECTOR *ramp;
    CVECTOR *e;
    s32 shift;
    s32 f;
    s32 k;
    s32 nib;
    s32 r;
    s32 g;
    s32 b;

    if (mask == 0xF) {
        ramp = D_8008C890;
        shift = 0;
    single:
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                e = &ramp[f >> shift];
                r = o->colL.r + e->r;
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                g = o->colL.g + e->g;
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                b = o->colL.b + e->b;
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->colL;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else if (mask == 0xF0) {
        ramp = D_8008C8D0;
        shift = 4;
        goto single;
    } else if (mask == 0xF00) {
        ramp = D_8008C910;
        shift = 8;
        goto single;
    } else if (mask == 0xF000) {
        ramp = D_8008C950;
        shift = 12;
        goto single;
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                ramp = D_8008C890;
                r = o->colL.r;
                g = o->colL.g;
                b = o->colL.b;
                for (k = 4; k != 0; k--) {
                    nib = f & 0xF;
                    f >>= 4;
                    if (nib != 0) {
                        e = &ramp[nib];
                        r += e->r;
                        g += e->g;
                        b += e->b;
                    }
                    ramp += 0x10;
                }
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->colL;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
    if (gRenderGlobal.depthCue == 0) {
        p = gRenderGlobal.vtx;
        n = o->mesh->nvert;
        do {
            p->p = 0;
            p++;
        } while (--n);
    }
    if (extra != 0) {
        n = o->mesh->nextra;
        while (--n != -1) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        }
    }
}

void func_800654E8(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006550C(SVECTOR *v, CVECTOR *rgb, long p) {
    gte_ldsv(v);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_dpcl();
}

void func_80065540(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80065564(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, CVECTOR *rgb, long p) {
    gte_ldv3(v0, v1, v2);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncdt();
}

void func_8006559C(SVECTOR *v) {
    gte_stsv(v);
}

void func_800655BC(u16 arg0, s32 arg1, u16 arg2, s32 arg3) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchL *sp = (RenderScratchL *)Ac1_Scratchpad;

    sp->near = 0;
    sp->shift3 = D_80194734 + 15;
    sp->shift4 = D_80194734 + 3;
    sp->ot = gRenderGlobal.ot + arg1;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (arg0 * 32 + 0xC) - arg0 * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_8006676C();
    func_80065198((ColorObj *)sp, arg2, arg3);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    if (arg3 != 0) {
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        sp->nprim = sp->obj->nprim;
    }
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x25: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            func_8006559C(&sp->lit2);
            func_8006550C(&sp->lit2, &v0->col, v0->p);
            gte_strgb(&GT3P->r0);
            func_8006550C(&sp->lit2, &v1->col, v1->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            gte_strgb(&GT3P->r1);
            func_8006550C(&sp->lit2, &v2->col, v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            func_8006559C(&sp->lit2);
            func_8006550C(&sp->lit2, &v0->col, v0->p);
            gte_strgb(&GT4P->r0);
            func_8006550C(&sp->lit2, &v1->col, v1->p);
            gte_strgb(&GT4P->r1);
            func_8006550C(&sp->lit2, &v2->col, v2->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            gte_strgb(&GT4P->r2);
            func_8006550C(&sp->lit2, &v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x35: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065540((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_80065540((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            /* retail stores corner 1's colour into r0 as well */
            gte_strgb(&GT3P->r0);
            gte_strgb(&GT3P->r1);
            func_80065540((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x3D: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065540((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80065540((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80065540((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            gte_strgb(&GT4P->r2);
            func_80065540((SVECTOR *)(sp->normal + k->nv[3].n), &v3->col, v3->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065540((SVECTOR *)(sp->normal + k->n), &sp->acc, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065540((SVECTOR *)(sp->normal + k->n), &sp->acc, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065564((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->acc, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800654E8(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80065564((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->acc, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            func_80065540((SVECTOR *)(sp->normal + k->nv[3].n), &sp->acc, v0->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80066744(SVECTOR *v0, VECTOR *v1) {
    gte_ldv0(v0);
    gte_rtv0tr();
    gte_stlvnl(v1);
}

void func_8006676C(void) {
    PointLight *l;
    s32 n;
    s32 sum;
    s32 lzc;
    s32 shift;
    s32 idx;
    LightScratch *sp = (LightScratch *)Ac1_Scratchpad;

    func_80066744(sp->obj->pos, &sp->pos);
    *(u32 *)&sp->acc = 0x404040;
    n = sp->nlights;
    l = sp->light;
    do {
        sp->d.vx = sp->pos.vx - l->x;
        sp->d.vy = sp->pos.vy - l->y;
        sp->d.vz = sp->pos.vz - l->z;
        gte_ldlvl(&sp->d);
        gte_sqr0();
        gte_stlvnl(&sp->sq);
        sum = sp->sq.vx + sp->sq.vy + sp->sq.vz;
        gte_ldlzc(sum);
        gte_nop();
        gte_stlzc(&lzc);
        lzc &= ~1;
        idx = lzc - 24;
        shift = (31 - lzc) >> 1;
        if (idx <= 0) {
            idx = sum >> (24 - lzc);
        } else {
            idx = sum << idx;
        }
        sum = D_80031564[idx] << shift;
        sum = sum / l->radius;
        if (sum > 0x1000) {
            sum = 0x1000;
        }
        gte_lddp(0x1000 - sum);
        gte_ldcv(&l->col);
        gte_gpf12();
        gte_lddp(sum);
        gte_ldcv(&sp->acc);
        gte_gpl12();
        gte_stcv(&sp->acc);
        l++;
    } while (--n);
}

s32 func_80066950(VolObj *obj, s32 n) {
    SVECTOR lo;
    SVECTOR hi;
    s32 lzc;
    SVECTOR *v;
    ProjVtx *p;
    s32 i;
    s32 sum;
    s32 shift;
    s32 idx;
    VolScratch *sp = (VolScratch *)Ac1_Scratchpad;

    sp->hit = 0;
    sp->count = gRenderGlobal.nvlight;
    if (sp->count != 0) {
        sp->l = gRenderGlobal.vlight;
        sp->box = obj->box;
        do {
            if ((sp->l->flags & 1) && sp->l->owner != obj && sp->l->unkA == 0 &&
                sp->box.min.vx < sp->l->x + sp->l->radius && sp->box.max.vx > sp->l->x - sp->l->radius &&
                sp->box.min.vy < sp->l->y + sp->l->radius && sp->box.max.vy > sp->l->y - sp->l->radius &&
                sp->box.min.vz < sp->l->z + sp->l->radius && sp->box.max.vz > sp->l->z - sp->l->radius) {
                if (sp->hit == 0) {
                    sp->coltab = D_8008C990 + (obj->flags >> 28) * 128;
                    sp->pos = obj->pos;
                    p = gRenderGlobal.vtx;
                    v = gRenderGlobal.vtxSrc;
                    i = n;
                    do {
                        *(u32 *)&p->col = *(u32 *)(sp->coltab + v->pad);
                        if (v->pad != 0) {
                            p->col.cd = 1;
                        }
                        p++;
                        v++;
                    } while (--i);
                    func_80013AFC(sp->pos.pad << 10, &sp->m);
                    SetRotMatrix(&sp->m);
                    sp->m.t[0] = sp->m.t[1] = sp->m.t[2] = 0;
                    SetTransMatrix(&sp->m);
                }
                sp->rel.vx = (sp->l->x - sp->pos.vx) << 2;
                sp->rel.vy = (sp->l->y - sp->pos.vy) << 2;
                sp->rel.vz = (sp->l->z - sp->pos.vz) << 2;
                gte_ldv0(&sp->rel);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                lo.vx = sp->t.vx - (sp->l->radius << 2);
                hi.vx = sp->t.vx + (sp->l->radius << 2);
                lo.vy = sp->t.vy - (sp->l->radius << 2);
                hi.vy = sp->t.vy + (sp->l->radius << 2);
                lo.vz = sp->t.vz - (sp->l->radius << 2);
                hi.vz = sp->t.vz + (sp->l->radius << 2);
                sp->vtx = gRenderGlobal.vtx;
                v = gRenderGlobal.vtxSrc;
                sp->n = n;
                do {
                    if (v->vx > lo.vx && v->vx < hi.vx && v->vy > lo.vy && v->vy < hi.vy &&
                        v->vz > lo.vz && v->vz < hi.vz) {
                        sp->d.vx = v->vx - sp->t.vx;
                        sp->d.vy = v->vy - sp->t.vy;
                        sp->d.vz = v->vz - sp->t.vz;
                        gte_ldlvl(&sp->d);
                        gte_sqr0();
                        gte_stlvnl(&sp->sq);
                        sum = sp->sq.vx + sp->sq.vy + sp->sq.vz;
                        gte_ldlzc(sum);
                        gte_nop();
                        gte_stlzc(&lzc);
                        lzc &= ~1;
                        idx = lzc - 24;
                        shift = (31 - lzc) >> 1;
                        if (idx <= 0) {
                            idx = sum >> (24 - lzc);
                        } else {
                            idx = sum << idx;
                        }
                        sum = D_80031564[idx] << shift;
                        sum = (sum >> 2) / sp->l->radius;
                        if (sum > 0x1000) {
                            sum = 0x1000;
                        }
                        gte_lddp(0x1000 - sum);
                        gte_ldcv(&sp->l->col);
                        gte_gpf12();
                        gte_lddp(sum);
                        gte_ldcv(&sp->vtx->col);
                        gte_gpl12();
                        gte_stcv(&sp->vtx->col);
                        sp->vtx->col.cd = 1;
                    }
                    v++;
                    sp->vtx++;
                } while (--sp->n);
                sp->hit = 1;
            }
            sp->l++;
        } while (--sp->count);
    }
    return sp->hit;
}

s32 func_80066F54(SVECTOR *p, s32 rxz, s32 ry) {
    u8 unused[1]; /* retail keeps an 8-byte frame it never touches */
    s32 n = gRenderGlobal.nvlight;
    s32 bits = 0;
    VolLight *l = &gRenderGlobal.vlight[n];
    s32 i = n;

    while (--i != -1) {
        l--;
        bits <<= 1;
        if (l->unkA == 0 && p->vx - rxz <= l->x + l->radius && p->vx + rxz >= l->x - l->radius &&
            p->vy - ry <= l->y + l->radius && p->vy >= l->y - l->radius &&
            p->vz - rxz <= l->z + l->radius && p->vz + rxz >= l->z - l->radius) {
            bits |= 1;
        }
    }
    return bits;
}

void func_8006704C(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

void func_80067080(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjScratch *sc = (ProjScratch *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat203_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_8006704C(v, &sc->s.sxy, &sc->p, &sc->otz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    if (--n != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
#ifdef AC_NATIVE
            ac1_pgxp_capture_last(&next_pv);
            AC1_PGXP_PUT(p, cur_pv);
            cur_pv = next_pv;
#endif
            do {
                p->sz = sc->otz;
                if (sc->otz < 1000) {
                    if (sc->otz < 80) {
                        p->zcls = 2;
                        if (sc->otz == 0) {
                            p->clip = 0x1F;
                            break;
                        }
                    } else {
                        p->zcls = 1;
                    }
                } else {
                    p->zcls = 0;
                }
                p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
                if ((s16)sc->s.h.x < -wide_m) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320 + wide_m) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#else
                if ((s16)sc->s.h.x < 0) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#endif
                if ((s16)sc->s.h.y < 0) {
                    p->clip |= 4;
                } else if ((s16)sc->s.h.y > 240) {
                    p->clip |= 8;
                }
            } while (0);
            v++;
            p++;
            gte_stsxy(&sc->s.sxy);
            gte_stszotz(&sc->otz);
        } while (--n);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    do {
        p->sz = sc->otz;
        if (sc->otz < 1000) {
            if (sc->otz < 80) {
                p->zcls = 2;
                if (sc->otz == 0) {
                    p->clip = 0x1F;
                    break;
                }
            } else {
                p->zcls = 1;
            }
        } else {
            p->zcls = 0;
        }
        p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
        if ((s16)sc->s.h.x < -wide_m) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if ((s16)sc->s.h.x < 0) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if ((s16)sc->s.h.y >= 0) {
            if ((s16)sc->s.h.y > 240) {
                p->clip |= 8;
            }
        } else {
            p->clip |= 4;
        }
    } while (0);
}

s32 func_800672F4(s32 sxy0, s32 sxy1, s32 sxy2) {
    s32 opz;

    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(&opz);
    return opz;
}

void func_80067324(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80067344(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

/*
 * The subdividing coloured-vertex renderer: func_80068D18 for meshes whose vertices may carry a
 * colour (ProjVtx.col.cd set). A face is drawn flat-lit, or Gouraud from its corners' colours when
 * any has one; near faces queue for the FT / GT subdividers the same way.
 */
#ifdef AC_PIE
static DivEntry *ac_div_qbuf(DivEntry **slot) {
    if (!*slot) {
        *slot = (DivEntry *)Ps1_LowAlloc(4 * 0x100 * sizeof(DivEntry), 16);
    }
    return *slot;
}
#endif

void func_8006735C(u16 idx) {
#if defined(AC_PIE)
    static DivEntry *qbuf;
    DivEntry *q0 = ac_div_qbuf(&qbuf);
    DivEntry *q1 = q0 + 0x100;
    DivEntry *q2 = q0 + 0x200;
    DivEntry *q3 = q0 + 0x300;
#elif defined(AC_NATIVE)
    static DivEntry q0[0x100];
    static DivEntry q1[0x100];
    static DivEntry q2[0x100];
    static DivEntry q3[0x100];
#else
    DivEntry q0[0x100];
    DivEntry q1[0x100];
    DivEntry q2[0x100];
    DivEntry q3[0x100];
#endif
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    u8 *vbase;
    u32 z;
    s32 n;
    s32 otz;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->r2 = sp->g2 = sp->b2 = 0x40;
    sp->q[0] = q0;
    sp->q[1] = q1;
    sp->q[2] = q2;
    sp->q[3] = q3;
    sp->shift = D_80194730 + 15;
    sp->shift4 = D_80194730 + 3;
    sp->otbase = gRenderGlobal.ot + 120;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80067080(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vsrc = (u8 *)gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24:
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto near3;
        ft3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_800672F4(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd) goto gt3;
            gte_ldv0(sp->normal + ((PktFT3 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        gt3:
            func_80067324((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &v0->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_80067344(&v1->col);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_80067344(&v2->col);
            *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            gte_strgb(&GT3P->r2);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        near3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_800672F4(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft3;
            }
            if ((v0->col.cd | v1->col.cd | v2->col.cd) == 0) {
                DIV_QUEUE(1, n);
            } else {
                DIV_QUEUE(3, n);
            }
            break;
        case 0x2C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near4;
        ft4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_800672F4(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) goto gt4;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        gt4:
            func_80067324((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &v0->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80067344(&v1->col);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80067344(&v2->col);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_80067344(&v3->col);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            gte_strgb(&GT4P->r3);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_800672F4(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft4;
            }
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                DIV_QUEUE(0, n);
            } else {
                DIV_QUEUE(2, n);
            }
            break;
        case 0x6C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near6c;
        ft4b:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) goto gt4;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBF;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near6c:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4b;
#endif
                n = sp->hdr.b.flag & 7;
            } else {
                n = sp->hdr.b.flag >> 3;
            }
            if (n == 0) goto ft4b;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                DIV_QUEUE(0, n);
            } else {
                DIV_QUEUE(2, n);
            }
            break;
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    sp->shift -= 14;
    sp->q[1]->pkt = NULL;
    func_800693A4(q1);
    sp->q[0]->pkt = NULL;
    func_80069C8C(q0);
    sp->q[3]->pkt = NULL;
    func_8006BA20(q3);
    sp->q[2]->pkt = NULL;
    func_8006C560(q2);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80067EB0(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

void func_80067EE4(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjScratch *sc = (ProjScratch *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat203_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_80067EB0(v, &sc->s.sxy, &sc->p, &sc->otz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    if (--n != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
#ifdef AC_NATIVE
            ac1_pgxp_capture_last(&next_pv);
            AC1_PGXP_PUT(p, cur_pv);
            cur_pv = next_pv;
#endif
            do {
                p->sz = sc->otz;
                if (sc->otz < 1000) {
                    if (sc->otz < 80) {
                        p->zcls = 2;
                        if (sc->otz == 0) {
                            p->clip = 0x1F;
                            break;
                        }
                    } else {
                        p->zcls = 1;
                    }
                } else {
                    p->zcls = 0;
                }
                p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
                if ((s16)sc->s.h.x < -wide_m) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320 + wide_m) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#else
                if ((s16)sc->s.h.x < 0) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#endif
                if ((s16)sc->s.h.y < 0) {
                    p->clip |= 4;
                } else if ((s16)sc->s.h.y > 240) {
                    p->clip |= 8;
                }
            } while (0);
            v++;
            p++;
            gte_stsxy(&sc->s.sxy);
            gte_stszotz(&sc->otz);
        } while (--n);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    do {
        p->sz = sc->otz;
        if (sc->otz < 1000) {
            if (sc->otz < 80) {
                p->zcls = 2;
                if (sc->otz == 0) {
                    p->clip = 0x1F;
                    break;
                }
            } else {
                p->zcls = 1;
            }
        } else {
            p->zcls = 0;
        }
        p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
        if ((s16)sc->s.h.x < -wide_m) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if ((s16)sc->s.h.x < 0) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if ((s16)sc->s.h.y >= 0) {
            if ((s16)sc->s.h.y > 240) {
                p->clip |= 8;
            }
        } else {
            p->clip |= 4;
        }
    } while (0);
}

s32 func_80068158(s32 *opz, s32 sxy0, s32 sxy1, s32 sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
    return *opz;
}

void func_80068180(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_800681A0(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

/*
 * The subdividing palette renderer: batch 12's modes with clip codes. A face with every corner
 * off one screen edge is dropped; one wholly in front of the near limit is drawn here. A face with
 * a corner beyond it (zcls 1) or crossing it (zcls 2+) is queued with its split depth (flag & 7,
 * or flag >> 3) for the subdividers: FT3 and GT3 through func_800693A4 / func_8006A55C, FT4 and
 * GT4 through func_80069C8C / func_8006B0D0.
 */
void func_800681B8(u16 idx, s32 palette) {
#if defined(AC_PIE)
    static DivEntry *qbuf;
    DivEntry *q0 = ac_div_qbuf(&qbuf);
    DivEntry *q1 = q0 + 0x100;
    DivEntry *q2 = q0 + 0x200;
    DivEntry *q3 = q0 + 0x300;
#elif defined(AC_NATIVE)
    static DivEntry q0[0x100];
    static DivEntry q1[0x100];
    static DivEntry q2[0x100];
    static DivEntry q3[0x100];
#else
    DivEntry q0[0x100];
    DivEntry q1[0x100];
    DivEntry q2[0x100];
    DivEntry q3[0x100];
#endif
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    u8 *vbase;
    u32 z;
    s32 n;
    s32 otz;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->r2 = sp->g2 = sp->b2 = 0x40;
    sp->q[0] = q0;
    sp->q[1] = q1;
    sp->q[2] = q2;
    sp->q[3] = q3;
    sp->shift = D_80194730 + 15;
    sp->shift4 = D_80194730 + 3;
    sp->otbase = gRenderGlobal.ot + 120;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_80067EE4(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vsrc = (u8 *)gRenderGlobal.vtxSrc;
    sp->coltab = D_8008C990 + palette * 128;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    sp->prim = (u8 *)D_8019D95C[0]->unk8;
    sp->primEnd = D_8019D95C[0]->unk4;
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto near3;
        ft3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            gte_ldv0(sp->normal + ((PktFT3 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        near3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft3;
            }
            DIV_QUEUE(1, n);
            break;
        }
        case 0x2C: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near4;
        ft4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft4;
            }
            DIV_QUEUE(0, n);
            break;
        }
        case 0x25: {
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto neargt3;
        gt3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            func_80068180((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), DIV_PALCOL(((PktFT3 *)pkt)->v[0]));
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_800681A0(DIV_PALCOL(((PktFT3 *)pkt)->v[1]));
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_800681A0(DIV_PALCOL(((PktFT3 *)pkt)->v[2]));
            *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            gte_strgb(&GT3P->r2);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        neargt3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto gt3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto gt3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto gt3;
            }
            DIV_QUEUE(3, n);
            break;
        }
        case 0x2D: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto neargt4;
        gt4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            func_80068180((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), DIV_PALCOL(((PktFT4 *)pkt)->v[0]));
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_800681A0(DIV_PALCOL(((PktFT4 *)pkt)->v[1]));
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_800681A0(DIV_PALCOL(((PktFT4 *)pkt)->v[2]));
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_800681A0(DIV_PALCOL(((PktFT4 *)pkt)->v[3]));
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            gte_strgb(&GT4P->r3);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        neargt4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto gt4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto gt4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068158(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto gt4;
            }
            DIV_QUEUE(2, n);
            break;
        }
        case 0x6C: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near6c;
        ft4b:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBF;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near6c:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4b;
#endif
                n = sp->hdr.b.flag & 7;
            } else {
                n = sp->hdr.b.flag >> 3;
            }
            if (n == 0) goto ft4b;
            DIV_QUEUE(0, n);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    sp->shift -= 14;
    sp->q[1]->pkt = NULL;
    func_800693A4(q1);
    sp->q[0]->pkt = NULL;
    func_80069C8C(q0);
    sp->q[3]->pkt = NULL;
    func_8006A55C(q3);
    sp->q[2]->pkt = NULL;
    func_8006B0D0(q2);
    D_8019D95C[0]->unk8 = (s32)sp->prim;
}

void func_80068EFC(DivTri *t, s32 depth) {
    POLY_FT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_FT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_FT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&DSCRATCH->r;
        setlen(prim, 7);
        prim->code = DSCRATCH->code2;
        addPrim(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_80068EFC(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_80068EFC(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_80068EFC(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_80068EFC(child, depth);
}

void func_800693A4(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        gte_ldv0(sp->normal + pkt->n);
        gte_ldrgb(&sp->r2);
        gte_nccs();
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->r);
        sp->code2 = (e->mode & 2) | 0x24;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_80068EFC(&sp->root, e->depth);
    }
}

void func_800695DC(DivQuad *t, s32 depth) {
    POLY_FT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_FT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_FT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&DSCRATCH->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code2;
        addPrim(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID_FLAT(t->mid[0], t->v[0], t->v[1]);
    DIV_MID_FLAT(t->mid[1], t->v[0], t->v[2]);
    DIV_MID_FLAT(t->mid[2], t->v[3], t->v[1]);
    DIV_MID_FLAT(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_800695DC(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_800695DC(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_800695DC(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_800695DC(child, depth);
}

void func_80069C8C(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        p3 = (ProjVtx *)(vbase + pkt->v[3]);
        gte_ldv0(sp->normal + pkt->n);
        gte_ldrgb(&sp->r2);
        gte_nccs();
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->r);
        sp->code2 = (e->mode & 2) | 0x2C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_800695DC(&sp->root, e->depth);
    }
}

void func_80069F30(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80069F50(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80069F68(DivTri *t, s32 depth) {
    POLY_GT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_GT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code;
        addPrim(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].r = (t->v[0]->r + t->v[1]->r) >> 1;
    t->mid[0].g = (t->v[0]->g + t->v[1]->g) >> 1;
    t->mid[0].b = (t->v[0]->b + t->v[1]->b) >> 1;
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].r = (t->v[1]->r + t->v[2]->r) >> 1;
    t->mid[1].g = (t->v[1]->g + t->v[2]->g) >> 1;
    t->mid[1].b = (t->v[1]->b + t->v[2]->b) >> 1;
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].r = (t->v[2]->r + t->v[0]->r) >> 1;
    t->mid[2].g = (t->v[2]->g + t->v[0]->g) >> 1;
    t->mid[2].b = (t->v[2]->b + t->v[0]->b) >> 1;
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_80069F68(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_80069F68(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_80069F68(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_80069F68(child, depth);
}

void func_8006A55C(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    u32 o0;
    u32 o1;
    u32 o2;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        o0 = pkt->v[0];
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (o0 >> 1));
        p0 = (ProjVtx *)(vbase + o0);
        func_80069F30((SVECTOR *)(sp->normal + pkt->n), (CVECTOR *)(sp->coltab + (s16)sp->rv[0].pad));
        o1 = pkt->v[1];
        o2 = pkt->v[2];
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (o1 >> 1));
        p1 = (ProjVtx *)(vbase + o1);
        p2 = (ProjVtx *)(vbase + o2);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        gte_strgb(&sp->rv[0].r);
        func_80069F50((CVECTOR *)(sp->coltab + (s16)sp->rv[1].pad));
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        gte_strgb(&sp->rv[1].r);
        func_80069F50((CVECTOR *)(sp->coltab + (s16)sp->rv[2].pad));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[2].r);
        sp->code = (e->mode & 2) | 0x34;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_80069F68(&sp->root, e->depth);
    }
}

void func_8006A7EC(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006A80C(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006A824(DivQuad *t, s32 depth) {
    POLY_GT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_GT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        *(u32 *)&prim->r3 = *(u32 *)&t->v[3]->r;
        setlen(prim, 12);
        prim->code = DSCRATCH->code;
        addPrim(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID(t->mid[0], t->v[0], t->v[1]);
    DIV_MID(t->mid[1], t->v[0], t->v[2]);
    DIV_MID(t->mid[2], t->v[3], t->v[1]);
    DIV_MID(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].r = (t->mid[0].r + t->mid[3].r) >> 1;
    t->mid[4].g = (t->mid[0].g + t->mid[3].g) >> 1;
    t->mid[4].b = (t->mid[0].b + t->mid[3].b) >> 1;
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_8006A824(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_8006A824(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_8006A824(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_8006A824(child, depth);
}

void func_8006B0D0(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    u32 o0;
    u32 o1;
    u32 o2;
    u32 o3;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        o0 = pkt->v[0];
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (o0 >> 1));
        p0 = (ProjVtx *)(vbase + o0);
        func_8006A7EC((SVECTOR *)(sp->normal + pkt->n), (CVECTOR *)(sp->coltab + (s16)sp->rv[0].pad));
        o1 = pkt->v[1];
        o2 = pkt->v[2];
        o3 = pkt->v[3];
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (o1 >> 1));
        p1 = (ProjVtx *)(vbase + o1);
        p2 = (ProjVtx *)(vbase + o2);
        p3 = (ProjVtx *)(vbase + o3);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        gte_strgb(&sp->rv[0].r);
        func_8006A80C((CVECTOR *)(sp->coltab + (s16)sp->rv[1].pad));
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        gte_strgb(&sp->rv[1].r);
        func_8006A80C((CVECTOR *)(sp->coltab + (s16)sp->rv[2].pad));
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        gte_strgb(&sp->rv[2].r);
        func_8006A80C((CVECTOR *)(sp->coltab + (s16)sp->rv[3].pad));
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[3].r);
        sp->code = (e->mode & 2) | 0x3C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_8006A824(&sp->root, e->depth);
    }
}

void func_8006B3F4(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006B414(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006B42C(DivTri *t, s32 depth) {
    POLY_GT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_GT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code;
        addPrim(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(AC1_DSCRATCH_OT + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].r = (t->v[0]->r + t->v[1]->r) >> 1;
    t->mid[0].g = (t->v[0]->g + t->v[1]->g) >> 1;
    t->mid[0].b = (t->v[0]->b + t->v[1]->b) >> 1;
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].r = (t->v[1]->r + t->v[2]->r) >> 1;
    t->mid[1].g = (t->v[1]->g + t->v[2]->g) >> 1;
    t->mid[1].b = (t->v[1]->b + t->v[2]->b) >> 1;
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].r = (t->v[2]->r + t->v[0]->r) >> 1;
    t->mid[2].g = (t->v[2]->g + t->v[0]->g) >> 1;
    t->mid[2].b = (t->v[2]->b + t->v[0]->b) >> 1;
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_8006B42C(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_8006B42C(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_8006B42C(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_8006B42C(child, depth);
}

void func_8006BA20(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        func_8006B3F4((SVECTOR *)(sp->normal + pkt->n), &p0->col);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        gte_strgb(&sp->rv[0].r);
        func_8006B414(&p1->col);
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        gte_strgb(&sp->rv[1].r);
        func_8006B414(&p2->col);
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[2].r);
        sp->code = (e->mode & 2) | 0x34;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_8006B42C(&sp->root, e->depth);
    }
}

void func_8006BC7C(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006BC9C(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006BCB4(DivQuad *t, s32 depth) {
    POLY_GT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_GT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        *(u32 *)&prim->r3 = *(u32 *)&t->v[3]->r;
        setlen(prim, 12);
        prim->code = DSCRATCH->code;
        addPrim(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(AC1_DSCRATCH_OT + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID(t->mid[0], t->v[0], t->v[1]);
    DIV_MID(t->mid[1], t->v[0], t->v[2]);
    DIV_MID(t->mid[2], t->v[3], t->v[1]);
    DIV_MID(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].r = (t->mid[0].r + t->mid[3].r) >> 1;
    t->mid[4].g = (t->mid[0].g + t->mid[3].g) >> 1;
    t->mid[4].b = (t->mid[0].b + t->mid[3].b) >> 1;
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_8006BCB4(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_8006BCB4(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_8006BCB4(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_8006BCB4(child, depth);
}

void func_8006C560(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        func_8006BC7C((SVECTOR *)(sp->normal + pkt->n), &p0->col);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        p3 = (ProjVtx *)(vbase + pkt->v[3]);
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        gte_strgb(&sp->rv[0].r);
        func_8006BC9C(&p1->col);
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        gte_strgb(&sp->rv[1].r);
        func_8006BC9C(&p2->col);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        gte_strgb(&sp->rv[2].r);
        func_8006BC9C(&p3->col);
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[3].r);
        sp->code = (e->mode & 2) | 0x3C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_8006BCB4(&sp->root, e->depth);
    }
}

void func_8006C83C(Area *a) {
    u32 t;

    func_8006D1A0(a, a - (Area *)D_801C40F0);
    a->unk6 = -1;
    a->unk10 = a->unk12 = a->unk14 = a->unk0 = a->unk2 = a->unk4 = a->unk8 = a->unkA = a->unkC =
        a->unk18 = a->unk1A = a->unk1C = a->unk20 = a->unk22 = a->unk24 = 0x7FFF;
    a->ops = NULL;
    t = a->unk34 & ~0x01000000;
    a->unk34 = t;
    a->flags = (a->flags & ~0x10000) | 0x1000;
    t = a->unk34 & ~0xFFF;
    a->unk34 = t;
}

s32 func_8006C8FC(Area *a) {
    s32 n = a->nlinks;
    u16 *p = a->links;

    while (--n != -1) {
        a = &((Area *)D_801C40F0)[*p++];
        if (a->ops != NULL) {
            return 0;
        }
    }
    return 1;
}

Target *func_8006C95C(s32 mask) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801DC0FC;
    Target *r = NULL;

    while (t->obj != NULL) {
        if ((t->obj->flags & 7) & mask) {
            if (t->d.vy < best) {
                best = t->d.vy;
                r = t;
            }
        }
        t++;
    }
    return r;
}

s32 func_8006C9D4(uptr arg0, uptr arg1, uptr arg2, Obj8006C9D4 *arg3) {
    Obj8006C9D4 *p;
    uptr ret;

    ret = func_8007291C(arg0, arg1, arg2, arg3);
    p = arg3;
    if (ret == 0) {
        ret = func_80073454(arg0, arg1, arg2, arg3);
        if (ret == 0) {
            return 0;
        }
    }
    p->unk6 = 1;
    return (s32)ret;
}

#ifdef AC_NATIVE
void *func_8006CA5C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3) {
    void *r = (void *)func_8007275C(arg0, arg1, arg2, arg3, 0);
    if (r == NULL) {
        r = func_8007334C(arg0, arg1, arg2, arg3, 0);
    }
    return r;
}
#else
s32 func_8006CA5C(Obj800732FC *arg0, s16 *arg1, s32 arg2, s32 arg3) { /* (fork) s32: retail's callers use its last call's result */
    if (func_8007275C(arg0, arg1, arg2, arg3, 0) == 0) {
        func_8007334C(arg0, arg1, arg2, arg3, 0);
    }
}
#endif

void *func_8006CAC8(s32 *score) {
    SVECTOR c;
    SVECTOR *p;
    s32 r;

    for (; D_8008C868 != 0; D_8008C85C++, D_8008C868--) {
        if (D_8008C88C != D_8008C85C && D_8008C85C->rec != NULL) {
            c.vx = D_8008C85C->unk8.vx;
            c.vy = D_8008C85C->unk8.vy - (D_8008C85C->motion.unk8 >> 1);
            c.vz = D_8008C85C->unk8.vz;
            r = func_800126D8(&D_8008C884, D_8008C878, D_8008C880, &c);
            if (r >= 0 && r >= D_8008C87C) {
                *score = r;
                D_8008C868--;
                return D_8008C85C++;
            }
        }
    }
    for (; D_8008C86C != 0; D_8008C86C--) {
        p = *D_8008C860++;
        r = func_800126D8(&D_8008C884, D_8008C878, D_8008C880, p);
        if (r >= 0 && r >= D_8008C87C) {
            *score = r;
            D_8008C86C--;
            return p;
        }
    }
    for (; D_8008C870 != 0; D_8008C864++, D_8008C870--) {
        if (D_8008C864->unk6 != -1 && (D_8008C864->flags & 0x20000)) {
            r = func_800126D8(&D_8008C884, D_8008C878, D_8008C880, (SVECTOR *)&D_8008C864->unk10);
            if (r >= 0 && r >= D_8008C87C) {
                *score = r;
                D_8008C870--;
                return D_8008C864++;
            }
        }
    }
    return NULL;
}

/* FDAT_202's func_8006D8F8 for this unit's two actors. */
void *func_8006CD98(Actor *skip, SVECTOR *from, s32 r, s32 r2, s32 *score) {
    D_8008C88C = skip;
    D_8008C884 = *from;
    D_8008C878 = r2;
    D_8008C85C = (Actor *)D_8019B550;
    D_8008C868 = 2;
    D_8008C860 = (SVECTOR * __ptr32 *)D_8019B270;
    D_8008C864 = (Area *)D_801C40F0;
    D_8008C874 = r;
    D_8008C870 = 0x200;
    D_8008C86C = D_8019B470;
    D_8008C87C = (r >> 1) * (r >> 1);
    D_8008C880 = (r2 >> 1) * (r2 >> 1);
    return func_8006CAC8(score);
}

void func_8006CE7C(void) {
    s32 i = 0x400;
    RelPair *p = D_8008D190;

    do {
        i--;
        p->a += (u32)D_8008D190;
        p->b += (u32)D_8008D190;
        p++;
    } while (i != 0);
}

void func_8006CEC0(void) {
    func_80015538(D_801DDD18[0], 0, 0x400);
    func_80015538(D_801DDD18[1], 0, 0x400);
    func_80015538(D_801DDD18[2], 0, 0x400);
}

void func_8006CF18(void) {
    func_8006CEC0();
}

Target *func_8006CF38(s32 mask) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801DC0FC;
    Target *r = NULL;
    s32 d;

    while (t->obj != NULL) {
        if (!((t->obj->flags & 7) & mask)) {
            d = abs(t->d.vx) + abs(t->d.vy) + abs(t->d.vz) - (t->obj->unk12 & 7) * 64;
            if (d < best) {
                best = d;
                r = t;
            }
        }
        t++;
    }
    if (r != NULL) {
        func_8006EDB4((void *)&r->d, (void *)&r->unk14, ((Area *)r->unk4)->unk16);
    }
    return r;
}

void func_8006D030(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 n = arg2 - arg1;
    u32 *p = arg0 + arg1 * 16 + ((u32)arg3 >> 5);
    u32 bit = 1 << (arg3 & 0x1F);

    while (n-- >= 0) {
        *p |= bit;
        p += 16;
    }
}

void func_8006D084(u32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 n;
    u32 mask;

    n = arg2 - arg1;
    arg0 = arg0 + arg1 * 16 + ((u32)arg3 >> 5);
    mask = ~(1 << (arg3 & 0x1F));
    while (n-- >= 0) {
        *arg0 &= mask;
        arg0 += 16;
    }
}

void func_8006D0DC(Obj8006D0DC *arg0, s32 arg1) {
    func_8006D030(D_801DDD18[0], (arg0->unk0 >> 10) + 0x20, (arg0->unk8 >> 10) + 0x20, arg1);
    func_8006D030(D_801DDD18[1], (arg0->unk2 >> 10) + 0x20, (arg0->unkA >> 10) + 0x20, arg1);
    func_8006D030(D_801DDD18[2], (arg0->unk4 >> 10) + 0x20, (arg0->unkC >> 10) + 0x20, arg1);
}

void func_8006D1A0(Obj8006D0DC *arg0, s32 arg1) {
    func_8006D084(D_801DDD18[0], (arg0->unk0 >> 10) + 0x20, (arg0->unk8 >> 10) + 0x20, arg1);
    func_8006D084(D_801DDD18[1], (arg0->unk2 >> 10) + 0x20, (arg0->unkA >> 10) + 0x20, arg1);
    func_8006D084(D_801DDD18[2], (arg0->unk4 >> 10) + 0x20, (arg0->unkC >> 10) + 0x20, arg1);
}

void func_8006D264(Sub8004F1D4 *arg0, s32 *arg1) {
    s32 *x;
    s32 *y;
    s32 *z;
    s32 n;

    x = D_801DE518[0][arg0->unk0 >> 10];
    y = D_801DE518[1][arg0->unk2 >> 10];
    z = D_801DE518[2][arg0->unk4 >> 10];
    n = D_801DC0F8;
    do {
        *arg1++ = *x++ & *y++ & *z++;
    } while (--n != 0);
}

void func_8006D2F4(u32 *map, s16 y0, s16 y1, u32 *out) {
    MaskScratch *sc = MSCRATCH;
    u32 *d;
    s32 n;
    s32 rows;

    map += (y0 >> 10) * 16 + 0x200;
    d = out;
    n = sc->w;
    do {
        *d++ = *map++;
    } while (--n != 0);
    rows = (y1 >> 10) - (y0 >> 10);
    map += sc->stride;
    while (rows-- > 0) {
        d = out;
        n = sc->w;
        do {
            *d++ |= *map++;
        } while (--n != 0);
        map += sc->stride;
    }
}

void func_8006D394(SVECTOR *box, MaskScratch *sc) {
    s32 *g = &D_801DC0F8;
    u32 *x;
    u32 *y;
    u32 *z;
    s32 n;

    sc->w = *g;
    sc->stride = 16 - *g;
    func_8006D2F4((u32 *)((u8 *)g + 0x1C20), box[0].vx, box[1].vx, sc->x);
    func_8006D2F4((u32 *)((u8 *)g + 0x2C20), box[0].vy, box[1].vy, sc->y);
    func_8006D2F4((u32 *)((u8 *)g + 0x3C20), box[0].vz, box[1].vz, sc->z);
    x = sc->x;
    y = sc->y;
    z = sc->z;
    n = *g;
    do {
        *z &= *x++ & *y++;
        z++;
    } while (--n != 0);
}

void func_8006D46C(MaskScratch *sc, u32 x, u32 y, u32 z) {
    u32 *px;
    u32 *py;
    u32 *pz;
    u32 *s;
    u32 *d;
    u32 *dx;
    s32 n;

    if (x < 64 && y < 64 && z < 64) {
        px = &D_801DDD18[0][x * 16];
        py = &D_801DDD18[1][y * 16];
        pz = &D_801DDD18[2][z * 16];
        s = px;
        d = sc->x;
        dx = d;
        n = sc->w;
        do {
            *d++ = *s++;
        } while (--n != 0);
        s = py;
        d = dx;
        n = sc->w;
        do {
            *d++ &= *s++;
        } while (--n != 0);
        s = pz;
        d = dx;
        n = sc->w;
        do {
            *d++ &= *s++;
        } while (--n != 0);
        s = dx;
        d = sc->z;
        n = sc->w;
        do {
            *d++ |= *s++;
        } while (--n != 0);
    }
}

void func_8006D560(s32 *seg, MaskScratch *sc) {
    u32 *p;
    s32 n;
    s32 x;
    s32 y;
    s32 z;
    s32 d;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 i;
    s32 sx;
    s32 sy;
    s32 sz;
    s32 m;
    s32 ex;
    s32 ey;
    s32 ez;

    n = D_801DC0F8;
    sc->w = n;
    p = sc->z;
    do {
        *p++ = 0;
    } while (--n != 0);
    x = (seg[0] >> 10) + 0x20;
    d = (seg[3] >> 10) - (seg[0] >> 10);
    if (d > 0) {
        dx = d;
        sx = 1;
    } else {
        dx = -d;
        sx = -1;
    }
    y = (seg[1] >> 10) + 0x20;
    d = (seg[4] >> 10) - (seg[1] >> 10);
    if (d > 0) {
        dy = d;
        sy = 1;
    } else {
        dy = -d;
        sy = -1;
    }
    z = (seg[2] >> 10) + 0x20;
    d = (seg[5] >> 10) - (seg[2] >> 10);
    if (d > 0) {
        dz = d;
        sz = 1;
    } else {
        dz = -d;
        sz = -1;
    }
    m = dx;
    if (m < dy) {
        m = dy;
    }
    if (m < dz) {
        m = dz;
    }
    ez = m >> 1;
    ey = ez;
    ex = ez;
    i = m;
    for (;;) {
        func_8006D46C(sc, x, y, z);
        if (sx != 0) {
            func_8006D46C(sc, x + sx, y, z);
        }
        if (sy != 0) {
            func_8006D46C(sc, x, y + sy, z);
        }
        if (sz != 0) {
            func_8006D46C(sc, x, y, z + sz);
        }
        if (i-- <= 0) {
            break;
        }
        ex -= dx;
        if (ex <= 0) {
            x += sx;
            ex += m;
        }
        ey -= dy;
        if (ey <= 0) {
            y += sy;
            ey += m;
        }
        ez -= dz;
        if (ez <= 0) {
            z += sz;
            ez += m;
        }
    }
}

void func_8006D7A8(u32 *arg0, s32 arg1) {
    arg0[arg1 >> 5] |= 1 << (arg1 & 0x1F);
}

void func_8006D7D0(u32 *arg0, s32 arg1) {
    arg0[arg1 >> 5] &= ~(1 << (arg1 & 0x1F));
}

s32 func_8006D7FC(u32 *bits, s32 i) {
    return bits[i >> 5] & (1 << (i & 0x1F));
}

/* The area a position is in: among those whose box holds it (func_8006FB6C's cells, none disabled by\n   bit 9), area itself or the nearest of its links (bit 14 ranks below); with no area, the first such.\n   Else the nearest centre, among area's links when given, else among all. Retail reuses its\n   variables between the sections, which is why i, k and link hold other values below. */
s32 func_8006D820(s32 area, SVECTOR *pos) {
    Area *ar;
    Area *best;
    s32 bestScore;
    s32 bestd2;
    s32 d;
    s32 dy;
    s32 dz;
    s32 i;
    s32 k;
    s32 score;
    u16 *link;
    u16 *next;

    func_8006D264(pos, MSCRATCH);
    i = func_8006EEF0((u32 *)MSCRATCH, D_801DC0F8);
    best = NULL;
    bestScore = 0x10000;
    for (; i != -1; i = func_8006EEF0(NULL)) {
        ar = &((Area *)D_801C40F0)[i];
        if (ar->flags & 0x200) {
            continue;
        }
        if (pos->vx < ar->unk0 || ar->unk8 < pos->vx || pos->vy < ar->unk2 || ar->unkA < pos->vy
            || pos->vz < ar->unk4 || ar->unkC < pos->vz) {
            continue;
        }
        if (area == 0) {
            return (s32)ar;
        }
        if (!(ar->flags & 0x4000)) {
            score = 0;
            if (ar == (Area *)area) {
                return (s32)ar;
            }
        } else {
            score = 0x400;
        }
        link = ((Area *)area)->links;
        for (k = 1; k <= ((Area *)area)->nlinks; k++) {
            if ((*link & 0x1FF) == i) {
                score += k;
                goto found;
            }
            link++;
        }
        score = 0x4000;
    found:
        if (score < bestScore) {
            bestScore = score;
            best = ar;
        }
    }
    if (best != NULL) {
        return (s32)best;
    }
    if (area != 0) {
        ar = (Area *)area;
        bestd2 = 0x7FFFFFFF;
        k = ar->nlinks;
        next = ar->links;
        do {
            if (!(ar->flags & 0x200)) {
                i = ar->unk10 - pos->vx;
                if (i < 0) {
                    i = -i;
                }
                dy = ar->unk12 - pos->vy;
                if (dy < 0) {
                    dy = -dy;
                }
                dz = ar->unk14 - pos->vz;
                if (dz < 0) {
                    dz = -dz;
                }
                d = i + dy + dz;
                if (d < bestd2) {
                    best = ar;
                    bestd2 = d;
                }
            }
            ar = &((Area *)D_801C40F0)[*next++ & 0x1FF];
        } while (--k != -1);
        return (s32)best;
    }
    k = D_801DC0F4;
    link = (u16 *)0x7FFFFFFF;
    ar = (Area *)D_801C40F0;
    do {
        if (ar->unk6 != -1 && !(ar->flags & 0x200)) {
            i = ar->unk10 - pos->vx;
            if (i < 0) {
                i = -i;
            }
            dy = ar->unk12 - pos->vy;
            if (dy < 0) {
                dy = -dy;
            }
            dz = ar->unk14 - pos->vz;
            if (dz < 0) {
                dz = -dz;
            }
            d = i + dy + dz;
            if (d < (s32)link) {
                best = ar;
                link = (u16 *)d;
            }
        }
        ar++;
    } while (--k != 0);
    return (s32)best;
}

s32 func_8006DB54(s32 arg0, Obj8008825C *arg1) {
    Elem8006DC20 *r;

    if (arg0 == -1) {
        r = (Elem8006DC20 *)func_8006D820(0, (SVECTOR *)arg1);
    } else {
        r = (Elem8006DC20 *)func_8006D820((s32)&D_801C40F0[arg0], (SVECTOR *)arg1);
    }
    if (r == NULL) {
        return -1;
    }
    return r - D_801C40F0;
}

void func_8006DBB8(mask, a)
    s32 *mask;
    Area *a;
{
    s32 i;
    u16 *p;
    s32 n;

    if (a != NULL) {
        i = a - (Area *)D_801C40F0;
        p = a->links;
        n = a->nlinks;
        do {
            mask[i >> 5] |= 1 << (i & 0x1F);
            i = *p++ & 0x1FF;
        } while (--n != -1);
    }
}

void func_8006DC20(s32 *arg0, Elem8006DC20 *arg1) {
    s32 *p;
    s32 i;

    p = arg0;
    i = 16;
    do {
        *p = 0;
        i--;
        p++;
    } while (i != 0);
    func_8006DBB8(arg0, arg1);
}

s32 func_8006DC58(BoxObj *q, s32 a, s32 b) {
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches, as func_800705C8 does */
    s32 y;
    s32 p;
    s32 r;

    y = -(q->unkFE * a + q->unk100 * b + q->poly.d) / q->unkFC;
    p = b & 0xFFFF;
    p |= a << 16;
    if (q->unkFC > 0) {
        goto facing;
    }
    if (y < q->unk102 || q->unk104 < y) {
        return 0;
    }
    r = 1;
edges:
    if (q->poly.i0_0 != 1) {
        return r;
    }
    func_8006E3AC(*(s32 *)q->pt[0], *(s32 *)q->pt[1], p, &q->side[0]);
    func_8006E3AC(*(s32 *)q->pt[2], *(s32 *)q->pt[0], p, &q->side[1]);
    if (q->poly.v3 == 0xFFF) {
        func_8006E3AC(*(s32 *)q->pt[1], *(s32 *)q->pt[2], p, &q->side[2]);
        if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0)
            || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0)) {
            return r;
        }
    } else {
        func_8006E3AC(*(s32 *)q->pt[1], *(s32 *)q->pt[3], p, &q->side[2]);
        func_8006E3AC(*(s32 *)q->pt[3], *(s32 *)q->pt[2], p, &q->side[3]);
        if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0 && q->side[3] >= 0)
            || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0 && q->side[3] <= 0)) {
            return r;
        }
    }
    return 0;
facing:
    if (y < q->unk102 || q->unk104 < y) {
        return 0;
    }
    r = 2;
    goto edges;
}

s32 func_8006DE94(SVECTOR *base, BoxObj *q) {
    u16 a0;
    u16 a1;
    u16 b0;
    u16 b1;
    s32 kind;
    s32 r;

    if (q->dir != NULL) {
        func_8006E3D0((s32 *)q->unk58, (s16 *)&q->poly + 1, &q->unkD0);
        if (q->unkD0 < 0) {
            return 0;
        }
    }
    switch ((s32)((q->poly.hdr >> 2) & 3)) {
    case 0:
        q->pt[0][0] = q->v[0]->vz;
        q->pt[0][1] = q->v[0]->vy;
        q->pt[1][0] = q->v[1]->vz;
        q->pt[1][1] = q->v[1]->vy;
        q->pt[2][0] = q->v[2]->vz;
        q->pt[2][1] = q->v[2]->vy;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vz;
            q->pt[3][1] = q->v[3]->vy;
        }
        a0 = q->lo.vy;
        a1 = q->hi.vy;
        b0 = q->lo.vz;
        b1 = q->hi.vz;
        kind = 0;
        q->unkFC = ((s16 *)&q->poly)[1];
        q->unkFE = q->poly.unk4;
        q->unk100 = q->poly.unk6;
        q->unk102 = q->lo.vx;
        q->unk104 = q->hi.vx;
    test:
        if ((r = func_8006DC58(q, (s16)a0, (s16)b0)) != 0) {
            return r + kind;
        }
        if ((r = func_8006DC58(q, (s16)a1, (s16)b0)) != 0) {
            return r + kind + 4;
        }
        if ((r = func_8006DC58(q, (s16)a0, (s16)b1)) != 0) {
            return r + kind + 8;
        }
        if ((r = func_8006DC58(q, (s16)a1, (s16)b1)) != 0) {
            return r + kind + 0xC;
        }
        return -1;
    case 1:
        q->pt[0][0] = q->v[0]->vz;
        q->pt[0][1] = q->v[0]->vx;
        q->pt[1][0] = q->v[1]->vz;
        q->pt[1][1] = q->v[1]->vx;
        q->pt[2][0] = q->v[2]->vz;
        q->pt[2][1] = q->v[2]->vx;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vz;
            q->pt[3][1] = q->v[3]->vx;
        }
        a0 = q->lo.vx;
        a1 = q->hi.vx;
        b0 = q->lo.vz;
        b1 = q->hi.vz;
        kind = 0x10;
        q->unkFC = q->poly.unk4;
        q->unkFE = ((s16 *)&q->poly)[1];
        q->unk100 = q->poly.unk6;
        q->unk102 = q->lo.vy;
        q->unk104 = q->hi.vy;
        goto test;
    case 2:
        q->pt[0][0] = q->v[0]->vy;
        q->pt[0][1] = q->v[0]->vx;
        q->pt[1][0] = q->v[1]->vy;
        q->pt[1][1] = q->v[1]->vx;
        q->pt[2][0] = q->v[2]->vy;
        q->pt[2][1] = q->v[2]->vx;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vy;
            q->pt[3][1] = q->v[3]->vx;
        }
        a0 = q->lo.vx;
        a1 = q->hi.vx;
        b0 = q->lo.vy;
        b1 = q->hi.vy;
        kind = 0x20;
        q->unkFC = q->poly.unk6;
        q->unkFE = ((s16 *)&q->poly)[1];
        q->unk100 = q->poly.unk4;
        q->unk102 = q->lo.vz;
        q->unk104 = q->hi.vz;
        goto test;
    default:
        return -1;
    }
}

s32 func_8006E210(BoxObj *q) {
    SVECTOR *base = q->mesh->verts;
    s32 r;

    q->v[0] = &base[q->poly.v0];
    q->v[1] = &base[q->poly.v1];
    q->v[2] = &base[q->poly.v2];
    if (q->poly.hdr & 1) {
        q->v[3] = &base[q->poly.v3];
    }
    if (func_8006E380(q->lo.vx, q->hi.vx, q->v[(q->poly.hdr >> 4) & 3]->vx, q->v[(q->poly.hdr >> 10) & 3]->vx) != 0
        && func_8006E380(q->lo.vy, q->hi.vy, q->v[(q->poly.hdr >> 6) & 3]->vy, q->v[(q->poly.hdr >> 12) & 3]->vy) != 0
        && func_8006E380(q->lo.vz, q->hi.vz, q->v[(q->poly.hdr >> 8) & 3]->vz, q->v[(q->poly.hdr >> 14) & 3]->vz) != 0) {
        r = func_8006DE94(base, q);
        if (r != 0) {
            if (r != -1) {
                return r;
            }
        }
    }
    return 0;
}

s32 func_8006E380(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg0 < arg2) {
        return !(arg1 < arg2);
    }
    if (arg2 < arg0) {
        return !(arg3 < arg0);
    }
    return 1;
}

void func_8006E3AC(long sxy0, long sxy1, long sxy2, long *opz) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006E3D0(s32 *arg0, Sub8004F1D4 *arg1, s32 *arg2) {
    gte_ldsvrtrow0(arg0);
    gte_ldsv(arg1);
    gte_rtir_sf0();
    gte_stlvnl0(arg2);
}

void func_8006E410(BoxObj *q) {
    s32 r;

    do {
        if (q->groups & 1) {
            q->gend = q->cur + q->nper;
            if (q->end < q->gend) {
                q->gend = q->end;
            }
            do {
                q->poly = *q->cur;
                r = func_8006E210(q);
                if (r != 0) {
                    if (q->mode == 0) {
                        func_8006E684(r, q);
                    copy:
                        q->out->unkC = q->unk50;
                    rec:
                        q->out->area = q->area;
                        q->out->poly = q->cur;
                        q->out->mesh = q->mesh;
                        q->out++;
                    } else if (q->mode == 1) {
                        func_8006E764((Obj8006E5B8 *)q);
                        goto copy;
                    } else {
                        goto rec;
                    }
                }
                q->cur++;
            } while (q->cur < q->gend);
        } else {
            q->cur += q->nper;
        }
        q->groups >>= 1;
    } while (q->cur < q->end);
}

void func_8006E5B8(Obj8006E5B8 *arg0) {
    s32 scale;

    func_8006E3D0(&arg0->unkE4, &arg0->unk9E, &arg0->unkD0);
    scale = (-(arg0->unkD0 + arg0->unkA4) >> 10) - 0x10;
    arg0->unk50.unk0 = (u32)(arg0->unk9E.unk0 * scale) >> 14;
    arg0->unk50.unk2 = (u32)(arg0->unk9E.unk2 * scale) >> 14;
    arg0->unk50.unk4 = (u32)(arg0->unk9E.unk4 * scale) >> 14;
    if (arg0->unk60 != 0) {
        arg0->unk50.unk0 += arg0->unk58.unk0;
        arg0->unk50.unk2 += arg0->unk58.unk2;
        arg0->unk50.unk4 += arg0->unk58.unk4;
    }
}

void func_8006E684(s32 code, BoxObj *o) {
    switch (code) {
    case 1:
    case 17:
    case 33:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->lo.vz;
        func_8006E5B8((void *)o);
        break;
    case 2:
    case 21:
    case 37:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->lo.vz;
        func_8006E5B8((void *)o);
        break;
    case 5:
    case 18:
    case 41:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->lo.vz;
        func_8006E5B8((void *)o);
        break;
    case 6:
    case 22:
    case 45:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->lo.vz;
        func_8006E5B8((void *)o);
        break;
    case 9:
    case 25:
    case 34:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->hi.vz;
        func_8006E5B8((void *)o);
        break;
    case 10:
    case 29:
    case 38:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->hi.vz;
        func_8006E5B8((void *)o);
        break;
    case 13:
    case 26:
    case 42:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->hi.vz;
        func_8006E5B8((void *)o);
        break;
    case 14:
    case 30:
    case 46:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->hi.vz;
        func_8006E5B8((void *)o);
        break;
    default:
        return;
    }
}

void func_8006E764(Obj8006E5B8 *arg0) {
    if (arg0->unk60 == 0) {
        arg0->unk50.unk0 = 0;
        arg0->unk50.unk2 = 0;
        arg0->unk50.unk4 = 0;
        return;
    }
    func_8006E3D0((s32 *)&arg0->unk58, &arg0->unk9E, &arg0->unkD0);
    arg0->unkD0 >>= 12;
    /* retail loads the address of unkD0, not its value, into IR0 */
    gte_lddp(&arg0->unkD0);
    gte_ldsv(&arg0->unk9E);
    gte_gpf12();
    gte_stsv(&arg0->unk50);
    *(u16 *)&arg0->unk50.unk0 = *(u16 *)&arg0->unk58.unk0 - *(u16 *)&arg0->unk50.unk0 * 2;
    *(u16 *)&arg0->unk50.unk2 = *(u16 *)&arg0->unk58.unk2 - *(u16 *)&arg0->unk50.unk2 * 2;
    *(u16 *)&arg0->unk50.unk4 = *(u16 *)&arg0->unk58.unk4 - *(u16 *)&arg0->unk50.unk4 * 2;
}

s32 func_8006E85C(SVECTOR *box, SVECTOR *dir, s32 mode) {
    BoxObj *q = (BoxObj *)Ac1_Scratchpad;

    func_8006D394(box, MSCRATCH);
    q->out = (BoxHit *)D_801DC0FC;
    q->mode = mode;
    q->meshes = (CollMesh *)D_8008D190;
    q->areaIdx = func_8006EEF0((u32 *)MSCRATCH, D_801DC0F8);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801C40F0[q->areaIdx];
        if (func_8006E380(box[0].vx, box[1].vx, q->area->unk18, q->area->unk20) != 0
            && func_8006E380(box[0].vy, box[1].vy, q->area->unk1A, q->area->unk22) != 0
            && func_8006E380(box[0].vz, box[1].vz, q->area->unk1C, q->area->unk24) != 0) {
            if (dir == NULL) {
                q->dir = NULL;
            } else {
                q->dir = (SVECTOR *)q->unk58;
            }
            func_8006EBC0(q, box, dir);
            q->mesh = &q->meshes[q->area->tmd];
            q->polys = q->mesh->polys;
            q->groups = func_8006EB24((s32 *)(q->polys + 4), q->lo.vx - q->alo.vx, q->hi.vx - q->alo.vx,
                                      q->ahi.vx - q->alo.vx);
            q->groups &= func_8006EB24((s32 *)(q->polys + 0x24), q->lo.vy - q->alo.vy,
                                       q->hi.vy - q->alo.vy, q->ahi.vy - q->alo.vy);
            q->groups &= func_8006EB24((s32 *)(q->polys + 0x44), q->lo.vz - q->alo.vz,
                                       q->hi.vz - q->alo.vz, q->ahi.vz - q->alo.vz);
            if (q->groups != 0) {
                q->cur = (CollPoly *)(q->polys + 0x64);
                q->end = q->cur + *(u16 *)q->polys;
                q->nper = (*(u16 *)q->polys >> 5) + 1;
                func_8006E410(q);
            }
        }
        q->areaIdx = func_8006EEF0(NULL);
    }
    q->out->poly = NULL;
    return q->out != (BoxHit *)D_801DC0FC;
}

s32 func_8006EB24(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 *p;
    s32 n;
    s32 ret;

    if (arg1 < 0) {
        arg1 = 0;
    } else if (arg1 == arg3) {
        arg1--;
    }
    if (arg2 >= arg3) {
        arg2 = arg3 - 1;
    }
    if (arg3 == 0) {
        return arg0[0];
    }
    arg1 = arg1 * 8 / arg3;
    arg2 = arg2 * 8 / arg3;
    p = &arg0[arg1];
    ret = *p++;
    n = arg2 - arg1;
    while (n-- > 0) {
        ret |= *p++;
    }
    return ret;
}

void func_8006EBC0(BoxObj *q, SVECTOR *box, SVECTOR *dir) {
    s32 turns = -q->area->unk16 & 3;

    q->corner.vx = (box[0].vx - q->area->unk10) << 2;
    q->corner.vy = (box[0].vy - q->area->unk12) << 2;
    q->corner.vz = (box[0].vz - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->corner, (Sub8004F1D4 *)&q->lo, turns);
    q->corner.vx = (box[1].vx - q->area->unk10) << 2;
    q->corner.vy = (box[1].vy - q->area->unk12) << 2;
    q->corner.vz = (box[1].vz - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->corner, (Sub8004F1D4 *)&q->hi, turns);
    func_8006EE98((Obj8006FB14 *)&q->lo);
    q->corner.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->corner.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->corner.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->corner, (Sub8004F1D4 *)&q->alo, turns);
    q->corner.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->corner.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->corner.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->corner, (Sub8004F1D4 *)&q->ahi, turns);
    func_8006EE98((Obj8006FB14 *)&q->alo);
    if (dir != NULL) {
        func_8006EDB4((Sub8004F1D4 *)dir, (Sub8004F1D4 *)q->dir, turns);
    }
}

void func_8006EDB4(Sub8004F1D4 *arg0, Sub8004F1D4 *arg1, s32 arg2) {
    switch (arg2) {
    case 0:
        arg1->unk0 = arg0->unk0;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = arg0->unk4;
        break;
    case 1:
        arg1->unk0 = -arg0->unk4;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = arg0->unk0;
        break;
    case 2:
        arg1->unk0 = -arg0->unk0;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = -arg0->unk4;
        break;
    case 3:
        arg1->unk0 = arg0->unk4;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = -arg0->unk0;
        break;
    }
}

void func_8006EE98(Obj8006FB14 *arg0) {
    s16 t;

    if (arg0->unk0 > arg0->unk8) {
        t = arg0->unk0;
        arg0->unk0 = arg0->unk8;
        arg0->unk8 = t;
    }
    if (arg0->unk4 > arg0->unkC) {
        t = arg0->unk4;
        arg0->unk4 = arg0->unkC;
        arg0->unkC = t;
    }
}

s32 func_8006EEF0(u32 *bits, ...) {
    if (bits != NULL) {
#ifdef AC_NATIVE
        va_list ap;
        D_8008C850 = 0;
        D_8008C848 = bits;
        va_start(ap, bits);
        D_8008C854 = va_arg(ap, s32);
        va_end(ap);
#else
        D_8008C850 = 0;
        D_8008C848 = bits;
        D_8008C854 = ((s32 *)&bits)[1];
#endif
    } else {
        goto next;
    }
    do {
        D_8008C84C = *D_8008C848++;
        if (D_8008C84C != 0) {
            D_8008C858 = 32;
            while (1) {
                if (D_8008C84C & 1) {
                    return D_8008C850;
                }
            next:
                D_8008C84C >>= 1;
                D_8008C858--;
                D_8008C850++;
                if (D_8008C858 == 0) {
                    break;
                }
            }
        } else {
            D_8008C850 += 32;
        }
    } while (--D_8008C854 != 0);
    return -1;
}

void func_8006F00C(VECTOR *in, VECTOR *out, s32 rot) {
    switch (rot) {
    case 0:
        out->vx = in->vx;
        out->vy = in->vy;
        out->vz = in->vz;
        break;
    case 1:
        out->vx = -in->vz;
        out->vy = in->vy;
        out->vz = in->vx;
        break;
    case 2:
        out->vx = -in->vx;
        out->vy = in->vy;
        out->vz = -in->vz;
        break;
    case 3:
        out->vx = in->vz;
        out->vy = in->vy;
        out->vz = -in->vx;
        break;
    }
}

void func_8006F0F0(SegQuery *q, s32 *seg) {
    s32 turns = -q->area->unk16 & 3;

    q->tmp.vx = (seg[0] - q->area->unk10) << 2;
    q->tmp.vy = (seg[1] - q->area->unk12) << 2;
    q->tmp.vz = (seg[2] - q->area->unk14) << 2;
    func_8006F00C(&q->tmp, (VECTOR *)q->a, turns);
    q->tmp.vx = (seg[3] - q->area->unk10) << 2;
    q->tmp.vy = (seg[4] - q->area->unk12) << 2;
    q->tmp.vz = (seg[5] - q->area->unk14) << 2;
    func_8006F00C(&q->tmp, (VECTOR *)q->b, turns);
    q->tmp2.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->tmp2, (Sub8004F1D4 *)&q->alo, turns);
    q->tmp2.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->tmp2, (Sub8004F1D4 *)&q->ahi, turns);
    func_8006EE98((Obj8006FB14 *)&q->alo);
}

void func_8006F2B8(s32 arg0, s32 arg1, s32 arg2, s32 *arg3) {
    gte_ldsxy3(arg0, arg1, arg2);
    gte_nclip();
    gte_stopz(arg3);
}

s32 func_8006F2DC(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 a;
    s32 b;
    s32 c;
    s32 ret;

    func_8006F2B8(arg1, arg2, arg0, &a);
    func_8006F2B8(arg2, arg3, arg0, &b);
    func_8006F2B8(arg3, arg1, arg0, &c);
    ret = 0;
    if ((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0)) {
        ret = 1;
    }
    return ret;
}

s32 func_8006F3C0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 ret;

    func_8006F2B8(arg1, arg2, arg0, &a);
    func_8006F2B8(arg2, arg4, arg0, &b);
    func_8006F2B8(arg4, arg3, arg0, &c);
    func_8006F2B8(arg3, arg1, arg0, &d);
    ret = 0;
    if ((a >= 0 && b >= 0 && c >= 0 && d >= 0) || (a <= 0 && b <= 0 && c <= 0 && d <= 0)) {
        ret = 1;
    }
    return ret;
}

/* FDAT_202's func_80070168: the segment against one collision polygon. */
s32 func_8006F4EC(SVECTOR *verts, CollPoly *poly, s32 *seg, SVECTOR *out) {
    s32 nx;
    s32 ny;
    s32 nz;
    s32 den;
    s32 t;
    s32 q;
    s32 hx;
    s32 hy;
    s32 hz;
    s32 p;
    s32 a;
    s32 b;
    s32 c;
    SVECTOR *v;
    s32 d;
    u32 msk0;
    u32 msk1;
    u32 msk2;
    s32 k;
    u32 e;

    nx = ((s16 *)poly)[1];
    ny = poly->unk4;
    nz = poly->unk6;
    den = nx * seg[3] + ny * seg[4] + nz * seg[5];
    if (den == 0) {
        return 0;
    }
    den >>= 12;
    if (den == 0) {
        den = 1;
    }
    q = nz * seg[2];
    t = -(nx * seg[0] + ny * seg[1] + q + poly->d) >> 12;
    hx = (seg[3] * t) / den + seg[0];
    out->vx = hx;
    if (seg[3] > 0) {
        e = hx - seg[0];
        if ((u32)seg[3] < e) {
            return 0;
        }
    } else {
        e = seg[0] - hx;
        if ((u32)-seg[3] < e) {
            return 0;
        }
    }
    k = q;
    if (q < 0) {
        k = 0;
    }
    k = 0;
    hy = (seg[4] * t) / den + seg[1];
    out->vy = hy;
    k = hy;
    if (hy < 0) {
        k = 0;
    }
    k = 0;
    if (seg[4] > 0) {
        e = hy - seg[1];
        if ((u32)seg[4] < e) {
            return 0;
        }
    } else {
        e = seg[1] - hy;
        if ((u32)-seg[4] < e) {
            return 0;
        }
    }
    hz = (seg[5] * t) / den + seg[2];
    out->vz = hz;
    if (seg[5] > 0) {
        e = hz - seg[2];
        if ((u32)seg[5] < e) {
            return 0;
        }
    } else {
        e = seg[2] - hz;
        if ((u32)-seg[5] < e) {
            return 0;
        }
    }
    switch ((s32)((poly->hdr >> 2) & 3)) {
    case 0:
        p = hz & 0xFFFF;
        p |= hy << 16;
        v = &verts[poly->v0];
        a = (u16)v->vz;
        a |= (u16)v->vy << 16;
        v = &verts[poly->v1];
        b = (u16)v->vz;
        b |= (u16)v->vy << 16;
        v = &verts[poly->v2];
        c = (u16)v->vz;
        c |= (u16)v->vy << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk0 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006F2DC(p, a, b, c);
        }
        k = c;
        if (c < msk0) {
            k = msk0;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vz;
        d |= (u16)v->vy << 16;
        return func_8006F3C0(p, a, b, c, d);
    case 1:
        p = hz & 0xFFFF;
        p |= hx << 16;
        v = &verts[poly->v0];
        a = (u16)v->vz;
        a |= (u16)v->vx << 16;
        v = &verts[poly->v1];
        b = (u16)v->vz;
        b |= (u16)v->vx << 16;
        v = &verts[poly->v2];
        c = (u16)v->vz;
        c |= (u16)v->vx << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk1 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006F2DC(p, a, b, c);
        }
        k = c;
        if (c < msk1) {
            k = msk1;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vz;
        d |= (u16)v->vx << 16;
        return func_8006F3C0(p, a, b, c, d);
    case 2:
        p = hy & 0xFFFF;
        p |= hx << 16;
        v = &verts[poly->v0];
        a = (u16)v->vy;
        a |= (u16)v->vx << 16;
        v = &verts[poly->v1];
        b = (u16)v->vy;
        b |= (u16)v->vx << 16;
        v = &verts[poly->v2];
        c = (u16)v->vy;
        c |= (u16)v->vx << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk2 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006F2DC(p, a, b, c);
        }
        k = c;
        if (c < msk2) {
            k = msk2;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vy;
        d |= (u16)v->vx << 16;
        return func_8006F3C0(p, a, b, c, d);
    default:
        k = p;
        if (p < a) {
            k = a;
        }
        k = 0;
        k = b;
        if (b < c) {
            k = c;
        }
        k = 0;
        k = d;
        if (d < p) {
            k = p;
        }
        k = 0;
        k = p;
        if (p < c) {
            k = c;
        }
        k = 0;
        k = a;
        if (a < b) {
            k = b;
        }
        k = 0;
        k = p;
        if (p < b) {
            k = b;
        }
        k = 0;
        k = a;
        if (a < c) {
            k = c;
        }
        k = 0;
        k = a;
        if (a < 0) {
            k = 0;
        }
        k = 0;
        k = p;
        if (p < 0) {
            k = 0;
        }
        k = 0;
        return k;
    }
    return 0;
}

void *func_8006F95C(s32 *seg, Sub8004F1D4 *out, s32 mask) {
    SegQuery *q = (SegQuery *)Ac1_Scratchpad;
    s32 d;

    func_8006D560(seg, MSCRATCH);
    q->dist = 0x7FFFFFFF;
    q->bpoly = NULL;
    q->meshes = (CollMesh *)D_8008D190;
    q->areaIdx = func_8006EEF0((u32 *)MSCRATCH, D_801DC0F8);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801C40F0[q->areaIdx];
        func_8006F0F0(q, seg);
        q->mesh = &q->meshes[q->area->tmd];
        q->polys = q->mesh->polys;
        if (*(u16 *)q->polys < 0x10) {
            q->b[0] -= q->a[0];
            q->b[1] -= q->a[1];
            q->b[2] -= q->a[2];
            q->cur = (CollPoly *)(q->polys + 0x64);
            q->end = q->gend = q->cur + *(u16 *)q->polys;
            goto walk;
        }
        q->groups = func_8006FDDC(q->polys, q->a, &q->alo);
        if (q->groups != 0) {
            q->b[0] -= q->a[0];
            q->b[1] -= q->a[1];
            q->b[2] -= q->a[2];
            q->cur = (CollPoly *)(q->polys + 0x64);
            q->end = q->cur + *(u16 *)q->polys;
            q->nper = (*(u16 *)q->polys >> 5) + 1;
            do {
                if (q->groups & 1) {
                    q->gend = q->cur + q->nper;
                    if (q->end < q->gend) {
                        q->gend = q->end;
                    }
                walk:
                    do {
                        if ((((u16 *)q->cur)[7] & 7 & mask) == 0
                            && func_8006F4EC(q->mesh->verts, q->cur, q->a, &q->hit) != 0) {
                            d = (q->a[0] >= q->hit.vx ? q->a[0] - q->hit.vx : q->hit.vx - q->a[0])
                                + (q->a[1] >= q->hit.vy ? q->a[1] - q->hit.vy : q->hit.vy - q->a[1])
                                + (q->a[2] >= q->hit.vz ? q->a[2] - q->hit.vz : q->hit.vz - q->a[2]);
                            if (d < q->dist) {
                                q->dist = d;
                                q->best = q->hit;
                                q->barea = q->area;
                                q->bpoly = q->cur;
                                q->bmesh = q->mesh;
                            }
                        }
                        q->cur++;
                    } while (q->cur < q->gend);
                } else {
                    q->cur += q->nper;
                }
                q->groups >>= 1;
            } while (q->cur < q->end);
        }
        q->areaIdx = func_8006EEF0(NULL);
    }
    if (q->bpoly != NULL) {
        func_8006EDB4((Sub8004F1D4 *)&q->best, (Sub8004F1D4 *)&q->hit, q->barea->unk16);
        out->unk0 = q->barea->unk10 + (q->hit.vx >> 2);
        out->unk2 = q->barea->unk12 + (q->hit.vy >> 2);
        out->unk4 = q->barea->unk14 + (q->hit.vz >> 2);
        ((BoxHit *)D_801DC0FC)->poly = q->bpoly;
        ((BoxHit *)D_801DC0FC)->area = q->barea;
        return D_801DC0FC;
    }
    return NULL;
}

s32 func_8006FD84(Obj8006FD84 *arg0, u32 arg1, u32 arg2, u32 arg3) {
    if (arg1 < 8 && arg2 < 8 && arg3 < 8) {
        return arg0->unk4[arg1] & arg0->unk24[arg2] & arg0->unk44[arg3];
    }
    return 0;
}

u32 func_8006FDDC(Obj8006FD84 *g, s32 *a, SVECTOR *box) {
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 z0;
    s32 z1;
    s32 w;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 adx;
    s32 ady;
    s32 adz;
    s32 ex;
    s32 ey;
    s32 ez;
    s32 sx;
    s32 sy;
    s32 sz;
    s32 m;
    s32 axis;
    s32 n;
    s32 k;
    u32 mask;

    x0 = a[0] - box[0].vx;
    x1 = a[3] - box[0].vx;
    w = box[1].vx - box[0].vx;
    if (w == 0) {
        x1 = 0;
        x0 = 0;
    } else {
        x0 = (x0 * 8) / w;
        x1 = (x1 * 8) / w;
    }
    y0 = a[1] - box[0].vy;
    y1 = a[4] - box[0].vy;
    w = box[1].vy - box[0].vy;
    if (w == 0) {
        y1 = 0;
        y0 = 0;
    } else {
        y0 = (y0 * 8) / w;
        y1 = (y1 * 8) / w;
    }
    z0 = a[2] - box[0].vz;
    z1 = a[5] - box[0].vz;
    w = box[1].vz - box[0].vz;
    if (w == 0) {
        z1 = 0;
        z0 = 0;
    } else {
        z0 = (z0 * 8) / w;
        z1 = (z1 * 8) / w;
    }
    dx = x1 - x0;
    if (dx > 0) {
        adx = dx;
        sx = 1;
    } else {
        adx = -dx;
        sx = -1;
    }
    dy = y1 - y0;
    if (dy > 0) {
        ady = dy;
        sy = 1;
    } else {
        ady = -dy;
        sy = -1;
    }
    dz = z1 - z0;
    if (dz > 0) {
        adz = dz;
        sz = 1;
    } else {
        adz = -dz;
        sz = -1;
    }
    m = adx;
    axis = 0;
    if (m < ady) {
        m = ady;
        axis = 1;
    }
    if (m < adz) {
        m = adz;
        axis = 2;
    }
    ez = m >> 1;
    ey = ez;
    ex = ez;
    n = m;
    if (m > 0) {
        switch (axis) {
        case 0:
            if (x0 < 0) {
                k = -x0;
                x0 = 0;
            clip0:
                y0 += (dy * k) / m;
                z0 += (dz * k) / m;
                n -= k;
            } else if (x0 >= 8) {
                k = x0 - 7;
                x0 = 7;
                goto clip0;
            }
            if (x1 < 0) {
                n += x1;
            } else if (x1 >= 8) {
                n = 7 - x1 + n;
            }
            break;
        case 1:
            if (y0 < 0) {
                k = -y0;
                y0 = 0;
            clip1:
                x0 += (dx * k) / m;
                z0 += (dz * k) / m;
                n -= k;
            } else if (y0 >= 8) {
                k = y0 - 7;
                y0 = 7;
                goto clip1;
            }
            if (y1 < 0) {
                n += y1;
            } else if (y1 >= 8) {
                n = 7 - y1 + n;
            }
            break;
        case 2:
            if (z0 < 0) {
                k = -z0;
                z0 = 0;
            clip2:
                x0 += (dx * k) / m;
                y0 += (dy * k) / m;
                n -= k;
            } else if (z0 >= 8) {
                k = z0 - 7;
                z0 = 7;
                goto clip2;
            }
            if (z1 < 0) {
                n += z1;
            } else if (z1 >= 8) {
                n = 7 - z1 + n;
            }
            break;
        }
    }
    mask = 0;
    for (;;) {
        mask |= func_8006FD84(g, x0, y0, z0);
        mask |= func_8006FD84(g, x0 + sx, y0, z0);
        mask |= func_8006FD84(g, x0, y0 + sy, z0);
        mask |= func_8006FD84(g, x0, y0, z0 + sz);
        if (n-- <= 0) {
            break;
        }
        ex -= adx;
        if (ex <= 0) {
            x0 += sx;
            ex += m;
        }
        ey -= ady;
        if (ey <= 0) {
            y0 += sy;
            ey += m;
        }
        ez -= adz;
        if (ez <= 0) {
            z0 += sz;
            ez += m;
        }
    }
    return mask;
}

Target *func_800702B4(uptr arg0, uptr arg1, SVECTOR *out, s32 arg3, s32 mask) {
    Target *t;
    Target *p;

    func_8006E85C(arg0, arg1, arg3);
    if (arg3 != -1) {
        t = func_8006CF38(mask);
        if (t == NULL) {
            return NULL;
        }
        if (out != NULL) {
            *out = t->unk14;
        }
        return t;
    } else {
        for (p = D_801DC0FC; p->obj != NULL; p++) {
            if (!((p->obj->flags & 7) & mask)) {
                return p;
            }
        }
    }
    return NULL;
}

Target *func_80070398(SVECTOR *c, s32 w, s32 h, SVECTOR *dir, SVECTOR *out, s32 arg5, s32 mask) {
    SVECTOR box[2];
    SVECTOR v;
    SVECTOR hit;
    Target *t;

    box[0].vx = c->vx - w;
    box[1].vx = c->vx + w;
    box[0].vz = c->vz - w;
    box[1].vz = c->vz + w;
    box[0].vy = c->vy - h;
    box[1].vy = c->vy;
    if (dir != NULL) {
        v.vx = dir->vx << 2;
        v.vy = dir->vy << 2;
        v.vz = dir->vz << 2;
        t = func_800702B4((uptr)box, (uptr)&v, &hit, arg5, mask);
        out->vx = hit.vx >= 0 ? (u32)(hit.vx + 3) >> 2 : -((-hit.vx + 3) >> 2);
        out->vy = hit.vy >= 0 ? (u32)(hit.vy + 3) >> 2 : -((-hit.vy + 3) >> 2);
        out->vz = hit.vz >= 0 ? (u32)(hit.vz + 3) >> 2 : -((-hit.vz + 3) >> 2);
    } else {
        t = func_800702B4((uptr)box, 0, NULL, arg5, mask);
    }
    return t;
}

void func_8007050C(Obj80071188 *arg0, s16 *arg1, s16 *arg2) {
    s32 base;
    Elem80071188 *e;

    base = *arg0->unk8;
    e = (Elem80071188 *)((arg0->unk0->unkC[(arg0->unk0->unk0 >> 6) & 3] & 0x7FF8) + base);
    *arg1 = arg0->unk4->unk12 + ((s16)e->unk2 >> 2);
    e = (Elem80071188 *)((arg0->unk0->unkC[(arg0->unk0->unk0 >> 12) & 3] & 0x7FF8) + base);
    *arg2 = arg0->unk4->unk12 + ((s16)e->unk2 >> 2);
}

void func_800705A4(long sxy0, long sxy1, long sxy2, long *opz) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_800705C8(Obj80070994 *arg0, s32 x, s32 z) {
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches */
    CollQuery *q = (CollQuery *)arg0;
    s32 y;
    s32 p;

    y = -(q->unk10E * x + q->unk110 * z + q->poly.d) / q->unk10C;
    p = z & 0xFFFF;
    p |= x << 16;
    if (y < q->unk112 || q->unk114 < y) {
        return;
    }
    if (q->poly.i0_0 == 1) {
        func_800705A4(*(s32 *)q->corner[0], *(s32 *)q->corner[1], p, &q->side[0]);
        func_800705A4(*(s32 *)q->corner[2], *(s32 *)q->corner[0], p, &q->side[1]);
        if (q->poly.v3 == 0xFFF) {
            func_800705A4(*(s32 *)q->corner[1], *(s32 *)q->corner[2], p, &q->side[2]);
            if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0)
                || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0)) {
                goto record;
            }
            return;
        } else {
            func_800705A4(*(s32 *)q->corner[1], *(s32 *)q->corner[3], p, &q->side[2]);
            func_800705A4(*(s32 *)q->corner[3], *(s32 *)q->corner[2], p, &q->side[3]);
            if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0 && q->side[3] >= 0)
                || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0 && q->side[3] <= 0)) {
                goto record;
            }
            return;
        }
    }
record:
    q->out->unkC.vy = q->area->unk12 + (y >> 2);
    q->out->unkC.vx = x;
    q->out->unkC.vz = z;
    q->out->area = q->area;
    q->out->poly = q->cur;
    q->out->mesh = q->mesh;
    q->out++;
}

void func_80070848(s32 arg0, Obj80070994 *arg1) {
    CollQuery *q = (CollQuery *)arg1;
    s32 x0;
    s32 z0;
    s32 x1;
    s32 z1;

    q->corner[0][0] = q->v[0]->vz;
    q->corner[0][1] = q->v[0]->vx;
    q->corner[1][0] = q->v[1]->vz;
    q->corner[1][1] = q->v[1]->vx;
    q->corner[2][0] = q->v[2]->vz;
    q->corner[2][1] = q->v[2]->vx;
    if (q->poly.v3 != 0xFFF) {
        q->corner[3][0] = q->v[3]->vz;
        q->corner[3][1] = q->v[3]->vx;
    }
    q->unk10C = q->poly.unk4;
    q->unk10E = q->poly.hdr >> 16;
    q->unk110 = q->poly.unk6;
    q->unk112 = q->lo[1];
    q->unk114 = q->hi[1];
    x0 = q->lo[0];
    z0 = q->lo[2];
    x1 = q->hi[0];
    z1 = q->hi[2];
    func_800705C8(arg1, (s16)x0, (s16)z0);
    func_800705C8(arg1, (s16)x1, (s16)z0);
    func_800705C8(arg1, (s16)x0, (s16)z1);
    func_800705C8(arg1, (s16)x1, (s16)z1);
}

void func_80070994(Obj80070994 *arg0) {
    s32 base;

    base = *arg0->unk94;
    arg0->unkC0[0] = (Sub8004DE88 *)(base + (arg0->unkA8 & 0x7FF8));
    arg0->unkC0[1] = (Sub8004DE88 *)(base + ((arg0->unkA8 >> 16) & 0x7FF8));
    arg0->unkC0[2] = (Sub8004DE88 *)(base + (arg0->unkAC & 0x7FF8));
    if (arg0->unk9C & 1) {
        arg0->unkC0[3] = (Sub8004DE88 *)(base + ((arg0->unkAC >> 16) & 0x7FF8));
    }
    if (func_8006E380(arg0->unk5C, arg0->unk68, arg0->unkC0[(arg0->unk9C >> 4) & 3]->unk0, arg0->unkC0[(arg0->unk9C >> 10) & 3]->unk0)
        && func_8006E380(arg0->unk60, arg0->unk6C, arg0->unkC0[(arg0->unk9C >> 6) & 3]->unk2, arg0->unkC0[(arg0->unk9C >> 12) & 3]->unk2)
        && func_8006E380(arg0->unk64, arg0->unk70, arg0->unkC0[(arg0->unk9C >> 8) & 3]->unk4, arg0->unkC0[(arg0->unk9C >> 14) & 3]->unk4)) {
        func_80070848(base, arg0);
    }
}

void func_80070AEC(Obj80070994 *arg0) {
    CollQuery *q = (CollQuery *)arg0;

    do {
        if (q->groups & 1) {
            q->gend = q->cur + q->nper;
            if (q->end < q->gend) {
                q->gend = q->end;
            }
            do {
                if ((q->dir <= 0 || q->cur->unk4 > 0) && (q->dir >= 0 || q->cur->unk4 < 0)) {
                    q->poly = *q->cur;
                    func_80070994((Obj80070994 *)q);
                }
                q->cur++;
            } while (q->cur < q->gend);
        } else {
            q->cur += q->nper;
        }
        q->groups >>= 1;
    } while (q->cur < q->end);
}

void func_80070C38(Obj800718B4 *arg0) {
    s32 a;
    s32 b;

    a = arg0->unk0;
    b = arg0->unkC;
    if (b < a) {
        arg0->unk0 = b;
        arg0->unkC = (s16)a;
    }
    a = arg0->unk8;
    b = arg0->unk14;
    if (b < a) {
        arg0->unk8 = b;
        arg0->unk14 = (s16)a;
    }
}

void func_80070C88(CollQuery *q, SVECTOR *box) {
    s32 turns = -q->area->unk16 & 3;

    q->tmp.vx = (box[0].vx - q->area->unk10) << 2;
    q->tmp.vy = (box[0].vy - q->area->unk12) << 2;
    q->tmp.vz = (box[0].vz - q->area->unk14) << 2;
    func_8006F00C(&q->tmp, (VECTOR *)q->lo, turns);
    q->tmp.vx = (box[1].vx - q->area->unk10) << 2;
    q->tmp.vy = (box[1].vy - q->area->unk12) << 2;
    q->tmp.vz = (box[1].vz - q->area->unk14) << 2;
    func_8006F00C(&q->tmp, (VECTOR *)q->hi, turns);
    func_80070C38((Obj800718B4 *)q->lo);
    q->tmp2.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->tmp2, (Sub8004F1D4 *)&q->alo, turns);
    q->tmp2.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006EDB4((Sub8004F1D4 *)&q->tmp2, (Sub8004F1D4 *)&q->ahi, turns);
    func_8006EE98((Obj8006FB14 *)&q->alo);
}

s32 func_80070E60(uptr arg0, s32 arg1) {
    CollQuery *q = CSCRATCH;

    func_8006D394((SVECTOR *)arg0, MSCRATCH);
    q->out = (struct BoxHit *)D_801DC0FC;
    q->dir = arg1;
    q->meshes = (CollMesh *)D_8008D190;
    q->areaIdx = func_8006EEF0((u32 *)MSCRATCH, D_801DC0F8);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801C40F0[q->areaIdx];
        if (func_8006E380(((SVECTOR *)arg0)[0].vx, ((SVECTOR *)arg0)[1].vx, q->area->unk18, q->area->unk20) != 0
            && func_8006E380(((SVECTOR *)arg0)[0].vy, ((SVECTOR *)arg0)[1].vy, q->area->unk1A, q->area->unk22) != 0
            && func_8006E380(((SVECTOR *)arg0)[0].vz, ((SVECTOR *)arg0)[1].vz, q->area->unk1C, q->area->unk24) != 0) {
            func_80070C88(q, (SVECTOR *)arg0);
            q->mesh = &q->meshes[q->area->tmd];
            q->polys = q->mesh->polys;
            q->groups = func_8006EB24((s32 *)(q->polys + 4), q->lo[0] - q->alo.vx,
                                             q->hi[0] - q->alo.vx, q->ahi.vx - q->alo.vx);
            q->groups &= func_8006EB24((s32 *)(q->polys + 0x24), q->lo[1] - q->alo.vy,
                                              q->hi[1] - q->alo.vy, q->ahi.vy - q->alo.vy);
            q->groups &= func_8006EB24((s32 *)(q->polys + 0x44), q->lo[2] - q->alo.vz,
                                              q->hi[2] - q->alo.vz, q->ahi.vz - q->alo.vz);
            if (q->groups != 0) {
                q->cur = (CollPoly *)(q->polys + 0x64);
                q->end = q->cur + *(u16 *)q->polys;
                q->nper = (*(u16 *)q->polys >> 5) + 1;
                func_80070AEC((Obj80070994 *)q);
            }
        }
        q->areaIdx = func_8006EEF0(NULL);
    }
    q->out->poly = NULL;
    return q->out != (struct BoxHit *)D_801DC0FC;
}

Elem80071148 *func_800710D0(s32 arg0) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801DC0FC;
    Target *r = NULL;

    while (t->obj != NULL) {
        if (!((t->obj->flags & 7) & arg0)) {
            if (t->d.vy < best) {
                best = t->d.vy;
                r = t;
            }
        }
        t++;
    }
    return (Elem80071148 *)r;
}

Elem80071148 *func_80071148(uptr arg0, s32 arg1) {
    Elem80071148 *p;

    if (func_80070E60(arg0, 1) != 0) {
        p = func_800710D0(arg1);
        if (p != NULL) {
            return p;
        }
        return NULL;
    }
    return NULL;
}

void func_80071198(u8 *data, u32 size) {
    u32 *s;
    u32 *d;
    u32 *row;
    s32 n;
    s32 i;
    s32 j;
    Area *a;
    u8 *p;
    u8 *q;
    u16 *heap;
    u32 flags;
    u32 w;
    s32 c0;
    s32 c1;

    D_801DC0F4 = 0;
    func_8006CEC0();
    p = data;
    size = (size + 3) & ~3;
    n = (size - 0x6800) >> 2;
    q = p + 0x6800;
    s = (u32 *)q + n;
    d = D_801CC0F0 + n;
    while (--n != -1) {
        *--d = *--s;
    }
    data = p + 0x6800;
    row = D_801CC0F0;
    n = 0x200;
    do {
        data -= 0x34;
        row -= 16;
        s = (u32 *)(data + 0x34);
        d = row + 13;
        j = 13;
        do {
            *--d = *--s;
        } while (--j != 0);
    } while (--n != 0);
    a = (Area *)D_801C40F0;
    p = (u8 *)a;
    heap = (u16 *)D_801CC0F0;
    for (i = 0; i < 0x200; a++, i++) {
        p += 0x28;
        flags = *(u32 *)p;
        p += 4;
        w = *(u32 *)p;
        p += 4;
        c0 = *p;
        p += 1;
        c1 = *p;
        p += 0xF;
        a->flags = flags;
        a->unk34 = w;
        if (a->flags & 0x8000) {
            a->unk34 = (w & ~0xFFF) | (((w & 0xFFF) * (w & 0xFFF)) >> 12);
        }
        a->unk3C = c0;
        a->kind = c1;
        if (a->unk6 != -1 && a->tmd != -1) {
            a->links = heap;
            heap += a->nlinks + a->unkE;
            a->unk16 = ((u16)a->unk16 >> 10) & 3;
            if (c0 == 0) {
                a->unk38 = NULL;
            } else {
                a->unk38 = heap;
                heap += c0;
            }
            func_8006D0DC((a->flags & 0x200) ? (Obj8006D0DC *)&a->unk18 : (Obj8006D0DC *)a, i);
            D_801DC0F4 = i + 1;
            a->ops = NULL;
        } else {
            a->unk6 = -1;
            a->ops = NULL;
            a->links = NULL;
        }
    }
    D_801DC0F8 = (D_801DC0F4 + 31) / 32;
    D_801DC0F0 = (void *)(((u32)heap + 3) & ~3);
    a = (Area *)D_801C40F0;
    for (i = 0x200; i != 0; a++, i--) {
        if (a->unk6 != -1) {
            if (a->kind != 0xFF) {
                ((MapOps *)D_8019B484)->area[a->kind](a);
            }
            if (a->flags & 0x200) {
                a->unk0 = a->unk18;
                a->unk2 = a->unk1A;
                a->unk4 = a->unk1C;
                a->unk8 = a->unk20;
                a->unkA = a->unk22;
                a->unkC = a->unk24;
            }
        }
    }
}

Task *func_800714A4(s32 size) {
    u8 unused[0x90]; /* retail keeps a 0x90-byte frame it never touches */
    void * __ptr32 *pp = (void * __ptr32 *)&D_801DC0F0;
    Task *t = *pp;

    *pp = (u8 *)t + ((size + 0x13) & ~3);
    t->func = NULL;
    t->unk4 = NULL;
    t->pos = D_80039C78;
    return t;
}

void func_80071504(Obj80072180 *arg0) {
    Obj80072180 *parent = arg0->unk2C;

    arg0->unk10.unk0 += parent->unk8.unk0;
    arg0->unk10.unk2 += parent->unk8.unk2;
    arg0->unk10.unk4 += parent->unk8.unk4;
    arg0->unk0.unk0 += parent->unk8.unk0;
    arg0->unk0.unk2 += parent->unk8.unk2;
    arg0->unk0.unk4 += parent->unk8.unk4;
    arg0->unk8.unk0 += parent->unk8.unk0;
    arg0->unk8.unk2 += parent->unk8.unk2;
    arg0->unk8.unk4 += parent->unk8.unk4;
    arg0->unk18.unk0 += parent->unk8.unk0;
    arg0->unk18.unk2 += parent->unk8.unk2;
    arg0->unk18.unk4 += parent->unk8.unk4;
    arg0->unk20.unk0 += parent->unk8.unk0;
    arg0->unk20.unk2 += parent->unk8.unk2;
    arg0->unk20.unk4 += parent->unk8.unk4;
}

s32 func_80071638(Area *area, SVECTOR *box, SVECTOR *dir, s32 mode) {
    BoxObj *q = (BoxObj *)Ac1_Scratchpad;

    if (func_8006E380(box[0].vx, box[1].vx, area->unk18, area->unk20) == 0) {
        return 0;
    }
    if (func_8006E380(box[0].vy, box[1].vy, area->unk1A, area->unk22) == 0) {
        return 0;
    }
    if (func_8006E380(box[0].vz, box[1].vz, area->unk1C, area->unk24) == 0) {
        return 0;
    }
    q->out = (BoxHit *)D_801DC0FC;
    q->mode = mode;
    q->meshes = (CollMesh *)D_8008D190;
    q->area = area;
    if (dir == NULL) {
        q->dir = NULL;
    } else {
        q->dir = (SVECTOR *)q->unk58;
    }
    func_8006EBC0(q, box, dir);
    q->mesh = &q->meshes[q->area->tmd];
    q->polys = q->mesh->polys;
    q->groups = func_8006EB24((s32 *)(q->polys + 4), q->lo.vx - q->alo.vx, q->hi.vx - q->alo.vx,
                              q->ahi.vx - q->alo.vx);
    q->groups &= func_8006EB24((s32 *)(q->polys + 0x24), q->lo.vy - q->alo.vy, q->hi.vy - q->alo.vy,
                               q->ahi.vy - q->alo.vy);
    q->groups &= func_8006EB24((s32 *)(q->polys + 0x44), q->lo.vz - q->alo.vz, q->hi.vz - q->alo.vz,
                               q->ahi.vz - q->alo.vz);
    if (q->groups != 0) {
        q->cur = (CollPoly *)(q->polys + 0x64);
        q->end = q->cur + *(u16 *)q->polys;
        q->nper = (*(u16 *)q->polys >> 5) + 1;
        func_8006E410(q);
    }
    q->out->poly = NULL;
    return q->out != (BoxHit *)D_801DC0FC;
}

/* Moves a lift (an area with a velocity in its handler block): each actor its box touches, before or
   after the move, is pushed along with it (func_800736CC); then its corners and box move and it is
   linked back in. */
void func_800718CC(Area *a) {
    SVECTOR pos0;
    SVECTOR pos1;
    SBox box0;
    SBox box1;
    SBox box;
    SVECTOR d;
    SVECTOR v;
    AreaOps *m;
    s32 idx;
    Actor *t;
    s32 i;

    idx = a - (Area *)D_801C40F0;
    m = a->ops;
    func_8006D1A0((Obj8006D0DC *)a, idx);
    pos0 = *(SVECTOR *)&a->unk10;
    pos1 = pos0;
    pos1.vx += m->vel.vx;
    pos1.vy += m->vel.vy;
    pos1.vz += m->vel.vz;
    box0 = *(SBox *)&a->unk18;
    box1 = box0;
    box1.lo.vx += m->vel.vx;
    box1.hi.vx += m->vel.vx;
    box1.lo.vy += m->vel.vy;
    box1.hi.vy += m->vel.vy;
    box1.lo.vz += m->vel.vz;
    box1.hi.vz += m->vel.vz;
    t = (Actor *)D_8019B550;
    i = 2;
    do {
        if (t->rec != NULL && t->width != 0 && !(t->rec->flags & 4)) {
            box.lo.vx = t->unk8.vx - t->width;
            box.hi.vx = t->unk8.vx + t->width;
            box.lo.vz = t->unk8.vz - t->width;
            box.hi.vz = t->unk8.vz + t->width;
            box.lo.vy = t->unk8.vy - t->height;
            box.hi.vy = t->unk8.vy + 0x18;
            *(SVECTOR *)&a->unk10 = pos0;
            *(SBox *)&a->unk18 = box0;
            if (func_80071638(a, &box.lo, NULL, 0) != 0) {
            hit:
                v = m->vel;
                func_800736CC((Obj800732FC *)t, (Sub8004F1D4 *)&t->unk8, (Sub8004DE88 *)&d, (Sub8004DE88 *)&v);
                t->unk8.vx = d.vx;
                t->unk8.vy = d.vy;
                t->unk8.vz = d.vz;
            } else {
                *(SVECTOR *)&a->unk10 = pos1;
                *(SBox *)&a->unk18 = box1;
                if (func_80071638(a, &box.lo, NULL, 0) != 0) {
                    goto hit;
                }
            }
        }
        t++;
    } while (--i != 0);
    *(SVECTOR *)&a->unk10 = pos1;
    *(SBox *)&a->unk18 = box1;
    a->unk0 += m->vel.vx;
    a->unk2 += m->vel.vy;
    a->unk4 += m->vel.vz;
    a->unk8 += m->vel.vx;
    a->unkA += m->vel.vy;
    a->unkC += m->vel.vz;
    func_8006D0DC((Obj8006D0DC *)a, idx);
}

/* Moves a lift that can be stopped (func_800718CC's sibling): each actor its box touches is pushed
   along (func_800736CC) and recorded; one it can't carry at least half the way, or that moves against
   the lift, puts the lift back and the call returns 0. Otherwise the actors take their new positions,
   its corners and box move, and it returns 1. */
s32 func_80071D84(Area *a) {
    SVECTOR pos0;
    SVECTOR pos1;
    SBox box0;
    SBox box1;
    struct {
        Actor *t;
        Vec3s pos;
    } rec[2], *r;
    SBox box;
    SVECTOR d;
    SVECTOR v;
    AreaOps *m;
    Actor *t;
    Actor *q;
    s32 i;
    s32 k;
    s32 ax;
    u16 up;
    s32 ay;
    s32 idx;
    s32 ret;
    s16 o;

    idx = a - (Area *)D_801C40F0;
    m = a->ops;
    func_8006D1A0((Obj8006D0DC *)a, idx);
    pos0 = *(SVECTOR *)&a->unk10;
    pos1 = pos0;
    pos1.vx += m->vel.vx;
    pos1.vy += m->vel.vy;
    pos1.vz += m->vel.vz;
    box0 = *(SBox *)&a->unk18;
    box1 = box0;
    box1.lo.vx += m->vel.vx;
    box1.hi.vx += m->vel.vx;
    box1.lo.vy += m->vel.vy;
    box1.hi.vy += m->vel.vy;
    box1.lo.vz += m->vel.vz;
    box1.hi.vz += m->vel.vz;
    ret = 1;
    o = 0;
    ax = abs(m->vel.vx);
    ay = abs(m->vel.vy);
    if (m->vel.vy >= -0xF) {
        up = m->vel.vy + 0x10;
    } else {
        up = 0x10;
        o = (m->vel.vy >> 1) - 8;
    }
    r = rec;
    t = (Actor *)D_8019B550;
    i = 2;
    do {
        if (t->rec != NULL && t->width != 0 && !(t->rec->flags & 4)) {
            box.lo.vx = t->unk8.vx - t->width;
            box.hi.vx = t->unk8.vx + t->width;
            box.lo.vz = t->unk8.vz - t->width;
            box.hi.vz = t->unk8.vz + t->width;
            box.lo.vy = t->unk8.vy - t->height - 0x32;
            box.hi.vy = t->unk8.vy + o;
            *(SVECTOR *)&a->unk10 = pos1;
            *(SBox *)&a->unk18 = box1;
            if (func_80071638(a, &box.lo, NULL, 0) != 0) {
                v = m->vel;
                t->height += 0x32;
                k = func_800736CC((Obj800732FC *)t, (Sub8004F1D4 *)&t->unk8, (Sub8004DE88 *)&r->pos, (Sub8004DE88 *)&v);
                t->height -= 0x32;
                if (k != 0) {
                    if (abs(v.vx) * 2 < ax || abs(v.vy) * 2 < ay || abs(v.vz) * 2 < ax) {
                    revert:
                        ret = 0;
                        *(SVECTOR *)&a->unk10 = pos0;
                        *(SBox *)&a->unk18 = box0;
                        goto end;
                    }
                    if (m->vel.vy > 0 && v.vy < 0) {
                        goto revert;
                    }
                    if (m->vel.vy < 0 && v.vy > 0) {
                        goto revert;
                    }
                }
                r->t = t;
                r++;
            } else {
                *(SVECTOR *)&a->unk10 = pos0;
                *(SBox *)&a->unk18 = box0;
                box.hi.vy += up;
                if (func_80071638(a, &box.lo, NULL, 0) != 0) {
                    v = m->vel;
                    func_800736CC((Obj800732FC *)t, (Sub8004F1D4 *)&t->unk8, (Sub8004DE88 *)&r->pos, (Sub8004DE88 *)&v);
                    r->t = t;
                    r++;
                }
            }
        }
        t++;
    } while (--i != 0);
    r->t = NULL;
    r = rec;
    while (r->t != NULL) {
        q = r->t;
        q->unk8.vx = r->pos.x;
        q->unk8.vy = r->pos.y;
        q->unk8.vz = r->pos.z;
        r++;
    }
    *(SVECTOR *)&a->unk10 = pos1;
    *(SBox *)&a->unk18 = box1;
    a->unk0 += m->vel.vx;
    a->unk2 += m->vel.vy;
    a->unk4 += m->vel.vz;
    a->unk8 += m->vel.vx;
    a->unkA += m->vel.vy;
    a->unkC += m->vel.vz;
end:
    func_8006D0DC((Obj8006D0DC *)a, idx);
    return ret;
}

void func_80072460(void) {
    Elem8006DC20 *p;
    s32 i;

    p = D_801C40F0;
    i = D_801DC0F4;
    do {
        p->unk2C = NULL;
        i--;
        p++;
    } while (i != 0);
}

void func_80072488(void) {
    Elem8006DC20 *p;
    s32 i;

    i = D_801DC0F4;
    p = D_801C40F0;
    do {
        if (p->unk2C != NULL && p->unk2C->unk0 != NULL) {
            p->unk2C->unk0(p);
        }
        i--;
        p++;
    } while (i != 0);
}

/* Lists the active map objects (D_80194A70[], 0x200) that take part in hit tests (no bit 14). */
void func_800724F4(void) {
    MapObj *p = (MapObj *)D_80194A70;
    MapObj * __ptr32 *list = (MapObj * __ptr32 *)((u8 *)p + 0x6800);
    s32 i = 0x200;

    D_8019B470 = 0;
    do {
        if (p->pos.pad != -1 && !(p->unk1C & 0x4000)) {
            (*(u16 *)((u8 *)D_80194A70 + 0x6A00))++;
            *list++ = p;
        }
        p++;
    } while (--i != 0);
}

void func_8007256C(u16 *arg0) {
    MapObj *o;
    u16 *src;
    s32 i;
    s32 j;
    u16 *d;
    Elem8007334C *k;
    void (*fn)();

    o = (MapObj *)D_80194A70;
    i = 0x200;
    src = arg0;
    do {
        o->pos = *(SVECTOR *)src;
        src += 4;
        o->rot = *(SVECTOR *)src;
        src += 4;
        d = o->unk22;
        j = 8;
        do {
            *d++ = *src++;
        } while (--j != 0);
        o->unk18 = 0;
        o->unk19 = 0;
        o->unk1A = 0;
        o->unk10 = 0;
        o->unk14 = 0;
        if (o->pos.pad != -1) {
            k = &D_80194770[o->pos.pad];
            o->unk1C = k->unk0;
            o->unk1E = k->unk2;
            o->unk20 = k->unk4;
            fn = ((MapOps *)D_8019B484)->init[o->pos.pad];
            if (fn != NULL) {
                fn(o);
            }
        } else {
            o->unk1C = 0xC000;
        }
        o++;
    } while (--i != 0);
    func_800724F4();
}

void func_800726D0(s32 *arg0) {
    Elem8007334C *e = D_80194770;
    s32 n = *arg0++;
    u16 *p = (u16 *)arg0;

    while (--n != -1) {
        u16 *q;
        s32 i;

        e->unk0 = *p++;
        i = 8;
        q = e->unk8;
        e->unk2 = *p++;
        e->unk4 = *p++;
        e->unk6 = *p++;
        do {
            *q++ = *p++;
        } while (--i != 0);
        e++;
    }
}

/* The first active map object (D_8019F308[], skipping arg0) whose box meets the arg2-wide, arg3-tall\n   one at arg1 (func_80012794); with an output arg4, the last such, a solid one (unk1C bit 13)\n   putting arg1 and arg4 back as they were. */
uptr func_8007275C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4) {
    MapObj * __ptr32 *list;
    MapObj *p;
    MapObj *best;
    SVECTOR pos;
    SVECTOR out;
    s32 i;

    best = NULL;
    list = (MapObj * __ptr32 *)D_8019B270;
    pos = *(SVECTOR *)arg1;
    i = (s16)D_8019B470;
#ifdef AC_NATIVE
    if (arg4 != 0) {
        out = *(SVECTOR *)arg4;
    }
#else
    out = *(SVECTOR *)arg4;
#endif
    while (--i != -1) {
        p = *list++;
        if ((uptr)p == (uptr)arg0) {
            continue;
        }
        if (func_80012794(arg1, arg2, arg3, arg4, (u8 *)p, p->unk1E, p->unk20) == 0) {
            continue;
        }
        if (arg4 == 0) {
            return (uptr)p;
        }
        if (p->unk1C & 0x2000) {
            *(SVECTOR *)arg1 = pos;
            *(SVECTOR *)arg4 = out;
        } else {
            pos = *(SVECTOR *)arg1;
#ifdef AC_NATIVE
            if (arg4 != 0) {
                out = *(SVECTOR *)arg4;
            }
#else
            out = *(SVECTOR *)arg4;
#endif
        }
        best = p;
    }
    return (uptr)best;
}

/* FDAT_202's func_80073598 for this unit's list: the first listed position (D_8019B270[D_8019B470])
   other than skip that func_80012E5C takes, or 0. */
uptr func_8007291C(uptr skip, uptr arg1, uptr arg2, Sub8004F1D4 *arg3) {
    ListPos * __ptr32 *list;
    ListPos *p;
    s32 i;

    list = D_8019B270;
    i = D_8019B470;
    for (i--; i != -1; i--) {
        p = *list++;
        if ((uptr)p != skip && func_80012E5C(arg1, arg2, arg3, &p->pos, p->unk1E, p->unk20) != 0) {
            return (uptr)p;
        }
    }
    return 0;
}

u32 *func_800729F8(s32 size) {
    u8 unused[0x28]; /* retail keeps a 0x28-byte frame it never touches */
    void * __ptr32 *pp = (void * __ptr32 *)&D_801DC0F0;
    u32 *p = *pp;

    *pp = (u8 *)p + ((size + 0xB) & ~3);
    p[0] = 0;
    p[1] = 0;
    return p;
}

void func_80072A30(void) {
    Elem80072A30 *p;
    s32 i;

    i = 0x200;
    p = D_80194A70;
    do {
        if (p->unk14 != NULL && p->unk14->unk0 != NULL) {
            p->unk14->unk0(p);
        }
        i--;
        p++;
    } while (i != 0);
}

u16 func_80072A98(void) {
    return func_8001628C();
}

s32 func_80072AB8(s32 arg0) {
    return (func_8001628C() & 0xFFFF) - (arg0 & 0xFFFF);
}

/* FDAT_202's func_80073958 for the actors after the two players, with a count of 0 (so the loop
   only ends when the counter wraps). */
void func_80072AEC(void) {
    Actor *a = (Actor *)&D_8019B550[0xB8];
    s32 i = 0;

    do {
        a->think = NULL;
        a->unk50 = NULL;
        a->unk54 = NULL;
        a->unk58 = NULL;
        a->unk5C = NULL;
        a++;
    } while (--i != 0);
}

void func_80072B20(s32 arg0) {
    D_8019D844 = arg0;
}

void func_80072B30(s32 arg0) {
    D_8019D848 = arg0;
}

void func_80072B40(BlockSlot *slot, s32 *src, s32 i) {
    s32 n = *src;
    EngGlobals *g;

    func_8002A480(D_8019D830, src + 1, n);
    g = (EngGlobals *)&D_8019D830;
    slot->data = (u16 *)g->heap;
    slot->unk0 = slot->data[2] >> 2;
    slot->unk2 = slot->data[3] >> 2;
    slot->unk4 = i;
    g->heap += (n + 3) >> 2;
}

/* FDAT_202's func_80073B74 for this unit's two records (D_8019B4F8), from the data's second 20
   halfwords on. */
void func_80072BDC(u16 *src) {
    Elem80073B74 *r = D_8019B4F8;
    s32 i = 2;

    src += 20;
    do {
        u16 *d;
        s32 j;

        r->unk0 = 0;
        d = r->unk4;
        j = 20;
        do {
            *d++ = *src++;
        } while (--j != 0);
        r->unk2 = r->unk4[11];
        r++;
    } while (--i != 0);
}

void func_80072C34(void) {
    func_80015538(D_8019B550, 0, 0xB8);
    D_8019D830 = &D_8019B550[0xB8];
    D_8019D83C = 0;
    func_80072B20(0);
    D_8019D840 = 0;
    func_80072B30(0);
}

/* Fills markers with the actors of other sides around pos (none of mask's bits or 0x10 in their unk38,
   in the box and within range across): each one's target, distance, centre and angles off the view
   (rotX, rotY), bit 1 of pos.pad when those are within the limits. Returns how many. */
s32 func_80072C98(SVECTOR *pos, s16 rotY, s16 rotX, u16 mask, s32 side, s32 range, s16 lox, s16 hix, s16 loy, s16 hiy,
                  Marker *out) {
    SVECTOR ang;
    Actor *a;
    s32 i;
    s32 count;
    s32 r2;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d2;

    a = (Actor *)D_8019B550;
    i = 2;
    count = 0;
    mask |= 0x10;
    side &= 7;
    r2 = range * range;
    do {
        if (a->rec != NULL && (a->unk36 & 7) != side && !(a->unk38 & mask)) {
            out->pos.vx = a->unk8.vx;
            out->pos.vz = a->unk8.vz;
            out->pos.vy = a->unk8.vy - (a->motion.unk8 >> 1);
            dx = out->pos.vx - pos->vx;
            dy = out->pos.vy - pos->vy;
            dz = out->pos.vz - pos->vz;
            if (dx <= range && dx >= -range && dy <= range && dy >= -range && dz <= range && dz >= -range) {
                d2 = dx * dx + dz * dz;
                if (d2 <= r2) {
                    out->target = a;
                    out->val = SquareRoot0(d2 + dy * dy);
                    out->pos.pad = 1;
                    func_80014AE4(dx, dy, dz, &ang);
                    ang.vx = (ang.vx - rotX) & 0xFFF;
                    if (ang.vx >= 0x800) {
                        ang.vx -= 0x1000;
                    }
                    if (ang.vx >= lox && ang.vx <= hix) {
                        ang.vy = (ang.vy - rotY) & 0xFFF;
                        if (ang.vy >= 0x800) {
                            ang.vy -= 0x1000;
                        }
                        if (ang.vy >= loy && ang.vy <= hiy) {
                            out->pos.pad |= 2;
                        }
                    }
                    out->rel = ang;
                    out++;
                    count++;
                }
            }
        }
        a++;
    } while (--i != 0);
    return count;
}

/* FDAT_202's func_80074280 for this unit's two actors. */
void *func_80072FAC(void *thing) {
    if ((s32 *)thing >= D_8019B550 && (s32 *)thing <= &D_8019B550[0x5C]) {
        return (u8 *)thing + 8;
    }
    if ((Elem80072A30 *)thing >= D_80194A70 && (Elem80072A30 *)thing <= &D_80194A70[0x1FF]) {
        return thing;
    }
    return NULL;
}

/* FDAT_202's func_800742DC for this unit's two actors: a target's aim point into out, or 0. */
s32 func_80073008(void *target, SVECTOR *out) {
    if ((s32 *)target >= D_8019B550 && (s32 *)target <= &D_8019B550[0x5C]) {
        if (((Actor *)target)->rec == NULL) {
            return 0;
        }
        *out = ((Actor *)target)->unk8;
        out->vy -= ((Actor *)target)->motion.unk8 >> 1;
        return 1;
    }
    if ((Elem80072A30 *)target >= D_80194A70 && (Elem80072A30 *)target <= &D_80194A70[0x1FF]) {
        *out = *(SVECTOR *)target;
        return 1;
    }
    return 0;
}

s32 func_800730CC(void *arg0, void *arg1, void *c) {
    Contact *a = arg0;
    Contact *b = arg1;
    s32 va;
    s32 vb;

    if (b->obj == NULL) {
        return -(a->obj != NULL);
    }
    if (a->obj == NULL) {
        return 1;
    }
    vb = (abs(b->dx) * 2 + abs(b->dy) * 4 + (b->dist >> 6)) << 4;
    if (b->flags & 2) {
        vb >>= 2;
    }
    if (b->obj == c) {
        vb >>= 1;
    }
    va = (abs(a->dx) * 2 + abs(a->dy) * 4 + (a->dist >> 6)) << 4;
    if (a->flags & 2) {
        va >>= 2;
    }
    if (a->obj == c) {
        va >>= 1;
    }
    return va - vb;
}

s32 func_800731C8(Contact *a, Contact *b, Contact *c) {
    s32 va;
    s32 vb;

    if (b->obj == NULL) {
        return -(a->obj != NULL);
    }
    if (a->obj == NULL) {
        return 1;
    }
    vb = (abs(b->dx) * 2 + abs(b->dy) * 4 + (b->dist >> 8)) << 4;
    if (b->flags & 2) {
        vb >>= 2;
    }
    if (b->obj == c->obj) {
        if (c->dist != 0) {
            return 1;
        }
        vb -= vb >> 2;
    }
    va = (abs(a->dx) * 2 + abs(a->dy) * 4 + (a->dist >> 6)) << 4;
    if (a->flags & 2) {
        va >>= 2;
    }
    if (a->obj == c->obj) {
        if (c->dist != 0) {
            return -1;
        }
        va -= va >> 2;
    }
    return va - vb;
}

#ifdef AC_NATIVE
s32 func_800732FC(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, ...) {
    va_list ap;
    s32 extra[8];
    s32 i;
    va_start(ap, arg4);
    for (i = 0; i < 8; i++) {
        extra[i] = va_arg(ap, s32);
    }
    va_end(ap);
    return func_80055420(arg0->unk60, arg0->unkE + 0x80, &arg0->unk8, &arg0->unk10, arg1, arg2, arg3, arg4, extra);
}
#else
void func_800732FC(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, ...) {
    func_80055420(arg0->unk60, arg0->unkE + 0x80, &arg0->unk8, &arg0->unk10, arg1, arg2, arg3, arg4, (s32 *)(&arg4 + 1));
}
#endif

Obj800732FC *func_8007334C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4) {
    Obj800732FC *p;
    Obj800732FC *q;
    Obj800732FC *found;
    s32 i;

    p = (Obj800732FC *)D_8019B550;
    found = NULL;
    q = p;
    for (i = 2; i != 0; i--) {
        if (arg0 != p && p->unk0 != 0 && !(q->unk32 & 4)
            && func_80012794(arg1, arg2, arg3, arg4, (u8 *)&p->unk8, q->unk64.unk6, q->unk64.unk8) != 0) {
            found = q;
            if (arg4 == 0) {
                return p;
            }
        }
        q++;
        p++;
    }
    return found;
}

/* The first of the two player actors (not skip, not bit 2 of unk32) whose box meets the given one. */
s32 func_80073454(uptr skip, uptr a1, uptr a2, Obj8006C9D4 *a3) {
    Actor *p = (Actor *)D_8019B550;
    s32 i = 2;

    do {
        if (p->rec != NULL && (uptr)p != skip && !(*(u16 *)((u8 *)p + 0x32) & 4)
            && func_80012E5C(a1, a2, a3, &p->unk8, p->motion.unk6, p->motion.unk8) != 0) {
            return (s32)p;
        }
        p++;
    } while (--i != 0);
    return 0;
}

Target *func_8007352C(Actor *a, SVECTOR *pos, SVECTOR *dir, s32 arg3) {
    SVECTOR box[2];
    SVECTOR v;
    SVECTOR hit;
    Target *t;

    box[0].vx = pos->vx - (a->width >> D_8019D840);
    box[1].vx = pos->vx + (a->width >> D_8019D840);
    box[0].vz = pos->vz - (a->width >> D_8019D840);
    box[1].vz = pos->vz + (a->width >> D_8019D840);
    box[0].vy = pos->vy - a->height;
    box[1].vy = pos->vy;
    if (dir != NULL) {
        v.vx = dir->vx << 2;
        v.vy = dir->vy << 2;
        v.vz = dir->vz << 2;
        t = func_800702B4((uptr)box, (uptr)&v, &hit, arg3, a->side);
        if (t != NULL) {
            dir->vx = hit.vx >= 0 ? (u32)(hit.vx + 3) >> 2 : -((-hit.vx + 3) >> 2);
            dir->vy = hit.vy >= 0 ? (u32)(hit.vy + 3) >> 2 : -((-hit.vy + 3) >> 2);
            dir->vz = hit.vz >= 0 ? (u32)(hit.vz + 3) >> 2 : -((-hit.vz + 3) >> 2);
        }
    } else {
        t = func_800702B4((uptr)box, 0, NULL, arg3, a->side);
    }
    return t;
}

s32 func_800736CC(Obj800732FC *arg0, Sub8004F1D4 *arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3) {
    Sub8004DE88 d;
    Sub8004DE88 probe;
    s32 res = 0;
    s32 n = 6;
    Target *t;
    MapObj *m;
    s32 r;
    Sub8004DE88 *pp = &probe;
    s32 *hit = &D_8019D848;

    do {
        d = *arg3;
        arg2->unk0 = arg1->unk0 + d.unk0;
        arg2->unk2 = arg1->unk2 + d.unk2;
        arg2->unk4 = arg1->unk4 + d.unk4;
        t = func_8007352C((Actor *)arg0, (SVECTOR *)arg2, (SVECTOR *)arg3, 0);
        if (t == NULL) {
            probe.unk0 = arg1->unk0 + arg3->unk0;
            probe.unk2 = arg1->unk2 + arg3->unk2;
            probe.unk4 = arg1->unk4 + arg3->unk4;
            m = (MapObj *)func_8007275C(NULL, (uptr)pp, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8,
                                        (uptr)arg3);
            if (m != NULL) {
                if (m->unk1C & 0x2000) {
                    if (m->unk14 != NULL && ((AreaOps *)m->unk14)->offer != NULL) {
                        ((AreaOps *)m->unk14)->offer(m, D_8008A208, arg3, pp, D_8008A20A);
                    }
                } else {
                    res = (s32)m;
                }
            }
            r = (s32)func_8007334C((Obj800732FC *)arg0, (uptr)&probe, ((Actor *)arg0)->motion.unk6,
                                   ((Actor *)arg0)->motion.unk8, (uptr)arg3);
            if (r != 0) {
                res = r;
            }
            if (m == NULL && r == 0) {
                return res;
            }
            if (D_8019D844 == 1) {
                *(SVECTOR *)arg3 = D_80039C78;
                return res;
            }
            if (d.unk0 == arg3->unk0 && d.unk2 == arg3->unk2 && d.unk4 == arg3->unk4) {
                break;
            }
        } else {
            res = (s32)t;
            if (hit[0] != 0 && (u32)((((TargetObjK *)t->obj)->kind & 7) - 2) < 2) {
                hit[1] = (s32)t;
                if (((Actor *)arg0)->unk54 != NULL) {
                    ((Actor *)arg0)->unk54(arg0, 7);
                }
            }
        }
    } while (--n != 0);
    arg3->unk4 = 0;
    arg3->unk2 = 0;
    arg3->unk0 = 0;
    arg2->unk0 = arg1->unk0;
    arg2->unk2 = arg1->unk2;
    arg2->unk4 = arg1->unk4;
    return res;
}

s32 func_800739CC(Actor *a, SVECTOR *pos, SVECTOR *out, SVECTOR *step) {
    SVECTOR d;
    SVECTOR probe;
    s32 res = 0;
    s32 n = 6;
    Target *t;
    MapObj *m;
    s32 r;
    SVECTOR *pp = &probe;
    s32 *hit = &D_8019D848;

    do {
        d = *step;
        out->vx = pos->vx + d.vx;
        out->vy = pos->vy + d.vy;
        out->vz = pos->vz + d.vz;
        t = func_8007352C(a, out, step, 0);
        if (t == NULL) {
            probe.vx = pos->vx + step->vx;
            probe.vy = pos->vy + step->vy;
            probe.vz = pos->vz + step->vz;
            m = (MapObj *)func_8007275C(NULL, (uptr)pp, a->motion.unk6, a->motion.unk8, (uptr)step);
            if (m != NULL) {
                if (m->unk1C & 0x2000) {
                    if (m->unk14 != NULL && ((AreaOps *)m->unk14)->offer != NULL) {
                        ((AreaOps *)m->unk14)->offer(m, D_8008A210, step, pp, D_8008A212);
                    }
                } else {
                    res = (s32)m;
                }
            }
            r = (s32)func_8007334C((Obj800732FC *)a, (uptr)&probe, a->motion.unk6, a->motion.unk8, (uptr)step);
            if (r != 0) {
                res = r;
            }
            if (m == NULL && r == 0) {
                return res;
            }
            if (D_8019D844 == 1) {
                *step = D_80039C78;
                return res;
            }
            if (d.vx == step->vx && d.vy == step->vy && d.vz == step->vz) {
                break;
            }
        } else {
            res = (s32)t;
            if (hit[0] != 0 && (u32)((((TargetObjK *)t->obj)->kind & 7) - 2) < 2) {
                hit[1] = (s32)t;
                if (a->unk54 != NULL) {
                    a->unk54(a, 7);
                }
            }
        }
    } while (--n != 0);
    step->vz = 0;
    step->vx = 0;
    out->vx = pos->vx;
    out->vy = pos->vy + step->vy;
    out->vz = pos->vz;
    return res;
}

s32 func_80073CD0(Obj800732FC *arg0, uptr arg1) {
    s32 r;

    r = (s32)func_8007352C((Actor *)arg0, (SVECTOR *)arg1, NULL, -1);
    if (r != 0) {
        return r;
    }
    r = (s32)func_8007334C(arg0, arg1, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8, 0);
    if (r != 0) {
        return r;
    }
    r = func_8007275C(NULL, arg1, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8, 0);
    if (r != 0) {
        return r;
    }
    return 0;
}

Target *func_80073D5C(Actor *a, s32 range) {
    SVECTOR box[2];
    Target *r;

    box[0].vx = a->unk8.vx - (a->motion.unk6 >> D_8019D840);
    box[1].vx = a->unk8.vx + (a->motion.unk6 >> D_8019D840);
    box[0].vz = a->unk8.vz - (a->motion.unk6 >> D_8019D840);
    box[1].vz = a->unk8.vz + (a->motion.unk6 >> D_8019D840);
    box[0].vy = a->unk8.vy - a->height;
    box[1].vy = a->unk8.vy + range;
    r = (Target *)func_80071148((uptr)box, a->side);
    if (r != NULL) {
        if (r->d.vy < a->unk8.vy) {
            r->d.vy = a->unk8.vy;
        }
    }
    return r;
}

void func_80073E34(Obj800732FC *arg0, Sub8004DE88 *arg1) {
    Sub8004DE88 want;
    Sub8004DE88 hit;
    s32 r;

    arg1->unk2 += SquareRoot0(arg1->unk0 * arg1->unk0 + arg1->unk4 * arg1->unk4) >> 1;
    want = *arg1;
    func_800736CC(arg0, &arg0->unk8, &hit, arg1);
    if (arg1->unk2 <= 0) {
        if (abs(arg1->unk0) < abs(want.unk0) >> 1 || abs(arg1->unk4) < abs(want.unk4) >> 1) {
            *arg1 = want;
            arg1->unk2 = 0;
            r = func_800736CC(arg0, &arg0->unk8, &hit, arg1);
            if (arg0->unk54 != NULL) {
                arg0->unk54(arg0, 5, r);
            }
        }
    }
}

/* A value (the u16 at 2) scaled by the player's factor (/ 64) for its kind (bits 4-5 of the first
   byte: 1 or 2; others as is), then by 2/3. */
s32 func_80073FAC(u8 *p) {
    s32 v = *(u16 *)(p + 2);

    switch (p[0] & 0x30) {
    case 0x10:
        v = (v * PLAYER->unk274) >> 6;
        break;
    case 0x20:
        v = (v * PLAYER->unk275) >> 6;
        break;
    }
    return (v * 2) / 3;
}

s32 func_80074030(u16 arg0, Hit *arg1) {
    s32 r = arg1->val;

    if ((arg1->flags & 0x30) == 0x20) {
        s32 k;

        if (r == 0) {
            return 0;
        }
        k = (arg0 & 0xF00) >> 8;
        if (k >= 8) {
            k -= 16;
        }
        r = ((r * (8 - k)) >> 3) + 1;
    }
    return r;
}

/* Takes a hit off a unit's armor points: a player unit works out the damage with itself as the current
   unit, anything else from its def's type; then calls the unit's hit callback, if any, with the result. */
void func_8007408C(u8 *a, uptr d, uptr b, uptr c) {
    u8 *p;
    u8 *save;
    s32 r;
    s32 n;

    p = (u8 *)D_80039D30;
    if (a == *(u8 * __ptr32 *)(p + 0x394)) {
        save = (u8 *)D_80039D18;
        D_80039D18 = (void *)p;
        r = func_80073FAC(d);
        D_80039D18 = (void *)save;
    } else {
        p = (u8 *)D_80039D34;
        if (a == *(u8 * __ptr32 *)(p + 0x394)) {
            save = (u8 *)D_80039D18;
            D_80039D18 = (void *)p;
            r = func_80073FAC(d);
            D_80039D18 = (void *)save;
        } else {
            r = func_80074030(*(u16 *)(*(u8 * __ptr32 *)a + 0x14), d);
        }
    }
    r <<= 2;
    n = *(u16 *)(a + 0x160) - r;
    if (n < 0) {
        *(u16 *)(a + 0x160) = 0;
    } else {
        *(u16 *)(a + 0x160) = n;
    }
    if (*(void * __ptr32 *)(a + 0x5C) != NULL) {
        (*(void (* __ptr32 *)())(a + 0x5C))(a, d, b, c, r);
    }
}

/* Wears down an actor's unk40 (base when it is 0xFF) by n (an eighth when hit's first byte has bit
   3): with no scale, by ((n * (0x100 - base) >> 8) + 7) / 8 when base is below 0x100, else by
   n * 16 over its unk162 times scale (>> 8). Kept within 0 to 0xFE. */
void func_80074198(Actor *a, u8 *hit, s32 n, s32 base, s32 scale) {
    s32 v = a->unk40;

    if (v == 0xFF) {
        v = base;
    }
    if (hit[0] & 8) {
        n >>= 3;
    }
    if (n != 0) {
        if (scale == -1) {
            if (base >= 0x100) {
                goto done;
            }
            v -= (((n * (0x100 - base)) >> 8) + 7) >> 3;
        } else {
            v -= (n << 4) / ((a->unk162 * scale) >> 8);
        }
    }
done:
    if (v <= 0) {
        a->unk40 = 0;
    } else if (v >= 0xFE) {
        a->unk40 = 0xFE;
    } else {
        a->unk40 = v;
    }
}

s32 func_80074250(Actor *a, BurstSpec *s) {
    SVECTOR v;
    SVECTOR w;

    if (a->unk40 == 0) {
        v.vx = a->unk8.vx;
        v.vy = a->unk8.vy - (a->motion.unk8 >> 1);
        v.vz = a->unk8.vz;
        if (s->growScale != 0) {
            func_80085784(0, (uptr)&v, s->growArg, s->growRow, s->growScale);
        }
        func_8008569C(0, &v, a->motion.unk6 << 1, s->n, &s->spark.spec);
        func_800860A4((uptr)a, (Obj8006C9D4 *)&v, s->settle[0], s->settle[1], s->settle[2], 0);
        func_8004CE38(s->snd, NULL, (Obj8006C9D4 *)&v, s->sndArg, 0x4E20, 0x4650, s->sndPan);
        if (a->unk2E <= a->unk8.vy && a->unk8.vy - a->height <= a->unk2E) {
            v.vy = a->unk2E;
            func_80085A88(0, &v, a->motion.unk6, s->n, 0x28, s->spark.b.size, s->spark.b.size << 2,
                          s->spark.b.size >> 1, s->spark.b.size << 1, 0x40);
        }
        return 1;
    }
    if (!(a->unk40 & 1)) {
        w.vx = a->unk8.vx + func_80014D78(a->motion.unk6 << 1) - a->motion.unk6;
        w.vz = a->unk8.vz + func_80014D78(a->motion.unk6 << 1) - a->motion.unk6;
        w.vy = a->unk8.vy - func_80014D78(a->motion.unk8);
        func_80085500(0, (void *)&w, &s->spark2);
        func_800860A4((uptr)a, (Obj8006C9D4 *)&w, s->settle2[0], s->settle2[1], s->settle2[2], 1);
        if (!(a->unk40 & 3)) {
            func_8004CE38(s->snd2, NULL, (Obj8006C9D4 *)&w, s->snd2Arg, 0x3E80, 0x4650, s->snd2Pan);
        }
    }
    a->unk40--;
    return 0;
}

s32 func_800744D0(Obj800744D0 *arg0, s32 arg1) {
    s32 val;

    val = (arg1 * 50) / arg0->unk164;
    if (val <= 0) {
        val = 1;
    } else if (val >= 0x1F) {
        val = 0x1E;
    }
    return val;
}

s32 func_80074518(Actor *a, u8 *spec, SVECTOR *dir, SVECTOR *target, s32 speed, SVECTOR *out) {
    SVECTOR n2;
    SVECTOR d;
    SVECTOR n1;
    s32 s;
    s32 ang;
    s32 ret;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 lim;
    s32 limy;

    s = ((speed << 3) * spec[4]) >> 12;
    d.vx = a->unk8.vx - target->vx;
    d.vy = 0;
    d.vz = a->unk8.vz - target->vz;
    VectorNormalSS(&d, &n1);
    VectorNormalSS(dir, &n2);
    n2.vz += n1.vz >> 4;
    n2.vx += n1.vx >> 4;
    ang = ratan2(n2.vz, n2.vx);
    ret = 0x800 - (a->unk10.vy - ang);
    n2.vx = (n2.vx * s) >> 13;
    n2.vy = (n2.vy * s) >> 12;
    n2.vz = (n2.vz * s) >> 13;
    lim = a->width;
    dx = n2.vx + a->unk8.vx - a->prev.vx;
    if (dx > 0) {
        if (dx > lim) {
            dx = lim;
        }
    } else if (dx < -lim) {
        dx = -lim;
    }
    dz = n2.vz + a->unk8.vz - a->prev.vz;
    if (dz > 0) {
        if (dz > lim) {
            dz = lim;
        }
    } else if (dz < -lim) {
        dz = -lim;
    }
    dy = n2.vy + a->unk8.vy - a->prev.vy;
    limy = a->height >> 1;
    if (dy > 0) {
        if (dy > limy) {
            dy = limy;
        }
    } else {
        limy = -limy;
        if (dy < limy) {
            dy = limy;
        }
    }
    out->vx = dx;
    out->vy = dy;
    out->vz = dz;
    return ret;
}

void func_80074724(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 0;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_8007475C(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 1;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80074798(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 2;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_800747D4(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 3;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80074810(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 4;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_8007484C(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 5;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80074888(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 6;
    o->goalPos = *pos;
}

void func_800748BC(Obj800732FC *arg0) {
    s16 x;
    s16 z;
    s32 unused[2];

    x = arg0->unkCC.unk0;
    if (x > 0) {
        if (x >= 0x101) {
            arg0->unkCC.unk0 = x - 0x100;
        } else {
            goto clear_x;
        }
    } else if (x < -0x100) {
        arg0->unkCC.unk0 = x + 0x100;
    } else {
clear_x:
        arg0->unkCC.unk0 = 0;
    }
    z = arg0->unkCC.unk4;
    if (z > 0) {
        if (z >= 0x101) {
            arg0->unkCC.unk4 = z - 0x100;
        } else {
            goto clear_z;
        }
    } else if (z < -0x100) {
        arg0->unkCC.unk4 = z + 0x100;
    } else {
clear_z:
        arg0->unkCC.unk4 = 0;
    }
}

void func_80074940(Actor *a, SVECTOR *out) {
    SVECTOR d;
    Actor *t;
    s32 y;

    if (a->aim < 4) {
        t = a->aimLink;
        if (t != NULL && t->rec != NULL) {
            d.vx = t->unk8.vx + a->aimPos.vx - a->unk8.vx;
            d.vy = t->unk8.vy + a->aimPos.vy - a->unk8.vy;
            d.vz = t->unk8.vz + a->aimPos.vz - a->unk8.vz;
            switch (a->aim) {
            case 0:
                *out = d;
                return;
            case 1:
                out->vx = -d.vx;
                out->vy = -d.vy;
                out->vz = -d.vz;
                return;
            case 2:
                func_8001380C(&d, out, 1);
                return;
            case 3:
                func_8001380C(&d, out, 3);
                return;
            }
        }
    } else if (a->aim < 6) {
        switch (a->aim) {
        case 4:
            t = a->aimLink;
            if (t != NULL && t->rec != NULL) {
                out->vx = t->unk8.vx + a->aimPos.vx - a->unk8.vx;
                out->vz = t->unk8.vz + a->aimPos.vz - a->unk8.vz;
                y = a->aimPos.vy - a->unk8.vy;
                if (y > 0x7FFF) {
                    out->vy = 0x7FFF;
                } else if (y < -0x8000) {
                    out->vy = -0x8000;
                } else {
                    out->vy = y;
                }
                return;
            }
            break;
        case 5:
            t = a->aimLink;
            if (t != NULL && t->rec != NULL) {
                out->vx = a->unk8.vx - (t->unk8.vx + a->aimPos.vx);
                out->vz = a->unk8.vz - (t->unk8.vz + a->aimPos.vz);
                y = a->aimPos.vy - a->unk8.vy;
                if (y > 0x7FFF) {
                    out->vy = 0x7FFF;
                } else if (y < -0x8000) {
                    out->vy = -0x8000;
                } else {
                    out->vy = y;
                }
                return;
            }
            break;
        }
    } else if (a->aim == 6) {
        out->vx = a->aimPos.vx - a->unk8.vx;
        out->vz = a->aimPos.vz - a->unk8.vz;
        y = a->aimPos.vy - a->unk8.vy;
        if (y > 0x7FFF) {
            out->vy = 0x7FFF;
        } else if (y < -0x8000) {
            out->vy = -0x8000;
        } else {
            out->vy = y;
        }
        return;
    }
    *out = D_80039C78;
}

s32 func_80074C34(Actor *a) {
    s32 r;

    if (a->aim < 6) {
        Actor *t = a->aimLink;

        if (t == NULL || t->rec == NULL) {
#ifdef AC_NATIVE
            return 0;
#else
            return;
#endif
        }
        r = -ratan2(t->unk8.vx + a->aimPos.vx - a->unk8.vx, t->unk8.vz + a->aimPos.vz - a->unk8.vz);
        switch (a->aim) {
        case 1:
        case 5:
            r += 0x800;
            break;
        case 2:
            r += 0x400;
            break;
        case 3:
            r += 0xC00;
            break;
        }
    } else if (a->aim == 6) {
        r = -ratan2(a->aimPos.vx - a->unk8.vx, a->aimPos.vz - a->unk8.vz);
    }
    return r;
}

s32 func_80074D40(Obj800732FC *arg0) {
    Actor *a = (Actor *)arg0;
    s32 r = func_80074C34(arg0);

    a->unk10.vy = func_800132CC(a->unk10.vy, (s16)r, a->def->unk8);
    return r;
}

void func_80074D94(Obj800732FC *arg0) {
    func_8004EE68(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074DF8(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074E5C(Obj800732FC *arg0) {
    func_80074D40(arg0);
    if (func_8004F240(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074EB4(Obj800732FC *arg0) {
    if (func_8004F2F0(&arg0->unk64, &arg0->unk8, &arg0->unk10) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074F0C(Obj800732FC *arg0) {
    func_80074D40(arg0);
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074F64(Obj800732FC *arg0) {
    func_80074D40(arg0);
    func_800748BC(arg0);
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80074FC4(Obj800732FC *arg0) {
    func_80074D40(arg0);
    func_8004EE68(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_8007502C(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 > 0x40) {
        arg0->unkCC.unk0 = 0x40;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_800750D0(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 < -0x40) {
        arg0->unkCC.unk0 = -0x40;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_80075174(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk2 >= 0) {
        if (arg0->unkCC.unk0 > arg0->unkCC.unk4) {
            arg0->unkCC.unk0 = arg0->unkCC.unk4;
        }
    } else {
        if (arg0->unkCC.unk0 < arg0->unkCC.unk4) {
            arg0->unkCC.unk0 = arg0->unkCC.unk4;
        }
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_80075244(Obj800732FC *arg0) {
    func_80074D40(arg0);
    if (arg0->unkCC.unk6 == 0) {
        arg0->unk36 &= ~0x10;
    } else {
        arg0->unkCC.unk6--;
    }
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

#ifdef AC_PIE
void func_800752C8(Obj8007618C_fdat202 *arg0, s32 arg1, uptr arg2) {
    arg0->unk3D = arg1;
    arg0->unk4C = (s32)Ac_FnTo32((const void *)arg2);
    arg0->unkDC = arg0->unkEC;
}
#else
void func_800752C8(Obj8007618C_fdat202 *arg0, s32 arg1, s32 arg2) {
    arg0->unk3D = arg1;
    arg0->unk4C = arg2;
    arg0->unkDC = arg0->unkEC;
}
#endif

#ifdef AC_PIE
void func_800752F8(Obj800732FC *arg0, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_800752F8(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3) {
#endif
    arg0->unk64.unk20[2].unk0 = 0;
    arg0->unk64.unk20[1].unk0 = 0;
    arg0->unk64.unk20[0].unk0 = 0;
    func_800752C8(arg0, 0, arg3);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
#ifdef AC_NATIVE
    arg0->unk64.unk2 = (arg0 == (Obj800732FC *)D_80039D18->unk394 && fdat203_has_analog_turn()) ? 1 : 2;
#else
    arg0->unk64.unk2 = 2;
#endif
}

#ifdef AC_PIE
void func_80075368(Obj800732FC *arg0, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_80075368(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3) {
#endif
    arg0->unk64.unk20[2].unk0 = 0;
    arg0->unk64.unk20[1].unk0 = 0;
    arg0->unk64.unk20[0].unk0 = 0;
    func_800752C8(arg0, 1, arg3);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
    arg0->unk64.unk2 = 2;
}

#ifdef AC_PIE
void func_800753D8(Obj8007618C_fdat202 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, uptr arg6) {
#else
void func_800753D8(Obj8007618C_fdat202 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
#endif
    func_800752C8(arg0, arg3, arg6);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0x200);
    ((Actor *)arg0)->unkCC[0] = 0;
    ((Actor *)arg0)->unkCC[1] = arg4;
    ((Actor *)arg0)->unkCC[2] = arg5;
#ifdef AC_NATIVE
    arg0->unk64.unk2 = (arg0 == (Obj8007618C_fdat202 *)D_80039D18->unk394 && fdat203_has_analog_turn()) ? 1 : 2;
#else
    arg0->unk64.unk2 = 2;
#endif
}

#ifdef AC_PIE
void func_80075460(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, uptr arg5, uptr arg6) {
#else
void func_80075460(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
#endif
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;
    s32 ret;
#ifdef AC_NATIVE
    int was_walking = (arg0->unk3D == 0x10);
#endif

    if (arg0->unk3D != 0x10) {
        arg0->unk18.unk4 = 0;
        arg0->unk18.unk2 = 0;
        arg0->unk18.unk0 = 0;
    }
    func_800752C8(arg0, 0x10, arg6);
    if (arg3 != 0) {
        func_8004ECB4(&arg0->unk64, arg1, arg2, 0);
    } else {
        func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
        func_8004EC58(&arg0->unk64, arg4, arg5);
    }
    ret = func_8004E448(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20);
#ifdef AC_NATIVE
    if (arg0 == (Obj800732FC *)D_80039D18->unk394) {
        int pidx = (D_80039D18 == &D_80040FA0[1]) ? 1 : 0;
        if (arg1 >= 1 && arg1 <= 0x13 && ret > 0) {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = fdat203_move_vector(&fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 len = SquareRoot0(sp18.unk0 * sp18.unk0 + sp18.unk4 * sp18.unk4);
                if (len > 0) {
                    s32 raw_speed_q8 = (len << 8) / ret;
                    s32 scaled_len;
                    SVECTOR dir;
                    if (!was_walking || !g_fdat203_walk_analog[pidx] || g_fdat203_walk_speed_q8[pidx] <= 0) {
                        g_fdat203_walk_speed_q8[pidx] = raw_speed_q8;
                    } else {
                        g_fdat203_walk_speed_q8[pidx] += (raw_speed_q8 - g_fdat203_walk_speed_q8[pidx]) >> 1;
                    }
                    scaled_len = (s32)(((s64)g_fdat203_walk_speed_q8[pidx] * ret * mag + (1LL << 19)) >> 20);
                    if (scaled_len == 0) {
                        scaled_len = 1;
                    }
                    func_80014728(arg0->unk10.unk2 + ratan2(left, fwd), (void *)&dir);
                    sp18.unk0 = (s16)((dir.vx * scaled_len) >> 12);
                    sp18.unk4 = (s16)((dir.vz * scaled_len) >> 12);
                    g_fdat203_walk_analog[pidx] = 1;
                } else {
                    g_fdat203_walk_analog[pidx] = 0;
                }
            } else {
                g_fdat203_walk_analog[pidx] = 0;
            }
        } else {
            g_fdat203_walk_analog[pidx] = 0;
        }
    }
#endif
    func_80073E34(arg0, &sp18);
    func_8004E0C8(&arg0->unk64, ret, &sp18, &sp20);
}

#ifdef AC_PIE
void func_80075558(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, uptr arg5, uptr arg6) {
#else
void func_80075558(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
#endif
    SVECTOR v;
    SVECTOR x;
    SVECTOR w;
    SVECTOR u;
    SVECTOR box[2];
    s32 n;
    s32 r;

    if (a->unk3D != 0x10) {
        a->unk18.vx = a->unk18.vy = a->unk18.vz = 0;
    }
    func_800752C8((void *)a, 0x10, arg6);
    if (arg3 != 0) {
        func_8004ECB4((Obj8004EE14 *)&a->motion, arg1, arg2, 0);
    } else {
        func_8004EBA8((Obj8004EE14 *)&a->motion, arg1, arg2, 0);
        func_8004EC58((Obj8004EE14 *)&a->motion, arg4, arg5);
    }
    n = func_8004E448((Obj8004EE14 *)&a->motion, (void *)&a->unk10, (void *)&a->unk10, (void *)&v, (void *)&w);
    x = v;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&v);
    if ((u16)(v.vy + 2) < 5) {
        func_80014338(&v, a->motion.unk6, &box[0]);
        box[1].vx = box[0].vx += a->unk8.vx;
        box[0].vy += a->unk8.vy;
        box[1].vy = box[0].vy + 0x40;
        box[0].vy -= a->motion.unk8;
        box[1].vz = box[0].vz += a->unk8.vz;
        if (func_80071148((uptr)box, a->side) != 0) {
            func_8004E0C8((Obj8004EE14 *)&a->motion, n, (void *)&v, (void *)&w);
            if (ABS(v.vx) < ABS(x.vx) >> 1 || ABS(v.vz) < ABS(x.vz) >> 1) {
                goto tick;
            }
            return;
        }
    }
    func_8004E0C8((Obj8004EE14 *)&a->motion, n, (Sub8004F1D4 *)&D_80039C78, (void *)&w);
tick:
    if (a->unk54 != NULL) {
        a->unk54(a, 5, r);
    }
}

#ifdef AC_PIE
void func_80075804(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, uptr arg4, uptr arg5) {
#else
void func_80075804(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
#endif
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;
    Sub8004DE88 sp28;
    s32 ret;
    s32 hit;

    if (arg0->unk3D != 0x10) {
        arg0->unk18.unk4 = 0;
        arg0->unk18.unk2 = 0;
        arg0->unk18.unk0 = 0;
    }
    func_800752C8(arg0, 0x10, arg5);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
    func_8004EC58(&arg0->unk64, arg3, arg4);
    ret = func_8004E448(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20);
    hit = func_800736CC(arg0, &arg0->unk8, &sp28, &sp18);
    func_8004E0C8(&arg0->unk64, ret, &sp18, &sp20);
    if (hit != 0) {
        if (arg0->unk54 != NULL) {
            arg0->unk54(arg0, 5, hit);
        }
    }
}

#ifdef AC_PIE
void func_80075914(Obj800732FC *arg0, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_80075914(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3) {
#endif
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;

    if (arg0->unk3D != 0x10) {
        arg0->unk18.unk4 = 0;
        arg0->unk18.unk2 = 0;
        arg0->unk18.unk0 = 0;
    }
    func_800752C8(arg0, 0x10, arg3);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
    func_8004E0C8(&arg0->unk64, func_8004E448(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20), &sp18, &sp20);
}

#ifdef AC_PIE
void func_800759C8(Actor *a, s32 mode, s32 step, uptr arg3) {
#else
void func_800759C8(Actor *a, s32 mode, s32 step, s32 arg3) {
#endif
    SVECTOR v0;
    SVECTOR v1;
    s32 r;

    if (a->unk3D != 0x11) {
        a->unk18 = a->unk10;
    }
    func_800752C8((void *)a, 0x11, arg3);
    func_8004EBA8((void *)&a->motion, mode, step, 0);
    r = func_8004E448((void *)&a->motion, (void *)&a->unk18, (void *)&a->unk10, (void *)&v0, (void *)&v1);
    func_80073E34((void *)a, (void *)&v0);
    func_8004E0C8((void *)&a->motion, r, (void *)&v0, (void *)&v1);
}

#ifdef AC_PIE
void func_80075AA0(Obj800732FC *arg0, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_80075AA0(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3) {
#endif
    if (arg0->unk3D != 0x12) {
        func_8004E0A4((Obj8004DE88 *)&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 6;
        arg0->unkCC.unk4 <<= 6;
    }
    if ((u16)(arg0->unkCC.unk0 + 1) < 3) {
        arg0->unkCC.unk0 = 0;
    } else {
        arg0->unkCC.unk0 -= arg0->unkCC.unk0 >> 1;
    }
    if ((u16)(arg0->unkCC.unk4 + 1) < 3) {
        arg0->unkCC.unk4 = 0;
    } else {
        arg0->unkCC.unk4 -= arg0->unkCC.unk4 >> 1;
    }
    func_800752C8(arg0, 0x13, arg3);
    func_8004EBA8(&arg0->unk64, arg1, arg2, 0);
}

#ifdef AC_PIE
void func_80075BA0(Actor *a, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_80075BA0(Actor *a, s32 arg1, s32 arg2, s32 arg3) {
#endif
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    func_80075AA0((void *)a, arg1, arg2, arg3);
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        a->unkCC[0] = (w.vx << 6) / r;
        a->unkCC[1] = (w.vy << 6) / r;
        a->unkCC[2] = (w.vz << 6) / r;
    }
    func_8004E214(&a->motion, r, &w);
}

#ifdef AC_PIE
void func_80075CE0(Actor *a, s32 arg1, s32 arg2, uptr arg3) {
#else
void func_80075CE0(Actor *a, s32 arg1, s32 arg2, s32 arg3) {
#endif
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    SVECTOR box[2];
    s32 r;

    func_80075AA0((void *)a, arg1, arg2, arg3);
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w);
    if ((u16)(w.vy + 2) < 5) {
        func_80014338(&w, a->motion.unk6, &box[0]);
        box[1].vx = box[0].vx += a->unk8.vx;
        box[0].vy += a->unk8.vy;
        box[1].vy = box[0].vy + 0x40;
        box[0].vy -= a->motion.unk8;
        box[1].vz = box[0].vz += a->unk8.vz;
        if (func_80071148((uptr)box, a->side) != 0) {
            a->unkCC[0] = (w.vx << 6) / r;
            a->unkCC[1] = (w.vy << 6) / r;
            a->unkCC[2] = (w.vz << 6) / r;
            func_8004E214(&a->motion, r, &w);
            return;
        }
    }
    *(SVECTOR *)a->unkCC = D_80039C78;
    func_8004E214(&a->motion, 2, &D_80039C78);
}

#ifdef AC_PIE
void func_80075EF0(Actor *a, s32 arg1, s32 arg2, SVECTOR *vel, uptr arg4) {
#else
void func_80075EF0(Actor *a, s32 arg1, s32 arg2, SVECTOR *vel, s32 arg4) {
#endif
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    if (a->unk3D != 0x12) {
        *(SVECTOR *)a->unkCC = D_80039C78;
    }
    func_800752C8((void *)a, 0x12, arg4);
    if (arg1 != -1) {
        func_8004EBA8((Obj8004EE14 *)&a->motion, arg1, arg2, 0);
    } else {
        a->motion.val = arg2;
    }
    v.vx = vel->vx >> 6;
    v.vy = vel->vy >> 6;
    v.vz = vel->vz >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        vel->vx = (w.vx << 6) / r;
        vel->vy = (w.vy << 6) / r;
        vel->vz = (w.vz << 6) / r;
    }
    func_8004E214(&a->motion, r, &w);
}

void func_800760AC(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)()) {
    SVECTOR v;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_800752C8(arg0, 0xB0, (s32)arg5);
    if (arg1 != -1) {
        func_8004EBA8(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    v.vx = arg4->unk0 >> 6;
    v.vz = arg4->unk4 >> 6;
    v.vy = SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 2;
    r = func_8004E288(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    p.vx = ((Actor *)arg0)->unk8.vx + w.vx;
    p.vy = ((Actor *)arg0)->unk8.vy + w.vy;
    p.vz = ((Actor *)arg0)->unk8.vz + w.vz;
    if (func_8007352C((Actor *)arg0, &p, &v, 0) != NULL) {
        if (v.vy <= 0) {
            w.vy = 0;
        }
        v = w;
    }
    if (func_800736CC(arg0, &arg0->unk8, (Sub8004F1D4 *)&u, (Sub8004F1D4 *)&w) != 0) {
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        arg4->unk2 = (w.vy << 6) / r;
    }
    func_8004E214(&((Actor *)arg0)->motion, r, &w);
}

void func_80076338(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)()) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_800752C8(arg0, 0xC0, (s32)arg5);
    if (arg1 != -1) {
        func_8004EBA8(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    if (arg4->unk0 == 0 && arg4->unk4 == 0 && (u16)arg4->unk2 < 0xC81) {
        D_8019D840 = 1;
    }
    v.vx = arg4->unk0 >> 6;
    v.vy = arg4->unk2 >> 6;
    v.vz = arg4->unk4 >> 6;
    r = func_8004E288(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    if (func_800739CC(arg0, &arg0->unk8, &u, &w) != 0) {
        if (ABS(w.vy) < (ABS(arg4->unk2) >> 7) + (ABS(arg4->unk2) >> 8)) {
            p.vx = arg0->unk8.unk0;
            p.vz = arg0->unk8.unk4;
            p.vy = arg0->unk8.unk2 + 0x32;
            if (func_80073CD0((Obj800732FC *)arg0, (uptr)&p) != 0) {
                if (arg4->unk2 >= 0x1181) {
                    arg0->unk3C = 0x61;
                } else {
                    arg0->unk3C = 0x60;
                }
#ifdef AC_NATIVE
                if (!g_fdat203_resim && (Actor *)arg0 == (Actor *)((Obj800781F0 *)D_80039D30)->unk394) {
                    Host_RumbleTrigger(0, arg4->unk2 / 64 + 0x40, (arg0->unk3C == 0x61) ? 8 : 4);
                }
#endif
                arg0->unk36 |= 0x10;
                if (((Actor *)arg0)->unk54 != NULL) {
                    ((Actor *)arg0)->unk54(arg0, 4);
                }
            }
        }
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        if (v.vy < 0 && v.vy < w.vy) {
            arg4->unk2 = (w.vy << 6) / r;
        }
    }
    D_8019D840 = 0;
    func_8004E214(&((Actor *)arg0)->motion, r, &w);
}

void func_80076638(Obj800732FC *arg0, s32 arg1, s32 arg2, Sub8004DE88 *arg3, s32 arg4, void (*arg5)()) {
    func_80076338(arg0, arg1, 0, arg2, arg3, arg5);
    if (arg4 >= 0) {
        ((Actor *)arg0)->timer = arg4;
    }
}

#ifdef AC_PIE
void func_8007668C(Actor *a, s32 mode, s32 arg2, s32 arg3, SVECTOR *vel, s32 t, uptr arg6) {
#else
void func_8007668C(Actor *a, s32 mode, s32 arg2, s32 arg3, SVECTOR *vel, s32 t, s32 arg6) {
#endif
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 len;
    s32 n;
    s32 c;
    s32 r;
    s32 f;

    *(SVECTOR *)a->unkCC = *vel;
    a->unkCC[1] = 0;
    n = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
    if (n != 0) {
        len = n;
        f = n < 0x80;
        n -= 0x80;
        if (f) {
            n = 0;
        }
        a->unkCC[0] = a->unkCC[0] * n / len;
        a->unkCC[2] = a->unkCC[2] * n / len;
        n = 0;
    }
    func_800752C8((void *)a, 0x80, arg6);
    func_8004EBA8((void *)&a->motion, mode, arg2, arg3);
    if (t != -1) {
        c = func_8004EF38((void *)&a->motion);
        if (c < t) {
            t = c;
        }
        a->timer = t;
    }
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        a->unkCC[0] = (w.vx << 6) / r;
        a->unkCC[1] = (w.vy << 6) / r;
        a->unkCC[2] = (w.vz << 6) / r;
    }
    func_8004E214(&a->motion, r, &w);
}

/* Fires a scripted volley of n shots, each from one ShotSpec s (a table's row): the variable
   arguments give each shot's part indices and, for the 0x800 kind, its offsets and target. It aims along
   its part or, with flag 0x8000 or no model, along the motion's angles, then fires by the spec's
   family and kind. rec is the shot's hit record, from arg1 to arg3. */
void func_800768F8(Actor *a, s32 arg1, s32 arg2, s32 arg3, ShotSpec *s, s32 n, ...) {
    SVECTOR seg[2];
    SVECTOR unused; /* retail keeps these bytes and never touches them */
    SVECTOR d;
    SVECTOR r;
    struct {
        u8 unk0;
        s16 unk2;
        u8 unk4;
    } rec;
#ifdef AC_NATIVE
    va_list ap;
    s32 snd = 0;
    s32 x;
    s32 y;
    s32 k;

    va_start(ap, n);
#else
    s32 *p;
    s32 snd;
    s32 x;
    s32 y;
    s32 k;

    p = &n;
#endif
    rec.unk0 = arg1;
    rec.unk2 = arg2;
    rec.unk4 = arg3;
    while (--n != -1) {
        if ((s->flags & 0x8000) || a->model == NULL) {
            goto straight;
        }
#ifdef AC_NATIVE
        x = va_arg(ap, s32);
        y = va_arg(ap, s32);
#else
        x = *++p;
        y = *++p;
#endif
#ifdef AC_NATIVE
        if (func_800732FC((Obj800732FC *)a, (uptr)seg, s->flags & 0xFF, s->unk2, 2, x, y) == 0) {
#else
        if (((s32 (*)())func_800732FC)(a, seg, s->flags & 0xFF, s->unk2, 2, x, y) == 0) {
#endif
            goto next;
        }
        d.vx = seg[1].vx - seg[0].vx;
        d.vy = seg[1].vy - seg[0].vy;
        d.vz = seg[1].vz - seg[0].vz;
    shoot:
        switch (s->flags & 0x7000) {
        case 0:
            if (snd != 0xFF) {
                snd = s->snd;
            }
            switch (s->flags & 0xF00) {
            case 0:
                func_80084B44((s32)a, (Vec3s *)&rec, seg, &d, s->speed, s->unk6, s->unkC, (CVECTOR *)s->col, s->unk8,
                              s->unkA, s->unkE, &s->unk18, &s->unk1C, 0, snd);
                break;
            case 0x100:
                func_80084D98((s32)a, (Vec3s *)&rec, (Sub8004F1D4 *)seg, &d, s->speed, s->unk6, s->unkC, s->unk8,
                              s->unkA, s->unkE, &s->unk18, &s->unk1C, 0, snd);
                break;
            case 0x800:
                func_80014AE4(d.vx, d.vy, d.vz, &r);
#ifdef AC_NATIVE
                r.vx += va_arg(ap, s32);
                r.vy += va_arg(ap, s32);
                func_80084F94((uptr)a, (Vec3s *)&rec, (uptr)seg, &r, &d, s->unkC, s->unkA, s->unkE, va_arg(ap, void *));
#else
                r.vx += *++p;
                r.vy += *++p;
                func_80084F94((uptr)a, (Vec3s *)&rec, (uptr)seg, &r, &d, s->unkC, s->unkA, s->unkE, *++p);
#endif
                break;
            case 0x900:
                func_80086A98((uptr)a, (Sub8004F1D4 *)seg, (uptr)&d, (Vec3s *)&rec, s->unkA, 0x34, NULL);
                break;
            case 0xA00:
                func_80014AE4(d.vx, d.vy, d.vz, &r);
                func_80014338(&d, s->speed, &d);
                func_800850F4((s32)a, (Vec3s *)&rec, (Sub8004F1D4 *)seg, &r, &d, s->unkC, s->unkA, s->unkE);
                break;
            }
            snd = 0xFF;
            break;
        case 0x2000:
            func_80087660((s32)a, (Sub8004F1D4 *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8);
            break;
        case 0x4000:
            func_80014AE4(d.vx, d.vy, d.vz, &r);
            func_80087E08((s32)a, (Sub8004F1D4 *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8, 0, &r);
            break;
        case 0x6000:
            func_800870B8((s32)a, (Sub8004F1D4 *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8);
            break;
        case 0x7000:
            k = (s16)(s->unk6 / 600);
            VectorNormalSS(&d, &seg[1]);
            seg[1].vx = (seg[1].vx * 75) >> 9;
            seg[1].vy = (seg[1].vy * 75) >> 9;
            seg[1].vz = (seg[1].vz * 75) >> 9;
            func_80014AE4(d.vx, d.vy, d.vz, &r);
            func_800850F4((s32)a, (Vec3s *)&rec, (Sub8004F1D4 *)seg, &r, &seg[1], 0x31, 0, k);
            break;
        }
        goto next;
    straight:
#ifdef AC_NATIVE
        x = va_arg(ap, s32);
        (void)va_arg(ap, s32);
#else
        x = *++p;
        p++;
#endif
#ifdef AC_NATIVE
        if (func_800732FC((Obj800732FC *)a, (uptr)seg, s->flags & 0xFF, s->unk2, 1, x) != 0) {
#else
        if (((s32 (*)())func_800732FC)(a, seg, s->flags & 0xFF, s->unk2, 1, x) != 0) {
#endif
            r.vx = -a->motion.unk12.vx;
            if (a->motion.unk12.vz != 0) {
                r.vy = a->unk10.vy - a->motion.unk12.vz;
            } else {
                r.vy = a->unk10.vy - a->motion.unk12.vy;
            }
            func_80014774(&r, &d);
            goto shoot;
        }
    next:
        ;
    }
#ifdef AC_NATIVE
    va_end(ap);
#endif
}

Sub80076F38 *func_80076EBC(Obj80076F38 *arg0, Obj80076F38 *arg1, Sub8004DE88 *arg2) {
    s32 seg[8];

    seg[0] = ((Actor *)arg0)->unk8.vx;
    seg[2] = ((Actor *)arg0)->unk8.vz;
    seg[1] = ((Actor *)arg0)->unk8.vy - (((Actor *)arg0)->height >> 1);
    seg[3] = ((Actor *)arg1)->unk8.vx;
    seg[5] = ((Actor *)arg1)->unk8.vz;
    seg[4] = ((Actor *)arg1)->unk8.vy - (((Actor *)arg1)->height >> 1);
    return (Sub80076F38 *)func_8006F95C(seg, arg2, 7);
}

s32 func_80076F38(Obj80076F38 *arg0) {
    Sub8004DE88 sp10;
    Obj80076F38 *other;
    Sub80076F38 *hit;

    other = arg0->unk48;
    if (other == NULL) {
        return 0;
    }
    if (other->unk0 == 0) {
        return 0;
    }
    hit = func_80076EBC(arg0, other, &sp10);
    if (hit == NULL) {
        return 1;
    }
    return hit->unk4->unk6 == 0x30;
}

void func_80076FA0(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7) {
    SVECTOR v;

    if (a->model == NULL) {
        return;
    }
#ifdef AC_NATIVE
    if (func_800732FC((Obj800732FC *)a, (uptr)&v, arg1, arg2, 1, arg3) == 0) {
#else
    if (((s32 (*)())func_800732FC)(a, &v, arg1, arg2, 1, arg3) == 0) {
#endif
        return;
    }
    v.vy = a->unk2E;
    func_80085948(0, (void *)&v, 0x28, arg4, arg5, arg4 >> 2, arg5 >> 2, -arg4 >> 5, -arg5 >> 3, arg5 >> 2,
                  arg6, arg7);
}

void func_8007707C(Obj8007618C *arg0, s32 arg1, s32 arg2) {
    SVECTOR v;
    Spark *obj;

#ifdef AC_NATIVE
    if (rand() < 0x2000 && func_800732FC((Obj800732FC *)arg0, (uptr)&v, arg1, arg2, 1, 0) != 0) {
#else
    if (rand() < 0x2000 && ((s32 (*)())func_800732FC)(arg0, &v, arg1, arg2, 1, 0) != 0) {
#endif
        v.vx += (rand() & 0x1F) - 0x10;
        v.vz += (rand() & 0x1F) - 0x10;
        obj = (Spark *)func_80085500(0, (void *)&v, &D_8008A218);
        obj->unkB8 = (rand() & 1) + 0x20;
    }
}

void func_80077148(Obj80077248 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    Sub8004F1D4 pos;

    pos.unk0 = arg0->unk8;
    pos.unk4 = arg0->unkC;
    pos.unk2 = arg0->unk2E;
    func_80085948(0, &pos, 0x28, arg1, arg2, arg1 >> 2, arg2 >> 2, -arg1 >> 5, -arg2 >> 3, arg2 >> 2, arg3, arg4);
}

void func_800771CC(Obj800771CC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7) {
    Sub800771CC sp28;

    sp28.unk0 = arg0->unk8;
    sp28.unk4 = arg0->unkC;
    sp28.unk2 = arg0->unk2E;
    func_80085A88(0, &sp28, arg1, arg2, 0x28, arg3, arg4, arg5, arg6, arg7);
}

void func_80077248(Obj80077248 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s16 y;
    s16 top;

    y = arg0->unkA;
    top = arg0->unk2E;
    if (y + arg1 >= top && top >= y - arg0->unk2A) {
        if (y < top) {
            arg3 -= top - y;
        }
        func_80077148(arg0, arg2, arg3 + func_80014D78(arg3 >> 2), 0x42, D_8019D838 + 0x1F00);
    }
}

void func_800772E8(Actor *a) {
    Target *t;

    D_8019D840 = 1;
    t = func_80073D5C(a, 0x1000);
    if (t != NULL) {
        a->unk2C = t->d.vy;
        a->unk30 = (Area *)t->unk4 - (Area *)D_801C40F0;
    } else {
        a->unk2C = 0x7FFF;
        a->unk30 = -1;
    }
    t = (Target *)func_8006C95C(1);
    if (t != NULL) {
        a->unk2E = t->d.vy;
    } else {
        a->unk2E = 0x7FFF;
    }
    D_8019D840 = 0;
}

/* The pause: if a player pressed start, it clears their flags, draws "pause" on the shown buffer, silences the music and
   stops the CD, then waits for start to be let go, pressed and let go again (or for the link to end the game, which
   leaves it at once). Select with start quits. On leaving, the CD resumes, the song's clock moves on by the time paused
   and the volume returns. */
void func_8007738C(void) {
    POLY_FT4 poly;
    POLY_FT4 *p;
    POLY_FT4 *q;
    Elem80056B58 *e;
    s32 start;
    volatile u8 *c;
    s32 *s;

    p = &poly;
    if (!(((Player80039D18 *)D_80039D30)->unk8 & 0x800)) {
        if (!(((Player80039D18 *)D_80039D34)->unk8 & 0x800)) {
            return;
        }
    } else {
        *(s32 *)((Player80039D18 *)D_80039D30)->unk254 &= 0xFFFEFFFF;
        ((BitFlag0 *)&D_80194740)->b0 = 0;
    }
    DrawSync(0);
    e = ((Obj80056B58 *)&D_8019D850)->unk4;
    if (D_8019D850 == 0) {
        e++;
    }
    e->unk4[0x18] = 0;
    PutDrawEnv(e->unk4);
    q = p;
    e->unk4[0x18] = 1;
    q->r0 = 0x0;
    q->g0 = 0xFA;
    q->b0 = 0x0;
    q->clut = 0x7D10;
    q->tpage = 0x1E;
    q->x0 = 0x79;
    q->y0 = 0x6D;
    q->x1 = 0xC7;
    q->y1 = 0x6D;
    q->x2 = 0x79;
    q->y2 = 0x83;
    q->x3 = 0xC7;
    q->y3 = 0x83;
    q->u0 = 0x31;
    q->v0 = 0xC9;
    q->u1 = 0x7F;
    q->v1 = 0xC9;
    q->u2 = 0x31;
    q->v2 = 0xDF;
    q->u3 = 0x7F;
    q->v3 = 0xDF;
    setlen(q, 9);
    q->code = 0x2E;
    DrawPrim(q);
    DrawSync(0);
    SsSetMVol(0, 0);
    c = &D_80041BC2;
#ifdef AC_NATIVE
    if (*c == 0xFF) {
        *c = 0;
    }
#else
    while (*c == 0xFF) {
    }
#endif
    if (D_80041BBE != 0xFFFF) {
        start = func_8001628C();
        while (CdControl(9, 0, 0) == 0) {
        }
    }
    while (1) {
        VSync(2);
        func_80077E10();
        if (D_800895C8 != 0) {
            return;
        }
        if (!(((Player80039D18 *)D_80039D30)->unk8 & 0x800) && !(((Player80039D18 *)D_80039D34)->unk8 & 0x800)) {
            break;
        }
        if (((Player80039D18 *)D_80039D30)->unk8 == 0x890) {
            *(s32 *)((Player80039D18 *)D_80039D30)->unk254 |= 0x10000;
        }
        if (((Player80039D18 *)D_80039D30)->unk8 == 0x860) {
            ((BitFlag0 *)&D_80194740)->b0 = 1;
        }
        if (((Player80039D18 *)D_80039D34)->unk8 == 0x890) {
            *(s32 *)((Player80039D18 *)D_80039D34)->unk254 |= 0x10000;
        }
    }
    do {
        VSync(2);
        func_80077E10();
        if (D_800895C8 != 0) {
            return;
        }
    } while (!(((Player80039D18 *)D_80039D30)->unk8 & 0x800) && !(((Player80039D18 *)D_80039D34)->unk8 & 0x800));
    do {
        VSync(2);
        func_80077E10();
        if (D_800895C8 != 0) {
            return;
        }
    } while ((((Player80039D18 *)D_80039D30)->unk8 & 0x800) || (((Player80039D18 *)D_80039D34)->unk8 & 0x800));
    if (D_80041BBE != 0xFFFF) {
        while (CdRead2(0xC8) == 0) {
        }
        s = &D_80041BC4;
        *s += func_8001628C() - start;
    }
    SsSetMVol(D_80041BBB, D_80041BBB);
    ((Player80039D18 *)D_80039D30)->unk8 = 0;
    ((Player80039D18 *)D_80039D34)->unk8 = 0;
}

void func_80077798(Obj800732FC *arg0, s32 arg1) {
    Actor *a = (Actor *)arg0;
    SVECTOR saved = a->unk8;

    ((EngGlobals *)&D_8019D830)->cur = a;
    ((EngGlobals *)&D_8019D830)->curArg = (void *)arg1;
    if (a->think != NULL) {
        a->think(a);
        a->unk10.pad = func_8006DB54(a->unk10.pad, (Obj8008825C *)&a->unk8);
    }
    if (a->unk58 != NULL) {
        a->unk58(a);
    }
    a->prev = saved;
}

Obj80077854 *func_80077854(void) {
    return NULL;
}

/* The actor (of the two from D_8019B550) whose first word is key, or 0. */
s32 func_8007785C(key)
s32 key;
{
    s32 *p = (s32 *)D_8019B550;
    s32 i = 2;

    do {
        if (*p == key) {
            return (s32)p;
        }
        p += 0x5C;
    } while (--i != 0);
    return 0;
}

/* Sets up an actor slot from its spawn record: the record marked live (1) with the slot's index, the
   kind's ActorDef (D_8019B4A0, whose two actors follow at 0xB0, so retail finds them from it),
   size, clip, hit points, position and angles from the record, and everything else cleared. */
void func_80077894(Obj80077854 *arg0, u8 *arg1) {
    Actor *a = (Actor *)arg0;
    SpawnRec *rec = (SpawnRec *)arg1;
    ActorDef *def;

    def = &D_8019B4A0[rec->def];
    rec->state = 1;
    rec->unk1 = a - (Actor *)((u8 *)D_8019B4A0 + 0xB0);
    a->rec = rec;
    a->def = def;
    a->side = 3;
    a->unk38 = 0;
    a->unk162 = a->unk164 = rec->unk1A;
    a->hp = rec->hp;
    a->width = a->motion.unk6 = def->width;
    a->height = a->motion.unk8 = def->height;
    a->unk18.pad = def->unk4;
    a->motion.clip = def->clip;
    a->unk32 = (rec->flags >> 4) & 2;
    a->unk8.vx = rec->x;
    a->unk8.vy = rec->y - 1;
    a->unk8.vz = rec->z;
    a->unk8.pad = rec->def;
    a->unkFC = rec->unk22;
    a->unk10 = rec->rot;
    a->unk2E = 0x7FFF;
    a->link = NULL;
    a->motion.mode = 0;
    a->motion.frame = 0;
    a->motion.unk1 = 0xFF;
    a->motion.unk4[0] = 4;
    a->unk2C = a->unk8.vy;
    a->unk30 = a->unk10.pad;
    a->motion.unk12 = D_80039C78;
    a->motion.unk12.pad = -1;
    a->motion.aux = 0;
    a->model = NULL;
    a->unk148 = 0;
    a->unk15C = 0;
    a->unk3E = 0;
    a->unk3F = 0;
    a->unk40 = 0xFF;
    a->unk3D = 0;
    a->unk3C = 0;
    a->mode = 0;
    a->think = NULL;
    a->unk50 = NULL;
    a->unk54 = NULL;
    a->unk58 = NULL;
    a->unk5C = NULL;
}

void func_80077A7C(u8 *arg0) {
    Obj80077854 *obj;

    if (arg0 >= D_8019B5A8) {
        obj = func_80077854();
        if (obj != NULL) {
            func_80077894(obj, arg0);
            D_8019B484->unk20[obj->unkE](obj);
        }
    }
}

void func_80077AF8(uptr arg0, uptr arg1) {
    Actor *a = (Actor *)arg0;
    SpawnRec *r = (SpawnRec *)arg1;

    r->state = 0;
    if (!(r->flags & 0x10)) {
        r->hp = a->hp;
        r->x = a->unk8.vx;
        r->y = a->unk8.vy;
        r->z = a->unk8.vz;
        r->rot = a->unk10;
    }
    if (a->model != NULL) {
        func_800552A4(a->model);
    }
    a->rec = NULL;
}

void func_80077B9C(Actor *a) {
    SpawnRec *r = a->rec;

    if (a->unk36 & 2) {
        s32 *p = &D_80048614;

        *p += (u16)(r->unk1A / 200);
    }
    ((ActorOps *)D_8019B484)->remove(a);
    func_80077AF8((uptr)a, (uptr)r);
    if (!(r->flags & 0x10)) {
        r->state = 3;
    }
}

void func_80077C48(s32 arg0) {
    s32 ret;

    ret = func_8007785C(arg0);
    if (ret != 0) {
        func_80077AF8(ret, arg0);
    }
}

/* The player's turn input: a change in the turn buttons (0x2A2 / 0x2A6) clears the lockout; with both
   held the turn stops and is locked out for 10 frames; one of them builds the acceleration by 8 (to
   0x30 either way), neither lets it fall back by 0x10; the rate adds it, within 0x300. The player
   global is read at every use, so it is loaded again after each store, as retail does. */
void func_80077C80(void) {
    if ((PLAYER->unk8 & (PLAYER->unk2A6 | PLAYER->unk2A2))
        != (PLAYER->unkC & (PLAYER->unk2A6 | PLAYER->unk2A2))) {
        PLAYER->unk224 = 0;
    }
    if (PLAYER->unk224 == 0) {
        if ((PLAYER->unk8 & (PLAYER->unk2A6 | PLAYER->unk2A2))
            == (PLAYER->unk2A6 | PLAYER->unk2A2)) {
            PLAYER->unk222 = 0;
            PLAYER->unk220 = 0;
            PLAYER->unk224 = 10;
        } else {
#ifdef AC_NATIVE
            s32 pitch = fdat203_pitch_axis();
            s32 target = (pitch * 0x30) / 4096;
            if (pitch > 0 && target == 0) {
                target = 1;
            } else if (pitch < 0 && target == 0) {
                target = -1;
            }
            if (target > 0) {
                if (PLAYER->unk222 < target) {
                    PLAYER->unk222 += 8;
                    if (PLAYER->unk222 > target) {
                        PLAYER->unk222 = target;
                    }
                } else if (PLAYER->unk222 > target) {
                    PLAYER->unk222 -= 0x10;
                    if (PLAYER->unk222 < target) {
                        PLAYER->unk222 = target;
                    }
                }
            } else if (target < 0) {
                if (PLAYER->unk222 > target) {
                    PLAYER->unk222 -= 8;
                    if (PLAYER->unk222 < target) {
                        PLAYER->unk222 = target;
                    }
                } else if (PLAYER->unk222 < target) {
                    PLAYER->unk222 += 0x10;
                    if (PLAYER->unk222 > target) {
                        PLAYER->unk222 = target;
                    }
                }
            } else if (PLAYER->unk222 > 0) {
                PLAYER->unk222 -= 0x10;
                if (PLAYER->unk222 < 0) {
                    PLAYER->unk222 = 0;
                }
            } else if (PLAYER->unk222 < 0) {
                PLAYER->unk222 += 0x10;
                if (PLAYER->unk222 > 0) {
                    PLAYER->unk222 = 0;
                }
            }
#else
            if (PLAYER->unk2A6 & PLAYER->unk8) {
                PLAYER->unk222 += 8;
                if (PLAYER->unk222 > 0x30) {
                    PLAYER->unk222 = 0x30;
                }
            } else if (PLAYER->unk2A2 & PLAYER->unk8) {
                PLAYER->unk222 -= 8;
                if (PLAYER->unk222 < -0x30) {
                    PLAYER->unk222 = -0x30;
                }
            } else if (PLAYER->unk222 > 0) {
                PLAYER->unk222 -= 0x10;
                if (PLAYER->unk222 < 0) {
                    PLAYER->unk222 = 0;
                }
            } else if (PLAYER->unk222 < 0) {
                PLAYER->unk222 += 0x10;
                if (PLAYER->unk222 > 0) {
                    PLAYER->unk222 = 0;
                }
            }
#endif
            PLAYER->unk220 += PLAYER->unk222;
            if (PLAYER->unk220 > 0x300) {
                PLAYER->unk220 = 0x300;
                PLAYER->unk222 = 0;
            } else if (PLAYER->unk220 < -0x300) {
                PLAYER->unk220 = -0x300;
                PLAYER->unk222 = 0;
            }
        }
    } else {
        PLAYER->unk224--;
    }
}

/* The pads over the link: one exchange per frame. Sends this side's pad word with 'R', 'C', a random byte and a
   checksum (the frame counter plus both sides' last pad bytes), stores the word that came back, and flags a
   desync (0x100, 0x200) or a timeout (0x300) in D_8019B48C.
   Matching notes: the arguments of the read go through locals so that only `a1 = rx` is set after the last
   volatile store and lands in the jal's delay slot. The always-false `(u8)pad & 0x100` test (folded by combine)
   is a code-less block boundary before the call: the a1 set is alone with the jal in its block, so neither
   scheduling pass can lift it over the D_8004A28C store, while fd's load and `a = 8` stay in the block above
   (fd's second set in the dead arm keeps its load from being a birth, so sched1 floats it into the sum; the
   dead `a = 0` makes CSE forget a's 8, so the count is passed from a's register). `a` is the pad word, shifted
   in place, and then the count, which gives it a2 by preference; p2 is handed to the read as a fourth
   argument it ignores, the only use that keeps p2 live at the a1 set and so in a3 (retail leaves p2 in a3 at
   the call). The do-while(0) ends CSE's and the scheduler's reach before the D_8004A29E store, as before. The
   checksum's partial sum goes through a `u8` (`s = D_8008A21C + a; a >>= 8;`): an s32 loses the narrowing to the
   byte store and reads D_8008A21C with lhu.
   CAVEAT, not plausible original source: func_80029B70 (the link read) takes three arguments; the fourth, p2,
   compiles only because fdat203.h leaves it unprototyped. It emits no code (p2 is already in a3), and nothing
   else found keeps p2 live at the call: a dead closing test on p2 gives it a1 (166/172). */
void func_80077E10(void) {
    s32 r;
    s32 pad;
    s32 a;
    s32 b;
    s32 *p1;
    s32 *p2;
    s32 *q1;
    s32 *q2;
    s32 fd;
    u8 s;

#ifdef AC_NATIVE
    if (g_fdat203_rb_active) {
        (void)rand();
        p1 = (s32 *)D_80039D30;
        p2 = (s32 *)D_80039D34;
        *(s32 *)((u8 *)p1 + 4) = *(s32 *)((u8 *)p1 + 0);
        *(s32 *)((u8 *)p1 + 0) = (s32)g_fdat203_rb_local_in.buttons;
        *(s32 *)((u8 *)p2 + 4) = *(s32 *)((u8 *)p2 + 0);
        *(s32 *)((u8 *)p2 + 0) = (s32)g_fdat203_rb_remote_in.buttons;
        goto done;
    }
#endif

    if (D_800895C8 == 0) {
        r = rand();
#ifdef AC_NATIVE
        if (fdat203_in_continue_prompt()) {
            pad = (u16)(func_80016A84(1) & 0x0060u);
        } else {
            pad = Ac1_TranslatePad(0, (u16)func_80016A84(1));
        }
#else
        pad = func_80016A84(1);
#endif
        if (func_8004BEB0() != 0) {
            if (((volatile u8 *)D_80049F90[0].rx)[1] != D_8004A299) {
                s32 *p = &D_8019B48C;

                *p |= 0x100;
                if (D_8019B490 == 0) {
                    D_8019B490 = 0x50;
                }
            }
            if (((volatile u8 *)D_80049F90[0].rx)[6] != D_8004A29E) {
                s32 *p = &D_8019B48C;

                *p |= 0x200;
                if (D_8019B490 == 0) {
                    D_8019B490 = 0x50;
                }
            }
            do {
                p1 = (s32 *)D_80039D30;
                p2 = (s32 *)D_80039D34;
                *(s32 *)((u8 *)p1 + 4) = *(s32 *)((u8 *)p1 + 0);
                *(s32 *)((u8 *)p1 + 0) = D_80049F90[0].tx[1];
                *(s32 *)((u8 *)p2 + 4) = *(s32 *)((u8 *)p2 + 0);
                *(s32 *)((u8 *)p2 + 0) = D_80049F90[0].rx[1];
                D_80049F90[0].tx[1] = pad;
                D_8004A298 = 0x52;
                D_8004A29F = 0x43;
            } while (0);
            D_8004A29E = r;
            a = *(s32 *)((u8 *)p1 + 8);
            b = *(s32 *)((u8 *)p2 + 8);
            fd = D_80049F90[0].rfd;
            s = D_8008A21C + a;
            a >>= 8;
            D_8004A299 = s + a + b + (b >> 8);
            a = 8;
            D_8004A28C = D_8004A293 = 0;
#ifdef AC_NATIVE
            func_80029B70(fd, D_80049F90[0].rx, a);
#else
            if ((u8)pad & 0x100) {
                a = 0;
                fd = 0;
            }
            func_80029B70(fd, D_80049F90[0].rx, a, p2);
#endif
            D_800895C4 = func_8001628C();
            func_80029B80(D_80049F90[0].wfd, D_80049F90[0].tx, 8);
            if (D_800895C8 == 0) {
                goto done;
            }
        }
        {
            s32 *p = &D_8019B48C;

            *p |= 0x300;
        }
        if (D_8019B490 == 0) {
            D_8019B490 = 0x50;
        }
    }
    ((Player80039D18 *)D_80039D34)->unk8 = 0;
    ((Player80039D18 *)D_80039D30)->unk8 = 0;
done:
    q1 = (s32 *)D_80039D30;
    q2 = (s32 *)D_80039D34;
    *(s32 *)((u8 *)q1 + 12) = *(s32 *)((u8 *)q1 + 8);
    *(s32 *)((u8 *)q2 + 12) = *(s32 *)((u8 *)q2 + 8);
    if (!(D_8019B48C & 0x400)) {
        *(s32 *)((u8 *)q1 + 8) = *(s32 *)((u8 *)q1 + 0);
        *(s32 *)((u8 *)q2 + 8) = *(s32 *)((u8 *)q2 + 0);
    } else {
        *(s32 *)((u8 *)q2 + 8) = 0;
        *(s32 *)((u8 *)q1 + 8) = 0;
    }
    D_8008A21C++;
}

void func_800780C0(void) {
    Obj800732FC *obj;

    func_80077E10();
#ifdef AC_NATIVE
    if (D_800895C8 == 0 && !g_fdat203_rb_active) {
        func_8007738C();
    }
#else
    if (D_800895C8 == 0) {
        func_8007738C();
    }
#endif
    D_80039D18 = &D_80040FA0[0];
    func_80077C80();
    obj = D_80039D18->unk394;
    if (obj->unk54 != NULL) {
        ((void (*)(Obj800732FC *, s32))obj->unk54)(obj, 0);
    }
    if (obj->unk0 != NULL) {
        func_80077798(obj, 0);
    }
    D_80039D18 = &D_80040FA0[1];
    func_80077C80();
    obj = D_80039D18->unk394;
    if (obj->unk54 != NULL) {
        ((void (*)(Obj800732FC *, s32))obj->unk54)(obj, 0);
    }
    if (obj->unk0 != NULL) {
        func_80077798(obj, 1);
    }
}

void func_800781BC(void) {
    s32 *p = &D_8019D83C;

    func_800780C0();
    (*p)++;
}

void func_800781F0(void) {
    u16 r;

    if (D_80039D18 == D_80039D30) {
        r = D_80039D18->unk28C;
        func_80081914(D_80039D18->unk288, D_80039D18->unk28A, r, r * r, D_80039D18->unk28E,
                      D_80039D18->unk2AC, D_80039D18->unk2AD, &D_80039D18->unk2C0);
    }
}

void func_80078258(Obj800732FC *arg0, s32 arg1, s32 arg2) {
    s16 v;
    u16 val;

#ifdef AC_NATIVE
    {
        s32 yaw = fdat203_yaw_axis();
        s32 target = (yaw * arg2) / 4096;
        if (yaw > 0 && target == 0) {
            target = 1;
        } else if (yaw < 0 && target == 0) {
            target = -1;
        }
        v = arg0->unk18.unk2;
        if (v < target) {
            s32 next = v + arg1;
            arg0->unk18.unk2 = (s16)((next > target) ? target : next);
        } else if (v > target) {
            s32 next = v - arg1;
            arg0->unk18.unk2 = (s16)((next < target) ? target : next);
        }
        (void)val;
    }
#else
    if (D_80039D18->unk8 & D_80039D18->unk294) {
        val = arg0->unk18.unk2 + arg1;
    } else if (D_80039D18->unk8 & D_80039D18->unk296) {
        val = arg0->unk18.unk2 - arg1;
    } else {
        v = arg0->unk18.unk2;
        if (v > 0) {
            if (arg1 < v) {
                arg0->unk18.unk2 = v - arg1;
            } else {
                arg0->unk18.unk2 = 0;
            }
            goto clamp;
        }
        if (v >= -arg1) {
            arg0->unk18.unk2 = 0;
            goto clamp;
        }
        val = v + arg1;
    }
    arg0->unk18.unk2 = val;
clamp:
#endif
    if (arg0->unk18.unk2 > arg2) {
        arg0->unk18.unk2 = arg2;
    }
    if (arg0->unk18.unk2 < -arg2) {
        arg0->unk18.unk2 = -arg2;
    }
    arg0->unk10.unk0 += arg0->unk18.unk0;
    arg0->unk10.unk2 += arg0->unk18.unk2;
}

/* FDAT_202's func_80079904 for this unit: the motion stepped (func_8004EFC8, func_8004EE68), and the
   handler run when its count runs out. */
void func_80078344(Obj800732FC *arg0) {
    func_8004EFC8(&arg0->unk64, &arg0->unk8);
    func_8004EE68(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

/* func_80078344 with func_8004EEC4. */
void func_800783C0(Obj800732FC *arg0) {
    func_8004EFC8(&arg0->unk64, &arg0->unk8);
    func_8004EEC4(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

/* Steps an actor with the player's turn rates (0x214 / 0x216) and, while side 1's nearest target is
   within its height, fires at set frames of its motion: func_800771CC at frame 6 of mode 0x16,
   else func_80076FA0 from either pair of parts (the player's 0x2B0 / 0x2B2) at the frames its
   arm data gives (bytes 4 and 0, plus one). */
void func_8007843C(Actor *a) {
    func_80078258((Obj800732FC *)a, D_80039D18->unk214, D_80039D18->unk216);
#ifdef AC_NATIVE
    if (a == (Actor *)D_80039D18->unk394) {
        int pidx = (D_80039D18 == &D_80040FA0[1]) ? 1 : 0;
        if (g_fdat203_walk_analog[pidx] && g_fdat203_walk_speed_q8[pidx] > 0 &&
            a->unk3D == 0x10 && a->motion.mode >= 1 && a->motion.mode <= 0x13 && a->motion.unk2 > 0) {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = fdat203_move_vector(&fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 rem = a->motion.unk2;
                s32 scaled_len = (s32)(((s64)g_fdat203_walk_speed_q8[pidx] * rem * mag + (1LL << 19)) >> 20);
                SVECTOR dir;
                Sub8004DE88 step;
                SVECTOR sv;
                if (scaled_len == 0) {
                    scaled_len = 1;
                }
                func_80014728(a->unk10.vy + ratan2(left, fwd), (void *)&dir);
                step.unk0 = (s16)((dir.vx * scaled_len) >> 12);
                step.unk2 = 0;
                step.unk4 = (s16)((dir.vz * scaled_len) >> 12);
                func_80073E34((Obj800732FC *)a, &step);
                sv.vx = step.unk0;
                sv.vy = step.unk2;
                sv.vz = step.unk4;
                func_8004E214(&a->motion, rem, &sv);
            }
        }
    }
#endif
    if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
        if (a->motion.mode == 0x16) {
            if (a->motion.frame == 6) {
                func_800771CC((Obj800771CC *)a, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        } else if (a->motion.frame == ((u8 *)D_80039D18->unk4C)[4] + 1) {
            func_80076FA0(a, PLAYER->parts[0][0], PLAYER->parts[0][1], 0,
                          0x50, 0xC8, 0x41, NULL);
        } else if (a->motion.frame == ((u8 *)D_80039D18->unk4C)[0] + 1) {
            func_80076FA0(a, PLAYER->parts[1][0], PLAYER->parts[1][1], 0,
                          0x50, 0xC8, 0x41, NULL);
        }
    }
    if (func_8004F240((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

void func_800785AC(Obj800732FC *arg0) {
    s32 unused[2];
    s16 v;
    s16 v2;

    v = arg0->unkCC.unk0;
    if (v > 0) {
        if (D_80039D18->unk261 < v) {
            arg0->unkCC.unk0 = v - D_80039D18->unk261;
        } else {
            arg0->unkCC.unk0 = 0;
        }
    } else if (v < -D_80039D18->unk261) {
        arg0->unkCC.unk0 = v + D_80039D18->unk261;
    } else {
        arg0->unkCC.unk0 = 0;
    }
    v2 = arg0->unkCC.unk4;
    if (v2 > 0) {
        if (D_80039D18->unk261 < v2) {
            arg0->unkCC.unk4 = v2 - D_80039D18->unk261;
        } else {
            arg0->unkCC.unk4 = 0;
        }
    } else if (v2 < -D_80039D18->unk261) {
        arg0->unkCC.unk4 = v2 + D_80039D18->unk261;
    } else {
        arg0->unkCC.unk4 = 0;
    }
}

void func_80078688(Obj800732FC *arg0) {
    if (func_8004F2F0(&arg0->unk64, &arg0->unk8, &arg0->unk10) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_800786E0(Obj800732FC *arg0) {
    func_80078258(arg0, D_80039D18->unk214, D_80039D18->unk216);
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80078748(Obj800732FC *arg0) {
    func_80078258(arg0, D_80039D18->unk214, D_80039D18->unk216);
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_800787B0(Obj800732FC *arg0) {
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
#ifdef AC_NATIVE
    {
        s32 str = fdat203_turn_strength(1);
        s32 target = (D_80039D18->unk216 * str) / 4096;
        s32 step = arg0->unkCC.unk2;
        if (step <= 0) {
            step = D_80039D18->unk214;
        }
        if (str > 0 && target == 0) {
            target = 1;
        }
        if (arg0->unkCC.unk0 < target) {
            s32 next = arg0->unkCC.unk0 + step;
            arg0->unkCC.unk0 = (s16)((next > target) ? target : next);
        } else if (arg0->unkCC.unk0 > target) {
            s32 next = arg0->unkCC.unk0 - step;
            arg0->unkCC.unk0 = (s16)((next < target) ? target : next);
        }
    }
#else
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 > D_80039D18->unk216) {
        arg0->unkCC.unk0 = D_80039D18->unk216;
    }
#endif
    arg0->unk10.unk2 += arg0->unkCC.unk0;
    func_8004CE38(D_80039D18->unk4C->unk11, D_8019D838 + 0x1200, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
}

void func_8007888C(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    func_800787B0(arg0);
}

void func_800788C0(Obj800732FC *arg0) {
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
#ifdef AC_NATIVE
    {
        s32 str = fdat203_turn_strength(0);
        s32 target = -((D_80039D18->unk216 * str) / 4096);
        s32 step = -arg0->unkCC.unk2;
        if (step <= 0) {
            step = D_80039D18->unk214;
        }
        if (str > 0 && target == 0) {
            target = -1;
        }
        if (arg0->unkCC.unk0 > target) {
            s32 next = arg0->unkCC.unk0 - step;
            arg0->unkCC.unk0 = (s16)((next < target) ? target : next);
        } else if (arg0->unkCC.unk0 < target) {
            s32 next = arg0->unkCC.unk0 + step;
            arg0->unkCC.unk0 = (s16)((next > target) ? target : next);
        }
    }
#else
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 < -D_80039D18->unk216) {
        arg0->unkCC.unk0 = -D_80039D18->unk216;
    }
#endif
    arg0->unk10.unk2 += arg0->unkCC.unk0;
    func_8004CE38(D_80039D18->unk4C->unk11, D_8019D838 + 0x1200, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
}

void func_800789A4(Obj800732FC *arg0) {
    func_8004EEC4(&arg0->unk64);
    func_800788C0(arg0);
}

/* Steps an actor with the player's turn (its 0x218 / 0x21A rates, by func_80078258), with the turn
   sound while either input bit is held; damps unkCC's x and z by an eighth (0 at 0x200 or less). */
void func_800789D8(Obj800732FC *arg0) {
    func_80078258(arg0, PLAYER->unk218, PLAYER->unk21A);
    if (D_80039D18->unk8 & (D_80039D18->unk294 | D_80039D18->unk296)) {
        func_8004CE38(D_80039D18->unk4C->unk11, D_8019D838 + 0x1200, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
    }
    arg0->unkCC.unk2 = 0;
    if (ABS(arg0->unkCC.unk0) < 0x201) {
        arg0->unkCC.unk0 = 0;
    } else {
        arg0->unkCC.unk0 -= arg0->unkCC.unk0 >> 3;
    }
    if (ABS(arg0->unkCC.unk4) < 0x201) {
        arg0->unkCC.unk4 = 0;
    } else {
        arg0->unkCC.unk4 -= arg0->unkCC.unk4 >> 3;
    }
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80078B0C(Obj800732FC *arg0) {
    arg0->unk148 &= 0xFFF0;
    arg0->unk15C &= ~D_80039D18->unk2BE;
}

/* Toggles the player's bits (D_80039D18's unk2BE) in a's unk15C and sets its three shades to
   match (dim when they were set, bright when not); low four bits of unk148 set. */
/* Toggles the player's bits (D_80039D18's unk2BE) in a's unk15C and sets its three shades to match
   (dim when they were set, bright when not); the low four bits of unk148 are set. */
void func_80078B38(u8 *a) {
    Player80039D18 *pl = (Player80039D18 *)D_80039D18;
    u32 bits = *(u32 *)(a + 0x15C);
    u16 mask;

    *(u16 *)(a + 0x148) |= 0xF;
    mask = pl->unk2BE;
    if (bits & mask) {
        *(u32 *)(a + 0x15C) = bits & ~mask;
        a[0x14A] = 0x3C;
        a[0x14B] = 0x28;
        a[0x14C] = 0x14;
    } else {
        *(u32 *)(a + 0x15C) = bits | mask;
        a[0x14A] = 0xB4;
        a[0x14B] = 0xA0;
        a[0x14C] = 0x8C;
    }
}

void func_80078BA8(Obj800732FC *arg0) {
    arg0->unk15C ^= 1 << D_80039D18->unk2AB;
}

void func_80078BCC(Obj800732FC *arg0) {
    arg0->unk15C &= ~(1 << D_80039D18->unk2AB);
}

void func_80078BF8(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C |= 1 << arg1->unk3;
}

void func_80078C14(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk3;
}

void func_80078C30(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk3);
}

void func_80078C50(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk6;
}

void func_80078C6C(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk6);
}

void func_80078C8C(Obj800732FC *arg0) {
    if (!(arg0->unk148 & 0xF)) {
        func_8004D04C(1, &arg0->unk8, 0x50, -0x50);
        return;
    }
    func_8004CE38(0xB, D_8019D838 + 0x1000, &arg0->unk8, 0x50, 0x1F40, 0x2710, -0x30);
}

#ifdef AC_PIE
void func_80078D08(Actor *a, s32 mode, uptr arg2) {
#else
void func_80078D08(Actor *a, s32 mode, s32 arg2) {
#endif
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    func_800752C8((void *)a, 0x12, arg2);
    if (mode != -1) {
        func_8004EBA8((void *)&a->motion, mode, 1, 0);
    } else {
        a->motion.val = 1;
    }
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    func_800736CC((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w);
    func_8004E214(&a->motion, r, &w);
}

void func_80078E24(uptr owner, SVECTOR *seg, s16 *arg2) {
    SVECTOR d;
    SVECTOR hit;
    s32 v[6];
    s32 spec[1];
    s32 g;
    Target *t;
    Area *o;
    s32 k;

    k = 10;
    spec[0] = 0xFA581C4A;
    d.vx = seg[1].vx - seg[0].vx;
    d.vy = seg[1].vy - seg[0].vy;
    d.vz = seg[1].vz - seg[0].vz;
    g = func_8006C9D4(owner, (uptr)seg, (uptr)&d, (Obj8006C9D4 *)&hit);
    if (g != 0) {
        func_80082284(owner, g, arg2, &d.vx, (Obj8006C9D4 *)&hit);
        func_800860A4(g, (Obj8006C9D4 *)&hit, 0x14, 0x14, k, 1);
        func_8008569C(0, &hit, 0x1F4, 6, spec);
    }
    v[0] = seg[0].vx;
    v[1] = seg[0].vy;
    v[2] = seg[0].vz;
    v[3] = seg[1].vx;
    v[4] = seg[1].vy;
    v[5] = seg[1].vz;
    t = func_8006F95C(v, (Obj8006C9D4 *)&hit, 7);
    if (t == NULL) {
        return;
    }
    o = t->unk4;
    if (o->flags & 0x20000) {
        func_800860A4(g, (Obj8006C9D4 *)&hit, 0x14, 0x14, k, 1);
        func_8008569C(0, &hit, 0x1F4, 6, spec);
    }
    func_80082284(owner, (uptr)o, arg2, &d.vx, (Obj8006C9D4 *)&hit);
}

/* Sweeps the segment between two of a's parts (the player's bytes at 0x2AA / 0x2AB, by
   func_800732FC): tests the segment halfway from the last one, then the new one (func_80078E24),
   and keeps it as the last. Each use of the player global is read again, as retail does. */
void func_80078FE4(Obj800732FC *a, s16 *arg1) {
    SVECTOR seg[2];
    SVECTOR mid[2];

#ifdef AC_NATIVE
    if (func_800732FC((Obj800732FC *)a, (uptr)seg, PLAYER->unk2AA,
                      PLAYER->unk2AB, 2, 0, 1) != 0) {
#else
    if (((s32 (*)())func_800732FC)(a, seg, PLAYER->unk2AA,
                                   PLAYER->unk2AB, 2, 0, 1) != 0) {
#endif
        mid[0].vx = (PLAYER->seg[0].vx + seg[0].vx) >> 1;
        mid[0].vy = (PLAYER->seg[0].vy + seg[0].vy) >> 1;
        mid[0].vz = (PLAYER->seg[0].vz + seg[0].vz) >> 1;
        mid[1].vx = (PLAYER->seg[1].vx + seg[1].vx) >> 1;
        mid[1].vy = (PLAYER->seg[1].vy + seg[1].vy) >> 1;
        mid[1].vz = (PLAYER->seg[1].vz + seg[1].vz) >> 1;
        func_80078E24((uptr)a, mid, arg1);
        func_80078E24((uptr)a, seg, arg1);
        PLAYER->seg[0] = seg[0];
        PLAYER->seg[1] = seg[1];
    }
}

/* The player actor's blade swing from a stand: it turns to the locked target, sweeps on motion
   frames 7 to 11 (the segment starts on frame 6), and with the fire button, if its build allows,
   the blade throws a wave (func_80087E08) by the blade's kind (unk285): one, one bigger, three fanned
   or one heavy. It stops dead from frame 12 and bleeds off speed from 7 unless the button 0x290 is held. */
void func_80079144(Actor *a) {
    SVECTOR dir[3];
    Actor *t;
    s32 ang;
    s32 i;

    t = (Actor *)PLAYER->marks[0].target;
    if (t != NULL) {
        a->unk10.vy = func_800132CC(a->unk10.vy, (s16)-ratan2(t->unk8.vx - a->unk8.vx, t->unk8.vz - a->unk8.vz),
                                    (s16)PLAYER->unk216);
    }
    if (a->motion.frame == 0) {
        PLAYER->unk48 = 1;
    }
    if (a->motion.frame >= 3 && a->motion.frame < 0xC) {
        func_80078C8C((Obj800732FC *)a);
        func_80078B38((u8 *)a);
    } else {
        func_80078B0C((Obj800732FC *)a);
    }
    if ((u16)a->motion.frame < 0x15) {
        if (a->motion.frame == 8) {
            func_8004D04C(0xF, (Sub8004F1D4 *)&a->unk8, 0x78, 0);
        }
        func_80078BA8(a);
    } else {
        func_80078BCC(a);
    }
    if (a->motion.frame >= 7 && a->motion.frame < 0xC) {
        func_80078FE4(a, (s16 *)&PLAYER->blade);
#ifdef AC_NATIVE
        {
            Ac1BladeWaveSpec bw;
            int32_t la = Ac1_ModsGetCombatLeftArm(0, (int)PLAYER->unk285);
            if (Ac1_ModsGetBladeWave(la, PLAYER->unk257, PLAYER->unk48,
                                     (PLAYER->unk8 & PLAYER->unk29A) != 0, &bw)) {
                Vec3s c = {7, bw.damage, bw.radius};
                ang = a->unk10.vy;
                func_80014728(ang - bw.spread, &dir[0]);
                func_80014728(ang, &dir[1]);
                func_80014728(ang + bw.spread, &dir[2]);
                if (bw.count == 3) {
                    for (i = 2; i != -1; i--) {
                        func_80087E08(a, PLAYER->seg, &dir[i], &c, bw.range, bw.kind, 0x31, &a->unk10);
                    }
                } else {
                    func_80087E08(a, PLAYER->seg, &dir[1], &c, bw.range, bw.kind, 0x31, &a->unk10);
                }
                PLAYER->unk48 = 0;
            }
        }
#else
        if (PLAYER->unk257 != 0 && PLAYER->unk48 == 1 && (PLAYER->unk8 & PLAYER->unk29A)) {
            ang = a->unk10.vy;
            func_80014728(ang - 0x80, &dir[0]);
            func_80014728(ang, &dir[1]);
            func_80014728(ang + 0x80, &dir[2]);
            switch (PLAYER->unk285) {
            case 0: {
                Vec3s c = {7, 0x400, 0x10};
                func_80087E08(a, PLAYER->seg, &dir[1], &c, 0xE10, 7, 0x31, &a->unk10);
                break;
            }
            case 1: {
                Vec3s c = {7, 0x700, 0x10};
                func_80087E08(a, PLAYER->seg, &dir[1], &c, 0xE10, 7, 0x31, &a->unk10);
                break;
            }
            case 2: {
                Vec3s c = {7, 0x400, 0x10};
                for (i = 2; i != -1; i--) {
                    func_80087E08(a, PLAYER->seg, &dir[i], &c, 0xE10, 7, 0x31, &a->unk10);
                }
                break;
            }
            case 3: {
                Vec3s c = {7, 0x1400, 0x20};
                func_80087E08(a, PLAYER->seg, &dir[1], &c, 0x2710, 6, 0x31, &a->unk10);
                break;
            }
            }
        }
#endif
    } else if (a->motion.frame == 6) {
#ifdef AC_NATIVE
        func_800732FC((Obj800732FC *)a, (uptr)PLAYER->seg, PLAYER->unk2AA, PLAYER->unk2AB, 2, 0, 1);
#else
        ((s32 (*)())func_800732FC)(a, PLAYER->seg, PLAYER->unk2AA, PLAYER->unk2AB, 2, 0, 1);
#endif
    } else if (a->motion.frame >= 0xC && a->mode != 0) {
        a->motion.unk2 = 1;
        a->unk36 &= ~0x10;
        func_80078BCC(a);
    }
    if (a->motion.frame >= 0xC) {
        *(SVECTOR *)a->unkCC = D_80039C78;
    } else if (a->motion.frame >= 7 && !(PLAYER->unk8 & PLAYER->unk290)) {
        func_800143B8(a->unkCC, 0x500, 0x1E00, a->unkCC);
    }
    if (func_8004F29C((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
    if (PLAYER->unk8 & PLAYER->unk29A) {
        PLAYER->unk48 = 0;
    }
}

/* func_80078FE4's sweep with the segment first levelled at the middle of a's height and its far end
   moved out to twice its length. */
void func_80079624(Actor *a, s16 *arg1) {
    SVECTOR seg[2];
    SVECTOR mid[2];

#ifdef AC_NATIVE
    if (func_800732FC((Obj800732FC *)a, (uptr)seg, PLAYER->unk2AA,
                      PLAYER->unk2AB, 2, 0, 1) != 0) {
#else
    if (((s32 (*)())func_800732FC)(a, seg, PLAYER->unk2AA,
                                   PLAYER->unk2AB, 2, 0, 1) != 0) {
#endif
        seg[0].vy = seg[1].vy = a->unk8.vy - (a->height >> 1);
        seg[1].vx = seg[0].vx + ((seg[1].vx - seg[0].vx) << 1);
        seg[1].vz = seg[0].vz + ((seg[1].vz - seg[0].vz) << 1);
        mid[0].vx = (PLAYER->seg[0].vx + seg[0].vx) >> 1;
        mid[0].vy = (PLAYER->seg[0].vy + seg[0].vy) >> 1;
        mid[0].vz = (PLAYER->seg[0].vz + seg[0].vz) >> 1;
        mid[1].vx = (PLAYER->seg[1].vx + seg[1].vx) >> 1;
        mid[1].vy = (PLAYER->seg[1].vy + seg[1].vy) >> 1;
        mid[1].vz = (PLAYER->seg[1].vz + seg[1].vz) >> 1;
        func_80078E24((uptr)a, mid, arg1);
        func_80078E24((uptr)a, seg, arg1);
        PLAYER->seg[0] = seg[0];
        PLAYER->seg[1] = seg[1];
    }
}

/* The player actor's blade lunge: with a locked target it steers at where the target will be
   (func_80015258), held to its rates and short of touching; without one it holds up on its thrust
   or drifts down. The blade's segment starts on motion frame 5 and sweeps on frames 6 and 7. */
void func_800797D0(Actor *a) {
    SVECTOR v;
    SVECTOR from;
    SVECTOR to;
    SVECTOR del;
    SVECTOR out;
    Vec3s blade;
    Actor *t;
    s32 ang;
    s32 r;
    s32 d;

    t = (Actor *)PLAYER->marks[0].target;
    func_80077248(a, 0x190, 0xA0, 0x1F4);
    if (t != NULL) {
        from.vx = a->unk8.vx;
        from.vy = a->unk8.vy - (a->height >> 1);
        from.vz = a->unk8.vz;
        to.vx = t->unk8.vx;
        to.vy = t->unk8.vy - (t->height >> 1);
        to.vz = t->unk8.vz;
        del.vx = to.vx - PLAYER->marks[0].pos.vx;
        del.vy = to.vy - PLAYER->marks[0].pos.vy;
        del.vz = to.vz - PLAYER->marks[0].pos.vz;
        func_80015258(&from, NULL, PLAYER->unk20E >> 6, &to, &del, &out, NULL, 5);
        PLAYER->marks[0].pos = to;
        ang = -ratan2(out.vx - a->unk8.vx, out.vz - a->unk8.vz);
        a->unk10.vy = func_800132CC(a->unk10.vy, (s16)ang, (s16)(PLAYER->unk216 << 2));
        func_80014728(ang, &v);
        r = a->width + t->width;
        r += r >> 2;
        out.vx -= (v.vx * r) >> 12;
        out.vz -= (v.vz * r) >> 12;
        d = (out.vx - from.vx) << 6;
        if (PLAYER->unk20E < d) {
            a->unkCC[0] = PLAYER->unk20E;
        } else if (d < -PLAYER->unk20E) {
            a->unkCC[0] = -PLAYER->unk20E;
        } else {
            a->unkCC[0] = d;
        }
        d = (out.vz - from.vz) << 6;
        if (PLAYER->unk20E < d) {
            a->unkCC[2] = PLAYER->unk20E;
        } else if (d < -PLAYER->unk20E) {
            a->unkCC[2] = -PLAYER->unk20E;
        } else {
            a->unkCC[2] = d;
        }
        d = (out.vy - from.vy) << 6;
        if (d <= 0x100) {
            if (d < -PLAYER->unk208 * 4) {
                a->unkCC[1] -= PLAYER->unk208 * 4;
                goto thrust;
            } else {
                a->unkCC[1] = d;
            }
        } else {
            a->unkCC[1] += 0x100;
            if (a->unkCC[1] > 0x2580) {
                a->unkCC[1] = 0x2580;
            }
            func_80078B0C((Obj800732FC *)a);
        }
    } else if ((PLAYER->unk8 & PLAYER->unk29A) && !(PLAYER->unk20 & 1)) {
        a->unkCC[1] -= PLAYER->unk208;
    thrust:
        func_80078C8C((Obj800732FC *)a);
        func_80078B38((u8 *)a);
    } else {
        a->unkCC[1] += 0x100;
        if (a->unkCC[1] > 0x2580) {
            a->unkCC[1] = 0x2580;
        }
        func_80078B0C((Obj800732FC *)a);
    }
    if (a->unkCC[1] < -PLAYER->unk20A) {
        a->unkCC[1] = -PLAYER->unk20A;
    }
    if ((u16)a->motion.frame < 0xB) {
        if (a->motion.frame == 5) {
            func_8004D04C(0xF, (Sub8004F1D4 *)&a->unk8, 0x78, 0);
        }
        func_80078BA8(a);
    } else {
        func_80078BCC(a);
    }
    if (a->motion.frame == 6 || a->motion.frame == 7) {
        blade = PLAYER->blade;
        blade.y <<= 2;
        func_80079624(a, (s16 *)&blade);
    } else if (a->motion.frame == 5) {
#ifdef AC_NATIVE
        func_800732FC((Obj800732FC *)a, (uptr)PLAYER->seg, PLAYER->unk2AA, PLAYER->unk2AB, 2, 0, 1);
#else
        ((s32 (*)())func_800732FC)(a, PLAYER->seg, PLAYER->unk2AA, PLAYER->unk2AB, 2, 0, 1);
#endif
        PLAYER->seg[0].vy = PLAYER->seg[1].vy = a->unk8.vy - (a->height >> 1);
    }
    if (func_8004F29C((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

/* The player actor skating: turned by its rates, burning its charge (func_80078C8C) unless unk20 bit 0,
   with thrust effects from both pairs of parts (near side 1's nearest target) or func_8007707C from
   them; the walk's eight directions (0x30-0x37), and 0x38 slows it by 0x210. */
void func_80079C94(Actor *a) {
    SVECTOR v;
    s32 d;
    s32 e;
    s32 k;

    if (a->unk3C != 0x20) {
        a->unk36 &= ~0x10;
    }
    func_80078258((Obj800732FC *)a, D_80039D18->unk214, D_80039D18->unk216);
    if (!(PLAYER->unk20 & 1)) {
        func_80078C8C((Obj800732FC *)a);
        func_80078B38((u8 *)a);
    } else {
        func_80078B0C((Obj800732FC *)a);
    }
    if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
        func_80076FA0(a, PLAYER->parts[0][0], PLAYER->parts[0][1], 0, 0xA0, (rand() & 0x7F) + 0x12C, 0x42,
                      (u8 *)(D_8019D838 + 0x1F00));
        func_80076FA0(a, PLAYER->parts[1][0], PLAYER->parts[1][1], 0, 0xA0, (rand() & 0x7F) + 0x12C, -1, NULL);
    } else {
        func_8007707C(a, PLAYER->parts[0][0], PLAYER->parts[0][1]);
        func_8007707C(a, PLAYER->parts[1][0], PLAYER->parts[1][1]);
    }
    switch (a->unk3C) {
    case 0x30:
#ifdef AC_NATIVE
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = fdat203_move_vector(&fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (PLAYER->unk210 * mag) / 4096;
                s32 target_max = (PLAYER->unk212 * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - PLAYER->unk210;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 0x30:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * PLAYER->unk210) >> 12;
            a->unkCC[2] += (v.vz * PLAYER->unk210) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (PLAYER->unk212 < d) {
                a->unkCC[0] = (a->unkCC[0] * PLAYER->unk212) / d;
                a->unkCC[2] = (a->unkCC[2] * PLAYER->unk212) / d;
            }
            break;
        case 0x31: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 0x32: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 0x35: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 0x36: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 0x37: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 0x33: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 0x34: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * PLAYER->unk210) >> 12;
        a->unkCC[2] += (v.vz * PLAYER->unk210) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (PLAYER->unk212 < d) {
            a->unkCC[0] = (a->unkCC[0] * PLAYER->unk212) / d;
            a->unkCC[2] = (a->unkCC[2] * PLAYER->unk212) / d;
        }
        break;
    case 0x31:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 0x32:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 0x35:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 0x36:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 0x37:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 0x33:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 0x34:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    case 0x38:
        e = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        k = e - PLAYER->unk210;
        if (k <= 0) {
            a->unkCC[2] = 0;
            a->unkCC[0] = 0;
        } else {
            a->unkCC[0] = (a->unkCC[0] * k) / e;
            a->unkCC[2] = (a->unkCC[2] * k) / e;
        }
        break;
    }
    if (func_8004F29C((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

/* The player actor boosting: unk3C 0x81 holds it (unk36 bit 4) for its timer; the boost button (unless
   unk20 bit 0) thrusts it up by 0x208 to at most 0x20A, spending what func_80078C8C does; otherwise it
   falls by 0x100 to 0x2580. The move directions are the walk's (func_8007F9D8), at rates 0x20C / 0x20E. */
void func_8007A09C(Actor *a) {
    SVECTOR v;
    s32 d;

    func_80077248((Obj80077248 *)a, 0x190, 0xA0, 0x1F4);
    if (a->unk3C == 0x81) {
        if (a->timer != 0) {
            a->timer--;
            goto fall;
        }
        a->unk36 &= ~0x10;
    }
    func_80078258((Obj800732FC *)a, D_80039D18->unk214, D_80039D18->unk216);
    if ((PLAYER->unk8 & PLAYER->unk29A) && !(PLAYER->unk20 & 1)) {
        a->unkCC[1] -= PLAYER->unk208;
        func_80078C8C((Obj800732FC *)a);
        func_80078B38((u8 *)a);
    } else {
    fall:
        a->unkCC[1] += 0x100;
        if (a->unkCC[1] > 0x2580) {
            a->unkCC[1] = 0x2580;
        }
        func_80078B0C((Obj800732FC *)a);
    }
    if (a->unkCC[1] < -PLAYER->unk20A) {
        a->unkCC[1] = -PLAYER->unk20A;
    }
    switch (a->unk3C) {
    case 0x41:
#ifdef AC_NATIVE
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = fdat203_move_vector(&fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (PLAYER->unk20C * mag) / 4096;
                s32 target_max = (PLAYER->unk20E * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - PLAYER->unk20C;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 0x41:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * PLAYER->unk20C) >> 12;
            a->unkCC[2] += (v.vz * PLAYER->unk20C) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (PLAYER->unk20E < d) {
                a->unkCC[0] = (a->unkCC[0] * PLAYER->unk20E) / d;
                a->unkCC[2] = (a->unkCC[2] * PLAYER->unk20E) / d;
            }
            break;
        case 0x42: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 0x43: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 0x44: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 0x45: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 0x46: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 0x47: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 0x48: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * PLAYER->unk20C) >> 12;
        a->unkCC[2] += (v.vz * PLAYER->unk20C) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (PLAYER->unk20E < d) {
            a->unkCC[0] = (a->unkCC[0] * PLAYER->unk20E) / d;
            a->unkCC[2] = (a->unkCC[2] * PLAYER->unk20E) / d;
        }
        break;
    case 0x42:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 0x43:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 0x44:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 0x45:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 0x46:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 0x47:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 0x48:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    default:
        func_800143B8((Sub8004DE88 *)a->unkCC, PLAYER->unk20C >> 2, PLAYER->unk20E, (Sub8004DE88 *)a->unkCC);
        break;
    }
    if (func_8004F29C((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

void func_8007A3C8(Obj800732FC *arg0) {
    if (arg0->unkCC.unk6 == 0) {
        arg0->unk36 &= ~0x10;
    } else {
        arg0->unkCC.unk6--;
    }
    if (func_8004F29C(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_8007A448(Obj800732FC *arg0, s32 arg1) {
    if (arg0->unk3D != 0xB0) {
        func_8004E0A4((Obj8004DE88 *)&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 7;
        arg0->unkCC.unk4 <<= 7;
    }
    arg0->unk15C &= D_80039D18->unk2BE;
    func_80076338(arg0, arg1, 1, 0x200, &arg0->unkCC, func_8007A09C);
    arg0->unk3C = 0x41;
    arg0->unk41 = 0x41;
}

void func_8007A4F8(Obj800732FC *arg0, s32 arg1, s32 arg2) {
    func_8004E0A4((Obj8004DE88 *)&arg0->unk64, &arg0->unkCC);
    arg0->unkCC.unk0 <<= 6;
    arg0->unkCC.unk4 <<= 6;
    func_800760AC(arg0, arg1, 1, 0x200, &arg0->unkCC, func_80079C94);
    arg0->unk41 = arg0->unk3C = arg2;
}

void func_8007A590(void) {
    Elem8007A590 *e;
    s32 i;

    e = D_80039D18->unk84;
    i = 8;
    do {
        e->unk0 = 0;
        e->unkE = 0;
        e->unkC = 0;
        e++;
    } while (--i != 0);
    D_80039D18->unk80 = 0;
    D_80039D18->unk24 = 0;
    D_80039D18->unk2E = 0;
    D_80039D18->unk2C = 0;
    D_80039D18->unk2A = 0;
    D_80039D18->unk28 = D_80039D18->unk220;
}

/* A held gun's sight: the targets near where it points (func_80072C98) rank for the player's first
   marker (func_800730CC), which keeps its target if still in reach and otherwise starts over. In its
   angles (w->unk1C, unk1E) the lock counts up by the target's speed and leads it (func_80015258), with
   a sound as it lands (bit 3 of pos.pad); the aim's angles go to the actor's motion. */
void func_8007A5EC(Actor *a, WeaponSpec *w, s32 arg2, s32 arg3, s32 arg4) {
    Marker buf[2];
    SVECTOR c;
    Player80039D18 *P;
    Marker *m;
    Marker *best;
    SVECTOR *pos;
    SVECTOR *lead;
    u16 old;
    s32 n;
    s32 k;
    u16 u;
    s32 t;
    s32 d;

    P = PLAYER;
    P->unk80 = m = P->marks;
    old = P->marks[0].pos.pad;
#ifdef AC_NATIVE
    if (func_800732FC((Obj800732FC *)a, (uptr)&c, w->parts[0], w->parts[1], 1, 0) != 0) {
#else
    if (((s32 (*)())func_800732FC)(a, &c, w->parts[0], w->parts[1], 1, 0) != 0) {
#endif
        n = func_80072C98(&c, a->unk10.vy, PLAYER->unk220, arg4, a->unk36, w->unk14, -w->unk18, w->unk18, -w->unk1A,
                          w->unk1A, buf);
        if (n != 0) {
            best = func_80015440(buf, n, 0x30, func_800730CC, P->marks[0].target);
            if (P->marks[0].target == best->target) {
                best->vel.vx = best->pos.vx - P->marks[0].pos.vx;
                best->vel.vy = best->pos.vy - P->marks[0].pos.vy;
                best->vel.vz = best->pos.vz - P->marks[0].pos.vz;
                P->marks[0].pos.vx = best->pos.vx;
                P->marks[0].pos.vy = best->pos.vy;
                P->marks[0].pos.vz = best->pos.vz;
                P->marks[0].rel.vx = best->rel.vx;
                P->marks[0].rel.vy = best->rel.vy;
                P->marks[0].rel.vz = best->rel.vz;
                *(SVECTOR *)P->marks[0].unk20 = P->marks[0].pos;
                lead = (SVECTOR *)P->marks[0].unk20;
                P->marks[0].pos.pad = best->pos.pad;
                P->marks[0].val = best->val;
                pos = &P->marks[0].pos;
                if (P->marks[0].rel.pad < 0x4000) {
                    P->marks[0].rel.pad++;
                }
                if ((P->marks[0].pos.pad & 2) && best->rel.vx >= -w->unk1C && best->rel.vx <= w->unk1C
                    && best->rel.vy >= -w->unk1E && best->rel.vy <= w->unk1E) {
                    P->marks[0].pos.pad |= 4;
                    d = SquareRoot0(best->vel.vx * best->vel.vx + best->vel.vy * best->vel.vy
                                    + best->vel.vz * best->vel.vz);
                    t = (d * w->unk20) >> 8;
                    t = (t * P->marks[0].val) >> 15;
                    P->marks[0].unk26 = t - P->marks[0].unk8;
                    if (P->marks[0].unk26 <= 0) {
                        P->marks[0].unk8 = t + 0x20;
                        k = P->marks[0].unkA >> 2;
                        if (k > 8) {
                            k = 8;
                        }
                        func_80015258(&c, &a->unk10, arg2, pos, &best->vel, lead, &P->marks[0].rel, k);
                        u = PLAYER->unk220;
                        P->marks[0].unk26 = t - P->marks[0].unkA;
                        P->marks[0].rel.vx -= u;
                        if (P->marks[0].unkA < 0x4000) {
                            P->marks[0].unkA++;
                        }
                        if (P->marks[0].unkA >= t) {
                            P->marks[0].pos.pad |= 8;
                            if (!(old & 8)) {
                                func_8004D1FC(0x2A, 0x64);
                            }
                            goto done;
                        }
                    } else {
                        P->marks[0].unk26 += t;
                        if (P->marks[0].unk8 < 0x4000) {
                            P->marks[0].unk8++;
                        }
                        P->marks[0].unkA = 0;
                    }
                } else {
                    m->unkA = 0;
                    m->unk8 = 0;
                }
                if (!(D_8019D83C & 1)) {
                    func_8004D1FC(0x2E, 0x64);
                }
            } else {
                *m = *best;
                m->vel = D_80039C78;
                *(SVECTOR *)m->unk20 = m->pos;
                m->y = 0;
                m->x = 0;
                m->unkA = 0;
                m->unk8 = 0;
                m->rel.pad = 0;
                m->pos.pad &= ~8;
            }
        done:
            if (m->pos.pad & 2) {
                if (arg3 != 0) {
                    a->motion.unk12.vx = m->rel.vx + PLAYER->unk220;
                    a->motion.unk12.vy = -m->rel.vy;
                    a->motion.unk12.vz = 0;
                } else {
                    a->motion.unk12.vx = m->rel.vx + PLAYER->unk220;
                    a->motion.unk12.vz = -m->rel.vy;
                    a->motion.unk12.vy = 0;
                }
                return;
            }
        }
    }
    a->motion.unk12.vx = PLAYER->unk220;
    a->motion.unk12.vy = a->motion.unk12.vz = 0;
    m->target = NULL;
}

/* A missile launcher's sight: the markers follow the targets near where it points (func_80072C98),
   dropping those outside its angles and giving the first new one to every free marker; a jammed target
   (unk38 bit 3) can shake off a lock at random. While it has locks to spare the best marker (func_800731C8)
   draws the sight (aim) toward it, and when they meet its count runs up to a lock, with a sound. */
void func_8007AB4C(Actor *a, WeaponSpec *w, WeaponRow *t) {
    Marker buf[2];
    SVECTOR c;
    SVECTOR unused; /* retail keeps these bytes and never touches them */
    s32 key[2];
    SVECTOR ang;
    SVECTOR dir;
    Marker *m;
    Marker *p;
    s32 n;
    s32 i;
    s32 j;
    s32 total;
    s32 turn;
    s32 d;

#ifdef AC_NATIVE
    if (func_800732FC((Obj800732FC *)a, (uptr)&c, w->parts[0], w->parts[1], 1, 0) != 0
        && (n = func_80072C98(&c, a->unk10.vy, PLAYER->unk220, PLAYER->unk286, a->unk36, w->unk14, -w->unk1C, w->unk1C,
#else
    if (((s32 (*)())func_800732FC)(a, &c, w->parts[0], w->parts[1], 1, 0) != 0
        && (n = func_80072C98(&c, a->unk10.vy, PLAYER->unk220, PLAYER->unk286, a->unk36, w->unk14, -w->unk1C, w->unk1C,
#endif
                              -w->unk1E, w->unk1E, buf)) != 0) {
        for (i = 8, m = PLAYER->marks; i != 0; i--) {
            if (m->target != NULL) {
                if (m->rel.vy < -w->unk1A || m->rel.vy > w->unk1A || m->rel.vx < -w->unk18 || m->rel.vx > w->unk18) {
                    m->target = NULL;
                }
            }
            m++;
        }
        for (i = 8, m = PLAYER->marks; i != 0; i--) {
            if (m->target != NULL) {
                p = buf;
                j = n;
                do {
                    if (m->target == p->target) {
                        m->val = p->val;
                        m->pos.vx = p->pos.vx;
                        m->pos.vy = p->pos.vy;
                        m->pos.vz = p->pos.vz;
                        m->rel.vx = p->rel.vx;
                        m->rel.vy = p->rel.vy;
                        m->rel.vz = p->rel.vz;
                        m->pos.pad = (m->pos.pad & ~3) | (p->pos.pad & 3);
                        p->target = NULL;
                        goto next;
                    }
                    p++;
                } while (--j != 0);
                m->target = NULL;
            }
        next:
            m++;
        }
        p = buf;
        j = n;
        do {
            if (p->target != NULL && (p->pos.pad & 2)) {
                for (i = 8, m = PLAYER->marks; i != 0; i--) {
                    if (m->target == NULL) {
                        m->target = p->target;
                        m->val = p->val;
                        m->pos = p->pos;
                        m->rel = p->rel;
                        m->y = 0;
                        m->x = 0;
                        m->unk26 = 0;
                        m->unkA = 0;
                        m->unk8 = 0;
                    }
                    m++;
                }
                break;
            }
            p++;
        } while (--j != 0);
        total = 0;
        for (i = 8, p = PLAYER->marks; i != 0; i--) {
            if (p->target != NULL) {
                if (rand() < 0xCCD && (s32 *)p->target >= D_8019B550 && (s32 *)p->target <= &D_8019B550[0x5C]
                    && (((Actor *)p->target)->unk38 & 8)) {
                    p->unk26 = 0;
                    p->pos.pad &= ~0x18;
                }
                if (p->pos.pad & 8) {
                    total += p->unk26;
                }
            }
            p++;
        }
        if (total >= w->unk22 || total >= w->ammo) {
            PLAYER->aim.pad = 0;
            PLAYER->unk22 = 0;
            return;
        }
        PLAYER->unk22 = w->unk22 - total;
#ifdef AC_NATIVE
        key[0] = PLAYER->unk80 != NULL ? (s32)PLAYER->unk80->target : 0;
        key[1] = (s32)PLAYER->unk24;
        p = func_80015440(PLAYER->marks, 8, 0x30, func_800731C8, key);
        if (PLAYER->unk80 == NULL || PLAYER->unk80->target != p->target) {
            PLAYER->unk24 = NULL;
        }
#else
        key[0] = (s32)PLAYER->unk80->target;
        key[1] = (s32)PLAYER->unk24;
        p = func_80015440(PLAYER->marks, 8, 0x30, func_800731C8, key);
        if (PLAYER->unk80->target != p->target) {
            PLAYER->unk24 = NULL;
        }
#endif
        PLAYER->unk80 = p;
        if (p->target != NULL && (p->pos.pad & 2) && p->unk26 < 6) {
            turn = (w->unk20 * 3) >> 4;
            PLAYER->aim.vx = func_800132CC(PLAYER->aim.vx, p->rel.vx, turn);
            PLAYER->aim.vy = func_800132CC(PLAYER->aim.vy, p->rel.vy, turn);
            ang.vx = -PLAYER->unk220 - PLAYER->aim.vx;
            ang.vy = a->unk10.vy + PLAYER->aim.vy;
            func_80014774(&ang, &dir);
            d = SquareRoot0((p->pos.vx - c.vx) * (p->pos.vx - c.vx) + (p->pos.vy - c.vy) * (p->pos.vy - c.vy)
                            + (p->pos.vz - c.vz) * (p->pos.vz - c.vz));
            PLAYER->aimAt.vx = c.vx + ((d * dir.vx) >> 12);
            PLAYER->aimAt.vy = c.vy + ((d * dir.vy) >> 12);
            PLAYER->aimAt.vz = c.vz + ((d * dir.vz) >> 12);
            PLAYER->aim.pad = 1;
            if ((*(s32 *)&PLAYER->aim & 0x0FFF0FFF) == (*(s32 *)&p->rel & 0x0FFF0FFF)) {
                if (p->unk8 > w->unk9) {
                    p->pos.pad |= 0x18;
                    if (p->unk26 < 6) {
                        p->unk26++;
                        func_8004D1FC(PLAYER->unk22 == 1 ? 0x2C : 0x2B, 0x64);
                    }
                    PLAYER->aim.vx = PLAYER->unk220;
                    PLAYER->aim.vy = PLAYER->aim.vz = PLAYER->aim.pad = 0;
                    p->unk8 = 0;
                } else {
                    *(s16 *)((u8 *)p + 8) = p->unk8 + 1;
                    if (!(D_8019D83C & 3)) {
                        func_8004D1FC(0x2F, 0x64);
                    }
                }
            }
        } else {
            PLAYER->aim.pad = 0;
        }
    } else {
        func_8007A590();
        PLAYER->unk22 = w->unk22;
    }
}

/* Charges c's cost from the count at D_80039D18 when c's flags ask for it: 1 when charged (or free),
   0 when the count is locked or short. */
s32 func_8007B27C(Charge8007B27C *c) {
    Count8007B27C *n;

    if (!(c->flags & 0x20)) {
        return 1;
    }
    n = (Count8007B27C *)D_80039D18;
    if (n->flags & 1) {
        return 0;
    }
    if (n->left >= c->cost) {
        n->left -= c->cost;
        return 1;
    }
    return 0;
}

void func_8007B2DC(Obj800732FC *arg0) {
    arg0->unk15C &= D_80039D18->unk2BE;
    func_8004EF78(&arg0->unk64);
}

/* A gun's step (weapon spec w; its row picks the shot's table and speed): it aims (func_8007A5EC),
   clears its parts' flash bits, and when its motion has run out and its wait is over fires a volley of
   1, 2 or 4 with the fire buttons (0x29C), alternating its pairs of parts, each shot along the sight's
   angles once locked and otherwise along the part. Then it recoils (unkB) and waits. */
void func_8007B318(Actor *a, WeaponSpec *w) {
    SVECTOR seg[2];
    SVECTOR unused;
    SVECTOR ang;
    SVECTOR r;
    Player80039D18 *P;
    GunKind *t;
    s32 n;
    s32 row;
    s32 idx;
    s32 speed;
    s32 snd;
    s32 p0;
    s32 p1;
    s32 m;

    n = 1;
    row = w->row;
    switch (w->unk9 & 3) {
    case 1:
        n = 2;
        break;
    case 2:
        n = 4;
        break;
    }
    idx = row >= 0x14;
    if (row >= 0x28) {
        idx = 2;
    }
    if (row >= 0x3C) {
        idx = 3;
    }
    switch (idx) {
    case 0:
        t = &D_8008A220[row];
        speed = t->speed;
        break;
    case 1:
        speed = D_8008B938[row - 0x14].speed;
        break;
    case 2:
        speed = D_8008BBD8[row - 0x28].speed;
        break;
    case 3:
        speed = D_8008B848[row - 0x3C].speed;
        break;
    }
    if (!(w->flags & 4)) {
        func_8007A5EC(a, w, speed, w->unk9 & 8, PLAYER->unk286);
    } else {
        a->motion.unk12.vx = PLAYER->unk220;
        a->motion.unk12.vy = a->motion.unk12.vz = 0;
        PLAYER->marks[0].target = NULL;
    }
    a->motion.unk12.pad = (s8)w->unkA;
    a->unk148 &= 0xFF0F;
    a->unk15C &= ~((1 << w->parts[1]) | (1 << w->parts[3]));
    if (a->motion.unk1 == 0xFF) {
        if (a->unk3F == 0) {
            if ((PLAYER->unk8 & PLAYER->unk29C) && w->ammo != 0) {
                snd = 0;
                while (--n != -1) {
                    if (func_8007B27C((Charge8007B27C *)w) == 0) {
                        return;
                    }
                    if (!(n & 1)) {
                        p0 = w->parts[0];
                        p1 = w->parts[1];
                    } else {
                        p0 = w->parts[2];
                        p1 = w->parts[3];
                    }
                    a->unk15C |= 1 << p1;
                    P = PLAYER;
                    m = n & 2;
                    if ((w->unk9 & 4) || (P->marks[0].target != NULL && (P->marks[0].pos.pad & 8))) {
#ifdef AC_NATIVE
                        if (func_800732FC((Obj800732FC *)a, (uptr)seg, p0, p1, 1, m) == 0) {
#else
                        if (((s32 (*)())func_800732FC)(a, seg, p0, p1, 1, m) == 0) {
#endif
                            goto next;
                        }
                        ang.vx = -PLAYER->unk220 - P->marks[0].rel.vx;
                        ang.vy = a->unk10.vy + P->marks[0].rel.vy;
                        func_80014774(&ang, &seg[1]);
                    } else {
#ifdef AC_NATIVE
                        if (func_800732FC((Obj800732FC *)a, (uptr)seg, p0, p1, 2, m, m + 1) == 0) {
#else
                        if (((s32 (*)())func_800732FC)(a, seg, p0, p1, 2, m, m + 1) == 0) {
#endif
                            goto next;
                        }
                        seg[1].vx -= seg[0].vx;
                        seg[1].vy -= seg[0].vy;
                        seg[1].vz -= seg[0].vz;
                    }
                    if (row >= 0x46) {
                        func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &ang);
                        func_80086A98((uptr)a, (Sub8004F1D4 *)seg, (uptr)&seg[1], &w->unk24, row - 0x46, 0x34, &ang);
                    } else if (row >= 0x3C) {
                        func_800870B8((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, row - 0x3C);
                    } else if (row >= 0x28) {
                        func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                        func_80087E08((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, row - 0x28, 0x31, &r);
                    } else if (row >= 0x14) {
                        func_80087660((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, row - 0x14);
                    } else {
                        if (snd != 0xFF) {
                            snd = t->snd;
                        }
                        func_80084B44((s32)a, &w->unk24, seg, &seg[1], t->speed, w->unk16, t->unk10, &t->col, t->unkC,
                                      t->unkE, 0, &t->unk0, &t->unk4, t->jitter, snd);
                        snd = 0xFF;
                    }
                    func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 1, a);
                next:
                    if (--w->ammo == 0) {
                        break;
                    }
                }
                a->motion.unk1 = w->unkB;
                a->motion.time = 0;
                a->unk3F = w->wait;
                a->unk148 |= 0xF0;
                a->flash[0] = 0xB4;
                a->flash[1] = 0xA0;
                a->flash[2] = 0x8C;
            }
        } else {
            a->unk3F--;
        }
    }
}

/* Fires up to n missiles from the parts arg4 / arg5 of a at the first locked marker, while the ammo
   lasts: each along the barrel (func_800732FC's segment) plus a quarter of the marker's lead and a
   random spread, carrying the actor's speed; the shot goes to the player's unk24 if the marker is
   its most-locked. Returns the marker, or NULL with none or no barrel. */
Marker *func_8007B8CC(Actor *a, WeaponSpec *w, WeaponRow *t, s32 n, s32 arg4, s32 arg5) {
    SVECTOR seg[2];
    SVECTOR d;
    SVECTOR r;
    SVECTOR ang;
    SVECTOR dir;
    SVECTOR pos;
    Marker *m;
    s32 i;
    s32 first;
    Obj80085500 *shot;

    first = 1;
    if (n == 0) {
        return NULL;
    }
    m = PLAYER->marks;
    for (i = 8; i != 0; i--) {
        if (m->target != NULL && (m->pos.pad & 8) && m->unk26 != 0) {
            goto found;
        }
        m++;
    }
    return NULL;
found:
    while (--n != -1) {
        if (w->ammo != 0) {
            w->ammo--;
#ifdef AC_NATIVE
            if (func_800732FC((Obj800732FC *)a, (uptr)seg, arg4, arg5, 2, n * 2, n * 2 + 1) != 0) {
#else
            if (((s32 (*)())func_800732FC)(a, seg, arg4, arg5, 2, n * 2, n * 2 + 1) != 0) {
#endif
                func_80014AE4(seg[1].vx - seg[0].vx, seg[1].vy - seg[0].vy, seg[1].vz - seg[0].vz, &r);
                d.vx = a->unk8.vx - a->prev.vx;
                d.vy = (a->unk8.vy - a->prev.vy) >> 2;
                d.vz = a->unk8.vz - a->prev.vz;
                ang.vx = (t->spreadX >> 1) - (r.vx + (m->rel.vx >> 2) + func_80014D78(t->spreadX));
                ang.vy = r.vy + (m->rel.vy >> 2) + func_80014D78(t->spreadY) - (t->spreadY >> 1);
                ang.vz = 0;
                if (w->row == 6) {
                    ang.vx += 0xC0;
                }
                func_80014774(&ang, &dir);
                func_80014338(&dir, 0x64, &pos);
                pos.vx += d.vx;
                pos.vy += d.vy;
                pos.vz += d.vz;
                ang.pad = first;
                ang.vx = -ang.vx;
                shot = func_80084F94((uptr)a, &w->unk24, (uptr)seg, &ang, &pos, 0x30, t->kind, t->unk1, m->target);
                first = 0;
                if (PLAYER->unk80 == m) {
                    PLAYER->unk24 = (EffHead *)shot;
                }
            } else {
                return NULL;
            }
        }
    }
    return m;
}

/* A missile launcher's step (weapon spec w, its row of D_8008A300): idle, it aims (func_8007AB4C)
   and, with the fire buttons (the player's 0x29C) or a lock-without-button weapon, takes the
   markers' locks (four frames each; the most-locked marker kept at 0x80); while firing, every
   fourth frame it fires from both of its pairs (func_8007B8CC) and spends a lock on the marker
   hit; then it waits w[0x23] frames. */
void func_8007BBC4(Actor *a, WeaponSpec *w) {
    WeaponRow *t;
    Marker *m;
    Marker *r;
    Marker *best;
    s32 max;
    s32 i;

    t = &D_8008A300[w->row];
    a->motion.unk12 = D_80039C78;
    a->motion.unk12.pad = (s8)w->unkA;
    if (a->unk3F == 0) {
        if (a->unk3E == 0) {
            if (PLAYER->unk24 != NULL && PLAYER->unk24->pos.pad == -1) {
                PLAYER->unk24 = NULL;
            }
            func_8007AB4C(a, w, t);
            best = NULL;
            if ((PLAYER->unk8 & PLAYER->unk29C) || (PLAYER->unk22 == 0 && (w->flags & 0x80))) {
                max = 0;
                for (i = 8, m = PLAYER->marks; i != 0; i--) {
                    if (m->target != NULL && (m->pos.pad & 8)) {
                        if (max < m->unk26) {
                            best = m;
                            max = m->unk26;
                        }
                        a->unk3E += m->unk26;
                    }
                    m++;
                }
                if (a->unk3E != 0) {
                    PLAYER->unk24 = NULL;
                    PLAYER->unk80 = best;
                    a->unk3E *= 4;
                }
            }
        } else {
            if ((a->unk3E & 3) == 0) {
                r = func_8007B8CC(a, w, t, t->n[0], w->parts[0], w->parts[1]);
                func_8007B8CC(a, w, t, t->n[1], w->parts[2], w->parts[3]);
                if (r != NULL) {
                    func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 2, a);
                    if (--r->unk26 == 0) {
                        r->pos.pad &= ~8;
                    }
                }
            }
            if (--a->unk3E == 0) {
                a->unk3F = w->wait;
            }
        }
    } else {
        a->unk3F--;
    }
}

/* A shoulder cannon's step. Unless the build stands to fire (unk27A), the player kneels first (motion
   unk1A, set from unkA once the fire button is pressed). Then, its chain aimed, it sights (func_8007A5EC)
   and fires by its row: it spends a round, kicks the actor back by its recoil, and starts the wait. */
void func_8007BE54(Actor *a, WeaponSpec *w) {
    SVECTOR seg[2];
    SVECTOR r;
    SVECTOR lead;
    CannonRow *t;
    ModelInst *inst;
    ModelInfo *model;
    AnimChain *c;
    AnimPart *part;
    s32 recoil;
    s32 kicked;
    s32 life;

    t = &D_8008A348[w->row];
    a->motion.unk12.pad = -1;
    func_80078C30((Obj8007618C *)a, (Obj8007A108 *)w);
    if (PLAYER->unk27A != 1 && PLAYER->unk27A != 3 && a->unk3D == 0xC0) {
        func_8007A590();
        a->motion.unk12.vx = a->motion.unk12.vy = a->motion.unk12.vz = 0;
        if (PLAYER->unk27A == 2) {
            a->motion.unk12.pad = (s8)w->unkA;
        }
    } else if (PLAYER->unk27A != 0
               || (a->unk3C == 0x22 && a->motion.mode == PLAYER->unk1A
                   && func_8004EE14((Obj8004EE14 *)&a->motion) != 0)) {
        a->motion.unk12.pad = (s8)w->unkA;
        func_80078C30((Obj8007618C *)a, (Obj8007A108 *)w);
        inst = a->model;
        if (inst != NULL && inst->chain == (s8)w->unkA) {
            model = D_8019DB6C[a->unk8.pad];
            c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[(s8)w->unkA]);
            part = &inst->parts[c[3].n];
            if (!(part->flags & 4)) {
                func_8007A5EC(a, w, t->speed, 1, PLAYER->unk286);
                if ((a->motion.mode == PLAYER->unk1A && func_8004EE14((Obj8004EE14 *)&a->motion) != 0)
                    || PLAYER->unk27A != 0) {
                    if (a->motion.unk1 == 0xFF && a->unk3F == 0 && w->ammo != 0
                        && ((t->trigger == 0 && (PLAYER->unk8 & PLAYER->unk29C) && !(PLAYER->unkC & PLAYER->unk29C))
                            || (t->trigger == 1 && (PLAYER->unk8 & PLAYER->unk29C)))
                        && func_8007B27C((Charge8007B27C *)w) != 0) {
                        w->ammo--;
#ifdef AC_NATIVE
                        if (func_800732FC((Obj800732FC *)a, (uptr)seg, w->parts[0], w->parts[1], 2, 0, 1) != 0) {
#else
                        if (((s32 (*)())func_800732FC)(a, seg, w->parts[0], w->parts[1], 2, 0, 1) != 0) {
#endif
                            seg[1].vx -= seg[0].vx;
                            seg[1].vy -= seg[0].vy;
                            seg[1].vz -= seg[0].vz;
                            VectorNormalSS(&seg[1], &seg[1]);
                            if (PLAYER->unk27A == 3 && a->unk3D == 0x10) {
                                kicked = 0;
                            } else {
                                recoil = (PLAYER->unk21C * t->recoil) >> 8;
                                kicked = 1;
                                if (recoil != 0) {
#ifdef AC_NATIVE
                                    if (!g_fdat203_resim && a == (Actor *)((Obj800781F0 *)D_80039D30)->unk394) {
                                        Host_RumbleTrigger(0, (recoil << 1) + 0x80, 5);
                                    }
#endif
                                    a->unkCC[0] -= (seg[1].vx * recoil) >> 6;
                                    a->unkCC[1] -= (seg[1].vy * recoil) >> 6;
                                    a->unkCC[2] -= (seg[1].vz * recoil) >> 6;
                                    if (a->unk3D == 2 || a->unk3D == 3) {
                                        func_8007FCCC((Obj800732FC *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
                                    }
                                }
                            }
                            switch (w->row) {
                            case 0:
                                func_80084B44((s32)a, &w->unk24, seg, &seg[1], t->speed, w->unk16, 7, &D_8008A914, 0x14,
                                              3, 0x78, &D_8008A918, &D_8008A91C, 0, 4);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 1, a);
                                break;
                            case 1:
                                func_80087660((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, 6);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 1, a);
                                break;
                            case 2:
                                func_80087660((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, 7);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 3, a);
                                break;
                            case 3:
                                seg[1].vx = (seg[1].vx * 75) >> 9;
                                seg[1].vy = (seg[1].vy * 75) >> 9;
                                seg[1].vz = (seg[1].vz * 75) >> 9;
                                if (PLAYER->marks[0].target != NULL) {
                                    life = func_80015258(seg, NULL, 0x258, &PLAYER->marks[0].pos, &PLAYER->marks[0].vel,
                                                         &lead, NULL, 8);
                                } else {
                                    life = (s16)(w->unk16 / 600);
                                }
                                func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                                func_800850F4((s32)a, &w->unk24, (Sub8004F1D4 *)seg, &r, &seg[1], 0x31, 0, life);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 3, a);
                                break;
                            case 4:
                                func_80087660((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, 5);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 1, a);
                                break;
                            case 5:
                                func_800870B8((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, 1);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 3, a);
                                break;
                            case 6:
                                func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                                func_80087E08((s32)a, (Sub8004F1D4 *)seg, &seg[1], &w->unk24, w->unk16, 3, 0x31, &r);
                                func_80088C28((Obj8007618C *)PLAYER->marks[0].target, 3, a);
                                break;
                            default:
                                goto shot;
                            }
                            if (kicked != 0 && a->unk50 != NULL) {
                                a->unk50(a, a->mode);
                            }
                            func_80078BF8((Obj8007618C *)a, (Obj8007A108 *)w);
                        }
                    shot:
                        a->motion.unk1 = w->unkB;
                        a->motion.time = 0;
                        a->unk3F = w->wait;
                    }
                }
                if (a->unk3F == 0 && PLAYER->unk27A == 0
                    && (PLAYER->unk8 & (PLAYER->unk29A | PLAYER->unk290 | PLAYER->unk292 | PLAYER->unk2A0 | PLAYER->unk2A4))) {
                    a->unk3C = 0x23;
                    a->unk36 |= 0x10;
                }
            }
        }
    } else if (a->unk3C != 0x22) {
        PLAYER->marks[0].target = NULL;
        if ((PLAYER->unk8 & PLAYER->unk29C) && !(PLAYER->unkC & PLAYER->unk29C) && a->unk3D != 0xC0 && a->unk3D != 0xB0) {
            PLAYER->unk1A = w->unkA + 0x2A;
            a->unk18.vx = a->unk18.vy = a->unk18.vz = 0;
            a->unk3C = 0x22;
            a->unk36 |= 0x10;
        }
    }
    if (a->unk3F != 0) {
        if (a->unk3F >= 0x14) {
            func_80078C50((Obj8007618C *)a, (Obj8007A108 *)w);
        } else {
            func_80078C6C((Obj8007618C *)a, (Obj8007A108 *)w);
        }
        if (a->motion.unk1 == 0xFF) {
            a->unk3F--;
        }
    }
}

/* The player's actor is hit: whichever player it is becomes current for this. Shielded, its charge pays; otherwise the
   hit sets the flash and damages it unless dying. A hit with force pushes it: while turning it just takes the new
   velocity, otherwise a stagger from the side it came from (a heavy one in the air or when thrown up), its velocity added. */
void func_8007C740(Actor *a, u8 *hit, SVECTOR *dir, SVECTOR *target, s32 dmg) {
    SVECTOR v;
    void *save;
    s32 m;
    s32 k;

    save = D_80039D18;
    if (a == D_80039D30->unk394) {
        D_80039D18 = (void *)D_80039D30;
    } else {
        D_80039D18 = (void *)D_80039D34;
    }
#ifdef AC_NATIVE
    if (!g_fdat203_resim && a == (Actor *)((Obj800781F0 *)D_80039D30)->unk394) {
        Host_RumbleTrigger(0, (dmg << 7) / 1000 + 0x80, 5);
    }
#endif
    if (D_8019B48C & 0x400) {
        if (a->hp != 0) {
            a->hp += dmg;
        }
    } else {
        PLAYER->unk250 = 0x28;
        if (a->hp == 0 && a->unk40 != 0xFE) {
            func_80074198(a, hit, dmg, 0x28, 0x100);
        }
    }
    if (hit[4] != 0) {
        a->unk148 = 0;
        a->unk15C = 0;
        k = func_80074518(a, hit, dir, target, 0xCCC, &v);
        v.vx <<= 6;
        v.vy <<= 6;
        v.vz <<= 6;
        if (a->unk3C == 0x22) {
            *(SVECTOR *)a->unkCC = v;
            func_80075EF0(a, PLAYER->unk1A, 1, (SVECTOR *)a->unkCC, func_800789D8);
        } else {
            k = ((k - 0x200) & 0xFFF) >> 10;
            if (a->unk3D == 0xC0 || v.vy < -0x1D) {
                switch (k) {
                case 0:
                    m = 0x29;
                    break;
                case 1:
                    m = 0x2B;
                    break;
                case 2:
                    m = 0x2A;
                    break;
                case 3:
                    m = 0x2C;
                    break;
                }
                a->unk3C = 0x81;
                a->unk36 |= 0x10;
                a->unkCC[0] += v.vx;
                a->unkCC[1] += v.vy >> 1;
                a->unkCC[2] += v.vz;
                func_80076638((Obj800732FC *)a, m, 0x400, (Sub8004DE88 *)a->unkCC, func_800744D0((Obj800744D0 *)a, hit[4]),
                              func_8007A09C);
            } else {
                switch (k) {
                case 0:
                    m = 0x25;
                    break;
                case 1:
                    m = 0x27;
                    break;
                case 2:
                    m = 0x26;
                    break;
                case 3:
                    m = 0x28;
                    break;
                }
                a->unk3C = 0x80;
                a->motion.mode = 0xFF;
                a->unk36 |= 0x10;
                v.vx = a->unkCC[0] + v.vx;
                v.vy = a->unkCC[1] + v.vy;
                v.vz = a->unkCC[2] + v.vz;
                func_8007668C(a, m, 1, 0x400, &v, func_800744D0((Obj800744D0 *)a, hit[4]), func_8007A3C8);
            }
        }
    }
    D_80039D18 = save;
}

/* Sets the player's unk218 / 21A / 21C from bytes 7-9 of its current row (rows[unk18]), scaled
   by 5, 15 and 75 over 32, plus one (the first unsigned). */
void func_8007CB08(void) {
    Player80039D18 *p = (Player80039D18 *)D_80039D18;
    PlayerRow *row = &p->rows[p->unk18];

    p->unk218 = ((u32)(row->unk7 * 5) >> 5) + 1;
    p->unk21A = ((row->unk8 * 15) >> 5) + 1;
    p->unk21C = ((row->unk9 * 75) >> 5) + 1;
}

static const CVECTOR D_8004B1D8 = {0xFA, 0x32, 0, 0};

/* The player actor's step, each frame: dying, it burns (func_80074250). Alive, its interceptor may
   shoot down the nearest missile in its view; its charge burns while boosting and recovers otherwise;
   the change button cycles its weapons; its weapon steps by kind (gun, launcher, cannon); and the blade
   button aims at the nearest target and starts the lunge (motion 0x20, or 0x21 in the air). */
void func_8007CB90(Actor *a) {
    union {
        u8 parts[0x60];
        struct {
            SVECTOR pos;
            SVECTOR c;
            SVECTOR ang;
            SVECTOR r;
            SVECTOR out;
        } v;
    } u;
    Marker buf[2];
    Player80039D18 *P;
    Elem8008223C *o;
    s32 d;
    WeaponSpec *row;
    s32 rate;
    s32 use;
    s32 k;

    func_800772E8(a);
    if (a->unk40 != 0xFF) {
        *(s32 *)PLAYER->unk254 &= 0xFFFEFFFF;
        a->unk148 = 0;
        a->unk15C = 0;
        if (func_80055EA8(a->model, a->unk8.pad + 0x80, (Sub8004DE88 *)&a->unk8, (Sub8004DE88 *)&a->unk10, 2, (uptr)u.parts) != 0) {
            o = (Elem8008223C *)u.parts;
            for (d = 2; d != 0; d--) {
                ((Obj80085500 *)func_80085BCC(0, (uptr)((u8 *)o + 4), 0x29, 0x14, (rand() & 1) + 3, &D_8008A944, &D_8019B496,
                                              &D_8008A94C, &D_8008A950))->unk12 = 0x50;
                o = (Elem8008223C *)((u8 *)o + 0x20);
            }
        }
        if (a->unk40 != 0xFE && func_80074250(a, &D_8008A920) != 0) {
            a->unk40 = 0xFE;
        }
    } else {
        if (!(D_8019B48C & 0x400)) {
            if ((rand() & 0x7F) < PLAYER->unk262 || (a->unk110 & 1)) {
                Elem8008223C *hit;
                s32 min;
                s32 k0;
                s32 k1;
                s16 t0;
                s16 t1;

                hit = NULL;
                min = 0x7FFFFFFF;
#ifdef AC_NATIVE
                if (func_800732FC((Obj800732FC *)a, (uptr)&u.v.pos, PLAYER->unk2A8, PLAYER->unk2A9, 1, 0) != 0) {
#else
                if (((s32 (*)())func_800732FC)(a, &u.v.pos, PLAYER->unk2A8, PLAYER->unk2A9, 1, 0) != 0) {
#endif
                    SVECTOR *q;
                    s32 lim;
                    s32 i;
                    s32 dx;
                    s32 dy;
                    s32 dz;
                    s32 t;

                    q = (SVECTOR *)D_801A60C4;
                    i = 0x100;
                    lim = PLAYER->unk263 << 3;
                    o = (Elem8008223C *)q;
                    do {
                        if (o->unk6 == 0 && ((EffHead *)o)->tick == func_80082FC0 && ((EffHead *)o)->life > 0
                            && (((EffHead *)o)->unk8 & 0x7FFFFFFF) != ((s32)a & 0x7FFFFFFF)) {
                            dx = q->vx - u.v.pos.vx;
                            dy = ((EffHead *)o)->pos.vy - u.v.pos.vy;
                            dz = ((EffHead *)o)->pos.vz - u.v.pos.vz;
                            if (dx >= -5000 && dx <= 5000 && dy >= -5000 && dy <= 5000 && dz >= -5000 && dz <= 5000) {
                                d = dx * dx + dz * dz;
                                if (d <= 25000000 && d < min) {
                                    func_80014AE4(dx, dy, dz, &u.v.r);
                                    t = (u.v.r.vx - PLAYER->unk220) & 0xFFF;
                                    if (t >= 0x800) {
                                        t -= 0x1000;
                                    }
                                    if (t >= -lim && t <= lim) {
                                        t = (u.v.r.vy - a->unk10.vy) & 0xFFF;
                                        if (t >= 0x800) {
                                            t -= 0x1000;
                                        }
                                        if (t >= -lim && t <= lim) {
                                            min = d;
                                            u.v.ang = u.v.r;
                                            hit = o;
                                        }
                                    }
                                }
                            }
                        }
                        o++;
                        q = (SVECTOR *)((u8 *)q + 0xE0);
                    } while (--i != 0);
                }
                if (hit != NULL) {
                    *(CVECTOR *)&u.v.r = D_8004B1D8;
                    if (a->unk110 == 0) {
                        a->unk110 = 0xF;
                    }
                    if (rand() < 0x800) {
                        ((Obj80085500 *)func_800846C0(0, (uptr)&u.v.pos, (SVECTOR *)hit, 4, (Vec2s *)&u.v.r, 0xA))->unk12 = 0;
                        hit->unk12 = 0;
                    } else {
                        k0 = rand() & 0x1F;
                        t0 = u.v.ang.vx + 0x10;
                        u.v.ang.vx = k0 - t0;
                        k1 = rand() & 0x1F;
                        t1 = u.v.ang.vy - 0x10;
                        u.v.ang.vy = t1 + k1;
                        func_80014774(&u.v.ang, &u.v.out);
                        u.v.out.vx = u.v.pos.vx + ((u.v.out.vx * 625) >> 9);
                        u.v.out.vy = u.v.pos.vy + ((u.v.out.vy * 625) >> 9);
                        u.v.out.vz = u.v.pos.vz + ((u.v.out.vz * 625) >> 9);
                        ((Obj80085500 *)func_800846C0(0, (uptr)&u.v.pos, &u.v.out, 4, (Vec2s *)&u.v.r, 0xA))->unk12 = 0;
                    }
                }
                a->unk110--;
            }
        }
        P = PLAYER;
        use = P->unk266;
        switch (a->unk3D) {
        case 0:
        case 1:
            rate = P->unk268;
            break;
        default:
            if (P->unk27A == 0 || P->unk27A == 3) {
                if (a->unk3D == 0x10 || a->unk3D == 0xB0) {
                    rate = PLAYER->unk26C;
                } else {
                    rate = P->unk268;
                }
            } else {
                switch (a->unk3D) {
                default:
                    rate = P->unk268;
                    break;
                case 0xB0:
                    if (a->unkCC[0] != 0 || a->unkCC[2] != 0) {
                        rate = P->unk26C;
                        break;
                    }
                case 0x10:
                    rate = PLAYER->unk268;
                    break;
                }
            }
            break;
        }
        if (PLAYER->unk20 & 1) {
            rate >>= 1;
        } else {
            if (PLAYER->unk1E < PLAYER->unk26A) {
                rate >>= 2;
                use >>= 2;
            }
            if ((PLAYER->unk8 & PLAYER->unk29A) && a->unk3C != 0x81 && (a->unk3D == 0xC0 || a->unk3D == 0xB0)) {
                if (a->unk3D == 0xB0) {
                    use >>= 1;
                }
                if (use < PLAYER->unk1E) {
                    PLAYER->unk1E -= use;
                } else {
                    PLAYER->unk1E = 0;
                    PLAYER->unk20 |= 1;
                }
                goto weapons;
            }
        }
        if (PLAYER->unk1E < PLAYER->unk264) {
            PLAYER->unk1E += rate;
        } else {
            PLAYER->unk1E = PLAYER->unk264;
            PLAYER->unk20 &= ~1;
        }
    weapons:
        k = PLAYER->unk2D8;
        if (k != 0 && (PLAYER->unk8 & PLAYER->unk298) && !(PLAYER->unkC & PLAYER->unk298)) {
            do {
                PLAYER->unk19++;
                if (PLAYER->unk19 >= PLAYER->unk2D8) {
                    PLAYER->unk19 = 0;
                }
                if (((WeaponSpec *)&PLAYER->rows[PLAYER->unk19])->ammo != 0) {
                    break;
                }
            } while (--k != 0);
            func_8004D1FC(0x2D, 0x64);
            func_8007A590();
        }
        if (a->unk3F == 0 && PLAYER->unk18 != PLAYER->unk19) {
            PLAYER->unk18 = PLAYER->unk19;
            a->unk15C &= PLAYER->unk2BE;
            if (a->unk3C == 0x22 && PLAYER->unk27A == 0) {
                a->unk3C = 0x23;
                a->unk36 |= 0x10;
            }
            func_8007CB08();
            func_8007A590();
        }
        if (a->motion.unk1 != 0xFF) {
            func_8007B2DC((Obj800732FC *)a);
        }
        a->motion.unk12.pad = -1;
        if (a->unk3C != 0x20 && a->unk3C != 0x21) {
            if (PLAYER->unk2D8 != 0) {
                if (D_8019B48C & 0x400) {
                    goto clear;
                }
                row = (WeaponSpec *)&PLAYER->rows[PLAYER->unk18];
                switch (row->unk0) {
                case 0:
                    func_8007B318(a, row);
                    break;
                case 1:
                    func_8007BBC4(a, row);
                    break;
                case 2:
                    func_8007BE54(a, row);
                    break;
                }
            } else if (D_8019B48C & 0x400) {
            clear:
                a->unk148 = 0;
                a->unk15C = 0;
                if (a->unk3C == 0x22 && PLAYER->unk27A == 0) {
                    a->unk3C = 0x23;
                    a->unk36 |= 0x10;
                }
            }
            if ((PLAYER->unk8 & PLAYER->unk29E) && !(PLAYER->unkC & PLAYER->unk29E)
                && func_8008920C(&a->unk8, &a->unk10) == 0 && (u16)PLAYER->blade.y != 0 && !(PLAYER->unk20 & 1)
                && !(a->unk36 & 0x10) && PLAYER->unk1E > PLAYER->unk26E) {
                Marker *best;
                s32 n;

                PLAYER->unk1E -= PLAYER->unk26E;
                u.v.c.vx = a->unk8.vx;
                u.v.c.vz = a->unk8.vz;
                u.v.c.vy = a->unk8.vy - (a->motion.unk8 >> 1);
                n = func_80072C98(&u.v.c, a->unk10.vy, PLAYER->unk220, 0, a->unk36, 0xBB8, -0x200, 0x200, -0x200, 0x200, buf);
                func_8007A590();
                PLAYER->marks[0].target = NULL;
                if (n != 0) {
                    best = func_80015440(buf, n, 0x30, func_800730CC, 0);
                    if ((best->pos.pad & 2) && (s32 *)best->target >= D_8019B550
                        && (s32 *)best->target <= &D_8019B550[0x5C]) {
                        PLAYER->marks[0].target = best->target;
                        PLAYER->marks[0].pos = best->pos;
                    }
                }
                if (a->unk3D == 0xC0) {
                    a->unk3C = 0x21;
                    a->unk36 |= 0x10;
                } else {
                    a->unk3C = 0x20;
                    a->unk36 |= 0x10;
                }
            }
        }
    }
}

/* Sets up the player's actor: its rates from the build's bytes at 0x259-0x261 (heavier builds, class 6 and
   up, get half and double of three of them), its rows' unk10 from unkE, its hit points, side and
   first motion (func_8007F958, or func_8008182C for unk27A 1 and 2), and its model. */
void func_8007D704(Actor *a) {
    s32 n;
    PlayerRow *r;

    PLAYER->unk18 = PLAYER->unk19 = 0;
    func_8007CB08();
    func_800781F0();
    PLAYER->unk1E = PLAYER->unk264;
    PLAYER->unk20 = 0;
    PLAYER->unk208 = PLAYER->unk259 * 2;
    PLAYER->unk20A = PLAYER->unk25A * 200;
    PLAYER->unk20C = PLAYER->unk25B * 14;
    PLAYER->unk20E = PLAYER->unk25C * 140;
    PLAYER->unk210 = PLAYER->unk25D * 14;
    PLAYER->unk212 = PLAYER->unk25E * 140;
    PLAYER->unk214 = (u32)(PLAYER->unk25F * 5) >> 4;
    PLAYER->unk216 = (PLAYER->unk260 * 15) >> 4;
    PLAYER->unk204 = PLAYER->unk270 * PLAYER->unk270;
    PLAYER->unk21E = PLAYER->unk261 * 4;
    PLAYER->unk4C = D_8008A374[PLAYER->unk27B];
    if (PLAYER->unk257 >= 6) {
        PLAYER->unk266 >>= 1;
        PLAYER->unk268 <<= 1;
        PLAYER->unk26C <<= 1;
        if (PLAYER->unk266 < PLAYER->unk268) {
            PLAYER->unk268 = PLAYER->unk266;
        }
        if (PLAYER->unk266 < PLAYER->unk26C) {
            PLAYER->unk26C = PLAYER->unk266;
        }
    }
    n = PLAYER->unk2D8;
    r = PLAYER->rows;
    while (--n != -1) {
        r->unk10 = r->unkE;
        r++;
    }
    PLAYER->unk18 = 0;
    func_8007A590();
    a->side = 7;
    a->unk36 = 1;
    a->hp = a->unk162 = PLAYER->unk272;
    a->unk164 = (u32)(PLAYER->unk276 * 25) >> 2;
    a->unk38 = PLAYER->unk286 & 0xFFFC;
    PLAYER->unk286 &= 0xFFF7;
    a->motion.unk4[0] = 2;
    a->unk110 = 0;
    switch (PLAYER->unk27A) {
    case 0:
    case 3:
        if (PLAYER->unk257 >= 4) {
            PLAYER->unk27A = 3;
        }
        func_8007F958(a);
        break;
    case 1:
    case 2:
        func_8008182C(a);
        break;
    }
    func_8005414C((struct ModelInst * __ptr32 *)&a->model, a->unk8.pad + 0x80, a->motion.mode, a->motion.frame, 0, 0xFF, 0,
                  &a->motion.unk12);
}

s32 func_8007DA1C(Actor *a) {
    switch (a->motion.mode) {
    case 2:
    case 4:
    case 6:
        func_80075BA0(a, 7, 1, (s32)func_800786E0);
        a->motion.aux = 0x200;
        return 1;
    case 7:
        if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            return 1;
        }
        func_80075BA0(a, 7, 1, (s32)func_800786E0);
        return 1;
    case 15:
    case 17:
    case 19:
        func_80075BA0(a, 20, 1, (s32)func_800786E0);
        a->motion.aux = 0x200;
        return 1;
    case 20:
        if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            return 1;
        }
        func_80075BA0(a, 20, 1, (s32)func_800786E0);
        return 1;
    case 9:
        func_80075BA0(a, 10, 1, (s32)func_800786E0);
        a->motion.aux = 0x200;
        return 1;
    case 10:
        if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            return 1;
        }
        func_80075BA0(a, 10, 1, (s32)func_800786E0);
        return 1;
    case 12:
        func_80075BA0(a, 13, 1, (s32)func_800786E0);
        a->motion.aux = 0x200;
        return 1;
    case 13:
        if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            return 1;
        }
        func_80075BA0(a, 13, 1, (s32)func_800786E0);
        return 1;
    case 21:
        func_8004EBA8((Obj8004EE14 *)&a->motion, 0, 1, 0x200);
#ifdef AC_NATIVE
        a->motion.unk2 = (a == (Actor *)D_80039D18->unk394 && fdat203_has_analog_turn()) ? 1 : 4;
#else
        a->motion.unk2 = 4;
#endif
        a->unkCC[1] = 0;
        a->unkCC[0] = 0;
        return 1;
    }
    return 1;
}

/* The player actor's motion selector on legs (a richer func_8008001C): mode is the next motion its handler
   picked, or, while unk36 bit 4 holds one, its current unk3C. With nothing under it, it falls (0x4B), and a
   walking motion turns into its airborne twin; pressing the boost button turns it into a skate (0x30-0x37).
   Then each mode starts its motion: 1-8 the walk's directions, stepping through their paired frames (one
   from the other leg at the swap, func_8004ECEC); 0 stands; 9, 0xA turn; 0x30-0x38 skate or coast; 0x20, 0x21 the
   blade; 0x22, 0x23 kneel; 0x40-0x4B the air; 0x60, 0x61 the landings. */
void func_8007DB6C(Actor *a, s32 mode) {
    SVECTOR v;
    s32 orig;
    s32 k;
    s32 t;

    orig = mode;
    if (a->unk36 & 0x10) {
        mode = a->unk3C;
    }
    if (a->motion.mode == 0x16) {
        if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
            func_8004E0A4((Obj8004DE88 *)&a->motion, (Sub8004DE88 *)a->unkCC);
            a->unkCC[0] <<= 6;
            a->unkCC[1] <<= 6;
            a->unkCC[2] <<= 6;
            goto air;
        }
    } else if (a->unk3D != 0xC0 && mode != 0x60 && mode != 0x61) {
        if (a->mode != 0x40 || a->unk3D != 0xB0) {
            if (a->unk2C - a->unk8.vy < 0x32) {
                goto boost;
            }
            {
                s32 *p;

                p = &D_8019D840;
                v.vx = a->unk8.vx;
                v.vy = a->unk8.vy + 0x32;
                v.vz = a->unk8.vz;
                *p = 1;
                k = func_80073CD0((Obj800732FC *)a, (uptr)&v);
                *p = 0;
            }
            if (k != 0) {
                goto boost;
            }
            mode = 0x4B;
            a->unkCC[1] = 0x100;
            a->unkCC[2] = 0;
            a->unkCC[0] = 0;
            a->unk3C = 0x4B;
            a->mode = 0x4B;
            a->unk36 &= ~0x10;
        }
        a->unk15C = 0;
        a->unk148 = 0;
        PLAYER->unk20 &= ~2;
        switch (a->motion.mode) {
        case 0x1:
        case 0x2:
        case 0x30:
            func_8007A448((Obj800732FC *)a, 0x1A);
            return;
        case 0x3:
        case 0x4:
        case 0x34:
            func_8007A448((Obj800732FC *)a, 0x20);
            return;
        case 0x5:
        case 0x6:
        case 0x35:
            func_8007A448((Obj800732FC *)a, 0x21);
            return;
        case 0xE:
        case 0xF:
        case 0x31:
            func_8007A448((Obj800732FC *)a, 0x1B);
            return;
        case 0x10:
        case 0x11:
        case 0x36:
            func_8007A448((Obj800732FC *)a, 0x22);
            return;
        case 0x12:
        case 0x13:
        case 0x37:
            func_8007A448((Obj800732FC *)a, 0x23);
            return;
        case 0x8:
        case 0x9:
        case 0x32:
            func_8007A448((Obj800732FC *)a, 0x1C);
            return;
        case 0xB:
        case 0xC:
        case 0x33:
            func_8007A448((Obj800732FC *)a, 0x1D);
            return;
        case 0x15:
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk3D == 2) {
                func_80076338((Obj800732FC *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
                k = 0x49;
            } else {
                func_80076338((Obj800732FC *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
                k = 0x4A;
            }
            a->unk3C = k;
            a->mode = k;
            return;
        case 0x2D:
        case 0x2E: {
            Actor *b = a;

            b->unk36 &= ~0x10;
            func_8007A448((Obj800732FC *)b, 0x18);
            return;
        }
        }
    boost:
        if ((PLAYER->unk8 & PLAYER->unk29A) && a->unk3D != 0xB0 && PLAYER->unk210 != 0
            && !(*(s32 *)&PLAYER->unk20 & 3)) {
            PLAYER->unk12 = 5;
            switch (a->motion.mode) {
            case 0x1:
            case 0x2:
                func_8007A4F8(a, 0x30, 0x30);
                return;
            case 0x3:
            case 0x4:
                func_8007A4F8(a, 0x34, 0x31);
                return;
            case 0x5:
            case 0x6:
                func_8007A4F8(a, 0x35, 0x32);
                return;
            case 0xE:
            case 0xF:
                func_8007A4F8(a, 0x31, 0x35);
                return;
            case 0x10:
            case 0x11:
                func_8007A4F8(a, 0x36, 0x36);
                return;
            case 0x12:
            case 0x13:
                func_8007A4F8(a, 0x37, 0x37);
                return;
            case 0x8:
            case 0x9:
                func_8007A4F8(a, 0x32, 0x33);
                return;
            case 0xB:
            case 0xC:
                func_8007A4F8(a, 0x33, 0x34);
                return;
            }
        }
    }
    switch (mode) {
    case 1:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x2, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x1:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x2, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x1, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0x3:
        case 0x5:
            func_80075460((Obj800732FC *)a, 0x1, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x1, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 2:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x4, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x3:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x4, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x3, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0x1:
        case 0x5:
            func_80075460((Obj800732FC *)a, 0x3, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x3, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 3:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x6, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x5:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x6, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x5, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0x1:
        case 0x3:
            func_80075460((Obj800732FC *)a, 0x5, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x5, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 6:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0xF, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0xE:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0xF, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0xE, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0x10:
        case 0x12:
            func_80075460((Obj800732FC *)a, 0xE, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0xE, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 7:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x11, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x10:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x11, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x10, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0xE:
        case 0x12:
            func_80075460((Obj800732FC *)a, 0x10, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x10, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 8:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x13, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x12:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x13, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x12, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        case 0xE:
        case 0x10:
            func_80075460((Obj800732FC *)a, 0x12, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x12, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 4:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0x9, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0x8:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0x9, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0x8, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0x8, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 5:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80075460((Obj800732FC *)a, 0xC, 1, 1, 0, 0, (s32)func_8007843C);
            a->motion.aux = 0x200;
            break;
        case 0xB:
            if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
                func_80075460((Obj800732FC *)a, 0xC, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            } else {
                func_80075460((Obj800732FC *)a, 0xB, 1, 0, 0, 0, (s32)func_8007843C);
            }
            break;
        default:
            if (func_8007DA1C((Obj800732FC *)a) != 0) {
                func_80075460((Obj800732FC *)a, 0xB, 1, 0, 0, 0, (s32)func_8007843C);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0:
        if (func_8007DA1C((Obj800732FC *)a) != 0) {
            func_800752F8((Obj800732FC *)a, 0, 1, (s32)func_80078344);
            a->motion.aux = 0x200;
        }
        break;
    case 9:
#ifdef AC_NATIVE
        if (a->unk3D == 3 && a->motion.mode == 0x15 && fdat203_has_analog_turn()) {
            func_800752C8((Obj8007618C_fdat202 *)a, 2, (s32)func_8007888C);
            a->unkCC[1] = (s16)PLAYER->unk214;
            a->unkCC[2] = (s16)PLAYER->unk216;
            a->motion.val = 1;
            a->motion.unk2 = 1;
            break;
        }
#endif
        if (a->unk3D != 3) {
            if (a->motion.mode == 0x15) {
                func_800752C8((Obj8007618C_fdat202 *)a, 2, (s32)func_8007888C);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007DA1C((Obj800732FC *)a) == 0) {
                break;
            }
        }
        func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 2, PLAYER->unk214, PLAYER->unk216, (s32)func_8007888C);
        break;
    case 0xA:
#ifdef AC_NATIVE
        if (a->unk3D == 2 && a->motion.mode == 0x15 && fdat203_has_analog_turn()) {
            func_800752C8((Obj8007618C_fdat202 *)a, 3, (s32)func_800789A4);
            a->unkCC[1] = (s16)-PLAYER->unk214;
            a->unkCC[2] = (s16)-PLAYER->unk216;
            a->motion.val = 1;
            a->motion.unk2 = 1;
            break;
        }
#endif
        if (a->unk3D != 2) {
            if (a->motion.mode == 0x15) {
                func_800752C8((Obj8007618C_fdat202 *)a, 3, (s32)func_800789A4);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007DA1C((Obj800732FC *)a) == 0) {
                break;
            }
        }
        func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 3, -PLAYER->unk214, -PLAYER->unk216, (s32)func_800789A4);
        break;
    case 0x40:
        if (a->unk3D != 0xC0) {
            if (func_8007DA1C((Obj800732FC *)a) == 0) {
                break;
            }
            if (a->motion.mode == 0x38) {
                func_80075804((Obj800732FC *)a, 0x16, 1, 0xFF, (s32)((u8 *)PLAYER->unk4C + 0xC), (s32)func_8007843C);
                a->motion.aux = 0x400;
            } else {
                func_80075804((Obj800732FC *)a, 0x16, 1, 0xFF, (s32)((u8 *)PLAYER->unk4C + 0xC), (s32)func_8007843C);
            }
            break;
        }
    air:
        func_80076338((Obj800732FC *)a, 0x19, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x41:
        func_80076338((Obj800732FC *)a, 0x1A, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x42:
        func_80076338((Obj800732FC *)a, 0x20, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x43:
        func_80076338((Obj800732FC *)a, 0x21, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x44:
        func_80076338((Obj800732FC *)a, 0x1B, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x45:
        func_80076338((Obj800732FC *)a, 0x22, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x46:
        func_80076338((Obj800732FC *)a, 0x23, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x47:
        func_80076338((Obj800732FC *)a, 0x1C, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x48:
        func_80076338((Obj800732FC *)a, 0x1D, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x49:
        func_80076338((Obj800732FC *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x4A:
        func_80076338((Obj800732FC *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x4B:
        func_80076338((Obj800732FC *)a, 0x18, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x60:
        func_80078B0C((Obj800732FC *)a);
        if (a->motion.mode != 0x17) {
            a->unk15C = 0;
            a->unk148 = 0;
            func_8004D04C(0xE, (Sub8004F1D4 *)&a->unk8, 0x3C, 0);
        }
        switch (orig) {
        case 1:
            func_80075460((Obj800732FC *)a, 2, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 2:
            func_80075460((Obj800732FC *)a, 4, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 3:
            func_80075460((Obj800732FC *)a, 6, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 6:
            func_80075460((Obj800732FC *)a, 0xF, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 7:
            func_80075460((Obj800732FC *)a, 0x11, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 8:
            func_80075460((Obj800732FC *)a, 0x13, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 4:
            func_80075460((Obj800732FC *)a, 9, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 5:
            func_80075460((Obj800732FC *)a, 0xC, 1, 0, 2, (s32)PLAYER->unk4C, (s32)func_8007843C);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 9:
            func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 2, PLAYER->unk214, PLAYER->unk216, (s32)func_8007888C);
            mode = orig;
            a->unk36 &= ~0x10;
            break;
        case 0xA:
            func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 3, -PLAYER->unk214, -PLAYER->unk216, (s32)func_800789A4);
            mode = orig;
            a->unk36 &= ~0x10;
            break;
        default:
            if (a->motion.mode == 0x17) {
                if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
                    a->unk36 &= ~0x10;
                    func_800752F8((Obj800732FC *)a, 0, 1, (s32)func_80078344);
                    a->motion.aux = 0x200;
                } else {
                    func_80075368((Obj800732FC *)a, 0x17, 1, (s32)func_800783C0);
                    a->motion.aux = 0x200;
                }
            } else {
                func_80075368((Obj800732FC *)a, 0x17, 1, (s32)func_800783C0);
                *(SVECTOR *)a->unkCC = D_80039C78;
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0x61:
        if (a->motion.mode == 0x24) {
            if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
                a->unk36 &= ~0x10;
                func_800752F8((Obj800732FC *)a, 0, 1, (s32)func_80078344);
            } else {
                func_80075368((Obj800732FC *)a, 0x24, 1, (s32)func_800783C0);
            }
        } else {
            a->unk15C = 0;
            a->unk148 = 0;
            func_80075368((Obj800732FC *)a, 0x24, 1, (s32)func_800783C0);
            func_8004EC58((Obj8004EE14 *)&a->motion, 1, (s32)((u8 *)PLAYER->unk4C + 8));
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
                func_800771CC((Obj800771CC *)a, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        }
        break;
    case 0x30:
        func_800760AC((Obj800732FC *)a, 0x30, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x31:
        func_800760AC((Obj800732FC *)a, 0x34, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x32:
        func_800760AC((Obj800732FC *)a, 0x35, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x35:
        func_800760AC((Obj800732FC *)a, 0x31, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x36:
        func_800760AC((Obj800732FC *)a, 0x36, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x37:
        func_800760AC((Obj800732FC *)a, 0x37, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x33:
        func_800760AC((Obj800732FC *)a, 0x32, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x34:
        func_800760AC((Obj800732FC *)a, 0x33, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
        break;
    case 0x38:
        if (abs(a->unkCC[0]) >= 0x15 || abs(a->unkCC[2]) >= 0x15) {
            k = -ratan2(a->unkCC[0], a->unkCC[2]);
            t = k - a->unk10.vy;
            k = t + 0x100;
            k >>= 9;
            switch (k & 7) {
            case 0:
                func_800760AC((Obj800732FC *)a, 0x31, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 1:
                func_800760AC((Obj800732FC *)a, 0x37, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 2:
                func_800760AC((Obj800732FC *)a, 0x33, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 3:
                func_800760AC((Obj800732FC *)a, 0x35, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 4:
                func_800760AC((Obj800732FC *)a, 0x30, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 5:
                func_800760AC((Obj800732FC *)a, 0x34, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 6:
                func_800760AC((Obj800732FC *)a, 0x32, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            case 7:
                func_800760AC((Obj800732FC *)a, 0x36, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_80079C94);
                break;
            }
        } else {
            func_800752F8((Obj800732FC *)a, 0, 1, (s32)func_80078344);
            func_80078B0C((Obj800732FC *)a);
            a->motion.aux = 0x200;
        }
        break;
    case 0x20:
        if (a->motion.mode == 0x38 && func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007A590();
        }
        func_80072B20(1);
        if (a->motion.mode != 0x38 || a->motion.frame < 7) {
            func_80075460((Obj800732FC *)a, 0x38, 1, 0, 0, 0, (s32)func_80079144);
        } else {
            if (a->motion.frame == 7) {
                func_80014728(a->unk10.vy, a->unkCC);
            }
            func_80078D08(a, 0x38, func_80079144);
        }
        func_80072B20(0);
        a->motion.aux = 0x400;
        break;
    case 0x21:
        if (a->motion.mode == 0x2F && func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007A590();
        }
        func_80076338((Obj800732FC *)a, 0x2F, 1, 0x400, (Sub8004DE88 *)a->unkCC, func_800797D0);
        break;
    case 0x22:
        if (a->motion.mode != 0x2D && a->motion.mode != 0x2E) {
            *(SVECTOR *)a->unkCC = D_80039C78;
        }
        func_80075EF0(a, PLAYER->unk1A, 1, a->unkCC, func_800789D8);
        break;
    case 0x23:
        if (a->motion.val < 0) {
            if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
                a->unk36 &= ~0x10;
            }
            func_80075EF0(a, PLAYER->unk1A, -1, a->unkCC, func_800789D8);
        } else {
            func_80075EF0(a, PLAYER->unk1A, 1, a->unkCC, func_800789D8);
            a->motion.val = -1;
            a->motion.unk6 = a->width;
            a->motion.unk8 = a->height;
        }
        break;
    case 0x80:
        func_8007668C(a, a->motion.mode, 1, 0x400, a->unkCC, -1, func_8007A3C8);
        break;
    case 0x81:
        func_80076638((Obj800732FC *)a, a->motion.mode, 0x400, (Sub8004DE88 *)a->unkCC, -1, func_8007A09C);
        break;
    }
    if (!(a->unk36 & 0x10)) {
        a->unk3C = mode;
    }
}

/* The player actor's message handler with its boost (a sibling of func_80080FE4): on message 0 it
   picks the next motion from the direction buttons. Boosting (0xB0) it counts unk12 down while the
   button is held (0x30-0x37 reset it to 5; at 0 it coasts, 0x38), and up from -6 once let go; pressed
   again, it takes off (0x40). In the air (0xC0) it picks 0x41-0x4B; on foot 1-0xA, or takes off. */
s32 func_8007F414(Actor *a, s32 msg, ...) {
    if (msg == 0) {
        if (!(PLAYER->unk8 & PLAYER->unk29A)) {
            PLAYER->unk20 &= ~2;
        }
        if (a->motion.mode != 0x16) {
            if (a->unk3D == 0xB0) {
                if (PLAYER->unk12 >= 0) {
                    if ((PLAYER->unk8 & PLAYER->unk29A) && !(PLAYER->unk20 & 1)) {
#ifdef AC_NATIVE
                        {
                            static const u8 k_slide_mode[8] = { 0x30, 0x31, 0x33, 0x36, 0x35, 0x37, 0x34, 0x32 };
                            s32 fwd = 0, left = 0, mag;
                            mag = fdat203_move_vector(&fwd, &left, NULL);
                            if (mag > 0) {
                                int oct = Ac1_MoveOctant(fwd, left);
                                if (oct >= 0) {
                                    a->mode = k_slide_mode[oct];
                                    PLAYER->unk12 = 5;
                                    return 0;
                                }
                            }
                        }
#endif
                        if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A0)) == (PLAYER->unk290 | PLAYER->unk2A0)) {
                            a->mode = 0x31;
                        set:
                            PLAYER->unk12 = 5;
                            return 0;
                        }
                        if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A4)) == (PLAYER->unk290 | PLAYER->unk2A4)) {
                            a->mode = 0x32;
                            goto set;
                        }
                        if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A0)) == (PLAYER->unk292 | PLAYER->unk2A0)) {
                            a->mode = 0x36;
                            goto set;
                        }
                        if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A4)) == (PLAYER->unk292 | PLAYER->unk2A4)) {
                            a->mode = 0x37;
                            goto set;
                        }
                        if (PLAYER->unk8 & PLAYER->unk290) {
                            a->mode = 0x30;
                            goto set;
                        }
                        if (PLAYER->unk8 & PLAYER->unk292) {
                            a->mode = 0x35;
                            goto set;
                        }
                        if (PLAYER->unk8 & PLAYER->unk2A0) {
                            a->mode = 0x33;
                            goto set;
                        }
                        if (PLAYER->unk8 & PLAYER->unk2A4) {
                            a->mode = 0x34;
                            goto set;
                        }
                        if (PLAYER->unk12 == 0) {
                            PLAYER->unk20 |= 2;
                            a->mode = 0x38;
                            return 0;
                        }
                        PLAYER->unk12--;
                    } else {
                        PLAYER->unk12 = -6;
                    }
                } else if ((PLAYER->unk8 & PLAYER->unk29A) && !(PLAYER->unk20 & 1)) {
                    a->unkCC[1] = -PLAYER->unk20A / 4;
                    a->mode = 0x40;
                    PLAYER->unk12 = 0;
                    return 0;
                } else if (PLAYER->unk12 == -1) {
                    a->mode = 0x38;
                } else {
                    PLAYER->unk12++;
                }
            } else if (a->unk3D == 0xC0) {
#ifdef AC_NATIVE
                {
                    static const u8 k_boost_mode[8] = { 0x41, 0x42, 0x47, 0x45, 0x44, 0x46, 0x48, 0x43 };
                    s32 fwd = 0, left = 0, mag;
                    mag = fdat203_move_vector(&fwd, &left, NULL);
                    if (mag > 0) {
                        int oct = Ac1_MoveOctant(fwd, left);
                        if (oct >= 0) {
                            a->mode = k_boost_mode[oct];
                            return 0;
                        }
                    }
                }
#endif
                if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A0)) == (PLAYER->unk290 | PLAYER->unk2A0)) {
                    a->mode = 0x42;
                } else if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A4)) == (PLAYER->unk290 | PLAYER->unk2A4)) {
                    a->mode = 0x43;
                } else if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A0)) == (PLAYER->unk292 | PLAYER->unk2A0)) {
                    a->mode = 0x45;
                } else if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A4)) == (PLAYER->unk292 | PLAYER->unk2A4)) {
                    a->mode = 0x46;
                } else if (PLAYER->unk8 & PLAYER->unk290) {
                    a->mode = 0x41;
                } else if (PLAYER->unk8 & PLAYER->unk292) {
                    a->mode = 0x44;
                } else if (PLAYER->unk8 & PLAYER->unk2A0) {
                    a->mode = 0x47;
                } else if (PLAYER->unk8 & PLAYER->unk2A4) {
                    a->mode = 0x48;
                } else if (PLAYER->unk8 & PLAYER->unk294) {
                    a->mode = 0x49;
                } else if (PLAYER->unk8 & PLAYER->unk296) {
                    a->mode = 0x4A;
                } else if (PLAYER->unk8 & PLAYER->unk29A) {
                fire:
                    a->mode = 0x40;
                } else {
                    a->mode = 0x4B;
                }
            } else {
#ifdef AC_NATIVE
                {
                    static const u8 k_walk_mode[8] = { 1, 2, 4, 7, 6, 8, 5, 3 };
                    s32 fwd = 0, left = 0, mag;
                    mag = fdat203_move_vector(&fwd, &left, NULL);
                    if (mag > 0) {
                        int oct = Ac1_MoveOctant(fwd, left);
                        if (oct >= 0) {
                            a->mode = k_walk_mode[oct];
                            return 0;
                        }
                    }
                }
#endif
                if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A0)) == (PLAYER->unk290 | PLAYER->unk2A0)) {
                    a->mode = 2;
                } else if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A4)) == (PLAYER->unk290 | PLAYER->unk2A4)) {
                    a->mode = 3;
                } else if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A0)) == (PLAYER->unk292 | PLAYER->unk2A0)) {
                    a->mode = 7;
                } else if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A4)) == (PLAYER->unk292 | PLAYER->unk2A4)) {
                    a->mode = 8;
                } else if (PLAYER->unk8 & PLAYER->unk290) {
                    a->mode = 1;
                } else if (PLAYER->unk8 & PLAYER->unk292) {
                    a->mode = 6;
                } else if (PLAYER->unk8 & PLAYER->unk2A0) {
                    a->mode = 4;
                } else if (PLAYER->unk8 & PLAYER->unk2A4) {
                    a->mode = 5;
                } else if (PLAYER->unk8 & PLAYER->unk294) {
                    a->mode = 9;
                } else if (PLAYER->unk8 & PLAYER->unk296) {
                    a->mode = 0xA;
                } else if (a->unk3C != 0x60 && !(PLAYER->unk20 & 2) && (PLAYER->unk8 & PLAYER->unk29A)) {
                    goto fire;
                } else {
                    PLAYER->unk12 = 0;
                    a->mode = 0;
                    return 0;
                }
            }
        }
    }
    return 0;
}

void func_8007F938(Actor *a) {
    func_8007CB90(a);
}

void func_8007F958(Obj800732FC *arg0) {
    arg0->unk50 = func_8007DB6C;
    arg0->unk54 = func_8007F414;
    arg0->unk5C = func_8007C740;
    arg0->unk58 = func_8007F938;
    if (arg0->unk54 != NULL) {
        ((void (*)(Obj800732FC *, s32))arg0->unk54)(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* The player actor walking: turned by its rates, it accelerates along its heading plus the angle of
   its direction (unk3C, 1-8; 0x210, up to the speed 0x212) or slows without one (func_800143B8); its
   unk10E eases with the speed, and while moving, with side 1's nearest target within its height, it
   fires a thrust effect from a pair of parts. Retail's cases share one call and tail (the goto). */
void func_8007F9D8(Actor *a) {
    SVECTOR v;
    s32 d;
    u8 *t;

    func_80078258((Obj800732FC *)a, D_80039D18->unk214, D_80039D18->unk216);
    switch (a->unk3C) {
    case 1:
#ifdef AC_NATIVE
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = fdat203_move_vector(&fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (PLAYER->unk210 * mag) / 4096;
                s32 target_max = (PLAYER->unk212 * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - PLAYER->unk210;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                    d = cap;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 1:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * PLAYER->unk210) >> 12;
            a->unkCC[2] += (v.vz * PLAYER->unk210) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (PLAYER->unk212 < d) {
                a->unkCC[0] = (a->unkCC[0] * PLAYER->unk212) / d;
                a->unkCC[2] = (a->unkCC[2] * PLAYER->unk212) / d;
            }
            break;
        case 2: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 3: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 6: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 7: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 8: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 4: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 5: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * PLAYER->unk210) >> 12;
        a->unkCC[2] += (v.vz * PLAYER->unk210) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (PLAYER->unk212 < d) {
            a->unkCC[0] = (a->unkCC[0] * PLAYER->unk212) / d;
            a->unkCC[2] = (a->unkCC[2] * PLAYER->unk212) / d;
        }
        break;
    case 2:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 3:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 6:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 7:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 8:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 4:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 5:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    default:
        d = func_800143B8((Sub8004DE88 *)a->unkCC, PLAYER->unk210, PLAYER->unk212, (Sub8004DE88 *)a->unkCC);
        break;
    }
    a->unk10E = func_80013390(a->unk10E, d, 0x200);
    if (d != 0 && a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height && PLAYER->nparts != 0) {
        t = PLAYER->parts[D_8019D83C % PLAYER->nparts];
        func_80076FA0(a, t[0], t[1], 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, (u8 *)(D_8019D838 + 0x1F00));
    }
    if (func_8004F29C((Obj8004EE14 *)&a->motion, (Sub8004F1D4 *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

void func_8007FCCC(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4) {
    SVECTOR v;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_800752C8(arg0, 0xB0, (s32)func_8007F9D8);
    if (arg1 != -1) {
        func_8004EBA8(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    v.vx = arg4->unk0 >> 6;
    v.vz = arg4->unk4 >> 6;
    v.vy = SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E288(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    p.vx = ((Actor *)arg0)->unk8.vx + w.vx;
    p.vy = ((Actor *)arg0)->unk8.vy + w.vy;
    p.vz = ((Actor *)arg0)->unk8.vz + w.vz;
    if (func_8007352C((Actor *)arg0, &p, &v, 0) != NULL) {
        if (v.vy <= 0) {
            w.vy = 0;
        }
        v = w;
    }
    if (func_800736CC(arg0, &arg0->unk8, (Sub8004F1D4 *)&u, (Sub8004F1D4 *)&w) != 0) {
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        arg4->unk2 = (w.vy << 6) / r;
    }
    func_8004E214(&((Actor *)arg0)->motion, r, &w);
}

s32 func_8007FF5C(Obj800732FC *arg0) {
    switch (arg0->unk64.unk0) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 9:
    case 12:
    case 15:
    case 17:
    case 19:
        if (arg0->unkCC.unk0 != 0 || arg0->unkCC.unk4 != 0) {
            func_8007FCCC(arg0, 0, 0, 0x100, &arg0->unkCC);
            return 0;
        }
        break;
    case 21:
        func_8004EBA8(&arg0->unk64, 0, 1, 0x200);
#ifdef AC_NATIVE
        arg0->unk64.unk2 = (arg0 == (Obj800732FC *)D_80039D18->unk394 && fdat203_has_analog_turn()) ? 1 : 4;
#else
        arg0->unk64.unk2 = 4;
#endif
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 = 0;
        return 1;
    }
    return 1;
}

/* The player actor's motion selector (its unk50): mode is the next motion its handler picked, or, while
   unk36 bit 4 holds one, its current unk3C. Off the ground with nothing under it, it falls (0x4B), and a
   walking motion turns into its airborne twin. Then each mode starts its motion: 1-8 the walk's
   directions, 9 and 0xA the turns, 0x20 and 0x21 the blade, 0x40-0x4B the air, 0x60 and 0x61 the landings,
   each from where the current motion allows (func_8007FF5C). */
void func_8008001C(Actor *a, s32 mode) {
    SVECTOR v;
    s32 k;

    if (a->unk36 & 0x10) {
        mode = a->unk3C;
    }
    if (a->motion.mode == 0x16) {
        if (func_8004ECEC((Sub8007618C_fdat202 *)&a->motion) != 0) {
            func_8004E0A4((Obj8004DE88 *)&a->motion, (Sub8004DE88 *)a->unkCC);
            a->unkCC[0] <<= 6;
            a->unkCC[1] <<= 6;
            a->unkCC[2] <<= 6;
            goto air;
        }
    } else if (a->unk3D != 0xC0 && mode != 0x60 && mode != 0x61) {
        if (a->mode != 0x40) {
            if (a->unk2C - a->unk8.vy >= 0x32) {
                v.vx = a->unk8.vx;
                v.vy = a->unk8.vy + 0x32;
                v.vz = a->unk8.vz;
                if (a->unk3D != 0xB0 || (a->unkCC[0] == 0 && a->unkCC[2] == 0)) {
                    D_8019D840 = 1;
                }
                k = func_80073CD0((Obj800732FC *)a, (uptr)&v);
                D_8019D840 = 0;
                if (k != 0) {
                    goto modes;
                }
                mode = 0x4B;
                a->unkCC[1] = 0x100;
                a->unkCC[2] = 0;
                a->unkCC[0] = 0;
                a->unk3C = 0x4B;
                a->mode = 0x4B;
                a->unk36 &= ~0x10;
            } else {
                goto modes;
            }
        }
        a->unk148 = 0;
        a->unk15C = 0;
        PLAYER->unk20 &= ~2;
        switch (a->motion.mode) {
        case 0:
            break;
        case 2:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x1A);
            return;
        case 4:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x20);
            return;
        case 6:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x21);
            return;
        case 0xF:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x1B);
            return;
        case 0x11:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x22);
            return;
        case 0x13:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x23);
            return;
        case 9:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x1C);
            return;
        case 0xC:
            a->unkCC[1] = 0;
            func_8007A448((Obj800732FC *)a, 0x1D);
            return;
        case 0x15:
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk3D == 2) {
                func_80076338((Obj800732FC *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
                k = 0x49;
            } else {
                func_80076338((Obj800732FC *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
                k = 0x4A;
            }
            a->unk3C = k;
            a->mode = k;
            return;
        }
    }
modes:
    switch (mode) {
    case 1:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 2:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 3:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 6:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 7:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 8:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 4:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 5:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_8007FF5C((Obj800732FC *)a) != 0) {
                func_8007FCCC((Obj800732FC *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 0:
        switch (a->motion.mode) {
        default:
            if (func_8007FF5C((Obj800732FC *)a) == 0) {
                break;
            }
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_8007FCCC((Obj800732FC *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        }
        break;
    case 9:
#ifdef AC_NATIVE
        if (a->unk3D == 3 && a->motion.mode == 0x15 && fdat203_has_analog_turn()) {
            func_800752C8((Obj8007618C_fdat202 *)a, 2, (s32)func_8007888C);
            a->unkCC[1] = (s16)PLAYER->unk214;
            a->unkCC[2] = (s16)PLAYER->unk216;
            a->motion.val = 1;
            a->motion.unk2 = 1;
            break;
        }
#endif
        if (a->unk3D != 3) {
            if (a->motion.mode == 0x15) {
                func_800752C8((Obj8007618C_fdat202 *)a, 2, (s32)func_8007888C);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007FF5C((Obj800732FC *)a) == 0) {
                break;
            }
        }
        func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 2, PLAYER->unk214, PLAYER->unk216, (s32)func_8007888C);
        break;
    case 0xA:
#ifdef AC_NATIVE
        if (a->unk3D == 2 && a->motion.mode == 0x15 && fdat203_has_analog_turn()) {
            func_800752C8((Obj8007618C_fdat202 *)a, 3, (s32)func_800789A4);
            a->unkCC[1] = (s16)-PLAYER->unk214;
            a->unkCC[2] = (s16)-PLAYER->unk216;
            a->motion.val = 1;
            a->motion.unk2 = 1;
            break;
        }
#endif
        if (a->unk3D != 2) {
            if (a->motion.mode == 0x15) {
                func_800752C8((Obj8007618C_fdat202 *)a, 3, (s32)func_800789A4);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007FF5C((Obj800732FC *)a) == 0) {
                break;
            }
        }
        func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 3, -PLAYER->unk214, -PLAYER->unk216, (s32)func_800789A4);
        break;
    case 0x40:
        if (a->unk3D != 0xC0) {
            if (PLAYER->unk27A == 1) {
                a->unkCC[1] = 0;
            } else {
                if (func_8007FF5C((Obj800732FC *)a) == 0) {
                    break;
                }
                if (a->motion.mode == 0x38) {
                    func_80075804((Obj800732FC *)a, 0x16, 1, 0xFF, (s32)((u8 *)PLAYER->unk4C + 0xC), (s32)func_8007843C);
                    a->motion.aux = 0x400;
                } else {
                    func_80075804((Obj800732FC *)a, 0x16, 1, 0xFF, (s32)((u8 *)PLAYER->unk4C + 0xC), (s32)func_8007843C);
                }
                break;
            }
        }
    air:
        func_80076338((Obj800732FC *)a, 0x19, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x41:
        func_80076338((Obj800732FC *)a, 0x1A, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x42:
        func_80076338((Obj800732FC *)a, 0x20, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x43:
        func_80076338((Obj800732FC *)a, 0x21, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x44:
        func_80076338((Obj800732FC *)a, 0x1B, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x45:
        func_80076338((Obj800732FC *)a, 0x22, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x46:
        func_80076338((Obj800732FC *)a, 0x23, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x47:
        func_80076338((Obj800732FC *)a, 0x1C, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x48:
        func_80076338((Obj800732FC *)a, 0x1D, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x49:
        func_80076338((Obj800732FC *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x4A:
        func_80076338((Obj800732FC *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x4B:
        func_80076338((Obj800732FC *)a, 0x18, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007A09C);
        break;
    case 0x60:
        func_80078B0C((Obj800732FC *)a);
        if (a->motion.mode != 0x17) {
            a->unk15C = 0;
            a->unk148 = 0;
            func_8004D04C(0xE, (Sub8004F1D4 *)&a->unk8, 0x3C, 0);
        }
        switch (a->motion.mode) {
        case 0x18:
        case 0x19:
            func_8007FCCC((Obj800732FC *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 0;
            a->unk36 &= ~0x10;
            break;
        case 0x1A:
            func_8007FCCC((Obj800732FC *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 1;
            a->unk36 &= ~0x10;
            break;
        case 0x20:
            func_8007FCCC((Obj800732FC *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 2;
            a->unk36 &= ~0x10;
            break;
        case 0x21:
            func_8007FCCC((Obj800732FC *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 3;
            a->unk36 &= ~0x10;
            break;
        case 0x1B:
            func_8007FCCC((Obj800732FC *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 6;
            a->unk36 &= ~0x10;
            break;
        case 0x22:
            func_8007FCCC((Obj800732FC *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 7;
            a->unk36 &= ~0x10;
            break;
        case 0x23:
            func_8007FCCC((Obj800732FC *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 8;
            a->unk36 &= ~0x10;
            break;
        case 0x1C:
            func_8007FCCC((Obj800732FC *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 4;
            a->unk36 &= ~0x10;
            break;
        case 0x1D:
            func_8007FCCC((Obj800732FC *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 5;
            a->unk36 &= ~0x10;
            break;
        case 0x1E:
            func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 2, PLAYER->unk214, PLAYER->unk216, (s32)func_8007888C);
            mode = 9;
            a->unk36 &= ~0x10;
            break;
        case 0x1F:
            func_800753D8((Obj8007618C_fdat202 *)a, 0x15, 1, 3, -PLAYER->unk214, -PLAYER->unk216, (s32)func_800789A4);
            mode = 0xA;
            a->unk36 &= ~0x10;
            break;
        default:
            if (a->motion.mode == 0x17) {
                if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
                    a->unk36 &= ~0x10;
                    func_8007FCCC((Obj800732FC *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
                    a->motion.aux = 0x200;
                } else {
                    func_80075368((Obj800732FC *)a, 0x17, 1, (s32)func_800783C0);
                    a->motion.aux = 0x200;
                }
            } else {
                func_80075368((Obj800732FC *)a, 0x17, 1, (s32)func_800783C0);
                *(SVECTOR *)a->unkCC = D_80039C78;
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0x61:
        func_80078B0C((Obj800732FC *)a);
        if (a->motion.mode == 0x24) {
            if (func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
                mode = 0;
                a->unk36 &= ~0x10;
                func_8007FCCC((Obj800732FC *)a, 0, 0, 0x200, (Sub8004DE88 *)a->unkCC);
            } else {
                func_80075368((Obj800732FC *)a, 0x24, 1, (s32)func_800783C0);
                a->motion.aux = 0x200;
            }
        } else {
            a->unk15C = 0;
            a->unk148 = 0;
            func_80075368((Obj800732FC *)a, 0x24, 1, (s32)func_800783C0);
            a->motion.aux = 0x200;
            func_8004EC58((Obj8004EE14 *)&a->motion, 1, (s32)((u8 *)PLAYER->unk4C + 8));
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
                func_800771CC((Obj800771CC *)a, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        }
        break;
    case 0x20:
        if (a->motion.mode == 0x38 && func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007A590();
        }
        func_80075460((Obj800732FC *)a, 0x38, 1, 0, 0, 0, (s32)func_80079144);
        a->motion.aux = 0x400;
        break;
    case 0x21:
        if (a->motion.mode == 0x2F && func_8004EE14((Obj8004EE14 *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007A590();
        }
        func_80076338((Obj800732FC *)a, 0x2F, 1, 0x400, (Sub8004DE88 *)a->unkCC, func_800797D0);
        break;
    case 0x80:
        func_8007668C(a, a->motion.mode, 1, 0x400, a->unkCC, -1, func_8007A3C8);
        break;
    case 0x81:
        func_80076638((Obj800732FC *)a, a->motion.mode, 0x400, (Sub8004DE88 *)a->unkCC, -1, func_8007A09C);
        break;
    }
    if (!(a->unk36 & 0x10)) {
        a->unk3C = mode;
    }
}

/* The player actor's message handler (its unk54): on message 0 it picks its next motion from the
   direction buttons, alone or in pairs, in the 0x40 range when unk3D is 0xC0; else motion 0x40 goes
   first, unless it is held over. Each case has its own return: retail's store and return tail
   are cross-jumped from them. */
s32 func_80080FE4(Actor *a, s32 msg, ...) {
    if (msg == 4 && PLAYER->unk27A == 1) {
        a->unk3C = 0x60;
    }
    if (msg != 0) {
        return 0;
    }
    if (!(PLAYER->unk8 & PLAYER->unk29A)) {
        PLAYER->unk20 &= ~2;
    }
    if (a->motion.mode == 0x16) {
        return 0;
    }
    if (a->unk3D == 0xC0) {
#ifdef AC_NATIVE
        {
            static const u8 k_boost_mode[8] = { 0x41, 0x42, 0x47, 0x45, 0x44, 0x46, 0x48, 0x43 };
            s32 fwd = 0, left = 0, mag;
            mag = fdat203_move_vector(&fwd, &left, NULL);
            if (mag > 0) {
                int oct = Ac1_MoveOctant(fwd, left);
                if (oct >= 0) {
                    a->mode = k_boost_mode[oct];
                    return 0;
                }
            }
        }
#endif
        if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A0)) == (PLAYER->unk290 | PLAYER->unk2A0)) {
            a->mode = 0x42;
            return 0;
        }
        if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A4)) == (PLAYER->unk290 | PLAYER->unk2A4)) {
            a->mode = 0x43;
            return 0;
        }
        if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A0)) == (PLAYER->unk292 | PLAYER->unk2A0)) {
            a->mode = 0x45;
            return 0;
        }
        if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A4)) == (PLAYER->unk292 | PLAYER->unk2A4)) {
            a->mode = 0x46;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk290) {
            a->mode = 0x41;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk292) {
            a->mode = 0x44;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk2A0) {
            a->mode = 0x47;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk2A4) {
            a->mode = 0x48;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk294) {
            a->mode = 0x49;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk296) {
            a->mode = 0x4A;
            return 0;
        }
        if (PLAYER->unk8 & PLAYER->unk29A) {
            a->mode = 0x40;
            return 0;
        }
        a->mode = 0x4B;
        return 0;
    }
    if (a->unk3C != 0x60 && !(PLAYER->unk20 & 2) && (!(PLAYER->unk20 & 1) || PLAYER->unk27A != 1)
        && (PLAYER->unk8 & PLAYER->unk29A)) {
        a->mode = 0x40;
        return 0;
    }
#ifdef AC_NATIVE
    {
        static const u8 k_walk_mode[8] = { 1, 2, 4, 7, 6, 8, 5, 3 };
        s32 fwd = 0, left = 0, mag;
        mag = fdat203_move_vector(&fwd, &left, NULL);
        if (mag > 0) {
            int oct = Ac1_MoveOctant(fwd, left);
            if (oct >= 0) {
                a->mode = k_walk_mode[oct];
                return 0;
            }
        }
    }
#endif
    if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A0)) == (PLAYER->unk290 | PLAYER->unk2A0)) {
        a->mode = 2;
        return 0;
    }
    if ((PLAYER->unk8 & (PLAYER->unk290 | PLAYER->unk2A4)) == (PLAYER->unk290 | PLAYER->unk2A4)) {
        a->mode = 3;
        return 0;
    }
    if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A0)) == (PLAYER->unk292 | PLAYER->unk2A0)) {
        a->mode = 7;
        return 0;
    }
    if ((PLAYER->unk8 & (PLAYER->unk292 | PLAYER->unk2A4)) == (PLAYER->unk292 | PLAYER->unk2A4)) {
        a->mode = 8;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk290) {
        a->mode = 1;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk292) {
        a->mode = 6;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk2A0) {
        a->mode = 4;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk2A4) {
        a->mode = 5;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk294) {
        a->mode = 9;
        return 0;
    }
    if (PLAYER->unk8 & PLAYER->unk296) {
        a->mode = 0xA;
        return 0;
    }
    PLAYER->unk12 = 0;
    a->mode = 0;
    return 0;
}

s32 func_800812B0(Actor *a, SVECTOR *off) {
    SVECTOR d;
    SVECTOR seg[2];
    Target *r;

    func_800138F0(off, &d, a->unk10.vy);
    seg[0].vx = seg[1].vx = a->unk8.vx + d.vx;
    seg[0].vz = seg[1].vz = a->unk8.vz + d.vz;
    seg[0].vy = a->unk8.vy - (a->height >> 1);
    seg[1].vy = a->unk8.vy + 200;
    r = (Target *)func_80071148((uptr)seg, a->side);
    if (r != NULL) {
        return r->d.vy;
    }
    return 0x7FFF;
}

/* The player's ground lean, each frame on foot: after its engine note (pitched by unk10E, which
   decays) it finds the ground under four points around its feet (D_8008A958 ...), drops the highest,
   and eases the leaning part's rotation to the normal of the other three (limited to 0x78 of rise). */
void func_80081358(Actor *a) {
    SVECTOR n;
    SVECTOR p[3];
    AnimPart *part;
    s32 max;
    s32 i;
    s32 min;
    s16 m;

    func_8007CB90(a);
    func_8004CE38(((u8 *)PLAYER->unk4C)[1], D_8019D838 + 0x1300, (Sub8004F1D4 *)&a->unk8, (a->unk10E >> 7) + 0x32,
                  0x1F40, 0x2710, a->unk10E >> 7);
    a->unk10E -= 0x100;
    if (a->unk10E < 0) {
        a->unk10E = 0;
    }
    if (a->model != NULL) {
        part = &((ModelInst *)a->model)->parts[PLAYER->unk2AE];
        D_8008A958.vy = func_800812B0(a, &D_8008A958);
        D_8008A960.vy = func_800812B0(a, &D_8008A960);
        D_8008A968.vy = func_800812B0(a, &D_8008A968);
        D_8008A970.vy = func_800812B0(a, &D_8008A970);
        if (D_8008A958.vy > D_8008A960.vy) {
            max = D_8008A958.vy;
            i = 0;
        } else {
            max = D_8008A960.vy;
            i = 1;
        }
        if (max < D_8008A968.vy) {
            max = D_8008A968.vy;
            i = 2;
        }
        if (max < D_8008A970.vy) {
            i = 3;
        }
        if (max == 0x7FFF) {
            n.vx = n.vz = 0;
            n.vy = a->unk108.y;
        } else {
            switch (i) {
            case 0:
                p[0] = D_8008A960;
                p[1] = D_8008A968;
                p[2] = D_8008A970;
                break;
            case 1:
                p[0] = D_8008A958;
                p[1] = D_8008A968;
                p[2] = D_8008A970;
                break;
            case 2:
                p[0] = D_8008A958;
                p[1] = D_8008A970;
                p[2] = D_8008A960;
                break;
            case 3:
                p[0] = D_8008A958;
                p[1] = D_8008A968;
                p[2] = D_8008A960;
                break;
            }
            if (p[0].vy < p[1].vy) {
                min = p[0].vy;
            } else {
                min = p[1].vy;
            }
            if (p[2].vy < min) {
                min = p[2].vy;
            }
            p[0].vy -= min;
            if (p[0].vy > 0x78) {
                p[0].vy = 0x78;
            }
            p[1].vy -= min;
            if (p[1].vy > 0x78) {
                p[1].vy = 0x78;
            }
            p[2].vy -= min;
            if (p[2].vy > 0x78) {
                p[2].vy = 0x78;
            }
            func_8001467C(&p[0], &p[1], &p[2], &n);
            n.vy = -n.vy;
            m = abs(n.vx) + abs(n.vz);
            if (n.vy < m) {
                n.vy = m;
            }
        }
        a->unk108.x = func_80013390(a->unk108.x, n.vx, 0x20);
        a->unk108.y = func_80013390(a->unk108.y, n.vy, 0x20);
        a->unk108.z = func_80013390(a->unk108.z, n.vz, 0x20);
        func_80013CC0(&a->unk108, part->m);
        part->flags = 0x3A;
    }
}

void func_8008182C(Obj800732FC *arg0) {
    arg0->unk50 = func_8008001C;
    arg0->unk54 = func_80080FE4;
    arg0->unk5C = func_8007C740;
    arg0->unk58 = func_80081358;
    arg0->unk108 = arg0->unk10C = 0;
    arg0->unk10A = 0x1F4;
    arg0->unk10E = 0;
    if (arg0->unk54 != NULL) {
        ((void (*)(Obj800732FC *, s32))arg0->unk54)(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_800818C0(void) {
    *(u8 *)((u8 *)&D_80194738 + 0) = 0xFF;
    *(s16 *)((u8 *)&D_80194738 + 8) = 0;
    *(s32 *)((u8 *)&D_80194738 + 0x18) = 0;
    *(SVECTOR *)((u8 *)&D_80194738 + 0x2C) = D_80039C78;
}

void func_80081914(u16 arg0, u16 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 *arg7) {
    D_80194742 = arg0;
    D_80194744 = arg1;
    D_80194748 = arg2;
    D_8019474C = arg3;
    D_80194746 = arg4;
    D_80194739 = arg5;
    D_8019473A = arg6;
    D_8019473C = arg7;
}

/* Eases the camera's look offset: toward three quarters of the marker's angles when the launcher is on and
   tracking, half when the marker is in view, otherwise toward rest. */
void func_8008196C(void) {
    Marker *m;
    SVECTOR v;

    m = PLAYER->unk80;
    if ((*(u32 *)PLAYER->unk254 & 0x20000) && PLAYER->unk24 != NULL) {
        if (m != NULL && m->target != NULL) {
            v.vx = m->rel.vx - (m->rel.vx >> 2);
            v.vy = m->rel.vy - (m->rel.vy >> 2);
            ((Vec2s *)&D_80194764)->x = func_800132CC(((Vec2s *)&D_80194764)->x, v.vx, 0x40);
            ((Vec2s *)&D_80194764)->y = func_800132CC(((Vec2s *)&D_80194764)->y, v.vy, 0x40);
            return;
        }
        v = D_80039C78;
    } else if (m != NULL && m->target != NULL && (m->pos.pad & 2)) {
        v.vx = m->rel.vx >> 1;
        v.vy = m->rel.vy >> 1;
    } else {
        v = D_80039C78;
    }
    ((Vec2s *)&D_80194764)->x = func_800132CC(((Vec2s *)&D_80194764)->x, v.vx, 0x14);
    ((Vec2s *)&D_80194764)->y = func_800132CC(((Vec2s *)&D_80194764)->y, v.vy, 0x14);
}

/* FDAT_202's func_80082E7C (the camera's ray) for this unit's camera globals; its height offset is
   read signed (upstream's header has it u16). */
void func_80081AE0(SVECTOR *pos, SVECTOR *rot, s32 *seg, SVECTOR *dir) {
    SVECTOR v;
    SVECTOR r;

    *(s32 *)((u8 *)seg + 0) = pos->vx;
    *(s32 *)((u8 *)seg + 4) = pos->vy;
    *(s32 *)((u8 *)seg + 8) = pos->vz;
    if (!(D_8019B48C & 0x2000)) {
        func_8008196C();
    }
    r.vx = rot->vx + D_80194764;
    r.vy = rot->vy + D_80194766 - 0x800;
    if (r.vx >= 0x800) {
        r.vx -= 0x1000;
    }
    if (r.vx > 0x320) {
        r.vx = 0x320;
    }
    if (r.vx < -0x320) {
        r.vx = -0x320;
    }
    func_80014774(&r, &v);
    v.vx = (v.vx * (u16)D_80194742) >> 12;
    v.vy = (v.vy * (u16)D_80194742) >> 12;
    v.vz = (v.vz * (u16)D_80194742) >> 12;
    *(s32 *)((u8 *)seg + 0xC) = seg[0] + (v.vx >> 1);
    *(s32 *)((u8 *)seg + 0x14) = seg[2] + (v.vz >> 1);
    *(s32 *)((u8 *)seg + 0x10) = seg[1] + (v.vy >> 1) - (s16)D_80194744;
    *dir = v;
}

/* The chase camera, each frame. In the cockpit (the player's bit 16) it sits at the head's joint looking along the view.
   Otherwise it casts from behind the actor, walks its box out of walls, and eases toward that from where it was, unless
   it has just changed mode (D_80194738) or is held (bit 0 of D_80194740). The result goes to out and is kept. */
void func_80081C9C(s16 *out) {
    SVECTOR a;
    SVECTOR v;
    SVECTOR b;
    SVECTOR ang;
    s32 seg[6];
    SVECTOR box[2];
    SVECTOR hit;
    SVECTOR r;
    s32 n;

    a.vx = ((Actor *)D_80039D18->unk394)->unk8.vx;
    a.vz = ((Actor *)D_80039D18->unk394)->unk8.vz;
    a.vy = ((Actor *)D_80039D18->unk394)->unk8.vy - ((Actor *)D_80039D18->unk394)->motion.unk8
           + ((u16)((Actor *)D_80039D18->unk394)->motion.unk8 >> 3);
    func_800557B4(((Actor *)D_80039D18->unk394)->model);
    if (*(s32 *)PLAYER->unk254 & 0x10000) {
        func_8005581C((Obj80055E20 *)((Actor *)D_80039D18->unk394)->model, (u8 *)D_8019473C);
        func_800732FC(D_80039D18->unk394, (uptr)&b, D_80194739, D_8019473A, 1, 0);
        func_8008196C();
        r.vx = PLAYER->unk220 + D_80194764;
        r.vy = ((Actor *)D_80039D18->unk394)->unk10.vy + D_80194766 - 0x800;
        if (r.vx >= 0x800) {
            r.vx -= 0x1000;
        }
        if (r.vx > 0x190) {
            r.vx = 0x190;
        }
        if (r.vx < -0x190) {
            r.vx = -0x190;
        }
        func_80014774(&r, &v);
        D_80194738 = 1;
        v.vx = b.vx - (v.vx >> 4);
        v.vy = b.vy - (v.vy >> 4);
        v.vz = b.vz - (v.vz >> 4);
    } else {
        ang.vx = PLAYER->unk220;
        ang.vy = ((Actor *)D_80039D18->unk394)->unk10.vy;
        func_80081AE0(&a, &ang, seg, &v);
        if (func_8006F95C(seg, (Sub8004F1D4 *)&hit, 7) != NULL) {
            seg[3] = hit.vx;
            seg[4] = hit.vy;
            seg[5] = hit.vz;
        }
        n = 6;
        v.vx = a.vx - (v.vx >> 3);
        v.vy = a.vy - (v.vy >> 3);
        v.vz = a.vz - (v.vz >> 3);
        do {
            box[0].vx = seg[3] - 0x3C;
            box[0].vy = seg[4] - 0x64;
            box[0].vz = seg[5] - 0x3C;
            box[1].vx = seg[3] + 0x3C;
            box[1].vy = seg[4] + 0x64;
            box[1].vz = seg[5] + 0x3C;
            if (func_800702B4((uptr)box, 0, &hit, 0, 7) == NULL) {
                break;
            }
            n--;
            seg[3] += hit.vx >> 2;
            seg[4] += hit.vy >> 2;
            seg[5] += hit.vz >> 2;
        } while (n != 0);
        b.vx = seg[3];
        b.vy = seg[4];
        b.vz = seg[5];
        if (D_80194740 & 1) {
            b.vx = D_80194754;
            b.vy = D_80194756;
            b.vz = D_80194758;
            if (D_80194738 == 0) {
                goto ease;
            }
        clear:
            D_80194738 = 0;
            goto walk;
        }
        if (D_80194738 != 0) {
            goto clear;
        }
        b.vx = D_80194754 + ((b.vx - D_80194754) >> D_80194746);
        b.vy = D_80194756 + ((b.vy - D_80194756) >> D_80194746);
        b.vz = D_80194758 + ((b.vz - D_80194758) >> D_80194746);
    ease:
        v.vx = D_8019475C + ((v.vx - D_8019475C) >> 1);
        v.vy = D_8019475E + ((v.vy - D_8019475E) >> 1);
        v.vz = D_80194760 + ((v.vz - D_80194760) >> 1);
    walk:
        n = 6;
        do {
            box[0].vx = b.vx - 0x3C;
            box[0].vy = b.vy - 0x3C;
            box[0].vz = b.vz - 0x3C;
            box[1].vx = b.vx + 0x3C;
            box[1].vy = b.vy + 0x3C;
            box[1].vz = b.vz + 0x3C;
            if (func_800702B4((uptr)box, 0, &hit, 0, 7) == NULL) {
                break;
            }
            n--;
            b.vx += hit.vx >> 2;
            b.vy += hit.vy >> 2;
            b.vz += hit.vz >> 2;
        } while (n != 0);
    }
    *(s16 *)((u8 *)out + 0) = D_80194754 = b.vx;
    *(s16 *)((u8 *)out + 2) = D_80194756 = b.vy;
    *(s16 *)((u8 *)out + 4) = D_80194758 = b.vz;
    *(s16 *)((u8 *)out + 8) = D_8019475C = v.vx;
    *(s16 *)((u8 *)out + 10) = D_8019475E = v.vy;
    *(s16 *)((u8 *)out + 12) = D_80194760 = v.vz;
    D_8019476C++;
}

void func_8008223C(void) {
    Elem8008223C *p;
    s32 i;

    p = D_801A60C4;
    D_8008AC3A = D_8008C3BC[D_8019B480];
    for (i = 0x100; i != 0; i--) {
        p->unk6 = -1;
        p++;
    }
}

/* Delivers a hit to whatever it landed on, by the address's range: a unit (a shot by the player's own unit at
   the other arms its alarm), a map object's handler, an area's handler. */
void func_80082284(uptr arg0, uptr arg1, u8 *arg2, s16 *arg3, Obj8006C9D4 *arg4) {
    void (* __ptr32 *v)();
    Obj800781F0 *p;

    if ((u8 *)arg1 >= (u8 *)D_8019B550 && (u8 *)arg1 <= (u8 *)D_8019B550 + 0x170) {
        p = D_80039D30;
        if (arg1 != (uptr)p->unk394 && (arg0 & 0x7FFFFFFF) == ((uptr)p->unk394 & 0x7FFFFFFF)) {
            *(s16 *)((u8 *)p + 0x24E) = 0x28;
        }
        func_8007408C((u8 *)arg1, (uptr)arg2, (uptr)arg3, (uptr)arg4);
    } else if ((u8 *)arg1 >= (u8 *)D_80194A70 && (u8 *)arg1 <= (u8 *)D_80194A70 + 0x67CC) {
        v = *(void (* __ptr32 * __ptr32 *)())((u8 *)arg1 + 0x14);
        if (v != NULL && v[1] != NULL) {
            v[1](arg1, arg2, arg3, arg4, *(u16 *)(arg2 + 2));
        }
    } else if ((u8 *)arg1 >= (u8 *)D_801C40F0 && (u8 *)arg1 <= (u8 *)((Area *)D_801C40F0 + (D_801DC0F4 - 1))) {
        v = *(void (* __ptr32 * __ptr32 *)())((u8 *)arg1 + 0x2C);
        if (v != NULL && v[1] != NULL) {
            v[1](arg1, 0x8000, 0, arg2, arg3, arg4);
        }
    }
}

/* A blast's damage at a shot's position: for each target the walk finds (func_8006CD98, leaving out
   the owner, radii arg1 / arg2), at most once per actor (bits of arg7, which is returned): sparks
   from the word at arg6 (func_800860A4), then a hit of arg4's damage scaled by 1 - distance / arg3
   (func_80082284) and func_80085500 with arg5 at its aim point. */
s32 func_800823E4(Obj8008422C *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, u8 *arg5, u8 *arg6, s32 arg7) {
    SVECTOR aim;
    SVECTOR d;
    Hit hit;
    s32 score;
    void *t;
    s32 bit;
    s32 k;
    u32 w;

    t = func_8006CD98((Actor *)((EffHead *)arg0)->unk8, (SVECTOR *)arg0, arg1, arg2, &score);
    hit.flags = arg4[0];
    while (t != NULL) {
        if ((Actor *)t >= (Actor *)D_8019B550 && (Actor *)t <= &((Actor *)D_8019B550)[1]) {
            bit = 1 << ((Actor *)t - (Actor *)D_8019B550);
            if (arg7 & bit) {
                goto next;
            }
            arg7 |= bit;
        }
        func_80073008(t, &aim);
        d.vx = aim.vx - ((EffHead *)arg0)->pos.vx;
        d.vy = aim.vy - ((EffHead *)arg0)->pos.vy;
        d.vz = aim.vz - ((EffHead *)arg0)->pos.vz;
        k = 0x1000 - (SquareRoot0(score) << 12) / arg3;
        hit.val = (*(u16 *)(arg4 + 2) * k) >> 12;
        hit.unk4 = (arg4[4] * k) >> 12;
        w = *(u32 *)arg6;
        func_800860A4((uptr)t, (Obj8006C9D4 *)&aim, w & 0x3FF, (w >> 10) & 0xFF, (w >> 18) & 0x1F, 1);
        func_80082284(((EffHead *)arg0)->unk8, (uptr)t, (u8 *)&hit, (s16 *)&d, (Obj8006C9D4 *)&aim);
        func_80085500(0, (Sub8004F1D4 *)&aim, (u32 *)arg5);
    next:
        t = func_8006CAC8(&score);
    }
    return arg7;
}

void func_800825D4(Obj800825D4 *arg0) {
    u8 tick;

    tick = arg0->unk21;
    if (tick % arg0->unk1E == 0) {
        func_80086444(arg0->unk8, arg0, &arg0->unk18, arg0->unk1F, tick == arg0->unk20);
    }
    arg0->unk21++;
}

void func_80082648(EObj8008399C *o, Vec3s *pos, s32 n, s32 kind, s32 every, s32 last) {
    o->unk6 = 1;
    o->pos = *pos;
    o->kind = kind;
    o->count = 0;
    o->tick = func_800825D4;
    o->every = every;
    o->last = last;
    o->life = (n - 1) * every + 1;
    func_800825D4((void *)o);
}

void func_800826BC(EObj80083A10 *o) {
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->vel.pad >= 0x100) {
        goto slow;
    }
    if (o->h.life < 2) {
        if (o->unk2E == 0) {
            goto end;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&d, (Obj8006C9D4 *)&o->unk28);
        if (g != 0) {
            goto hit;
        }
    burst:
        if (o->unk2E != 0) {
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80085948(0, (Obj8006C9D4 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            } else {
                func_80085500(0, (Sub8004F1D4 *)&o->unk28, &o->unk30);
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
            func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_80082284(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        }
    end:
        o->h.life = o->unk1E - o->vel.pad;
        o->vel.pad = o->h.life + 0x100;
        goto slow;
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->vel, (Obj8006C9D4 *)&o->unk28);
    if (g != 0) {
    hit:
        func_800860A4(g, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        goto burst;
    }
    if (o->vel.pad == 0) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
    } else {
        o->vel.pad--;
    }
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
    return;
slow:
    if (o->vel.pad > 0x100) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
        o->vel.pad--;
    }
}

void func_800829E4(EObj80083D38 *o) {
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->h.life < 2) {
        if (o->unk2E == 0) {
            goto end;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&d, (Obj8006C9D4 *)&o->unk28);
        if (g != 0) {
            goto hit;
        }
    burst:
        if (o->unk2E != 0) {
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80085948(0, (Obj8006C9D4 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            } else {
                func_80085500(0, (Sub8004F1D4 *)&o->unk28, &o->unk30);
            }
            func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_80082284(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        }
    end:
        o->h.life = 0;
        return;
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->vel, (Obj8006C9D4 *)&o->unk28);
    if (g != 0) {
    hit:
        func_800860A4(g, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        goto burst;
    }
    func_80085870(0, (uptr)o, o->unkB8, o->unkBA, o->unkBA >> 8, o->unk1E, o->unkBA >> 3);
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
}

s32 func_80082C4C(EffHead *o, s32 n, s32 max, SVECTOR *vel, SVECTOR *dir, Obj8006C9D4 *hit) {
    SVECTOR old;
    SVECTOR acc;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    s32 seg[6];
    s32 len;
    Target *t;
    s32 g;

    if (n == 0) {
        acc = D_80039C78;
    } else {
        func_80014338(dir, n, &acc);
    }
    *dir = acc;
    vel->vx += acc.vx;
    vel->vy += acc.vy;
    vel->vz += acc.vz;
    len = func_80014988(vel->vx, vel->vy, vel->vz);
    if (max < len) {
        vel->vx = vel->vx * max / len;
        vel->vy = vel->vy * max / len;
        vel->vz = vel->vz * max / len;
    }
    old = o->pos;
    o->pos.vx += vel->vx;
    o->pos.vy += vel->vy;
    o->pos.vz += vel->vz;
    seg[0] = old.vx;
    seg[1] = old.vy;
    seg[2] = old.vz;
    seg[3] = o->pos.vx;
    seg[4] = o->pos.vy;
    seg[5] = o->pos.vz;
    t = func_8006F95C(seg, hit, 6);
    if (t != NULL) {
        return (s32)t->unk4;
    }
    g = func_8006C9D4(o->unk8, (uptr)&old, (uptr)vel, hit);
    if (g == 0) {
        o->area = func_8006DB54(o->area, (Obj8008825C *)o);
        return 0;
    }
    return g;
}

/* A trail's next segment: reverses vel, starts from the last segment's position (plus its velocity
   when o is below it in memory) and spawns the segment, which becomes o->last with the colour's life. */
void func_80082EA4(TrailEff *o, TrailSpec *p, SVECTOR *out, s32 arg3, SVECTOR *vel) {
    TrailEff *last;
    SVECTOR *lv;

    vel->vx = -vel->vx;
    vel->vy = -vel->vy;
    vel->vz = -vel->vz;
    last = o->last;
    if (last == NULL) {
        lv = vel;
    } else {
        lv = &last->vel;
        *out = last->h.pos;
        if (o < last) {
            out->vx += last->vel.vx;
            out->vy += last->vel.vy;
            out->vz += last->vel.vz;
        }
    }
    o->last = func_8008539C(0, o, out, p->unk4, p->unk6, &p->col, &p->col2, vel, lv, o->h.area);
    o->last->h.life = p->col.cd;
}

void func_80082FC0(EObj80084314 *o) {
    HomingKind *k = &D_8008BE8C[o->kind];
    SVECTOR old;
    SVECTOR tp;
    SVECTOR ang;
    SVECTOR v;
    SVECTOR hit;
    SVECTOR d;
    SVECTOR dd;
    SVECTOR r;
    SVECTOR lead;
    s32 trail;
    s32 i;
    s32 n;
    void *t;
    s32 *tick;

    if (o->unk38 == 10) {
        o->h.unk8 &= 0x7FFFFFFF;
    }
    if (o->unk38 >= k->unk0) {
        o->rot.vx = func_800132CC(o->rot.vx, 0x400, 0x10);
        goto rise;
    }
    if (o->unk38 < o->unk3A) {
    rise:
        o->dir.vy += 8;
        if (o->dir.vy > k->unkE) {
            o->dir.vy = k->unkE;
        }
        trail = 0;
        goto move;
    }
    if (o->unk38 == o->unk3A) {
        if (o->rot.pad != 0) {
            func_8004D04C(2, (Sub8004F1D4 *)o, 0x6E, 0);
        }
    } else {
        func_8004CB94(0xC, ((Elem8008223C *)o - D_801A60C4) + 0x2000, (SVECTOR *)o, &o->dir, 0x3C, 0xFA0, 0x10CC,
                      0, 0x1F4);
    }
    if (o->unk38 == o->unk3A + 6 && o->kind == 3) {
        for (i = 3; i != -1; i--) {
            r = o->rot;
            if (i < 2) {
                r.vy = (r.vy + 0x1C0) % 0x1000;
            } else {
                r.vy = (r.vy - 0x1C0) % 0x1000;
            }
            if (i & 1) {
                r.vx = (r.vx - 0x200) % 0x1000;
            }
            d = o->dir;
            ((EObj80084314 *)func_80084F94(o->h.unk8, &o->pos, (uptr)o, &r, &d, 0x30, 0, 1, o->target))->rot.pad = 0;
        }
        o->h.life = 0;
        return;
    }
    trail = k->trail;
    if (func_80073008(o->target, &tp) != 0 && !(o->unk3E & 2)) {
        dd.vx = tp.vx - o->aim.vx;
        dd.vy = tp.vy - o->aim.vy;
        dd.vz = tp.vz - o->aim.vz;
        o->aim = tp;
        func_80015258(o, NULL, k->unkE, &tp, &dd, &lead, NULL, k->unk14);
        lead.vx -= o->h.pos.vx;
        lead.vy -= o->h.pos.vy;
        lead.vz -= o->h.pos.vz;
        func_80014AE4(lead.vx, lead.vy, lead.vz, &ang);
        if (func_800148E4(o->rot.vx, ang.vx, k->cone) != 0 && func_800148E4(o->rot.vy, ang.vy, k->cone) != 0) {
            o->unk3E |= 1;
        } else if (o->unk3E & 1) {
            o->unk3E |= 2;
        }
    } else {
        ang.vx = o->rot.vx;
        ang.vy = o->rot.vy;
        if (rand() < 0xCCD) {
            ang.vx += (rand() & 0x3F) - 0x20;
            ang.vy += (rand() & 0x3F) - 0x20;
        }
    }
    o->rot.vx = func_800132CC(o->rot.vx, ang.vx, k->turn);
    o->rot.vy = func_800132CC(o->rot.vy, ang.vy, k->turn);
    ang.vx = -o->rot.vx;
    ang.vy = o->rot.vy;
    func_80014774(&ang, &v);
move:
    old = o->h.pos;
    t = (void *)func_80082C4C(&o->h, trail, k->unkE, &o->dir, &v, (Sub8004F1D4 *)&hit);
    if (t != NULL) {
        func_800860A4((uptr)t, (Sub8004F1D4 *)&hit, k->unk24 & 0x3FF, ((u32)k->unk24 >> 10) & 0xFF,
                      ((u32)k->unk24 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, (uptr)t, &o->pos.x, &o->dir.vx, (Sub8004F1D4 *)&hit);
        if ((Target *)t >= D_801DC0FC && (Target *)t <= &D_801DC0FC[255] && (((Target *)t)->obj->flags & 1)) {
            n = ((u32)k->spark >> 17) & 0x3FF;
            func_80085A88(0, &hit, n >> 2, k->unk16, 0x28, n >> 2, (n >> 2) << 2, (n >> 2) >> 1, (n >> 2) << 1, 0x40);
        }
        func_80085500(0, &hit, &k->spark);
        if (o->kind >= 2 && o->kind < 8) {
            *(ShotRec *)&r = *(ShotRec *)&o->pos;
            ((ShotRec *)&r)->unk2 >>= 3;
            ((ShotRec *)&r)->unk4 >>= 2;
            func_80086444(0, (Obj800825D4 *)&hit, (s16 *)&r, 5, 1);
        }
        if (trail != 0) {
            func_80082EA4(o, k, &old, &hit, &v);
        }
        o->h.life = 0;
    } else {
        if (o->h.life == 0) {
            func_80085500(0, o, &k->spark);
            o->h.life = 0;
        }
        if (trail != 0) {
            o->blink = o->blink == 0;
            func_80084548(0, (Obj8008422C *)o, k->unk8, k->unkA, 0, o->h.area)->unk12 = 0;
            tick = &D_8019D83C;
            if (*tick & 1) {
                func_80082EA4(o, k, &old, o, &v);
            }
            if ((*tick & 7) == 0) {
#ifdef AC_NATIVE
                func_80088C28(o->target, 1, o->h.unk8);
#else
                func_80088C28(o->target, 1, o->h.unk8 | 0x80000000);
#endif
            }
        } else {
            o->blink = 0;
        }
    }
    o->unk38++;
}

void func_80083744(SVECTOR *v, s32 h, s32 vert, SVECTOR *out) {
    s32 x;
    s32 y;
    s32 z;
    s32 n;
    s32 m;

    x = abs(v->vx);
    y = abs(v->vy);
    z = abs(v->vz);
    if (x < z) {
        x = z;
    }
    n = (x >> 1) / h;
    m = y / vert;
    if (n < m) {
        n = m;
    }
    n++;
    out->pad = n;
    out->vx = v->vx / n;
    out->vy = v->vy / n;
    out->vz = v->vz / n;
}

s32 func_80083804(EffHead *o, SVECTOR *move, SVECTOR *step, s32 w, s32 h) {
    SVECTOR box[2];
    SVECTOR c;
    s32 n;
    s32 r;

    box[0].vx = o->pos.vx - w;
    box[0].vz = o->pos.vz - w;
    box[0].vy = o->pos.vy - (h >> 1);
    box[1].vx = o->pos.vx + w;
    box[1].vz = o->pos.vz + w;
    box[1].vy = o->pos.vy + (h >> 1);
    c = o->pos;
    c.vy += h >> 1;
    n = step->pad;
    do {
        box[0].vx += step->vx;
        box[1].vx += step->vx;
        c.vx += step->vx;
        box[0].vy += step->vy;
        box[1].vy += step->vy;
        c.vy += step->vy;
        box[0].vz += step->vz;
        box[1].vz += step->vz;
        c.vz += step->vz;
        if (func_800702B4((uptr)box, (uptr)step, NULL, -1, 6) != 0) {
            r = -1;
            goto hit;
        }
        r = func_8006CA5C((Obj800732FC *)o->unk8, (uptr)&c, w, h);
        if (r != 0) {
        hit:
            o->pos = c;
            o->pos.vy -= h >> 1;
            return r;
        }
    } while (--n != 0);
    o->pos.vx += move->vx;
    o->pos.vy += move->vy;
    o->pos.vz += move->vz;
    o->area = func_8006DB54(o->area, (Obj8008825C *)o);
    return 0;
}

void func_80083A58(EObj80084DAC *o) {
    u8 unused[0x28]; /* retail keeps a 0x28-byte frame it never touches */
    ShotKind *k;

    o->blink = o->blink == 0;
    k = &D_8008C044[o->kind];
    if (func_80083804(o, &o->unk1E, &o->unk26, k->unk0, k->unk2) != 0) {
    hit:
        func_8004CE38(7, NULL, (void *)o, 0x7F, 0x2EE0, 0x36B0, 0);
        o->h.unk8 &= 0x7FFFFFFF;
        func_80082648((void *)o, &o->pos, k->unk6, k->unk7, k->unk8, 0);
        return;
    }
    if (o->h.life == 0) {
        goto hit;
    }
    func_80056550(0, (void *)o, 0, o->h.area, 0xFFFF, k->unk9, k->unk4);
    ((EffHead *)func_80084548(0, (void *)o, 0x23, 0x1F4, 0, o->h.area))->life = 0;
}

void func_80083B8C(EObj80084EE0 *o) {
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    ShotRec t;
    s32 spec;
    s32 g;
    s32 n;
    s32 r;

    o->unkBC += 0x80;
    if (o->h.life == 0 && o->unk26.pad != 0) {
        goto burst;
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->dir, (Obj8006C9D4 *)&o->unk26);
    if (g != 0) {
        func_800860A4(g, (Obj8006C9D4 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->dir.vx, (Obj8006C9D4 *)&o->unk26);
        func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        t = *(ShotRec *)&o->pos;
        t.unk2 >>= 3;
        t.unk4 >>= 2;
        func_80086444(0, (Obj800825D4 *)&o->unk26, (s16 *)&t, 5, 1);
    burst:
        spec = o->unk30;
        func_80085500(0, (Sub8004F1D4 *)o, &spec);
        spec |= 0xF8001C00;
        n = 4;
        do {
            w.vx = o->h.pos.vx + func_80014D78(1000) - 500;
            w.vy = o->h.pos.vy + func_80014D78(1000) - 500;
            r = func_80014D78(1000);
            spec = (spec & ~0x1E000) | ((n * 2 & 0xF) << 13);
            w.vz = o->h.pos.vz + r - 500;
            func_80085500(0, (Sub8004F1D4 *)&w, &spec);
        } while (--n != 0);
        o->h.life = 0;
        return;
    }
    o->h.pos.vx += o->dir.vx;
    o->h.pos.vy += o->dir.vy;
    o->h.pos.vz += o->dir.vz;
    o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
    if (o->unkBE != 0) {
        func_80084548(0, (Obj8008422C *)o, 0x24, 0xB4, 100, o->h.area)->unk12 = 0;
        func_80084548(0, (Obj8008422C *)o, 0x24, 0xDC, 100, o->h.area)->unk12 = 0;
    } else if (!(o->h.life & 3)) {
        func_80085500(0, (Sub8004F1D4 *)o, &D_8008C484);
    }
}

void func_80083E54(Obj800851A8 *arg0) {
    arg0->unk0 += arg0->unk1C;
    arg0->unk2 += arg0->unk1E;
    arg0->unk4 += arg0->unk20;
    arg0->unkB8 += arg0->unk24;
    arg0->unkBA += arg0->unk26;
    arg0->unkBC += arg0->unk28;
    arg0->unkC0 += arg0->unk18;
    arg0->unkC1 += arg0->unk19;
    arg0->unkC2 += arg0->unk1A;
}

void func_80083EE8(Spark *s) {
    SparkKind *k;

    if (s->delay == 0) {
        s->h.pos.pad = 0;
        k = (SparkKind *)&D_8008BE54[s->kind];
        if (s->col != 7) {
            func_80056550(0, (void *)s, 0, s->h.area, D_8008B838[s->col].cd, (u8 *)&D_8008B838[s->col],
                          (k->sizes[s->frame] * s->unkBA) >> 10);
        }
        s->frame += s->step;
        s->unkB8 += s->step;
    } else {
        s->delay--;
    }
}

void func_80083FD4(EObj80085328 *o) {
    o->unkBA = (o->scale * o->size) >> 12;
    o->size += o->grow;
    if (o->size <= 0) {
        o->life = 0;
    } else {
        o->grow += D_8008C3B4[o->row].accel;
    }
}

void func_80084040(Obj80085394 *arg0) {
    arg0->unkBA += arg0->unk18;
    arg0->unk18 += arg0->unk1A;
    if ((s16)arg0->unkBA <= arg0->unk1C) {
        arg0->unk12 = 0;
    }
}

void func_80084080(EObj80086C9C *o) {
    o->unkBC += o->unk1A;
    if (o->unkBC < o->unk20) {
    kill:
        o->h.life = 0;
        return;
    }
    o->unkBA += o->unk18;
    if (o->unkBA <= 0) {
        goto kill;
    }
    o->unk1A += o->unk1E;
    o->unk18 += o->unk1C;
}

void func_80084100(Obj80087A24_fdat202 *arg0) {
    arg0->unkBE += arg0->unk1E;
    arg0->unkB8 += arg0->unk28;
    arg0->unkB9 += arg0->unk29;
    arg0->unkBA += arg0->unk2A;
    arg0->unk0 += arg0->unk18 >> 8;
    arg0->unk2 += arg0->unk1A >> 8;
    arg0->unk4 += arg0->unk1C >> 8;
    arg0->unk18 += arg0->unk20;
    arg0->unk1A += arg0->unk22;
    arg0->unk1C += arg0->unk24;
}

void func_800841BC(Obj80085510 *arg0) {
    arg0->unk0 += arg0->unk18;
    arg0->unk2 += arg0->unk1A;
    arg0->unk4 += arg0->unk1C;
    arg0->unkC6 += arg0->unk20;
    arg0->unkC8 += arg0->unk22;
    arg0->unkCA += arg0->unk24;
    arg0->unk1A += 6;
}

void func_8008422C(Obj8008422C *arg0) {
    u8 col[4];
    Elem8008422C *e;
    s32 t;
    s32 old;
    u16 pos;

    arg0->unkC4 += arg0->unk24;
    arg0->unkC6 += arg0->unk24;
    arg0->unkC8 += arg0->unk24;
    e = &D_8008C054[arg0->unk2D];
    arg0->unkCC += e->unk26;
    arg0->unkCD += e->unk27;
    pos = arg0->unkC4;
    arg0->unkCE += e->unk28;
    arg0->unk24 += e->unk6;
    old = arg0->unk2A << 16;
    arg0->unk2A = pos;
    if (arg0->unk18 != 0) {
        arg0->unk20 = func_800823E4(arg0, old >> 18, (s16)pos >> 2, (s16)e->unk8 >> 2,
                                    &arg0->unk18, e->unkC, e->unk10, arg0->unk20);
    }
    if (arg0->unk26 > 0) {
        if (e->unk1D != 0xFF) {
            t = (arg0->unk12 << 12) / arg0->unk2C;
            LoadAverageCol(e->unk1A, e->unk1E, t, 0x1000 - t, col);
            func_80056550(0, arg0, 0, arg0->unkE, 0xFFFF, col, arg0->unk26);
        }
        arg0->unk26 += arg0->unk28;
        arg0->unk28 += e->unk18;
        func_80084548(0, arg0, e->unk2C, arg0->unk26 >> 1, 0, arg0->unkE)->unk12 = 0;
    }
}

void func_80084410(Obj80085500 *arg0, uptr arg1, uptr arg2, s32 arg3) {
    EffHead *o = (EffHead *)arg0;

    o->unk8 = arg1;
    o->pos = *(SVECTOR *)arg2;
    o->pos.pad = 0;
    o->unkC = -1;
    o->unk11 = 0xFF;
    o->kind = 0;
    o->life = -1;
    o->tick = NULL;
    if (arg3 == -1) {
        o->area = func_8006DB54(-1, (Obj8008825C *)o);
    } else {
        o->area = arg3;
    }
}

void func_80084498(EObj800857EC *o, s32 a, s32 b, SVECTOR *v) {
    o->unk10 = 0;
    o->unkDC = 0;
    o->unkB8 = *v;
    o->unkC0 = a;
    o->unkC2 = b;
    o->unkC4 = o->unkC6 = o->unkC8 = 0;
}

void func_800844D8(EObj8008582C *o, s32 a, SVECTOR *p, SVECTOR *q, CVECTOR *c) {
    o->kind = 4;
    o->unkB8 = a;
    o->unkBA = 0;
    o->unkBC = *p;
    o->unkC4 = *q;
    o->unkCC = *c;
}

Sub8008422C *func_80084548(s32 arg0, Obj8008422C *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    Obj80085500 *obj;

    obj = func_80088B78(0);
    if (obj == &D_8008A978) {
        return (Sub8008422C *)obj;
    }
    func_80084410(obj, arg0, (Sub8004F1D4 *)arg1, arg5);
    obj->unk10 = 2;
    obj->unkB8 = arg2;
    obj->unkBA = arg3;
    obj->unkBC = arg4;
    obj->unk14 = NULL;
    return (Sub8008422C *)obj;
}

Obj80085500 *func_800845F4(uptr arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, CVECTOR *arg6) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg1, arg5);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = arg2;
    ((EObj80085948 *)obj)->unkBE = arg3;
    ((EObj80085948 *)obj)->unkC0 = arg4;
    ((EObj80085948 *)obj)->col = *arg6;
    obj->unk14 = NULL;
    return obj;
}

Obj80085500 *func_800846C0(uptr arg0, uptr arg1, SVECTOR *arg2, s32 arg3, Vec2s *arg4, s32 arg5) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg1, -1);
    obj->unk10 = 1;
    ((EObj80085A14 *)obj)->unkB8 = *arg2;
    ((EObj80085A14 *)obj)->unkC0 = *arg4;
    ((EObj80085A14 *)obj)->unkC4 = arg3;
    ((EObj80085A14 *)obj)->unkC6 = arg5;
    obj->unk14 = NULL;
    return obj;
}

s32 func_800847A8(void *o, SVECTOR *dir, SVECTOR *a, s32 b, s32 c, SVECTOR *out) {
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    s32 seg[6];
    s32 len;
    s32 n;
    s32 hx;
    s32 hy;
    s32 hz;
    s32 m;
    s32 ax;
    s32 k;
    s32 num;
    s32 den;
    Target *t;

    len = SquareRoot0(dir->vx * dir->vx + dir->vy * dir->vy + dir->vz * dir->vz);
    if (len == 0) {
        ((EffHead *)o)->life = 0;
#ifdef AC_NATIVE
        return 0;
#else
        return;
#endif
    }
    n = c / len + 1;
    seg[0] = ((EffHead *)o)->pos.vx;
    seg[1] = ((EffHead *)o)->pos.vy;
    seg[2] = ((EffHead *)o)->pos.vz;
    if (b != 0) {
        seg[0] -= (a->vx * b) >> 12;
        seg[1] -= (a->vy * b) >> 12;
        seg[2] -= (a->vz * b) >> 12;
    }
    if (c >= 0x3A99) {
        hx = dir->vx * n;
        hy = dir->vy * n;
        hz = dir->vz * n;
        seg[3] = ((EffHead *)o)->pos.vx + (hx >> 1);
        seg[4] = ((EffHead *)o)->pos.vy + (hy >> 1);
        seg[5] = ((EffHead *)o)->pos.vz + (hz >> 1);
        t = func_8006F95C(seg, (Sub8004DE88 *)out, 6);
        if (t != NULL) {
            goto hit;
        }
        seg[0] = seg[3];
        seg[1] = seg[4];
        seg[2] = seg[5];
        seg[3] = ((EffHead *)o)->pos.vx + hx;
        seg[4] = ((EffHead *)o)->pos.vy + hy;
        seg[5] = ((EffHead *)o)->pos.vz + hz;
        t = func_8006F95C(seg, (Sub8004DE88 *)out, 6);
        if (t != NULL) {
            goto hit;
        }
        goto miss;
    } else {
        seg[3] = ((EffHead *)o)->pos.vx + dir->vx * n;
        seg[4] = ((EffHead *)o)->pos.vy + dir->vy * n;
        seg[5] = ((EffHead *)o)->pos.vz + dir->vz * n;
        t = func_8006F95C(seg, (Sub8004DE88 *)out, 6);
        if (t == NULL) {
            goto miss;
        }
    }
hit:
    if ((t->obj->flags & 1) == 0) {
        out->pad = 1;
    } else {
        out->pad = 2;
    }
    if (dir->vx < 0) {
        k = -dir->vx;
    } else {
        k = dir->vx;
    }
    m = k;
    ax = 0;
    if (dir->vy >= 0) {
        k = dir->vy;
    } else {
        k = -dir->vy;
    }
    if (m < k) {
        m = k;
        ax = 1;
    }
    if (dir->vz < 0) {
        k = -dir->vz;
    } else {
        k = dir->vz;
    }
    if (m < k) {
        num = out->vz - ((EffHead *)o)->pos.vz;
        den = dir->vz;
    div:
        ((EffHead *)o)->life = num / den;
        if (((EffHead *)o)->life < 0) {
            ((EffHead *)o)->life = 0;
        }
    } else if (ax != 0) {
        num = out->vy - ((EffHead *)o)->pos.vy;
        den = dir->vy;
        goto div;
    } else {
        num = out->vx - ((EffHead *)o)->pos.vx;
        den = dir->vx;
        goto div;
    }
    return (s32)t->unk4;
miss:
    out->pad = 0;
    ((EffHead *)o)->life = n;
    return 0;
}

Obj80085500 *func_80084B44(s32 arg0, Vec3s *pos, SVECTOR *arg2, SVECTOR *dir, s32 speed, s32 arg5,
                           s32 arg6, CVECTOR *col, s32 arg8, s32 arg9, s32 arg10, s32 *arg11, s32 *arg12,
                           s32 jitter, s32 snd) {
    Obj80085500 *obj = func_80088B78(1);
    SVECTOR v;
    s32 half;

    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, (uptr)arg2, -1);
        obj->unk10 = 1;
        ((EObj80083A10 *)obj)->unkB8 = *arg2;
        ((EObj80083A10 *)obj)->col = *col;
        ((EObj80083A10 *)obj)->unkC4 = arg6;
        ((EObj80083A10 *)obj)->unkC6 = arg8;
        VectorNormalSS(dir, &v);
        if (jitter != 0) {
            half = jitter >> 1;
            v.vx += (rand() & jitter) - half;
            v.vy += (rand() & jitter) - half;
            v.vz += (rand() & jitter) - half;
        }
        ((EObj80083A10 *)obj)->vel.vx = (v.vx * speed) >> 12;
        ((EObj80083A10 *)obj)->vel.vy = (v.vy * speed) >> 12;
        ((EObj80083A10 *)obj)->vel.vz = (v.vz * speed) >> 12;
        ((EObj80083A10 *)obj)->pos = *pos;
        ((EObj80083A10 *)obj)->unk30 = *arg11;
        ((EObj80083A10 *)obj)->unk34 = *arg12;
        ((EObj80083A10 *)obj)->unk1E = ((EObj80083A10 *)obj)->vel.pad = arg9;
        ((EObj80083A10 *)obj)->unk2E = 0;
        if (arg9 == 0) {
            ((EObj80083A10 *)obj)->h.pos.pad = 1;
        }
        obj->unk14 = func_800826BC;
        ((EObj80083A10 *)obj)->unk38 = func_800847A8(obj, &((EObj80083A10 *)obj)->vel, &v, arg10, arg5,
                                                     (SVECTOR *)&((EObj80083A10 *)obj)->unk28);
        func_800826BC(obj);
        func_8004D04C(snd, (Sub8004F1D4 *)arg2, 0x5A, 0);
    }
    return obj;
}

Obj80085500 *func_80084D98(s32 arg0, Vec3s *pos, Sub8004F1D4 *arg2, SVECTOR *dir, s32 speed, s32 arg5,
                           s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 *arg10, s32 *arg11, s32 jitter,
                           s32 snd) {
    Obj80085500 *obj = func_80088B78(1);
    SVECTOR v;
    s32 half;

    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, (uptr)arg2, -1);
        obj->unk10 = 2;
        ((EObj80083D38 *)obj)->unkB8 = arg6;
        ((EObj80083D38 *)obj)->unkBA = arg7;
        ((EObj80083D38 *)obj)->unkBC = 100;
        VectorNormalSS(dir, &v);
        if (jitter != 0) {
            half = jitter >> 1;
            v.vx += (rand() & jitter) - half;
            v.vy += (rand() & jitter) - half;
            v.vz += (rand() & jitter) - half;
        }
        ((EObj80083D38 *)obj)->vel.vx = (v.vx * speed) >> 12;
        ((EObj80083D38 *)obj)->vel.vy = (v.vy * speed) >> 12;
        ((EObj80083D38 *)obj)->vel.vz = (v.vz * speed) >> 12;
        ((EObj80083D38 *)obj)->pos = *pos;
        ((EObj80083D38 *)obj)->unk30 = *arg10;
        ((EObj80083D38 *)obj)->unk34 = *arg11;
        ((EObj80083D38 *)obj)->unk1E = arg8;
        ((EObj80083D38 *)obj)->unk2E = 0;
        obj->unk14 = func_800829E4;
        ((EObj80083D38 *)obj)->unk38 = func_800847A8(obj, &((EObj80083D38 *)obj)->vel, &v, arg9, arg5,
                                                     (SVECTOR *)&((EObj80083D38 *)obj)->unk28);
        func_800829E4(obj);
        func_8004D04C(snd, arg2, 0x5A, 0);
    }
    return obj;
}

Obj80085500 *func_80084F94(uptr arg0, Vec3s *pos, uptr arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind,
                           s32 arg7, void *target) {
    Obj80085500 *obj = func_80088B78(1);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg2, -1);
    func_80084498((EObj800857EC *)obj, arg5, 0, arg3);
    ((EObj80084314 *)obj)->dir = *dir;
    ((EObj80084314 *)obj)->pos = *pos;
    ((EObj80084314 *)obj)->kind = kind;
    ((EObj80084314 *)obj)->target = target;
    ((EObj80084314 *)obj)->unk30 = 0;
    ((EObj80084314 *)obj)->unk38 = 0;
    ((EObj80084314 *)obj)->unk3A = arg7;
    ((EObj80084314 *)obj)->unk3E = 0;
    func_80073008(target, &((EObj80084314 *)obj)->aim);
    ((EObj80084314 *)obj)->blink = rand() & 1;
    ((EObj80084314 *)obj)->h.life = D_8008BE8C[kind].life;
    obj->unk14 = func_80082FC0;
    return obj;
}

Obj80085500 *func_800850F4(s32 arg0, Vec3s *pos, Sub8004F1D4 *arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5,
                           s32 kind, s32 life) {
    Obj80085500 *obj = func_80088B78(1);
    ShotKind *k;

    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, (uptr)arg2, -1);
        func_80084498((EObj800857EC *)obj, arg5, 0, arg3);
        ((EObj80084DAC *)obj)->unk1E = *dir;
        ((EObj80084DAC *)obj)->pos = *pos;
        ((EObj80084DAC *)obj)->kind = kind;
        ((EObj80084DAC *)obj)->h.life = life;
        ((EObj80084DAC *)obj)->blink = rand() & 1;
        k = &D_8008C044[kind];
        func_80083744(dir, k->unk0, k->unk2, &((EObj80084DAC *)obj)->unk26);
        obj->unk14 = func_80083A58;
        func_8004D04C(0, arg2, 0x78, 0);
    }
    return obj;
}

Obj80085500 *func_80085244(s32 arg0, Vec3s *pos, s32 *arg2, s32 *arg3, uptr arg4, SVECTOR *arg5, SVECTOR *dir,
                           s32 arg7, s32 arg8) {
    Obj80085500 *obj = func_80088B78(1);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg4, -1);
    func_80084498((EObj800857EC *)obj, arg7, 0, arg5);
    ((EObj80084EE0 *)obj)->blink = rand() & 1;
    ((EObj80084EE0 *)obj)->unkBE = arg7 != 0x37;
    ((EObj80084EE0 *)obj)->pos = *pos;
    ((EObj80084EE0 *)obj)->unk30 = *arg2;
    ((EObj80084EE0 *)obj)->unk34 = *arg3;
    ((EObj80084EE0 *)obj)->dir.pad = 0;
    ((EObj80084EE0 *)obj)->dir = *dir;
    ((EObj80084EE0 *)obj)->unk38 = func_800847A8(obj, &((EObj80084EE0 *)obj)->dir, 0, 0, arg8,
                                                 &((EObj80084EE0 *)obj)->unk26);
    obj->unk14 = func_80083B8C;
    return obj;
}

void *func_8008539C(s32 arg0, void *arg1, SVECTOR *arg2, s32 arg3, s32 arg4, CVECTOR *arg5,
                    CVECTOR *arg6, SVECTOR *arg7, SVECTOR *arg8, s32 arg9) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, (uptr)arg1, arg9);
    obj->unk10 = 1;
    ((TrailSeg *)obj)->unkB8 = *arg2;
    ((TrailSeg *)obj)->unkC4 = arg3;
    ((TrailSeg *)obj)->unkC6 = arg4;
    ((TrailSeg *)obj)->col2 = *arg5;
    ((TrailSeg *)obj)->col = *arg6;
    ((TrailSeg *)obj)->vel = *arg7;
    ((TrailSeg *)obj)->unk24 = *arg8;
    obj->unk14 = func_80083E54;
    return obj;
}

Obj80085500 *func_80085500(s32 arg0, Sub8004F1D4 *arg1, u32 *arg2) {
    Obj80085500 *obj;
    Elem80085500 *e;
    Sub80085500 *e2;
    u32 t;
    u32 n;

    if ((*arg2 & 7) == 7 || (obj = func_80088B78(0)) == &D_8008A978) {
        return &D_8008A978;
    }
    if ((*arg2 & 0xF8000000) != 0xF8000000) {
        e = &D_8008BE18[*arg2 >> 27];
        func_8004D04C(e->unk0, arg1, e->unk4, e->unk6);
    }
    e2 = &D_8008BE54[*arg2 & 7];
    func_80084410(obj, arg0, arg1, -1);
    obj->unk10 = 2;
    obj->unkB8 = e2->unk0;
    obj->unk18 = *arg2 & 7;
    t = *arg2 >> 17;
    obj->unkBC = 100;
    obj->unkBA = t & 0x3FF;
    obj->unk1B = (*arg2 >> 10) & 7;
    obj->unk19 = (*arg2 >> 3) & 3;
    n = (*arg2 >> 13) & 0xF;
    obj->unk1C = n;
    obj->unk12 = ((*arg2 >> 5) & 0x1F) + n - 1;
    if (obj->unk1C != 0) {
        obj->unk6 = 1;
    }
    obj->unk14 = func_80083EE8;
    obj->unk1A = 0;
    return obj;
}

void func_8008569C(s32 arg0, SVECTOR *pos, s32 spread, s32 n, s32 *spec) {
    SVECTOR v;
    s32 spec2;
    s32 d = spread * 2;

    if (n == 0) {
        return;
    }
    func_80085500(arg0, (void *)pos, spec);
    if (n > 0) {
        spec2 = *spec | 0xF8001C00;
        do {
            v.vx = pos->vx + func_80014D78(d) - spread;
            v.vy = pos->vy + func_80014D78(d) - spread;
            v.vz = pos->vz + func_80014D78(d) - spread;
            func_80085500(arg0, (void *)&v, &spec2);
        } while (--n != 0);
    }
}

Obj80085500 *func_80085784(uptr arg0, uptr arg1, s32 arg2, s32 row, s32 scale) {
    Obj80085500 *obj = func_80088B78(0);
    EffGrow *g;

    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, arg1, -1);
        obj->unk10 = 2;
        g = &D_8008C3B4[row];
        ((EObj80085328 *)obj)->unkB8 = arg2;
        ((EObj80085328 *)obj)->unkBA = 0;
        ((EObj80085328 *)obj)->unkBC = 0;
        ((EObj80085328 *)obj)->unk18 = 0;
        ((EObj80085328 *)obj)->scale = scale;
        ((EObj80085328 *)obj)->row = row;
        ((EObj80085328 *)obj)->size = g->size;
        ((EObj80085328 *)obj)->grow = g->grow;
        ((EObj80085328 *)obj)->life = g->life;
        ((EObj80085328 *)obj)->tick = func_80083FD4;
        func_80083FD4((void *)obj);
    }
    return obj;
}

Obj80085500 *func_80085870(uptr arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    Obj80085500 *obj;
    Obj80085394 *p;

    obj = func_80088B78(0);
    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, arg1, -1);
        p = (Obj80085394 *)obj;
        obj->unk10 = 2;
        obj->unkB8 = arg2;
        obj->unkBA = arg3;
        obj->unkBC = 0;
        p->unk1C = arg6;
        p->unk18 = arg4;
        p->unk1A = arg5;
        obj->unk14 = func_80084040;
        func_80084040(p);
    }
    return obj;
}

Obj80085500 *func_80085948(s32 arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 arg10, s32 arg11) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, (uptr)arg1, -1);
    if (arg10 != -1) {
        func_8004CE38(arg10, arg11, arg1, (arg6 >> 3) + 0x32, 0x14D5, 0x1A0A, 0x10 - (arg6 >> 3));
    }
    obj->unk10 = 5;
    ((EObj80086C9C *)obj)->unkB8 = arg2;
    ((EObj80086C9C *)obj)->unkBA = arg3;
    ((EObj80086C9C *)obj)->unkBC = arg4;
    ((EObj80086C9C *)obj)->unkBE = 100;
    ((EObj80086C9C *)obj)->unk18 = arg5;
    ((EObj80086C9C *)obj)->unk1A = arg6;
    ((EObj80086C9C *)obj)->unk1C = arg7;
    ((EObj80086C9C *)obj)->unk1E = arg8;
    ((EObj80086C9C *)obj)->unk20 = arg9;
    obj->unk14 = func_80084080;
    return obj;
}

void func_80085A88(s32 arg0, SVECTOR *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9) {
    SVECTOR v;
    s32 d;
    s32 a;
    s32 b;

    v.vy = arg1->vy;
    d = arg2 * 2;
    while (--arg3 != -1) {
        v.vx = arg1->vx + func_80014D78(d) - arg2;
        v.vz = arg1->vz + func_80014D78(d) - arg2;
        a = arg5 + func_80014D78(arg7);
        b = arg6 + func_80014D78(arg8);
        func_80085948(arg0, (void *)&v, arg4, a, b, a >> 3, b >> 2, -a >> 6, -(b / ((rand() & 7) + 0x1B)), b >> 2,
                      arg9, NULL);
        arg9 = -1;
    }
}

Obj80085500 *func_80085BCC(uptr arg0, uptr arg1, s32 arg2, s32 angle, s32 rate, SVECTOR *vel, SVECTOR *acc,
                           CVECTOR *col, CVECTOR *dcol) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg1, -1);
    obj->unk10 = 6;
    ((EObj80085454 *)obj)->unkBC = arg2;
    ((EObj80085454 *)obj)->angle = angle;
    ((EObj80085454 *)obj)->unkC0 = 100;
    ((EObj80085454 *)obj)->col = *col;
    ((EObj80085454 *)obj)->vel = *vel;
    ((EObj80085454 *)obj)->vel.pad = rate;
    ((EObj80085454 *)obj)->acc = *acc;
    ((EObj80085454 *)obj)->dcol = *dcol;
    obj->unk14 = func_80084100;
    return obj;
}

Obj80085500 *func_80085D1C(uptr arg0, uptr arg1, SVECTOR *rot, Blk14 *arg3, SVECTOR *vel, SVECTOR *spin, s32 arg6,
                           s32 arg7) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, arg1, arg7);
    obj->unk10 = 3;
    ((EObj80085510 *)obj)->unkB8 = *arg3;
    ((EObj80085510 *)obj)->rot = *rot;
    ((EObj80085510 *)obj)->unkCE = arg6;
    ((EObj80085510 *)obj)->vel = *vel;
    ((EObj80085510 *)obj)->spin = *spin;
    obj->unk14 = func_800841BC;
    return obj;
}

s32 func_80085E78(s32 arg0) {
    return ((rand() * arg0) >> 15) - (arg0 >> 1);
}

void func_80085EB4(u8 *r, u8 *g, u8 *b) {
    s32 cr = *r;
    s32 cg = *g;
    s32 cb = *b;
    s32 avg = (cr + cg + cb) / 3;
    s32 hi;
    s32 lo;

    if (cg < cr) {
        hi = cr;
        lo = cg;
    } else {
        hi = cg;
        lo = cr;
    }
    if (hi < cb) {
        hi = cb;
    }
    if (cb < lo) {
        lo = cb;
    }
    hi -= lo;
    *r = func_80085E78(hi) + avg;
    *g = func_80085E78(hi) + avg;
    *b = func_80085E78(hi) + avg;
}

void func_80085F98(u8 *r, u8 *g, u8 *b, u8 *a) {
    s32 cr = *r;
    s32 cg = *g;
    s32 cb = *b;
    s32 ca = *a;
    s32 avg = (cr + cg + cb + ca) >> 2;
    s32 hi;
    s32 lo;

    if (cg >= cr) {
        hi = cg;
        lo = cr;
    } else {
        hi = cr;
        lo = cg;
    }
    if (hi < cb) {
        hi = cb;
    }
    if (hi < ca) {
        hi = ca;
    }
    if (cb < lo) {
        lo = cb;
    }
    if (ca < lo) {
        lo = ca;
    }
    hi -= lo;
    *r = func_80085E78(hi) + avg;
    *g = func_80085E78(hi) + avg;
    *b = func_80085E78(hi) + avg;
    *a = func_80085E78(hi) + avg;
}

/* Throws up to arg4 shards off what was hit: an actor's model, a map object's, or an area's (flag
   0x20000, with their texture words scattered): func_80055EA8 picks the triangles, each flies off
   (func_80085D1C, kind arg2) from arg1, or from where it was unless arg5, spinning at random, for
   about arg3 frames. */
void func_800860A4(uptr arg0, Obj8006C9D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    PartTime buf[0x41];
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR ang;
    SVECTOR vel;
    SVECTOR spin;
    SVECTOR rot;
    PartTime *e;
    s32 i;
    s32 area;
    Obj80085500 *obj;

    if (arg4 > 0x40) {
        arg4 = 0x40;
    }
    if ((s32 *)arg0 >= D_8019B550 && (s32 *)arg0 <= &D_8019B550[0x5C]) {
        if (!(((Actor *)arg0)->unk32 & 1)
            && func_80055EA8(((Actor *)arg0)->model, ((Actor *)arg0)->unk8.pad + 0x80, (Sub8004DE88 *)&((Actor *)arg0)->unk8,
                             (Sub8004DE88 *)&((Actor *)arg0)->unk10, arg4, (uptr)buf) != 0) {
        spawn:
            area = func_8006DB54(-1, (Obj8008825C *)arg1);
            e = buf;
            i = arg4;
            while (--i != -1) {
                if (e->t != -1) {
                    vel.vx = func_80014DAC(0x32);
                    vel.vy = func_80014DAC(0x32) - 0x23;
                    vel.vz = func_80014DAC(0x32);
                    spin.vx = func_80014DAC(0x80);
                    spin.vy = func_80014DAC(0x80);
                    spin.vz = func_80014DAC(0x80);
                    ang.vx = rand() & 0xFFF;
                    ang.vy = rand() & 0xFFF;
                    ang.vz = rand() & 0xFFF;
                    if (arg5 == 0) {
                        arg1 = (Obj8006C9D4 *)&e->centre;
                    }
                    obj = func_80085D1C(arg0, (uptr)arg1, &ang, (Blk14 *)&e->uv0, &vel, &spin, arg2, area);
                    ((EffHead *)obj)->life = func_80014DAC(arg3 >> 2) + arg3;
                }
                e++;
            }
        }
        return;
    }
    if ((MapObj *)arg0 >= (MapObj *)D_80194A70 && (MapObj *)arg0 <= &((MapObj *)D_80194A70)[0x1FF]) {
        if (func_80055EA8((ModelInst *)((MapObj *)arg0)->unk10, ((MapObj *)arg0)->pos.pad + 0xA0,
                          (Sub8004DE88 *)&((MapObj *)arg0)->pos, (Sub8004DE88 *)&((MapObj *)arg0)->rot, arg4, (uptr)buf) != 0) {
            goto spawn;
        }
        return;
    }
    if ((Area *)arg0 >= (Area *)D_801C40F0 && (Area *)arg0 <= &((Area *)D_801C40F0)[D_801DC0F4 - 1]
        && (((Area *)arg0)->flags & 0x20000)) {
        rot.vz = 0;
        rot.vx = 0;
        rot.vy = ((Area *)arg0)->unk16 << 10;
        if (func_80055EA8(NULL, ((Area *)arg0)->tmd + 0x104, (Sub8004DE88 *)&((Area *)arg0)->unk10,
                          (Sub8004DE88 *)&rot, arg4, (uptr)buf) != 0) {
            e = buf;
            i = arg4;
            while (--i != -1) {
                if (e->t != -1) {
                    if (e->tri == 0) {
                        func_80085F98((u8 *)&e->uv0, (u8 *)&e->uv1, (u8 *)&e->uv2, (u8 *)&e->uv3);
                        func_80085F98((u8 *)&e->uv0 + 1, (u8 *)&e->uv1 + 1, (u8 *)&e->uv2 + 1, (u8 *)&e->uv3 + 1);
                    } else {
                        func_80085EB4((u8 *)&e->uv0, (u8 *)&e->uv1, (u8 *)&e->uv2);
                        func_80085EB4((u8 *)&e->uv0 + 1, (u8 *)&e->uv1 + 1, (u8 *)&e->uv2 + 1);
                    }
                }
                e++;
            }
            goto spawn;
        }
    }
}

Obj80085500 *func_80086444(uptr arg0, Obj800825D4 *arg1, Sub8004F1D4 *arg2, s32 arg3, s32 arg4) {
    Obj80085500 *obj = func_80088B78(1);
    BlastKind *k;

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, (uptr)arg1, -1);
    obj->unk10 = 4;
    k = (BlastKind *)&D_8008C054[arg3];
    ((EObj80085580 *)obj)->unkB8 = k->unk0;
    if (k->unk0 == 0xFF) {
        ((EObj80085580 *)obj)->h.pos.pad = 1;
    }
    ((EObj80085580 *)obj)->unkBA = 0;
    ((EObj80085580 *)obj)->rot[0] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->rot[1] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->rot[2] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->size[0] = ((EObj80085580 *)obj)->size[1] = ((EObj80085580 *)obj)->size[2] = k->size;
    ((EObj80085580 *)obj)->col = k->col;
    if (arg4 != 0) {
        ((EObj80085580 *)obj)->at.pos = *(Vec3s *)arg2;
        ((EObj80085580 *)obj)->unk26 = k->unk14;
        ((EObj80085580 *)obj)->unk28 = k->unk16;
    } else {
        ((EObj80085580 *)obj)->at.given = 0;
        ((EObj80085580 *)obj)->unk28 = 0;
        ((EObj80085580 *)obj)->unk26 = 0;
    }
    ((EObj80085580 *)obj)->unk20 = 0;
    ((EObj80085580 *)obj)->kind = arg3;
    ((EObj80085580 *)obj)->grow = k->grow;
    ((EObj80085580 *)obj)->unk2A = 0;
    ((EObj80085580 *)obj)->life = ((EObj80085580 *)obj)->h.life = k->life;
    obj->unk14 = func_8008422C;
    return obj;
}

void func_800865D8(void) {
    Elem8008223C *p;
    s32 i;

    p = D_801A60C4;
    i = 0x100;
    do {
        if (p->unk6 >= 0 && ((EffHead *)p)->unkC >= 0 && ((EffHead *)p)->tick != NULL) {
            ((EffHead *)p)->tick(p);
        }
        p++;
    } while (--i != 0);
    p = D_801A60C4;
    i = 0x100;
    do {
        if (((EffHead *)p)->unkC >= 0 && p->unk6 >= 0 && ((EffHead *)p)->life != -1) {
            if (--((EffHead *)p)->life == -1) {
                p->unk6 = -1;
            }
        }
        ((EffHead *)p)->unkC = p->unk6;
        p++;
    } while (--i != 0);
}

void func_800866D0(Obj80087A24 *arg0) {
    arg0->unkBE += arg0->unk1E;
    arg0->unkB8 -= arg0->unk28;
    arg0->unkB9 -= arg0->unk29;
    arg0->unkBA -= arg0->unk2A;
}

Obj80085500 *func_80086714(uptr arg0, s32 arg1, s32 angle, s32 rate, s32 life, CVECTOR *col, CVECTOR *dcol,
                           s32 jitter) {
    Obj80085500 *obj = func_80088B78(0);
    s32 half;

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, arg0, -1);
    obj->unk10 = 6;
    ((EObj80085454 *)obj)->unkBC = arg1;
    ((EObj80085454 *)obj)->angle = angle;
    ((EObj80085454 *)obj)->unkC0 = 100;
    ((EObj80085454 *)obj)->col = *col;
    if (jitter != 0) {
        half = jitter >> 1;
        ((EObj80085454 *)obj)->h.pos.vx += (rand() & jitter) - half;
        ((EObj80085454 *)obj)->h.pos.vy += (rand() & jitter) - half;
        ((EObj80085454 *)obj)->h.pos.vz += (rand() & jitter) - half;
    }
    ((EObj80085454 *)obj)->dcol = *dcol;
    ((EObj80085454 *)obj)->vel.pad = rate;
    ((EObj80085454 *)obj)->h.life = life;
    obj->unk14 = func_800866D0;
    return obj;
}

void func_80086874(EObj80087BC8 *o) {
    SVECTOR old;
    s32 seg[6];
    s32 hit;
    Target *t;

    hit = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)o->vel, (Obj8006C9D4 *)&o->hit);
    if (hit == 0) {
        old = o->h.pos;
        o->vel[1] += 8;
        if (o->vel[1] > 500) {
            o->vel[1] = 500;
        }
        o->h.pos.vx += o->vel[0];
        o->h.pos.vy += o->vel[1];
        o->h.pos.vz += o->vel[2];
        o->h.area = func_8006DB54(o->h.area, (Obj8008825C *)o);
        seg[0] = old.vx;
        seg[1] = old.vy;
        seg[2] = old.vz;
        seg[3] = o->h.pos.vx;
        seg[4] = o->h.pos.vy;
        seg[5] = o->h.pos.vz;
        t = func_8006F95C(seg, (Obj8006C9D4 *)&o->hit, 6);
        if (t == NULL) {
            return;
        }
        if (t->obj->flags & 1) {
            o->hit.pad = 2;
        } else {
            o->hit.pad = 1;
        }
        hit = (s32)t->unk4;
    }
    func_800860A4(hit, (Obj8006C9D4 *)&o->hit, o->settle & 0x3FF, (o->settle >> 10) & 0xFF, (o->settle >> 18) & 0x1F, 1);
    func_80082284(o->h.unk8, hit, o->unk18, o->vel, (Obj8006C9D4 *)&o->hit);
    if (o->hit.pad == 2) {
        func_80085948(0, (Obj8006C9D4 *)&o->hit, 0x28, 0xC0, 0x300, 0xC, 0x30, -1, -0x18, 0x30, 0x41, NULL);
    }
    if (o->hit.pad == 1) {
        func_80085500(0, (Obj8008825C *)&o->hit, &o->spark);
    }
    o->h.life = 0;
}

Obj80085500 *func_80086A98(uptr arg0, Sub8004F1D4 *at, uptr arg2, Vec3s *pos, s32 kind, s32 arg5, SVECTOR *rot) {
    Actor *a = (Actor *)arg0;
    SVECTOR v;
    SVECTOR d;
    SVECTOR u;
    SVECTOR r;
    PieceKind *k;
    Obj80085500 *obj;
    s32 n;

    d = a->unk10;
    d.vx = 0x100 - d.vx;
    k = &D_8008B908[kind];
    n = k->count;
    while (--n != -1) {
        obj = func_80088B78(1);
        if (obj == &D_8008A978) {
            return obj;
        }
        func_80084410(obj, arg0, (uptr)at, -1);
        r = *rot;
        r.vx = 0;
        obj->unk10 = 2;
        ((EObj80087BC8 *)obj)->unkB8 = 0x11A;
        ((EObj80087BC8 *)obj)->unkBA = 0x38;
        ((EObj80087BC8 *)obj)->unkBC = 100;
        *(Vec3s *)((EObj80087BC8 *)obj)->unk18 = *pos;
        ((EObj80087BC8 *)obj)->spark = k->spark;
        ((EObj80087BC8 *)obj)->settle = k->settle;
        obj->unk14 = func_80086874;
        r = d;
        r.vx += rand() & 0x1FF;
        r.vy = (r.vy + (k->turn + ((k->spread >> 1) - (rand() & k->spread)))) & 0xFFF;
        func_80014774(&r, &u);
        VectorNormalSS(&u, &v);
        ((EObj80087BC8 *)obj)->vel[0] = ((v.vx * k->speed) >> 12) + ((a->unk8.vx - a->prev.vx) >> 2);
        ((EObj80087BC8 *)obj)->vel[1] = ((v.vy * k->speed) >> 12) + ((a->unk8.vy - a->prev.vy) >> 2);
        ((EObj80087BC8 *)obj)->vel[2] = ((v.vz * k->speed) >> 12) + ((a->unk8.vz - a->prev.vz) >> 2);
        ((EObj80087BC8 *)obj)->hit.pad = 0;
        obj->unk12 = k->life;
    }
    func_8004D04C(k->snd, at, 0x5A, 0);
    return obj;
}

void func_80086D68(EObj800880BC *o) {
    SVECTOR d;
    ShotRec t;
    s32 g;
    s32 n;

    if (o->h.life == 0) {
        if (o->unk26.pad == 0) {
            goto move;
        }
        d.vx = o->unk26.vx - o->h.pos.vx;
        d.vy = o->unk26.vy - o->h.pos.vy;
        d.vz = o->unk26.vz - o->h.pos.vz;
        if (func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&d, (Obj8006C9D4 *)&o->unk26) == 0) {
        burst:
            if (o->unk26.pad == 0) {
                goto move;
            }
            if (o->unk26.pad == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80085948(0, (Obj8006C9D4 *)&o->unk26, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk26.pad == 1) {
                if (o->unkC4 == 0x22) {
                    t = *(ShotRec *)&o->pos;
                    t.unk2 >>= 3;
                    t.unk4 >>= 2;
                    func_80086444(0, (Obj800825D4 *)&o->unk26, (s16 *)&t, 0xB, 1);
                } else {
                    func_80085500(0, (Sub8004F1D4 *)&o->unk26, &o->unk30);
                }
            }
            o->h.pos = o->unk26;
            o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
            func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_80082284(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk26);
            goto move;
        }
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->vel, (Obj8006C9D4 *)&o->unk26);
    if (g != 0) {
        func_800860A4(g, (Obj8006C9D4 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk26);
        goto burst;
    }
move:
    if (o->vel.pad-- < 0) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
    }
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
    if (o->unkC4 == 0x22) {
        func_80056550(0, (Obj8008422C *)o, 0, 0x258, 0xFFFF, (u8 *)D_8008B838, 500);
    }
}

Obj80085500 *func_800870B8(s32 arg0, Sub8004F1D4 *at, SVECTOR *dir, Vec3s *pos, s32 arg4, s32 kind) {
    Obj80085500 *obj = func_80088B78(1);
    BoltKind *k;
    SVECTOR v;

    if (obj != &D_8008A978) {
        func_80084410(obj, arg0, (uptr)at, -1);
        ((EObj800880BC *)obj)->pos = *pos;
        k = &D_8008B848[kind];
        ((EObj800880BC *)obj)->unk30 = k->unk10;
        ((EObj800880BC *)obj)->unk34 = k->unk14;
        obj->unk14 = func_80086D68;
        obj->unk10 = 1;
        ((EObj800880BC *)obj)->unkB8 = *(SVECTOR *)at;
        ((EObj800880BC *)obj)->col = k->col;
        ((EObj800880BC *)obj)->unkC4 = k->unk6;
        ((EObj800880BC *)obj)->unkC6 = k->unk4;
        VectorNormalSS(dir, &v);
        if (k->spread != 0) {
            v.vx += (rand() & k->spread) - (k->spread >> 1);
            v.vy += (rand() & k->spread) - (k->spread >> 1);
            v.vz += (rand() & k->spread) - (k->spread >> 1);
        }
        ((EObj800880BC *)obj)->vel.vx = (v.vx * k->speed) >> 12;
        ((EObj800880BC *)obj)->vel.vy = (v.vy * k->speed) >> 12;
        ((EObj800880BC *)obj)->vel.vz = (v.vz * k->speed) >> 12;
        ((EObj800880BC *)obj)->unk26.pad = 0;
        ((EObj800880BC *)obj)->unk38 = func_800847A8(obj, &((EObj800880BC *)obj)->vel, &v, k->unk8, arg4,
                                                     &((EObj800880BC *)obj)->unk26);
        ((EObj800880BC *)obj)->vel.pad = 2;
        func_8004D04C(k->snd, at, 0x7F, 0);
    }
    return obj;
}

void func_80087310(EObj80088664 *o) {
    VolleyKind *k = &D_8008B938[o->kind];
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->h.life == 0) {
        if (o->unk2E == 0) {
            goto move;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        if (func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&d, (Obj8006C9D4 *)&o->unk28) == 0) {
        burst:
            if (o->unk2E == 0) {
                goto move;
            }
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80085948(0, (Obj8006C9D4 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk2E == 1) {
                if (k->n == 1) {
                    func_80085500(0, (Sub8004F1D4 *)&o->unk28, &o->unk30);
                } else {
                    func_8008569C(0, (SVECTOR *)&o->unk28, k->nspread, k->n, &o->unk30);
                }
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
            func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_80082284(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
            o->h.life = 0;
            goto move;
        }
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->vel, (Obj8006C9D4 *)&o->unk28);
    if (g != 0) {
        func_800860A4(g, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        goto burst;
    }
move:
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006DB54(o->h.area, (Sub8004F1D4 *)o);
    if (k->fx != 0) {
        func_800845F4(0, (uptr)o, D_8008BBB8[k->fxRow][0], D_8008BBB8[k->fxRow][1], 100, o->h.area, &k->col)
            ->unk12 = 0;
    }
    if (k->unk10 != 0) {
        o->unkB8++;
    }
    if (k->unk12 != 0) {
        o->unkBA += k->unk12;
    }
}

Obj80085500 *func_80087660(s32 arg0, Sub8004F1D4 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind) {
    VolleyKind *k = &D_8008B938[kind];
#ifdef AC_NATIVE
    Obj80085500 *obj = NULL;
#else
    Obj80085500 *obj;
#endif
    SVECTOR v;
    s32 i;

    for (i = 0; i < (s32)k->count; i++) {
        obj = func_80088B78(1);
        if (obj == &D_8008A978) {
            return obj;
        }
        func_80084410(obj, arg0, (uptr)arg1, -1);
        ((EObj80088664 *)obj)->kind = kind;
        ((EObj80088664 *)obj)->pos = *pos;
        ((EObj80088664 *)obj)->unk30 = k->unk20;
        ((EObj80088664 *)obj)->unk34 = k->unk24;
        ((EObj80088664 *)obj)->vel.pad = range / k->speed;
        obj->unk14 = func_80087310;
        obj->unk10 = 2;
        ((EObj80088664 *)obj)->unkB8 = k->unk6;
        ((EObj80088664 *)obj)->unkBA = k->unk4;
        ((EObj80088664 *)obj)->unkBC = 100;
        VectorNormalSS(dir, &v);
        if (k->spread > 0) {
            v.vx += (rand() & k->spread) - (k->spread >> 1);
            v.vy += (rand() & k->spread) - (k->spread >> 1);
            v.vz += (rand() & k->spread) - (k->spread >> 1);
        }
        ((EObj80088664 *)obj)->vel.vx = (v.vx * k->speed) >> 12;
        ((EObj80088664 *)obj)->vel.vy = (v.vy * k->speed) >> 12;
        ((EObj80088664 *)obj)->vel.vz = (v.vz * k->speed) >> 12;
        ((EObj80088664 *)obj)->unk2E = 0;
        ((EObj80088664 *)obj)->unk38 = func_800847A8(obj, &((EObj80088664 *)obj)->vel, &v, k->unk8, range,
                                                     (SVECTOR *)&((EObj80088664 *)obj)->unk28);
        if (k->fx != 0) {
            func_800845F4(0, (uptr)obj, D_8008BBB8[k->fxRow][0], D_8008BBB8[k->fxRow][1], 100,
                          ((EObj80088664 *)obj)->h.area, &k->col)->unk12 = 0;
        }
    }
    func_8004D04C(k->snd, arg1, 100, 0);
#ifdef AC_NATIVE
    return obj;
#endif
}

void func_8008792C(EObj80088C80 *o) {
    s32 kind = o->kind;
    MissileKind *k = &D_8008BBD8[kind];
    SVECTOR d;
    CVECTOR c0;
    CVECTOR c1;
    ShotRec t;
    SVECTOR v;
    s32 g;
    s32 n;
    s32 m;
    s32 i;
    s32 fx;

    if (kind < 6) {
        o->blink = o->blink == 0;
    }
    if (kind == 6) {
        o->col.r -= 4;
        o->col.g -= 4;
        o->col.b -= 4;
    }
    if (kind == 7) {
        o->col.r -= 12;
        o->col.g -= 12;
        o->col.b -= 12;
    }
    if (o->h.life == 0) {
        if (o->unk2E == 0) {
            goto move;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        if (func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&d, (Obj8006C9D4 *)&o->unk28) == 0) {
        burst:
            if (o->unk2E == 0) {
                goto move;
            }
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80085948(0, (Obj8006C9D4 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk2E == 1) {
                if (k->blast != 0) {
                    m = 5;
                    t = *(ShotRec *)&o->pos;
                    if (kind == 6) {
                        m = 0x11;
                    }
                    t.unk2 >>= 3;
                    t.unk4 >>= 2;
                    func_80086444(0, (Obj800825D4 *)&o->unk28, (s16 *)&t, m, 1);
                } else if (k->flash != 0) {
                    func_80084548(0, (Obj8008422C *)&o->unk28, 0x23, k->flash << 6, 0, o->h.area)->unk12 =
                        (((u32)o->unk30 >> 5) & 0x1F) - 2;
                }
                if (kind == 6) {
                    i = 15;
                    do {
                        v.vx = ((rand() << 6) >> 15) - 0x20;
                        v.vy = ((rand() * 40) >> 15) - 0x28;
                        v.vz = ((rand() << 6) >> 15) - 0x20;
                        func_80088A90((uptr)&o->unk28, &v);
                    } while (--i != -1);
                }
                func_8008569C(0, (SVECTOR *)&o->unk28, k->nspread, k->n, &o->unk30);
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006DB54(o->h.area, (Obj8008825C *)o);
            func_800860A4(o->unk38, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_80082284(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
            o->h.life = 0;
            goto move;
        }
    }
    g = func_8006C9D4(o->h.unk8, (uptr)o, (uptr)&o->vel, (Obj8006C9D4 *)&o->unk28);
    if (g != 0) {
        func_800860A4(g, (Obj8006C9D4 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_80082284(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Obj8006C9D4 *)&o->unk28);
        goto burst;
    }
move:
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006DB54(o->h.area, (Obj8008825C *)o);
    if (k->light != 0) {
        func_80056550(0, (void *)o, 0, o->h.area, 0xFFFF, k->lcol, k->light);
    }
    fx = kind == 6 ? 0x127 : 0x125;
    c0.r = c0.g = c0.b = 0x48;
    c1.r = c1.g = c1.b = 8;
    func_80086714((uptr)o, fx, k->angle, k->rate, k->life, &c0, &c1, k->jitter);
}

Obj80085500 *func_80087E08(s32 arg0, Sub8004F1D4 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind,
                           s32 arg6, SVECTOR *arg7) {
    MissileKind *k = &D_8008BBD8[kind];
    Obj80085500 *obj = func_80088B78(1);
    SVECTOR v;
    SVECTOR size;

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, arg0, (uptr)arg1, -1);
    if (kind < 6) {
        func_80084498((EObj800857EC *)obj, k->unk6, 0, arg7);
        ((EObj80088C80 *)obj)->blink = rand() & 1;
    } else {
        CVECTOR col = {0x80, 0x80, 0x80};

        size.vx = size.vy = size.vz = k->size;
        func_800844D8((EObj8008582C *)obj, k->unk6, arg7, &size, &col);
        ((EObj80088C80 *)obj)->h.unk11 = 1;
    }
    ((EObj80088C80 *)obj)->kind = kind;
    ((EObj80088C80 *)obj)->pos = *pos;
    ((EObj80088C80 *)obj)->vel.pad = range / k->speed;
    obj->unk14 = func_8008792C;
    ((EObj80088C80 *)obj)->unk30 = k->unk1C;
    ((EObj80088C80 *)obj)->unk34 = k->unk20;
    VectorNormalSS(dir, &v);
    ((EObj80088C80 *)obj)->vel.vx = (v.vx * k->speed) >> 12;
    ((EObj80088C80 *)obj)->vel.vy = (v.vy * k->speed) >> 12;
    ((EObj80088C80 *)obj)->vel.vz = (v.vz * k->speed) >> 12;
    ((EObj80088C80 *)obj)->unk2E = 0;
    ((EObj80088C80 *)obj)->unk38 = func_800847A8(obj, &((EObj80088C80 *)obj)->vel, &v, 0, range,
                                                 (SVECTOR *)&((EObj80088C80 *)obj)->unk28);
    func_8004D04C(k->snd, arg1, 100, 0);
#ifdef AC_NATIVE
    return obj;
#endif
}

void func_80088038(EObj80085948 *o) {
    if (--o->unk24.pad == 0) {
        o->h.life = 0;
    }
    o->h.pos.vx += o->unk24.vx;
    o->h.pos.vy += o->unk24.vy - ((rand() * 48) >> 15);
    o->h.pos.vz += o->unk24.vz;
    o->h.area = func_8006DB54(o->h.area, (Obj8008825C *)o);
    o->unkBC += o->unk1A;
    o->unkBE += o->unk1C;
    if (o->unk1E != 0) {
        o->col.r -= o->unk1E;
        o->col.g -= o->unk1E;
        o->col.b -= o->unk1E;
    }
}

Obj80085500 *func_80088130(Obj8008825C *arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    CVECTOR col = { 0x80, 0x80, 0x80, 0 };
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, (uptr)arg0, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBE = arg3 * 3;
    ((EObj80085948 *)obj)->unkBC = arg4;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = col;
    ((EObj80085948 *)obj)->unk24 = *(SVECTOR *)arg1;
    ((EObj80085948 *)obj)->unk24.pad = 12;
    ((EObj80085948 *)obj)->unk1A = arg2;
    ((EObj80085948 *)obj)->unk1C = arg3;
    ((EObj80085948 *)obj)->unk1E = arg5;
    obj->unk14 = func_80088038;
#ifdef AC_NATIVE
    return obj;
#endif
}

void func_8008825C(Obj8008825C *arg0) {
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
    arg0->unkE = func_8006DB54(arg0->unkE, arg0);
    func_80088130(arg0, &arg0->unk24, arg0->unk1A, arg0->unk1C, arg0->unk1E, arg0->unk20);
}

Obj80085500 *func_800882D4(uptr pos, SVECTOR *v, s32 pad, s32 kind) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj != &D_8008A978) {
        func_80084410(obj, 0, pos, -1);
        ((EffHead *)obj)->pos.pad = 1;
        ((EObj80085948 *)obj)->unk24 = *v;
        obj->unk14 = func_8008825C;
        ((EObj80085948 *)obj)->unk24.pad = pad;
        switch (kind) {
        case 1:
            ((EObj80085948 *)obj)->unk1C = 20;
            ((EObj80085948 *)obj)->unk1A = 1;
            ((EObj80085948 *)obj)->unk1E = 8;
            ((EObj80085948 *)obj)->unk20 = 0;
            func_8004D04C(0x34, (void *)pos, 0x78, 0);
            break;
        case 3:
            ((EObj80085948 *)obj)->unk1C = 14;
            ((EObj80085948 *)obj)->unk1E = 0x126;
            ((EObj80085948 *)obj)->unk1A = 0;
            ((EObj80085948 *)obj)->unk20 = 10;
            func_8004D04C(0x34, (void *)pos, 0x50, 0);
            break;
        }
    }
    return obj;
}

void func_80088404(Obj8008825C *arg0) {
    Obj8006C9D4 *hit;
    s16 *vel;
    s32 ret;

    if (arg0->unk12 < 2) {
        arg0->unk12 = 0;
        return;
    }
    vel = &arg0->unk1E;
    hit = (Obj8006C9D4 *)&arg0->unk24.unk2;
    ret = func_8006C9D4(arg0->unk8, (uptr)arg0, (uptr)vel, hit);
    if (ret != 0) {
        func_800860A4(ret, hit, arg0->unk34 & 0x3FF, (arg0->unk34 >> 10) & 0xFF, (arg0->unk34 >> 18) & 0x1F, 1);
        func_80082284(arg0->unk8, ret, &arg0->unk18, vel, hit);
        func_800860A4(arg0->unk38, hit, arg0->unk34 & 0x3FF, (arg0->unk34 >> 10) & 0xFF, (arg0->unk34 >> 18) & 0x1F, 1);
        func_80085500(0, &arg0->unk0, &arg0->unk30);
        arg0->unk12 = 0;
        return;
    }
    arg0->unk0.unk0 += arg0->unk1E;
    arg0->unk0.unk2 += arg0->unk20;
    arg0->unk0.unk4 += arg0->unk22;
    arg0->unkE = func_8006DB54(arg0->unkE, arg0);
}

Obj80085500 *func_80088550(Vec3s *p, s32 *a, s32 *b, uptr pos, SVECTOR *v, SVECTOR *w, s32 life) {
    Obj80085500 *obj = func_80088B78(1);
    s32 big;

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, pos, -1);
    big = (rand() >> 10) >= 30;
    func_80084498((void *)obj, big + 0x39, 0, w);
    if (big) {
        func_8004D04C(0x33, (void *)pos, 0x5A, 0x12C);
    }
    ((EObj800898A4 *)obj)->unk18 = *p;
    ((EObj800898A4 *)obj)->unk30 = *a;
    ((EObj800898A4 *)obj)->unk34 = *b;
    ((EObj800898A4 *)obj)->unk1E = *v;
    ((EffHead *)obj)->life = life;
    obj->unk14 = func_80088404;
    return obj;
}

void func_80088694(Obj8008825C *arg0) {
    arg0->unk0.unk0 += arg0->unk24.unk0;
    arg0->unk0.unk2 += arg0->unk24.unk2;
    arg0->unk0.unk4 += arg0->unk24.unk4;
    arg0->unkE = func_8006DB54(arg0->unkE, arg0);
    arg0->unkB8.unk0 = ((0xC0 - arg0->unk2A) & 3) + 0x11C;
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

Obj80085500 *func_8008872C(uptr pos, SVECTOR *v) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, pos, -1);
    obj->unk10 = 2;
    obj->unkB8 = 0x11C;
    obj->unkBA = 0x100;
    obj->unkBC = 100;
    obj->unk14 = func_80088694;
    ((EObj80089A80 *)obj)->unk24 = *v;
    ((EObj80089A80 *)obj)->unk24.pad = 4;
    return obj;
}

void func_800887F0(Obj8008825C *arg0) {
    if (arg0->unk2A < 0xF) {
        arg0->unkB8.b[0] -= 8;
        arg0->unkB8.b[1] -= 8;
        arg0->unkB8.b[2] -= 8;
    } else if (arg0->unkB8.b[0] < 0x70) {
        arg0->unkB8.b[0] += 8;
        arg0->unkB8.b[1] += 8;
        arg0->unkB8.b[2] += 8;
    }
    arg0->unk0.unk0 += arg0->unk24.unk0;
    arg0->unk0.unk2 += arg0->unk24.unk2;
    arg0->unk0.unk4 += arg0->unk24.unk4;
    arg0->unkE = func_8006DB54(arg0->unkE, arg0);
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

Obj80085500 *func_800888DC(uptr pos, SVECTOR *v, s32 pad) {
    Obj80085500 *obj = func_80088B78(0);
    CVECTOR col = { 0, 0, 0, 0 };

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, pos, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = (rand() & 1) + 0x118;
    ((EObj80085948 *)obj)->unkBE = 0xB00;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = col;
    obj->unk14 = func_800887F0;
    ((EObj80085948 *)obj)->unk24 = *v;
    ((EObj80085948 *)obj)->unk24.pad = pad;
    return obj;
}

void func_800889E0(Obj8008825C *arg0) {
    arg0->unk0.unk0 += arg0->unk24.unk0;
    arg0->unk0.unk2 += arg0->unk24.unk2;
    arg0->unk0.unk4 += arg0->unk24.unk4;
    arg0->unkE = func_8006DB54(arg0->unkE, arg0);
    arg0->unkBE += 2;
    arg0->unkB8.b[0] -= 2;
    arg0->unkB8.b[1] -= 4;
    arg0->unkB8.b[2] -= 4;
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

Obj80085500 *func_80088A90(uptr pos, SVECTOR *v) {
    Obj80085500 *obj = func_80088B78(0);

    if (obj == &D_8008A978) {
        return obj;
    }
    func_80084410(obj, 0, pos, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = 0x11B;
    ((EObj80085948 *)obj)->unkBE = 0x50;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = D_8008C488;
    ((EffHead *)obj)->unk11 = 1;
    obj->unk14 = func_800889E0;
    ((EObj80085948 *)obj)->unk24 = *v;
    ((EObj80085948 *)obj)->unk24.pad = 20;
    return obj;
}

Obj80085500 *func_80088B78(s32 arg0) {
    Elem8008223C *p;
    s32 i;

    p = D_801A60C4;
    i = 0x100;
    do {
        if (p->unk6 == -1) {
            return (Obj80085500 *)p;
        }
        p++;
    } while (--i != 0);
    if (arg0 == 1) {
        p = D_801A60C4;
        i = 0x100;
        do {
            void (*t)() = ((EffHead *)p)->tick;

            if (t == func_800841BC || t == func_80084100 || t == func_80088038 || t == func_800887F0) {
                return (Obj80085500 *)p;
            }
            p++;
        } while (--i != 0);
    }
    return &D_8008A978;
}

/* FDAT_202's func_8008A3B0 for this unit's two actors (and no areas): an actor's unk54 handler,
   given arg1 and the argument after it. */
void func_80088C28(Obj8007618C *arg0, s32 arg1, ...) {
    if ((s32 *)arg0 >= D_8019B550 && (s32 *)arg0 <= &D_8019B550[0x5C]) {
        if (((Actor *)arg0)->unk54 != NULL) {
#ifdef AC_NATIVE
            {
                va_list ap;
                uptr a2;
                va_start(ap, arg1);
                a2 = va_arg(ap, uptr);
                va_end(ap);
                ((Actor *)arg0)->unk54(arg0, arg1, a2);
            }
#else
            ((Actor *)arg0)->unk54(arg0, arg1, (&arg1)[1]);
#endif
        }
    }
}

/* func_80088C28 with the two arguments after arg1. */
void func_80088C8C(Obj8007618C *arg0, s32 arg1, ...) {
    if ((s32 *)arg0 >= D_8019B550 && (s32 *)arg0 <= &D_8019B550[0x5C]) {
        if (((Actor *)arg0)->unk54 != NULL) {
#ifdef AC_NATIVE
            {
                va_list ap;
                uptr a2, a3;
                va_start(ap, arg1);
                a2 = va_arg(ap, uptr);
                a3 = va_arg(ap, uptr);
                va_end(ap);
                ((Actor *)arg0)->unk54(arg0, arg1, a2, a3);
            }
#else
            ((Actor *)arg0)->unk54(arg0, arg1, (&arg1)[1], (&arg1)[2]);
#endif
        }
    }
}

void func_80088CF4(void) {
}

void func_80088CFC(s32 arg0) {
    if (arg0 != 0) {
        D_80031A94[arg0]++;
    }
}

/* A mission script's map command on n areas from idx: 1 clears byte 6 of each area's list, 4 sets
   the timer (func_80089310, 0x100 or by arg4 0x200 / 0x80) to idx * 22, 5 and 6 count idx
   (func_80088CFC) and start func_8004BF6C (0x80 / 0x100) unless it runs, 7 only counts, 9 returns
   D_8019B484's third handler on idx, 10 runs each held area's second handler with 0x8200 + arg4;
   1 otherwise. The first case's area is found by a shifted byte offset: as a variable index the
   symbol would be loaded into a register (and out of the loop), where retail keeps it in the
   address. func_80088CF4 and func_80089310 are called without prototypes, as retail passes the
   bytes unconverted. */
s32 func_80088D2C(u8 cmd, u8 n, u16 idx, u8 arg3, u8 arg4) {
    s32 s;
    Area *a;

    switch (cmd) {
    case 1:
        ((void (*)())func_80088CF4)(arg3);
        while (n-- != 0) {
            ((u8 *)((Area *)((u8 *)D_801C40F0 + (idx << 6)))->unk38)[6] = 0;
            idx++;
        }
        return 1;
    case 4:
        s = 0x100;
        ((void (*)())func_80088CF4)(n);
        switch (arg4) {
        case 1:
            s = 0x200;
            break;
        case 2:
            s = 0x80;
            break;
        }
        ((void (*)())func_80089310)(idx * 22, s, arg3);
        D_8019B494 = idx * 22;
        return 1;
    case 5:
        if (D_8019B490 == 0) {
            ((void (*)())func_80088CF4)(n);
            func_80088CFC(idx);
            func_8004BF6C(0x80);
        }
        return 1;
    case 6:
        if (D_8019B490 == 0) {
            ((void (*)())func_80088CF4)(n);
            func_80088CFC(idx);
            func_8004BF6C(0x100);
        }
        return 1;
    case 7:
        ((void (*)())func_80088CF4)(n);
        func_80088CFC(idx);
        return 1;
    case 9:
        return ((s32 (* __ptr32 *)())D_8019B484)[2](idx);
    case 10:
        ((void (*)())func_80088CF4)(arg3);
        while (n-- != 0) {
            a = (Area *)&D_801C40F0[idx];
            if (a->ops != NULL && ((void (* __ptr32 *)())a->ops)[1] != NULL) {
                ((void (* __ptr32 *)())a->ops)[1](a, arg4 + 0x8200, 0);
            }
            idx++;
        }
        return 1;
    }
    return 1;
}

void func_80088F84(void) {
    void * __ptr32 *pp = (void * __ptr32 *)&D_801DC0F0;
    u32 top;

    D_801C40C8 = func_80072A98();
    D_801C40CA = 1200;
    D_801C40D8 = 0xFF;
    top = (u32)*pp;
    *pp = NULL;
    D_80048614 = 0;
    D_801C40E0 = (top + 3) & ~3;
}

void func_80088FF0(Elem8006DC20 *arg0, s32 arg1) {
    Obj80088FF0 *obj;

    obj = (Obj80088FF0 *)arg0;
    if ((s32 *)arg0 >= D_8019B550 && (s32 *)arg0 <= &D_8019B550[0x5C]) {
        if (obj->unk54 != NULL) {
            obj->unk54(obj, arg1);
        }
    } else if (arg0 >= D_801C40F0 && arg0 <= &D_801C40F0[D_801DC0F4 - 1]) {
        if (arg0->unk2C != NULL && arg0->unk2C->unk4 != NULL) {
            arg0->unk2C->unk4(arg0, arg1, 0);
        }
    }
}

s32 func_800890A4(s32 arg0, SVECTOR *dir) {
    s32 any = 0;
    Target *t = D_801DC0FC;
    Area *last = NULL;
    Area *a;
    TargetFace *o;
    SVECTOR v;
    s32 took;

    for (; t->obj != NULL; t++) {
        a = t->unk4;
        if (a != last) {
            took = 0;
        }
        if (took == 0) {
            o = (TargetFace *)t->obj;
            if ((o->kind & 7) == 2 || (o->kind & 7) == 3) {
                func_8001380C(dir, &v, -a->unk16 & 3);
                if (o->nx * v.vx + o->nz * v.vz <= 0xDDAFFF) {
                    continue;
                }
            }
            if (a->ops != NULL && ((AreaOps *)a->ops)->offer != NULL) {
                took = ((AreaOps *)a->ops)->offer(a, arg0, t);
            } else {
                took = 0;
            }
            any |= took;
            last = a;
        }
    }
    return any;
}

/* Tests the way ahead of pos along rot's heading (a 0xC8 by 0x23F box query, func_80070398, from
   125/2048 of the heading's vector on), then func_800890A4 with the heading. */
s32 func_8008920C(SVECTOR *pos, SVECTOR *rot) {
    SVECTOR p;
    SVECTOR v;
    SVECTOR hit;
    SVECTOR d;

    func_80014728(rot->vy, &v);
    p.vx = pos->vx + ((v.vx * 125) >> 11);
    p.vz = pos->vz + ((v.vz * 125) >> 11);
    p.vy = pos->vy;
    d = v;
    v.vx >>= 5;
    v.vz >>= 5;
    func_80070398(&p, 0xC8, 0x23F, &v, &hit, -1, 7);
    return func_800890A4(0x8100, &d);
}

void func_80089310(s16 arg0, s16 arg1, s8 arg2) {
    D_8019B494 = arg0;
    D_801C40CE = arg1;
    D_801C40CC = arg2;
}

void func_80089330(s32 arg0) {
    u8 val;

    if (arg0 < 0x15) {
        if (arg0 == 0x14) {
            D_801A3E2B = 0;
            return;
        }
        D_801A3E2B = 2;
        val = (((0x14 - arg0) << 8) - 0xA) / 20;
        D_801A3E2A = val;
        D_801A3E29 = val;
        D_801A3E28 = val;
    }
}

void func_800893A4(void) {
    if (D_8019B492 == 0x2C) {
        D_8019B48C &= ~0x1400;
        if (D_80039C5D != 0xFF) {
            func_8004DD34(D_80039C5D);
        }
    } else {
        D_8019B48C |= 0x1400;
    }
}

void func_80089420(void) {
    u8 level;

    if (D_8019B490 < 0x16) {
        D_801A3E2B = 2;
        if (D_8019B490 < 3) {
            D_801A3E2A = 0xFF;
            D_801A3E29 = 0xFF;
            D_801A3E28 = 0xFF;
            return;
        }
        level = ((0x16 - D_8019B490) << 8) / 20;
        D_801A3E2A = level;
        D_801A3E29 = level;
        D_801A3E28 = level;
    }
}

/* Ends the mission's camera: flag 0x10000 off, input held (0x400), the look turned back to centre. */
void func_800894B4(void) {
    s16 r;
    s32 *f;

    D_801A3D94 = 0;
    *(s32 *)((u8 *)D_80039D30 + 0x254) &= ~0x10000;
    f = &D_8019B48C;
    *f |= 0x400;
    r = func_800132CC(*(s16 *)((u8 *)D_80039D18 + 0x220), 0, 8);
    *(s16 *)((u8 *)D_80039D18 + 0x220) = r;
    if (r > 0x800) {
        *(s16 *)((u8 *)D_80039D18 + 0x220) = r - 0x1000;
    }
    *(s16 *)((u8 *)D_80039D18 + 0x222) = 0;
    func_80089420();
}

void func_80089558(void) {
    if (D_8019B492 < 0x2D) {
        func_800893A4();
    }
    if (D_8019B490 != 0) {
        func_800894B4();
    }
}

void func_800895A4(void) {
    s32 sp10[8];

    MulRotMatrix(sp10);
}

#ifdef AC_NATIVE
void Ac1_ResetFdat203State(void) {
    g_fdat203_subframe = 0;
    g_fdat203_flush_sfx = 1;
    g_fdat203_end_tick = 1;
    g_fdat203_vsync_mode = 0;
    g_fdat203_compass_preupdated = 0;
    g_fdat203_rb_active = 0;
    g_fdat203_resim = 0;
    memset(&g_fdat203_rb_local_in, 0, sizeof(g_fdat203_rb_local_in));
    memset(&g_fdat203_rb_remote_in, 0, sizeof(g_fdat203_rb_remote_in));
    memset(g_fdat203_walk_speed_q8, 0, sizeof(g_fdat203_walk_speed_q8));
    memset(g_fdat203_walk_analog, 0, sizeof(g_fdat203_walk_analog));
    Ac1Interp_Reset(&g_fdat203_interp);
}
#endif
