#ifndef FDAT204_H
#define FDAT204_H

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
#define RG_GAP_VTX 0x50
#define RG_GAP_MAT 0x8C
#include "render.h"

/* @types */
typedef struct Elem8004EDA8 {
    u8 _pad0[0x10];
    s16 unk10;
} Elem8004EDA8;

typedef struct Sub8004EDA8 {
    u8 _pad0[0xC];
    u16 unkC[1];
} Sub8004EDA8;

typedef struct Sub8004F0B8 {
    s16 unk0;
    u8 _pad2[0x6];
} Sub8004F0B8;

typedef struct Obj8004EDA8 {
    u8 unk0;
    u8 _pad1[0x1];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x6];
    s16 unkA;
    s16 unkC;
    u8 _padE[0xE];
    Sub8004EDA8 * __ptr32 unk1C;
    Sub8004F0B8 unk20;
    Sub8004F0B8 unk28;
    Sub8004F0B8 unk30;
    Sub8004F0B8 unk38;
    Sub8004F0B8 unk40;
    Sub8004F0B8 unk48;
} Obj8004EDA8;

typedef struct Obj8004F0B8 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Obj8004F0B8;

typedef struct Elem80053658 {
    u8 _pad0[0x7C];
} Elem80053658;

typedef struct Elem80056180 {
    u8 unk0;
    u8 _pad1[0x17];
} Elem80056180;

typedef struct Obj8006FBC0 {
    u8 _pad0[0x4];
    s32 unk4[8];
    s32 unk24[8];
    s32 unk44[8];
} Obj8006FBC0;

typedef struct Obj80073138 {
    s32 unk0;
    u8 _pad4[0x4];
    Obj8004F0B8 unk8;
    Obj8004F0B8 unk10;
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
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
    u8 unk41;
    u8 _pad42[0x6];
    struct Obj80073138 * __ptr32 unk48;
    u8 _pad4C[0x4];
    void (* __ptr32 unk50)(struct Obj80073138 *, s32);
    void (* __ptr32 unk54)(struct Obj80073138 *, s32, s32);
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    s32 unk60;
    Obj8004EDA8 unk64;
    u8 _padB4[0x18];
    s16 unkCC;
    s16 unkCE;
    s16 unkD0;
    s16 unkD2;
    u8 _padD4[0x34];
    s16 unk108;
    s16 unk10A;
    s16 unk10C;
    s16 unk10E;
    u8 _pad110[0x38];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
} Obj80073138;

typedef struct Obj80074314 {
    u8 _pad0[0x164];
    u16 unk164;
} Obj80074314;

typedef struct Sub80077EAC {
    u8 _pad0[0x4];
} Sub80077EAC;

typedef struct Obj80077CD8 {
    s32 unk0;
    u8 _pad4[0x50];
    void (* __ptr32 unk54)(struct Obj80077CD8 *, s32);
} Obj80077CD8;

typedef struct Sub80078460 {
    u8 _pad0[0x11];
    u8 unk11;
} Sub80078460;

/* fork: addition (the next 19 lines) */
/* The block a player's target is tracked in (Obj80077EAC.unk398). */
typedef struct TargetBlk {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    Sub80077EAC * __ptr32 unk4;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s32 unk14;
    s32 unk18;
    s16 unk1C[0x8];    /* 0x1C, 0x24: the camera and its target, as last set (func_80081A00) */
    SVECTOR unk2C;
    s32 unk34;         /* 0x34: counts its frames */
} TargetBlk;

typedef struct Obj80077EAC {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
    u8 _pad10[0x3C];
    Sub80078460 * __ptr32 unk4C;
    u8 _pad50[0x1C4];
    u16 unk214;
    u16 unk216;
    u8 _pad218[0x49];
    u8 unk261;
    u8 _pad262[0xE];
    u16 unk270;
    u8 _pad272[0x16];
    u16 unk288;
    u16 unk28A;
    u16 unk28C;
    u16 unk28E;
    u8 _pad290[0x4];
    u16 unk294;
    u16 unk296;
    u8 _pad298[0x13];
    u8 unk2AB;
    u8 unk2AC;
    u8 unk2AD;
    u8 _pad2AE[0x10];
    u16 unk2BE;
    Sub80077EAC unk2C0;
    u8 _pad2C4[0xD0];
    Obj80077CD8 * __ptr32 unk394;
    TargetBlk * __ptr32 unk398; /* fork: pad typed */
} Obj80077EAC;

typedef struct Sub80082384 {
    u8 _pad0[0x6];
} Sub80082384;

typedef struct Obj80082384 {
    u8 _pad0[0x8];
    s32 unk8;
    u8 _padC[0xC];
    Sub80082384 unk18;
    u8 unk1E;
    u8 unk1F;
    u8 unk20;
    u8 unk21;
} Obj80082384;

typedef struct Sub8008800C {
    u16 unk0;
    u16 unk2;
    u16 unk4;
} Sub8008800C;

typedef struct Obj8008800C {
    u16 unk0;
    u16 unk2;
    u16 unk4;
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
    u16 unk22;
    Sub8008800C unk24;
    s16 unk2A;
    u8 _pad2C[0x4];
    s32 unk30;
    u32 unk34;
    s32 unk38;
    u8 _pad3C[0x7C];
    union { u8 b[4]; s16 h; } unkB8;
    u16 unkBC;
    u16 unkBE;
} Obj8008800C;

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

typedef struct Obj8004DE88 {
    u8 unk0;
    u8 _pad1;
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
} Obj8004DE88;

typedef struct Obj800558A8 {
    s16 unk0;
    u8 _pad2[0x2];
    s16 unk4;
    u8 _pad6[0x8];
    s16 unkE;
    s16 unk10;
    u8 _pad12[0xE];
    void * __ptr32 unk20;
    s32 * __ptr32 unk24;
} Obj800558A8;

