#ifndef FDAT014_H
#define FDAT014_H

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

typedef struct Obj801C4C94 {
    Sub801C4E00 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub801C4C94 unk8;
    u8 _pad10[0x26];
    s16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C4C94 *, s32);
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    u8 _pad60[0x4];
    Sub801C4D98 unk64;
    u8 _pad72[0x5A];
    Sub801C4C94 unkCC;
    u8 _padD4[0x74];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
} Obj801C4C94;

typedef struct Sub801C4EE0 {
    u8 _pad0[0x1000];
    u8 unk1000[1];
} Sub801C4EE0;

typedef struct Obj801C504C {
    u8 _pad0[0x8];
    Sub801C4C94 unk8;
    u8 _pad10[0x2];
    u16 unk12;
    u8 _pad14[0x22];
    u16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 _pad3D[0x4];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj801C504C *, s32);
    u8 _pad54[0x10];
    Sub801C4D98 unk64;
    s16 unk72;
    u8 _pad74[0x58];
    s16 unkCC;
} Obj801C504C;

typedef struct Task801C6D58 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 _pad8[0x8];
    s32 unk10;
} Task801C6D58;

typedef struct Obj801C6D58 {
    u8 _pad0[0x2C];
    Task801C6D58 * __ptr32 unk2C;
} Obj801C6D58;

typedef struct Task801C788C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    s32 unk8;
} Task801C788C;

typedef struct Obj801C788C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Task801C788C * __ptr32 unk14;
    u8 _pad18[0xA];
    u8 unk22;
    u8 _pad23;
    u16 unk24;
    u8 _pad26[0x2];
    u8 unk28;
    u8 _pad29;
    u8 unk2A;
    u8 _pad2B;
    u16 unk2C;
} Obj801C788C;

typedef struct Task801C7A24 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    s8 unk8;
} Task801C7A24;

typedef struct Obj801C7A24 {
    u8 _pad0[0x14];
    Task801C7A24 * __ptr32 unk14;
} Obj801C7A24;

typedef struct Obj801C6870 {
    u8 _pad0[0xA];
    u16 unkA;
} Obj801C6870;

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

typedef struct Sub801C75F0 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 unk8;
    u8 unk9;
    u8 _padA[0x2];
    u32 unkC;
} Sub801C75F0;

typedef struct Obj801C75F0 {
    u8 _pad0[0x14];
    Sub801C75F0 * __ptr32 unk14;
    u8 _pad18[0xB];
    u8 unk23;
    u8 _pad24[0x4];
    u16 unk28;
} Obj801C75F0;

typedef struct Elem801C75F0 {
    u8 _pad0[0x34];
} Elem801C75F0;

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

