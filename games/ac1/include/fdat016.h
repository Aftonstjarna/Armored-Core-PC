#ifndef FDAT016_H
#define FDAT016_H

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
typedef struct Obj801C6A60 {
    u8 _pad0[0x36];
    s16 unk36;
    u8 _pad38[0x20];
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0xA8];
    u8 * __ptr32 unk108;
} Obj801C6A60;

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

typedef struct Sub801C5B7C {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C5B7C;

/* fork: addition (the next 51 lines) */
/* FDAT_016's view of an actor (MsnActor) as func_801C69BC starts it: unk108-unk10E are its own counters here. */
typedef struct Act801C69BC {
    u8 _pad0[0x32];
    u16 unk32;
    u8 _pad34[0x2];
    s16 unk36;
    u8 _pad38[0xA];
    u8 unk42;
    u8 _pad43[0xD];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    u8 _pad58[0x12];
    s16 unk6A;
    s16 unk6C;
    u8 _pad6E[0x8E];
    u16 unkFC;
    u8 unkFE;
    u8 _padFF;
    u16 unk100;
    u8 _pad102[0x6];
    s16 unk108;
    s16 unk10A;
    s16 unk10C;
    s16 unk10E;
    u8 _pad110[0x60];
} Act801C69BC;

/* FDAT_016's carrier (an actor) as func_801C62CC steps it, and its area's mover task (this frame's step at 8). */
typedef struct Car801C62CC {
    u8 _pad0[0x8];
    MsnVec unk8;
    MsnVec unk10;
    u8 _pad18[0x28];
    u8 unk40;
    u8 _pad41;
    u8 unk42;
    u8 _pad43[0xB9];
    u16 unkFC;
    u8 unkFE;
    u8 unkFF;
    u8 _pad100[0x8];
    s16 unk108;
    s16 unk10A;
    s16 unk10C;
    s16 unk10E;
} Car801C62CC;
typedef struct Mover801C62CC {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    MsnVec unk8;
} Mover801C62CC;

typedef struct Obj801C52C0 {
    Sub801C5B7C * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C52D0 unk8;
    Sub801C52D0 unk10;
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
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
} Obj801C52C0;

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

typedef struct Task801C788C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    s32 unk8;
} Task801C788C;

typedef struct Obj801C78F4 {
    u8 _pad0[0x14];
    Task801C788C * __ptr32 unk14;
} Obj801C78F4;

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

typedef struct Obj801C5458 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C5458;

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

typedef struct Sub801C5BDC {
    u8 _pad0[0x12];
    s16 unk12;
} Sub801C5BDC;

typedef struct Elem801C85FC {
    u8 _pad0[0x2];
    u16 unk2;
    u8 _pad4[0x28];
} Elem801C85FC;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

typedef struct Elem801CA2EC {
    u8 _pad0[0x34];
} Elem801CA2EC;

typedef struct Obj801CC640 {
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
} Obj801CC640;

