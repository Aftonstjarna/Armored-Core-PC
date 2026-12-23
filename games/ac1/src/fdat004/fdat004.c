#include "common.h"
#include "mission.h"
#include "fdat004.h"

/* FDAT_034's func_801C532C falling 0x40 a frame to -0x780, drifting an eighth of its step, slowing by 0x40. */
void func_801C4D30(MsnActor *arg0) {
    MsnVec v;
    s32 n;

    func_800784F8(arg0, 400, 300, 500);
    if (arg0->unk3C == 0x81) {
        if (arg0->unkD2 != 0) {
            arg0->unkD2--;
            goto up;
        }
        arg0->unk36 &= ~0x10;
    }
    func_80075FC0((void *)arg0);
    func_80075BC0(arg0, &v);
    if (v.unk2 <= 0 || (s16)arg0->unkCE >= 0x4B1) {
        arg0->unkCE -= 0x40;
        if ((s16)arg0->unkCE < -0x780) {
            *(s16 *)&arg0->unkCE = -0x780;
        }
    } else {
    up:
        arg0->unkCE += 0x100;
        if ((s16)arg0->unkCE > 0x2580) {
            arg0->unkCE = 0x2580;
        }
    }
    switch (arg0->unk3C) {
    case 2:
        func_80014728(arg0->unk10.unk2, &v);
    drift:
        v.unk0 >>= 3;
        v.unk4 >>= 3;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        n = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (n > 0x1900000) {
            n = SquareRoot0(n);
            arg0->unkCC = (s16)arg0->unkCC * 0x1400 / n;
            arg0->unkD0 = (s16)arg0->unkD0 * 0x1400 / n;
        }
        break;
    case 3:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto drift;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto drift;
    case 5:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto drift;
    default:
        func_800143B8(&arg0->unkCC, 0x40, 0x1400, &arg0->unkCC);
        break;
    }
    func_8004C98C(0x80, (u8 *)D_801A5DC0 + 0x1000, &arg0->unk8, &arg0->unkCC, 100, 8000, 0x2134, 0, 0x32);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* Sets an actor's motion by its mode (arg1, or the mode it holds while flag 0x10 is set): modes 1-5 and 0x81 start
   motion 0-4 (0x81 without its flag) with func_801C4D30 as its step; any other mode stands it still (func_80076578,
   the motion's unkE 0x200). Keeps the mode in unk3C unless flag 0x10 holds one. */
void func_801C4FFC(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    D_801A5DC8 = 0;
    switch (m) {
    case 1:
        func_800775B8(arg0, 0, 1, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 2:
        func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 3:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 4:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 5:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 0x81:
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C4D30);
        break;
    case 0:
    default:
        func_80076578(arg0, 0, 1, D_80076014);
        arg0->unk64.unkE = 0x200;
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* func_801C5738's eased aim (FDAT_034) with a jitter in state 2: up to 15 off the pitch, 16 either way off the yaw. */
s32 func_801C513C(Obj801C59E8 *arg0) {
    MsnActor *a = (MsnActor *)arg0;
    MsnHit hit;
    MsnVec v;

    if (func_800745D0(a, &v, 0, 0, 1, 1) != 0
        && func_80073C2C(a->unk48, &v, a->unk10.unk2, 0, 0, a->unk36, 10000, -0x400, 0x400, -0x578, 0x578, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        if (a->unk42 == 2) {
            hit.unk18.unk0 -= rand() & 0xF;
            hit.unk18.unk2 += (rand() & 0x1F) - 0x10;
        }
        a->unk64.unk12 = func_800132CC(a->unk64.unk12, hit.unk18.unk0, 0x10);
        a->unk64.unk14 = func_800132CC(a->unk64.unk14, -hit.unk18.unk2, 0x10);
        return 1;
    }
    *(MsnVec *)&a->unk64.unk12 = *(MsnVec *)D_80039C78;
    return 0;
}

void func_801C52A0(Obj801C59E8 *arg0) {
    u8 temp;

    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7060) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk7C == 0 && arg0->unk42 != 0 && func_801C513C(arg0) != 0) {
        arg0->unk7C = 0;
        if ((arg0->unk3C.unk0 & 0xFFFF00) == 0xC000) {
            if (rand() < 0x51F) {
                arg0->unk3C.unk0_b[2] = 5;
            }
        } else {
            temp = arg0->unk3C.unk0_b[3];
            if (temp == 0) {
                func_80077B78(arg0, 0x17, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7084, 1, 0, 1);
                arg0->unk3C.unk0_b[3] = 1;
                arg0->unk148 = 0xF;
                arg0->unk14A = 0xB4;
                arg0->unk14B = 0xA0;
                arg0->unk14C = 0x8C;
                arg0->unk15C = 1;
                arg0->unk3C.unk0_b[2]--;
                return;
            }
            arg0->unk3C.unk0_b[3] = temp - 1;
        }
    }
}

void func_801C53F4(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = -func_80014D78(2000);
    func_800759A4(arg0, arg1, &vec);
}

void func_801C5464(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C54CC(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

INCLUDE_RODATA("asm/USA/fdat004/nonmatchings/fdat004", D_801C4B40);

/* A walker's message handler (unk54). 4: stops (unk40, unk42 0) and rests; 1, 2: alerts (unk42 1 unless already 2) and
   picks a move from 16; 5 and 0x8100 nothing; others by its stance (unk42) and its target's distance (func_80073714):
   idle (0) it alerts when near, or by chance unless actor 1 is an alert walker (retail tests actor 1 fifteen times);
   alert (1) or hunting (2) it charges (3) beyond 8000, hunts now and then or calms after 300 frames (func_80073924),
   and picks a move from 64; charging it calms within 4000, else keeps charging. The moves: func_801C53F4 (1-5),
   func_801C5464 and func_801C54CC (2, 3). */
s32 func_801C5534(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    s32 k;
    s32 n;
    s32 i;
    MsnActor *a;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 4:
        if (arg0->unk40 != 0xFF) {
            arg0->unk40 = 0;
        }
        arg0->unk42 = 0;
        arg0->unk36 &= ~0x10;
        arg0->unk44 = func_80073904();
        goto rest;
    case 1:
    case 2:
        if (arg0->unk42 != 2) {
            arg0->unk42 = 1;
            arg0->unk44 = func_80073904();
        }
        k = rand() & 0xF;
        goto pick;
    case 5:
        return 0;
    default:
        arg0->unk64.unk18 = -1;
        if (d < 7000) {
            arg0->unk64.unk18 = 0;
        }
        switch (arg0->unk42) {
        case 0:
            if (d < 8000 && rand() < 0x6666) {
            alert:
                arg0->unk42 = 1;
                arg0->unk44 = func_80073904();
                k = rand() & 3;
                goto pick;
            }
            if (d < 32000) {
                d >>= 5;
                if (func_80014D78((d * d * d) >> 14) < 0x1DC) {
                    i = 15;
                    n = 0;
                    a = &gMsnActors[1];
                    for (; i != 0; i--) {
                        if (a->unk0 != NULL && a->unk54 == (void (*)())func_801C5534 && a->unk42 != 0) {
                            n++;
                        }
                    }
                    if (n < 2) {
                        goto alert;
                    }
                }
            }
        rest:
            arg0->unk41 = 0;
            return 0;
        case 1:
        case 2:
            if (d > 8000) {
                arg0->unk42 = 3;
                arg0->unk44 = func_80073904();
                goto walk2;
            }
            if (arg0->unk42 == 2) {
                if (func_80073924(arg0->unk44) > 300) {
                    arg0->unk42 = 1;
                    arg0->unk44 = func_80073904();
                }
            } else if (arg0->unk2E != 0x7FFF && rand() < 0xCCD) {
                arg0->unk42 = 2;
                arg0->unk44 = func_80073904();
            }
            k = rand() & 0x3F;
        pick:
            switch (k) {
            case 0:
            case 1:
            case 2:
                goto walk2;
            case 3:
                func_801C53F4((uptr)arg0, 3);
                break;
            case 4:
            case 5:
                func_801C5464((uptr)arg0, 2);
                return 0;
            case 6:
            case 7:
                func_801C54CC((uptr)arg0, 2);
                return 0;
            case 8:
                func_801C5464((uptr)arg0, 3);
                return 0;
            case 11:
                func_801C54CC((uptr)arg0, 3);
                return 0;
            case 12:
                func_801C53F4((uptr)arg0, 4);
                break;
            case 13:
                func_801C53F4((uptr)arg0, 5);
                break;
            case 14:
                func_801C53F4((uptr)arg0, 1);
                break;
            }
            break;
        case 3:
            if (d < 4000) {
                arg0->unk42 = 1;
                arg0->unk44 = func_80073904();
                goto pick;
            }
        walk2:
            func_801C53F4((uptr)arg0, 2);
            break;
        default:
            return 0;
        }
        break;
    }
    return 0;
}

/* A hit callback: flying (mode 0xC0) it is knocked down (mode 0x81) along the knock-back (func_80075798, scaled by 64)
   into motion 0 with func_801C4D30, taking the hit (func_80075418, 0x64) at full strength, else counting it into
   unkD2; on the ground it takes the hit (0x32) at full strength and drops to mode 0. */
void func_801C58AC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk3D == 0xC0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_80075798(arg0, arg1, arg2, arg3, 0xF33, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C4D30);
        if (arg0->unk160 == 0) {
            func_80075418(arg0, arg1, arg4, 0x64, -1);
            arg0->unkD2 = -1;
        } else {
            arg0->unkD2 = func_80075750(arg0, arg4);
        }
        return;
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x32, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C59E8(Obj801C59E8 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4FFC;
    arg0->unk54 = func_801C5534;
    arg0->unk58 = func_801C52A0;
    arg0->unk5C = func_801C58AC;
    arg0->unk42 = 0;
    arg0->unk164 *= 4;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* A turret's aim: a cast at the link (func_80073C2C, its range unkFC) that hits sets the motion's aim to the hit's
   angles (the heading added) and returns 1; otherwise the default aim (D_80039C78) and 0. */
s32 func_801C5A90(MsnActor *arg0) {
    MsnHit hit;

    if (func_80073C2C(arg0->unk48, &arg0->unk8, arg0->unk10.unk2, 0, 0, arg0->unk36, arg0->unkFC, -0x400, 0x400, -0x800,
                      0x800, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = hit.unk18.unk2 + arg0->unk10.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    *(MsnVec *)&arg0->unk64.unk12 = *(MsnVec *)&D_80039C78;
    return 0;
}

/* A spinning turret's attack step (unk58): spins its part 5; settling (unk40 not 0xFF), at 0 it frees its node
   (bit 15 of unk1C) and leaves its place there, then its death burst (func_800754D0); otherwise, with its motion free
   and its aim on the link (func_801C5A90), it turns toward the aim and once facing it fires a shot of its range unkFC
   (D_801C70C8) with the aim cleared, flashes and pauses 60 frames. */
void func_801C5B70(MsnActor *arg0) {
    MsnInst *inst;
    MsnPart *part;
    MsnNode *n;
    MsnBotDef *def;
    u16 aim;

    inst = arg0->unk60;
    if (inst != NULL) {
        part = inst->unk20;
        part[5].unk8 += 0x40;
        part[5].unk26 |= 1;
    }
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (arg0->unk40 == 0) {
            n = &gMsnNodes[*(u16 *)&arg0->unkFE]; /* its node, a halfword at 0xFE in this actor */
            n->unk1C &= 0x7FFF;
            n->unk0 = arg0->unk8.unk0;
            n->unk2 = arg0->unk8.unk2;
            n->unk4 = arg0->unk8.unk4;
            n->unk8 = arg0->unk10.unk0;
            n->unkA = arg0->unk10.unk2;
            n->unkC = arg0->unk10.unk4;
        }
        if (func_800754D0((Obj801C59E8 *)arg0, D_801C70A4) != 0) {
            func_80078E1C((Obj801C59E8 *)arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C5A90(arg0) != 0) {
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, arg0->unk64.unk14, 0x20);
        arg0->unk64.unk18 = 0;
        if (func_800148E4(arg0->unk10.unk2, arg0->unk64.unk14, 0x20) != 0 && arg0->unk3F == 0) {
            D_801C70C8_f.unk6 = arg0->unkFC;
            aim = arg0->unk64.unk14;
            def = arg0->unk0;
            arg0->unk64.unk14 = 0;
            func_80077B78((Obj801C59E8 *)arg0, 0x17, def->unk1C, def->unk20, (u8 *)&D_801C70C8_f, 1, 0, 1);
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xB4;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk64.unk14 = aim;
            arg0->unk15C = 1;
            arg0->unk3F = 0x3C;
        }
    }
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

/* An actor's message handler that only checks its link: the motion's unk18 is 0 while func_80073714 finds the link
   (unkFC), else -1. */
s32 func_801C5D8C(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

/* A hit callback: an actor at full strength takes the hit (func_80075418, 0x3C) and goes back to mode 0. */
void func_801C5DDC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x3C, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5E30(Obj801C59E8 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C5D8C;
    arg0->unk58 = func_801C5B70;
    arg0->unk50 = NULL;
    arg0->unk5C = func_801C5DDC;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

/* FDAT_004's carrier: while it settles (unk40 not 0xFF) it rises 50 a frame to its floor (func_8006D4BC) and bursts when
   destroyed (func_800754D0). Otherwise it follows its path (D_801C70E8): entering a step plays its music cue (by the
   mission, D_8019F518) and sound, then each frame it moves along its heading at the speed and climb eased from the
   previous step's (the climb's quotient a statement of its own: `cur + q` then keeps retail's load order), keeps its
   area (func_8006E6B4), its engine sound and its floor (func_80075030), sets its motion, and by the step carries,
   lifts or drops the player (gMsnActors[0]) or leaves once out of range. */
void func_801C5EA8(MsnActor *arg0) {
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
        if (func_800754D0((void *)arg0, D_801C71C8) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801C70E8[++arg0->unk42];
        arg0->unk44 = st->unk8;
        if (st->unkB != 0xFF) {
            switch (D_8019F518) {
            case 6:
                tbl = D_801C71F0;
                break;
            case 8:
                tbl = D_801C71F4;
                break;
            case 21:
                tbl = D_801C71F8;
                break;
            case 26:
                tbl = D_801C71FC;
                break;
            case 36:
                tbl = D_801C7200;
                break;
            default:
                tbl = D_801C71EC;
                break;
            }
            func_800529F0(0, 0, tbl[st->unkB]);
        }
        if (st->unkE != 0) {
            func_8004D178(st->unkE, 0, 0x7F, 0x7F, 0);
        }
    } else {
        st = &D_801C70E8[arg0->unk42];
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
    D_801A5DC8 = 1;
    t = func_80075030(arg0, 0x1800);
    if (t != NULL) {
        arg0->unk2C = t->unkC.unk2;
        arg0->unk30 = t->unk4 - (MsnArea *)D_801D0B68;
    } else {
        arg0->unk2C = 0x7FFF;
        arg0->unk30 = -1;
    }
    D_801A5DC8 = 0;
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

/* A hit callback: with no player the damage only counts (unk160); else an actor at full strength takes the hit
   (func_80075418, 0xC8) and goes back to mode 0. */
void func_801C64AC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

/* Sets up the player's stand-in actor: mode 1, its step and hit callbacks, motion 0; the player slot (actor 0) at rest
   with no player (D_8019F52A 0xFFFF) and its heading, the camera flag and its position saved in the block at
   0x801987D8 (one object: the flag store keeps the copy behind it), flags 0x2400, and the default aim. */
void func_801C6528(MsnActor *arg0) {
    arg0->unk36 = 1;
    arg0->unk58 = func_801C5EA8;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C64AC;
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

void func_801C6640(MsnArea *arg0) {
    MsnZoneArg *p;
    s32 i;

    i = arg0 - (MsnArea *)D_801D0B68;
    if (((u32 *)D_801AC860)[i >> 5] & (1 << (i & 0x1F))) {
        p = (MsnZoneArg *)arg0->unk38;
        func_8004D610((MsnVec *)&arg0->unk18, (MsnVec *)&arg0->unk20, p->unk0, p->unk2, p->unk3, p->unk4, p->unk5, p->unk6);
    }
}

void func_801C66D8(Obj801C66D8 *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk0 = func_801C6640;
    arg0->unk2C->unk4 = NULL;
}

void func_801C6720(Obj801C6720 *arg0) {
    arg0->unkA += 0x20;
}

void func_801C6734(Obj801C6734 *arg0) {
    Sub801C5FDC *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6720;
}

/* A burning wreck's step: unless gone, every eighth frame while it is visible and the player is within 12000, a fire
   (func_80086F20, kind 0x29) and a smoke puff (func_80086854: kind 5, sizes 400, 400, 100). */
void func_801C6770(MsnMine *arg0) {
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
            func_80086F20(0, arg0, 0x29, 0x50, (rand() & 3) + 6, D_801C7204, D_8019F52E, D_801C720C, D_801C7210)->unk12 =
                0x50;
            e = func_80086854(0, arg0, D_801C7214);
            e->unk10 = 5;
            e->unkBC = 400;
            e->unkBA = 400;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C690C(Obj801C6734 *arg0) {
    Sub801C5FDC *task;

    task = func_80073674(1);
    arg0->unk14 = task;
    task->unk0 = func_801C6770;
}

/* A zone's task step: hands its box (the position plus the corners x256) and its settings to func_8004D610. */
void func_801C6948(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6A28(Obj801C6734 *arg0) {
    Sub801C5FDC *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6948;
}

/* A goal node's task step: builds its goal box (position plus the corners x256), sets bit unk28 of D_80040FB0 while the
   player stands in it, publishes the box of nodes 1 and 2, and for node 1 sends message 8 (steer to the box) to every
   other living actor outside it that takes messages (flag 0x100). */
void func_801C6A64(MsnNode *arg0) {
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

void func_801C6D80(Obj801C6734 *arg0) {
    Sub801C5FDC *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6A64;
}

void func_801C6DBC(void) {
}

void func_801C6DC4(void) {
    D_801AC80C = 0;
    func_80078B14(&D_8019FB68.unk2CC0, &D_8019FB68);
    D_8019F51C->unk20[D_8019FB68.unk2CC0.unkE](&D_8019FB68.unk2CC0);
    func_80056C6C(1, 0x1FB, 1, 1, 2, 0xD, 1);
}

/* FDAT_012's func_801C79D4 (the wind's drift, the timer, the player hold) ending, once records 7-10 are all met, in a
   counter D_801C7224 with music 0x68 and sound 0x80 at 10. */
void func_801C6E54(void) {
    s32 n;

    if (rand() < 0x148) {
        D_801C7218 = func_80014D78(0x101) - 0x80;
        D_801C721C = func_80014D78(0x101) - 0x80;
    }
    {
        s16 *w = (s16 *)&D_8019F52E[0];

        if (*w < D_801C7218) {
            *w += 1;
        } else if (D_801C7218 < *w) {
            *w -= 1;
        }
    }
    {
        s16 *w = (s16 *)&D_8019F52E[4];

        if (*w < D_801C721C) {
            *w += 1;
        } else if (D_801C721C < *w) {
            *w -= 1;
        }
    }
    n = D_801C7220;
    if (n < 0x1000) {
        D_801C7220 = n + 1;
        func_8008A798(n);
    }
    if (D_8019F52A_a[0] == 0xFFFE) {
        D_8019F52A_a[0] = 0;
        D_801AC80C = 1;
    }
    if (D_8019F528 == 0 && D_8019FAB8.unk0[7].unk4[3] != -1 && D_8019FAB8.unk0[7].unk0 == 3
        && D_8019FAB8.unk0[8].unk4[3] != -1 && D_8019FAB8.unk0[8].unk0 == 3 && D_8019FAB8.unk0[9].unk4[3] != -1
        && D_8019FAB8.unk0[9].unk0 == 3 && D_8019FAB8.unk0[10].unk4[3] != -1 && D_8019FAB8.unk0[10].unk0 == 3) {
        if (D_801C7224 == 10) {
            func_800529F0(0, 0, 0x68);
            func_8004C318(0x80);
        }
        D_801C7224++;
    }
}
