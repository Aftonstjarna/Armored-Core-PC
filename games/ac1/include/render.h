#ifndef RENDER_H
#define RENDER_H

/*
 * Types of the mission engine's GTE render paths, shared by FDAT_202/203/204 (three builds of
 * one engine; the layouts are the same in all three). Names describe what the code writes, with
 * the evidence in docs/GTE_STATUS.md.
 */

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
#endif
#include "psyq_gte.h"
#include "psyq_gpu.h"
#include "engine.h"

/*
 * The zero word that follows a jump table in retail .rodata: the original objects 8-aligned each
 * table, so a table of an odd number of words was followed by a pad. cc1's tables are only
 * 4-aligned here (build_ac.py's rdata_word_align), so a matched function whose retail table ends
 * in a pad word is followed by JTBL_PAD() at file scope, which emits it after the table.
 */
#ifdef AC_NATIVE
#define JTBL_PAD()
#else
#define JTBL_PAD() __asm__(".section .rodata\n\t.word 0\n.section .text")
#endif

/* One projected vertex, as the rtps loops write it (FDAT_202 func_80062FFC, func_80063B94). */
typedef struct ProjVtx {
    s32 sxy;  /* SXY2 */
    s16 sz;   /* SZ3 >> 2 (gte_stszotz writes a word here); read back as a short, 0 = not drawn */
    u8 clip;  /* screen clip bits (func_80067BE0): 1 / 2 left / right, | 4 / 8 above / below; 0x1F behind */
    u8 zcls;  /* depth class (func_80067BE0): 0 = sz >= 1000, 1 = 80..999, 2 = < 80 */
    CVECTOR col;  /* per-vertex colour; col.cd != 0 on any corner = smooth-shade the face */
    s32 p;    /* IR0, the depth-cue value (gte_stdp); zeroed by the loops without depth cue */
} ProjVtx;

/* A 3x3 matrix without translation: 20 bytes, as gte_SetLightMatrix reads it. */
typedef struct Mtx3 {
    s16 m[3][3];
    s16 pad;
} Mtx3;

/* A part's lighting state (FDAT_202 func_8005AF90). */
#ifndef AC_NATIVE
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
#endif

typedef struct Material {
    Mtx3 light[4];     /* 0x00: indexed by the part's matrix index */
    s16 color[3][3];   /* 0x50: SetColorMatrix */
    u8 back[3];        /* 0x62: SetBackColor */
    u8 pad65;
    u16 fog;           /* 0x66: nonzero = SetFogNearFar(fog / 16, fog / 4, 160); also the depthCue flag */
} Material;

typedef struct PartModel {
    u8 unk0[0x1E];
    s16 unk1E;         /* index into the render global's modelTable */
    u8 unk20[0x10];
    u32 unk30;         /* top 4 bits passed to func_8005B1D0 */
} PartModel;

/* One entry of a draw list, ended by mtx == -1 (FDAT_202 func_8005AF90). */
typedef struct DrawPart {
    s32 t[3];          /* translation (read through a MATRIX pointer at -0x14) */
    s16 mtx;
    u16 objOfs;        /* the TMD object's offset in its model file (func_800639D8; func_8005AF90 uses 0xC) */
    PartModel * __ptr32 model;
    Material * __ptr32 mat;
} DrawPart;

/*
 * The render global, named gRenderGlobal in each unit (configs/USA/c_syms.fdat20x.txt): FDAT_202
 * 0x801A5F28, FDAT_203 0x8019D960, FDAT_204 0x801ADCD0. Its lowest known member is the ordering
 * table pointer upstream declares as D_801A5F28 / D_8019D960 / D_801ADCD0; the object may start
 * earlier. One object: GCC 2.7.2 derives one member's address from another's only within one
 * symbol, and FDAT_202 computes vtx as &ot + 0xB20 (func_8005B1D0), modelTable as mats - 0x7388
 * (func_8005AF90) and depthCue as vtx + 0x6C1C (func_80064CB8).
 *
 * The three builds lay it out differently. The unit header defines, before including this file:
 *   RG_GAP_VTX  bytes between vtxSrc and vtx    (202: 0x500, 203/204: 0x50)
 *   RG_GAP_MAT  bytes between depthCue and mats (202/203: 0x64, 204: 0x8C)
 */
/* One frame of a billboard sprite: its colour, texture words and four corner offsets. */
typedef struct SprFrame {
    CVECTOR col;       /* 0x00: ncds base colour; cd is the primitive code */
    u32 uv0;           /* 0x04: u0 v0 clut */
    u32 uv1;           /* 0x08: u1 v1 tpage */
    u16 uv2;           /* 0x0C */
    u16 uv3;           /* 0x0E */
    SVECTOR v[4];      /* 0x10 */
} SprFrame;

/* A billboard sprite slot in the render global, 16 bytes. */
typedef struct SprEntry {
    s16 x;             /* 0x00 */
    s16 y;
    s16 z;
    s16 type;          /* 0x06: index into D_8008DC90's frame tables; -1 = free */
    u16 id;            /* 0x08: owner object; tests RenderGlobal.visible */
    u8 base;           /* 0x0A: first frame */
    u8 nframes;        /* 0x0B */
    u8 period;         /* 0x0C: advance one frame every period ticks; 0 = still */
    u8 frame;          /* 0x0D */
    u8 pad[2];
} SprEntry;

/*
 * A light that tints the vertices of nearby objects (FDAT_202 func_800674B0): 0x30 bytes, sixteen
 * of them right after the render global's sprites.
 */
typedef struct VolLight {
    void * __ptr32 owner;       /* 0x00: the object that carries it; it does not light its owner */
    s16 x, y, z;       /* 0x04 */
    s16 unkA;          /* 0x0A: nonzero = skipped */
    SVECTOR cpos;      /* 0x0C: the light in camera space (func_80062BD8) */
    SVECTOR min;       /* 0x14: cpos - radius */
    SVECTOR max;       /* 0x1C: cpos + radius */
    CVECTOR col;       /* 0x24 */
    u16 unk28;
    u16 flags;         /* 0x2A: bit 0 = on */
    s16 radius;        /* 0x2C */
    s16 pad2E;
} VolLight;

/* An animated object as FDAT_203's scene update feeds it to the animation driver, 0x170 bytes. */
typedef struct AnimObj {
    s32 active;        /* 0x00 */
    u8 unk4[0xA];
    s16 model;         /* 0x0E: + 0x80 = the model table index */
    u8 unk10[0x50];
    struct ModelInst * __ptr32 inst; /* 0x60 */
    u8 anim;           /* 0x64 */
    u8 ovl;            /* 0x65 */
    u8 unk66[0x8];
    s16 time;          /* 0x6E */
    u8 unk70[0x2];
    s16 blendStep;     /* 0x72 */
    s16 ovlTime;       /* 0x74 */
    SVECTOR aim;       /* 0x76 */
    u8 unk7E[0xF2];
} AnimObj;

