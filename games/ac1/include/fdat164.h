#ifndef FDAT164_H
#define FDAT164_H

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

typedef struct Obj801B82DC {
    u8 _pad0[0x14];
    Sub801C5550 * __ptr32 unk14;
} Obj801B82DC;

typedef struct Sub801C8DCC {
    u8 _pad0[0x8];
    u16 unk8;
} Sub801C8DCC;

/* @externs */
Sub801C5550 *func_80072834(s32 arg0);
void func_801C8C90();
extern u16 D_80040FB0;
extern Sub801C8DCC * __ptr32 D_80041338;
extern u16 D_8004134C;
extern Sub801C8DCC * __ptr32 D_800416D4;

/* @externs: GTE render paths (fork) */
s32 func_80071BC0();
extern MsnVec D_80039C78;
void func_801C8580(MsnArea *arg0);
extern MsnFx D_801C8E3C;
extern MsnFx D_801C8E40;
void func_8006C678(MsnObj *arg0);
void func_8008544C(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 *arg4);
void func_80085E54(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_800861F4(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnGame D_80040FA0[];
extern u16 D_801AB68A;

#ifdef AC_NATIVE
#ifdef AC1_STAGE_FOR_FDAT203
extern MsnGame * __ptr32 D_80039D30;
extern u16 D_80194740;
#endif
Sub801C5550 *func_800712E0(s32 arg0);
void func_8004CECC(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
#endif
#endif /* FDAT164_H */
s32 func_801C87F4(MsnObj *arg0, s32 arg1, s32 arg2, ...);
