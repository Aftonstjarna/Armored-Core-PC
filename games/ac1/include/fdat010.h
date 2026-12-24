#ifndef FDAT010_H
#define FDAT010_H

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

typedef struct Obj801C4C94 {
    Sub801C4E00 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C4C94 unk8;
    u8 _pad10[0x26];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C4C94 *, s32);
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C4D98 unk64;
    u8 _pad70[0x6];
    s16 unk76;
    s16 unk78;
    s16 unk7A;
    s16 unk7C;
    u8 _pad7E[0x4E];
    Sub801C4C94 unkCC;
    u8 _padD4[0x88];
    s32 unk15C;
} Obj801C4C94;

typedef struct Sub801C4EE0 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Sub801C4EE0;

typedef struct Sub801C5B1C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5B1C;

typedef struct Sub801C5C6C {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u8 unk6;
} Sub801C5C6C;

typedef struct Obj801C5B1C {
    u8 _pad0[0x2C];
    Sub801C5B1C * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C5C6C * __ptr32 unk38;
} Obj801C5B1C;

typedef struct Obj801C5F84 {
    u8 _pad0[0x8];
    u16 unk8;
} Obj801C5F84;

typedef struct Sub801C5F98 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    s32 unk8;
} Sub801C5F98;

typedef struct Obj801C5F98 {
    u8 _pad0[0x14];
    Sub801C5F98 * __ptr32 unk14;
    u8 _pad18[0x10];
    u8 unk28;
} Obj801C5F98;

typedef struct Sub801C5550 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5550;

typedef struct Sub801C4EB8 {
    u8 unk0;
    u8 _pad1;
    u8 unk2;
} Sub801C4EB8;

typedef struct Sub801C6C20 {
    u8 _pad0[0xA];
    s16 unkA;
} Sub801C6C20;

typedef struct Obj801C4EB8 {
    Sub801C6C20 * __ptr32 unk0;
    u8 _pad4[0xE];
    u16 unk12;
    u8 _pad14[0x2];
    u16 unk16;
    u16 unk18;
    u8 _pad1A[0x8];
    s16 unk22;
    u8 _pad24[0x8];
    Sub801C5550 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x9];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)();
    u8 _pad54[0x10];
    Sub801C4EB8 unk64;
    u8 _pad67[0x65];
    s16 unkCC;
    s16 unkCE;
    u8 _padD0[0x90];
    u16 unk160;
} Obj801C4EB8;

typedef struct Sub801C5EA8 {
    u8 _pad0[0x10];
    u8 unk10;
} Sub801C5EA8;

typedef struct Sub801C6050 {
    u8 _pad0[0x6];
    u8 unk6;
} Sub801C6050;

typedef struct Elem801C5EA8 {
    u8 _pad0[0x26];
    s16 unk26;
    u16 * __ptr32 unk28;
    Sub801C5EA8 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C6050 * __ptr32 unk38;
    u8 _pad3C[0x4];
} Elem801C5EA8;

typedef struct Elem801C52C0 {
    u8 _pad0[0x3A];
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

typedef struct Sub801C5550_fdat000 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
    u8 _pad12[0x2];
} Sub801C5550_fdat000;

typedef struct Sub801C5798 {
    u8 unk0;
    u8 _pad1[0x67];
} Sub801C5798;

typedef struct Obj801C52C0 {
    u8 _pad0[0x8];
    Sub801C55B4 unk8;
    u8 _pad10[0x1C];
    Sub801C5550_fdat000 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    struct Sub801C5314 * __ptr32 unk38;
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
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
    u8 _pad135[0x1];
    u8 unk136;
    u8 _pad137[0x11];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C52C0;

typedef struct Sub801C5314 {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C5314;

typedef struct Elem801C5314 {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C5314;

typedef struct Elem801C5C6C {
    u8 _pad0[0xC];
    s32 unkC;
} Elem801C5C6C;

/* @externs */
extern Sub801C4EE0 * __ptr32 D_801A5DC0;
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C4C94 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
s32 func_8004F024(Sub801C4D98 *arg0, Sub801C4C94 *arg1);
s32 func_80075FC0();
Sub801C5B1C *func_80072120(s32 arg0);
s32 func_801C58C4(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C5D40();
void func_801C5EA4();
Sub801C5F98 *func_80073674(s32 arg0);
void func_801C5F84(Obj801C5F84 *arg0);
s32 func_80014D78(s32 arg0);
void func_801C5FD4(MsnEmitter *arg0); /* fork: typed when matched */
void func_8008A80C();
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, s32 arg1, s32 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
s32 func_800754D0(Obj801C4C94 *arg0, u8 *arg1);
void func_80078E1C(Obj801C4C94 *arg0);
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern u8 D_801C65DC[];
extern Elem801C5EA8 D_801D0B68[];
extern s16 D_801A26CE;
extern Elem801C5314 D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);

/* @externs: GTE render paths (fork) */
extern u32 D_801AC860[];
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801C6600[];
extern u16 D_801C6604;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern MsnFx D_801C6608;
extern MsnFx D_801C660C;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006D39C(MsnObj *arg0);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;
s32 func_8006D45C();

#endif /* FDAT010_H */
void func_80014774(MsnVec *arg0, MsnVec *arg1);
void func_80086598();
void func_800889B4();
void func_80089628(MsnEmitter *arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800898A4();
void func_80089A80(MsnEmitter *arg0, MsnVec *arg1);
void func_80089C30(MsnVec *arg0, MsnVec *arg1, s32 arg2);
extern u32 D_801AC860[];
extern u8 D_801C6610[];
extern u8 D_801C6614[];
extern u8 D_801C6618[];
extern u8 D_801C661C[];
extern u8 D_801C6620[];
extern u8 D_801C6624[];
void func_801C4D30();
s32 func_801C4F60(MsnActor *arg0, s32 arg1, ...);
void func_801C50AC();
u16 func_80073904(void);
extern MsnVec D_80039C78;
extern s32 D_801E8B6C;
extern MsnKindProcs * __ptr32 D_8019F51C;
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750(MsnActor *arg0, s32 arg1);
void func_8007790C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, s32 arg5, u8 *arg6);
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_800766E0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
void func_80078598(MsnActor *arg0);
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
s32 func_80073714(MsnActor *arg0, s32 arg1);
