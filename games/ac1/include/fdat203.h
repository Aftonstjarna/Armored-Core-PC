#ifndef FDAT203_H
#define FDAT203_H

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
#define RG_GAP_MAT 0x64
#include "render.h"

/* @types */
typedef struct Sub8004EE14 {
    u8 _pad0[0xC];
    u16 unkC[1];
} Sub8004EE14;

typedef struct Elem8004F1D4 {
    s16 unk0;
    u8 _pad2[0x6];
} Elem8004F1D4;

typedef struct Obj8004EE14 {
    u8 unk0;
    u8 _pad1[0x1];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x2];
    u16 unk6;
    u16 unk8;
    s16 unkA;
    s16 unkC;
    u8 _padE[0xE];
    Sub8004EE14 * __ptr32 unk1C;
    Elem8004F1D4 unk20[6];
} Obj8004EE14;

typedef struct Elem8004EE14 {
    u8 _pad0[0x10];
    s16 unk10;
} Elem8004EE14;

typedef struct Sub8004F1D4 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
} Sub8004F1D4;

typedef struct Elem80054008 {
    u8 _pad0[0x7C];
} Elem80054008;

typedef struct Elem80056B30 {
    u8 unk0;
    u8 _pad1[0x17];
} Elem80056B30;

typedef struct Obj8006FD84 {
    u8 _pad0[0x4];
    s32 unk4[8];
    s32 unk24[8];
    s32 unk44[8];
} Obj8006FD84;

typedef struct Sub8004DE88 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Sub8004DE88;

typedef struct Obj800732FC {
    struct Sub8007334C * __ptr32 unk0;
    u8 _pad4[0x4];
    Sub8004F1D4 unk8;
    s16 unkE;
    Sub8004F1D4 unk10;
    u8 _pad16[0x2];
    Sub8004F1D4 unk18;
    u8 _pad1E[0x14];
    u16 unk32;
    u8 _pad34[0x2];
    u16 unk36;
    u8 _pad38[0x4];
    u8 unk3C;
    u8 unk3D;
    u8 _pad3E[0x3];
    u8 unk41;
    u8 _pad42[0xE];
    void (* __ptr32 unk50)(struct Obj800732FC *, s32);
    void (* __ptr32 unk54)(struct Obj800732FC *, s32, s32);
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    s32 unk60;
    Obj8004EE14 unk64;
    u8 _padB4[0x18];
    Sub8004DE88 unkCC;
    u8 _padD4[0x34];
    s16 unk108;
    s16 unk10A;
    s16 unk10C;
    s16 unk10E;
    u8 _pad110[0x38];
    u16 unk148;
    u8 _pad14A[0x12];
    s32 unk15C;
    u16 unk160;
    u8 _pad162[0xE];
} Obj800732FC;

typedef struct Obj800744D0 {
    u8 _pad0[0x164];
    u16 unk164;
} Obj800744D0;

typedef struct Elem8007A590 {
    s32 unk0;
    u8 _pad4[0x8];
    s16 unkC;
    s16 unkE;
    u8 _pad10[0x20];
} Elem8007A590;

typedef struct Obj800781F0 {
    u8 _pad0[0x8];
    s32 unk8;
    u8 _padC[0x18];
    s32 unk24;
    u16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    u8 _pad30[0x1C];
    struct Sub800787B0 * __ptr32 unk4C;
    u8 _pad50[0x30];
    s32 unk80;
    Elem8007A590 unk84[8];
    u8 _pad204[0x10];
    u16 unk214;
    u16 unk216;
    u8 _pad218[0x8];
    u16 unk220;
    u8 _pad222[0x3F];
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
    s32 unk2C0;
    u8 _pad2C4[0xD0];
    struct Obj800732FC * __ptr32 unk394;
    u8 _pad398[0x4];
} Obj800781F0;

typedef struct Obj800825D4 {
    u8 _pad0[0x8];
    s32 unk8;
    u8 _padC[0xC];
    Sub8004F1D4 unk18;
    u8 unk1E;
    u8 unk1F;
    u8 unk20;
    u8 unk21;
} Obj800825D4;

typedef union Sub80088694 {
    s16 unk0;
    u8 b[3];
} Sub80088694;

typedef struct Obj8008825C {
    Sub8004F1D4 unk0;
    u8 _pad6[0x2];
    s32 unk8;
    u8 _padC[0x2];
    s16 unkE;
    u8 _pad10[0x2];
    s16 unk12;
    u8 _pad14[0x4];
    u8 unk18;
    u8 _pad19[0x1];
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    Sub8004F1D4 unk24;
    s16 unk2A;
    u8 _pad2C[0x4];
    u32 unk30;
    u32 unk34;
    s32 unk38;
    u8 _pad3C[0x7C];
    Sub80088694 unkB8;
    u8 _padBC[0x2];
    u16 unkBE;
} Obj8008825C;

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
    u8 _pad2[0x1E];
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
    u8 _pad0[0x12];
    s16 unk12;
    u8 _pad14[0x4];
    u16 unk18;
    u16 unk1A;
    s16 unk1C;
    u8 _pad1E[0x9C];
    u16 unkBA;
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

