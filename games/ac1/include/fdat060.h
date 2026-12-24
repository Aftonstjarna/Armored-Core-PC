#ifndef FDAT060_H
#define FDAT060_H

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
typedef struct Sub8004DE88 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub8004DE88;

typedef struct Sub801C667C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Sub801C667C;

typedef struct Sub801C66B8 {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C66B8;

typedef struct Sub801C69F8 {
    u8 unk0;
    u8 _pad1[0x17];
    s16 unk18;
    u8 _pad1A[0x4E];
} Sub801C69F8;

typedef struct Elem801C6814 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C6814;

typedef struct Sub801C67E8 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C67E8;

typedef struct Obj801C4F4C {
    Sub801C67E8 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub8004DE88 unk8;
    Sub8004DE88 unk10;
    u8 _pad18[0x14];
    Sub801C667C * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    Sub801C66B8 * __ptr32 unk38;
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x1];
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C69F8 unk64;
    Sub8004DE88 unkCC;
    u8 _padD4[0x34];
    Elem801C6814 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C4F4C;

typedef struct Obj8007A19C {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj8007A19C;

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

typedef struct Obj801C52C0 {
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
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C52C0;

typedef struct Sub801C5634 {
    u8 _pad0[0x6];
    u8 unk6;
    u8 _pad7[0x2];
    u8 unk9;
    u8 _padA[0x23];
    u8 unk2D;
    u8 _pad2E[0xA];
    u16 unk38;
} Sub801C5634;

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

typedef struct Elem801C89A4 {
    u8 _pad0[0x34];
} Elem801C89A4;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

typedef struct Obj801CACF8 {
    u8 _pad0[0x8];
    Sub801C55B4 unk8;
    u8 _pad10[0x1A];
    u16 unk2A;
    u8 _pad2C[0x2];
    s16 unk2E;
    u8 _pad30[0x11];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)();
    u8 _pad54[0x10];
    Sub801C5798 unk64;
    u8 _padCC[0x3C];
    Elem801C52C0 * __ptr32 unk108;
} Obj801CACF8;

/* @externs */
void func_801C5538(Obj801C4EB8 *arg0);
void func_801C640C(MsnBot *arg0); /* fork: when matched: pointer type changed */
extern Elem801C6814 D_801CC410;
void func_801CC28C(Obj801C4F4C *arg0);
Sub801C667C *func_80072120(s32 arg0);
void func_801C6B68();
extern Obj8007A19C * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub8004DE88 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C69F8 *arg0, Sub8004DE88 *arg1);
void func_800775B8(Obj801C4F4C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_801C73F8();
void func_801CAC58(Obj801C52C0 *arg0);
s32 func_801C8CFC(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801CA3FC();
void func_801CA90C();
void func_801CAF5C();
void func_8008A80C();
u16 func_80073904(void);
void func_8004ECA8(Sub801C4EB8 *arg0);
s32 func_800754D0(Obj801C4F4C *arg0, u8 *arg1);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 8 and with 11 arguments */
#endif
void func_80078E1C(Obj801C4F4C *arg0);
s32 func_801C66DC(Obj801C4F4C *arg0);
#ifndef AC_NATIVE
s32 rand();
#endif
extern u8 D_801CC3BC[];
extern u8 D_801CC3E0[];
void func_801C6688(Obj801C4F4C *arg0, u8 arg1);
s32 func_801C68F8(MsnBot *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C67E8(Obj801C4F4C *arg0);
void func_801C6A2C();
void func_80078598(Obj801C4F4C *arg0);
void func_8007732C(Obj801C4F4C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_801C6528(MsnActor *arg0); /* fork: typed when matched */
extern Sub801C55B4 D_80039C78;
extern Elem801C89A4 D_80198B08[];
void func_800759A4(Obj801C52C0 *arg0, s32 arg1, Sub801C55B4 *arg2);
void func_80075B08(Obj801C52C0 *arg0, s32 arg1, Elem801C89A4 *arg2);
s32 func_80014D78(s32 arg0);
s32 func_80075FC0(Obj801CACF8 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C5798 *arg0, Sub801C55B4 *arg1);
void func_80078250(Obj801CACF8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_8007847C(Obj801CACF8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);

/* @externs: GTE render paths (fork) */
s32 func_80073924(s32 arg0);
#ifdef AC_NATIVE
void func_80076078();
#define D_80076078 func_80076078
#else
extern u8 D_80076078[];
#endif
extern s32 D_801A5DC8[];
void func_8004EA3C(MsnMotion *arg0, s32 arg1, u8 *arg2);
s32 func_80074FA4(MsnActor *arg0, MsnVec *arg1);
void func_800765E8(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80076A84(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, void (*arg5)());
s16 func_80075EB4(void);
void func_801C627C();
s32 func_80073714(MsnBot *arg0, s32 arg1);
s32 func_801C605C(MsnBot *arg0, s32 arg1, ...);
extern MsnFire D_801CC2F8[];
extern MsnDeath D_801CC378;
extern MsnFire D_801CC39C;
void func_801C5D28();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
void func_80076578(MsnBot *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80076658(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, void (*arg6)());
void func_801C591C(MsnBot *arg0, s32 arg1);
extern MsnVec D_801CC2D8[];
s32 func_8004EAD0(MsnMotion *arg0);
void func_800766E0(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
extern MsnScript D_8019FAB8;
s32 func_8006D45C();
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
void func_80076E20(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
extern MsnCannon D_8008E658[];
extern MsnModel * __ptr32 D_801A6134[];
extern u8 D_801CC954[];
extern u8 D_801CC958[];
extern u8 D_801CC95C[];
extern u8 D_801CC960[];
extern u8 D_801CC964[];
extern u8 D_801CC968[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern u8 D_8019F52E[];
extern MsnDeath D_801CC96C[];
extern u8 D_801CC9B4[];
extern u8 D_801CC9BC[];
extern u8 D_801CC9C0[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
void func_8007C790(MsnActor *arg0);
MsnEffect *func_80086F20(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
void func_801C94E8(MsnActor *arg0, MsnAttack *arg1);
void func_801C9CBC(MsnActor *arg0, MsnAttack *arg1);
void func_801CA02C(MsnActor *arg0, MsnAttack *arg1);
extern MsnArea D_801D0B68[];
void func_8006E780(u32 *arg0, MsnArea *arg1);
extern MsnSpread D_8008E610[];
extern MsnGun D_8008E530[];
extern MsnBolt D_8008FB58[];
extern MsnVolley D_8008FC48[];
extern MsnMissile D_8008FEE8[];
s32 func_801C925C(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750(MsnActor *arg0, s32 arg1);
s32 func_80075798(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4, MsnVec *arg5);
void func_80077170(MsnActor *arg0, s32 arg1, s32 arg2, MsnVec *arg3, void (*arg4)());
void func_800778B8(MsnActor *arg0, s32 arg1, s32 arg2, MsnVec *arg3, s32 arg4, void (*arg5)());
void func_8007790C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, s32 arg5, u8 *arg6);
void func_8007832C(MsnActor *arg0, s32 arg1, s32 arg2);
MsnActor *func_8006D5BC(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8007A334(MsnActor *arg0, MsnVec *arg1, MsnBurst *arg2);
void func_800835E8(MsnActor *arg0, MsnActor *arg1, MsnBurst *arg2, MsnVec *arg3, MsnVec *arg4);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 *arg4);
void func_800873F8(MsnActor *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
#ifdef AC_NATIVE
s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);
#else
void func_80015258();
#endif
s32 func_80073C2C();
extern s32 D_801A5DC4;
s32 func_80013390(s32 arg0, s32 arg1, s32 arg2);
s32 func_800143B8(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80014728(s32 arg0, MsnVec *arg1);
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C8A04(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801C8A60(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C8270(MsnNode *arg0, s32 arg1);
void func_8004DFF8(MsnMotion *arg0, s32 arg1, MsnVec *arg2);
s32 func_8004E06C(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8004E98C(MsnMotion *arg0, s32 arg1, s32 arg2, s32 arg3);
#ifdef AC_NATIVE
void * func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#else
s32 func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#endif
void func_800749A0(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, MsnVec *arg3);
void func_80076548(MsnActor *arg0, s32 arg1, void (*arg2)());
void func_801C712C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C79E8(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT060_H */
s32 func_80014DFC(s32 n, u8 *w, s32 stride);
extern u8 D_801CC400[];
extern u8 D_801CC404[];
extern u8 D_801CC408[];
extern u8 D_801CC40C[];
void func_80014338();
s32 func_8004F080();
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