/* A camera pose: position and angles (func_80062BD8). */
typedef struct CamPose {
    SVECTOR pos;
    SVECTOR ang;
} CamPose;

/* func_80062BD8's scratchpad, at 0x1F800200. */
typedef struct CamScratch {
    SVECTOR n;         /* 0x00: -camera, then light - camera */
    SVECTOR p;         /* 0x08: the camera position */
    u8 unk10[0x10];    /* 0x10: func_80013F5C's work area */
} CamScratch;

/* An object's bounding box, two corners (func_800674B0). */
typedef struct VolBox {
    SVECTOR min;
    SVECTOR max;
} VolBox;

/* The object func_800674B0 lights: its position (pad = the yaw) and bounding box. */
typedef struct VolObj {
    u8 unk0[0x10];
    SVECTOR pos;       /* 0x10 */
    VolBox box;        /* 0x18 */
    u8 unk28[0x8];
    u32 flags;         /* 0x30: the top nibble picks the palette */
} VolObj;

/* func_800674B0's scratchpad. */
typedef struct VolScratch {
    s32 count;         /* 0x00: lights left */
    s32 hit;           /* 0x04: 1 once a light has touched the object */
    s32 n;             /* 0x08: vertices left */
    VolLight * __ptr32 l;       /* 0x0C */
    SVECTOR pos;       /* 0x10 */
    VolBox box;        /* 0x18 */
    SVECTOR rel;       /* 0x28: light - object, x4 */
    VECTOR t;          /* 0x30: the light in the object's frame */
    ProjVtx * __ptr32 vtx;      /* 0x40 */
    VECTOR d;          /* 0x44: vertex - light */
    VECTOR sq;         /* 0x54: d squared, per axis */
    MATRIX m;          /* 0x64: the object's yaw */
    u8 * __ptr32 coltab;        /* 0x84 */
} VolScratch;

/* An object slot as the sprite renderer reads it: only the area index. */
typedef struct SprOwner {
    u8 area;
    u8 unk1[0x3F];
} SprOwner;

/* A TMD object table entry in the PlayStation format's own word layout (FDAT_201 func_80057190). */
typedef struct TmdObjL {
    SVECTOR * __ptr32 vert;     /* 0x00 */
    u32 nvert;
    SVECTOR * __ptr32 normal;   /* 0x08 */
    u32 nnormal;
    u32 * __ptr32 prim;         /* 0x10 */
    u32 nprim;
    s32 scale;
} TmdObjL;

/*
 * FDAT_201's TMD primitive packets as its wireframe passes read them (func_80059C84 and
 * siblings): the packet's first halfword pair holds the run's count at +2; the vertex fields are
 * byte offsets into the projected-position and depth tables.
 */
typedef struct WirePktF3 {
    u8 unk0[0x2];
    s16 count;         /* 0x02: in the run's first packet */
    CVECTOR rgb;       /* 0x04: the face colour */
    s16 n;             /* 0x08 */
    s16 v[3];          /* 0x0A */
} WirePktF3;

typedef struct WirePktG3 {
    u8 unk0[0x2];
    s16 count;
    CVECTOR rgb;       /* 0x04: the face colour */
    s16 n0;            /* 0x08 */
    s16 v0;            /* 0x0A */
    s16 n1;
    s16 v1;            /* 0x0E */
    s16 n2;
    s16 v2;            /* 0x12 */
} WirePktG3;

typedef struct WirePktFT3 {
    u8 unk0[0x2];
    s16 count;
    u16 uv0;           /* 0x04 */
    u16 clut;
    u16 uv1;           /* 0x08 */
    u16 tpage;
    u16 uv2;           /* 0x0C */
    u16 pad0E;
    s16 n;             /* 0x10 */
    s16 v[3];          /* 0x12 */
} WirePktFT3;

typedef struct WirePktGT3 {
    u8 unk0[0x2];
    s16 count;
    u16 uv0;           /* 0x04 */
    u16 clut;
    u16 uv1;           /* 0x08 */
    u16 tpage;
    u16 uv2;           /* 0x0C */
    u16 pad0E;
    s16 n0;            /* 0x10 */
    s16 v0;            /* 0x12 */
    s16 n1;
    s16 v1;            /* 0x16 */
    s16 n2;
    s16 v2;            /* 0x1A */
} WirePktGT3;

typedef struct WirePktF4 {
    u8 unk0[0x2];
    s16 count;
    CVECTOR rgb;       /* 0x04: the face colour */
    s16 n;             /* 0x08 */
    s16 v[4];          /* 0x0A */
    u8 unk12[0x2];
} WirePktF4;

typedef struct WirePktFT4 {
    u8 unk0[0x2];
    s16 count;
    u16 uv0;           /* 0x04 */
    u16 clut;
    u16 uv1;           /* 0x08 */
    u16 tpage;
    u16 uv2;           /* 0x0C */
    u16 pad0E;
    u16 uv3;           /* 0x10 */
    u16 pad12;
    s16 n;             /* 0x14: byte offset / 8 into the normals */
    s16 v[4];          /* 0x16 */
    u8 unk1E[0x2];
} WirePktFT4;

typedef struct WirePktG4 {
    u8 unk0[0x2];
    s16 count;
    CVECTOR rgb;       /* 0x04: the face colour */
    s16 n0;            /* 0x08 */
    s16 v0;            /* 0x0A */
    s16 n1;
    s16 v1;            /* 0x0E */
    s16 n2;
    s16 v2;            /* 0x12 */
    s16 n3;
    s16 v3;            /* 0x16 */
} WirePktG4;

typedef struct WirePktGT4 {
    u8 unk0[0x2];
    s16 count;
    u16 uv0;           /* 0x04 */
    u16 clut;
    u16 uv1;           /* 0x08 */
    u16 tpage;
    u16 uv2;           /* 0x0C */
    u16 pad0E;
    u16 uv3;           /* 0x10 */
    u16 pad12;
    s16 n0;            /* 0x14 */
    s16 v0;            /* 0x16 */
    s16 n1;
    s16 v1;            /* 0x1A */
    s16 n2;
    s16 v2;            /* 0x1E */
    s16 n3;
    s16 v3;            /* 0x22 */
} WirePktGT4;

