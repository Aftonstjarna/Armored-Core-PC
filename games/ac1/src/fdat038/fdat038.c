#include "common.h"
#include "mission.h"
#include "fdat038.h"

INCLUDE_RODATA("asm/USA/fdat038/nonmatchings/fdat038", D_801C4B40);

void func_801C4CA0(Obj801C52C0 *arg0) {
    Sub8004DE88 v;
    s16 angle;
    s32 ofs;

    angle = func_80075EB4(arg0);
    ofs = 0;
    switch (arg0->unk3C) {
    case 1:
    turn:
        arg0->unk12 = func_800132CC(arg0->unk12, angle, arg0->unk4->unk8);
        func_80014728(arg0->unk12 + ofs, &v);
        func_80014338(&v, 0x3E8, &arg0->unkCC);
        break;
    case 2:
        angle += 0x200;
        goto turn;
    case 3:
        angle -= 0x200;
        goto turn;
    case 6:
        angle += 0x800;
        ofs = 0x800;
        goto turn;
    case 7:
        angle += 0x600;
        ofs = 0x800;
        goto turn;
    case 8:
        angle += 0xA00;
        ofs = 0x800;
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

void func_801C4DD8(MsnActor *arg0, s32 arg1) {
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
        func_801C51A8(arg0, 5);
        m = arg0->unk41;
    }
    arg0->unk3C = m;
    func_80078598(arg0);
    func_8007732C(arg0, 0, 0, 0, (MsnVec *)&arg0->unkCC, func_801C4CA0);
}

/* An actor's aim at its link (as FDAT_014's func_801C4CB0, muzzle 2 and a wider cast): a hit sets the motion's aim to
   the hit's angles and returns 1; otherwise clears it and returns 0. */
s32 func_801C4EDC(MsnActor *arg0) {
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

/* An actor's attack step (unk58): dying, its burst and the explosion; otherwise, with its aim on the link
   (func_801C4EDC) and the pause over, now and then fires: a pair of shots to both sides (after a single, or at random;
   then a long pause) or a single (a short pause), with the burst marks. */
void func_801C4FD0(MsnActor *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C6438) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (func_801C4EDC(arg0) != 0) {
        if (arg0->unk3F != 0) {
            goto wait;
        }
        if (func_800781E8(arg0) != 0 && !(rand() & 7)) {
            if (arg0->unk3E != 0 || !(rand() & 7)) {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20, D_801C645C, 2,
                              0, 1, 0, -300, arg0->unk48, 2, 3, 0, 300, arg0->unk48);
                arg0->unk3F = (rand() & 0xF) + 60;
                arg0->unk3E = 0;
            } else {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, D_801C647C, 1,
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

/* A walker's message handler (unk54): 5 stops it and mirrors its stance (unk41 1-8: 6, 8, 7, 5, 4, 1, 3, 2); 0 beyond
   5000 from its target (func_80073714) starts move 1, nearer one picked from D_801C649C's weights (func_80014DFC, 0:
   none). The closing dead test of arg1 keeps it live to the end, as retail's registers show (jump2 deletes the branch). */
s32 func_801C51A8(MsnActor *arg0, s32 arg1, ...) {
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
            k = func_80014DFC(10, D_801C649C, 1);
            if (k != 0) {
                func_800759A4(arg0, D_801C64A8[k], &D_80039C78);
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

/* A hit callback: an actor at full strength takes the hit (func_80075418, 0x28) and drops to mode 0; either way it
   picks a side at random (unk3E). */
void func_801C52E0(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    arg0->unk3E = rand() & 1;
}

void func_801C5344(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4DD8;
    arg0->unk54 = func_801C51A8;
    arg0->unk58 = func_801C4FD0;
    arg0->unk5C = func_801C52E0;
    arg0->unk64.unk18 = 0;
    arg0->unk41 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

s32 func_801C53E0(MsnActor *arg0) {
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

void func_801C54BC(MsnActor *arg0) {
    u16 a;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C64B4) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk64.unk18 == 0 && func_801C53E0(arg0) != 0) {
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

s32 func_801C5620(MsnActor *arg0, s32 arg1, ...) {
    arg0->unk64.unk18 = -1;
    if (func_80073714(arg0, arg0->unkFC) != -1) {
        arg0->unk64.unk18 = 0;
    }
    return 0;
}

void func_801C5670(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x14, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C56C4(Obj801C4C94 *arg0) {
    arg0->unk36 = 2;
    arg0->unk54 = func_801C5620;
    arg0->unk58 = func_801C54BC;
    arg0->unk5C = func_801C5670;
    arg0->unk50 = NULL;
    arg0->unk2C = 0x7FFF;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    func_8004E98C(&arg0->unk64, 0, 0, 0);
}

void func_801C5744(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C5794(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C5744(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C58B0(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C5900(MsnArea *arg0, s32 arg1) {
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
            D_801C64FC = v;
            func_8001380C(D_801C64F8, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C58B0)(t) != 0) {
                func_801C5744(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C58B0)(t) == 0) {
            func_801C5744(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C5BC0(MsnArea *arg0) {
    switch (func_801C5900(arg0, arg0->unk38->unk7)) {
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

void func_801C5C94(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C5BC0;
    t->unk4 = func_801C5794;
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

void func_801C5DA0(Obj801C52C0_fdat000 *arg0) {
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

void func_801C5E60(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C5DA0;
}

void func_801C5EB4(MsnNode *arg0) {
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

void func_801C61D0(Obj801C61D0 *arg0) {
    Sub801C61D0 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C5EB4;
}

void func_801C620C(void) {
}

s32 func_801C6214(s32 arg0) {
    if (D_8019F528 == 0) {
        switch (arg0) {
        case 1:
            if (D_801C6508 == 0) {
                return 0;
            }
            if (func_80052338() == 0) {
                break;
            }
            func_800529F0(0, 0, 0x68);
            func_8004C318(0x80);
            return 1;
        case 2:
            func_800529F0(0, 0, 0x7A);
            func_800529F0(0, 0, 0x1E);
            func_800529F0(0, 0, 0x7B);
            D_801D3C20->unk6 = D_801D3C60->unk6 = 0x66;
            D_801D3A20->unk6 = D_801D3AE0->unk6 = 0;
            D_801C6504 = 1;
            return 1;
        default:
            return 0;
        }
    }
    return 0;
}

void func_801C6314(void) {
    func_8008A80C();
    if (D_8019F528 == 0) {
        if (D_801C6500 == 0xDC) {
            func_800529F0(0, 0, 0x4F);
        }
        if (D_801C6504 != 0 && func_80052338() != 0) {
            func_8008A778(0xF78, 0x100, 0x95);
            D_801C6504 = 0;
            D_801C6508 = 1;
        }
        if (D_8019F52C == 0x528) {
            func_800529F0(0, 0, 0x50);
        }
        if (D_801C6500 < 0xFFFF) {
            D_801C6500++;
        }
    }
}

void func_801C63EC(Obj801C52C0 *arg0) {
    if (arg0->unk160 == 0) {
        D_801C650C += 0x12C;
    }
}

void func_801C641C(s32 *arg0) {
    *arg0 += D_801C650C;
}
