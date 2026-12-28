#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat028.h"

void func_801C4CC0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)()) {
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

void func_801C4EFC(MsnActor *arg0) {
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

void func_801C5180(MsnActor *arg0, s32 arg1) {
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
    func_80078598((Obj801C53A0 *)arg0);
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
        func_801C4CC0(arg0, k, 1, 0x200, &arg0->unkCC, func_801C4EFC);
        break;
    case 0x81:
        func_801C4CC0(arg0, arg0->unk64.unk0, 0, 0x200, &arg0->unkCC, func_801C4EFC);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = s;
    }
}

s32 func_801C5334(Obj801C53A0 *arg0) {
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

void func_801C54B8(Obj801C53A0 *arg0) {
    Sub801C73EC *sub;

    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C73E4) != 0) {
            func_80078E1C(arg0);
        }
        if (D_801A5DC4 & 3) {
            func_80086F20(0, &arg0->unk8, 0x29, 0x50, (rand() & 3) + 6, D_80039C78, D_8019F52E, D_801C7408, D_801C740C)->unk12 = 0x14;
        }
    } else if (func_801C5334(arg0) != 0) {
        if ((*(s32 *)&arg0->unk3C & 0xFFFF00) == 0xC000) {
            if (rand() < 0xA3E) {
                arg0->unk3E = 5;
            }
        } else if (arg0->unk3F == 0) {
            sub = arg0->unk0;
            func_80077B78(arg0, 0x17, sub->unk1C, sub->unk20, D_801C7410, 1, 0, 1);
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

void func_801C5660(Obj801C52C0_fdat000 *arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = arg2 - func_80014D78(1000);
    func_800759A4(arg0, arg1, (u8 *)&vec);
}

void func_801C56DC(uptr arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = arg2 - func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C5750(uptr arg0, s32 arg1, s32 arg2) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = arg2 - func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

INCLUDE_RODATA("asm/USA/fdat028/nonmatchings/fdat028", D_801C4B40);

s32 func_801C57C4(MsnActor *arg0, s32 arg1, ...) {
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
            func_80078598((Obj801C53A0 *)arg0);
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
        func_801C5660((Obj801C52C0_fdat000 *)arg0, 0, h);
        return 0;
    case 8 ... 9:
        func_801C56DC((uptr)arg0, 0, h);
        return 0;
    case 10 ... 11:
        func_801C5750((uptr)arg0, 0, h);
        break;
    }
    return 0;
}

void func_801C59BC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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
        func_801C4CC0(arg0, k, 0, 0x200, &arg0->unkCC, func_801C4EFC);
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0xFA, -1);
        arg0->unkD2 = -1;
    } else {
        arg0->unkD2 = func_80075750(arg0, arg4);
    }
}

