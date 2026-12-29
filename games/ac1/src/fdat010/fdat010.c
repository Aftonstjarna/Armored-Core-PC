#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#include "host/achievements.h"
#endif
#include "mission.h"
#include "fdat010.h"

void func_801C4C94(Obj801C4C94 *arg0) {
    if (arg0->unk41 == arg0->unk3C) {
        func_8004CC30(0x8F, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0xBB8, 0xDAC, 0);
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

/* A bot's state callback (unk50): unless it is busy (unk36 bit 4: it keeps unk3C), 0 stands (func_80076578), 1 and 2
   walk (func_800766E0, with func_801C4C94 at the end), 3 replays its motion (func_8007790C); the state is kept in unk3C. */
void func_801C4D30(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 1:
        func_800766E0(arg0, 1, 1, 0, 0, NULL, (void (*)())func_801C4C94);
        break;
    case 2:
        func_800766E0(arg0, 2, 1, 0, 0, NULL, (void (*)())func_801C4C94);
        break;
    case 0:
        func_80076578(arg0, 0, 1, D_80076014);
        break;
    case 3:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, (MsnVec *)&arg0->unkCC, -1, D_800764C4);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

void func_801C4E58(Obj801C4C94 *arg0) {
    u8 state;

    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C65DC) != 0) {
            func_80078E1C(arg0);
        }
    } else {
        state = arg0->unk3C;
        if (state == 0 || state == 3) {
            arg0->unk7C = 0;
            arg0->unk76 = rand() & 0xFFF;
            arg0->unk78 = rand() & 0xFFF;
            arg0->unk7A = rand() & 0xFFF;
            return;
        }
        arg0->unk7C = -1;
    }
}

void func_801C4EFC(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(100) - 50;
    vec.unk4 = func_80014D78(100) - 50;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

INCLUDE_RODATA("asm/USA/fdat010/nonmatchings/fdat010", D_801C4B40);

/* A bot's message handler (unk54): 5 swaps its stance (unk41 1 and 2); 1, 2 and 0x8100 nothing; others, while it is
   free (unk42 1), move by the distance to its target (func_80073714): beyond 2500 move 1, within 1000 move 2,
   between them one picked from 30 (0-1: 1, 2-3: 2, 4-5: 0; else none). 0x8100 comes first: its body follows the
   dispatch, so the test branches to the default. */
s32 func_801C4F60(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u8 m;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        switch (arg0->unk41) {
        case 1:
            m = 2;
            break;
        case 2:
            m = 1;
            break;
        default:
            return 0;
        }
        arg0->unk41 = m;
        break;
    case 1:
    case 2:
        return 0;
    default:
        if (arg0->unk42 == 1) {
            if (d > 2500) {
                func_801C4EFC((uptr)arg0, 1);
            } else if (d < 1000) {
                func_801C4EFC((uptr)arg0, 2);
            } else {
                switch (func_80014D78(30)) {
                case 0:
                case 1:
                    func_801C4EFC((uptr)arg0, 1);
                    break;
                case 2:
                case 3:
                    func_801C4EFC((uptr)arg0, 2);
                    break;
                case 4:
                case 5:
                    func_801C4EFC((uptr)arg0, 0);
                    break;
                }
            }
        }
        break;
    }
    return 0;
}

/* A hit callback: at full strength the hit is handed to func_80075418 and the actor stops (unk3C 0, unk36 bit 4); a
   shot with knock-back starts motion 1 (func_8007790C) with the shot's kind mapped by func_80075750. The vector it
   scales by 64 is never set. */