#ifdef RG_GAP_VTX
typedef struct RenderGlobal {
    u32 * __ptr32 ot;                       /* 0x000: ordering table (upstream's D_801A5F28) */
    u8 unk4[0x4];
    u8 * __ptr32 tmd;                       /* 0x008: the current TMD (header 0xC bytes, then 0x1C-byte objects) */
    u8 unkC[0x410];
    void * __ptr32 modelTable[0x80];        /* 0x41C: indexed by a model's unk1E (func_8005AF90) */
    SVECTOR * __ptr32 vtxSrc;               /* 0x61C: the rtps loops' source vertices */
    u8 unk620[RG_GAP_VTX];
    ProjVtx vtx[0x5DD];
    u8 unkVtxEnd[0x4];
    u32 frame;                     /* vtx + 0x5DD4: frame counter (upstream's D_801AC81C in FDAT_202) */
    u8 unkFrame[0x40];
    u32 visible[0x41];             /* vtx + 0x5E18: bitset by object id (upstream's D_801AC860) */
    Material areas[32];            /* vtx + 0x5F1C: lighting per area (upstream's D_801AC964) */
    s32 depthCue;                  /* vtx + 0x6C1C: nonzero = the rtps loops store IR0 in vtx[].p */
#if RG_GAP_MAT > 0x64
    u8 unkDepthCue[RG_GAP_MAT - 0x64];
#endif
    s32 area;                      /* the area the camera is in (func_80062BD8, via func_8006E380) */
    CamPose cam;                   /* the camera's position and angles (func_80062BD8) */
    MATRIX view;                   /* the camera: rotation, and its position in t */
    VECTOR viewTrans;              /* the view translation the sprite renderer loads */
    MATRIX viewQ;                  /* view's rotation / 4 (func_80062BD8) */
    MATRIX mats[11];               /* rotation matrices, indexed by a part's matrix index */
    SprEntry spr[256];             /* billboard sprites (func_80062090) */
    VolLight vlight[16];           /* lights that tint nearby objects (func_800674B0) */
    VolLight * __ptr32 vlnext;              /* the next free light (func_80057288 resets the list) */
    s32 nvlight;
} RenderGlobal;
#endif

/*
 * A projected vertex with a screen clip code (FDAT_202 func_8008C7BC). gte_stszotz writes a
 * 32-bit word over z and clip; clip is set after it: 0xFF when z is 0, else 1 / 2 for x left of 0
 * or right of 320, | 4 / 8 for y above 0 or below 240.
 */
typedef struct ScrVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 clip;
} ScrVtx;

/* A game object as the marker renderer reads it (upstream's Elem800730DC, 0x40 bytes). */
typedef struct MarkerObj {
    u8 unk0[0x6];
    s16 unk6;          /* 0x06: -1 = unused */
    u8 unk8[0x8];
    SVECTOR pos;       /* 0x10: x4 world units; pad = the yaw quadrant (negated) */
    u8 unk18[0x6];
    s16 obj;           /* 0x1E: TMD object index in the marker TMD (D_801A5F2C[0]) */
    u8 unk20[0x10];
    u32 flags30;       /* 0x30: bit 16 = drawn */
    u32 flags34;       /* 0x34: bit 24 = drawn */
    u8 unk38[0x8];
} MarkerObj;

/* A flag nibble per colour plus four colours (FDAT_202 func_8005D0F0). */
typedef struct ColorRampSrc {
    u16 flags;
    CVECTOR col[4];
} ColorRampSrc;

/* FDAT_202 func_800563DC: a model with its MATRIX first and a list of 0x1C-byte parts. */
typedef struct Elem800563DC {
    u8 unk0[0x14];
    u16 unk14;
    u8 unk16[0x6];
} Elem800563DC;

/* A TMD primitive packet's header word. */
typedef union PktHdr {
    u32 word;
    struct {
        u8 zbias;      /* signed: added * 4 to the ordering-table index (TMD olen, repurposed) */
        u8 ilen;       /* packet length in words after the header */
        u8 flag;
        u8 mode;       /* packet type; bit 1 = semi-transparent */
    } b;
} PktHdr;

typedef struct Obj800563DC {
    MATRIX m;          /* 0x00 */
    MATRIX r;          /* 0x20: a part's rotation under m (func_800564AC) */
    VECTOR t;          /* 0x40: its position under m */
    u8 * __ptr32 model;         /* 0x50: the model slot (D_801A5F34[]) */
    u8 * __ptr32 unk54;         /* 0x54: the model's TMD, then its object table */
    PktHdr hdr;        /* 0x58: the header of the packet func_800560F4 is at */
    u8 * __ptr32 vtx;           /* 0x5C: the vertices func_80055FD8 picks from (byte offset / 2) */
    SVECTOR quad[4];   /* 0x60: those four, transformed; their average is the centre */
    s32 unk80;
    s32 unk84;         /* 0x84: the number of the packet func_800560F4 is at, over the objects */
    uptr unk88;         /* 0x88: the next PartTime record (func_80056304 fills the times) */
} Obj800563DC;

/*
 * A TMD object (the PlayStation model format's object table entry), as the part renderer reads it
 * (FDAT_202 func_8005B1D0).
 */
typedef struct TmdObj {
    SVECTOR * __ptr32 vert;     /* 0x00 */
    u16 nvert;         /* 0x04 (n_vert, read as a short) */
    u16 nextra;        /* 0x06: extra vertices projected with the extra primitives */
    u8 * __ptr32 normal;        /* 0x08 */
    u16 nnormal;       /* 0x0C */
    u16 unkE;          /* 0x0E: low 9 bits = extra primitives drawn with the extra vertices */
    u32 * __ptr32 prim;         /* 0x10: the primitive packets */
    u16 nprim;         /* 0x14 */
    u16 pad16;
    s32 scale;         /* 0x18 */
} TmdObj;

/*
 * The body of a TMD textured primitive packet after its header word. Vertex and normal fields are
 * byte offsets, not indices: vertex offsets step 16 bytes (one ProjVtx), so the source SVECTOR is at
 * offset / 2; the SVECTOR's pad holds the vertex's colour offset into the colour table.
 */
/* The unlit textured TMD packets (modes 0xA4 and 0xAC, FDAT_203 func_8005D15C): a colour, no normal. */
typedef struct PktUT3 {
    u32 uv0;           /* u0, v0, clut */
    u32 uv1;           /* u1, v1, tpage */
    u16 uv2;
    u16 pad;
    u32 rgb;           /* 0x0C */
    u16 v[3];          /* 0x10 */
    u16 pad2;
} PktUT3;

typedef struct PktUT4 {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad1;
    u16 uv3;
    u16 pad2;
    u32 rgb;           /* 0x10 */
    u16 v[4];          /* 0x14 */
} PktUT4;

typedef struct PktFT3 {
    u32 uv0;           /* u0, v0, clut */
    u32 uv1;           /* u1, v1, tpage */
    u16 uv2;
    u16 pad;
    u16 n;             /* 0x0C */
    u16 v[3];          /* 0x0E */
} PktFT3;

typedef struct PktFT4 {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad1;
    u16 uv3;
    u16 pad2;
    u16 n;             /* 0x10 */
    u16 v[4];          /* 0x12 */
} PktFT4;

/* TMD packets with a normal per vertex (n0, v0, n1, v1, ...), and unlit packets with a colour. */
typedef struct PktNV {
    u16 n;
    u16 v;
} PktNV;

/* A flat lit quad packet: its colour, one normal, four vertices (FDAT_202 func_80057A00). */
typedef struct PktF4N {
    u32 rgb;
    u16 n;
    u16 v[4];          /* 0x06 */
} PktF4N;

