#ifndef FDAT028_H
#define FDAT028_H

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
typedef struct Sub801C60B4 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Sub801C60B4;

typedef struct Sub801C6434 {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C6434;

typedef struct Obj801C60B4 {
    u8 _pad0[0x2C];
    Sub801C60B4 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C6434 * __ptr32 unk38;
} Obj801C60B4;

typedef struct Sub801C6A40 {
    void (* __ptr32 unk0)();
    u8 _pad4[0x4];
    s32 unk8;
} Sub801C6A40;

typedef struct Obj801C6A40 {
    u8 _pad0[0x14];
    Sub801C6A40 * __ptr32 unk14;
    u8 _pad18[0x10];
    u8 unk28;
} Obj801C6A40;

typedef struct Obj801C6F28 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x12];
    u16 unk18;
    u16 unk1A;
    u16 unk1C;
    u16 unk1E;
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u8 _pad26[0x2];
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 _pad2B[0x8D];
    u8 unkB8;
    u8 unkB9;
    u8 unkBA;
    u8 _padBB[0x3];
    u16 unkBE;
} Obj801C6F28;

typedef struct Sub801C73EC {
    u8 _pad0[0xA];
    s16 unkA;
    u8 _padC[0x10];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
    u8 _pad21[0x1];
} Sub801C73EC;

