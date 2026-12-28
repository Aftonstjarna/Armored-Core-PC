#ifndef FDAT201_H
#define FDAT201_H

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
struct Obj8004DEB0;
struct DrawEnv201;
struct Obj8007C2F0;
struct Elem80081260;
struct Obj8005DCDC;
void func_8004F624(struct Obj8004DEB0 *arg0, s16 arg1, s16 arg2, s16 arg3);
struct Obj8004DEB0 *func_8005D39C(s32 arg0);
void func_800646AC(struct DrawEnv201 *env, SVECTOR *pts, u16 *tex);
void func_8006C554(struct DrawEnv201 *env);
void func_8006C934(struct DrawEnv201 *env);
u16 func_8007C2F0(struct Obj8007C2F0 *arg0, u8 dir);
u8 func_80081260(struct Elem80081260 *arg0);
void func_80083984(struct Obj8005DCDC *arg0);
struct Obj8004DEB0 *func_8008A338(void);
void func_80096178(void);
void func_800AB8D8(void);
void func_800B1980(u8 *arg0, u8 *arg1);
#endif

/* @types */
typedef struct Obj8004DEB0 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    s16 unkC;
    s16 unkE;
    u8 _pad10[0x6];
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x4];
    s32 unk58;
    s32 unk5C;
    s32 unk60;
    u8 _pad64[0x8];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    struct Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    u8 unk84;
    u8 unk85;
    u8 _pad86[0x2];
    u8 unk88;
    u8 unk89;
    u8 unk8A;
    u8 unk8B[6];
    u8 unk91;
    u8 _pad92[0x5];
    u8 unk97;
    struct Obj8004DEB0 * __ptr32 unk98;
    struct Obj8004DEB0 * __ptr32 unk9C;
    u8 _padA0[0x3];
    u8 unkA3;
    u8 unkA4;
    u8 _padA5[0x1];
    u16 unkA6;
    u16 unkA8;
    u8 unkAA;
    u8 unkAB;
    u8 _padAC[0x2];
    s8 unkAE;
    u8 _padAF[0x11];
    s32 unkC0;
    s32 unkC4;
    u8 _padC8[0x8];
} Obj8004DEB0;

typedef struct Sub8004E044 {
    u8 _pad0[0x7E];
    u8 unk7E;
} Sub8004E044;

typedef struct Obj8004E044 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    Sub8004E044 * __ptr32 unk80;
    u8 _pad84[0x14];
    Obj8004DEB0 * __ptr32 unk98;
} Obj8004E044;

typedef struct Obj8004F9D8 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    s16 unk7C;
} Obj8004F9D8;

typedef struct Obj8004FF14 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    u8 unk7C[4];
} Obj8004FF14;

typedef struct Obj800513F0 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
} Obj800513F0;

typedef struct Obj80051C20 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s8 * __ptr32 unk7C;
    s8 * __ptr32 unk80;
} Obj80051C20;

typedef struct Sub8005552C {
    u8 _pad0[0x70];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    u8 _pad78[0x5];
    u8 unk7D;
    u8 _pad7E[0x1E];
    u8 unk9C;
} Sub8005552C;

typedef struct Obj8005552C {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x7A];
    Sub8005552C * __ptr32 unk7C;
    void (* __ptr32 unk80)();
} Obj8005552C;

typedef struct Obj80056FC4 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    u8 * __ptr32 unk80;
} Obj80056FC4;

typedef struct Obj8005DCDC {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x8E];
    u8 * __ptr32 unk90;
    u8 _pad94[0x2];
    u8 unk96;
} Obj8005DCDC;

typedef struct Obj8006AB34 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4D];
    u8 unkC5;
    u8 _padC6[0x2];
    u16 unkC8;
} Obj8006AB34;

typedef struct Obj8006B1E8 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x7A];
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    u8 _pad84[0x4];
    u32 * __ptr32 unk88;
} Obj8006B1E8;

typedef struct Elem8006FE38 {
    u8 _pad0[0xC];
} Elem8006FE38;

typedef struct Sub8006DCEC {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    Elem8006FE38 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x2];
    u16 unk7E;
    u16 unk80;
    u8 _pad82[0x2];
    struct Obj80068A20 * __ptr32 unk84;
} Sub8006DCEC;

typedef struct Obj8006DCEC {
    u8 _pad0[0x98];
    Sub8006DCEC * __ptr32 unk98;
} Obj8006DCEC;

typedef struct Sub8006FE38 {
    u8 _pad0[0x86];
    u8 unk86;
    u8 _pad87[0x5];
    u8 unk8C;
} Sub8006FE38;

typedef struct Obj8006FE38 {
    u8 _pad0[0xC];
    Elem8006FE38 * __ptr32 unkC;
    u8 _pad10[0x38];
    s32 unk48;
    u8 _pad4C[0x30];
    Sub8006FE38 * __ptr32 unk7C;
} Obj8006FE38;

typedef struct Obj800702A8 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    s16 unk80;
    s16 unk82;
} Obj800702A8;

typedef struct Obj80056EF4 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x3];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    s8 unk10;
    u8 _pad11[0x3];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    u8 * __ptr32 unk80;
} Obj80056EF4;

typedef struct Obj800709D4 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s32 unk7C;
    Obj80056EF4 * __ptr32 unk80;
    struct Obj800709D4 * __ptr32 unk84;
    u8 unk88;
    u8 _pad89[0x3];
} Obj800709D4;

typedef struct Obj8007281C {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 unk7C;
    u8 _pad7D[0x3];
} Obj8007281C;

typedef struct Sub80080080 {
    u8 _pad0[0x80];
    s8 unk80;
    u8 _pad81[0xB];
    u8 unk8C;
    u8 unk8D;
} Sub80080080;

typedef struct Obj80080080 {
    u8 _pad0[0x4C];
    s32 unk4C;
    u8 _pad50[0x2C];
    Sub80080080 * __ptr32 unk7C;
} Obj80080080;

typedef struct Elem80081260 {
    u8 unk0;
    u8 unk1;
} Elem80081260;

typedef struct Obj80081BEC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x22];
    u8 unk9A;
    u8 unk9B;
} Obj80081BEC;

typedef struct Obj80090CEC {
    u8 _pad0[0x8A];
    s16 unk8A;
} Obj80090CEC;

typedef struct Obj800A2EB0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xC];
    u16 unk84;
} Obj800A2EB0;

typedef struct Obj800A3D30 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x27];
    u8 unk9F;
} Obj800A3D30;

typedef struct Obj800A5318 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    Obj8004DEB0 * __ptr32 unk80;
} Obj800A5318;

typedef struct Sub800A7A44 {
    u8 _pad0[0x8A];
    s8 unk8A;
} Sub800A7A44;

typedef struct Obj800A7A44 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Sub800A7A44 * __ptr32 unk7C;
} Obj800A7A44;

typedef struct Obj800A8974 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 unk7C;
    u8 _pad7D[0x3];
    u8 unk80;
    u8 unk81;
} Obj800A8974;

typedef struct Obj800B1924 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x7E];
    Obj8004DEB0 * __ptr32 unk80;
    void (* __ptr32 unk84)();
} Obj800B1924;

typedef struct Sub80068A20 {
    s32 unk0;
    s32 unk4;
    u8 unk8;
    u8 _pad9[0x1];
    u8 unkA;
    u8 _padB[0x1];
    s32 unkC;
    u8 unk10;
    u8 _pad11[0x1];
    u8 unk12;
    u8 unk13;
} Sub80068A20;

typedef struct Obj80068A20 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Sub80068A20 unk7C;
    u8 _pad90[0x2];
    s16 unk92;
    s16 unk94;
    u8 unk96;
    u8 _pad97[0x1];
    struct Sub8006DCEC * __ptr32 unk98;
    struct Obj8006FC84 * __ptr32 unk9C;
    s32 unkA0;
    s32 unkA4;
    u8 _padA8[0x22];
    u8 unkCA;
    u8 _padCB[0x1];
} Obj80068A20;

typedef struct Obj8006FC84 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    Elem8006FE38 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u16 unk7C;
    u16 unk7E;
    struct Obj80068A20 * __ptr32 unk80;
} Obj8006FC84;

typedef struct Obj8004DF10 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    void (* __ptr32 unk80)();
    void (* __ptr32 unk84)();
    void (* __ptr32 unk88)();
    void (* __ptr32 unk8C)();
    void (* __ptr32 unk90)();
    void (* __ptr32 unk94)();
    u8 _pad98[0x8];
    Obj8004DEB0 * __ptr32 unkA0;
    Obj8004DEB0 * __ptr32 unkA4;
    u8 _padA8[0x6];
    s8 unkAE;
} Obj8004DF10;

typedef struct Obj80052334 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    s32 unk80;
    u8 _pad84[0x4];
    Obj8004DEB0 * __ptr32 unk88;
    Obj8004DEB0 * __ptr32 unk8C;
    u8 _pad90[0x8];
    s32 unk98;
    s32 unk9C;
    s8 unkA0;
    s8 unkA1;
} Obj80052334;

typedef struct Obj80053C98 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x2F];
    u8 unkA7;
} Obj80053C98;

typedef struct Obj8005D15C {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Obj8005D15C;

typedef struct Obj8005E23C {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    s16 unk84;
    u8 _pad86[0x2];
    u8 * __ptr32 unk88;
    s16 unk8C;
    u8 _pad8E[0x2];
    Obj80056EF4 * __ptr32 unk90;
} Obj8005E23C;

typedef struct Obj8005EAF8 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    Elem8006FE38 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    struct Obj80068A20 * __ptr32 unk7C;
    s16 unk80;
    u8 _pad82[0x2];
} Obj8005EAF8;

typedef struct Obj8007437C {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s32 unk7C;
    s32 unk80;
} Obj8007437C;

typedef struct Obj8007F598 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x14];
    Obj8004DEB0 * __ptr32 unk8C[9];
} Obj8007F598;

typedef struct Obj8007FED0 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
} Obj8007FED0;

typedef struct Obj80081010 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    void * __ptr32 unk7C;
} Obj80081010;

typedef struct Obj80082688 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj800709D4 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    u8 _pad84[0x4];
    u8 unk88;
} Obj80082688;

typedef struct Sub80082688 {
    u8 _pad0[0x7C];
    u8 unk7C;
} Sub80082688;

typedef struct Obj80083894 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    u8 * __ptr32 unk80;
} Obj80083894;

typedef struct Obj80088334 {
    u8 _pad0[0x1];
    s8 unk1;
    u8 _pad2[0x22];
    s16 unk24;
} Obj80088334;

typedef struct Obj8008AF0C {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
} Obj8008AF0C;

typedef struct Obj80095094 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 _pad3[0x2];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
} Obj80095094;

typedef struct Obj800A3088 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj8004DEB0 * __ptr32 unk7C;
    Obj8004DEB0 * __ptr32 unk80;
    s16 unk84;
    s16 unk86;
    u8 _pad88[0x4];
    Obj8004DEB0 * __ptr32 unk8C;
    u8 _pad90[0xF];
    u8 unk9F;
} Obj800A3088;

typedef struct Obj800A3814 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s32 unk7C;
} Obj800A3814;

typedef struct Obj800A7244 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xC];
    s32 unk84;
} Obj800A7244;

typedef struct Obj800ACCC0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    u8 unk7C;
    u8 unk7D;
    u8 _pad7E[0x5];
    u8 unk83;
} Obj800ACCC0;

typedef struct Obj800B26C8 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x1C];
    Obj80056FC4 * __ptr32 unk94;
    u8 unk98;
    u8 unk99;
    u8 _pad9A[0x2];
} Obj800B26C8;

typedef struct Obj800828BC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xC];
    Obj8004DEB0 * __ptr32 unk84;
    Obj8004DEB0 * __ptr32 unk88;
    Obj8004DEB0 * __ptr32 unk8C;
    Obj8004DEB0 * __ptr32 unk90;
    u8 _pad94[0x6]; /* fork: pad split into fields */
    u8 unk9A;
    u8 unk9B;
    u8 unk9C;
    u8 unk9D;
} Obj800828BC;

typedef struct Obj8008E70C {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x10];
    Obj8004DEB0 * __ptr32 unk8C;
    Obj8004DEB0 * __ptr32 unk90;
} Obj8008E70C;

typedef struct Obj800B2584 {
    u8 _pad0[0x7C];
    Obj8004DEB0 * __ptr32 unk7C;
    Obj8004DEB0 * __ptr32 unk80;
    Obj8004DEB0 * __ptr32 unk84;
    Obj8004DEB0 * __ptr32 unk88;
    Obj8004DEB0 * __ptr32 unk8C;
} Obj800B2584;

typedef struct Obj8009A658 {
    u8 _pad0[0x1];
    s8 unk1;
    u8 _pad2[0x22];
    s16 unk24;
} Obj8009A658;

typedef struct Obj8005D9E8 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj80056EF4 * __ptr32 unk7C;
    Obj80056EF4 * __ptr32 unk80;
    Obj80056EF4 * __ptr32 unk84;
    s16 unk88;
    u8 _pad8A[0x2];
    u8 * __ptr32 unk8C;
    u8 _pad90[0x4];
    s16 unk94;
} Obj8005D9E8;

typedef struct Obj80080EB0 {
    u8 _pad0[0x8D];
    u8 unk8D;
} Obj80080EB0;

typedef struct Elem800B3010 {
    s32 unk0;
    u8 _pad4[0xC];
} Elem800B3010;

typedef struct Elem800B3168 {
    u8 * __ptr32 unk0;
    u8 _pad4[0xC];
} Elem800B3168;

typedef struct Obj800B4EBC {
    s32 unk0[16];
    s32 unk40[16];
    s32 unk80[32];
} Obj800B4EBC;

typedef struct Obj80051F24 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xC];
    u8 * __ptr32 unk84;
    s16 unk88;
    u8 _pad8A[0x2];
    Obj80056EF4 * __ptr32 unk8C;
} Obj80051F24;

typedef struct Sub80053AB4 {
    u8 _pad0[0x26];
    u8 unk26;
    u8 _pad27[0x1];
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 unk2B;
} Sub80053AB4;

typedef struct Obj80053AB4 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub80053AB4 unk7C;
} Obj80053AB4;

typedef struct Elem80053AB4 {
    u32 unk0;
    u8 _pad4[0x888];
} Elem80053AB4;

typedef struct Sub8005E040 {
    Obj8004DEB0 * __ptr32 unk0;
    void (* __ptr32 unk4)();
    s16 unk8;
    u8 _padA[0x2];
    u8 * __ptr32 unkC;
    s16 unk10;
    u8 _pad12[0x2];
    Obj80056EF4 * __ptr32 unk14;
} Sub8005E040;

typedef struct Elem8006F708 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
} Elem8006F708;

typedef struct Obj800701D4 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    s16 unk80;
} Obj800701D4;

typedef struct Obj800703D0 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 _pad3[0x2];
    u8 unk5;
    u8 _pad6[0xE];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj80068A20 * __ptr32 unk7C;
} Obj800703D0;

typedef struct Obj800A3EBC {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x24];
    u8 unk9C;
} Obj800A3EBC;

typedef struct Obj800ADC4C {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0xC];
    s16 unk88;
    u8 _pad8A[0x2];
    s32 unk8C;
    u8 * __ptr32 unk90;
    s16 unk94;
    u8 _pad96[0x1];
    u8 unk97;
} Obj800ADC4C;

typedef struct Obj80051138 {
    u8 unk0[4];
    s32 unk4;
    u8 unk8[0x10];
} Obj80051138;

typedef struct Obj80068E14 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x14];
    u8 unk8C;
    u8 unk8D;
    u8 _pad8E[0x2];
    u8 unk90[1];
} Obj80068E14;

typedef struct Obj800B1B08 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x11];
    u8 unk89;
} Obj800B1B08;

typedef struct Elem8008F08C_2C {
    s32 unk0;
    u8 _pad4[0x28];
} Elem8008F08C_2C;

typedef struct Elem8008F08C_30 {
    s32 unk0;
    u8 _pad4[0x2C];
} Elem8008F08C_30;

typedef struct Elem8008F08C_34 {
    s32 unk0;
    u8 _pad4[0x30];
} Elem8008F08C_34;

typedef struct Elem8008F08C_38 {
    s32 unk0;
    u8 _pad4[0x34];
} Elem8008F08C_38;

typedef struct Elem8008F08C_3C {
    s32 unk0;
    u8 _pad4[0x38];
} Elem8008F08C_3C;

typedef struct Elem8008F08C_48 {
    s32 unk0;
    u8 _pad4[0x44];
} Elem8008F08C_48;

typedef struct Elem8008F08C_60 {
    s32 unk0;
    u8 _pad4[0x5C];
} Elem8008F08C_60;

/* @externs */
extern Obj8004DEB0 D_801BC4F8;
Obj8004DEB0 *func_80050078(void (*arg0)());
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj8004F924 *func_8004F924(); /* fork: typed when matched */
void func_8004DF10(Obj8004DF10 *arg0);
void func_8004F294(Obj8004DEB0 *arg0);
struct Obj8004DEB0 *func_8004DCC0(); /* fork: typed when matched */
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj8004FB28 *func_8004FB28(s8 arg0); /* fork: when matched: returns a value (was void) */
void func_8004E0B4(Obj8004E044 *arg0);
Obj8004DEB0 *func_8005C2D0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* fork: when matched: returns a value (was void) */
/* fork: addition (the next 28 lines) */
/* The title menu as its step func_8004E2BC reads it: six items at 0x80 (each with its label task at 0x80), the selected
 * item's task (0x98), the two arrows (0xA0, 0xA4), the selection (0xAE), the slide's direction and step (0xAF, 0xB0). */