void func_801C5B34(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C5180;
    arg0->unk54 = func_801C57C4;
    arg0->unk58 = func_801C54B8;
    arg0->unk5C = func_801C59BC;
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

void func_801C5C08(Obj801C53A0 *arg0) {
    if (D_801D0B94[arg0->unkFC].unk0 == 0) {
        func_80078E1C(arg0);
    }
}

void func_801C5C4C(Obj801C5C4C *arg0) {
    if (arg0->unkFE != 0) {
        arg0->unk36 = 1;
    } else {
        arg0->unk36 = 2;
    }
    arg0->unk32 = 5;
    arg0->unk58 = func_801C5C08;
}

/* A bot's aim: a cast at the link from its own position (func_80073C2C, range 15000) that hits leads the hit point by
   its motion since the last hit (kept at 0x108, func_80015258) and aims at it; returns 1. Otherwise clears the aim. */
s32 func_801C5C7C(Obj801C53A0 *arg0) {
    MsnHit hit;
    MsnVec d;
    MsnVec o1;
    MsnVec o2;
    MsnActor *p = (MsnActor *)arg0;

    if (func_80073C2C(p->unk48, &p->unk8, p->unk10.unk2, 0, 0, p->unk36, 15000, -800, 200, -0x800, 0x800, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        d.unk0 = hit.unk10.unk0 - ((MsnVec *)&p->unk108)->unk0;
        d.unk2 = hit.unk10.unk2 - ((MsnVec *)&p->unk108)->unk2;
        d.unk4 = hit.unk10.unk4 - ((MsnVec *)&p->unk108)->unk4;
        *(MsnVec *)&p->unk108 = hit.unk10;
        func_80015258(&p->unk8, &p->unk10, 700, &hit.unk10, &d, &o1, &o2, 3);
        p->unk64.unk12 = o2.unk0;
        p->unk64.unk14 = o2.unk2 + p->unk10.unk2;
        p->unk64.unk16 = 0;
        return 1;
    }
    p->unk64.unk16 = 0;
    p->unk64.unk14 = 0;
    p->unk64.unk12 = 0;
    return 0;
}

void func_801C5DCC(Obj801C53A0 *arg0) {
    s16 angle;
    u16 saved;
    Sub801C73EC *sub;

    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7430) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (func_801C5C7C(arg0) != 0) {
        angle = func_800132CC(arg0->unk10.unk2, arg0->unk64.unk14, 0x40);
        arg0->unk10.unk2 = angle;
        if (arg0->unk3F == 0 && arg0->unk64.unk18 == 0) {
            if (arg0->unk3E == 0) {
                if (func_800148E4(angle, arg0->unk64.unk14, 0x20) != 0 && rand() < 0x199A) {
                    arg0->unk3E = 0xC;
                }
            } else {
                if (arg0->unk3E & 1) {
                    saved = arg0->unk64.unk14;
                    sub = arg0->unk0;
                    arg0->unk64.unk14 = 0;
                    func_80077B78(arg0, 0x17, sub->unk1C, sub->unk20, D_801C7454, 1, 0, 1);
                    arg0->unk64.unk14 = saved;
                }
                if (--arg0->unk3E == 0) {
                    arg0->unk3F = 0x2C;
                }
            }
        }
    }
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

s32 func_801C5F3C(Obj801C53A0 *arg0, s32 arg1, ...) {
    func_80073714(arg0, 0x7FFFFFFF);
    return 0;
}

void func_801C5F6C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x3C, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5FC0(Obj801C53A0 *arg0) {
    arg0->unk36 = 1;
    arg0->unk54 = func_801C5F3C;
    arg0->unk58 = func_801C5DCC;
    arg0->unk50 = NULL;
    arg0->unk5C = func_801C5F6C;
    arg0->unk64.unk18 = 0;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

s32 func_801C603C(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C7474.unk11 = D_801C7478.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C7474.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C7474);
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

void func_801C6294(Obj801C60B4 *arg0) {
    Sub801C60B4 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C603C;
}

void func_801C62D0(MsnObj *arg0) {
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

void func_801C63F8(Obj801C60B4 *arg0) {
    Sub801C60B4 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C62D0;
}

void func_801C6434(Obj801C60B4 *arg0) {
    Sub801C60B4 *task;
    Sub801C6434 *info;

    if (arg0->unk38->unk0 == 1) {
        task = arg0->unk2C;
        if (task->unk10 == 0) {
            if (func_8006D45C(arg0) != 0) {
                func_8006D39C(arg0);
                info = arg0->unk38;
                func_8008A0B0(info->unk4, info->unk5, info->unk6, info->unk8, info->unk9);
            }
        } else {
            task->unk10--;
        }
    }
}

s32 func_801C64D0(Obj801C730C *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8200) {
        arg0->unk38->unk0 = 1;
    }
    return 0;
}

void func_801C64F4(Obj801C60B4 *arg0) {
    s32 unused[36];
    Sub801C60B4 *task;

    task = func_80072120(4);
    arg0->unk2C = task;
    task->unk10 = arg0->unk38->unk2 * 22;
    arg0->unk2C->unk0 = func_801C6434;
    arg0->unk2C->unk4 = func_801C64D0;
}

void func_801C6568(MsnEmitter *arg0) {
    MsnFxArg fx;
    MsnVec v;
    MsnVec p;
    MsnEmitTask *t;
    s32 n;
    s32 c;

    t = arg0->unk14;
    c = t->unk8;
    if (c != -1) {
        if (c == 0) {
            fx.unk0 = 7;
            fx.unk2 = arg0->unk2A;
            fx.unk4 = arg0->unk29;
            t->unk8 = arg0->unk28;
            func_80014774((MsnVec *)&arg0->unk8, &v);
            switch (arg0->unk22) {
            case 0:
                arg0->unk24 = 0x240;
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                func_80086598(0, &fx, D_801C747C, D_801C7480, arg0, (MsnVec *)&arg0->unk8, &v, 0x37, 30000);
                func_800889B4(0, arg0, &v, &fx, 30000, 9);
                break;
            case 1:
            case 3:
                if (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
                    v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                    v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                    v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                    func_80089628(arg0, &v, 0xC, arg0->unk22);
                }
                break;
            case 2:
                if (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
                    v.unk0 = (0x80 * v.unk0) >> 12;
                    v.unk2 = (0x80 * v.unk2) >> 12;
                    v.unk4 = (0x80 * v.unk4) >> 12;
                    func_800898A4(&fx, D_801C7484, D_801C7488, arg0, &v, (MsnVec *)&arg0->unk8, 6);
                }
                break;
            case 4:
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                func_80086598(0, &fx, D_801C748C, D_801C7490, arg0, (MsnVec *)&arg0->unk8, &v, 0x3B, 30000);
                break;
            case 5:
                if (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
                    v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                    v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                    v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                    func_80089A80(arg0, &v);
                }
                break;
            case 6:
                n = arg0->unk26;
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                while (--n != -1) {
                    p.unk0 = (s16)(arg0->unk0 - 7000) + ((rand() * 14000) >> 15);
                    p.unk2 = (s16)(arg0->unk2 - 2000) + ((rand() * 2800) >> 15);
                    p.unk4 = arg0->unk4;
                    func_80089C30(&p, &v, 0x60);
                }
                break;
            }
        } else {
            t->unk8 = c - 1;
        }
    }
}

void func_801C6A40(Obj801C6A40 *arg0) {
    Sub801C6A40 *task;

    task = func_80073674(4);
    arg0->unk14 = task;
    task->unk0 = func_801C6568;
    if (arg0->unk28 == 0xFF) {
        arg0->unk14->unk8 = -1;
        return;
    }
    arg0->unk14->unk8 = func_80014D78(arg0->unk28);
}

void func_801C6AAC(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6B8C(Obj801C6A40 *arg0) {
    Sub801C6A40 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6AAC;
}

void func_801C6BC8(MsnNode *arg0) {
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

void func_801C6EE4(Obj801C6A40 *arg0) {
    Sub801C6A40 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6BC8;
}

void func_801C6F20(void) {
}

void func_801C6F28(Obj801C6F28 *arg0) {
    arg0->unkBE += arg0->unk1E;
    arg0->unkB8 += arg0->unk28;
    arg0->unkB9 += arg0->unk29;
    arg0->unkBA += arg0->unk2A;
    arg0->unk0 += (s16)arg0->unk18 >> 4;
    arg0->unk2 += (s16)arg0->unk1A >> 4;
    arg0->unk4 += (s16)arg0->unk1C >> 4;
    arg0->unk18 += arg0->unk20;
    arg0->unk1A += arg0->unk22;
    arg0->unk1C += arg0->unk24;
}

/* A watch (D_801C7494 ...): while its unk6 is set, every frame a spark (life 50) within 128 of its point, stepped by func_801C6F28. */
void func_801C6FE4(Sub801C6C1C *arg0) {
    Sub801C6C1C v;
    MsnEffect *e;

    if (arg0->unk6 != 0) {
        v.unk0 = arg0->unk0 + (rand() & 0xFF) - 0x80;
        v.unk2 = arg0->unk2 + (rand() & 0xFF) - 0x80;
        v.unk4 = arg0->unk4 + (rand() & 0xFF) - 0x80;
        e = (MsnEffect *)func_80086F20(0, &v, 0x29, 0x64, (rand() & 0x1F) + 0x14, D_801C74C0, D_801C74C8, D_801C74D0, D_801C74D4);
        e->unk12 = 0x32;
        e->unk14 = func_801C6F28;
    }
}

/* A watch (D_801C7494 ...): while its unk6 is set, every frame a smaller spark (life 20) within 128 of its point, stepped by func_801C6F28. */
void func_801C70CC(Sub801C6C1C *arg0) {
    Sub801C6C1C v;
    MsnEffect *e;

    if (arg0->unk6 != 0) {
        v.unk0 = arg0->unk0 + (rand() & 0xFF) - 0x80;
        v.unk2 = arg0->unk2 + (rand() & 0xFF) - 0x80;
        v.unk4 = arg0->unk4 + (rand() & 0xFF) - 0x80;
        e = (MsnEffect *)func_80086F20(0, &v, 0x29, 0x50, (rand() & 7) + 10, D_801C74DC, D_801C74E4, D_801C74EC, D_801C74F0);
        e->unk12 = 0x14;
        e->unk14 = func_801C6F28;
    }
}

/* A mission's frame step: func_8008A80C, then its five watches (func_801C6FE4, func_801C70CC), and the camera flag
   while flag 1 holds. */
void func_801C71B4(void) {
    func_8008A80C();
    func_801C6FE4(D_801C7494);
    func_801C70CC(D_801C749C);
    func_801C70CC(D_801C74A4);
    func_801C70CC(D_801C74AC);
    func_801C70CC(D_801C74B4);
    if (D_8019F524 & 1) {
        D_801987D8[0] |= 1;
    }
}

void func_801C7254(Sub801C6C1C *arg0, s32 arg1) {
    Elem801C7254 *e;
    s32 z;

    e = &D_801D0B68[arg1];
    arg0->unk0 = (e->unk18 + e->unk20) >> 1;
    arg0->unk2 = (e->unk1A + e->unk22) >> 1;
    z = e->unk1C + e->unk24;
    arg0->unk6 = 1;
    arg0->unk4 = z >> 1;
}

/* A message step while D_8019F528 is 0: 0 lights watch D_801C7494 at area 0x1F with music 0x2D; 1-4 light the four
   other watches (areas 0x25-0x28), counting them in D_801C74BC: music 0x4B at the first, 0x4C at the third, and 0x94
   with sound 0x100 at the fourth. */
s32 func_801C72B4(s32 arg0) {
    u8 *p;
    s32 k;
    s32 n;

    if (D_8019F528 != 0) {
        return 0;
    }
    switch (arg0) {
    case 0:
        func_801C7254((Sub801C6C1C *)D_801C7494, 0x1F);
        func_800529F0(0, 0, 0x2D);
        return 1;
    case 1:
        p = D_801C749C;
        k = 0x25;
    light:
        func_801C7254((Sub801C6C1C *)p, k);
        n = ++D_801C74BC;
        if (n == 1) {
            func_800529F0(0, 0, 0x4B);
        } else if (n == 3) {
            func_800529F0(0, 0, 0x4C);
        } else if (n == 4) {
            func_800529F0(0, 0, 0x94);
            func_8004C318(0x100);
        }
        return 1;
    case 2:
        p = D_801C74A4;
        k = 0x26;
        goto light;
    case 3:
        p = D_801C74AC;
        k = 0x27;
        goto light;
    case 4:
        p = D_801C74B4;
        k = 0x28;
        goto light;
    }
    return 0;
}
