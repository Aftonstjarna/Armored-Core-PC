#ifndef PSYQ_GPU_H
#define PSYQ_GPU_H

/*
 * The libgpu.h primitives and ordering-table macros of the Psy-Q SDK that the game's render code
 * builds. Layouts and macro bodies are the SDK's: addPrim is two bitfield stores of a 24-bit
 * address, which is what retail's 0xFF000000 / 0x00FFFFFF masking is.
 */

#ifdef AC_NATIVE
#define P_TAG_ULONG u_long
#define P_TAG_LONG int
#else
#define P_TAG_ULONG unsigned long
#define P_TAG_LONG long
typedef struct P_TAG {
    unsigned addr : 24;
    unsigned len : 8;
    unsigned char r0, g0, b0, code;
} P_TAG;
#endif

#define setaddr(_p, _addr) (((P_TAG *)(_p))->addr = (unsigned int)(uintptr_t)(_addr))
#define getaddr(_p) (unsigned int)(((P_TAG *)(_p))->addr)
#define setlen(_p, _len) (((P_TAG *)(_p))->len = (unsigned char)(_len))
#define setcode(_p, _code) (((P_TAG *)(_p))->code = (unsigned char)(_code))
#ifdef AC_NATIVE
void Pgxp_GetLast(float *fx, float *fy, float *fz, int *src, int *valid);
void Pgxp_TagPacket(const void *ot, const void *p);
void Pgxp_TagPacketExact(const void *ot, const void *p, int n, const float *fx, const float *fy, const float *fz,
                         const int *src, int valid_mask);
void Pgxp_SetZScale(float scale);
void Pgxp_SetNoZbuf(int on);
void DrawOTagPart(void *p, int is_first, int is_last);
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p), Pgxp_TagPacket((ot), (p)))
#define PGXP_SET_ZSCALE(s) Pgxp_SetZScale(s)
#define PGXP_SET_ZSCALE_SHIFT(sh) Pgxp_SetZScale((sh) < 0 ? (1.0f / (float)(1 << -(sh))) : (float)(1 << (sh)))
#define PGXP_SET_NO_ZBUF(on) Pgxp_SetNoZbuf(on)
#else
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)
#define PGXP_SET_ZSCALE(s) ((void)0)
#define PGXP_SET_ZSCALE_SHIFT(sh) ((void)0)
#define PGXP_SET_NO_ZBUF(on) ((void)0)
#endif

typedef struct POLY_FT3 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
} POLY_FT3;

typedef struct POLY_FT4 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} POLY_FT4;

typedef struct POLY_GT3 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    unsigned char r2, g2, b2, p2;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad2;
} POLY_GT3;

typedef struct POLY_GT4 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    unsigned char r2, g2, b2, p2;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad2;
    unsigned char r3, g3, b3, p3;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad3;
} POLY_GT4;

typedef struct POLY_F3 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
} POLY_F3;

#ifndef AC_NATIVE
typedef struct POLY_F4 {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    short x3, y3;
} POLY_F4;
#endif

typedef struct POLY_G3 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad1;
    short x1, y1;
    unsigned char r2, g2, b2, pad2;
    short x2, y2;
} POLY_G3;

typedef struct POLY_G4 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad1;
    short x1, y1;
    unsigned char r2, g2, b2, pad2;
    short x2, y2;
    unsigned char r3, g3, b3, pad3;
    short x3, y3;
} POLY_G4;

typedef struct TILE {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} TILE;

typedef struct SPRT {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

#ifndef AC_NATIVE
int MargePrim(void *p0, void *p1);
#endif

#ifndef AC_NATIVE
typedef struct RECT {
    short x, y;
    short w, h;
} RECT;
#endif

typedef struct LINE_F2 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    P_TAG_LONG xy0;          /* the SDK spells these short x0, y0; one word here, as gte_stsxy writes it */
    P_TAG_LONG xy1;
} LINE_F2;

typedef struct LINE_F3 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    P_TAG_LONG xy0;
    P_TAG_LONG xy1;
    P_TAG_LONG xy2;
    P_TAG_ULONG pad;  /* the polyline terminator, 0x55555555 */
} LINE_F3;

typedef struct LINE_F4 {
    P_TAG_ULONG tag;
    unsigned char r0, g0, b0, code;
    P_TAG_LONG xy0;
    P_TAG_LONG xy1;
    P_TAG_LONG xy2;
    P_TAG_LONG xy3;
    P_TAG_ULONG pad;  /* the polyline terminator, 0x55555555 */
} LINE_F4;

#ifndef AC_NATIVE
typedef struct DR_MODE {
    unsigned long tag;
    unsigned long code[2];
} DR_MODE;

void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw);
#endif

#ifndef AC_NATIVE
typedef struct DR_AREA {
    P_TAG_ULONG tag;
    P_TAG_ULONG code[2];
} DR_AREA;

void SetDrawArea(DR_AREA *p, RECT *r);

typedef struct DR_TWIN {
    P_TAG_ULONG tag;
    P_TAG_ULONG code[2];
} DR_TWIN;

void SetTexWindow(DR_TWIN *p, RECT *tw);
#endif

#endif /* PSYQ_GPU_H */