typedef struct PktGT3 {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad;
    PktNV nv[3];       /* 0x0C */
} PktGT3;

typedef struct PktGT4 {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad1;
    u16 uv3;
    u16 pad2;
    PktNV nv[4];       /* 0x10 */
} PktGT4;

typedef struct PktF3U {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad;
    u32 rgb;           /* 0x0C */
    u16 v[3];          /* 0x10 */
} PktF3U;

typedef struct PktF4U {
    u32 uv0;
    u32 uv1;
    u16 uv2;
    u16 pad1;
    u16 uv3;
    u16 pad2;
    u32 rgb;           /* 0x10 */
    u16 v[4];          /* 0x14 */
} PktF4U;

/* A draw buffer's primitive area (upstream's FDAT_202 Sub8005715C): unk8 = next free primitive. */
typedef struct DrawBuf {
    s32 unk0;
    s32 unk4;
    s32 unk8;
} DrawBuf;

/* func_8008CC88's scratchpad. */
typedef struct MarkScratch {
    MATRIX m;          /* 0x000: the camera, for the object positions */
    MATRIX rot[4];     /* 0x020: model rotation by yaw quadrant */
    MATRIX light[4];   /* 0x0A0: light matrix by yaw quadrant */
    SVECTOR base;      /* 0x120: subtracted from the positions */
    SVECTOR pos;       /* 0x128 */
    VECTOR t;          /* 0x130: pos under m */
    u32 * __ptr32 ot;           /* 0x140 */
    u8 * __ptr32 prim;          /* 0x144 */
    u8 * __ptr32 objs;          /* 0x148: the marker TMD's object table */
    PktHdr hdr;        /* 0x14C */
    u8 * __ptr32 normal;        /* 0x150 */
    ScrVtx v[1];       /* 0x154: the projected vertices */
} MarkScratch;

/* The part renderer's state in the scratchpad (FDAT_202 func_8005B1D0). */
typedef struct RenderScratch {
    s32 opz;           /* 0x00: gte_nclip result */
    u8 * __ptr32 prim;          /* 0x04: next free primitive (the draw buffer's unk8) */
    s32 primEnd;       /* 0x08: the draw buffer's unk4 */
    PktHdr hdr;        /* 0x0C: the current packet's header word */
    u8 * __ptr32 normal;        /* 0x10 */
    SVECTOR * __ptr32 vert;     /* 0x14 */
    s32 nprim;         /* 0x18: packets left */
    u32 * __ptr32 ot;           /* 0x1C */
    s32 shift3;        /* 0x20: (sz0 + sz1 + sz2) * 0x1555 >> shift3 = triangle OT index */
    s32 shift4;        /* 0x24: (sz0 + ... + sz3) >> shift4 = quad OT index */
    u8 * __ptr32 clut;          /* 0x28: colour table, 128 bytes per palette */
    CVECTOR col;       /* 0x2C: 0x40 grey, the flat-lit base colour */
    CVECTOR lit;       /* 0x30: the lit face colour, reloaded before each corner's depth cue */
} RenderScratch;

#ifdef AC_NATIVE
#ifdef AC_PIE
#ifndef Ac1_Scratchpad
#define Ac1_Scratchpad (*(u8 (*)[0x400])Ps1_Scratchpad)
#endif
#else
extern u8 Ac1_Scratchpad[0x400];
#endif
#define RSCRATCH ((RenderScratch *)Ac1_Scratchpad)
#else
#define RSCRATCH ((RenderScratch *)0x1F800000)
#endif

/* The scratchpad's packet state (FDAT_202 func_8008C95C, func_8008C890): its ordering table and next packet. */
typedef struct PktScratch {
    u8 unk0[0x140];
    u32 * __ptr32 ot;           /* 0x140 */
    u32 * __ptr32 next;         /* 0x144 */
} PktScratch;
#ifdef AC_NATIVE
#define PSCRATCH ((PktScratch *)Ac1_Scratchpad)
#else
#define PSCRATCH ((PktScratch *)0x1F800000)
#endif

/* The positional-sound scratch (FDAT_202 func_8004C98C): the listener-relative offset and its squares. */
#ifdef AC_NATIVE
#define SND_D ((VECTOR *)(Ac1_Scratchpad + 0x3F0))
#define SND_SQ ((VECTOR *)(Ac1_Scratchpad + 0x3E0))
#else
#define SND_D ((VECTOR *)0x1F8003F0)
#define SND_SQ ((VECTOR *)0x1F8003E0)
#endif


/* A texture rectangle for the screen-facing quad (FDAT_202 func_8006023C). */
/* A map object as the world draw reads it. */
typedef struct WorldObj {
    SVECTOR pos;       /* 0x00: pos.pad: its TMD, -1: none */
    SVECTOR rot;       /* 0x08: rot.pad: its area */
    void * __ptr32 model;       /* 0x10 */
    u8 unk14[0x4];
    s8 dz;             /* 0x18: added to the depths */
    u8 part;           /* 0x19 */
    s16 unk1A;
    u16 flags;         /* 0x1C: 0x8000: hidden; 1: only near its box; 2, 8, 0x20: how it draws then */
    u8 unk1E[0x4];
    s8 box[6];         /* 0x22: min, max, in 256ths */
    u8 unk28;
    u8 unk29[0xB];
} WorldObj;

/* An effect as the world draw reads it: what follows its head depends on its kind. */
typedef struct EffDraw {
    SVECTOR pos;       /* 0x00: pos.pad: 0 when drawn */
    u8 unk8[0x6];
    s16 area;          /* 0x0E */
    u8 kind;           /* 0x10 */
    u8 unk11[0xA7];
    u16 unkB8;
    s16 unkBA;
    s16 unkBC;
    s16 unkBE;
    u16 unkC0;
    s16 unkC2;
    s16 unkC4;
    u16 unkC6;
    u8 unkC8[0x4];
    u8 unkCC[0x2];
    s16 unkCE;
    u8 unkD0[0xC];
    u8 unkDC[0x4];
} EffDraw;

typedef struct SprTex {
    u16 clut;
    u16 tpage;
    u8 u;
    u8 v;
    u8 w;
    u8 h;
    u32 rgb;           /* 0x08: func_800604B8's colour (func_8006023C takes it separately) */
} SprTex;

/* func_800604B8's scratchpad: the quad's corners, then RotTrans's output as a MATRIX's t. */
typedef struct BoardScratch {
    u32 * __ptr32 ot;           /* 0x00 */
    SVECTOR c[4];      /* 0x04 */
    VECTOR t;          /* 0x24: SetTransMatrix reads it as the t of a MATRIX at 0x10 */
    u32 unk34;
#ifdef AC_NATIVE
    s32 flag;          /* 0x38 */
#else
    long flag;         /* 0x38 */
#endif
} BoardScratch;

