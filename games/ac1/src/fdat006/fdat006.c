#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat006.h"

INCLUDE_RODATA("asm/USA/fdat006/nonmatchings/fdat006", D_801C4B40);

/* An actor's state callback (unk50): by its state (arg1, or the one it holds while flag 0x10 is set): 1, 2 jump
   (func_800767D8); 3, 4 strafe left or right (from motions 3-4 a turn with the strafe's spin, else a strafe start,
   func_80076658); 0 stands (func_80076578); keeps the state in unk3C. */
void func_801C4CD8(MsnActor *arg0, s32 arg1) {
    s32 m;
    s32 k;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_800767D8(arg0, 1, 1, 0, 1, D_801C61AC, D_800760DC);
        break;
    case 2:
        func_800767D8(arg0, 2, 1, 0, 1, D_801C61AC, D_800760DC);
        break;
    case 3:
        k = arg0->unk64.unk0;
        if (k < 5) {
            if (k >= 3) {
                func_80076548(arg0, 2, D_800763F4);
                func_8004E98C(&arg0->unk64, 3, 1, 0);
                *(s16 *)&arg0->unkCE = 20;
                *(s16 *)&arg0->unkD0 = 110;
                arg0->unk64.unk2 = 2;
                break;
            }
        }
        func_80076658(arg0, 3, 1, 8, 20, 110, D_800763F4);
        break;
    case 4:
        k = arg0->unk64.unk0;
        if (k < 5) {
            if (k >= 3) {
                func_80076548(arg0, 3, D_800763F4);
                func_8004E98C(&arg0->unk64, 4, 1, 0);
                *(s16 *)&arg0->unkCE = -20;
                *(s16 *)&arg0->unkD0 = -110;
                arg0->unk64.unk2 = 2;
                break;
            }
        }
        func_80076658(arg0, 4, 1, 8, -20, -110, D_800763F4);
        break;
    case 0:
        func_80076578(arg0, 0, 1, D_80076014);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* An actor's aim at its link (as FDAT_014's func_801C4CB0, muzzle 0/8 and a narrow cast): a hit sets the motion's aim
   to the hit's angles and returns 1; otherwise clears it and returns 0. */
s32 func_801C4EC8(MsnActor *arg0) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, 0, 8, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 6000, -200, 200, -200, 200, &hit) != 0
            && (hit.unk10.unk6 & 2)) {
            arg0->unk64.unk12 = hit.unk18.unk0;
            arg0->unk64.unk14 = -hit.unk18.unk2;
            arg0->unk64.unk16 = 0;
            return 1;
        }
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

void func_801C4FB0(Obj801C52C0 *arg0) {
    Sub801C4FB0 *sub;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C61B0) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk3F != 0 && arg0->unk3E == 0) {
        arg0->unk3F--;
    } else if (rand() < 0x290 && (rand() < 0xCCD || func_801C4EC8(arg0) != 0)) {
        sub = arg0->unk0;
        func_80077B78(arg0, 0x27, sub->unk1C, sub->unk20, D_801C61D4, 1, 0);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xC8;
        arg0->unk14B = 0x3C;
        arg0->unk15C = 0x100;
        arg0->unk14C = 0;
        arg0->unk3F = 5;
    }
}

