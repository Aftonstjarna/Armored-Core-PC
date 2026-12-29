#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat016.h"

/* Starts a fall: arms arg5 as the 0xC0 handler, sets the motion (func_8004E98C with arg1, or just unkC = arg2), projects
   arg4 / 64 (func_8004E06C) and, when the probe from the actor's position (func_80074CA0) hits, tells the message
   callback 4 and keeps in arg4 each axis the probe cut by more than 6 (y by more than 32, or always while above its
   floor); then func_8004DFF8 applies the step. */
void func_801C5384(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)()) {
    MsnVec v;
    MsnVec r;
    MsnVec out;
    s32 n;
    s32 m6;
    s32 m8;

    func_80076548(arg0, 0xC0, arg5);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        arg0->unk64.unkC = arg2;
    }
    m6 = arg0->unk64.unk6;
    m8 = arg0->unk64.unk8;
    v.unk0 = (s16)arg4[0] >> 6;
    v.unk2 = (s16)arg4[1] >> 6;
    v.unk4 = (s16)arg4[2] >> 6;
    n = func_8004E06C(&v, &r, m6, m8, arg0->unk64.unk4);
    v = r;
    if (func_80074CA0(arg0, &arg0->unk8, &out, &r) != 0) {
        if (arg0->unk54 != NULL) {
            arg0->unk54(arg0, 4);
        }
        if (((v.unk0 - r.unk0) >= 0 ? (v.unk0 - r.unk0) : -(v.unk0 - r.unk0)) > 6) {
            arg4[0] = (r.unk0 << 6) / n;
        }
        if (((v.unk4 - r.unk4) >= 0 ? (v.unk4 - r.unk4) : -(v.unk4 - r.unk4)) > 6) {
            arg4[2] = (r.unk4 << 6) / n;
        }
        if ((r.unk2 >= 0 ? r.unk2 : -r.unk2) > 0x20 || (s16)arg0->unk2C >= arg0->unk8.unk2 + (arg0->unk2A >> 1)) {
            arg4[1] = (r.unk2 << 6) / n;
        }
    }
    func_8004DFF8(&arg0->unk64, n, &r);
}

/* A fall's step (the 0xC0 handler): bobs (func_800784F8); in mode 0x81 it rises for unkD2 frames, then clears flag
   0x10; once down (unk40 0xFF) it turns and sinks by 0x80 to -0xA00 while over the ground probe or rising fast, else
   rises 0x100 up to 0x2580; in mode 0 it drifts along its heading (flag 4 toggled, speed capped at 0x2580); then the
   trail (func_8004C98C) and the state callback once the move is done. */
void func_801C55C0(MsnActor *arg0) {
    MsnVec v;
    s16 n;
    u16 t;
    s16 d;
    s32 spd;

    func_800784F8(arg0, 0x190, 0x12C, 0x1F4);
    if (arg0->unk3C == 0x81) {
        n = arg0->unkD2;
        if (n != 0) {
            arg0->unkD2 = n - 1;
            goto rise;
        }
        arg0->unk36 &= 0xFFEF;
    }
    if (arg0->unk40 == 0xFF) {
        func_80075FC0(arg0);
        func_80075BC0(arg0, &v);
        if (v.unk2 <= 0 || (s16)arg0->unkCE > 0x4B0) {
            t = arg0->unkCE - 0x80;
            arg0->unkCE = t;
            if ((s16)t < -0xA00) {
                *(s16 *)&arg0->unkCE = -0xA00;
            }
            goto drift;
        }
    }
rise:
    t = arg0->unkCE + 0x100;
    arg0->unkCE = t;
    if ((s16)t >= 0x2581) {
        arg0->unkCE = 0x2580;
    }
drift:
    if (arg0->unk3C == 0) {
        arg0->unk15C ^= 4;
        func_80014728(arg0->unk10.unk2, &v);
        v.unk0 = v.unk0; /* retail reloads and stores both: a scale by 1 that left only the copy */
        v.unk4 = v.unk4;
        arg0->unkCC += v.unk0;
        d = arg0->unkD0 + v.unk4;
        arg0->unkD0 = d;
        spd = (s16)arg0->unkCC * (s16)arg0->unkCC + d * d;
        if (spd > 0x2580 * 0x2580) {
            spd = SquareRoot0(spd);
            arg0->unkCC = (s16)arg0->unkCC * 0x2580 / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * 0x2580 / spd;
        }
    } else {
        arg0->unk15C &= ~4;
    }
    func_8004C98C(0x88, D_801A5DC0->unk1000, &arg0->unk8, &arg0->unkCC, 100, 11000, 12000, 0, 50);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* A flyer's state callback: (in mode 0x10 its own mode) state 0 falls (func_801C5384) by the ground's slope under it
   (func_80075BC0, func_80014AE4) against its heading: flat (0), sideways (1, 2) or forward/back (3, 4); 0x81 replays
   the current motion's fall; then the state becomes its mode unless flag 0x10 is set. */
void func_801C5844(MsnActor *arg0, s32 arg1) {
    MsnVec v;
    MsnVec r;
    s32 s;
    s32 k;
    s16 x;
    s16 y;

    s = arg1;
    if (arg0->unk36 & 0x10) {
        s = arg0->unk3C;
    }
    func_80078598((Obj801C52C0 *)arg0);
    switch (s) {
    case 0:
        func_80075BC0(arg0, &v);
        func_80014AE4(v.unk0, v.unk2, v.unk4, &r);
        if (r.unk0 > 0x800) {
            r.unk0 -= 0x1000;
        }
        r.unk2 -= arg0->unk10.unk2;
        if (r.unk2 > 0x800) {
            r.unk2 -= 0x1000;
        }
        x = r.unk0 >= 0 ? r.unk0 : -r.unk0;
        y = r.unk2 >= 0 ? r.unk2 : -r.unk2;
        if (x < 0x20 && y < 0x40) {
            k = 0;
        } else if (x > y) {
            k = 1;
            if (r.unk0 > 0) {
                k = 2;
            }
        } else {
            k = 4;
            if (r.unk2 > 0) {
                k = 3;
            }
        }
        func_801C5384(arg0, k, 1, 0x200, &arg0->unkCC, func_801C55C0);
        break;
    case 0x81:
        func_801C5384(arg0, arg0->unk64.unk0, 0, 0x200, &arg0->unkCC, func_801C55C0);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = s;
    }
}

/* A flyer's aim: from the muzzle (func_800745D0), a cast at the link (func_80073C2C, range 10000) that hits leads the
   hit point by its motion since the last hit (kept at 0x108, func_80015258) and sets the motion's aim from it; returns
   1. Otherwise the default aim (D_80039C78) and 0. */
s32 func_801C59F8(Obj801C52C0 *arg0) {
    MsnHit hit;
    MsnVec a;
    MsnVec d;
    MsnVec o1;
    MsnVec o2;
    MsnActor *p = (MsnActor *)arg0;

    if (func_800745D0(p, &a, 0, 0, 1, 1) != 0
        && func_80073C2C(p->unk48, &a, p->unk10.unk2, 0, 0, p->unk36, 10000, -0x80, 0x400, -0x400, 0x400, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        d.unk0 = hit.unk10.unk0 - ((MsnVec *)&p->unk108)->unk0;
        d.unk2 = hit.unk10.unk2 - ((MsnVec *)&p->unk108)->unk2;
        d.unk4 = hit.unk10.unk4 - ((MsnVec *)&p->unk108)->unk4;
        *(MsnVec *)&p->unk108 = hit.unk10;
        func_80015258(&a, &p->unk10, 900, &hit.unk10, &d, &o1, &o2, 3);
        p->unk64.unk12 = o2.unk0;
        p->unk64.unk14 = -o2.unk2;
        return 1;
    }
    *(MsnVec *)&p->unk64.unk12 = *(MsnVec *)D_80039C78;
    return 0;
}

void func_801C5B7C(Obj801C52C0 *arg0) {
    Sub801C5B7C *sub;

    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801CDC20) != 0) {
            func_80078E1C(arg0);
        }
        if (D_801A5DC4 & 3) {
            func_80086F20(0, &arg0->unk8, 0x29, 0x50, (rand() & 3) + 6, D_80039C78, D_8019F52E, D_801CDC44, D_801CDC48)->unk12 = 0x14;
        }
    } else if (func_801C59F8(arg0) != 0) {
        if ((*(s32 *)&arg0->unk3C & 0xFFFF00) == 0xC000) {
            if (rand() < 0xA3E) {
                arg0->unk3E = 5;
            }
        } else if (arg0->unk3F == 0) {
            sub = arg0->unk0;
            func_80077B78(arg0, 0x17, sub->unk1C, sub->unk20, D_801CDC4C, 1, 0, 1);
            arg0->unk3F = 1;
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xB4;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk15C |= 1;
            arg0->unk3E--;
        } else {
            arg0->unk3F--;
        }
    }
}

void func_801C5D24(Obj801C52C0_fdat000 *arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = arg2 - func_80014D78(1000);
    func_800759A4(arg0, arg1, (u8 *)&vec);
}

