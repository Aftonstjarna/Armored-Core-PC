#ifndef FDAT070_H
#define FDAT070_H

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
typedef struct Sub801C5638 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5638;

typedef struct Obj801C5638 {
    u8 _pad0[0x2C];
    Sub801C5638 * __ptr32 unk2C;
} Obj801C5638;

/* @externs */
Sub801C5638 *func_80072120(s32 arg0);
s32 func_801C53E0(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C5674();
void func_8008A80C();

/* @externs: GTE render paths (fork) */
extern MsnVec D_80039C78;
extern u8 D_801C5864[];
extern u8 D_801C5870[];
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_800759A4(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C51A8(MsnActor *arg0, s32 arg1, ...);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s16 func_80075EB4(void);
extern u8 D_801C5800[];
extern u8 D_801C5824[];
extern u8 D_801C5844[];
s32 func_800754D0();
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78();
#endif
s32 func_800781E8();
void func_80078E1C();
s32 func_801C4EDC(MsnActor *arg0);
void func_801C4FD0(MsnActor *arg0);
s32 func_80073C2C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_80075418(MsnBot *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_801C52E0();
void func_80014338(MsnVec *arg0, s32 arg1, MsnVec *arg2);
#ifdef AC_NATIVE
void * func_80071DC4(MsnBox *arg0, s32 arg1);
#else
s32 func_80071DC4(MsnBox *arg0, s32 arg1);
#endif
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
void func_801C4CA0();
void func_801C4DD8(MsnActor *arg0, s32 arg1);
extern MsnFx D_801C587C;
extern MsnFx D_801C5880;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006D39C(MsnObj *arg0);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;
s32 func_8006D45C();
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);

#endif /* FDAT070_H */
s32 func_8004F080();