/* A face's texture words (FDAT_202 func_80060800); tri != 0 draws a triangle. */
typedef struct FaceTex {
    u32 uv0;           /* 0x00: u0 v0 clut */
    u32 uv1;           /* 0x04: u1 v1 tpage */
    u16 uv2;           /* 0x08 */
    u16 tri;           /* 0x0A */
    u16 uv3;           /* 0x0C */
} FaceTex;

/* func_80060800's scratchpad. */
typedef struct FaceScratch {
    u32 * __ptr32 ot;           /* 0x00 */
    u8 unk4[0x8];
    MATRIX m;          /* 0x0C */
    SVECTOR v;         /* 0x2C: the corner being projected */
} FaceScratch;

/* One level of the 3D line subdivider (FDAT_202 func_8005EF38); the child level follows it. */
typedef struct LineNode {
    SVECTOR a;         /* 0x00 */
    SVECTOR b;         /* 0x08 */
    u8 ca;             /* 0x10: the beam renderer's texture v at a and b (func_8005F5DC) */
    u8 cb;
    u8 unk12[0x2];
    s32 sxy;           /* 0x14: endpoint b's projection, saved for the second half */
    s32 sz;            /* 0x18 */
} LineNode;

/* func_8005EF38's scratchpad. */
typedef struct LineScratch {
    u32 * __ptr32 ot;           /* 0x00 */
    u16 depth;         /* 0x04: splits left */
    u16 width;         /* 0x06: the beam's half-width at z = 80 (func_8005F5DC) */
    u16 clut;          /* 0x08 */
    u16 tpage;         /* 0x0A: SetDrawMode, or the beam's texture page */
    u8 u0;             /* 0x0C: the beam texture's u at its two edges */
    u8 u1;
    u8 unkE[0x2];
    u32 rgb;           /* 0x10 */
    LineNode node[3];  /* 0x14: the split levels of func_8005F2CC / func_8005FB90 */
    s32 sxyA;          /* 0x68 */
    s32 sxyB;          /* 0x6C */
    s32 szA;           /* 0x70 */
    s32 szB;           /* 0x74 */
    u8 * __ptr32 prev;          /* 0x78: the beam's previous quad, whose far corners start the next */
    s32 reuse;         /* 0x7C: 1 = take endpoint b from the node, not rtps */
} LineScratch;

/* |x| as the beam code spells it (other spellings let GCC fold it into the comparison). */
#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* The halves of a projected screen position kept as one word (gte_stsxy). */
#define LINE_X(w) (((u16 *)&(w))[0])
#define LINE_Y(w) (((u16 *)&(w))[1])

/* func_8006023C's scratchpad. */
typedef struct QuadScratch {
    u32 * __ptr32 ot;           /* 0x00 */
    s16 sx;            /* 0x04: gte_stsxy */
    s16 sy;
    s32 sz;            /* 0x08: gte_stszotz */
} QuadScratch;


/* The billboard sprite renderer's scratchpad (FDAT_202 func_80062090). */
typedef struct SprScratch {
    u8 * __ptr32 prim;          /* 0x00 */
    s32 primEnd;       /* 0x04 */
    u32 * __ptr32 ot;           /* 0x08 */
    SVECTOR rel;       /* 0x0C: the sprite relative to the camera */
    SVECTOR unit;      /* 0x14: (0x1000, 0, 0), the lighting normal */
    MATRIX local;      /* 0x1C: rotation from mats[8]; t = the sprite in view space */
    MATRIX view;       /* 0x3C */
    u32 fog;           /* 0x5C: the current area's fog */
    s32 dq;            /* 0x60: the depth cue for ncds */
    s32 count;         /* 0x64 */
    SVECTOR cam;       /* 0x68: the camera position as shorts */
} SprScratch;


/* The clip-tested renderer's scratchpad (FDAT_202 func_8005A57C): another layout. */
typedef struct RenderScratchE {
    s32 opz;           /* 0x00 */
    u8 * __ptr32 prim;          /* 0x04 */
    s32 primEnd;       /* 0x08 */
    union {
        s32 w;
        struct {
            s16 x;
            s16 y;
        } h;
    } sxy;             /* 0x0C: func_8005A364's previous vertex, still to be stored */
    s32 dq;            /* 0x10 */
    s32 sz;            /* 0x14 */
    PktHdr hdr;        /* 0x18 */
    TmdObj * __ptr32 obj;       /* 0x1C */
    u8 * __ptr32 normal;        /* 0x20 */
    s32 nprim;         /* 0x24 */
    u32 * __ptr32 ot;           /* 0x28 */
    s32 shift3;        /* 0x2C: fixed at 23 */
    s32 shift4;        /* 0x30: fixed at 11 */
    CVECTOR col;       /* 0x34: loaded into the GTE once */
} RenderScratchE;

/* The point-lit variant's scratchpad (FDAT_202 func_8006611C): RenderScratchC's first 0x2C bytes,
 * the point-light pass's accumulated colour as the base colour, and the lit intensity after it. */
typedef struct RenderScratchL {
    s32 opz;           /* 0x00 */
    u8 * __ptr32 prim;          /* 0x04 */
    s32 primEnd;       /* 0x08 */
    PktHdr hdr;        /* 0x0C */
    TmdObj * __ptr32 obj;       /* 0x10 */
    u8 * __ptr32 normal;        /* 0x14 */
    s32 nprim;         /* 0x18 */
    u32 * __ptr32 ot;           /* 0x1C */
    s32 shift3;        /* 0x20 */
    s32 shift4;        /* 0x24 */
    s32 near;          /* 0x28 */
    u8 unk2C[0xB4];
    CVECTOR acc;       /* 0xE0: LightScratch.acc, written by func_800672CC */
    SVECTOR lit2;      /* 0xE4 */
} RenderScratchL;

/*
 * The coloured-vertex renderer's scratchpad (FDAT_202 func_80059198). Its first 0x30 bytes are also
 * the ColorObj the vertex-colouring projection func_80058E04 is handed (mesh = obj, col = col).
 */
typedef struct RenderScratchC {
    s32 opz;           /* 0x00 */
    u8 * __ptr32 prim;          /* 0x04 */
    s32 primEnd;       /* 0x08 */
    PktHdr hdr;        /* 0x0C */
    TmdObj * __ptr32 obj;       /* 0x10 */
    u8 * __ptr32 normal;        /* 0x14 */
    s32 nprim;         /* 0x18 */
    u32 * __ptr32 ot;           /* 0x1C */
    s32 shift3;        /* 0x20 */
    s32 shift4;        /* 0x24 */
    s32 near;          /* 0x28: primitives at or nearer than this OT index are dropped */
    CVECTOR col;       /* 0x2C */
    SVECTOR lit;       /* 0x30: the face's lit intensity (gte_stsv after ncs) */
} RenderScratchC;