void func_801C5DA0(uptr arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = arg2 - func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C5E14(uptr arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = arg2 - func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

INCLUDE_RODATA("asm/USA/fdat016/nonmatchings/fdat016", D_801C4B40);

/* A flyer's message handler (unk54). 4: lands (func_80078598, back to its floor height unk2C) unless down; 1-2: restarts
   its clock and picks a fall at once; 0x8100 and 5: nothing; others probe its next step (func_800705D8, the knock-back
   / 16) and fall 500 lower when blocked. Unless busy (unk42) it picks a fall at random: 6 in 64 drift (func_801C5D24),
   2 dive (func_801C5DA0), 2 swerve (func_801C5E14). */
s32 func_801C5E88(MsnActor *arg0, s32 arg1, ...) {
    s32 seg[6];
    MsnVec out;
    s32 h;
    s32 k;

    func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 4:
        if (arg0->unk40 != 0xFF) {
            func_80078598((Obj801C52C0 *)arg0);
            if (arg0->unk2E != 0x7FFF && (s16)arg0->unk2C != 0x7FFF) {
                arg0->unk8.unk2 = arg0->unk2C;
            }
            arg0->unk40 = 0;
        }
        break;
    case 1 ... 2:
        arg0->unk42 = 0;
        arg0->unk44 = func_80073904();
        k = rand() & 0xF;
        goto pick;
    case 5:
        return 0;
    default:
        seg[0] = arg0->unk8.unk0;
        seg[3] = arg0->unk8.unk0 + ((s16)arg0->unkCC >> 4);
        seg[1] = arg0->unk8.unk2;
        seg[4] = arg0->unk8.unk2 + ((s16)arg0->unkCE >> 4);
        seg[2] = arg0->unk8.unk4;
        seg[5] = arg0->unk8.unk4 + ((s16)arg0->unkD0 >> 4);
        h = func_800705D8(seg, &out, 6) != 0 ? -500 : 0;
        break;
    }
    if (arg0->unk42 != 0) {
        return 0;
    }
    k = rand() & 0x3F;
pick:
    switch (k) {
    case 0 ... 5:
        func_801C5D24((Obj801C52C0_fdat000 *)arg0, 0, h);
        return 0;
    case 8 ... 9:
        func_801C5DA0((uptr)arg0, 0, h);
        return 0;
    case 10 ... 11:
        func_801C5E14((uptr)arg0, 0, h);
        break;
    }
    return 0;
}

/* A hit callback: a shot with a kind knocks the actor down (mode 0x81) along the knock-back (func_80075798, scaled by
   64) into fall 1-4 for the hit's side (func_801C5384, func_801C55C0); at full strength it takes the hit
   (func_80075418, 0xFA), else the hit counts into unkD2. */
void func_801C6080(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    s32 k;
    s32 n;

    if (arg1->unk4 != 0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        n = func_80075798(arg0, arg1, arg2, arg3, 0xF33, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        switch (((n - 0x200) & 0xFFF) >> 10) {
        case 0:
            k = 2;
            break;
        case 1:
            k = 4;
            break;
        case 2:
            k = 1;
            break;
        case 3:
            k = 3;
            break;
        }
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_801C5384(arg0, k, 0, 0x200, &arg0->unkCC, func_801C55C0);
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0xFA, -1);
        arg0->unkD2 = -1;
    } else {
        arg0->unkD2 = func_80075750(arg0, arg4);
    }
}

/* Starts a flyer: flag 2, its state, message, step and hit callbacks, the motion's chain cleared, its strength x4, at
   rest (D_80039C78 into the knock-back), not busy, the clock; tells the message callback 0 and the state callback its
   state. */
void func_801C61F8(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C5844;
    arg0->unk54 = func_801C5E88;
    arg0->unk58 = func_801C5B7C;
    arg0->unk5C = func_801C6080;
    arg0->unk64.unk18 = 0;
    arg0->unk164 *= 4;
    *(MsnVec *)&arg0->unkCC = *(MsnVec *)D_80039C78;
    arg0->unk42 = 0;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* A carrier's step: while it burns down (unk40, from 0xFF placed) it smokes every other frame and shakes its area
   (func_80086854, func_800873F8); at 0 it bursts, leaves its node standing where it was (unkFF) and goes down with its
   area (func_80078E1C, func_8006D39C). Its drive by phase (unk42): 0 spins up from its load (unk10A), 1 waits 440
   frames, 2 runs at up to 40 a frame every other frame (going down off the map), 3 slows; while it moves it steps its
   area along its heading (func_80014728, func_80072548), follows it, spends its load and sounds every 800. */
void func_801C62CC(arg0)
    Car801C62CC *arg0;
{
    MsnArea *a;
    MsnNode *n;
    Mover801C62CC *t;
    u8 unused[8];
    MsnVec p;

    if (arg0->unk40 != 0xFF) {
        a = &D_801D0B68[arg0->unkFC];
        if (arg0->unk40 == 0) {
            func_800869F0(0, &arg0->unk8, 400, 8, D_801CDC6C);
            func_800873F8((MsnActor *)a, &arg0->unk8, 0x1E, 0x14, 0x28, 0);
            n = &gMsnNodes[arg0->unkFF];
            n->unk1C &= 0x7FFF;
            n->unk0 = arg0->unk8.unk0;
            n->unk2 = arg0->unk8.unk2;
            n->unk4 = arg0->unk8.unk4;
            n->unkA = arg0->unk10.unk2;
            n->unkE = func_8006E6B4(0, &arg0->unk8);
        down:
            func_80078E1C((Obj801C52C0 *)arg0);
            func_8006D39C((Obj801C730C *)a);
            return;
        }
        if (arg0->unk40 & 1) {
            p.unk0 = arg0->unk8.unk0 + func_80014D78(800) - 400;
            p.unk4 = arg0->unk8.unk4 + func_80014D78(800) - 400;
            p.unk2 = arg0->unk8.unk2 - func_80014D78(200);
            func_80086854(0, &p, D_801CDC70);
            func_800873F8((MsnActor *)a, &arg0->unk8, 0x1E, 10, 5, 0);
        }
        arg0->unk40--;
    }
    switch (arg0->unk42) {
    case 0:
        if (arg0->unk10A <= 0) {
            arg0->unk42 = 1;
            arg0->unk108 = 0;
            arg0->unk10C = 0x1B8;
        } else if (arg0->unk10A < 0x800) {
            arg0->unk108 = ((arg0->unk10A + 0x33) * 5) >> 8;
        }
        arg0->unk10C++;
        break;
    case 1:
        if (--arg0->unk10C == 0) {
            arg0->unk42 = 2;
        }
        break;
    case 2:
        if ((u16)(arg0->unk8.unk0 + 30000) > 60000 || (u16)(arg0->unk8.unk4 + 30000) > 60000) {
            a = &D_801D0B68[arg0->unkFC];
            goto down;
        }
        if (arg0->unk10C++ & 1) {
            if (++arg0->unk108 > 40) {
                arg0->unk108 = 40;
            }
        }
        break;
    case 3:
        arg0->unk108 -= 2;
        if (arg0->unk108 < 0) {
            arg0->unk108 = 0;
        }
        break;
    }
    if (arg0->unk108 > 0) {
        a = &D_801D0B68[arg0->unkFC];
        arg0->unk10A -= arg0->unk108;
        t = (Mover801C62CC *)a->unk2C;
        func_80014728(arg0->unk10.unk2, &t->unk8);
        t->unk8.unk0 = (t->unk8.unk0 * arg0->unk108) >> 12;
        t->unk8.unk4 = (t->unk8.unk4 * arg0->unk108) >> 12;
        func_80072548(a);
        arg0->unk8.unk0 = a->unk10;
        arg0->unk8.unk4 = a->unk14;
        arg0->unk10E -= arg0->unk108;
        if (arg0->unk10E <= 0) {
            arg0->unk10E += 800;
            func_8004CC30(0x8B, 0, (Sub801C52D0 *)&arg0->unk8, 0x78, 12000, 13000, 0);
        }
    }
}

/* FDAT_016's carrier step with its ram attack: runs the carrier (func_801C62CC); while it moves, finds an actor
   250 ahead along its heading (func_8006D5BC) and hits it (func_800835E8, D_801CDC74) towards its centre; plays
   sound 0x8C at phase 0 frame 0x16 or phase 1 frame 0x42, message 5 at phase 1 frame 0x6E, and its engine (0x8A). dx and dz are
   uninitialised locals retail takes abs() of and drops; a dead closing test at the end keeps them live (s2, s3), the
   always-false `(u8)ex & 0x100` test keeps func_800835E8's argument moves down at its call, and the heading call
   written in both arms of a dead `dx < dz` (merged by jump2) ends CSE's path so &v is rebuilt at each call. */
void func_801C66DC(Car801C62CC *arg0) {
    MsnVec p;
    MsnVec v;
    MsnActor *t;
    s16 *q;
    s32 dx;
    s32 dz;
    s32 z;
    s32 ex;
    s32 ez;

    func_801C62CC(arg0);
    if (arg0->unk108 > 0) {
        if (dx < dz) {
            func_80014728(arg0->unk10.unk2, &v);
        } else {
            func_80014728(arg0->unk10.unk2, &v);
        }
        p.unk0 = arg0->unk8.unk0 + ((v.unk0 * 625) >> 12);
        p.unk4 = arg0->unk8.unk4 + ((v.unk4 * 625) >> 12);
        p.unk2 = arg0->unk8.unk2;
        t = func_8006D5BC((MsnActor *)arg0, &p, 250, 250);
        if (t != NULL) {
            q = func_80074280(t);
            ex = q[0] - arg0->unk8.unk0;
            dx = abs(dx);
            ez = q[2] - arg0->unk8.unk4;
            dz = abs(dz);
            if ((u8)ex & 0x100) {
                ex = 0;
            }
            v.unk0 = ex;
            v.unk4 = ez;
            func_800835E8(0, t, &D_801CDC74, &v, &arg0->unk8);
        }
    }
    if ((arg0->unk42 == 0 && arg0->unk10C == 0x16) || (arg0->unk42 == 1 && arg0->unk10C == 0x42)) {
        func_8004CC30(0x8C, 0, (Sub801C52D0 *)&arg0->unk8, 0x7F, 60000, 0x101D0, 0);
    }
    if (arg0->unk42 == 1 && arg0->unk10C == 0x6E) {
        func_800529F0(0, 0, 5);
    }
    z = dx;
    if (dx < dz) {
        z = dz;
    }
    z = 0;
    func_8004CC30(0x8A, (u8 *)D_801A5DC0 + 0x1000, (Sub801C52D0 *)&arg0->unk8, 0x78, 16000, 17000, arg0->unk108 - 0x28 + z);
}

void func_801C68E4(void) {
    func_801C62CC();
}

/* A hit callback: at full strength the actor takes state 3 and, leading its group (unk40 0xFF), so do the actors of the
   unkFE records after its own; then the hit is handed on to func_80075418. */
void func_801C6904(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnRec *r;
    s32 i;

    if (arg0->unk160 == 0) {
        arg0->unk42 = 3;
        if (arg0->unk40 == 0xFF) {
            r = (MsnRec *)arg0->unk0 + 1;
            for (i = arg0->unkFE; --i != -1; r++) {
                if (r->unk0 == 1) {
                    gMsnActors[r->unk1].unk42 = 3;
                }
            }
        }
        func_80075418(arg0, arg1, arg4, 0x64, -1);
    }
}

/* Starts one of FDAT_016's actors: its slot into its area's lift record, state 0, counters 0x28 and the group's x1250. */
void func_801C69BC(Obj801C6A60 *arg0) {
    Act801C69BC *a = (Act801C69BC *)arg0;

    D_801D0B68[a->unkFC].unk2C->unk10 = (MsnActor *)a - gMsnActors;
    a->unk36 = 1;
    a->unk108 = 0x28;
    a->unk6A = 0xFA;
    a->unk6C = 0xFA;
    a->unk50 = 0;
    a->unk54 = 0;
    a->unk10C = 0;
    a->unk42 = 0;
    a->unk32 |= 5;
    a->unk10A = a->unk100;
    a->unk10E = a->unkFE * 1250;
}

void func_801C6A60(Obj801C6A60 *arg0) {
    func_801C69BC(arg0);
    arg0->unk58 = func_801C66DC;
    arg0->unk5C = func_801C6904;
}

void func_801C6AA0(Obj801C6A60 *arg0) {
    func_801C69BC(arg0);
    arg0->unk58 = func_801C68E4;
    arg0->unk5C = func_801C6904;
}

void func_801C6AE0(Obj801C6A60 *arg0) {
    arg0->unk36 = 0x102;
    arg0->unk108 = D_801CDC7C;
    func_801CDBD4((Obj801C52C0 *)arg0);
}

void func_801C6B10(MsnActor *arg0) {
    MsnVec v;
    MsnVec unused; /* retail's frame has 8 bytes here nothing touches */
    MsnRideStep *st;
    MsnTarget *t;
    u8 *tbl;
    s32 spd;
    s32 clb;
    s32 q;

    if (arg0->unk40 != 0xFF) {
        t = func_8006D4BC(1);
        if (t != NULL) {
            arg0->unk2E = t->unkC.unk2;
        } else {
            arg0->unk2E = 0x7FFF;
        }
        arg0->unk8.unk2 += 50;
        if (arg0->unk8.unk2 >= (s16)arg0->unk2C) {
            arg0->unk40 = 0;
        }
        if (func_800754D0((void *)arg0, D_801CE2A0) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801CE1C0[++arg0->unk42];
        arg0->unk44 = st->unk8;
        if (st->unkB != 0xFF) {
            switch (D_8019F518) {
            case 6:
                tbl = D_801CE2C8;
                break;
            case 8:
                tbl = D_801CE2CC;
                break;
            case 21:
                tbl = D_801CE2D0;
                break;
            case 26:
                tbl = D_801CE2D4;
                break;
            case 36:
                tbl = D_801CE2D8;
                break;
            default:
                tbl = D_801CE2C4;
                break;
            }
            func_800529F0(0, 0, tbl[st->unkB]);
        }
        if (st->unkE != 0) {
            func_8004D178(st->unkE, 0, 0x7F, 0x7F, 0);
        }
    } else {
        st = &D_801CE1C0[arg0->unk42];
    }
    func_80014728(arg0->unk10.unk2, &v);
    spd = (st[-1].unk4 - st->unk4) * (u16)arg0->unk44 / st->unk8 + st->unk4;
    arg0->unk8.unk0 += (v.unk0 * spd) >> 12;
    arg0->unk8.unk4 += (v.unk4 * spd) >> 12;
    q = (st[-1].unk2 - st->unk2) * (u16)arg0->unk44 / st->unk8;
    clb = st->unk2 + q;
    arg0->unk8.unk2 += clb;
    arg0->unk10.unk6 = func_8006E6B4(arg0->unk10.unk6, &arg0->unk8);
    func_8004CC30(0x85, (u8 *)D_801A5DC0 + 0x1000, &arg0->unk8, (st[-1].unkC - st->unkC) * (u16)arg0->unk44 / st->unk8 + st->unkC,
                  13000, 14000, (st[-1].unkD - st->unkD) * (u16)arg0->unk44 / st->unk8 + st->unkD);
    D_801A5DC8_v = 1;
    t = func_80075030(arg0, 0x1800);
    if (t != NULL) {
        arg0->unk2C = t->unkC.unk2;
        arg0->unk30 = t->unk4 - (MsnArea *)D_801D0B68;
    } else {
        arg0->unk2C = 0x7FFF;
        arg0->unk30 = -1;
    }
    D_801A5DC8_v = 0;
    switch (st->unkF) {
    case 0:
        func_8004E98C((void *)&arg0->unk64, 0, 0, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 1:
        func_8004E98C((void *)&arg0->unk64, 1, 1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 2:
        func_8004E98C((void *)&arg0->unk64, 1, -1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 3:
        func_8004E98C((void *)&arg0->unk64, 2, 1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004D178(0x86, (s32)((u8 *)D_801A5DC0 + 0x1100), 0x7F, 0x7F, 0);
        }
        break;
    case 4:
        func_8004E98C((void *)&arg0->unk64, 2, -1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004D178(0x86, (s32)((u8 *)D_801A5DC0 + 0x1100), 0x7F, 0x7F, 0);
        }
        break;
    }
    switch (st->unkA) {
    case 0:
        gMsnActors[0].unk8.unk0 = arg0->unk8.unk0;
        *(s16 *)&arg0->unk108 = gMsnActors[0].unk8.unk2 = arg0->unk8.unk2;
        gMsnActors[0].unk8.unk4 = arg0->unk8.unk4;
        gMsnActors[0].unk10.unk6 = arg0->unk10.unk6;
        break;
    case 1:
        gMsnActors[0].unk8.unk0 = arg0->unk8.unk0;
        gMsnActors[0].unk8.unk4 = arg0->unk8.unk4;
        gMsnActors[0].unk32 = 0;
        gMsnActors[0].unk36 = 1;
        arg0->unkCE += 0x100;
        gMsnActors[0].unk8.unk2 = *(s16 *)&arg0->unk108 += (s16)arg0->unkCE >> 6;
        break;
    case 2:
        gMsnActors[0].unk41 = 0x4B;
        D_8019F524[0] &= ~0x2400;
        D_801987D8[0] &= 0xFFFE;
        *(MsnVec *)&gMsnActors[0].unkCC = *(MsnVec *)&arg0->unkCC;
        D_8019F52A = 0xFFFE;
        break;
    case 9:
        if ((u16)(arg0->unk8.unk0 + 32000) > 64000 || (u16)(arg0->unk8.unk4 + 32000) > 64000) {
            func_80078E1C((void *)arg0);
        }
        break;
    }
    arg0->unk44--;
}

void func_801C7114(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (D_8019F52A == 0xFFFF) {
        arg0->unk160 += arg4;
        return;
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0xC8, -1);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C7190(MsnActor *arg0) {
    arg0->unk36 = 1;
    arg0->unk58 = func_801C6B10;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C7114;
    arg0->unk42 = 0;
    arg0->unk44 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
    gMsnActors[0].unk32 = 1;
    gMsnActors[0].unk41 = 0;
    D_8019F52A = 0xFFFF;
    gMsnActors[0].unk10.unk2 = arg0->unk10.unk2;
    D_801987D8_r[0].unk0 |= 1;
    D_801987D8_r[0].unk14 = gMsnActors[0].unk8;
    D_8019F524[0] |= 0x2400;
    *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
}

/* An object's handler: on message 0x8000 it hands its actor (its task's unk10) the three values after arg2
   (func_80075350). Always 0. */
s32 func_801C72A8(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8000) {
#ifdef AC_NATIVE
        {
            va_list ap;
            uptr a1, a2, a3;
            va_start(ap, arg2);
            a1 = va_arg(ap, uptr);
            a2 = va_arg(ap, uptr);
            a3 = va_arg(ap, uptr);
            va_end(ap);
            func_80075350(&gMsnActors[*(u8 *)&arg0->unk2C->unk10], a1, a2, a3);
        }
#else
        func_80075350(&gMsnActors[*(u8 *)&arg0->unk2C->unk10], ((s32 *)&arg2)[1], ((s32 *)&arg2)[2], ((s32 *)&arg2)[3]);
#endif
    }
    return 0;
}

void func_801C730C(Obj801C730C *arg0) {
    s32 unused[36];
    Task801C6D58 *task;

    task = func_80072120(1);
    arg0->unk2C = task;
    task->unk0 = 0;
    arg0->unk2C->unk4 = func_801C72A8;
}

void func_801C7350(Obj801C730C *arg0) {
    func_801C730C(arg0);
}

void func_801C7370(Obj801C730C *arg0) {
    func_801C730C(arg0);
}

s32 func_801C7390(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
    MsnVec v;
    MsnFxArg fx;
    MsnTrig *t;
    s32 d;

    if (arg1 == 0x8000) {
        t = (MsnTrig *)arg0->unk38;
        d = t->unk0;
        if (d != 0xFFFF) {
#ifdef AC_NATIVE
            {
                va_list ap;
                va_start(ap, arg2);
                d -= va_arg(ap, u16 *)[1];
                va_end(ap);
            }
#else
            d -= ((u16 **)&arg2)[1][1];
#endif
            if (d <= 0) {
            v.unk0 = (arg0->unk18.unk0 + arg0->unk20.unk0) >> 1;
            v.unk2 = (arg0->unk18.unk2 + arg0->unk20.unk2) >> 1;
            v.unk4 = (arg0->unk18.unk4 + arg0->unk20.unk4) >> 1;
            t->unk0 = 0xFFFF;
            if (t->unk4 != 0) {
                func_8004CE44(t->unk4, &arg0->unk10, t->unk5, 0);
            }
            if (t->unk3 != 0) {
                D_801CE2DC.unk11 = D_801CE2E0.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801CE2DC.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801CE2DC);
            }
            if (t->unk2 != 0) {
                func_800873F8(arg0, &arg0->unk10, 0x1E, 0x14, t->unk2, 0);
            }
            if (t->unkC != 0 && t->unkC != 0x63) {
                fx.unk0 = 0x17;
                fx.unk2 = t->unkE;
                fx.unk4 = t->unkD;
                func_80087798(0, &v, &fx, t->unkC, 1);
            }
            if (func_8006D45C(arg0) != 0) {
                if (t->unkC != 0x63) {
                    func_8006D39C(arg0);
                } else {
                    arg0->unk2C = NULL;
                }
                func_8008A0B0(t->unk6, t->unk7, t->unk8, t->unkA, t->unkB);
                return 0;
            }
            if (t->unkC != 0x63) {
                func_8006D39C(arg0);
                return 0;
            }
            arg0->unk2C = NULL;
            } else {
                t->unk0 = d;
            }
        }
    }
    return 0;
}

void func_801C75E8(Obj801C730C *arg0) {
    Task801C6D58 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C7390;
}

void func_801C7624(Obj801C730C *arg0) {
    Task801C6D58 *task;
    Sub801C7624 *info;
    s32 timer;

    if (arg0->unk38->unk0 == 1) {
        task = arg0->unk2C;
        timer = task->unk10;
        if (timer == 0) {
            if (func_8006D45C(arg0) != 0) {
                func_8006D39C(arg0);
                info = arg0->unk38;
                func_8008A0B0(info->unk4, info->unk5, info->unk6, info->unk8, info->unk9);
            }
        } else {
            task->unk10 = timer - 1;
        }
    }
}

s32 func_801C76C0(Obj801C730C *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8200) {
        arg0->unk38->unk0 = 1;
    }
    return 0;
}

void func_801C76E4(Obj801C730C *arg0) {
    s32 unused[36];
    Task801C6D58 *task;

    task = func_80072120(4);
    arg0->unk2C = task;
    task->unk10 = arg0->unk38->unk2 * 22;
    arg0->unk2C->unk0 = func_801C7624;
    arg0->unk2C->unk4 = func_801C76C0;
}

void func_801C7758(MsnMine *arg0) {
    MsnMineTask *t;
    MsnSmoke *e;
    s32 dx;
    s32 dy;
    s32 dz;

    if (arg0->unk1C & 0x8000) {
        return;
    }
    t = arg0->unk14;
    if (!(t->unk8 & 7) && (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F)))) {
        dx = gMsnActors[0].unk8.unk0 - arg0->unk0;
        dy = gMsnActors[0].unk8.unk2 - arg0->unk2;
        dz = gMsnActors[0].unk8.unk4 - arg0->unk4;
        if (SquareRoot0(dx * dx + dy * dy + dz * dz) < 12000) {
            func_80086F20(0, arg0, 0x29, 0x50, (rand() & 3) + 6, D_801CE2E4, D_8019F52E, D_801CE2EC, D_801CE2F0)->unk12 =
                0x50;
            e = func_80086854(0, arg0, D_801CE2F4);
            e->unk10 = 5;
            e->unkBC = 400;
            e->unkBA = 400;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C78F4(Obj801C78F4 *arg0) {
    Task801C788C *task;

    task = func_80073674(1);
    arg0->unk14 = task;
    task->unk0 = func_801C7758;
}

s32 func_801C7930(MsnPanel *arg0, s32 arg1) {
    MsnVec v;

    if (arg1 == 0) {
        if (func_8008A0B0(arg0->unk22, arg0->unk23, arg0->unk24, arg0->unk26, arg0->unk27) != 0 && arg0->unk28 != 0) {
            arg0->unk6 = -1;
            arg0->unk14 = NULL;
            goto gone;
        }
    } else if (arg0->unk28 == 2) {
        func_8008A0B0(arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2E, arg0->unk2F);
        if (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
            v.unk0 = arg0->unk0;
            v.unk4 = arg0->unk4;
            v.unk2 = arg0->unk2 - (arg0->unk20 >> 1);
            func_80086854(0, &v, D_801CE2F8);
            func_800873F8(arg0, &v, 0xA, 0x14, 8, 0);
        }
        arg0->unk6 = -1;
        arg0->unk14 = NULL;
        arg0->unk1C |= 0xC000;
    gone:
        func_80073170();
    }
    return 1;
}

s32 func_801C7A70(s32 arg0, s32 arg1) {
    if (arg0 == 7) {
        if (D_80031A94[arg1] != 0) {
            return 0;
        }
        if (D_80031B34[arg1] != 0) {
            return 0;
        }
    }
    return 1;
}

void func_801C7AB8(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    if (func_801C7A70(arg0->unk22, arg0->unk24) != 0 && func_801C7A70(arg0->unk2A, arg0->unk2C) != 0) {
        task = func_80073674(4);
        arg0->unk14 = task;
        task->unk4 = func_801C7930;
        return;
    }
    arg0->unk6 = -1;
}

void func_801C7B2C(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C7C0C(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C7B2C;
}

void func_801C7C48(MsnNode *arg0) {
    MsnBox b;
    MsnActor *a;
    s32 i;

    b.unk0.unk0 = arg0->unk0 + ((s8)arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + ((s8)arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + ((s8)arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + ((s8)arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + ((s8)arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + ((s8)arg0->unk27 << 8);
    if (D_8019F52A != 0xFFFF) {
        if (gMsnActors[0].unk8.unk0 >= b.unk0.unk0 && b.unk8.unk0 >= gMsnActors[0].unk8.unk0
            && gMsnActors[0].unk8.unk2 >= b.unk0.unk2 && b.unk8.unk2 >= gMsnActors[0].unk8.unk2
            && gMsnActors[0].unk8.unk4 >= b.unk0.unk4 && b.unk8.unk4 >= gMsnActors[0].unk8.unk4) {
            D_80040FB0[0] |= 1 << arg0->unk28;
        }
        switch (arg0->unk28) {
        case 1:
            D_800411C6 = b;
            break;
        case 2:
            D_800411D6 = b;
            break;
        }
    }
    if (arg0->unk28 == 1) {
        a = &gMsnActors[1];
        i = 15;
        do {
            if (a->unk0 != NULL && (a->unk36 & 0x100)
                && (a->unk8.unk0 < b.unk0.unk0 || b.unk8.unk0 < a->unk8.unk0 || a->unk8.unk2 < b.unk0.unk2
                    || b.unk8.unk2 < a->unk8.unk2 || a->unk8.unk4 < b.unk0.unk4 || b.unk8.unk4 < a->unk8.unk4)
                && a->unk54 != NULL) {
                a->unk54(a, 8, &b);
            }
            a++;
        } while (--i != 0);
    }
}

void func_801C7F64(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C7C48;
}

void func_801C7FA0(void) {
}

/* Starts actor 1 from record 4 and its kind's start callback, then clears the low 12 flag bits of records 5-9's areas. */
void func_801C7FA8(void) {
    MsnRec *r;
    s32 i;

    D_801AC80C = 0;
    func_80078B14(&D_8019FAB8.unk2C00[1], &D_8019FAB8.unk0[4]);
    D_8019F51C->unk20[D_8019FAB8.unk2C00[1].unk8.unk6](&D_8019FAB8.unk2C00[1]);
    r = &D_8019FAB8.unk0[5];
    i = 5;
    do {
        D_801D0B68[(u16)r->unk4[15]].unk34 &= ~0xFFF;
        r++;
    } while (--i != 0);
}

/* A mission's frame step: the wind drifts toward a target that changes now and then (D_801CE2FC, D_801CE300, within
   256), the timer counts to 0x1000 and a player hold of 0xFFFE is let go (FDAT_012's func_801C79D4); while D_8019F528
   is 0: once three of records 11-14 are met, records 5-9 are reset with their areas' range bits and music 4, and the
   clock D_801CE30C starts; then the boss (record 5's actor) is watched: music 6 once it is down to half strength, music
   0x6D with sound 0x100 once its record is met, and by stage (D_801CE310) its group is freed as it passes -14000 and
   music 0x6C at -25000; music 0x6B at 0xB0 and func_8008C2FC(0) at 0x134 of the clock; D_801CE31C notes record 10's
   actor placed; from stage 2 (as func_80052338 allows) record 10 met runs a counter D_801CE320 with music 0x68 and
   sound 0x80 at 10, else stage 3. */
void func_801C804C(void) {
    MsnRec *r;
    MsnActor *a;
    s32 i;
    s32 n;

    if (rand() < 0x290) {
        D_801CE2FC = func_80014D78(0x201) - 0x100;
        D_801CE300 = func_80014D78(0x201) - 0x100;
    }
    {
        s16 *w = (s16 *)&D_8019F52E[0];

        if (*w < D_801CE2FC) {
            *w += 1;
        } else if (D_801CE2FC < *w) {
            *w -= 1;
        }
    }
    {
        s16 *w = (s16 *)&D_8019F52E[4];

        if (*w < D_801CE300) {
            *w += 1;
        } else if (D_801CE300 < *w) {
            *w -= 1;
        }
    }
    n = D_801CE304;
    if (n < 0x1000) {
        D_801CE304 = n + 1;
        func_8008A798(n);
    }
    if (D_8019F52A_a[0] == 0xFFFE) {
        D_8019F52A_a[0] = 0;
        D_801AC80C = 1;
    }
    if (D_8019F528 != 0) {
        return;
    }
    if (D_801CE30C == 0) {
        s32 j;
        s32 m;

        j = 0;
        m = 0;
        for (; j < 4; j++) {
            if (D_8019FAB8.unk0[11 + j].unk4[3] != -1 && D_8019FAB8.unk0[11 + j].unk0 == 3) {
                m++;
            }
        }
        if (m == 3) {
            MsnRec *q;
            s32 k;

            q = &D_8019FAB8.unk0[5];
            for (k = 5; k != 0; k--) {
                func_800529F0(0, 0, 4);
                D_801D0B68[(u16)q->unk4[15]].unk34 |= 0xFFF;
                func_80078CFC(q++);
            }
            D_801CE30C++;
        }
        return;
    }
    if (D_801CE310 < 2) {
        if (D_801CE318 == 0 && D_801CE314 == 0) {
            MsnActor *c = &D_8019FAB8.unk2C00[D_8019FAB8.unk0[5].unk1];

            if ((c->unk162 >> 1) >= c->unk160) {
                D_801CE318 = 1;
                func_800529F0(0, 0, 6);
            }
        }
        if (D_801CE310 < 2 && D_801CE314 == 0 && D_8019FAB8.unk0[5].unk4[3] != -1 && D_8019FAB8.unk0[5].unk0 == 3) {
            D_801CE314 = 1;
            func_800529F0(0, 0, 0x6D);
            func_8004C318(0x100);
            goto clock;
        }
    }
    a = &D_8019FAB8.unk2C00[D_8019FAB8.unk0[5].unk1];
    switch (D_801CE310) {
    case 0:
        D_801CE310 = 1;
        if (a->unk8.unk0 < -0x36AF) {
            r = &D_8019FAB8.unk0[5];
            for (i = 5; i != 0; i--, r++) {
                if (r->unk0 == 1) {
                    gMsnActors[r->unk1].unk36 &= ~7;
                }
            }
        }
        break;
    case 1:
        if (a->unk8.unk0 < -0x61A7) {
            D_801CE310 = 2;
            func_800529F0(0, 0, 0x6C);
        }
        break;
    }
clock:
    if (D_801CE30C == 0xB0) {
        func_800529F0(0, 0, 0x6B);
    } else if (D_801CE30C == 0x134) {
        func_8008C2FC(0);
    }
    if (D_801CE30C <= 0xFFFE) {
        D_801CE30C++;
    }
    if (D_801CE31C == 0 && D_8019FAB8.unk0[10].unk4[3] != -1
        && gMsnActors[D_8019FAB8.unk0[10].unk1].unk0 == &D_8019FAB8.unk0[10]
        && gMsnActors[D_8019FAB8.unk0[10].unk1].unk40 != 0xFF) {
        D_801CE31C = 1;
    }
    if (D_801CE310 >= 2 && func_80052338() != 0) {
        if (D_8019FAB8.unk0[10].unk4[3] != -1 && D_8019FAB8.unk0[10].unk0 == 3) {
            if (D_801CE320 == 10) {
                func_800529F0(0, 0, 0x68);
                func_8004C318(0x80);
            }
            D_801CE320++;
        } else {
            D_801CE310 = 3;
        }
    }
}

void func_801C85FC(s32 *arg0) {
    Elem801C85FC *elem;
    s32 i;

    elem = D_8019FB94;
    i = 5;
    do {
        if (elem->unk2 == 0) {
            return;
        }
        i--;
        elem++;
    } while (i != 0);
    *arg0 += 10000;
}

void func_801C863C(Obj801C52C0 *arg0) {
    if (!(arg0->unk148 & 0xF)) {
        func_8004CE44(arg0->unk108->unk3A, &arg0->unk8, 0x64, -0x50);
        return;
    }
    func_8004CC30(arg0->unk108->unk3B, D_801A5DC0->unk1000, &arg0->unk8, 0x64, 0x1F40, 0x2710, -0x30);
}

void func_801C86BC(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk148 &= 0xFFF0;
    arg0->unk15C &= ~arg1->unk38;
}

void func_801C86E4(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    u16 mask;

    arg0->unk148 |= 0xF;
    mask = arg1->unk38;
    if (arg0->unk15C & mask) {
        arg0->unk15C &= ~mask;
        arg0->unk14A = 0x3C;
        arg0->unk14B = 0x28;
        arg0->unk14C = 0x14;
    } else {
        arg0->unk15C |= mask;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xA0;
        arg0->unk14C = 0x8C;
    }
}

void func_801C8750(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk2D;
}

void func_801C876C(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk2D);
}

void func_801C878C(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C |= 1 << arg1->unk6;
}

void func_801C87A8(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk6;
}

void func_801C87C4(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk6);
}

void func_801C87E4(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk9;
}

void func_801C8800(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk9);
}

void func_801C8820(Obj801C52C0 *arg0, s32 arg1) {
    if (arg0->unk3D != 0xB0) {
        func_8004DE88(&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 7;
        arg0->unkCC.unk4 <<= 7;
    }
    arg0->unk15C = 0;
    func_800775B8(arg0, arg1, 1, 0x200, &arg0->unkCC, func_801C8D40);
    arg0->unk3C = 0x41;
    arg0->unk41 = 0x41;
}

void func_801C88BC(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4) {
    MsnVec v;
    s32 unused[2];
    MsnVec r;
    MsnVec out;
    MsnVec w;
    s32 x;
    s32 z;
    s32 n;

    func_80076548(arg0, 0x10, func_801C8A74);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        arg0->unk64.unkC = arg2;
    }
    x = (s16)arg4[0] >> 6;
    v.unk0 = x;
    z = (s16)arg4[2] >> 6;
    v.unk4 = z;
    v.unk2 = SquareRoot0(x * x + z * z) >> 1;
    n = func_8004E06C(&v, &r, arg0->unk64.unk6, arg0->unk64.unk8, arg0->unk64.unk4);
    v = r;
    w.unk0 = arg0->unk8.unk0 + r.unk0;
    w.unk2 = arg0->unk8.unk2 + r.unk2;
    w.unk4 = arg0->unk8.unk4 + r.unk4;
    if (func_80074800(arg0, &w, &v, 0) != 0) {
        if (v.unk2 <= 0) {
            r.unk2 = 0;
        }
        v = r;
    }
    func_800749A0(arg0, &arg0->unk8, &out, &r);
    func_8004DFF8(&arg0->unk64, n, &r);
}

void func_801C8A74(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s16 d;
    s32 spd;
    u8 *p;

    def = arg0->unk108;
    func_80075FC0(arg0);
    switch (arg0->unk3C) {
    case 1:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * def->unk1E) >> 12;
        d = arg0->unkD0 + ((v.unk4 * def->unk1E) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (def->unk20 < spd) {
            arg0->unkCC = (s16)arg0->unkCC * def->unk20 / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * def->unk20 / spd;
        }
        break;
    case 2:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 3:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 6:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 7:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 8:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 5:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    default:
        spd = func_800143B8(&arg0->unkCC, def->unk1E, def->unk20, &arg0->unkCC);
        break;
    }
    arg0->unk122 = func_80013390(arg0->unk122, spd, 0x200);
    if (spd != 0 && arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        if (def->unk2F != 0) {
            p = &def->unk30[(D_801A5DC4 % def->unk2F) * 2];
            func_80078250(arg0, p[0], p[1], 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, D_801A5DC0->unk1000 + 0xF00);
        }
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C8D40(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s16 n;
    u16 t;
    s32 lo;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    func_800784F8(arg0, 0x190, 0xA0, 0x1F4);
    if (arg0->unk3C == 0x81) {
        n = arg0->unkD2;
        if (n != 0) {
            arg0->unkD2 = n - 1;
            goto rise;
        }
        arg0->unk36 &= 0xFFEF;
    }
    func_80075FC0(arg0);
    if (arg0->unk3C != 0x4B) {
        func_80075BC0(arg0, &v);
        if (v.unk2 < 0) {
            arg0->unkCE = -def->unk16 + arg0->unkCE;
            func_801C863C(arg0);
            func_801C86E4(arg0, def);
            goto low;
        }
    }
rise:
    t = arg0->unkCE + 0x100;
    arg0->unkCE = t;
    if ((s16)t >= 0x2581) {
        arg0->unkCE = 0x2580;
    }
    func_801C86BC(arg0, def);
low:
    lo = -def->unk18;
    if ((s16)arg0->unkCE < lo) {
        arg0->unkCE = lo;
    }
    k = def->unk1A;
    lim = def->unk1C;
    switch (arg0->unk3C) {
    case 0x41:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * k) >> 12;
        d = arg0->unkD0 + ((v.unk4 * k) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (lim < spd) {
            arg0->unkCC = (s16)arg0->unkCC * lim / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
        }
        break;
    case 0x42:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 0x43:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 0x44:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 0x45:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 0x46:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 0x47:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 0x48:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    default:
        func_800143B8(&arg0->unkCC, k >> 2, lim, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C902C(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s32 h;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    if (arg0->unk3C != 0x20) {
        arg0->unk36 &= 0xFFEF;
    }
    func_80075FC0(arg0);
    func_801C863C(arg0);
    func_801C86E4(arg0, def);
    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        h = 0xA0;
        func_80078250(arg0, def->unk30[0], def->unk30[1], 0, h, (rand() & 0x7F) + 0x12C, 0x42, D_801A5DC0->unk1000 + 0xF00);
        func_80078250(arg0, def->unk30[2], def->unk30[3], 0, h, (rand() & 0x7F) + 0x12C, -1, NULL);
    } else {
        func_8007832C(arg0, def->unk30[0], def->unk30[1]);
        func_8007832C(arg0, def->unk30[2], def->unk30[3]);
    }
    k = def->unk1E;
    lim = def->unk20;
    switch (arg0->unk3C) {
    case 0x30:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * k) >> 12;
        d = arg0->unkD0 + ((v.unk4 * k) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (lim < spd) {
            arg0->unkCC = (s16)arg0->unkCC * lim / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
        }
        break;
    case 0x31:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 0x32:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 0x35:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 0x36:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 0x37:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 0x33:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 0x34:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    case 0x38:
        func_800143B8(&arg0->unkCC, k, lim, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C9330(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2) {
    MsnVec r[2];
    MsnVec m[2];
    MsnVec p;
    MsnVec q;
    MsnVec v;
    s32 col[1];
    s32 dist;
    MsnVec *pos;
    MsnActor *hit;
    s32 n;

    if (arg1->unk42 & 0x8000) {
        col[0] = 0xFA581C4A;
        dist = arg1->unk42 & 0xFFF;
        func_80014728(arg0->unk10.unk2, &v);
        pos = &arg0->unk8;
        p.unk0 = arg0->unk8.unk0 + ((v.unk0 * dist) >> 12);
        p.unk4 = arg0->unk8.unk4 + ((v.unk4 * dist) >> 12);
        p.unk2 = arg0->unk8.unk2;
        hit = func_8006D5BC(arg0, pos, dist, arg0->unk64.unk8);
        n = 10;
        if (hit != NULL && hit >= gMsnActors && hit <= &gMsnActors[15]) {
            v.unk2 = (hit->unk8.unk2 - (hit->unk64.unk8 >> 1)) - (arg0->unk8.unk2 - (arg0->unk64.unk8 >> 1));
            q.unk0 = hit->unk8.unk0 - (v.unk0 >> 1);
            q.unk4 = hit->unk8.unk4 - (v.unk4 >> 1);
            q.unk2 = hit->unk8.unk2 - (arg0->unk64.unk8 >> 1);
            func_800835E8(arg0, hit, arg2, &v, pos);
            func_800873F8(hit, &q, 0x14, 0x14, n, 1);
            func_800869F0(0, &q, 0x1F4, 6, col);
        }
    } else if (func_800745D0(arg0, r, arg1->unk2C, arg1->unk2D, 2, 0, 1) != 0) {
        m[0].unk0 = (arg0->unk10C.unk0 + r[0].unk0) >> 1;
        m[0].unk2 = (arg0->unk10C.unk2 + r[0].unk2) >> 1;
        m[0].unk4 = (arg0->unk10C.unk4 + r[0].unk4) >> 1;
        m[1].unk0 = (arg0->unk114.unk0 + r[1].unk0) >> 1;
        m[1].unk2 = (arg0->unk114.unk2 + r[1].unk2) >> 1;
        m[1].unk4 = (arg0->unk114.unk4 + r[1].unk4) >> 1;
        func_8007A334(arg0, m, arg2);
        func_8007A334(arg0, r, arg2);
        arg0->unk10C = r[0];
        arg0->unk114 = r[1];
    }
}

void func_801C9620(MsnActor *arg0) {
    MsnDef *def;
    u32 f;
    s32 m;

    def = arg0->unk108;
    func_80075FC0(arg0);
    if ((u32)(arg0->unk64.unkA - 3) < 9) {
        func_801C863C(arg0);
        func_801C86E4(arg0, def);
    } else {
        func_801C86BC(arg0, def);
    }
    f = arg0->unk64.unkA;
    if (f < 0x15) {
        if ((s16)f == 8) {
            func_8004CE44(def->unk4A, &arg0->unk8, 0x78, 0);
        }
        func_801C8750(arg0, def);
    } else {
        func_801C876C(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk46 < m && m < def->unk47) {
        func_801C9330(arg0, def, &def->unk3C);
    } else if (m == def->unk46) {
        func_800745D0(arg0, &arg0->unk10C, def->unk2C, def->unk2D, 2, 0, 1);
    } else if (m >= def->unk47) {
        if (arg0->unk41 != 0) {
            arg0->unk64.unk2 = 1;
            arg0->unk36 &= 0xFFEF;
            func_8007A0E4(arg0);
        }
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C97D4(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    MsnBurst b;
    u16 t;
    s32 lo;
    u32 f;
    s32 m;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    func_80075FC0(arg0);
    func_800784F8(arg0, 0x190, 0xA0, 0x1F4);
    func_80075BC0(arg0, &v);
    if (v.unk2 < 0) {
        arg0->unkCE -= def->unk16 * 4;
        func_801C86E4(arg0, def);
    } else {
        t = arg0->unkCE + 0x100;
        arg0->unkCE = t;
        if ((s16)t >= 0x2581) {
            arg0->unkCE = 0x2580;
        }
        func_801C86BC(arg0, def);
    }
    lo = -def->unk18;
    if ((s16)arg0->unkCE < lo) {
        arg0->unkCE = lo;
    }
    f = arg0->unk64.unkA;
    if (f < 0xB) {
        if ((s16)f == 5) {
            func_8004CE44(def->unk4A, &arg0->unk8, 0x78, 0);
        }
        func_801C8750(arg0, def);
    } else {
        func_8007A0E4(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk48 < m && m < def->unk49) {
        b = def->unk3C;
        b.unk2 *= 4;
        func_801C9330(arg0, def, &b);
    } else if (m == def->unk48) {
        func_800745D0(arg0, &arg0->unk10C, def->unk2C, def->unk2D, 2, 0, 1);
    }
    k = def->unk1A;
    lim = def->unk1C;
    func_80014728(arg0->unk10.unk2, &v);
    arg0->unkCC += (v.unk0 * k) >> 12;
    d = arg0->unkD0 + ((v.unk4 * k) >> 12);
    arg0->unkD0 = d;
    spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
    if (lim < spd) {
        arg0->unkCC = (s16)arg0->unkCC * lim / spd;
        arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C9AB0(MsnActor *arg0) {
    s32 heading;
    u16 v;
    s32 a;
    u16 w;
    s32 b;

    heading = func_80075FC0(arg0) & 0xFFF;
    if (arg0->unk10.unk2 != heading) {
        func_8004CC30(0xD, D_801A5DC0->unk1000 + 0x300, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
    }
    v = arg0->unkCC;
    a = (s16)v;
    if (a < 0) {
        a = -a;
    }
    arg0->unkCE = 0;
    if (a < 0x201) {
        arg0->unkCC = 0;
    } else {
        arg0->unkCC = v - ((s16)v >> 3);
    }
    w = arg0->unkD0;
    b = (s16)w;
    if (b < 0) {
        b = -b;
    }
    if (b < 0x201) {
        arg0->unkD0 = 0;
    } else {
        arg0->unkD0 = w - ((s16)w >> 3);
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

s32 func_801C9BB8(MsnNode *arg0, s32 arg1) {
    if (arg0->unk28 == arg1) {
        return 1;
    }
    if (arg0->unk29 == arg1) {
        return 1;
    }
    if (*(u16 *)&arg0->unk28 == 0) {
        return 0;
    }
    if (arg0->unk28 != 0 && func_801C9BB8(&gMsnNodes[arg0->unk28], arg1)) {
        return 1;
    }
    if (arg0->unk29 != 0 && func_801C9BB8(&gMsnNodes[arg0->unk29], arg1)) {
        return 1;
    }
    return 0;
}

s32 func_801C9C88(MsnNode *arg0, s32 arg1, s32 arg2) {
    s32 a;
    s32 b;

    if (*(u16 *)&arg0->unk28 == 0) {
        return 9999;
    }
    if (arg0->unk28 == arg1) {
        return arg2;
    }
    if (arg0->unk29 == arg1) {
        return arg2;
    }
    arg2++;
    if (arg0->unk28 != 0) {
        a = func_801C9C88(&gMsnNodes[arg0->unk28], arg1, arg2);
    } else {
        a = 9999;
    }
    if (arg0->unk29 != 0) {
        b = func_801C9C88(&gMsnNodes[arg0->unk29], arg1, arg2);
    } else {
        b = 9999;
    }
    if (a <= b) {
        return a;
    }
    return b;
}

void func_801C9D98(MsnActor *arg0, s32 arg1, u32 *arg2) {
    MsnNode *n;
    MsnNode *m;
    MsnNode *best;
    s32 bestD;
    s32 i;
    u8 group;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d;
    u16 bit;

    m = gMsnNodes;
    best = NULL;
    bestD = 0x7FFFFFFF;
    n = gMsnNodes;
    group = arg0->unkFE;
    for (i = 0; i < 0x200; n++, i++, m++) {
        if (n->unk6 != -1 && n->unk2A == group && gMsnKinds[n->unk6].unk6 == 0xF8 &&
            (i == arg1 || func_801C9BB8(m, arg1))) {
            dx = (m->unk0 - arg0->unk8.unk0) >> 2;
            dy = (n->unk2 - arg0->unk8.unk2) >> 2;
            dz = (n->unk4 - arg0->unk8.unk4) >> 2;
            d = dx * dx + dy * dy + dz * dz;
            bit = n->unkE;
            if (!(arg2[(s16)bit >> 5] & (1 << (bit & 0x1F)))) {
                d += 0x40000000;
            }
            if (d < bestD) {
                best = n;
                bestD = d;
            }
        }
    }
    if (best != NULL) {
        arg0->unk126 = best - gMsnNodes;
    } else {
        arg0->unk126 = -1;
    }
}

s32 func_801C9F60(MsnActor *arg0, s32 arg1) {
    u32 bits[16];
    MsnNode *nodes;
    MsnNode *n;
    MsnNode *best;
    s32 bestS;
    s32 i;
    u16 cur;
    u8 group;
    u8 kind;
    u16 bit;
    s32 s;

    best = NULL;
    bestS = -1;
    nodes = gMsnNodes;
    cur = arg0->unk124;
    group = arg0->unkFE;
    if (arg0->unk124 != -1 && arg0->unk126 != -1 && gMsnNodes[arg0->unk124].unk2D == 1) {
        best = &nodes[arg0->unk124];
        goto check;
    }
    i = 0;
    n = nodes;
    do {
        if (n->unk6 != -1 && n->unk2A == group && (kind = n->unk2C) != 0 && gMsnKinds[n->unk6].unk6 == 0xF8) {
            switch (kind) {
            case 1:
                s = (arg0->unk160 << 8) / arg0->unk162 - n->unk2E;
                s = 0x100 - abs(s);
                break;
            case 3:
                s = n->unk2E;
                if (i == (s16)cur) {
                    s += n->unk2F;
                }
                s = func_80014D78(s);
                break;
            }
            if (bestS < s) {
                best = n;
                bestS = s;
            }
        }
        i++;
        n++;
    } while (i < 0x200);
    if (best != NULL) {
        arg0->unk124 = best - gMsnNodes;
    check:
        if (arg0->unk8.unk0 >= best->unk0 + (best->unk22 << 8) && best->unk0 + (best->unk25 << 8) >= arg0->unk8.unk0 &&
            arg0->unk8.unk2 >= best->unk2 + (best->unk23 << 8) - 8 && best->unk2 + (best->unk26 << 8) >= arg0->unk8.unk2 &&
            arg0->unk8.unk4 >= best->unk4 + (best->unk24 << 8) && best->unk4 + (best->unk27 << 8) >= arg0->unk8.unk4) {
            arg0->unk126 = -1;
            return 0;
        }
        func_8006E780(bits, &D_801D0B68[arg0->unk10.unk6]);
        if ((s16)cur == arg0->unk124) {
            goto held;
        }
    pick:
        func_801C9D98(arg0, arg0->unk124, bits);
        if (arg0->unk126 != -1) {
            arg0->unk42 = gMsnNodes[arg0->unk126].unk2B;
            arg0->unk44 = func_80073904();
        }
        return 1;
    held:
        if (arg0->unk126 == -1) {
            goto pick;
        }
        bit = gMsnNodes[arg0->unk126].unkE;
        if (!(bits[(s16)bit >> 5] & (1 << (bit & 0x1F)))) {
            goto pick;
        }
        return 1;
    }
    arg0->unk124 = -1;
    return 0;
}

void func_801CA2EC(Obj801C52C0_fdat000 *arg0, s32 arg1) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, D_80039C78);
        return;
    }
    func_80075B08(arg0, arg1, &D_80198B08[arg0->unk126]);
}

void func_801CA34C(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_80075A90(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801CA3A8(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801CA404(MsnActor *arg0, u32 arg1) {
    MsnVec v;

    if (arg1 < 9) {
        if (arg0->unk3D == 0xB0) {
            func_801CA2EC(arg0, 0x38);
            return;
        }
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801CA34C(arg0, 0x41, &v);
            return;
        }
        v.unk0 = func_80014D78(0x1F4) - 0xFA;
        v.unk4 = func_80014D78(0x1F4) - 0xFA;
        v.unk2 = 0;
        func_801CA3A8(arg0, arg1, &v);
        return;
    }
    if ((u32)(arg1 - 0x30) < 8) {
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801CA34C(arg0, 0x41, &v);
            return;
        }
        func_801CA2EC(arg0, arg1);
        return;
    }
    if (arg0->unk64.unk0 != 0x16) {
        if (arg0->unk3D == 0xC0) {
            if (rand() < 0x2667 || arg0->unkEC != 4) {
                v.unk4 = 0;
                v.unk0 = 0;
                if (arg0->unk48 == NULL || arg0->unkFF == 1) {
                    v.unk2 = arg0->unk2C - func_80014D78(arg0->unkFC) - 0x64;
                } else {
                    v.unk2 = arg0->unk48->unk8.unk2 - func_80014D78(arg0->unkFC) - 0x64;
                }
                func_801CA34C(arg0, arg1, &v);
            } else {
                arg0->unk41 = arg1;
            }
        } else {
            v.unk4 = 0;
            v.unk0 = 0;
            if (arg0->unk48 == NULL || arg0->unkFF == 1) {
                v.unk2 = arg0->unk2C - func_80014D78(arg0->unkFC) - 0x64;
            } else {
                v.unk2 = arg0->unk48->unk8.unk2 - func_80014D78(arg0->unkFC) - 0x64;
            }
            func_801CA34C(arg0, 0x40, &v);
        }
    }
}

s32 func_801CA644(MsnActor *arg0, s32 arg1, ...) {
    MsnVec v;
    MsnVec *arg2;
    u8 w[8];
    MsnDef *def;
    MsnBand *b;
    MsnBand *a;
    MsnBandHalf *sub;
    MsnNode *n;
    u8 *p;
    u8 *q;
    s32 d;
    s32 c;
    s32 k;
    s32 x;

    def = arg0->unk108;
    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 4:
        if (arg0->unk3C == 0x61 && arg0->unk40 != 0xFF) {
            arg0->unk40 = 0;
        }
        arg0->unkCE = 0;
        arg0->unk3D = 0;
        b = &def->unkD8[arg0->unk42];
        sub = &b->unkE[arg0->unk136];
        goto pick;
    case 1 ... 3:
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, arg1);
#ifdef AC_PIE
            arg0->unk48 = Ps1_PtrWrap(va_arg(ap, MsnActor *));
#else
            arg0->unk48 = va_arg(ap, MsnActor *);
#endif
            va_end(ap);
        }
#else
        arg0->unk48 = ((MsnActor **)&arg1)[1];
#endif
        if (rand() < 0x2667) {
            b = &def->unkD8[arg0->unk42];
            sub = &b->unkE[arg0->unk136];
            goto pick;
        }
        break;
    case 8:
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, arg1);
            arg2 = va_arg(ap, MsnVec *);
            va_end(ap);
        }
#else
        arg2 = ((MsnVec **)&arg1)[1];
#endif
        v.unk0 = (arg2[0].unk0 + arg2[1].unk0) >> 1;
        v.unk4 = (arg2[0].unk4 + arg2[1].unk4) >> 1;
        switch (def->unkCE) {
        case 0x30:
        case 1:
            v.unk2 = arg2[1].unk2 - 1000;
            func_80075B08((Obj801C52C0_fdat000 *)arg0, def->unkCE, (Elem801CA2EC *)&v);
            break;
        case 0x41:
            v.unk2 = (arg2[0].unk2 + arg2[1].unk2) >> 1;
            func_80075B08((Obj801C52C0_fdat000 *)arg0, def->unkCE, (Elem801CA2EC *)&v);
            break;
        }
        break;
    case 9:
        n = &gMsnNodes[arg0->unk126];
        if (n->unk28 != 0) {
            if (n->unk29 == 0) {
                arg0->unk126 = n->unk28;
                goto next;
            }
            if (n->unk28 == arg0->unk124) {
                arg0->unk126 = n->unk28;
            next:
                arg0->unk42 = gMsnNodes[arg0->unk126].unk2B;
                arg0->unk44 = func_80073904();
                goto band;
            }
            if (n->unk29 == arg0->unk124) {
                arg0->unk126 = n->unk29;
                goto next;
            }
            x = func_801C9C88(&gMsnNodes[n->unk28], arg0->unk124, 0);
            if (func_801C9C88(&gMsnNodes[n->unk29], arg0->unk124, 0) >= x) {
                arg0->unk126 = n->unk28;
            } else {
                arg0->unk126 = n->unk29;
            }
            goto next;
        }
        if (n->unk29 != 0) {
            arg0->unk126 = n->unk29;
            goto next;
        }
        arg0->unk126 = -1;
    case 0:
    band:
        if (arg0->unkFE != 0 && ((s32 (*)())func_801C9F60)(arg0) != 0) {
            b = &def->unkD8[arg0->unk42];
        } else {
            b = &def->unkD8[arg0->unk42];
            if (d >= b->unk4 || func_80073924(arg0->unk44) > b->unkC) {
                p = w;
                q = def->unkCF;
                c = def->unkC8;
                a = def->unkD8;
                do {
                    *p = 0;
                    if (a == b) {
                        if (d < b->unk4) {
                            *p = *q;
                        }
                    } else if (d < a->unk0) {
                        *p = *q;
                    }
                    a++;
                    p++;
                    c--;
                    q++;
                } while (c != 0);
                arg0->unk42 = func_80014DFC(def->unkC8, w, 1);
                arg0->unk44 = func_80073904();
                b = &def->unkD8[arg0->unk42];
            }
        }
        if (d >= b->unk8) {
            arg0->unk136 = 0;
        } else {
            arg0->unk136 = 1;
        }
        sub = &b->unkE[arg0->unk136];
        if (func_80073924(arg0->unk12A) > sub->unkC[arg0->unk130]) {
        pick:
            arg0->unk130 = func_80014DFC(def->unkCA, sub->unk0, 1);
            arg0->unk12A = func_80073904();
        }
        k = func_80014DFC(def->unkCC + 1, def->unk3B8[arg0->unk130], 1);
        if (k != 0) {
            func_801CA404(arg0, k[def->unk397]);
        }
        if (func_80073924(arg0->unk12C) > def->unk4E[arg0->unk132].unkE * 60) {
            arg0->unk132 = func_80014DFC(def->unk4C, &def->unk4E[0].unkD, 0x28);
            arg0->unk12C = func_80073904();
        }
        break;
    case 5:      /* messages it ignores: one in 5-7 and one at 0x80 or above (retail's */
    case 0x8200: /* compare tree, not a jump table; the exact values left no code) */
        break;
    }
    return 0;
}

s32 func_801CABA4(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3) {
    MsnHit hit;
    MsnVec a;
    MsnVec d;
    MsnVec o1;
    MsnVec o2;

    if (func_800745D0(arg0, &a, arg1->unk5, arg1->unk6, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, arg2 & 0xFFFF, arg0->unk36, arg1->unk12, (s16)-arg1->unk14,
                          arg1->unk16, (s16)-arg1->unk18, arg1->unk1A, &hit) != 0 && (hit.unk10.unk6 & 2)) {
            if (arg0->unk133 >= arg1->unk1E) {
                if (arg1->unk0 == 1) {
                    if (arg0->unk134 < arg1->unk1C) {
                        arg0->unk134++;
                    }
                    arg0->unk133 = 0;
                }
            } else {
                arg0->unk133++;
            }
            if (arg1->unk11 != 0) {
                d.unk0 = hit.unk10.unk0 - arg0->unk10C.unk0;
                d.unk2 = hit.unk10.unk2 - arg0->unk10C.unk2;
                d.unk4 = hit.unk10.unk4 - arg0->unk10C.unk4;
                arg0->unk10C = hit.unk10;
                func_80015258(&a, &arg0->unk10, arg3, &hit.unk10, &d, &o1, &o2, arg1->unk11);
            } else {
                o2 = hit.unk18;
            }
            if (arg1->unk0 != 0) {
                arg0->unk64.unk12 = o2.unk0;
                arg0->unk64.unk14 = -o2.unk2;
                arg0->unk64.unk16 = 0;
            } else {
                arg0->unk64.unk12 = o2.unk0;
                arg0->unk64.unk16 = -o2.unk2;
                arg0->unk64.unk14 = 0;
            }
            return 1;
        }
        arg0->unk133 = 0;
        arg0->unk134 = 0;
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

void func_801CAE30(MsnActor *arg0, MsnAttack *arg1) {
    MsnVec seg[2];
    MsnVec r;
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */
    MsnCannon *t;
    MsnDef *def;
    MsnInst *inst;
    MsnModel *model;
    MsnChain *c;
    MsnPart *part;
    s32 hit;
    s32 ok;
    s32 k;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 life;

    t = &D_8008E658[arg1->unk2 & 0xF];
    def = arg0->unk108;
    hit = func_801CABA4(arg0, arg1, 0, t->unk0);
    if (def->unk0 != 0
        || (arg0->unk3C == 0x22 && arg0->unk64.unk0 == arg0->unk135 && func_8004EBF8(&arg0->unk64) != 0)) {
        inst = arg0->unk60;
        arg0->unk64.unk18 = arg1->unkB;
        if (inst != NULL && inst->unkE == arg1->unkB) {
            model = D_801A6134[arg0->unk8.unk6];
            c = (MsnChain *)((u8 *)model + ((s32 *)((u8 *)model + model->unk14))[arg1->unkB]);
            part = &inst->unk20[c[arg1->unk4 + 1].unk0];
            if (part->unk26 & 4) {
                goto end;
            }
        }
        if (arg0->unk3F == 0) {
            if (arg0->unk3E == 0) {
                if (hit == 0) {
                    goto end;
                }
                if (arg1->unkF < (rand() & 0xFF)) {
                    goto end;
                }
                arg0->unk3E = arg1->unk10;
            }
            if (!(arg1->unk2 & 0x40)) {
                ok = func_800745D0(arg0, seg, arg1->unk5, arg1->unk6, 2, 0, 1);
            } else if (arg0->unk3E & 1) {
                ok = func_800745D0(arg0, seg, arg1->unk5, arg1->unk6, 2, 0, 1);
            } else {
                ok = func_800745D0(arg0, seg, arg1->unk7, arg1->unk8, 2, 0, 1);
            }
            if (ok != 0) {
                seg[1].unk0 -= seg[0].unk0;
                seg[1].unk2 -= seg[0].unk2;
                seg[1].unk4 -= seg[0].unk4;
                VectorNormalSS(&seg[1], &seg[1]);
                k = (arg0->unk108->unk24 * t->unk2) >> 8;
                if (k != 0) {
                    arg0->unkCC -= (seg[1].unk0 * k) >> 6;
                    arg0->unkCE -= (seg[1].unk2 * k) >> 6;
                    arg0->unkD0 -= (seg[1].unk4 * k) >> 6;
                    if (arg0->unk3D == 2 || arg0->unk3D == 3) {
                        func_801C88BC(arg0, 0, 0, 0x100, &arg0->unkCC);
                    }
                }
                switch (arg1->unk2 & 0xF) {
                default:
                    goto shot;
                case 0:
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CE324, 0x14, 3, 0x78,
                                  D_801CE328, D_801CE32C, 0, 4);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 1:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 7);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 2:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 6);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 3:
                    if (func_800781E8(arg0) == 0) {
                        goto shot;
                    }
                    seg[1].unk0 = (seg[1].unk0 * 75) >> 9;
                    seg[1].unk2 = (seg[1].unk2 * 75) >> 9;
                    seg[1].unk4 = (seg[1].unk4 * 75) >> 9;
                    if (arg0->unk48 != NULL) {
                        dx = (arg0->unk48->unk8.unk0 - arg0->unk8.unk0) >> 1;
                        dy = (arg0->unk48->unk8.unk2 - arg0->unk8.unk2) >> 1;
                        dz = (arg0->unk48->unk8.unk4 - arg0->unk8.unk4) >> 1;
                        life = (SquareRoot0(dx * dx + dy * dy + dz * dz) << 2) / 600;
                    } else {
                        life = (s16)(arg1->unk12 / 600);
                    }
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_80086448(arg0, &arg1->unk22, seg, &r, &seg[1], 0x31, 0, life);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 4:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 5);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 5:
                    func_8008840C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 1);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 6:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 3, 0x31, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 7:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 1, 0, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 8:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 2, 0, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 9:
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CE330, 0x14, 3, 0x78,
                                  D_801CE334, D_801CE338, 0, 4);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                }
            }
        shot:
            arg0->unk3E--;
            arg0->unk64.unk1 = arg1->unkC;
            arg0->unk3F = t->unk5;
        }
    } else if (hit != 0 && arg0->unk3D != 0xC0 && arg0->unk3C != 0x22) {
        arg0->unk135 = arg1->unkB + 0x2A;
        arg0->unk3C = 0x22;
        arg0->unk133 = 0;
        arg0->unk36 |= 0x10;
    }
end:
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

void func_801CB604(MsnActor *arg0, MsnAttack *arg1) {
    MsnFire f;
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */
    s32 z;
    s32 spd;
    MsnGun *g;
    s32 hit;
    u8 t;

    z = 0;
    if (arg1->unk2 & 0xFF00) {
        switch (arg1->unk2 & 0xF000) {
        case 0x2000:
            spd = D_8008FC48[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x4000:
            spd = D_8008FEE8[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x6000:
            spd = D_8008FB58[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x7000:
            spd = 0x258;
            break;
        }
    } else {
        g = &D_8008E530[arg1->unk2 & 0xF];
        spd = g->unk8;
        f.unk4 = spd;
        f.unk8 = g->unkC;
        f.unkA = g->unkE;
        f.unkC = g->unk10;
        f.unkE = g->unk12;
        f.unk10 = arg1->unk4;
        f.unk12 = g->unk18;
        f.unk18 = g->unk0;
        f.unk1C = g->unk4;
    }
    hit = func_801CABA4(arg0, arg1, 0, spd);
    arg0->unk64.unk18 = arg1->unkB;
    if (arg0->unk64.unk1 == 0xFF) {
        t = arg0->unk3F;
        if (t == 0) {
            if (arg0->unk3E == 0) {
                if (hit == 0) {
                    return;
                }
                if (arg1->unkF < (rand() & 0xFF)) {
                    return;
                }
                arg0->unk3E = arg1->unk10;
            }
            if (!(arg1->unk2 & 0x40)) {
                f.unk0 = arg1->unk5;
                f.unk2 = arg1->unk6;
            } else if (arg0->unk3E & 1) {
                f.unk0 = arg1->unk5;
                f.unk2 = arg1->unk6;
            } else {
                f.unk0 = arg1->unk7;
                f.unk2 = arg1->unk8;
            }
            if (arg1->unk2 & 0x20) {
                f.unk0 |= 0x8000;
            }
            f.unk0 |= arg1->unk2 & 0xFF00;
            f.unk6 = arg1->unk12 + 0x190;
            func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, z, z + 1);
            arg0->unk14E[0] = 0xB4;
            arg0->unk14E[1] = 0xA0;
            arg0->unk14E[2] = 0x8C;
            arg0->unk148 |= 0xF0;
            arg0->unk15C |= 1 << f.unk2;
            arg0->unk3E--;
            if (arg0->unk3E == 0) {
                arg0->unk64.unk1 = arg1->unkC;
                arg0->unk3F = arg1->unk20;
            }
        } else {
            arg0->unk3F = t - 1;
        }
    }
}

void func_801CB974(MsnActor *arg0, MsnAttack *arg1) {
    MsnFire f;
    s32 n;
    s32 k;
    s32 m;
    MsnSpread *r;
    s32 a;
    u8 t;

    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    arg0->unk64.unk18 = arg1->unkB;
    t = arg0->unk3F;
    if (t == 0) {
        if (arg0->unk3E == 0) {
            func_801CABA4(arg0, arg1, 0, 0);
            if (arg0->unk134 == 0) {
                return;
            }
            if (arg1->unkF < (rand() & 0xFF)) {
                return;
            }
            if ((arg1->unk2 & 0x20) && arg0->unk134 < arg1->unk1C) {
                return;
            }
            arg0->unk3E = arg0->unk134;
            arg0->unk133 = 0;
            arg0->unk134 = 0;
        }
        n = (arg1->unk2 & 0x10) ? arg0->unk3E : 1;
        k = arg1->unk2 & 0xF;
        if (--n != -1) {
            do {
                arg0->unk3E--;
                if ((arg0->unk48->unk38 & 8) && rand() < 0x4000) {
                    break;
                }
                if (!(arg1->unk2 & 0x40)) {
                    if (k < 10) {
                        f.unk0 = arg1->unk5 | 0x800;
                    } else {
                        f.unk0 = arg1->unk5 | 0x900;
                    }
                    f.unk2 = arg1->unk6;
                } else if (arg0->unk3E & 1) {
                    if (k < 10) {
                        f.unk0 = arg1->unk5 | 0x800;
                    } else {
                        f.unk0 = arg1->unk5 | 0x900;
                    }
                    f.unk2 = arg1->unk6;
                } else {
                    if (k < 10) {
                        f.unk0 = arg1->unk7 | 0x800;
                    } else {
                        f.unk0 = arg1->unk7 | 0x900;
                    }
                    f.unk2 = arg1->unk8;
                }
                if (!(arg1->unk2 & 0x80)) {
                    m = 0;
                } else if (!(arg1->unk2 & 0x40)) {
                    m = arg0->unk3E * 2;
                } else {
                    m = arg0->unk3E & 0xFFFE;
                }
                if (k < 10) {
                    r = &D_8008E610[arg1->unk2 & 0xF];
                    f.unkA = r->unk0;
                    f.unkC = 0x30;
                    f.unkE = r->unk1;
                    a = func_80014D78(r->unk4) - (r->unk4 >> 1);
                    func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, m, m + 1, a,
                                  func_80014D78(r->unk6) - (r->unk6 >> 1), arg0->unk48);
                } else {
                    f.unkA = arg1->unk2 - 10;
                    func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, m, m + 1);
                }
            } while (--n != -1);
        }
        if (arg0->unk3E == 0) {
            arg0->unk3F = arg1->unk20;
        }
    } else {
        arg0->unk3F = t - 1;
    }
}

s32 func_801CBCF0(MsnActor *arg0, MsnVec *arg1) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = arg1->unk0 - arg0->unk8.unk0;
    dy = arg1->unk2 - arg0->unk8.unk2;
    dz = arg1->unk4 - arg0->unk8.unk4;
    return abs(dx) + abs(dy) + abs(dz);
}

void func_801CBD44(MsnActor *arg0) {
    MsnPoint pts[3];
    MsnHit hit;
    MsnDef *def;
    MsnPoint *p;
    MsnEffect *e;
    MsnNode *nd;
    MsnAttack *a;
    s32 i;
    u8 k;

    def = arg0->unk108;
    func_80078598(arg0);
    arg0->unk148 &= 0xF;
    k = arg0->unk64.unk0;
    if (k == 0x38 || k == 0x2F) {
        arg0->unk15C &= def->unk38 | (1 << def->unk2D);
    } else {
        arg0->unk15C &= def->unk38;
    }
    if (arg0->unk40 != 0xFF) {
        if (func_800564AC(arg0->unk60, arg0->unk8.unk6 + 0x80, &arg0->unk8, &arg0->unk10, 2, pts) != 0) {
            i = 2;
            p = pts;
            do {
                i--;
                e = func_80086F20(0, &p->unk4, 0x29, 0x14, (rand() & 1) + 3, D_801CE384, D_8019F52E, D_801CE38C,
                                  D_801CE390);
                p++;
                e->unk12 = 0x50;
            } while (i != 0);
        }
        if (func_800754D0(arg0, &D_801CE33C[def->unk4B]) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk126 != -1) {
        nd = &gMsnNodes[arg0->unk126];
        if (arg0->unk8.unk0 >= nd->unk0 + (nd->unk22 << 8) && nd->unk0 + (nd->unk25 << 8) >= arg0->unk8.unk0 &&
            arg0->unk8.unk2 >= nd->unk2 + (nd->unk23 << 8) - 8 && nd->unk2 + (nd->unk26 << 8) >= arg0->unk8.unk2 &&
            arg0->unk8.unk4 >= nd->unk4 + (nd->unk24 << 8) && nd->unk4 + (nd->unk27 << 8) >= arg0->unk8.unk4) {
            if (arg0->unk54 != NULL) {
                arg0->unk54(arg0, 9);
            }
        }
    }
    if (arg0->unk3F == 0) {
        k = arg0->unk132;
        if (arg0->unk131 != k) {
            arg0->unk131 = k;
            if (arg0->unk3C == 0x22 && def->unk0 == 0) {
                arg0->unk3C = 0x23;
                arg0->unk36 |= 0x10;
            }
            arg0->unk133 = 0;
            arg0->unk134 = 0;
            arg0->unk3E = 0;
        }
    }
    if (arg0->unk64.unk1 != 0xFF) {
        func_8007C790(arg0);
    }
    arg0->unk64.unk18 = -1;
    if (arg0->unk3C == 0x20 || arg0->unk3C == 0x21) {
        return;
    }
    if (arg0->unk12E == 0) {
        if (arg0->unk48 != NULL && def->unk3C.unk2 != 0 &&
            (arg0->unk8.unk2 - arg0->unk48->unk8.unk2 >= 0 ? arg0->unk8.unk2 - arg0->unk48->unk8.unk2
                                                             : arg0->unk48->unk8.unk2 - arg0->unk8.unk2) < 0x3E8 &&
            func_80073C2C(arg0->unk48, &arg0->unk8, arg0->unk10.unk2, 0, 0, arg0->unk36, def->unk42 & 0xFFF, -0x200,
                          0x200, -0x200, 0x200, &hit) != 0 &&
            (hit.unk10.unk6 & 2)) {
            if (!(arg0->unk36 & 0x10)) {
                if (arg0->unk3D == 0xC0) {
                    arg0->unk3C = 0x21;
                    arg0->unk36 |= 0x10;
                } else {
                    arg0->unk3C = 0x20;
                    arg0->unk36 |= 0x10;
                }
                arg0->unk12E = def->unk44;
                return;
            }
            if (arg0->unk3C == 0x22 && def->unk0 == 0) {
                arg0->unk3C = 0x23;
                arg0->unk36 |= 0x10;
                return;
            }
        }
    } else {
        arg0->unk12E--;
    }
    if (def->unk4C != 0) {
        a = &def->unk4E[arg0->unk131];
        switch (a->unk0) {
        case 0:
        case 0x80:
            func_801CB604(arg0, a);
            break;
        case 1:
            func_801CB974(arg0, a);
            break;
        case 2:
            func_801CAE30(arg0, a);
            break;
        }
    }
}

void func_801CC254(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;
    u8 t[2];
    MsnDef *def;
    s32 a;
    s32 k;

    def = arg0->unk108;
    if (arg0->unk160 == 0) {
        t[0] = 0x3C;
        t[1] = 0x78;
        func_80075418(arg0, arg1, arg4, t[def->unk4B], 0x100);
    }
    if (arg1->unk4 != 0) {
        arg0->unk15C = 0;
        arg0->unk148 = 0;
        a = func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &v);
        v.unk0 <<= 6;
        v.unk2 <<= 6;
        v.unk4 <<= 6;
        if (arg0->unk3C == 0x22) {
            *(MsnVec *)&arg0->unkCC = v;
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C9AB0);
            return;
        }
        a = ((a - 0x200) & 0xFFF) >> 10;
        if ((arg0->unk3D == 0xC0 || v.unk2 < -0x1D) && def->unk16 != 0) {
            switch (a) {
            case 0:
                k = 0x29;
                break;
            case 1:
                k = 0x2B;
                break;
            case 2:
                k = 0x2A;
                break;
            case 3:
                k = 0x2C;
                break;
            }
            arg0->unk3C = 0x81;
            arg0->unk36 |= 0x10;
            arg0->unkCC += v.unk0;
            arg0->unkCE += v.unk2 >> 1;
            arg0->unkD0 += v.unk4;
            func_800778B8(arg0, k, 0x400, (MsnVec *)&arg0->unkCC, func_80075750(arg0, arg1->unk4), func_801C8D40);
            return;
        }
        switch (a) {
        case 0:
            k = 0x25;
            break;
        case 1:
            k = 0x27;
            break;
        case 2:
            k = 0x26;
            break;
        case 3:
            k = 0x28;
            break;
        }
        arg0->unk3C = 0x80;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        v.unk0 = arg0->unkCC + v.unk0;
        v.unk2 = arg0->unkCE + v.unk2;
        v.unk4 = arg0->unkD0 + v.unk4;
        func_8007790C(arg0, k, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

void func_801CC5A0(Obj801C52C0_fdat000 *arg0) {
    s16 val;

    arg0->unk42 = 0;
    arg0->unk130 = 0;
    arg0->unk164 *= 4;
    val = func_80073904();
    arg0->unk12A = val;
    arg0->unk12C = val;
    arg0->unk44 = val;
    arg0->unk126 = -1;
    arg0->unk124 = -1;
    arg0->unk128 = 0;
    arg0->unk136 = 0;
    arg0->unk12E = 0;
    arg0->unk133 = 0;
    arg0->unk134 = 0;
    arg0->unk132 = 0;
    arg0->unk131 = 0;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801CC640(Obj801CC640 *arg0) {
    Elem801C52C0 *elem;

    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        if (arg0->unk64.unk0 == 0x16) {
            if (arg0->unk64.unkA == 6) {
                func_8007847C(arg0, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        } else {
            elem = arg0->unk108;
            if (arg0->unk64.unkA == 0xC) {
                func_80078250(arg0, elem->unk30, elem->unk31, 0, 0x50, 0xC8, 0x41, NULL);
            } else if (arg0->unk64.unkA == 5) {
                func_80078250(arg0, elem->unk32, elem->unk33, 0, 0x50, 0xC8, 0x41, NULL);
            }
        }
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

s32 func_801CC77C(MsnActor *arg0) {
    MsnDef *def;

    def = arg0->unk108;
    switch (arg0->unk64.unk0) {
    case 2:
    case 4:
    case 6:
        func_80076E20(arg0, 7, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 7:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 7, 1, D_8007618C);
        }
        return 1;
    case 15:
    case 17:
    case 19:
        func_80076E20(arg0, 0x14, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 20:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0x14, 1, D_8007618C);
        }
        return 1;
    case 9:
        func_80076E20(arg0, 0xA, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 10:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xA, 1, D_8007618C);
        }
        return 1;
    case 12:
        func_80076E20(arg0, 0xD, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 13:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xD, 1, D_8007618C);
        }
        return 1;
    }
    return 1;
}

void func_801CC8A4(MsnActor *arg0, s32 arg1) {
    MsnVec v;
    MsnDef *def;
    s32 k;
    s32 r;

    def = arg0->unk108;
    k = arg1;
    if (arg0->unk36 & 0x10) {
        arg1 = arg0->unk3C;
    }
    if (arg0->unk64.unk0 == 0x16) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_8004DE88((Sub801C563C *)&arg0->unk64, (Sub801C52D0 *)&arg0->unkCC);
            arg0->unkCC <<= 6;
            arg0->unkCE <<= 6;
            arg0->unkD0 <<= 6;
            goto stagger;
        }
    } else if (def->unk16 != 0 && arg0->unk3D != 0xC0 && (u32)(arg1 - 0x60) >= 2) {
        if (arg0->unk41 != 0x40 || arg0->unk3D != 0xB0) {
            if ((s16)arg0->unk2C - arg0->unk8.unk2 < 50) {
                goto state;
            }
            v.unk0 = arg0->unk8.unk0;
            v.unk2 = arg0->unk8.unk2 + 50;
            v.unk4 = arg0->unk8.unk4;
            D_801A5DC8[0] = 1;
            r = func_80074FA4(arg0, &v);
            D_801A5DC8[0] = 0;
            if (r != 0) {
                goto state;
            }
            arg1 = 0x4B;
            arg0->unkCE = 0x100;
            arg0->unkD0 = 0;
            arg0->unkCC = 0;
            arg0->unk3C = 0x4B;
            arg0->unk41 = 0x4B;
        }
        arg0->unk148 = 0;
        arg0->unk15C = 0;
        switch (arg0->unk64.unk0) {
        case 1:
        case 2:
        case 0x30:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x1A);
            return;
        case 3:
        case 4:
        case 0x34:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x20);
            return;
        case 5:
        case 6:
        case 0x35:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x21);
            return;
        case 0xE:
        case 0xF:
        case 0x31:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x1B);
            return;
        case 0x10:
        case 0x11:
        case 0x36:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x22);
            return;
        case 0x12:
        case 0x13:
        case 0x37:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x23);
            return;
        case 8:
        case 9:
        case 0x32:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x1C);
            return;
        case 0xB:
        case 0xC:
        case 0x33:
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x1D);
            return;
        case 0x2D:
        case 0x2E:
            arg0->unk36 &= 0xFFEF;
            func_801C8820((Obj801C52C0_fdat000 *)arg0, 0x18);
            return;
        }
    }
state:
    switch (arg1) {
    case 1:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 2, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 1:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 1, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 3:
        case 5:
            func_800766E0(arg0, 1, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 1, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 2:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 4, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 3:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 3, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 1:
        case 5:
            func_800766E0(arg0, 3, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 3, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 3:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 6, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 5:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 5, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 1:
        case 3:
            func_800766E0(arg0, 5, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 5, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 6:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0xF, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 14:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 0xE, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 16:
        case 18:
            func_800766E0(arg0, 0xE, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 0xE, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 7:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0x11, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 16:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 0x10, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 14:
        case 18:
            func_800766E0(arg0, 0x10, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 0x10, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 8:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0x13, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 18:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 0x12, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 14:
        case 16:
            func_800766E0(arg0, 0x12, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 0x12, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 4:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 9, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 8:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 8, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 8, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 5:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0xC, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 11:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CC640);
            } else {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CC77C(arg0) != 0) {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 0:
        if (func_801CC77C(arg0) != 0) {
            func_80076578(arg0, 0, 1, D_80076014);
            arg0->unk64.unkE = def->unk22;
            break;
        }
        break;
    case 0x40:
        if (arg0->unk3D != 0xC0) {
            if (func_801CC77C(arg0) != 0) {
                if (arg0->unk64.unk0 == 0x38) {
                    func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
                    goto slow;
                }
                func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
            }
        } else {
        stagger:
            func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x19, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        }
        break;
    case 0x41:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1A, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x42:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x20, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x43:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x21, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x44:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1B, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x45:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x22, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x46:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x23, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x47:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1C, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x48:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1D, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x4B:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x18, 1, def->unk22, (Sub801C52D0 *)&arg0->unkCC, func_801C8D40);
        break;
    case 0x60:
        func_801C86BC((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
        if (arg0->unk64.unk0 != 0x17) {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_8004CE44(0xE, (Sub801C52D0 *)&arg0->unk8, 60, 0);
        }
        switch (k) {
        case 1:
            func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 2:
            func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 3:
            func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 6:
            func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 7:
            func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 8:
            func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 4:
            func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 5:
            func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CC640);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        default:
            if (arg0->unk64.unk0 == 0x17) {
                if (func_8004EBF8(&arg0->unk64) != 0) {
                    arg0->unk36 &= 0xFFEF;
                    func_80076578(arg0, 0, 1, D_80076014);
                } else {
                    func_800765E8(arg0, 0x17, 1, D_80076078);
                }
            } else {
                func_800765E8(arg0, 0x17, 1, D_80076078);
                *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            }
            arg0->unk64.unkE = def->unk22;
            break;
        }
        break;
    case 0x61:
        func_801C86BC((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
        if (arg0->unk64.unk0 == 0x24) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
                func_80076578(arg0, 0, 1, D_80076014);
            } else {
                func_800765E8(arg0, 0x24, 1, D_80076078);
            }
        } else {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_800765E8(arg0, 0x24, 1, D_80076078);
            func_8004EA3C(&arg0->unk64, 1, &def->unk9);
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
                func_8007847C((Obj801CC640 *)arg0, 100, 5, 300, 700, 100, 300, 0x40);
            }
        }
        break;
    case 0x30:
        func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x31:
        func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x32:
        func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x35:
        func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x37:
        func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x33:
        func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x34:
        func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x36:
        func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
        break;
    case 0x38:
        if (((s16)arg0->unkCC >= 0 ? (s16)arg0->unkCC : -(s16)arg0->unkCC) >= 21
            || ((s16)arg0->unkD0 >= 0 ? (s16)arg0->unkD0 : -(s16)arg0->unkD0) >= 21) {
            r = -ratan2((s16)arg0->unkCC, (s16)arg0->unkD0);
        r = r - arg0->unk10.unk2 + 0x100;
        switch (r >> 9 & 7) {
            case 0:
                func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 1:
                func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 2:
                func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 3:
                func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 4:
                func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 5:
                func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 6:
                func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            case 7:
                func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C902C);
                break;
            }
            break;
        }
        func_80076578(arg0, 0, 1, D_80076014);
        func_801C86BC((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
        arg0->unk64.unkE = def->unk22;
        break;
    case 0x20:
        if (arg0->unk64.unk0 == 0x38 && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800766E0(arg0, 0x38, 1, 0, 0, NULL, func_801C9620);
    slow:
        arg0->unk64.unkE = 0x400;
        break;
    case 0x21:
        if (arg0->unk64.unk0 == 0x2F && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x2F, 1, 0x400, (Sub801C52D0 *)&arg0->unkCC, func_801C97D4);
        break;
    case 0x22:
        if ((u32)(arg0->unk64.unk0 - 0x2D) >= 2) {
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
        }
        func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C9AB0);
        break;
    case 0x23:
        if (arg0->unk64.unkC < 0) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
            }
            func_80077170(arg0, arg0->unk135, -1, (MsnVec *)&arg0->unkCC, func_801C9AB0);
        } else {
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C9AB0);
            arg0->unk64.unkC = -1;
            arg0->unk64.unk6 = arg0->unk28;
            arg0->unk64.unk8 = arg0->unk2A;
        }
        break;
    case 0x80:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, (MsnVec *)&arg0->unkCC, -1, D_800764C4);
        break;
    case 0x81:
        func_800778B8(arg0, arg0->unk64.unk0, 0x400, (MsnVec *)&arg0->unkCC, -1, func_801C8D40);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = arg1;
    }
}

void func_801CDBD4(Obj801C52C0 *arg0) {
    arg0->unk50 = func_801CC8A4;
    arg0->unk54 = func_801CA644;
    arg0->unk58 = func_801CBD44;
    arg0->unk5C = func_801CC254;
    func_801CC5A0(arg0);
}
