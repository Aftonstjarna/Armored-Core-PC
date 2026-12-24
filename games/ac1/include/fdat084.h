#ifndef FDAT084_H
#define FDAT084_H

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
typedef struct Elem801C4E64 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Elem801C4E64;

typedef struct Sub801C50B0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C50B0;

typedef struct Sub801C4E64 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 _pad3[0x7];
    s16 unkA;
    u8 _padC[0xC];
    s16 unk18;
    u8 _pad1A[0x4E];
} Sub801C4E64;

typedef struct Elem801C6B68 {
    u8 _pad0[0x3A];
    u8 unk3A;
    u8 unk3B;
} Elem801C6B68;

typedef struct Obj801C4E64 {
    Elem801C4E64 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C50B0 unk8;
    u8 _pad10[0x2];
    u16 unk12;
    u8 _pad14[0x22];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x1];
    u8 unk3F;
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C4E64 *, s32);
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C4E64 unk64;
    Sub801C50B0 unkCC;
    u8 _padD4[0x34];
    Elem801C6B68 * __ptr32 unk108;
    u8 _pad10C[0x3C];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
} Obj801C4E64;

typedef struct Sub801C6B04 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Sub801C6B04;

typedef struct Sub801C6D0C {
    u8 unk0;
    u8 _pad1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} Sub801C6D0C;

typedef struct Obj801C6D0C {
    u8 _pad0[0x2C];
    Sub801C6B04 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C6D0C * __ptr32 unk38;
} Obj801C6D0C;

typedef struct Obj801C6B04 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub801C6B04 * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x4];
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C6B04;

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

typedef struct Sub801C4C94 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub801C4C94;

typedef struct Sub801C4D98 {
    u8 unk0;
    u8 _pad1[0x1];
    u8 unk2;
    u8 _pad3[0x7];
    s16 unkA;
    u8 _padC[0x2];
} Sub801C4D98;

typedef struct Sub801C4E00 {
    u8 _pad0[0x1C];
    u16 unk1C;
    u8 _pad1E[0x2];
    u8 unk20;
} Sub801C4E00;

typedef struct Sub801C588C {
    u8 _pad0[0x8];
    s16 unk8;
} Sub801C588C;

typedef struct Obj801C4C94 {
    Sub801C4E00 * __ptr32 unk0;
    Sub801C588C * __ptr32 unk4;
    Sub801C4C94 unk8;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x18];
    s16 unk2C;
    u8 _pad2E[0x8];
    s16 unk36;
    u8 _pad38[0x4];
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
    s16 unk72;
    u8 _pad74[0x8];
    s16 unk7C;
    u8 _pad7E[0x4E];
    Sub801C4C94 unkCC;
    u8 _padD4[0x88];
    s32 unk15C;
    u8 _pad160[0x4];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C4C94;

typedef struct Sub801C4EE0 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Sub801C4EE0;

typedef struct Elem801C77F0 {
    u16 unk0;
    u8 _pad2[0x6];
    s16 unk8;
    u8 _padA[0x22];
} Elem801C77F0;

typedef struct Obj801C7788 {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])();
} Obj801C7788;

typedef struct Elem801C5F64 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x2C];
} Elem801C5F64;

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

typedef struct Task801C7298 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    u16 unk10;
} Task801C7298;

typedef struct Sub801C7298 {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
} Sub801C7298;

typedef struct Obj801C7298 {
    u8 _pad0[0x2C];
    Task801C7298 * __ptr32 unk2C;
    u8 _pad30[0x8];
    Sub801C7298 * __ptr32 unk38;
} Obj801C7298;

