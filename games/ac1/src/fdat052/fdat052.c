#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat052.h"

void func_801C5918(Obj801C5454 *arg0) {
    arg0->unk36 = 0x102;
    arg0->unk108 = &D_801CD8E8;
    func_801CC9A8(arg0);
}

INCLUDE_RODATA("asm/USA/fdat052/nonmatchings/fdat052", D_801C4B40);

void func_801C5948(MsnActor *arg0) {
    MsnVec v;
    MsnVec unused; /* retail's frame has 8 bytes here nothing touches */
    MsnRideStep *st;
    MsnTarget *t;
    u8 *tbl;
    s32 spd;
    s32 clb;
    s32 q;

    if (arg0->unk40 != 0xFF) {
        t = func_8006D4BC(1);
        if (t != NULL) {
            arg0->unk2E = t->unkC.unk2;
        } else {
            arg0->unk2E = 0x7FFF;
        }
        arg0->unk8.unk2 += 50;
        if (arg0->unk8.unk2 >= (s16)arg0->unk2C) {
            arg0->unk40 = 0;
        }
        if (func_800754D0((void *)arg0, D_801CDF0C) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801CDE2C[++arg0->unk42];
        arg0->unk44 = st->unk8;
        if (st->unkB != 0xFF) {
            switch (D_8019F518) {
            case 6:
                tbl = D_801CDF34;
                break;
            case 8:
                tbl = D_801CDF38;
                break;
            case 21:
                tbl = D_801CDF3C;
                break;
            case 26:
                tbl = D_801CDF40;
                break;
            case 36:
                tbl = D_801CDF44;
                break;
            default:
                tbl = D_801CDF30;
                break;
            }
            func_800529F0(0, 0, tbl[st->unkB]);
        }
        if (st->unkE != 0) {
            func_8004D178(st->unkE, 0, 0x7F, 0x7F, 0);
        }
    } else {
        st = &D_801CDE2C[arg0->unk42];
    }
    func_80014728(arg0->unk10.unk2, &v);
    spd = (st[-1].unk4 - st->unk4) * (u16)arg0->unk44 / st->unk8 + st->unk4;
    arg0->unk8.unk0 += (v.unk0 * spd) >> 12;
    arg0->unk8.unk4 += (v.unk4 * spd) >> 12;
    q = (st[-1].unk2 - st->unk2) * (u16)arg0->unk44 / st->unk8;
    clb = st->unk2 + q;
    arg0->unk8.unk2 += clb;
    arg0->unk10.unk6 = func_8006E6B4(arg0->unk10.unk6, &arg0->unk8);
    func_8004CC30(0x85, (u8 *)D_801A5DC0 + 0x1000, &arg0->unk8, (st[-1].unkC - st->unkC) * (u16)arg0->unk44 / st->unk8 + st->unkC,
                  13000, 14000, (st[-1].unkD - st->unkD) * (u16)arg0->unk44 / st->unk8 + st->unkD);
    D_801A5DC8_v = 1;
    t = func_80075030(arg0, 0x1800);
    if (t != NULL) {
        arg0->unk2C = t->unkC.unk2;
        arg0->unk30 = t->unk4 - (MsnArea *)D_801D0B68;
    } else {
        arg0->unk2C = 0x7FFF;
        arg0->unk30 = -1;
    }
    D_801A5DC8_v = 0;
    switch (st->unkF) {
    case 0:
        func_8004E98C((void *)&arg0->unk64, 0, 0, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 1:
        func_8004E98C((void *)&arg0->unk64, 1, 1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 2:
        func_8004E98C((void *)&arg0->unk64, 1, -1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 3:
        func_8004E98C((void *)&arg0->unk64, 2, 1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004D178(0x86, (s32)((u8 *)D_801A5DC0 + 0x1100), 0x7F, 0x7F, 0);
        }
        break;
    case 4:
        func_8004E98C((void *)&arg0->unk64, 2, -1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004D178(0x86, (s32)((u8 *)D_801A5DC0 + 0x1100), 0x7F, 0x7F, 0);
        }
        break;
    }
    switch (st->unkA) {
    case 0:
        gMsnActors[0].unk8.unk0 = arg0->unk8.unk0;
        *(s16 *)&arg0->unk108 = gMsnActors[0].unk8.unk2 = arg0->unk8.unk2;
        gMsnActors[0].unk8.unk4 = arg0->unk8.unk4;
        gMsnActors[0].unk10.unk6 = arg0->unk10.unk6;
        break;
    case 1:
        gMsnActors[0].unk8.unk0 = arg0->unk8.unk0;
        gMsnActors[0].unk8.unk4 = arg0->unk8.unk4;
        gMsnActors[0].unk32 = 0;
        gMsnActors[0].unk36 = 1;
        arg0->unkCE += 0x100;
        gMsnActors[0].unk8.unk2 = *(s16 *)&arg0->unk108 += (s16)arg0->unkCE >> 6;
        break;
    case 2:
        gMsnActors[0].unk41 = 0x4B;
        D_8019F524[0] &= ~0x2400;
        D_801987D8[0] &= 0xFFFE;
        *(MsnVec *)&gMsnActors[0].unkCC = *(MsnVec *)&arg0->unkCC;
        D_8019F52A = 0xFFFE;
        break;
    case 9:
        if ((u16)(arg0->unk8.unk0 + 32000) > 64000 || (u16)(arg0->unk8.unk4 + 32000) > 64000) {
            func_80078E1C((void *)arg0);
        }
        break;
    }
    arg0->unk44--;
}

void func_801C5F4C(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (D_8019F52A == 0xFFFF) {
        arg0->unk160 += arg4;
        return;
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0xC8, -1);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5FC8(MsnActor *arg0) {
    arg0->unk36 = 1;
    arg0->unk58 = func_801C5948;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C5F4C;
    arg0->unk42 = 0;
    arg0->unk44 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
    gMsnActors[0].unk32 = 1;
    gMsnActors[0].unk41 = 0;
    D_8019F52A = 0xFFFF;
    gMsnActors[0].unk10.unk2 = arg0->unk10.unk2;
    D_801987D8_r[0].unk0 |= 1;
    D_801987D8_r[0].unk14 = gMsnActors[0].unk8;
    D_8019F524[0] |= 0x2400;
    *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
}

Obj801C5454 *func_801C60E0(u8 *arg0) {
    Obj801C5454 *obj;

    if (arg0 >= (u8 *)&D_8019FB68) {
        obj = func_80078A2C(arg0);
        if (obj != NULL) {
            func_80078B14(obj, arg0);
            obj->unk36 = 2;
            return obj;
        }
    }
    return NULL;
}

/* FDAT_022's func_801C60B0 in FDAT_052 (path table D_801CDF48_p): FDAT_004's carrier plus a loop that lets its group's
   actors fall to the drop height and hands each one to its landing handler. `g` takes the drop height after the compare
   (`c`) is made, so the compare reads the load's register and the store and the handler's argument read the copy (a1); the
   dead `g = 0` before the loop makes the copy outlive cse2's block, so CSE keeps it canonical instead of folding it back. */
void func_801C614C(MsnActor *arg0) {
    MsnVec v;
    MsnVec unused[2]; /* retail's frame has 16 bytes here nothing touches */
    MsnPathStep *st;
    MsnTarget *t;
    MsnRec *r;
    MsnActor *a;
    MsnActor *b;
    s32 n;
    s32 spd;
    s32 clb;
    s32 q;
    s32 g;

    if (arg0->unkFC != 0) {
        arg0->unkFC--;
        return;
    }
    g = 0;
    n = arg0->unkFF;
    r = &D_8019FAB8.unk0[arg0->unkFE];
    while (--n != -1) {
        if (r->unk0 == 1) {
            a = &gMsnActors[r->unk1];
            if (a->unk58 == NULL) {
                s32 h;
                s32 c;

                a->unk8.unk2 += (s16)a->unkCE >> 6;
                h = *(s16 *)&arg0->unk108;
                c = a->unk8.unk2 < h;
                g = h;
                if (!c) {
                    if (a->unk100 == 0) {
                        a->unk8.unk2 = g;
                    }
                    r++;
                    ((MsnKindProcs *)D_8019F51C)->unk20[a->unk8.unk6](a, g);
                    ((u8 *)&arg0->unk108)[3]++;
                    continue;
                }
                a->unkCE += 0x100;
            }
        }
        r++;
    }
    if (arg0->unk40 != 0xFF) {
        t = func_8006D4BC(1);
        if (t != NULL) {
            arg0->unk2E = t->unkC.unk2;
        } else {
            arg0->unk2E = 0x7FFF;
        }
        arg0->unk8.unk2 += 50;
        if (arg0->unk8.unk2 >= (s16)arg0->unk2C) {
            arg0->unk40 = 0;
        }
        if (func_800754D0(arg0, (MsnDeath *)D_801CE000) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801CDF48_p[++arg0->unk42];
        arg0->unk44 = st->unk8;
    } else {
        st = &D_801CDF48_p[arg0->unk42];
    }
    func_80014728(arg0->unk10.unk2, &v);
    spd = (st[-1].unk4 - st->unk4) * (u16)arg0->unk44 / st->unk8 + st->unk4;
    arg0->unk8.unk0 += (v.unk0 * spd) >> 12;
    arg0->unk8.unk4 += (v.unk4 * spd) >> 12;
    q = (st[-1].unk2 - st->unk2) * (u16)arg0->unk44 / st->unk8;
    clb = st->unk2 + q;
    arg0->unk8.unk2 += clb;
    arg0->unk10.unk6 = func_8006E6B4(arg0->unk10.unk6, &arg0->unk8);
    func_8004CC30(0x85, (u8 *)D_801A5DC0 + 0x1000, (Sub801C7410 *)&arg0->unk8, (st[-1].unkB - st->unkB) * (u16)arg0->unk44 / st->unk8 + st->unkB,
                  13000, 14000, (st[-1].unkC - st->unkC) * (u16)arg0->unk44 / st->unk8 + st->unkC);
    D_801A5DC8_v = 1;
    t = func_80075030(arg0, 0x1800);
    if (t != NULL) {
        arg0->unk2C = t->unkC.unk2;
        arg0->unk30 = t->unk4 - (MsnArea *)D_801D0B68;
    } else {
        arg0->unk2C = 0x7FFF;
        arg0->unk30 = -1;
    }
    D_801A5DC8_v = 0;
    switch (st->unkD) {
    case 0:
        func_8004E98C((void *)&arg0->unk64, 0, 0, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 1:
        func_8004E98C((void *)&arg0->unk64, 1, 1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 2:
        func_8004E98C((void *)&arg0->unk64, 1, -1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 3:
        func_8004E98C((void *)&arg0->unk64, 2, 1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004CC30(0x86, (u8 *)D_801A5DC0 + 0x1100, (Sub801C7410 *)&arg0->unk8, 0x7F, 13000, 14000, 0);
        }
        break;
    case 4:
        func_8004E98C((void *)&arg0->unk64, 2, -1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004CC30(0x86, (u8 *)D_801A5DC0 + 0x1100, (Sub801C7410 *)&arg0->unk8, 0x7F, 13000, 14000, 0);
        }
        break;
    }
    switch (st->unkA) {
    case 1:
        if (((u8 *)&arg0->unk108)[2] != arg0->unkFF && (u16)arg0->unk44 == 2) {
            s32 h;

            h = arg0->unk2C;
            *(s16 *)&arg0->unk108 = h;
            if (b->unk100 == 1) {
                *(s16 *)&arg0->unk108 = h - 2000;
            }
            b = (MsnActor *)func_801C60E0((u8 *)&D_8019FAB8.unk0[arg0->unkFE + ((u8 *)&arg0->unk108)[2]]);
            b->unk8.unk0 = arg0->unk8.unk0;
            b->unk8.unk2 = arg0->unk8.unk2;
            b->unk8.unk4 = arg0->unk8.unk4;
            b->unk10.unk6 = arg0->unk10.unk6;
            b->unkCE = 0;
            arg0->unk44 = 0x14;
            ((u8 *)&arg0->unk108)[2]++;
        }
        break;
    case 9:
        if ((u16)(arg0->unk8.unk0 + 32000) > 64000 || (u16)(arg0->unk8.unk4 + 32000) > 64000) {
            func_80078E1C((void *)arg0);
        }
        break;
    }
    arg0->unk44--;
}

void func_801C6760(MsnBot *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (D_801CDF48_p[arg0->unk42].unkA == 9 && arg0->unk10A == arg0->unk10B && arg0->unk160 == 0) {
        func_80075418((MsnActor *)arg0, arg1, arg4, 0xC8, -1);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C67F4(Obj801C67F4 *arg0) {
    arg0->unk36 = 2;
    arg0->unk58 = func_801C614C;
    arg0->unk50 = 0;
    arg0->unk54 = 0;
    arg0->unk5C = func_801C6760;
    arg0->unk42 = 0;
    arg0->unk44 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
    arg0->unk10B = 0;
    arg0->unk10A = 0;
}

void func_801C6864(Obj801C6864 *arg0) {
    arg0->unk36 = 2;
    arg0->unk108 = &D_801CE024;
    func_801CD89C(arg0);
}

s32 func_801C6894(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801CE568.unk11 = D_801CE56C.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801CE568.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801CE568);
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

void func_801C6AEC(Obj801C6864 *arg0) {
    Sub801C6AEC *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C6894;
}

void func_801C6B28(MsnObj *arg0) {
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

void func_801C6C50(Obj801C6864 *arg0) {
    Sub801C6AEC *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C6B28;
}

void func_801C6C8C(Obj801C5F00 *arg0) {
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

void func_801C6CF0(Obj801C5F00 *arg0) {
    u8 num;
    s32 count;
    Elem801C90C0 *elem;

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

void func_801C6D68(Obj801C6D68 *arg0) {
    Sub801C6D68 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C6C8C;
        break;
    case 1:
        task->unk0 = func_801C6CF0;
        break;
    }
}

void func_801C6DD4(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6EB4(Obj801C6D68 *arg0) {
    Sub801C6D68 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6DD4;
}

void func_801C6EF0(MsnNode *arg0) {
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

void func_801C720C(Obj801C6D68 *arg0) {
    Sub801C6D68 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6EF0;
}

void func_801C7248(void) {
}

void func_801C7250(void) {
    D_801AC80C = 0;
    func_80078B14(&D_8019FB68.unk2CC0, (u8 *)&D_8019FB68);
    D_8019F51C->unk20[D_8019FB68.unk2CC0.unk8.unk6](&D_8019FB68.unk2CC0);
}

/* A mission's frame step: its clock D_801CE578 to 0x1000 into the timer (func_8008A798); a player hold of 0xFFFE is let go
   with D_801AC80C; while D_8019F528 is 0, music 0x75 once the player is free and 0xA0 once record 10 is met. */
void func_801C72B4(void) {
    s32 n;

    n = D_801CE578;
    if (n < 0x1000) {
        D_801CE578 = n + 1;
        func_8008A798(n);
    }
    if (D_8019F52A_a[0] == 0xFFFE) {
        D_8019F52A_a[0] = 0;
        D_801AC80C = 1;
    }
    if (D_8019F528 == 0) {
        if (D_801CE574 == 0 && D_8019F52A_a[0] == 0) {
            func_800529F0(0, 0, 0x75);
            D_801CE574 = 1;
        }
        if (D_801CE570 == 0 && D_8019FAB8.unk0[10].unk0 == 1) {
            func_800529F0(0, 0, 0xA0);
            D_801CE570 = 1;
        }
    }
}

void func_801C73A8(s32 *arg0) {
    if (D_801D17AE == -1 && D_801D17EE == D_801D17AE && D_801D182E == D_801D17EE && D_801D186E == D_801D182E) {
        *arg0 += 500;
    }
}

void func_801C7410(Obj801C6864 *arg0) {
    if (!(arg0->unk148 & 0xF)) {
        func_8004CE44(arg0->unk108->unk3A, &arg0->unk8, 0x64, -0x50);
        return;
    }
    func_8004CC30(arg0->unk108->unk3B, D_801A5DC0->unk1000, &arg0->unk8, 0x64, 0x1F40, 0x2710, -0x30);
}

void func_801C7490(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk148 &= 0xFFF0;
    arg0->unk15C &= ~arg1->unk38;
}

void func_801C74B8(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk148 |= 0xF;
    if (arg0->unk15C & arg1->unk38) {
        arg0->unk15C &= ~arg1->unk38;
        arg0->unk14A = 0x3C;
        arg0->unk14B = 0x28;
        arg0->unk14C = 0x14;
    } else {
        arg0->unk15C |= arg1->unk38;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xA0;
        arg0->unk14C = 0x8C;
    }
}

void func_801C7524(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk2D;
}

void func_801C7540(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk2D);
}

void func_801C7560(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C |= 1 << arg1->unk6;
}

void func_801C757C(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk6;
}

void func_801C7598(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk6);
}

void func_801C75B8(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk9;
}

void func_801C75D4(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk9);
}

void func_801C75F4(Obj801C6864 *arg0, s32 arg1) {
    if (arg0->unk3D != 0xB0) {
        func_8004DE88(&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 7;
        arg0->unkCC.unk4 <<= 7;
    }
    arg0->unk15C = 0;
    func_800775B8(arg0, arg1, 1, 0x200, &arg0->unkCC, func_801C7B14);
    arg0->unk3C = 0x41;
    arg0->unk41 = 0x41;
}

void func_801C7690(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4) {
    MsnVec v;
    s32 unused[2];
    MsnVec r;
    MsnVec out;
    MsnVec w;
    s32 x;
    s32 z;
    s32 n;

    func_80076548(arg0, 0x10, func_801C7848);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        arg0->unk64.unkC = arg2;
    }
    x = (s16)arg4[0] >> 6;
    v.unk0 = x;
    z = (s16)arg4[2] >> 6;
    v.unk4 = z;
    v.unk2 = SquareRoot0(x * x + z * z) >> 1;
    n = func_8004E06C(&v, &r, arg0->unk64.unk6, arg0->unk64.unk8, arg0->unk64.unk4);
    v = r;
    w.unk0 = arg0->unk8.unk0 + r.unk0;
    w.unk2 = arg0->unk8.unk2 + r.unk2;
    w.unk4 = arg0->unk8.unk4 + r.unk4;
    if (func_80074800(arg0, &w, &v, 0) != 0) {
        if (v.unk2 <= 0) {
            r.unk2 = 0;
        }
        v = r;
    }
    func_800749A0(arg0, &arg0->unk8, &out, &r);
    func_8004DFF8(&arg0->unk64, n, &r);
}

void func_801C7848(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s16 d;
    s32 spd;
    u8 *p;

    def = arg0->unk108;
    func_80075FC0(arg0);
    switch (arg0->unk3C) {
    case 1:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * def->unk1E) >> 12;
        d = arg0->unkD0 + ((v.unk4 * def->unk1E) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (def->unk20 < spd) {
            arg0->unkCC = (s16)arg0->unkCC * def->unk20 / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * def->unk20 / spd;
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
    case 7:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 8:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 5:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    default:
        spd = func_800143B8(&arg0->unkCC, def->unk1E, def->unk20, &arg0->unkCC);
        break;
    }
    arg0->unk122 = func_80013390(arg0->unk122, spd, 0x200);
    if (spd != 0 && arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        if (def->unk2F != 0) {
            p = &def->unk30[(D_801A5DC4 % def->unk2F) * 2];
            func_80078250(arg0, p[0], p[1], 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, D_801A5DC0->unk1000 + 0xF00);
        }
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C7B14(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s16 n;
    u16 t;
    s32 lo;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    func_800784F8(arg0, 0x190, 0xA0, 0x1F4);
    if (arg0->unk3C == 0x81) {
        n = arg0->unkD2;
        if (n != 0) {
            arg0->unkD2 = n - 1;
            goto rise;
        }
        arg0->unk36 &= 0xFFEF;
    }
    func_80075FC0(arg0);
    if (arg0->unk3C != 0x4B) {
        func_80075BC0(arg0, &v);
        if (v.unk2 < 0) {
            arg0->unkCE = -def->unk16 + arg0->unkCE;
            func_801C7410(arg0);
            func_801C74B8(arg0, def);
            goto low;
        }
    }
rise:
    t = arg0->unkCE + 0x100;
    arg0->unkCE = t;
    if ((s16)t >= 0x2581) {
        arg0->unkCE = 0x2580;
    }
    func_801C7490(arg0, def);
low:
    lo = -def->unk18;
    if ((s16)arg0->unkCE < lo) {
        arg0->unkCE = lo;
    }
    k = def->unk1A;
    lim = def->unk1C;
    switch (arg0->unk3C) {
    case 0x41:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * k) >> 12;
        d = arg0->unkD0 + ((v.unk4 * k) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (lim < spd) {
            arg0->unkCC = (s16)arg0->unkCC * lim / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
        }
        break;
    case 0x42:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 0x43:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 0x44:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 0x45:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 0x46:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 0x47:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 0x48:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    default:
        func_800143B8(&arg0->unkCC, k >> 2, lim, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C7E00(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    s32 h;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    if (arg0->unk3C != 0x20) {
        arg0->unk36 &= 0xFFEF;
    }
    func_80075FC0(arg0);
    func_801C7410(arg0);
    func_801C74B8(arg0, def);
    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        h = 0xA0;
        func_80078250(arg0, def->unk30[0], def->unk30[1], 0, h, (rand() & 0x7F) + 0x12C, 0x42, D_801A5DC0->unk1000 + 0xF00);
        func_80078250(arg0, def->unk30[2], def->unk30[3], 0, h, (rand() & 0x7F) + 0x12C, -1, NULL);
    } else {
        func_8007832C(arg0, def->unk30[0], def->unk30[1]);
        func_8007832C(arg0, def->unk30[2], def->unk30[3]);
    }
    k = def->unk1E;
    lim = def->unk20;
    switch (arg0->unk3C) {
    case 0x30:
        func_80014728(arg0->unk10.unk2, &v);
    thrust:
        arg0->unkCC += (v.unk0 * k) >> 12;
        d = arg0->unkD0 + ((v.unk4 * k) >> 12);
        arg0->unkD0 = d;
        spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
        if (lim < spd) {
            arg0->unkCC = (s16)arg0->unkCC * lim / spd;
            arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
        }
        break;
    case 0x31:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto thrust;
    case 0x32:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto thrust;
    case 0x35:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto thrust;
    case 0x36:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto thrust;
    case 0x37:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto thrust;
    case 0x33:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto thrust;
    case 0x34:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto thrust;
    case 0x38:
        func_800143B8(&arg0->unkCC, k, lim, &arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C8104(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2) {
    MsnVec r[2];
    MsnVec m[2];
    MsnVec p;
    MsnVec q;
    MsnVec v;
    s32 col[1];
    s32 dist;
    MsnVec *pos;
    MsnActor *hit;
    s32 n;

    if (arg1->unk42 & 0x8000) {
        col[0] = 0xFA581C4A;
        dist = arg1->unk42 & 0xFFF;
        func_80014728(arg0->unk10.unk2, &v);
        pos = &arg0->unk8;
        p.unk0 = arg0->unk8.unk0 + ((v.unk0 * dist) >> 12);
        p.unk4 = arg0->unk8.unk4 + ((v.unk4 * dist) >> 12);
        p.unk2 = arg0->unk8.unk2;
        hit = func_8006D5BC(arg0, pos, dist, arg0->unk64.unk8);
        n = 10;
        if (hit != NULL && hit >= gMsnActors && hit <= &gMsnActors[15]) {
            v.unk2 = (hit->unk8.unk2 - (hit->unk64.unk8 >> 1)) - (arg0->unk8.unk2 - (arg0->unk64.unk8 >> 1));
            q.unk0 = hit->unk8.unk0 - (v.unk0 >> 1);
            q.unk4 = hit->unk8.unk4 - (v.unk4 >> 1);
            q.unk2 = hit->unk8.unk2 - (arg0->unk64.unk8 >> 1);
            func_800835E8(arg0, hit, arg2, &v, pos);
            func_800873F8(hit, &q, 0x14, 0x14, n, 1);
            func_800869F0(0, &q, 0x1F4, 6, col);
        }
    } else if (func_800745D0(arg0, r, arg1->unk2C, arg1->unk2D, 2, 0, 1) != 0) {
        m[0].unk0 = (arg0->unk10C.unk0 + r[0].unk0) >> 1;
        m[0].unk2 = (arg0->unk10C.unk2 + r[0].unk2) >> 1;
        m[0].unk4 = (arg0->unk10C.unk4 + r[0].unk4) >> 1;
        m[1].unk0 = (arg0->unk114.unk0 + r[1].unk0) >> 1;
        m[1].unk2 = (arg0->unk114.unk2 + r[1].unk2) >> 1;
        m[1].unk4 = (arg0->unk114.unk4 + r[1].unk4) >> 1;
        func_8007A334(arg0, m, arg2);
        func_8007A334(arg0, r, arg2);
        arg0->unk10C = r[0];
        arg0->unk114 = r[1];
    }
}

void func_801C83F4(MsnActor *arg0) {
    MsnDef *def;
    u32 f;
    s32 m;

    def = arg0->unk108;
    func_80075FC0(arg0);
    if ((u32)(arg0->unk64.unkA - 3) < 9) {
        func_801C7410(arg0);
        func_801C74B8(arg0, def);
    } else {
        func_801C7490(arg0, def);
    }
    f = arg0->unk64.unkA;
    if (f < 0x15) {
        if ((s16)f == 8) {
            func_8004CE44(def->unk4A, &arg0->unk8, 0x78, 0);
        }
        func_801C7524(arg0, def);
    } else {
        func_801C7540(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk46 < m && m < def->unk47) {
        func_801C8104(arg0, def, &def->unk3C);
    } else if (m == def->unk46) {
        func_800745D0(arg0, &arg0->unk10C, def->unk2C, def->unk2D, 2, 0, 1);
    } else if (m >= def->unk47) {
        if (arg0->unk41 != 0) {
            arg0->unk64.unk2 = 1;
            arg0->unk36 &= 0xFFEF;
            func_8007A0E4(arg0);
        }
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C85A8(MsnActor *arg0) {
    MsnDef *def;
    MsnVec v;
    MsnBurst b;
    u16 t;
    s32 lo;
    u32 f;
    s32 m;
    s32 k;
    s32 lim;
    s16 d;
    s32 spd;

    def = arg0->unk108;
    func_80075FC0(arg0);
    func_800784F8(arg0, 0x190, 0xA0, 0x1F4);
    func_80075BC0(arg0, &v);
    if (v.unk2 < 0) {
        arg0->unkCE -= def->unk16 * 4;
        func_801C74B8(arg0, def);
    } else {
        t = arg0->unkCE + 0x100;
        arg0->unkCE = t;
        if ((s16)t >= 0x2581) {
            arg0->unkCE = 0x2580;
        }
        func_801C7490(arg0, def);
    }
    lo = -def->unk18;
    if ((s16)arg0->unkCE < lo) {
        arg0->unkCE = lo;
    }
    f = arg0->unk64.unkA;
    if (f < 0xB) {
        if ((s16)f == 5) {
            func_8004CE44(def->unk4A, &arg0->unk8, 0x78, 0);
        }
        func_801C7524(arg0, def);
    } else {
        func_8007A0E4(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk48 < m && m < def->unk49) {
        b = def->unk3C;
        b.unk2 *= 4;
        func_801C8104(arg0, def, &b);
    } else if (m == def->unk48) {
        func_800745D0(arg0, &arg0->unk10C, def->unk2C, def->unk2D, 2, 0, 1);
    }
    k = def->unk1A;
    lim = def->unk1C;
    func_80014728(arg0->unk10.unk2, &v);
    arg0->unkCC += (v.unk0 * k) >> 12;
    d = arg0->unkD0 + ((v.unk4 * k) >> 12);
    arg0->unkD0 = d;
    spd = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + d * d);
    if (lim < spd) {
        arg0->unkCC = (s16)arg0->unkCC * lim / spd;
        arg0->unkD0 = (s16)arg0->unkD0 * lim / spd;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_801C8884(MsnActor *arg0) {
    s32 heading;
    u16 v;
    s32 a;
    u16 w;
    s32 b;

    heading = func_80075FC0(arg0) & 0xFFF;
    if (arg0->unk10.unk2 != heading) {
        func_8004CC30(0xD, D_801A5DC0->unk1000 + 0x300, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
    }
    v = arg0->unkCC;
    a = (s16)v;
    if (a < 0) {
        a = -a;
    }
    arg0->unkCE = 0;
    if (a < 0x201) {
        arg0->unkCC = 0;
    } else {
        arg0->unkCC = v - ((s16)v >> 3);
    }
    w = arg0->unkD0;
    b = (s16)w;
    if (b < 0) {
        b = -b;
    }
    if (b < 0x201) {
        arg0->unkD0 = 0;
    } else {
        arg0->unkD0 = w - ((s16)w >> 3);
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

s32 func_801C898C(MsnNode *arg0, s32 arg1) {
    if (arg0->unk28 == arg1) {
        return 1;
    }
    if (arg0->unk29 == arg1) {
        return 1;
    }
    if (*(u16 *)&arg0->unk28 == 0) {
        return 0;
    }
    if (arg0->unk28 != 0 && func_801C898C(&gMsnNodes[arg0->unk28], arg1)) {
        return 1;
    }
    if (arg0->unk29 != 0 && func_801C898C(&gMsnNodes[arg0->unk29], arg1)) {
        return 1;
    }
    return 0;
}

s32 func_801C8A5C(MsnNode *arg0, s32 arg1, s32 arg2) {
    s32 a;
    s32 b;

    if (*(u16 *)&arg0->unk28 == 0) {
        return 9999;
    }
    if (arg0->unk28 == arg1) {
        return arg2;
    }
    if (arg0->unk29 == arg1) {
        return arg2;
    }
    arg2++;
    if (arg0->unk28 != 0) {
        a = func_801C8A5C(&gMsnNodes[arg0->unk28], arg1, arg2);
    } else {
        a = 9999;
    }
    if (arg0->unk29 != 0) {
        b = func_801C8A5C(&gMsnNodes[arg0->unk29], arg1, arg2);
    } else {
        b = 9999;
    }
    if (a <= b) {
        return a;
    }
    return b;
}

void func_801C8B6C(MsnActor *arg0, s32 arg1, u32 *arg2) {
    MsnNode *n;
    MsnNode *m;
    MsnNode *best;
    s32 bestD;
    s32 i;
    u8 group;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d;
    u16 bit;

    m = gMsnNodes;
    best = NULL;
    bestD = 0x7FFFFFFF;
    n = gMsnNodes;
    group = arg0->unkFE;
    for (i = 0; i < 0x200; n++, i++, m++) {
        if (n->unk6 != -1 && n->unk2A == group && gMsnKinds[n->unk6].unk6 == 0xF8 &&
            (i == arg1 || func_801C898C(m, arg1))) {
            dx = (m->unk0 - arg0->unk8.unk0) >> 2;
            dy = (n->unk2 - arg0->unk8.unk2) >> 2;
            dz = (n->unk4 - arg0->unk8.unk4) >> 2;
            d = dx * dx + dy * dy + dz * dz;
            bit = n->unkE;
            if (!(arg2[(s16)bit >> 5] & (1 << (bit & 0x1F)))) {
                d += 0x40000000;
            }
            if (d < bestD) {
                best = n;
                bestD = d;
            }
        }
    }
    if (best != NULL) {
        arg0->unk126 = best - gMsnNodes;
    } else {
        arg0->unk126 = -1;
    }
}

s32 func_801C8D34(MsnActor *arg0, s32 arg1) {
    u32 bits[16];
    MsnNode *nodes;
    MsnNode *n;
    MsnNode *best;
    s32 bestS;
    s32 i;
    u16 cur;
    u8 group;
    u8 kind;
    u16 bit;
    s32 s;

    best = NULL;
    bestS = -1;
    nodes = gMsnNodes;
    cur = arg0->unk124;
    group = arg0->unkFE;
    if (arg0->unk124 != -1 && arg0->unk126 != -1 && gMsnNodes[arg0->unk124].unk2D == 1) {
        best = &nodes[arg0->unk124];
        goto check;
    }
    i = 0;
    n = nodes;
    do {
        if (n->unk6 != -1 && n->unk2A == group && (kind = n->unk2C) != 0 && gMsnKinds[n->unk6].unk6 == 0xF8) {
            switch (kind) {
            case 1:
                s = (arg0->unk160 << 8) / arg0->unk162 - n->unk2E;
                s = 0x100 - abs(s);
                break;
            case 3:
                s = n->unk2E;
                if (i == (s16)cur) {
                    s += n->unk2F;
                }
                s = func_80014D78(s);
                break;
            }
            if (bestS < s) {
                best = n;
                bestS = s;
            }
        }
        i++;
        n++;
    } while (i < 0x200);
    if (best != NULL) {
        arg0->unk124 = best - gMsnNodes;
    check:
        if (arg0->unk8.unk0 >= best->unk0 + (best->unk22 << 8) && best->unk0 + (best->unk25 << 8) >= arg0->unk8.unk0 &&
            arg0->unk8.unk2 >= best->unk2 + (best->unk23 << 8) - 8 && best->unk2 + (best->unk26 << 8) >= arg0->unk8.unk2 &&
            arg0->unk8.unk4 >= best->unk4 + (best->unk24 << 8) && best->unk4 + (best->unk27 << 8) >= arg0->unk8.unk4) {
            arg0->unk126 = -1;
            return 0;
        }
        func_8006E780(bits, &D_801D0B68[arg0->unk10.unk6]);
        if ((s16)cur == arg0->unk124) {
            goto held;
        }
    pick:
        func_801C8B6C(arg0, arg0->unk124, bits);
        if (arg0->unk126 != -1) {
            arg0->unk42 = gMsnNodes[arg0->unk126].unk2B;
            arg0->unk44 = func_80073904();
        }
        return 1;
    held:
        if (arg0->unk126 == -1) {
            goto pick;
        }
        bit = gMsnNodes[arg0->unk126].unkE;
        if (!(bits[(s16)bit >> 5] & (1 << (bit & 0x1F)))) {
            goto pick;
        }
        return 1;
    }
    arg0->unk124 = -1;
    return 0;
}

void func_801C90C0(Obj801C52C0 *arg0, s32 arg1) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, &D_80039C78);
    } else {
        func_80075B08(arg0, arg1, &D_80198B08[arg0->unk126]);
    }
}

void func_801C9120(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_80075A90(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801C917C(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801C91D8(MsnActor *arg0, u32 arg1) {
    MsnVec v;

    if (arg1 < 9) {
        if (arg0->unk3D == 0xB0) {
            func_801C90C0(arg0, 0x38);
            return;
        }
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801C9120(arg0, 0x41, &v);
            return;
        }
        v.unk0 = func_80014D78(0x1F4) - 0xFA;
        v.unk4 = func_80014D78(0x1F4) - 0xFA;
        v.unk2 = 0;
        func_801C917C(arg0, arg1, &v);
        return;
    }
    if ((u32)(arg1 - 0x30) < 8) {
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801C9120(arg0, 0x41, &v);
            return;
        }
        func_801C90C0(arg0, arg1);
        return;
    }
    if (arg0->unk64.unk0 != 0x16) {
        if (arg0->unk3D == 0xC0) {
            if (rand() < 0x2667 || arg0->unkEC != 4) {
                v.unk4 = 0;
                v.unk0 = 0;
                if (arg0->unk48 == NULL || arg0->unkFF == 1) {
                    v.unk2 = arg0->unk2C - func_80014D78(arg0->unkFC) - 0x64;
                } else {
                    v.unk2 = arg0->unk48->unk8.unk2 - func_80014D78(arg0->unkFC) - 0x64;
                }
                func_801C9120(arg0, arg1, &v);
            } else {
                arg0->unk41 = arg1;
            }
        } else {
            v.unk4 = 0;
            v.unk0 = 0;
            if (arg0->unk48 == NULL || arg0->unkFF == 1) {
                v.unk2 = arg0->unk2C - func_80014D78(arg0->unkFC) - 0x64;
            } else {
                v.unk2 = arg0->unk48->unk8.unk2 - func_80014D78(arg0->unkFC) - 0x64;
            }
            func_801C9120(arg0, 0x40, &v);
        }
    }
}

s32 func_801C9418(MsnActor *arg0, s32 arg1, ...) {
    MsnVec v;
    MsnVec *arg2;
    u8 w[8];
    MsnDef *def;
    MsnBand *b;
    MsnBand *a;
    MsnBandHalf *sub;
    MsnNode *n;
    u8 *p;
    u8 *q;
    s32 d;
    s32 c;
    s32 k;
    s32 x;

    def = arg0->unk108;
    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 4:
        if (arg0->unk3C == 0x61 && arg0->unk40 != 0xFF) {
            arg0->unk40 = 0;
        }
        arg0->unkCE = 0;
        arg0->unk3D = 0;
        b = &def->unkD8[arg0->unk42];
        sub = &b->unkE[arg0->unk136];
        goto pick;
    case 1 ... 3:
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, arg1);
#ifdef AC_PIE
            arg0->unk48 = Ps1_PtrWrap(va_arg(ap, MsnActor *));
#else
            arg0->unk48 = va_arg(ap, MsnActor *);
#endif
            va_end(ap);
        }
#else
        arg0->unk48 = ((MsnActor **)&arg1)[1];
#endif
        if (rand() < 0x2667) {
            b = &def->unkD8[arg0->unk42];
            sub = &b->unkE[arg0->unk136];
            goto pick;
        }
        break;
    case 8:
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, arg1);
            arg2 = va_arg(ap, MsnVec *);
            va_end(ap);
        }
#else
        arg2 = ((MsnVec **)&arg1)[1];
#endif
        v.unk0 = (arg2[0].unk0 + arg2[1].unk0) >> 1;
        v.unk4 = (arg2[0].unk4 + arg2[1].unk4) >> 1;
        switch (def->unkCE) {
        case 0x30:
        case 1:
            v.unk2 = arg2[1].unk2 - 1000;
            func_80075B08((Obj801C52C0 *)arg0, def->unkCE, (Elem801C90C0 *)&v);
            break;
        case 0x41:
            v.unk2 = (arg2[0].unk2 + arg2[1].unk2) >> 1;
            func_80075B08((Obj801C52C0 *)arg0, def->unkCE, (Elem801C90C0 *)&v);
            break;
        }
        break;
    case 9:
        n = &gMsnNodes[arg0->unk126];
        if (n->unk28 != 0) {
            if (n->unk29 == 0) {
                arg0->unk126 = n->unk28;
                goto next;
            }
            if (n->unk28 == arg0->unk124) {
                arg0->unk126 = n->unk28;
            next:
                arg0->unk42 = gMsnNodes[arg0->unk126].unk2B;
                arg0->unk44 = func_80073904();
                goto band;
            }
            if (n->unk29 == arg0->unk124) {
                arg0->unk126 = n->unk29;
                goto next;
            }
            x = func_801C8A5C(&gMsnNodes[n->unk28], arg0->unk124, 0);
            if (func_801C8A5C(&gMsnNodes[n->unk29], arg0->unk124, 0) >= x) {
                arg0->unk126 = n->unk28;
            } else {
                arg0->unk126 = n->unk29;
            }
            goto next;
        }
        if (n->unk29 != 0) {
            arg0->unk126 = n->unk29;
            goto next;
        }
        arg0->unk126 = -1;
    case 0:
    band:
        if (arg0->unkFE != 0 && ((s32 (*)())func_801C8D34)(arg0) != 0) {
            b = &def->unkD8[arg0->unk42];
        } else {
            b = &def->unkD8[arg0->unk42];
            if (d >= b->unk4 || func_80073924(arg0->unk44) > b->unkC) {
                p = w;
                q = def->unkCF;
                c = def->unkC8;
                a = def->unkD8;
                do {
                    *p = 0;
                    if (a == b) {
                        if (d < b->unk4) {
                            *p = *q;
                        }
                    } else if (d < a->unk0) {
                        *p = *q;
                    }
                    a++;
                    p++;
                    c--;
                    q++;
                } while (c != 0);
                arg0->unk42 = func_80014DFC(def->unkC8, w, 1);
                arg0->unk44 = func_80073904();
                b = &def->unkD8[arg0->unk42];
            }
        }
        if (d >= b->unk8) {
            arg0->unk136 = 0;
        } else {
            arg0->unk136 = 1;
        }
        sub = &b->unkE[arg0->unk136];
        if (func_80073924(arg0->unk12A) > sub->unkC[arg0->unk130]) {
        pick:
            arg0->unk130 = func_80014DFC(def->unkCA, sub->unk0, 1);
            arg0->unk12A = func_80073904();
        }
        k = func_80014DFC(def->unkCC + 1, def->unk3B8[arg0->unk130], 1);
        if (k != 0) {
            func_801C91D8(arg0, k[def->unk397]);
        }
        if (func_80073924(arg0->unk12C) > def->unk4E[arg0->unk132].unkE * 60) {
            arg0->unk132 = func_80014DFC(def->unk4C, &def->unk4E[0].unkD, 0x28);
            arg0->unk12C = func_80073904();
        }
        break;
    case 5:      /* messages it ignores: one in 5-7 and one at 0x80 or above (retail's */
    case 0x8200: /* compare tree, not a jump table; the exact values left no code) */
        break;
    }
    return 0;
}

s32 func_801C9978(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3) {
    MsnHit hit;
    MsnVec a;
    MsnVec d;
    MsnVec o1;
    MsnVec o2;

    if (func_800745D0(arg0, &a, arg1->unk5, arg1->unk6, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, arg2 & 0xFFFF, arg0->unk36, arg1->unk12, (s16)-arg1->unk14,
                          arg1->unk16, (s16)-arg1->unk18, arg1->unk1A, &hit) != 0 && (hit.unk10.unk6 & 2)) {
            if (arg0->unk133 >= arg1->unk1E) {
                if (arg1->unk0 == 1) {
                    if (arg0->unk134 < arg1->unk1C) {
                        arg0->unk134++;
                    }
                    arg0->unk133 = 0;
                }
            } else {
                arg0->unk133++;
            }
            if (arg1->unk11 != 0) {
                d.unk0 = hit.unk10.unk0 - arg0->unk10C.unk0;
                d.unk2 = hit.unk10.unk2 - arg0->unk10C.unk2;
                d.unk4 = hit.unk10.unk4 - arg0->unk10C.unk4;
                arg0->unk10C = hit.unk10;
                func_80015258(&a, &arg0->unk10, arg3, &hit.unk10, &d, &o1, &o2, arg1->unk11);
            } else {
                o2 = hit.unk18;
            }
            if (arg1->unk0 != 0) {
                arg0->unk64.unk12 = o2.unk0;
                arg0->unk64.unk14 = -o2.unk2;
                arg0->unk64.unk16 = 0;
            } else {
                arg0->unk64.unk12 = o2.unk0;
                arg0->unk64.unk16 = -o2.unk2;
                arg0->unk64.unk14 = 0;
            }
            return 1;
        }
        arg0->unk133 = 0;
        arg0->unk134 = 0;
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

void func_801C9C04(MsnActor *arg0, MsnAttack *arg1) {
    MsnVec seg[2];
    MsnVec r;
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */
    MsnCannon *t;
    MsnDef *def;
    MsnInst *inst;
    MsnModel *model;
    MsnChain *c;
    MsnPart *part;
    s32 hit;
    s32 ok;
    s32 k;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 life;

    t = &D_8008E658[arg1->unk2 & 0xF];
    def = arg0->unk108;
    hit = func_801C9978(arg0, arg1, 0, t->unk0);
    if (def->unk0 != 0
        || (arg0->unk3C == 0x22 && arg0->unk64.unk0 == arg0->unk135 && func_8004EBF8(&arg0->unk64) != 0)) {
        inst = arg0->unk60;
        arg0->unk64.unk18 = arg1->unkB;
        if (inst != NULL && inst->unkE == arg1->unkB) {
            model = D_801A6134[arg0->unk8.unk6];
            c = (MsnChain *)((u8 *)model + ((s32 *)((u8 *)model + model->unk14))[arg1->unkB]);
            part = &inst->unk20[c[arg1->unk4 + 1].unk0];
            if (part->unk26 & 4) {
                goto end;
            }
        }
        if (arg0->unk3F == 0) {
            if (arg0->unk3E == 0) {
                if (hit == 0) {
                    goto end;
                }
                if (arg1->unkF < (rand() & 0xFF)) {
                    goto end;
                }
                arg0->unk3E = arg1->unk10;
            }
            if (!(arg1->unk2 & 0x40)) {
                ok = func_800745D0(arg0, seg, arg1->unk5, arg1->unk6, 2, 0, 1);
            } else if (arg0->unk3E & 1) {
                ok = func_800745D0(arg0, seg, arg1->unk5, arg1->unk6, 2, 0, 1);
            } else {
                ok = func_800745D0(arg0, seg, arg1->unk7, arg1->unk8, 2, 0, 1);
            }
            if (ok != 0) {
                seg[1].unk0 -= seg[0].unk0;
                seg[1].unk2 -= seg[0].unk2;
                seg[1].unk4 -= seg[0].unk4;
                VectorNormalSS(&seg[1], &seg[1]);
                k = (arg0->unk108->unk24 * t->unk2) >> 8;
                if (k != 0) {
                    arg0->unkCC -= (seg[1].unk0 * k) >> 6;
                    arg0->unkCE -= (seg[1].unk2 * k) >> 6;
                    arg0->unkD0 -= (seg[1].unk4 * k) >> 6;
                    if (arg0->unk3D == 2 || arg0->unk3D == 3) {
                        func_801C7690(arg0, 0, 0, 0x100, &arg0->unkCC);
                    }
                }
                switch (arg1->unk2 & 0xF) {
                default:
                    goto shot;
                case 0:
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CE57C, 0x14, 3, 0x78,
                                  D_801CE580, D_801CE584, 0, 4);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 1:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 7);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 2:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 6);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 3:
                    if (func_800781E8(arg0) == 0) {
                        goto shot;
                    }
                    seg[1].unk0 = (seg[1].unk0 * 75) >> 9;
                    seg[1].unk2 = (seg[1].unk2 * 75) >> 9;
                    seg[1].unk4 = (seg[1].unk4 * 75) >> 9;
                    if (arg0->unk48 != NULL) {
                        dx = (arg0->unk48->unk8.unk0 - arg0->unk8.unk0) >> 1;
                        dy = (arg0->unk48->unk8.unk2 - arg0->unk8.unk2) >> 1;
                        dz = (arg0->unk48->unk8.unk4 - arg0->unk8.unk4) >> 1;
                        life = (SquareRoot0(dx * dx + dy * dy + dz * dz) << 2) / 600;
                    } else {
                        life = (s16)(arg1->unk12 / 600);
                    }
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_80086448(arg0, &arg1->unk22, seg, &r, &seg[1], 0x31, 0, life);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 4:
                    func_800889B4(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 5);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 5:
                    func_8008840C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 1);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 6:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 3, 0x31, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 7:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 1, 0, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 8:
                    func_80014AE4(seg[1].unk0, seg[1].unk2, seg[1].unk4, &r);
                    func_8008915C(arg0, seg, &seg[1], &arg1->unk22, arg1->unk12, 2, 0, &r);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                case 9:
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CE588, 0x14, 3, 0x78,
                                  D_801CE58C, D_801CE590, 0, 4);
                    if (arg0->unk50 != NULL) {
                        arg0->unk50(arg0, arg0->unk41);
                    }
                    break;
                }
            }
        shot:
            arg0->unk3E--;
            arg0->unk64.unk1 = arg1->unkC;
            arg0->unk3F = t->unk5;
        }
    } else if (hit != 0 && arg0->unk3D != 0xC0 && arg0->unk3C != 0x22) {
        arg0->unk135 = arg1->unkB + 0x2A;
        arg0->unk3C = 0x22;
        arg0->unk133 = 0;
        arg0->unk36 |= 0x10;
    }
end:
    if (arg0->unk3F != 0) {
        arg0->unk3F--;
    }
}

void func_801CA3D8(MsnActor *arg0, MsnAttack *arg1) {
    MsnFire f;
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */
    s32 z;
    s32 spd;
    MsnGun *g;
    s32 hit;
    u8 t;

    z = 0;
    if (arg1->unk2 & 0xFF00) {
        switch (arg1->unk2 & 0xF000) {
        case 0x2000:
            spd = D_8008FC48[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x4000:
            spd = D_8008FEE8[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x6000:
            spd = D_8008FB58[(arg1->unk2 & 0xF00) >> 8].unk0;
            break;
        case 0x7000:
            spd = 0x258;
            break;
        }
    } else {
        g = &D_8008E530[arg1->unk2 & 0xF];
        spd = g->unk8;
        f.unk4 = spd;
        f.unk8 = g->unkC;
        f.unkA = g->unkE;
        f.unkC = g->unk10;
        f.unkE = g->unk12;
        f.unk10 = arg1->unk4;
        f.unk12 = g->unk18;
        f.unk18 = g->unk0;
        f.unk1C = g->unk4;
    }
    hit = func_801C9978(arg0, arg1, 0, spd);
    arg0->unk64.unk18 = arg1->unkB;
    if (arg0->unk64.unk1 == 0xFF) {
        t = arg0->unk3F;
        if (t == 0) {
            if (arg0->unk3E == 0) {
                if (hit == 0) {
                    return;
                }
                if (arg1->unkF < (rand() & 0xFF)) {
                    return;
                }
                arg0->unk3E = arg1->unk10;
            }
            if (!(arg1->unk2 & 0x40)) {
                f.unk0 = arg1->unk5;
                f.unk2 = arg1->unk6;
            } else if (arg0->unk3E & 1) {
                f.unk0 = arg1->unk5;
                f.unk2 = arg1->unk6;
            } else {
                f.unk0 = arg1->unk7;
                f.unk2 = arg1->unk8;
            }
            if (arg1->unk2 & 0x20) {
                f.unk0 |= 0x8000;
            }
            f.unk0 |= arg1->unk2 & 0xFF00;
            f.unk6 = arg1->unk12 + 0x190;
            func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, z, z + 1);
            arg0->unk14E[0] = 0xB4;
            arg0->unk14E[1] = 0xA0;
            arg0->unk14E[2] = 0x8C;
            arg0->unk148 |= 0xF0;
            arg0->unk15C |= 1 << f.unk2;
            arg0->unk3E--;
            if (arg0->unk3E == 0) {
                arg0->unk64.unk1 = arg1->unkC;
                arg0->unk3F = arg1->unk20;
            }
        } else {
            arg0->unk3F = t - 1;
        }
    }
}

void func_801CA748(MsnActor *arg0, MsnAttack *arg1) {
    MsnFire f;
    s32 n;
    s32 k;
    s32 m;
    MsnSpread *r;
    s32 a;
    u8 t;

    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    arg0->unk64.unk18 = arg1->unkB;
    t = arg0->unk3F;
    if (t == 0) {
        if (arg0->unk3E == 0) {
            func_801C9978(arg0, arg1, 0, 0);
            if (arg0->unk134 == 0) {
                return;
            }
            if (arg1->unkF < (rand() & 0xFF)) {
                return;
            }
            if ((arg1->unk2 & 0x20) && arg0->unk134 < arg1->unk1C) {
                return;
            }
            arg0->unk3E = arg0->unk134;
            arg0->unk133 = 0;
            arg0->unk134 = 0;
        }
        n = (arg1->unk2 & 0x10) ? arg0->unk3E : 1;
        k = arg1->unk2 & 0xF;
        if (--n != -1) {
            do {
                arg0->unk3E--;
                if ((arg0->unk48->unk38 & 8) && rand() < 0x4000) {
                    break;
                }
                if (!(arg1->unk2 & 0x40)) {
                    if (k < 10) {
                        f.unk0 = arg1->unk5 | 0x800;
                    } else {
                        f.unk0 = arg1->unk5 | 0x900;
                    }
                    f.unk2 = arg1->unk6;
                } else if (arg0->unk3E & 1) {
                    if (k < 10) {
                        f.unk0 = arg1->unk5 | 0x800;
                    } else {
                        f.unk0 = arg1->unk5 | 0x900;
                    }
                    f.unk2 = arg1->unk6;
                } else {
                    if (k < 10) {
                        f.unk0 = arg1->unk7 | 0x800;
                    } else {
                        f.unk0 = arg1->unk7 | 0x900;
                    }
                    f.unk2 = arg1->unk8;
                }
                if (!(arg1->unk2 & 0x80)) {
                    m = 0;
                } else if (!(arg1->unk2 & 0x40)) {
                    m = arg0->unk3E * 2;
                } else {
                    m = arg0->unk3E & 0xFFFE;
                }
                if (k < 10) {
                    r = &D_8008E610[arg1->unk2 & 0xF];
                    f.unkA = r->unk0;
                    f.unkC = 0x30;
                    f.unkE = r->unk1;
                    a = func_80014D78(r->unk4) - (r->unk4 >> 1);
                    func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, m, m + 1, a,
                                  func_80014D78(r->unk6) - (r->unk6 >> 1), arg0->unk48);
                } else {
                    f.unkA = arg1->unk2 - 10;
                    func_80077B78(arg0, arg1->unk22, arg1->unk24, arg1->unk26, &f, 1, m, m + 1);
                }
            } while (--n != -1);
        }
        if (arg0->unk3E == 0) {
            arg0->unk3F = arg1->unk20;
        }
    } else {
        arg0->unk3F = t - 1;
    }
}

s32 func_801CAAC4(MsnActor *arg0, MsnVec *arg1) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = arg1->unk0 - arg0->unk8.unk0;
    dy = arg1->unk2 - arg0->unk8.unk2;
    dz = arg1->unk4 - arg0->unk8.unk4;
    return abs(dx) + abs(dy) + abs(dz);
}

void func_801CAB18(MsnActor *arg0) {
    MsnPoint pts[3];
    MsnHit hit;
    MsnDef *def;
    MsnPoint *p;
    MsnEffect *e;
    MsnNode *nd;
    MsnAttack *a;
    s32 i;
    u8 k;

    def = arg0->unk108;
    func_80078598(arg0);
    arg0->unk148 &= 0xF;
    k = arg0->unk64.unk0;
    if (k == 0x38 || k == 0x2F) {
        arg0->unk15C &= def->unk38 | (1 << def->unk2D);
    } else {
        arg0->unk15C &= def->unk38;
    }
    if (arg0->unk40 != 0xFF) {
        if (func_800564AC(arg0->unk60, arg0->unk8.unk6 + 0x80, &arg0->unk8, &arg0->unk10, 2, pts) != 0) {
            i = 2;
            p = pts;
            do {
                i--;
                e = func_80086F20(0, &p->unk4, 0x29, 0x14, (rand() & 1) + 3, D_801CE5DC, D_8019F52E, D_801CE5E4,
                                  D_801CE5E8);
                p++;
                e->unk12 = 0x50;
            } while (i != 0);
        }
        if (func_800754D0(arg0, &D_801CE594[def->unk4B]) != 0) {
            func_80078E1C(arg0);
        }
        return;
    }
    if (arg0->unk126 != -1) {
        nd = &gMsnNodes[arg0->unk126];
        if (arg0->unk8.unk0 >= nd->unk0 + (nd->unk22 << 8) && nd->unk0 + (nd->unk25 << 8) >= arg0->unk8.unk0 &&
            arg0->unk8.unk2 >= nd->unk2 + (nd->unk23 << 8) - 8 && nd->unk2 + (nd->unk26 << 8) >= arg0->unk8.unk2 &&
            arg0->unk8.unk4 >= nd->unk4 + (nd->unk24 << 8) && nd->unk4 + (nd->unk27 << 8) >= arg0->unk8.unk4) {
            if (arg0->unk54 != NULL) {
                arg0->unk54(arg0, 9);
            }
        }
    }
    if (arg0->unk3F == 0) {
        k = arg0->unk132;
        if (arg0->unk131 != k) {
            arg0->unk131 = k;
            if (arg0->unk3C == 0x22 && def->unk0 == 0) {
                arg0->unk3C = 0x23;
                arg0->unk36 |= 0x10;
            }
            arg0->unk133 = 0;
            arg0->unk134 = 0;
            arg0->unk3E = 0;
        }
    }
    if (arg0->unk64.unk1 != 0xFF) {
        func_8007C790(arg0);
    }
    arg0->unk64.unk18 = -1;
    if (arg0->unk3C == 0x20 || arg0->unk3C == 0x21) {
        return;
    }
    if (arg0->unk12E == 0) {
        if (arg0->unk48 != NULL && def->unk3C.unk2 != 0 &&
            (arg0->unk8.unk2 - arg0->unk48->unk8.unk2 >= 0 ? arg0->unk8.unk2 - arg0->unk48->unk8.unk2
                                                             : arg0->unk48->unk8.unk2 - arg0->unk8.unk2) < 0x3E8 &&
            func_80073C2C(arg0->unk48, &arg0->unk8, arg0->unk10.unk2, 0, 0, arg0->unk36, def->unk42 & 0xFFF, -0x200,
                          0x200, -0x200, 0x200, &hit) != 0 &&
            (hit.unk10.unk6 & 2)) {
            if (!(arg0->unk36 & 0x10)) {
                if (arg0->unk3D == 0xC0) {
                    arg0->unk3C = 0x21;
                    arg0->unk36 |= 0x10;
                } else {
                    arg0->unk3C = 0x20;
                    arg0->unk36 |= 0x10;
                }
                arg0->unk12E = def->unk44;
                return;
            }
            if (arg0->unk3C == 0x22 && def->unk0 == 0) {
                arg0->unk3C = 0x23;
                arg0->unk36 |= 0x10;
                return;
            }
        }
    } else {
        arg0->unk12E--;
    }
    if (def->unk4C != 0) {
        a = &def->unk4E[arg0->unk131];
        switch (a->unk0) {
        case 0:
        case 0x80:
            func_801CA3D8(arg0, a);
            break;
        case 1:
            func_801CA748(arg0, a);
            break;
        case 2:
            func_801C9C04(arg0, a);
            break;
        }
    }
}

void func_801CB028(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec v;
    u8 t[2];
    MsnDef *def;
    s32 a;
    s32 k;

    def = arg0->unk108;
    if (arg0->unk160 == 0) {
        t[0] = 0x3C;
        t[1] = 0x78;
        func_80075418(arg0, arg1, arg4, t[def->unk4B], 0x100);
    }
    if (arg1->unk4 != 0) {
        arg0->unk15C = 0;
        arg0->unk148 = 0;
        a = func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &v);
        v.unk0 <<= 6;
        v.unk2 <<= 6;
        v.unk4 <<= 6;
        if (arg0->unk3C == 0x22) {
            *(MsnVec *)&arg0->unkCC = v;
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8884);
            return;
        }
        a = ((a - 0x200) & 0xFFF) >> 10;
        if ((arg0->unk3D == 0xC0 || v.unk2 < -0x1D) && def->unk16 != 0) {
            switch (a) {
            case 0:
                k = 0x29;
                break;
            case 1:
                k = 0x2B;
                break;
            case 2:
                k = 0x2A;
                break;
            case 3:
                k = 0x2C;
                break;
            }
            arg0->unk3C = 0x81;
            arg0->unk36 |= 0x10;
            arg0->unkCC += v.unk0;
            arg0->unkCE += v.unk2 >> 1;
            arg0->unkD0 += v.unk4;
            func_800778B8(arg0, k, 0x400, (MsnVec *)&arg0->unkCC, func_80075750(arg0, arg1->unk4), func_801C7B14);
            return;
        }
        switch (a) {
        case 0:
            k = 0x25;
            break;
        case 1:
            k = 0x27;
            break;
        case 2:
            k = 0x26;
            break;
        case 3:
            k = 0x28;
            break;
        }
        arg0->unk3C = 0x80;
        arg0->unk64.unk0 = 0xFF;
        arg0->unk36 |= 0x10;
        v.unk0 = arg0->unkCC + v.unk0;
        v.unk2 = arg0->unkCE + v.unk2;
        v.unk4 = arg0->unkD0 + v.unk4;
        func_8007790C(arg0, k, 1, 0x400, &v, func_80075750(arg0, arg1->unk4), D_800764C4);
    }
}

void func_801CB374(Obj801C52C0 *arg0) {
    s16 val;

    arg0->unk42 = 0;
    arg0->unk130 = 0;
    arg0->unk164 *= 4;
    val = func_80073904();
    arg0->unk12A = val;
    arg0->unk12C = val;
    arg0->unk44 = val;
    arg0->unk126 = -1;
    arg0->unk124 = -1;
    arg0->unk128 = 0;
    arg0->unk136 = 0;
    arg0->unk12E = 0;
    arg0->unk133 = 0;
    arg0->unk134 = 0;
    arg0->unk132 = 0;
    arg0->unk131 = 0;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801CB414(Obj801CB414 *arg0) {
    Elem801C52C0 *elem;

    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        if (arg0->unk64.unk0 == 0x16) {
            if (arg0->unk64.unkA == 6) {
                func_8007847C(arg0, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        } else {
            elem = arg0->unk108;
            if (arg0->unk64.unkA == 0xC) {
                func_80078250(arg0, elem->unk30, elem->unk31, 0, 0x50, 0xC8, 0x41, NULL);
            } else if (arg0->unk64.unkA == 5) {
                func_80078250(arg0, elem->unk32, elem->unk33, 0, 0x50, 0xC8, 0x41, NULL);
            }
        }
    }
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

s32 func_801CB550(MsnActor *arg0) {
    MsnDef *def;

    def = arg0->unk108;
    switch (arg0->unk64.unk0) {
    case 2:
    case 4:
    case 6:
        func_80076E20(arg0, 7, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 7:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 7, 1, D_8007618C);
        }
        return 1;
    case 15:
    case 17:
    case 19:
        func_80076E20(arg0, 0x14, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 20:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0x14, 1, D_8007618C);
        }
        return 1;
    case 9:
        func_80076E20(arg0, 0xA, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 10:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xA, 1, D_8007618C);
        }
        return 1;
    case 12:
        func_80076E20(arg0, 0xD, 1, D_8007618C);
        arg0->unk64.unkE = def->unk22;
        return 1;
    case 13:
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_80076E20(arg0, 0xD, 1, D_8007618C);
        }
        return 1;
    }
    return 1;
}

void func_801CB678(MsnActor *arg0, s32 arg1) {
    MsnVec v;
    MsnDef *def;
    s32 k;
    s32 r;

    def = arg0->unk108;
    k = arg1;
    if (arg0->unk36 & 0x10) {
        arg1 = arg0->unk3C;
    }
    if (arg0->unk64.unk0 == 0x16) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_8004DE88((Sub801C75F4 *)&arg0->unk64, (Sub801C7410 *)&arg0->unkCC);
            arg0->unkCC <<= 6;
            arg0->unkCE <<= 6;
            arg0->unkD0 <<= 6;
            goto stagger;
        }
    } else if (def->unk16 != 0 && arg0->unk3D != 0xC0 && (u32)(arg1 - 0x60) >= 2) {
        if (arg0->unk41 != 0x40 || arg0->unk3D != 0xB0) {
            if ((s16)arg0->unk2C - arg0->unk8.unk2 < 50) {
                goto state;
            }
            v.unk0 = arg0->unk8.unk0;
            v.unk2 = arg0->unk8.unk2 + 50;
            v.unk4 = arg0->unk8.unk4;
            D_801A5DC8[0] = 1;
            r = func_80074FA4(arg0, &v);
            D_801A5DC8[0] = 0;
            if (r != 0) {
                goto state;
            }
            arg1 = 0x4B;
            arg0->unkCE = 0x100;
            arg0->unkD0 = 0;
            arg0->unkCC = 0;
            arg0->unk3C = 0x4B;
            arg0->unk41 = 0x4B;
        }
        arg0->unk148 = 0;
        arg0->unk15C = 0;
        switch (arg0->unk64.unk0) {
        case 1:
        case 2:
        case 0x30:
            func_801C75F4((Obj801C6864 *)arg0, 0x1A);
            return;
        case 3:
        case 4:
        case 0x34:
            func_801C75F4((Obj801C6864 *)arg0, 0x20);
            return;
        case 5:
        case 6:
        case 0x35:
            func_801C75F4((Obj801C6864 *)arg0, 0x21);
            return;
        case 0xE:
        case 0xF:
        case 0x31:
            func_801C75F4((Obj801C6864 *)arg0, 0x1B);
            return;
        case 0x10:
        case 0x11:
        case 0x36:
            func_801C75F4((Obj801C6864 *)arg0, 0x22);
            return;
        case 0x12:
        case 0x13:
        case 0x37:
            func_801C75F4((Obj801C6864 *)arg0, 0x23);
            return;
        case 8:
        case 9:
        case 0x32:
            func_801C75F4((Obj801C6864 *)arg0, 0x1C);
            return;
        case 0xB:
        case 0xC:
        case 0x33:
            func_801C75F4((Obj801C6864 *)arg0, 0x1D);
            return;
        case 0x2D:
        case 0x2E:
            arg0->unk36 &= 0xFFEF;
            func_801C75F4((Obj801C6864 *)arg0, 0x18);
            return;
        }
    }
state:
    switch (arg1) {
    case 1:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 2, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 1:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 1, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 3:
        case 5:
            func_800766E0(arg0, 1, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 1, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 2:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 4, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 3:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 3, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 1:
        case 5:
            func_800766E0(arg0, 3, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 3, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 3:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 6, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 5:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 5, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 1:
        case 3:
            func_800766E0(arg0, 5, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 5, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 6:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0xF, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 14:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 0xE, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 16:
        case 18:
            func_800766E0(arg0, 0xE, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 0xE, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 7:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0x11, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 16:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 0x10, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 14:
        case 18:
            func_800766E0(arg0, 0x10, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 0x10, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 8:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0x13, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 18:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 0x12, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        case 14:
        case 16:
            func_800766E0(arg0, 0x12, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 0x12, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 4:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 9:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 9, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 8:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 8, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 8, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 5:
        switch (arg0->unk64.unk0) {
        case 2:
        case 4:
        case 6:
        case 12:
        case 15:
        case 17:
        case 19:
            func_800766E0(arg0, 0xC, 1, 1, 0, NULL, D_800760DC);
            arg0->unk64.unkE = def->unk22;
            break;
        case 11:
            if (func_8004EAD0(&arg0->unk64) != 0) {
                func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CB414);
            } else {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CB550(arg0) != 0) {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 0:
        if (func_801CB550(arg0) != 0) {
            func_80076578(arg0, 0, 1, D_80076014);
            arg0->unk64.unkE = def->unk22;
            break;
        }
        break;
    case 0x40:
        if (arg0->unk3D != 0xC0) {
            if (func_801CB550(arg0) != 0) {
                if (arg0->unk64.unk0 == 0x38) {
                    func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
                    goto slow;
                }
                func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
            }
        } else {
        stagger:
            func_800775B8((Obj801C6864 *)arg0, 0x19, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        }
        break;
    case 0x41:
        func_800775B8((Obj801C6864 *)arg0, 0x1A, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x42:
        func_800775B8((Obj801C6864 *)arg0, 0x20, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x43:
        func_800775B8((Obj801C6864 *)arg0, 0x21, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x44:
        func_800775B8((Obj801C6864 *)arg0, 0x1B, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x45:
        func_800775B8((Obj801C6864 *)arg0, 0x22, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x46:
        func_800775B8((Obj801C6864 *)arg0, 0x23, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x47:
        func_800775B8((Obj801C6864 *)arg0, 0x1C, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x48:
        func_800775B8((Obj801C6864 *)arg0, 0x1D, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x4B:
        func_800775B8((Obj801C6864 *)arg0, 0x18, 1, def->unk22, (Sub801C7410 *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x60:
        func_801C7490((Obj801C6864 *)arg0, (Sub801C5634 *)def);
        if (arg0->unk64.unk0 != 0x17) {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_8004CE44(0xE, (Sub801C7410 *)&arg0->unk8, 60, 0);
        }
        switch (k) {
        case 1:
            func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 2:
            func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 3:
            func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 6:
            func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 7:
            func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 8:
            func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 4:
            func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 5:
            func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CB414);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        default:
            if (arg0->unk64.unk0 == 0x17) {
                if (func_8004EBF8(&arg0->unk64) != 0) {
                    arg0->unk36 &= 0xFFEF;
                    func_80076578(arg0, 0, 1, D_80076014);
                } else {
                    func_800765E8(arg0, 0x17, 1, D_80076078);
                }
            } else {
                func_800765E8(arg0, 0x17, 1, D_80076078);
                *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            }
            arg0->unk64.unkE = def->unk22;
            break;
        }
        break;
    case 0x61:
        func_801C7490((Obj801C6864 *)arg0, (Sub801C5634 *)def);
        if (arg0->unk64.unk0 == 0x24) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
                func_80076578(arg0, 0, 1, D_80076014);
            } else {
                func_800765E8(arg0, 0x24, 1, D_80076078);
            }
        } else {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_800765E8(arg0, 0x24, 1, D_80076078);
            func_8004EA3C(&arg0->unk64, 1, &def->unk9);
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
                func_8007847C((Obj801CB414 *)arg0, 100, 5, 300, 700, 100, 300, 0x40);
            }
        }
        break;
    case 0x30:
        func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x31:
        func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x32:
        func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x35:
        func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x37:
        func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x33:
        func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x34:
        func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x36:
        func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
        break;
    case 0x38:
        if (((s16)arg0->unkCC >= 0 ? (s16)arg0->unkCC : -(s16)arg0->unkCC) >= 21
            || ((s16)arg0->unkD0 >= 0 ? (s16)arg0->unkD0 : -(s16)arg0->unkD0) >= 21) {
            r = -ratan2((s16)arg0->unkCC, (s16)arg0->unkD0);
        r = r - arg0->unk10.unk2 + 0x100;
        switch (r >> 9 & 7) {
            case 0:
                func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 1:
                func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 2:
                func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 3:
                func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 4:
                func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 5:
                func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 6:
                func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            case 7:
                func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C7E00);
                break;
            }
            break;
        }
        func_80076578(arg0, 0, 1, D_80076014);
        func_801C7490((Obj801C6864 *)arg0, (Sub801C5634 *)def);
        arg0->unk64.unkE = def->unk22;
        break;
    case 0x20:
        if (arg0->unk64.unk0 == 0x38 && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800766E0(arg0, 0x38, 1, 0, 0, NULL, func_801C83F4);
    slow:
        arg0->unk64.unkE = 0x400;
        break;
    case 0x21:
        if (arg0->unk64.unk0 == 0x2F && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800775B8((Obj801C6864 *)arg0, 0x2F, 1, 0x400, (Sub801C7410 *)&arg0->unkCC, func_801C85A8);
        break;
    case 0x22:
        if ((u32)(arg0->unk64.unk0 - 0x2D) >= 2) {
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
        }
        func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8884);
        break;
    case 0x23:
        if (arg0->unk64.unkC < 0) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
            }
            func_80077170(arg0, arg0->unk135, -1, (MsnVec *)&arg0->unkCC, func_801C8884);
        } else {
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8884);
            arg0->unk64.unkC = -1;
            arg0->unk64.unk6 = arg0->unk28;
            arg0->unk64.unk8 = arg0->unk2A;
        }
        break;
    case 0x80:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, (MsnVec *)&arg0->unkCC, -1, D_800764C4);
        break;
    case 0x81:
        func_800778B8(arg0, arg0->unk64.unk0, 0x400, (MsnVec *)&arg0->unkCC, -1, func_801C7B14);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = arg1;
    }
}

void func_801CC9A8(Obj801C6864 *arg0) {
    arg0->unk50 = func_801CB678;
    arg0->unk54 = func_801C9418;
    arg0->unk58 = func_801CAB18;
    arg0->unk5C = func_801CB028;
    func_801CB374(arg0);
}

s32 func_801CC9F4(Obj801C52C0 *arg0) {
    switch (arg0->unk64.unk0) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 9:
    case 12:
    case 15:
    case 17:
    case 19:
        if (arg0->unkCC.unk0 != 0 || arg0->unkCC.unk4 != 0) {
            func_801C7690(arg0, 0, 0, 0x100, &arg0->unkCC);
            return 0;
        }
        break;
    }
    return 1;
}

void func_801CCA78(MsnActor *arg0, s32 arg1) {
    MsnVec v;
    MsnDef *def;
    s32 r;

    def = arg0->unk108;
    if (arg0->unk36 & 0x10) {
        arg1 = arg0->unk3C;
    }
    if (arg0->unk64.unk0 == 0x16) {
        if (func_8004EAD0(&arg0->unk64) != 0) {
            func_8004DE88((void *)&arg0->unk64, (void *)&arg0->unkCC);
            arg0->unkCC <<= 6;
            arg0->unkCE <<= 6;
            arg0->unkD0 <<= 6;
            goto stagger;
        }
    } else if (arg0->unk3D != 0xC0 && (u32)(arg1 - 0x60) >= 2) {
        if (arg0->unk41 != 0x40) {
            if ((s16)arg0->unk2C - arg0->unk8.unk2 < 50) {
                goto state;
            }
            v.unk0 = arg0->unk8.unk0;
            v.unk2 = arg0->unk8.unk2 + 50;
            v.unk4 = arg0->unk8.unk4;
            D_801A5DC8[0] = 1;
            r = func_80074FA4(arg0, &v);
            D_801A5DC8[0] = 0;
            if (r != 0) {
                goto state;
            }
            arg1 = 0x4B;
            arg0->unkCE = 0x100;
            arg0->unkD0 = 0;
            arg0->unkCC = 0;
            arg0->unk3C = 0x4B;
            arg0->unk41 = 0x4B;
            arg0->unk36 &= 0xFFEF;
        }
        arg0->unk148 = 0;
        arg0->unk15C = 0;
        switch (arg0->unk64.unk0) {
        case 2:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x1A);
            return;
        case 4:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x20);
            return;
        case 6:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x21);
            return;
        case 15:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x1B);
            return;
        case 17:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x22);
            return;
        case 19:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x23);
            return;
        case 9:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x1C);
            return;
        case 12:
            arg0->unkCE = 0;
            func_801C75F4((void *)arg0, 0x1D);
            return;
        case 21:
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            if (arg0->unk3D == 2) {
                func_800775B8((void *)arg0, 0x1E, 1, 0x200, (void *)&arg0->unkCC, func_801C7B14);
                r = 0x49;
            } else {
                func_800775B8((void *)arg0, 0x1F, 1, 0x200, (void *)&arg0->unkCC, func_801C7B14);
                r = 0x4A;
            }
            arg0->unk3C = r;
            arg0->unk41 = r;
            return;
        case 0: /* no code: retail's table starts at 0 */
        default:
            break;
        }
    }
state:
    switch (arg1) {
    case 1:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 2, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 2, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 2:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 4, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 4, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 3:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 6, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 6, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 6:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 0xF, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 0xF, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 7:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 0x11, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 0x11, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 8:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 0x13, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 0x13, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 4:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 9, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 9, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 5:
        switch (arg0->unk64.unk0) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 0xC, 0, 0x100, &arg0->unkCC);
            break;
        default:
            if (func_801CC9F4((void *)arg0) != 0) {
                func_801C7690(arg0, 0xC, 0, 0x100, &arg0->unkCC);
            }
            break;
        }
        break;
    case 0:
        switch (arg0->unk64.unk0) {
        default:
            if (func_801CC9F4((void *)arg0) == 0) {
                break;
            }
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 12:
        case 15:
        case 17:
        case 19:
            func_801C7690(arg0, 0, 0, 0x100, &arg0->unkCC);
            break;
        }
        break;
    case 0x40:
        if (arg0->unk3D != 0xC0) {
            if (def->unk0 == 1) {
                arg0->unkCE = 0;
                goto stagger;
            }
            if (func_801CC9F4((void *)arg0) != 0) {
                if (arg0->unk64.unk0 == 0x38) {
                    func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
                    goto slow;
                }
                func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
            }
        } else {
        stagger:
            func_800775B8((void *)arg0, 0x19, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        }
        break;
    case 0x41:
        func_800775B8((void *)arg0, 0x1A, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x42:
        func_800775B8((void *)arg0, 0x20, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x43:
        func_800775B8((void *)arg0, 0x21, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x44:
        func_800775B8((void *)arg0, 0x1B, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x45:
        func_800775B8((void *)arg0, 0x22, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x46:
        func_800775B8((void *)arg0, 0x23, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x47:
        func_800775B8((void *)arg0, 0x1C, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x48:
        func_800775B8((void *)arg0, 0x1D, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x49:
        func_800775B8((void *)arg0, 0x1E, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x4A:
        func_800775B8((void *)arg0, 0x1F, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x4B:
        func_800775B8((void *)arg0, 0x18, 1, def->unk22, (void *)&arg0->unkCC, func_801C7B14);
        break;
    case 0x60:
        func_8007A02C(arg0);
        if (arg0->unk64.unk0 != 0x17) {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_8004CE44(0xE, (void *)&arg0->unk8, 60, 0);
        }
        switch (arg0->unk64.unk0) {
        case 0x18:
        case 0x19:
            func_801C7690(arg0, 0, 0, 0x100, &arg0->unkCC);
            arg1 = 0;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x1A:
            func_801C7690(arg0, 2, 0, 0x100, &arg0->unkCC);
            arg1 = 1;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x20:
            func_801C7690(arg0, 4, 0, 0x100, &arg0->unkCC);
            arg1 = 2;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x21:
            func_801C7690(arg0, 6, 0, 0x100, &arg0->unkCC);
            arg1 = 3;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x1B:
            func_801C7690(arg0, 0xF, 0, 0x100, &arg0->unkCC);
            arg1 = 6;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x22:
            func_801C7690(arg0, 0x11, 0, 0x100, &arg0->unkCC);
            arg1 = 7;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x23:
            func_801C7690(arg0, 0x13, 0, 0x100, &arg0->unkCC);
            arg1 = 8;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x1C:
            func_801C7690(arg0, 9, 0, 0x100, &arg0->unkCC);
            arg1 = 4;
            arg0->unk36 &= 0xFFEF;
            break;
        case 0x1D:
            func_801C7690(arg0, 0xC, 0, 0x100, &arg0->unkCC);
            arg1 = 5;
            arg0->unk36 &= 0xFFEF;
            break;
        default:
            if (arg0->unk64.unk0 == 0x17) {
                if (func_8004EBF8(&arg0->unk64) != 0) {
                    arg0->unk36 &= 0xFFEF;
                    func_801C7690(arg0, 0, 0, 0x100, &arg0->unkCC);
                } else {
                    func_800765E8(arg0, 0x17, 1, D_80076078);
                }
            } else {
                func_800765E8(arg0, 0x17, 1, D_80076078);
                *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            }
            arg0->unk64.unkE = 0x200;
            break;
        }
        break;
    case 0x61:
        func_801C7490((void *)arg0, (void *)def);
        if (arg0->unk64.unk0 == 0x24) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
                func_80076578((void *)arg0, 0, 1, D_80076014);
            } else {
                func_800765E8(arg0, 0x24, 1, D_80076078);
                arg0->unk64.unkE = 0x200;
            }
        } else {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_800765E8(arg0, 0x24, 1, D_80076078);
            arg0->unk64.unkE = 0x200;
            func_8004EA3C(&arg0->unk64, 1, &def->unk9);
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
            if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
                func_8007847C(arg0, 100, 5, 300, 700, 100, 300, 0x40);
            }
        }
        break;
    case 0x20:
        if (arg0->unk64.unk0 == 0x38 && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800766E0((void *)arg0, 0x38, 1, 0, 0, NULL, func_801C83F4);
    slow:
        arg0->unk64.unkE = 0x400;
        break;
    case 0x21:
        if (arg0->unk64.unk0 == 0x2F && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800775B8((void *)arg0, 0x2F, 1, 0x400, (void *)&arg0->unkCC, func_801C85A8);
        break;
    case 0x80:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, (MsnVec *)&arg0->unkCC, -1, D_800764C4);
        break;
    case 0x81:
        func_800778B8(arg0, arg0->unk64.unk0, 0x400, (MsnVec *)&arg0->unkCC, -1, func_801C7B14);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = arg1;
    }
}

void func_801CD804(MsnActor *arg0) {
    func_801CAB18(arg0);
    func_8004CC30(D_80040FEC[1], (u8 *)D_801A5DC0 + 0x1300, &arg0->unk8, ((s16)(u16)arg0->unk122 >> 7) + 50, 8000, 10000,
                  (s16)(u16)arg0->unk122 >> 7);
    arg0->unk122 -= 0x100;
    if (arg0->unk122 < 0) {
        arg0->unk122 = 0;
    }
}

void func_801CD89C(Obj801C6864 *arg0) {
    arg0->unk50 = func_801CCA78;
    arg0->unk54 = func_801C9418;
    arg0->unk58 = func_801CD804;
    arg0->unk5C = func_801CB028;
    func_801CB374(arg0);
}
