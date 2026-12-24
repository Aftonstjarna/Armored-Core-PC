#ifndef FDAT042_H
#define FDAT042_H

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
typedef struct Obj801C5624 {
    u8 _pad0[0x12];
    u16 unk12;
    u8 _pad14[0xB8];
    s16 unkCC;
} Obj801C5624;

typedef struct Elem801C659C {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C659C;

typedef struct Sub801C7910 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C7910;

typedef struct Sub801C70F0 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C70F0;

typedef struct Sub801C6E3C {
    u8 unk0;
    u8 _pad1[0x67];
} Sub801C6E3C;

typedef struct Obj801C6554 {
    u8 _pad0[0x8];
    Sub801C7910 unk8;
    u8 _pad10[0x1C];
    Sub801C70F0 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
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
    Sub801C6E3C unk64;
    Sub801C7910 unkCC;
    u8 _padD4[0x34];
    Elem801C659C * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
} Obj801C6554;

typedef struct Elem801C52C0 {
    u8 _pad0[0x3A];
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
    u8 _pad0[0x68];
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

typedef struct Obj801C52C0 {
    u8 _pad0[0x8];
    Sub801C5C04 unk8;
    u8 _pad10[0x1C];
    Sub801C5578 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    Sub801C5680 * __ptr32 unk38;
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
    u8 unk41;
    u8 _pad42[0xE];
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
    u8 _pad14A[0x12];
    s32 unk15C;
} Obj801C52C0;

typedef struct Obj801C7360 {
    u8 _pad0[0x8];
    u16 unk8;
    u16 unkA;
    u16 unkC;
    u8 _padE[0x14];
    u16 unk22;
    u16 unk24;
    u16 unk26;
} Obj801C7360;

typedef struct Sub801C7394 {
    void (* __ptr32 unk0)();
} Sub801C7394;

typedef struct Obj801C7394 {
    u8 _pad0[0x14];
    Sub801C7394 * __ptr32 unk14;
} Obj801C7394;

typedef struct Obj801C7910 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C7910;

typedef struct Elem801C52C0_fdat000 {
    u8 _pad0[0x30];
    u8 unk30;
    u8 unk31;
    u8 unk32;
    u8 unk33;
    u8 _pad34[0x6];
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

typedef struct Elem801C95C0 {
    u8 _pad0[0x34];
} Elem801C95C0;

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

typedef struct Task801C712C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
} Task801C712C;

typedef struct Sub801C712C {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C712C;

typedef struct Obj801C712C {
    u8 _pad0[0x2C];
    Task801C712C * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C712C * __ptr32 unk38;
} Obj801C712C;

typedef struct Elem801C712C {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C712C;

typedef struct Obj801C95A8 {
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
    Elem801C52C0_fdat000 * __ptr32 unk108;
} Obj801C95A8;

/* @externs */
void func_801C55AC(Obj801C4EB8 *arg0);
void func_801C6480(MsnBot *arg0); /* fork: when matched: pointer type changed */
extern Elem801C659C D_801CCFD8;
void func_801CCEA8(Obj801C52C0 *arg0);
void func_8004E98C(Sub801C6E3C *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C6D64();
Sub801C70F0 *func_80072120(s32 arg0);
s32 func_801C6E98(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C7240();
Sub801C7394 *func_80073674(s32 arg0);
void func_801C7360(Obj801C7360 *arg0);
void func_801C73D0();
void func_801C74EC();
extern Obj801C7910 * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub801C7910 *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C7910 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C6E3C *arg0, Sub801C7910 *arg1);
void func_800775B8(Obj801C6554 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C7910 *arg4, void (*arg5)());
void func_801C8014();
void func_801CB874(Obj801C52C0_fdat000 *arg0);
s32 func_801C9918(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801CB018();
void func_801CB528();
void func_801CBB78();
u16 func_80073904(void);
void func_8004ECA8(Sub801C4EB8 *arg0);
extern Sub801C55B4 D_80039C78;
extern Elem801C95C0 D_80198B08[];
void func_800759A4(Obj801C52C0_fdat000 *arg0, s32 arg1, Sub801C55B4 *arg2);
void func_80075B08(Obj801C52C0_fdat000 *arg0, s32 arg1, Elem801C95C0 *arg2);
extern s32 D_801AC80C;
extern Obj8019FB68 D_8019FB68;
extern Obj8019F51C * __ptr32 D_8019F51C;
void func_80078B14(Sub801A2828 *arg0, Obj8019FB68 *arg1);
s32 func_80014D78(s32 arg0);
extern s16 D_801A26CE;
extern Elem801C712C D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
s32 func_80075FC0(Obj801C95A8 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C5798 *arg0, Sub801C55B4 *arg1);
void func_80078250(Obj801C95A8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_8007847C(Obj801C95A8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);

/* @externs: GTE render paths (fork) */
s32 func_80073924(s32 arg0);
extern u16 D_801987D8[];
extern u8 D_8019F518;
extern s32 D_8019F524[];
extern MsnRideStep D_801CD51C[];
extern u8 D_801CD5FC[];
extern u8 D_801CD620[];
extern u8 D_801CD624[];
extern u8 D_801CD628[];
extern u8 D_801CD62C[];
extern u8 D_801CD630[];
extern u8 D_801CD634[];
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
MsnTarget *func_8006D4BC(s32 arg0);
s16 func_8006E6B4(s32 arg0, MsnVec *arg1);
MsnTarget *func_80075030(MsnActor *arg0, s32 arg1);
void func_801C65CC(MsnActor *arg0);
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
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
extern MsnScript D_8019FAB8;
void func_801C62F0();
s32 func_80073714(MsnBot *arg0, s32 arg1);
s32 func_801C60D0(MsnBot *arg0, s32 arg1, ...);
extern MsnFire D_801CCF14[];
extern MsnDeath D_801CCF94;
extern MsnFire D_801CCFB8;
void func_801C5D9C();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
void func_80076578(MsnBot *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80076658(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, void (*arg6)());
void func_801C5990(MsnBot *arg0, s32 arg1);
extern MsnVec D_801CCEF4[];
s32 func_8004EAD0(MsnMotion *arg0);
void func_800766E0(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801CD65C;
extern MsnFx D_801CD660;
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
extern u8 D_801CD668[];
extern u8 D_801CD66C[];
extern u8 D_801CD670[];
extern u8 D_801CD674[];
extern u8 D_801CD678[];
extern u8 D_801CD67C[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern u8 D_8019F52E[];
extern MsnDeath D_801CD680[];
extern u8 D_801CD6C8[];
extern u8 D_801CD6D0[];
extern u8 D_801CD6D4[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
s32 func_800754D0(MsnActor *arg0, MsnDeath *arg1);
void func_80078598(MsnActor *arg0);
void func_80078E1C(MsnActor *arg0);
void func_8007C790(MsnActor *arg0);
MsnEffect *func_80086F20(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
void func_801CA104(MsnActor *arg0, MsnAttack *arg1);
void func_801CA8D8(MsnActor *arg0, MsnAttack *arg1);
void func_801CAC48(MsnActor *arg0, MsnAttack *arg1);
extern MsnArea D_801D0B68[];
void func_8006E780(u32 *arg0, MsnArea *arg1);
extern MsnSpread D_8008E610[];
extern MsnGun D_8008E530[];
extern MsnBolt D_8008FB58[];
extern MsnVolley D_8008FC48[];
extern MsnMissile D_8008FEE8[];
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78();
#endif
s32 func_801C9E78(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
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
void func_801C9620(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801C967C(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C8E8C(MsnNode *arg0, s32 arg1);
void func_8004DFF8(MsnMotion *arg0, s32 arg1, MsnVec *arg2);
s32 func_8004E06C(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4);
#ifdef AC_NATIVE
void * func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#else
s32 func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#endif
void func_800749A0(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, MsnVec *arg3);
void func_80076548(MsnActor *arg0, s32 arg1, void (*arg2)());
void func_801C7D48();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C8604(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT042_H */
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
void func_8008A798(s32 arg0);
extern s32 D_801CD664;
extern u16 D_8019F52A_a[]; /* D_8019F52A read as an array: its address is kept in a register */
extern s32 D_801A5DC8_v; /* D_801A5DC8 as the scalar it is where this header declares an array */
extern MsnSaved D_801987D8_r[];
extern MsnDeath D_801CD638;