/* The TMD-object renderer's state in the scratchpad (FDAT_202 func_8005BE20): another layout. */
typedef struct RenderScratchB {
    s32 opz;           /* 0x00 */
    u8 * __ptr32 prim;          /* 0x04 */
    s32 primEnd;       /* 0x08 */
    PktHdr hdr;        /* 0x0C */
    TmdObj * __ptr32 obj;       /* 0x10 */
    u8 * __ptr32 normal;        /* 0x14 */
    SVECTOR * __ptr32 vert;     /* 0x18: the render global's vtxSrc */
    s32 nprim;         /* 0x1C */
    u32 * __ptr32 ot;           /* 0x20 */
    s32 shift3;        /* 0x24 */
    s32 shift4;        /* 0x28 */
    CVECTOR col;       /* 0x2C */
} RenderScratchB;

/*
 * The recursive triangle subdivider (FDAT_202 func_8006AAC8 and its copies): each level averages
 * the corners into three midpoints, projects them, and recurses into the four sub-triangles; the
 * child node is stored right after its parent.
 */
typedef struct DivVtx {
    s16 x, y, z;       /* 0x00: model-space position (an SVECTOR) */
    u16 pad;           /* 0x06: the source SVECTOR's pad: colour-table offset */
    u8 u, v;           /* 0x08 */
    u16 pad2;
    u8 r, g, b, cd;    /* 0x0C */
    s32 sxy;           /* 0x10 */
    u32 sz;            /* 0x14 */
} DivVtx;

typedef struct DivTri {
    DivVtx mid[3];     /* 0x00: midpoints of v0-v1, v1-v2, v2-v0 */
    DivVtx * __ptr32 v[3];      /* 0x48: the corners */
    s32 pad;
} DivTri;

/* The quad subdivider (FDAT_202 func_8006B384): edge midpoints 0-1, 0-2, 3-1, 3-2, then the centre. */
typedef struct DivQuad {
    DivVtx mid[5];     /* 0x00 */
    DivVtx * __ptr32 v[4];      /* 0x78 */
    s32 pad;
} DivQuad;

/* One midpoint: average position, project it, average colour and uv, store screen xy and depth.
   A plain block, not do-while(0): a loop wrapper changes flow's ref weights and with them the
   register allocation (retail's subdividers have no such loop). */
#ifdef AC_PIE
#define DIV_MID(M_, A_, B_)                                        \
    {                                                              \
        DivVtx *_da = (DivVtx *)Ps1_PtrUnwrap(A_);                 \
        DivVtx *_db = (DivVtx *)Ps1_PtrUnwrap(B_);                 \
        (M_).x = (_da->x + _db->x) >> 1;                           \
        (M_).y = (_da->y + _db->y) >> 1;                           \
        (M_).z = (_da->z + _db->z) >> 1;                           \
        gte_ldv0(&(M_));                                           \
        gte_rtps();                                                \
        AC1_DIV_STORE(&(M_));                                      \
        (M_).r = (_da->r + _db->r) >> 1;                           \
        (M_).g = (_da->g + _db->g) >> 1;                           \
        (M_).b = (_da->b + _db->b) >> 1;                           \
        (M_).u = (_da->u + _db->u) >> 1;                           \
        (M_).v = (_da->v + _db->v) >> 1;                           \
        gte_stsxy(&(M_).sxy);                                      \
        gte_stszotz(&(M_).sz);                                     \
    }

#define DIV_MID_FLAT(M_, A_, B_)                                   \
    {                                                              \
        DivVtx *_da = (DivVtx *)Ps1_PtrUnwrap(A_);                 \
        DivVtx *_db = (DivVtx *)Ps1_PtrUnwrap(B_);                 \
        (M_).x = (_da->x + _db->x) >> 1;                           \
        (M_).y = (_da->y + _db->y) >> 1;                           \
        (M_).z = (_da->z + _db->z) >> 1;                           \
        gte_ldv0(&(M_));                                           \
        gte_rtps();                                                \
        AC1_DIV_STORE(&(M_));                                      \
        (M_).u = (_da->u + _db->u) >> 1;                           \
        (M_).v = (_da->v + _db->v) >> 1;                           \
        gte_stsxy(&(M_).sxy);                                      \
        gte_stszotz(&(M_).sz);                                     \
    }
#elif defined(AC_NATIVE)
#define DIV_MID(M_, A_, B_)                    \
    {                                       \
        (M_).x = ((A_)->x + (B_)->x) >> 1;     \
        (M_).y = ((A_)->y + (B_)->y) >> 1;     \
        (M_).z = ((A_)->z + (B_)->z) >> 1;     \
        gte_ldv0(&(M_));                     \
        gte_rtps();                         \
        AC1_DIV_STORE(&(M_));               \
        (M_).r = ((A_)->r + (B_)->r) >> 1;     \
        (M_).g = ((A_)->g + (B_)->g) >> 1;     \
        (M_).b = ((A_)->b + (B_)->b) >> 1;     \
        (M_).u = ((A_)->u + (B_)->u) >> 1;     \
        (M_).v = ((A_)->v + (B_)->v) >> 1;     \
        gte_stsxy(&(M_).sxy);                \
        gte_stszotz(&(M_).sz);               \
    }

/* The same without colour, for the flat-shaded subdividers. */
#define DIV_MID_FLAT(M_, A_, B_)                    \
    {                                       \
        (M_).x = ((A_)->x + (B_)->x) >> 1;     \
        (M_).y = ((A_)->y + (B_)->y) >> 1;     \
        (M_).z = ((A_)->z + (B_)->z) >> 1;     \
        gte_ldv0(&(M_));                     \
        gte_rtps();                         \
        AC1_DIV_STORE(&(M_));               \
        (M_).u = ((A_)->u + (B_)->u) >> 1;     \
        (M_).v = ((A_)->v + (B_)->v) >> 1;     \
        gte_stsxy(&(M_).sxy);                \
        gte_stszotz(&(M_).sz);               \
    }
#else
#define DIV_MID(M_, A_, B_)                    \
    {                                       \
        (M_).x = ((A_)->x + (B_)->x) >> 1;     \
        (M_).y = ((A_)->y + (B_)->y) >> 1;     \
        (M_).z = ((A_)->z + (B_)->z) >> 1;     \
        gte_ldv0(&(M_));                     \
        gte_rtps();                         \
        (M_).r = ((A_)->r + (B_)->r) >> 1;     \
        (M_).g = ((A_)->g + (B_)->g) >> 1;     \
        (M_).b = ((A_)->b + (B_)->b) >> 1;     \
        (M_).u = ((A_)->u + (B_)->u) >> 1;     \
        (M_).v = ((A_)->v + (B_)->v) >> 1;     \
        gte_stsxy(&(M_).sxy);                \
        gte_stszotz(&(M_).sz);               \
    }

