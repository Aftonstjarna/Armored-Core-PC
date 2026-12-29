#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat084.h"

s32 func_801C4D14(MsnActor *arg0) {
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

void func_801C4DFC(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    func_8004EC4C(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4E64(Obj801C4E64 *arg0) {
    if (arg0->unk64.unkA == 0xA) {
        if (!(rand() & 1)) {
            func_801C4D14(arg0);
            func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C786C, 1, 0);
        } else {
            func_8004CE44(0x95, &arg0->unk8, 0x64, 0);
        }
    }
    func_80075FC0(arg0);
    func_8004ECA8(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4F44(Obj801C4C94 *arg0) {
    if (arg0->unk41 == arg0->unk3C) {
        func_8004CC30(0x93, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0xBB8, 0xDAC, 0);
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4FE0(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C5038(Obj801C4EB8 *arg0) {
    func_8004ECA8((Sub801C4E64 *)&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C50B0(Obj801C4E64 *arg0) {
    func_801C5038((Obj801C4EB8 *)arg0);
    if (arg0->unkCC.unk0 >= 0x19) {
        arg0->unkCC.unk0 = 0x18;
    }
    arg0->unk12 += arg0->unkCC.unk0;
}

void func_801C5104(Obj801C4E64 *arg0) {
    func_801C5038((Obj801C4EB8 *)arg0);
    if (arg0->unkCC.unk0 < -0x18) {
        arg0->unkCC.unk0 = -0x18;
    }
    arg0->unk12 += arg0->unkCC.unk0;
}

INCLUDE_RODATA("asm/USA/fdat084/nonmatchings/fdat084", D_801C4B40);

s32 func_801C5158(MsnActor *arg0) {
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
            func_800765E8(arg0, 8, 1, func_801C4E64);
            return 0;
        }
        return 1;
    }
    return 1;
}

void func_801C525C(MsnActor *arg0, s32 arg1, s32 arg2) {
    if (arg0->unk64.unk0 == 2 || arg0->unk64.unk0 == 5) {
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C4F44);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_800766E0(arg0, arg1, 1, 0, 0, NULL, func_801C4F44);
        } else {
            func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4F44);
        }
        return;
    }
    if (func_801C5158(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4F44);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C534C(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

void func_801C53B0(Obj801C4C94 *arg0, s32 arg1) {
    s32 var_s1;

    var_s1 = arg1;
    if (arg0->unk36 & 0x10) {
        var_s1 = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (var_s1) {
    case 1:
        func_801C525C(arg0, 2, 1);
        break;
    case 2:
        func_801C525C(arg0, 5, 4);
        break;
    case 0:
        if (func_801C5158(arg0) != 0) {
            func_80076578(arg0, 0, 1, func_801C4DFC);
            arg0->unk72 = 0x100;
        }
        break;
    case 3:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, &arg0->unkCC, -1, D_800764C4);
        break;
    case 4:
        if (arg0->unk64.unk0 == 8 && func_8004EBF8(&arg0->unk64) != 0) {
            func_801C534C((uptr)arg0, 1);
            func_80076578(arg0, 0, 1, func_801C4DFC);
        } else {
            func_800765E8(arg0, 8, 1, func_801C4E64);
        }
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = var_s1;
    }
}

void func_801C552C(Obj801C4E64 *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF && func_800754D0(arg0, &D_801C788C) != 0) {
        func_80078E1C(arg0);
    }
}

s32 func_801C5584(MsnActor *arg0, s32 arg1, ...) {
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
            func_801C534C((uptr)arg0, 1);
        } else if (d < 1000) {
            func_801C534C((uptr)arg0, 2);
        } else if (d < 5000 && func_80073924(arg0->unk44) >= 121) {
            func_800759A4((uptr)arg0, 4, &D_80039C78);
            arg0->unk44 = func_80073904() + (rand() & 0x7F);
        } else {
            switch (rand() & 0x1F) {
            case 0 ... 5:
                func_801C534C((uptr)arg0, 1);
                break;
            case 6 ... 7:
                func_801C534C((uptr)arg0, 2);
                break;
            }
        }
        break;
    }
    return 0;
}

void func_801C56DC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

void func_801C57D4(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk164 *= 4;
    arg0->unk50 = func_801C53B0;
    arg0->unk54 = func_801C5584;
    arg0->unk58 = func_801C552C;
    arg0->unk5C = func_801C56DC;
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

void func_801C588C(Obj801C4C94 *arg0) {
    Sub801C4C94 vec;
    s16 angle;
    s32 offset;

    angle = func_80075EB4(arg0);
    offset = 0;
    switch (arg0->unk3C) {
    case 1:
    rotate:
        arg0->unk12 = func_800132CC(arg0->unk12, angle, arg0->unk4->unk8);
        func_80014728(arg0->unk12 + offset, &vec);
        func_80014338(&vec, 0x3E8, &arg0->unkCC);
        break;
    case 2:
        angle += 0x200;
        goto rotate;
    case 3:
        angle -= 0x200;
        goto rotate;
    case 6:
        angle += 0x800;
        offset = 0x800;
        goto rotate;
    case 7:
        angle += 0x600;
        offset = 0x800;
        goto rotate;
    case 8:
        angle += 0xA00;
        offset = 0x800;
        goto rotate;
    case 4:
        angle += 0x400;
        goto rotate;
    case 5:
        angle -= 0x400;
        goto rotate;
    default:
        func_800143B8(&arg0->unkCC, 0x1F4, 0x3E8, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C59C4(MsnActor *arg0, s32 arg1) {
    MsnBox b;
    MsnVec v;
    s32 m;

    m = arg1;
    func_80014338((MsnVec *)&arg0->unkCC, 500, &v);
    v.unk0 += arg0->unk8.unk0;
    v.unk4 += arg0->unk8.unk4;
    b.unk0.unk0 = v.unk0 - 50;
    b.unk8.unk0 = v.unk0 + 50;
    b.unk0.unk4 = v.unk4 - 50;
    b.unk8.unk4 = v.unk4 + 50;
    b.unk0.unk2 = arg0->unk8.unk2 - arg0->unk2A;
    b.unk8.unk2 = arg0->unk8.unk2 + 100;
    if (func_80071DC4(&b, arg0->unk3A) == 0) {
        func_801C5D94(arg0, 5);
        m = arg0->unk41;
    }
    arg0->unk3C = m;
    func_80078598(arg0);
    func_8007732C(arg0, 0, 0, 0, (MsnVec *)&arg0->unkCC, func_801C588C);
}

s32 func_801C5AC8(MsnActor *arg0) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, 2, 0, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 10000, -600, 200, -1600, 1600, &hit) != 0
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

void func_801C5BBC(MsnActor *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C78B0) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (func_801C5AC8(arg0) != 0) {
        if (arg0->unk3F != 0) {
            goto wait;
        }
        if (func_800781E8(arg0) != 0 && !(rand() & 7)) {
            if (arg0->unk3E != 0 || !(rand() & 7)) {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20, D_801C78D4, 2,
                              0, 1, 0, -300, arg0->unk48, 2, 3, 0, 300, arg0->unk48);
                arg0->unk3F = (rand() & 0xF) + 60;
                arg0->unk3E = 0;
            } else {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, D_801C78F4, 1,
                              0, 1);
                arg0->unk3F = (rand() & 0xF) + 20;
            }
            arg0->unk148 = 0xF;
            arg0->unk14A = 0xC8;
            arg0->unk14B = 0xA0;
            arg0->unk14C = 0x8C;
            arg0->unk15C = 1;
        }
    }
    if (arg0->unk3F != 0) {
    wait:
        arg0->unk3F--;
    }
}

s32 func_801C5D94(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    s32 m;
    s32 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 5:
        arg0->unkD0 = 0;
        arg0->unkCE = 0;
        arg0->unkCC = 0;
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
    case 0:
        if (d >= 5001) {
            func_800759A4(arg0, 1, &D_80039C78);
        } else {
            k = func_80014DFC(10, D_801C7914, 1);
            if (k != 0) {
                func_800759A4(arg0, D_801C7920[k], &D_80039C78);
            }
        }
        break;
    case 6:
        break;
    }
    k = arg1;
    if (arg1 < 0) {
        k = 0;
    }
    k = 0;
    return k;
}

void func_801C5ECC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    arg0->unk3E = rand() & 1;
}

void func_801C5F30(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C59C4;
    arg0->unk54 = func_801C5D94;
    arg0->unk58 = func_801C5BBC;
    arg0->unk5C = func_801C5ECC;
    arg0->unk7C = 0;
    arg0->unk41 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

s32 func_801C5FCC(MsnActor *arg0) {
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

void func_801C60A8(MsnActor *arg0) {
    u16 a;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C792C) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C5FCC(arg0) != 0) {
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

s32 func_801C620C(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

void func_801C625C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x14, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C62B0(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C620C;
    arg0->unk58 = func_801C60A8;
    arg0->unk5C = func_801C625C;
    arg0->unk50 = NULL;
    arg0->unk2C = 0x7FFF;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

void func_801C6330(Obj801C4C94 *arg0) {
    Sub801C4C94 vec;
    s16 angle;
    s32 offset;

    angle = func_80075EB4(arg0);
    offset = 0;
    switch (arg0->unk3C) {
    case 1:
    turn:
        arg0->unk12 = func_800132CC(arg0->unk12, angle, arg0->unk4->unk8);
        func_80014728(arg0->unk12 + offset, &vec);
        func_80014338(&vec, 0x3E8, &arg0->unkCC);
        break;
    case 2:
        angle += 0x200;
        goto turn;
    case 3:
        angle -= 0x200;
        goto turn;
    case 6:
        angle += 0x800;
        offset = 0x800;
        goto turn;
    case 7:
        angle += 0x600;
        offset = 0x800;
        goto turn;
    case 8:
        angle += 0xA00;
        offset = 0x800;
        goto turn;
    case 4:
        angle += 0x400;
        goto turn;
    case 5:
        angle -= 0x400;
        goto turn;
    default:
        func_800143B8(&arg0->unkCC, 0x1F4, 0x3E8, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C6468(MsnActor *arg0, s32 arg1) {
    MsnBox b;
    MsnVec v;
    s32 m;

    m = arg1;
    func_80014338((MsnVec *)&arg0->unkCC, 500, &v);
    v.unk0 += arg0->unk8.unk0;
    v.unk4 += arg0->unk8.unk4;
    b.unk0.unk0 = v.unk0 - 50;
    b.unk8.unk0 = v.unk0 + 50;
    b.unk0.unk4 = v.unk4 - 50;
    b.unk8.unk4 = v.unk4 + 50;
    b.unk0.unk2 = arg0->unk8.unk2 - arg0->unk2A;
    b.unk8.unk2 = arg0->unk8.unk2 + 100;
    if (func_80071DC4(&b, arg0->unk3A) == 0) {
        func_801C6780(arg0, 5);
        m = arg0->unk41;
    }
    arg0->unk3C = m;
    func_80078598(arg0);
    func_8007732C(arg0, 0, 0, 0, (MsnVec *)&arg0->unkCC, func_801C6330);
}

/* An actor's aim at its link (muzzle 2/0, a cast of 10000): a hit sets the motion's aim to the hit's angles and
   returns 1; otherwise clears it and returns 0. */
s32 func_801C656C(Obj801C4E64 *arg1) {
    MsnHit hit;
    MsnVec a;
    MsnActor *arg0 = (MsnActor *)arg1;

    if (func_800745D0(arg0, &a, 2, 0, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 10000, -600, 200, -1600, 1600, &hit) != 0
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

void func_801C665C(Obj801C4E64 *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7970) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C656C(arg0) != 0 && arg0->unk3F == 0 &&
        func_800781E8(arg0) != 0) {
        func_80077B78(arg0, 0x17, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7994, 1, 0, 1);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xA0;
        arg0->unk14C = 0x8C;
        arg0->unk15C = 1;
        arg0->unk3F = 0x1E;
    }
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

s32 func_801C6780(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    s32 m;
    s32 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 5:
        arg0->unkD0 = 0;
        arg0->unkCE = 0;
        arg0->unkCC = 0;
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
    case 0:
        if (d >= 5001) {
            func_800759A4(arg0, 1, &D_80039C78);
        } else {
            k = func_80014DFC(10, D_801C79B4, 1);
            if (k != 0) {
                func_800759A4(arg0, D_801C79C0[k], &D_80039C78);
            }
        }
        break;
    case 6:
        break;
    }
    k = arg1;
    if (arg1 < 0) {
        k = 0;
    }
    k = 0;
    return k;
}

void func_801C68B8(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C690C(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C6468;
    arg0->unk54 = func_801C6780;
    arg0->unk58 = func_801C665C;
    arg0->unk5C = func_801C68B8;
    arg0->unk7C = 0;
    arg0->unk41 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C69A8(Elem801C5F00 *arg0, s32 arg1) {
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

s32 func_801C69F8(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C69A8(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C6B14(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C6B64(MsnArea *arg0, s32 arg1) {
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
            D_801C79D0 = v;
            func_8001380C(D_801C79CC, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C6B14)(t) != 0) {
                func_801C69A8(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C6B14)(t) == 0) {
            func_801C69A8(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C6E24(MsnArea *arg0) {
    switch (func_801C6B64(arg0, arg0->unk38->unk7)) {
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

void func_801C6EF8(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C6E24;
    t->unk4 = func_801C69F8;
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

s32 func_801C7004(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C79D4.unk11 = D_801C79D8.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C79D4.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C79D4);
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

void func_801C725C(Obj801C6D0C *arg0) {
    Sub801C6B04 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C7004;
}

void func_801C7298(Obj801C7298 *arg0) {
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

void func_801C7358(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C7298;
}

void func_801C73AC(Obj801C6D0C *arg0) {
    Sub801C6B04 *task;
    Sub801C6D0C *info;
    s32 timer;

    if (arg0->unk38->unk0 == 1) {
        task = arg0->unk2C;
        timer = task->unk10;
        if (timer == 0) {
            if (func_8006D45C(arg0) != 0) {
                func_8006D39C(arg0);
                info = arg0->unk38;
                func_8008A0B0(info->unk4, info->unk5, info->unk6, info->unk8, info->unk9);
            }
        } else {
            task->unk10 = timer - 1;
        }
    }
}

s32 func_801C7448(Obj801C730C *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8200) {
        arg0->unk38->unk0 = 1;
    }
    return 0;
}

void func_801C746C(Obj801C6D0C *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(4);
    arg0->unk2C->unk10 = arg0->unk38->unk2 * 0x16;
    arg0->unk2C->unk0 = func_801C73AC;
    arg0->unk2C->unk4 = func_801C7448;
}

void func_801C74E0(Obj801C5F00 *arg0) {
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

void func_801C7544(Obj801C5F00 *arg0) {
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

void func_801C75BC(Obj801C6B04 *arg0) {
    Sub801C6B04 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C74E0;
        break;
    case 1:
        task->unk0 = func_801C7544;
        break;
    }
}

void func_801C7628(void) {
}

/* A mission's frame step: func_8008A80C; until it is done (D_801C7A00), the first area of kind 0x47 left without its
   object copies the 32 bytes of D_801C79DC to D_8008DCC4, plays music 0x29 and 0x2A and sets D_801C79FC and
   D_801C7A00; once done, a pulsing light (func_80062860, by rsin of D_801AC81C) and sound 0x4B. */
void func_801C7630(void) {
    MsnArea *a;
    s32 n;
    Blk801C79DC *s;
    Blk801C79DC *d;
    s32 i;

    func_8008A80C();
    if (D_801C7A00 == 0) {
        n = D_801E8B6C;
        a = (MsnArea *)D_801D0B68;
        do {
            if (a->unk1E == 0x47 && a->unk2C == NULL) {
                i = 8;
                s = D_801C79DC;
                d = D_8008DCC4;
                do {
                    *d++ = *s++;
                } while (--i != 0);
                func_800529F0(0, 0, 0x29);
                func_800529F0(0, 0, 0x2A);
                D_801C79FC = 1;
                D_801C7A00 = 1;
                return;
            }
            a++;
        } while (--n != 0);
    } else {
        func_80062860(0, 9, 8, (rsin(D_801AC81C << 9) + 0x1400) >> 1);
        func_8004D178(0x4B, 0x6000, 0x64, 0x64, 0);
    }
}

s32 func_801C775C(s32 arg0) {
    if (D_8019F528 == 0) {
        switch (arg0) {
        case 0:
            if (D_801C79FC == 0) {
                D_801C79FC = 1;
                func_800529F0(0, 0, 0x28);
            }
            break;
        case 1:
            func_800529F0(0, 0, 0x2B);
            func_800529F0(0, 0, 0x68);
            func_8004C318(0x80);
            break;
        }
    }
    return 1;
}

void func_801C77F0(s32 arg0, s32 *arg1) {
    Elem801C77F0 *e;
    s32 i;
    s32 j;

    for (i = 0xFF, j = 0; i != -1; i--, j++) {
        e = &D_8019FABA[j];
        if (e->unk8 != -1 && e->unk0 == 0 && D_8019F51C->unk20[e->unk8] == func_801C57D4) {
            *arg1 -= 500;
        }
    }
}