typedef struct Item2BC {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x14];
    s16 unk16;
    u8 _pad18[0x5C];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    s16 unk7C;
    u8 _pad7E[0x2];
    struct Item2BC * __ptr32 unk80;
} Item2BC;
typedef struct Obj8004E2BC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    Item2BC * __ptr32 unk80[6];
    Obj8004DEB0 * __ptr32 unk98;
    u8 _pad9C[0x4];
    Obj8004DEB0 * __ptr32 unkA0;
    Obj8004DEB0 * __ptr32 unkA4;
    u8 _padA8[0x6];
    s8 unkAE;
    s8 unkAF;
    u8 unkB0;
} Obj8004E2BC;
void func_8004E2BC(Obj8004E2BC *arg0); /* fork: when matched: pointer type changed */
/* fork: addition (the next 14 lines) */
void func_8004E894();
void func_8004EC24();
void func_8004F588();
void func_8004F7E8();
void func_8004FD3C();
struct Obj8004FB28 *func_8004FC3C(s16 arg0);
void func_8005EE90(u8 arg0);
void func_8005F054(u8 arg0);
void func_8005F1DC(u8 arg0);
void func_8005B024(void);
void func_8008C394(void);
void func_80086E80(void);
Obj8004DEB0 *func_8005CC48(void);
void func_80051450(u16 arg0, u16 arg1);
s16 func_800517C8(void);
void func_8004FA44(Obj8004F9D8 *arg0);
extern u8 D_8004AE88[];
/* fork: addition (the next line) */
/* Returns the task it starts; the count is a halfword and the flag a byte (retail extends and masks them). */
struct Obj8005D8D4 *func_8005D8D4(u8 *arg0, u8 *arg1, s16 arg2, u8 arg3); /* fork: when matched: returns a value (was void), parameter types corrected */
void func_8004FF5C(Obj8004FF14 *arg0);
void func_8004FF14(Obj8004FF14 *arg0);
void func_8004FFF4(Obj8004FF14 *arg0);
u32 *func_80051248(s16 arg0, s16 arg1);
void func_80050944(u32 *arg0);
#ifndef AC_NATIVE
void DrawSync(s32 arg0);
#endif
void func_80051078(u32 *arg0);
void func_800B597C(s32 arg0);
extern s16 D_801A2318;
#ifndef AC_NATIVE
s16 SsVabOpenHead(u32 *arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsVabTransBody(u32 *arg0, s16 arg1);
#endif
#ifndef AC_NATIVE
s16 SsVabTransCompleted(s16 arg0); /* (fork) from void: func_8005D500 tests the result */
#endif
extern s32 D_801A2550;
extern s16 D_801A2554;
extern s16 D_801A2556;
extern s32 D_801A2558;
extern s16 D_801A255C;
extern s16 D_801A255E;
extern s16 D_801A2560;
extern s32 D_801A2564;
extern s32 D_801A2568;
extern s32 D_801A256C;
extern s8 D_801A2570;
extern s32 D_801A2574;
extern s8 D_801A2578;
extern s8 D_801A2579;
#ifndef AC_NATIVE
void EnterCriticalSection(void);
#endif
#ifndef AC_NATIVE
void ExitCriticalSection(void);
#endif
#ifndef AC_NATIVE
void free2(u32 *arg0);
#endif
extern u8 D_800CF37C[];
#ifndef AC_NATIVE
void InitHeap2(u8 *arg0, s32 arg1);
#endif
s32 func_80015C9C(s32 arg0, s32 arg1, Obj800513F0 *arg2);
s32 func_80050FC4(s32 arg0);
void func_80015B78(s32 arg0, Obj800513F0 *arg1, s32 arg2, s32 arg3, void (*arg4)());
void func_80051830(u32 *arg0);
void func_800309A8();
Obj8004DEB0 *func_8005015C(s32 arg0);
void func_800506EC(s32 arg0);
void func_80053988(Obj8004DEB0 *arg0);
extern u8 D_8004B0B0[];
Obj8004DEB0 *func_8005BA2C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6); /* fork: when matched: returns a value (was void) */
Obj80056EF4 *func_8005CB94(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80053A84(Obj8004DEB0 *arg0);
void func_80053AB4(Obj8004DEB0 *arg0);
void func_80055CE0(Obj8004DEB0 *arg0);
extern u8 D_8004B0FC[];
Obj8005E23C *func_8005DED8(Obj8004DEB0 *arg0, void (*arg1)(), u8 *arg2, s16 arg3);
void func_80054258(Obj80052334 *arg0);
void func_800507FC(void);
extern u8 D_8004B120[];
void func_800542F0(); /* fork: when matched: K&R (was a fixed prototype) */
extern u8 D_8004B1BC[];
void func_80054D34(Obj8004DEB0 *arg0);
extern u8 D_8004B22C[];
void func_800551A0(Obj8004DEB0 *arg0);
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj800A2D0C *func_800A2D0C(u8 arg0); /* fork: when matched: returns a value (was void) */
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj800B04BC *func_8004FDF4(void); /* fork: when matched: returns a value (was void) */
extern u8 D_8004B27C[];
s32 func_800685A8(u8 arg0);
/* fork: addition (the next 19 lines) */
/* The memory card file menu's data at 0x7C as its step func_800531B8 reads it: the owner (0), a callback flag (4),
 * a box task (8), the two slots' labels (0xC, 0x10), their card status (0x1C), the cursor (0x24) and the slot (0x28). */
typedef struct Menu531B8 {
    Obj8004DEB0 * __ptr32 unk0;
    s32 unk4;
    Obj8004DEB0 * __ptr32 unk8;
    Obj80056EF4 * __ptr32 unkC;
    Obj80056EF4 * __ptr32 unk10;
    u8 _pad14[0x8];
    s32 stat[2];
    s8 unk24;
    u8 _pad25[0x3];
    u8 unk28;
} Menu531B8;
/* The memory card menu's frame count: its odd frames check card 1, the even ones card 0 (func_800531B8). */
extern s32 D_800B6FC4;
void func_8005571C();
void func_80053924();
void func_80053878();
void func_800531B8(Obj8004DEB0 *arg0);
void func_800557CC(Obj8004DEB0 *arg0);
extern u8 D_8004B298[];
void func_80055940(Obj8004DEB0 *arg0);
extern u8 D_8004B2D0[];
extern u8 D_8004B310[];
void func_8005616C(Obj8004DEB0 *arg0);
void func_800569D8(Obj8004DEB0 *arg0);
void func_80056D48(Obj8004DEB0 *arg0);
void func_80057108(Obj8004DEB0 *arg0);
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
Obj8004DEB0 *func_800AEB30(Obj8004DEB0 *arg0, void (*arg1)()); /* fork: when matched: returns a value (was void) */
#ifndef AC_NATIVE
void exit(s32 arg0);
#endif
void *func_800501BC(s32 arg0);
void func_8005B4B8(Obj8004DEB0 *arg0);
void func_800507F4(void);
extern u8 D_800B7418[];
#ifndef AC_NATIVE
void ClearImage(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
#endif
void func_8005EAE0(Obj8004DEB0 *arg0);
void func_800685E8(void);
#ifndef AC_NATIVE
void StartCARD(void);
#endif
#ifndef AC_NATIVE
void _bu_init(void);
#endif
#ifndef AC_NATIVE
void StopCARD(void);
#endif
void func_80068930(void);
void func_80016EE8(s32 arg0);
s32 func_80068828(void);
extern s32 D_8017E5B4;
extern s32 D_8017E5B8;
extern s32 D_8017E5BC;
extern s32 D_8017E5C0;
#ifndef AC_NATIVE
s32 TestEvent(s32 arg0); /* (fork) from void: func_80068828 tests the result */
#endif
extern s32 D_8017E5C4;
extern s32 D_8017E5C8;
extern s32 D_8017E5CC;
extern s32 D_8017E5D0;
extern u8 D_800B7FC4[];
void func_8006C1B4(Obj8004DEB0 *arg0);
/* fork: addition (the next line) */
/* K&R: retail passes the task (func_8006AFA0), the matched callers nothing. */
#ifdef AC_NATIVE
void func_8006BA08(struct Obj80068A20 *arg0);
#else
void func_8006BA08(); /* fork: when matched: K&R (was a fixed prototype) */
#endif
void func_80068C08(Obj8004DEB0 *arg0);
void func_800695E8(Obj80068A20 *arg0); /* fork: when matched: pointer type changed */
/* fork: addition (the next line) */
void func_80069C80(Obj8004DEB0 *arg0);
void func_800700D8(void);
void func_800701D4(s16 arg0, u8 *arg1, s16 arg2, s16 arg3);
void func_80068FBC();
void func_80070154(void);
void func_80069D40();
void func_8006A2C4(Obj8006AB34 *arg0);
void func_8006A3EC();
/* fork: addition (the next 23 lines) */
/* func_8006A3EC's sample picker, its part at 0x7C: the four grid arrows (0xAC-0xB8) and the two page arrows (0xBC, 0xC0),
   the answer byte (0xC4), the page (0xC5), the column and row (0xC6, 0xC7), the scroll (0xC8) and the mode (0xCA). */
typedef struct Sample7C {
    u8 _pad0[0x30];
    Obj8004DEB0 * __ptr32 unk30;
    Obj8004DEB0 * __ptr32 unk34;
    Obj8004DEB0 * __ptr32 unk38;
    Obj8004DEB0 * __ptr32 unk3C;
    Obj8004DEB0 * __ptr32 unk40;
    Obj8004DEB0 * __ptr32 unk44;
    u8 unk48;
    u8 unk49;
    s8 unk4A;
    s8 unk4B;
    u16 unk4C;
    u8 unk4E;
} Sample7C;
typedef struct Obj8006A3EC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sample7C unk7C;
} Obj8006A3EC;
#ifdef AC_NATIVE
void func_8006C324(struct Obj80068A20 *arg0);
#else
void func_8006C324();
#endif
#ifndef AC_NATIVE
void MoveImage(u8 *, s32, s32);
#endif
extern u8 D_800B8134[];
#ifndef AC_NATIVE
void StoreImage(u8 *arg0, u32 *arg1);
#endif
extern u8 D_800B813C[];
extern Elem8006FE38 D_800B7E5C[];
s32 func_80072788(u8 arg0);
Obj800709D4 *func_80072838(void);
void func_8008651C(void);
void func_80070A44();
/* fork: addition (the next 21 lines) */
/* The garage menu's steps (func_80070A44): its block at 0x7C (the cursor task, the label task at 0x84, the sortie
   answer at 0x89), the preview rectangles and the next steps. */
typedef struct GarageMenu7C {
    u8 * __ptr32 unk0;
    Obj80056EF4 * __ptr32 unk4;
    Obj8004DEB0 * __ptr32 unk8;
    u8 unkC;
    u8 unkD;
} GarageMenu7C;
extern u8 D_8004BD40[];
extern u8 D_8004BD5C[];
extern u8 D_800B858C[];
extern u8 D_800B8594[];
void func_80072448(Obj8004DEB0 *arg0);
void func_800854A8(Obj8004DEB0 *arg0);
void func_80072640(Obj8004DEB0 *arg0);
void func_800722D4(Obj8004DEB0 *arg0);
void func_80083C58(Obj8004DEB0 *arg0);
void func_80072730(Obj8004DEB0 *arg0);
void func_80072134(Obj8004DEB0 *arg0);
void func_80071328();
void func_8007092C(void);
void func_800709D4(Obj800709D4 *arg0);
Obj800A8974 *func_8007C68C(void);
void func_8004EFE8(void);
s32 func_800728D8(Obj800709D4 *arg0);
void func_800728A8(Obj8004DEB0 *arg0);
#ifdef AC_NATIVE
void func_800728F8(struct Obj800709D4 *arg0);
#else
void func_800728F8();
#endif
s32 func_80072958(Obj800709D4 *arg0);
void func_80073740(void);
void func_80073904(void);
#ifdef AC_NATIVE
struct Part78D84;
void func_80075898(struct Part78D84 *arg0);
#else
void func_80075898();
#endif
void func_80078AAC();
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj800804F0 *func_800804F0(Obj8004DEB0 *, s32); /* fork: when matched: returns a value (was void) */
Obj8004DEB0 *func_8007D738(Obj8004DEB0 *arg0, s32 arg1);
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
Obj8004DEB0 *func_8007CFC0(Obj8004DEB0 *, s32); /* fork: when matched: returns a value (was void) */
void func_8007D690(Obj8004DEB0 *arg0);
void func_8007D6E8(Obj8004DEB0 *arg0);
void func_8007D254();
void func_8007C6FC(Obj8004DEB0 *arg0);
void func_8007C7D8();
void func_8007F30C(); /* fork: when matched: K&R (was a fixed prototype) */
void func_8007D840(Obj8004DEB0 *arg0);
void func_8007D934(Obj8004DEB0 *);
extern u8 D_8004C6C4[];
void func_80080BE4(Obj8004DEB0 *arg0);
void func_80080C58(Obj8004DEB0 *arg0);
void func_800807CC(); /* fork: when matched: K&R (was a fixed prototype) */
void func_8008131C(void);
void func_80083894(u8 *arg0, u8 *arg1, s32 arg2);
void func_80081C5C(); /* fork: when matched: K&R (was a fixed prototype) */
void func_80081290(void);
void func_800813A8(); /* fork: when matched: K&R (was a fixed prototype) */
struct Obj80084474 *func_8008405C(Obj8004DEB0 *arg0, void (*arg1)()); /* fork: when matched: returns a value (was void) */
void func_800851FC(Obj8004DEB0 *arg0);
void func_80083FA0(s32 *arg0);
u8 func_80084290(void);
/* fork: addition (the next 3 lines) */
u8 func_800841E8(s32 arg0);
u8 func_8008423C(s32 arg0);
/* Its argument is a halfword: retail sign-extends it. */
s32 func_80085258(s16); /* fork: when matched: parameter types corrected */
void func_80084AE4(Obj8004DEB0 *);
/* fork: addition (the next 28 lines) */
/* The option part screen's menu at 0x7C (func_80084AE4): its owner and the owner's next step, the up and down arrows,
 * the cursor row (0x48) of the rows shown (0x49), the list entry (0x4A) and the pending sound bank (0x4B-0x50). */
typedef struct Menu84AE4 {
    struct Obj8004DEB0 * __ptr32 owner;
    void (* __ptr32 next)();
    struct Obj8004DEB0 * __ptr32 up;
    struct Obj8004DEB0 * __ptr32 down;
    u8 _pad10[0x38];
    u8 cur;
    u8 count;
    u8 entry;
    u8 unk4B;
    u8 unk4C;
    u8 unk4D;
    u8 unk4E;
    u8 unk4F;
    u8 unk50;
} Menu84AE4;
typedef struct Obj84AE4 {
    u8 _pad0[0xC0];
    s32 unkC0;
    u8 _padC4[0x3];
    u8 unkC7;
    u8 unkC8;
    u8 unkC9;
} Obj84AE4;
extern u8 D_800B8A5C[];
extern u8 D_800B8A64[];
Obj8004DEB0 *func_800855CC(Obj8004DEB0 *arg0, void (*arg1)());
void func_80085640(Obj8004DEB0 *);
Obj8004DEB0 *func_80088DE4(); /* fork: typed when matched */
void func_80089250(Obj8004DEB0 *arg0);
void func_800513F0(u16 arg0, u16 arg1, void (*arg2)());
void func_80086E34(u32 *arg0);
extern volatile u8 D_801F37C8;
void func_8008AF0C(void);
void func_8009C964(s32);
void func_8005E92C(void);
extern Obj80088334 * __ptr32 D_801F5094[];
Obj8004DEB0 *func_8008B574(void);
void func_800897D0(Obj8004DEB0 *);
void func_8008A388(Obj8004DEB0 *arg0);
void func_8008B7C8(Obj8004DEB0 *arg0);
extern u8 D_800B8AE0[];
Obj80056EF4 *func_8005CAE0(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8008B8C8(void);
void func_8008B968(Obj8004DEB0 *arg0);
extern u8 D_800B8AEC[];
void func_8008BA68(void);
void func_8008BB08(Obj8004DEB0 *arg0);
void func_8008BC08(void);
extern u8 D_800B8AF8[];
void func_8005D15C(u8 *arg0, s32 arg1, s32 arg2);
extern u8 D_8004CC08[];
void func_8008BD94(void);
extern u8 D_8004CC10[];
void func_8008BEE4(void);
extern volatile s8 D_8019C090; /* fork: volatile: its store stays out of the next call's delay slot (func_8008C348) */
void func_8008C348(u8 *arg0); /* (fork) from void: a load callback, given the buffer */
void func_8008DDA0(Obj8004DEB0 *arg0);
void func_8008EC30(s32 arg0, u8 *arg1);
#ifdef AC_NATIVE
s32 func_8008F08C(u8 arg0, s32 arg1);
#else
s32 func_8008F08C(u8 arg0, u8 arg1);
#endif
extern u8 D_8004CD18[];
void func_8008EE88(u8 *arg0, u8 *arg1);
#ifdef AC_NATIVE
u8 *func_8008EED4(u8 arg0, s32 arg1);
#else
u8 *func_8008EED4(u8 arg0, u8 arg1);
#endif
extern u8 D_8004CD20[];
void func_8009033C(Obj8004DEB0 *arg0);
void func_800903A8(Obj8004DEB0 *arg0);
void func_800903F8(void);
void func_80090BFC(Obj8004DEB0 *arg0);
void func_80090668(void);
void func_800908F8(void);
void func_80090C38(Obj8004DEB0 *arg0);
void func_80051628(void);
void func_80090CEC(Obj8004DEB0 *arg0);
Obj80090CEC *func_8005B648(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_80093A20(Obj8004DEB0 *arg0);
void func_80093BA8(Obj8004DEB0 *arg0);
void func_80093C3C(Obj8004DEB0 *arg0);
void func_80093F38(Obj8004DEB0 *arg0);
void func_8008E880(s32 arg0, u8 *arg1);
extern s32 D_80039CA4;
void func_80094E58(Obj8004DEB0 *arg0);
void func_80094EC0(Obj8004DEB0 *arg0);
extern s8 D_8017F794;
void func_800963A0(u8 *arg0); /* (fork) from void: a load callback, given the buffer */
extern Obj8009A658 * __ptr32 D_80180860[];
void func_80097D24(Obj8004DEB0 *arg0);
void func_80098A58(Obj8004DEB0 *arg0);
Obj80095094 *func_80099E3C(void);
void func_80099F28(Obj8004DEB0 *arg0);
extern u8 D_800B8D00[];
void func_8009A028(void);
void func_8009A0C8(Obj8004DEB0 *arg0);
extern u8 D_800B8D0C[];
void func_8009A1C8(void);
void func_8009A268(Obj8004DEB0 *arg0);
extern u8 D_800B8D18[];
void func_8009A368(void);
extern u8 D_8004CE70[];
void func_8009A4F4(void);
extern u8 D_8004CE78[];
void func_8009A644(void);
extern u8 D_8018E468;
extern u8 D_8018E469;
extern u8 D_8018E46A;
#ifndef AC_NATIVE
void SetBackColor(s32 arg0, s32 arg1, s32 arg2);
#endif
#ifndef AC_NATIVE
void SetGeomOffset(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SetGeomScreen(s32 arg0);
#endif
extern s32 D_80039D14;
void func_800A2F14(Obj8004DEB0 *arg0);
extern u8 D_800BDBBC;
void func_800A448C(s16 arg0, u8 arg1); /* fork: when matched: parameter types corrected */
/* fork: addition (the next 4 lines) */
void func_8009C6DC();
extern s32 D_80041B3C;
extern u8 D_80041B5D;
extern u8 D_80041B5E;
void func_800A304C(Obj8004DEB0 *arg0);
void func_80051450(u16 arg0, u16 arg1);
void func_800A3088(Obj800A3088 *arg0);
void func_80050804(s16 arg0, s16 arg1);
struct Obj80052134 *func_80052134(Obj8004DEB0 *arg0, void (*arg1)()); /* fork: when matched: returns a value (was void) */
void func_800A3EBC(Obj800A3EBC *arg0);
struct Obj8004DEB0 *func_8005CC48(void); /* fork: when matched: returns a value (was void) */
/* fork: addition (the next 31 lines) */
/* func_800810F0's name entry, its part at 0x7C: the owner, the next step, the kind ('A' or 'P', 0x95), the name's length
   (0x96) and the cursor's two bytes (0x9A, 0x9B). */
typedef struct Name7C {
    Obj8004DEB0 * __ptr32 unk0;
    void (* __ptr32 unk4)();
    u8 _pad8[0x11];
    u8 unk19;
    u8 unk1A;
    u8 _pad1B[0x3];
    u8 unk1E;
    u8 unk1F;
} Name7C;
typedef struct Obj800810F0 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Name7C unk7C;
} Obj800810F0;
/* The keyboard steps' own (func_800813A8): the AC name's last pair (D_80031BD4 + 14), the confirm message, the next steps. */
extern u8 D_80031BE2[];
extern u8 D_8004C878[];
void func_800824D0();
void func_80082820(Obj8004DEB0 *arg0);
void func_8008240C();
void func_800810F0(Obj8004DEB0 *arg0, void (*arg1)(), s32 arg2);
void func_800A3FFC(Obj8004DEB0 *arg0);
extern s32 D_8017F434;
#ifndef AC_NATIVE
void StSetRing(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void StSetStream(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
void func_800A4E38(u8 *arg0);
void func_800B4E84(s32 arg0);
#ifdef AC_NATIVE
void func_800B5128(uptr arg0);
#else
void func_800B5128(s32 arg0);
#endif
#ifndef AC_NATIVE
s32 CdControl(s32 arg0, u8 *arg1, s32 arg2);
#endif
#ifndef AC_NATIVE
s32 CdRead2(s32 arg0);
#endif
#ifndef AC_NATIVE
void VSync(s32 arg0);
#endif
s32 func_800A4EAC(void);
void func_800A5118(Obj8004DEB0 *arg0);
void func_8005EB80(s32 arg0);
void func_80074A18(void);
/* fork: addition (the next 9 lines) */
/* Part slots read as arrays (configs/USA/c_syms.fdat201.txt) where retail keeps their address in a register across the
   call that fills them (func_80074A18). */
extern u8 D_80031A5A_a[];
extern u8 D_80031A60_a[];
extern u8 D_80031A63_a[];
extern u8 D_80031A5F_a[];
extern u8 D_80031A5E_a[];
/* func_800740AC's copy of the twelve part slots. */
extern u8 D_8017EE20[];
void func_800A5170(Obj8004DEB0 *arg0);
void func_800A51B8(Obj8004DEB0 *arg0);
extern u8 D_80039CAC;
extern u8 D_80039CAD;
void func_800A5368(void);
void func_800A5414(Obj8004DEB0 *arg0);
void func_800A546C(Obj8004DEB0 *arg0);
void func_800A57F0(Obj8004DEB0 *arg0);
/* fork: addition (the next 61 lines) */
void func_800A5EA4();
/* func_800A57F0's rodata, by name: func_800A7A68 shares the two rectangles. */
extern const char D_8004D29C[];
extern const char D_8004D2BC[];
extern u8 D_8004D2F0[];
extern u8 D_8004D310[];
void func_800A6084();
void func_800A63D4();
void func_800A6B88();
void func_800A7028();
void func_800A6E54();
/* The garage's AC task as func_800744A8 starts it: its owner and caller (0x7C, 0x80), the part model (0x88), the slot
 * (0x97), three parts (0x98-0x9A), the slot bits (0xB0); and its model data from 0x7C (Sub744A8). */
typedef struct Task744A8 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    u8 unk84;
    u8 unk85;
    u8 _pad86[0x2];
    Obj8004DEB0 * __ptr32 unk88;
    u8 _pad8C[0xB];
    u8 unk97;
    u8 unk98;
    u8 unk99;
    u8 unk9A;
    u8 _pad9B[0x13];
    u8 unkAE;
    u8 _padAF[0x1];
    u16 unkB0;
} Task744A8;
typedef struct Sub744A8 {
    u8 _pad0[0xA];
    u8 unkA;
    u8 unkB;
    u8 _padC[0x8];
    s16 unk14;
    s16 unk16;
    s16 unk18;
    u8 unk1A;
    u8 _pad1B[0x5];
    Obj8004DEB0 * __ptr32 unk20;
    u8 unk24;
    u8 unk25;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    u8 _pad2E[0x1];
    u8 unk2F;
    s16 unk30;
} Sub744A8;
Task744A8 *func_800744A8(Obj8004DEB0 *arg0, void (*arg1)(), u8 arg2); /* fork: returns its task; arg2 is u8 (stored to a u8 field) */
/* fork: addition (the next 7 lines) */
void func_80078A38(Obj8004DEB0 *arg0);
extern u8 D_800B83D0[];
extern u8 D_800B843C[];
extern u8 D_80031A59_a[];
extern u8 D_80031A58_a[];
/* D_800B91A8 read unsigned (func_8004E2BC). */
extern u8 D_800B91A8_u;
void func_800A6DA4(Obj8004DEB0 *arg0);
void func_800505F0(s32 arg0, s32 arg1);
void func_800A6580(Obj8004DEB0 *arg0);
void func_800A69AC(Obj8004DEB0 *arg0);
void func_800A6AC4(Obj8004DEB0 *arg0);
void func_800A6B24(Obj8004DEB0 *arg0);
void func_800A6520(Obj8004DEB0 *arg0);
void func_800A6DFC();
extern s32 D_800BDCCC;
extern u8 D_8017F4B1;
extern u8 D_8017F4B2;
extern u8 D_8017F4B8;
extern u8 D_8017F4B9;
extern u8 D_8017F4BA;
extern u8 D_8017F4BB;
extern u8 D_8017F4BC;
extern u8 D_8017F4BD;
extern u8 D_8017F4BE;
extern u8 D_8017F4BF;
void func_800A737C();
void func_800A75A0();
Obj80056EF4 *func_8005D754(s32 arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4);
extern u8 D_800BDCFC[];
void func_800A7808(Obj8004DEB0 *arg0);
extern u8 D_8004D388[];
#ifdef AC_NATIVE
void func_800A7880(Obj8004DEB0 *arg0);
void func_800A6EA0(Obj8004DEB0 *arg0);
void func_800A7908(Obj8004DEB0 *arg0);
void func_800A7990(Obj8004DEB0 *arg0);
#else
void func_800A7880(void);
void func_800A6EA0(); /* fork: when matched: K&R (was a fixed prototype) */
void func_800A7908(void);
void func_800A7990(void);
#endif
u8 func_800A86D0(s32 arg0, s32 arg1, s32 arg2);
/* fork: addition (the next 22 lines) */
/* The link block in the main executable: the read and write handles (0x2F4, 0x2F8), the answer packet (0x2FC) and the
   packet sent (0x308); the packet bytes also go by their own names. */
typedef struct Link9F90 {
    u8 _pad0[0x2F4];
    s32 unk2F4;
    s32 unk2F8;
    volatile u8 unk2FC[0x8];
    u8 _pad304[0x4];
    u8 unk308[0x8];
} Link9F90;
extern Link9F90 D_80049F90[]; /* read as [0], as FDAT_203's CardLink, so the symbol is the base */
extern u8 D_8004A28C;
extern u16 D_8004A28E;
extern u16 D_8004A290;
extern volatile u8 D_8004A293;
extern u8 D_8004A298;
extern u16 D_8004A29A;
extern u16 D_8004A29C;
extern u8 D_8004A29F;
#ifndef AC_NATIVE
s32 GetRCnt(u32 spec);
#endif
void func_800A4EF0();
void func_800A4F1C();
extern s32 D_801BC448;
extern s32 D_801F07E8;
void func_800A8974(Obj800A8974 *arg0);
void func_800A89C0(Obj8004DEB0 *arg0); /* fork: typed when matched */
/* fork: addition (the next 7 lines) */
void func_800A8FFC();
/* The versus setup's task: its stage label at 0x8C (func_800A89C0). */
typedef struct Task89C0 {
    u8 _pad0[0x8C];
    struct Obj80056EF4 * __ptr32 unk8C;
} Task89C0;
extern u8 D_800BDD70[];
void func_80050AF4(s32 arg0, s32 arg1);
extern u8 D_80039CAE;
void func_800A9070(Obj8004DEB0 *arg0);
void func_800A9068(void);
void func_800A90D0(Obj8004DEB0 *arg0);
void func_800A9118();
void func_800A953C(Obj8008E70C *arg0);
void func_800A9740(Obj800ACCC0 *arg0);
void func_800A9AFC();
/* fork: addition (the next 29 lines) */
/* The two-pad versus menu (func_800A9AFC): its cursor (0x7C, of five), the exit answer (0x7E), the stage (0x82) and the
   two arrow tasks (0x84, 0x88); the steps it moves to and their sprites. */
typedef struct VsMenu7C {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 _pad3[0x3];
    u8 unk6;
    u8 _pad7;
    Obj8004DEB0 * __ptr32 unk8;
    Obj8004DEB0 * __ptr32 unkC;
} VsMenu7C;
typedef struct ObjA9AFC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    VsMenu7C unk7C;
} ObjA9AFC;
extern u8 D_800BDD4C[];
extern u8 D_800BDD58[];
/* The second key set (D_800415CC..E2) as an array, so its stores keep their order against task stores. */
extern u16 D_800415CC_a[];
void func_800AE184(void);
void func_800AAC20(u8 slot, Obj8004DEB0 *arg1);
void func_800AB938();
#ifdef AC_PIE
struct Obj800ADC4C *func_800ADC4C(uptr arg0, u8 *arg1, s16 arg2, u8 arg3, u8 arg4);
#else
struct Obj800ADC4C *func_800ADC4C(s32 arg0, u8 *arg1, s16 arg2, u8 arg3, u8 arg4);
#endif
void func_800AD868();
void func_800AA520();
void func_800AB584();
void func_800AB99C(Obj800ACCC0 *arg0);
void func_800ABB10();
void func_800AD780(Obj8004DEB0 *arg0);
#ifndef AC_NATIVE
void SsUtKeyOn(s16 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
#endif
void func_800ACCC0(Obj800ACCC0 *arg0);
void func_800AD198();
void func_800ACC44(Obj8004DEB0 *arg0);
void func_800AD3B4(Obj8004DEB0 *arg0);
void func_800A9614(void);
void func_800AD7FC(Obj8004DEB0 *arg0);
extern s8 D_801A2308;
extern u8 D_801A230B;
void func_800AE370(Obj8004DEB0 *arg0);
/* fork: addition (the next line) */
/* Returns the task it starts (retail keeps it in v0). */
struct Obj800B04BC *func_800B04BC(Obj8004DEB0 *arg0, void (*arg1)()); /* fork: when matched: returns a value (was void) */
void func_800AF470(Obj8004DEB0 *arg0);
void func_800AEBF4(Obj8004DEB0 *arg0);
void func_800AEC84(Obj8004DEB0 *arg0);
void func_800AEF2C();
extern u8 D_800BDE00;
void func_800B0400(u8 *arg0);
void func_800B0048();
/* fork: addition (the next line) */
void func_800B02D0(Obj8004DEB0 *arg0);
void func_800AE838(void);
void func_800B2584(Obj800B2584 *arg0);
void func_800B26C8(Obj800B26C8 *arg0);
#ifndef AC_NATIVE
void ResetCallback(void);
#endif
void func_800B514C(s32 arg0);
void func_800B52DC(); /* fork: when matched: K&R (was a fixed prototype) */
s32 func_800B536C(void);
u32 func_800B549C(void);
s32 func_800B5404(void);
#ifndef AC_NATIVE
void DMACallback(s32 arg0, s32 arg1);
#endif
extern volatile u32 * __ptr32 D_800BE350; /* fork: volatile */
extern u8 D_800B91C4[];
extern u8 D_800B91D0[];
void (*func_8004F2CC(s16 arg0, s16 arg1, s8 arg2))(); /* fork: when matched: parameter types corrected */
void func_8004E044();
extern u8 D_80039CB0;
extern u8 D_8004ADC4[];
u8 func_80096550(void);
/* fork: addition (the next 9 lines) */
/* func_80096550's view of the record at D_801F3750: the count (signed, 0x02) and the flag word at 0x28. */
typedef struct Rec96550 {
    u8 _pad0[0x2];
    s8 unk2;
    u8 _pad3[0x25];
    s32 unk28;
} Rec96550;
/* The record as a struct global (configs/USA/c_syms.fdat201.txt), so its fields share one base register. */
extern Rec96550 D_801F3750_rec;
Obj8005E23C *func_8005E23C(Obj8004DEB0 *arg0, void (*arg1)(), u8 *arg2, s16 arg3);
void func_8004E13C();
extern u8 D_800B6EA0[];
void func_8004E18C(Obj8004F9D8 *arg0);
extern s16 D_800B8E64[];
extern s16 D_800B8E66;
extern s16 D_800B8E68;
extern s16 D_800B8E6A;
extern s16 D_800B8E6C;
extern s16 D_800B8E6E;
extern s16 D_800B8E70;
extern s16 D_800B8E72;
extern s16 D_800B8E74;
void func_8004F1C8(Obj8004DEB0 *arg0);
void func_8004FAC4();
void func_8004FD4C(Obj8004DEB0 *arg0);
extern Obj8004DEB0 D_801A25E8[];
extern s32 D_801A2654;
extern u8 D_80048661;
extern s16 D_801BC454;
extern s16 D_801BC456;
extern s32 D_801BC458;
extern s32 D_801BC45C;
extern s32 D_801BC460;
extern s32 D_801BC464;
extern s32 D_801BC468;
extern s32 D_801BC46C;
extern s8 D_801BC470;
extern s8 D_801BC471;
extern s8 D_801BC472;
extern s8 D_801BC473;
extern s8 D_801BC474;
#ifndef AC_NATIVE
void SsSetMVol(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsUtSetReverbType(s32 arg0);
#endif
#ifndef AC_NATIVE
void SsUtSetReverbDepth(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsSetRVol(s32 arg0, s32 arg1);
#endif
void func_800228E4(void);
void func_80015A48();
#ifndef AC_NATIVE
s32 CdRead(s32 arg0, u32 *arg1, s32 arg2);
#endif
#ifndef AC_NATIVE
s32 CdReadSync(s32 arg0, u8 *arg1);
#endif
extern u8 D_800B6F1C[];
void func_80051C20();
extern u8 D_800B6F04[];
void func_80051DCC();
extern u8 D_8004AF88[];
extern u8 D_8004AF94[];
extern u8 D_8004AFA0[];
extern u8 D_8004AFAC[];
/* fork: addition (the next line) */
void func_80056034();
extern u8 D_8004AFB8[];
extern u8 D_800B6EF8[];
Obj8004DEB0 *func_8005D80C(s16 arg0, u8 *arg1, s8 arg2, s16 arg3, s32 arg4, s16 arg5);
void func_80051D38(s8 *arg0);
void func_8005252C(Obj8004DEB0 *arg0); /* fork: typed when matched */
/* fork: addition (the next 8 lines) */
void func_80052BD0(Obj8004DEB0 *arg0);
/* The mission report's text: the credits (D_8017E448) and seven numbers, four bytes each (func_8005252C). */
extern u8 D_8017E448[];
extern u8 D_8017E454[][4];
extern u16 D_80041B40;
extern u16 D_80041B44;
s16 func_800B1ED0(void);
u8 func_800B203C(void);
void func_80053008(Obj80052334 *arg0);
void func_800530A0(Obj80052334 *arg0);
extern u8 D_8004B02C[];
extern u8 D_8004B034[];
extern u8 D_800B6F10[];
void func_80051B8C(s8 *arg0);
void func_800531A8(Obj80052334 *arg0);
void func_80052334(Obj80052334 *arg0);
void func_800A38CC();
/* fork: addition (the next 3 lines) */
void func_800A39D8(Obj8004DEB0 *arg0);
/* The title menu cursor bar sprite. */
extern u8 D_800BDC44[];
s32 func_800684A0(u8 arg0);
void func_80053A20(Obj8004DEB0 *arg0);
extern u16 D_801A257C;
void func_80053DB4();
void func_80054CD0();
void func_80054D44();
void func_8005513C();
void func_800551B0();
void func_80055950();
/* fork: addition (the next line) */
/* Returns the task it starts; the part and box are halfwords (retail extends them). */
struct Obj80051DF0 *func_80051DF0(Obj8004DEB0 *arg0, void (*arg1)(), u8 *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7); /* fork: when matched: returns a value (was void), parameter types corrected */
extern u8 D_8004B2E8[];
void func_800549D0(Obj80052334 *arg0);
void func_80056974();
void func_800569E8(Obj8004DEB0 *arg0);
void func_80056CE4();
void func_80056D58(Obj8004DEB0 *arg0);
extern u8 D_800B6FB8[];
void func_80056FC4();
void func_800570A8();
extern Obj8005D15C D_800B7400;
void func_800514AC(s32 arg0);
void func_8005D430();
extern u8 D_800B7420[];
extern u8 D_800B7428[];
extern u8 D_800B7430[];
extern u8 D_800B7438[];
extern u8 D_800B7440[];
extern u8 D_800B7448[];
void func_8005E318(Obj8005E23C *arg0);
extern Elem8006FE38 D_800B70B8[];
extern u8 D_80031A59;
s32 func_8007AA04(s32 arg0);
#ifndef AC_NATIVE
s32 OpenEvent(u32 arg0, s32 arg1, s32 arg2, s32 arg3);
#endif
#ifndef AC_NATIVE
s32 EnableEvent(s32 arg0);
#endif
s32 func_80029AD0(s32 arg0);
void func_80068BC0();
Sub8006DCEC *func_8006FA74(struct Obj80068A20 *arg0);
Obj8006FC84 *func_8006FC84(struct Obj80068A20 *arg0);
void func_8006F964(void);
void func_8006F9EC(void);
void func_8006FC04(void);
void func_8006FDA0(struct Obj80068A20 *arg0);
void func_800703D0(Obj80068A20 *arg0);
void func_8006FF90(struct Obj80068A20 *arg0);
extern s8 D_800B7E4A;
extern s8 D_800B7E49;
extern s8 D_800B7E48;
/* fork: addition (the next 5 lines) */
/* func_8006BA08's views: the paint colour D_800B7E48 as bytes, the two blink colours at D_800B7E54 and D_800B7E58, the
 * matrices at D_800B8DC4 (the eleventh, 0x140 on, is the cursor's), and the two CLUT rectangles. */
extern u8 D_800B7E48_u[];
extern u8 D_800B7E54_u[];
extern u8 D_800B7E58_u[];
void func_8005DD38(s16 arg0, s16 arg1, s16 arg2);
void func_8005DE08(s16 arg0, s16 arg1, s16 arg2);
extern u8 D_800B7FCC[];
extern u8 D_800B7FD4[];
void func_8006BF84(s32 arg0);
void func_80069528();
void func_8006AF58();
extern Elem8006FE38 D_800B7FA0[];
s32 func_8006C4C0(Sub80068A20 *arg0, s16 arg1, s16 arg2);
u8 *func_8006F2CC(Obj80068A20 *arg0, u8 *arg1, s32 arg2);
extern Elem8006FE38 D_800B8144[];
void func_8006F708(Obj8005EAF8 *arg0);
extern Elem8006FE38 D_800B8150[];
extern Elem8006FE38 D_800B8168[];
extern Elem8006FE38 D_800B8174[];
void func_8006FB20(Sub8006DCEC *arg0);
extern Elem8006FE38 D_800B7EBC[];
extern Elem8006FE38 D_800B7EB0[];
extern Elem8006FE38 D_800B7EC8[];
extern Elem8006FE38 D_800B7ED4[];
extern Elem8006FE38 D_800B8180[];
void func_8006FD24(Obj8006FC84 *arg0); /* fork: typed when matched */
extern Elem8006FE38 D_800B818C[];
void func_8006FE38();
extern Elem8006FE38 D_800B81B0[];
void func_8007002C();
extern Elem8006FE38 D_800B81EC[];
void func_800703A4();
extern Elem8006FE38 D_800B7FB8[];
void func_8005D71C(void);
void func_80070834(void);
void func_800866FC(void);
void func_80096230(void);
extern s8 D_80041B10;
void func_800866A8(void);
extern s8 D_800411F8;
extern u8 D_80039C5D;
extern u8 D_80039CAA;
void func_80072398(Obj8004DEB0 *arg0);
void func_8007250C(Obj8004DEB0 *arg0);
void func_800726D8(Obj8004DEB0 *arg0);
extern u8 D_800B83AC[];
void func_8007281C(Obj8007281C *arg0);
extern u8 D_80031A5C;
extern u8 D_80031A5E;
extern u8 D_80031A5F;
extern u8 D_80031A60;
extern u8 D_80031A61;
void func_8007440C();
extern s16 D_800B9088;
extern s16 D_800B908E;
extern s16 D_800B9094;
void func_8007437C(s32 arg0, s32 arg1);
void func_8007AD64();
/* fork: addition (the next 19 lines) */
/* The garage preview's step (func_8007AD64): its slot index (0x92) and that slot's part (0xA6); the two preview draw
   environments and the warning sprites (missing part, overweight, arms overload, legs overload). */
typedef struct ObjAD64 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x1A];
    u16 unk92;
    u8 _pad94[0x12];
    u16 unkA6;
} ObjAD64;
extern struct DrawEnvPsx D_801BD018;
extern struct DrawEnvPsx D_801D6470;
extern u8 D_800B840C[];
extern u8 D_800B8418[];
extern u8 D_800B8424[];
extern u8 D_800B8430[];
void func_8007B850();
/* The second back weapon read as a volatile byte: func_8007AD64 reads it and drops the value. */
extern volatile u8 D_80031A5F_v;
void func_8007BC58(Obj8004DEB0 *arg0);
Obj800709D4 *func_80070890(u8 arg0);
void func_8007FFEC(Obj8004DEB0 *arg0);
extern u8 D_8004C498[];
extern u8 D_8004C4A8[];
extern u8 D_800B8454[];
extern u8 D_800B8460[];
void func_8007CC58(Obj8004DEB0 *arg0);
void func_8007CD7C(Obj8004DEB0 *arg0);
void func_8007CE70(Obj8004DEB0 *arg0);
void func_8007CF64(Obj8004DEB0 *arg0);
void func_8007FED0(Obj8004DEB0 *arg0);
extern u8 D_800B8478[];
void func_8007DEB4(Obj8004DEB0 *arg0);
/* fork: addition (the next 19 lines) */
/* func_8007DFF0's part screen: the part's kind (0x85), two letters (0x86, 0x87) and its sprites and placers (0x8C-0xAC). */
typedef struct Obj8007DFF0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xD];
    u8 unk85;
    u8 unk86;
    u8 unk87;
    u8 _pad88[0x4];
    Obj80056EF4 * __ptr32 unk8C;
    Obj80056EF4 * __ptr32 unk90;
    Obj80056EF4 * __ptr32 unk94;
    Obj80056EF4 * __ptr32 unk98;
    Obj8004DEB0 * __ptr32 unk9C;
    Obj8004DEB0 * __ptr32 unkA0;
    Obj8004DEB0 * __ptr32 unkA4;
    Obj8004DEB0 * __ptr32 unkA8;
    Obj8004DEB0 * __ptr32 unkAC;
} Obj8007DFF0;
void func_8007DFF0(); /* fork: when matched: K&R (was a fixed prototype) */
/* fork: addition (the next 25 lines) */
Obj8004DEB0 *func_8007F7B0();
Obj8004DEB0 *func_8007FB44();
Obj8004DEB0 *func_8007F2A8(void *arg0);
void func_8007E450();
extern u8 D_800B8484[];
extern u8 D_800B83DC[];
extern u8 D_800B83E8[];
extern u8 D_800B8490[];
extern u8 D_800B849C[];
extern u8 D_800B84A8[];
extern u8 D_800B84B4[];
extern u8 D_800B84C0[];
extern u8 D_800B84CC[];
extern u8 * __ptr32 D_800B85BC;
extern u8 * __ptr32 D_800B85C0;
extern u8 * __ptr32 D_800B85C4;
extern u8 * __ptr32 D_800B85C8;
extern u8 * __ptr32 D_800B85CC[]; /* the digit strings "0".."9" */
void func_8007F598();
extern u8 * __ptr32 D_800B824C;
extern u8 * __ptr32 D_800B8250;
extern u8 * __ptr32 D_800B8254;
extern u8 * __ptr32 D_800B8258;
/* The part counts as the part screen keeps them (func_8007DFF0 copies D_80031A64 here). */
extern u8 D_801BCDE8[4][4][3] AC_PS1_ALIGN(4);
void func_8005D2DC(u8 *arg0, s32 arg1, s32 arg2);
extern u8 D_8004C4B4[];
extern u8 D_8004C63C[];
void func_8007F6C0(Obj8004DEB0 *arg0);
void func_8007F758(Obj8004DEB0 *arg0);
extern u8 D_800B846C[];
void func_8007FF64(Obj8007FED0 *arg0);
void func_80080080();
void func_80081010(Sub80080080 *arg0);
extern u8 D_800B84FC[];
extern u8 D_800B8508[];
extern u8 D_800B8514[];
extern u8 D_800B8520[];
extern u8 D_800B852C[];
extern u8 D_800B8538[];
extern u8 D_800B8544[];
void func_80080D60(Obj8004DEB0 *arg0);
void func_80080DF8(Obj8004DEB0 *arg0);
extern u8 D_8004C6DC[];
extern u8 D_80031A58;
extern u8 D_80031A5A;
extern u8 D_80031A5B;
extern u8 D_80031A63;
extern u8 D_80039CA2;
extern u8 D_80039CA3;
void func_800810C0();
void func_80081BEC();
void func_80082688(Obj80082688 *arg0);
void func_800827B0();
void func_800828BC(Obj800828BC *arg0);
void func_8008382C();
void func_80083958();
extern u8 D_800B8550[];
void func_80083A28(Obj80081010 *arg0);
s32 func_800842D4();
void func_80083D48(Obj8004DEB0 *arg0);
void func_80083DF0(Obj8004DEB0 *arg0);
void func_800843A8(void);
void func_80083E98(Obj8004DEB0 *arg0);
void func_80083F40();
void func_80084038();
extern u8 D_800B8580[];
void func_8008556C();
void func_800863F4(Obj8004DEB0 *arg0);
void func_8008648C(Obj80082688 *arg0);
extern u8 D_8004CB60[];
extern u8 D_8004CB6C[];
extern u8 D_8004CB7C[];
extern u8 D_8004CB88[];
extern u8 D_8004CB98[];
extern u8 D_8004CBA4[];
extern u8 D_8004CBB4[];
extern u8 D_800B83C4[];
void func_800885DC(Obj8004DEB0 *arg0);
void func_8008AFA8(void);
void func_8008B568(Obj8004DEB0 *arg0);
Obj80056EF4 *func_8008BC58(void);
void func_8008BD9C(Obj8004DEB0 *arg0);
Obj80056EF4 *func_8008BDA8(void);
void func_8008BEEC(Obj8004DEB0 *arg0);
void func_8008BEF8(void);
void func_8008BFA8(Obj8004DEB0 *arg0);
void func_8008BFB4(void);
void func_8008C07C(Obj8004DEB0 *arg0);
void func_8008AF9C(Obj8004DEB0 *arg0);
void func_80088730(Obj8004DEB0 *arg0);
void func_8008A418(Obj8004DEB0 *arg0);
void func_8008B610(void);
extern u8 D_8004CBD4[];
extern u8 D_8004CBE4[];
extern u8 D_800B8A98[];
extern s8 D_801F3751;
void func_8008A4BC();
void func_8008AF94();
extern u8 D_800B8AD4[];
void func_8008B094(Obj8004DEB0 *arg0); /* fork: typed when matched */
/* fork: addition (the next 4 lines) */
extern s32 D_800B8A6C;
/* D_801F37CA[0] as a plain s8: func_8008B094 updates it at a direct address. */
extern s8 D_801F37CA_0;
extern s32 D_800B8A70;
extern u8 D_800B8A80[];
extern s8 D_801F37C9[];
extern s8 D_801F37CA[];
void func_8008B5FC();
extern u8 D_800B8A8C[];
void func_8008B698(Obj8008AF0C *arg0);
extern u8 D_800B8AA4[];
void func_8008B85C();
void func_8008B9FC();
void func_8008BB9C();
void func_8008BFA0();
void func_8008C074();
Obj8004DEB0 *func_8008C3EC(); /* fork: typed when matched */
void func_8008D560();
/* fork: addition (the next 3 lines) */
void func_8009504C(Obj8004DEB0 *arg0);
void func_800953A0(Obj8004DEB0 *arg0);
void func_8008DCB0(Obj8004DEB0 *arg0);
void func_80095130(void);
void func_800951B0();
extern Obj8004DEB0 * __ptr32 D_8019C14C[];
extern Obj8004DEB0 * __ptr32 D_8019C150[];
extern Obj8004DEB0 * __ptr32 D_8019C170[];
extern Obj8004DEB0 * __ptr32 D_8019C174[];
void func_8008DD50();
void func_8008E260();
void func_800953AC(void);
void func_8009544C();
extern Obj8004DEB0 * __ptr32 D_8019C154[];
extern Obj8004DEB0 * __ptr32 D_8019C158[];
extern Obj8004DEB0 * __ptr32 D_8019C15C[];
extern Obj8004DEB0 * __ptr32 D_8019C160[];
extern Obj8004DEB0 * __ptr32 D_8019C178[];
extern Obj8004DEB0 * __ptr32 D_8019C17C[];
extern Obj8004DEB0 * __ptr32 D_8019C180[];
extern Obj8004DEB0 * __ptr32 D_8019C184[];
void func_8008CD38();
void func_8005B12C();
void func_8008D8AC();
void func_80095094(void);
void func_80095124(Obj8004DEB0 *arg0);
void func_8008DF6C();
extern s8 D_8019C094;
void func_8008F3B4();
extern u8 D_801A2309; /* fork: was s8 */
extern u8 D_801A230A; /* fork: was s8 */
extern u8 D_801A230C; /* fork: was s8 */
extern s8 D_801A230D;
extern s8 D_801A230E;
extern u8 * __ptr32 D_801A2310;
extern void (* __ptr32 D_801A2314)();
extern u8 D_800B8C98[];
void func_8008C1F8(void);
void func_800AE30C();
void func_80093FC8(Obj8004DEB0 *arg0);
void func_80095F58(void);
extern u8 D_8004CE18[];
extern u8 D_8004CE24[];
extern u8 D_800B8BCC[];
extern s8 D_8019C091;
void func_800940A4();
extern u8 D_800B8CBC[];
void func_8009511C();
extern u8 D_800B8B84[];
extern s16 D_8019C0EA; /* fork: scalar (was an array) */
/* fork: addition (the next line) */
extern s16 D_8019C0EE;
extern s16 D_8019C104; /* fork: scalar (was an array) */
/* fork: addition (the next line) */
extern s16 D_8019C106;
extern u8 D_800B8BC0[];
void func_80095824();
extern u8 D_800B8BD8[];
void func_80095FE0(Obj8008AF0C *arg0);
void func_8009972C(void);
void func_800997BC(Obj8004DEB0 *arg0);
void func_80097CD4();
void func_800989FC();
extern u8 D_800B8CF4[];
void func_800997B4();
extern s8 D_8017F795[];
extern s8 D_8017F796[];
extern u8 D_800B8CDC[];
void func_800998B4(Obj8004DEB0 *arg0); /* fork: typed when matched */
extern u8 D_800B8CE8[];
void func_80099EC4();
void func_80099FBC();
void func_8009A15C();
void func_8009A2FC();
void func_8009A700();
void func_8009A7D4();
void func_800A2EB0();
void func_800A2FE0();
void func_800A310C();
Obj8004DEB0 *func_800A4340(s32 arg0);
Obj8004DEB0 *func_800A4408(void);
void func_800A3564();
extern u8 D_800BDC50[];
void func_800A38A8();
void func_800689E0(void);
void func_800A3F90();
void func_800A407C(Obj8004DEB0 *arg0);
extern u8 D_800BDC5C[];
void func_800A40FC(Obj8004DEB0 *arg0);
void func_800A4198(Obj8004DEB0 *arg0);
void func_80086EC8(void);
void func_8008C3DC(void);
void func_8009646C(void);
extern s8 D_80039CAF;
extern s32 D_80048608;
extern s32 D_8004860C;
void func_8005AE8C(void);
void func_8005B2CC(void);
void func_800A4FFC(Obj8004DEB0 *arg0);
void func_800AE7A4(void);
extern s16 D_80039CA0;
void func_800A503C();
void func_800A88F8();
void func_800A5F90();
void func_800A6174(Obj8004DEB0 *arg0);
void func_800A621C(Obj8004DEB0 *arg0);
void func_800A62C4(Obj8004DEB0 *arg0);
void func_800A636C();
void func_800A6494(Obj8004DEB0 *arg0);
void func_800A6D24(Obj8004DEB0 *arg0);
void func_800A6664();
void func_800A8560(u8 *arg0);
extern u8 D_8004D344[];
extern u8 D_8004D350[];
extern u8 D_800BDCD8[];
void func_800A7244(Obj800A7244 *arg0);
Obj8004DEB0 *func_800500EC(void (*arg0)(), Obj8004DEB0 *arg1);
/* fork: addition (the next 11 lines) */
/* The garage AC model task (func_800744A8's) as func_80072958 builds into it: the weapon arm at 0x88, the slot kind at 0x94. */
typedef struct AcTask72958 {
    u8 _pad0[0x84];
    u8 unk84;
    u8 unk85;
    u8 _pad86[0x2];
    Obj8004DEB0 * __ptr32 unk88;
    Obj8004DEB0 * __ptr32 unk8C;
    u8 _pad90[0x4];
    u16 unk94;
} AcTask72958;
Obj8004DEB0 *func_80072C80(); /* fork: when matched: returns a value (was void), K&R (was a fixed prototype) */
/* fork: addition (the next line) */
void func_800736F0(Obj8004DEB0 *arg0);
extern u8 D_8004D358[];
void func_800A730C();
void func_800A74B4(Obj8004DEB0 *arg0);
extern u8 D_8004D370[];
void func_800A7550();
void func_800A779C(Obj8004DEB0 *arg0);
void func_800A7A68();
/* fork: addition (the next 24 lines) */
/* The link exchange's two 0xAF0-byte packets as word pointers (configs/USA/c_syms.fdat201.txt): the other side's
   (D_801BC448) and this side's (D_801F07E8), func_800A7A68 packing the AC, its colours, emblem and settings into them. */
extern s32 * __ptr32 D_801BC448_p;
extern s32 * __ptr32 D_801F07E8_p;
extern u8 D_800BDD14[];
extern u8 D_800BDD1C[];
extern struct RECT D_800BDD24;
extern struct RECT D_800BDD2C;
/* The other side's twelve parts and the five kept aside while its model is built (func_800A7A68). */
extern u8 D_8017F498[];
extern u8 D_8017F499;
extern u8 D_8017F49A;
extern u8 D_8017F49B;
extern u8 D_8017F49C;
extern u8 D_8017F49D;
extern u8 D_8017F49E;
extern u8 D_8017F49F;
extern u8 D_8017F4A3;
extern u8 D_8017F4A4[];
/* D_800411F8 as an array, read as [0] so its load stays behind the packet stores (func_800A7A68). */
extern u8 D_800411F8_a[];
u8 func_800A869C(s32 arg0);
void func_800A7928();
void func_80073DDC(void);
void func_800A7A44(Obj800A7A44 *arg0);
extern u8 D_800BDCE4[];
void func_800A85F4(Obj80056FC4 *arg0);
extern u8 D_80039D2A;
extern u8 D_80041594;
void func_800AC874(Obj8004DEB0 *arg0);
void func_800AC7E8(Obj8004DEB0 *arg0);
void func_800AC9E4(Obj8004DEB0 *arg0);
void func_800ACA8C(Obj8004DEB0 *arg0);
void func_800ACB34(Obj8004DEB0 *arg0);
void func_800ACBDC(Obj8004DEB0 *arg0);
/* fork: addition (the next line) */
/* Halfword arguments: retail sign-extends them. */
void func_800ADB40(u8 *arg0, s16 arg1, s16 arg2, s16 arg3); /* fork: when matched: parameter types corrected */
extern u8 D_8004D51C[];
extern u8 D_8004D528[];
extern u8 D_800BDD34[];
void func_800ACDBC();
void func_800AD4F8();
void func_800AE418();
void func_800AEA40(Obj80056FC4 *arg0);
extern u8 D_800BDDE8[];
void func_800AEB0C(Obj80056FC4 *arg0);
void func_800AE99C(u8 *arg0);
void func_800AEEDC(Obj8004DEB0 *arg0);
extern u8 D_8004D844[];
extern u8 D_8004D854[];
extern u8 D_8004D860[];
extern u8 D_8004D870[];
extern u8 D_8004D87C[];
extern u8 D_8004D88C[];
extern u8 D_800BDDDC[];
void func_800AF410(Obj8004DEB0 *arg0);
void func_800AF548(Obj8004DEB0 *arg0);
extern u8 D_80048660;
void func_800AF658(Obj8004DEB0 *arg0);
void func_800AEA64(u8 *arg0, s16 arg1);
extern u8 D_8004D8B8[];
extern u8 D_8004D8C0[];
void func_800AF740();
/* fork: addition (the next line) */
void func_800AFA00(Obj8004DEB0 *arg0);
extern u8 D_80048663;
void func_800AFAD8(Obj8004DEB0 *arg0);
extern u8 D_8004D8C8[];
extern u8 D_8004D8D4[];
extern u8 D_8004D8E0[];
void func_800AFBFC();
#ifndef AC_NATIVE
void SsSeqSetVol(s16 arg0, s32 arg1, s32 arg2);
#endif
extern u8 D_80048662;
void func_800B03A4(Obj8004DEB0 *arg0);
void func_800B04A0(Obj800702A8 *arg0);
extern u8 D_800BDE0C[];
void func_800B1A44(Obj80056FC4 *arg0);
extern u8 D_800BDDF4[];
extern u8 D_80048664;
void func_800B1B08(Obj800B1B08 *arg0);
void func_800B2018(Obj80056FC4 *arg0);
extern u8 D_800BDEF0[];
Obj80056FC4 * func_800B1F74(u8 *arg0);
void func_800B27A0(Obj800B26C8 *arg0);
extern u8 D_800BDEE4[];
void func_800B2AC4();
void func_800B3010(Obj800B26C8 *arg0);
extern u8 D_800B73E8[];
extern u8 D_800B73F4[];
/* fork: addition (the next 13 lines) */
/* A part's name as code ranges: up to eight single codes (0xFFFF = none, the first and fifth always there), then the
 * first and last code of a run (func_800829F4). */
typedef struct Name10 {
    u16 w[10];
} Name10;
extern Name10 D_800B8628[];
/* The name's text lines, 18 SJIS characters, '>' and 0 each (func_800829F4). */
typedef struct Line38 {
    u8 c[0x24];
    u8 end;
    u8 nul;
} Line38;
extern Line38 D_8017EF9C[];
void func_800829F4(Obj800828BC *arg0);
extern u8 D_800B91AC[];
extern u8 D_800B91B8[];
extern u8 D_800B91DC[];
extern u8 D_800B91E8[];
void func_80082E90();
/* fork: addition (the next 26 lines) */
/* The part-name list box (func_80082E90), its part at 0x7C: the four arrow tasks (0x84, 0x88, 0x8C, 0x90), the name's
   kind and length (0x95, 0x96), the line count (0x97), the last line's width (0x98), the top line (0x99, by eights)
   and the cursor's column and row (0x9C, 0x9D). */
typedef struct NameList7C {
    u8 _pad0[0x8];
    Obj8004DEB0 * __ptr32 unk8;
    Obj8004DEB0 * __ptr32 unkC;
    Obj8004DEB0 * __ptr32 unk10;
    Obj8004DEB0 * __ptr32 unk14;
    u8 _pad18[0x1];
    u8 unk19;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 unk1D;
    u8 _pad1E[0x2];
    u8 unk20;
    u8 unk21;
} NameList7C;
typedef struct Obj80082E90 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    NameList7C unk7C;
} Obj80082E90;
void func_80083790(Obj8004DEB0 *arg0);
void func_8008E7E0(Obj8004DEB0 *arg0);
extern u8 D_8004DB68[];
extern u8 D_8004DB70[];
extern u8 D_8004DB78[];
extern u8 D_800BDEC0[];
extern u8 D_800BDECC[];
extern u8 D_800BDBF0[];
void func_8006F55C(Sub8006DCEC *arg0, Obj8006FC84 *arg1);
void func_8006F220(Obj80068A20 *arg0);
extern u8 D_800B8D3C[];
void func_8009A6F0(Obj8004DEB0 *arg0);
extern u8 D_800B8B58[];
void func_8008BF90(Obj8008AF0C *arg0);
extern s32 D_801BC478[];
extern s32 D_801F36D0[];
void func_80050B9C();
extern u8 D_8004B1E8[];
extern u8 D_8004B258[];
extern u8 D_8004B26C[];
void func_800537E0(Obj80052334 *arg0);
void func_8005552C();
s32 func_800B498C(u8 arg0, s32 arg1);
extern Obj8005D15C D_800B7408;
extern Obj8005D15C D_800B7410;
extern u8 D_800B70A0[];
extern u8 D_800B70AC[];
void func_8005DAB0();
extern u8 * __ptr32 D_800B827C[];
extern u8 * __ptr32 D_800B8A30[];
s32 func_80084364(s32 arg0);
extern u8 D_800B8B64[];
void func_8008C064(Obj8004DEB0 *arg0);
extern s8 D_8019C092[];
extern s8 D_8019C093; /* fork: scalar (was an array) */
extern u8 D_800B8B9C[];
extern u16 D_80039D08;
extern u16 D_80039D0A;
extern u8 D_8004D23C[];
extern u8 D_8004D248[];
extern u8 D_8004D254[];
extern u8 D_8004D264[];
extern u8 D_8004D274[];
extern u8 D_8004D280[];
extern u8 D_8004D288[];
extern u8 D_8004D290[];
extern u8 D_8017F450[];
void func_800A56A8(u8 *arg0, u16 arg1);
void func_800A79B0(Sub800A7A44 *arg0);
void func_800A96E8();
extern u8 D_80039CAB;
extern s16 D_80041894[];
extern s32 D_80041A88[];
extern u8 D_800BDD7C[];
extern u8 D_800BDD64[];
extern u8 D_8004D3A0[];
extern u8 D_8004D3AC[];
extern u8 D_8004D3B8[];
extern u8 D_8004D3C4[];
extern u8 D_8004D3D4[];
extern u8 D_8004D3D8[];
extern u8 D_8004D3DC[];
extern u8 D_8004D3E0[];
extern u8 D_8017F4C8[][4];
extern u16 D_80039D0C;
extern u16 D_80039D0E;
void func_800A9A38(u8 *arg0, u16 arg1);
extern u8 D_8004D464[];
extern u8 D_8004D470[];
extern u8 D_8004D480[];
extern u8 D_8004D490[];
extern u8 D_8004D49C[];
extern u8 * __ptr32 D_800BDEA8[];
extern s32 D_80049E70;
extern s32 D_80049E74[];
/* fork: addition (the next 2 lines) */
/* The credits D_80049E70 as an array: func_80086838 updates them through one held address. */
extern s32 D_80049E70_a[];
extern s32 D_800BE0C8[];
void func_800518D4(u8 *arg0, s32 arg1);
void func_800B29AC(u8 *arg0, s32 arg1);
void func_800B3168(Obj800B26C8 *arg0);
extern u8 D_8017F578[];
extern u8 D_8017F57C[];
extern Elem800B3010 D_8017F590[];
void func_800B32D4();
extern u8 D_8004DB80[];
extern Elem800B3168 D_8017F584[];
extern Elem800B3168 D_8017F588[];
extern s32 D_800BE218[];
extern s32 D_800BE258[];
extern s32 D_800BE29C[];
extern volatile u32 * __ptr32 D_800BE31C; /* fork: volatile */
extern volatile u32 * __ptr32 D_800BE320; /* fork: volatile */
extern volatile u32 * __ptr32 D_800BE324; /* fork: volatile */
extern volatile u32 * __ptr32 D_800BE34C; /* fork: volatile */
extern volatile u32 * __ptr32 D_800BE354; /* fork: volatile */
/* fork: addition (the next 5 lines) */
/* libpress's MDEC registers as its pointers: DMA channel 1's address, block size and control (MDEC_out). */
extern volatile u32 * __ptr32 D_800BE328;
extern volatile u32 * __ptr32 D_800BE32C;
extern volatile u32 * __ptr32 D_800BE330;
s32 func_800B54B4(char *s);
extern s8 D_800B91A8;
struct Obj8004DEB0 *func_8008729C(void); /* fork: typed when matched */
Obj8004DEB0 *func_80096944(); /* fork: typed when matched */
void *func_800B20A4(void); /* fork: typed when matched */
extern u8 D_80039CA9;
s32 func_80015D80(s32 arg0, s32 arg1);
extern u8 D_800B6F40[];
extern u8 D_800B6F4C[];
void func_80051D14(Obj80051C20 *arg0);
/* fork: addition (the next 13 lines) */
/* A memory card's directory as func_80066994 reads it (one per port, 0x88C bytes): the blocks used, the file count, the save
   count, then every file and this game's saves, each its size in blocks and its name. */
typedef struct CardFile201 {
    s32 blocks;
    char name[0x40];
} CardFile201;
typedef struct CardDir201 {
    u32 used;
    s32 nfiles;
    s32 nsaves;
    CardFile201 files[16];
    CardFile201 saves[16];
} CardDir201;
extern CardDir201 D_801EF6D0[]; /* fork: was Elem80053AB4 [] */
extern Elem80053AB4 D_801EF6D8[];
void func_80066994(u8 arg0);
void func_80066CB0(u8 arg0);
void func_80053C98(Obj80053C98 *arg0);
void func_80054188(Obj8004DEB0 *arg0);
void func_800541F0(Obj8004DEB0 *arg0);
extern u8 D_8004B208[];
extern u8 D_8004B21C[];
u8 func_800B4398(u8 arg0, s32 arg1);
void func_8005DFB4(Obj8005E23C *arg0);
void func_8005E040(Obj8005E23C *arg0);
void func_8005E1E8();
void func_8005E3A4();
/* fork: addition (the next line) */
void func_8005E4D4(Obj8004DEB0 *arg0);
void func_8005E710();
extern Elem8006F708 D_8017E5D8[];
extern Elem8006F708 D_8017E5D9[];
extern Elem8006F708 D_8017E5DA[];
extern u8 D_800B81D4[];
extern u8 D_800B81E0[];
extern u8 D_800B81F8[];
void func_800702A8();
void func_8007046C(Obj800703D0 *arg0);
extern u8 D_800B83B8[];
extern s8 D_800B8A24[];
extern u8 D_80042AA8[];
s16 func_8008CFD4(s8 arg0, s8 arg1);
extern u8 D_800B855C[];
extern u8 D_800B8574[];
void func_800154D8(u8 *arg0, u8 *arg1, s32 arg2);
extern u8 D_801F3814[];
extern u8 D_800B8B4C[];
extern s16 D_800B8F84[];
extern s16 D_800B8F86[];
extern s16 D_800B8F88[];
extern s16 D_800B8F8A[];
extern s16 D_800B8F8C[];
extern s16 D_800B8F8E[];
extern s16 D_800B8F90[];
extern s16 D_800B8F92[];
extern s16 D_800B8F94[];
void func_8008BE98();
extern u8 D_800B8D24[];
extern s16 D_800B9024[];
extern s16 D_800B9026[];
extern s16 D_800B9028[];
extern s16 D_800B902A[];
extern s16 D_800B902C[];
extern s16 D_800B902E[];
extern s16 D_800B9030[];
extern s16 D_800B9032[];
extern s16 D_800B9034[];
void func_8009A4A8();
extern u8 D_800B8D48[];
void func_8009A7C4();
void func_800ADD70(Obj8005D9E8 *arg0);
extern u8 D_800BDD88[];
extern u8 D_800BDD94[];
void func_800ADE38();
#ifndef AC_NATIVE
s32 CdSearchFile(Obj80051138 *arg0, s32 arg1);
#endif
void func_800511A4(u8 *arg0, u32 *arg1, s32 arg2);
Obj8008E70C *func_8008E70C(void);
void func_8008FA94();
/* fork: addition (the next 51 lines) */
/* The shop's state from D_8019C090 (func_8008F3B4, func_8008E260, func_8008FA94, func_80093A20, func_80093C3C): buying
   (mode 0) or selling, the category, the rows shown, a text line (0x07), the list's length and cursor (0x58, 0x5A), the
   entry count (0x5C), the selling list's saved cursor (0x5E), each category's saved cursor (0x60), the top row (0x74),
   the selling list's saved top row (0x76), each category's saved top row (0x78), size (0x8C) and first entry (0x96),
   and the rows' three task columns (0xD4 the frames, 0xF8 the names, 0x104 the prices). */
typedef struct ShopState {
    s8 unk0;
    s8 mode;
    s8 cat;
    s8 unk3;
    s8 rows;
    u8 _pad5[0x2];
    u8 text[0x51];
    s16 total;
    s16 sel;
    s16 count;
    s16 sellSel;
    s16 selSave[10];
    s16 top;
    s16 sellTop;
    s16 topSave[10];
    s8 catCount[10];
    u16 first[10];
    u8 _padAA[0x2A];
    Obj8004DEB0 * __ptr32 frame[3];
    Obj8004DEB0 * __ptr32 unkE0[6];
    Obj8004DEB0 * __ptr32 name[3];
    Obj8004DEB0 * __ptr32 price[3];
} ShopState;
extern ShopState D_8019C090_s;
void func_8009406C(void);
void func_800960B4();
void func_80094DC0();
void func_80095824();
extern u8 D_800B8C2C[][12];
extern u8 D_800B8C50[][12];
extern u8 D_800B8BB4[];
/* The shop list step's own (func_8008FA94): the shown entry count, the checks and the steps it moves to. */
extern s16 D_8019C0E8;
s32 func_800892AC(void);
s32 func_8008935C(void);
s32 func_800895D4(void);
#ifdef AC_NATIVE
s32 func_8008FA00(u8 arg0, s32 arg1);
#else
s32 func_8008FA00(u8 arg0, u16 arg1);
#endif
void func_8008F978(void);
void func_80093EE8(void);
void func_80095F4C(Obj8004DEB0 *arg0);
void func_800902A4(Obj8004DEB0 *arg0);
void func_80093B4C(Obj8004DEB0 *arg0);
void func_80093EA0(Obj8004DEB0 *arg0);
void func_80090C58(Obj8004DEB0 *arg0);
void func_80090400(Obj8004DEB0 *arg0);
void func_80090C9C();
void func_80093AE8();
void func_80093B58();
void func_80093E3C();
void func_80095784();
extern Obj8004DEB0 * __ptr32 D_8019C164[];
extern Obj8004DEB0 * __ptr32 D_8019C168[];
extern Obj8004DEB0 * __ptr32 D_8019C16C[];
extern Obj8004DEB0 * __ptr32 D_8019C188[];
extern Obj8004DEB0 * __ptr32 D_8019C18C[];
extern Obj8004DEB0 * __ptr32 D_8019C190[];
extern Obj8004DEB0 * __ptr32 D_8019C194[];
extern Obj8004DEB0 * __ptr32 D_8019C198[];
extern Obj8004DEB0 * __ptr32 D_8019C19C[];
void func_800702C8(s16 arg0, u8 *arg1, s16 arg2, s16 arg3);
extern u8 D_800B7FAC[];
extern u8 D_8004B728[];
extern u8 D_8004B730[];
extern u8 D_8004B738[];
extern u8 D_8004B740[];
extern u8 D_8004B748[];
extern u8 D_8004B750[];
extern u8 D_8004C4C8[];
extern u8 D_8004C4D0[];
extern u8 D_8004C4D8[];
extern u8 D_8004C4E0[];
extern u8 D_8004C4E8[];
extern u8 D_8004C4F0[];
extern u8 D_8004D9A8[];
extern u8 D_8004D9B8[];
extern u8 D_8004D9C8[];
void func_800B1C18();
extern u32 D_800485A0[];
extern u32 D_800485A8[];
extern u32 D_800485B0[];
extern u32 D_800485C8[];
extern u32 D_800485D0[];
extern u32 D_800485E8[];
extern u32 D_800485F8[];
extern Elem8008F08C_3C D_800B9218[];
extern Elem8008F08C_38 D_800B9470[];
extern Elem8008F08C_48 D_800B9518[];
extern Elem8008F08C_34 D_800B9E18[];
extern Elem8008F08C_2C D_800BA158[];
extern Elem8008F08C_34 D_800BA418[];
extern Elem8008F08C_34 D_800BAB00[];
extern Elem8008F08C_30 D_800BABD0[];
extern Elem8008F08C_60 D_800BACF0[];
extern Elem8008F08C_30 D_800BAFF0[];
extern Elem8008F08C_2C D_800BB140[];
void func_8004FDEC(void);
#ifndef AC_NATIVE
u32 *malloc2(s32 arg0);
#endif
extern volatile s32 D_800CF378;
void func_800165E4(u16 arg0, u16 arg1, u32 *arg2);
void func_8007053C(Sub80068A20 *arg0, s16 arg1, s16 arg2, s16 arg3, s32 *arg4, s32 arg5);
extern s32 D_800B7E54;
extern u8 D_800B8B40[];
void func_8008BD48();
extern u8 D_800B8D30[];
void func_8009A5F8();
extern u8 D_800BDBC0[];
extern u8 D_800BDBCC[];
extern u8 D_800BDBD8[];
extern u8 D_800BDBE4[];
s32 func_800162A0(s32 arg0);
extern s32 D_800BDCD0;
extern u8 D_800BDCD4;

/* @externs: GTE render paths (fork) */
#include "render.h"
extern CVECTOR D_800B8D80;
extern MATRIX D_800B8E44;
/* The primitive buffer state: which buffer is being built and its cursor (also D_801EF6CC). */
typedef struct GsBuf201 {
    u8 id;             /* 0x00 */
    u8 pad1[3];
    u8 * __ptr32 prim;          /* 0x04 */
} GsBuf201;
extern GsBuf201 D_801EF6C8;
/* D_801EF6C8's buffer id as a one-byte struct. */
typedef struct GsId201 {
    u8 id;
} GsId201;
extern GsId201 D_801EF6C8_b;
/* A sprite description (FDAT_201 func_80064C18): the SPRT's u, v, clut, w and h, then the page. */
typedef struct SprUV201 {
    u8 u0;
    u8 v0;
    u16 clut;
    s16 w;
    s16 h;
} SprUV201;
typedef struct SprDesc201 {
    SprUV201 uv;       /* 0x00 */
    s32 tpage;         /* 0x08 */
} SprDesc201;
/* The 64x64 backdrop tile drawn by func_80060168: u 0, v 0xC0, its clut, 64x64, its tpage. */
extern SprDesc201 D_800B7588;
/* A HUD element's view data (FDAT_201): a gauge level, or a map's centre, cell size and cells. */
typedef struct HudView201 {
    u16 x;             /* 0x00: the gauge length x 4 (func_80064EB0); the map centre's x */
    s16 y;             /* 0x02 */
    u8 unk4[0x4];
    u8 cell;           /* 0x08: map cell size in pixels */
    u8 unk9[0x3];
    u8 * __ptr32 map;           /* 0x0C: 32 bytes per row, a cell per nibble */
} HudView201;
/* A HUD window's own data in the same place (func_8005F5E8). */
typedef struct HudWin201 {
    u8 unk0[0x8];
    s16 content;       /* 0x08: what the window holds, func_8006035C .. func_80063F64; 0 = nothing */
    u8 unkA[0x4];
    s16 plain;         /* 0x0E: nonzero = a shaded backing in place of the textured one */
} HudWin201;
/* The paint palette's data in the same place (func_8006C934): the selected swatch. */
typedef struct HudPal201 {
    u8 unk0[0xA];
    u8 sel;            /* 0x0A: the selected colour, 0-15 */
} HudPal201;
typedef struct DrawEnv201 {
    u8 unk0[0x8];
    u16 state;         /* 0x08: the HUD frame's state (func_80064874) */
    u8 unkA[0x2];
    SprDesc201 * __ptr32 desc;  /* 0x0C: the sprite (func_800653D4) */
    u8 unk10[0x4];
    u16 depth;         /* 0x14: OT index */
    u16 mode;          /* 0x16: 0x15 = drawn unlit at 0x80 grey (func_800653D4) */
    u8 * __ptr32 ot[2];         /* 0x18: per buffer */
    MATRIX m;          /* 0x20 */
    u8 unk40[0x8];
    s32 x;             /* 0x48: screen position, relative to the frame's origin */
    s32 y;             /* 0x4C */
    u8 unk50[0x2C];
    union {
        HudView201 view;
        HudWin201 win;
        HudPal201 pal;
    } u;               /* 0x7C: per element type */
    u8 unk8C[0xC];
    struct DrawEnv201 * __ptr32 owner;  /* 0x98: whose OT the map is drawn into (func_8006C554) */
    struct DrawEnv201 * __ptr32 target; /* 0x9C: whose position centres the map */
} DrawEnv201;
/* A HUD frame layout (FDAT_201), 100 bytes: its screen rectangle and its origin. */
typedef struct HudFrame201 {
    RECT r;            /* 0x00 */
    s16 ox;            /* 0x08 */
    s16 oy;            /* 0x0A */
    u8 unkC[0x50];
    u8 * __ptr32 prim;          /* 0x5C: its primitive area in this buffer */
    s32 n;             /* 0x60: that area's size in words */
} HudFrame201;
/* The per-buffer HUD state, 0x19458 bytes; the frame layouts come first. */
typedef struct HudBuf201 {
    HudFrame201 f[10]; /* 0x000 */
    u8 unk3E8[0x19070];
} HudBuf201;
extern SVECTOR D_800B8D78;
extern CVECTOR D_800B759C;
extern CVECTOR D_800B7598;
extern HudBuf201 D_801BCE88[2] AC_PS1_ALIGN(4);
extern CVECTOR D_800B75B0;
extern CVECTOR D_800B75B4;
void func_80066898(DrawEnv201 *env);
void func_80060168(DrawEnv201 *env);
/* The HUD window's contents, given its corners (func_8005F5E8). */
void func_8006035C(DrawEnv201 *env, SVECTOR *c);
void func_80060ABC(DrawEnv201 *env, SVECTOR *c);
void func_80060E10(DrawEnv201 *env, SVECTOR *c);
void func_80061164(DrawEnv201 *env, SVECTOR *c);
void func_800617A8(DrawEnv201 *env, SVECTOR *c);
void func_80061B00(DrawEnv201 *env, SVECTOR *c);
void func_80061E58(DrawEnv201 *env, SVECTOR *c);
void func_80062D58(DrawEnv201 *env, SVECTOR *c);
void func_800634C4(DrawEnv201 *env, SVECTOR *c);
void func_8006381C(DrawEnv201 *env, SVECTOR *c);
void func_80063F64(DrawEnv201 *env, SVECTOR *c);
/* The HUD window's backing: the textured one's colour, the shaded one's top and bottom colours,
   and the full-screen draw area per buffer that each restores afterwards. */
extern CVECTOR D_800B755C;
extern CVECTOR D_800B7570;
extern CVECTOR D_800B7574;
extern RECT D_800B7560[2];
extern RECT D_800B7578[2] AC_PS1_ALIGN(4);
extern MATRIX D_800B8DC4;
extern MATRIX D_800B8DC4_a[];
extern RECT D_8004D2E0;
extern RECT D_8004D2E8;
extern RECT D_800B80FC;
extern RECT D_800B7E4C;
extern RECT D_800B75A0[];
extern CVECTOR D_800B91A4;
extern CVECTOR D_800B7594;
extern void (* __ptr32 D_800B7048[])(u32 *ot, SVECTOR *normals);
extern void (* __ptr32 D_800B6FDC[])(u32 *ot, SVECTOR *normals);
extern s32 D_801F07EC[];
extern s32 D_8019F424[];
extern CVECTOR D_800B7034;
extern CVECTOR D_800B7030;
extern CVECTOR D_800B702C;
extern CVECTOR D_800B7028;
extern CVECTOR D_800B7044;
extern CVECTOR D_800B703C;
extern CVECTOR D_800B7040;
extern CVECTOR D_800B7038;
extern u8 * __ptr32 D_8017E500;
extern u8 * __ptr32 D_8017E508;
extern u8 * __ptr32 D_801EF6CC;
/* D_801EF6CC (the primitive cursor) as a one-member struct, written whole (func_8007053C). */
typedef struct GsCur201 { u8 * __ptr32 prim; } GsCur201;
extern GsCur201 D_801EF6CC_s;
extern s32 D_8019F428[];
extern s32 D_801F07F0[];
extern SVECTOR D_800B7098;
extern CVECTOR D_800B7094;

extern u8 D_8019C360[]; /* 0xC31 bytes copied in by func_8008C348 */
extern u32 D_800485F0; /* bits 0-10 are what func_800842D4 counts and func_80084290 searches */
extern s8 D_801F37D4[];
extern s8 D_8017F7A0[];
extern u8 D_8017F6D0[]; /* 64 entries; 0xC0 holds a count */
void func_8005D544();
extern u8 * __ptr32 volatile D_8004A264;
extern u8 * __ptr32 volatile D_8004A260;
extern u8 D_8019C24C[];
void func_8004FFC4();
s32 func_8008F914(void);
void func_8004EEEC();
extern u8 D_801F3788[];
s32 func_80086750(void);
s32 func_800867C4(void);
extern u8 D_80031A5D;
void func_80078D84();
extern u8 D_8004C1B4[];
extern u16 D_800B6DEC[];
void func_80084474();
void func_80029B80();
extern s32 D_8004A288;
s32 func_800688AC(void);
extern Elem8006FE38 D_800B8198[];
extern Elem8006FE38 D_800B81A4[];
typedef struct Pair8 {
    u8 b[2];
} Pair8;
void func_8004ECAC();
u32 *func_800A4C70();
#ifdef AC_NATIVE
s32 func_800B5618(u32 *bs, u32 *buf);
#else
void func_800B5618();
#endif
#ifndef AC_NATIVE
void StFreeRing(u32 *base);
#endif
extern u8 D_800BDCF0[];
void func_800A50C4();
s32 func_800A8618(void);
/* The movie's two frame buffers and the one in use (func_800A4BE8). */
typedef struct Obj800A4BE8 {
    u32 * __ptr32 buf[2];
    s32 cur;
} Obj800A4BE8;
extern u8 * __ptr32 D_800B85F4[];
extern u8 * __ptr32 D_800B8608[];
/* Ten halfwords, copied as a whole (func_8008CFD4). */
typedef struct Tab10 {
    u16 v[10];
} Tab10;
extern Tab10 D_8004CC2C;
/* A 0x78-byte record, copied as a whole (func_80086654). */
typedef struct Blk78 {
    s32 w[0x1E];
} Blk78;
extern Blk78 D_801F3750;
/* The window D_80180860[0] seen as its list of item pointers (func_800971AC). */
typedef struct Obj800971AC {
    u8 _pad0[0x3C];
    u8 * __ptr32 unk3C[1];
} Obj800971AC;
/* The movie decoder's environment, laid out as in Sony's movie sample (func_800A499C, func_800A4DA0). */
typedef struct DecEnv {
    u32 * __ptr32 vlcbuf[2]; /* 0x00: the VLC buffers */
    s32 vlcid;      /* 0x08: the one being decoded */
    u16 * __ptr32 imgbuf[2]; /* 0x0C: the image buffers */
    s32 imgid;      /* 0x14: the one in use */
    RECT rect[2];   /* 0x18: the two frame origins in VRAM */
    s32 rectid;     /* 0x28: the one being sent */
    RECT slice;     /* 0x2C: the strip one DecDCTout covers */
    s32 isdone;     /* 0x34: set once the frame is all decoded */
} DecEnv;
extern u32 * __ptr32 D_8017F438;
extern u32 * __ptr32 D_8017F43C;
extern u16 * __ptr32 D_8017F440;
extern u16 * __ptr32 D_8017F444;
extern u8 D_8017F58C[][0x10];
void func_800B2398();
void func_800B5248();
/* 0x30 bytes, copied as a whole (func_800AE7A4). */
typedef struct Blk30 {
    s32 w[0xC];
} Blk30;
extern Blk30 D_80048630;
/* The two 0x30-byte blocks at D_80048538, the second refreshed from D_80048630 and copied into the first (func_800A89C0). */
extern Blk30 D_80048538_2[2] AC_PS1_ALIGN(4);
extern Blk30 D_800BDDA0;
extern u8 D_80041BB8;
extern u8 D_80041BBA;
/* The window's 34-byte text lines from 0x447: two lead bytes, then the text (func_8009720C). */
typedef struct Line972 {
    u8 a;
    u8 b;
    u8 text[32];
} Line972;
typedef struct Win972 {
    u8 _pad0[0x447];
    Line972 line[1];
} Win972;
/* The second list window D_80180860[0] as its scroll step func_800998B4 moves it: entries (0), rows shown (1), the
 * rows' text tasks (0x28) and frame tasks (0x3C), and the rows' text lines (0x447). */
typedef struct Win998B4 {
    s8 count;
    s8 rows;
    u8 _pad2[0x26];
    Obj80056EF4 * __ptr32 row[5];
    u8 * __ptr32 item[5];
    u8 _pad50[0x3F7];
    Line972 line[5];
} Win998B4;
extern s32 D_800B8CC8;
extern s32 D_800B8CCC;
void func_80099868(u8 *arg0, u8 *arg1);
#ifdef AC_NATIVE
void func_800971AC(s32 arg0, u8 arg1);
void func_8009720C(s32 arg0, u8 arg1);
#else
void func_800971AC(u8 arg0, u8 arg1);
void func_8009720C(u8 arg0, u8 arg1);
#endif
/* The task func_8004F588 places by its kind at 0x7C. */
typedef struct Obj8004F588 {
    u8 _pad0[0x7C];
    s16 unk7C;
} Obj8004F588;
/* libpress's decode environment: the two quantization tables (func_800B4F48). */
typedef struct DecDctEnv {
    u8 iq_y[64];
    u8 iq_c[64];
    s16 dct[64];
} DecDctEnv;
extern s32 D_800BE214;
extern s32 D_800BE298;
void func_8006E148();
/* Two 64-entry tables side by side (func_80087EB8 adds entry n of each). */
typedef struct Tab4114 {
    s32 a[0x40];
    s32 b[0x40];
} Tab4114;
extern Tab4114 D_801F4114;
void func_80087C94();
void func_800A6034();
/* The window D_801F5094[0]'s 0x60-byte items from 0x5C: 80 bytes of text, then four words (func_80088A18). */
typedef struct Item88A18 {
    u8 text[0x50];
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
} Item88A18;
typedef struct Win88A18 {
    u8 _pad0[0x5C];
    Item88A18 item[1];
} Win88A18;
/* A RECT by another type: an identical initializer of type RECT would share func_80070834's constant, where retail has two (func_800A5F90). */
typedef struct RectA5F90 {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RectA5F90;
/* The window D_80180860[0]'s two lists of 0x60-byte items, from 0x84 and 0x264 (func_8009795C, func_800981BC). */
typedef struct Win9795C {
    u8 _pad0[0x50];
    Obj80056EF4 * __ptr32 unk50[2];
    u8 _pad58[0x2C];
    Item88A18 a[5];
    Item88A18 b[1];
} Win9795C;
#ifndef AC_NATIVE
s32 printf();
#endif
extern u8 D_80039D20;
extern u8 D_80039D22;
/* func_800A2D0C's task: its mode at 0x9F. */
typedef struct Obj800A2D0C {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x6A];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x21];
    u8 unk9D;
    u8 _pad9E[0x1];
    u8 unk9F;
} Obj800A2D0C;
void func_800A2DBC();
extern u8 D_800BDBBD;
/* What func_8007C240 moves: a speed at 0x7C added to 0x48 each frame, checked against a limit (kind 0x80, entry 0x88). */
typedef struct Sub7C240 {
    u8 _pad0[0x26];
    u16 unk26;
    u16 unk28;
} Sub7C240;
typedef struct Owner7C240 {
    u8 _pad0[0x7C];
    Sub7C240 sub;
} Owner7C240;
typedef struct Obj8007C240 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x40];
    u16 unk42;
    u8 _pad44[0x4];
    s32 unk48;
    u8 _pad4C[0x28];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    s16 unk7C;
    s16 unk7E;
    u16 unk80;
    u8 _pad82[0x2];
    Owner7C240 * __ptr32 unk84;
    u16 unk88;
} Obj8007C240;
typedef struct Lim16 {
    s16 lim;
    u8 _pad2[0xE];
} Lim16;
typedef struct Tab16 {
    Lim16 * __ptr32 p;
    u8 _pad4[0xC];
} Tab16;
extern Tab16 D_800BCAC0[];
/* func_8004F924's task. */
typedef struct Obj8004F924 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 _padC[0x8];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s16 unk7C;
} Obj8004F924;
void func_8004F9D8();
void func_8008530C();
/* 16-byte entries of the table D_800BCB50 points to (func_80085258). */
typedef struct Ent800BCB50 {
    u8 _pad0[0x4];
    s16 unk4;
    u8 _pad6[0x6];
    s32 unkC;
} Ent800BCB50;
extern Ent800BCB50 * __ptr32 D_800BCB50[];
/* 0xC4 bytes, byte-aligned, copied as a whole (func_800960C0). */
typedef struct BlkC4 {
    u8 b[0xC4];
} BlkC4;
extern u8 D_80049EC8[];
/* The object at 0x7C of func_8004EDC0's, reaching the one being lowered (0x20) and its floor (0x30). */
typedef struct SubEDC0 {
    u8 _pad0[0x20];
    Obj8004DEB0 * __ptr32 unk20;
    u8 _pad24[0xC];
    s16 unk30;
} SubEDC0;
void func_8004EE7C(Obj8004DEB0 *arg0);
void func_8007D07C();
extern s16 D_800B8F24;
extern s16 D_800B8F26;
extern s16 D_800B8F2A;
extern s16 D_800B8F2C;
extern s16 D_800B8F30;
extern s16 D_800B8F32;
void func_800A2FD0();
/* The menu step func_8008240C runs on: its page at 0x94. */
typedef struct Obj8008240C {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x1C];
    u8 unk94;
} Obj8008240C;
void func_80082594();
#ifdef AC_NATIVE
void func_80090E88(s8 arg0, s32 arg1);
#else
void func_80090E88(s8 arg0, s16 arg1);
#endif
extern u8 D_8019C1AC[];
void func_800519A4(u8 *arg0, s32 arg1);
/* The two sound banks: their VAB ids, header and body pointers, and the load flags at 0x20-0x23 (func_8005D430). */
typedef struct SndBank {
    s16 vab[2];
    s16 seq[2];
    u32 * __ptr32 head[2];
    u32 * __ptr32 body[2];
    u32 * __ptr32 seqdata[2];
    u8 unk20;
    u8 unk21;
    u8 unk22;
    u8 unk23;
} SndBank;
extern SndBank D_801BC450;
void func_8005D500();
void func_8007C22C();
/* Loads a list of TIMs, each image at (x, y) and its CLUT at (cx, cy). */
void func_80088838(u32 *addr, s16 x, s16 y, s16 cx, s16 cy);
/* func_80088838 again (the other window's copy). */
void func_80097FDC(u32 *addr, s16 x, s16 y, s16 cx, s16 cy);
void func_800847B4(u8 *arg0, s32 arg1);
/* func_800B04BC's task: two bytes at 0x7C, its caller and callback at 0x80. */
typedef struct Obj800B04BC {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 unk7C;
    u8 unk7D;
    u8 _pad7E[0x2];
    Obj8004DEB0 * __ptr32 unk80;
    void (* __ptr32 unk84)();
} Obj800B04BC;
void func_800B0598();
void func_800A6C68();
/* The page func_8006AFA0 runs on: its page at 0xC4. */
typedef struct Obj8006AFA0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4C];
    u8 unkC4;
} Obj8006AFA0;
void func_8006B1E8();
/* func_800ADB40's task: what it moves (0x7C), from (0x80, 0x82) by its kind (0x84). */
typedef struct Obj800ADB40 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    void * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    s16 unk80;
    s16 unk82;
    s16 unk84;
} Obj800ADB40;
void func_800ADC20();
extern u8 D_800BDD40[];
void func_800AC66C();
/* func_8004F4A4's task: a position eased to (0, -0x40, -0x9DC), done flag at 0x7E. */
typedef struct Obj8004F4A4 {
    u8 _pad0[0x42];
    u16 unk42;
    u8 _pad44[0x4];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x20];
    void (* __ptr32 unk74)();
    u8 _pad78[0x6];
    u8 unk7E;
} Obj8004F4A4;
/* func_80053DB4's screen: a label at 0x26 of its part at 0x7C, its mode at 0xA5. */
typedef struct Sub53DB4 {
    u8 _pad0[0x26];
    u8 unk26[0x3];
} Sub53DB4;
typedef struct Obj80053DB4 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub53DB4 unk7C;
    u8 unkA5;
    u8 _padA6[0x2];
    u8 unkA8;
    u8 unkA9;
} Obj80053DB4;
void func_80053E98();
/* func_800542F0's file list, its part at 0x7C: the two scroll arrows (0x90, 0x94), the cursor row (0xA2), the answer
   byte (0xA3), the card slot (0xA4), the mode ('S' to save, 0xA5), the first row shown (0xA6) and the new-entry row
   flag (0xA7). */
