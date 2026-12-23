#ifndef FDAT182_H
#define FDAT182_H

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
#endif

/* @types */
typedef struct Sub801C5550 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5550;

typedef struct Obj801B8280 {
    u8 _pad0[0x2C];
    Sub801C5550 * __ptr32 unk2C;
} Obj801B8280;

typedef struct Obj801B82DC {
    u8 _pad0[0x14];
    Sub801C5550 * __ptr32 unk14;
} Obj801B82DC;

typedef struct Obj801C7360 {
    u8 _pad0[0x8];
    u16 unk8;
    u16 unkA;
    u16 unkC;
    u8 _padE[0x14];
    u16 unk22;
    u16 unk24;
    u16 unk26;
} Obj801C7360;

/* @externs */
Sub801C5550 *func_800714A4(s32 arg0);
s32 func_801B81E8(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801B847C();
Sub801C5550 *func_800729F8(s32 arg0);
void func_801B859C(Obj801C7360 *arg0);
void func_801B860C();
void func_801B8874();

/* @externs: GTE render paths (fork) */
extern MsnGame * __ptr32 D_80039D30;
extern MsnGame * __ptr32 D_80039D34;
extern u16 D_8019B492;
void func_8004D82C(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern MsnFx D_801B89A8;
extern MsnFx D_801B89AC;
void func_8004D04C(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006C83C(MsnObj *arg0);
s32 func_8006C8FC();
void func_8008569C(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800860A4(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80086444(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
s32 func_80088D2C(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);

#endif /* FDAT182_H */
/* FDAT_182's mission script block: two loader records, then the actors. */
typedef struct Scr8019B4F8 {
    MsnRec unk0[2];
    MsnActor unk58[2];
} Scr8019B4F8;
extern Scr8019B4F8 D_8019B4F8;
