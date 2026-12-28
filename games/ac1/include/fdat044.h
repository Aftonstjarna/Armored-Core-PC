#ifndef FDAT044_H
#define FDAT044_H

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
typedef struct Elem801C52C0 {
    u8 _pad0[0x30];
    u8 unk30;
    u8 unk31;
    u8 unk32;
    u8 unk33;
    u8 _pad34[0x6];
    u8 unk3A;
    u8 unk3B;
} Elem801C52C0;

typedef struct Sub801C5C04 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C5C04;

typedef struct Sub801C52C0 {
    u8 unk0;
    u8 _pad1[0x9];
    s16 unkA;
    u8 _padC[0xC];
    s16 unk18;
    u8 _pad1A[0x4E];
} Sub801C52C0;

typedef struct Sub801C5578 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u8 unk10;
    u8 _pad11;
    s16 unk12;
    u16 unk14;
    s16 unk16;
    s16 unk18;
    s16 unk1A;
} Sub801C5578;

typedef struct Sub801C5680 {
    u16 unk0;
    u8 _pad2[0x5];
    s8 unk7;
} Sub801C5680;

typedef struct Sub801C4DE4 {
    u8 _pad0[0xA];
    s16 unkA;
    u8 _padC[0x10];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C4DE4;

typedef struct Obj801C52C0 {
    Sub801C4DE4 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C5C04 unk8;
    u8 _pad10[0x1C];
    Sub801C5578 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    Sub801C5680 * __ptr32 unk38;
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x1];
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    u8 _pad42[0x6];
    void * __ptr32 unk48;
    u8 _pad4C[0x4];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C52C0 unk64;
    Sub801C5C04 unkCC;
    u8 _padD4[0x2C];
    u8 unk100;
    u8 _pad101[0x7];
    Elem801C52C0 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 unk14A[4];
    u8 _pad14E[0xE];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C52C0;

typedef struct Sub801C572C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C572C;

typedef struct Obj801C572C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C572C * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x4];
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C572C;

typedef struct Obj801C6718 {
    u8 _pad0[0x4];
    u16 unk4;
    u8 _pad6[0x8];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x4];
    u16 unk18;
    u16 unk1A;
    s16 unk1C;
    u8 _pad1E[0x8];
    u16 unk26;
    u8 _pad28[0x92];
    s16 unkBA;
} Obj801C6718;

typedef struct Obj801C5C04 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C5C04;

typedef struct Elem801C52C0_fdat000 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
    u8 _pad3C[0x508];
} Elem801C52C0_fdat000;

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
    u8 _pad1[0x67];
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
    Elem801C52C0_fdat000 * __ptr32 unk108;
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

typedef struct Elem801C8B7C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x2C];
} Elem801C8B7C;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

typedef struct Task801C60BC {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
} Task801C60BC;

