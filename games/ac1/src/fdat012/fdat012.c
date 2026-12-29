#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat012.h"

s32 func_801C4DA0(MsnActor *arg0) {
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

void func_801C4E80(MsnActor *arg0) {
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
        if (func_800754D0((Obj801C4C94 *)arg0, D_801C7BD4) != 0) {
            func_80078E1C((Obj801C4C94 *)arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C4DA0(arg0) != 0) {
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, arg0->unk64.unk14, 0x20);
        arg0->unk64.unk18 = 0;
        if (func_800148E4(arg0->unk10.unk2, arg0->unk64.unk14, 0x20) != 0 && arg0->unk3F == 0) {
            D_801C7BF8_f.unk6 = arg0->unkFC;
            aim = arg0->unk64.unk14;
            def = arg0->unk0;
            arg0->unk64.unk14 = 0;
            func_80077B78((Obj801C4C94 *)arg0, 0x17, def->unk1C, def->unk20, (u8 *)&D_801C7BF8_f, 1, 0, 1);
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

s32 func_801C509C(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

void func_801C50EC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x3C, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5140(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C509C;
    arg0->unk58 = func_801C4E80;
    arg0->unk50 = NULL;
    arg0->unk5C = func_801C50EC;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

/* func_801C4DA0 with the cast's flags 8 and the aim's pitch held at -0x40 or below; returns the hit's first word. */
void *func_801C51B8(Obj801C4C94 *arg0) {
    MsnActor *a = (MsnActor *)arg0;
    Hit801C51B8 hit;

    if (func_80073C2C(a->unk48, &a->unk8, a->unk10.unk2, 0, 8, a->unk36, a->unkFC, -0x400, 0x400, -0x800, 0x800, &hit)
            != 0
        && (hit.unk10.unk6 & 2)) {
        if (hit.unk18.unk0 > -0x40) {
            hit.unk18.unk0 = -0x40;
        }
        a->unk64.unk12 = hit.unk18.unk0;
        a->unk64.unk14 = hit.unk18.unk2 + a->unk10.unk2;
        a->unk64.unk16 = 0;
        return hit.unk0;
    }
    *(MsnVec *)&a->unk64.unk12 = *(MsnVec *)D_80039C78;
    return NULL;
}

void func_801C52B8(Obj801C4C94 *arg0) {
    Obj801C52B8 *sub;
    Elem801C52B8 *elem;
    Sub801C4E00 *info;
    void *ret;
    u16 saved;
    s32 idx;

    if (arg0->unk60 != NULL) {
        sub = arg0->unk60->unk20;
        sub->unk1F8 += 0x40;
        sub->unk216 |= 1;
    }
    arg0->unk148 = 0;
    if (arg0->unk40 != 0xFF) {
        if (arg0->unk40 == 0) {
            elem = &D_80198B08[arg0->unkFE];
            elem->unk1C &= 0x7FFF;
            elem->unk0.unk0 = arg0->unk8.unk0;
            elem->unk0.unk2 = arg0->unk8.unk2;
            elem->unk0.unk4 = arg0->unk8.unk4;
            elem->unk8.unk0 = arg0->unk10.unk0;
            elem->unk8.unk2 = arg0->unk10.unk2;
            elem->unk8.unk4 = arg0->unk10.unk4;
        }
        if (func_800754D0(arg0, D_801C7C18) != 0) {
            func_80078E1C(arg0);
        }
    } else {
        if (arg0->unk7C == 0) {
            ret = func_801C51B8(arg0);
            if (ret != NULL) {
                arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, arg0->unk78, 0x20);
                arg0->unk7C = 0;
                if (func_800148E4(arg0->unk10.unk2, arg0->unk78, 0x20) != 0 && arg0->unk3F == 0) {
                    saved = arg0->unk78;
                    info = arg0->unk0;
                    arg0->unk78 = 0;
                    arg0->unk3E = arg0->unk3E == 0;
                    idx = arg0->unk3E * 2;
                    func_80077B78(arg0, 0x17, info->unk1C, info->unk20, D_801C7C3C, 1, idx, idx + 1, 0, 0, ret);
                    arg0->unk3F = 0x3C;
                    arg0->unk148 = 0xF;
                    arg0->unk14A = 0xB4;
                    arg0->unk14B = 0xA0;
                    arg0->unk78 = saved;
                    arg0->unk14C = 0x8C;
                }
            }
        }
        if (arg0->unk3F != 0) {
            arg0->unk3F--;
        }
    }
}

s32 func_801C54E4(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

void func_801C5534(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x3C, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5588(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C54E4;
    arg0->unk58 = func_801C52B8;
    arg0->unk50 = NULL;
    arg0->unk5C = func_801C5534;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

INCLUDE_RODATA("asm/USA/fdat012/nonmatchings/fdat012", D_801C4B40);

/* A hover's motion step (func_800775B8's end callback): its steering (func_800784F8); a held climb (state 0x81, unkD2
   frames); placed, it now and then rises 8 to 300; else its lift (unkCE) rises 0x100 a frame to 0x2580 while the ground
   is near (func_80075FC0, func_80075BC0), or falls 0x40 to -0x780; by its state it drifts along its heading at half its
   step, held to 0x500 (3; 4 turned about, 5 and 6 a quarter either way) or to 0xA00 (10; 8 and 9 a quarter either
   way), or slows (func_800143B8); its engine (func_8004CC30) and, at the motion's end (func_8004F080), its state
   callback. */
void func_801C5600(MsnActor *arg0) {
    MsnVec v;
    s32 n;

    func_800784F8(arg0, 400, 300, 500);
    if (arg0->unk3C == 0x81) {
        if (arg0->unkD2 == 0) {
            arg0->unk36 &= ~0x10;
        } else {
            arg0->unkD2--;
        }
    }
    if (arg0->unk40 != 0xFF && rand() < 0x2667) {
        arg0->unkCE += 8;
        if ((s16)arg0->unkCE > 300) {
            arg0->unkCE = 300;
        }
    } else {
        func_80075FC0(arg0);
        func_80075BC0(arg0, &v);
        if (v.unk2 <= 0 || (s16)arg0->unkCE >= 0x4B1) {
            arg0->unkCE -= 0x40;
            if ((s16)arg0->unkCE < -0x780) {
                *(s16 *)&arg0->unkCE = -0x780;
            }
        } else {
            arg0->unkCE += 0x100;
            if ((s16)arg0->unkCE > 0x2580) {
                arg0->unkCE = 0x2580;
            }
        }
    }
    switch (arg0->unk3C) {
    case 3:
        func_80014728(arg0->unk10.unk2, &v);
    drift1:
        v.unk0 >>= 1;
        v.unk4 >>= 1;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        n = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (n > 0x190000) {
            n = SquareRoot0(n);
            arg0->unkCC = (s16)arg0->unkCC * 0x500 / n;
            arg0->unkD0 = (s16)arg0->unkD0 * 0x500 / n;
        }
        break;
    drift2:
        v.unk0 >>= 1;
        v.unk4 >>= 1;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        n = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (n > 0x640000) {
            n = SquareRoot0(n);
            arg0->unkCC = (s16)arg0->unkCC * 0xA00 / n;
            arg0->unkD0 = (s16)arg0->unkD0 * 0xA00 / n;
        }
        break;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto drift1;
    case 5:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto drift1;
    case 6:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto drift1;
    case 8:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto drift2;
    case 9:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto drift2;
    case 10:
        func_80014728(arg0->unk10.unk2, &v);
        goto drift2;
    default:
        func_800143B8(&arg0->unkCC, 0x80, 0x500, &arg0->unkCC);
        break;
    }
    func_8004CC30(0x89, D_801A5DC0 + 0x1000, &arg0->unk8, 100, 8000, 0x2134, 0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* A bot's state callback (unk50): unless busy (unk36 bit 4: it keeps unk3C), 0 stands (func_800765E8), 1-6 and 8-10
   start a motion (func_800775B8, func_801C5600 at its end; 1 from a stop, 8-10 as 5, 3 and 6), 7 sits or rises from
   its seat, 0x81 replays its motion; the state is kept in unk3C. */
void func_801C59E8(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 0:
        func_800765E8(arg0, 0, 1, D_80076078);
        break;
    case 1:
        if (arg0->unk64.unk0 == 1) {
            func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C5600);
        } else {
            *(s16 *)&arg0->unkCE = -0x40;
            arg0->unkD2 = 0;
            arg0->unkD0 = 0;
            arg0->unkCC = 0;
            func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C5600);
        }
        break;
    case 2:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C5600);
        break;
    case 3:
    case 10:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C5600);
        break;
    case 4:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C5600);
        break;
    case 5:
    case 8:
        func_800775B8(arg0, 5, 1, 0x200, &arg0->unkCC, func_801C5600);
        break;
    case 6:
    case 9:
        func_800775B8(arg0, 6, 1, 0x200, &arg0->unkCC, func_801C5600);
        break;
    case 7:
        if (arg0->unk64.unk0 == 1) {
            if ((s16)arg0->unk64.unkA == 0) {
                arg0->unk36 &= ~0x10;
                func_800765E8(arg0, 0, 1, D_80076078);
                m = 0;
            } else {
                func_800765E8(arg0, 1, -1, D_80076078);
            }
        } else {
            func_800765E8(arg0, 1, -1, D_80076078);
        }
        break;
    case 0x81:
        func_800775B8(arg0, arg0->unk64.unk0, 0, 0x200, &arg0->unkCC, func_801C5600);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* An actor's aim at its link (muzzle 1/5, a cast of 10000): a hit eases the motion's yaw toward the hit's
   (func_800132CC, 24) with the chain cleared and returns 1; otherwise the default aim (D_80039C78) and 0. */
s32 func_801C5C40(MsnActor *arg0) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, 1, 5, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 10000, -0x100, 0x400, -0x200, 0x200, &hit)
               != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = func_800132CC(arg0->unk64.unk12, hit.unk18.unk0, 0x18);
        arg0->unk64.unk18 = 0;
        return 1;
    }
    *(MsnVec *)&arg0->unk64.unk12 = *(MsnVec *)D_80039C78;
    return 0;
}

/* A glowing turret's attack step (unk58): its glow pulses (rsin of unkFC, LoadAverageCol between D_801C7C5C and
   D_801C7C60) and lights the ground below it within 4096 (func_80056B54); dying, its death burst (func_800754D0);
   otherwise, aimed (unk42 1, func_801C5C40): in mode 0xC0 near its link (under 1500) it starts a burst of 5 one time
   in ten, else fires one shot of the burst (func_80077B78, D_801C7C88) and flashes, or waits out its pause; not aimed,
   it arms the motion's chain (-1). */
void func_801C5D48(MsnActor *arg0) {
    MsnVec v;
    MsnBotDef *def;
    u8 *col;
    s32 t;
    u32 h;

    func_80078598(arg0);
    arg0->unk148 = 0xF0;
    arg0->unk15C = 0;
    t = (rsin(arg0->unkFC) + 0x1000) >> 1;
    col = arg0->unk14E;
    arg0->unkFC += 0x40;
    LoadAverageCol(D_801C7C5C, D_801C7C60, t, 0x1000 - t, col);
    h = (s16)arg0->unk2C - arg0->unk8.unk2;
    if (h <= 0x1000) {
        v.unk0 = arg0->unk8.unk0;
        v.unk4 = arg0->unk8.unk4;
        v.unk2 = arg0->unk2C;
        func_80056B54(arg0, &v, 0, arg0->unk10.unk6, 0xFFFF, col, ((s32)h >> 2) + 0x400);
    }
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7C64) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk42 == 1) {
        if (func_801C5C40(arg0) != 0) {
            if ((*(s32 *)&arg0->unk3C & 0xFFFF00) == 0xC000) {
                if (func_80073714(arg0, 0x7FFFFFFF) < 1500 && rand() < 0xCCD) {
                    arg0->unk3E = 5;
                }
            } else if (arg0->unk3F == 0) {
                def = arg0->unk0;
                func_80077B78(arg0, 0x17, def->unk1C, def->unk20, D_801C7C88, 1, 0, 1);
                arg0->unk3F = 1;
                arg0->unk148 = 0xFF;
                arg0->unk14A = 0xB4;
                arg0->unk14B = 0xA0;
                arg0->unk14C = 0x8C;
                arg0->unk15C = 0x20;
                arg0->unk3E--;
            } else {
                arg0->unk3F--;
            }
        }
    } else {
        arg0->unk64.unk18 = -1;
    }
}

/* Throws the actor straight up (func_80075A90) from 500 to 800 under its floor height unk2C. */
void func_801C5F54(MsnActor *arg0, s32 arg1) {
    MsnVec v;

    v.unk4 = 0;
    v.unk0 = 0;
    v.unk2 = arg0->unk2C - func_80014D78(300) - 500;
    func_80075A90(arg0, arg1, &v);
}

/* An actor's message handler (unk54). 0x8100, 5: nothing; 4: restarts (mode and state 7, back to waiting); 1-2: when
   active a random move from a roll of 16, else it rises (func_801C5F54, 1); others: waiting (unk42 0) it rises when its
   link comes within 15000 or while it is still counting (unkFE); active, beyond 18000 it settles back down (0x7FFF)
   once its count is out, then within 1600 a random move from a roll of 2 by 4 or 32, else move 0x22 (none); the count
   unkFE runs down. Always 0. */
s32 func_801C5FB4(MsnActor *arg0, s32 arg1, ...) {
    MsnVec v;
    s32 d;
    u32 r;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 4:
        if (arg0->unk40 != 0xFF) {
            arg0->unk40 = 0;
        }
        arg0->unk3C = 7;
        arg0->unk41 = 7;
        arg0->unk42 = 0;
        arg0->unk44 = func_80073904();
        break;
    case 1 ... 2:
        if (arg0->unk42 != 0) {
            arg0->unk42 = 1;
            arg0->unk44 = func_80073904();
            r = rand() & 0xF;
            goto pick;
        }
        goto rise;
    case 5:
        break;
    default:
        switch (arg0->unk42) {
        case 0:
            if (d >= 15000 && arg0->unkFE == 0) {
                return 0;
            }
        rise:
            arg0->unk42 = 1;
            arg0->unk44 = func_80073904();
            func_801C5F54(arg0, 1);
            return 0;
        case 1:
            if (d > 18000 && arg0->unkFE == 0) {
                arg0->unk42 = 0;
                arg0->unk44 = func_80073904();
                v.unk4 = 0;
                v.unk0 = 0;
                v.unk2 = 0x7FFF;
                func_80075A90(arg0, 2, &v);
            }
            r = 0x22;
            if (d < 1601) {
                if (rand() & 1) {
                    r = (rand() & 3) + 8;
                } else {
                    r = rand() & 0x1F;
                }
            }
        pick:
            switch (r) {
            case 0 ... 5:
                func_801C5F54(arg0, 3);
                break;
            case 6 ... 7:
                func_801C5F54(arg0, 2);
                break;
            case 8 ... 9:
                func_801C5F54(arg0, 5);
                break;
            case 10 ... 11:
                func_801C5F54(arg0, 6);
                break;
            case 32:
                func_801C5F54(arg0, 8);
                break;
            case 33:
                func_801C5F54(arg0, 9);
                break;
            case 34:
                func_801C5F54(arg0, 10);
                break;
            }
            break;
        }
        if (arg0->unkFE != 0) {
            arg0->unkFE--;
        }
        break;
    }
    return 0;
}