void func_801C50AC(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 10, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        arg0->unk3C = 3;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        v.unk0 <<= 6;
        v.unk2 <<= 6;
        v.unk4 <<= 6;
        func_8007790C(arg0, 1, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

/* Starts an actor: mode 2, its state, message, death and hit callbacks, motion cleared, mode 1, strength x4, the
   clock; tells the message callback 0 and the state callback its state, and takes the default aim. */
void func_801C5190(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4D30;
    arg0->unk54 = func_801C4F60;
    arg0->unk58 = func_801C4E58;
    arg0->unk5C = func_801C50AC;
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

void func_801C5268(Elem801C5EA8 *arg0, s32 arg1) {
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

s32 func_801C52B8(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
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
            func_801C5268(arg0, n);
        }
        return 1;
    }
    return 0;
}

void func_801C53D4(Obj801C4EB8 *arg0) {
    func_80012794(&arg0->unk22, arg0->unk16, arg0->unk18, 0, D_801A26C0, D_801A26E0, D_801A26E2);
}

s32 func_801C5424(MsnArea *arg0, s32 arg1) {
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
            D_801C6604 = v;
            func_8001380C(D_801C6600, t->unk8, k, dir);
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
            if (((s32 (*)())func_801C53D4)(t) != 0) {
                func_801C5268(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C53D4)(t) == 0) {
            func_801C5268(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C56E4(MsnArea *arg0) {
    switch (func_801C5424(arg0, arg0->unk38->unk7)) {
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

void func_801C57B8(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_80072120(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C56E4;
    t->unk4 = func_801C52B8;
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

#ifdef AC_NATIVE
void func_801C5B1C(Obj801C5B1C *arg0);

static void f010_check_generator_ach(void) {
    MsnArea *a = (MsnArea *)D_801D0B68;
    s32 total = 0, destroyed = 0, i;
    for (i = 0; i < (s32)D_801E8B6C; i++, a++) {
        if (a->unk3D != 0xFF && D_8019F51C->unk60[a->unk3D] == func_801C5B1C && a->unk1E == 8) {
            total++;
            if (a->unk6 == -1 || (a->unk38 != NULL && ((MsnTrig *)a->unk38)->unk0 == 0xFFFF)) {
                destroyed++;
            }
        }
    }
    if (total > 0) {
        Host_AchOnWorkerGeneratorProgress(destroyed, total);
    }
}
#endif

s32 func_801C58C4(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
#ifdef AC_NATIVE
            if (((MsnArea *)arg0)->unk1E == 8) {
                f010_check_generator_ach();
            }
#endif
            if (t->unk4 != 0) {
                func_8004CE44(t->unk4, &arg0->unk10, t->unk5, 0);
            }
            if (t->unk3 != 0) {
                D_801C6608.unk11 = D_801C660C.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C6608.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C6608);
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

void func_801C5B1C(Obj801C5B1C *arg0) {
    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk4 = func_801C58C4;
}

void func_801C5B58(Obj801C52C0 *arg0) {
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

void func_801C5C18(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C5B58;
}

s32 func_801C5C6C(Obj801C5B1C *arg0, s32 arg1, Elem801C5C6C * __ptr32 *arg2, ...) {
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

void func_801C5D04(Obj801C5B1C *arg0) {
    s32 unused[36];

    arg0->unk2C = func_80072120(0);
    arg0->unk2C->unk4 = func_801C5C6C;
}

void func_801C5D40(MsnObj *arg0) {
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

void func_801C5E68(Obj801C5B1C *arg0) {
    Sub801C5B1C *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C5D40;
}

void func_801C5EA4(MsnArea *arg0) {
    MsnZoneArg *p;
    s32 i;

    i = arg0 - (MsnArea *)D_801D0B68;
    if (((u32 *)D_801AC860)[i >> 5] & (1 << (i & 0x1F))) {
        p = (MsnZoneArg *)arg0->unk38;
        func_8004D610((MsnVec *)&arg0->unk18, (MsnVec *)&arg0->unk20, p->unk0, p->unk2, p->unk3, p->unk4, p->unk5, p->unk6);
    }
}

void func_801C5F3C(Obj801C5B1C *arg0) {
    s32 unused[36];
    Sub801C5B1C *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C5EA4;
    arg0->unk2C->unk4 = 0;
}

void func_801C5F84(Obj801C5F84 *arg0) {
    arg0->unk8 += 0x10;
}

void func_801C5F98(Obj801C5F98 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C5F84;
}

/* An emitter's task step: every unk28 frames (unless stopped) it fires along its rotation (func_80014774) by its kind:
   0 a fast shot with its trail, 1/3 a burst, 2 a spray (speed 0x80, written as the others' scale), 4 a flare, 5 a beam
   (the visible kinds only while on screen), 6 unk26 sparks scattered around it. */
void func_801C5FD4(MsnEmitter *arg0) {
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
                func_80086598(0, &fx, D_801C6610, D_801C6614, arg0, (MsnVec *)&arg0->unk8, &v, 0x37, 30000);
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
                    func_800898A4(&fx, D_801C6618, D_801C661C, arg0, &v, (MsnVec *)&arg0->unk8, 6);
                }
                break;
            case 4:
                v.unk0 = (arg0->unk24 * v.unk0) >> 12;
                v.unk2 = (arg0->unk24 * v.unk2) >> 12;
                v.unk4 = (arg0->unk24 * v.unk4) >> 12;
                func_80086598(0, &fx, D_801C6620, D_801C6624, arg0, (MsnVec *)&arg0->unk8, &v, 0x3B, 30000);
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

void func_801C64AC(Obj801C5F98 *arg0) {
    Sub801C5F98 *task;

    task = func_80073674(4);
    arg0->unk14 = task;
    task->unk0 = func_801C5FD4;
    if (arg0->unk28 == 0xFF) {
        arg0->unk14->unk8 = -1;
    } else {
        arg0->unk14->unk8 = func_80014D78(arg0->unk28);
    }
}

void func_801C6518(void) {
}

void func_801C6520(void) {
    func_8008A80C();
}

/* A score: takes 12000 off arg1 when a free-standing area of a kind whose unk60 callback is func_801C5B1C is left. */
void func_801C6540(s32 *arg0, s32 *arg1) {
    MsnArea *a;
    s32 i;

    a = (MsnArea *)D_801D0B68;
    for (i = D_801E8B6C; --i != -1; a++) {
        if (a->unk6 == -1 && a->unk3D != 0xFF && D_8019F51C->unk60[a->unk3D] == func_801C5B1C) {
            *arg1 -= 12000;
            return;
        }
    }
}
