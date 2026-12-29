#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat070.h"

INCLUDE_RODATA("asm/USA/fdat070/nonmatchings/fdat070", D_801C4B40);

void func_801C4CA0(MsnActor *arg0) {
    MsnVec v;
    s16 angle;
    s32 ofs;

    angle = func_80075EB4(arg0);
    ofs = 0;
    switch (arg0->unk3C) {
    case 1:
    turn:
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, angle, ((MsnActorDef *)arg0->unk4)->unk8);
        func_80014728(arg0->unk10.unk2 + ofs, &v);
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

void func_801C4FD0(MsnActor *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C5800) != 0) {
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
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20, D_801C5824, 2,
                              0, 1, 0, -300, arg0->unk48, 2, 3, 0, 300, arg0->unk48);
                arg0->unk3F = (rand() & 0xF) + 60;
                arg0->unk3E = 0;
            } else {
                func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, D_801C5844, 1,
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
            k = func_80014DFC(10, D_801C5864, 1);
            if (k != 0) {
                func_800759A4(arg0, D_801C5870[k], &D_80039C78);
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

void func_801C52E0(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    arg0->unk3E = rand() & 1;
}

void func_801C5344(MsnActor *arg0) {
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

s32 func_801C53E0(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801C587C.unk11 = D_801C5880.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C587C.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C587C);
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

void func_801C5638(Obj801C5638 *arg0) {
    Sub801C5638 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C53E0;
}

void func_801C5674(MsnObj *arg0) {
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

void func_801C579C(Obj801C5638 *arg0) {
    Sub801C5638 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk0 = func_801C5674;
}

void func_801C57D8(void) {
}

void func_801C57E0(void) {
    func_8008A80C();
}
