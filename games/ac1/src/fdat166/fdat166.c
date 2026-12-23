#include "common.h"
#include "mission.h"
#include "fdat166.h"

void func_801C8580(MsnGame *arg0, MsnBox *arg1, s32 arg2) {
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

void func_801C86CC(MsnNode *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (D_801AB68A != 0xFFFF) {
        func_801C8580(&D_80040FA0[0], &b, arg0->unk28);
        func_801C8580(&D_80040FA0[1], &b, arg0->unk28);
    }
}

void func_801C87C4(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_80072834(0);
    arg0->unk14 = task;
    task->unk0 = func_801C86CC;
}

void func_801C8800(void) {
}

INCLUDE_RODATA("asm/USA/fdat166/nonmatchings/fdat166", D_801C8460);
