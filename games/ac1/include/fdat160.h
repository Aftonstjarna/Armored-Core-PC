#ifndef FDAT160_H
#define FDAT160_H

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
    u8 unk8;
    u8 unk9;
    u8 _padA[0x2];
    u32 unkC;
} Sub801C5550;

typedef struct Obj801B82DC {
    u8 _pad0[0x14];
    Sub801C5550 * __ptr32 unk14;
    u8 _pad18[0xB];
    u8 unk23;
    u8 _pad24[0x4];
    u16 unk28;
    u8 _pad2A[0x2];
} Obj801B82DC;

typedef struct Obj801C6870 {
    u8 _pad0[0xA];
    u16 unkA;
} Obj801C6870;

typedef struct Elem801C8BA8 {
    u8 _pad0[0x34];
} Elem801C8BA8;

/* @externs */
Sub801C5550 *func_80072834(s32 arg0);
void func_801C8E08(MsnNode *arg0); /* fork: typed when matched */
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern Elem801C8BA8 D_801A4C68[];
void func_801C86A4();
void func_801C86B8();
void func_801C88E4();
s32 func_801C89F0(); /* fork: typed when matched; the mine's hit callback */

/* @externs: GTE render paths (fork) */
extern u8 D_801C8F48[];
void func_80072330(void);
void func_80085E54(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_800861F4();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
void func_80014338(MsnVec *arg0, s32 arg1, MsnVec *arg2);
s16 func_8006D990(s32 arg0, MsnMine *arg1);
extern u32 D_801B4158[];
extern u8 D_801C8F44[];
MsnSmoke *func_800852B0(s32 arg0, void *arg1, void *arg2);

#endif /* FDAT160_H */
extern MsnGame D_80040FA0[];
extern u16 D_801AB68A;
