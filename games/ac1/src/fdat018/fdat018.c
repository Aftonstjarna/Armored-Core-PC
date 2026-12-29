#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat018.h"

/* A turret's aim: a cast at the link (func_80073C2C, its range unkFC) that hits sets the motion's aim to the hit's
   angles (the heading added) and returns 1; otherwise the default aim (D_80039C78) and 0. */
s32 func_801C4E14(MsnActor *arg0) {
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

/* A turret's attack step (unk58): dying, its burst and the explosion; otherwise, with its motion free and its aim on
   the link, it turns to it (func_800132CC) and, once facing it (func_800148E4) after the pause, fires its shot with
   the burst marks (the aim's height cleared for the shot) and waits 60 frames. */
void func_801C4EF0(MsnActor *arg0) {
    u16 a;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C80D8) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C4E14(arg0) != 0) {
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, arg0->unk64.unk14, 0x30);
        arg0->unk64.unk18 = 0;
        if (func_800148E4(arg0->unk10.unk2, arg0->unk64.unk14, 0x20) != 0) {
            if (arg0->unk3F != 0) {
                goto wait;
            }
            gMsnTurretShot.unk6 = arg0->unkFC;
            a = arg0->unk64.unk14;
            arg0->unk64.unk14 = 0;
            func_80077B78(arg0, 0x27, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20,
                          &gMsnTurretShot, 1, 0, 1);
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xB4;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk64.unk14 = a;
            arg0->unk15C = 1;
            arg0->unk3F = 0x3C;
        }
    }
    if (arg0->unk3F != 0) {
    wait:
        arg0->unk3F--;
    }
}

