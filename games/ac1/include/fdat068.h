#ifndef FDAT068_H
#define FDAT068_H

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
typedef struct Obj801CB994 {
    u8 _pad0[0x50];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
} Obj801CB994;

typedef struct Sub801C5B78 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5B78;

typedef struct Sub801C58D4 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Sub801C58D4;

typedef struct Sub801C63FC {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C63FC;

typedef struct Sub801C65E0 {
    u8 _pad0[0x18];
    s16 unk18;
    u8 _pad1A[0x4E];
} Sub801C65E0;

typedef struct Sub801C55A0 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C55A0;

typedef struct Sub801C52E0 {
    u8 _pad0[0x8];
    s16 unk8;
} Sub801C52E0;

typedef struct Obj801C58D4 {
    Sub801C55A0 * __ptr32 unk0;
    Sub801C52E0 * __ptr32 unk4;
    Sub801C63FC unk8;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x18];
    Sub801C5B78 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x4];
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
    Sub801C65E0 unk64;
    Sub801C63FC unkCC;
    u8 _padD4[0x34];
    Sub801C58D4 * __ptr32 unk108;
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
} Obj801C58D4;

typedef struct Sub801C5EA0 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5EA0;

typedef struct Obj801C5EA0 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C5EA0 * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x4];
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C5EA0;

typedef struct Obj801C63FC {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C63FC;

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

typedef struct Elem801C80AC {
    u8 _pad0[0x34];
} Elem801C80AC;

typedef struct Obj801CA400 {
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
} Obj801CA400;

/* @externs */
extern Sub801C58D4 D_801CBA34;
void func_801CB994(Obj801CB994 *arg0);
Sub801C5B78 *func_80072120(s32 arg0);
s32 func_801C5920(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C5BB4();
Sub801C5EA0 *func_80073674(s32 arg0);
s32 func_801C5E58(s32 arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C5D18(); /* fork: typed when matched; a panel's hit callback */
void func_801C5F14();
void func_801C6030();
void func_80056C6C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
extern Obj801C63FC * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub801C63FC *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C63FC *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C65E0 *arg0, Sub801C63FC *arg1);
void func_800775B8(Obj801C58D4 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C63FC *arg4, void (*arg5)());
void func_801C6B00();
void func_801CA360(Obj801C52C0 *arg0);
s32 func_801C8404(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C9B04();
void func_801CA014();
void func_801CA664();
void func_8008A80C();
u16 func_80073904(void);
s32 func_800754D0(Obj801C58D4 *arg0, u8 *arg1);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 8 and with 11 arguments */
#endif
void func_80078E1C(Obj801C58D4 *arg0);
s32 func_801C5494(Obj801C58D4 *arg0);
#ifndef AC_NATIVE
s32 rand();
#endif
extern u8 D_801CB9E0[];
extern u8 D_801CBA04[];
void func_801C5440(Obj801C58D4 *arg0, u8 arg1);
s32 func_801C56B0(MsnBot *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C55A0(Obj801C58D4 *arg0);
void func_801C57E4();
void func_80078598(Obj801C58D4 *arg0);
void func_8007732C(Obj801C58D4 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C63FC *arg4, void (*arg5)());
void func_801C52E0(Obj801C58D4 *arg0);
extern Sub801C55B4 D_80039C78;
extern Elem801C80AC D_80198B08[];
void func_800759A4(Obj801C52C0 *arg0, s32 arg1, Sub801C55B4 *arg2);
void func_80075B08(Obj801C52C0 *arg0, s32 arg1, Elem801C80AC *arg2);
s16 func_80075EB4(void);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
void func_80014728(s32 arg0, Sub801C63FC *arg1);
void func_80014338(Sub801C63FC *arg0, s32 arg1, Sub801C63FC *arg2);
s32 func_800143B8(Sub801C63FC *arg0, s32 arg1, s32 arg2, Sub801C63FC *arg3); /* fork: prototype corrected (definition is s32) */
s32 func_8004F080(Sub801C65E0 *arg0, Sub801C63FC *arg1);
s32 func_80075FC0(Obj801CA400 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C5798 *arg0, Sub801C55B4 *arg1);
void func_80078250(Obj801CA400 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_8007847C(Obj801CA400 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);

/* @externs: GTE render paths (fork) */
s32 func_80073924(s32 arg0);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
#ifdef AC_NATIVE
void func_80076078();
#define D_80076078 func_80076078
#else
extern u8 D_80076078[];
#endif
extern s32 D_801A5DC8[];
void func_8004EA3C(MsnMotion *arg0, s32 arg1, u8 *arg2);
s32 func_8004EAD0(MsnMotion *arg0);
s32 func_80074FA4(MsnActor *arg0, MsnVec *arg1);
void func_80076578(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800765E8(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800766E0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, void (*arg6)());
void func_80076A84(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, void (*arg5)());
extern u8 D_801CBA24[];
extern u8 D_801CBA28[];
extern u8 D_801CBA2C[];
extern u8 D_801CBA30[];
s32 func_80073714(MsnBot *arg0, s32 arg1);
extern u8 D_80031A94[];
extern u8 D_80031B34[];
extern u32 D_801AC860[];
extern u8 D_801CBF80[];
void func_80073170(void);
void *func_80086854(s32 arg0, void *arg1, void *arg2);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801CBF78;
extern MsnFx D_801CBF7C;
void func_8006D39C(MsnObj *arg0);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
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
extern u8 D_801CBF84[];
extern u8 D_801CBF88[];
extern u8 D_801CBF8C[];
extern u8 D_801CBF90[];
extern u8 D_801CBF94[];
extern u8 D_801CBF98[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern u8 D_8019F52E[];
extern MsnDeath D_801CBF9C[];
extern u8 D_801CBFE4[];
extern u8 D_801CBFEC[];
extern u8 D_801CBFF0[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
void func_8007C790(MsnActor *arg0);
MsnEffect *func_80086F20(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
void func_801C8BF0(MsnActor *arg0, MsnAttack *arg1);
void func_801C93C4(MsnActor *arg0, MsnAttack *arg1);
void func_801C9734(MsnActor *arg0, MsnAttack *arg1);
extern MsnArea D_801D0B68[];
void func_8006E780(u32 *arg0, MsnArea *arg1);
extern MsnSpread D_8008E610[];
extern MsnGun D_8008E530[];
extern MsnBolt D_8008FB58[];
extern MsnVolley D_8008FC48[];
extern MsnMissile D_8008FEE8[];
s32 func_801C8964(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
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
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80014D78(s32 arg0);
void func_801C810C(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801C8168(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C7978(MsnNode *arg0, s32 arg1);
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
void func_801C6834();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C70F0(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT068_H */
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
