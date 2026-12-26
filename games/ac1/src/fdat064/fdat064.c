#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat064.h"

void func_801C4DF4(MsnBot *arg0) {
    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        if ((s16)arg0->unk64.unkA == 4) {
            func_80078250(arg0, 9, 1, 0, 0x50, 0xC8, 0x41, NULL);
        } else if ((s16)arg0->unk64.unkA == 0xC) {
            func_80078250(arg0, 4, 6, 0, 0x50, 0xC8, 0x41, NULL);
        }
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C4ED4(Obj801C4EB8 *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C4F4C(Obj801C4F4C *arg0) {
    func_801C4ED4(arg0);
    if (arg0->unkCC.unk0 >= 0x19) {
        arg0->unkCC.unk0 = 0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_801C4FA0(Obj801C4FA0 *arg0) {
    func_801C4ED4((Obj801C4EB8 *)arg0);
    if (arg0->unkCC < -0x18) {
        arg0->unkCC = -0x18;
    }
    arg0->unk12 += arg0->unkCC;
}

INCLUDE_RODATA("asm/USA/fdat064/nonmatchings/fdat064", D_801C4B40);

s32 func_801C4FF4(MsnBot *arg0) {
    switch (arg0->unk64.unk0) {
    case 2:
    case 4:
    case 6:
        func_80076E20(arg0, 7, 1, D_8007618C);
    land:
        arg0->unk64.unkE = 0x100;
        break;
    case 7:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 7, 1, D_8007618C);
        wait:
            return 1;
        }
        return 1;
    case 15:
    case 17:
    case 19:
        func_80076E20(arg0, 0x14, 1, D_8007618C);
        goto land;
    case 20:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0x14, 1, D_8007618C);
            goto wait;
        }
        return 1;
    case 9:
        func_80076E20(arg0, 0xA, 1, D_8007618C);
        goto land;
    case 10:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xA, 1, D_8007618C);
            goto wait;
        }
        return 1;
    case 12:
        func_80076E20(arg0, 0xD, 1, D_8007618C);
        goto land;
    case 13:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xD, 1, D_8007618C);
            goto wait;
        }
        return 1;
    case 21:
        func_8004E98C(&arg0->unk64, 0, 1, 0x100);
        arg0->unk64.unk2 = 4;
        arg0->unkCE = 0;
        arg0->unkCC = 0;
        return 1;
    }
    return 1;
}

void func_801C5144(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    switch (arg0->unk64.unk0) {
    case 2:
    case 4:
    case 6:
    case 9:
    case 12:
    case 15:
    case 17:
    case 19:
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C4DF4);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            goto fire;
        }
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4DF4);
        return;
    }
    if (arg0->unk64.unk0 == arg3 || arg0->unk64.unk0 == arg4) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
        fire:
            func_800766E0(arg0, arg1, 1, 0, 2, &D_801C7030[arg0->unkFC], func_801C4DF4);
            return;
        }
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4DF4);
        return;
    }
    if (func_801C4FF4(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4DF4);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C52B8(MsnBot *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_801C5144(arg0, 2, 1, 3, 5);
        break;
    case 2:
        func_801C5144(arg0, 4, 3, 1, 5);
        break;
    case 3:
        func_801C5144(arg0, 6, 5, 1, 3);
        break;
    case 6:
        func_801C5144(arg0, 0xF, 0xE, 0x10, 0x12);
        break;
    case 7:
        func_801C5144(arg0, 0x11, 0x10, 0xE, 0x12);
        break;
    case 8:
        func_801C5144(arg0, 0x13, 0x12, 0xE, 0x10);
        break;
    case 4:
        func_801C5144(arg0, 9, 8, 0xFF, 0xFF);
        break;
    case 5:
        func_801C5144(arg0, 0xC, 0xB, 0xFF, 0xFF);
        break;
    case 0:
        if (func_801C4FF4(arg0) != 0) {
            func_80076578(arg0, 0, 1, D_80076014);
            arg0->unk64.unkE = 0x100;
        }
        break;
    case 9:
        if (arg0->unk64.unk0 == 0x15) {
            func_80076548(arg0, 2, func_801C4F4C);
            func_8004E98C(&arg0->unk64, 0x15, 0, 0);
            arg0->unkCE = 8;
            arg0->unk64.unk2 = 2;
        } else if (func_801C4FF4(arg0) != 0) {
            func_80076658(arg0, 0x15, 0, 2, 8, 0x20, func_801C4F4C);
        }
        break;
    case 10:
        if (arg0->unk64.unk0 == 0x15) {
            func_80076548(arg0, 3, func_801C4FA0);
            func_8004E98C(&arg0->unk64, 0x15, 0, 0);
            arg0->unkCE = -8;
            arg0->unk64.unk2 = 2;
        } else if (func_801C4FF4(arg0) != 0) {
            func_80076658(arg0, 0x15, 0, 3, -8, -0x20, func_801C4FA0);
        }
        break;
    case 11:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, &arg0->unkCC, -1, D_800764C4);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

s32 func_801C559C(MsnBot *arg0, MsnMuzzle *arg1) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, arg1->unk0, arg1->unk2, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 7000, -0x400, 0x200, -250, 250, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = func_800132CC(arg0->unk64.unk12, hit.unk18.unk0, 0x10);
        arg0->unk64.unk14 = func_800132CC(arg0->unk64.unk14, -hit.unk18.unk2, 0x10);
        return 1;
    }
    arg0->unk64.unk12 = func_800132CC(arg0->unk64.unk12, 0, 0x10);
    arg0->unk64.unk14 = func_800132CC(arg0->unk64.unk14, 0, 0x10);
    return 0;
}