typedef struct Sub800507B8 {
    s16 unk0;
    s16 unk2;
} Sub800507B8;

typedef struct Obj80056BEC {
    u8 _pad0[0x4];
    u8 unk4[0x5C];
    u8 unk60[0x14];
} Obj80056BEC;

typedef struct Obj8006C9D4 {
    u8 _pad0[0x6];
    s16 unk6;
} Obj8006C9D4;

typedef struct Obj8006D0DC {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    u8 _pad6[0x2];
    s16 unk8;
    s16 unkA;
    s16 unkC;
} Obj8006D0DC;

typedef struct Obj8006E5B8 {
    u8 _pad0[0x50];
    Sub8004F1D4 unk50;
    u8 _pad56[0x2];
    Sub8004F1D4 unk58;
    u8 _pad5E[0x2];
    s32 unk60;
    u8 _pad64[0x3A];
    Sub8004F1D4 unk9E;
    s32 unkA4;
    u8 _padA8[0x28];
    s32 unkD0;
    u8 _padD4[0x10];
    s32 unkE4;
} Obj8006E5B8;

typedef struct Obj80077248 {
    u8 _pad0[0x8];
    s16 unk8;
    s16 unkA;
    s16 unkC;
    u8 _padE[0x1C];
    u16 unk2A;
    u8 _pad2C[0x2];
    s16 unk2E;
} Obj80077248;

typedef struct Obj80077854 {
    u8 _pad0[0xE];
    s16 unkE;
} Obj80077854;

typedef struct Obj80077A7C {
    u8 _pad0[0x20];
    void (* __ptr32 unk20[1])(Obj80077854 *);
} Obj80077A7C;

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

typedef struct Elem8004C840 {
    s16 unk0;
    u8 _pad2[0x2];
    u32 * __ptr32 unk4;
} Elem8004C840;

typedef struct Elem8004D6E4 {
    u16 unk0;
    s8 unk2;
    u8 _pad3[0x7];
} Elem8004D6E4;

typedef struct Elem800529A8 {
    s16 unk0;
    s16 unk2;
    u16 unk4;
    u16 unk6;
    s16 unk8;
} Elem800529A8;

typedef struct Sub80053304 {
    u8 _pad0[0x8];
    s32 unk8;
} Sub80053304;

typedef struct Sub80056450 {
    u8 _pad0[0x14];
} Sub80056450;

typedef struct Elem80056450 {
    u8 _pad0[0x14];
    Sub80056450 unk14;
    Sub80056450 unk28;
    Sub80056450 unk3C;
    u8 _pad50[0x18];
} Elem80056450;

typedef struct Elem80056D5C {
    u8 unk0[0x5C];
    u8 unk5C[0x24];
} Elem80056D5C;

typedef struct Sub80072488 {
    void (* __ptr32 unk0)(struct Elem8006DC20 *);
    void (* __ptr32 unk4)(struct Elem8006DC20 *, s32, s32);
} Sub80072488;

typedef struct Elem8006DC20 {
    u8 _pad0[0x26];
    s16 unk26;
    u16 * __ptr32 unk28;
    Sub80072488 * __ptr32 unk2C;
    u8 _pad30[0x10];
} Elem8006DC20;

typedef struct Sub80071148 {
    u8 _pad0[0xE];
    u16 unkE;
} Sub80071148;

typedef struct Elem80071148 {
    Sub80071148 * __ptr32 unk0;
    u8 _pad4[0xA];
    s16 unkE;
    u8 _pad10[0xC];
} Elem80071148;

typedef struct Sub80072A30 {
    void (* __ptr32 unk0)(struct Elem80072A30 *);
} Sub80072A30;

typedef struct Elem80072A30 {
    u8 _pad0[0x14];
    Sub80072A30 * __ptr32 unk14;
    u8 _pad18[0x1C];
} Elem80072A30;

typedef struct Obj80076F38 {
    s32 unk0;
    u8 _pad4[0x4];
    s16 unk8;
    s16 unkA;
    s16 unkC;
    u8 _padE[0x1C];
    u16 unk2A;
    u8 _pad2C[0x1C];
    struct Obj80076F38 * __ptr32 unk48;
} Obj80076F38;

typedef struct Elem80076F38 {
    u8 _pad0[0x6];
    s16 unk6;
} Elem80076F38;

typedef struct Sub80076F38 {
    u8 _pad0[0x4];
    Elem80076F38 * __ptr32 unk4;
} Sub80076F38;

typedef struct Obj800771CC {
    u8 _pad0[0x8];
    u16 unk8;
    u8 _padA[0x2];
    u16 unkC;
    u8 _padE[0x20];
    u16 unk2E;
} Obj800771CC;

typedef struct Sub800771CC {
    u16 unk0;
    u16 unk2;
    u16 unk4;
} Sub800771CC;

typedef struct Elem8008223C {
    u8 _pad0[0x6];
    s16 unk6;
    u8 _pad8[0xA]; /* fork: pad split into fields */
    s16 unk12;
    u8 _pad14[0xCC];
} Elem8008223C;

typedef struct Elem8008422C {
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
} Elem8008422C;

