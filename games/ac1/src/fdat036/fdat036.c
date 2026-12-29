#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat036.h"

INCLUDE_RODATA("asm/USA/fdat036/nonmatchings/fdat036", D_801C4B40);

void func_801C4DBC(MsnActor *arg0, s32 arg1) {
    s32 m;
    s32 k;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_800767D8(arg0, 1, 1, 0, 1, D_801C729C, D_800760DC);
        break;
    case 2:
        func_800767D8(arg0, 2, 1, 0, 1, D_801C729C, D_800760DC);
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

s32 func_801C4FAC(MsnActor *arg0) {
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

void func_801C5094(Obj801C52C0 *arg0) {
    Sub801C4E00 *sub;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C72A0) != 0) {
            func_80078E1C(arg0);
        }
    } else if (arg0->unk3F != 0 && arg0->unk3E == 0) {
        arg0->unk3F--;
    } else if (rand() < 0x290 && (rand() < 0xCCD || func_801C4FAC(arg0) != 0)) {
        sub = arg0->unk0;
        func_80077B78(arg0, 0x27, sub->unk1C, sub->unk20, D_801C72C4, 1, 0);
        arg0->unk148 = 0xF;
        arg0->unk14A[0] = 0xC8;
        arg0->unk14A[1] = 0x3C;
        arg0->unk15C = 0x100;
        arg0->unk14A[2] = 0;
        arg0->unk3F = 5;
    }
}