/* @externs */
void func_8004EC4C(Sub801C4D98 *arg0);
s32 func_80075FC0();
extern u8 D_801C8478[];
void func_8004CE44(s32 arg0, Sub801C4C94 *arg1, s32 arg2, s32 arg3);
void func_8004ECA8(Sub801C4D98 *arg0);
#ifdef AC_NATIVE
void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);
#else
void func_80077B78(Obj801C4C94 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5, s32 arg6);
#endif
s32 func_801C4CB0(MsnActor *arg0); /* fork: when matched: returns a value (was void), pointer type changed */
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern Sub801C4EE0 * __ptr32 D_801A5DC0;
void func_8004CC30(s32 arg0, u8 *arg1, Sub801C4C94 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
s32 func_8004F024(Sub801C4D98 *arg0, Sub801C4C94 *arg1);
s32 func_8004F080(Sub801C4D98 *arg0, Sub801C4C94 *arg1);
void func_801C4FD4(Obj801C4EB8 *arg0);
void func_801C5A6C(Obj801C4EB8 *arg0);
#ifdef AC_NATIVE
void func_800764C4();
#define D_800764C4 func_800764C4
#else
extern u8 D_800764C4[];
#endif
void func_80076578(Obj801C504C *arg0, s32 arg1, s32 arg2, void (*arg3)());
void func_8007790C(Obj801C504C *arg0, s32 arg1, s32 arg2, s32 arg3, s16 *arg4, s32 arg5, u8 *arg6);
void func_80078598(Obj801C504C *arg0);
s32 func_801C5B8C(Obj801C504C *arg0);
void func_801C5C68(MsnActor *arg0, s32 arg1, s32 arg2); /* fork: when matched: pointer type changed */
void func_801C5910(Obj801C4C94 *arg0);
void *func_80072120(s32 arg0);
s32 func_801C6B00(MsnObj *arg0, s32 arg1, s32 arg2, ...); /* fork: typed when matched; the timed trigger's handler */
void func_801C6EA8();
void *func_80073674(s32 arg0);
s32 func_801C7844(s32 arg0, s32 arg1); /* fork: when matched: parameter types corrected */
s32 func_801C7704(); /* fork: typed when matched; a panel's hit callback */
void func_801C7900();
s32 func_80014D78(s32 arg0);
void func_801C7A70(MsnEmitter *arg0); /* fork: typed when matched */
void func_801C7FB4();
extern s32 D_801C8540;
extern s32 D_801C8544;
s32 func_801C830C(s32 arg0);
void func_8008A80C();
s32 func_800754D0(Obj801C4C94 *arg0, u8 *arg1);
void func_80078E1C(Obj801C4C94 *arg0);
extern u8 D_801C8498[];
s32 func_801C6880(Obj801C4C94 *arg0, u8 *arg1);
s32 func_801C5828(Obj801C4C94 *arg0);
s32 func_800781E8(Obj801C4C94 *arg0);
extern u8 D_801C84BC[];
extern u8 D_801C84E0[];
extern Elem801C75F0 D_80198B08[];
void func_801C70EC();
void func_801C7100();
void func_801C732C();
s32 func_801C7438(); /* fork: typed when matched; the mine's hit callback */
void func_800759A4(uptr arg0, s32 arg1, Sub801C4C94 *arg2);
void func_800765E8(Obj801C504C *arg0, s32 arg1, s32 arg2, void (*arg3)());
s32 func_8004EBF8(Sub801C4D98 *arg0);
void func_801C4D98(Obj801C4C94 *arg0);
void func_801C4E00(Obj801C4C94 *arg0);
s32 func_801C50F4(MsnActor *arg0); /* fork: when matched: pointer type changed */
void func_801C51F8(MsnActor *arg0, s32 arg1, s32 arg2); /* fork: when matched: pointer type changed */
void func_801C52E8(uptr arg0, s32 arg1);
extern s16 D_801A26CE;
extern Elem801C5314 D_801D0B94[];
s32 func_8008A0B0(u8 arg0, u8 arg1, u16 arg2, u8 arg3, s32 arg4);

/* @externs: GTE render paths (fork) */
extern u8 D_801C8528[];
extern u8 D_801C852C[];
extern u8 D_801C8530[];
extern u8 D_801C8534[];
extern u8 D_801C8538[];
extern u8 D_801C853C[];
void func_80014774(MsnVec *arg0, MsnVec *arg1);
void func_80086598();
void func_800889B4();
void func_80089628(MsnEmitter *arg0, MsnVec *arg1, s32 arg2, s32 arg3);
void func_800898A4();
void func_80089A80(MsnEmitter *arg0, MsnVec *arg1);
void func_80089C30(MsnVec *arg0, MsnVec *arg1, s32 arg2);
extern u8 D_80031A94[];
extern u8 D_80031B34[];
extern u8 D_801C8520[];
extern u8 D_801C851C[];
void func_80073170(void);
s16 func_800132CC(s16 arg0, s16 arg1, s32 arg2);
void func_80014338(MsnVec *arg0, s32 arg1, MsnVec *arg2);
s16 func_8006E6B4(s32 arg0, MsnMine *arg1);
extern u8 D_801C8524[];
extern u32 D_801AC860[];
extern u8 D_801C8518[];
MsnSmoke *func_80086854(s32 arg0, void *arg1, void *arg2);
extern MsnScript D_8019FAB8;
extern u16 D_80040FB0[];
extern MsnBox D_800411C6;
extern MsnBox D_800411D6;
extern u16 D_8019F52A;
extern MsnFx D_801C8510;
extern MsnFx D_801C8514;
void func_8006D39C(MsnObj *arg0);
s32 func_8006D45C();
void func_800869F0(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, MsnFx *arg4);
void func_800873F8(MsnObj *arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80087798(s32 arg0, MsnVec *arg1, MsnFxArg *arg2, s32 arg3, s32 arg4);
extern MsnArea D_801D0B68[];

#endif /* FDAT014_H */
void func_800766E0(MsnActor *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, MsnVec *arg5, void (*arg6)());
s32 func_8004EAD0(MsnMotion *arg0);
void func_801C4EE0();
s32 func_80075798();
s32 func_80075750();
void func_80075418(MsnActor *arg0, MsnShot *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_801C5520(MsnActor *arg0, s32 arg1, ...);
u16 func_80073904(void);
s32 func_801C6008(MsnActor *arg0, s32 arg1, ...);
void func_80076E20(MsnActor *arg0, s32 arg1, s32 arg2, void *arg3);
#ifdef AC_NATIVE
void func_8007618C();
#define D_8007618C func_8007618C
#else
extern u8 D_8007618C[];
#endif
#ifdef AC_NATIVE
s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);
#else
s32 func_800745D0();
#endif
s32 func_80073C2C();
s32 func_80073714(MsnActor *arg0, s32 arg1);
s32 func_80073924(s32 arg0);
extern MsnVec D_80039C78;
void func_80086AD8(s32 arg0, MsnVec *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_80086DDC();
void func_801C64E8();
s32 func_800564AC(void *arg0, s32 arg1, MsnVec *arg2, MsnVec *arg3, s32 arg4, MsnPoint *arg5);
MsnPiece *func_80087070(MsnActor *arg0, MsnVec *arg1, MsnVec *arg2, u8 *arg3, MsnVec *arg4, MsnVec *arg5, s32 arg6, s32 arg7);
extern u8 D_801C8500[];
extern s32 D_801E8B6C;
s16 func_80014DAC(s32 arg0);