void func_801C56C4(MsnBot *arg0) {
    MsnHit hit;
    MsnVec a;
    MsnFire *f;
    u8 k;
    s32 n;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, &D_801C70D0) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    k = arg0->unkFC;
    if (k == 1 && (rand() < 0x148 || (arg0->unk0->unk24 != 0 && rand() < 0x3D8))
        && func_800745D0(arg0, &a, 0, 10, k, k) != 0
        && func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 10000, -800, 800, -500, 500, &hit) != 0
        && (hit.unk10.unk6 & 2) && func_800781E8(arg0) != 0) {
        func_80077B78(arg0, 0x17, arg0->unk0->unk1E, arg0->unk0->unk21, &D_801C70F4, k, 0, k, 0, 0, arg0->unk48);
    }
    if (arg0->unk3F == 0) {
        f = &D_801C7050[arg0->unkFC];
        if (func_801C559C(arg0, (MsnMuzzle *)f) != 0) {
            if (arg0->unk3E == 0) {
                if (rand() < 0xA3E && (rand() < 0x148 || func_800781E8(arg0) != 0)) {
                    arg0->unk3E = 6;
                }
            } else {
                if (arg0->unk3E & 1) {
                    n = 0x10;
                    if (arg0->unkFC != 2) {
                        n = 0x20;
                    }
                    func_80077B78(arg0, n | 7, arg0->unk0->unk1C, arg0->unk0->unk20, f, 1,
                                  arg0->unk108, arg0->unk108 + 1);
                    arg0->unk148 = 0xF;
                    arg0->unk14A = 0xB4;
                    arg0->unk14B = 0xA0;
                    arg0->unk14C = 0x8C;
                    arg0->unk15C = 0x10;
                    arg0->unk108 ^= 2;
                }
                if (arg0->unk3E-- == 0) {
                    arg0->unk3F = 10;
                }
            }
        }
    } else {
        arg0->unk3F--;
    }
}