typedef struct Elem8005460C {
    u8 _pad0[0x12];
    s16 unk12;
    u8 _pad14[0x68];
} Elem8005460C;

typedef struct Obj80055E20 {
    u8 _pad0[0x20];
    Elem8005460C * __ptr32 unk20;
} Obj80055E20;

typedef struct Obj800718B4 {
    s32 unk0;
    u8 _pad4[0x4];
    s32 unk8;
    s32 unkC;
    u8 _pad10[0x4];
    s32 unk14;
} Obj800718B4;

typedef struct Sub8007618C {
    u8 _pad0[0x2];
    u8 unk2;
} Sub8007618C;

typedef struct Obj8007618C {
    u8 _pad0[0x8];
    u8 unk8[0x39];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj8007618C *, s32);
    u8 _pad54[0x10];
    Sub8007618C unk64;
    u8 _pad67[0xE1];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
} Obj8007618C;

typedef struct Obj8007A108 {
    u8 _pad0[0x3];
    u8 unk3;
    u8 _pad4[0x2];
    u8 unk6;
} Obj8007A108;

typedef struct Obj80085394 {
    u8 _pad0[0x10];
    s8 unk10;
    u8 _pad11[0x1];
    s16 unk12;
    void (* __ptr32 unk14)(struct Obj80085394 *);
    u16 unk18;
    u16 unk1A;
    s16 unk1C;
    u16 unk1E;
    s16 unk20;
    u8 _pad22[0x96];
    s16 unkB8;
    u16 unkBA;
    u16 unkBC;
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
    u8 _pad0[0x1E];
    u16 unk1E;
    u8 _pad20[0x8];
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

typedef struct Elem8004C840 {
    s16 unk0;
    u8 _pad2[0x2];
    u32 * __ptr32 unk4;
} Elem8004C840;

typedef struct Obj8006C810 {
    u8 _pad0[0x6];
    s16 unk6;
} Obj8006C810;

typedef struct Obj8006CF18 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 _pad6[0x2];
    u16 unk8;
    u16 unkA;
    u16 unkC;
} Obj8006CF18;

typedef struct Obj8006E3F4 {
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
    s16 unk9E;
    s16 unkA0;
    s16 unkA2;
    s32 unkA4;
    u8 _padA8[0x28];
    s32 unkD0;
    u8 _padD4[0x10];
    s32 unkE4;
} Obj8006E3F4;

typedef struct Obj8007789C {
    u8 _pad0[0xE];
    s16 unkE;
} Obj8007789C;

typedef struct Sub8007789C {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])(Obj8007789C *);
} Sub8007789C;

typedef struct Sub8007618C_fdat202 {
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
} Sub8007618C_fdat202;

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

typedef struct Obj80087A24_fdat202 {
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
} Obj80087A24_fdat202;

typedef struct Obj80077854 {
    u8 _pad0[0xE];
    s16 unkE;
} Obj80077854;

typedef struct Sub800507B8 {
    s16 unk0;
    s16 unk2;
} Sub800507B8;

typedef struct Elem80073290 {
    s32 unk0;
    u8 _pad4[0x4];
    Sub8004DE88 unk8;
    u8 _pad10[0x22];
    u16 unk32;
    u8 _pad34[0x36];
    u16 unk6A;
    u16 unk6C;
    u8 _pad6E[0x102];
} Elem80073290;

typedef struct Sub80076D7C {
    u8 _pad0[0x6];
    s16 unk6;
} Sub80076D7C;

typedef struct Obj80076D7C {
    u8 _pad0[0x4];
    Sub80076D7C * __ptr32 unk4;
} Obj80076D7C;

typedef struct Elem80081FD0 {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xA]; /* fork: pad split into fields */
    s16 unk12;
    u8 _pad14[0xCC];
} Elem80081FD0;

typedef struct Sub80083FDC {
    u8 unk0;
    u8 _pad1[0x7];
} Sub80083FDC;

typedef struct Obj80083FDC {
    u8 _pad0[0xE];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x4];
    Sub80083FDC unk18;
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
} Obj80083FDC;

typedef struct Elem80083FDC {
    u8 _pad0[0x6];
    u16 unk6;
    u16 unk8;
    u8 _padA[0x2];
    s32 unkC;
    s32 unk10;
    u8 _pad14[0x4];
    u16 unk18;
    u8 unk1A[4];
    u8 unk1E[4];
    u8 _pad22[0x4];
    u8 unk26;
    u8 unk27;
    u8 unk28;
    u8 _pad29[0x3];
    s32 unk2C;
} Elem80083FDC;

typedef struct Obj800842F8 {
    u8 _pad0[0x12];
    s16 unk12;
} Obj800842F8;

