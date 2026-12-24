#ifndef FDAT040_H
#define FDAT040_H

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
typedef struct Elem801C52F0 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C52F0;

typedef struct Sub801C6A24 {
    u8 _pad0[0xA];
    s16 unkA;
} Sub801C6A24;

typedef struct Sub801C6AA0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C6AA0;

typedef struct Sub801C6020 {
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
} Sub801C6020;

typedef struct Obj801C6020 {
    u16 unk0;
    u8 _pad2[0x5];
    u8 unk7;
    u8 _pad8[0x2];
    u8 unkA;
    u8 _padB[0x1];
} Obj801C6020;

typedef struct Sub801C6C84 {
    u8 unk0;
    u8 _pad1[0x67];
} Sub801C6C84;

typedef struct Obj801C52F0 {
    Sub801C6A24 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C6AA0 unk8;
    Sub801C6AA0 unk10;
    u8 _pad18[0x14];
    Sub801C6020 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    Obj801C6020 * __ptr32 unk38;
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
    Sub801C6C84 unk64;
    Sub801C6AA0 unkCC;
    u8 _padD4[0x34];
    Elem801C52F0 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u16 unk160;
    u8 _pad162[0x2];
} Obj801C52F0;

typedef struct Sub8004DE88 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub8004DE88;

typedef struct Task801C6254 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Task801C6254;

typedef struct Sub801C6254 {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C6254;

typedef struct Sub801C5458 {
    u8 _pad0[0x18];
    s16 unk18;
    u8 _pad1A[0x1E];
} Sub801C5458;

typedef struct Elem801C52C0 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C52C0;

typedef struct Obj801C52C0 {
    u8 _pad0[0x8];
    Sub8004DE88 unk8;
    u8 _pad10[0x6];
    s16 unk16;
    u8 _pad18[0x14];
    Task801C6254 * __ptr32 unk2C;
    u8 _pad30[0x6];
    u16 unk36;
    Sub801C6254 * __ptr32 unk38;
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
    Sub801C5458 unk64;
    u8 _pad9C[0x30];
    Sub8004DE88 unkCC;
    u8 _padD4[0x28];
    u16 unkFC;
    u16 unkFE;
    u8 _pad100[0x8];
    Elem801C52C0 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 unk14A[4];
    u8 _pad14E[0xE];
    s32 unk15C;
    u16 unk160;
} Obj801C52C0;

typedef struct Sub801C665C {
    void (* __ptr32 unk0)();
} Sub801C665C;

typedef struct Obj801C665C {
    u8 _pad0[0x14];
    Sub801C665C * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
} Obj801C665C;

typedef struct Obj801C6A24 {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])();
} Obj801C6A24;

typedef struct Obj801C6AA0 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Obj801C6AA0;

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

typedef struct Sub801C5EA8 {
    u8 _pad0[0x10];
    u8 unk10;
} Sub801C5EA8;

typedef struct Sub801C6050 {
    u8 _pad0[0x6];
    u8 unk6;
} Sub801C6050;

typedef struct Elem801C5F00 {
    u8 _pad0[0x26];
    s16 unk26;
    u16 * __ptr32 unk28;
    Sub801C5EA8 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C6050 * __ptr32 unk38;
    u8 _pad3C[0x4];
} Elem801C5F00;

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
    u8 _pad10[0x1C];
    s16 unk2C;
    u8 _pad2E[0x8];
    s16 unk36;
    s16 unk38;
    u8 _pad3A[0x2];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C4C94 *, s32);
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C4D98 unk64;
    u8 _pad70[0x5C];
    Sub801C4C94 unkCC;
    u8 _padD4[0x88];
    s32 unk15C;
} Obj801C4C94;

typedef struct Sub801C6068 {
    s32 unk0;
} Sub801C6068;

typedef struct Elem801C6068 {
    Sub801C6068 * __ptr32 unk0;
    u8 _pad4[0x3C];
} Elem801C6068;

typedef struct Elem801C8750 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x2C];
} Elem801C8750;

typedef struct Task801C638C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
} Task801C638C;