typedef struct File7C {
    u8 _pad0[0x4];
    void (* __ptr32 unk4)();
    u8 _pad8[0xC];
    Obj8004DEB0 * __ptr32 unk14;
    Obj8004DEB0 * __ptr32 unk18;
    u8 _pad1C[0xA];
    s8 unk26;
    u8 unk27;
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 unk2B;
} File7C;
typedef struct Obj800542F0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    File7C unk7C;
} Obj800542F0;
/* The file list's row strings (number, sorties, credits, nine bytes each) and its two row frame sprites (func_80053E98). */
extern u8 D_8017E474[][0x1B];
extern u8 D_800B6F28[];
extern u8 D_800B6F34[];
/* Set while the file list's arrows are closed: func_800542F0 reopens them. */
extern u8 D_800B6FC8;
extern u8 D_8004B1AC[];
/* 64 pairs, set to -1 by func_8009646C. */
extern s8 D_8017F710[];
extern u8 D_8017F790;
extern u8 D_8017F791;
void func_80096424();
/* func_800A2DBC's task: two labels at 0x7C and a count at 0x84. */
typedef struct Obj800A2DBC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    void * __ptr32 unk7C;
    void * __ptr32 unk80;
    s16 unk84;
} Obj800A2DBC;
Obj8004DEB0 *func_800A4274(s32 arg0);
void func_800A2EA0();
extern s32 D_8004A278;
extern s32 D_8004A284;
extern u8 D_8017F4B0[];
void func_80029B70(s32 arg0, u8 *arg1, s32 arg2);
void func_80056770();
void func_80056C48();
/* func_80084670's menu: its part at 0x7C, with an object at 0x44 (0xC0) and the page bytes from 0x4B (0xC7). */
typedef struct Sub84670 {
    u8 _pad0[0x44];
    Obj8004DEB0 * __ptr32 unk44;
    u8 _pad48[0x3];
    u8 unk4B;
    u8 unk4C;
    u8 unk4D;
    u8 unk4E;
    u8 unk4F;
    u8 unk50;
} Sub84670;
typedef struct Obj80084670 {
    u8 _pad0[0x7C];
    Sub84670 unk7C;
} Obj80084670;
void func_80084A8C();
void func_80084884();
#ifndef AC_NATIVE
void LoadImage(RECT *rect, u32 *p); /* libgpu */
#endif
/* The rectangle each TIM block is loaded into (func_80050854). */
extern RECT D_800CF368;
/* The window D_801F5094[0]'s 34-byte text lines from 0x23F (func_80087F58). */
typedef struct Win87F58 {
    u8 _pad0[0x23F];
    Line972 line[1];
} Win87F58;
extern s8 D_801F3754;
Obj8004DEB0 *func_80097B4C(void);
void func_80097C40();
/* func_800AA61C's screen: a byte at 0x7F. */
typedef struct Obj800AA61C {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x7];
    u8 unk7F;
} Obj800AA61C;
/* 7 bytes, byte-aligned, copied as a whole (func_800AA61C). */
typedef struct Blk7 {
    u8 b[7];
} Blk7;
extern u8 D_8004083C[];
extern u8 D_80040E3F[];
extern u8 D_80040874[];
extern u8 D_800419DC[];
u8 func_800714FC(u8 *arg0, u8 *arg1);
void func_800AA710();
/* The 0xD0-byte objects of the pools func_800505F0 walks: live when unk0 is set. */
typedef struct Obj800505F0 {
    u8 unk0;
    u8 unk1;
    u8 _pad2[0x14];
    s16 unk16;
    u8 _pad18[0xB8];
} Obj800505F0;
extern Obj800505F0 D_801A36F8[];
extern Obj800505F0 D_801A48D8[];
extern Obj800505F0 D_801A7318[];
extern Obj800505F0 D_801A9D58[];
extern Obj800505F0 D_801AD7D8[];
extern Obj800505F0 D_801B1258[];
extern Obj800505F0 D_801B4CD8[];
extern Obj800505F0 D_801B7718[];
extern Obj800505F0 D_801B9118[];
extern Obj800505F0 D_801BAB18[];
extern u8 D_80040830[];
extern u8 D_80040E38[];
extern u8 D_80040850[];
extern u8 D_800419B8[];
void func_800AA61C(Obj800AA61C *arg0);
/* func_8004FB28's and func_8004FC3C's task: a 12-byte entry at 0xC by kind. */
typedef struct Obj8004FB28 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    void * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    u16 unk40;
    u16 unk42;
    u16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s16 unk7C;
} Obj8004FB28;
/* The byte at 0xB1 of func_8004DCC0's task: set for the second layout (func_8004FB28). */
typedef struct ObjB1 {
    u8 _pad0[0xB1];
    u8 unkB1;
} ObjB1;
typedef struct Ent12 {
    u8 b[12];
} Ent12;
extern Ent12 D_800B6DF8[];
extern Ent12 D_800B6E4C[];
void func_8004FC34();
void func_8004FC2C();
/* func_800AD868's screen: its page at 0x7E. */
typedef struct Obj800AD868 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x6];
    u8 unk7E;
} Obj800AD868;
void func_800AD96C();
void func_80050E94();
void func_80050C18();
/* The rectangle func_8005B024 moves VRAM through. */
extern RECT D_8017E510;
extern RECT D_800B7364;
extern RECT D_800B736C;
void func_80016EF8(s32 arg0);
void func_80068988(void);
#ifndef AC_NATIVE
s32 _card_clear(s32 chan);
#endif
/* The 0x78-byte record at D_801F3750, field by field (func_80086EC8 resets it). */
typedef struct Rec801F3750 {
    u8 unk0;
    s8 unk1;
    u8 unk2;
    u8 unk3;
    s8 unk4;        /* 0x04: D_801F3754 */
    u8 unk5;
    s16 unk6;
    s16 unk8;
    s16 unkA[15];
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    u8 unk38[0x40]; /* 0x38: D_801F3788 */
} Rec801F3750;
/* The same record as the mission result func_80086838 applies: the mission (0), the clears (2), the result (4, 1 = won),
 * the rank change (5), the rewards (6 won, 8 lost, then fifteen bonuses), the rank (0x28), wins and losses (0x30,
 * 0x34, held at 999), and the missions' flags (0x38). */
