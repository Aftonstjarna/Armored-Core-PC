#include "common.h"
#include "mission.h"
#include "fdat164.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif

void func_801C8580(MsnArea *arg0) {
    MsnSpinTask *t;
    MsnSpinArg *p;
    s16 v;
    s32 k;

    t = (MsnSpinTask *)arg0->unk2C;
    p = (MsnSpinArg *)arg0->unk38;
    t->unk10 += p->unk6;
    if (p->unk6 > 0) {
        if (t->unk10 > p->unk0) {
            t->unk10 = p->unk0;
        }
    } else if (t->unk10 < -p->unk0) {
        t->unk10 = -p->unk0;
    }
    t->unk12 += p->unk8;
    if (p->unk8 > 0) {
        if (t->unk12 > p->unk2) {
            t->unk12 = p->unk2;
        }
    } else if (t->unk12 < -p->unk2) {
        t->unk12 = -p->unk2;
    }
    t->unk14 += p->unkA;
    if (p->unkA > 0) {
        if (t->unk14 > p->unk4) {
            t->unk14 = p->unk4;
        }
    } else if (t->unk14 < -p->unk4) {
        t->unk14 = -p->unk4;
    }
    t->unk8 = *(MsnVec *)&t->unk10;
    if (func_80071BC0(arg0) == 0) {
        t->unk8 = *(MsnVec *)&D_80039C78;
    }
    if (p->unk6 > 0) {
        if (arg0->unk10 > t->unk1E) {
            p->unk6 = -p->unk6;
        }
    } else if (arg0->unk10 < t->unk18) {
        p->unk6 = -p->unk6;
    }
    if (p->unk8 > 0) {
        if (arg0->unk12 > t->unk20) {
            p->unk8 = -p->unk8;
        }
    } else if (arg0->unk12 < t->unk1A) {
        p->unk8 = -p->unk8;
    }
    if (p->unkA > 0) {
        if (arg0->unk14 > t->unk22) {
            p->unkA = -p->unkA;
        }
    } else if (arg0->unk14 < t->unk1C) {
        p->unkA = -p->unkA;
    }
}

s32 func_801C87F4(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
    MsnVec v;
    MsnFxArg fx;
    MsnSpinArg *t;
    s32 d;

    if (arg1 == 0x8000) {
        t = (MsnSpinArg *)arg0->unk38;
        d = t->unkC;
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
                t->unkC = 0xFFFF;
                if (t->unk10 != 0) {
                    func_8004CECC(t->unk10, &arg0->unk10, t->unk11, 0);
                }
                if (t->unkF != 0) {
                    D_801C8E3C.unk11 = D_801C8E40.unk11 = t->unkF * 100;
                    func_8008544C(0, &v, D_801C8E3C.unk11 & 0x3FC, t->unkF * 2 - 1, &D_801C8E3C);
                }
                if (t->unkE != 0) {
                    func_80085E54(arg0, &arg0->unk10, 0x1E, 0x14, t->unkE, 0);
                }
                if (t->unk12 != 0) {
                    fx.unk0 = 0x17;
                    fx.unk2 = t->unk14;
                    fx.unk4 = t->unk13;
                    func_800861F4(0, &v, &fx, t->unk12, 1);
                }
                func_8006C678(arg0);
            } else {
                t->unkC = d;
            }
        }
    }
    return 0;
}

void func_801C89D4(MsnObj *arg0) {
    u8 unused[0x90];
    MsnSpinTask *t;
    MsnSpinArg *p;

    t = (MsnSpinTask *)func_800712E0(0x14);
    arg0->unk2C = (MsnTask *)t;
    t->unk0 = func_801C8580;
    t->unk10 = ((MsnSpinArg *)arg0->unk38)->unk0;
    p = arg0->unk38;
    p->unk0 = p->unk0 < 0 ? -p->unk0 : p->unk0;
    t->unk12 = ((MsnSpinArg *)arg0->unk38)->unk2;
    p = arg0->unk38;
    p->unk2 = p->unk2 < 0 ? -p->unk2 : p->unk2;
    t->unk14 = ((MsnSpinArg *)arg0->unk38)->unk4;
    p = arg0->unk38;
    p->unk4 = p->unk4 < 0 ? -p->unk4 : p->unk4;
    *(MsnVec *)&t->unk10 = *(MsnVec *)&D_80039C78;
    t->unk18 = arg0->unk0;
    t->unk1A = arg0->unk2;
    t->unk1C = arg0->unk4;
    t->unk1E = arg0->unk8;
    t->unk20 = arg0->unkA;
    t->unk22 = arg0->unkC;
    if (((MsnSpinArg *)arg0->unk38)->unkC != 0) {
        arg0->unk2C->unk4 = func_801C87F4;
    }
}

void func_801C8B44(MsnGame *arg0, MsnBox *arg1, s32 arg2) {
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

void func_801C8C90(MsnNode *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (D_801AB68A != 0xFFFF) {
        func_801C8B44(&D_80040FA0[0], &b, arg0->unk28);
        func_801C8B44(&D_80040FA0[1], &b, arg0->unk28);
    }
}

void func_801C8D88(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_80072834(0);
    arg0->unk14 = task;
    task->unk0 = func_801C8C90;
}

void func_801C8DC4(void) {
}

void func_801C8DCC(void) {
#ifdef AC1_STAGE_FOR_FDAT203
#ifndef AC_PIE
    extern MsnGame * __ptr32 D_80039D30;
    extern u16 D_80194740;
#endif
#ifdef AC_PIE
    {
        MsnGame *_g = (MsnGame *)Ps1_PtrUnwrap(D_80039D30);
        if (_g != NULL && (_g->unk10 & 7) == 1) {
            D_80194740 |= 1;
        }
    }
#else
    if (D_80039D30 != NULL && (D_80039D30->unk10 & 7) == 1) {
        D_80194740 |= 1;
    }
#endif
#else
    if ((D_80040FB0 & 7) == 1) {
        D_80041338->unk8 |= 1;
    }
    if ((D_8004134C & 7) == 1) {
        D_800416D4->unk8 |= 1;
    }
#endif
}

INCLUDE_RODATA("asm/USA/fdat164/nonmatchings/fdat164", D_801C8460);
