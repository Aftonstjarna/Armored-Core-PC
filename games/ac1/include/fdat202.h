#ifndef FDAT202_H
#define FDAT202_H

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
#endif
/* fork: addition (the next 3 lines) */
#define RG_GAP_VTX 0x500
#define RG_GAP_MAT 0x64
#include "render.h"

/* @types */
typedef struct Sub8004DE88 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub8004DE88;

typedef struct Sub8004EFB8 {
    s16 unk0;
    u8 _pad2[0x6];
} Sub8004EFB8;

typedef struct Elem8004ECA8 {
    u8 _pad0[0x10];
    s16 unk10;
} Elem8004ECA8;

typedef struct Sub8004ECA8 {
    u8 _pad0[0xC];
    u16 unkC[1];
} Sub8004ECA8;

typedef struct Sub8007618C {
    u8 unk0;
    u8 _pad1[0x1];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x6];
    s16 unkA;
    s16 unkC;
    u8 _padE[0xE];
    Sub8004ECA8 * __ptr32 unk1C;
    Sub8004EFB8 unk20;
    Sub8004EFB8 unk28;
    Sub8004EFB8 unk30;
    Sub8004EFB8 unk38;
    Sub8004EFB8 unk40;
    Sub8004EFB8 unk48;
} Sub8007618C;

typedef struct Sub80075350 {
    u8 _pad0[0x14];
    u16 unk14;
} Sub80075350;

typedef struct Sub80076548 {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
} Sub80076548;

typedef struct Obj8007618C {
    Sub80075350 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub8004DE88 unk8;
    Sub8004DE88 unk10;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    u8 _pad1E[0xC];
    u16 unk2A;
    u8 _pad2C[0x2];
    s16 unk2E;
    u8 _pad30[0x6];
    u16 unk36;
    u8 _pad38[0x4];
    s8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
    u8 unk41;
    u8 _pad42[0x6];
    struct Obj8007618C * __ptr32 unk48;
    s32 unk4C;
    void (* __ptr32 unk50)(struct Obj8007618C *, s32);
    void (* __ptr32 unk54)(struct Obj8007618C *, s32, s32);
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    s32 unk60;
    Sub8007618C unk64;
    u8 _padB4[0x18];
    Sub8004DE88 unkCC;
    u8 _padD4[0x8];
    Sub80076548 unkDC;
    Sub80076548 unkEC;
    u8 _padFC[0xC];
    s16 unk108;
    s16 unk10A;
    s16 unk10C;
    s16 unk10E;
    u8 _pad110[0x38];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 _pad14D[0xF];
    s32 unk15C;
    u16 unk160;
    u16 unk162;
} Obj8007618C;

typedef struct Obj80078CFC {
    Sub80075350 * __ptr32 unk0;
    u8 _pad4[0xA];
    s16 unkE;
    u8 _pad10[0x160];
} Obj80078CFC;

typedef struct Sub80078CFC {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])(Obj80078CFC *);
} Sub80078CFC;

typedef struct Obj8007A108 {
    u8 _pad0[0x3];
    u8 unk3;
    u8 _pad4[0x2];
    u8 unk6;
} Obj8007A108;

typedef struct Obj8007A19C {
    u8 _pad0[0x1000];
    u8 unk1000[0x200];
    u8 unk1200[1];
} Obj8007A19C;

typedef struct Obj80083928 {
    u8 _pad0[0x8];
    s32 unk8;
    u8 _padC[0xC];
    s16 unk18[3];
    u8 unk1E;
    u8 unk1F;
    u8 unk20;
    u8 unk21;
} Obj80083928;

typedef struct Obj80085394 {
    u8 _pad0[0x10];
    s8 unk10;
    u8 _pad11[0x1];
    s16 unk12;
    void (* __ptr32 unk14)();
    u16 unk18;
    u16 unk1A;
    s16 unk1C;
    u8 _pad1E[0x9A];
    s16 unkB8;
    u16 unkBA;
    s16 unkBC;
    u8 _padBE[0x2];
} Obj80085394;

typedef struct Obj80085510 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x12];
    u16 unk18;
    u16 unk1A;
    u16 unk1C;
    u8 _pad1E[0x2];
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u8 _pad26[0xA0];
    u16 unkC6;
    u16 unkC8;
    u16 unkCA;
} Obj80085510;

typedef struct Obj80087A24 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x12];
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    u16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    u8 _pad26[0x2];
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 _pad2B[0x8D];
    u8 unkB8;
    u8 unkB9;
    u8 unkBA;
    u8 _padBB[0x3];
    u16 unkBE;
} Obj80087A24;

typedef union Sub800899E8 {
    s16 unk0;
    u8 unk0_u8[3];
} Sub800899E8;

typedef struct Obj800895B0 {
    s16 unk0[3];
    u8 _pad6[0x2];
    s32 unk8;
    u8 _padC[0x2];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x4];
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24[3];
    s16 unk2A;
    u8 _pad2C[0x4];
    s32 unk30;
    u32 unk34;
    s32 unk38;
    u8 _pad3C[0x7C];
    Sub800899E8 unkB8;
    u8 _padBC[0x2];
    u16 unkBE;
} Obj800895B0;

typedef struct Sub8008B320 {
    u8 _pad0[0x10];
    u8 unk10[0x54];
    u8 unk64[1];
} Sub8008B320;

typedef struct Obj8008B320 {
    u8 _pad0[0x4];
    Sub8008B320 * __ptr32 unk4;
} Obj8008B320;

typedef struct Elem80052338 {
    s16 unk0; /* fork: pad split into fields */
    s16 unk2;
    s16 unk4;
    s16 unk6;
    s16 unk8;
    s16 unkA;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    s32 unk10;
} Elem80052338;

typedef struct Elem8005460C {
    u8 _pad0[0x12];
    s16 unk12;
    u8 _pad14[0x68];
} Elem8005460C;

typedef struct Obj800558A8 {
    s16 unk0;
    u8 _pad2[0x1E];
    void * __ptr32 unk20;
    s32 * __ptr32 unk24;
} Obj800558A8;

typedef struct Obj80055E20 {
    u8 _pad0[0x20];
    Elem8005460C * __ptr32 unk20;
} Obj80055E20;

typedef struct Elem80057134 {
    s8 unk0;
    u8 _pad1[0x17];
} Elem80057134;

typedef struct Obj80070A00 {
    u8 _pad0[0x4];
    s32 unk4[8];
    s32 unk24[8];
    s32 unk44[8];
} Obj80070A00;

typedef struct Obj800718B4 {
    s32 unk0;
    u8 _pad4[0x4];
    s32 unk8;
    s32 unkC;
    u8 _pad10[0x4];
    s32 unk14;
} Obj800718B4;

typedef struct Obj80075750 {
    u8 _pad0[0x164];
    u16 unk164;
} Obj80075750;

typedef struct Sub8006F234 {
    s16 unk0[3][3];
    u8 _pad12[0x2];
    s32 unk14[3];
} Sub8006F234;