s32 func_801C5054(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

/* A hit callback: an actor at full strength takes the hit (func_80075418, 0x14) and drops to mode 0. */
void func_801C50A4(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x14, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C50F8(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C5054;
    arg0->unk58 = func_801C4EF0;
    arg0->unk5C = func_801C50A4;
    arg0->unk50 = NULL;
    arg0->unk2C = 0x7FFF;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

void func_801C5178(MsnBot *arg0) {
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

void func_801C5258(Obj801C4EB8 *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C52D0(Obj801C52C0 *arg0) {
    func_801C5258(arg0);
    if (arg0->unkCC.unk0 >= 0x19) {
        arg0->unkCC.unk0 = 0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_801C5324(Obj801C52C0 *arg0) {
    func_801C5258(arg0);
    if (arg0->unkCC.unk0 < -0x18) {
        arg0->unkCC.unk0 = -0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

INCLUDE_RODATA("asm/USA/fdat018/nonmatchings/fdat018", D_801C4B40);

s32 func_801C5378(MsnBot *arg0) {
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

void func_801C54C8(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    switch (arg0->unk64.unk0) {
    case 2:
    case 4:
    case 6:
    case 9:
    case 12:
    case 15:
    case 17:
    case 19:
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C5178);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            goto fire;
        }
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C5178);
        return;
    }
    if (arg0->unk64.unk0 == arg3 || arg0->unk64.unk0 == arg4) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
        fire:
            func_800766E0(arg0, arg1, 1, 0, 2, &D_801C811C[arg0->unkFC], func_801C5178);
            return;
        }
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C5178);
        return;
    }
    if (func_801C5378(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C5178);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C563C(MsnBot *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_801C54C8(arg0, 2, 1, 3, 5);
        break;
    case 2:
        func_801C54C8(arg0, 4, 3, 1, 5);
        break;
    case 3:
        func_801C54C8(arg0, 6, 5, 1, 3);
        break;
    case 6:
        func_801C54C8(arg0, 0xF, 0xE, 0x10, 0x12);
        break;
    case 7:
        func_801C54C8(arg0, 0x11, 0x10, 0xE, 0x12);
        break;
    case 8:
        func_801C54C8(arg0, 0x13, 0x12, 0xE, 0x10);
        break;
    case 4:
        func_801C54C8(arg0, 9, 8, 0xFF, 0xFF);
        break;
    case 5:
        func_801C54C8(arg0, 0xC, 0xB, 0xFF, 0xFF);
        break;
    case 0:
        if (func_801C5378(arg0) != 0) {
            func_80076578(arg0, 0, 1, D_80076014);
            arg0->unk64.unkE = 0x100;
        }
        break;
    case 9:
        if (arg0->unk64.unk0 == 0x15) {
            func_80076548(arg0, 2, func_801C52D0);
            func_8004E98C(&arg0->unk64, 0x15, 0, 0);
            arg0->unkCE = 8;
            arg0->unk64.unk2 = 2;
        } else if (func_801C5378(arg0) != 0) {
            func_80076658(arg0, 0x15, 0, 2, 8, 0x20, func_801C52D0);
        }
        break;
    case 10:
        if (arg0->unk64.unk0 == 0x15) {
            func_80076548(arg0, 3, func_801C5324);
            func_8004E98C(&arg0->unk64, 0x15, 0, 0);
            arg0->unkCE = -8;
            arg0->unk64.unk2 = 2;
        } else if (func_801C5378(arg0) != 0) {
            func_80076658(arg0, 0x15, 0, 3, -8, -0x20, func_801C5324);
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

s32 func_801C5920(MsnBot *arg0, MsnMuzzle *arg1) {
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

void func_801C5A48(MsnBot *arg0) {
    MsnHit hit;
    MsnVec a;
    MsnFire *f;
    u8 k;
    s32 n;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, &D_801C81BC) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    k = arg0->unkFC;
    if (k == 1 && (rand() < 0x148 || (arg0->unk0->unk24 != 0 && rand() < 0x3D8))
        && func_800745D0(arg0, &a, 0, 10, k, k) != 0
        && func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 10000, -800, 800, -500, 500, &hit) != 0
        && (hit.unk10.unk6 & 2) && func_800781E8(arg0) != 0) {
        func_80077B78(arg0, 0x17, arg0->unk0->unk1E, arg0->unk0->unk21, &D_801C81E0, k, 0, k, 0, 0, arg0->unk48);
    }
    if (arg0->unk3F == 0) {
        f = &D_801C813C[arg0->unkFC];
        if (func_801C5920(arg0, (MsnMuzzle *)f) != 0) {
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

void func_801C5D18(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(100) - 50;
    vec.unk4 = func_80014D78(100) - 50;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

s32 func_801C5D7C(MsnBot *arg0, s32 arg1, ...) {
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
                func_801C5D18(arg0, 1);
            } else {
                func_801C5D18(arg0, 6);
            }
        }
        break;
    default:
        if (arg0->unk42 == 1) {
            if (d >= 0x9C5) {
                func_801C5D18(arg0, 1);
            } else if (d < 1000) {
                func_801C5D18(arg0, 6);
            } else {
                switch (func_80014D78(0x50)) {
                case 0 ... 5:
                    func_801C5D18(arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C5D18(arg0, 2);
                    break;
                case 8 ... 9:
                    func_801C5D18(arg0, 3);
                    break;
                case 10 ... 11:
                    func_801C5D18(arg0, 4);
                    break;
                case 12 ... 13:
                    func_801C5D18(arg0, 5);
                    break;
                case 14 ... 15:
                    func_801C5D18(arg0, 6);
                    break;
                case 16 ... 17:
                    func_801C5D18(arg0, 7);
                    break;
                case 18 ... 19:
                    func_801C5D18(arg0, 8);
                    break;
                case 28 ... 31:
                    func_801C5D18(arg0, 9);
                    break;
                case 32 ... 35:
                    func_801C5D18(arg0, 10);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C5F9C(MsnBot *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

void func_801C612C(MsnBot *arg0) {
    arg0->unk50 = func_801C563C;
    arg0->unk54 = func_801C5D7C;
    arg0->unk58 = func_801C5A48;
    arg0->unk5C = func_801C5F9C;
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

void func_801C6200(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    func_801C612C(arg0);
}

void func_801C6224(Obj801C52C0 *arg0) {
    arg0->unk36 = 1;
    func_801C612C(arg0);
}

/* A bot's hover step: knocked down (mode 0x81) it climbs for unkD2 frames, then turns; climbs (up to 0x2580) while
   the ground is below it and its rise is under 0x4B1, else sinks (down to -0x500); by its state it strafes (forward,
   back, sideways, at half the step, capped at 960) or slows; then the engine sound, and the state callback when the
   motion ends. */
void func_801C6248(MsnBot *arg0) {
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

void func_801C6518(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    D_801A5DC8 = 0;
    switch (m) {
    case 1:
        func_800775B8(arg0, 0, 1, 0x200, &arg0->unkCC, func_801C6248);
        break;
    case 2:
        func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C6248);
        break;
    case 3:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C6248);
        break;
    case 4:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C6248);
        break;
    case 5:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C6248);
        break;
    case 0x81:
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C6248);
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

void func_801C6658(Obj801C52C0 *arg0) {
    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF && func_800754D0(arg0, D_801C8200) != 0) {
        func_80078E1C(arg0);
    }
}

void func_801C66B4(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = -func_80014D78(2000);
    func_800759A4(arg0, arg1, &vec);
}

void func_801C6724(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C678C(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

/* An actor's message handler (unk54). 0x8100, 5: nothing; 4 (and 3, and any other): restarts (4 clears its stance; 3 and any other are the default), then
   far from its link (over 7000) it moves in, else a random move from a roll of 64; 1, 2: a random move from a roll
   of 16 (func_801C66B4 moves, func_801C6724 / func_801C678C dodges). Always 0. */
s32 func_801C67F4(MsnActor *arg0, s32 arg1, ...) {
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
            func_801C66B4((uptr)arg0, 2);
            break;
        }
        r = rand() & 0x3F;
    pick:
        switch (r) {
        case 0 ... 2:
            func_801C66B4((uptr)arg0, 2);
            break;
        case 3:
            func_801C66B4((uptr)arg0, 3);
            break;
        case 4 ... 5:
            func_801C6724((uptr)arg0, 2);
            return 0;
        case 6 ... 7:
            func_801C678C((uptr)arg0, 2);
            return 0;
        case 8:
            func_801C6724((uptr)arg0, 3);
            return 0;
        case 11:
            func_801C678C((uptr)arg0, 3);
            return 0;
        case 12:
            func_801C66B4((uptr)arg0, 4);
            break;
        case 13:
            func_801C66B4((uptr)arg0, 5);
            break;
        case 14:
            func_801C66B4((uptr)arg0, 1);
            break;
        }
        break;
    }
    return 0;
}

void func_801C6998(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk3D == 0xC0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_80075798(arg0, arg1, arg2, arg3, 0xF33, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C6248);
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

void func_801C6AD4(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C6518;
    arg0->unk54 = func_801C67F4;
    arg0->unk58 = func_801C6658;
    arg0->unk5C = func_801C6998;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C6B68(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C6BB8(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C6B68(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C6CD4(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C6D24(MsnArea *arg0, s32 arg1) {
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
            D_801C8228 = v;
            func_8001380C(D_801C8224, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C6CD4)(t) != 0) {
                func_801C6B68(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C6CD4)(t) == 0) {
            func_801C6B68(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C6FE4(MsnArea *arg0) {
    switch (func_801C6D24(arg0, arg0->unk38->unk7)) {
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

void func_801C70B8(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C6FE4;
    t->unk4 = func_801C6BB8;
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

s32 func_801C71C4(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C822C.unk11 = D_801C8230.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C822C.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C822C);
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

void func_801C741C(Obj801C53D4 *arg0) {
    Sub801C53D4 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C71C4;
}

void func_801C7458(Obj801C7458 *arg0) {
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

void func_801C7518(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C7458;
}

void func_801C756C(MsnObj *arg0) {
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

void func_801C7694(Obj801C53D4 *arg0) {
    Sub801C53D4 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C756C;
}

void func_801C76D0(Obj801C53D4 *arg0) {
    Sub801C53D4 *task;
    Sub801C76D0 *data;
    s32 timer;

    if (arg0->unk38->unk0 == 1) {
        task = arg0->unk2C;
        timer = task->unk10;
        if (timer == 0) {
            if (func_8006D45C(arg0) != 0) {
                func_8006D39C(arg0);
                data = arg0->unk38;
                func_8008A0B0(data->unk4, data->unk5, data->unk6, data->unk8, data->unk9);
            }
        } else {
            task->unk10 = timer - 1;
        }
    }
}

s32 func_801C776C(Obj801C730C *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8200) {
        arg0->unk38->unk0 = 1;
    }
    return 0;
}

void func_801C7790(Obj801C53D4 *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(4);
    arg0->unk2C->unk10 = arg0->unk38->unk2 * 0x16;
    arg0->unk2C->unk0 = func_801C76D0;
    arg0->unk2C->unk4 = func_801C776C;
}

/* A switch watch's task step: every 8th frame (the frame counter D_801A5DC4 read as an offset into the script block,
   as retail reaches both from one base), actors of kind 2 (unk36) take unk38 bit 0 while any of the watch's records
   (unk1 from unk0) is an actor's (kind 1), and lose it otherwise. */
void func_801C7804(MsnObj *arg0) {
    u8 *w;
    MsnRec *r;
    MsnActor *a;
    s32 n;
    s32 k;

    if ((*(s32 *)((u8 *)&D_8019FAB8 + 0x630C) & 7) == 0) {
        w = arg0->unk38;
        r = &D_8019FAB8.unk0[w[0]];
        for (k = w[1]; --k != -1; r++) {
            if (r->unk0 == 1) {
                goto on;
            }
        }
        a = gMsnActors;
        for (n = 16; n != 0; a++, n--) {
            if (a->unk0 != NULL && (a->unk36 & 7) == 2) {
                a->unk38 &= ~1;
            }
        }
        return;
    on:
        a = gMsnActors;
        for (n = 16; n != 0; a++, n--) {
            if (a->unk0 != NULL && (a->unk36 & 7) == 2) {
                a->unk38 |= 1;
            }
        }
    }
}

void func_801C7938(Obj801C53D4 *arg0) {
    Sub801C53D4 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C7804;
}

s32 func_801C7974(MsnPanel *arg0, s32 arg1) {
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
            func_80086854(0, &v, D_801C8234);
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

s32 func_801C7AB4(s32 arg0, s32 arg1) {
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

void func_801C7AFC(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    if (func_801C7AB4(arg0->unk22, arg0->unk24) != 0 && func_801C7AB4(arg0->unk2A, arg0->unk2C) != 0) {
        task = func_80073674(4);
        arg0->unk14 = task;
        task->unk4 = func_801C7974;
        return;
    }
    arg0->unk6 = -1;
}

void func_801C7B70(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C7C50(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C7B70;
}

void func_801C7C8C(MsnNode *arg0) {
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

void func_801C7FA8(Obj801C7AB8 *arg0) {
    Sub801C7AB8 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C7C8C;
}

void func_801C7FE4(void) {
}

void func_801C7FEC(void) {
    func_8008A80C();
}

/* A message step while D_8019F528 is 0: 0 plays music 0x83, 1 music 0x81 and 0x82 (both when D_80041226 bit 0 is
   set) and resets records 4-6 (func_80078CFC). */
s32 func_801C800C(s32 arg0) {
    if (D_8019F528 == 0) {
        switch (arg0) {
        case 0:
            if (D_80041226 & 1) {
                func_800529F0(0, 0, 0x83);
            }
            break;
        case 1:
            if (D_80041226 & 1) {
                func_800529F0(0, 0, 0x81);
                func_800529F0(0, 0, 0x82);
            }
            func_80078CFC(&D_8019FAB8.unk0[4]);
            func_80078CFC(&D_8019FAB8.unk0[5]);
            func_80078CFC(&D_8019FAB8.unk0[6]);
            break;
        case 2:
            return 1;
        }
    }
    return 1;
}