/* A bot's hit callback (unk5C): it turns on alert (unkFE 10); a shot with knock-back throws it (func_80075798) and
   starts the stagger toward the side it came from (func_800775B8, motions 3-6 by quarter turns, func_801C5600 at the
   end); then the hit is handed on (func_80075418) or, once down, mapped (func_80075750) into unkD2. */
void func_801C621C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    s32 m;
    s32 d;

    arg0->unkFE = 10;
    if (arg1->unk4 != 0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        d = func_80075798(arg0, arg1, arg2, arg3, 0xF33, (MsnVec *)&arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        switch (((d - 0x200) & 0xFFF) >> 10) {
        case 0:
            m = 3;
            break;
        case 1:
            m = 6;
            break;
        case 2:
            m = 4;
            break;
        case 3:
            m = 5;
            break;
        }
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_800775B8(arg0, m, 0, 0x200, &arg0->unkCC, func_801C5600);
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 100, 0x100);
        arg0->unkD2 = -1;
    } else {
        arg0->unkD2 = func_80075750(arg0, arg4);
    }
}

void func_801C63A0(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C59E8;
    arg0->unk54 = func_801C5FB4;
    arg0->unk58 = func_801C5D48;
    arg0->unk5C = func_801C621C;
    arg0->unk64.unk18 = 0;
    arg0->unkFC = 0;
    arg0->unkFE = 0;
    arg0->unk42 = 0;
    arg0->unk164 *= 4;
    arg0->unk44 = func_80073904();
    arg0->unk41 = 0;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C6454(MsnActor *arg0) {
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
        if (func_800754D0((void *)arg0, D_801C7D88) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801C7CA8[++arg0->unk42];
        arg0->unk44 = st->unk8;
        if (st->unkB != 0xFF) {
            switch (D_8019F518) {
            case 6:
                tbl = D_801C7DB0;
                break;
            case 8:
                tbl = D_801C7DB4;
                break;
            case 21:
                tbl = D_801C7DB8;
                break;
            case 26:
                tbl = D_801C7DBC;
                break;
            case 36:
                tbl = D_801C7DC0;
                break;
            default:
                tbl = D_801C7DAC;
                break;
            }
            func_800529F0(0, 0, tbl[st->unkB]);
        }
        if (st->unkE != 0) {
            func_8004D178(st->unkE, 0, 0x7F, 0x7F, 0);
        }
    } else {
        st = &D_801C7CA8[arg0->unk42];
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

void func_801C6A58(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

void func_801C6AD4(MsnActor *arg0) {
    arg0->unk36 = 1;
    arg0->unk58 = func_801C6454;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C6A58;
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

void func_801C6BEC(Obj801C4C94 *arg0) {
    arg0->unk36 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

s32 func_801C6C1C(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C7DC4.unk11 = D_801C7DC8.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C7DC4.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C7DC4);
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

void func_801C6E74(Obj801C5B1C *arg0) {
    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk4 = func_801C6C1C;
}

s32 func_801C6EB0(Obj801C5B1C *arg0, s32 arg1, Elem801C6EB0 * __ptr32 *arg2, ...) {
    Sub801C6EB0 *data;

    if (arg1 == 0x8100) {
        if (((*arg2)->unkC & 7) == 2) {
            data = arg0->unk38;
            func_8008A0B0(data->unk0, data->unk1, data->unk2, data->unk4, data->unk5);
            if (arg0->unk38->unk6 == 1) {
                arg0->unk2C = NULL;
            }
            return 1;
        }
    }
    return 0;
}

void func_801C6F48(Obj801C5B1C *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk4 = func_801C6EB0;
}

void func_801C6F84(MsnMine *arg0) {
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
            func_80086F20(0, arg0, 0x29, 0x50, (rand() & 3) + 6, D_801C7DCC, D_8019F52E, D_801C7DD4, D_801C7DD8)->unk12 =
                0x50;
            e = func_80086854(0, arg0, D_801C7DDC);
            e->unk10 = 5;
            e->unkBC = 400;
            e->unkBA = 400;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C7120(Obj801C7120 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(1);
    arg0->unk14 = task;
    task->unk0 = func_801C6F84;
}

/* A switch panel's hit callback: without a shot it runs its event, and one of a kind is then gone; a kind-2 panel hit
   runs its second event, blows up where it is visible (func_80086854, func_800873F8) and is gone (flags 0xC000). */
s32 func_801C715C(MsnPanel *arg0, s32 arg1) {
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
            func_80086854(0, &v, D_801C7DE0);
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

/* Whether an event can run: kind 7 only while neither of its flags (D_80031A94, D_80031B34) is set. */
s32 func_801C729C(s32 arg0, s32 arg1) {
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

void func_801C72E4(Obj801C7120 *arg0) {
    Sub801C5F98 *task;

    if (func_801C729C(arg0->unk22, arg0->unk24) != 0 && func_801C729C(arg0->unk2A, arg0->unk2C) != 0) {
        task = func_80073674(4);
        arg0->unk14 = task;
        task->unk4 = func_801C715C;
    } else {
        arg0->unk6 = -1;
    }
}

void func_801C7358(Obj801C5F00 *arg0) {
    u8 num;
    s32 count;
    Elem801C5F00 *elem;

    num = arg0->unk23;
    if (num != 0) {
        count = num;
        elem = &D_801D0B68[arg0->unk24];
        do {
            if (elem->unk2C != 0) {
                return;
            }
            count--;
            elem++;
        } while (count != 0);
        arg0->unk6 = -1;
        arg0->unk14 = NULL;
        arg0->unk1C |= 0x8000;
    }
}

void func_801C73BC(Obj801C5F00 *arg0) {
    u8 num;
    s32 count;
    Elem801C52B8 *elem;

    num = arg0->unk23;
    if (num != 0) {
        count = num;
        elem = &D_80198B08[arg0->unk24];
        do {
            if (elem->unk0.unk6 != -1) {
                return;
            }
            count--;
            elem++;
        } while (count != 0);
        arg0->unk6 = -1;
        arg0->unk14 = NULL;
        arg0->unk1C |= 0x8000;
    }
}

void func_801C7434(Obj801C7120 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C7358;
        break;
    case 1:
        task->unk0 = func_801C73BC;
        break;
    }
}

void func_801C74A0(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C7580(Obj801C7120 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C74A0;
}

void func_801C75BC(MsnNode *arg0) {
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

void func_801C78D8(Obj801C7120 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C75BC;
}

void func_801C7914(void) {
}

s32 func_801C791C(s32 arg0) {
    if (D_8019F528 == 0 && arg0 == 0) {
        func_800529F0(0, 0, 0x6A);
        D_801C7DE4 = 1;
    }
    return 1;
}

void func_801C7960(void) {
    D_801AC80C = 0;
    func_80078B14(&D_8019FB68.unk2CC0, &D_8019FB68);
    D_8019F51C->unk20[D_8019FB68.unk2CC0.unkE](&D_8019FB68.unk2CC0);
    func_8008A778(0x1EF0, 0x100, 0x8B);
}

/* A mission's frame step: the wind (D_8019F52E's x and z) drifts a step a frame toward a target that changes now and
   then (D_801C7DE8, D_801C7DEC, within 128); the timer counts to 0x1000 (func_8008A798) and a player hold of 0xFFFE is
   let go; while D_8019F528 is 0 and func_80052338 allows, stage 1 (D_801C7DE4) runs func_8008C2FC(0) and moves to 2,
   and in stage 2 music 0x68 and sound 0x80 play at the tenth frame. */
void func_801C79D4(void) {
    s32 n;

    if (rand() < 0x148) {
        D_801C7DE8 = func_80014D78(0x101) - 0x80;
        D_801C7DEC = func_80014D78(0x101) - 0x80;
    }
    {
        s16 *w = (s16 *)&D_8019F52E[0];

        if (*w < D_801C7DE8) {
            *w += 1;
        } else if (D_801C7DE8 < *w) {
            *w -= 1;
        }
    }
    {
        s16 *w = (s16 *)&D_8019F52E[4];

        if (*w < D_801C7DEC) {
            *w += 1;
        } else if (D_801C7DEC < *w) {
            *w -= 1;
        }
    }
    n = D_801C7DF0;
    if (n < 0x1000) {
        D_801C7DF0 = n + 1;
        func_8008A798(n);
    }
    if (D_8019F52A_a[0] == 0xFFFE) {
        D_8019F52A_a[0] = 0;
        D_801AC80C = 1;
    }
    if (D_8019F528 == 0 && func_80052338() != 0) {
        switch (D_801C7DE4) {
        case 1:
            func_8008C2FC(0);
            D_801C7DE4 = 2;
            break;
        case 2:
            if (D_801C7DF4 == 10) {
                func_800529F0(0, 0, 0x68);
                func_8004C318(0x80);
            }
            D_801C7DF4++;
            break;
        }
    }
}

void func_801C7B90(s32 *arg0) {
    Elem801C7B90 *elem;
    s32 i;

    elem = D_8019FB94;
    i = 0xFB;
    do {
        if (elem->unk0 == 3) {
            *arg0 += 0x320;
        }
        i--;
        elem++;
    } while (i != 0);
}