typedef struct Obj8006F234 {
    u8 _pad0[0x50];
    u16 unk50;
    u16 unk52;
    u16 unk54;
    u8 _pad56[0x2];
    u16 unk58;
    u16 unk5A;
    u16 unk5C;
    u8 _pad5E[0x2];
    s32 unk60;
    u8 _pad64[0x3A];
    s16 unk9E[3];
    s32 unkA4;
    u8 _padA8[0x28];
    s32 unkD0;
    u8 _padD4[0x10];
    Sub8006F234 unkE4;
} Obj8006F234;

typedef struct Obj80072180 {
    Sub8004DE88 unk0;
    Sub8004DE88 unk8;
    Sub8004DE88 unk10;
    Sub8004DE88 unk18;
    Sub8004DE88 unk20;
    u8 _pad28[0x4];
    struct Obj80072180 * __ptr32 unk2C;
} Obj80072180;

typedef struct Obj800851A8 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x12];
    u8 unk18;
    u8 unk19;
    u8 unk1A;
    u8 _pad1B;
    u16 unk1C;
    u16 unk1E;
    u16 unk20;
    u8 _pad22[0x2];
    u16 unk24;
    u16 unk26;
    u16 unk28;
    u8 _pad2A[0x8E];
    u16 unkB8;
    u16 unkBA;
    u16 unkBC;
    u8 _padBE[0x2];
    u8 unkC0;
    u8 unkC1;
    u8 unkC2;
} Obj800851A8;

typedef struct Obj8008AE44 {
    s32 unk0[7];
    s32 unk1C[7];
} Obj8008AE44;

typedef struct {
    u8 flags;
    u8 pad1;
    u16 val;
} Obj80075280;

typedef struct Elem8004C7A8 {
    s16 unk0;
    u8 _pad2[0x2];
    u32 * __ptr32 unk4;
} Elem8004C7A8;

typedef struct Elem8004CF0C {
    u16 unk0;
    s8 unk2;
    u8 _pad3[0x3];
    u8 unk6;
    u8 _pad7[0x3];
} Elem8004CF0C;

typedef struct Sub8004CF0C {
    s16 unk0;
    u8 _pad2[0x8];
} Sub8004CF0C;

typedef struct Elem80051CDC {
    u8 _pad0[0x2];
    s16 unk2;
    u16 unk4;
    u16 unk6;
    s16 unk8;
} Elem80051CDC;

typedef struct Obj80052F90 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
    u8 _pad8[0x4];
    u8 unkC;
    u8 _padD[0x1];
    u8 unkE;
    u8 _padF[0x1];
} Obj80052F90;

typedef struct Sub80052F90 {
    u8 _pad0[0x4];
    s32 unk4;
    u16 unk8;
    u16 unkA;
    u16 unkC;
    u16 unkE;
    u16 unk10;
    u16 unk12;
    u16 unk14;
    u16 unk16;
} Sub80052F90;

typedef struct Obj80053908 {
    u8 _pad0[0x8];
    s32 unk8;
} Obj80053908;

typedef struct Sub80056A54 {
    u8 _pad0[0x14];
} Sub80056A54;

typedef struct Elem80056A54 {
    Sub80056A54 unk0;
    Sub80056A54 unk14;
    Sub80056A54 unk28;
    Sub80056A54 unk3C;
    u8 _pad50[0x18];
} Elem80056A54;

typedef struct Elem80057360 {
    u8 unk0[0x5C];
    u8 unk5C[0x24];
} Elem80057360;

typedef struct Sub80071188 {
    u32 unk0;
    u8 _pad4[0x8];
    u16 unkC[4];
} Sub80071188;

typedef struct Sub80071188_unk4 {
    u8 _pad0[0x12];
    u16 unk12;
} Sub80071188_unk4;

typedef struct Elem80071188 {
    u8 _pad0[0x2];
    u16 unk2;
} Elem80071188;

typedef struct Obj80071188 {
    Sub80071188 * __ptr32 unk0;
    Sub80071188_unk4 * __ptr32 unk4;
    s32 * __ptr32 unk8;
} Obj80071188;

typedef struct Elem80071DC4 {
    s32 unk0;
} Elem80071DC4;

typedef struct Sub80073104 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub80073104;

typedef struct Elem800730DC {
    u8 _pad0[0x2C];
    Sub80073104 * __ptr32 unk2C;
    u8 _pad30[0x8]; /* fork: pad split into fields */
    u16 * __ptr32 unk38;
    u8 _pad3C[0x4];
} Elem800730DC;

typedef struct Elem800736AC {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub80073104 * __ptr32 unk14;
    u8 _pad18[0x4];
    u16 unk1C;
    u8 _pad1E[0x16];
} Elem800736AC;

typedef struct Elem80074728 {
    s32 unk0;
    u8 _pad4[0x4];
    Sub8004DE88 unk8;
    u8 _pad10[0x22];
    u16 unk32;
    u8 _pad34[0x36];
    u16 unk6A;
    u16 unk6C;
    u8 _pad6E[0x102];
} Elem80074728;

typedef struct Sub800781E8 {
    u8 _pad0[0x6];
    s16 unk6;
} Sub800781E8;

typedef struct Elem800781E8 {
    u8 _pad0[0x4];
    Sub800781E8 * __ptr32 unk4;
} Elem800781E8;

typedef struct Sub8007BA2C {
    s16 unk0;
    s16 unk2;
} Sub8007BA2C;

typedef struct Elem8007BA2C {
    s32 unk0;
    u8 _pad4[0x8];
    Sub8007BA2C unkC;
    u8 _pad10[0x20];
} Elem8007BA2C;

typedef struct Elem800835A0 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xD8];
} Elem800835A0;

typedef struct Elem80085580 {
    u8 _pad0[0x6];
    u16 unk6;
    u16 unk8;
    u8 _padA[0x2];
    u8 unkC[4];
    u8 unk10[4];
    u8 _pad14[0x4];
    u16 unk18;
    u8 unk1A[3];
    u8 unk1D;
    u8 unk1E[3];
    u8 _pad21[0x5];
    u8 unk26;
    u8 unk27;
    u8 unk28;
    u8 _pad29[0x3];
    s32 unk2C;
} Elem80085580;

typedef struct Sub80085580 {
    u8 _pad0[0x12];
    s16 unk12;
} Sub80085580;

typedef struct Obj80085580 {
    u8 _pad0[0xE];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x4];
    u8 unk18;
    u8 _pad19[0x7];
    s32 unk20;
    u16 unk24;
    s16 unk26;
    u16 unk28;
    u16 unk2A;
    u8 unk2C;
    u8 unk2D;
    u8 _pad2E[0x96];
    u16 unkC4;
    u16 unkC6;
    u16 unkC8;
    u8 _padCA[0x2];
    u8 unkCC;
    u8 unkCD;
    u8 unkCE;
} Obj80085580;