typedef struct Sub801C638C {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C638C;

typedef struct Obj801C638C {
    u8 _pad0[0x2C];
    Task801C638C * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C638C * __ptr32 unk38;
} Obj801C638C;

typedef struct Sub801C5D80 {
    u8 _pad0[0xC];
    s32 unkC;
} Sub801C5D80;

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
void func_801CC038(Obj801C52F0 *arg0);
extern Elem801C52C0 D_801CC084;
extern Elem801C52F0 D_801CC5C8;
Sub801C6020 *func_80072120(s32 arg0);
void func_801C5E5C(MsnArea *arg0); /* fork: typed when matched */
s32 func_801C5DE4(MsnArea *arg0, s32 arg1, MsnMsgSrc * __ptr32 *arg2, ...); /* fork: typed when matched */
s32 func_801C60F8(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C64A0();
Sub801C665C *func_80073674(s32 arg0);
void func_801C6580(Obj801C5F00 *arg0);
void func_801C65E4(Obj801C5F00 *arg0);
extern Obj801C6A24 * __ptr32 D_8019F51C;
extern s32 D_801CCB90;
void func_801C52C0(Obj801C52C0 *arg0);
extern Obj801C6AA0 * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub801C6AA0 *arg1, s32 arg2, s32 arg3);
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C6AA0 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8004DE88(Sub801C6C84 *arg0, Sub801C6AA0 *arg1);
void func_800775B8(Obj801C52F0 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C6AA0 *arg4, void (*arg5)());
void func_801C71A4();
s32 func_801C8AA8(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801CA1A8();
void func_801CA6B8();
void func_801CAA04(Obj801C52C0_fdat000 *arg0);
void func_801CAD08();
u16 func_80073904(void);
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, s32 arg1, s32 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
extern Elem801C5F00 D_801D0B68[];
void func_8004E98C(Sub801C4D98 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C53FC();
s32 func_801C5560(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C55B0();
extern Elem801C6068 D_801D0B94[];
extern Sub801C55B4 D_80039C78;
extern Elem801C8750 D_80198B08[];
void func_800759A4(Obj801C52C0_fdat000 *arg0, s32 arg1, Sub801C55B4 *arg2);
void func_80075B08(Obj801C52C0_fdat000 *arg0, s32 arg1, Elem801C8750 *arg2);
extern s16 D_801A26CE;
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
void func_801C5CE0(MsnArea *arg0, MsnVec *arg1, s32 arg2); /* fork: when matched: parameter types corrected */
s32 func_80075FC0(Obj801C95A8 *arg0); /* fork: prototype corrected: returns a value (was void) */
s32 func_8004F024(Sub801C5798 *arg0, Sub801C55B4 *arg1);
void func_80078250(Obj801C95A8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_8007847C(Obj801C95A8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);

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
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
extern u8 D_801CCB0C[];
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800148E4(s32 arg0, s32 arg1, s32 arg2);
s32 func_801C5320(MsnActor *arg0);
extern u32 D_801AC860[];
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801CCB50[];
extern u16 D_801CCB54;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern MsnFx D_801CCB58;
extern MsnFx D_801CCB5C;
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
extern u8 D_801CCB94[];
extern u8 D_801CCB98[];
extern u8 D_801CCB9C[];
extern u8 D_801CCBA0[];
extern u8 D_801CCBA4[];
extern u8 D_801CCBA8[];
s32 func_8004EBF8(MsnMotion *arg0);
s32 func_800781E8(MsnActor *arg0);
void func_80085E98();
void func_80086448();
void func_8008840C();
void func_800889B4();
void func_8008915C();
extern u8 D_8019F52E[];
extern MsnDeath D_801CCBAC[];
extern u8 D_801CCBF4[];
extern u8 D_801CCBFC[];
extern u8 D_801CCC00[];
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
s32 func_800754D0(MsnActor *arg0, MsnDeath *arg1);
void func_80078598(MsnActor *arg0);
void func_80078E1C(MsnActor *arg0);
void func_8007C790(MsnActor *arg0);
MsnEffect *func_80086F20(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);
void func_801C9294(MsnActor *arg0, MsnAttack *arg1);
void func_801C9A68(MsnActor *arg0, MsnAttack *arg1);
void func_801C9DD8(MsnActor *arg0, MsnAttack *arg1);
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
s32 func_801C9008(MsnActor *arg0, MsnAttack *arg1, s32 arg2, s32 arg3);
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
s32 func_80014D78(s32 arg0);
void func_801C87B0(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_801C880C(MsnActor *arg0, s32 arg1, MsnVec *arg2);
s32 func_801C801C(MsnNode *arg0, s32 arg1);
void func_8004DFF8(MsnMotion *arg0, s32 arg1, MsnVec *arg2);
s32 func_8004E06C(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4);
#ifdef AC_NATIVE
void * func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#else
s32 func_80074800(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, s32 arg3);
#endif
void func_800749A0(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, MsnVec *arg3);
void func_80076548(MsnActor *arg0, s32 arg1, void (*arg2)());
void func_801C6ED8();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_8007A0E4();
void func_801C7794(MsnActor *arg0, MsnDef *arg1, MsnBurst *arg2);

#endif /* FDAT040_H */
extern MsnFire gMsnTurretShot; /* the turret's shot (c_syms) */
s32 func_80072A00();
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
void D_800760DC(); /* an executable routine splat named as data: the motions' default end callback */
#endif
typedef struct Blk801CCB6C {
    u8 unk0[0x4];
} Blk801CCB6C;
extern u16 D_8019F52C[];
extern s32 D_801CCB60;
extern s32 D_801CCB64;
extern Blk801CCB6C D_801CCB6C[8];
extern Blk801CCB6C D_8008DCC4[8];
void func_8008A778(s32 arg0, s32 arg1, s32 arg2);
extern MsnScript D_8019FAB8;
extern s32 D_801CCB68;
extern s32 D_800411F4[];
extern s32 D_8019F524[];
extern s32 D_801CCB8C;
extern s32 D_801AC81C;
s32 func_80014DAC(s32 arg0);
MsnSmoke *func_80086854(s32 arg0, void *arg1, void *arg2);
s32 func_80052338(void);
void func_8004C318(s32 arg0);
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
void func_80062860(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8008A80C(void);
