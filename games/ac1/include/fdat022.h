#ifndef FDAT022_H
#define FDAT022_H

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
    u8 _pad3C[0x5];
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
    u8 _pad10C[0x54];
    u16 unk160;
    u8 _pad162[0x2];
    u16 unk164;
    u8 _pad166[0x2];
} Obj801C53A0;

typedef struct Elem801C5FD0 {
    s32 unk0;
    u8 _pad4[0x3C];
} Elem801C5FD0;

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

typedef struct Obj801C73EC {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])();
} Obj801C73EC;

typedef struct Obj801C6720 {
    u8 _pad0[0xA];
    u16 unkA;
} Obj801C6720;

typedef struct Obj801C5C4C {
    u8 _pad0[0x32];
    s16 unk32;
    u8 _pad34[0x2];
    s16 unk36;
    u8 _pad38[0x20];
    void (* __ptr32 unk58)();
    u8 _pad5C[0xA2];
    u8 unkFE;
} Obj801C5C4C;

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

/* @externs */
extern Elem801C5FD0 D_801D0B94[];
void func_80078E1C(Obj801C53A0 *arg0);
extern u8 D_8019FB68[];
Obj801C53A0 *func_80078A2C(void);
void func_80078B14(Obj801C53A0 *arg0, u8 *arg1);
void func_8004E98C(Sub801C53A0 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C60B0(MsnActor *arg0); /* fork: typed when matched */
void func_801C66C4(MsnBot *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4); /* fork: typed when matched */
Sub801C6060 *func_80072120(s32 arg0);
s32 func_801C67C8(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_8006D39C(Obj801C53A0 *arg0);
s32 func_8006D45C(); /* fork: K&R: called with the area by the goal watch (func_801C5428 in FDAT_000) */
void func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, u8 arg4);
void func_801C6A5C(Obj801C53A0 *arg0);
s32 func_801C6AF8(Obj801C730C *arg0, s32 arg1, s32 arg2, ...);
Sub801C6360 *func_80073674(s32 arg0);
void func_801C6B90(Obj801C6720 *arg0);
void func_801C6BE0();
void func_801C6CFC();
extern s32 D_801C761C;
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u16 D_8019F528;
void func_801C705C(void);
extern Obj801C73EC * __ptr32 D_8019F51C;
extern s32 D_801C7624;
void func_801C6758(Obj801C53A0 *arg0);
void func_801C5A0C(MsnActor *arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C5E40(Obj801C53A0 *arg0, s32 arg1, ...); /* fork: when matched: returns a value (was void), parameter types corrected */
void func_801C5C00();
void func_801C5EF8(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4); /* fork: typed when matched */
void func_801C5FD0();
s32 func_80014D78(s32 arg0);
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);

/* @externs: GTE render paths (fork) */
extern MsnVec D_80039C78;
u16 func_80073904(void);
void func_801C4FD0(MsnActor *arg0, s32 arg1);
s32 func_801C547C(MsnActor *arg0, s32 arg1, ...);
void func_801C5688();
void func_8004D610(MsnVec *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C7614;
extern MsnFx D_801C7618;
void func_8004CE44(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);

#endif /* FDAT022_H */
void func_80014338(MsnVec *arg0, s32 arg1, MsnVec *arg2);
#ifdef AC_NATIVE
void * func_80071DC4(MsnBox *arg0, s32 arg1);
#else
s32 func_80071DC4(MsnBox *arg0, s32 arg1);
#endif
void func_8007732C(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, MsnVec *arg4, void (*arg5)());
void func_801C5848();
void func_801C51B8();
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80075798();
s32 func_80075750();
void func_801C4CFC();
void func_80078598();
extern MsnPathStep D_801C7538_p[];
MsnTarget *func_8006D4BC(s32 arg0);
MsnTarget *func_80075030(MsnActor *arg0, s32 arg1);
void func_8004CC30(s32 arg0, u8 *arg1, MsnVec *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_80014728(s32 arg0, MsnVec *arg1);
void func_8004ECA8(MsnMotion *arg0);
s32 func_8004EBF8(MsnMotion *arg0);
s16 func_8006E6B4(s32 arg0, MsnVec *arg1);
s32 func_800754D0(MsnActor *arg0, u8 *arg1);
extern u8 D_801C75F0[];
extern u8 * __ptr32 D_801A5DC0;
extern s32 D_801A5DC8;
extern MsnArea D_801D0B68[];
extern MsnScript D_8019FAB8;
extern u8 D_801C7530[];
extern u8 D_801C7534[];
s32 func_80073714(MsnActor *arg0, s32 arg1);
s32 func_80014DFC(s32 n, u8 *w, s32 stride);
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
s32 func_80073C2C();
s32 func_80075EB4();
void func_80078250();
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
s32 func_800143B8(MsnVec *arg0, s32 arg1, s32 arg2, MsnVec *arg3);
void func_8004C98C();
s32 func_8004F080();
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern u8 D_801C74CC[];
extern MsnFire D_801C74F0;
extern MsnFire D_801C7510;
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78();
#endif
extern u8 D_801C7468[];
extern MsnFire D_801C748C;
extern MsnFire D_801C74AC;
s32 func_80075FC0();
extern s32 D_801A5DC4;
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
extern s32 D_801C7620;
extern MsnObj D_801D5868; /* an area of D_801D0B68, via c_syms */
void func_80078CFC(MsnRec *arg0);
void func_8008A80C(void);
s32 func_80052338(void);
void func_8004C318(s32 arg0);