void func_801C5994(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(100) - 50;
    vec.unk4 = func_80014D78(100) - 50;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

s32 func_801C59F8(MsnBot *arg0, s32 arg1, ...) {
    s32 d;
    s32 m;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        switch (arg0->unk41) {
        case 1:
            m = 6;
            break;
        case 2:
            m = 8;
            break;
        case 3:
            m = 7;
            break;
        case 4:
            m = 5;
            break;
        case 5:
            m = 4;
            break;
        case 6:
            m = 1;
            break;
        case 7:
            m = 3;
            break;
        case 8:
            m = 2;
            break;
        default:
            return 0;
        }
        arg0->unk41 = m;
        break;
    case 1 ... 2:
        if (rand() < 0x2A3E) {
            if (rand() < 0x4000) {
                func_801C5994(arg0, 1);
            } else {
                func_801C5994(arg0, 6);
            }
        }
        break;
    default:
        if (arg0->unk42 == 1) {
            if (d >= 0x9C5) {
                func_801C5994(arg0, 1);
            } else if (d < 1000) {
                func_801C5994(arg0, 6);
            } else {
                switch (func_80014D78(0x50)) {
                case 0 ... 5:
                    func_801C5994(arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C5994(arg0, 2);
                    break;
                case 8 ... 9:
                    func_801C5994(arg0, 3);
                    break;
                case 10 ... 11:
                    func_801C5994(arg0, 4);
                    break;
                case 12 ... 13:
                    func_801C5994(arg0, 5);
                    break;
                case 14 ... 15:
                    func_801C5994(arg0, 6);
                    break;
                case 16 ... 17:
                    func_801C5994(arg0, 7);
                    break;
                case 18 ... 19:
                    func_801C5994(arg0, 8);
                    break;
                case 28 ... 31:
                    func_801C5994(arg0, 9);
                    break;
                case 32 ... 35:
                    func_801C5994(arg0, 10);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C5C18(MsnBot *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;
    s32 k;

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        switch (((func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &v) - 0x200) & 0xFFF) >> 10) {
        case 0:
            k = 0x16;
            break;
        case 1:
            k = 0x18;
            break;
        case 2:
            k = 0x17;
            break;
        case 3:
            k = 0x19;
            break;
        }
        arg0->unk3C = 0xB;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        v.unk0 <<= 6;
        v.unk2 <<= 6;
        v.unk4 <<= 6;
        func_8007790C(arg0, k, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

void func_801C5DA8(arg0) /* K&R: upstream calls it with no argument */
    MsnBot *arg0;
{
    arg0->unk50 = func_801C52B8;
    arg0->unk54 = func_801C59F8;
    arg0->unk58 = func_801C56C4;
    arg0->unk5C = func_801C5C18;
    arg0->unk64.unk0 = 0;
    arg0->unk108 = 0;
    arg0->unk42 = 1;
    arg0->unk164 *= 4;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    *(MsnVec *)&arg0->unk64.unk12 = *(MsnVec *)&D_80039C78;
}

void func_801C5E7C(Obj801C4FA0 *arg0) {
    arg0->unk36 = 2;
    func_801C5DA8();
}

void func_801C5EA0(Obj801C4FA0 *arg0) {
    arg0->unk36 = 1;
    func_801C5DA8();
}

void func_801C5EC4(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C5F14(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C5EC4(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C6030(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C6080(MsnArea *arg0, s32 arg1) {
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
            D_801C7118 = v;
            func_8001380C(D_801C7114, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C6030)(t) != 0) {
                func_801C5EC4(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C6030)(t) == 0) {
            func_801C5EC4(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C6340(MsnArea *arg0) {
    switch (func_801C6080(arg0, arg0->unk38->unk7)) {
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

void func_801C6414(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C6340;
    t->unk4 = func_801C5F14;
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

s32 func_801C6520(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C711C.unk11 = D_801C7120.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C711C.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C711C);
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

void func_801C6778(Obj801C4FA0 *arg0) {
    Sub801C6778 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C6520;
}

void func_801C67B4(Obj801C52C0 *arg0) {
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

void func_801C6874(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C67B4;
}

void func_801C68C8(MsnObj *arg0) {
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

void func_801C69F0(Obj801C4FA0 *arg0) {
    Sub801C6778 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C68C8;
}

void func_801C6A2C(MsnEmitter *arg0) {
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
                func_80086598(0, &fx, D_801C7124, D_801C7128, arg0, (MsnVec *)&arg0->unk8, &v, 0x37, 30000);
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
                    func_800898A4(&fx, D_801C712C, D_801C7130, arg0, &v, (MsnVec *)&arg0->unk8, 6);
                }
                break;
            case 4:
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                func_80086598(0, &fx, D_801C7134, D_801C7138, arg0, (MsnVec *)&arg0->unk8, &v, 0x3B, 30000);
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

void func_801C6F04(Obj801C6F04 *arg0) {
    Sub801C6F04 *task;

    task = func_80073674(4);
    arg0->unk14 = task;
    task->unk0 = func_801C6A2C;
    if (arg0->unk28 == 0xFF) {
        arg0->unk14->unk8 = -1;
        return;
    }
    arg0->unk14->unk8 = func_80014D78(arg0->unk28);
}

void func_801C6F70(void) {
}

void func_801C6F78(void) {
    Elem8019FB68 *p;
    s32 i;

    func_8008A80C();
    if (D_801C713E == 0 && (D_801C713C++ & 0xF) == 0) {
        i = 0xFC;
        p = D_8019FB68;
        do {
            if (p->unkA != -1 && p->unk0 != 3) {
                return;
            }
            i--;
            p++;
        } while (i != 0);
        func_800529F0(0, 0, 0x68);
        func_8004C318(0x80);
        D_801C713E = 1;
    }
}