/* @externs */
void func_801C62CC();
void func_801C69BC(Obj801C6A60 *arg0);
void func_801C66DC();
void func_801C6904();
void func_801C68E4(void);
extern u8 D_801CDC7C[];
void func_801CDBD4(Obj801C52C0 *arg0);
void *func_80072120(s32 arg0);
s32 func_801C72A8(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched */
void func_801C730C(Obj801C730C *arg0);
s32 func_801C7390(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_8006D39C(Obj801C730C *arg0);
s32 func_8006D45C();
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4); /* fork: prototype corrected: returns a value (was void) */
void func_801C7624(Obj801C730C *arg0);
s32 func_801C76C0(Obj801C730C *arg0, s32 arg1, s32 arg2, ...);
void *func_80073674(s32 arg0);
void func_801C7758();
s32 func_801C7A70(s32 arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C7930(); /* fork: typed when matched; a panel's hit callback */
void func_801C7B2C();
void func_801C7C48();
extern Obj801C5458 * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub801C52D0 *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C52D0 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C563C *arg0, Sub801C52D0 *arg1);
void func_800775B8(Obj801C52C0 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C52D0 *arg4, void (*arg5)());
void func_801C8D40();
void func_801CC5A0(Obj801C52C0_fdat000 *arg0);
void func_801CC8A4();
s32 func_801CA644(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801CBD44();
void func_801CC254();
u16 func_80073904(void);
void func_80078598(Obj801C52C0 *arg0);
s32 func_800754D0(Obj801C52C0 *arg0, u8 *arg1);
void func_80078E1C(Obj801C52C0 *arg0);
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern s32 D_801A5DC4;
extern u8 D_801CDC20[];
extern u8 D_80039C78[];
extern u8 D_8019F52E[];
extern u8 D_801CDC44[];
extern u8 D_801CDC48[];
extern u8 D_801CDC4C[];
Sub801C5BDC *func_80086F20(s32 arg0, Sub801C52D0 *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
s32 func_801C59F8(Obj801C52C0 *arg0);
/* fork: addition (the next 8 lines) */
s32 func_80074CA0();
void func_8004C98C();
s32 func_8004F080();
void *func_800705D8();
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_80014AE4(s32 arg0, s32 arg1, s32 arg2, MsnVec *arg3);
void func_801C5384();
void func_801C55C0();
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 8 and with 11 arguments */
#endif
extern Elem801C85FC D_8019FB94[];
s16 func_80014DAC(s32 arg0);
s32 func_80014D30(s32 arg0);
void func_80075A18(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_80075A54(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
extern Elem801CA2EC D_80198B08[];
void func_800759A4(Obj801C52C0_fdat000 *arg0, s32 arg1, u8 *arg2);
void func_80075B08(Obj801C52C0_fdat000 *arg0, s32 arg1, Elem801CA2EC *arg2);
s32 func_80014D78(s32 arg0);
void func_8007847C(Obj801CC640 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_80078250(Obj801CC640 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
s32 func_80075FC0(Obj801CC640 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C5798 *arg0, Sub801C55B4 *arg1);

/* @externs: GTE render paths (fork) */
s32 func_80073924(s32 arg0);
extern u16 D_801987D8[];
extern u8 D_8019F518;
extern s32 D_8019F524[];
extern MsnRideStep D_801CE1C0[];
extern u8 D_801CE2A0[];
extern u8 D_801CE2C4[];
extern u8 D_801CE2C8[];
extern u8 D_801CE2CC[];
extern u8 D_801CE2D0[];
extern u8 D_801CE2D4[];
extern u8 D_801CE2D8[];
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8004ECA8(MsnMotion *arg0);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
MsnTarget *func_8006D4BC(s32 arg0);
s16 func_8006E6B4(s32 arg0, MsnVec *arg1);
MsnTarget *func_80075030(MsnActor *arg0, s32 arg1);
void func_801C6B10(MsnActor *arg0);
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
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
extern u8 D_801CE2E4[];
extern u8 D_801CE2EC[];
extern u8 D_801CE2F0[];
extern u8 D_801CE2F4[];
extern u8 D_80031A94[];
extern u8 D_80031B34[];
extern u32 D_801AC860[];
extern u8 D_801CE2F8[];
void func_80073170(void);
void *func_80086854(s32 arg0, void *arg1, void *arg2);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801CE2DC;
extern MsnFx D_801CE2E0;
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
extern u8 D_801CE324[];
extern u8 D_801CE328[];
extern u8 D_801CE32C[];
extern u8 D_801CE330[];
extern u8 D_801CE334[];
extern u8 D_801CE338[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern MsnDeath D_801CE33C[];
extern u8 D_801CE384[];
extern u8 D_801CE38C[];
extern u8 D_801CE390[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
void func_8007C790(MsnActor *arg0);
void func_801CAE30(MsnActor *arg0, MsnAttack *arg1);
void func_801CB604(MsnActor *arg0, MsnAttack *arg1);
void func_801CB974(MsnActor *arg0, MsnAttack *arg1);
extern MsnArea D_801D0B68[];
void func_8006E780(u32 *arg0, MsnArea *arg1);
extern MsnSpread D_8008E610[];
extern MsnGun D_8008E530[];
extern MsnBolt D_8008FB58[];
extern MsnVolley D_8008FC48[];
extern MsnMissile D_8008FEE8[];
s32 func_801CABA4(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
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
s32 func_80013390(s32 arg0, s32 arg1, s32 arg2);
s32 func_800143B8(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80014728(s32 arg0, MsnVec *arg1);
void func_80075BC0(MsnActor *arg0, MsnVec *arg1);
void func_800784F8(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801CA34C(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801CA3A8(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C9BB8(MsnNode *arg0, s32 arg1);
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
void func_801C8A74();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C9330(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT016_H */
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
extern s32 D_801A5DC8_v; /* D_801A5DC8 as the scalar it is where this header declares an array */
extern MsnSaved D_801987D8_r[];
void func_80075350(MsnActor *arg0, uptr arg1, uptr arg2, uptr arg3);
extern s32 D_801AC80C;
void func_80078B14(MsnActor *arg0, MsnRec *arg1);
extern MsnScript D_8019FAB8;
extern MsnKindProcs * __ptr32 D_8019F51C;
extern s32 D_801CDC6C[];
extern u8 D_801CDC70[];
void func_80072548(MsnArea *arg0);
extern s16 D_801CE2FC;
extern s16 D_801CE300;
extern s32 D_801CE304;
extern s32 D_801CE30C;
extern s32 D_801CE310;
extern s32 D_801CE314;
extern s32 D_801CE318;
extern s32 D_801CE31C;
extern s32 D_801CE320;
extern u16 D_8019F52A_a[];
extern u16 D_8019F528;
void func_8008A798(s32 arg0);
void func_80078CFC(MsnRec *arg0);
void func_8004C318(s32 arg0);
#ifdef AC_NATIVE
void func_8008C2FC(s32 flags, ...);
#else
void func_8008C2FC(s32 arg0);
#endif
s32 func_80052338(void);

extern MsnBurst D_801CDC74;
s16 *func_80074280(MsnActor *arg0);
