#include "common.h"
#include "mission.h"
#include "fdat162.h"

void func_801C8580(Elem801C8580 *arg0, s32 arg1) {
    s32 count;
    u16 *idx;

    count = arg0->unk26;
    idx = arg0->unk28 + 1;
    do {
        arg0->unk2C->unk10 = arg1;
        if (arg1 == 4) {
            arg0->unk38->unk6 = 0;
        }
        arg0 = &D_801D4488[*idx++];
        count--;
    } while (count != 0);
}

/* A lift's handler (FDAT_002's func_801C5EF8 without the area's message): 0x8100, a hit by kind 2 while it is not
   waiting, calls the lift unless the area has a message; 0x8200 calls it, 0x8201 sends it down: a lift that has not
   gone its whole way leaves rest and starts (func_801C8580). */
s32 func_801C85D0(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...) {
    MsnArea *a;
    s32 n;

    switch (arg1) {
    case 0x8100:
        if (arg0->unk2C->unk10 < 4) {
            if (((*arg2)->unkC & 7) != 2) {
                return 0;
            }
            if (arg0->unk38->unk6 != 0) {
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
            a = &((MsnArea *)D_801D4488)[*arg0->unk28];
            a->unk30 &= ~0x100;
            func_801C8580((Elem801C8580 *)arg0, n);
        }
        return 1;
    }
    return 0;
}

/* A lift's player check (FDAT_002's func_801C6014 for two players): is either actor in its box (func_80012794)? */
s32 func_801C86E8(MsnLift *arg0) {
    s32 r;

    if (func_80012794(&arg0->unk22.unk0, arg0->unk16, arg0->unk18, 0, &gMsnActors[0].unk8, gMsnActors[0].unk28,
                      gMsnActors[0].unk2A) != 0) {
        r = 1;
    } else {
        r = func_80012794(&arg0->unk22.unk0, arg0->unk16, arg0->unk18, 0, &gMsnActors[1].unk8, gMsnActors[1].unk28,
                          gMsnActors[1].unk2A) != 0;
    }
    return r;
}

s32 func_801C8798(MsnArea *arg0, s32 arg1) {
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
            D_801C8D24 = v;
            func_8001380C(D_801C8D20, t->unk8, k, dir);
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
        func_80071340(arg0);
        if (t->unk10 == 1 || t->unk10 == 4) {
            if (++t->unk11 < t->unk12) {
                return 1;
            }
            t->unk10 += 2;
        } else {
            if (--t->unk11 == 0) {
                t->unk10 = 0;
                D_801D44B8[*arg0->unk28].unk0 |= 0x100;
                return 2;
            }
            if (t->unk11 < t->unk13) {
                return 1;
            }
            if (arg0->unk38->unkA != 0) {
                return 1;
            }
            if (((s32 (*)())func_801C86E8)(t) != 0) {
                func_801C8580(arg0, 1);
            }
        }
        return 1;
    case 3:
        if (arg0->unk38->unkA == 0 && ((s32 (*)())func_801C86E8)(t) == 0) {
            func_801C8580(arg0, 2);
        }
        return 0;
    }
    return 0;
}

void func_801C8A58(MsnArea *arg0) {
    switch (func_801C8798(arg0, arg0->unk38->unk7)) {
    case 1:
        if (arg0->unk38->unk8 != 0) {
            func_8004CDE8(arg0->unk38->unk8, (arg0 - (MsnArea *)D_801D4488) + 0x3000, &arg0->unk2C->unk22, 100, 8000,
                          10000, 0);
        }
        break;
    case 2:
        if (arg0->unk38->unk9 != 0) {
            func_8004CECC(arg0->unk38->unk9, &arg0->unk2C->unk22, 0x78, 0);
        }
        break;
    }
}

void func_801C8B2C(MsnArea *arg0) {
    u8 unused[0x90];
    MsnLift *t;
    s32 w;
    s32 d;
    s32 h;

    t = (MsnLift *)func_800712E0(0x1A);
    arg0->unk2C = t;
    t->unk0 = func_801C8A58;
    t->unk4 = func_801C85D0;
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

void func_801C8C38(MsnArea *arg0) {
    MsnZoneArg *p;
    s32 i;

    i = arg0 - (MsnArea *)D_801D4488;
    if (((u32 *)D_801B4158)[i >> 5] & (1 << (i & 0x1F))) {
        p = (MsnZoneArg *)arg0->unk38;
        func_8004D710((MsnVec *)&arg0->unk18, (MsnVec *)&arg0->unk20, p->unk0, p->unk2, p->unk3, p->unk4, p->unk5, p->unk6);
    }
}

void func_801C8CD0(Obj801B8280 *arg0) {
    s32 unused[0x24];
    Sub801C5550 *task;

    task = func_800712E0(0);
    arg0->unk2C = task;
    task->unk0 = func_801C8C38;
    arg0->unk2C->unk4 = NULL;
}

void func_801C8D18(void) {
}

INCLUDE_RODATA("asm/USA/fdat162/nonmatchings/fdat162", D_801C8460);