typedef struct Rec86838 {
    s8 id;
    s8 unk1;
    s8 count;
    u8 unk3;
    s8 result;
    s8 rank;
    u16 pay;
    u16 cost;
    u16 bonus[15];
    s32 unk28;
    u32 sorties;
    u32 wins;
    u32 losses;
    u8 flags[0x40];
} Rec86838;
extern Rec86838 D_801F3750_m;
/* The block the record heads, as one symbol (func_8008729C reaches its fields from each other): the record, the list
 * window's busy flag (0x78), selection (0x79) and top (0x7A), the list (0x84), the missions' tables (fees and deposits,
 * two bytes, ranks, pay, cost and bonus odds, func_8008A4BC) and the window (0x1944, D_801F5094). */
typedef struct State3750 {
    Rec86838 rec;
    volatile u8 busy;
    s8 sel;
    s8 top;
    u8 _pad7B[0x9];
    s8 list[0x40];
    u8 _padC4[0x900];
    s32 fee[0x40];        /* 0x9C4: D_801F4114.a */
    s32 deposit[0x40];    /* 0xAC4: D_801F4114.b */
    u8 unkBC4[0x40];      /* 0xBC4: D_801F4314, to D_800411F8 */
    u8 unkC04[0x40];      /* 0xC04: D_801F4354, to D_80039C5D */
    struct MissionText {
        s16 pic[8];       /* each page's picture (the '%n' page command, func_80088AC4) */
        s16 page[8];      /* each briefing page's text file, -1 for none (func_80088DE4) */
    } text[0x40];         /* 0xC44 */
    s8 rankTbl[0x40];     /* 0x1444: D_801F4B94 */
    u16 payTbl[0x40];     /* 0x1484 */
    u16 costTbl[0x40];    /* 0x1504 */
    u8 odds[15][0x40];    /* 0x1584: each bonus's odds by clear count */
    struct Obj80088334 * __ptr32 win;
} State3750;
extern State3750 D_801F3750_g;
/* The second list's block (the arena's), laid out like State3750 without the missions' tables: its selection (0x79,
   D_8017F795), list (0x84, D_8017F7A0), the entries' text records (0x944) and the window (0x1144, D_80180860). */