void func_801C51A4(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(500) - 250;
    vec.unk4 = func_80014D78(500) - 250;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

s32 func_801C5208(MsnActor *arg0, s32 arg1, ...) {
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
                func_801C51A4((uptr)arg0, 1);
            } else if (d < 500) {
                func_801C51A4((uptr)arg0, 2);
            } else {
                if (arg0->unk41 >= 3 && arg0->unk41 < 5) {
                    r = rand() & 7;
                } else {
                    r = rand() & 0x3F;
                }
            pick:
                switch (r) {
                case 0 ... 5:
                    func_801C51A4((uptr)arg0, 1);
                    break;
                case 6 ... 7:
                    func_801C51A4((uptr)arg0, 2);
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
                    func_801C51A4((uptr)arg0, 3);
                    break;
                case 20 ... 23:
                    func_801C51A4((uptr)arg0, 4);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

void func_801C5404(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5458(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4DBC;
    arg0->unk54 = func_801C5208;
    arg0->unk58 = func_801C5094;
    arg0->unk5C = func_801C5404;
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

/* A walker's step: turns (func_80075FC0), then by its mode (unk3C 1-6) thrusts along its heading turned by 0, 90, -90,
   360, 270 or 450 degrees (5/64 of the step, capped at 3200), in mode 7 coasts out its knock-back (unkD2 frames, then
   flag 0x10 cleared), else lets func_800143B8 slow it; then the state callback once the move is done. */
void func_801C5500(MsnActor *arg0) {
    MsnVec v;
    s16 d;
    s32 spd;

    func_80075FC0(arg0);
    switch (arg0->unk3C) {
    case 1:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * 5) >> 6;
        d = arg0->unkD0 + ((v.unk4 * 5) >> 6);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (spd > 3200) {
            arg0->unkCC = (s16)arg0->unkCC * 3200 / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * 3200 / spd;
        }
        break;
    case 2:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 3:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 6:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 5:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 7:
        if (arg0->unkD2 == 0) {
            arg0->unk36 &= 0xFFEF;
        } else {
            arg0->unkD2--;
        }
        goto thrust;
    default:
        func_800143B8(&arg0->unkCC, 0x140, 3200, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C56F8(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 0:
        func_8007732C(arg0, 0, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 1:
        func_8007732C(arg0, 1, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 2:
        func_8007732C(arg0, 2, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 3:
        func_8007732C(arg0, 3, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 4:
        func_8007732C(arg0, 4, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 5:
        func_8007732C(arg0, 5, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    case 6:
        func_8007732C(arg0, 6, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C5500);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* An actor's aim at its link (muzzle 1/6, a cast of 8000): a hit sets the motion's aim to the hit's angles and returns
   1; otherwise clears it and returns 0. */
s32 func_801C57F0(MsnActor *arg0) {
    MsnHit hit;
    MsnVec a;

    if (func_800745D0(arg0, &a, 1, 6, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 0, arg0->unk36, 8000, -0x400, 0x200, -0x200, 0x200, &hit)
                != 0
            && (hit.unk10.unk6 & 2)) {
            arg0->unk64.unk12 = hit.unk18.unk0;
            arg0->unk64.unk14 = -hit.unk18.unk2;
            return 1;
        }
    }
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

/* A bot's attack step (unk58): dying, its death burst (func_800754D0); otherwise one time in a hundred a cast at its
   link (func_80073C2C, 10000) that hits fires a pair of shots (func_80077B78, D_801C7308) from muzzles 2/3 and 4/5
   spread by 0x100 either way; then with its pause over and its aim on the link (func_801C57F0) it starts a burst of 6
   one time in fifty, or fires one shot of the burst (D_801C7328) and flashes, pausing 10 frames after the last. */
void func_801C58D4(MsnBot *arg0) {
    MsnHit hit;
    MsnVec a;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0((Obj801C52C0 *)arg0, D_801C72E4) != 0) {
            func_80078E1C((Obj801C52C0 *)arg0);
        }
        return;
    }
    if (rand() < 0x148 && func_800745D0(arg0, &a, 0, 7, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 10000, -800, 800, -500, 500, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        func_80077B78(arg0, 0x17, arg0->unk0->unk1E, arg0->unk0->unk21, D_801C7308, 1, 2, 3, 0, -0x100, arg0->unk48);
        func_80077B78(arg0, 0x17, arg0->unk0->unk1E, arg0->unk0->unk21, D_801C7308, 1, 4, 5, 0, 0x100, arg0->unk48);
        arg0->unk15C = 0x80;
    }
    if (arg0->unk3F == 0) {
        if (func_801C57F0((MsnActor *)arg0) != 0) {
            if (arg0->unk3E == 0) {
                if (rand() < 0x290) {
                    arg0->unk3E = 6;
                }
            } else {
                func_80077B78(arg0, 0x27, arg0->unk0->unk1C, arg0->unk0->unk20, D_801C7328, 1, 0);
                arg0->unk148 = 0xF;
                arg0->unk14A = 0xB4;
                arg0->unk14B = 0xA0;
                arg0->unk14C = 0x8C;
                arg0->unk15C = 0x40;
                if (arg0->unk3E-- == 0) {
                    arg0->unk3F = 10;
                }
            }
        }
    } else {
        arg0->unk3F--;
    }
}

void func_801C5B38(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(100) - 50;
    vec.unk4 = func_80014D78(100) - 50;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

/* An actor's message handler (unk54). 0x8100: nothing; 5: stops (knock-back cleared) and mirrors its state 1-6 (to
   7 minus it); 1, 2: one time in three a move 1 or 6 (even odds); others, unless busy (unk42 not 1): far from its link
   (over 6000) it moves in (1) one time in five, near (under 3000) it backs off (6) one time in five, else a random
   move from a roll of 80 (func_801C5B38). Always 0. */
s32 func_801C5B9C(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u8 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        arg0->unkD0 = 0;
        arg0->unkCE = 0;
        arg0->unkCC = 0;
        switch (arg0->unk41) {
        case 1:
            k = 6;
            break;
        case 2:
            k = 5;
            break;
        case 3:
            k = 4;
            break;
        case 6:
            k = 1;
            break;
        case 4:
            k = 3;
            break;
        case 5:
            k = 2;
            break;
        default:
            return 0;
        }
        arg0->unk41 = k;
        break;
    case 1 ... 2:
        if (rand() < 0x2A3E) {
            if (rand() < 0x4000) {
                func_801C5B38((uptr)arg0, 1);
            } else {
                func_801C5B38((uptr)arg0, 6);
            }
        }
        break;
    default:
        if (arg0->unk42 == 1) {
            if (d > 6000) {
                if (rand() < 0x199A) {
                    func_801C5B38((uptr)arg0, 1);
                    break;
                }
            } else if (d < 3000) {
                if (rand() < 0x199A) {
                    func_801C5B38((uptr)arg0, 6);
                    break;
                }
            }
            switch (func_80014D78(80)) {
            case 0 ... 5:
                func_801C5B38((uptr)arg0, 1);
                break;
            case 6 ... 7:
                func_801C5B38((uptr)arg0, 2);
                break;
            case 8 ... 9:
                func_801C5B38((uptr)arg0, 3);
                break;
            case 10 ... 11:
                func_801C5B38((uptr)arg0, 6);
                break;
            case 16 ... 17:
                func_801C5B38((uptr)arg0, 4);
                break;
            case 18 ... 19:
                func_801C5B38((uptr)arg0, 5);
                break;
            }
        }
        break;
    }
    return 0;
}

void func_801C5DA8(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        arg0->unkD2 = func_80075750(arg0, arg4);
        arg0->unk64.unk0 = 0;
    }
}

void func_801C5E90(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C56F8;
    arg0->unk54 = func_801C5B9C;
    arg0->unk58 = func_801C58D4;
    arg0->unk5C = func_801C5DA8;
    arg0->unk64.unk0 = 0;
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

void func_801C5F68(Obj801C4C94 *arg0) {
    arg0->unk36 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

/* A hover's motion step (func_800775B8's end callback): its lift (unkCE) rises or falls 12 a frame toward the ground
   below it (func_80075BC0), within 128; by its state it turns toward its target (func_80075EB4; 3 turned about, 4 and 5
   a quarter either way) and drifts half its heading's step, held to 256 (SquareRoot0), or slows (func_800143B8); at the
   motion's end (func_8004F024) its state callback. */
void func_801C5F98(MsnActor *arg0) {
    MsnVec v;
    s32 h;
    s32 n;

    func_80075BC0(arg0, &v);
    if (v.unk2 <= 0) {
        arg0->unkCE -= 12;
        if ((s16)arg0->unkCE < -0x80) {
            *(s16 *)&arg0->unkCE = -0x80;
        }
    } else {
        arg0->unkCE += 12;
        if ((s16)arg0->unkCE > 0x80) {
            arg0->unkCE = 0x80;
        }
    }
    h = func_80075EB4(arg0);
    switch (arg0->unk3C) {
    case 2:
    turn:
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, h, ((MsnActorDef *)arg0->unk4)->unk8);
        func_80014728(arg0->unk10.unk2, &v);
        v.unk0 >>= 1;
        v.unk4 >>= 1;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        n = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (n > 0x10000) {
            n = SquareRoot0(n);
            arg0->unkCC = ((s16)arg0->unkCC << 8) / n;
            arg0->unkD0 = ((s16)arg0->unkD0 << 8) / n;
        }
        break;
    case 3:
        h += 0x800;
        goto turn;
    case 4:
        h += 0x400;
        goto turn;
    case 5:
        h -= 0x400;
        goto turn;
    default:
        func_800143B8((MsnVec *)&arg0->unkCC, 0x19, 0x100, (MsnVec *)&arg0->unkCC);
        break;
    }
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C61AC(Obj801C52C0 *arg0, u8 arg1) {
    u8 saved;

    saved = arg1;
    if (arg0->unk36 & 0x10) {
        saved = arg0->unk3C;
    }
    D_801A5DC8 = 0;
    func_800775B8(arg0, 0, 1, 0, &arg0->unkCC, func_801C5F98);
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = saved;
    }
}

void func_801C6238(Obj801C52C0 *arg0) {
    func_80078598(arg0);
}

void func_801C6258(Obj801C52C0 *arg0) {
    s32 s;
    s32 sum;
    s32 t;

    func_801C6238(arg0);
    arg0->unk148 = 0xF;
    arg0->unkFC += 0x40;
    arg0->unkFE += 0x30;
    s = rsin(arg0->unkFC);
    sum = s + rsin(arg0->unkFE) + 0x2000;
    t = sum >> 2;
    LoadAverageCol(D_801C7348, D_801C734C, t, 0x1000 - t, arg0->unk14A);
    func_80056B54(arg0, &arg0->unk8, 0, arg0->unk16, 0xFFFF, D_801C734C, sum >> 4);
}

void func_801C6320(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = -func_80014D78(1000);
    func_800759A4(arg0, arg1, &vec);
}

void func_801C6390(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D78(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C63F8(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D78(1000);
    func_80075A54(arg0, arg1, &vec);
}

/* A bot's message handler (unk54): beyond 7000 from its target (func_80073714) it walks (func_801C6320, 2); nearer, a
   move picked at random from 64 (most of them nothing); 5 and 0x8100 do nothing. */
s32 func_801C6460(uptr arg0, s32 arg1, ...) {
    s32 d;

    d = func_80073714((MsnActor *)arg0, 0x7FFFFFFF);
    if (arg1 == 5 || arg1 == 0x8100) {
        return 0;
    }
    if (d > 7000) {
        func_801C6320(arg0, 2);
        return 0;
    }
    switch (rand() & 0x3F) {
    case 0:
    case 1:
    case 2:
        func_801C6320(arg0, 2);
        break;
    case 3:
        func_801C6320(arg0, 3);
        break;
    case 4:
    case 5:
        func_801C6390(arg0, 2);
        return 0;
    case 6:
    case 7:
        func_801C63F8(arg0, 2);
        return 0;
    case 8:
        func_801C6390(arg0, 3);
        return 0;
    case 11:
        func_801C63F8(arg0, 3);
        return 0;
    case 12:
        func_801C6320(arg0, 4);
        break;
    case 13:
        func_801C6320(arg0, 5);
        break;
    case 14:
        func_801C6320(arg0, 1);
        break;
    }
    return 0;
}

void func_801C6594(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk38 = 0x10;
    arg0->unk50 = func_801C61AC;
    arg0->unk54 = func_801C6460;
    arg0->unk58 = func_801C6238;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C6618(Obj801C52C0 *arg0) {
    func_801C6594((Obj801C4C94 *)arg0);
    arg0->unk58 = func_801C6258;
    arg0->unkFC = rand() & 0xFFF;
    arg0->unkFE = rand() & 0xFFF;
}

void func_801C6664(Obj801C4C94 *arg0) {
    func_801C6594(arg0);
}

void func_801C6684(Obj801C4C94 *arg0) {
    func_801C6594(arg0);
}

void func_801C66A4(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C66F4(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C66A4(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C6810(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C6860(MsnArea *arg0, s32 arg1) {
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
            D_801C7354 = v;
            func_8001380C(D_801C7350, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C6810)(t) != 0) {
                func_801C66A4(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C6810)(t) == 0) {
            func_801C66A4(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C6B20(MsnArea *arg0) {
    switch (func_801C6860(arg0, arg0->unk38->unk7)) {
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

void func_801C6BF4(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C6B20;
    t->unk4 = func_801C66F4;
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

s32 func_801C6D00(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C7358.unk11 = D_801C735C.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C7358.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C7358);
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

void func_801C6F58(Obj801C52C0 *arg0) {
    Task801C6254 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C6D00;
}

void func_801C6F94(Obj801C52C0_fdat000 *arg0) {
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

void func_801C7054(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C6F94;
}

void func_801C70A8(void) {
}

void func_801C70B0(void) {
    func_80056C6C(0x240, 0x180, 1, 0x20, 3, 0x40, 0x40);
}

/* A mission's frame step: func_8008C2FC(0) once; its clock D_801C7364 runs once started, clearing bit 6 of records 5
   and 6's unk4[8] at 0x528; at stage 1 with the clock running, func_80052338 moves it to stage 2 with
   func_8004DB18(5); then func_8008A80C. */
void func_801C70F0(void) {
    if (D_801C7360 == 0) {
        func_8008C2FC(0);
        D_801C7360 = 1;
    }
    if (D_801C7364 != 0) {
        if (D_801C7364 == 0x528) {
            ((u16 *)D_8019FAB8.unk0[5].unk4)[8] &= ~0x40;
            ((u16 *)D_8019FAB8.unk0[6].unk4)[8] &= ~0x40;
        }
        D_801C7364++;
    }
    if (D_801C7368 == 1 && D_801C7364 != 0 && func_80052338() != 0) {
        func_8004DB18(5);
        D_801C7368 = 2;
    }
    func_8008A80C();
}

s32 func_801C71D8(s32 arg0) {
    Sub801C71D8 *p;

    if (D_8019F528 == 0) {
        switch (arg0) {
        case 0:
            if (D_801C7364 != 0) {
                return 1;
            }
            if (D_801D3214->unk10 == 0) {
                func_8004CFC8(0x4F, 0x78);
                func_800529F0(0, 0, 0x3B);
                p = D_801D3220;
                D_801D3260->unk6 = 0x66;
                p->unk6 = 0x66;
                D_801C7364 = 1;
                return 1;
            }
            return 0;
        case 1:
            D_801C7368 = arg0;
            break;
        }
    }
    return 1;
}
