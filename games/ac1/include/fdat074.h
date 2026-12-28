#ifndef FDAT074_H
#define FDAT074_H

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
typedef struct Sub801C68D8 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C68D8;

typedef struct Sub801C60A8 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C60A8;

typedef struct Obj801C5AF0 {
    Sub801C60A8 * __ptr32 unk0;
    u8 _pad4[0x28];
    Sub801C68D8 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x7];
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    u8 unk42;
    u8 _pad43[0x1];
    s16 unk44;
    u8 _pad46[0x2];
    void * __ptr32 unk48;
    u8 _pad4C[0x4];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x1C];
    s16 unk7C;
    u8 _pad7E[0x7E];
    s16 unkFC;
    u8 unkFE;
    u8 _padFF[0x49];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0xA];
} Obj801C5AF0;

typedef struct Sub801C6B58 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C6B58;

typedef struct Obj801C6B58 {
    u8 _pad0[0x14];
    Sub801C6B58 * __ptr32 unk14;
} Obj801C6B58;

typedef struct Elem801C5F00 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x16];
    s16 unk1E;
    u8 _pad20[0xC];
    s32 unk2C;
    u8 _pad30[0x10];
} Elem801C5F00;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

/* @externs */
s16 func_80073904(void);
void func_801C5138();
s32 func_801C5704(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C5498(MsnActor *arg0); /* fork: typed when matched */
void func_801C596C();
Sub801C68D8 *func_80072120(s32 arg0);
s32 func_801C6680(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C6914();
Sub801C6B58 *func_80073674(s32 arg0);
void func_801C6A78();
void func_801C6B94();
void func_80056C6C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
s32 func_800754D0(Obj801C5AF0 *arg0, s32 *arg1);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 11 and with 8 arguments */
#endif
void func_80078598();
void func_80078E1C(Obj801C5AF0 *arg0);
s32 func_801C5FB4(Obj801C5AF0 *arg0);
#ifndef AC_NATIVE
s32 rand();
#endif
extern s32 D_801C72C8;
extern s32 D_801C72EC;
void func_801C5E74();
s32 func_801C6308(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C60A8(Obj801C5AF0 *arg0);
void func_801C64AC();
extern Obj801C5AF0 D_801A26B8[];
s32 func_801C71D4(s32 arg0);
extern Elem801C5F00 D_801D0B68[];
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
s32 func_80014D78(s32 arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);

/* @externs: GTE render paths (fork) */
extern u8 D_801C727C[];
extern u8 D_801C7280[];
extern s32 D_801C7284[];
extern u8 D_801C72A8[];
void func_80056B54(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6);
extern u8 D_80039C78[];
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_80073C2C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_80075A90();
extern u8 * __ptr32 D_801A5DC0;
void func_800143B8();
void func_80014728(s32 arg0, MsnVec *arg1);
void func_8004C98C();
s32 func_8004F080();
void func_80075BC0();
s32 func_80075FC0(MsnBot *arg0);
void func_800784F8(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750();
s32 func_80075798();
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
extern s32 D_801A5DC8;
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800775B8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)());
void func_801C5BA4();
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C730C;
extern MsnFx D_801C7310;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006D39C(MsnObj *arg0);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;
s32 func_8006D45C();
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);

#endif /* FDAT074_H */
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
#ifndef AC_NATIVE
void LoadAverageCol(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, u8 *arg4);
#endif
/* func_801C6FA0's local initializer (its constant is the last rodata word pair, which splat counts into its func_801C4D48). */
typedef struct Vec801C6FA0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
} Vec801C6FA0;
extern u16 D_8019F528;
extern s32 D_801C7314;
extern s32 D_801C7318;
extern s32 D_801C731C;
void func_8008A80C(void);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
s32 func_80052338(void);
MsnEffect *func_800862E8();
void func_801C4D50(MsnActor *arg0); /* splat's func_801C4D48 + 8 */
void func_800765E8(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
#ifdef AC_NATIVE
void func_80076078();
#define D_80076078 func_80076078
#else
extern u8 D_80076078[];
#endif