typedef struct Sub801C60BC {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C60BC;

typedef struct Obj801C60BC {
    u8 _pad0[0x2C];
    Task801C60BC * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C60BC * __ptr32 unk38;
} Obj801C60BC;

typedef struct Elem801C60BC {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C60BC;

typedef struct Obj801CAED0 {
    u8 _pad0[0x8];
    Sub801C5C04 unk8;
    u8 _pad10[0x1A];
    u16 unk2A;
    u8 _pad2C[0x2];
    s16 unk2E;
    u8 _pad30[0x11];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)();
    u8 _pad54[0x10];
    Sub801C52C0 unk64;
    u8 _padCC[0x3C];
    Elem801C52C0 * __ptr32 unk108;
} Obj801CAED0;

/* @externs */
extern Elem801C52C0 D_801CC4B0;
void func_801CC464(Obj801C52C0 *arg0);
Sub801C5578 *func_80072120(s32 arg0);
s32 func_801C5E28(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
Sub801C572C *func_80073674(s32 arg0);
void func_801C61D0(Obj801C5F00 *arg0);
void func_801C6234(Obj801C5F00 *arg0);
void func_801C6318();
void func_8004C318(s32 arg0);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u16 D_8019F528;
extern u16 D_8019F52C;
extern s32 D_801CCA40;
s16 func_8006E6B4(s32 arg0, Obj801C6718 *arg1);
extern Obj801C5C04 * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub801C5C04 *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C5C04 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C52C0 *arg0, Sub801C5C04 *arg1);
void func_800775B8(Obj801C52C0 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C5C04 *arg4, void (*arg5)());
void func_801C75D0();
void func_801CAE30(Obj801C52C0_fdat000 *arg0);
s32 func_801C8ED4(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801CA5D4();
void func_801CAAE4();
void func_801CB134();
u16 func_80073904(void);
extern Elem801C5F00 D_801D0B68[];
#ifndef AC_NATIVE
s32 rand(void);
#endif
s32 func_800754D0(Obj801C52C0 *arg0, u8 *arg1);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 8 and with 11 arguments */
#endif
void func_80078598(); /* fork: K&R: the mission engine passes the actor */
void func_80078E1C(Obj801C52C0 *arg0);
s32 func_801C575C(Obj801C52C0 *arg0);
extern u8 D_801CC9F4[];
extern u8 D_801CCA18[];
void func_801C561C();
s32 func_801C5AB0(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C5850(Obj801C52C0 *arg0);
void func_801C5C54();
extern Sub801C55B4 D_80039C78;
extern Elem801C8B7C D_80198B08[];
void func_800759A4(Obj801C52C0_fdat000 *arg0, s32 arg1, Sub801C55B4 *arg2);
void func_80075B08(Obj801C52C0_fdat000 *arg0, s32 arg1, Elem801C8B7C *arg2);
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
extern s16 D_801A26CE;
extern Elem801C60BC D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
s32 func_80075FC0(Obj801CAED0 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C52C0 *arg0, Sub801C5C04 *arg1);
void func_80078250(Obj801CAED0 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_8007847C(Obj801CAED0 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
s32 func_80014D78(s32 arg0);

/* @externs: GTE render paths (fork) */
s32 func_80073924(s32 arg0);
#ifdef AC_NATIVE
void func_80076078();
#define D_80076078 func_80076078
#else
extern u8 D_80076078[];
#endif
void func_8004EA3C(MsnMotion *arg0, s32 arg1, u8 *arg2);
s32 func_8004EAD0(MsnMotion *arg0);
s32 func_80074FA4(MsnActor *arg0, MsnVec *arg1);
void func_800765E8(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800766E0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, void (*arg6)());
void func_80076A84(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, void (*arg5)());
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
void func_8004C98C();
s32 func_8004F080();
s32 func_80073714(MsnActor *arg0, s32 arg1);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
extern s32 D_801A5DC8;
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_801C534C();
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801CCA38;
extern MsnFx D_801CCA3C;
void func_8006D39C(MsnObj *arg0);
s32 func_8006D45C();
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
void func_80076E20(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
extern MsnCannon D_8008E658[];
extern MsnModel * __ptr32 D_801A6134[];
extern u8 D_801CCA64[];
extern u8 D_801CCA68[];
extern u8 D_801CCA6C[];
extern u8 D_801CCA70[];
extern u8 D_801CCA74[];
extern u8 D_801CCA78[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern u8 D_8019F52E[];
extern MsnDeath D_801CCA7C[];
extern u8 D_801CCAC4[];
extern u8 D_801CCACC[];
extern u8 D_801CCAD0[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
void func_8007C790(MsnActor *arg0);
MsnEffect *func_80086F20(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
void func_801C96C0(MsnActor *arg0, MsnAttack *arg1);
void func_801C9E94(MsnActor *arg0, MsnAttack *arg1);
void func_801CA204(MsnActor *arg0, MsnAttack *arg1);
void func_8006E780(u32 *arg0, MsnArea *arg1);
extern MsnSpread D_8008E610[];
extern MsnGun D_8008E530[];
extern MsnBolt D_8008FB58[];
extern MsnVolley D_8008FC48[];
extern MsnMissile D_8008FEE8[];
s32 func_801C9434(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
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
void func_801C8BDC(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801C8C38(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C8448(MsnNode *arg0, s32 arg1);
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
void func_801C7304();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C7BC0(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT044_H */
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
extern s32 D_801A5DC8_a[]; /* D_801A5DC8 read as an array: its address is kept in a register */
/* The effect func_801C67A0 steps and the trail it starts (func_80086BC4, stepped by func_801C6718). */
typedef struct Fx801C67A0 {
    s16 unk0;
    s16 unk2;
    u16 unk4;
    u8 _pad6[0x8];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    void (* __ptr32 unk14)();
    u8 _pad18[0xE];
    u16 unk26;
    u8 _pad28[0x92];
    s16 unkBA;
} Fx801C67A0;
extern s32 D_801CCA48;
extern u8 D_801AC8A0;
extern u8 D_801AC8A1;
extern u8 D_801AC8A2;
extern u8 D_801AC8A3;
extern u8 D_80041BBB;
#ifndef AC_NATIVE
void SsSetMVol(s32 arg0, s32 arg1);
#endif
extern s32 D_801AC81C;
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
Fx801C67A0 *func_80086BC4();
void func_80056B54(s32 arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6);
extern s32 D_8019F524;
extern s32 D_801CCA44;
extern s32 D_801CCA4C;
extern s32 D_801CCA50;
extern s32 D_801CCA54[];
extern MsnVec D_801D0E38; /* area 11's position (D_801D0B68[11].unk10), via c_syms */
void func_8008A80C(void);
s32 func_80052338(void);
void func_8008A778(s32 arg0, s32 arg1, s32 arg2);
#ifdef AC_NATIVE
void func_8008C2FC(s32 flags, ...);
#else
void func_8008C2FC(s32 arg0);
#endif
#ifndef AC_NATIVE
s32 rcos(s32 arg0);
#endif
void func_80014774(MsnVec *arg0, MsnVec *arg1);
Fx801C67A0 *func_80085A14();
extern u16 D_8019F52C_a[]; /* D_8019F52C read through a kept base */