/* The same without colour, for the flat-shaded subdividers. */
#define DIV_MID_FLAT(M_, A_, B_)                    \
    {                                       \
        (M_).x = ((A_)->x + (B_)->x) >> 1;     \
        (M_).y = ((A_)->y + (B_)->y) >> 1;     \
        (M_).z = ((A_)->z + (B_)->z) >> 1;     \
        gte_ldv0(&(M_));                     \
        gte_rtps();                         \
        (M_).u = ((A_)->u + (B_)->u) >> 1;     \
        (M_).v = ((A_)->v + (B_)->v) >> 1;     \
        gte_stsxy(&(M_).sxy);                \
        gte_stszotz(&(M_).sz);               \
    }
#endif

/* A word written as two halves (the subdividers' clut / tpage words). */
typedef union U32H {
    u32 w;
    u16 h[2];
} U32H;

/* One entry of a subdivision draw list, ended by pkt == NULL (FDAT_202 func_8006B0BC). */
typedef struct DivEntry {
    struct PktFT3 * __ptr32 pkt;
    s8 zbias;          /* 0x4: ordering-table offset, in units of 4 entries */
    u8 pad5;
    u8 depth;          /* 0x6: subdivision levels */
    u8 mode;           /* 0x7: bit 1 = semi-transparent */
} DivEntry;

/* The subdividers' scratchpad fields. */
typedef struct DivScratch {
    s32 opz;           /* 0x000 */
    u8 * __ptr32 prim;          /* 0x004 */
    s32 primEnd;       /* 0x008 */
    u8 unkC[0x20];
    u8 r, g, b;        /* 0x02C: flat colour (func_80069A5C) */
    u8 code;           /* 0x02F: primitive code (Gouraud subdividers) */
    u8 unk30[0x4];
    DivVtx rv[3];      /* 0x034: the root triangle's corners (func_8006B0BC) */
    DivTri root;       /* 0x07C */
    u8 unkD4[0x27C];
    PktHdr hdr;        /* 0x350: the subdividing renderer's current packet (func_80068D18) */
    TmdObj * __ptr32 obj;       /* 0x354 */
    u8 * __ptr32 normal;        /* 0x358 */
    u8 * __ptr32 vsrc;          /* 0x35C: source SVECTORs, at vertex offset / 2 */
    U32H clut;         /* 0x360: h[1] = clut, ORed into uv0 */
    U32H tpage;        /* 0x364: h[1] = tpage, ORed into uv1 */
    s32 nprim;         /* 0x368 */
    u32 * __ptr32 otbase;       /* 0x36C */
    u32 * __ptr32 ot;           /* 0x370 */
    u8 * __ptr32 coltab;        /* 0x374: colour table, indexed by a source SVECTOR's pad */
    s32 shift;         /* 0x378: v[0]->sz >> shift = triangle OT index */
    s32 shift4;        /* 0x37C: (sz0 + sz1 + sz2 + sz3) >> shift4 = quad OT index */
    struct DivEntry * __ptr32 q[4]; /* 0x380: the queues of faces to subdivide: FT4, FT3, GT4, GT3 */
    u8 r2, g2, b2;     /* 0x390: base colour lit into r, g, b (func_80069F04) */
    u8 code2;          /* 0x393: primitive code (flat subdividers) */
} DivScratch;

#ifdef AC_NATIVE
#define DSCRATCH ((DivScratch *)Ac1_Scratchpad)
#else
#define DSCRATCH ((DivScratch *)0x1F800000)
#endif

/* func_80068D18: queues the current packet for subdivision n levels deep in list k. */
#ifdef AC_PIE
#define DIV_QUEUE(k, n)                                                                             \
    do {                                                                                            \
        DivEntry *_dq = (DivEntry *)Ps1_PtrUnwrap(sp->q[k]);                                        \
        _dq->pkt = Ps1_PtrWrap(pkt);                                                                \
        sp->hdr.b.flag = (n);                                                                       \
        ((u32 *)_dq)[1] = sp->hdr.word;                                                             \
        sp->q[k] = Ps1_PtrWrap(_dq + 1);                                                            \
    } while (0)

/* func_80068D18: the palette colour of a corner: its source vertex's pad indexes the colour table. */
#define DIV_PALCOL(voff) \
    (CVECTOR *)((u8 *)Ps1_PtrUnwrap(sp->coltab) + ((SVECTOR *)((u8 *)Ps1_PtrUnwrap(sp->vsrc) + ((voff) >> 1)))->pad)
#else
#define DIV_QUEUE(k, n)                                                                             \
    sp->q[k]->pkt = (struct PktFT3 *)pkt;                                                          \
    sp->hdr.b.flag = (n);                                                                          \
    ((u32 *)sp->q[k])[1] = sp->hdr.word;                                                           \
    sp->q[k]++

/* func_80068D18: the palette colour of a corner: its source vertex's pad indexes the colour table. */
#define DIV_PALCOL(voff) (CVECTOR *)(sp->coltab + ((SVECTOR *)(sp->vsrc + ((voff) >> 1)))->pad)
#endif

/* The same scratchpad as the quad drivers lay it out: four corners, then a DivQuad root. */
typedef struct DivScratchQ {
    u8 unk0[4];
    u8 * __ptr32 prim;          /* 0x004 */
    u8 unk8[0x24];
    u8 r, g, b;        /* 0x02C */
    u8 code;           /* 0x02F */
    u8 unk30[0x4];
    DivVtx rv[4];      /* 0x034 */
    DivQuad root;      /* 0x094 */
    u8 unk120[0x238];
    u8 * __ptr32 normal;        /* 0x358 */
    u8 * __ptr32 vsrc;          /* 0x35C */
    U32H clut;         /* 0x360 */
    U32H tpage;        /* 0x364 */
    u8 unk368[0x4];
    u32 * __ptr32 otbase;       /* 0x36C */
    u32 * __ptr32 ot;           /* 0x370 */
    u8 * __ptr32 coltab;        /* 0x374 */
    s32 shift;         /* 0x378 */
    s32 shift4;        /* 0x37C */
    u8 unk380[0x10];
    u8 r2, g2, b2;     /* 0x390 */
    u8 code2;          /* 0x393 */
} DivScratchQ;

/* 20 bytes moved as words: a part's local rotation and flags (func_800543F0). */
typedef struct Words5 {
    u32 w[5];
} Words5;

/*
 * One part of a model's hierarchy, 0x7C bytes (upstream's opaque Elem8005460C): local rotation and
 * flags, the composed world matrix, the parent, and the animated channels (FDAT_202 func_80053FAC
 * animates them, func_800543F0 composes the hierarchy).
 */