typedef struct Sub8008422C {
    u8 _pad0[0x12];
    s16 unk12;
} Sub8008422C;

typedef struct Obj8008422C {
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
} Obj8008422C;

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

typedef struct Elem80085500 {
    u16 unk0;
    u8 _pad2[0x2];
    s16 unk4;
    s16 unk6;
} Elem80085500;

typedef struct Sub80085500 {
    u8 unk0;
    u8 _pad1[0x7];
} Sub80085500;

typedef struct Obj80088FF0 {
    u8 _pad0[0x54];
    void (* __ptr32 unk54)(struct Obj80088FF0 *, s32);
} Obj80088FF0;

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

typedef struct Sub8007334C {
    u8 _pad0[0x14];
    u16 unk14;
} Sub8007334C;

typedef struct Sub800787B0 {
    u8 _pad0[0x11];
    u8 unk11;
} Sub800787B0;

typedef struct Obj80070994 {
    u8 _pad0[0x5C];
    s32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    s32 unk70;
    u8 _pad74[0x20];
    s32 * __ptr32 unk94;
    u8 _pad98[0x4];
    u32 unk9C;
    u8 _padA0[0x8];
    u32 unkA8;
    u32 unkAC;
    u8 _padB0[0x10];
    Sub8004DE88 * __ptr32 unkC0[4];
} Obj80070994;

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

typedef struct Sub8005218C {
    s16 unk0;
    s16 unk2;
} Sub8005218C;

