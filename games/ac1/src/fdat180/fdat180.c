#include "common.h"
#include "mission.h"
#include "fdat180.h"

void func_801B81E8(MsnArea *arg0) {
    MsnZoneArg *p;
    s32 i;

    i = arg0 - (MsnArea *)D_801C40F0;
    if (((u32 *)D_801A3DE8)[i >> 5] & (1 << (i & 0x1F))) {
        p = (MsnZoneArg *)arg0->unk38;
        func_8004D82C((MsnVec *)&arg0->unk18, (MsnVec *)&arg0->unk20, p->unk0, p->unk2, p->unk3, p->unk4, p->unk5, p->unk6);
    }
}

void func_801B8280(Obj801B8280 *arg0) {
    s32 unused[0x24];
    Sub801C5550 *task;

    task = func_800714A4(0);
    arg0->unk2C = task;
    task->unk0 = func_801B81E8;
    arg0->unk2C->unk4 = NULL;
}

void func_801B82C8(Obj801C6720 *arg0) {
    arg0->unkA += 0x20;
}

void func_801B82DC(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B82C8;
}

void func_801B8318(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D82C(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801B83F8(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B8318;
}

void func_801B8434(MsnGame *arg0, MsnBox *arg1, s32 arg2) {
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

/* A goal node's task step (FDAT_180-186): builds its goal box and, while there is a player, checks it against both
   mission states (func_801B8434). */
void func_801B8580(MsnNode *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    if (D_8019B492 != 0xFFFF) {
        func_801B8434(D_80039D30, &b, arg0->unk28);
        func_801B8434(D_80039D34, &b, arg0->unk28);
    }
}

void func_801B8670(Obj801B82DC *arg0) {
    Sub801C5550 *task;

    task = func_800729F8(0);
    arg0->unk14 = task;
    task->unk0 = func_801B8580;
}

void func_801B86AC(void) {
}

void func_801B86B4(void) {
    func_80056668(1, 0x1FB, 1, 1, 2, 0xD, 1);
}

INCLUDE_RODATA("asm/USA/fdat180/nonmatchings/fdat180", D_801B80C8);