typedef struct State7F71C {
    u8 _pad0[0x79];
    s8 sel;
    s8 top;
    u8 _pad7B[0x9];
    s8 list[0x40];
    u8 _padC4[0x880];
    struct MissionText text[0x40];
    struct Obj8009A658 * __ptr32 win;
} State7F71C;
extern State7F71C D_8017F71C_g;
/* A RECT by its own type, so func_80098550's initializer does not pool with func_80088DE4's identical one. */
typedef struct Rect98550 {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect98550;
/* The mission accept's view of the list window: its three info panels' tasks (0x50). */
typedef struct Win8A4BC {
    u8 _pad0[0x50];
    Obj8004DEB0 * __ptr32 panel[3];
} Win8A4BC;
/* The list window D_801F5094[0] as its text step func_800897D0 runs it: the page flags (2, 3), the scroll counters (4
   down, 5 up), the page and last page (6, 7), a busy flag (9), a tick (0xB), a reset flag (0xC), the scroll history
   (0xD, its high mark 0xE, the lines scrolled at 0x10), the scroll offset into the text (0x26), the three panels' tasks
   (0x50), the five items (0x5C) and the text (0x2F0). */
typedef struct Win897D0 {
    u8 unk0;
    u8 unk1;
    s8 unk2;
    s8 unk3;
    s8 unk4;
    s8 unk5;
    s8 unk6;
    s8 unk7;
    s8 unk8;
    u8 unk9;
    s8 unkA;
    u8 unkB;
    s8 unkC;
    u8 unkD;
    u8 unkE;
    u8 _padF;
    u16 unk10[10];
    s16 unk24;
    s16 unk26;
    u8 _pad28[0x28];
    Obj8004DEB0 * __ptr32 panel[3];
    Item88A18 item[5];
    u8 unk23C[3];
    u8 _pad23F[0xB1];
    u8 text[0x100];
} Win897D0;
void func_8008B604(Obj8004DEB0 *arg0);
void func_8008A2F0(Obj8004DEB0 *arg0);
extern u8 D_800B8AB0[];
/* The second list window D_80180860[0] as its text step func_80098A58 runs it: Win897D0's fields one byte on from 9
   (the picture page 8 and its last 9, the busy flags 0xA and 0xB), the panels at 0x78, the items at 0x264 and the text at
   0x56C. */
typedef struct Win98A58 {
    u8 unk0;
    u8 unk1;
    s8 unk2;
    s8 unk3;
    s8 unk4;
    s8 unk5;
    s8 unk6;
    s8 unk7;
    s8 unk8;
    s8 unk9;
    u8 unkA;
    u8 unkB;
    u8 unkC;
    s8 unkD;
    u8 unkE;
    u8 unkF;
    u16 unk10[10];
    s16 unk24;
    s16 unk26;
    u8 _pad28[0x50];
    Obj8004DEB0 * __ptr32 panel[3];
    u8 _pad84[0x1E0];
    Item88A18 item[5];
    u8 _pad444[0x128];
    u8 text[0x100];
} Win98A58;
void func_800996E4(Obj8004DEB0 *arg0);
void func_80099ECC(Obj8004DEB0 *arg0);
void func_8009A030(Obj8004DEB0 *arg0);
void func_8009A1D0(Obj8004DEB0 *arg0);
void func_8009A370(Obj8004DEB0 *arg0);
void func_800980E4(u8 *arg0);
void func_8008B76C(Obj8004DEB0 *arg0);
void func_8008AEC4(Obj8004DEB0 *arg0);
void func_8008B8D0(Obj8004DEB0 *arg0);
void func_8008BA70(Obj8004DEB0 *arg0);
void func_8008BC10(Obj8004DEB0 *arg0);
void func_80088664(Obj8004DEB0 *arg0);
/* The first list window's VRAM copy rectangle: its own type, so its initializer does not pool with func_80096944's. */
typedef struct Rect8729C {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect8729C;
void func_8008878C();
void func_80087AEC();
extern s32 D_80048610;
extern s32 D_80048614;
/* D_80048614 as an array: its read in func_80086838 stays behind the credits store. */
extern s32 D_80048614_a[];
extern s32 D_80049E74[];
extern s32 D_80049E7C;
extern s32 D_80049E90;
extern s32 D_80049EA4;
/* func_8004F6DC's task: its entry at 0xC, a flag at 6, its owner at 0x6C. */
typedef struct Obj8004F6DC {
    u8 _pad0[0x6];
    u8 unk6;
    u8 _pad7[0x3];
    s16 unkA;
    s16 unkC;
    s16 unkE;
    u8 _pad10[0x6];
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x18];
    Obj8004DEB0 * __ptr32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
} Obj8004F6DC;
Obj8004F6DC *func_8004F6DC(s16 kind, s16 arg1, Obj8004DEB0 *arg2);
/* The rectangle func_80050944 loads each TIM block through. */
extern RECT D_800CF370;
/* func_800557CC's view of its part at 0x7C: the card states by port at 0x1C. */
typedef struct Sub557CC {
    u8 _pad0[0x1C];
    s32 unk1C[2];
} Sub557CC;
void func_80055784();
void func_800558DC();
void func_80073D20();
void func_8004EDC0(Obj8004DEB0 *arg0);
/* func_8005D8D4's task: a text (0x8C), the byte it reports into (0x90), a count (0x94) and a flag (0x88). */
typedef struct Obj8005D8D4 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0xC];
    s16 unk88;
    u8 _pad8A[0x2];
    u8 * __ptr32 unk8C;
    u8 * __ptr32 unk90;
    s16 unk94;
} Obj8005D8D4;
void func_8005D9E8();
Obj8004FB28 *func_8004F810(Obj8004FB28 *arg0, s16 arg1);
extern RECT D_800B80EC;
extern RECT D_800B80F4;
void func_80074E44(u8 *arg0, s32 arg1);
void func_80051A74(u8 *arg0, s32 arg1);
void func_800AE75C();
/* The block from D_801A2308 seen as one struct: a callback at 0xC (func_800AE644). */
typedef struct Sys2308 {
    u8 _pad0[0xC];
    void (* __ptr32 fn)();
} Sys2308;
u8 *func_800512D4(u32 *arg0);
/* The two areas func_8004FDF4 loads (rodata of their own, included at the top). */
extern RECT D_8004ADA4;
extern RECT D_8004ADAC;
extern u32 D_8004AC18[];
extern u32 D_80042B70[];
extern u8 D_80041B14;
extern u8 D_80039D21;
void func_800568D8();
void func_800AFFD4();
Obj8004DEB0 *func_800AFEB4(u8 arg0, Obj8004DEB0 *arg1, void (*arg2)());
extern u8 D_800B815C[];
extern u8 D_800B83F4[];
void func_8006F8C0();
Obj800ADB40 *func_8006F79C(Obj80068A20 *arg0, s16 arg1);
Obj8004FB28 *func_8007BCE8(u8 arg0);
/* func_8006A2C4's grid: the item pointer at 0xA8 and, in its part at 0x7C, the scroll at 0x4C. */
typedef struct Sub6A2C4 {
    u8 _pad0[0x2C];
    u8 * __ptr32 unk2C;
    u8 _pad30[0x1C];
    u16 unk4C;
} Sub6A2C4;
typedef struct View6A2C4 {
    u8 _pad0[0x7C];
    Sub6A2C4 unk7C;
} View6A2C4;
extern u8 D_800B7EE0[];
void func_800556A8();
/* func_800804F0's task: from 0x7C its owner, callback, two arrows and the page counts. */
typedef struct Sub804F0 {
    Obj8004DEB0 * __ptr32 unk0;
    s32 unk4;
    Obj8004DEB0 * __ptr32 unk8;
    Obj8004DEB0 * __ptr32 unkC;
    u8 unk10;
    u8 unk11;
    u8 unk12;
} Sub804F0;
typedef struct Obj800804F0 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Sub804F0 unk7C;
} Obj800804F0;
void func_80080EB0();
void func_80080618();
/* Nine bytes copied as a whole ("INFINITY" and its NUL, func_80090D60). */
typedef struct Str9 {
    u8 s[9];
} Str9;
void func_800A7818();
void func_800A74A4();
/* A stream sector's header (libpress StHEADER, as Sony's movie sample reads it). */
typedef struct StHeader {
    u16 id;
    u16 type;
    u16 secCount;
    u16 nSectors;
    u32 frameCount;
    u32 frameSize;
    u16 width;
    u16 height;
} StHeader;
#ifndef AC_NATIVE
s32 StGetNext(u32 **addr, u32 **header);
#endif
extern s16 D_8017F44C;
extern s32 D_8017F448;
extern s32 D_800BDCBC;
extern s32 D_800BDCC0;
#ifndef AC_NATIVE
void SsSeqStop(s16 seq);
#endif
#ifndef AC_NATIVE
void SsSeqClose(s16 seq);
#endif
#ifndef AC_NATIVE
void SsVabClose(s16 vab);
#endif
#ifndef AC_NATIVE
void SsUtAllKeyOff(s32 mode);
#endif
/* func_80051DF0's box task: its owner, callback and text, its part (0x88) and box (0x90-0x96). */
typedef struct Obj80051DF0 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    u8 * __ptr32 unk84;
    s16 unk88;
    u8 _pad8A[0x2];
    Obj8004DEB0 * __ptr32 unk8C;
    s16 unk90;
    s16 unk92;
    s16 unk94;
    s16 unk96;
} Obj80051DF0;
void func_80051F24();
void func_80051FB0(Obj80051DF0 *arg0);
void func_800520E0();
/* func_80071328's page: the two items at 0x80, its page at 0x89. */
typedef struct Obj80071328 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    Obj8004DEB0 * __ptr32 unk80;
    Obj8004DEB0 * __ptr32 unk84;
    u8 _pad88[0x1];
    u8 unk89;
} Obj80071328;
void func_8007145C();
extern u8 D_80048510[];
extern u8 D_80031BD4[];
extern u8 D_8004BD20[];
/* 0xA0 bytes, byte-aligned, copied as a whole (func_8007250C). */
typedef struct BlkA0 {
    u8 b[0xA0];
} BlkA0;
extern u8 D_80031A94[];
extern s32 D_800485F4;
void func_80083A58();
/* Two words seen as a struct, as func_8007250C clears D_800485F0 and D_800485F4 (its stores then stay ahead of a field load). */
typedef struct Pair32 {
    u32 a;
    u32 b;
} Pair32;
extern u8 D_800B6F58[];
extern u8 D_8004C19C[];
void func_80056EF4(u8 *arg0, u8 *arg1);
void func_8007BB48(Obj8004DEB0 *arg0);
extern u8 D_800B81BC[];
Obj8004FB28 *func_8006FE58(s16 arg0);
void func_80050D58(void);
/* func_800AD198's screen: the player it saves for at 0x81. */
typedef struct Obj800AD198 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x9];
    u8 unk81;
} Obj800AD198;
extern u8 D_80048538[];
void func_800A9614();
void func_800AD2D8();
void func_80074F5C(s32 arg0, u8 *arg1);
/* func_800B32D4's screen: from 0x7C, the slot (0x98 + 0x99) and its label (0x9C). */
typedef struct Sub32D4 {
    u8 _pad0[0x1C];
    u8 unk1C;
    u8 unk1D;
    u8 _pad1E[0x2];
    u8 * __ptr32 unk20;
} Sub32D4;
typedef struct Obj800B32D4 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub32D4 unk7C;
} Obj800B32D4;
extern u8 D_800BDEFC[];
extern u8 D_800BDF08[];
void func_800B3414();
Obj8004DEB0 *func_800B3748();
void func_800B3E7C(Obj8004DEB0 *arg0);
void func_800B3E98();
/* The text line func_80097A08 fills: the read position (0x50), the next one (0x54), the write offset (0x58), a done flag (0x5C). */
typedef struct Txt97A08 {
    u8 _pad0[0x50];
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
} Txt97A08;
void func_80097A08(Txt97A08 *arg0, u8 *arg1, s32 arg2);
void func_80098268(Txt97A08 *arg0, u8 *arg1, s32 arg2);
#ifdef AC_NATIVE
Obj8004DEB0 *func_8009A218(void);
#else
void func_8009A218(void);
#endif
void func_80088AC4(Txt97A08 *arg0, u8 *arg1, s32 arg2);
Obj8004DEB0 *func_8008B778(void);
Obj8004DEB0 *func_8008B918(void);
#ifdef AC_NATIVE
Obj8004DEB0 *func_8008BAB8(void);
#else
void func_8008BAB8(void);
#endif
extern u32 D_8017E520[];
void func_8005F49C(s16 x, s16 kind, s16 dx, s16 dy, s32 ox, s32 oy);
void func_80051608(void);
void func_80051618(void);
void func_800515F8(void);
/* The twelve button mappings func_800AE838 applies from the settings. */
extern s16 D_80041230[];
/* The same twelve one symbol each, and the second set func_800AE184 swaps them with. */
extern u16 D_80041230_0, D_80041232, D_80041234, D_80041236, D_80041238, D_8004123A, D_8004123C, D_8004123E, D_80041240, D_80041242, D_80041244, D_80041246;
extern u16 D_800415CC, D_800415CE, D_800415D0, D_800415D2, D_800415D4, D_800415D6, D_800415D8, D_800415DA, D_800415DC, D_800415DE, D_800415E0, D_800415E2;
extern u8 D_80039D10;
extern u8 D_801BC44C;
/* libgpu's DRAWENV (func_80072134). */
typedef struct DrawEnvPsx {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0;
    u8 g0;
    u8 b0;
    u32 dr_env[16];
} DrawEnvPsx;
#ifndef AC_NATIVE
void SetDefDrawEnv(DrawEnvPsx *env, s32 x, s32 y, s32 w, s32 h);
#endif
extern DrawEnvPsx D_801BCEEC;
extern DrawEnvPsx D_801D6344;
void func_80072298();
/* func_8005E528's box task: owner, callback and text, its part (0x8C) and the centred box (0x94-0x9A). */
typedef struct Obj8005E528 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    s16 unk84;
    u8 _pad86[0x2];
    u8 * __ptr32 unk88;
    s16 unk8C;
    u8 _pad8E[0x6];
    s16 unk94;
    s16 unk96;
    s16 unk98;
    s16 unk9A;
} Obj8005E528;
void func_8005E684();
Obj8005E528 *func_8005E528(Obj8004DEB0 *arg0, void (*arg1)(), u8 *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7);
extern u8 D_800BDD08[];
void func_800A5318();
void func_800B3FFC();
/* The movie's decode environment (Sony's sample's dec). */
extern DecEnv D_8017F3FC;
extern s32 D_800417CC;
#ifndef AC_NATIVE
void StCdInterrupt(void);
#endif
void func_8005EAA0();
extern RECT D_800B7450;
extern RECT D_800B7458;
extern RECT D_800B7460;
extern RECT D_800B7468;
/* The SJIS glyph ranges: the first code of each range (highest first) and its sheet position. */
typedef struct {
    u16 code;
    u16 x;
    u16 kind;
} GlyphRange;
extern GlyphRange D_800B7470[];
extern u32 D_800B74D0[];
void func_8005F260(u8 *str, s32 x, s32 arg2, s16 cx, s16 cy);
/* The SJIS glyph ranges of func_8006599C's font, as D_800B7470's. */
extern GlyphRange D_800B75B8[];
void func_8006599C(DrawEnv201 *env);
void func_80065DBC(DrawEnv201 *env, s16 tpage, u16 clut, s16 x, u16 y, u16 u, u16 v);
void func_800660C4(DrawEnv201 *env, u8 ch, s16 x, s16 y, u8 font, u8 alt);
#ifdef AC_NATIVE
void func_800B506C(u32 *arg0, s32 arg1);
#else
void func_800B506C(void); /* libpress DecDCTout, as its matched body is written */
#endif
/* The sixteen default paint colours (func_8006C1B4 restores them). */
extern Elem8006F708 D_800B7E08[];
extern RECT D_800B811C;
extern RECT D_800B8124;
/* The paint screen (func_8006A14C): its item list (0xA8), six sprites (0xAC-0xC0) and the cursor bytes from 0xC5. */
typedef struct Obj8006A14C {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x30];
    u8 * __ptr32 unkA8;
    Obj8004DEB0 * __ptr32 unkAC;
    Obj8004DEB0 * __ptr32 unkB0;
    Obj8004DEB0 * __ptr32 unkB4;
    Obj8004DEB0 * __ptr32 unkB8;
    Obj8004DEB0 * __ptr32 unkBC;
    Obj8004DEB0 * __ptr32 unkC0;
    u8 _padC4[0x1];
    u8 unkC5;
    u8 unkC6;
    u8 unkC7;
    u16 unkC8;
} Obj8006A14C;
#ifdef AC_NATIVE
struct Obj80051C20;
struct Obj80051C20 *func_8006AE88(s8 *arg0, s8 *arg1);
#else
void func_8006AE88(s8 *arg0, s8 *arg1);
#endif
extern s32 D_8017F478[];
extern s32 D_8017F458[];
extern s32 D_8017F45C;
extern s32 D_8017F460;
void func_800A78A0();
void func_800A771C();
/* A part's 16-byte table entry as func_800800A4 reads it. */
typedef struct Part16 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    u8 _pad6[0x6];
    s32 unkC;
} Part16;
void func_800804DC();
void func_800800A4(s16 arg0, s16 arg1, s16 arg2);
/* func_8007F9C4's task: its part (0x7C, with letter codes at 0x85 and 0x86) and channel letter (0x80). */
typedef struct Sub7F9C4 {
    u8 * __ptr32 unk0;
    u8 unk4;
} Sub7F9C4;
typedef struct Obj8007F9C4 {
    u8 _pad0[0x48];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x28];
    Sub7F9C4 unk7C;
} Obj8007F9C4;
/* The 4x4 table of three-byte colour entries (func_80073DDC reads it as a real 3D array, which keeps its address in the loads). */
extern u8 D_80031A64[4][4][3] AC_PS1_ALIGN(4);
extern u8 D_80031A65[];
extern u8 D_80031A66[];
void func_8007F9C4(Obj8007F9C4 *arg0, u8 a, s32 arg2, u8 b);
void func_80054A68();
void func_80054C34();
void func_800550A0();
/* func_8007AAF0's task: the part kind at 0x96 picks its rows of D_800B8204-D_800B8240. */
typedef struct Obj8007AAF0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    u8 unk7C[0x14];
    s16 unk90;
    s16 unk92;
    s16 unk94;
    u8 unk96;
    u8 _pad97[0xA];
    u8 unkA1;
    u8 _padA2[0x4];
    u16 unkA6;
    u16 unkA8;
    u8 _padAA[0x1];
    u8 unkAB;
    s16 unkAC;
} Obj8007AAF0;
extern u8 D_800B8204[];
extern u8 D_800B8210[];
extern u8 D_800B821C[];
extern u16 D_800B8228[];
extern u8 D_800B8240[];
void func_800788C8();
/* The credits page's three labels (func_80094EC0). */
extern Obj80056EF4 * __ptr32 volatile D_8019C1A0;
extern Obj80056EF4 * __ptr32 D_8019C1A4;
extern Obj80056EF4 * __ptr32 D_8019C1A8;
extern u8 D_800B8C74[];
extern u8 D_800B8BA8[];
void func_80095044(void);
/* The slot list's task (func_8008405C): from 0x7C its owner, callback, the two arrow labels, the up to five marks and labels
   func_80084474 lays out, the slot count (0x49) and the first slot shown (0x4A). */
