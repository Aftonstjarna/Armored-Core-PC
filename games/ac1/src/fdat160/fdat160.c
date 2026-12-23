#include "common.h"
#include "mission.h"
#include "fdat160.h"

void func_801C8580(MsnMine *arg0) {
    MsnMineTask *t;
    MsnSmoke *e;
    s32 dx;
    s32 dy;
    s32 dz;

    t = arg0->unk14;
    if (!(t->unk8 & 7) && (((u32 *)D_801B4158)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F)))) {
        dx = gMsnActors[0].unk8.unk0 - arg0->unk0;
        dy = gMsnActors[0].unk8.unk2 - arg0->unk2;
        dz = gMsnActors[0].unk8.unk4 - arg0->unk4;
        if (SquareRoot0(dx * dx + dy * dy + dz * dz) < 6000) {
            e = func_800852B0(0, arg0, D_801C8F44);
            e->unk10 = 5;
            e->unkBC = 200;
            e->unkBA = 200;
            e->unkBE = 100;
        }
    }
    t->unk8++;
}

void func_801C86A4(Obj801C6870 *arg0) {
    arg0->unkA += 0x80;
}

void func_801C86B8(MsnMine *arg0) {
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
    arg0->unkE = func_8006D990(arg0->unkE, arg0);
}

/* A proximity mine's step: every 8th frame, sets itself off (func_801C89F0) for each player within its radius. */
void func_801C88E4(MsnMine *arg0) {
    MsnMineTask *t;
    MsnActor *a;
    s32 i;
    MsnVec v;
    MsnShot shot;
    s32 dx;
    s32 dy;
    s32 dz;

    t = arg0->unk14;
    if ((++t->unk8 & 7) == 0) {
        a = gMsnActors;
        for (i = 2; i != 0; a++, i--) {
            if (a->unk0 != NULL) {
                dx = (a->unk8.unk0 - arg0->unk0) >> 2;
                dy = (a->unk8.unk2 - arg0->unk2) >> 2;
                dz = (a->unk8.unk4 - arg0->unk4) >> 2;
                if ((u32)(dx * dx + dy * dy + dz * dz) < (u32)t->unkC) {
                    func_801C89F0(arg0, &shot, &v, &v, 0);
                }
            }
        }
    }
}

s32 func_801C89F0(MsnMine *arg0, MsnShot *arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4) {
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
        func_80072330();
        if (((u32 *)D_801B4158)[(s16)arg0->unkE >> 5] & (1 << (arg0->unkE & 0x1F))) {
            v.unk0 = arg0->unk0;
            v.unk4 = arg0->unk4;
            v.unk2 = arg0->unk2 - (arg0->unk20 >> 1);
            func_800852B0(0, &v, D_801C8F48);
            func_80085E54(arg0, &v, 0xA, 0x14, 8, 0);
        }
        if (arg0->unk24 != 0) {
            fx.unk0 = 0x17;
            fx.unk2 = arg0->unk26;
            fx.unk4 = arg0->unk25;
            fx.unk8 = *(MsnVec *)&arg0->unk0;
            func_800861F4(0, arg0, &fx, arg0->unk24, 1);
        }
        if (arg0->unk22 != 0) {
            arg0->unk6 = gMsnNodes[arg0->unk22].unk6;
            t->unk0 = func_801C8580;
            t->unk8 = 0;
        } else {
            arg0->unk6 = -1;
            arg0->unk14 = NULL;
            arg0->unk1C |= 0x8000;
            func_80072330();
        }
        return 0;
    }
}

void func_801C8BA8(Obj801B82DC *arg0) {
    Sub801C5550 *task;
    u16 n;

    task = func_80072834(8);
    arg0->unk14 = task;
    task->unk4 = func_801C89F0;
    switch (arg0->unk23) {
    case 1:
        arg0->unk14->unk0 = func_801C86A4;
        break;
    case 2:
        arg0->unk14->unk0 = func_801C86B8;
        arg0->unk14->unkC = (u32)&D_801A4C68[arg0->unk28];
        break;
    case 3:
        arg0->unk14->unk0 = func_801C88E4;
        n = arg0->unk28;
        arg0->unk14->unkC = (u32)(n * n) >> 4;
        arg0->unk14->unk8 = rand() & 0x1F;
        break;
    }
    arg0->unk14->unk9 = 0;
}

/* A goal node's box check (FDAT_004's func_801C6A64's first half, on the mission state): sets bit arg2 while the
   player stands in the box, and publishes the box of nodes 1 and 2. */
void func_801C8CBC(MsnGame *arg0, MsnBox *arg1, s32 arg2) {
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

/* A goal node's task step (FDAT_160-166): builds its goal box and, while there is a player, checks it against both
   mission states (func_801C8CBC; the two are D_80040FA0[0] and [1]). */
void func_801C8E08(MsnNode *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (D_801AB68A != 0xFFFF) {
        func_801C8CBC(&D_80040FA0[0], &b, arg0->unk28);
        func_801C8CBC(&D_80040FA0[1], &b, arg0->unk28);
    }
}

void func_801C8F00(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_80072834(0);
    arg0->unk14 = task;
    task->unk0 = func_801C8E08;
}

void func_801C8F3C(void) {
}

INCLUDE_RODATA("asm/USA/fdat160/nonmatchings/fdat160", D_801C8460);