typedef struct AnimPart {
    u16 btrans[3];     /* 0x00: the keyframe pose (func_80053A54), copied to trans/rot/scale */
    u16 brot[3];       /* 0x06 */
    s16 bscale[3];     /* 0x0C */
    s16 obj;           /* 0x12: TMD object index, relative to the TMD's first word; -1 = none */
    s16 m[3][3];       /* 0x14: local rotation; with flags, the 20 bytes copied when not inherited */
    u16 flags;         /* 0x26: bit 0 = changed this frame, bit 1 = world matrix stale,
                          bit 2 = rot still easing toward smooth, bits 3-4 = aimed,
                          bit 5 = don't inherit the parent's rotation, bit 6 = held by the overlay,
                          bit 7 = blending from the snapshot */
    MATRIX world;      /* 0x28 */
    struct AnimPart * __ptr32 parent; /* 0x48: NULL for the root */
    u16 trans[3];      /* 0x4C: local translation (read as an SVECTOR) */
    u16 rot[3];        /* 0x52 */
    s16 scale[3];      /* 0x58: 4.12 */
    s16 smooth[3];     /* 0x5E: the eased rotation (func_80054750) */
    u16 tsnap[3];      /* 0x64: the translation when a blend started */
    u8 unk6A[0x12];
} AnimPart;

/* The keyframe interpreter's scratchpad fields. */
typedef struct AnimScratch {
    s32 n;             /* 0x00: entries left */
    u16 d[3];          /* 0x04: the current delta, scaled in place by gpf */
} AnimScratch;

#ifdef AC_NATIVE
#define ASCRATCH ((AnimScratch *)Ac1_Scratchpad)
#else
#define ASCRATCH ((AnimScratch *)0x1F800000)
#endif

/* A model instance and its parts' scratchpad (FDAT_202 func_80058B04, func_80057C44). */
typedef struct ModelInst {
    s16 state;         /* 0x00: 2 = animated this frame */
    u16 model;         /* 0x02: index into the model table */
    u16 anim;          /* 0x04: 0xFF = none */
    u16 frame;         /* 0x06 */
    s16 unk8;
    s16 blend;         /* 0x0A: 4.12, counts down while blending from the snapshot */
    s16 blendStep;     /* 0x0C: 0 = not blending */
    s16 chain;         /* 0x0E: the aimed chain, -1 = none */
    u16 ovl;           /* 0x10: the overlay animation, 0xFF = none */
    u16 ovlFrame;      /* 0x12 */
    u16 * __ptr32 stream;       /* 0x14: the animation's keyframe stream, at frame */
    u16 * __ptr32 ovlStream;    /* 0x18 */
    struct ModelInfo * __ptr32 info; /* 0x1C: the model last animated, NULL = restart */
    AnimPart * __ptr32 parts;   /* 0x20 */
    struct ModelInst * __ptr32 * __ptr32 slot; /* 0x24: the owner's pointer to this instance */
} ModelInst;

/* A model as func_80054750 reads it: offsets from its start to its tables. */
typedef struct ModelInfo {
    u8 unk0[0x5];
    u8 nparts;         /* 0x05 */
    u8 unk6[0x6];
    s32 init;          /* 0x0C: the parts' rest pose (func_80053950) */
    s32 anims;         /* 0x10: offsets (from this table) to the animations */
    s32 chains;        /* 0x14: offsets to the AnimChains */
    s32 ovls;          /* 0x18: offsets to the overlay animations */
} ModelInfo;

/*
 * An aimed chain of parts (func_80054750), an array of these: entry 0 is the header (n = the
 * entries that follow, a = angle offset, lo / hi = limits per axis); each following entry names
 * a part, its rest angle (a) and how far it turns for a negative (lo) or positive (hi) aim, 4.12.
 */
typedef struct AnimChain {
    u16 n;             /* header: entries that follow; entry: the part index */
    s16 a[3];
    s16 lo[3];
    s16 hi[3];
} AnimChain;

typedef struct ModelScratch {
    u8 unk0[0x38];
    MATRIX S;          /* 0x38: the base matrix, from D_800B1228 */
    MATRIX R;          /* 0x58: F under S */
    MATRIX F;          /* 0x78: the shadow pass: the part's rotation with its middle row zeroed */
    VECTOR t;          /* 0x98: the part's position under S */
    VECTOR v;          /* 0xA8: the shadow pass: the part's position with y = 0 */
} ModelScratch;

/* The point-lit model loop's scratchpad (FDAT_202 func_800659EC): the lights sit below it. */
typedef struct ModelScratchL {
    u8 unk0[0xEC];
    MATRIX S;          /* 0xEC: the base matrix, from D_800B1228 */
    MATRIX R;          /* 0x10C */
    VECTOR t;          /* 0x12C */
} ModelScratchL;


/* A point light in the scratchpad (FDAT_202 func_800672CC). */
typedef struct PointLight {
    s16 x, y, z, pad;  /* 0x00 */
    SVECTOR min;       /* 0x08: its box (func_800658B8 copies a VolLight's) */
    SVECTOR max;       /* 0x10 */
    CVECTOR col;       /* 0x18 */
    s16 radius;        /* 0x1C */
    s16 pad1E;
} PointLight;

/* The point-light pass's scratchpad fields. */
typedef struct LightScratch {
    u8 unk0[0x10];
    struct LightObj * __ptr32 obj; /* 0x10 */
    u8 unk14[0x18];
    VECTOR pos;        /* 0x2C: the object's position, transformed */
    VECTOR d;          /* 0x3C: object - light */
    VECTOR sq;         /* 0x4C: d squared, per axis */
    PointLight light[4]; /* 0x5C */
    s32 nlights;       /* 0xDC */
    CVECTOR acc;       /* 0xE0: the accumulated light colour */
} LightScratch;

typedef struct LightObj {
    u8 unk0[0x18];
    SVECTOR * __ptr32 pos;      /* 0x18 */
} LightObj;

/* A mesh header: vertex counts (FDAT_202 func_80058E04). */
typedef struct MeshCounts {
    u8 unk0[0x4];
    u16 nvert;         /* 0x4: vertices with colour */
    u16 nextra;        /* 0x6: vertices projected without colour */
} MeshCounts;

/* An object whose vertices get a colour by flag bits (FDAT_202 func_80058E04). */
typedef struct ColorObj {
    u8 unk0[0x10];
    MeshCounts * __ptr32 mesh;  /* 0x10 */
    u8 unk14[0x18];
    CVECTOR col;       /* 0x2C: the colour of unflagged vertices */
    u8 unk30[0xB0];
    CVECTOR colL;      /* 0xE0: the point-lit renderer's base colour (func_80065CF8) */
} ColorObj;

/* The pipelined projection's scratchpad fields (FDAT_202 func_80067BE0). */
typedef struct ProjScratch {
    u8 unk0[0xC];
    union {
        s32 sxy;
        struct {
            u16 x, y;
        } h;
    } s;               /* 0x0C */
    s32 p;             /* 0x10 */
    s32 otz;           /* 0x14 */
} ProjScratch;

/* A primitive pointer held as u8 *prim, viewed as each primitive type (func_8005BE20). */
#define FT3P ((POLY_FT3 *)prim)
#define FT4P ((POLY_FT4 *)prim)
#define GT3P ((POLY_GT3 *)prim)
#define GT4P ((POLY_GT4 *)prim)

#endif /* RENDER_H */
