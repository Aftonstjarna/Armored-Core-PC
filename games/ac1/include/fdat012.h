#ifndef FDAT012_H
#define FDAT012_H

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
typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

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

typedef struct Obj801C52B8 {
    u8 _pad0[0x1F8];
    u16 unk1F8;
    u8 _pad1FA[0x1C];
    u16 unk216;
} Obj801C52B8;

typedef struct Sub801C52B8 {
    u8 _pad0[0x20];
    Obj801C52B8 * __ptr32 unk20;
} Sub801C52B8;

typedef struct Obj801C4C94 {
    Sub801C4E00 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C4C94 unk8;
    Sub801C4C94 unk10;
    u8 _pad18[0x1E];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 unk3E;
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C4C94 *, s32);
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    Sub801C52B8 * __ptr32 unk60;
    Sub801C4D98 unk64;
    u8 _pad70[0x8];
    s16 unk78;
    u8 _pad7A[0x2];
    s16 unk7C;
    u8 _pad7E[0x4E];
    Sub801C4C94 unkCC;
    u8 _padD4[0x2A];
    u16 unkFE;
    u8 _pad100[0x48];
    s16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
} Obj801C4C94;

typedef struct Sub801C5B1C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5B1C;

typedef struct Sub801C6EB0 {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u8 unk6;
} Sub801C6EB0;

typedef struct Obj801C5B1C {
    u8 _pad0[0x2C];
    Sub801C5B1C * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C6EB0 * __ptr32 unk38;
} Obj801C5B1C;

typedef struct Sub801C5F98 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    s32 unk8;
} Sub801C5F98;

typedef struct Obj801C7120 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C5F98 * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x4];
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C7120;

typedef struct Elem801C7B90 {
    u8 unk0;
    u8 _pad1[0x2B];
} Elem801C7B90;

typedef struct Sub801C5FDC {
    void (* __ptr32 unk0)();
} Sub801C5FDC;

typedef struct Obj801C5F00 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C5FDC * __ptr32 unk14;
    u8 _pad18[0x4];
    u16 unk1C;
    u8 _pad1E[0x4];
    u8 unk22;
    u8 unk23;
    u16 unk24;
} Obj801C5F00;

typedef struct Elem801C5F00 {
    u8 _pad0[0x2C];
    s32 unk2C;
    u8 _pad30[0x10];
} Elem801C5F00;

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

typedef struct Elem801C52B8 {
    Sub801C4C94 unk0;
    Sub801C4C94 unk8;
    u8 _pad10[0xC];
    u16 unk1C;
    u8 _pad1E[0x16];
} Elem801C52B8;

typedef struct Elem801C6EB0 {
    u8 _pad0[0xC];
    s32 unkC;
} Elem801C6EB0;

