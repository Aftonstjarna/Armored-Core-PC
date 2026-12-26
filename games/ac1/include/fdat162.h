#ifndef FDAT162_H
#define FDAT162_H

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

typedef struct Sub801C8580 {
    u8 _pad0[0x10];
    u8 unk10;
} Sub801C8580;

typedef struct Sub801C8580_38 {
    u8 _pad0[0x6];
    u8 unk6;
} Sub801C8580_38;

typedef struct Elem801C8580 {
    u8 _pad0[0x26];
    s16 unk26;
    u16 * __ptr32 unk28;
    Sub801C8580 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C8580_38 * __ptr32 unk38;
    u8 _pad3C[0x4];
} Elem801C8580;

/* @externs */
Sub801C5550 *func_800712E0(s32 arg0);
void func_801C8C38();
extern Elem801C8580 D_801D4488[];

/* @externs: GTE render paths (fork) */
extern u32 D_801B4158[];
void func_8004D710(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_8004CDE8(s32 arg0, s32 arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004CECC(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
extern u8 D_801C8D20[];
extern u16 D_801C8D24;
extern MsnAreaFlags D_801D44B8[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80071340(MsnArea *arg0);

s32 func_801C86E8(MsnLift *arg0); /* a lift: is either player in its box */
s32 func_801C85D0(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...); /* FDAT_002's func_801C5EF8: the lift's handler */

#endif /* FDAT162_H */
s32 func_80012794(s16 *arg0, s32 arg1, s32 arg2, s32 arg3, void *arg4, s32 arg5, s32 arg6);
