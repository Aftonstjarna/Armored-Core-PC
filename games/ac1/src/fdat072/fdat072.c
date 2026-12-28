#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat072.h"

INCLUDE_RODATA("asm/USA/fdat072/nonmatchings/fdat072", D_801C4B40);

void func_801C4D28(Obj801C5560 *arg0) {
    Sub8004DE88 v;
    s16 angle;
    s32 flip;
    s32 speed;
    s16 x;

    flip = 0;
    angle = func_80075EB4(arg0);
    switch (arg0->unk3C) {
    case 1:
    turn:
        arg0->unk12 = func_800132CC(arg0->unk12, angle, arg0->unk4->unk8);
        if (flip) {
            func_80014728((arg0->unk12 + 0x800) % 0x1000, &v);
        } else {
            func_80014728(arg0->unk12, &v);
        }
        func_80014338(&v, 0x3E8, &arg0->unkCC);
        speed = 0x3E8;
        break;
    case 2:
        angle += 0x200;
        goto turn;
    case 3:
        angle -= 0x200;
        goto turn;
    case 6:
        angle += 0x800;
        goto turn;
    case 7:
        angle += 0x600;
        goto turn;
    case 8:
        angle += 0xA00;
        goto turn;
    case 4:
        angle += 0x400;
        goto turn;
    case 5:
        angle -= 0x400;
        goto turn;
    case 12:
        angle += 0x200;
    case 11:
    back:
        flip = 1;
        goto turn;
    case 13:
        angle -= 0x200;
        goto back;
    default:
        speed = func_800143B8(&arg0->unkCC, 0x1F4, 0x3E8, &arg0->unkCC);
        break;
    }
    x = func_80013390(arg0->unk108, speed, 0x32);
    arg0->unk108 = x;
    func_8004CC30(0xA1, &D_801A5DC0[0]->unk1000[0x300], &arg0->unk8, (x >> 4) + 0x32, 0x1F40, 0x2710, arg0->unk108 >> 5);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4EE8(Obj801C5560 *arg0, s32 arg1) {
    arg0->unk3C = arg1;
    func_80078598(arg0);
    func_8007732C(arg0, 0, 0, 0, &arg0->unkCC, func_801C4D28);
}

/* An aim check with a range and a lateral half-width: with a sighting point (func_800745D0) and the link in sight
   from it (func_80073C2C, within arg1, arg2 to either side), aims at the hit (height negated) and returns 1; else
   clears the aim. */
s32 func_801C4F3C(MsnActor *arg0, s32 arg1, s32 arg2) {
    MsnHit hit;
    MsnVec v;

    if (func_800745D0(arg0, &v, 1, 1, 1, 2) != 0
        && func_80073C2C(arg0->unk48, &v, arg0->unk10.unk2, 0, 0, arg0->unk36, arg1, -0x258, 0xC8, (s16)-arg2,
                         (s16)arg2, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = -hit.unk18.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

/* func_801C4F3C from the aim's own pitch (unk64.unk14), keeping the aim when there is nothing in sight. */
s32 func_801C5050(MsnActor *arg0, s32 arg1, s32 arg2) {
    MsnHit hit;
    MsnVec v;

    if (func_800745D0(arg0, &v, 1, 1, 1, 2) != 0
        && func_80073C2C(arg0->unk48, &v, arg0->unk64.unk14, 0, 0, arg0->unk36, arg1, -0x258, 0xC8, (s16)-arg2,
                         (s16)arg2, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = -hit.unk18.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    return 0;
}

/* A bot's frame step (unk58): not yet placed it waits to be destroyed (func_800754D0); placed, with a target: beyond
   12000 it looks 15000 ahead and rarely (one in 128) plans a spread, nearer 12000 ahead with a single shot seven times
   in eight and a spread otherwise; with the link in sight (func_801C4F3C, or func_801C5050 at 2000) and rested (unk3F)
   it fires them (func_80077B78: a single shot D_801C6A80, rest 30-37; a pair either side D_801C6AA0, rest 20-51). */
void func_801C5158(MsnActor *arg0) {
    s32 d;
    s32 w;
    s32 one;
    s32 two;

    one = 0;
    two = 0;
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, &D_801C6A5C) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    d = func_80073714(arg0, 0x7FFFFFFF);
    if (d != -1) {
        if (d > 12000) {
            d = 15000;
            w = 1600;
            if ((rand() & 0x7F) == 0) {
                two = 1;
            }
        } else {
            d = 12000;
            w = 1600;
            if (rand() & 7) {
                one = 1;
            } else {
                two = 1;
            }
        }
        if ((func_801C4F3C(arg0, d, w) != 0 || func_801C5050(arg0, d, 2000) != 0) && arg0->unk3F == 0) {
            if (one) {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20,
                              &D_801C6A80, 1, 0, 1);
                arg0->unk3F = (rand() & 7) + 30;
            }
            if (two) {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21,
                              &D_801C6AA0, 2, 0, 1, 0, -0x80, arg0->unk48, 2, 3, 0, 0x80, arg0->unk48);
                arg0->unk3F = (rand() & 0x1F) + 20;
            }
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xB4;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk15C = 2;
        }
    }
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

/* A bot's message handler (unk54). 0: with the link in sight (func_801C4F3C, 12000 ahead, 1600 to either side) a move
   from D_801C6AC0's weights, else one from D_801C6AD0's (0: none); 5 swaps its stance (unk41 1 and 6); 8 steps toward
   the middle of the box it is handed, 1000 below its top (func_80075B08). */
s32 func_801C539C(MsnActor *arg0, s32 arg1, ...) {
    MsnVec v;
    MsnVec *b;
    s32 k;
    u8 m;

    func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 5:
        if (arg0->unk41 == 1) {
            m = 6;
        } else if (arg0->unk41 == 6) {
            m = 1;
        } else {
            return 0;
        }
        arg0->unk41 = m;
        break;
    case 8:
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, arg1);
            b = va_arg(ap, MsnVec *);
            va_end(ap);
        }
#else
        b = ((MsnVec **)&arg1)[1];
#endif
        v.unk0 = (b[0].unk0 + b[1].unk0) >> 1;
        v.unk4 = (b[0].unk4 + b[1].unk4) >> 1;
        v.unk2 = b[1].unk2 - 1000;
        func_80075B08(arg0, 1, &v);
        return 0;
    case 0:
        if (func_801C4F3C(arg0, 12000, 1600) != 0) {
            func_800759A4(arg0, D_801C6AC8[func_80014DFC(8, D_801C6AC0, 1)], D_80039C78);
        } else {
            k = func_80014DFC(10, D_801C6AD0, 1);
            if (k != 0) {
                func_800759A4(arg0, D_801C6ADC[k], D_80039C78);
            }
        }
        break;
    default:
        return 0;
    }
    return 0;
}

void func_801C550C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5560(Obj801C5560 *arg0) {
    arg0->unk36 = 0x102;
    arg0->unk50 = func_801C4EE8;
    arg0->unk54 = func_801C539C;
    arg0->unk58 = func_801C5158;
    arg0->unk5C = func_801C550C;
    arg0->unk7C = 0;
    arg0->unk108 = 0;
    arg0->unk41 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C5600(MsnActor *arg0) {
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
        if (func_800754D0((void *)arg0, D_801C6BC8) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801C6AE8[++arg0->unk42];
        arg0->unk44 = st->unk8;
        if (st->unkB != 0xFF) {
            switch (D_8019F518) {
            case 6:
                tbl = D_801C6BF0;
                break;
            case 8:
                tbl = D_801C6BF4;
                break;
            case 21:
                tbl = D_801C6BF8;
                break;
            case 26:
                tbl = D_801C6BFC;
                break;
            case 36:
                tbl = D_801C6C00;
                break;
            default:
                tbl = D_801C6BEC;
                break;
            }
            func_800529F0(0, 0, tbl[st->unkB]);
        }
        if (st->unkE != 0) {
            func_8004D178(st->unkE, 0, 0x7F, 0x7F, 0);
        }
    } else {
        st = &D_801C6AE8[arg0->unk42];
    }
    func_80014728(arg0->unk10.unk2, &v);
    spd = (st[-1].unk4 - st->unk4) * (u16)arg0->unk44 / st->unk8 + st->unk4;
    arg0->unk8.unk0 += (v.unk0 * spd) >> 12;
    arg0->unk8.unk4 += (v.unk4 * spd) >> 12;
    q = (st[-1].unk2 - st->unk2) * (u16)arg0->unk44 / st->unk8;
    clb = st->unk2 + q;
    arg0->unk8.unk2 += clb;
    arg0->unk10.unk6 = func_8006E6B4(arg0->unk10.unk6, &arg0->unk8);
    func_8004CC30(0x85, (*(u8 * __ptr32 *)D_801A5DC0) + 0x1000, &arg0->unk8, (st[-1].unkC - st->unkC) * (u16)arg0->unk44 / st->unk8 + st->unkC,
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
            func_8004D178(0x86, (s32)((*(u8 * __ptr32 *)D_801A5DC0) + 0x1100), 0x7F, 0x7F, 0);
        }
        break;
    case 4:
        func_8004E98C((void *)&arg0->unk64, 2, -1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004D178(0x86, (s32)((*(u8 * __ptr32 *)D_801A5DC0) + 0x1100), 0x7F, 0x7F, 0);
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

void func_801C5C04(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

void func_801C5C80(MsnActor *arg0) {
    arg0->unk36 = 1;
    arg0->unk58 = func_801C5600;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C5C04;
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

void func_801C5D98(MsnObj *arg0) {
    MsnWatch *w;
    MsnRec *rec;
    MsnActor *a;
    s32 n;
    s32 kind;

    w = (MsnWatch *)arg0->unk38;
    n = w->unk3;
    rec = &((MsnScript *)&D_8019FAB8)->unk0[w->unk2];
    do {
        if (rec->unk4[3] != -1) {
            kind = rec->unk0;
            if (kind == 1) {
                a = &((MsnScript *)&D_8019FAB8)->unk2C00[rec->unk1];
                if (w->unk0 == kind && a->unk40 == 0xFF) {
                    return;
                }
                if (a->unk160 >= w->unk0 - 1) {
                    return;
                }
            } else if (kind != 3) {
                return;
            }
        }
        rec++;
    } while (--n != 0);
    arg0->unk2C = NULL;
    if (func_8006D45C(arg0) != 0) {
        func_8008A0B0(w->unk4, w->unk5, w->unk6, w->unk8, w->unk9);
    }
}

void func_801C5EC0(Obj801C5EC0 *arg0) {
    Sub801C5EC0 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C5D98;
}

void func_801C5EFC(Obj801C5EFC *arg0) {
    Sub801C6954 *sub;
    s32 hit;
    Sub801C5EFC *task;
    s32 dx;
    s32 dy;
    s32 dz;

    sub = arg0->unk14;
    if (!(sub->unk8 & 7)) {
        hit = D_801AC860[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F));
        if (hit != 0) {
            dx = D_801A26C0 - arg0->unk0;
            dy = D_801A26C2 - arg0->unk2;
            dz = D_801A26C4 - arg0->unk4;
            if (SquareRoot0(dx * dx + dy * dy + dz * dz) < 0x1770) {
                task = func_80086854(0, arg0, &D_801C6C04);
                task->unk10 = 5;
                task->unkBC = 0xC8;
                task->unkBA = 0xC8;
                task->unkBE = 0x64;
            }
        }
    }
    sub->unk8++;
}

void func_801C6020(Obj801C6870 *arg0) {
    arg0->unkA += 0x80;
}

void func_801C6034(MsnMine *arg0) {
    MsnVec d;
    MsnVec r;
    MsnMineTask *t;
    MsnNode *n;

    t = arg0->unk14;
    n = t->unkC;
    d.unk0 = n->unk0 - arg0->unk0;
    d.unk2 = n->unk2 - arg0->unk2;
    d.unk4 = n->unk4 - arg0->unk4;
    func_80014AE4(d.unk0, d.unk2, d.unk4, &r);
    arg0->unk8 = func_800132CC(arg0->unk8, r.unk0, arg0->unk2C);
    arg0->unkA = func_800132CC(arg0->unkA, r.unk2 - 0x400, arg0->unk2C);
    arg0->unkC = func_800132CC(arg0->unkC, r.unk4, arg0->unk2C);
    func_80014338(&d, arg0->unk2A, &d);
    arg0->unk0 += d.unk0;
    arg0->unk2 += d.unk2;
    arg0->unk4 += d.unk4;
    if (arg0->unk0 >= n->unk0 - 0x20 && n->unk0 + 0x20 >= arg0->unk0 && arg0->unk2 >= n->unk2 - 0x28
        && n->unk2 + 0x20 >= arg0->unk2 && arg0->unk4 >= n->unk4 - 0x20 && n->unk4 + 0x20 >= arg0->unk4) {
        if (n->unk28 != 0) {
            t->unkC = &gMsnNodes[n->unk28];
        } else {
            n = &gMsnNodes[arg0->unk28];
            t->unkC = n;
            arg0->unk0 = n->unk0;
            arg0->unk2 = n->unk2;
            arg0->unk4 = n->unk4;
        }
    }
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
}

void func_801C6260(MsnMine *arg0) {
    MsnVec b;
    MsnShot s;
    MsnMineTask *t;
    MsnActor *a;
    s32 i;
    s32 dx;
    s32 dy;
    s32 dz;

    t = arg0->unk14;
    if (!(++t->unk8 & 7)) {
        a = gMsnActors;
        i = 16;
        do {
            if (a->unk0 != NULL) {
                dx = (a->unk8.unk0 - arg0->unk0) >> 2;
                dy = (a->unk8.unk2 - arg0->unk2) >> 2;
                dz = (a->unk8.unk4 - arg0->unk4) >> 2;
                if ((u32)(dx * dx + dy * dy + dz * dz) < (u32)t->unkC) {
                    func_801C636C(arg0, &s, &b, &b, 0);
                }
            }
            a++;
        } while (--i != 0);
    }
}

s32 func_801C636C(MsnMine *arg0, MsnShot *arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4) {
    MsnVec v;
    MsnFxPos fx;
    MsnMineTask *t;

    t = arg0->unk14;
    if (arg1 != NULL) {
        if (t->unk9 != 0) {
            return 0;
        }
        t->unk9 = 1;
        arg0->unk1C |= 0x4000;
        func_80073170();
        if (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
            v.unk0 = arg0->unk0;
            v.unk4 = arg0->unk4;
            v.unk2 = arg0->unk2 - (arg0->unk20 >> 1);
            func_80086854(0, &v, D_801C6C08);
            func_800873F8(arg0, &v, 0xA, 0x14, 8, 0);
        }
        if (arg0->unk24 != 0) {
            fx.unk0 = 0x17;
            fx.unk2 = arg0->unk26;
            fx.unk4 = arg0->unk25;
            fx.unk8 = *(MsnVec *)&arg0->unk0;
            func_80087798(0, arg0, &fx, arg0->unk24, 1);
        }
        if (arg0->unk22 != 0) {
            arg0->unk6 = gMsnNodes[arg0->unk22].unk6;
            t->unk0 = func_801C5EFC;
            t->unk8 = 0;
        } else {
            arg0->unk6 = -1;
            arg0->unk14 = NULL;
            arg0->unk1C |= 0x8000;
            func_80073170();
        }
        return 0;
    }
}

void func_801C6524(Obj801C6954 *arg0) {
    u16 temp;

    arg0->unk14 = func_80073674(8);
    arg0->unk14->unk4 = func_801C636C;
    switch (arg0->unk23) {
    case 1:
        arg0->unk14->unk0 = func_801C6020;
        break;
    case 2:
        arg0->unk14->unk0 = func_801C6034;
        arg0->unk14->unkC = (u32)&D_80198B08[arg0->unk28];
        break;
    case 3:
        arg0->unk14->unk0 = func_801C6260;
        temp = arg0->unk28;
        arg0->unk14->unkC = (u32)(temp * temp) >> 4;
        arg0->unk14->unk8 = rand() & 0x1F;
        break;
    }
    arg0->unk14->unk9 = 0;
}

void func_801C6638(MsnNode *arg0) {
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

void func_801C6954(Obj801C6954 *arg0) {
    Sub801C6954 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6638;
}

void func_801C6990(void) {
}

void func_801C6998(void) {
    D_801AC80C = 0;
    func_80078B14(&D_8019FB68.unk2CC0, &D_8019FB68);
    D_8019F51C->unk20[D_8019FB68.unk2CC0.unkE](&D_8019FB68.unk2CC0);
}

void func_801C69FC(void) {
    s32 n;

    n = D_801C6C0C;
    if (n < 0x1000) {
        D_801C6C0C = n + 1;
        func_8008A798(n);
    }
    if (D_8019F52A_a[0] == 0xFFFE) {
        D_8019F52A_a[0] = 0;
        D_801AC80C = 1;
    }
}