typedef struct Sub8007229C {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub8007229C;

typedef struct Elem8007229C {
    u8 _pad0[0x2C];
    Sub8007229C * __ptr32 unk2C;
    u8 _pad30[0x10];
} Elem8007229C;

typedef struct Obj80088DA0 {
    u8 _pad0[0x2C];
    Sub8007229C * __ptr32 unk2C;
    u8 _pad30[0x24];
    void (* __ptr32 unk54)();
} Obj80088DA0;

typedef struct Elem80016D64 {
    s16 unk0;
    s8 unk2;
    u8 _pad3[7];
} Elem80016D64;

typedef struct Elem80051FF8 {
    u8 _pad0[0x2];
    s16 unk2;
    u16 unk4;
    u16 unk6;
    s16 unk8;
} Elem80051FF8;

typedef struct Obj80052658 {
    u8 _pad0[0x8];
    s32 unk8;
} Obj80052658;

typedef struct Sub80055AA0 {
    u8 _pad0[0x14];
} Sub80055AA0;

typedef struct Elem80055AA0 {
    u8 _pad0[0x14];
    Sub80055AA0 unk14;
    Sub80055AA0 unk28;
    Sub80055AA0 unk3C;
    u8 _pad50[0x18];
} Elem80055AA0;

typedef struct Elem80056434 {
    u8 _pad0[0x5C];
} Elem80056434;

typedef struct Sub80056434 {
    u8 _pad0[0x14];
} Sub80056434;

typedef struct Obj80056434 {
    Elem80056434 unk0[3];
    Sub80056434 unk114;
    u8 _pad128[0x14];
} Obj80056434;

typedef struct Sub8007286C {
    void (* __ptr32 unk0)();
} Sub8007286C;

typedef struct Elem8007286C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xC];
    Sub8007286C * __ptr32 unk14;
    u8 _pad18[0x4];
    u16 unk1C;
    u8 _pad1E[0x16];
} Elem8007286C;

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

typedef struct Sub800707D0 {
    u16 unk0_0 : 3;
    u16 unk0_3 : 12;
    u16 unk0_15 : 1;
} Sub800707D0;

typedef struct Obj800707D0 {
    u8 _pad0[0x5C];
    s32 unk5C[3];
    s32 unk68[3];
    u8 _pad74[0x20];
    s32 * __ptr32 unk94;
    u8 _pad98[0x4];
    u32 unk9C;
    u8 _padA0[0x8];
    Sub800707D0 unkA8[4];
    u8 _padB0[0x10];
    Sub8004DE88 * __ptr32 unkC0[4];
} Obj800707D0;

typedef struct Obj8006FB14 {
    s16 unk0;
    u8 _pad2[0x2];
    s16 unk4;
    u8 _pad6[0x2];
    s16 unk8;
    u8 _padA[0x2];
    s16 unkC;
} Obj8006FB14;

typedef struct Sub80076548 {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
} Sub80076548;

typedef struct Sub80075350 {
    u8 _pad0[0x14];
    u16 unk14;
} Sub80075350;

typedef struct Obj8007618C_fdat202 {
    Sub80075350 * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub8004DE88 unk8;
    Sub8004DE88 unk10;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    u8 _pad1E[0xC];
    u16 unk2A;
    u8 _pad2C[0xA];
    u16 unk36;
    u8 _pad38[0x4];
    s8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x2];
    u8 unk40;
    u8 unk41;
    u8 _pad42[0x6];
    struct Obj8007618C_fdat202 * __ptr32 unk48;
    s32 unk4C;
    void (* __ptr32 unk50)(struct Obj8007618C_fdat202 *, s32);
    void (* __ptr32 unk54)(struct Obj8007618C_fdat202 *, s32, s32);
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    s32 unk60;
    Sub8007618C_fdat202 unk64;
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
    u8 _pad14A[0x12];
    s32 unk15C;
    u16 unk160;
    u16 unk162;
} Obj8007618C_fdat202;

typedef struct Obj800852B0 {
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
} Obj800852B0;

typedef struct Elem800852B0 {
    u16 unk0;
    u8 _pad2[0x2];
    s16 unk4;
    s16 unk6;
} Elem800852B0;

typedef struct Sub800852B0 {
    u8 unk0;
    u8 _pad1[0x7];
} Sub800852B0;

typedef struct Obj80072330 {
    Elem8007286C unk0[0x200];
    Elem8007286C * __ptr32 unk6800[0x80];
    u16 unk6A00;
} Obj80072330;