/* @externs */
void func_8004E98C(Sub801C4D98 *arg0, s32 arg1, s32 arg2, s32 arg3);
Sub801C5B1C *func_80072120(s32 arg0);
s32 func_801C6C1C(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
Sub801C5F98 *func_80073674(s32 arg0);
void func_801C6F84();
s32 func_801C729C(s32 arg0, s32 arg1); /* (fork) retail does not mask the parameters */
s32 func_801C715C(); /* fork: typed when matched; a panel's hit callback */
void func_801C7358(Obj801C5F00 *arg0);
void func_801C73BC(Obj801C5F00 *arg0);
void func_801C74A0();
void func_801C75BC();
extern u16 D_8019F528;
extern s32 D_801C7DE4;
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern Elem801C7B90 D_8019FB94[];
extern Elem801C5F00 D_801D0B68[];
extern s32 D_801AC80C;
extern Obj8019FB68 D_8019FB68;
extern Obj8019F51C * __ptr32 D_8019F51C;
void func_80078B14(Sub801A2828 *arg0, Obj8019FB68 *arg1);
void func_8008A778(s32 arg0, s32 arg1, s32 arg2);
s32 func_801C509C(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C4E80(MsnActor *arg0); /* fork: typed when matched */
void func_801C50EC();
s32 func_801C54E4(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C52B8(Obj801C4C94 *arg0);
void func_801C5534();
extern Elem801C52B8 D_80198B08[];
extern s32 D_801C7C18[];
extern s32 D_801C7C3C[];
s32 func_800754D0(Obj801C4C94 *arg0, s32 *arg1);
void func_80078E1C(Obj801C4C94 *arg0);
void *func_801C51B8(Obj801C4C94 *arg0);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 11 and with 8 arguments */
#endif
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);

/* @externs: GTE render paths (fork) */
extern u16 D_801987D8[];
extern u8 D_8019F518;
extern s32 D_8019F524[];
extern u8 * __ptr32 D_801A5DC0;
extern s32 D_801A5DC8;
extern MsnRideStep D_801C7CA8[];
extern u8 D_801C7D88[];
extern u8 D_801C7DAC[];
extern u8 D_801C7DB0[];
extern u8 D_801C7DB4[];
extern u8 D_801C7DB8[];
extern u8 D_801C7DBC[];
extern u8 D_801C7DC0[];
void func_80014728(s32 arg0, MsnVec *arg1);
void func_8004CC30(s32 arg0, u8 *arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_8004EBF8(MsnMotion *arg0);
void func_8004ECA8(MsnMotion *arg0);
MsnTarget *func_8006D4BC(s32 arg0);
s16 func_8006E6B4(s32 arg0, MsnVec *arg1);
MsnTarget *func_80075030(MsnActor *arg0, s32 arg1);
void func_801C6454(MsnActor *arg0);
extern u8 D_801C7BD4[];
s16 func_80073904(void);
void func_801C59E8();
void func_801C5D48(MsnActor *arg0);
s32 func_801C5FB4(MsnActor *arg0, s32 arg1, ...);
void func_801C621C();
extern u8 D_8019F52E[];
extern u8 D_801C7DCC[];
extern u8 D_801C7DD4[];
extern u8 D_801C7DD8[];
extern u8 D_801C7DDC[];
MsnEffect *func_80086F20();
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C7DC4;
extern MsnFx D_801C7DC8;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006D39C(MsnObj *arg0);
s32 func_8006D45C();
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);

#endif /* FDAT012_H */
extern u32 D_801AC860[];
void *func_80086854(s32 arg0, void *arg1, void *arg2);
void func_80073170(void);
extern u8 D_801C7DE0[];
extern u8 D_80031A94[];
extern u8 D_80031B34[];
s32 func_80014D78(s32 arg0);
void func_80075A90();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
s32 func_80073C2C();
extern u8 D_80039C78[];
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
#ifndef AC_NATIVE
void LoadAverageCol(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, u8 *arg4);
#endif
void func_80056B54(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6);
extern u8 D_801C7C5C[];
extern u8 D_801C7C60[];
extern s32 D_801C7C64[];
extern u8 D_801C7C88[];
extern MsnFire D_801C7BF8_f;
extern MsnSaved D_801987D8_r[];
/* MsnHit with its first word read as a whole (func_801C51B8 returns it). */
typedef struct Hit801C51B8 {
    void * __ptr32 unk0;
    u8 unk4[0xC];
    MsnVec unk10;
    MsnVec unk18;
    u8 unk20[0x10];
} Hit801C51B8;
s32 func_80075798(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4, MsnVec *arg5);
void func_800775B8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)());
s32 func_80075750(MsnActor *arg0, s32 arg1);
void func_801C5600(MsnActor *arg0);
extern s16 D_801C7DE8;
extern s16 D_801C7DEC;
extern s32 D_801C7DF0;
extern s32 D_801C7DF4;
extern u16 D_8019F52A_a[];
s32 func_80052338(void);
#ifdef AC_NATIVE
void func_8008C2FC(s32 flags, ...);
#else
void func_8008C2FC(s32 arg0);
#endif
void func_8008A798(s32 arg0);
void func_8004C318(s32 arg0);
#ifndef AC_NATIVE
s32 rand(void);
#endif
void func_80078598(MsnActor *arg0);
void func_800765E8(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
#ifdef AC_NATIVE
void func_80076078();
#define D_80076078 func_80076078
#else
extern u8 D_80076078[];
#endif
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80075FC0();
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
s32 func_800143B8(void *arg0, s32 arg1, s32 arg2, void *arg3);
s32 func_8004F080();
