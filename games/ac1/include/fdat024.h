#ifndef FDAT024_H
#define FDAT024_H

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
    u8 _pad0[0x18];
    s16 unk18;
    u8 _pad1A[0x1E];
} Sub801C53A0;

typedef struct Obj801C53A0 {
    Sub801C73EC * __ptr32 unk0;
    u8 _pad4[0xC];
    Sub801C6C1C unk10;
    u8 _pad18[0x14];
    Sub801C6060 * __ptr32 unk2C;
    s32 unk30;
    u8 _pad34[0x2];
    s16 unk36;
    Sub801C6A5C * __ptr32 unk38;
    u8 _pad3C[0x2];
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

typedef struct Sub801C6360 {
    void (* __ptr32 unk0)();
    u8 _pad4[0x4];
    s32 unk8;
} Sub801C6360;

typedef struct Obj801C6360 {
    u8 _pad0[0x14];
    Sub801C6360 * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23[0x5];
    u8 unk28;
} Obj801C6360;

typedef struct Obj801C63CC {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x12];
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    u16 unk1E;
    u16 unk20;
    u16 unk22;
    u16 unk24;
    s16 unk26;
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 _pad2B[0x8D];
    u8 unkB8;
    u8 unkB9;
    u8 unkBA;
    u8 _padBB[0x3];
    s16 unkBE;
} Obj801C63CC;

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

typedef struct Obj801C572C {
    u8 _pad0[0x2C];
    s16 unk2C;
    u8 _pad2E[0x8];
    s16 unk36;
    u8 _pad38[0x18];
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C53A0 unk64;
} Obj801C572C;

typedef struct Elem801C6E14 {
    u8 _pad0[0x40];
} Elem801C6E14;

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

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

typedef struct Elem801C5F64 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    s16 unk6;
    u8 _pad8[0x2C];
} Elem801C5F64;

typedef struct Task801C6CCC {
    u8 _pad0[0x12];
    s16 unk12;
    void (* __ptr32 unk14)();
} Task801C6CCC;
/* fork: addition (the next 19 lines) */
/* fdat010's types for the event object's message handler (func_801C61B0, upstream's func_801C5C6C there) */
typedef struct Sub801C5C6C {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u8 unk6;
} Sub801C5C6C;
typedef struct Elem801C5C6C {
    u8 _pad0[0xC];
    s32 unkC;
} Elem801C5C6C;
typedef struct Obj801C5B1C {
    u8 _pad0[0x2C];
    void * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C5C6C * __ptr32 unk38;
} Obj801C5B1C;

/* @externs */
s16 func_80073904(void);
void func_801C4D04(MsnActor *arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C5150(MsnActor *arg0, s32 arg1, ...); /* fork: when matched: returns a value (was void), parameter types corrected */
void func_801C4FDC(Obj801C53A0 *arg0);
void func_801C534C();
Sub801C6060 *func_80072120(s32 arg0);
s32 func_801C5E08(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
s32 func_801C61B0(Obj801C5B1C *arg0, s32 arg1, Elem801C5C6C * __ptr32 *arg2, ...); /* fork: typed when matched */
Sub801C6360 *func_80073674(s32 arg0);
void func_801C6284(Obj801C5F00 *arg0);
void func_801C62E8(Obj801C5F00 *arg0);
s32 func_80014D78(s32 arg0);
void func_801C6498(MsnHazard *arg0); /* fork: typed when matched */
void func_801C67A0();
void func_801C68BC();
void func_8004CE44(s32 arg0, Sub801C6C1C *arg1, s32 arg2, s32 arg3);
extern u16 D_801D0B52;
void func_8004CFC8(s32 arg0, s32 arg1);
void func_801C6CCC(s32 arg0);
extern s32 D_801C70F0;
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, s32 arg1, s32 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
extern Elem801C5F00 D_801D0B68[];
void func_8004E98C(Sub801C53A0 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_801C5688(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C5524();
void func_801C56D8();
void func_8008A80C();
extern s32 D_801A5DC4;
extern Elem801C6E14 D_801D3368[];
void func_801C6C1C(Obj801C53A0 *arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
extern s16 D_801A26CE;
extern Elem801C5314 D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
extern Elem801C5F64 D_80198B08[];
s32 func_800754D0(Obj801C53A0 *arg0, u8 *arg1);
void func_80078E1C(Obj801C53A0 *arg0);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(); /* fork: K&R: called with 7 and with 8 arguments */
#endif
s32 func_801C4EF4(MsnActor *arg0); /* fork: when matched: pointer type changed */
extern u8 D_801C7024[];
extern u8 D_801C7048[];
extern u8 D_801C70D4[];
extern u8 D_801C70DC[];
extern u8 D_801C70E4[];
extern u8 D_801C70E8[];
void func_801C6C5C(MsnMote *arg0); /* fork: typed when matched */
Task801C6CCC *func_80086F20(s32 arg0, Sub801C6C1C *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, u8 *arg6, u8 *arg7, u8 *arg8);

/* @externs: GTE render paths (fork) */
#ifdef AC_NATIVE
void func_80076014();
#define D_80076014 func_80076014
#else
extern u8 D_80076014[];
#endif
#ifdef AC_NATIVE
void func_800760DC();
#define D_800760DC func_800760DC
#else
extern u8 D_800760DC[];
#endif
#ifdef AC_NATIVE
void func_800763F4();
#define D_800763F4 func_800763F4
#else
extern u8 D_800763F4[];
#endif
extern u8 D_801C7020[];
void func_80076548();
void func_80076578();
void func_80076658();
void func_800767D8();
void func_80078598();
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
void func_80075418(MsnBot *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
extern MsnVec D_80039C78;
s32 func_80073C2C();
s32 func_801C5448(MsnActor *arg0);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
void func_8004CC30(s32 arg0, uptr arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801C70AC[];
extern u16 D_801C70B0;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C70B4;
extern MsnFx D_801C70B8;
void func_8006D39C(MsnObj *arg0);
s32 func_8006D45C();
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);

#endif /* FDAT024_H */
extern MsnFire D_801C708C_f;
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800148E4(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801C7068[];
void func_80075A18(MsnActor *arg0, s32 arg1, MsnVec *arg2);
void func_80075A54(MsnActor *arg0, s32 arg1, MsnVec *arg2);
#ifndef AC_NATIVE
s32 rand(void);
#endif
void func_800835E8(MsnActor *arg0, MsnActor *arg1, MsnHitArg *arg2, MsnVec *arg3, MsnVec *arg4);
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
void *func_80086854(s32 arg0, MsnVec *arg1, void *arg2);
s16 func_80014DAC(s32 arg0);
extern u8 D_801C70BC[];
extern u8 D_801C70C4[];
extern u8 D_801C70CC[];
extern u8 D_801C70D0[];
extern MsnVec D_801A26C0_v[]; /* the player's position (gMsnActors[0].unk8) read as an array: its address is kept in a register */
extern u16 D_801A26E0;
extern u16 D_801A26E2;
extern s16 D_801A26C6;
extern MsnInst * __ptr32 D_801A2718;
extern u16 D_8019F528;
extern s32 D_801C70EC;
#ifdef AC_NATIVE
void func_8008C2FC(s32 flags, ...);
#else
void func_8008C2FC(s32 arg0, void (*arg1)());
#endif
