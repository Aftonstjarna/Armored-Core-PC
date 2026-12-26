#include "common.h"
#include "mission.h"
#include "fdat030.h"

s32 func_801C4C94(MsnActor *arg0) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, 0, 10, 1, 0) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 6000, -500, 500, -500, 500, &hit) != 0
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

void func_801C4D7C(Obj801C4C94 *arg0) {
    func_80075FC0((Obj8007618C *)arg0);
    func_8004EC4C(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4DE4(Obj8007618C *arg0) {
    if (arg0->unk64.unkA == 10) {
        if (!(rand() & 1)) {
            func_801C4C94(arg0);
            func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7AE8, 1, 0);
        } else {
            func_8004CE44(0x95, &arg0->unk8, 100, 0);
        }
    }
    func_80075FC0(arg0);
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4EC4(Obj801C4C94 *arg0) {
    if (arg0->unk41 == arg0->unk3C) {
        func_8004CC30(0x93, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0xBB8, 0xDAC, 0);
    }
    func_80075FC0((Obj8007618C *)arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4F60(Obj801C4C94 *arg0) {
    func_80075FC0((Obj8007618C *)arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4FB8(Obj801C4EB8 *arg0) {
    func_8004ECA8((Sub8007618C *)&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C5030(Obj8007618C *arg0) {
    func_801C4FB8(arg0);
    if (arg0->unkCC.unk0 >= 0x19) {
        arg0->unkCC.unk0 = 0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_801C5084(Obj8007618C *arg0) {
    func_801C4FB8(arg0);
    if (arg0->unkCC.unk0 < -0x18) {
        arg0->unkCC.unk0 = -0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

INCLUDE_RODATA("asm/USA/fdat030/nonmatchings/fdat030", D_801C4B40);

s32 func_801C50D8(MsnActor *arg0) {
    switch (arg0->unk64.unk0) {
    case 2:
        func_80076E20(arg0, 3, 1, D_8007618C);
    land:
        arg0->unk64.unkE = 0x100;
        break;
    case 3:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 3, 1, D_8007618C);
        wait:
            return 1;
        }
        return 1;
    case 5:
        func_80076E20(arg0, 6, 1, D_8007618C);
        goto land;
    case 6:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 6, 1, D_8007618C);
            goto wait;
        }
        return 1;
    case 8:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_800765E8(arg0, 8, 1, func_801C4DE4);
            return 0;
        }
        return 1;
    }
    return 1;
}

void func_801C51DC(MsnActor *arg0, s32 arg1, s32 arg2) {
    if (arg0->unk64.unk0 == 2 || arg0->unk64.unk0 == 5) {
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C4EC4);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_800766E0(arg0, arg1, 1, 0, 0, NULL, func_801C4EC4);
        } else {
            func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4EC4);
        }
        return;
    }
    if (func_801C50D8(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4EC4);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C52CC(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

void func_801C5330(Obj801C504C *arg0, s32 arg1) {
    s32 var_s1;

    var_s1 = arg1;
    if (arg0->unk36 & 0x10) {
        var_s1 = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (var_s1) {
    case 1:
        func_801C51DC(arg0, 2, 1);
        break;
    case 2:
        func_801C51DC(arg0, 5, 4);
        break;
    case 0:
        if (func_801C50D8(arg0) != 0) {
            func_80076578(arg0, 0, 1, func_801C4D7C);
            arg0->unk72 = 0x100;
        }
        break;
    case 3:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, &arg0->unkCC, -1, D_800764C4);
        break;
    case 4:
        if (arg0->unk64.unk0 == 8 && func_8004EBF8(&arg0->unk64) != 0) {
            func_801C52CC((uptr)arg0, 1);
            func_80076578(arg0, 0, 1, func_801C4D7C);
        } else {
            func_800765E8(arg0, 8, 1, func_801C4DE4);
        }
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = var_s1;
    }
}

void func_801C54AC(Obj8007618C *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF && func_800754D0(arg0, D_801C7B08) != 0) {
        func_80078E1C(arg0);
    }
}

s32 func_801C5504(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u8 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        switch (arg0->unk41) {
        case 1:
            k = 2;
            break;
        case 2:
            k = 1;
            break;
        default:
            return 0;
        }
        arg0->unk41 = k;
        break;
    default:
        if (arg0->unk42 != 0) {
            return 0;
        }
        if (d >= 6001) {
            func_801C52CC((uptr)arg0, 1);
        } else if (d < 1000) {
            func_801C52CC((uptr)arg0, 2);
        } else if (d < 5000 && func_80073924(arg0->unk44) >= 121) {
            func_800759A4((uptr)arg0, 4, &D_80039C78);
            arg0->unk44 = func_80073904() + (rand() & 0x7F);
        } else {
            switch (rand() & 0x1F) {
            case 0 ... 5:
                func_801C52CC((uptr)arg0, 1);
                break;
            case 6 ... 7:
                func_801C52CC((uptr)arg0, 2);
                break;
            }
        }
        break;
    }
    return 0;
}

void func_801C565C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &v);
        arg0->unk3C = 3;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        func_8007790C(arg0, 7, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

void func_801C5754(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk164 *= 4;
    arg0->unk50 = func_801C5330;
    arg0->unk54 = func_801C5504;
    arg0->unk58 = func_801C54AC;
    arg0->unk5C = func_801C565C;
    arg0->unk64.unk0 = 0;
    arg0->unk42 = 0;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    arg0->unk38 = 2;
}

s32 func_801C580C(Obj8007618C *arg1) {
    MsnHit hit;
    MsnVec a;
    MsnActor *arg0 = (MsnActor *)arg1;

    if (func_800745D0(arg0, &a, 2, 0xD, 1, 0) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 6000, -500, 500, -500, 500, &hit) != 0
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

void func_801C58F4(Obj801C4C94 *arg0) {
    func_80075FC0((Obj8007618C *)arg0);
    func_8004EC4C(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C595C(Obj801C504C *arg0) {
    if (arg0->unk41 == arg0->unk3C) {
        func_8004CC30(0x90, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0x1388, 0x1770, 0);
    }
    func_80075FC0((Obj8007618C *)arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C59F8(Obj801C4C94 *arg0) {
    func_80075FC0((Obj8007618C *)arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C5A50(Obj801C4EB8 *arg0) {
    func_8004ECA8((Sub8007618C *)&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C5AC8(Obj8007618C *arg0) {
    func_801C5A50(arg0);
    if (arg0->unkCC.unk0 >= 0x19) {
        arg0->unkCC.unk0 = 0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_801C5B1C(Obj8007618C *arg0) {
    func_801C5A50(arg0);
    if (arg0->unkCC.unk0 < -0x18) {
        arg0->unkCC.unk0 = -0x18;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

s32 func_801C5B70(Obj801C504C *arg0) {
    switch (arg0->unk64.unk0) {
    case 2:
        func_80076E20((MsnActor *)arg0, 3, 1, D_8007618C);
    speed:
        arg0->unk72 = 0x100;
        break;
    case 3:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20((MsnActor *)arg0, 3, 1, D_8007618C);
        }
        break;
    case 5:
        func_80076E20((MsnActor *)arg0, 6, 1, D_8007618C);
        goto speed;
    case 6:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20((MsnActor *)arg0, 6, 1, D_8007618C);
        }
        break;
    }
    return 1;
}

void func_801C5C4C(MsnActor *arg0, s32 arg1, s32 arg2) {
    if (arg0->unk64.unk0 == 2 || arg0->unk64.unk0 == 5) {
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C595C);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_800766E0(arg0, arg1, 1, 0, 0, NULL, func_801C595C);
        } else {
            func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C595C);
        }
        return;
    }
    if (func_801C5B70(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C595C);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C5D3C(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

void func_801C5DA0(Obj801C504C *arg0, s32 arg1) {
    s32 var_s1;

    var_s1 = arg1;
    if (arg0->unk36 & 0x10) {
        var_s1 = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (var_s1) {
    case 1:
        func_801C5C4C(arg0, 2, 1);
        break;
    case 2:
        func_801C5C4C(arg0, 5, 4);
        break;
    case 0:
        if (func_801C5B70(arg0) != 0) {
            func_80076578(arg0, 0, 1, func_801C58F4);
            arg0->unk72 = 0x100;
        }
        break;
    case 3:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, &arg0->unkCC, -1, D_800764C4);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = var_s1;
    }
}

void func_801C5ED0(Obj8007618C *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_801C6864(arg0, D_801C7B2C) != 0) {
            func_80078E1C(arg0);
        }
    } else if (rand() < 0x7AF && func_801C580C(arg0) != 0 && func_800781E8(arg0) != 0) {
        func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7B50, 1, 0);
        func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7B50, 1, 2);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xB4;
        arg0->unk14C = 0xAA;
        arg0->unk15C = 0x2000;
    }
}

s32 func_801C5FEC(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u8 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        switch (arg0->unk41) {
        case 1:
            k = 2;
            break;
        case 2:
            k = 1;
            break;
        default:
            return 0;
        }
        arg0->unk41 = k;
        break;
    default:
        if (arg0->unk42 == 0) {
            if (d > 6000) {
                func_801C5D3C((uptr)arg0, 1);
            } else if (d < 1000) {
                func_801C5D3C((uptr)arg0, 2);
            } else {
                switch (rand() & 0x1F) {
                case 0 ... 5:
                    func_801C5D3C((uptr)arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C5D3C((uptr)arg0, 2);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C60F0(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &v);
        arg0->unk3C = 3;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        func_8007790C(arg0, 7, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

void func_801C61E8(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk164 *= 4;
    arg0->unk50 = func_801C5DA0;
    arg0->unk54 = func_801C5FEC;
    arg0->unk58 = func_801C5ED0;
    arg0->unk5C = func_801C60F0;
    arg0->unk64.unk0 = 0;
    arg0->unk42 = 0;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    arg0->unk38 = 2;
}

s32 func_801C62A0(s32 arg0) {
    return ((rand() * arg0) >> 0xF) - (arg0 >> 1);
}

void func_801C62DC(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 a;
    s32 b;
    s32 c;
    s32 hi;
    s32 lo;
    s32 avg;
    s32 d;

    a = *arg0;
    b = *arg1;
    c = *arg2;
    avg = (a + b + c) / 3;
    if (b < a) {
        hi = a;
        lo = b;
    } else {
        hi = b;
        lo = a;
    }
    if (hi < c) {
        hi = c;
    }
    if (c < lo) {
        lo = c;
    }
    d = hi - lo;
    *arg0 = func_801C62A0(d) + avg;
    *arg1 = func_801C62A0(d) + avg;
    *arg2 = func_801C62A0(d) + avg;
}

void func_801C63C0(u8 *arg0, u8 *arg1, u8 *arg2, u8 *arg3) {
    s32 a;
    s32 b;
    s32 c;
    s32 e;
    s32 hi;
    s32 lo;
    s32 avg;
    s32 d;

    a = *arg0;
    b = *arg1;
    c = *arg2;
    e = *arg3;
    avg = (a + b + c + e) >> 2;
    if (b < a) {
        hi = a;
        lo = b;
    } else {
        hi = b;
        lo = a;
    }
    if (hi < c) {
        hi = c;
    }
    if (hi < e) {
        hi = e;
    }
    if (c < lo) {
        lo = c;
    }
    if (e < lo) {
        lo = e;
    }
    d = hi - lo;
    *arg0 = func_801C62A0(d) + avg;
    *arg1 = func_801C62A0(d) + avg;
    *arg2 = func_801C62A0(d) + avg;
    *arg3 = func_801C62A0(d) + avg;
}

void func_801C64CC(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    MsnPoint pts[64];
    MsnVec unused; /* retail leaves 8 bytes here */
    MsnVec rot;
    MsnVec vel;
    MsnVec spin;
    MsnVec ang;
    MsnPiece *piece;
    s32 i;
    s32 t;

    if (arg4 > 64) {
        arg4 = 64;
    }
    if ((u32)arg0 >= (u32)gMsnActors && (u32)arg0 <= (u32)gMsnActors + 0x1590) {
        if (!(arg0->unk32 & 1)
            && func_800564AC(arg0->unk60, arg0->unk8.unk6 + 0x80, &arg0->unk8, &arg0->unk10, arg4, pts) != 0) {
        spawn: {
            MsnPoint *p;

            t = ((s32 (*)())func_8006E6B4)(-1, arg1); /* used unextended, as if undeclared */
            p = pts;
            i = arg4;
            while (--i != -1) {
                if (p->unkC != -1) {
                    vel.unk0 = func_80014DAC(50);
                    vel.unk2 = func_80014DAC(50) - 35;
                    vel.unk4 = func_80014DAC(50);
                    spin.unk0 = func_80014DAC(128);
                    spin.unk2 = func_80014DAC(128);
                    spin.unk4 = func_80014DAC(128);
                    rot.unk0 = rand() & 0xFFF;
                    rot.unk2 = rand() & 0xFFF;
                    rot.unk4 = rand() & 0xFFF;
                    if (arg5 == 0) {
                        arg1 = &p->unk4;
                    }
                    piece = func_80087070(arg0, arg1, &rot, D_801C7B70, &vel, &spin, arg2, t);
                    piece->unk12 = func_80014DAC(arg3 >> 2) + arg3;
                }
                p++;
            }
        }
        }
    } else if ((u32)arg0 >= (u32)gMsnNodes && (u32)arg0 <= (u32)gMsnNodes + 0x67CC) {
        if (func_800564AC(((MsnNode *)arg0)->unk10, ((MsnNode *)arg0)->unk6 + 0xA0, (MsnVec *)arg0,
                          (MsnVec *)&((MsnNode *)arg0)->unk8, arg4, pts) != 0) {
            goto spawn;
        }
    } else if ((u32)arg0 >= (u32)D_801D0B68 && (u32)arg0 <= (u32)&D_801D0B68[D_801E8B6C - 1]
               && (((MsnArea *)arg0)->unk30 & 0x20000)) {
        ang.unk4 = 0;
        ang.unk0 = 0;
        ang.unk2 = ((MsnArea *)arg0)->unk16 << 10;
        if (func_800564AC(0, ((MsnArea *)arg0)->unk1E + 0x104, (MsnVec *)&((MsnArea *)arg0)->unk10, &ang, arg4, pts)
            != 0) {
            MsnPoint *p;

            p = pts;
            i = arg4;
            while (--i != -1) {
                if (p->unkC != -1) {
                    if (p->unk1A == 0) {
                        func_801C63C0(&p->unk10[0], &p->unk14[0], &p->unk18[0], &p->unk1C[0]);
                        func_801C63C0(&p->unk10[1], &p->unk14[1], &p->unk18[1], &p->unk1C[1]);
                    } else {
                        func_801C62DC(&p->unk10[0], &p->unk14[0], &p->unk18[0]);
                        func_801C62DC(&p->unk10[1], &p->unk14[1], &p->unk18[1]);
                    }
                }
                p++;
            }
            goto spawn;
        }
    }
}

s32 func_801C6864(Obj8007618C *arg0, u8 *arg1) {
    MsnVec v;
    MsnVec w;
    MsnActor *o = (MsnActor *)arg0;
    MsnDeath *b = (MsnDeath *)arg1;

    if (o->unk40 == 0) {
        v.unk0 = o->unk8.unk0;
        v.unk2 = o->unk8.unk2 - (o->unk64.unk8 >> 1);
        v.unk4 = o->unk8.unk4;
        if (b->unkC != 0) {
            func_80086AD8(0, &v, b->unk8, b->unkA, b->unkC);
        }
        func_800869F0(0, &v, o->unk64.unk6 * 2, b->unkE, &b->unk0);
        func_801C64CC(o, &v, b->unk14[0], b->unk14[1], b->unk14[2], 0);
        func_8004CC30(b->unk10, NULL, (Sub801C4C94 *)&v, b->unk12, 20000, 18000, b->unk13);
        if (o->unk8.unk2 >= o->unk2E && o->unk2E >= o->unk8.unk2 - o->unk2A) {
            v.unk2 = o->unk2E;
            func_80086DDC(0, &v, o->unk64.unk6, b->unkE, 40, b->unk0.unk11, b->unk0.unk11 * 4, b->unk0.unk11 / 2,
                          b->unk0.unk11 * 2, 0x40);
        }
        return 1;
    }
    if (!(o->unk40 & 1)) {
        w.unk0 = o->unk8.unk0 + func_80014D78(o->unk64.unk6 * 2) - o->unk64.unk6;
        w.unk4 = o->unk8.unk4 + func_80014D78(o->unk64.unk6 * 2) - o->unk64.unk6;
        w.unk2 = o->unk8.unk2 - func_80014D78(o->unk64.unk8);
        func_80086854(0, &w, &b->unk4);
        func_800873F8((MsnObj *)o, &w, b->unk1E[0], b->unk1E[1], b->unk1E[2], 1);
        if (!(o->unk40 & 3)) {
            func_8004CC30(b->unk1A, NULL, (Sub801C4C94 *)&w, b->unk1C, 16000, 18000, b->unk1D);
        }
    }
    o->unk40--;
    return 0;
}

void func_801C6AE4(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C6B34(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C6AE4(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C6C50(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C6CA0(MsnArea *arg0, s32 arg1) {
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
            D_801C7B84 = v;
            func_8001380C(D_801C7B80, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C6C50)(t) != 0) {
                func_801C6AE4(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C6C50)(t) == 0) {
            func_801C6AE4(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C6F60(MsnArea *arg0) {
    switch (func_801C6CA0(arg0, arg0->unk38->unk7)) {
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

void func_801C7034(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C6F60;
    t->unk4 = func_801C6B34;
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

void func_801C7140(Obj801C52C0 *arg0) {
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

void func_801C7200(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C7140;
}

void func_801C7254(MsnMine *arg0) {
    MsnMineTask *t;
    MsnSmoke *e;
    s32 dx;
    s32 dy;
    s32 dz;

    t = arg0->unk14;
    if (!(t->unk8 & 7) && (((u32 *)D_801AC860)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F)))) {
        dx = gMsnActors[0].unk8.unk0 - arg0->unk0;
        dy = gMsnActors[0].unk8.unk2 - arg0->unk2;
        dz = gMsnActors[0].unk8.unk4 - arg0->unk4;
        if (SquareRoot0(dx * dx + dy * dy + dz * dz) < 6000) {
            e = func_80086854(0, arg0, D_801C7B88);
            e->unk10 = 5;
            e->unkBC = 200;
            e->unkBA = 200;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C7378(Obj801C6870 *arg0) {
    arg0->unkA += 0x80;
}

void func_801C738C(MsnMine *arg0) {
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

void func_801C75B8(MsnMine *arg0) {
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
                    func_801C76C4(arg0, &s, &b, &b, 0);
                }
            }
            a++;
        } while (--i != 0);
    }
}

s32 func_801C76C4(MsnMine *arg0, MsnShot *arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4) {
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
            func_80086854(0, &v, D_801C7B8C);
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
            t->unk0 = func_801C7254;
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

void func_801C787C(Obj801C787C *arg0) {
    Sub801C787C *task;
    u16 n;

    task = func_80073674(8);
    arg0->unk14 = task;
    task->unk4 = func_801C76C4;
    switch (arg0->unk23) {
    case 1:
        arg0->unk14->unk0 = func_801C7378;
        break;
    case 2:
        arg0->unk14->unk0 = func_801C738C;
        arg0->unk14->unkC = (u32)&D_80198B08[arg0->unk28];
        break;
    case 3:
        arg0->unk14->unk0 = func_801C75B8;
        n = arg0->unk28;
        arg0->unk14->unkC = (u32)(n * n) >> 4;
        arg0->unk14->unk8 = rand() & 0x1F;
        break;
    }
    arg0->unk14->unk9 = 0;
}

void func_801C7990(void) {
}

/* A frame step: func_8008A80C; while D_8019F528 is 0, once four of records 4-10 are met (kind 3, in use) its counter
   D_801C7B90 runs, with music 0x68 and sound 0x80 at 10. */
void func_801C7998(void) {
    s32 i;
    s32 n;

    func_8008A80C();
    if (D_8019F528 == 0) {
        n = 0;
        for (i = 4; i < 11; i++) {
            if (D_8019FAB8.unk0[i].unk4[3] != -1 && D_8019FAB8.unk0[i].unk0 == 3) {
                n++;
            }
        }
        if (n >= 4) {
            if (D_801C7B90 == 10) {
                func_800529F0(0, 0, 0x68);
                func_8004C318(0x80);
            }
            D_801C7B90++;
        }
    }
}

void func_801C7A6C(Obj8007618C *arg0) {
    if (arg0->unk160 == 0 && D_8019F51C->unk20[arg0->unk0->unkA] == func_801C5754) {
        D_801C7B94 += 0x2BC;
    }
}

void func_801C7ACC(s32 *arg0) {
    *arg0 += D_801C7B94;
}
