#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat044.h"

void func_801C531C(Obj801C52C0 *arg0) {
    arg0->unk36 = 0x102;
    arg0->unk108 = &D_801CC4B0;
    func_801CC464(arg0);
}

void func_801C534C(MsnBot *arg0) {
    MsnVec v;
    s32 s;

    func_800784F8(arg0, 0x190, 0x12C, 0x1F4);
    if (arg0->unk3C == 0x81) {
        if (arg0->unkD2 != 0) {
            arg0->unkD2--;
            goto up;
        }
        arg0->unk36 &= ~0x10;
    }
    func_80075FC0(arg0);
    func_80075BC0(arg0, &v);
    if (v.unk2 <= 0 || arg0->unkCE >= 0x4B1) {
        arg0->unkCE -= 0x80;
        if (arg0->unkCE < -0x500) {
            arg0->unkCE = -0x500;
        }
    } else {
    up:
        arg0->unkCE += 0x100;
        if (arg0->unkCE >= 0x2581) {
            arg0->unkCE = 0x2580;
        }
    }
    switch (arg0->unk3C) {
    case 2:
        func_80014728(arg0->unk10.unk2, &v);
    move:
        v.unk0 = v.unk0 >> 1;
        v.unk4 = v.unk4 >> 1;
        arg0->unkCC += v.unk0;
        arg0->unkD0 += v.unk4;
        s = (s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0;
        if (s > 0xE1000) {
            s = SquareRoot0(s);
            arg0->unkCC = (s16)arg0->unkCC * 0x3C0 / s;
            arg0->unkD0 = (s16)arg0->unkD0 * 0x3C0 / s;
        }
        break;
    case 3:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto move;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x400, &v);
        goto move;
    case 5:
        func_80014728(arg0->unk10.unk2 - 0x400, &v);
        goto move;
    default:
        func_800143B8(&arg0->unkCC, 0x80, 0x3C0, &arg0->unkCC);
        break;
    }
    func_8004C98C(0x80, (u8 *)D_801A5DC0 + 0x1000, &arg0->unk8, &arg0->unkCC, 100, 8000, 8500, 0, 50);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C561C(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    D_801A5DC8 = 0;
    switch (m) {
    case 1:
        func_800775B8(arg0, 0, 1, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 2:
        func_800775B8(arg0, 1, 1, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 3:
        func_800775B8(arg0, 2, 1, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 4:
        func_800775B8(arg0, 3, 1, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 5:
        func_800775B8(arg0, 4, 1, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 0x81:
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C534C);
        break;
    case 0:
    default:
        func_80076578(arg0, 0, 1, D_80076014);
        arg0->unk64.unkE = 0x200;
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* An actor's aim at its link (muzzle 1/0, a cast of 15000 skipping kind 8): a hit sets the motion's aim to the hit's
   angles and returns 1; otherwise clears it and returns 0. */
s32 func_801C575C(Obj801C52C0 *arg1) {
    MsnHit hit;
    MsnVec a;
    MsnActor *arg0 = (MsnActor *)arg1;

    if (func_800745D0(arg0, &a, 1, 0, 1, 1) != 0) {
        if (func_80073C2C(arg0->unk48, &a, arg0->unk10.unk2, 0, 8, arg0->unk36, 15000, -600, 600, -1600, 1600, &hit) != 0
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

void func_801C5850(Obj801C52C0 *arg0) {
    func_80078598(arg0);
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801CC9F4) != 0) {
            func_80078E1C(arg0);
        }
    } else {
        if (func_801C575C(arg0) != 0 && arg0->unk3F == 0) {
            func_80077B78(arg0, 0x17, arg0->unk0->unk1C, arg0->unk0->unk20, D_801CCA18, 1, 0, 1, 0, 0, arg0->unk48);
            arg0->unk148 = 0xF;
            arg0->unk14A[0] = 0xC8;
            arg0->unk14A[1] = 0xA0;
            arg0->unk14A[2] = 0x8C;
            arg0->unk15C = 1;
            arg0->unk3F = (rand() & 0x1F) + 0x32;
        }
        if (arg0->unk3F != 0) {
            arg0->unk3F--;
        }
    }
}

void func_801C5970(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(2000) - 1000;
    vec.unk4 = func_80014D78(2000) - 1000;
    vec.unk2 = -func_80014D78(2000);
    func_800759A4((Obj801C52C0_fdat000 *)arg0, arg1, (Sub801C55B4 *)&vec);
}

void func_801C59E0(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A18(arg0, arg1, &vec);
}

void func_801C5A48(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014DAC(2000);
    vec.unk4 = func_80014DAC(2000);
    vec.unk2 = -func_80014D30(1000);
    func_80075A54(arg0, arg1, &vec);
}

INCLUDE_RODATA("asm/USA/fdat044/nonmatchings/fdat044", D_801C4B40);

s32 func_801C5AB0(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    u32 r;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 4:
        if (arg0->unk40 != 0xFF) {
            arg0->unk40 = 0;
        }
        arg0->unk36 &= ~0x10;
        goto near;
    case 1 ... 2:
        r = rand() & 0xF;
        goto pick;
    case 5:
        break;
    default:
    near:
        if (d >= 7001) {
            func_801C5970((uptr)arg0, 2);
            break;
        }
        r = rand() & 0x3F;
    pick:
        switch (r) {
        case 0 ... 2:
            func_801C5970((uptr)arg0, 2);
            break;
        case 3:
            func_801C5970((uptr)arg0, 3);
            break;
        case 4 ... 5:
            func_801C59E0((uptr)arg0, 2);
            return 0;
        case 6 ... 7:
            func_801C5A48((uptr)arg0, 2);
            return 0;
        case 8:
            func_801C59E0((uptr)arg0, 3);
            return 0;
        case 11:
            func_801C5A48((uptr)arg0, 3);
            return 0;
        case 12:
            func_801C5970((uptr)arg0, 4);
            break;
        case 13:
            func_801C5970((uptr)arg0, 5);
            break;
        case 14:
            func_801C5970((uptr)arg0, 1);
            break;
        }
        break;
    }
    return 0;
}

void func_801C5C54(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk3D == 0xC0) {
        arg0->unk3C = 0x81;
        arg0->unk36 |= 0x10;
        func_80075798(arg0, arg1, arg2, arg3, 0xF33, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        func_800775B8(arg0, 0, 0, 0x200, &arg0->unkCC, func_801C534C);
        if (arg0->unk160 == 0) {
            func_80075418(arg0, arg1, arg4, 0x64, -1);
            arg0->unkD2 = -1;
        } else {
            arg0->unkD2 = func_80075750(arg0, arg4);
        }
        return;
    }
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x32, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C5D90(Obj801C52C0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C561C;
    arg0->unk54 = func_801C5AB0;
    arg0->unk58 = func_801C5850;
    arg0->unk5C = func_801C5C54;
    arg0->unk64.unk18 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

s32 func_801C5E28(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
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
                D_801CCA38.unk11 = D_801CCA3C.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801CCA38.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801CCA38);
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

void func_801C6080(Obj801C52C0 *arg0) {
    Sub801C5578 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C5E28;
}

void func_801C60BC(Obj801C60BC *arg0) {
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

void func_801C617C(MsnObj *arg0) {
    u8 unused[0x90];
    MsnTask *task;

    task = (MsnTask *)func_80072120(2);
    arg0->unk2C = task;
    task->unk10 = (MsnArea *)arg0 - (MsnArea *)D_801D0B68;
    arg0->unk2C->unk0 = func_801C60BC;
}

void func_801C61D0(Obj801C5F00 *arg0) {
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

void func_801C6234(Obj801C5F00 *arg0) {
    u8 num;
    s32 count;
    Elem801C8B7C *elem;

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

void func_801C62AC(Obj801C572C *arg0) {
    Sub801C572C *task;

    task = arg0->unk14 = func_80073674(0);
    switch (arg0->unk22) {
    case 0:
        task->unk0 = func_801C61D0;
        break;
    case 1:
        task->unk0 = func_801C6234;
        break;
    }
}

void func_801C6318(MsnNode *arg0) {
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

void func_801C6634(Obj801C572C *arg0) {
    Sub801C572C *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6318;
}

void func_801C6670(void) {
}

s32 func_801C6678(s32 arg0) {
    if (D_8019F528 == 0) {
        switch (arg0) {
        case 0:
            if (D_801CCA40 < 2) {
                func_800529F0(0, 0, 0x31);
                D_8019F52C += D_8019F52C >> 1;
            }
            break;
        case 1:
            func_800529F0(0, 0, 0x68);
            D_8019F52C = 0;
            func_8004C318(0x80);
            break;
        }
    }
    return 1;
}

void func_801C6718(Obj801C6718 *arg0) {
    arg0->unk4 += arg0->unk26;
    arg0->unk26 += 4;
    arg0->unkBA += arg0->unk18;
    arg0->unk18 += arg0->unk1A;
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
    if (arg0->unkBA <= arg0->unk1C) {
        arg0->unk12 = 0;
    }
}

/* An ending's effect step: from frame 110 (D_801CCA48) it sinks 750 a frame at full size (func_80056B54), the screen
   fading to black at 158 and back up from there, the music fading from 200, and it stops below -31000; before that,
   a trail around node 13 (func_80086BC4, func_801C6718) each frame. The trail's size is stored through the pointer
   before the call sets it, as retail does.
   The colour constant is followed by a pad word (JTBL_PAD). */
void func_801C67A0(Fx801C67A0 *arg0) {
    u8 c[4] = { 0xFA, 0xFA, 0xFA, 0 };
    Fx801C67A0 *e;
    MsnVec p;
    s32 v;
    u8 *f;

    if (D_801CCA48 >= 0x6E) {
        arg0->unkBA = 2000;
        arg0->unk4 -= 750;
        arg0->unkE = func_8006E6B4(arg0->unkE, (Obj801C6718 *)arg0);
        func_80056B54(0, arg0, 0, arg0->unkE, 0xFFFF, c, 5000);
        if (D_801CCA48 == 0x9E) {
            D_801AC8A0 = D_801AC8A1 = D_801AC8A2 = 0;
        } else if (D_801CCA48 > 0x9E) {
            D_801AC8A3 = 1;
            v = D_801AC8A2 + 8;
            if (v >= 0x100) {
                v = 0xFF;
            }
            D_801AC8A0 = D_801AC8A1 = D_801AC8A2 = v;
        }
        if (D_801CCA48 >= 200) {
            f = &D_80041BBB;
            *f -= 6;
            if (*f > 0x80) {
                *f = 0;
            }
            SsSetMVol(*f, *f);
        }
        if (arg0->unk0 < -0x7918) {
            arg0->unk12 = 0;
        }
    } else {
        e->unkBA = (rsin(D_801AC81C << 8) + 1000) >> 2;
        p.unk0 = gMsnNodes[13].unk0 + func_80014DAC(1500);
        p.unk2 = gMsnNodes[13].unk2 + func_80014DAC(1500);
        p.unk4 = gMsnNodes[13].unk4 + func_80014D78(6000);
        e = func_80086BC4(0, &p, 0x23, 0x14, 0xF, -1, 0x14);
        e->unk14 = func_801C6718;
        e->unk26 = 0x32;
    }
    D_801CCA48++;
}

/* The ending's frame step: func_8008A80C; while D_8019F528 is 0, by stage (D_801CCA40): 0 plays music 0x30, 0x2F and
   0x32 at frames 0x2C, 0x9A and 0x11E (D_801CCA44) and then starts timer 0xF78 when func_80052338 allows; 1 plays
   0x33 and 0x34 once the clock D_8019F52C is under 5 (and clears it); 2 starts timer 0x528; 3-5 play 0x35-0x37 under
   0x2C1, 0x109 and 0x9B. From stage 3, at clock 2 the sinking effect (func_80086BC4, func_801C67A0) and the ending
   (func_8008C2FC 0x204, D_8019F528, D_8019F524); before, under 0x529, a ring of six bursts round area 11 widening each
   frame (func_80085A14). */
void func_801C6A00(void) {
    MsnVec r;
    u8 unused[8];
    MsnVec a;
    MsnVec b;
    s32 i;
    s32 c;
    s32 s;
    s32 m;
    u16 k;

    func_8008A80C();
    if (D_8019F528 != 0) {
        return;
    }
    switch (D_801CCA40) {
    case 0:
        if (D_801CCA44 == 0x2C) {
            func_800529F0(0, 0, 0x30);
        } else if (D_801CCA44 == 0x9A) {
            func_800529F0(0, 0, 0x2F);
        } else if (D_801CCA44 == 0x11E) {
            func_800529F0(0, 0, 0x32);
        } else if (D_801CCA44 > 0x11E && func_80052338() != 0) {
            func_8008A778(0xF78, 0x100, 0x8B);
            D_801CCA40++;
        }
        D_801CCA44++;
        break;
    case 1:
        if (D_8019F52C_a[0] < 5) {
            D_8019F52C_a[0] = 0;
            func_800529F0(0, 0, 0x33);
            func_800529F0(0, 0, 0x34);
            D_801CCA40++;
        }
        break;
    case 2:
        if (func_80052338() != 0) {
            func_8008A778(0x528, 0x100, 0x8B);
            D_801CCA40++;
        }
        break;
    case 3:
        if (D_8019F52C < 0x2C1) {
            func_800529F0(0, 0, 0x35);
            D_801CCA40++;
        }
        break;
    case 4:
        if (D_8019F52C < 0x109) {
            func_800529F0(0, 0, 0x36);
            D_801CCA40++;
        }
        break;
    case 5:
        if (D_8019F52C < 0x9B) {
            func_800529F0(0, 0, 0x37);
            D_801CCA40++;
        }
        break;
    }
    if (D_801CCA40 >= 3) {
        k = D_8019F52C;
        if (k < 3) {
            if (k == 2) {
                D_801CCA48 = 0;
                func_80086BC4(0, &D_801D0E38, 0x23, 2000, 0, 0, 0)->unk14 = func_801C67A0;
                func_8008C2FC(0x204);
                D_8019F528 = 1;
                D_8019F524 = 0x200;
            }
        } else if (k < 0x529) {
            i = 6;
            c = 0x526 - D_801CCA4C;
            D_801CCA50 += D_801CCA4C >> 2;
            do {
                i--;
                s = rsin(D_801CCA50);
                m = rcos(D_801CCA50);
                r.unk2 = ((c * s) >> 13) + 0x800;
                r.unk0 = (c * m) >> 13;
                func_80014774(&r, &a);
                b = a;
                a.unk0 = D_801D0E38.unk0 + (a.unk0 >> 4);
                a.unk2 = D_801D0E38.unk2 + (a.unk2 >> 4);
                a.unk4 = D_801D0E38.unk4 + (a.unk4 >> 4) - 2000;
                m = D_801CCA4C + (rand() & 0x7F);
                m = (m * m) >> 8;
                b.unk0 = D_801D0E38.unk0 + ((b.unk0 * m) >> 11);
                b.unk2 = D_801D0E38.unk2 + ((b.unk2 * m) >> 11);
                b.unk4 = D_801D0E38.unk4 + ((b.unk4 * m) >> 11) - 2000;
                func_80085A14(0, &a, &b, 4, &D_801CCA54[rand() & 3], 10)->unk12 = 0;
                D_801CCA50 += 0x2AA;
            } while (i != 0);
            D_801CCA4C++;
        }
    }
}

void func_801C6ECC(Obj801C52C0 *arg0) {
    if (!(arg0->unk148 & 0xF)) {
        func_8004CE44(arg0->unk108->unk3A, &arg0->unk8, 0x64, -0x50);
        return;
    }
    func_8004CC30(arg0->unk108->unk3B, D_801A5DC0->unk1000, &arg0->unk8, 0x64, 0x1F40, 0x2710, -0x30);
}

void func_801C6F4C(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk148 &= 0xFFF0;
    arg0->unk15C &= ~arg1->unk38;
}

void func_801C6F74(Obj801C52C0 *arg0, Sub801C5634 *arg1) {
    u16 mask;

    arg0->unk148 |= 0xF;
    mask = arg1->unk38;
    if (arg0->unk15C & mask) {
        arg0->unk15C &= ~mask;
        arg0->unk14A[0] = 0x3C;
        arg0->unk14A[1] = 0x28;
        arg0->unk14A[2] = 0x14;
    } else {
        arg0->unk15C |= mask;
        arg0->unk14A[0] = 0xB4;
        arg0->unk14A[1] = 0xA0;
        arg0->unk14A[2] = 0x8C;
    }
}

void func_801C6FE0(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk2D;
}

void func_801C6FFC(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk2D);
}

void func_801C701C(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C |= 1 << arg1->unk6;
}

void func_801C7038(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk6;
}

void func_801C7054(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk6);
}

void func_801C7074(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk9;
}

void func_801C7090(Obj801C52C0_fdat000 *arg0, Sub801C5634 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk9);
}

void func_801C70B0(Obj801C52C0 *arg0, s32 arg1) {
    if (arg0->unk3D != 0xB0) {
        func_8004DE88(&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 7;
        arg0->unkCC.unk4 <<= 7;
    }
    arg0->unk15C = 0;
    func_800775B8(arg0, arg1, 1, 0x200, &arg0->unkCC, func_801C75D0);
    arg0->unk3C = 0x41;
    arg0->unk41 = 0x41;
}

void func_801C714C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4) {
    MsnVec v;
    s32 unused[2];
    MsnVec r;
    MsnVec out;
    MsnVec w;
    s32 x;
    s32 z;
    s32 n;

    func_80076548(arg0, 0x10, func_801C7304);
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

void func_801C7304(MsnActor *arg0) {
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

void func_801C75D0(MsnActor *arg0) {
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
            func_801C6ECC(arg0);
            func_801C6F74(arg0, def);
            goto low;
        }
    }
rise:
    t = arg0->unkCE + 0x100;
    arg0->unkCE = t;
    if ((s16)t >= 0x2581) {
        arg0->unkCE = 0x2580;
    }
    func_801C6F4C(arg0, def);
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

void func_801C78BC(MsnActor *arg0) {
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
    func_801C6ECC(arg0);
    func_801C6F74(arg0, def);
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

void func_801C7BC0(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2) {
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

void func_801C7EB0(MsnActor *arg0) {
    MsnDef *def;
    u32 f;
    s32 m;

    def = arg0->unk108;
    func_80075FC0(arg0);
    if ((u32)(arg0->unk64.unkA - 3) < 9) {
        func_801C6ECC(arg0);
        func_801C6F74(arg0, def);
    } else {
        func_801C6F4C(arg0, def);
    }
    f = arg0->unk64.unkA;
    if (f < 0x15) {
        if ((s16)f == 8) {
            func_8004CE44(def->unk4A, &arg0->unk8, 0x78, 0);
        }
        func_801C6FE0(arg0, def);
    } else {
        func_801C6FFC(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk46 < m && m < def->unk47) {
        func_801C7BC0(arg0, def, &def->unk3C);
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

void func_801C8064(MsnActor *arg0) {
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
        func_801C6F74(arg0, def);
    } else {
        t = arg0->unkCE + 0x100;
        arg0->unkCE = t;
        if ((s16)t >= 0x2581) {
            arg0->unkCE = 0x2580;
        }
        func_801C6F4C(arg0, def);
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
        func_801C6FE0(arg0, def);
    } else {
        func_8007A0E4(arg0, def);
    }
    m = (s16)arg0->unk64.unkA;
    if (def->unk48 < m && m < def->unk49) {
        b = def->unk3C;
        b.unk2 *= 4;
        func_801C7BC0(arg0, def, &b);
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

void func_801C8340(MsnActor *arg0) {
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

s32 func_801C8448(MsnNode *arg0, s32 arg1) {
    if (arg0->unk28 == arg1) {
        return 1;
    }
    if (arg0->unk29 == arg1) {
        return 1;
    }
    if (*(u16 *)&arg0->unk28 == 0) {
        return 0;
    }
    if (arg0->unk28 != 0 && func_801C8448(&gMsnNodes[arg0->unk28], arg1)) {
        return 1;
    }
    if (arg0->unk29 != 0 && func_801C8448(&gMsnNodes[arg0->unk29], arg1)) {
        return 1;
    }
    return 0;
}

s32 func_801C8518(MsnNode *arg0, s32 arg1, s32 arg2) {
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
        a = func_801C8518(&gMsnNodes[arg0->unk28], arg1, arg2);
    } else {
        a = 9999;
    }
    if (arg0->unk29 != 0) {
        b = func_801C8518(&gMsnNodes[arg0->unk29], arg1, arg2);
    } else {
        b = 9999;
    }
    if (a <= b) {
        return a;
    }
    return b;
}

void func_801C8628(MsnActor *arg0, s32 arg1, u32 *arg2) {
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
            (i == arg1 || func_801C8448(m, arg1))) {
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

s32 func_801C87F0(MsnActor *arg0, s32 arg1) {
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
        func_801C8628(arg0, arg0->unk124, bits);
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

void func_801C8B7C(Obj801C52C0_fdat000 *arg0, s32 arg1) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, &D_80039C78);
    } else {
        func_80075B08(arg0, arg1, &D_80198B08[arg0->unk126]);
    }
}

void func_801C8BDC(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_80075A90(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801C8C38(MsnActor *arg0, s32 arg1, MsnVec *arg2) {
    if (arg0->unk126 == -1) {
        func_800759A4(arg0, arg1, arg2);
    } else {
        func_80075B08(arg0, arg1, &gMsnNodes[arg0->unk126]);
    }
}

void func_801C8C94(MsnActor *arg0, u32 arg1) {
    MsnVec v;

    if (arg1 < 9) {
        if (arg0->unk3D == 0xB0) {
            func_801C8B7C(arg0, 0x38);
            return;
        }
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801C8BDC(arg0, 0x41, &v);
            return;
        }
        v.unk0 = func_80014D78(0x1F4) - 0xFA;
        v.unk4 = func_80014D78(0x1F4) - 0xFA;
        v.unk2 = 0;
        func_801C8C38(arg0, arg1, &v);
        return;
    }
    if ((u32)(arg1 - 0x30) < 8) {
        if (arg0->unk3D == 0xC0) {
            v.unk4 = 0;
            v.unk0 = 0;
            v.unk2 = 0x7FFF;
            func_801C8BDC(arg0, 0x41, &v);
            return;
        }
        func_801C8B7C(arg0, arg1);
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
                func_801C8BDC(arg0, arg1, &v);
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
            func_801C8BDC(arg0, 0x40, &v);
        }
    }
}

s32 func_801C8ED4(MsnActor *arg0, s32 arg1, ...) {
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
            func_80075B08((Obj801C52C0_fdat000 *)arg0, def->unkCE, (Elem801C8B7C *)&v);
            break;
        case 0x41:
            v.unk2 = (arg2[0].unk2 + arg2[1].unk2) >> 1;
            func_80075B08((Obj801C52C0_fdat000 *)arg0, def->unkCE, (Elem801C8B7C *)&v);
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
            x = func_801C8518(&gMsnNodes[n->unk28], arg0->unk124, 0);
            if (func_801C8518(&gMsnNodes[n->unk29], arg0->unk124, 0) >= x) {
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
        if (arg0->unkFE != 0 && ((s32 (*)())func_801C87F0)(arg0) != 0) {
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
            func_801C8C94(arg0, k[def->unk397]);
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

s32 func_801C9434(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3) {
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

void func_801C96C0(MsnActor *arg0, MsnAttack *arg1) {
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
    hit = func_801C9434(arg0, arg1, 0, t->unk0);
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
                        func_801C714C(arg0, 0, 0, 0x100, &arg0->unkCC);
                    }
                }
                switch (arg1->unk2 & 0xF) {
                default:
                    goto shot;
                case 0:
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CCA64, 0x14, 3, 0x78,
                                  D_801CCA68, D_801CCA6C, 0, 4);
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
                    func_80085E98(arg0, &arg1->unk22, seg, &seg[1], t->unk0, arg1->unk12, 7, D_801CCA70, 0x14, 3, 0x78,
                                  D_801CCA74, D_801CCA78, 0, 4);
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

void func_801C9E94(MsnActor *arg0, MsnAttack *arg1) {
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
    hit = func_801C9434(arg0, arg1, 0, spd);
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

void func_801CA204(MsnActor *arg0, MsnAttack *arg1) {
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
            func_801C9434(arg0, arg1, 0, 0);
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

s32 func_801CA580(MsnActor *arg0, MsnVec *arg1) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = arg1->unk0 - arg0->unk8.unk0;
    dy = arg1->unk2 - arg0->unk8.unk2;
    dz = arg1->unk4 - arg0->unk8.unk4;
    return abs(dx) + abs(dy) + abs(dz);
}

void func_801CA5D4(MsnActor *arg0) {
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
                e = func_80086F20(0, &p->unk4, 0x29, 0x14, (rand() & 1) + 3, D_801CCAC4, D_8019F52E, D_801CCACC,
                                  D_801CCAD0);
                p++;
                e->unk12 = 0x50;
            } while (i != 0);
        }
        if (func_800754D0(arg0, &D_801CCA7C[def->unk4B]) != 0) {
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
            func_801C9E94(arg0, a);
            break;
        case 1:
            func_801CA204(arg0, a);
            break;
        case 2:
            func_801C96C0(arg0, a);
            break;
        }
    }
}

void func_801CAAE4(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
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
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8340);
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
            func_800778B8(arg0, k, 0x400, (MsnVec *)&arg0->unkCC, func_80075750(arg0, arg1->unk4), func_801C75D0);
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

void func_801CAE30(Obj801C52C0_fdat000 *arg0) {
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

void func_801CAED0(Obj801CAED0 *arg0) {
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

s32 func_801CB00C(MsnActor *arg0) {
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

void func_801CB134(MsnActor *arg0, s32 arg1) {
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
            func_8004DE88((Sub801C52C0 *)&arg0->unk64, (Sub801C5C04 *)&arg0->unkCC);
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
            D_801A5DC8_a[0] = 1;
            r = func_80074FA4(arg0, &v);
            D_801A5DC8_a[0] = 0;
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
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x1A);
            return;
        case 3:
        case 4:
        case 0x34:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x20);
            return;
        case 5:
        case 6:
        case 0x35:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x21);
            return;
        case 0xE:
        case 0xF:
        case 0x31:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x1B);
            return;
        case 0x10:
        case 0x11:
        case 0x36:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x22);
            return;
        case 0x12:
        case 0x13:
        case 0x37:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x23);
            return;
        case 8:
        case 9:
        case 0x32:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x1C);
            return;
        case 0xB:
        case 0xC:
        case 0x33:
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x1D);
            return;
        case 0x2D:
        case 0x2E:
            arg0->unk36 &= 0xFFEF;
            func_801C70B0((Obj801C52C0_fdat000 *)arg0, 0x18);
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
                func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CAED0);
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
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CAED0);
            } else {
                func_800766E0(arg0, 8, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CB00C(arg0) != 0) {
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
                func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CAED0);
            } else {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
            }
            break;
        default:
            if (func_801CB00C(arg0) != 0) {
                func_800766E0(arg0, 0xB, 1, 0, 0, NULL, D_800760DC);
                arg0->unk64.unkE = def->unk22;
                break;
            }
            break;
        }
        break;
    case 0:
        if (func_801CB00C(arg0) != 0) {
            func_80076578(arg0, 0, 1, D_80076014);
            arg0->unk64.unkE = def->unk22;
            break;
        }
        break;
    case 0x40:
        if (arg0->unk3D != 0xC0) {
            if (func_801CB00C(arg0) != 0) {
                if (arg0->unk64.unk0 == 0x38) {
                    func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
                    goto slow;
                }
                func_80076A84(arg0, 0x16, 1, 0xFF, def->unkD, D_800760DC);
            }
        } else {
        stagger:
            func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x19, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        }
        break;
    case 0x41:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1A, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x42:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x20, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x43:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x21, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x44:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1B, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x45:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x22, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x46:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x23, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x47:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1C, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x48:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x1D, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x4B:
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x18, 1, def->unk22, (Sub801C5C04 *)&arg0->unkCC, func_801C75D0);
        break;
    case 0x60:
        func_801C6F4C((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
        if (arg0->unk64.unk0 != 0x17) {
            arg0->unk15C = 0;
            arg0->unk148 = 0;
            func_8004CE44(0xE, (Sub801C5C04 *)&arg0->unk8, 60, 0);
        }
        switch (k) {
        case 1:
            func_800766E0(arg0, 2, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 2:
            func_800766E0(arg0, 4, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 3:
            func_800766E0(arg0, 6, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 6:
            func_800766E0(arg0, 0xF, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 7:
            func_800766E0(arg0, 0x11, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 8:
            func_800766E0(arg0, 0x13, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 4:
            func_800766E0(arg0, 9, 1, 0, 2, def->unk1, func_801CAED0);
            arg1 = k;
            arg0->unk64.unkE = def->unk22;
            arg0->unk36 &= 0xFFEF;
            break;
        case 5:
            func_800766E0(arg0, 0xC, 1, 0, 2, def->unk1, func_801CAED0);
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
        func_801C6F4C((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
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
                func_8007847C((Obj801CAED0 *)arg0, 100, 5, 300, 700, 100, 300, 0x40);
            }
        }
        break;
    case 0x30:
        func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x31:
        func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x32:
        func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x35:
        func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x37:
        func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x33:
        func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x34:
        func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x36:
        func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
        break;
    case 0x38:
        if (((s16)arg0->unkCC >= 0 ? (s16)arg0->unkCC : -(s16)arg0->unkCC) >= 21
            || ((s16)arg0->unkD0 >= 0 ? (s16)arg0->unkD0 : -(s16)arg0->unkD0) >= 21) {
            r = -ratan2((s16)arg0->unkCC, (s16)arg0->unkD0);
        r = r - arg0->unk10.unk2 + 0x100;
        switch (r >> 9 & 7) {
            case 0:
                func_8007732C(arg0, 0x31, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 1:
                func_8007732C(arg0, 0x37, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 2:
                func_8007732C(arg0, 0x33, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 3:
                func_8007732C(arg0, 0x35, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 4:
                func_8007732C(arg0, 0x30, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 5:
                func_8007732C(arg0, 0x34, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 6:
                func_8007732C(arg0, 0x32, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            case 7:
                func_8007732C(arg0, 0x36, 1, def->unk22, (MsnVec *)&arg0->unkCC, func_801C78BC);
                break;
            }
            break;
        }
        func_80076578(arg0, 0, 1, D_80076014);
        func_801C6F4C((Obj801C52C0_fdat000 *)arg0, (Sub801C5634 *)def);
        arg0->unk64.unkE = def->unk22;
        break;
    case 0x20:
        if (arg0->unk64.unk0 == 0x38 && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800766E0(arg0, 0x38, 1, 0, 0, NULL, func_801C7EB0);
    slow:
        arg0->unk64.unkE = 0x400;
        break;
    case 0x21:
        if (arg0->unk64.unk0 == 0x2F && func_8004EBF8(&arg0->unk64) != 0) {
            arg0->unk36 &= 0xFFEF;
        }
        func_800775B8((Obj801C52C0_fdat000 *)arg0, 0x2F, 1, 0x400, (Sub801C5C04 *)&arg0->unkCC, func_801C8064);
        break;
    case 0x22:
        if ((u32)(arg0->unk64.unk0 - 0x2D) >= 2) {
            *(MsnVec *)&arg0->unkCC = *(MsnVec *)&D_80039C78;
        }
        func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8340);
        break;
    case 0x23:
        if (arg0->unk64.unkC < 0) {
            if (func_8004EBF8(&arg0->unk64) != 0) {
                arg0->unk36 &= 0xFFEF;
            }
            func_80077170(arg0, arg0->unk135, -1, (MsnVec *)&arg0->unkCC, func_801C8340);
        } else {
            func_80077170(arg0, arg0->unk135, 1, (MsnVec *)&arg0->unkCC, func_801C8340);
            arg0->unk64.unkC = -1;
            arg0->unk64.unk6 = arg0->unk28;
            arg0->unk64.unk8 = arg0->unk2A;
        }
        break;
    case 0x80:
        func_8007790C(arg0, arg0->unk64.unk0, 1, 0x400, (MsnVec *)&arg0->unkCC, -1, D_800764C4);
        break;
    case 0x81:
        func_800778B8(arg0, arg0->unk64.unk0, 0x400, (MsnVec *)&arg0->unkCC, -1, func_801C75D0);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = arg1;
    }
}

void func_801CC464(Obj801C52C0 *arg0) {
    arg0->unk50 = func_801CB134;
    arg0->unk54 = func_801C8ED4;
    arg0->unk58 = func_801CA5D4;
    arg0->unk5C = func_801CAAE4;
    func_801CAE30(arg0);
}
