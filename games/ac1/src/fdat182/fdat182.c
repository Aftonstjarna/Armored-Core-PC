#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat182.h"

s32 func_801B81E8(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                func_8004D04C(t->unk4, &arg0->unk10, t->unk5, 0);
            }
            if (t->unk3 != 0) {
                D_801B89A8.unk11 = D_801B89AC.unk11 = t->unk3 * 100;
                func_8008569C(0, &v, D_801B89A8.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801B89A8);
            }
            if (t->unk2 != 0) {
                func_800860A4(arg0, &arg0->unk10, 0x1E, 0x14, t->unk2, 0);
            }
            if (t->unkC != 0 && t->unkC != 0x63) {
                fx.unk0 = 0x17;
                fx.unk2 = t->unkE;
                fx.unk4 = t->unkD;
                func_80086444(0, &v, &fx, t->unkC, 1);
            }
            if (func_8006C8FC(arg0) != 0) {
                if (t->unkC != 0x63) {
                    func_8006C83C(arg0);
                } else {
                    arg0->unk2C = NULL;
                }
                func_80088D2C(t->unk6, t->unk7, t->unk8, t->unkA, t->unkB);
                return 0;
            }
            if (t->unkC != 0x63) {
                func_8006C83C(arg0);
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

void func_801B8440(Obj801B8280 *arg0) {
    Sub801C5550 *task;

    task = func_800714A4(0);
    arg0->unk2C = task;
    task->unk4 = func_801B81E8;
}

/* A goal watch's task step (FDAT_000's func_801C5428 for one record): once record unk2 holds (kind 3, or kind 1 with
   its actor placed at count limit 1 or its count under the limit), drops the task and, if the area takes it
   (func_8006C8FC), runs func_80088D2C with the watch's arguments. */
void func_801B847C(MsnObj *arg0) {
    MsnWatch *w;
    MsnRec *rec;
    MsnActor *a;
    s32 kind;

    w = (MsnWatch *)arg0->unk38;
    rec = &D_8019B4F8.unk0[w->unk2];
    kind = rec->unk0;
    if (kind == 3) {
    hit:
        arg0->unk2C = NULL;
        if (func_8006C8FC(arg0) != 0) {
            func_80088D2C(w->unk3, w->unk4, w->unk6, w->unk8, w->unk9);
        }
    } else if (kind == 1) {
        a = &D_8019B4F8.unk58[rec->unk1];
        if ((w->unk0 == kind && a->unk40 != 0xFF) || a->unk160 < w->unk0 - 1) {
            goto hit;
        }
    }
}

void func_801B8560(Obj801B8280 *arg0) {
    Sub801C5550 *task;

    task = func_800714A4(0);
    arg0->unk2C = task;
    task->unk0 = func_801B847C;
}

void func_801B859C(Obj801C7360 *arg0) {
    arg0->unk8 += arg0->unk22;
    arg0->unkA += arg0->unk24;
    arg0->unkC += arg0->unk26;
}

void func_801B85D0(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B859C;
}

void func_801B860C(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D82C(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801B86EC(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B860C;
}

void func_801B8728(MsnGame *arg0, MsnBox *arg1, s32 arg2) {
    MsnActor *p;

    p = arg0->unk394;
    if (p->unk8.unk0 >= arg1->unk0.unk0 && arg1->unk8.unk0 >= p->unk8.unk0 && p->unk8.unk2 >= arg1->unk0.unk2
        && arg1->unk8.unk2 >= p->unk8.unk2 && p->unk8.unk4 >= arg1->unk0.unk4 && arg1->unk8.unk4 >= p->unk8.unk4) {
        arg0->unk10 |= 1 << arg2;
    }
    switch (arg2) {
    case 1:
        arg0->unk226 = *arg1;
        break;
    case 2:
        arg0->unk236 = *arg1;
        break;
    }
}

void func_801B8874(MsnNode *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (D_8019B492 != 0xFFFF) {
        func_801B8728(D_80039D30, &b, arg0->unk28);
        func_801B8728(D_80039D34, &b, arg0->unk28);
    }
}

void func_801B8964(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B8874;
}

void func_801B89A0(void) {
}

INCLUDE_RODATA("asm/USA/fdat182/nonmatchings/fdat182", D_801B80C8);