typedef struct Sub84474 {
    Obj8004DEB0 * __ptr32 unk0;
    void (* __ptr32 unk4)();
    Obj80056EF4 * __ptr32 unk8;
    Obj80056EF4 * __ptr32 unkC;
    u8 _pad10[0x4];
    Obj80056EF4 * __ptr32 unk14[5];
    u8 _pad28[0x4];
    Obj8004DEB0 * __ptr32 unk2C[5];
    u8 _pad40[0x8];
    u8 unk48;
    u8 unk49;
    u8 unk4A;
    u8 unk4B;
    u8 unk4C;
    u8 unk4D;
    u8 unk4E;
} Sub84474;
typedef struct Obj80084474 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Sub84474 unk7C;
} Obj80084474;
void func_80084758();
extern u8 D_800B8568[];
extern u8 D_800BB11C[];
/* The option parts as structs (the same address): a member by variable index stays inside a loop, where the
   u8 array's base is hoisted. */
typedef struct OptPart {
    u8 label[0x12];
    u8 name[0x12];
    s32 unk24;
    u8 slots;
    u8 _pad29[3];
} OptPart;
extern OptPart D_800BB11C_p[];
/* func_80084884's two two-digit counts, three bytes apart. */
extern u8 D_8017EF04[];
/* Fields of the parts tables by their own address: a part's slots (D_800BB11C + 0x28), its name (+0x12), a core's slots (D_800B944C + 0x36). */
extern u8 D_800BB144[], D_800BB12E[], D_800B9482[];
s32 func_80016A84(s32 arg0);
/* The defaults func_8005ACF4 restores: twelve part counts, the slot bits and two 0xA0-byte blocks. */
extern u8 D_800B70C4[];
extern u16 D_800B70D0;
extern u8 D_800B70D4[];
extern u8 D_80031B34[];
extern u8 D_80031B0E[];
extern u8 D_800B7174[];
/* func_8005AE8C's second set of defaults. */
extern u8 D_800B7214[];
extern u16 D_800B7220;
extern u8 D_800B7224[];
extern u8 D_800B72C4[];
/* The RECT func_8005B12C moves VRAM through, and its two fixed ones. */
extern RECT D_8017E518;
extern u8 D_800B7374[];
extern u8 D_800B737C[];
/* Three bytes copied as a whole (func_8005B2CC's 4x4 tables). */
typedef struct Blk3 {
    u8 b[3];
} Blk3;
/* A 12- and an 18-byte message copied as a whole, byte-aligned (func_800714FC). */
typedef struct Blk12 {
    u8 b[12];
} Blk12;
typedef struct Blk18 {
    u8 b[18];
} Blk18;
/* 0x24 bytes copied as a whole (func_8005B2CC). */
typedef struct Blk24 {
    u8 b[0x24];
} Blk24;
/* The link garage's colours as their records (the same addresses): the two players' 4x4 at D_8004AC60 and the
   garage's at D_80031A64. Indexed by name, the address folds as retail's: slot, then row, then column. */
extern Blk3 D_8004AC60_b[2][4][4];
extern Blk3 D_80031A64_b[4][4] AC_PS1_ALIGN(4);
/* The link's loaded models and their sizes as two sets of thirty (D_80041A10, D_80041858). */
extern u32 * __ptr32 D_80041A10_2[2][30];
extern s16 D_80041858_2[2][30] AC_PS1_ALIGN(4);
/* The link's twelve part bytes per player (D_80040830). */
extern u8 D_80040830_2[2][12];
extern u8 D_800B73A8[];
extern u8 D_800B73E0[];
extern u8 D_800B73D8[];
extern u8 D_800B7384[];
/* func_8005CC48's task: 1 at 0x7C. */
typedef struct Obj8005CC48 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s16 unk7C;
} Obj8005CC48;
extern s16 D_800B8FA4[];
void func_8005CDEC();
/* The load queue: sixteen 0x28-byte entries (a live flag at 0, the buffer at 0xC), then its next-free and current pointers
   (D_8004A260 and D_8004A264, which func_800517C8 reads by those names). */
typedef struct Ent28 {
    u8 unk0;
    u8 unk1;
    u8 _pad2[0xA];
    u32 * __ptr32 unkC;
    u8 _pad10[0x18];
} Ent28;
typedef struct Pool28 {
    Ent28 e[16];
    Ent28 * __ptr32 unk280;
    Ent28 * __ptr32 unk284;
} Pool28;
extern Pool28 D_80049FE0;
/* Each of the ten parts' 64-bit owned mask (func_80083A58) and its count of entries. */
extern u32 * __ptr32 D_800B89E8[];
extern s16 D_800B8A10[];
extern u32 D_800485B8;
extern u32 D_800485C0;
void func_80073DDC();
/* The list window D_801F5094[0] as func_80087AEC counts it: its entries (0), rows shown (1) and top (0x24). */
typedef struct Win87AEC {
    s8 unk0;
    s8 unk1;
    u8 _pad2[0x22];
    u16 unk24;
} Win87AEC;
void func_80086FD4();
void func_80086FFC();
void func_80088040();
void func_80096684();
void func_800968C4();
void func_800968EC();
void func_800972A0();
/* The part record tables func_8008EED4 picks from, by kind. */
extern u8 D_800B91F4[];
extern u8 D_800B944C[];
extern u8 D_800B9DF4[];
extern u8 D_800B94F4[];
extern u8 D_800BAFCC[];
extern u8 D_800BACCC[];
extern u8 D_800BABAC[];
extern u8 D_800BA3F4[];
extern u8 D_800BA79C[];
extern u8 D_800BA134[];
/* func_8007B850's task: from 0x7C its owner and the callback to give back to it. */
typedef struct Sub7B850 {
    Obj8004DEB0 * __ptr32 unk0;
    void (* __ptr32 unk4)();
} Sub7B850;
typedef struct Obj8007B850 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub7B850 unk7C;
} Obj8007B850;
void func_8007BBC0();
/* Loaded slots 1 and 2 of D_801F36D0, as func_8007B850 frees them. */
extern s32 D_801F36D4[];
void func_80066614(DrawEnv201 *env, s16 x, s16 y, u16 w, u16 h, u16 u, u16 v);
/* func_8005E710's task: from 0x7C its frame count (8), box (0x10) and part (0x14), and the box's rectangle (0x18-0x1E). */
typedef struct Sub5E710 {
    u8 _pad0[0x8];
    s16 unk8;
    u8 _padA[0x6];
    u16 unk10;
    u8 _pad12[0x2];
    Obj8004DEB0 * __ptr32 unk14;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
} Sub5E710;
typedef struct Obj8005E710 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub5E710 unk7C;
} Obj8005E710;
void func_8005E8D8(Obj8004DEB0 *arg0);
void func_80097EE8();
/* The link's loaded models: two sets of thirty (D_80041A10[30] on is D_80041A88) and their sizes (D_80041858, D_80041894). */
extern u32 * __ptr32 D_80041A10[];
extern s16 D_80041858[];
extern u8 D_8004AC60[];
extern u8 D_80039D28;
extern u8 D_80039D12;
void func_800AAF20();
/* func_8004F2CC's task: the eased position's start (rotation 0x40-0x44, position 0x48-0x50), and its part at 0x80. */
typedef struct Obj8004F2CC {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x3C];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x2];
    u8 unk7E;
    u8 unk7F;
    Obj8004F6DC * __ptr32 unk80;
} Obj8004F2CC;
void func_8004F4A4();
s32 func_80066F90();
/* The card save's own (func_80066F90): the file title, the icon palette, the icons by name letter (0x80 bytes each),
   the name's SJIS copy, and the slot's other copy back to D_8017F6D0's partner. */
extern u8 D_800B7628[];
extern s32 D_800B7668[];
/* The icons' table: 0x80 bytes per letter from 'A', at D_800B7668 + 0x20 (DATA_LABEL in fdat201.c). */
extern s32 D_800B7688_t[][0x20];
extern u8 D_8017E5A0[];
void func_800960C0(void);
/* The labels of func_8007D07C's page: four rows of four per page (from page 1). */
extern u8 * __ptr32 D_800B82BC[][4];
extern u8 D_800B84F0[];
#ifndef AC_NATIVE
s16 SsSeqOpen(u32 *addr, s16 vab);
#endif
#ifndef AC_NATIVE
void SsSeqPlay(s16 seq, s8 mode, s16 count);
#endif
s32 func_80029BA0(char *dev);
void func_80055B3C();
void func_80055BA4();
void func_8004DEB0(Obj8004DEB0 *arg0);
#ifdef AC_NATIVE
Obj8004DEB0 *func_8004F098(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4, u16 arg5, s16 arg6);
#else
void func_8004F098(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4, u16 arg5, s16 arg6);
#endif
/* A ranking entry (func_800B2398): two name pointers and the score at 0xC. */
typedef struct Rank16 {
    u8 * __ptr32 unk0;
    u8 * __ptr32 unk4;
    s32 unk8;
    u32 unkC;
} Rank16;
extern Rank16 D_800BDFC8[16] AC_PS1_ALIGN(4);
/* The sorted ranking (D_8017F584) as its own records: indexed by name, a member stays at its symbol. */
extern Rank16 D_8017F584_r[16] AC_PS1_ALIGN(4);
/* A list of up to 64 entries' presence bits, low word first (func_8007C2F0), at the head of a 16-byte record. */
typedef struct BitRec {
    u32 * __ptr32 bits;
    u8 _pad4[0xC];
} BitRec;
extern BitRec D_800BCABC[];
typedef struct Sub7C2F0 {
    u8 _pad0[0x14];
    u16 unk14;         /* 0x90: which list */
    u8 _pad16[0x14];
    u16 unk2A;         /* 0xA6: the current entry, 0xFF for none */
} Sub7C2F0;
typedef struct Obj8007C2F0 {
    u8 _pad0[0x7C];
    Sub7C2F0 unk7C;
} Obj8007C2F0;
/* The ranking page's task (func_800B20A4). */
typedef struct ObjB20A4 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x14];
    Obj80056EF4 * __ptr32 unk90;
    u8 _pad94[0x4];
    u8 unk98;
    u8 unk99;
} ObjB20A4;
/* The ranking page's title sprite. */
extern u8 D_800BDED8[];
extern u8 D_80031BE6[];
/* The credits page's hold counters (func_800951B0). */
extern s32 D_800B8B70;
extern s32 D_800B8B74;
/* A byte seen as a struct, so it is read and written through a register (D_8019C091 in func_800951B0). */
typedef struct Byte1 {
    s8 v;
} Byte1;
/* An s16 global read as a one-field struct, so its load keeps its place after struct stores (func_80095784). */
typedef struct Half1 {
    s16 v;
} Half1;
/* The shop task func_80052134 starts (func_80052334 runs it): its owner and callback at 0x7C and 0x80, its name label at 0x84,
   and from 0x7C + 0x29 its two letters and the light flag (0x2F). */
typedef struct Sub52134 {
    Obj8004DEB0 * __ptr32 unk0;
    u8 _pad4[0x25];
    u8 unk29;
    u8 _pad2A[0x4];
    u8 unk2E;
    u8 unk2F;
} Sub52134;
typedef struct Obj80052134 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 unk3;
    u8 _pad4[0x1];
    u8 unk5;
    u8 _pad6[0x66];
    s32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    Obj8004DEB0 * __ptr32 unk7C;
    void (* __ptr32 unk80)();
    Obj80056EF4 * __ptr32 unk84;
    u8 _pad88[0x18];
    u8 unkA0;
    u8 unkA1;
    u8 unkA2;
} Obj80052134;
void func_80086654();
extern u8 D_800B6EEC[];
/* The credits page's text line (func_80093C3C), with the list's first entries per page at 0x8F. */
extern u8 D_8019C097[];
/* func_8007FB44's sprite task: placed by its part's three letters (func_8007FD48), the part at 0x7C. */
typedef struct Obj8007FB44 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
} Obj8007FB44;
extern u8 D_800B84E4[];
void func_8007FD48(Obj8007F9C4 *arg0, u8 a, s32 arg2, u8 b);
/* A colour letter's sprite task (func_8007F7B0): func_8007FB44's, with its channel letter at 0x80. */
typedef struct Obj8007F7B0 {
    u8 _pad0[0x5];
    u8 unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 * __ptr32 unkC;
    u8 _pad10[0x4];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 * __ptr32 unk7C;
    u8 unk80;
} Obj8007F7B0;
extern u8 D_800B84D8[];
/* The ranking page (func_800B27A0): six rows' rank and score texts, and their name, rank and score labels (6 each). */
extern u8 D_8017F538[];
extern u8 D_8017F54C[];
extern Obj80056EF4 * __ptr32 D_8017F684[];
void func_8006D1D8();
void func_8006DCEC();
s32 func_8006DD54();
void func_8006DF7C();
void func_8006E0A8();
void func_8006D6E8();
/* The paint screen's tool data at 0x7C as func_8006D1D8 moves the cursor: the cell size (8), the tool (0x10) and the
 * vertical and horizontal edge arrows (0x24, 0x28). */
typedef struct Sub6D1D8 {
    u8 _pad0[0x8];
    u8 unk8;
    u8 _pad9[0x7];
    u8 unk10;
    u8 _pad11[0x13];
    Obj8004DEB0 * __ptr32 unk24;
    Obj8004DEB0 * __ptr32 unk28;
} Sub6D1D8;
/* The paint cursor's key repeat: the step count and the directions last held (func_8006D1D8). */
extern u8 D_800B812C;
extern s32 D_800B8130;
void func_8006CC78();
void func_8006B250();
void func_8006F5E8(void);
void func_8006F670(struct Obj80068A20 *arg0);
/* The paint shop's current colour, taken from slot 0x86 of the palette D_8017E5D8 (func_80068C08). */
extern Elem8006F708 D_8017E618;
/* Its green and blue bytes under upstream's names (func_8006B250). */
extern Elem8006F708 D_8017E619;
extern Elem8006F708 D_8017E61A;
extern u8 D_800B7FDC[];
extern u8 D_800B7FE4[];
void func_80068E14();
/* func_800A3334's task: from 0x7C its cursor (0x14) and the two choices' labels (0x18, 0x1C; 0x94 is the first). */
typedef struct Sub800A3334 {
    u8 _pad0[0x14];
    Obj8004DEB0 * __ptr32 unk14;
    Obj80056EF4 * __ptr32 unk18;
    Obj80056EF4 * __ptr32 unk1C;
} Sub800A3334;
typedef struct Obj800A3334 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub800A3334 unk7C;
} Obj800A3334;
void func_8009C928();
/* The pilot name's 18 bytes (nine SJIS characters with the '>' and its end), copied whole by func_8009C6DC. */
typedef struct Str18 {
    u8 b[18];
} Str18;
/* The pilot name's three digits (SJIS 0x82 0x4F + d) in D_80031BE6, the last pair kept as an array. */
extern u8 D_80031BF0;
extern u8 D_80031BF1;
extern u8 D_80031BF2;
extern u8 D_80031BF3;
extern u8 D_80031BF4[];
/* D_80039D20 as an array (configs/USA/c_syms.fdat201.txt), read as [0] so its address stays in a register. */
extern u8 D_80039D20_a[];
void func_800A3554();
extern u8 D_800BDC14[];
extern u8 D_800BDC08[];
/* The movies func_800A448C plays: each one's file name and frame count. */
typedef struct Movie201 {
    u8 * __ptr32 file;
    u16 frames;
} Movie201;
extern Movie201 D_800BDC68[];
extern u8 D_800BDCB8[];
extern RECT D_800BDCC4;
extern u8 D_8017F3E8[];
#ifndef AC_NATIVE
void SsSetSerialAttr(s8 s, s8 attr, s8 mode);
#endif
#ifndef AC_NATIVE
void SsSetSerialVol(s8 s, s16 l, s16 r);
#endif
#ifndef AC_NATIVE
s32 CdMix(u8 *vol);
#endif
#ifndef AC_NATIVE
void SetDispMask(s32 mask);
#endif
s32 func_800A46AC(u8 *file, u8 arg1);
#ifndef AC_NATIVE
void SetDefDispEnv(u8 *env, s32 x, s32 y, s32 w, s32 h);
#endif
#ifndef AC_NATIVE
void PutDispEnv(u8 *env);
#endif
/* func_800A3088's task from 0x7C, as func_800A310C runs it: the two prompts, the wait count (8), the blink count (0xA), the
   blinking label (0x10), the cursor and the two choices (0x14-0x1C, func_800A3334's). */