typedef struct Sub801C6C1C {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C6C1C;

typedef struct Sub801C6060 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Sub801C6060;

typedef struct Sub801C6A5C {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C6A5C;

typedef struct Sub801C53A0 {
    u8 _pad0[0x14];
    s16 unk14;
    u8 _pad16[0x2];
    s16 unk18;
    u8 _pad1A[0x1E];
} Sub801C53A0;

typedef struct Obj801C53A0 {
    Sub801C73EC * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C6C1C unk8;
    Sub801C6C1C unk10;
    u8 _pad18[0x14];
    Sub801C6060 * __ptr32 unk2C;
    s32 unk30;
    u8 _pad34[0x2];
    s16 unk36;
    Sub801C6A5C * __ptr32 unk38;
    u8 unk3C;
    u8 _pad3D[0x1];
    u8 unk3E;
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    s8 unk42;
    u8 _pad43[0x1];
    s16 unk44;
    u8 _pad46[0xA];
    void (* __ptr32 unk50)(struct Obj801C53A0 *, s32);
    void (* __ptr32 unk54)(struct Obj801C53A0 *, s32);
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C53A0 unk64;
    u8 _pad9C[0x60];
    u16 unkFC;
    u8 _padFE[0xC];
    s8 unk10A;
    s8 unk10B;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u16 unk160;
    u8 _pad162[0x2];
} Obj801C53A0;

typedef struct Elem801C5FD0 {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C5FD0;

typedef struct Obj801C5C4C {
    u8 _pad0[0x32];
    s16 unk32;
    u8 _pad34[0x2];
    s16 unk36;
    u8 _pad38[0x20];
    void (* __ptr32 unk58)();
    u8 _pad5C[0xA2];
    u8 unkFE;
} Obj801C5C4C;

typedef struct Elem801C7254 {
    u8 _pad0[0x18];
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    u8 _pad1E[0x2];
    s16 unk20;
    s16 unk22;
    s16 unk24;
    u8 _pad26[0x1A];
} Elem801C7254;

typedef struct Sub801C54B8 {
    u8 _pad0[0x12];
    s16 unk12;
} Sub801C54B8;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

typedef struct Task801C6D58 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Task801C6D58;

typedef struct Sub801C7624 {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C7624;

typedef struct Obj801C730C {
    u8 _pad0[0x2C];
    Task801C6D58 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C7624 * __ptr32 unk38;
} Obj801C730C;

typedef struct Elem801C52C0 {
    u8 _pad0[0x30];
    u8 unk30;
    u8 unk31;
    u8 unk32;
    u8 unk33;
    u8 _pad34[0x6];
    u8 unk3A;
    u8 unk3B;
    u8 _pad3C[0x508];
} Elem801C52C0;

typedef struct Sub801C55B4 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C55B4;

typedef struct Sub801C5550 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5550;

typedef struct Sub801C5798 {
    u8 unk0;
    u8 _pad1[0x9];
    s16 unkA;
    u8 _padC[0x5C];
} Sub801C5798;

typedef struct Obj801C52C0_fdat000 {
    u8 _pad0[0x8];
    Sub801C55B4 unk8;
    u8 _pad10[0x1C];
    Sub801C5550 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
    u8 unk41;
    u8 unk42;
    u8 _pad43;
    s16 unk44;
    u8 _pad46[0xA];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C5798 unk64;
    Sub801C55B4 unkCC;
    u8 _padD4[0x2C];
    u8 unk100;
    u8 _pad101[0x7];
    Elem801C52C0 * __ptr32 unk108;
    u8 _pad10C[0x18];
    s16 unk124;
    s16 unk126;
    s16 unk128;
    s16 unk12A;
    s16 unk12C;
    s16 unk12E;
    u8 unk130;
    u8 unk131;
    u8 unk132;
    u8 unk133;
    u8 unk134;
    u8 _pad135;
    u8 unk136;
    u8 _pad137[0x11];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
} Obj801C52C0_fdat000;

/* @externs */
Sub801C60B4 *func_80072120(s32 arg0);
s32 func_801C603C(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C62D0();
s32 func_8006D45C(); /* fork: K&R: called with the area by the goal watch (func_801C5428 in FDAT_000) */
void func_8006D39C(Obj801C60B4 *arg0);
void func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, u8 arg4);
void func_801C6434(Obj801C60B4 *arg0);
s32 func_801C64D0(Obj801C730C *arg0, s32 arg1, s32 arg2, ...);
Sub801C6A40 *func_80073674(s32 arg0);
void func_801C6568(MsnEmitter *arg0); /* fork: typed when matched */
s32 func_80014D78(s32 arg0);
void func_801C6AAC();
void func_801C6BC8();
extern Elem801C5FD0 D_801D0B94[];
void func_80078E1C(Obj801C53A0 *arg0);
void func_801C5C08();
extern u8 D_801C7430[];
extern u8 D_801C7454[];
s32 func_800754D0(Obj801C53A0 *arg0, u8 *arg1);
s32 func_801C5C7C(Obj801C53A0 *arg0);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
#ifndef AC_NATIVE
s32 rand(void);
#endif
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(Obj801C53A0 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5, s32 arg6, s32 arg7);
#endif
void func_8004E98C(Sub801C53A0 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_801C5F3C(Obj801C53A0 *arg0, s32 arg1, ...);
void func_801C5DCC(Obj801C53A0 *arg0);
void func_801C5F6C();
extern Elem801C7254 D_801D0B68[];
void func_80078598(Obj801C53A0 *arg0);
extern s32 D_801A5DC4;
extern u8 D_80039C78[];
extern u8 D_8019F52E[];
extern u8 D_801C73E4[];
extern u8 D_801C7408[];
extern u8 D_801C740C[];
extern u8 D_801C7410[];
Sub801C54B8 *func_80086F20(s32 arg0, Sub801C6C1C *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
s32 func_801C5334(Obj801C53A0 *arg0);
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80073714(Obj801C53A0 *arg0, s32 arg1);
void func_800759A4(Obj801C52C0_fdat000 *arg0, s32 arg1, u8 *arg2);

/* @externs: GTE render paths (fork) */
extern u32 D_801AC860[];
extern u8 D_801C747C[];
extern u8 D_801C7480[];
extern u8 D_801C7484[];
extern u8 D_801C7488[];
extern u8 D_801C748C[];
extern u8 D_801C7490[];
void func_80014774(MsnVec *arg0, MsnVec *arg1);
void func_80086598();
void func_800889B4();
void func_80089628(MsnEmitter *arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800898A4();
void func_80089A80(MsnEmitter *arg0, MsnVec *arg1);
void func_80089C30(MsnVec *arg0, MsnVec *arg1, s32 arg2);
s32 func_80075750(MsnActor *arg0, s32 arg1);
s32 func_80075798(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4, MsnVec *arg5);
void *func_800705D8();
u16 func_80073904(void);
#ifdef AC_NATIVE
s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);
#else
void func_80015258();
#endif
s32 func_80073C2C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_80014AE4(s32 arg0, s32 arg1, s32 arg2, MsnVec *arg3);
typedef struct Obj801C5458 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C5458;
extern Obj801C5458 * __ptr32 D_801A5DC0;
void func_80014728(s32 arg0, MsnVec *arg1);
void func_8004C98C();
s32 func_8004F080();
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C4EFC();
void func_8004DFF8(MsnMotion *arg0, s32 arg1, MsnVec *arg2);
s32 func_8004E06C(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80074CA0();
void func_80076548(MsnActor *arg0, s32 arg1, void (*arg2)());
void func_801C4CC0();
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C7474;
extern MsnFx D_801C7478;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;

#endif /* FDAT028_H */
void func_8008A80C(void);
void func_801C6FE4();
void func_801C70CC();
extern u8 D_801C7494[];
extern u8 D_801C749C[];
extern u8 D_801C74A4[];
extern u8 D_801C74AC[];
extern u8 D_801C74B4[];
extern s32 D_8019F524;
extern u16 D_801987D8[];
extern u8 D_801C74C0[];
extern u8 D_801C74C8[];
extern u8 D_801C74D0[];
extern u8 D_801C74D4[];
extern u8 D_801C74DC[];
extern u8 D_801C74E4[];
extern u8 D_801C74EC[];
extern u8 D_801C74F0[];
extern u16 D_8019F528;
extern s32 D_801C74BC;
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
void func_8004C318(s32 arg0);
