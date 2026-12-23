#ifndef FDAT018_H
#define FDAT018_H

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
typedef struct Sub801C52C0 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Sub801C52C0;

typedef struct Sub801C52D0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C52D0;

typedef struct Sub801C563C {
    u8 _pad0[0x38];
} Sub801C563C;

typedef struct Obj801C52C0 {
    u8 _pad0[0x8];
    Sub801C52D0 unk8;
    Sub801C52D0 unk10;
    u8 _pad18[0x14];
    s16 unk2C;
    u8 _pad2E[0x8];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C563C unk64;
    u8 _pad9C[0x30];
    Sub801C52D0 unkCC;
    u8 _padD4[0x34];
    Sub801C52C0 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C52C0;

typedef struct Sub801C53D4 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Sub801C53D4;

typedef struct Sub801C76D0 {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C76D0;

typedef struct Obj801C53D4 {
    u8 _pad0[0x2C];
    Sub801C53D4 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C76D0 * __ptr32 unk38;
} Obj801C53D4;

typedef struct Sub801C7AB8 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C7AB8;

typedef struct Obj801C7AB8 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C7AB8 * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x4];
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C7AB8;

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

typedef struct Task801C7458 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
} Task801C7458;

typedef struct Sub801C7458 {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C7458;

typedef struct Obj801C7458 {
    u8 _pad0[0x2C];
    Task801C7458 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C7458 * __ptr32 unk38;
} Obj801C7458;

typedef struct Elem801C7458 {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C7458;

/* @externs */
void func_801C5258(Obj801C4EB8 *arg0);
void func_801C612C(MsnBot *arg0); /* fork: when matched: pointer type changed */
extern u8 D_801C8200[];
s32 func_800754D0(Obj801C52C0 *arg0, u8 *arg1);
void func_80078598(Obj801C52C0 *arg0);
void func_80078E1C(Obj801C52C0 *arg0);
Sub801C53D4 *func_80072120(s32 arg0);
s32 func_801C71C4(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C756C();
s32 func_8006D45C(); /* fork: K&R: called with the area by the goal watch (func_801C5428 in FDAT_000) */
void func_8006D39C(Obj801C53D4 *arg0);
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
void func_801C76D0(Obj801C53D4 *arg0);
s32 func_801C776C(Obj801C730C *arg0, s32 arg1, s32 arg2, ...);
void func_801C7804();
Sub801C7AB8 *func_80073674(s32 arg0);
s32 func_801C7AB4(s32 arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C7974(); /* fork: typed when matched; a panel's hit callback */
void func_801C7B70();
void func_801C7C8C();
void func_8008A80C();
void func_8004ECA8(Sub801C4EB8 *arg0);
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, u16 arg1, u16 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
void func_8004E98C(Sub801C563C *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_801C5054(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C4EF0(MsnActor *arg0); /* fork: typed when matched */
void func_801C50A4();
void func_801C6518();
s32 func_801C67F4(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C6658();
void func_801C6998();
extern Elem801C5EA8 D_801D0B68[];
s32 func_80014D78(s32 arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
extern s16 D_801A26CE;
extern Elem801C7458 D_801D0B94[];

/* @externs: GTE render paths (fork) */
extern u8 D_80031A94[];
extern u8 D_80031B34[];
extern u32 D_801AC860[];
extern u8 D_801C8234[];
void func_80073170(void);
void *func_80086854(s32 arg0, void *arg1, void *arg2);
extern MsnVec D_80039C78;
u16 func_80073904(void);
void func_80075418(MsnBot *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750();
s32 func_80075798();
void func_801C5F9C();
s32 func_801C5D7C(MsnBot *arg0, s32 arg1, ...);
extern MsnFire D_801C813C[];
extern MsnDeath D_801C81BC;
extern MsnFire D_801C81E0;
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78();
#endif
s32 func_800781E8(MsnBot *arg0);
void func_801C5A48();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_80073C2C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_80076548(MsnBot *arg0, s32 arg1, void (*arg2)());
void func_80076658(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, void (*arg6)());
void func_8007790C();
void func_801C563C(MsnBot *arg0, s32 arg1);
extern MsnVec D_801C811C[];
s32 func_8004EAD0(MsnMotion *arg0);
void func_800766E0(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
s32 func_8004EBF8(MsnMotion *arg0);
void func_80076E20(MsnBot *arg0, s32 arg1, s32 arg2, void *arg3);
s32 func_8004F024(MsnMotion *arg0, MsnVec *arg1);
s32 func_80075FC0(MsnBot *arg0);
void func_80078250(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
extern s32 D_801A5DC8;
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800775B8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u16 *arg4, void (*arg5)());
void func_801C6248(MsnBot *arg0);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_8004CC30(s32 arg0, uptr arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801C8224[];
extern u16 D_801C8228;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C822C;
extern MsnFx D_801C8230;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;

#endif /* FDAT018_H */
s32 func_801C4E14(MsnActor *arg0);
s32 func_800148E4(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801C80D8[];
extern MsnFire gMsnTurretShot; /* the turret's shot (c_syms) */
void func_800784F8(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80075BC0();
void func_80014728(s32 arg0, MsnVec *arg1);
void func_800143B8();
void func_8004C98C();
s32 func_8004F080();
extern u8 * __ptr32 D_801A5DC0;
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
extern u16 D_8019F528;
extern u16 D_80041226;
void func_80078CFC(MsnRec *arg0);