typedef struct Sub8005715C {
    s32 unk0;
    s32 unk4;
    s32 unk8;
} Sub8005715C;

typedef struct Elem8005715C {
    u32 * __ptr32 unk0;
    u8 _pad4[0x70];
    Sub8005715C unk74;
} Elem8005715C;

typedef struct Obj8005715C {
    s32 unk0;
    Elem8005715C unk4[2];
} Obj8005715C;

typedef struct Obj8006FB14 {
    s16 unk0;
    u8 _pad2[0x2];
    s16 unk4;
    u8 _pad6[0x2];
    s16 unk8;
    u8 _padA[0x2];
    s16 unkC;
} Obj8006FB14;

typedef struct Sub80071610 {
    Sub8004DE88 * __ptr32 unk0;
} Sub80071610;

typedef struct Obj80071610 {
    u8 _pad0[0x5C];
    s32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    s32 unk70;
    u8 _pad74[0x20];
    Sub80071610 * __ptr32 unk94;
    u8 _pad98[0x4];
    u32 unk9C;
    u8 _padA0[0x8];
    u32 unkA8_0 : 3;
    u32 unkA8_3 : 12;
    u32 unkA8_15 : 4;
    u32 unkA8_19 : 12;
    u32 unkA8_31 : 1;
    u32 unkAC_0 : 3;
    u32 unkAC_3 : 12;
    u32 unkAC_15 : 4;
    u32 unkAC_19 : 12;
    u32 unkAC_31 : 1;
    u8 _padB0[0x10];
    Sub8004DE88 * __ptr32 unkC0[4];
} Obj80071610;

typedef struct Obj80073170 {
    Elem800736AC unk0[0x200];
    Elem800736AC * __ptr32 unk6800[0x80];
    u16 unk6A00;
} Obj80073170;

typedef struct Sub80079CDC {
    u8 _pad0[0x11];
    u8 unk11;
} Sub80079CDC;

typedef struct Obj80086854 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x8];
    s8 unk10;
    u8 _pad11[0x1];
    s16 unk12;
    void (* __ptr32 unk14)();
    u8 unk18;
    u8 unk19;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 _pad1D[0x9B];
    s16 unkB8;
    s16 unkBA;
    s16 unkBC;
} Obj80086854;