typedef struct Sub800A310C {
    Obj8004DEB0 * __ptr32 unk0;
    Obj8004DEB0 * __ptr32 unk4;
    s16 unk8;
    s16 unkA;
    u8 _padC[0x4];
    Obj8004DEB0 * __ptr32 unk10;
    Obj80056EF4 * __ptr32 unk14;
    Obj80056EF4 * __ptr32 unk18;
    Obj80056EF4 * __ptr32 unk1C;
} Sub800A310C;
extern u8 D_80039CA8;
extern u8 D_800BDBFC[];
extern u8 D_800BDC38[];
void func_800A3334(Obj800A3334 *arg0);
/* func_8005DAB0's yes/no task: from 0x7C its cursor and the two choices' labels, the choice (0xC), its box (0x18) and the
   answer (0x1A). */
typedef struct Sub5DAB0 {
    Obj8004DEB0 * __ptr32 unk0;
    Obj8004DEB0 * __ptr32 unk4;
    Obj8004DEB0 * __ptr32 unk8;
    s16 unkC;
    u8 _padE[0xA];
    s16 unk18;
    u8 unk1A;
} Sub5DAB0;
typedef struct Obj8005DAB0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub5DAB0 unk7C;
} Obj8005DAB0;
void func_8005DCDC();
void func_800AE644();
void func_800B4054();
s32 func_800B4BD4(u8 port);
void func_80055F70(Obj8004DEB0 *arg0);
void func_80055F08(Obj8004DEB0 *arg0);
void func_8006E924(Obj80068A20 *arg0, s16 fill);
void func_8006E490(Obj80068A20 *arg0, s16 fill);
void func_8006EC38(Obj80068A20 *arg0, s16 fill);
void func_8006EF54(Obj80068A20 *arg0, s16 fill);
/* The four 256-colour palettes func_80073DDC builds (32-step ramps, two entries per step) and their VRAM rects. */
extern u16 D_8017E620[][0x100];
extern RECT D_800B859C[];
/* func_80078AAC's task: the slot kind at 0x92, the part's model task at 0x9C (its 0x42 and 0x7C set from 0xA2 and 0xA4), the
   slot and part at 0xA1 and 0xA0, the part number at 0xA6. */
typedef struct Model78AAC {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x2];
    u8 unk4;
    u8 _pad5[0x5];
    s16 unkA;
    s16 unkC;
    s16 unkE;
    u8 _pad10[0x6];
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    u16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x4];
    s32 unk58;
    s32 unk5C;
    s32 unk60;
    u8 _pad64[0xC];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u16 unk7C;      /* the part */
    u16 unk7E;
    u16 unk80;      /* its kind (D_800BCAC0's row) */
    u8 _pad82[0x2];
    struct Obj80078AAC * __ptr32 unk84;
    u16 unk88;
} Model78AAC;
void func_8007C15C();
typedef struct Obj80078AAC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x1A];
    u16 unk92;
    u8 _pad94[0x8];
    Model78AAC * __ptr32 unk9C;
    u8 unkA0;
    u8 unkA1;
    u16 unkA2;
    u16 unkA4;
    u16 unkA6;
} Obj80078AAC;
Model78AAC *func_8007BE0C(s16 slot, Obj80078AAC *task, u8 part); /* fork */
void func_8007509C();
void func_80075520();
void func_800740AC();
void func_80071A18();
extern Obj8004DEB0 * __ptr32 D_8017EF98;
extern u8 D_800B8448[];
/* libgpu's DISPENV, and the movie player's helpers defined after it (func_800A46AC). */
typedef struct DispEnvPsx {
    RECT disp;
    RECT screen;
    u8 isinter;
    u8 isrgb24;
    u8 pad0;
    u8 pad1;
} DispEnvPsx;
/* The HUD's double buffer as func_8009A83C sets it up (D_801BCE18, 0x19458 bytes each): its draw and display
   environments, then the frame layouts (D_801BCE88 is buffer 0's f). */
typedef struct HudDb201 {
    DrawEnvPsx draw;   /* 0x00 */
    DispEnvPsx disp;   /* 0x5C */
    HudFrame201 f[10]; /* 0x70 */
    u8 unk458[0x19000];
} HudDb201;
void func_800A499C(DecEnv *dec, s16 x0, s16 y0, s16 x1, s32 y1);
#ifdef AC_NATIVE
void func_800A4A04(u8 *arg0, uptr arg1);
#else
void func_800A4A04(u8 *arg0, s32 arg1);
#endif
s32 func_800A4BE8(Obj800A4BE8 *arg0);
void func_800A4DA0(DecEnv *dec);
void func_800B4FF0(u32 *arg0, s32 arg1);
#ifndef AC_NATIVE
s32 StGetBackloc(u8 *loc);
#endif
#ifndef AC_NATIVE
void StUnSetRing(void);
#endif
#ifndef AC_NATIVE
void PutDrawEnv(DrawEnvPsx *env);
#endif
void func_800A4A74();
/* libcd's CdlLOC: minute, second, sector, track. */
typedef struct CdLoc4 {
    u8 b[4];
} CdLoc4;
/* func_800ADE38's yes/no box (func_800ADD70 builds it): the cursor and two labels, the choice at 0x88 (1 = yes), the box at
   0x94, the answer at 0x96 and the layout at 0x97 (vertical keys when set); SubADE38 is the same fields from 0x7C. */
typedef struct SubADE38 {
    Obj80056EF4 * __ptr32 unk0;
    Obj80056EF4 * __ptr32 unk4;
    Obj80056EF4 * __ptr32 unk8;
    s16 unkC;
    u8 _padE[0xA];
    s16 unk18;
    u8 unk1A;
    u8 unk1B;
} SubADE38;
typedef struct ObjADE38 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj80056EF4 * __ptr32 unk7C;
    u8 _pad80[0x8];
    s16 unk88;
    u8 _pad8A[0xD];
    u8 unk97;
} ObjADE38;
void func_800AE128();
/* func_8008DF6C's task: the two arrows it opens at 0x7C and 0x80. */
typedef struct ObjDF6C {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj8004DEB0 * __ptr32 unk7C;
    Obj8004DEB0 * __ptr32 unk80;
} ObjDF6C;
/* The shop list's two draw environments (func_8008DF6C centres their offsets). */
extern DrawEnvPsx D_801BD1A8;
extern DrawEnvPsx D_801D6600;
/* The list window D_801F5094[0] as func_80088040 fills it: entries (0), rows (1), the rows' text tasks from 0x28 and the
   34-byte text lines from 0x23F. */
typedef struct Win88040 {
    s8 unk0;
    s8 unk1;
    u8 _pad2[0x26];
    Obj8004DEB0 * __ptr32 unk28[5];
    Obj80056EF4 * __ptr32 unk3C[5];
} Win88040;
void func_80087EB8(u8 id, u8 row);
void func_80087F58(u8 id, u8 row);
void func_80088334();
extern u8 D_800B8B04[];
extern u8 D_800B8A74[];
extern s16 D_800B8F44[];
/* The link's per-player garage copies func_800AAC20 restores: the 0xA0-byte block, the page halfword. */
extern u8 D_80040E60[];
char *func_8002A470(char *dst, char *src); /* libc strcpy */
extern s16 D_80039D1C[];
extern u8 D_800B8B90[];
extern s32 D_800B7E58;
/* The paint palette's alpha bytes, and the three VRAM areas func_8006BF84 saves and loads. */
extern Elem8006F708 D_8017E5DB[];
extern RECT D_800B810C;
extern RECT D_800B8114;
extern RECT D_800B8104;
/* The emblem slots' palette and image RECTs (func_8006ABA4), 16 of each. */
extern RECT D_800B7FEC[];
extern RECT D_800B806C[];
void func_8006ADE0();
void func_8005D21C(u8 *arg0, s16 arg1, s16 arg2);
void func_800AD730();
/* func_800AD4F8's RECT: the same as func_800A5F90's, which retail does not share. */
typedef struct RectAD4F8 {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RectAD4F8;
/* The legs records' energy limit (0x32) and draw (0x28), by their own names (func_8008935C). */
extern u8 D_800B947E[];
extern u8 D_800B9474[];
/* The shop menu's light matrices (func_8008CD38) and its labels. */
extern s16 D_800B9044[];
extern s16 D_800B8FC4[];
extern u8 D_800B8B78[];
extern u8 D_800B8BE4[];
void func_80094E08(void);
/* The shop's lists (func_8008D060): from D_8019C11C the ten categories' counts, from 0x90 each entry's category
   (D_8019C1AC) and from 0x130 its index in it (D_8019C24C); from D_8019C0EC the entry count and, from 0x3A, each category's
   first entry. */
extern u8 D_8019C11C[];
extern s16 D_8019C0EC[];
void func_80090448();
void func_80090B90();
/* The name entry's tasks (func_8009760C). */
void func_800997C8(void);
Obj80056EF4 *func_8009A3B8(void);
Obj80056EF4 *func_8009A508(void);
void func_8009A658(void);
void func_8009A714(void);
void func_8009A4FC(Obj8004DEB0 *arg0);
void func_8009A64C(Obj8004DEB0 *arg0);
void func_8009A708(Obj8004DEB0 *arg0);
void func_8009A7DC(Obj8004DEB0 *arg0);
void func_80099E30(Obj8004DEB0 *arg0);
Obj8004DEB0 *func_80098550();
void func_800978A8(Obj8004DEB0 *arg0);
/* func_800A3564's task: a flag at 1, the yes/no cursor's label at 0x90 (its row in unk4C), a byte at 0x9E. */
typedef struct Obj800A3564 {
    u8 _pad0[0x1];
    u8 unk1;
    u8 _pad2[0x72];
    void (* __ptr32 unk74)();
    u8 _pad78[0x18];
    Obj8004DEB0 * __ptr32 unk90;
    u8 _pad94[0xA];
    u8 unk9E;
} Obj800A3564;
extern u8 D_80039C5E;
void func_800A4F44(void);
void func_800B1F20(void);
/* The memory card file func_800B4BD4 loads: its name (0x12 bytes, one per port, copied by an inlined memcpy), then the seven images. */
extern s32 D_8004DBEC[];
extern s32 D_8004DC00[];
#ifndef AC_NATIVE
void *memcpy(void *dst, const void *src, unsigned int n);
#endif
extern RECT D_800BE204;
/* The one-emblem load's image and palette rectangles (func_800B498C). */
/* The emblem save's VRAM rectangles (func_800B4398: x and y by name, as func_800B4BD4's D_800BE204) and its title and
   icon data. */
extern RECT D_800BE1F4;
extern s16 D_800BE1F6;
extern RECT D_800BE1FC;
extern s16 D_800BE1FE;
extern u8 D_800BE114[];
extern s32 D_800BE154[];
extern s32 D_800BE174[];
extern RECT D_800BE10C;
extern RECT D_800BE104;
extern s16 D_800BE206;
extern RECT D_800BE20C;
extern s16 D_800BE20E;
#ifndef AC_NATIVE
char *strcat(char *dst, char *src);
#endif
#ifndef AC_NATIVE
s32 open(char *name, s32 mode);
#endif
void func_80029B90(s32 fd);
/* A card directory entry (libapi's DIRENTRY), as firstfile (func_80029BB0) and nextfile (func_80029BC0) fill it. */
typedef struct Dir201 {
    char name[20];
    s32 attr;
    s32 size;
    struct Dir201 * __ptr32 next;
    s32 head;
    char system[4];
} Dir201;
Dir201 *func_80029BB0(char *name, Dir201 *dir);
Dir201 *func_80029BC0(Dir201 *dir);
/* The card's saves as func_80066CB0 lists them: each one's 0x24-byte title, a halfword and a word from its header. */
typedef struct Save5098 {
    Blk24 title;
    s16 unk24;
    s32 unk28;
} Save5098;
extern Save5098 D_801F5098[];
/* A part's offset (x, y, z) as func_80080224 adds them: D_800BCAC0's second pointer, the frame parts' D_800BC428 and the
   per-frame mounts of D_800BC440 (five per frame). */
typedef struct Pos8 {
    u16 x;
    u16 y;
    u16 z;
    u16 pad;
} Pos8;
typedef struct Tab16Pos {
    Lim16 * __ptr32 p;
    Pos8 * __ptr32 pos;
    u8 _pad8[0x8];
} Tab16Pos;
extern Pos8 D_800BC428[];
extern Pos8 D_800BC440[][5];
/* The weapon arms' mounts by the arms (D_800BC638 for normal arms, D_800BC6B8 with D_800BC968 by the legs for weapon
 * arms) and func_800B3748's model task: its variant (0xC), kind (0xE), slot (0x7C) and owner (0x80). */
extern Pos8 D_800BC638[];
extern Pos8 D_800BC6B8[];
extern Pos8 D_800BC968[];
typedef struct Task3748 {
    u8 _pad0[0x2];
    u8 unk2;
    u8 _pad3[0x3];
    u8 unk6;
    u8 _pad7[0x3];
    s16 unkA;
    u16 unkC;
    u16 unkE;
    u8 _pad10[0x6];
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40;
    s16 unk42;
    s16 unk44;
    u8 _pad46[0x2];
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 _pad54[0x18];
    struct Obj8004DEB0 * __ptr32 unk6C;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u16 unk7C;
    u8 _pad7E[0x2];
    struct Obj8004DEB0 * __ptr32 unk80;
    struct Obj8004DEB0 * __ptr32 unk84;
} Task3748;
Obj8004DEB0 *func_80080224(u16 type, s32 arg1, s16 flags);
/* The link menu's cursor task (func_800AB584): the menu's two item tasks at 0x84 and 0x88, reached through 0x7C, and
   the entry index saved at 0x82. */
typedef struct LinkMenu84 {
    u8 _pad0[0x8];
    Obj8004DEB0 * __ptr32 unk8;
    Obj8004DEB0 * __ptr32 unkC;
} LinkMenu84;
typedef struct ObjAB584 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    u8 _pad7C[0x6];
    u8 unk82;
    u8 _pad83[0x9];
} ObjAB584;
void func_800A9AFC();
void func_80096E60();
void func_8009760C();
extern u8 D_800B8D54[];
extern u8 D_800B8CD0[];
extern s16 D_800B8F28[];
/* The stats panel (func_80075520): three values and their limits, two more values, and the seven-character fields. */
extern s32 D_8004AC38;
extern s32 D_8004AC3C;
extern s32 D_8004AC40;
extern s32 D_8004AC44;
extern s32 D_8004AC48;
extern s32 D_8004AC4C;
extern u16 D_8004AC50[];
extern u8 D_8017EE48[][7];
extern u8 D_8004BEA8[];
extern u8 D_8004BEAC[];
extern u8 D_8004BEB4[];
extern u8 D_8004BEBC[];
extern u8 D_8004BEC0[];
/* The garage's part-change task (func_800551B0): its owner at 0x7C, a mode at 0x80 and a word per slot at 0x98, reached
   through 0x7C; the slot (0xA4) and the part (0xA6 plus the signed step at 0xA2). */
typedef struct Garage7C {
    Obj8004DEB0 * __ptr32 unk0;
    s32 unk4;
    u8 _pad8[0x14];
    s32 unk1C[2];
} Garage7C;
typedef struct Obj800551B0 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x2A];
    u8 unkA2;
    u8 _padA3;
    u8 unkA4;
    u8 _padA5;
    u8 unkA6;
} Obj800551B0;
/* The blocks the card load copies out of its 0xE80-byte buffer (func_80067CF0): word-aligned 0x38, 0x40 and 0x60,
   byte-aligned 0x30. */
typedef struct Blk38 {
    s32 w[0xE];
} Blk38;
typedef struct Blk40 {
    s32 w[0x10];
} Blk40;
typedef struct Blk60 {
    s32 w[0x18];
} Blk60;
typedef struct Blk30b {
    u8 b[0x30];
} Blk30b;
extern RECT D_800B7618;
extern RECT D_800B7620;
/* The two card file names, "bu00:BASCUS-94182" and "bu10:...", shared with the save (func_80066F90). */
extern s32 D_8004B700[];
extern s32 D_8004B714[];
u8 func_80067CF0(u8 slot, s16 part);
void func_80073718();
void func_80073B7C();
extern u8 D_800B6FCC[];
extern u8 D_800B6FD4[];
/* The title menu's slide (func_8004E894): six items at 0x80, each with a label task at 0x80; the direction (0xAF), the
   step (0xB0) and the selected item (0xAE). */
typedef struct ItemE894 {
    u8 _pad0[0x40];
    s16 unk40;
    s16 unk42;
    u8 _pad44[0x3C];
    struct ItemE894 * __ptr32 unk80;
} ItemE894;
typedef struct ObjE894 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x8];
    ItemE894 * __ptr32 unk80[6];
    u8 _pad98[0x16];
    s8 unkAE;
    s8 unkAF;
    u8 unkB0;
} ObjE894;
extern s16 D_800B6EAC[];
/* The first two rows of four colour matrices, read and stepped one halfword at a time (func_8004E894): D_800B8E44 (A),
   D_800B8E84 (B), D_800B8EA4 (C) and D_800B8EC4 (D). */
extern s16 D_800B8E46, D_800B8E4A, D_800B8E4C, D_800B8E50, D_800B8E52, D_800B8E84;
extern s16 D_800B8E86, D_800B8E8A, D_800B8E8C, D_800B8E90, D_800B8E92, D_800B8EA4;
extern s16 D_800B8EA6, D_800B8EAA, D_800B8EAC, D_800B8EB0, D_800B8EB2, D_800B8EC4;
extern s16 D_800B8EC6, D_800B8ECA, D_800B8ECC, D_800B8ED0, D_800B8ED2;
void func_8004F024();
/* A HUD window's open/close task (func_8005BF0C, func_8005C6CC): its rectangle at 0x7C and target at 0x8A, reached through 0x7C, and
   its frame layout (0x88). */
typedef struct WinRect7C {
    s16 x, y, w, h;
    s16 unk8, unkA;
    u8 _padC[0x2];
    s16 tx, ty, tw, th;
} WinRect7C;
typedef struct ObjC6CC {
    u8 _pad0;
    u8 unk1;
    u8 _pad2[0x6];
    s16 unk8;
    u8 _padA[0x72];
    s16 unk7C, unk7E, unk80, unk82;
    u8 _pad84[0x4];
    s16 unk88;
} ObjC6CC;
/* A task's head as func_800501BC sets it up: its pool's buffer pair (0x18, 0x1C), its matrix (0x20), its list (0x68). */
typedef struct TaskHead {
    u8 unk0, unk1, unk2, unk3, unk4, unk5, unk6;
    u8 _pad7;
    s16 unk8;
    u8 _padA[0xE];
    u8 * __ptr32 unk18;
    u8 * __ptr32 unk1C;
    MATRIX unk20;
    u8 _pad40[0x28];
    u8 * __ptr32 unk68;
    s32 unk6C;
    u8 _pad70[0x60];
} TaskHead;
/* The task pools (0xD0 bytes a task), their lists and their 0x1600-byte buffer pairs (func_800501BC). */
extern Obj8004DEB0 D_801A3628[];
extern Obj8004DEB0 D_801A4738[];
extern Obj8004DEB0 D_801A7178[];
extern Obj8004DEB0 D_801A9BB8[];
extern Obj8004DEB0 D_801AD638[];
extern Obj8004DEB0 D_801B10B8[];
extern Obj8004DEB0 D_801B4B38[];
extern Obj8004DEB0 D_801B7578[];
extern Obj8004DEB0 D_801B8F78[];
extern Obj8004DEB0 D_801BA978[];
extern Obj8004DEB0 D_801BC378[];
extern u8 D_801A2320[];
extern u8 D_801A2358[];
extern u8 D_801A2390[];
extern u8 D_801A23C8[];
extern u8 D_801A2400[];
extern u8 D_801A2438[];
extern u8 D_801A2470[];
extern u8 D_801A24A8[];
extern u8 D_801A24E0[];
extern u8 D_801A2518[];
extern u8 D_80180868[];
extern u8 D_80183468[];
extern u8 D_80186068[];
extern u8 D_80188C68[];
extern u8 D_8018B868[];
extern u8 D_8018E470[];
extern u8 D_80191070[];
extern u8 D_80193C70[];
extern u8 D_80196870[];
extern u8 D_80199470[];
extern MATRIX D_800B6ECC;
/* The list window D_801F5094[0] as func_80088DE4 resets it: its flags (2-0xE), the five item tasks at 0x3C, three words
   at 0x50, the 0x60-byte items from 0x5C, three bytes at 0x23C and the 0x100-byte text at 0x2F0. */
typedef struct Win88DE4 {
    s8 unk0, unk1, unk2, unk3, unk4, unk5, unk6, unk7;
    s8 unk8, unk9, unkA, unkB, unkC, unkD, unkE;
    u8 _padF[0x15];
    s16 unk24;
    s16 unk26;
    u8 _pad28[0x14];
    Obj80056EF4 * __ptr32 unk3C[5];
    s32 unk50[3];
    Item88A18 item[5];
    u8 unk23C[3];
    u8 _pad23F[0xB1];
    u8 unk2F0[0x100];
} Win88DE4;
void func_80015538(u8 *dst, s32 v, s32 n);
/* The window D_801F5094[0] as func_800887B8 sets its name: a flag at 9 and the name at 0x2F0. */
typedef struct Name5094 {
    u8 _pad0[0x9];
    u8 unk9;
    u8 _padA[0x2E6];
    u8 name[0x20];
} Name5094;
void func_800887B8();
void func_80088A18(s32 arg0);
void func_800891BC(Obj8004DEB0 *arg0);
/* The link's garage restore (func_800A9118): the VRAM copy rectangle, the saved page bytes and the saved 4x4 table. */
extern RECT D_8017F4C0;
extern u8 D_80039D29;
extern u8 D_80039D13;
extern s8 D_8004AC90[4][4][3];
void func_800A94F4();
/* A HUD window's draw task as func_8005B648 (and func_8005C2D0, closing to its centre at 0x8A) starts it: sprite 0x57E (0x14), its frame layout (0x88) by kind, its
   rectangle at 0x7C and sprite at 0x84. */
typedef struct HudWinTask {
    u8 unk0, unk1, unk2, unk3, unk4, unk5;
    u8 _pad6[0x4];
    s16 unkA;
    u8 _padC[0x8];
    s16 unk14;
    s16 unk16;
    u8 _pad18[0x28];
    s16 unk40, unk42, unk44;
    u8 _pad46[0x2];
    s32 unk48, unk4C, unk50;
    u8 _pad54[0x1C];
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    s16 unk7C, unk7E, unk80, unk82;
    s16 unk84, unk86, unk88, unk8A;
    s16 unk8C, unk8E, unk90;
} HudWinTask;
void func_8005C6CC(ObjC6CC *arg0);
void func_8005BF0C(ObjC6CC *arg0);
extern u8 D_80031A62;
/* The second list window D_80180860[0] as func_80098550 resets it: flags (2-0xF), the five item tasks at 0x64, three
   words at 0x78, the items from 0x264, three bytes at 0x444, and the texts at 0x520 (0x13 bytes) and 0x56C. */
typedef struct Win98550 {
    s8 unk0, unk1, unk2, unk3, unk4, unk5, unk6, unk7;
    s8 unk8, unk9, unkA, unkB, unkC, unkD, unkE, unkF;
    u8 _pad10[0x16];
    s16 unk26;
    u8 _pad28[0x3C];
    Obj80056EF4 * __ptr32 unk64[5];
    s32 unk78[3];
    u8 _pad84[0x1E0];
    Item88A18 item[5];
    u8 unk444[3];
    u8 _pad447[0xD9];
    u8 unk520[0x4C];
    u8 unk56C[0x100];
} Win98550;
void func_80098968();
void func_800981BC(s32 arg0);
void func_80097F30();
/* The shop's buy-list task (func_8008E260): its two arrow tasks at 0x7C and 0x80. */
typedef struct ObjE260 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj8004DEB0 * __ptr32 unk7C;
    Obj8004DEB0 * __ptr32 unk80;
} ObjE260;
void func_80095778();
void func_8008E6C4();
void func_800902EC();
void func_8008C120();
/* The part info panel (func_8007509C): its six text tasks, the four seven-character fields, the blank name, kind 3's
   record table. */
extern Obj8004DEB0 * __ptr32 D_8017EF80;
extern Obj8004DEB0 * __ptr32 D_8017EF84;
extern Obj8004DEB0 * __ptr32 D_8017EF88;
extern Obj8004DEB0 * __ptr32 D_8017EF8C;
extern Obj8004DEB0 * __ptr32 D_8017EF90;
extern Obj8004DEB0 * __ptr32 D_8017EF94;
extern u8 D_8017EE2C[];
extern u8 D_800BB870[];
extern u8 D_800BAADC[];
/* The parts tables as records (func_80071A18): the price (0x24), energy (0x28), weight (0x2A) and the third stat (0x2C)
 * sit at the same offsets in every kind; the legs' limit at 0x32; the two defences at 0x2E and 0x30 (func_80085640). */
