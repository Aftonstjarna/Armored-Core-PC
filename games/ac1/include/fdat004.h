#ifndef FDAT004_H
#define FDAT004_H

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
typedef struct Sub801C4D98 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 _pad3[0x7];
    s16 unkA;
} Sub801C4D98;

typedef struct Sub801C4E00 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C4E00;

typedef union Sub801C52A0 {
    s32 unk0;
    u8 unk0_b[4];
} Sub801C52A0;

typedef struct Obj801C59E8 {
    Sub801C4E00 * __ptr32 unk0;
    u8 _pad4[0x32];
    s16 unk36;
    u8 _pad38[0x4];
    Sub801C52A0 unk3C;
    u8 unk40;
    u8 unk41;
    u8 unk42;
    u8 _pad43[0x1];
    s16 unk44;
    u8 _pad46[0xA];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C4D98 unk64;
    u8 _pad70[0xC];
    s16 unk7C;
    u8 _pad7E[0xCA];
    s16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C59E8;

typedef struct Sub801C5CD0 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5CD0;

typedef struct Obj801C66D8 {
    u8 _pad0[0x2C];
    Sub801C5CD0 * __ptr32 unk2C;
} Obj801C66D8;

typedef struct Obj801C6720 {
    u8 _pad0[0xA];
    u16 unkA;
} Obj801C6720;

typedef struct Sub801C5FDC {
    void (* __ptr32 unk0)();
} Sub801C5FDC;

typedef struct Obj801C6734 {
    u8 _pad0[0x14];
    Sub801C5FDC * __ptr32 unk14;
} Obj801C6734;

typedef struct Sub801A2828 {
    u8 _pad0[0xE];
    s16 unkE;
} Sub801A2828;

typedef struct Obj8019FB68 {
    u8 _pad0[0x2CC0];
    Sub801A2828 unk2CC0;
} Obj8019FB68;

typedef struct Obj8019F51C {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])(Sub801A2828 *);
} Obj8019F51C;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

/* @externs */
u16 func_80073904(void);
void func_801C4FFC();
s32 func_801C5534(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C52A0(Obj801C59E8 *arg0);
void func_801C58AC();
Sub801C5CD0 *func_80072120(s32 arg0);
void func_801C6640();
Sub801C5FDC *func_80073674(s32 arg0);
void func_801C6720(Obj801C6720 *arg0);
void func_801C6770(MsnMine *arg0); /* fork: typed when matched */
void func_801C6948();
void func_801C6A64();
extern s32 D_801AC80C;
extern Obj8019FB68 D_8019FB68;
extern Obj8019F51C * __ptr32 D_8019F51C;
void func_80078B14(Sub801A2828 *arg0, Obj8019FB68 *arg1);
void func_80056C6C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_80078598(Obj801C59E8 *arg0);
s32 func_800754D0(Obj801C59E8 *arg0, u8 *arg1);
void func_80078E1C(Obj801C59E8 *arg0);
s32 func_801C513C(Obj801C59E8 *arg0);
#ifndef AC_NATIVE
s32 rand(void);
#endif
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(Obj801C59E8 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5, s32 arg6, s32 arg7);
#endif
extern u8 D_801C7060[];
extern u8 D_801C7084[];
void func_8004E98C(Sub801C4D98 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_801C5D8C(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C5B70(MsnActor *arg0); /* fork: typed when matched */
void func_801C5DDC();
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
s32 func_80014D78(s32 arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);

/* @externs: mission engine (fork; include/mission.h types) */
extern u16 D_80040FB0[]; /* bit n: the player stood in node n's goal box */
extern u16 D_8019F52A;  /* 0xFFFF: no player */
extern MsnBox D_800411C6; /* node 1's goal box */
extern MsnBox D_800411D6; /* node 2's goal box */
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_800775B8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)());
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
extern s32 D_801A5DC8;
void func_801C4D30(); /* the actor's motion step */

#endif
extern MsnArea D_801D0B68[];
extern u32 D_801AC860[];
s32 func_80075798();
s32 func_80075750();
void func_801C5EA8(MsnActor *arg0);
MsnEffect *func_80086F20();
MsnSmoke *func_80086854();
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
extern u8 D_801C7204[];
extern u8 D_8019F52E[];
extern u8 D_801C720C[];
extern u8 D_801C7210[];
extern u8 D_801C7214[];
extern u8 D_80039C78[];
s32 func_80073C2C();
MsnTarget *func_8006D4BC(s32 arg0);
MsnTarget *func_80075030(MsnActor *arg0, s32 arg1);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8004CC30(s32 arg0, u8 *arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_80014728(s32 arg0, MsnVec *arg1);
void func_8004ECA8(MsnMotion *arg0);
s32 func_8004EBF8(MsnMotion *arg0);
s16 func_8006E6B4(s32 arg0, MsnVec *arg1);
extern MsnRideStep D_801C70E8[];
extern u8 D_801C71C8[];
extern u8 D_801C71EC[];
extern u8 D_801C71F0[];
extern u8 D_801C71F4[];
extern u8 D_801C71F8[];
extern u8 D_801C71FC[];
extern u8 D_801C7200[];
extern u8 D_8019F518;
extern u16 D_801A26C0;
extern u16 D_801A26C2;
extern u16 D_801A26C4;
extern u16 D_801A26CE;
extern s16 D_801A26EA;
extern s16 D_801A26EE;
extern u8 D_801A26F9;
extern MsnVec D_801A2784;
extern s32 D_8019F524[];
extern u16 D_801987D8[];
extern u8 * __ptr32 D_801A5DC0;
extern MsnFire D_801C70C8_f;
extern u8 D_801C70A4[];
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800148E4(s32 arg0, s32 arg1, s32 arg2);
extern MsnSaved D_801987D8_r[];
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
extern s16 D_801C7218;
extern s16 D_801C721C;
extern s32 D_801C7220;
extern s32 D_801C7224;
extern u16 D_8019F52A_a[];
extern u16 D_8019F528;
void func_8008A798(s32 arg0);
void func_8004C318(s32 arg0);
extern MsnScript D_8019FAB8;
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80075FC0();
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
s32 func_800143B8(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_8004C98C();
s32 func_8004F080();
s32 func_80073924(s32 arg0);
