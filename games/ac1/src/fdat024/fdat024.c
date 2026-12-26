#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat024.h"

INCLUDE_RODATA("asm/USA/fdat024/nonmatchings/fdat024", D_801C4B40);

void func_801C4D04(MsnActor *arg0, s32 arg1) {
    s32 m;
    s32 k;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_800767D8(arg0, 1, 1, 0, 1, D_801C7020, D_800760DC);
        break;
    case 2:
        func_800767D8(arg0, 2, 1, 0, 1, D_801C7020, D_800760DC);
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

s32 func_801C4EF4(MsnActor *arg0) {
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

void func_801C4FDC(Obj801C53A0 *arg0) {
    Sub801C73EC *sub;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7024) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk3F != 0 && arg0->unk3E == 0) {
        arg0->unk3F--;
    } else if (rand() < 0x290 && (rand() < 0xCCD || func_801C4EF4(arg0) != 0)) {
        sub = arg0->unk0;
        func_80077B78(arg0, 0x27, sub->unk1C, sub->unk20, D_801C7048, 1, 0);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xC8;
        arg0->unk14B = 0x3C;
        arg0->unk15C = 0x100;
        arg0->unk14C = 0;
        arg0->unk3F = 5;
    }
}

void func_801C50EC(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

/* An actor's message handler (unk54). 0x8100: nothing; 5: swaps its state between 1 and 2; 1, 2: one time in three a
   random move from a roll of 16; others, unless busy (unk42 not 1): far from its link (over 1000) it moves in (1),
   near (under 500) it backs off (2), else a random move from a roll of 8 (states 3, 4) or 64 (func_801C50EC moves,
   func_80075A18 / func_80075A54 dodges). Always 0. */
s32 func_801C5150(MsnActor *arg0, s32 arg1, ...) {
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
                func_801C50EC((uptr)arg0, 1);
            } else if (d < 500) {
                func_801C50EC((uptr)arg0, 2);
            } else {
                if (arg0->unk41 >= 3 && arg0->unk41 < 5) {
                    r = rand() & 7;
                } else {
                    r = rand() & 0x3F;
                }
            pick:
                switch (r) {
                case 0 ... 5:
                    func_801C50EC((uptr)arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C50EC((uptr)arg0, 2);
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
                    func_801C50EC((uptr)arg0, 3);
                    break;
                case 20 ... 23:
                    func_801C50EC((uptr)arg0, 4);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C534C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C53A0(Obj801C53A0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4D04;
    arg0->unk54 = func_801C5150;
    arg0->unk58 = func_801C4FDC;
    arg0->unk5C = func_801C534C;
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

s32 func_801C5448(MsnActor *arg0) {
    MsnHit hit;

    if (func_80073C2C(arg0->unk48, &arg0->unk8, arg0->unk10.unk2, 0, 0, arg0->unk36, arg0->unkFC, 0, 0x400, -0x800, 0x800,
                      &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = hit.unk18.unk2 + arg0->unk10.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    *(MsnVec *)&arg0->unk64.unk12 = *(MsnVec *)&D_80039C78;
    return 0;
}

/* A turret's attack step (unk58): dying, its death burst (func_800754D0, D_801C7068); otherwise, with its motion free
   and its aim on the link (func_801C5448), it turns toward the aim (func_800132CC) and once facing it (func_800148E4)
   fires a shot of its range unkFC from its definition's muzzle with the aim cleared, flashes and pauses 60 frames. */
void func_801C5524(MsnActor *arg0) {
    MsnBotDef *def;
    u16 aim;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7068) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C5448(arg0) != 0) {
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, arg0->unk64.unk14, 0x18);
        arg0->unk64.unk18 = 0;
        if (func_800148E4(arg0->unk10.unk2, arg0->unk64.unk14, 0x20) != 0 && arg0->unk3F == 0) {
            D_801C708C_f.unk6 = arg0->unkFC;
            aim = arg0->unk64.unk14;
            def = arg0->unk0;
            arg0->unk64.unk14 = 0;
            func_80077B78(arg0, 0x17, def->unk1C, def->unk20, &D_801C708C_f, 1, 0, 1);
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

s32 func_801C5688(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

void func_801C56D8(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x14, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C572C(Obj801C572C *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C5688;
    arg0->unk58 = func_801C5524;
    arg0->unk5C = func_801C56D8;
    arg0->unk50 = NULL;
    arg0->unk2C = 0x7FFF;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

void func_801C57AC(Elem801C5F00 *arg0, s32 arg1) {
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

s32 func_801C57FC(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C57AC(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C5918(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C5968(MsnArea *arg0, s32 arg1) {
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
            D_801C70B0 = v;
            func_8001380C(D_801C70AC, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C5918)(t) != 0) {
                func_801C57AC(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C5918)(t) == 0) {
            func_801C57AC(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C5C28(MsnArea *arg0) {
    switch (func_801C5968(arg0, arg0->unk38->unk7)) {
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

void func_801C5CFC(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C5C28;
    t->unk4 = func_801C57FC;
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

s32 func_801C5E08(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C70B4.unk11 = D_801C70B8.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C70B4.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C70B4);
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

void func_801C6060(Obj801C53A0 *arg0) {
    Sub801C6060 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C5E08;
}

void func_801C609C(Obj801C52C0 *arg0) {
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

void func_801C615C(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C609C;
}

s32 func_801C61B0(Obj801C5B1C *arg0, s32 arg1, Elem801C5C6C * __ptr32 *arg2, ...) {
    Sub801C5C6C *data;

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

void func_801C6248(Obj801C53A0 *arg0) {
    u8 unused[0x90];
    Sub801C6060 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C61B0;
}

void func_801C6284(Obj801C5F00 *arg0) {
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

void func_801C62E8(Obj801C5F00 *arg0) {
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

void func_801C6360(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    arg0->unk14 = task = func_80073674(0);
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C6284;
        return;
    case 1:
        task->unk0 = func_801C62E8;
        return;
    }
}

void func_801C63CC(Obj801C63CC *arg0) {
    arg0->unkBE = arg0->unk26 >> 4;
    arg0->unk26 += arg0->unk1E;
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

/* A hazard zone's task step: every unk28 frames, with the player inside its box, it hurts the player (func_800835E8,
   kind 7, unk2A) and throws sparks at a random point of it (unk29 0) or debris off its model (1). The player's position
   is read as gMsnActors[0]'s fields (one base register); its size, model and area as upstream's scalars. */
void func_801C6498(MsnHazard *arg0) {
    MsnBox b;
    MsnHitArg h;
    MsnVec v;
    s32 spec[1];
    MsnHazardTask *t;
    MsnEffect *e;

    t = arg0->unk14;
    if (t->unk8 == 0) {
    t->unk8 = arg0->unk28;
    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (gMsnActors[0].unk8.unk0 >= b.unk0.unk0 && b.unk8.unk0 >= gMsnActors[0].unk8.unk0 && gMsnActors[0].unk8.unk2 >= b.unk0.unk2 && b.unk8.unk2 >= gMsnActors[0].unk8.unk2
        && gMsnActors[0].unk8.unk4 >= b.unk0.unk4 && b.unk8.unk4 >= gMsnActors[0].unk8.unk4) {
        h.unk0 = 7;
        h.unk2 = arg0->unk2A;
        h.unk4 = 0;
        func_800835E8(NULL, &gMsnActors[0], &h, &D_80039C78, &D_80039C78);
        switch (arg0->unk29) {
        case 0:
            spec[0] = 0x01901D88;
            v.unk0 = gMsnActors[0].unk8.unk0 + func_80014DAC(D_801A26E0);
            v.unk4 = gMsnActors[0].unk8.unk4 + func_80014DAC(D_801A26E0);
            v.unk2 = gMsnActors[0].unk8.unk2 - func_80014D78(D_801A26E2);
            func_80086854(0, &v, spec);
            break;
        case 1: {
            MsnPoint pts[2];

            if (func_800564AC(D_801A2718, D_801A26C6 + 0x80, &gMsnActors[0].unk8, &gMsnActors[0].unk10, 1, pts)
                != 0) {
                e = (MsnEffect *)func_80086F20(0, (void *)&pts[0].unk4, 0x126, 5, 6, D_801C70BC, D_801C70C4,
                                               D_801C70CC, D_801C70D0);
                e->unk12 = 0x28;
                e->unkC0 = 0x50;
                e->unk14 = func_801C63CC;
                e->unk26 = e->unkBE * 16;
            }
            break;
        }
        }
    }
    } else {
        t->unk8--;
    }
}

void func_801C674C(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(4);
    arg0->unk14 = task;
    task->unk0 = func_801C6498;
    arg0->unk14->unk8 = func_80014D78(arg0->unk28);
}

void func_801C67A0(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6880(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C67A0;
}

void func_801C68BC(MsnNode *arg0) {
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

void func_801C6BD8(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C68BC;
}

void func_801C6C14(void) {
}

void func_801C6C1C(Obj801C53A0 *arg0) {
    if (!(arg0->unk30 & 0x1000)) {
        func_8004CE44(0x4E, &arg0->unk10, 0x64, 0);
    }
}

/* A drifting effect's step: moves by its velocity, which gains its acceleration; counts its frames. */
void func_801C6C5C(MsnMote *arg0) {
    arg0->unk0.unk0 += arg0->unk18.unk0;
    arg0->unk0.unk2 += arg0->unk18.unk2;
    arg0->unk0.unk4 += arg0->unk18.unk4;
    arg0->unkBC++;
    arg0->unk18.unk0 += arg0->unk20.unk0;
    arg0->unk18.unk2 += arg0->unk20.unk2;
    arg0->unk18.unk4 += arg0->unk20.unk4;
}

void func_801C6CCC(s32 arg0) {
    Elem801C5F64 *elem;
    Sub801C6C1C vec;
    Task801C6CCC *task;

    elem = &D_80198B08[arg0];
    vec.unk0 = elem->unk0 + func_80014D78(1000) - 500;
    vec.unk2 = elem->unk2;
    vec.unk4 = elem->unk4;
    task = func_80086F20(0, &vec, 8, 0x15E, 0, D_801C70D4, D_801C70DC, D_801C70E4, D_801C70E8);
    task->unk14 = func_801C6C5C;
    task->unk12 = 0xB;
}

void func_801C6D94(void) {
    s32 n;

    n = 0x8C - D_801D0B52;
    if (n == 0xA || n == 0x50) {
        func_8004CFC8(7, 0x7F);
    }
    if ((u32)(n - 0xA) < 0x1F) {
        func_801C6CCC(0x11);
    }
    if ((u32)(n - 0x50) < 0x1F) {
        func_801C6CCC(0x10);
    }
}

void func_801C6E14(void) {
    func_8008A80C();
    if ((D_801A5DC4 & 0x1F) == 0xF) {
        func_801C6C1C((Obj801C53A0 *)&D_801D3368[0]);
        func_801C6C1C((Obj801C53A0 *)&D_801D3368[3]);
        func_801C6C1C((Obj801C53A0 *)&D_801D3368[4]);
        func_801C6C1C((Obj801C53A0 *)&D_801D3368[1]);
        func_801C6C1C((Obj801C53A0 *)&D_801D3368[2]);
    }
}

/* A message step while D_8019F528 is 0: 0-4 open one of five areas (D_801D3368 0, 3, 4, 1, 2: clears its flag
   0x1000) with music 0x85 for the first, 0x8C for the fifth and 0x93 otherwise, and sound 0x4D at it, counting them in
   D_801C70EC; 10 starts task 0x100 (func_801C6D94) once all five are open. */
s32 func_801C6E80(s32 arg0) {
    Obj801C53A0 *a;

    if (D_8019F528 != 0) {
        return 0;
    }
    switch (arg0) {
    case 0:
        a = (Obj801C53A0 *)&D_801D3368[0];
    open:
        a->unk30 &= ~0x1000;
        if (D_801C70EC == 0) {
            func_800529F0(0, 0, 0x85);
        } else if (D_801C70EC == 4) {
            func_800529F0(0, 0, 0x8C);
        } else {
            func_800529F0(0, 0, 0x93);
        }
        func_8004CE44(0x4D, &a->unk10, 100, 0);
        D_801C70EC++;
        return 1;
    case 1:
        a = (Obj801C53A0 *)&D_801D3368[3];
        goto open;
    case 2:
        a = (Obj801C53A0 *)&D_801D3368[4];
        goto open;
    case 3:
        a = (Obj801C53A0 *)&D_801D3368[1];
        goto open;
    case 4:
        a = (Obj801C53A0 *)&D_801D3368[2];
        goto open;
    case 10:
        if (D_801C70EC < 5) {
            return 0;
        }
        func_8008C2FC(0x100, func_801C6D94);
        return 1;
    }
    return 0;
}

void func_801C6FD4(Obj801C53A0 *arg0) {
    if (arg0->unk160 == 0) {
        D_801C70F0 += 0x1F4;
    }
}

void func_801C7004(s32 *arg0) {
    *arg0 += D_801C70F0;
}