typedef struct PartStat44 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
} PartStat44;
typedef struct PartStat48 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u16 x2C;
    u8 _pad2E[0x2];
} PartStat48;
typedef struct PartStat52 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u8 _pad34[0x0];
} PartStat52;
typedef struct PartStat56 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u8 _pad34[0x4];
} PartStat56;
typedef struct PartStat60 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u8 _pad34[0x8];
} PartStat60;
typedef struct PartStat72 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u16 x34;
    u16 x36;
    u16 x38;
    u8 _pad3A[0x6];
    u16 x40;
    u8 _pad42[0x6];
} PartStat72;
typedef struct PartStat96 {
    u8 _pad0[0x24];
    s32 price;
    u16 en;
    u16 wt;
    u8 x2C;
    u8 _pad2D;
    u16 x2E;
    s16 slot[4][6]; /* 0x30: four 12-byte entries, their first two halfwords summed by func_80085640; [0][4] at 0x38 */
} PartStat96;
extern PartStat60 D_800B91F4_r[];
extern PartStat56 D_800B944C_r[];
extern PartStat72 D_800B94F4_r[];
extern PartStat52 D_800B9DF4_r[];
extern PartStat44 D_800BA134_r[];
extern PartStat52 D_800BA3F4_r[];
extern PartStat52 D_800BAADC_r[];
extern PartStat48 D_800BABAC_r[];
extern PartStat96 D_800BACCC_r[];
extern PartStat48 D_800BAFCC_r[];
/* The AC stats screen (func_80085640): the weapons' power tables (24-byte records, the power first), the grade letters,
   its text lines and the radar block. */
typedef struct Power24 {
    u16 v;
    u8 _pad2[0x16];
} Power24;
extern Power24 D_800BB314[];
extern Power24 D_800BB3D4[];
extern Power24 D_800BB554[];
extern u8 D_8004CA68[];
extern u8 D_8004CA70[];
extern u8 D_8004CA78[];
extern u8 D_8004CA88[];
extern u8 D_8004CA94[];
extern u8 D_8017EF0C[];
extern u8 D_8017EF20[];
extern u8 D_8017EF30[];
extern u8 D_8017EF37[];
extern u8 D_8017EF5A[];
extern u8 D_8017EF61[];
extern u8 D_8017EF68[];
extern u8 D_8017EF6F[];
extern u8 D_8017EF76[];
extern u8 D_800411F4[];
void func_8008630C();
/* func_8007509C's task: the part kind at 0x90 and the part at 0xA6, reached through 0x7C. */
typedef struct Part7C {
    u8 _pad0[0x14];
    u16 unk14;
    u8 _pad16[0x14];
    u16 unk2A;
} Part7C;
u8 func_80083C00(u16 arg0, s8 arg1);
/* A part record seen at its kind's size: the name, then three stats at 0x28 (func_8007509C). */
typedef struct PartRec44 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
} PartRec44;
typedef struct PartRec48 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0x2];
} PartRec48;
typedef struct PartRec52 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0x6];
} PartRec52;
typedef struct PartRec56 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0xA];
} PartRec56;
typedef struct PartRec60 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0xE];
} PartRec60;
typedef struct PartRec72 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0x1A];
} PartRec72;
typedef struct PartRec96 {
    u8 name[0x28];
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E[0x32];
} PartRec96;
/* The link's garage restore task (func_800AA710): whether the link ran (0x7F) and the mode it left (0x81). */
typedef struct Link7F {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x7];
    u8 unk7F;
    u8 unk80;
    u8 unk81;
} Link7F;
void func_800AAB98();
void func_80096FFC();
void func_80097930();
/* The emblem menu's grid (func_8005616C): the column (0xA8) and row (0xA9), reached through 0x7C. */
typedef struct Grid7C {
    u8 _pad0[0x2C];
    u8 col;
    u8 row;
} Grid7C;
void func_800566AC();
void func_800567B8();
void func_80056B60();
extern u8 D_8004B190[];
void func_8008CCA8();
void func_8008DD48();
/* The pad block from D_801A2550 seen as one struct (the pad-block bodies): the latched keys, the two repeat delays, the
   keys held this frame (0x18) and last frame (0x1C). D_801A2550_pad is named in configs/USA/c_syms.fdat201.txt. */
typedef struct PadState {
    s32 rep;
    s16 delay;
    s16 delay2;
    u8 _pad8[0x4];
    s16 delayB;  /* 0x0C: the second pad's (func_800A9AFC) */
    s16 delay2B; /* 0x0E */
    u8 _pad10[0x8];
    s32 press;
    s32 prev;
} PadState;
extern PadState D_801A2550_pad;
void func_800A3D90();
void func_800A3E5C();
void func_800A3D30();
/* The emblem file menu's task (func_80052BD0): busy flag at 0x80, the box task at 0x84, the cursor (0xA1) and the file
   letters (0xA5, 0xAA), reached through 0x7C. */
typedef struct Menu7C {
    u8 _pad0[0x4];
    s32 unk4;
    Obj8004DEB0 * __ptr32 unk8;
    u8 _padC[0x19];
    s8 unk25;
    u8 _pad26[0x3];
    u8 unk29;
    u8 _pad2A[0x4];
    u8 unk2E;
} Menu7C;
void func_80055C2C();
void func_80052F68();
void func_8005700C();
/* The colour picker's task (func_800807CC): its two arrow tasks at 0x84 and 0x88, the entry (0x8C) and the top row
   (0x8D); the entry and top also reached through 0x7C. */
typedef struct Pick7C {
    u8 _pad0[0x8];
    Obj8004DEB0 * __ptr32 unk8;
    Obj8004DEB0 * __ptr32 unkC;
    u8 unk10;
    u8 unk11;
} Pick7C;
typedef struct Obj800807CC {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0xC];
    Obj8004DEB0 * __ptr32 unk84;
    Obj8004DEB0 * __ptr32 unk88;
    u8 unk8C;
    u8 unk8D;
} Obj800807CC;
void func_80080F40();
void func_80080B80();
void func_80080CA8();
void func_8007CCE4();
void func_8007CDD8();
void func_8007CECC();
void func_8007CBC0();
/* func_8007D254's task through 0x7C: its owner's saved handler (0x80) and the entry (0x84). */
typedef struct Ret7C {
    Obj8004DEB0 * __ptr32 unk0;
    void (* __ptr32 unk4)();
    s8 unk8;
} Ret7C;
void func_8007D640();
void func_8007DE1C();
void func_8007DF2C(Obj8004DEB0 *arg0);
void func_800A576C();
void func_800A6A04();
void func_800A6A64();
void func_800A6948();
void func_800AC4A8();
void func_800AD0D8();
void func_800AD138();
void func_800AD350();
void func_800AF5CC();
void func_800AFA50();
void func_800AF374();
void func_800B1A80();
void func_800AF4AC();
/* func_800AEF2C's task through 0x7C: its owner and the cursor (0x88). */
typedef struct Owner7C {
    Obj8004DEB0 * __ptr32 unk0;
    u8 _pad4[0x8];
    u8 unkC;
} Owner7C;
/* The paint menu's task through 0x7C (func_80069D40): the image at 0x88, the entry (0x91) and the name at 0xC4. */
typedef struct PaintMenu7C {
    u8 _pad0[0x8];
    u8 unk8;
    u8 unk9;
    u8 _padA[0x2];
    u32 * __ptr32 unkC;
    u8 _pad10[0x4];
    u8 unk14;
    u8 unk15;
    u8 _pad16[0x32];
    u8 unk48[0x10];
} PaintMenu7C;
void func_8006F590();
void func_8006B194();
void func_8006A14C();
void func_8006B080();
void func_8006AFA0();
extern u8 D_8004B758[];
extern u8 D_8004B770[];
/* The ranking entry task (func_800B2AC4): its six label tasks from 0x7C, and through 0x7C the row (0x98), the scroll
   (0x99) and the name task at 0x9C. */
typedef struct Rank7C {
    u8 _pad0[0x1C];
    u8 unk1C;
    u8 unk1D;
    u8 _pad1E[0x2];
    s32 unk20;
} Rank7C;
typedef struct ObjB2AC4 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Obj8004DEB0 * __ptr32 unk7C;
    Obj8004DEB0 * __ptr32 unk80;
    Obj8004DEB0 * __ptr32 unk84;
    Obj8004DEB0 * __ptr32 unk88;
    Obj8004DEB0 * __ptr32 unk8C;
    Obj8004DEB0 * __ptr32 unk90;
} ObjB2AC4;
void func_800B2F74();
void func_800B2EC4();
s32 func_800B2F18(u16 arg0);
void func_8006957C();
void func_80069490();
/* The key-config screen (func_800B146C): the twelve key labels' tasks (two columns) and the twelve button sprites. */
extern DrawEnv201 * __ptr32 D_8017F4D8[];
extern DrawEnv201 * __ptr32 D_8017F508[];
extern SprDesc201 D_800BDE18[12] AC_PS1_ALIGN(4);
void func_800B0CF0();
/* The overlay's main loop (func_8009B414): the tasks as it runs them (0xD0 bytes: flags 0-5, the light set 6, the draw
   kind 0xA and its arguments 0xC, 0xE, the colour set 0x16, the two buffers' packets 0x18, the matrix 0x20 built from
   the rotation 0x40, the translation 0x48 and the scale 0x58, the object record 0x68 and the parent task 0x6C), the
   active list, and the ten object matrices (rotation, translation, matrix). */
typedef struct Task9B414 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u8 unk6;
    u8 _pad7[0x3];
    u16 unkA;
    u16 unkC;
    u16 unkE;
    u8 _pad10[0x6];
    u16 unk16;
    u8 * __ptr32 unk18[2];
    MATRIX m;
    SVECTOR rot;
    VECTOR trans;
    VECTOR scale;
    struct Obj2320 * __ptr32 obj;
    struct Task9B414 * __ptr32 parent;
    void (* __ptr32 unk70)();
    void (* __ptr32 unk74)();
    void (* __ptr32 unk78)();
    u8 _pad7C[0x54];
} Task9B414;
typedef struct Obj2320 {
    SVECTOR rot;
    VECTOR trans;
    MATRIX m;
} Obj2320;
typedef struct TaskList5E8 {
    Task9B414 * __ptr32 * __ptr32 end;
    Task9B414 * __ptr32 list[1];
} TaskList5E8;
typedef struct EnvPair9B414 {
    DrawEnvPsx draw;
    DispEnvPsx disp;
} EnvPair9B414;
extern Task9B414 D_801A25E8_t[];
extern TaskList5E8 D_801BC5E8_l;
extern Obj2320 D_801A2320_r[10];
extern HudDb201 D_801BCE18[2] AC_PS1_ALIGN(4);
extern u8 D_80041B48;
extern s8 D_80041B14_s;
extern s32 D_80041B40_w;
extern u8 D_80041B10_u;
extern u8 D_80041B78;
extern u8 D_800BCB68[];
extern u8 D_800BCB70[];
extern u8 D_800BCB78[];
extern u8 D_800BCB80[];
extern u8 D_800BCB88[];
extern u8 D_800BCB90[];
extern u8 D_800BCB98[];
extern MATRIX D_800B8D84[];
extern s16 D_8017F3E0;
extern s16 D_8017F3E2;
extern s16 D_8017F3E4;
extern s16 D_8017F3E6;
#ifndef AC_NATIVE
MATRIX *TransMatrix(MATRIX *m, VECTOR *v);
#endif
#ifndef AC_NATIVE
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);
#endif
#ifndef AC_NATIVE
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
#endif
#ifndef AC_NATIVE
void SetLightMatrix(MATRIX *m);
#endif
#ifndef AC_NATIVE
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
#endif
#ifndef AC_NATIVE
void ClearOTagR(u32 *arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void DrawOTag(u32 *arg0);
#endif
#ifndef AC_NATIVE
u32 *FntFlush(s32 id);
#endif
s32 func_8009C5C0();
void func_8009B3D8();
void func_8009A83C(HudDb201 *db);
/* The garage part screen's block at 0x7C (func_80078D84): the confirm box flags (0x84, 0x85), the arm weapon parts kept for
   the arms slots (0x86 right, 0x87 left), the list (0x90), the slot (0x92), the model buffer (0x94), the part kind (0x96),
   the model task (0x9C) with its move and saved state (0xA0-0xA4), the part shown (0xA6) and loaded (0xA8), the sound bank
   (0xAB) and its base (0xAC), a box up (0xAE) and the core's option bits (0xB0). */
typedef struct Sub78D84 {
    u8 _pad0[0x8];
    u8 unk8;
    u8 unk9;
    u8 unkA;
    u8 unkB;
    u8 _padC[0x8];
    u16 unk14;
    u16 unk16;
    s16 unk18;
    u8 unk1A;
    u8 _pad1B[0x5];
    Model78AAC * __ptr32 unk20;
    u8 unk24;
    u8 unk25;
    u16 unk26;
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 _pad2E;
    u8 unk2F;
    u16 unk30;
    u8 unk32;
    u8 _pad33;
    u16 unk34;
} Sub78D84;
typedef struct Part78D84 {
    u8 _pad0[0x74];
    void (* __ptr32 unk74)();
    u8 _pad78[0x4];
    Sub78D84 sub;
} Part78D84;
extern u8 * __ptr32 D_800B824C_a[];
void func_8007AAF0(Obj8007AAF0 *arg0);
void func_8007BA10(Obj8004DEB0 *arg0);
void func_8007AC74(Obj8004DEB0 *arg0);
void func_8007C240(Obj8007C240 *arg0);
extern u16 D_800BCABA[];
#endif /* FDAT201_H */
/* The shop's stats panel (func_80090E88): each category's part records as it reads them (the two name lines, the
   price, then the stats it formats or looks up), the weapons' 24-byte records (D_800BB314's view starts 0x14 in),
   the label lists and the value strings. */
typedef struct ShopHead {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u8 x32;
    u8 x33;
    u8 x34;
    u8 x35;
    u8 x36;
    u8 _pad37;
    u16 x38;
    u8 _pad3A;
    u8 x3B;
} ShopHead;
typedef struct ShopCore {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u8 x34;
    u8 x35;
    u8 x36;
    u8 _pad37;
} ShopCore;
typedef struct ShopLegs {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u8 _pad34[0x2];
    u16 x36;
    u8 _pad38[0x8];
    u16 x40;
    u8 x42;
    u8 _pad43[0x5];
} ShopLegs;
typedef struct ShopRec52 {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u8 _pad32[0x2];
} ShopRec52;
typedef struct ShopRec52b {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u8 x2C;
    u8 _pad2D;
    u16 x2E;
    u8 x30;
    u8 x31;
    u8 _pad32[0x2];
} ShopRec52b;
typedef struct ShopRec48 {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
} ShopRec48;
typedef struct ShopRec44 {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
} ShopRec44;
typedef struct ShopRec44b {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u8 x28;
    u8 _pad29[0x3];
} ShopRec44b;
typedef struct ShopRec96 {
    u8 name[0x12];
    u8 name2[0x12];
    s32 price;
    u16 x28;
    u16 x2A;
    u8 x2C;
    u8 x2D;
    u8 _pad2E[0x32];
} ShopRec96;
typedef struct ShopWpn {
    u8 _pad0[0x6];
    u8 x6;
    u8 _pad7;
    u16 x8;
    u8 _padA[0x2];
    u16 xC;
    s16 xE;
    u8 x10;
    u8 x11;
    u8 x12;
    u8 _pad13;
    u16 power;
    u8 _pad16[0x2];
} ShopWpn;
extern ShopHead D_800B91F4_h[];
extern ShopCore D_800B944C_h[];
extern ShopLegs D_800B94F4_h[];
extern ShopRec52 D_800B9DF4_h[];
extern ShopRec44 D_800BA134_h[];
extern ShopRec52b D_800BA3F4_h[];
extern ShopRec52 D_800BAADC_h[];
extern ShopRec48 D_800BABAC_h[];
extern ShopRec96 D_800BACCC_h[];
extern ShopRec48 D_800BAFCC_h[];
extern ShopRec44b D_800BB11C_g[];
extern ShopWpn D_800BB300[];
extern ShopWpn D_800BB3C0[];
extern ShopWpn D_800BB540[];
extern u8 * __ptr32 D_800BB898[];
extern u8 * __ptr32 D_800BB8D8[];
extern u8 * __ptr32 D_800BB940[];
extern u8 * __ptr32 D_800BB90C[];
extern u8 * __ptr32 D_800BBA00[];
extern u8 * __ptr32 D_800BB9E0[];
extern u8 * __ptr32 D_800BBA20[];
extern u8 * __ptr32 D_800BB9C0[];
extern u8 * __ptr32 D_800BB97C[];
extern u8 * __ptr32 D_800BB964[];
extern u8 * __ptr32 D_800BB9A0[];
extern u8 * __ptr32 D_800BBA34[];
extern u8 * __ptr32 D_800BBA84[];
extern u8 * __ptr32 D_800BBA8C[];
extern u8 * __ptr32 D_800BBA9C;
extern u8 * __ptr32 D_800BBAA0;
extern u8 * __ptr32 D_800BBAA4[];
extern u8 * __ptr32 D_800BBAB8[];
extern u8 * __ptr32 D_800BBACC[];
extern u8 * __ptr32 D_800BBAD8[];
extern u8 D_8017F358[16][10] AC_PS1_ALIGN(4);
extern u8 * __ptr32 * __ptr32 D_800BBA58[];
extern u8 D_8017EE80[16][10];
/* The AC build (func_8009C964): the AC record it fills at D_800411F4 (0x39C per AC), its weapon slots, and the part
   tables as it reads them. */
typedef struct AcWpnBlk {
    u8 flags;
    u8 x13;
    u16 power;
} AcWpnBlk;
typedef struct AcWpn16 {
    s16 v[8];
} AcWpn16;
typedef struct AcBack6 {
    u8 a;
    u8 b;
    u16 c;
    u8 d;
    u8 e;
} AcBack6;
typedef struct AcWpn {
    u8 type;
    u8 x1;
    u8 x2;
    u8 x3;
    u8 x4;
    u8 x5;
    u8 x6;
    u8 x7;
    u8 x8;
    u8 x9;
    u8 xA;
    u8 xB;
    u8 xC;
    u8 _padD;
    u16 xE;
    u16 x10;
    u16 x12;
    s16 x14;
    s16 x16;
    u16 x18;
    u16 x1A;
    u16 x1C;
    u16 x1E;
    u16 x20;
    u8 x22;
    u8 x23;
    AcWpnBlk x24;
    s16 x28;
    AcWpn16 x2A;
    u8 _pad3A[0x2];
} AcWpn;
typedef struct AcSpec {
    u32 x0 : 16;
    u32 f16 : 1;
    u32 f17 : 1;
    u32 f18 : 1;
    u32 f19 : 1;
    u32 : 4;
    u32 x3 : 8;
    u8 _pad4;
    u8 x5;
    u8 x6;
    u8 x7;
    u8 x8;
    u8 x9;
    u8 xA;
    u8 xB;
    u8 xC;
    u8 xD;
    u8 xE;
    u8 xF;
    u16 x10;
    u16 x12;
    u16 x14;
    u16 x16;
    u16 x18;
    u16 x1A;
    u16 x1C;
    s16 x1E;
    u8 x20;
    u8 x21;
    u8 x22;
    u8 x23;
    u8 x24;
    u8 x25;
    s8 x26;
    s8 x27;
    u8 x28;
    u8 x29;
    u8 x2A;
    u8 x2B;
    u8 x2C;
    u8 x2D;
    u8 x2E;
    u8 x2F;
    u8 x30;
    u8 x31;
    u16 x32;
    u16 x34;
    u16 x36;
    u16 x38;
    u16 x3A;
    u8 _pad3C[0x18];
    u8 x54[0x10];
    AcBack6 x64;
    s16 x6A;
    u8 x6C[0x18];
    u8 x84;
    u8 _pad85;
    AcWpn wpn[4];
    u8 _pad176[0x226];
} AcSpec;
/* A weapon's record (D_800BB300 arm weapons from 8, D_800BB3C0 back weapons, D_800BB540 the rest). */
typedef struct WpnRec {
    u8 type;
    u8 x1;
    u8 x2;
    s8 x3;
    u8 x4;
    u8 x5;
    u8 x6;
    u8 x7;
    u16 x8;
    u16 xA;
    u16 xC;
    u16 xE;
    u8 x10;
    u8 x11;
    AcWpnBlk x12;
    s16 x16;
} WpnRec;
/* The generator's four 12-byte slots from 0x2E, by a weapon's x6. */
typedef struct GenSlot {
    u16 a;
    u16 b;
    u16 c;
    u16 d;
    u16 e;
    s16 f;
} GenSlot;
typedef struct GenRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u8 x2C;
    u8 _pad2D;
    GenSlot slot[4];
    u8 _pad5E[0x2];
} GenRec;
typedef struct LegsRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u16 x32;
    u16 x34;
    u8 _pad36[0x2];
    u16 x38;
    u8 x3A;
    u8 _pad3B;
    u16 x3C;
    u16 x3E;
    u16 x40;
    u8 x42;
    u8 _pad43;
    u16 x44;
    u8 _pad46[0x2];
} LegsRec;
typedef struct HeadRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u8 x32;
    u8 x33;
    u8 x34;
    u8 x35;
    u8 x36;
    u8 _pad37;
    u16 x38;
    u8 x3A;
    u8 x3B;
} HeadRec;
typedef struct CoreRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u8 _pad32[0x2];
    u8 x34;
    u8 x35;
    u8 _pad36[0x2];
} CoreRec;
typedef struct ArmsRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
    u16 x30;
    u8 _pad32[0x2];
} ArmsRec;
typedef struct BackRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    AcBack6 x2E;
} BackRec;
typedef struct BigRec {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u8 _pad2C[0x2];
    u16 x2E;
    u8 x30;
    u8 x31;
    u8 _pad32[0x2];
} BigRec;
typedef struct Rec44 {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
} Rec44;
typedef struct Rec48 {
    u8 _pad0[0x28];
    u16 x28;
    u16 x2A;
    u16 x2C;
    u16 x2E;
} Rec48;
typedef struct FrameRec {
    u8 * __ptr32 bytes;
    s8 x4;
    u8 _pad5;
    u16 x6;
    u16 x8;
    u16 xA;
    u16 xC;
    u8 _padE[0x2];
} FrameRec;
typedef struct CoreFit {
    u8 core;
    u8 _pad1[0x3];
    u8 * __ptr32 arms;
    u8 * __ptr32 legs;
} CoreFit;
extern AcSpec D_800411F4_s[];
extern HeadRec D_800B91F4_c[];
extern CoreRec D_800B944C_c[];
extern LegsRec D_800B94F4_c[];
extern ArmsRec D_800B9DF4_c[];
extern Rec44 D_800BA134_c[];
extern BigRec D_800BA3F4_c[];
extern BackRec D_800BAADC_c[];
extern Rec48 D_800BABAC_c[];
extern GenRec D_800BACCC_c[];
extern Rec48 D_800BAFCC_c[];
extern WpnRec D_800BB300_c[];
extern WpnRec D_800BB3C0_c[];
extern WpnRec D_800BB540_c[];
extern AcWpn16 D_800BD338[];
extern FrameRec D_800BD73C[];
extern CoreFit D_800BCFD8[];
void func_800A2D04(void);
extern u8 D_80031A61_a[];
extern s32 D_8004AC44_a[]; /* D_8004AC44 as an array: an in-struct store the stat table loads stay behind */
extern u8 D_80031A5B_a[];
extern u8 D_80031A5C_a[];
extern u8 D_80031A5D_a[];
extern u8 D_80039CA2_a[];
/* Volatile views of the link packet, the GetRCnt timer and the link error flag for func_800A86D0. */
extern volatile u8 D_8004A28C_v;
extern volatile u8 D_8004A298_v;
extern volatile u8 D_8004A29F_v;
extern volatile u16 D_8004A29A_v;
extern volatile u16 D_8004A29C_v;
extern volatile s32 D_800BDCD0_v;
extern volatile u8 D_800BDCD4_v;
extern u8 D_8017EF9C_c[];

typedef struct { u8 a; u8 b; } Set2_8663;
extern Set2_8663 D_80048663_s;
/* D_801F3814 as its 64 records: the lowest and highest rank, then the kind (func_80086FFC). */
typedef struct Ent801F3814 {
    s8 lo;
    s8 hi;
    s8 kind;
    u8 pad;
} Ent801F3814;
extern Ent801F3814 D_801F3814_r[];
/* fork: a double as its two words (soft-float helpers) */
typedef struct DW64 {
    u32 lo;
    u32 hi;
} DW64;
/* fork: a double as its two words with a signed high word (the arithmetic shift) */
typedef struct DW64S {
    u32 lo;
    s32 hi;
} DW64S;
/* fork: a double and its two words (the soft-float compares and __subdf3) */
typedef union DF64 {
    double d;
    DW64 w;
} DF64;
/* fork: libmath's error hook (func_800B6D84) and the soft-float helpers called before their bodies */
extern s32 D_800CF360;
extern s32 D_800CF364;
#ifndef AC_NATIVE
s32 DeliverEvent(u32 ev, s32 spec);
#endif
double func_800B6D4C(double a);
double func_800B59F4(double a, double b);
/* fork: a TMD object entry (func_800B597C) */
typedef struct TmdObj597C {
    u32 vert;
    u32 nvert;
    u32 normal;
    u32 nnormal;
    u32 prim;
    u32 nprim;
    s32 scale;
} TmdObj597C;
/* fork: soft-float helpers called before their bodies (func_800B5EEC) */
s32 func_800B61D0(DW64 a, DW64 b);
DW64 func_800B6214(s32 right, DW64 v, s32 n);
DW64 func_800B6850(DW64 a);
/* fork: helpers __muldf3 (func_800B68C4) calls before their bodies */
DW64 func_800B6BD8(u32 x, u32 y);
s32 func_800B6D84(s32 err, s32 arg);
/* fork: the 64-bit helpers __adddf3 (func_800B59F4) calls before their bodies */
DW64 func_800B5D74(DW64 a, DW64 b);
DW64S func_800B5E24(s32 right, DW64S v, s32 n);
#ifdef AC_NATIVE
extern const char D_8004DCB0[];
void func_80012298(void);
#endif