void func_801C50C0(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

/* An actor's message handler (unk54), as FDAT_024's func_801C5150. 0x8100: nothing; 5: swaps its state between 1 and
   2; 1, 2: one time in three a random move from a roll of 16; others, unless busy (unk42 not 1): far from its link
   (over 1000) it moves in (1), near (under 500) it backs off (2), else a random move from a roll of 8 (states 3, 4) or
   64 (func_801C50C0 moves, func_80075A18 / func_80075A54 turns). Always 0. */
s32 func_801C5124(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u32 r;
    u8 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        if (arg0->unk41 == 1) {
            k = 2;
        } else if (arg0->unk41 == 2) {
            k = 1;
        } else {
            return 0;
        }
        arg0->unk41 = k;
        break;
    case 1 ... 2:
        if (rand() < 0x2A3E) {
            r = rand() & 0xF;
            goto pick;
        }
        break;
    default:
        if (arg0->unk42 == 1) {
            if (d > 1000) {
                func_801C50C0((uptr)arg0, 1);
            } else if (d < 500) {
                func_801C50C0((uptr)arg0, 2);
            } else {
                if (arg0->unk41 >= 3 && arg0->unk41 < 5) {
                    r = rand() & 7;
                } else {
                    r = rand() & 0x3F;
                }
            pick:
                switch (r) {
                case 0 ... 5:
                    func_801C50C0((uptr)arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C50C0((uptr)arg0, 2);
                    break;
                case 8 ... 9:
                    func_80075A18(arg0, 1, &D_80039C78);
                    break;
                case 10 ... 11:
                    func_80075A54(arg0, 1, &D_80039C78);
                    break;
                case 12 ... 13:
                    func_80075A18(arg0, 2, &D_80039C78);
                    break;
                case 14 ... 15:
                    func_80075A54(arg0, 2, &D_80039C78);
                    break;
                case 16 ... 19:
                    func_801C50C0((uptr)arg0, 3);
                    break;
                case 20 ... 23:
                    func_801C50C0((uptr)arg0, 4);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

/* A hit callback: an actor at full strength takes the hit (func_80075418, 0x28) and drops to mode 0. */
void func_801C5320(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5374(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4CD8;
    arg0->unk54 = func_801C5124;
    arg0->unk58 = func_801C4FB0;
    arg0->unk5C = func_801C5320;
    arg0->unk42 = 1;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    arg0->unk64.unk18 = -1;
}

void func_801C541C(Elem801C5F00 *arg0, s32 arg1) {
    s32 count;
    u16 *idx;

    count = arg0->unk26;
    idx = arg0->unk28 + 1;
    do {
        arg0->unk2C->unk10 = arg1;
        if (arg1 == 4) {
            arg0->unk38->unk6 = 0;
        }
        arg0 = &D_801D0B68[*idx++];
        count--;
    } while (count != 0);
}

s32 func_801C546C(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
    MsnArea *a;
    s32 n;

    switch (arg1) {
    case 0x8100:
        if (arg0->unk2C->unk10 < 4) {
            if (((*arg2)->unkC & 7) != 2) {
                return 0;
            }
            if (arg0->unk38->unk6 != 0) {
                func_800529F0(0, 0, arg0->unk38->unk6);
                return 1;
            }
            n = 1;
            goto start;
        }
        break;
    case 0x8201:
        n = 4;
        goto start;
    case 0x8200:
        n = 1;
    start:
        if (arg0->unk2C->unk11 < arg0->unk2C->unk12) {
            a = &((MsnArea *)D_801D0B68)[*arg0->unk28];
            a->unk30 &= ~0x100;
            func_801C541C(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C5588(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C55D8(MsnArea *arg0, s32 arg1) {
    MsnLift *t;
    s32 turn;
    s32 k;
    s32 dir;

    t = arg0->unk2C;
    turn = 1;
    if (arg1 >= 4) {
        turn = 0;
        dir = 1;
        if (arg1 == 4) {
            dir = -1;
        }
    } else {
        k = arg1;
    }
    switch (t->unk10) {
    case 2:
        k += 2;
        dir = -dir;
    case 1:
    case 4:
        if (turn != 0) {
            u16 v;

            k = (k + arg0->unk16) & 3;
            t->unk1E -= t->unk20;
            if ((s16)t->unk1E <= 0) {
                v = t->unk1C;
                t->unk1E += t->unk12;
            } else {
                v = t->unk1A;
            }
            D_801C61F8 = v;
            func_8001380C(D_801C61F4, t->unk8, k, dir);
        } else if (dir > 0) {
            u16 v;

            t->unk1E -= t->unk20;
            if ((s16)t->unk1E <= 0) {
                v = t->unk1C;
                t->unk1E += t->unk12;
            } else {
                v = t->unk1A;
            }
            t->unkA = v;
        } else {
            s32 w;

            t->unk1E -= t->unk20;
            if ((s16)t->unk1E <= 0) {
                w = -t->unk1C;
                t->unk1E += t->unk12;
            } else {
                w = -(s16)t->unk1A;
            }
            t->unkA = w;
        }
        func_80072180(arg0);
        if (t->unk10 == 1 || t->unk10 == 4) {
            if (++t->unk11 < t->unk12) {
                return 1;
            }
            t->unk10 += 2;
        } else {
            if (--t->unk11 == 0) {
                t->unk10 = 0;
                D_801D0B98[*arg0->unk28].unk0 |= 0x100;
                return 2;
            }
            if (t->unk11 < t->unk13) {
                return 1;
            }
            if (arg0->unk38->unkA != 0) {
                return 1;
            }
            if (((s32 (*)())func_801C5588)(t) != 0) {
                func_801C541C(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C5588)(t) == 0) {
            func_801C541C(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C5898(MsnArea *arg0) {
    switch (func_801C55D8(arg0, arg0->unk38->unk7)) {
    case 1:
        if (arg0->unk38->unk8 != 0) {
            func_8004CC30(arg0->unk38->unk8, (arg0 - (MsnArea *)D_801D0B68) + 0x3000, &arg0->unk2C->unk22, 100, 8000,
                          10000, 0);
        }
        break;
    case 2:
        if (arg0->unk38->unk9 != 0) {
            func_8004CE44(arg0->unk38->unk9, &arg0->unk2C->unk22, 0x78, 0);
        }
        break;
    }
}

void func_801C596C(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C5898;
    t->unk4 = func_801C546C;
    t->unk11 = 0;
    t->unk10 = 0;
    t->unk22 = *(MsnVec *)&arg0->unk10;
#ifdef AC_NATIVE
    t->unk12 = (arg0->unk38->unk0 != 0) ? (arg0->unk38->unk2 / arg0->unk38->unk0) : 0xFFu;
    t->unk13 = (arg0->unk38->unk0 != 0) ? (arg0->unk38->unk4 / arg0->unk38->unk0) : 0xFFu;
#else
    t->unk12 = arg0->unk38->unk2 / arg0->unk38->unk0;
    t->unk13 = arg0->unk38->unk4 / arg0->unk38->unk0;
#endif
    w = arg0->unk20 - arg0->unk18;
    h = arg0->unk22 - arg0->unk1A;
    d = arg0->unk24 - arg0->unk1C;
    if (w < d) {
        w = d;
    }
    t->unk16 = w;
    t->unk18 = h;
    func_800131D0(&t->unk1A, t->unk12, arg0->unk38->unk2, t);
}

s32 func_801C5A78(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C61FC.unk11 = D_801C6200.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C61FC.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C61FC);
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

void func_801C5CD0(Obj801C5CD0 *arg0) {
    Sub801C5CD0 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C5A78;
}

void func_801C5D0C(Obj801C52C0 *arg0) {
    s32 idx;
    s32 n;

    if (D_801A26CE == arg0->unk2C->unk10) {
        idx = arg0->unk38->unk6;
        if (idx != 0) {
            n = arg0->unk38->unk8;
            for (n--; n != -1; n--) {
                if (D_801D0B94[idx].unk0 != 0) {
                    return;
                }
                idx++;
            }
        }
        if (func_8008A0B0(arg0->unk38->unk0, arg0->unk38->unk1, arg0->unk38->unk2, arg0->unk38->unk4, arg0->unk38->unk5) != 0) {
            arg0->unk2C = NULL;
        }
    }
}

void func_801C5DCC(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C5D0C;
}

void func_801C5E20(MsnArea *arg0) {
    MsnZoneArg *p;
    s32 i;

    i = arg0 - (MsnArea *)D_801D0B68;
    if (((u32 *)D_801AC860)[i >> 5] & (1 << (i & 0x1F))) {
        p = (MsnZoneArg *)arg0->unk38;
        func_8004D610((MsnVec *)&arg0->unk18, (MsnVec *)&arg0->unk20, p->unk0, p->unk2, p->unk3, p->unk4, p->unk5, p->unk6);
    }
}

void func_801C5EB8(Obj801C5CD0 *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk0 = func_801C5E20;
    arg0->unk2C->unk4 = NULL;
}

void func_801C5F00(Obj801C5F00 *arg0) {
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

void func_801C5F64(Obj801C5F00 *arg0) {
    u8 num;
    s32 count;
    Elem801C5F64 *elem;

    num = arg0->unk23;
    if (num != 0) {
        count = num;
        elem = &D_80198B08[arg0->unk24];
        do {
            if (elem->unk6 != -1) {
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

void func_801C5FDC(Obj801C5F00 *arg0) {
    Sub801C5FDC *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C5F00;
        break;
    case 1:
        task->unk0 = func_801C5F64;
        break;
    }
}

void func_801C6048(void) {
}

void func_801C6050(s32 arg0) {
    D_801D0BA0[arg0].unk0->unk6 = 0;
}

void func_801C6068(s32 arg0) {
    Sub801C6068 *p;

    p = D_801D0B94[arg0].unk0;
    if (p != NULL) {
        p->unk0 = 0;
    }
}

/* A message step: 0x64 and 0x65 clear objects 0xEE and 0xED (func_801C6068), and on the second of them objects 0xDD
   and 0xDE (func_801C6050) with music 0x77; 0x66 clears object 0x10E and plays sound 0x80. Only while D_8019F528 is 0. */
s32 func_801C6090(s32 arg0) {
    if (D_8019F528 == 0) {
        switch (arg0) {
        case 0x64:
            func_801C6068(0xEE);
            if (++D_801C6204 == 2) {
                func_801C6050(0xDD);
                func_801C6050(0xDE);
                func_800529F0(0, 0, 0x77);
            }
            break;
        case 0x65:
            func_801C6068(0xED);
            if (++D_801C6204 == 2) {
                func_801C6050(0xDD);
                func_801C6050(0xDE);
                func_800529F0(0, 0, 0x77);
            }
            break;
        case 0x66:
            func_801C6068(0x10E);
            func_8004C318(0x80);
            break;
        }
    }
    return 1;
}

void func_801C6150(void) {
    func_8008A80C();
}

void func_801C6170(void) {
    D_801C6208 += 0x64;
}

void func_801C6190(s32 *arg0) {
    *arg0 += D_801C6208;
}