typedef struct Elem80086854 {
    u16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Elem80086854;

typedef struct Sub80086854 {
    u8 unk0;
    u8 _pad1[0x7];
} Sub80086854;

typedef struct Obj80073598 {
    Sub8004DE88 unk0;
    u8 _pad8[0x16];
    u16 unk1E;
    u16 unk20;
} Obj80073598;

typedef struct Elem8007DF08 {
    u8 _pad0[0x7];
    u8 unk7;
    u8 unk8;
    u8 unk9;
    u8 _padA[0x32];
} Elem8007DF08;

typedef struct Obj8007DF08 {
    u8 unk0;
    u8 _pad1[0x2C1];
    Elem8007DF08 unk2C2[1];
} Obj8007DF08;

/* @externs */
s32 func_80075FC0(Obj8007618C *arg0); /* fork: when matched: returns a value (was void) */
s32 func_8004F080(Sub8007618C *arg0, Sub8004DE88 *arg1);
void func_80075B3C(Obj8007618C *arg0);
void func_8004EC4C(Sub8007618C *arg0);
extern Sub80078CFC * __ptr32 D_8019F51C;
extern u8 D_8019FB68[];
Obj80078CFC *func_80078A2C(Sub80075350 *arg0);
void func_80078B14(Obj80078CFC *arg0, u8 *arg1);
#ifdef AC_NATIVE
s32 func_80078ADC(s32 key);
#else
s32 func_80078ADC(); /* (fork) K&R: retail reads its key from a0, which the matched callers leave set */
#endif
void func_80078D78(s32 arg0, s32 arg1);
void func_8004EDAC(Sub8007618C *arg0, Sub8004DE88 *arg1);
void func_8004ECA8(Sub8007618C *arg0);
void func_80079CDC(Obj8007618C *arg0);
void func_80079DE4(Obj8007618C *arg0);
extern u16 D_8004125E;
extern u8 D_8004124B;
extern Obj8007A19C * __ptr32 D_801A5DC0;
void func_8004CE44(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3);
s32 func_8004CC30(s32 arg0, u8 *arg1, Sub8004DE88 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6); /* fork: when matched: returns a value (was void) */
s32 func_8004ED5C(Sub8007618C *arg0); /* (fork) from void: retail returns the done flag */
#ifdef AC_NATIVE
void func_8007DF98(struct Actor *a);
void func_80080D00(struct Actor *a);
#else
void func_8007DF98(); /* (fork) from (void): its matched callers leave the actor in a0 */
#endif
extern s8 D_801987D1;
extern s8 D_801987D2;
extern s32 D_801987D4;
extern s16 D_801987DA;
extern s16 D_801987DC;
/* fork: addition (the next 2 lines) */
extern s16 D_801987FC;
extern s16 D_801987FE;
extern s16 D_801987DE;
extern s16 D_801987E0;
extern s32 D_801987E4;
Obj80085394 *func_80087798(s32 arg0, Obj80083928 *arg1, s16 *arg2, s32 arg3, s32 arg4); /* (fork) returns the effect; arg3 is not masked: retail */
#ifndef AC_NATIVE
s32 rand(void);
#endif
s32 func_8006E6B4(s32 arg0, Obj800895B0 *arg1); /* fork: when matched: returns s32 (was s16), parameter types corrected */
Obj80085394 *func_80089484(Obj800895B0 *arg0, s16 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* (fork) int arguments and the dummy returned when the pool is full: retail */
extern u16 D_8019F528;
void func_800529F0(s32 arg0, s32 arg1, s32 arg2);
extern u8 D_80031A94[];
extern s16 D_8019F52C;
extern s8 D_801D0B44;
extern s16 D_801D0B46;
extern s8 D_801AC8A0;
extern s8 D_801AC8A1;
extern s8 D_801AC8A2;
extern s8 D_801AC8A3;
extern s8 D_80090920;
extern s8 D_80090921;
extern s8 D_80090922;
void func_8004DEAC(Sub8007618C *arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3);
s32 func_8004E22C(Sub8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3, Sub8004DE88 *arg4);
extern s16 D_801ED790;
extern s16 D_801ED792;
extern s16 D_801ED794;
extern s16 D_801ED798;
extern s16 D_801ED79A;
extern s16 D_801ED79C;
extern volatile s8 D_8008D920; /* fork: volatile */
void func_800309A8(s32 arg0, s32 arg1, void (*arg2)(void));
s32 func_8004C1BC(void);
extern s32 D_8019F524;
extern s32 D_80041BA0;
extern u8 D_80041BB8;
extern u8 D_80041BBA;
extern u8 D_80041BBB;
extern u8 D_80041BBD;
extern volatile u8 D_80041BC2; /* (fork) volatile: the CD callback func_8004DA1C bumps it */
extern s8 D_80041BC8;
extern s8 D_80041BC9;
extern s8 D_80041BCA;
extern s8 D_80041BCB;
extern s8 D_80041BCC;
extern s8 D_80041BCD;
extern s8 D_80041BCE;
#ifndef AC_NATIVE
void SsSetMVol(s32 arg0, s32 arg1);
#endif
void func_80016DA8(void);
#ifndef AC_NATIVE
void SsEnd(void);
#endif
#ifndef AC_NATIVE
void SsSetSerialVol(s32 arg0, s16 arg1, s16 arg2);
#endif
extern u8 D_80041BC0;
void func_8004D948(s16 arg0);
void func_8004D974(void);
s32 func_8004EF74(Sub8004EFB8 *arg0, s32 arg1, s32 arg2); /* fork: when matched: returns s32 (was s16), parameter types corrected */
extern Elem80052338 * __ptr32 D_801ED844;
extern s16 D_801ED848;
extern s16 D_801ED84A;
extern s16 D_801ED84C;
extern Elem80052338 D_801ED840[];
void func_800543F0(Elem8005460C *arg0);
void func_80016114(void *arg0);
extern Elem80057134 D_801AC8A4[];
extern s32 D_801AC81C;
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
void func_80062860(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_801EA790[3][0x400];
void func_80015538(void *arg0, s32 arg1, s32 arg2);
void func_8006DA20(void);
s32 func_8001628C(void);
extern s32 D_801A26B8[0x5C0] AC_PS1_ALIGN(4);
extern s32 * __ptr32 D_801A5DB8;
extern s32 D_801A5DC4;
extern s32 D_801A5DC8;
void func_8007398C(s32 arg0);
void func_8007399C(s32 arg0);
s32 func_80055A24(s32 arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3, uptr arg4, s32 arg5, s32 arg6, s32 arg7, s32 *arg8); /* fork: when matched: returns a value (was void) */
s32 func_8004F0D4(Sub8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2);
s32 func_8004EFB8(Sub8007618C *arg0, Sub8004DE88 *arg1);
s32 func_8004F024(Sub8007618C *arg0, Sub8004DE88 *arg1);
void func_800131D0(Sub8004EFB8 *arg0, s32 arg1, s32 arg2);
extern u16 D_80041210;
void func_800658B8(u32 arg0); /* (fork) the mask is shifted unsigned */
void func_80064DC8(u16 arg0, s32 arg1, s32 arg2);
void func_8006611C(u16 arg0, s32 arg1, u16 arg2, s32 arg3);
s32 func_80073598(s32 arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3);
s32 func_80074728(s32 arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3);
void func_8006DB90(u32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006DBE4(u32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006F04C(Sub8006F234 *arg0, s16 *arg1, s32 *arg2);
extern s32 D_801A5DCC;
extern s32 D_801A5DD0;
#ifdef AC_PIE
void func_80076548(Obj8007618C *arg0, s32 arg1, uptr arg2);
#else
void func_80076548(Obj8007618C *arg0, s32 arg1, s32 arg2);
#endif
void func_8004E98C(Sub8007618C *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8004EA98(Sub8007618C *arg0, s32 arg1, s32 arg2, s32 arg3);
#ifdef AC_PIE
void func_8004EA3C(Sub8007618C *arg0, s32 arg1, uptr arg2);
#else
void func_8004EA3C(Sub8007618C *arg0, s32 arg1, s32 arg2);
#endif
void func_80075108(Obj8007618C *arg0, Sub8004DE88 *arg1);
s32 func_800749A0(Obj8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3);
void func_8004DE88(Sub8007618C *arg0, Sub8004DE88 *arg1);
void func_800775B8(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_8007B548();
extern Obj80085394 D_8008EC88;
Obj80085394 *func_80089ECC(s32 arg0);
void func_80085764(Obj80085394 *arg0, s32 arg1, uptr arg2, s32 arg3);
void func_80085394(Obj80085394 *arg0);
void func_8008AD80(s32 arg0, s32 arg1, s32 arg2);
s32 func_80075280(Obj80075280 *p);
s32 func_800752F4(u16 arg0, Obj80075280 *arg1);
extern u16 D_80041228[];
extern u16 D_8004122A;
extern u16 D_8004122C;
extern u16 D_8004122E;
extern u8 D_8004124C;
extern u8 D_8004124D;
void func_80082CAC(u16 arg0, u16 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
extern Elem8004C7A8 D_80041BD0[];
#ifndef AC_NATIVE
s16 SsVabOpenHead(u32 *arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
s16 SsVabTransBodyPartly(u8 *arg0, s32 arg1, s16 arg2);
#endif
#ifndef AC_NATIVE
void SsVabTransCompleted(s32 arg0);
#endif
#ifndef AC_NATIVE
void SsVabClose(s16 arg0);
#endif
extern Sub8004CF0C D_80042086[];
#ifndef AC_NATIVE
void SsUtKeyOffV(s16 arg0);
#endif
void func_8004D178(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern Elem8004CF0C D_80041DE0[];
void func_8004CE88(void);
void func_8004CF0C(Elem8004CF0C *arg0);
extern u16 D_80041BBE;
extern u8 D_80041BC1;
extern s32 D_80041BC4;
void func_8004DB18(s32 arg0); /* (fork) an int track: retail shifts it arithmetically, unmasked */
extern Elem80051CDC D_8008DB0C[];
void func_800513EC(s32 arg0, s32 arg1, s32 arg2, Elem80051CDC *arg3);
extern u8 D_80039D10;
extern s32 D_801ED854[];
/* fork: addition (the next 15 lines) */
/* A message box as func_80052B28 draws it. */
typedef struct MsgText {
    u8 unk0[0x8];
    s16 x;
    s16 y;
    u8 unkC;
    u8 unkD[0x2];
    u8 col;
    u8 * __ptr32 str;
} MsgText;
typedef struct Sub8008DB98 {
    s16 x;
    s16 y;
} Sub8008DB98;
extern SprTex D_8008DB98[];
extern Obj80053908 * __ptr32 D_801A5F34[];
s32 func_80015D80(s32 arg0, s32 arg1);
void func_800165E4(s32 arg0, s32 arg1, Obj80053908 *arg2);
void func_800574D8(Obj80053908 *arg0);
extern s32 D_801A5F30;
extern Obj800558A8 D_801A6548[];
void func_800558A8(Obj800558A8 *arg0);
extern Elem80056A54 D_801AC964[];
void func_800135E8(Sub80056A54 *arg0, Sub80056A54 *arg1, s32 arg2);
extern Elem80057360 D_801A5E20[];
extern s8 D_801A5E39;
extern s8 D_801A5E3A;
extern s8 D_801A5E3B;
extern s8 D_801A5EB9;
extern s8 D_801A5EBA;
extern s8 D_801A5EBB;
extern s32 D_801A5E18;
extern s32 D_801AD668;
extern s32 D_801AC810;
extern s32 D_801AC80C;
extern u8 D_80090A28[];
extern u8 D_8008DCA0[];
#ifndef AC_NATIVE
void SetGeomOffset(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SetGeomScreen(s32 arg0);
#endif
#ifndef AC_NATIVE
void SetDefDrawEnv(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
#ifndef AC_NATIVE
void SetDefDispEnv(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
#ifndef AC_NATIVE
void SetFarColor(s32 arg0, s32 arg1, s32 arg2);
#endif
void func_800572A8(void);
void func_8005583C(void);
void func_80057134(void);
void func_800154D8(u8 *arg0, u8 *arg1, s32 arg2);
void func_80057288(void);
extern s32 D_801A5F2C[];
#ifdef AC_NATIVE
void func_8006E718(s32 *mask, struct Area *a);
void func_8006E780(s32 *arg0, struct Area *arg1);
#else
void func_8006E718(); /* fork: (s32 *mask, Area *a): upstream's func_8006E780 passes a1 through */
#endif
s32 func_80071ADC(uptr arg0, s32 arg1);
Elem80071DC4 *func_80071D4C(s32 arg0);
extern Elem800730DC D_801D0B68[];
extern s32 D_801E8B6C;
extern Elem800736AC D_80198B08[];
s32 func_80012E5C(uptr arg0, uptr arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3, s32 arg4, s32 arg5);
Elem800781E8 *func_8007816C(Obj8007618C *arg0, Obj8007618C *arg1, Sub8004DE88 *arg2);
extern Obj80078CFC D_801A2828[];
extern s32 D_80040FA8;
extern u16 D_80041234;
extern u16 D_80041236;
extern u8 D_80041201;
extern s32 D_80040FC4;
extern u16 D_80040FC8;
extern s16 D_80040FCA;
extern s16 D_80040FCC;
extern s16 D_80040FCE;
extern s32 D_80041020;
extern Elem8007BA2C D_80041024[8] AC_PS1_ALIGN(4);
extern u16 D_800411C0;
void func_8007EF94();
s32 func_8008080C(Actor *a, s32 msg, ...); /* fork: typed when matched */
void func_8007DB98();
#ifndef AC_NATIVE
void func_80080D00(void);
#endif
void func_800813D8();
s32 func_8008238C(Actor *a, s32 msg, ...); /* fork: typed when matched */
void func_800826FC();
extern u16 D_8008EF4A;
extern u16 D_800906CC[];
extern u8 D_8019F518;
extern Elem800835A0 D_801AEB3C[0x100] AC_PS1_ALIGN(4);
extern Elem80085580 D_80090364[];
#ifndef AC_NATIVE
void LoadAverageCol(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, u8 *arg4);
#endif
void func_80056B54(s32 arg0, Obj80085580 *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6);
s32 func_80083738(Obj80085580 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, u8 *arg5, u8 *arg6, s32 arg7);
Sub80085580 *func_8008589C(s32 arg0, Obj80085580 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
s32 func_8006D534(uptr arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3);
void func_800873F8(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_800835E8(s32 arg0, s32 arg1, s16 *arg2, s16 *arg3, Sub8004DE88 *arg4);
void func_80081088(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4);
extern u8 D_8008DBC8[];
#ifndef AC_NATIVE
s32 rcos(s32 arg0);
#endif
extern Elem8005715C * __ptr32 D_801A5F1C[];
extern Sub8005715C * __ptr32 D_801A5F24[];
extern u32 * __ptr32 D_801A5F28;
extern s32 D_801AC814[];
extern s32 D_801AC818[];
#ifndef AC_NATIVE
void ClearOTagR(u32 *arg0, s32 arg1);
#endif
void func_8004DCF8(void);
s32 func_800733D8(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
Elem80074728 *func_80074620(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
extern s32 D_801E8B70;
extern u32 D_801EAF90[3][0x400];
s32 func_8006EFFC(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800714C4(Sub8004DE88 *arg0, Obj80071610 *arg1);
extern u16 D_8019F508;
s32 func_80012794(uptr arg0, s32 arg1, s32 arg2, uptr arg3, Sub8004DE88 *arg4, s32 arg5, s32 arg6);
#ifdef AC_NATIVE
void *func_80015440(u8 *arg0, s32 n, s32 size, s32 (*cmp)(void *, void *, void *), void *arg4);
#endif
extern Sub80079CDC * __ptr32 D_80040FEC;
extern u16 D_800411B6;
void func_8007732C(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_8007B160();
Obj80085394 *func_80086C9C(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 arg10, u8 *arg11); /* (fork) returns the effect: retail */
extern Elem80086854 D_80090128[];
extern Sub80086854 D_80090164[];
void func_8008523C();
extern volatile s32 D_8008D91C; /* fork: volatile */
s32 func_80016278(s32 arg0);
extern s32 D_8008DA1C[];
void func_800610A4(Sub8007BA2C *arg0, s32 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_8005360C(Obj80053908 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80053688(s32 arg0, s32 arg1);
void func_8006FF34(s32 arg0, s32 arg1, s32 arg2, s32 *arg3);
extern Obj80073598 * __ptr32 D_8019F308[];
extern u16 D_800411B4;
void func_80079798(Obj8007618C *arg0, s32 arg1, s32 arg2);
extern Obj8007DF08 D_80040FB8;
extern u16 D_800411B8; /* fork: was s16 */
extern u16 D_800411BA; /* fork: was s16 */
extern s16 D_800411BC;

typedef struct ScrMark {
    u8 unk0[0x170];
    ScrVtx v[3];
} ScrMark;
extern SVECTOR D_80090824[];
extern SVECTOR D_8009083C[];
extern s32 D_80090844[];
extern s16 D_800411EE;
extern s16 D_801A26CE;
void func_80078F00();
void func_8007909C();
/* A song's track as the sequencer reads it, 0x18 bytes. */
typedef struct SeqTrack {
    u8 * __ptr32 pos;           /* 0x00: its stream */
    s32 unk4;
    s32 unk8;
    u16 type;          /* 0x0C: picks the work area's size */
    u16 unkE;
    u16 unk10;
    u16 unk12;
    void * __ptr32 buf;         /* 0x14: its work area */
} SeqTrack;
/* What a sequence track works on (SeqTrack.buf): the pad of each key is where its data is in the stream. */
typedef struct SeqWork {
    SVECTOR pos;
    SVECTOR from;
    SVECTOR rot;
    SVECTOR rfrom;
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u16 unk26;
} SeqWork;
#ifndef AC_NATIVE
void LoadAverageShort12(SVECTOR *v0, SVECTOR *v1, s32 p0, s32 p1, SVECTOR *v2);
#endif
extern MapObj gMapObj[];
/* The sequencer's state (D_801D0B50). */
typedef struct SeqPlayer {
    u8 id;             /* 0x00 */
    u8 ntracks;        /* 0x01 */
    u16 tempo;         /* 0x02 */
    u8 unk4[0x4];
    SeqTrack * __ptr32 tracks;  /* 0x08 */
    SeqTrack * __ptr32 next;    /* 0x0C */
    SeqTrack * __ptr32 first;   /* 0x10 */
    u8 * __ptr32 data;          /* 0x14 */
} SeqPlayer;
/* The message ring's bounds and current entry (D_801ED840: the ring ends where this starts). */
typedef struct MsgQ {
    Elem80052338 * __ptr32 tail;
    Elem80052338 * __ptr32 cur;
} MsgQ;
/* The pause viewer's offsets and angles (D_801ED790). */
typedef struct ViewAdj {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
    s16 a;
    s16 b;
} ViewAdj;
/* A LINE_F3 with its corners as halfwords. */
typedef struct LineF3 {
    u32 tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    u32 pad;
} LineF3;
/* The pause viewer's scratchpad (func_8008D3B0). */
typedef struct ScrView {
    MATRIX m0;
    MATRIX m1;
    MATRIX m2;
    MATRIX m3;
    MATRIX m4;
    MATRIX a;
    MATRIX b;
    MATRIX c;
    MATRIX d;
    SVECTOR v;
    u8 unk128[0x18];
    u32 * __ptr32 ot;
    u32 * __ptr32 next;
} ScrView;
typedef struct Obj80085500 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0x8];
    u8 unk10;
    u8 _pad11[0x1];
    s16 unk12;
    void (* __ptr32 unk14)();
    u8 unk18;
    u8 unk19;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 _pad1D[0x9B];
    s16 unkB8;
    s16 unkBA;
    s16 unkBC;
} Obj80085500;
typedef struct Elem8008223C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xA];
    s16 unk12;
    u8 _pad14[0xCC];
} Elem8008223C;
typedef struct Sub8005218C {
    s16 unk0;
    s16 unk2;
} Sub8005218C;
/* @externs: GTE render paths (fork) */
extern s32 D_8008DA44[];
extern s32 D_8008DA4C[];
extern s32 D_80198804;
extern u8 * __ptr32 gHeapTop;
extern s32 D_8004860C;
extern u32 D_80048608;
extern s32 D_80039CA4;
extern void * __ptr32 volatile gCdSyncCb;
extern u8 D_801BCB40[];
extern u8 D_801A26F8;
extern s32 D_80048610;
extern u8 D_800B17C8[];
extern u8 D_801C4B40[];
extern u8 D_8004121C;
extern void * __ptr32 D_801D0B64;
extern s16 D_801987EC;
extern s16 D_801987EE;
extern s16 D_801987F0;
extern s16 D_801987F4;
extern s16 D_801987F6;
extern s16 D_801987F8;
extern BurstSpec D_8008EC30;
extern SVECTOR D_8008EC54;
extern CVECTOR D_8008EC5C;
extern CVECTOR D_8008EC60;
extern SVECTOR D_8019F52E;
extern u16 D_80040FC0;
extern u8 D_8008E684[][0x14];
extern u32 D_801A5DD8[];
extern char D_8008D929[];
extern CannonRow D_8008E658[];
extern CVECTOR D_8008EC24;
extern s32 D_8008EC28;
extern s32 D_8008EC2C;
extern ModelInfo * __ptr32 D_801A6134[];
extern GunKind D_8008E530[];
extern s32 D_8004A394;
extern u8 * __ptr32 D_8019F520[];
void func_80016678();
void func_80078258();
void func_8007A654();
void func_8007ACC0(Actor *a);
extern SVECTOR D_8008EC68, D_8008EC70, D_8008EC78, D_8008EC80;
extern WeaponRow D_8008E610[];
void func_8007C02C();
Marker *func_8007CD74();
extern MATRIX D_8009089C;
extern MATRIX D_8009087C;
void func_8008CC88();
extern u8 * __ptr32 D_801D0BA0[];
extern s16 D_801A26C2;
extern s32 D_800411A4;
void func_8008C2FC(s32 flags, ...);
void func_8008A048();
void func_8008A080();
extern ViewAdj gViewAdj;
void func_8008D3B0();
void func_80057C44();
extern MsgQ gMsgQ;
extern ActorDef D_8019F538[];
extern Player80039D18 gPlayer;
void func_8005156C();
void func_80050468();
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
extern u16 D_800411C4;
extern u16 D_80041246;
extern u16 D_80041242;
extern SeqPlayer gSeq;
extern s32 D_801D0B60;
#ifdef AC_NATIVE
void func_8001462C(MATRIX *m, SVECTOR *s);
#else
void func_8001462C();
#endif
void func_8005D76C();
extern s16 D_801A26C0;
extern s16 D_801A26C4;
void func_8007863C();
void func_8008D69C();
void func_80079370();
void func_80078970();
void func_80079524();
extern s32 D_80040FAC;
extern s16 D_80040FD8;
extern s16 D_80040FDA;
extern s16 D_80040FDC;
extern s16 D_80040FE0;
extern s16 D_80040FE2;
extern s16 D_80040FE4;
extern u8 D_8004124A;
extern u8 D_80041250;
extern u8 D_80041251;
extern u8 D_80041252;
extern u8 D_80041253;
void func_80078250(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7);
extern u32 D_80090850;
extern u8 D_80090874[];
extern u8 D_80090878[];
extern Vec2s D_8009086C;
extern SprTex D_80090854;
extern Vec2s D_80090870;
extern SprTex D_80090860;
extern u8 D_80041218;
void func_80015508();
s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);
extern u8 D_8019F564[];
void func_800501DC();
extern s32 D_8008D934;
extern s32 D_8009079C;
extern u8 D_80039C5D;
void func_8004CFC8(s32 arg0, s32 arg1);
extern s16 D_80040FCE;
extern SprTex D_8008EFFC;
extern s32 D_8008DA20;
extern u32 D_800411F4;
extern u16 D_800411C2;
s32 func_8008ACE4(u8 *s, s32 n);
extern SprTex D_800907A0[];
s32 func_80014D78(s32 arg0);
s32 func_80016A84(s32 arg0);
extern s32 D_80040FA4;
extern u16 D_8019F52A;
void func_8008A8F8(void);
void func_8008AA90(void);
void func_80086DDC();
void func_8004D4C8(void);
s32 func_800162A0(s32 arg0);
#ifndef AC_NATIVE
void PutDispEnv(void *arg0);
#endif
#ifndef AC_NATIVE
void PutDrawEnv(void *arg0);
#endif
#ifndef AC_NATIVE
void DrawOTag(void *arg0);
#endif
#ifndef AC_NATIVE
s32 GetRCnt(s32 arg0);
#endif
extern s32 D_801D0B5C;
extern s32 D_801ED850;
void func_8005277C();
extern u8 D_801987D0;
extern s16 D_801987D8;
extern s32 D_801987E8;
extern RelPair D_80091228[0x400] AC_PS1_ALIGN(4);
extern void * __ptr32 D_801E8B68;
extern SVECTOR D_80039C78;
extern Target D_801E8B74[];
extern EffGrow D_800906C4[];
extern u16 D_801D0B40;
extern s16 D_801D0B42;
extern u8 D_801D0B50;
extern u32 D_801D0B58;
extern s32 D_80048614;
extern Elem80056AD0 D_801AD82C[0x100] AC_PS1_ALIGN(4);
extern Elem8007334C D_80198808[0x20] AC_PS1_ALIGN(4);
void func_8002A480(void *dst, void *src, s32 n);
Target *func_80075030(Actor *a, s32 range);
extern SndReq D_80042A86[4] AC_PS1_ALIGN(2);
extern u8 D_8004A28C[];
void func_8008938C();
extern s32 D_8008E528; /* a spark spec for func_80086854 */
typedef struct BeatPair {
    s16 beat;
    s16 from;
} BeatPair;
extern SprTex D_8008ED68[];
extern u32 D_8008D980;
extern u32 D_8008D994;
extern u32 D_8008D9A4;
extern u32 D_8008D9B4;
extern u32 D_8008D9C4;
extern u32 D_8008D9D4;
extern u32 D_8008D9D8;
extern u32 D_8008DA10;
extern u32 D_8008D984;
extern u32 D_8008DA00;
extern SVECTOR D_8008DA14;
extern SprTex D_8008D974;
extern SprTex D_8008D988;
extern SprTex D_8008D998;
extern SprTex D_8008D9A8;
extern SprTex D_8008D9B8;
extern SprTex D_8008D9C8;
extern SprTex D_8008D968;
extern SprTex D_8008DA04;
extern SprTex D_8008D938[];
extern s32 D_8008D9DC[];
extern s32 D_8008D9EC[];
extern u8 D_8008D9E0[];
extern u8 D_8008D9E4[];
extern u8 D_8008D9E8[];
extern s32 D_8008D9F0[];
extern s32 D_8008D9F4[];
extern s32 D_8008D9F8[];
extern s32 D_8008D9FC[];
extern s16 D_800908D0;
extern s32 D_80039C70[];
extern u8 D_8008E4D8[];
void func_80060B54(void *pos, SprTex *tex, s32 flip, s32 *rgb, s32 depth, s32 arg5);
Target *func_8006DA98(s32 mask);
extern CVECTOR D_80090798;
extern CVECTOR D_8008FB48[];
extern Tmpl80056958 D_800B1248[32] AC_PS1_ALIGN(4);
extern void * __ptr32 D_8008D924;
extern u16 D_80031764[][18];
#ifndef AC_NATIVE
void *CdSyncCallback(void *func);
#endif
extern u32 * __ptr32 D_800908D8; /* func_8006FB6C's state: the next mask word */
extern u32 D_800908DC;  /* the word being scanned */
extern s32 D_800908E0;  /* the bit number */
extern s32 D_800908E4;  /* words left */
extern s32 D_800908E8;  /* bits left in the word */
s32 func_8004E06C(SVECTOR *v, SVECTOR *out, s32 w, s32 h, s32 arg4);
extern SndPrio D_8004208E[];
extern ShotKind D_80090354[];
void func_800853D4(); /* the debris tick (func_80086C9C) */
void func_80084EE0(); /* the second projectile's tick (func_80086598) */
void func_80084314(); /* the third projectile's tick (func_800862E8) */
extern HomingKind D_8009019C[];
#ifndef AC_NATIVE
void StoreImage(VramRect *rect, u32 *p); /* libgpu */
#endif
#ifndef AC_NATIVE
void LoadImage(VramRect *rect, u32 *p); /* libgpu */
#endif
u32 *func_80016190(s32 size); /* the executable's allocator */
#ifndef AC_NATIVE
s32 CdControl(s32 arg0, u8 *arg1, s32 arg2); /* libcd */
#endif
#ifndef AC_NATIVE
void VectorNormalSS(SVECTOR *v0, SVECTOR *v1); /* libgte */
#endif
void *func_800705D8(s32 *seg, Sub8004DE88 *out, s32 mask); /* what lies on a segment */
void func_80083D38(); /* the velocity projectile's tick (func_800860EC) */
void func_80083A10(); /* the kind-1 velocity projectile's tick (func_80085E98) */
void func_80088C80(); /* the missile's tick (func_8008915C) */
extern u8 * __ptr32 D_8008E4A0[][4]; /* the lamps' colours, a row per area colour (func_80062974) */
void func_80014338(SVECTOR *in, s32 n, SVECTOR *out); /* the executable's */
extern MissileKind D_8008FEE8[];
extern BoltKind D_8008FB58[];
void func_80080DA0();
extern VolleyKind D_8008FC48[];
extern s16 D_8008FEC8[][2]; /* the volley effects' sizes */
void func_80088664();
extern s32 D_80090794; /* the second projectile's trail spark spec */
extern PieceKind D_8008FC18[];
/* func_8006D628's walk (set up by func_8006D8F8): the actors, then a list of positions, then the
   areas, each taken when func_800126D8 scores it from D_80090914 at least D_8009090C. */
extern Actor * __ptr32 D_800908EC;
extern SVECTOR * __ptr32 * __ptr32 D_800908F0;
extern Area * __ptr32 D_800908F4;
extern s32 D_800908F8;
extern s32 D_800908FC;
extern s32 D_80090900;
extern s32 D_80090904; /* the distance the walk was set up with (func_8006D8F8) */
extern s32 D_80090908;
extern s32 D_8009090C;
extern s32 D_80090910;
extern SVECTOR D_80090914;
extern Actor * __ptr32 D_8009091C;      /* the actor the walk leaves out */
s32 func_80074CA0(); /* the actor's step against the ground and targets (func_800775B8) */
extern u16 D_8008E520[]; /* what a solid map object's handler is offered (func_80074CA0) */
extern u16 D_8008E522; /* its second halfword */
extern u16 D_8008E518[]; /* the same for func_800749A0 */
extern u16 D_8008E51A;
void func_80087BC8();
void func_800880BC();
#ifndef AC_NATIVE
void SsUtSetReverbType(s32 arg0); /* libsnd */
#endif
#ifndef AC_NATIVE
void SsUtSetReverbDepth(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsUtSetReverbFeedback(s32 arg0);
#endif
#ifndef AC_NATIVE
void SsUtSetReverbDelay(s32 arg0);
#endif
#ifndef AC_NATIVE
void SsSetRVol(s32 arg0, s32 arg1);
#endif
void func_800228E4(void);
extern Reverb D_80041EC6[];
#ifndef AC_NATIVE
void DrawSync(s32 arg0);
#endif
s32 func_8006EB10(SVECTOR *base, BoxObj *q);
void func_8001380C(SVECTOR *in, SVECTOR *out, s32 turns); /* in turned about y by turns quarter turns */
s32 func_8004EBF8(MotionCh *m);
s32 func_800742DC(void *target, SVECTOR *out); /* the target's aim point: whether it has one */
s32 func_80085AFC(void *o, SVECTOR *dir, SVECTOR *a, s32 b, s32 c, SVECTOR *out);
s32 func_80084B58(EffHead *o, SVECTOR *move, SVECTOR *step, s32 w, s32 h);
void *func_800866F0(s32 arg0, void *arg1, SVECTOR *arg2, s32 arg3, s32 arg4, CVECTOR *arg5,
                    CVECTOR *arg6, SVECTOR *arg7, SVECTOR *arg8, s32 arg9);
#ifndef AC_NATIVE
s32 CdRead2(s32 mode);
#endif
void func_8006D0C0(DivEntry *e);
void func_8006C580(DivEntry *e);
void func_80067BE0(s32 n);
extern s32 D_801987C8;
void func_80068A44(s32 n);
void func_80064CB8(s32 n);
void func_8005F5DC(LineNode *n);
void func_8005F2CC(SVECTOR *a, SVECTOR *b, SprTex *tex, u32 *rgb);
void func_800560F4(s32 i);
void func_80056304(Obj800563DC *obj, s32 n);
void func_80013AFC(s16 arg0, MATRIX *arg1);
void func_80059198(u16 idx, s32 otOfs, u16 mask, s32 extra);
void func_80057A00(TmdObj *obj, s32 arg1);
extern MATRIX D_800B1228;
#ifndef AC_NATIVE
s32 ratan2(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
extern s16 D_80041B9A;
extern SVECTOR D_80041B90;
s32 func_80061F44(s32 far, SVECTOR *pos, s32 w, s32 h);
extern SprOwner D_801D0B98[];
extern SprFrame * __ptr32 D_8008DC90[];
void func_80064BE8(SVECTOR *v, s32 n);
void func_8005A364(s32 n);
void func_80065CF8(ColorObj *o, u16 mask, s32 extra);
void func_800672CC(void);
void func_80058E04(ColorObj *o, u16 mask, s32 extra);
extern CVECTOR D_800909E8[];
extern CVECTOR D_800909A8[];
extern CVECTOR D_80090968[];
extern u16 D_80031564[];
void func_8006C814(DivQuad *t, s32 depth);
void func_8006B384(DivQuad *t, s32 depth);
void func_8006A13C(DivQuad *t, s32 depth);
extern s32 D_801987CC;
void func_8005BDBC(long *opz, long sxy0, long sxy1, long sxy2);
void func_8005BDE0(SVECTOR *v0, CVECTOR *rgb, long p);
extern RenderGlobal gRenderGlobal;
extern CVECTOR D_80090928[];
Obj800558A8 *func_800559D0(void);
void func_800558F4(void);
extern u8 D_800A1228[];
void *func_8001606C(void *heap, s32 size, void *owner, s32 arg3);
void func_80053950(void *pose, AnimPart *parts);
u16 *func_80053A54(u16 *stream, AnimPart *parts, s32 from, s32 to, s32 mask);
void func_80054660(s16 *anim, s32 time, s32 *frame, s32 *arg3);
void func_800144FC(MATRIX *m, SVECTOR *ang);
void func_80013F5C(SVECTOR *pos, SVECTOR *ang, MATRIX *m, void *work, MATRIX *view);
s32 func_8006E380(s32 area, SVECTOR *pos);
void func_80062B04(void);
void func_8006260C(void);
void func_80053190(void);
void func_8005CE3C(void);
void func_8006131C(void);
void func_80056DD4(void);
void func_800571F0(void);
extern MATRIX D_800315B4;
SndSlot *func_8004D044(s32 id, s32 l, s32 r);
void func_80082D04(void);
s32 func_800125D0(char *buf, s32 n); /* the decimal digits of n: how many */
s32 func_80051150(s32 x, s32 y, s32 depth, s32 font, s32 col, char *str);
void func_80051C94(s32 x, s32 y, s32 col);
void func_800519B0(s32 x, s32 y, s32 col);
void func_8005C904(Area *a, s32 flag, DrawPart **pA, DrawPart **pB, SVECTOR *cam);
extern SVECTOR D_8008E4EC;
extern SprTex D_8008E4F4;
extern SprTex D_8008E500;
extern CVECTOR D_8008E50C;
extern u8 D_8008E510[];
extern s8 D_8008DA3C[]; /* the glyph of each character, -1 none */
extern char D_8004ADC0[]; /* "LOCK" */
void func_8001604C(u8 *buf, s32 size);
extern u8 D_8014C7C8[];
extern u32 D_801887C8[];
extern u32 D_801907C8[];
extern u8 * __ptr32 D_801A5F20;
extern u32 * __ptr32 D_801A5E1C;
extern u32 * __ptr32 D_801A5E9C;
extern u8 * __ptr32 D_801A5E90;
extern u8 * __ptr32 D_801A5E94;
extern u8 * __ptr32 D_801A5F10;
extern u8 * __ptr32 D_801A5F14;
extern u8 D_801A5E36;
extern u8 D_801A5E38;
extern u8 D_801A5EB6;
extern u8 D_801A5EB8;
s32 func_8004FA44(s32 x0, s32 z0, s32 x1, s32 z1, s32 r2, s32 *ox0, s32 *oz0, s32 *ox1, s32 *oz1);
extern u32 D_801D8B68[]; /* the map data after the areas: their lists (func_80071E14) */
extern Elem80073B74 D_8019FAB8[0x100] AC_PS1_ALIGN(4);

#ifdef AC_NATIVE
struct Obj800138F0;
struct Obj80013A88;
void func_80011FD8(u32 *arg0);
void func_80012298(void);
void func_80012670(u8 *arg0, s32 arg1, s32 arg2);
s16 func_800132CC(s16 a, s16 b, s32 step);
s32 func_80013390(s32 arg0, s32 arg1, s32 arg2);
void func_80013BE8(struct Obj800138F0 *arg0, struct Obj80013A88 *arg1);
void func_80013CC0(struct Obj800138F0 *v, struct Obj80013A88 *m);
s32 func_800143B8(struct Obj800138F0 *arg0, s32 arg1, s32 arg2, struct Obj800138F0 *arg3);
void func_8001467C(struct Obj800138F0 *arg0, struct Obj800138F0 *arg1, struct Obj800138F0 *arg2, struct Obj800138F0 *arg3);
void func_80014728(s32 arg0, struct Obj800138F0 *arg1);
s32 func_80014988(s32 arg0, s32 arg1, s32 arg2);
void func_80014B74(struct Obj800138F0 *arg0, struct Obj800138F0 *arg1, struct Obj800138F0 *arg2);
s32 func_80014DAC(s32 arg0);
void func_80016D64(void);
void func_80016E64(void);
void func_8002A4B0(u32 seed);
s32 func_800537FC(Obj80053908 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void *func_8006D5BC(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3);
s32 func_8006F7A0(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_800745D0(Obj8007618C *arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, ...);
extern u8 D_80041214;
extern u8 D_80041215;
#endif

#endif /* FDAT202_H */