/* @externs */
extern volatile s8 D_800893C4; /* fork: volatile */
void func_800309A8(s32 arg0, s32 arg1, void (*arg2)(void));
s32 func_8004BDB8(void);
extern s32 D_801AB684;
extern u16 D_801AB688;
extern u8 D_80041BC0;
void func_8004DA48(s16 arg0);
void func_8004DA74(void);
s32 func_8004F074(Sub8004F0B8 *arg0, s32 arg1, s32 arg2); /* fork: when matched: returns s32 (was s16), parameter types corrected */
void func_8004EEAC(); /* (fork) (): retail takes the motion and the position, which its matched callers leave set */
void func_8004ED4C(Obj8004EDA8 *arg0);
s32 func_8004F0B8(Obj8004EDA8 *arg0, Obj8004F0B8 *arg1);
void func_8004EDA8(Obj8004EDA8 *arg0);
void func_8005343C(Elem80053658 *arg0);
extern Elem80056180 D_801B419C[8];
extern s32 D_801B4114;
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
void func_800613F4(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_801EE0B0[3][0x400];
void func_80015538(void *arg0, s32 arg1, s32 arg2);
void func_8006CCFC(void);
extern u32 D_801AB748[0xB8];
extern u32 * __ptr32 D_801ADA28;
extern s32 D_801ADA34;
extern s32 D_801ADA38;
void func_8007295C(s32 arg0);
void func_8007296C(s32 arg0);
s32 func_80054A70(s32 arg0, s32 arg1, Obj8004F0B8 *arg2, Obj8004F0B8 *arg3, uptr arg4, s32 arg5, s32 arg6, s32 arg7, s32 *arg8); /* fork: when matched: returns a value (was void) */
s32 func_8004F1D4(Obj8004EDA8 *arg0, Obj8004F0B8 *arg1, Obj8004F0B8 *arg2);
s32 func_80074B84(); /* fork: when matched: returns a value (was void), K&R (was a fixed prototype); upstream's callers pass no argument (a0 already holds the actor) */
s32 func_8004F180(Obj8004EDA8 *arg0, Obj8004F0B8 *arg1);
void func_80074700(Obj80073138 *arg0);
s32 func_8007767C(); /* (fork) K&R: retail reads its key from a0, which the matched callers leave set */
void func_80077918(uptr arg0, uptr arg1);
extern Obj80077EAC * __ptr32 D_80039D18;
void func_800815DC(u16 arg0, u16 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, Sub80077EAC *arg7);
void func_80078460(Obj80073138 *arg0);
void func_80078570(Obj80073138 *arg0);
s32 func_8004EE5C(Obj8004EDA8 *arg0); /* (fork) from void: retail returns the done flag */
void func_8007C83C(Actor *a); /* (fork) from (void): its matched callers leave the actor in a0 */
Obj80085394 *func_800861F4(uptr arg0, Obj80082384 *arg1, Sub80082384 *arg2, s32 arg3, s32 arg4); /* (fork) as FDAT_202 func_80087798 */
s32 func_8006D990(s32 arg0, Obj8008800C *arg1); /* fork: when matched: returns s32 (was s16), parameter types corrected */
Obj80085394 *func_80087EE0(Obj8008800C *arg0, Sub8008800C *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* (fork) as FDAT_202 func_80089484 */
/* fork: addition (the next 2 lines) */
void func_8008393C(); /* the second projectile's tick (func_80084FF4) */
s32 func_80084558(void *o, SVECTOR *dir, SVECTOR *a, s32 b, s32 c, SVECTOR *out);
extern s16 D_801AB68C;
extern s8 D_801D4464;
extern s16 D_801D4466;
extern s8 D_801B4198;
extern s8 D_801B4199;
extern s8 D_801B419A;
extern s8 D_801B419B;
extern u16 D_801AB68A;
void func_80089154(void);
void func_800892F0(void);
extern s32 D_80041BA0;
extern u8 D_80041BB8;
extern u8 D_80041BBA;
extern u8 D_80041BBB;
extern u8 D_80041BBD;
extern volatile u8 D_80041BC2; /* (fork) volatile: the CD callback bumps it */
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
void func_80016114(void *arg0);
s32 func_8001628C(void);
#ifndef AC_NATIVE
s32 rand(void);
#endif
extern u8 D_80031A94[];
#ifndef AC_NATIVE
void MulRotMatrix(s32 *arg0);
#endif
#ifndef AC_NATIVE
void SsSetSerialVol(s32 arg0, s16 arg1, s16 arg2);
#endif
extern Elem8004C840 D_80041BD0[];
#ifndef AC_NATIVE
s16 SsVabOpenHead(u32 *arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
s16 SsVabTransBodyPartly(u8 *arg0, s32 arg1, s16 arg2);
#endif
#ifndef AC_NATIVE
void SsVabTransCompleted(s32 arg0);
#endif
void func_80064B94(u32 arg0); /* (fork) the mask is shifted unsigned */
void func_800640A4(u16 arg0, s32 arg1, s32 arg2);
void func_800653F8(u16 arg0, s32 arg1, u16 arg2, s32 arg3);
s32 func_80072758(); /* (fork) K&R: retail takes its arguments from a0-a3, which the matched caller leaves set */
Elem80073290 *func_80073290(Elem80073290 *arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3);
void func_8006CE6C(u32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006CEC0(u32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006E20C(s32 *arg0, s16 *arg1, s32 *arg2);
extern s32 D_801ADA3C;
extern s32 D_801ADA40;
s32 func_8004F124(Obj8004EDA8 *arg0, Obj8004F0B8 *arg1);
void func_8004DFAC(Sub8007618C_fdat202 *arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3);
s32 func_8004E32C(Obj8004EDA8 *arg0, Obj8004F0B8 *arg1, Obj8004F0B8 *arg2, Obj8004F0B8 *arg3, Obj8004F0B8 *arg4);
void func_8004EA8C(Obj8004EDA8 *arg0, s32 arg1, s32 arg2, s32 arg3);
#ifdef AC_PIE
void func_8004EB3C(Obj8004EDA8 *arg0, s32 arg1, uptr arg2);
#else
void func_8004EB3C(Obj8004EDA8 *arg0, s32 arg1, s32 arg2);
#endif
#ifdef AC_PIE
void func_8007510C(Obj8007618C_fdat202 *arg0, s32 arg1, uptr arg2);
#else
void func_8007510C(Obj8007618C_fdat202 *arg0, s32 arg1, s32 arg2);
#endif
void func_8004EB98(Obj8004EDA8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80073C70(Obj80073138 *arg0, Obj8004F0B8 *arg1);
s32 func_80073508(Obj80073138 *arg0, Obj8004F0B8 *arg1, Obj8004F0B8 *arg2, Obj8004F0B8 *arg3);
Obj80085394 *func_800856F8(s32 arg0, Obj8004F0B8 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 arg10, s32 arg11); /* fork: when matched: returns a value (was void) */
void func_80085838(s32 arg0, SVECTOR *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9); /* fork: when matched: pointer type changed */
s32 func_80014D78(s32 arg0);
void func_80076F8C(Obj80073138 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern s32 D_801ADA30;
extern Sub8007789C * __ptr32 D_801AB67C;
extern u8 D_801AB7A0[];
Obj80077854 *func_80077674(void);
void func_800776B4(Obj8007789C *arg0, u8 *arg1);
s32 func_8004CDE8(s32 arg0, s32 arg1, Obj8004F0B8 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6); /* fork: when matched: returns a value (was void) */
void func_8004CECC(s32 arg0, Obj8004F0B8 *arg1, s32 arg2, s32 arg3);
Obj80085394 *func_80088928(s32 arg0);
void func_800841C0(Obj80085394 *arg0, uptr arg1, uptr arg2, s32 arg3);
void func_80083DF0(Obj80085394 *arg0);
extern Obj80085394 D_8008A7A4;
extern u8 D_80039C5D;
void func_8004DC18(s32 arg0);
void func_8004DF88(Obj8004DE88 *arg0, Sub8004DE88 *arg1);
void func_8007617C(Obj80073138 *arg0, s32 arg1, s32 arg2, s32 arg3, s16 *arg4, void (*arg5)());
void func_80079D4C();
void func_800131D0(Sub8004EFB8 *arg0, s32 arg1, s32 arg2);
s32 func_80012E5C(uptr arg0, uptr arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3, s32 arg4, s32 arg5);
Obj80076D7C *func_80076D00(Obj80073138 *arg0, Obj80073138 *arg1, Obj8004F0B8 *arg2);
void func_8007D818(Actor *a, s32 mode); /* (fork) retail keeps mode as an int */
s32 func_8007F0C0(Actor *a, s32 msg, ...); /* (fork) from (): retail saves its variable arguments, and returns 0 */
void func_8007C3F0();
void func_8007F5E4(Actor *a);
void func_8007FCC8(Actor *a, s32 mode); /* (fork) retail keeps mode as an int */
s32 func_80080C90(Actor *a, s32 msg, ...); /* (fork) from (): retail saves its variable arguments, and returns 0 */
void func_80081004();
extern u16 D_8008AA66;
extern u16 D_8008C1E8[];
extern u8 D_801AB678;
extern Elem80081FD0 D_801B645C[];
#ifndef AC_NATIVE
void LoadAverageCol(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, u8 *arg4);
#endif
void func_80055BA0(s32 arg0, Obj80083FDC *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6); /* fork: when matched: parameter types corrected */
s32 func_80082194(Obj80083FDC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub80083FDC *arg4, s32 *arg5, s32 *arg6, s32 arg7);
Obj800842F8 *func_800842F8(s32 arg0, Obj80083FDC *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern Elem80083FDC D_8008BE80[];
s32 func_8006C810(uptr arg0, uptr arg1, uptr arg2, Obj8006C810 *arg3);
void func_80082018(uptr arg0, uptr arg1, s16 *arg2, s16 *arg3, u16 *arg4);
void func_80085E54(uptr arg0, u16 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern Elem8007229C D_801D4488[];
extern s32 D_801EC48C;
void func_8004D278(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern Elem80016D64 D_80041DE0[];
void func_8004CF10(void);
void func_8004CF94(Elem8004CF0C *arg0);
extern u16 D_80041BBE;
extern u8 D_80041BC1;
extern s32 D_80041BC4;
extern Elem80051FF8 D_800895B0[];
void func_800516F8(s32 arg0, s32 arg1, s32 arg2, Elem80051FF8 *arg3);
extern Obj80052658 * __ptr32 D_801ADCDC[];
s32 func_80015D80(u16 arg0, u16 arg1);
void func_800165E4(u16 arg0, u16 arg1, u32 *arg2);
void func_80056688(u8 *arg0);
extern s32 D_801ADCD8;
extern Obj800558A8 D_801AE2F0[];
void func_800548F4(Obj800558A8 *arg0);
extern Elem80055AA0 D_801B425C[];
void func_800135E8(Elem80055AA0 *arg0, Sub80055AA0 *arg1, s32 arg2);
extern Obj80056434 D_801ADA54[2];
extern s32 D_801ADA48;
extern u8 D_801ADA6D;
extern u8 D_801ADA6E;
extern u8 D_801ADA6F;
extern u8 D_801ADAC9;
extern u8 D_801ADACA;
extern u8 D_801ADACB;
extern u8 D_801ADB25;
extern u8 D_801ADB26;
extern u8 D_801ADB27;
extern u8 D_801ADBA9;
extern u8 D_801ADBAA;
extern u8 D_801ADBAB;
extern u8 D_801ADC05;
extern u8 D_801ADC06;
extern u8 D_801ADC07;
extern u8 D_801ADC61;
extern u8 D_801ADC62;
extern u8 D_801ADC63;
extern s32 D_801B4104;
extern s32 D_801B4108;
/* fork: addition (the next 6 lines) */
/* Two cameras: the render block just before its area and cam (D_801B4F60, D_801B4F74). */
typedef struct CamView {
    s32 area;
    CamPose pose;
} CamView;
#define RG_VIEW ((CamView *)((u8 *)&gRenderGlobal + 0x7290))
extern s32 D_801B4F60;
extern s32 D_801B4F74;
/* fork: addition (the next 50 lines) */
extern SprTex D_80089FC4;
extern SprTex D_80089FD4;
extern SprTex D_80089FE4;
extern SprTex D_80089FF4;
extern SprTex D_8008A004;
extern SprTex D_8008A014;
extern SprTex D_8008A024;
extern SprTex D_80089F84;
extern SprTex D_80089F90;
extern SprTex D_80089F9C;
extern SprTex D_80089FA8;
extern u32 D_80089FD0;
extern u32 D_8008942C;
extern SprTex D_80089420;
extern u32 D_80089430;
extern SprTex D_80089434;
extern u32 D_80089440;
extern SprTex D_80089444;
extern u32 D_80089450;
extern SprTex D_80089454;
extern u32 D_80089460;
extern SprTex D_80089464;
extern u32 D_80089470;
extern SprTex D_80089474;
extern u32 D_80089480;
extern u32 D_80089484;
extern s32 D_80089488[];
extern s32 D_8008948C[];
extern s32 D_80089490[];
extern u8 D_80089494[];
extern u8 D_80089498[];
extern u8 D_8008949C[];
extern s32 D_800894A0[];
extern SprTex D_800893E4[];
extern SprTex D_80089414;
extern u32 D_80089FE0;
extern u32 D_80089FF0;
extern u32 D_8008A000;
extern u32 D_8008A010;
extern u32 D_8008A020;
extern u32 D_8008A030;
extern u32 D_80089FB4;
extern u32 D_80089FB8;
extern u32 D_80089FBC;
extern u32 D_80089FC0;
extern u16 D_80040FB0;
#ifndef AC_NATIVE
void SetDrawEnv(void *dr, void *env);
void AddPrim(void *ot, void *p);
void AddPrims(void *ot, void *p0, void *p1);
#endif
void func_80012670(u8 *arg0, s32 arg1, s32 arg2);
extern s32 D_801B4F88;
extern u8 D_8008970C[];
extern u8 D_8008CB48[];
#ifndef AC_NATIVE
void SetGeomOffset(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SetGeomScreen(s32 arg0);
#endif
#ifndef AC_NATIVE
void SetFarColor(s32 arg0, s32 arg1, s32 arg2);
#endif
#ifndef AC_NATIVE
void SetDefDrawEnv(Elem80056434 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
#ifndef AC_NATIVE
void SetDefDispEnv(Sub80056434 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
void func_8005631C(void);
void func_80054888(void);
void func_80056180(void);
void func_800154D8(u8 *arg0, u8 *arg1, s32 arg2);
void func_800562FC(void);
extern s32 D_801ADCD4[];
void func_8006D9F4(s32 *mask, Area *a); /* fork: (s32 *mask, Area *a): upstream's func_8006DA5C passes a1 through */
void func_8006F0F4(s32 arg0, s32 arg1, s32 arg2, s32 *arg3);
s32 func_80070C9C(uptr arg0, s32 arg1);
Target *func_80070F0C(s32 arg0);
extern Elem8007286C D_801A4C68[];
#ifndef AC_NATIVE
void SsVabClose(s16 arg0);
#endif
extern Sub8004CF0C D_80042086[];
#ifndef AC_NATIVE
void SsUtKeyOffV(s16 arg0);
#endif
#ifndef AC_NATIVE
s16 SsUtKeyOnV(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7);
#endif
extern s32 D_800894C0[];
void func_80060050(Sub800507B8 *arg0, s32 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_80072598(Elem80073290 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
Elem80073290 *func_80073188(Elem80073290 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
s32 func_8006E1BC(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80070684(s32 arg0, Obj800707D0 *arg1);
extern Obj80077EAC D_80040FA0[];
extern s32 D_80040FA8;
extern s32 D_80040FAC;
extern s32 D_80041344;
extern s32 D_80041348;
extern u32 D_800411F4;
extern u32 D_80041590;
void func_80077C30(void);
void func_800771D0(void);
void func_80077AA0(void);
void func_800775B8(Obj80077CD8 *arg0, s32 arg1);
void func_80077F08(Obj80073138 *arg0, s32 arg1, s32 arg2);
void func_8007F978(Obj80073138 *arg0, s32 arg1, s32 arg2, s32 arg3, s16 *arg4);
s32 func_80016A84(s32 arg0);
extern Elem800852B0 D_8008BC44[];
extern Sub800852B0 D_8008BC80[];
void func_80083C98();
extern volatile s32 D_800893C0; /* fork: volatile */
s32 func_80016278(s32);
s32 func_80052658(Obj80052658 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800526D4(s32 arg0, s32 arg1);
extern s32 D_801EE8B0[3][64][16];
extern s32 D_801EC490;
extern u16 D_801AB668;
s32 func_80012794(uptr arg0, s32 arg1, s32 arg2, uptr arg3, Sub8004DE88 *arg4, s32 arg5, s32 arg6);

typedef struct Elem800561A8 {
    u32 * __ptr32 ot[2];
    u8 unk8[0x128];
    DrawBuf buf;
} Elem800561A8;
typedef struct Obj800561A8 {
    s32 cur;
    Elem800561A8 unk4[2];
} Obj800561A8;
extern s32 D_8004133C;
extern u8 D_8013E960[];
extern u32 D_80184960[];
extern u32 D_8018C960[];
extern u32 D_80194960[];
extern u32 D_8019C960[];
extern u8 * __ptr32 D_801ADCC8;
extern u8 * __ptr32 D_801ADB7C;
extern u8 * __ptr32 D_801ADB80;
extern u8 * __ptr32 D_801ADCB8;
extern u8 * __ptr32 D_801ADCBC;
extern u32 * __ptr32 D_801ADA4C;
extern u32 * __ptr32 D_801ADA50;
extern u32 * __ptr32 D_801ADB88;
extern u32 * __ptr32 D_801ADB8C;
extern u8 D_801ADBA6;
extern u8 D_801ADA6A;
extern u8 D_801ADC02;
extern u8 D_801ADAC6;
extern u8 D_801ADC5E;
extern u8 D_801ADB22;
extern u8 D_801ADC04;
extern u8 D_801ADAC8;
extern u8 D_801ADBA8;
extern u8 D_801ADA6C;
extern u8 D_801ADC60;
extern u8 D_801ADB24;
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
typedef struct Sub8005218C {
    s16 unk0;
    s16 unk2;
} Sub8005218C;
/* @externs: GTE render paths (fork) */
extern s32 D_80039C70[];
extern u8 D_80089F44[];
extern s32 D_800894E8[];
extern u8 * __ptr32 gHeapTop;
extern u8 D_801C8460[];
extern u8 D_80039D2A;
extern u8 D_800411F8;
extern u8 D_80041594;
extern u8 D_80039D00;
extern u8 D_800AD960[];
extern void * __ptr32 D_801D4484;
extern void * __ptr32 D_80039D30;
extern void * __ptr32 D_80039D34;
extern u8 D_800AD368[];
/* What D_801AB6F0 holds in a two-player mission: each player's record, then the two actors. */
typedef struct MissionPair {
    struct {
        u8 unk0[0xA];
        s16 id;
        u8 unkC[0x20];
    } rec[2];
    Actor actor[2];
} MissionPair;
extern s32 D_800894F0[];
extern SVECTOR D_80089F58;
extern SprTex D_80089F60;
extern SprTex D_80089F6C;
extern CVECTOR D_80089F78;
extern u8 D_80089F7C[];
void func_8005BAA8();
void func_800502A4();
void func_80075EF0();
void func_80079944();
extern s8 D_800894E0[];
void func_80051FB0();
void func_80051FF8();
s32 func_8005145C();
extern char D_8004ADB0[];
s32 func_800125D0(char *buf, s32 n);
void func_80050888();
void func_80051D14();
void func_80052020();
void func_80052368();
void func_80051878();
void func_80014774();
void func_8001462C();
void func_8005C910();
extern s32 D_801A4964;
extern s16 D_800411EE;
extern s16 D_8004158A;
extern SprTex D_8008AB18;
extern s32 D_800894C4;
void func_80014B74();
extern SVECTOR D_80041BA4;
void func_8004D5C8(void);
extern u32 * __ptr32 * __ptr32 D_801ADCC4[];
extern s32 D_801B4110[];
extern s32 D_801B410C[];
void func_8004DDF8(void);
extern SprTex D_800894A8;
extern SprTex D_800894B4;
extern s32 D_800894D4;
extern s32 D_800894D8;
extern Vec2s D_800894A4;
void func_800891D0();
extern u8 * __ptr32 D_80089F0C[][4];
extern SndPrio D_8004208E[];
extern u8 D_8004A28C[];
extern BurstSpec D_8008A74C;
extern SVECTOR D_8008A770;
extern CVECTOR D_8008A778;
extern CVECTOR D_8008A77C;
extern SVECTOR D_801AB68E;
extern CannonRow D_8008A174[];
extern CVECTOR D_8008A740;
extern s32 D_8008A744;
extern s32 D_8008A748;
extern ModelInfo * __ptr32 D_801ADEDC[];
extern GunKind D_8008A04C[];
extern SVECTOR D_8008A784, D_8008A78C, D_8008A794, D_8008A79C; /* the four points under the player's feet (func_80081004) */
extern s32 D_8004A394;
extern char D_800893D5[];
extern u8 * __ptr32 D_801AB680[];
extern u8 D_8008A1A0[][0x14];
extern WeaponRow D_8008A12C[];
extern ActorDef D_801AB698[];
extern SVECTOR D_800893E0;
extern s32 D_8008CA2C;
extern ListPos * __ptr32 D_801AB468[];
extern s16 D_80041B9A;
extern u32 D_801DC488[];
extern u16 D_8008A034[];
extern u16 D_8008A036;
extern u16 D_8008A03C[];
extern u16 D_8008A03E;
extern Actor * __ptr32 D_8008CA14;
extern SVECTOR * __ptr32 * __ptr32 D_8008CA18;
extern Area * __ptr32 D_8008CA1C;
extern s32 D_8008CA20;
extern s32 D_8008CA24;
extern s32 D_8008CA28;
extern s32 D_8008CA30;
extern s32 D_8008CA34;
extern s32 D_8008CA38;
extern SVECTOR D_8008CA3C;
extern Actor * __ptr32 D_8008CA44;
extern PieceKind D_8008B734[];
extern s32 D_8008C2B0;
extern VolleyKind D_8008B764[];
extern s16 D_8008B9E4[][2];
extern BoltKind D_8008B674[];
void func_8007F684();
void func_800870C0();
void func_80086B18();
extern MissileKind D_8008BA04[];
extern HomingKind D_8008BCB8[];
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
void func_80014338(SVECTOR *in, s32 n, SVECTOR *out); /* the executable's */
void func_80082794(); /* the velocity projectile's tick (func_80084B48) */
void func_8008246C(); /* the kind-1 velocity projectile's tick (func_800848F4) */
void func_800876DC(); /* the missile's tick (func_80087BB8) */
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
s32 func_8006DCD0(SVECTOR *base, BoxObj *q);
#ifndef AC_NATIVE
void DrawSync(s32 arg0);
#endif
void func_8001380C(SVECTOR *in, SVECTOR *out, s32 turns); /* in turned about y by turns quarter turns */
void func_80082D70(); /* the third projectile's tick (func_80084D44) */
s32 func_80072E44(void *target, SVECTOR *out); /* the target's aim point: whether it has one */
extern ShotKind D_8008BE70[];
extern u32 * __ptr32 D_8008CA00;
extern u32 D_8008CA04;
extern s32 D_8008CA08;
extern s32 D_8008CA0C;
extern s32 D_8008CA10;
extern Tmpl80056958 D_800AD3D8[32];
extern u16 D_80031764[][18];
extern void * __ptr32 D_800893D0;
extern CVECTOR D_8008B664[];
extern CVECTOR D_8008C2B4;
extern SprTex D_8008A884[];
extern s32 D_8008A044;
extern SndReq D_80042A86[4];
extern Elem8007334C D_801A4968[0x20];
extern Elem80056AD0 D_801B514C[0x100];
extern s32 D_80048614;
extern u16 D_801D4460;
extern s16 D_801D4462;
extern u8 D_801D4470;
extern u32 D_801D4478;
extern EffGrow D_8008C1E0[];
extern SVECTOR D_80039C78;
extern Target D_801EC494[];
extern RelPair D_8008D348[0x400];
extern void * __ptr32 D_801EC488;
extern s32 D_801A4960;
void func_80013AFC(s16 arg0, MATRIX *arg1);
extern CVECTOR D_8008CA88[];
extern CVECTOR D_8008CAC8[];
extern CVECTOR D_8008CB08[];
void func_8005833C(u16 idx, s32 otOfs, u16 mask, s32 extra);
extern MATRIX D_800AD348;
s32 func_80060B08(s32 far, SVECTOR *pos, s32 w, s32 h);
extern SprFrame * __ptr32 D_800896FC[];
extern SprOwner D_801D44B8[];
void func_80063EC4(SVECTOR *v, s32 n);
void func_800665A8(void);
void func_80064FD4(ColorObj *o, u16 mask, s32 extra);
void func_80057FA8(ColorObj *o, u16 mask, s32 extra);
extern u16 D_80031564[];
extern s32 D_801A4964;
extern DrawBuf * __ptr32 D_801ADCCC[];
void func_8005AF60(s32 *opz, s32 sxy0, s32 sxy1, s32 sxy2);
void func_8005AF84(SVECTOR *v0, CVECTOR *rgb, s32 p);
extern RenderGlobal gRenderGlobal;
extern CVECTOR D_8008CA48[];
void func_80054940(void);
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
extern SVECTOR D_80041B90;
Obj800558A8 *func_80054A1C(void);
extern u8 D_8009D348[];
void *func_8001606C(void *heap, s32 size, void *owner, s32 arg3);
void func_8005299C(void *pose, AnimPart *parts);
u16 *func_80052AA0(u16 *stream, AnimPart *parts, s32 from, s32 to, s32 mask);
void func_800536AC(s16 *anim, s32 time, s32 *frame, s32 *arg3);
void func_800144FC(MATRIX *m, SVECTOR *ang);
void func_80013F5C(SVECTOR *pos, SVECTOR *ang, MATRIX *m, void *work, MATRIX *view);
void func_80061698(void);
void func_800611D0(void);
void func_8005BFE0(void);
void func_800602C8(void);
extern MATRIX D_800315B4;
SndSlot *func_8004D144(s32 id, s32 l, s32 r);
s32 func_8004FE38(s32 x0, s32 z0, s32 x1, s32 z1, s32 r2, s32 *ox0, s32 *oz0, s32 *ox1, s32 *oz1);
extern s32 D_800AD958;
void func_8007A7FC(Actor *a, WeaponSpec *w, WeaponRow *t);
Marker *func_8007B57C(Actor *a, WeaponSpec *w, WeaponRow *t, s32 n, s32 arg4, s32 arg5);
void func_800890C0(s16 arg0, s16 arg1, s8 arg2);
extern Elem80073B74 D_801AB6F0[2];

/* The main loop's (func_8004BF3C): the mission block, both players' saves, the win counters. */
extern MissionState gMission;
extern Obj80077EAC D_8008C2B8;
extern Obj80077EAC D_8008C654;
extern u8 D_801C4460[];
extern RECT D_800893C8;
extern u16 D_80039D08;
extern u16 D_80039D0A[2];
extern u16 D_80039D0E;
extern void * __ptr32 volatile gCdSyncCb; /* D_800893D0, read twice */

#ifdef AC_NATIVE
#ifdef AC_PIE
#ifndef Ac1_Scratchpad
#define Ac1_Scratchpad (*(u8 (*)[0x400])Ps1_Scratchpad)
#endif
#else
extern u8 Ac1_Scratchpad[0x400];
#endif
void Ac1_RelocateVsStage(u8 stage_id);
s32 func_80073138(Obj80073138 *arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, ...);
void func_8007673C(Actor *a, s32 arg1, s32 arg2, s32 arg3, ShotSpec *s, s32 n, ...);
void func_800889D8(Obj8007618C *arg0, s32 arg1, ...);
void func_80088A3C(Obj8007618C *arg0, s32 arg1, ...);
s32 func_8006ED2C(u32 *bits, ...);
void func_800517CC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, ...);
void *func_8006C898(Elem80073290 *arg0, uptr arg1, s32 arg2, s32 arg3);
void func_8006DA5C(s32 *arg0, Area *arg1);
void *func_80015440(u8 *arg0, s32 n, s32 size, s32 (*cmp)(void *, void *, void *), void *arg4);
u16 *func_80015508(u16 *arg0, u16 *arg1, s32 arg2);
struct Obj800138F0;
struct Obj80013A88;
struct VolObj;
void func_80011FD8(u32 *arg0);
void func_80012298(void);
s16 func_800132CC(s16 a, s16 b, s32 step);
s32 func_80013390(s32 arg0, s32 arg1, s32 arg2);
void func_80013BE8(struct Obj800138F0 *arg0, struct Obj80013A88 *arg1);
void func_80013CC0(struct Obj800138F0 *v, struct Obj80013A88 *m);
s32 func_800143B8(struct Obj800138F0 *arg0, s32 arg1, s32 arg2, struct Obj800138F0 *arg3);
void func_8001467C(struct Obj800138F0 *arg0, struct Obj800138F0 *arg1, struct Obj800138F0 *arg2, struct Obj800138F0 *arg3);
void func_80014728(s32 arg0, struct Obj800138F0 *arg1);
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
s32 func_80014988(s32 arg0, s32 arg1, s32 arg2);
s32 func_80014DAC(s32 arg0);
s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);
void func_8001604C(u8 *buf, s32 size);
void func_80016678(u16 id, char *name);
void func_80016D64(void);
void func_80016E64(void);
void *func_8002A480(void *dst, const void *src, unsigned int n);
void func_8002A4B0(u32 seed);
s32 func_80052848(Obj80052658 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_8006678C(struct VolObj *obj, s32 n);
s32 func_80066D90(SVECTOR *p, s32 rxz, s32 ry);
s32 func_8006D65C(s32 area, SVECTOR *pos);
s32 func_8006E960(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
#endif
#endif /* FDAT204_H */
