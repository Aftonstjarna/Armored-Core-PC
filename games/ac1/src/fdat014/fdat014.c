#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat014.h"

/* An actor's aim at its link: from its muzzle (func_800745D0), a cast at the link that hits sets the motion's aim to the
   hit's angles and returns 1; otherwise clears it and returns 0. */
s32 func_801C4CB0(MsnActor *arg0) {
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

void func_801C4D98(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    func_8004EC4C(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4E00(Obj801C4C94 *arg0) {
    if (arg0->unk64.unkA == 0xA) {
        if (!(rand() & 1)) {
            func_801C4CB0(arg0);
            func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C8478, 1, 0);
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

void func_801C4EE0(Obj801C4C94 *arg0) {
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

void func_801C4F7C(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C4FD4(Obj801C4EB8 *arg0) {
    func_8004ECA8((Sub801C4D98 *)&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C504C(Obj801C504C *arg0) {
    func_801C4FD4(arg0);
    if (arg0->unkCC >= 0x19) {
        arg0->unkCC = 0x18;
    }
    arg0->unk12 += arg0->unkCC;
}

void func_801C50A0(Obj801C504C *arg0) {
    func_801C4FD4(arg0);
    if (arg0->unkCC < -0x18) {
        arg0->unkCC = -0x18;
    }
    arg0->unk12 += arg0->unkCC;
}

INCLUDE_RODATA("asm/USA/fdat014/nonmatchings/fdat014", D_801C4B40);

/* An actor's landing step (a motion callback): landing motions 2 and 5 start recovery 3 or 6 (unkE 0x100), the
   recovery motions restart while the motion runs, and motion 8 ends in a jump (func_800765E8, func_801C4E00) and 0.
   The later cases jump into the first ones' calls. */
s32 func_801C50F4(MsnActor *arg0) {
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
            func_800765E8(arg0, 8, 1, func_801C4E00);
            return 0;
        }
        return 1;
    }
    return 1;
}

/* An actor's motion-end step: landing motions (2, 5) restart the jump arg1 (func_800766E0, unkE 0x100); in motion arg2
   a finished one (func_8004EAD0) goes on in arg1, else repeats arg2; otherwise a landing (func_801C50F4) starts arg2. */
void func_801C51F8(MsnActor *arg0, s32 arg1, s32 arg2) {
    if (arg0->unk64.unk0 == 2 || arg0->unk64.unk0 == 5) {
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C4EE0);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_800766E0(arg0, arg1, 1, 0, 0, NULL, func_801C4EE0);
        } else {
            func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4EE0);
        }
        return;
    }
    if (func_801C50F4(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C4EE0);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C52E8(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

void func_801C534C(Obj801C504C *arg0, s32 arg1) {
    s32 var_s1;

    var_s1 = arg1;
    if (arg0->unk36 & 0x10) {
        var_s1 = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (var_s1) {
    case 1:
        func_801C51F8(arg0, 2, 1);
        break;
    case 2:
        func_801C51F8(arg0, 5, 4);
        break;
    case 0:
        if (func_801C50F4(arg0) != 0) {
            func_80076578(arg0, 0, 1, func_801C4D98);
            arg0->unk72 = 0x100;
        }
        break;
    case 3:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, &arg0->unkCC, -1, D_800764C4);
        break;
    case 4:
        if (arg0->unk64.unk0 == 8 && func_8004EBF8(&arg0->unk64) != 0) {
            func_801C52E8((uptr)arg0, 1);
            func_80076578(arg0, 0, 1, func_801C4D98);
        } else {
            func_800765E8(arg0, 8, 1, func_801C4E00);
        }
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = var_s1;
    }
}

void func_801C54C8(Obj801C4C94 *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF && func_800754D0(arg0, D_801C8498) != 0) {
        func_80078E1C(arg0);
    }
}

/* An actor's message handler (unk54). 0x8100: nothing; 5: swaps its state 1 and 2 (a u8: an s32 lets reorg reuse the
   compare's constant); any other while it is idle (unk42 0): far from its link (over 6000) it moves in, near (under
   1000) it backs off, within 5000 every 121 frames or more it strafes (func_800759A4, 4) and sets a random wait, else a
   random move (1 or 2, or none). Always 0. */
s32 func_801C5520(MsnActor *arg0, s32 arg1, ...) {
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
            func_801C52E8((uptr)arg0, 1);
        } else if (d < 1000) {
            func_801C52E8((uptr)arg0, 2);
        } else if (d < 5000 && func_80073924(arg0->unk44) >= 121) {
            func_800759A4((uptr)arg0, 4, &D_80039C78);
            arg0->unk44 = func_80073904() + (rand() & 0x7F);
        } else {
            switch (rand() & 0x1F) {
            case 0 ... 5:
                func_801C52E8((uptr)arg0, 1);
                break;
            case 6 ... 7:
                func_801C52E8((uptr)arg0, 2);
                break;
            }
        }
        break;
    }
    return 0;
}

/* An actor's hit callback: unless unk160 is set it plays the hit (func_80075418, 0x28) and drops to mode 0; a shot
   with a kind (unk4) knocks it back (func_80075798) into reaction 7, in mode 3 with its motion freed. */
void func_801C5678(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

/* Starts an actor: its state, message, death and hit callbacks, mode 2, motion and mode cleared, strength x4, the
   clock; tells the message callback 0 and the state callback its state; unk38 2. */
void func_801C5770(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk164 *= 4;
    arg0->unk50 = func_801C534C;
    arg0->unk54 = func_801C5520;
    arg0->unk58 = func_801C54C8;
    arg0->unk5C = func_801C5678;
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

/* An actor's aim at its link (as FDAT_014's func_801C4CB0, muzzle 2/13 and a cast of 6000 by 500): a hit sets the
   motion's aim to the hit's angles and returns 1; otherwise clears it and returns 0. */
s32 func_801C5828(Obj801C4C94 *arg1) {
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

void func_801C5910(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    func_8004EC4C(&arg0->unk64);
    arg0->unk64.unk2--;
    if (arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C5978(Obj801C504C *arg0) {
    if (arg0->unk41 == arg0->unk3C) {
        func_8004CC30(0x90, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0x1388, 0x1770, 0);
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C5A14(Obj801C4C94 *arg0) {
    func_80075FC0(arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C5A6C(Obj801C4EB8 *arg0) {
    func_8004ECA8((Sub801C4D98 *)&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC += arg0->unkCE;
}

void func_801C5AE4(Obj801C504C *arg0) {
    func_801C5A6C(arg0);
    if (arg0->unkCC >= 0x19) {
        arg0->unkCC = 0x18;
    }
    arg0->unk12 += arg0->unkCC;
}

void func_801C5B38(Obj801C504C *arg0) {
    func_801C5A6C(arg0);
    if (arg0->unkCC < -0x18) {
        arg0->unkCC = -0x18;
    }
    arg0->unk12 += arg0->unkCC;
}

/* A walker's motion step: motions 2 and 5 start their follow-ups 3 and 6 (func_80076E20) at speed 0x100; 3 and 6 repeat
   once their motion ends (func_8004EBF8). Returns 1. */
s32 func_801C5B8C(Obj801C504C *arg0) {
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

void func_801C5C68(MsnActor *arg0, s32 arg1, s32 arg2) {
    if (arg0->unk64.unk0 == 2 || arg0->unk64.unk0 == 5) {
        func_800766E0(arg0, arg1, 1, 1, 0, NULL, func_801C5978);
        arg0->unk64.unkE = 0x100;
        return;
    }
    if (arg0->unk64.unk0 == arg2) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_800766E0(arg0, arg1, 1, 0, 0, NULL, func_801C5978);
        } else {
            func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C5978);
        }
        return;
    }
    if (func_801C5B8C(arg0) != 0) {
        func_800766E0(arg0, arg2, 1, 0, 0, NULL, func_801C5978);
        arg0->unk64.unkE = 0x100;
    }
}

void func_801C5D58(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

void func_801C5DBC(Obj801C504C *arg0, s32 arg1) {
    s32 var_s1;

    var_s1 = arg1;
    if (arg0->unk36 & 0x10) {
        var_s1 = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (var_s1) {
    case 1:
        func_801C5C68(arg0, 2, 1);
        break;
    case 2:
        func_801C5C68(arg0, 5, 4);
        break;
    case 0:
        if (func_801C5B8C(arg0) != 0) {
            func_80076578(arg0, 0, 1, func_801C5910);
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

void func_801C5EEC(Obj801C4C94 *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_801C6880(arg0, D_801C84BC) != 0) {
            func_80078E1C(arg0);
        }
    } else if (rand() < 0x7AF && func_801C5828(arg0) != 0 && func_800781E8(arg0) != 0) {
        func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C84E0, 1, 0);
        func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C84E0, 1, 2);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xB4;
        arg0->unk14C = 0xAA;
        arg0->unk15C = 0x2000;
    }
}

/* An actor's message handler (unk54). 0x8100: nothing; 5: swaps its state between 1 and 2; others, unless busy (unk42),
   pick a move (func_801C5D58) by the link's distance: 1 beyond 6000, 2 within 1000, else 1 (6 in 32) or 2 (2 in 32). */
s32 func_801C6008(MsnActor *arg0, s32 arg1, ...) {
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
                func_801C5D58((uptr)arg0, 1);
            } else if (d < 1000) {
                func_801C5D58((uptr)arg0, 2);
            } else {
                switch (rand() & 0x1F) {
                case 0 ... 5:
                    func_801C5D58((uptr)arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C5D58((uptr)arg0, 2);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C610C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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

void func_801C6204(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk164 *= 4;
    arg0->unk50 = func_801C5DBC;
    arg0->unk54 = func_801C6008;
    arg0->unk58 = func_801C5EEC;
    arg0->unk5C = func_801C610C;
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

s32 func_801C62BC(s32 arg0) {
    return ((rand() * arg0) >> 0xF) - (arg0 >> 1);
}

/* Greys a colour toward its mean: each channel becomes the mean of the three plus a random offset within the channels'
   spread (func_801C62BC). */
void func_801C62F8(u8 *arg0, u8 *arg1, u8 *arg2) {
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
    *arg0 = func_801C62BC(d) + avg;
    *arg1 = func_801C62BC(d) + avg;
    *arg2 = func_801C62BC(d) + avg;
}

/* func_801C62F8 for four channels. */
void func_801C63DC(u8 *arg0, u8 *arg1, u8 *arg2, u8 *arg3) {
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
    *arg0 = func_801C62BC(d) + avg;
    *arg1 = func_801C62BC(d) + avg;
    *arg2 = func_801C62BC(d) + avg;
    *arg3 = func_801C62BC(d) + avg;
}

void func_801C64E8(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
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
                    piece = func_80087070(arg0, arg1, &rot, D_801C8500, &vel, &spin, arg2, t);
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
                        func_801C63DC(&p->unk10[0], &p->unk14[0], &p->unk18[0], &p->unk1C[0]);
                        func_801C63DC(&p->unk10[1], &p->unk14[1], &p->unk18[1], &p->unk1C[1]);
                    } else {
                        func_801C62F8(&p->unk10[0], &p->unk14[0], &p->unk18[0]);
                        func_801C62F8(&p->unk10[1], &p->unk14[1], &p->unk18[1]);
                    }
                }
                p++;
            }
            goto spawn;
        }
    }
}

/* An object's destruction (arg1, a MsnDeath): at once (unk40 0) the growth effect, the sparks, the debris
   (func_801C64E8) and the sound at its middle, and, when its floor height unk2E lies within it, the debris on the floor
   (func_80086DDC, by the burst's size); returns 1. Then while unk40 counts down, every second frame small sparks at a
   random point of it (func_80086854, func_800873F8) and every fourth the countdown's sound; returns 0. */
s32 func_801C6880(Obj801C4C94 *arg0, u8 *arg1) {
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
        func_801C64E8(o, &v, b->unk14[0], b->unk14[1], b->unk14[2], 0);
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

s32 func_801C6B00(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C8510.unk11 = D_801C8514.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C8510.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C8510);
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

void func_801C6D58(Obj801C6D58 *arg0) {
    Task801C6D58 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C6B00;
}

void func_801C6D94(Obj801C52C0 *arg0) {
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

void func_801C6E54(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C6D94;
}

void func_801C6EA8(MsnObj *arg0) {
    MsnWatch *w;
    MsnRec *rec;
    MsnActor *a;
    s32 kind;

    w = (MsnWatch *)arg0->unk38;
    rec = &((MsnScript *)&D_8019FAB8)->unk0[w->unk2];
    kind = rec->unk0;
    if (kind == 3) {
    done:
        arg0->unk2C = NULL;
        if (func_8006D45C(arg0) != 0) {
            func_8008A0B0(w->unk3, w->unk4, w->unk6, w->unk8, w->unk9);
        }
    } else if (kind == 1) {
        a = &((MsnScript *)&D_8019FAB8)->unk2C00[rec->unk1];
        if ((w->unk0 == kind && a->unk40 != 0xFF) || a->unk160 < w->unk0 - 1) {
            goto done;
        }
    }
}

void func_801C6F8C(Obj801C6D58 *arg0) {
    Task801C6D58 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C6EA8;
}

void func_801C6FC8(MsnMine *arg0) {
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
            e = func_80086854(0, arg0, D_801C8518);
            e->unk10 = 5;
            e->unkBC = 200;
            e->unkBA = 200;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C70EC(Obj801C6870 *arg0) {
    arg0->unkA += 0x80;
}

void func_801C7100(MsnMine *arg0) {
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

void func_801C732C(MsnMine *arg0) {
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
                    func_801C7438(arg0, &s, &b, &b, 0);
                }
            }
            a++;
        } while (--i != 0);
    }
}

s32 func_801C7438(MsnMine *arg0, MsnShot *arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4) {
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
            func_80086854(0, &v, D_801C851C);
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
            t->unk0 = func_801C6FC8;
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

void func_801C75F0(Obj801C75F0 *arg0) {
    Sub801C75F0 *task;
    u16 n;

    task = func_80073674(8);
    arg0->unk14 = task;
    task->unk4 = func_801C7438;
    switch (arg0->unk23) {
    case 1:
        arg0->unk14->unk0 = func_801C70EC;
        break;
    case 2:
        arg0->unk14->unk0 = func_801C7100;
        arg0->unk14->unkC = (u32)&D_80198B08[arg0->unk28];
        break;
    case 3:
        arg0->unk14->unk0 = func_801C732C;
        n = arg0->unk28;
        arg0->unk14->unkC = (u32)(n * n) >> 4;
        arg0->unk14->unk8 = rand() & 0x1F;
        break;
    }
    arg0->unk14->unk9 = 0;
}

s32 func_801C7704(MsnPanel *arg0, s32 arg1) {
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
            func_80086854(0, &v, D_801C8520);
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

s32 func_801C7844(s32 arg0, s32 arg1) {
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

void func_801C788C(Obj801C788C *arg0) {
    Task801C788C *task;

    if (func_801C7844(arg0->unk22, arg0->unk24) != 0 && func_801C7844(arg0->unk2A, arg0->unk2C) != 0) {
        task = func_80073674(4);
        arg0->unk14 = task;
        task->unk4 = func_801C7704;
        return;
    }
    arg0->unk6 = -1;
}

void func_801C7900(MsnMine *arg0) {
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
            e = func_80086854(0, arg0, D_801C8524);
            e->unk10 = 5;
            e->unkBC = 200;
            e->unkBA = 200;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C7A24(Obj801C7A24 *arg0) {
    Task801C7A24 *task;

    task = func_80073674(1);
    arg0->unk14 = task;
    task->unk0 = func_801C7900;
    arg0->unk14->unk8 = rand() & 7;
}

void func_801C7A70(MsnEmitter *arg0) {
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
                func_80086598(0, &fx, D_801C8528, D_801C852C, arg0, (MsnVec *)&arg0->unk8, &v, 0x37, 30000);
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
                    func_800898A4(&fx, D_801C8530, D_801C8534, arg0, &v, (MsnVec *)&arg0->unk8, 6);
                }
                break;
            case 4:
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                func_80086598(0, &fx, D_801C8538, D_801C853C, arg0, (MsnVec *)&arg0->unk8, &v, 0x3B, 30000);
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

void func_801C7F48(Obj801C788C *arg0) {
    Task801C788C *task;
    u8 id;

    task = func_80073674(4);
    arg0->unk14 = task;
    task->unk0 = func_801C7A70;
    id = arg0->unk28;
    if (id == 0xFF) {
        arg0->unk14->unk8 = -1;
        return;
    }
    arg0->unk14->unk8 = func_80014D78(id);
}

void func_801C7FB4(MsnNode *arg0) {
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

void func_801C82D0(Obj801C788C *arg0) {
    Task801C788C *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C7FB4;
}

/* Counts the nodes (all 0x200) whose kind's unk6 is arg0. */
s32 func_801C830C(s32 arg0) {
    MsnNode *n;
    s32 i;
    s32 c;

    n = gMsnNodes;
    i = 0x200;
    c = 0;
    do {
        if (gMsnKinds[n->unk6].unk6 == arg0) {
            c++;
        }
        i--;
        n++;
    } while (i != 0);
    return c;
}

void func_801C8360(void) {
    D_801C8540 += 0x12C;
}

void func_801C8380(void) {
    s32 temp;

    temp = func_801C830C(0x15);
    D_801C8544 = temp + func_801C830C(0x16);
}

/* A score: adds D_801C8540 to arg0; takes off arg1 1000 for each kind-0x15/0x16 node beyond D_801C8544's count. */
void func_801C83C0(s32 *arg0, s32 *arg1) {
    s32 k;

    *arg0 += D_801C8540;
    k = func_801C830C(0x15);
    D_801C8544 = D_801C8544 - (k + func_801C830C(0x16));
    *arg1 -= D_801C8544 * 1000;
}

void func_801C8450(void) {
}

void func_801C8458(void) {
    func_8008A80C();
}
