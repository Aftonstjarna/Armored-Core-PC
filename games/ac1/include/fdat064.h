#ifndef FDAT064_H
#define FDAT064_H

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
    u8 _pad1[0x67];
} Sub801C69F8;

typedef struct Elem801C6814 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C6814;

typedef struct Obj801C4F4C {
    u8 _pad0[0x8];
    Sub8004DE88 unk8;
    Sub8004DE88 unk10;
    u8 _pad18[0x14];
    Sub801C667C * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    Sub801C66B8 * __ptr32 unk38;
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
    Sub801C69F8 unk64;
    Sub8004DE88 unkCC;
    u8 _padD4[0x34];
    Elem801C6814 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
} Obj801C4F4C;

typedef struct Sub801C6778 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C6778;

typedef struct Obj801C4FA0 {
    u8 _pad0[0x12];
    u16 unk12;
    u8 _pad14[0x18];
    Sub801C6778 * __ptr32 unk2C;
    u8 _pad30[0x6];
    s16 unk36;
    u8 _pad38[0x94];
    s16 unkCC;
} Obj801C4FA0;

typedef struct Sub801C6F04 {
    void (* __ptr32 unk0)();
    u8 _pad4[0x4];
    s32 unk8;
} Sub801C6F04;

typedef struct Obj801C6F04 {
    u8 _pad0[0x14];
    Sub801C6F04 * __ptr32 unk14;
    u8 _pad18[0x10];
    u8 unk28;
} Obj801C6F04;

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

typedef struct Elem8019FB68 {
    u8 unk0;
    u8 _pad1[0x9];
    s16 unkA;
    u8 _padC[0x20];
} Elem8019FB68;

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

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

/* @externs */
void func_801C4ED4(Obj801C4EB8 *arg0);
void func_801C5DA8();
Sub801C6778 *func_80072120(s32 arg0);
s32 func_801C6520(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C68C8();
s32 func_80014D78(s32 arg0);
Sub801C6F04 *func_80073674(s32 arg0);
void func_801C6A2C(MsnEmitter *arg0); /* fork: typed when matched */
void func_8004ECA8(Sub801C4EB8 *arg0);
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, u16 arg1, u16 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
void func_8004C318(s32 arg0);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
void func_8008A80C();
extern Elem8019FB68 D_8019FB68[];
extern u16 D_801C713C;
extern u8 D_801C713E;
extern Elem801C5EA8 D_801D0B68[];
extern s16 D_801A26CE;
extern Elem801C5314 D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);

/* @externs: GTE render paths (fork) */
extern u32 D_801AC860[];
extern u8 D_801C7124[];
extern u8 D_801C7128[];
extern u8 D_801C712C[];
extern u8 D_801C7130[];
extern u8 D_801C7134[];
extern u8 D_801C7138[];
void func_80014774(MsnVec *arg0, MsnVec *arg1);
void func_80086598();
void func_800889B4();
void func_80089628(MsnEmitter *arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800898A4();
void func_80089A80(MsnEmitter *arg0, MsnVec *arg1);
void func_80089C30(MsnVec *arg0, MsnVec *arg1, s32 arg2);
extern MsnVec D_80039C78;
u16 func_80073904(void);
void func_80075418(MsnBot *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750();
s32 func_80075798();
void func_801C5C18();
s32 func_80073714(MsnBot *arg0, s32 arg1);
s32 func_801C59F8(MsnBot *arg0, s32 arg1, ...);
extern MsnFire D_801C7050[];
extern MsnDeath D_801C70D0;
extern MsnFire D_801C70F4;
s32 func_800754D0(MsnBot *arg0, MsnDeath *arg1);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78();
#endif
s32 func_800781E8(MsnBot *arg0);
void func_80078E1C(MsnBot *arg0);
void func_801C56C4();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_80073C2C();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_80076548(MsnBot *arg0, s32 arg1, void (*arg2)());
void func_80076578(MsnBot *arg0, s32 arg1, s32 arg2, void *arg3);
void func_80076658(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, void (*arg6)());
void func_8007790C();
void func_80078598(MsnBot *arg0);
void func_801C52B8(MsnBot *arg0, s32 arg1);
extern MsnVec D_801C7030[];
s32 func_8004EAD0(MsnMotion *arg0);
void func_800766E0(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
void func_8004E98C(MsnMotion *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_8004EBF8(MsnMotion *arg0);
void func_80076E20(MsnBot *arg0, s32 arg1, s32 arg2, void *arg3);
s32 func_8004F024(MsnMotion *arg0, MsnVec *arg1);
s32 func_80075FC0(MsnBot *arg0);
void func_80078250(MsnBot *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_8004CC30(s32 arg0, uptr arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
extern u8 D_801C7114[];
extern u16 D_801C7118;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern MsnFx D_801C711C;
extern MsnFx D_801C7120;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_8006D39C(MsnObj *arg0);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnScript D_8019FAB8;
s32 func_8006D45C();

#endif /* FDAT064_H */
