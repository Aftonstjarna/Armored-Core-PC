#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat074.h"

INCLUDE_RODATA("asm/USA/fdat074/nonmatchings/fdat074", D_801C4B40);

/* FDAT_012's func_801C5600 (splat's func_801C4D48 starts on the 6-byte constant of func_801C6FA0 before it). */
void func_801C4D50(MsnActor *arg0) {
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

/* FDAT_012's func_801C59E8 with its motions ending in func_801C4D50. */
void func_801C5138(MsnActor *arg0, s32 arg1) {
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
            func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C4D50);
        } else {
            *(s16 *)&arg0->unkCE = -0x40;
            arg0->unkD2 = 0;
            arg0->unkD0 = 0;
            arg0->unkCC = 0;
            func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C4D50);
        }
        break;
    case 2:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C4D50);
        break;
    case 3:
    case 10:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C4D50);
        break;
    case 4:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C4D50);
        break;
    case 5:
    case 8:
        func_800775B8(arg0, 5, 1, 0x200, &arg0->unkCC, func_801C4D50);
        break;
    case 6:
    case 9:
        func_800775B8(arg0, 6, 1, 0x200, &arg0->unkCC, func_801C4D50);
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
        func_800775B8(arg0, arg0->unk64.unk0, 0, 0x200, &arg0->unkCC, func_801C4D50);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

s32 func_801C5390(MsnActor *arg0) {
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

void func_801C5498(MsnActor *arg0) {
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
    LoadAverageCol(D_801C727C, D_801C7280, t, 0x1000 - t, col);
    h = (s16)arg0->unk2C - arg0->unk8.unk2;
    if (h <= 0x1000) {
        v.unk0 = arg0->unk8.unk0;
        v.unk4 = arg0->unk8.unk4;
        v.unk2 = arg0->unk2C;
        func_80056B54(arg0, &v, 0, arg0->unk10.unk6, 0xFFFF, col, ((s32)h >> 2) + 0x400);
    }
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7284) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk42 == 1) {
        if (func_801C5390(arg0) != 0) {
            if ((*(s32 *)&arg0->unk3C & 0xFFFF00) == 0xC000) {
                if (func_80073714(arg0, 0x7FFFFFFF) < 1500 && rand() < 0xCCD) {
                    arg0->unk3E = 5;
                }
            } else if (arg0->unk3F == 0) {
                def = arg0->unk0;
                func_80077B78(arg0, 0x17, def->unk1C, def->unk20, D_801C72A8, 1, 0, 1);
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

void func_801C56A4(MsnActor *arg0, s32 arg1) {
    MsnVec v;

    v.unk4 = 0;
    v.unk0 = 0;
    v.unk2 = arg0->unk2C - func_80014D78(300) - 500;
    func_80075A90(arg0, arg1, &v);
}

s32 func_801C5704(MsnActor *arg0, s32 arg1, ...) {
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
            func_801C56A4(arg0, 1);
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
                func_801C56A4(arg0, 3);
                break;
            case 6 ... 7:
                func_801C56A4(arg0, 2);
                break;
            case 8 ... 9:
                func_801C56A4(arg0, 5);
                break;
            case 10 ... 11:
                func_801C56A4(arg0, 6);
                break;
            case 32:
                func_801C56A4(arg0, 8);
                break;
            case 33:
                func_801C56A4(arg0, 9);
                break;
            case 34:
                func_801C56A4(arg0, 10);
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

/* FDAT_012's func_801C621C with the stagger ending in func_801C4D50. */
void func_801C596C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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
        func_800775B8(arg0, m, 0, 0x200, &arg0->unkCC, func_801C4D50);
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 100, 0x100);
        arg0->unkD2 = -1;
    } else {
        arg0->unkD2 = func_80075750(arg0, arg4);
    }
}

void func_801C5AF0(Obj801C5AF0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C5138;
    arg0->unk54 = func_801C5704;
    arg0->unk58 = func_801C5498;
    arg0->unk5C = func_801C596C;
    arg0->unk7C = 0;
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

void func_801C5BA4(MsnBot *arg0) {
    MsnVec v;
    s32 s;

    func_800784F8(arg0, 0x190, 0x12C, 0x1F4);
    if (arg0->unk3C == 0x81) {
        if (arg0->unkD2 != 0) {
            arg0->unkD2--;
            goto up;
        }
        arg0->unk36 &= ~0x10;
    }
    func_80075FC0(arg0);
    func_80075BC0(arg0, &v);
    if (v.unk2 <= 0 || arg0->unkCE >= 0x4B1) {
        arg0->unkCE -= 0x80;
        if (arg0->unkCE < -0x500) {
            arg0->unkCE = -0x500;
        }
    } else {
    up:
        arg0->unkCE += 0x100;
        if (arg0->unkCE >= 0x2581) {
            arg0->unkCE = 0x2580;
        }
    }
    switch (arg0->unk3C) {
    case 2:
        func_80014728(arg0->unk10.unk2, &v);
    move:
        v.unk0 = v.unk0 >> 1;
        v.unk4 = v.unk4 >> 1;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        s = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (s > 0xE1000) {
            s = SquareRoot0(s);
            arg0->unkCC = (s16)arg0->unkCC * 0x3C0 / s;
            arg0->unkD0 = (s16)arg0->unkD0 * 0x3C0 / s;
        }
        break;
    case 3:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto move;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto move;
    case 5:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto move;
    default:
        func_800143B8(&arg0->unkCC, 0x80, 0x3C0, &arg0->unkCC);
        break;
    }
    func_8004C98C(0x80, (u8 *)D_801A5DC0 + 0x1000, &arg0->unk8, &arg0->unkCC, 100, 8000, 8500, 0, 50);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C5E74(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    D_801A5DC8 = 0;
    switch (m) {
    case 1:
        func_800775B8(arg0, 0, 1, 0x200, &arg0->unkCC, func_801C5BA4);
        break;
    case 2:
        func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C5BA4);
        break;
    case 3:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C5BA4);
        break;
    case 4:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C5BA4);
        break;
    case 5:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C5BA4);
        break;
    case 0x81:
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C5BA4);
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