/* @externs */
extern volatile u8 D_800895C8; /* fork: volatile */
#ifdef AC_NATIVE
intptr_t func_800309A8(u32 arg0, u32 arg1, uptr arg2);
#else
void func_800309A8(s32 arg0, s32 arg1, void (*arg2)(void));
#endif
s32 func_8004BE10(void);
extern s32 D_8019B48C;
extern u16 D_8019B490;
extern u8 D_80041BC0;
void func_8004DB64(s16 arg0);
void func_8004DB90(void);
s32 func_8004F190(Elem8004F1D4 *arg0, s32 arg1, s32 arg2); /* fork: when matched: returns s32 (was s16), parameter types corrected */
void func_8004EFC8(); /* (fork) (): retail takes the motion and the position, which func_8004F240 leaves set */
s32 func_8004EE68(Obj8004EE14 *arg0);
s32 func_8004F1D4(Obj8004EE14 *arg0, Sub8004F1D4 *arg1);
void func_80053DEC(Elem80054008 *arg0);
extern Elem80056B30 D_801A3E2C[8];
extern s32 D_801A3DA4;
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
void func_80061CA8(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern s32 D_801DDD18[3][0x400];
void func_80015538(s32 *arg0, s32 arg1, s32 arg2);
void func_8006CEC0(void);
extern s32 D_8019B550[];
extern s32 * __ptr32 D_8019D830;
extern s32 D_8019D83C;
extern s32 D_8019D840;
void func_80072B20(s32 arg0);
void func_80072B30(s32 arg0);
s32 func_80055420(s32 arg0, s32 arg1, Sub8004F1D4 *arg2, Sub8004F1D4 *arg3, uptr arg4, s32 arg5, s32 arg6, s32 arg7, s32 *arg8); /* fork: when matched: returns a value (was void) */
void func_8004EEC4(Obj8004EE14 *arg0);
#ifdef AC_NATIVE
s32 func_80074D40(Obj800732FC *arg0);
#else
s32 func_80074D40(); /* fork: when matched: returns a value (was void), K&R (was a fixed prototype); upstream's callers pass no argument (a0 already holds the actor) */
#endif
s32 func_8004F240(Obj8004EE14 *arg0, Sub8004F1D4 *arg1);
s32 func_8004F2F0(Obj8004EE14 *arg0, Sub8004F1D4 *arg1, Sub8004F1D4 *arg2);
s32 func_8004F29C(Obj8004EE14 *arg0, Sub8004F1D4 *arg1);
void func_800748BC(Obj800732FC *arg0);
#ifdef AC_NATIVE
s32 func_8007785C(s32 key);
#else
s32 func_8007785C(); /* (fork) K&R: retail reads its key from a0, which the matched callers leave set */
#endif
void func_80077AF8(uptr arg0, uptr arg1);
extern Obj800781F0 * __ptr32 D_80039D18;
extern Obj800781F0 * __ptr32 D_80039D30;
void func_80081914(u16 arg0, u16 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 *arg7);
void func_800787B0(Obj800732FC *arg0);
void func_800788C0(Obj800732FC *arg0);
s32 func_8004EF78(Obj8004EE14 *arg0); /* (fork) from void: retail returns the done flag */
#ifdef AC_NATIVE
void func_8007CB90(Actor *a);
#else
void func_8007CB90(); /* (fork) from (void): its matched callers leave the actor in a0 */
#endif
extern u8 D_80194739;
extern u8 D_8019473A;
extern s32 * __ptr32 D_8019473C;
extern u16 D_80194742;
extern u16 D_80194744;
extern u16 D_80194746;
extern u16 D_80194748;
extern s32 D_8019474C;
Obj80085500 *func_80086444(uptr arg0, Obj800825D4 *arg1, Sub8004F1D4 *arg2, s32 arg3, s32 arg4); /* (fork) as FDAT_202 func_80087798 */
s32 func_8006DB54(s32 arg0, Obj8008825C *arg1); /* fork: when matched: returns s32 (was s16), parameter types corrected */
Obj80085500 *func_80088130(Obj8008825C *arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* (fork) as FDAT_202 func_80089484 */
extern s16 D_8019B494;
extern s8 D_801C40CC;
extern s16 D_801C40CE;
extern u8 D_801A3E28;
extern u8 D_801A3E29;
extern u8 D_801A3E2A;
extern u8 D_801A3E2B;
extern u16 D_8019B492;
void func_800893A4(void);
void func_800894B4(void);
#ifndef AC_NATIVE
void MulRotMatrix(s32 *arg0);
#endif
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
void SsSetSerialVol(s32 arg0, s16 arg1, s16 arg2);
#endif
extern u16 D_80041BBE;
extern u8 D_80041BC1;
extern s32 D_80041BC4;
void func_8004DD34(s32 arg0); /* (fork) as FDAT_202 func_8004DB18 */
extern Obj80056BEC * __ptr32 D_8019D954[]; /* fork: array (was a pointer) */
extern u32 * __ptr32 D_8019D960;
extern s32 D_801A3D98;
#ifndef AC_NATIVE
void DrawSync(s32 arg0);
#endif
#ifndef AC_NATIVE
void DrawOTag(u32 *arg0);
#endif
#ifndef AC_NATIVE
void PutDispEnv(u8 *arg0);
#endif
#ifndef AC_NATIVE
void PutDrawEnv(u8 *arg0);
#endif
#ifndef AC_NATIVE
s32 GetRCnt(s32 arg0);
#endif
s32 func_800162A0(s32 arg0);
void func_8004D6E4(void);
void func_80056C84(void);
void func_80064268(u16 arg0, s32 arg1, s32 arg2);
void func_80064D58(u32 arg0); /* (fork) the mask is shifted unsigned */
void func_800655BC(u16 arg0, s32 arg1, u16 arg2, s32 arg3);
#ifdef AC_NATIVE
uptr func_8007291C(uptr skip, uptr arg1, uptr arg2, Sub8004F1D4 *arg3);
#else
s32 func_8007291C(); /* (fork) K&R: retail takes its arguments from a0-a3, which the matched caller leaves set */
#endif
s32 func_80073454(uptr arg0, uptr arg1, uptr arg2, Obj8006C9D4 *arg3);
void func_8006D030(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006D084(u32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8006E3D0(s32 *arg0, Sub8004F1D4 *arg1, s32 *arg2);
extern s32 D_8019D844;
extern s32 D_8019D848;
void func_8004E0C8(Sub8007618C_fdat202 *arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3);
s32 func_8004E448(Obj8004EE14 *arg0, Sub8004F1D4 *arg1, Sub8004F1D4 *arg2, Sub8004DE88 *arg3, Sub8004DE88 *arg4);
void func_8004EBA8(Obj8004EE14 *arg0, s32 arg1, s32 arg2, s32 arg3);
#ifdef AC_PIE
void func_8004EC58(Obj8004EE14 *arg0, s32 arg1, uptr arg2);
#else
void func_8004EC58(Obj8004EE14 *arg0, s32 arg1, s32 arg2);
#endif
void func_8004ECB4(Obj8004EE14 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80073E34(Obj800732FC *arg0, Sub8004DE88 *arg1);
#ifdef AC_PIE
void func_800752C8(Obj8007618C_fdat202 *arg0, s32 arg1, uptr arg2);
#else
void func_800752C8(Obj8007618C_fdat202 *arg0, s32 arg1, s32 arg2);
#endif
s32 func_800736CC(Obj800732FC *arg0, Sub8004F1D4 *arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3);
extern s32 D_8019D838;
/* fork: addition (the next line) */
extern SVECTOR D_8008A958, D_8008A960, D_8008A968, D_8008A970; /* the four points under the player's feet (func_80081358) */
s32 func_80014D78(s32 arg0);
void func_80077148(Obj80077248 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern Obj80077A7C * __ptr32 D_8019B484;
extern u8 D_8019B5A8[];
Obj80077854 *func_80077854(void);
void func_80077894(Obj80077854 *arg0, u8 *arg1);
s32 func_8004CE38(s32 arg0, s32 arg1, Sub8004F1D4 *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6); /* fork: when matched: returns a value (was void) */
void func_8004D04C(s32 arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3);
void func_8004E0A4(Obj8004DE88 *arg0, Sub8004DE88 *arg1);
void func_80076338(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_8007A09C();
extern u8 D_80039C5D;
void func_800131D0(Sub8004EFB8 *arg0, s32 arg1, s32 arg2);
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
void func_8004D394(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern Elem8004D6E4 D_80041DE0[];
void func_8004D090(void);
void func_8004D114(Elem8004CF0C *arg0);
extern Elem800529A8 D_80089834[];
void func_800520B8(s32 arg0, s32 arg1, s32 arg2, Elem800529A8 *arg3);
extern Sub80053304 * __ptr32 D_8019D96C[];
extern s32 D_8019D968;
void func_80056ED4(Sub80053304 *arg0);
extern Obj800558A8 D_8019DF80[];
void func_800552A4(Obj800558A8 *arg0);
extern Elem80056450 D_801A3EEC[];
void func_800135E8(Elem80056450 *arg0, Sub80056450 *arg1, s32 arg2);
extern Elem80056D5C D_8019D858[];
extern s8 D_8019D871;
extern s8 D_8019D872;
extern s8 D_8019D873;
extern s8 D_8019D8F1;
extern s8 D_8019D8F2;
extern s8 D_8019D8F3;
extern s32 D_8019D850;
extern s32 D_801A4BF0;
extern s32 D_801A3D94;
extern u8 D_8008C990[];
extern u8 D_80089990[];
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
void func_80056CA4(void);
void func_80055238(void);
void func_80056B30(void);
void func_800154D8(u8 *arg0, u8 *arg1, s32 arg2);
extern s32 D_8019D964[];
void func_8006DBB8(); /* fork: (s32 *mask, Area *a); K&R like its FDAT_202 / 204 twins */
s32 func_80070E60(uptr arg0, s32 arg1);
Elem80071148 *func_800710D0(s32 arg0);
extern Elem8006DC20 D_801C40F0[];
extern s32 D_801DC0F4;
extern Elem80072A30 D_80194A70[];
Sub80076F38 *func_80076EBC(Obj80076F38 *arg0, Obj80076F38 *arg1, Sub8004DE88 *arg2);
Obj80085500 *func_80085948(s32 arg0, Sub8004F1D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 arg10, s32 arg11); /* fork: when matched: returns a value (was void) */
void func_80085A88(s32 arg0, SVECTOR *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9); /* (fork) */
void func_8007C740();
void func_8008001C();
s32 func_80080FE4(Actor *a, s32 msg, ...); /* (fork) from (): retail saves its variable arguments, and returns 0 */
void func_80081358();
extern u16 D_8008AC3A;
extern u16 D_8008C3BC[];
extern u8 D_8019B480;
extern Elem8008223C D_801A60C4[];
extern Elem8008422C D_8008C054[];
#ifndef AC_NATIVE
void LoadAverageCol(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, u8 *arg4);
#endif
void func_80056550(s32 arg0, Obj8008422C *arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5, s32 arg6);
s32 func_800823E4(Obj8008422C *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, u8 *arg5, u8 *arg6, s32 arg7);
Sub8008422C *func_80084548(s32 arg0, Obj8008422C *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern Obj80085500 D_8008A978;
extern Elem80085500 D_8008BE18[];
extern Sub80085500 D_8008BE54[];
void func_80083EE8();
void func_80084410(Obj80085500 *arg0, uptr arg1, uptr arg2, s32 arg3);
Obj80085500 *func_80088B78(s32 arg0);
s32 func_8006C9D4(uptr arg0, uptr arg1, uptr arg2, Obj8006C9D4 *arg3);
void func_80082284(uptr arg0, uptr arg1, u8 *arg2, s16 *arg3, Obj8006C9D4 *arg4);
Obj80085500 *func_80085500(s32 arg0, Sub8004F1D4 *arg1, u32 *arg2);
void func_800860A4(uptr arg0, Obj8006C9D4 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
#ifndef AC_NATIVE
void SsVabClose(s16 arg0);
#endif
extern Sub8004CF0C D_80042086[];
#ifndef AC_NATIVE
void SsUtKeyOffV(s16 arg0);
#endif
#ifndef AC_NATIVE
s16 SsUtKeyOnV(s16 voice, s16 vabId, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);
#endif
uptr func_8007275C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
Obj800732FC *func_8007334C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4);
extern s32 D_801DC0F8;
extern s32 D_801DE518[3][64][16];
s32 func_8006E380(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80070848(s32 arg0, Obj80070994 *arg1);
s32 func_80012794(uptr arg0, s32 arg1, s32 arg2, uptr arg3, u8 *arg4, s32 arg5, s32 arg6);
extern Obj800781F0 D_80040FA0[];
void func_80077E10(void);
void func_8007738C(void);
void func_80077C80(void);
void func_80077798(Obj800732FC *arg0, s32 arg1);
void func_80078258(Obj800732FC *arg0, s32 arg1, s32 arg2);
void func_800760AC(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)());
void func_80079C94();
void func_8007DB6C();
s32 func_8007F414(Actor *a, s32 msg, ...); /* (fork) from (): retail saves its variable arguments, and returns 0 */
void func_8007F938();
void func_80084040(Obj80085394 *arg0);
void func_8007FCCC(Obj800732FC *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4);
extern volatile s32 D_800895C4; /* fork: volatile */
s32 func_80016278(s32);
extern s32 D_80089744[];
void func_800608C4(Sub8005218C *arg0, s32 *arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8006F2B8(s32 arg0, s32 arg1, s32 arg2, s32 *arg3);

typedef struct Elem80056B58 {
    u32 * __ptr32 ot;
    u8 unk4[0x70];
    DrawBuf buf;
} Elem80056B58;
typedef struct Obj80056B58 {
    s32 cur;
    Elem80056B58 unk4[2];
} Obj80056B58;
typedef struct CardLink {
    u8 pad0[0x2F4];
    s32 rfd;
    s32 wfd;
    volatile u16 rx[4];
    u16 pad304[2];
    volatile u16 tx[4];
} CardLink;
typedef struct CardLinkB {
    u8 pad0[0x2FC];
    volatile u8 rx[8];
    u8 pad304[4];
    u8 tx[8];
} CardLinkB;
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
/* @externs: GTE render paths (fork) */
void func_800507B8();
extern Vec2s D_800896E0;
extern Vec2s D_800896E4;
extern Vec2s D_800896F4;
extern Vec2s D_80089710;
extern Vec2s D_80089720;
extern Vec2s D_80089730;
extern Vec2s D_80089740;
extern SprTex D_800896D4;
extern SprTex D_800896E8;
extern SprTex D_800896F8;
extern SprTex D_80089704;
extern SprTex D_80089714;
extern SprTex D_80089724;
extern SprTex D_80089734;
extern s32 D_800896D0;
extern s32 D_80089758;
extern s32 D_8008975C;
void func_80051B84();
void func_80050D78();
void func_800526C4();
void func_800529D0();
void func_80052D18();
void func_80052238();
void func_8005DFF8();
void func_8001462C();
void func_8005D15C();
extern s32 D_80194734;
#ifdef AC_NATIVE
extern uptr D_80039D34;
#else
extern s32 D_80039D34;
#endif
#ifdef AC_NATIVE
s32 func_80029B70(s32 fd, u8 *buf, s32 len);
#else
void func_80029B70();
#endif
#ifdef AC_NATIVE
s32 func_80029B80(s32 fd, const u8 *buf, s32 len);
#else
void func_80029B80();
#endif
extern CardLink D_80049F90[];
#ifdef AC_NATIVE
s32 func_80012E5C(uptr arg0, uptr arg1, Sub8004F1D4 *arg2, Sub8004F1D4 *arg3, s32 arg4, s32 arg5);
s32 func_800732FC(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, ...);
void *func_8006CA5C(Obj800732FC *arg0, uptr arg1, s32 arg2, s32 arg3);
#else
s32 func_80012E5C();
#endif
extern SprTex D_8008ACEC;
extern s32 D_80089748;
extern s32 D_801A3DA0[];
extern s32 D_801A3D9C[];
void func_8004DF14(void);
void func_80089420();
extern u8 D_80194738;
extern u8 * __ptr32 D_8008A190[][4];
extern SndPrio D_8004208E[];
extern volatile u8 D_8004A28C;
extern volatile u8 D_8004A293;
extern volatile u8 D_8004A298;
extern volatile u16 D_8004A29A;
extern volatile u16 D_8004A29C;
extern volatile u8 D_8004A29F;
extern SVECTOR D_8008A1DC;
extern SprTex D_8008A1E4;
extern SprTex D_8008A1F0;
extern CVECTOR D_8008A1FC;
extern u8 D_8008A200[];
extern s8 D_80089764[];
extern char D_8004AE08[]; /* "LOCK" */
extern s16 D_80194764;
extern s16 D_80194766;
extern u8 D_80148730[];
extern u32 D_80184730[];
extern u32 D_8018C730[];
extern u32 * __ptr32 D_8019D854;
extern u8 D_8019D86E;
extern u8 D_8019D870;
extern u8 * __ptr32 D_8019D8C8;
extern u8 * __ptr32 D_8019D8CC;
extern u32 * __ptr32 D_8019D8D4;
extern u8 D_8019D8EE;
extern u8 D_8019D8F0;
extern u8 * __ptr32 D_8019D948;
extern u8 * __ptr32 D_8019D94C;
extern u8 * __ptr32 D_8019D958;
extern u32 D_801CC0F0[];
extern u16 D_8008A208[];
extern u16 D_8008A20A;
extern u16 D_8008A210[];
extern u16 D_8008A212;
extern Actor * __ptr32 D_8008C85C;
extern SVECTOR * __ptr32 * __ptr32 D_8008C860;
extern Area * __ptr32 D_8008C864;
extern s32 D_8008C868;
extern s32 D_8008C86C;
extern s32 D_8008C870;
extern s32 D_8008C874;
extern s32 D_8008C878;
extern s32 D_8008C87C;
extern s32 D_8008C880;
extern SVECTOR D_8008C884;
extern Actor * __ptr32 D_8008C88C;
extern PieceKind D_8008B908[];
extern s32 D_8008C484;
extern VolleyKind D_8008B938[];
extern s16 D_8008BBB8[][2];
extern BoltKind D_8008B848[];
extern GunKind D_8008A220[];
extern CannonRow D_8008A348[];
extern BurstSpec D_8008A920;
extern SVECTOR D_8008A944;
extern SVECTOR D_8019B496;
extern CVECTOR D_8008A94C;
extern CVECTOR D_8008A950;
extern ModelInfo * __ptr32 D_8019DB6C[];
extern CVECTOR D_8008A914;
extern s32 D_8008A918;
extern s32 D_8008A91C;
void func_8007F9D8();
void func_80087310();
void func_80086D68();
extern MissileKind D_8008BBD8[];
extern HomingKind D_8008BE8C[];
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
void func_800829E4(); /* the velocity projectile's tick (func_80084D98) */
void func_800826BC(); /* the kind-1 velocity projectile's tick (func_80084B44) */
void func_8008792C(); /* the missile's tick (func_80087E08) */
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
s32 func_8006DE94(SVECTOR *base, BoxObj *q);
void func_8001380C(SVECTOR *in, SVECTOR *out, s32 turns); /* in turned about y by turns quarter turns */
void func_80082FC0(); /* the third projectile's tick (func_80084F94) */
s32 func_80073008(void *target, SVECTOR *out); /* the target's aim point: whether it has one */
void func_80084080(); /* the debris tick (func_80085948) */
void func_80083B8C(); /* the second projectile's tick (func_80085244) */
s32 func_800847A8(void *o, SVECTOR *dir, SVECTOR *a, s32 b, s32 c, SVECTOR *out);
extern ShotKind D_8008C044[];
extern u32 * __ptr32 D_8008C848;
extern u32 D_8008C84C;
extern s32 D_8008C850;
extern s32 D_8008C854;
extern s32 D_8008C858;
extern Tmpl80056958 D_800AD1B0[32];
extern u16 D_80031764[][18];
extern void * __ptr32 D_800895CC;
extern CVECTOR D_8008B838[];
extern CVECTOR D_8008C488;
extern SprTex D_8008AA58[];
extern u32 D_80089628;
extern u32 D_8008962C;
extern u32 D_8008963C;
extern u32 D_8008964C;
extern u32 D_8008965C;
extern u32 D_8008966C;
extern u32 D_8008967C;
extern u32 D_8008968C;
extern u32 D_80089690;
extern u32 D_800896B8;
extern u32 D_800896C8;
extern SVECTOR D_800896CC;
extern SprTex D_8008961C;
extern SprTex D_80089630;
extern SprTex D_80089640;
extern SprTex D_80089650;
extern SprTex D_80089660;
extern SprTex D_80089670;
extern SprTex D_80089680;
extern SprTex D_80089610;
extern SprTex D_800896BC;
extern SprTex D_800895E0[];
extern s32 D_80089694[];
extern s32 D_800896A4[];
extern u8 D_80089698[];
extern u8 D_8008969C[];
extern u8 D_800896A0[];
extern s32 D_800896A8[];
extern s32 D_800896AC[];
extern s32 D_800896B0[];
extern s32 D_800896B4[];
extern s16 D_8008C840;
extern s32 D_8008A218;
void func_80088038(); /* a stealable effect tick (func_80088B78) */
extern SndReq D_80042A86[4];
extern Elem8007334C D_80194770[0x20];
extern Elem80056AD0 D_801A4DB4[0x100];
extern s32 D_80048614;
extern u16 D_801C40C8;
extern s16 D_801C40CA;
extern u8 D_801C40D8;
extern u32 D_801C40E0;
extern EffGrow D_8008C3B4[];
extern SVECTOR D_80039C78;
extern Target D_801DC0FC[];
extern RelPair D_8008D190[0x400];
extern void * __ptr32 D_801DC0F0;
extern s32 D_80194730;
void func_80013AFC(s16 arg0, MATRIX *arg1);
extern CVECTOR D_8008C8D0[];
extern CVECTOR D_8008C910[];
extern CVECTOR D_8008C950[];
void func_80058B88(u16 idx, s32 otOfs, u16 mask, s32 extra);
extern MATRIX D_800AD190;
extern SVECTOR D_80041B90;
extern s16 D_80041B9A;
s32 func_8006137C(s32 far, SVECTOR *pos, s32 w, s32 h);
extern SprFrame * __ptr32 D_80089980[];
extern SprOwner D_801C4120[];
void func_80064088(SVECTOR *v, s32 n);
void func_80059D54(s32 n);
void func_8006676C(void);
void func_80065198(ColorObj *o, u16 mask, s32 extra);
void func_800587F4(ColorObj *o, u16 mask, s32 extra);
extern u16 D_80031564[];
extern s32 D_80194734;
extern s16 D_80194740;
extern u8 * __ptr32 gHeapTop;
extern s32 D_80039C70[];
extern u8 D_8008A1C8[];
/* What D_8019B4F8 holds in a two-player mission: each player's record, then the two actors. */
typedef struct MissionPair {
    struct {
        u8 unk0[0xA];
        s16 id;
        u8 unkC[0x20];
    } rec[2];
    Actor actor[2];
} MissionPair;
extern u8 D_801B80C8[];
extern u8 D_80039D2A;
extern u8 D_800411F8;
extern u8 D_80041594;
extern u8 D_80039D00;
extern u8 D_800AD730[];
extern void * __ptr32 D_801C40EC;
extern u8 D_8019B481;
extern volatile u8 D_8004A28D;
extern volatile u8 D_8004A299;
extern volatile s32 gLinkWord8C;
extern volatile s32 gLinkWord98;
extern volatile s32 gLinkWord9C;
extern s32 D_8004A284;
extern volatile u8 D_8004A29E;
extern volatile s32 D_8004A290;
extern volatile s32 D_8004A294;
extern volatile s32 D_8004A2A0;
extern u16 D_8008A21C;
extern s16 D_80194754;
extern s16 D_80194756;
extern s16 D_80194758;
extern s16 D_8019475C;
extern s16 D_8019475E;
extern s16 D_80194760;
extern s32 D_8019476C;
extern s32 D_8008976C[];
extern s32 D_80089774[];
extern DrawBuf * __ptr32 D_8019D95C[];
void func_8005B7AC(long *opz, long sxy0, long sxy1, long sxy2);
void func_8005B7D0(SVECTOR *v0, CVECTOR *rgb, long p);
extern RenderGlobal gRenderGlobal;
extern CVECTOR D_8008C890[];
void func_800552F0(void);
Obj800558A8 *func_800553CC(void);
extern u8 D_8009D190[];
void *func_8001606C(void *heap, s32 size, void *owner, s32 arg3);
void func_8005334C(void *pose, AnimPart *parts);
u16 *func_80053450(u16 *stream, AnimPart *parts, s32 from, s32 to, s32 mask);
void func_8005405C(s16 *anim, s32 time, s32 *frame, s32 *arg3);
void func_800144FC(MATRIX *m, SVECTOR *ang);
void func_80013F5C(SVECTOR *pos, SVECTOR *ang, MATRIX *m, void *work, MATRIX *view);
s32 func_8006D820(s32 area, SVECTOR *pos);
void func_80061F4C(void);
void func_80056B58(void);
void func_80061A44(void);
void func_8005C82C(void);
void func_80060B3C(void);
void func_800567D0(void);
extern MATRIX D_800315B4;
struct ModelInst *func_8005414C(struct ModelInst * __ptr32 *slot, s32 idx, s32 anim, s32 time, s32 blendStep, s32 ovl,
                                s32 ovlTime, SVECTOR *aim);
SndSlot *func_8004D260(s32 id, s32 l, s32 r);
void func_8001604C(u8 *buf, s32 size);
void func_8008196C(void);
s32 func_800125D0(char *buf, s32 n); /* the decimal digits of n: how many */
s32 func_80051E1C(s32 x, s32 y, s32 depth, s32 font, s32 col, char *str);
void func_80052960(s32 x, s32 y, s32 col);
void func_8005267C(s32 x, s32 y, s32 col);
void func_8005C2F4(Area *a, s32 flag, DrawPart **pA, DrawPart **pB, SVECTOR *cam);
void func_80089310(s16 arg0, s16 arg1, s8 arg2);
void func_8007AB4C(Actor *a, WeaponSpec *w, WeaponRow *t);
Marker *func_8007B8CC(Actor *a, WeaponSpec *w, WeaponRow *t, s32 n, s32 arg4, s32 arg5);
extern WeaponRow D_8008A300[];
extern char D_800895D1[]; /* the second byte of the player's file name, "P0\PA00.T" */
extern s32 D_8004A394;
extern u8 * __ptr32 D_8019B488[];
void func_80016678(s32 arg0, char *name);
s32 func_80053008(u8 *data, s32 arg1, s32 arg2, s32 model);
s32 func_800531F8(u8 *data, s32 arg1, s32 part, s32 model, s32 arg4);
extern u8 D_8008A374[][0x14];
extern ActorDef D_8019B4A0[];
s32 func_8005034C(s32 x0, s32 z0, s32 x1, s32 z1, s32 r2, s32 *ox0, s32 *oz0, s32 *ox1, s32 *oz1);
extern Elem80073B74 D_8019B4F8[2];
extern ListPos * __ptr32 D_8019B270[]; /* the walk's listed positions (func_8006CD98) */
extern s16 D_8019B470;
extern SVECTOR D_800895DC; /* passed three times by func_800506A4 */

/* The main loop's (func_8004BF94): the mission block, the player's save, the win counters, the link's report. */
extern MissionState gMission;
extern Obj800781F0 D_8008C490;
extern u8 D_801B40C8[];
extern u8 D_80039CAC;
extern u16 D_80039D08;
extern u16 D_80039D0A[2];
extern u16 D_80039D0E;
extern void * __ptr32 volatile gCdSyncCb; /* D_800895CC, read twice */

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
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
s32 func_80014988(s32 arg0, s32 arg1, s32 arg2);
void func_80014B74(struct Obj800138F0 *arg0, struct Obj800138F0 *arg1, struct Obj800138F0 *arg2);
s32 func_80014DAC(s32 arg0);
s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);
void *func_80015440(u8 *arg0, s32 n, s32 size, s32 (*cmp)(void *, void *, void *), void *arg4);
u16 *func_80015508(u16 *arg0, u16 *arg1, s32 arg2);
s32 func_80015D80(u16 arg0, u16 arg1);
void func_800165E4(u16 arg0, u16 arg1, u32 *arg2);
s32 func_80016A84(s32 arg0);
void func_80016D64(void);
void func_80016E64(void);
void *func_8002A480(void *dst, const void *src, unsigned int n);
void func_8002A4B0(u32 seed);
#endif
#endif /* FDAT203_H */