typedef struct Elem801C7298 {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C7298;

/* @externs */
extern u8 D_801C786C[];
void func_8004CE44(s32 arg0, Sub801C50B0 *arg1, s32 arg2, s32 arg3);
void func_8004ECA8(Sub801C4E64 *arg0);
s32 func_80075FC0();
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(Obj801C4E64 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, ...);
#endif
s32 func_801C4D14(MsnActor *arg0); /* fork: when matched: returns a value (was void), pointer type changed */
#ifndef AC_NATIVE
s32 rand(void);
#endif
void func_801C5038(Obj801C4EB8 *arg0);
Sub801C6B04 *func_80072120(s32 arg0);
s32 func_801C7004(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_8006D39C(Obj801C6D0C *arg0);
s32 func_8006D45C();
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);
void func_801C73AC(Obj801C6D0C *arg0);
s32 func_801C7448(Obj801C730C *arg0, s32 arg1, s32 arg2, ...);
Sub801C6B04 *func_80073674(s32 arg0);
void func_801C74E0(Obj801C5F00 *arg0);
void func_801C7544(Obj801C5F00 *arg0);
extern u16 D_8019F528;
extern s32 D_801C79FC;
void func_8004C318(s32 arg0);
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_801A26C0[];
extern u16 D_801A26E0;
extern u16 D_801A26E2;
void func_80012794(s16 *arg0, s32 arg1, s32 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
extern Elem801C5F00 D_801D0B68[];
void func_8004EC4C(Sub801C4D98 *arg0);
extern Sub801C4EE0 * __ptr32 D_801A5DC0;
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C4C94 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
s32 func_8004F024(Sub801C4D98 *arg0, Sub801C4C94 *arg1);
s32 func_8004F080(Sub801C4D98 *arg0, Sub801C4C94 *arg1);
s32 func_800754D0(Obj801C4E64 *arg0, s32 *arg1);
void func_80078E1C(Obj801C4E64 *arg0);
extern s32 D_801C788C;
void func_801C59C4(MsnActor *arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C5D94(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C5BBC();
void func_801C5ECC();
void func_8004E98C(Sub801C4D98 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_801C620C(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched; an actor's message handler */
void func_801C60A8();
void func_801C625C();
extern u8 D_801C7970[];
extern u8 D_801C7994[];
s32 func_800781E8(Obj801C4E64 *arg0);
s32 func_801C656C(Obj801C4E64 *arg0);
void func_801C6468(MsnActor *arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C6780(MsnActor *arg0, s32 arg1, ...); /* fork: typed when matched */
void func_801C665C(Obj801C4E64 *arg0);
void func_801C68B8();
s32 func_80014D78(s32 arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
void func_80014338(Sub801C4C94 *arg0, s32 arg1, Sub801C4C94 *arg2);
void func_800143B8(Sub801C4C94 *arg0, s32 arg1, s32 arg2, Sub801C4C94 *arg3);
void func_80014728(s32 arg0, Sub801C4C94 *arg1);
s16 func_80075EB4(void);
extern Elem801C77F0 D_8019FABA[];
extern Obj801C7788 * __ptr32 D_8019F51C;
void func_801C57D4();
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_80078598(Obj801C4C94 *arg0);
void func_801C525C(MsnActor *arg0, s32 arg1, s32 arg2); /* fork: when matched: pointer type changed */
s32 func_801C5158(MsnActor *arg0); /* fork: when matched: pointer type changed */
void func_80076578(Obj801C4C94 *arg0, s32 arg1, s32 arg2, void (*arg3)());
void func_800765E8(Obj801C4C94 *arg0, s32 arg1, s32 arg2, void (*arg3)());
void func_8007790C(Obj801C4C94 *arg0, s32 arg1, s32 arg2, s32 arg3, Sub801C4C94 *arg4, s32 arg5, u8 *arg6);
s32 func_8004EBF8(Sub801C4D98 *arg0);
void func_801C534C(uptr arg0, s32 arg1);
void func_801C4DFC();
void func_801C4E64();
extern Elem801C5F64 D_80198B08[];
extern s16 D_801A26CE;
extern Elem801C7298 D_801D0B94[];

/* @externs: GTE render paths (fork) */
extern u8 D_801C79B4[];
extern u8 D_801C79C0[];
extern u8 D_801C7914[];
extern u8 D_801C7920[];
s32 func_80073924(s32 arg0);
extern u8 D_801C78B0[];
extern u8 D_801C78D4[];
extern u8 D_801C78F4[];
s32 func_801C5AC8(MsnActor *arg0);
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
void func_80076E20(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
u16 func_80073904(void);
s32 func_801C5584(MsnActor *arg0, s32 arg1, ...);
void func_801C6330();
#ifdef AC_NATIVE
void * func_80071DC4(MsnBox *arg0, s32 arg1);
#else
s32 func_80071DC4(MsnBox *arg0, s32 arg1);
#endif
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
void func_801C588C();
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075750();
s32 func_80075798();
s32 func_8004EAD0(MsnMotion *arg0);
void func_800766E0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
void func_801C4F44();
extern u8 D_801C792C[];
s32 func_800148E4(s32 arg0, s32 arg1, s32 arg2);
extern MsnVec D_80039C78;
s32 func_80073C2C();
s32 func_801C5FCC(MsnActor *arg0);
s32 func_80073714(MsnActor *arg0, s32 arg1);
void func_800131D0(void *arg0, s32 arg1, s32 arg2, void *arg3);
extern u8 D_801C79CC[];
extern u16 D_801C79D0;
extern MsnAreaFlags D_801D0B98[];
void func_8001380C(void *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_80072180(MsnArea *arg0);
extern MsnFx D_801C79D4;
extern MsnFx D_801C79D8;
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);

#endif /* FDAT084_H */
extern MsnFire gMsnTurretShot; /* the turret's shot (c_syms) */
typedef struct Blk801C79DC {
    u8 unk0[0x4];
} Blk801C79DC;
void func_8008A80C(void);
extern s32 D_801C7A00;
extern Blk801C79DC D_801C79DC[8];
extern Blk801C79DC D_8008DCC4[8];
extern s32 D_801E8B6C;
extern s32 D_801AC81C;
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
void func_80062860(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