s32 func_801C5FB4(Obj801C5AF0 *arg1) {
    MsnHit hit;
    MsnVec a;
    MsnActor *arg0 = (MsnActor *)arg1;

    if (func_800745D0(arg0, &a, 1, 0, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 15000, -600, 600, -1600, 1600, &hit) != 0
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

void func_801C60A8(Obj801C5AF0 *arg0) {
    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, &D_801C72C8) != 0) {
            func_80078E1C(arg0);
        }
    } else {
        if (func_801C5FB4(arg0) != 0 && arg0->unk3F == 0) {
            func_80077B78(arg0, 0x17, arg0->unk0->unk1C, arg0->unk0->unk20, &D_801C72EC, 1, 0, 1, 0, 0, arg0->unk48);
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xC8;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk15C = 1;
            arg0->unk3F = (rand() & 0x1F) + 0x32;
        }
        if (arg0->unk3F != 0) {
            arg0->unk3F--;
        }
    }
}

void func_801C61C8(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = -func_80014D78(2000);
    func_800759A4(arg0, arg1, &vec);
}

void func_801C6238(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C62A0(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

s32 func_801C6308(MsnActor *arg0, s32 arg1, ...) {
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
        arg0->unk36 &= ~0x10;
        goto near;
    case 1 ... 2:
        r = rand() & 0xF;
        goto pick;
    case 5:
        break;
    default:
    near:
        if (d >= 7001) {
            func_801C61C8((uptr)arg0, 2);
            break;
        }
        r = rand() & 0x3F;
    pick:
        switch (r) {
        case 0 ... 2:
            func_801C61C8((uptr)arg0, 2);
            break;
        case 3:
            func_801C61C8((uptr)arg0, 3);
            break;
        case 4 ... 5:
            func_801C6238((uptr)arg0, 2);
            return 0;
        case 6 ... 7:
            func_801C62A0((uptr)arg0, 2);
            return 0;
        case 8:
            func_801C6238((uptr)arg0, 3);
            return 0;
        case 11:
            func_801C62A0((uptr)arg0, 3);
            return 0;
        case 12:
            func_801C61C8((uptr)arg0, 4);
            break;
        case 13:
            func_801C61C8((uptr)arg0, 5);
            break;
        case 14:
            func_801C61C8((uptr)arg0, 1);
            break;
        }
        break;
    }
    return 0;
}

void func_801C64AC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk3D == 0xC0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_80075798(arg0, arg1, arg2, arg3, 0xF33, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C5BA4);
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

void func_801C65E8(Obj801C5AF0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C5E74;
    arg0->unk54 = func_801C6308;
    arg0->unk58 = func_801C60A8;
    arg0->unk5C = func_801C64AC;
    arg0->unk7C = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

s32 func_801C6680(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C730C.unk11 = D_801C7310.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C730C.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C730C);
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

void func_801C68D8(Obj801C5AF0 *arg0) {
    Sub801C68D8 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C6680;
}

void func_801C6914(MsnObj *arg0) {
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

void func_801C6A3C(Obj801C5AF0 *arg0) {
    Sub801C68D8 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C6914;
}

void func_801C6A78(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6B58(Obj801C6B58 *arg0) {
    Sub801C6B58 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6A78;
}

void func_801C6B94(MsnNode *arg0) {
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

void func_801C6EB0(Obj801C6B58 *arg0) {
    Sub801C6B58 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6B94;
}

void func_801C6EEC(void) {
}

Obj801C5AF0 *func_801C6EF4(void) {
    Obj801C5AF0 *obj;
    Obj801C5AF0 *best;
    s32 r;
    s32 i;
    s32 max;

    obj = D_801A26B8;
    best = NULL;
    i = 0x10;
    max = -1;
    do {
        if (obj->unk0 != NULL && (obj->unk36 & 7) == 2) {
            r = rand();
            if (max < r) {
                max = r;
                best = obj;
            }
        }
        i--;
        obj++;
    } while (i != 0);
    return best;
}

/* A mission's frame step: func_8008A80C; while D_8019F528 is 0 its clock D_801C7314 runs to 0xFFFF, with music 0x54 at
   0x528; after that, up to three times (D_801C731C) and every 67th frame (D_801C7318) while func_80052338 allows, six
   shots (func_800862E8) at random actors of kind 2 (func_801C6EF4) from around node 5. */
void func_801C6FA0(void) {
    MsnActor *t;
    s32 i;

    func_8008A80C();
    if (D_8019F528 == 0) {
        if (D_801C7314 == 0x528) {
            func_800529F0(0, 0, 0x54);
        } else if (D_801C7314 > 0x528 && D_801C731C < 3 && func_80052338() != 0) {
            if (D_801C7318 == 0) {
                Vec801C6FA0 v = { 7, 10000, 16 };
                MsnVec p;

                for (i = 6; i != 0; i--) {
                    t = (MsnActor *)func_801C6EF4();
                    p = *(MsnVec *)&gMsnNodes[5].unk8;
                    p.unk0 += func_80014D78(0x200) - 0x100;
                    p.unk2 += func_80014D78(0x200) - 0x100;
                    if (t != NULL) {
                        func_800862E8(gMsnActors, &v, &gMsnNodes[5], &p, D_80039C78, 0x30, 10, 0, t)->unk12 = 200;
                    }
                }
                D_801C7318 = 0x42;
                D_801C731C++;
            } else {
                D_801C7318--;
            }
        }
        if (D_801C7314 <= 0xFFFE) {
            D_801C7314++;
        }
    }
}

void func_801C7190(void) {
    func_80056C6C(1, 0x1FB, 1, 1, 2, 0xD, 1);
}

s32 func_801C71D4(s32 arg0) {
    Elem801C5F00 *p;
    s32 i;
    s32 count;

    i = 0x200;
    count = 0;
    p = D_801D0B68;
    do {
        if (p->unk6 != -1 && p->unk1E == arg0) {
            count++;
        }
        i--;
        p++;
    } while (i != 0);
    return count;
}

void func_801C7220(s32 arg0, s32 *arg1) {
    if (func_801C71D4(2) + func_801C71D4(3) == 0) {
        *arg1 -= 5000;
    }
}
