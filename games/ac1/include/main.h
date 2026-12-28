#ifndef MAIN_H
#define MAIN_H

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
extern u8 D_80039C5E;
extern u8 D_80039D00;
extern u8 D_80039D2A;
extern char D_80039C8C[5] AC_PS1_ALIGN(4);
void func_800122A8(void);
s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2);
void *func_8002A490(void *dst, int val, unsigned int n);
int psyq_open(const char *path, int flags);
#define open psyq_open
void Ac1_RelocateFdat201(void);
void Ac1_RelocateFdat202(void);
void Ac1_RelocateFdat000(void);
void Ac1_RelocateFdat140(void);
void Ac1_RelocateMission(u8 mission_id);
void Ac1_RelocateLinkStage(u8 stage_id);
s32 func_8004C340(void);
s32 Ac1_RunModeOverlay(s32 mode);
struct Obj80039D18;
extern struct Obj80039D18 * __ptr32 D_80039D18;
#endif

/* @types */
typedef struct Obj800138F0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
} Obj800138F0;

typedef struct Obj80013A88 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    u8 _pad12[0xE];
} Obj80013A88;

typedef struct Elem80015580 {
    u8 unk0;
    u8 unk1;
    u8 unk2[4];
    u8 _pad6[0x22];
} Elem80015580;

typedef struct Obj800158C8 {
    u8 unk0;
    u8 unk1;
    u8 unk2;
} Obj800158C8;

typedef struct Obj80015E48 {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    s32 unk4;
    s32 * __ptr32 unk8;
    s32 unkC;
} Obj80015E48;

typedef struct Obj8001654C {
    Obj800158C8 unk0;
    u8 _pad3[0x1];
    s32 unk4;
} Obj8001654C;

typedef struct Obj80016A3C {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 _pad4[4];
} Obj80016A3C;

typedef struct Obj80077854 {
    u8 _pad0[0xE];
    s16 unkE;
} Obj80077854;

typedef struct Obj80013430 {
    s32 unk0;
    s32 unk4;
    s32 unk8;
} Obj80013430;

typedef struct Elem80015D80 {
    u16 * __ptr32 unk0;
    Obj800158C8 unk4;
    u8 _pad7[5];
} Elem80015D80;

typedef struct Elem80016D64 {
    s16 unk0;
    s8 unk2;
    u8 _pad3[7];
} Elem80016D64;

typedef struct Elem8004C840 {
    s16 unk0;
    u8 _pad2[0x2];
    u32 * __ptr32 unk4;
} Elem8004C840;

typedef struct Obj800121AC {
    u8 _pad0[0x14];
} Obj800121AC;

typedef struct Sub800121AC {
    u8 _pad0[0x5C];
} Sub800121AC;

typedef struct Obj800131D0 {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} Obj800131D0;

/* @externs */
#ifndef AC_NATIVE
void free2(u32 *arg0);
#endif
#ifdef AC_NATIVE
extern volatile u32 D_80049F98;
#else
extern volatile s32 D_80049F98;
#endif
#ifndef AC_NATIVE
s32 rsin(s32 arg0);
#endif
#ifndef AC_NATIVE
s32 rcos(s32 arg0);
#endif
void func_80013A88(s16 arg0, Obj80013A88 *arg1);
void func_80013AFC(s16 arg0, Obj80013A88 *arg1);
void func_80013B74(s16 arg0, Obj80013A88 *arg1);
#ifndef AC_NATIVE
Obj80013A88 *MulMatrix(Obj80013A88 *arg0, Obj80013A88 *arg1);
#endif
#ifndef AC_NATIVE
Obj80013A88 *MulMatrix2(Obj80013A88 *arg0, Obj80013A88 *arg1);
#endif
#ifndef AC_NATIVE
s32 SquareRoot0(s32 arg0);
#endif
s32 func_80014920(s32 arg0, s32 arg1);
s32 func_80014950(s32 arg0, s32 arg1);
#ifndef AC_NATIVE
s32 ratan2(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
s32 rand(void);
#endif
s32 func_80014F78(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 *arg5, s32 *arg6);
#ifndef AC_NATIVE
s32 CdControl(s32 arg0, u8 *arg1, s32 arg2);
#endif
#ifdef AC_NATIVE
extern Elem80015580 * __ptr32 D_8004A260;
extern Elem80015580 * __ptr32 D_8004A264;
#else
extern Elem80015580 *D_8004A260;
extern Elem80015580 *D_8004A264;
#endif
s32 func_8001586C(u8 arg0);
#ifndef AC_NATIVE
void EnterCriticalSection(void);
#endif
#ifndef AC_NATIVE
void ExitCriticalSection(void);
#endif
void func_800161F8(void);
#ifdef AC_PIE
Elem80015580 *func_80015B78(s32 arg0, u8 *arg1, s32 arg2, s32 arg3, uptr arg4);
#else
Elem80015580 *func_80015B78(s32 arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4); /* fork: retail returns the entry */
#endif
s32 func_80015C9C(u16 arg0, u16 arg1, u8 *arg2);
void func_80015E48(Obj80015E48 *arg0);
#ifndef AC_NATIVE
u32 *malloc2(s32 arg0);
#endif
#ifndef AC_NATIVE
void DrawSync(s32 arg0);
#endif
#ifndef AC_NATIVE
void VSync(s32 arg0);
#endif
extern volatile s32 D_80049F94;
#ifndef AC_NATIVE
s32 GetRCnt(s32 arg0);
#endif
u32 *func_80016190(s32 arg0);
void func_80016328(Obj8001654C *arg0, u32 *arg1, s32 arg2);
#ifdef AC_NATIVE
intptr_t func_800309A8(u32 arg0, u32 arg1, uptr arg2);
#else
s32 func_800309A8(u32 arg0, u32 arg1, u32 arg2); /* fork: returns the queried value; unsigned arguments */
#endif
s32 func_80016A3C(Obj80016A3C *arg0);
extern Obj80016A3C D_8004A268[];
#ifndef AC_NATIVE
void AddDrv(s32 *arg0);
#endif
extern s32 D_80039C0C;
#ifndef AC_NATIVE
void DelDrv(s32 *arg0);
#endif
#ifndef AC_NATIVE
void FlushCache(void);
#endif
extern s32 D_80011E14;
s32 func_80014988(s32 arg0, s32 arg1, s32 arg2);
#ifndef AC_NATIVE
void VectorNormalSS(Obj80013430 *arg0, Obj800138F0 *arg1);
#endif
void func_80013BE8(Obj800138F0 *arg0, Obj80013A88 *arg1);
#ifndef AC_NATIVE
void ApplyMatrixSV(Obj80013A88 *arg0, Obj800138F0 *arg1, Obj800138F0 *arg2);
#endif
s32 func_800158C8(Obj800158C8 *arg0);
void func_8001594C(Obj800158C8 *arg0, u32 arg1);
extern Elem80015D80 D_8004A2A4[];
void func_80015A08(Obj800158C8 *arg0, s32 arg1, Obj800158C8 *arg2);
s32 func_80015B24(u32 *arg0, s32 arg1);
#ifndef AC_NATIVE
void SsUtAllKeyOff(s32 arg0);
#endif
extern Elem80016D64 D_80041DE0[];
#ifndef AC_NATIVE
void SsVabClose(s16 arg0);
#endif
extern Elem8004C840 D_80041BD0[];
#ifndef AC_NATIVE
s32 CdRead(s32 arg0, u32 *arg1, s32 arg2);
#endif
#ifndef AC_NATIVE
s32 CdReadSync(s32 arg0, u8 *arg1);
#endif
void func_80015A48();
void func_80015DC0(s32 arg0);
#ifndef AC_NATIVE
void SetDispMask(s32 arg0);
#endif
#ifndef AC_NATIVE
void ClearImage(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
#endif
void func_800165E4(u16 arg0, u16 arg1, u32 *arg2);
void func_80011FD8(u32 *arg0);
#ifndef AC_NATIVE
void SetDefDispEnv(Obj800121AC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
#ifndef AC_NATIVE
void SetDefDrawEnv(Sub800121AC *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
#endif
#ifndef AC_NATIVE
void PutDispEnv(Obj800121AC *arg0);
#endif
#ifndef AC_NATIVE
void PutDrawEnv(Sub800121AC *arg0);
#endif
void func_80012048();
#ifdef AC_NATIVE
extern u32 * __ptr32 D_800112C8;
#else
extern u32 *D_800112C8;
#endif
extern u8 D_80039C60[];
extern s32 D_80049FA0;
#ifndef AC_NATIVE
s32 abs(s32 arg0);
#endif
Obj80015E48 *func_80015E68(Obj80015E48 *arg0, s32 arg1);

/* fork */
/* libgpu's TIM_IMAGE (ReadTIM's out-record): mode, then the CLUT's and the pixels' rects and data. */
typedef struct MainTim {
    u32 mode;
    void *crect;
    u32 *caddr;
    void *prect;
    u32 *paddr;
} MainTim;
#ifndef AC_NATIVE
void OpenTIM(u32 *addr); /* fork */
#endif
#ifndef AC_NATIVE
MainTim *ReadTIM(MainTim *tim); /* fork */
#endif
#ifndef AC_NATIVE
void LoadImage(void *rect, u32 *p); /* fork */
#endif
s32 *func_80015538(s32 *p, s32 v, s32 n); /* fork */
extern s32 D_80039CC0; /* fork: the start of the zeroed area, up to 0x801F8000 */
/* fork: libgpu's POLY_FT4 */
typedef struct MainPolyFT4 {
    u8 addr[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} MainPolyFT4;
/* fork: the loading screen's pulse (D_80049FA0 as a block): its phase and the textured quad it draws. */
typedef struct MainLoadPulse {
    s32 phase;
    MainPolyFT4 quad;
} MainLoadPulse;
extern MainLoadPulse D_80049FA0_s; /* fork: D_80049FA0, via c_syms.main.txt */
#ifndef AC_NATIVE
void DrawPrim(void *p); /* fork */
#endif
#ifndef AC_NATIVE
Obj80013A88 *MulMatrix0(Obj80013A88 *m0, Obj80013A88 *m1, Obj80013A88 *m2); /* fork */
#endif

/* fork */
/* The CD request queue's cursors as one block: where the next request is written, and the one being read (func_80015A48). */
typedef struct CdQueue {
    Elem80015580 * __ptr32 w;
    Elem80015580 * __ptr32 r;
} CdQueue;
extern CdQueue D_8004A260_q;
/* Four bytes copied as one block (lwl/lwr pairs: func_80015B78). */
typedef struct Blk4 {
    u8 b[4];
} Blk4;
/* The CD request queue's 16 entries (D_8004A260 and D_8004A264 point into it). */
extern Elem80015580 D_80049FE0[16];
/* A CD request queue entry (Elem80015580) as func_80015B78 fills it, word-aligned: the command, the state, the position
 * twice, the destination, the length in sectors and the callback. */
typedef struct CdReq {
    u8 cmd;
    u8 state;
    u8 pos[4];
    u8 pos2[4];
    u8 _padA[2];
    s32 dst;
    u32 len;
    s32 cb;
    u8 _pad18[0x10];
} CdReq;

/* fork */
typedef struct CdlLOCm {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} CdlLOCm;

/* fork */
typedef struct CdlFILEm {
    CdlLOCm pos;
    u32 size;
    char name[16];
} CdlFILEm;

/* fork */
#ifndef AC_NATIVE
CdlFILEm *CdSearchFile(CdlFILEm *fp, char *name);
#endif

/* fork */
#ifndef AC_NATIVE
s32 OpenEvent(u32 desc, s32 spec, s32 mode, void (*func)());
#endif
#ifndef AC_NATIVE
s32 EnableEvent(s32 event);
#endif
#ifndef AC_NATIVE
s32 SetRCnt(u32 spec, u16 target, s32 mode);
#endif
#ifndef AC_NATIVE
s32 StartRCnt(u32 spec);
#endif
void func_80030368(void);
#ifndef AC_NATIVE
s32 open(char *name, s32 mode);
#endif
s32 func_80015710(void);
void func_8001585C(void);
void func_80015854(void);
void func_80015864(void);
void func_80016220(void);
extern s32 D_80049F90;
extern s32 D_80049FCC;
extern s32 D_80049FD0;
extern s32 D_80049FD4;
extern s32 D_80049FDC;
extern s32 D_8004A278;
extern s32 D_8004A27C;
extern s32 D_8004A284;
extern s32 D_8004A288;
#ifdef AC_NATIVE
extern u8 * __ptr32 D_8004A394;
#else
extern u8 *D_8004A394;
#endif
extern char D_80039C98[];
extern u8 D_80043508[];

/* fork */
typedef struct XaTrack {
    CdlLOCm loc;
    u8 _pad4[0x20];
} XaTrack;

/* fork */
typedef struct Elem80042A86 {
    s16 id;
    u8 _pad2[6];
} Elem80042A86;

/* fork */
void func_800162E8(CdlLOCm *loc, char *name);
#ifndef AC_NATIVE
void SsInit(void);
#endif
#ifndef AC_NATIVE
void SsSetMVol(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsSetTableSize(u8 *table, s32 s_max, s32 t_max);
#endif
#ifndef AC_NATIVE
void SsSetTickMode(s32 mode);
#endif
#ifndef AC_NATIVE
void SsStart2(void);
#endif
#ifndef AC_NATIVE
void SsUtSetReverbType(s32 arg0);
#endif
void func_800228E4(void);
#ifndef AC_NATIVE
void SsUtSetReverbDepth(s32 arg0, s32 arg1);
#endif
#ifndef AC_NATIVE
void SsSetSerialAttr(s8 s, s8 attr, s8 mode);
#endif
#ifndef AC_NATIVE
void SsSetSerialVol(s8 s, s16 l, s16 r);
#endif
extern XaTrack D_80031784[];
extern u8 D_80041720[];
extern u8 D_80041BB8;
extern u8 D_80041BB9;
extern u8 D_80041BBA;
extern u8 D_80041BBB;
extern u8 D_80041BBC;
extern u8 D_80041BBD;
extern u16 D_80041BBE;
extern u8 D_80041BC0;
extern Elem80042A86 D_80042A86[];

/* fork: a player's record (0x39C bytes; the two at D_80040FA0, the current one at D_80039D18) */
typedef struct Obj80039D18 {
    u8 _pad0[0x254];
    u32 unk254;
    u8 _pad258[0x144];
} Obj80039D18;

/* fork */
extern Obj80039D18 D_80040FA0[];
void func_80016E14(void);

/* fork */
#ifndef AC_NATIVE
char *strcat(char *dst, char *src);
#endif
#ifndef AC_NATIVE
void *memcpy(void *dst, const void *src, u32 n);
#endif
extern char D_80039C94[];

/* fork: D_8004A2A4's records as func_80016678 fills them (the file's position and size after the table pointer) */
typedef struct Elem80015D80b {
    u16 * __ptr32 tbl;
    CdlLOCm loc;
    s32 size;
} Elem80015D80b;

/* fork */
#ifndef AC_NATIVE
s32 printf(char *fmt, ...);
#endif
u16 *func_80015508(u16 *arg0, u16 *arg1, s32 arg2);
void func_800165A8(u32 *arg0, Obj8001654C *arg1, s32 arg2);
extern u8 D_80048508[];
#ifdef AC_NATIVE
extern u8 * __ptr32 D_8004A394_a[];
#else
extern u8 *D_8004A394_a[]; /* D_8004A394 read as [0]: an in-struct load, which the store through e orders */
#endif

/* fork: the game loop's (func_800122A8) */
#ifndef AC_NATIVE
void ResetGraph(s32 mode);
#endif
#ifndef AC_NATIVE
void InitGeom(void);
#endif
void func_800167D0(void);
void func_80016ACC(void);
void func_80016678(u16 id, char *name);
void func_8009B414(void); /* the AC build menu (FDAT_201) */
extern u8 D_80039C68[];
extern s16 D_80041590;
extern s16 D_800411F4;
extern u8 D_800416CC;
extern u8 D_80041330;
extern u8 D_800411F8;
extern s32 D_80048610;
#ifdef AC_NATIVE
extern s32 (* __ptr32 D_8004ADA4)(void);
#else
extern s32 (*D_8004ADA4)(void);
#endif

/* fork */
/* The serial port's registers (the link cable), reached through D_80039BD4 (0x1F801050): data, status at 0x4, mode,
   control at 0xA, baud divisor at 0xE. The pointer variable itself is not volatile. */
typedef struct SioPort {
    u8 data;    /* 0x0 */
    u8 pad1[3];
    u16 stat;   /* 0x4 */
    u16 pad6;
    u16 mode;   /* 0x8 */
    u16 ctrl;   /* 0xA */
    u16 padC;
    u16 baud;   /* 0xE */
} SioPort;
#ifdef AC_NATIVE
extern volatile SioPort * __ptr32 D_80039BD4;
/* The same port's data register, read a word at a time. */
extern volatile u32 * __ptr32 D_80039BD8;
#else
extern volatile SioPort *D_80039BD4;
/* The same port's data register, read a word at a time. */
extern volatile u32 *D_80039BD8;
#endif
/* The link driver's two transfers (send at 0x8004080C, receive at 0x8004081C): busy flag, buffer, length, and for the
   send the DSR level (0x80040818). */
extern volatile s32 D_8004080C[];
extern volatile s32 D_80040810;
extern volatile s32 D_80040814;
extern volatile s32 D_80040818;
extern volatile s32 D_8004081C[];
extern volatile s32 D_8004081C_v; /* the receive's busy flag as a plain variable */
extern volatile s32 D_80040820;
extern volatile s32 D_80040824;
/* The send transfer as one block (D_8004080C_s, the same address): busy, buffer, bytes left, the DSR level last seen. */
typedef struct LinkXfer {
    s32 busy;   /* 0x0 */
    u8 * __ptr32 buf;    /* 0x4 */
    s32 len;    /* 0x8 */
    s32 dsr;    /* 0xC */
} LinkXfer;
extern volatile LinkXfer D_8004080C_s;
extern volatile LinkXfer D_8004081C_s; /* the receive block (its dsr is unused) */
/* Characters per DSR handshake, by the port's character-length bits. */
extern s16 D_80039C04[];
typedef struct Pad80039BEC {
    s32 now;    /* 0x0 */
    s32 mask;   /* 0x4 */
} Pad80039BEC;
#ifdef AC_NATIVE
extern Pad80039BEC * __ptr32 D_80039BEC;
#else
extern Pad80039BEC *D_80039BEC;
#endif

/* The interrupt controller (0x1F801070: status, mask) and the link driver's handler node for SysEnqIntRP. */
extern s32 D_80039BDC[4] AC_PS1_ALIGN(4);
/* The link driver's port settings: mode (0x8), control (0xA) and baud divisor (0xE), and the receive status. */
extern volatile u16 D_80040800;
extern volatile u16 D_80040800_a[]; /* the same halfword as an array */
extern volatile u16 D_80040802;
extern volatile u16 D_80040802_a[]; /* the same halfword as an array (base-register reads) */
extern volatile u16 D_80040806;
/* The link's poll callback (1 receiving or 2 sending, count): returns 0 to abort a blocking transfer. */
#ifdef AC_NATIVE
extern s32 (* __ptr32 D_80040808)(s32, s32);
#else
extern s32 (*D_80040808)(s32, s32);
#endif
#ifndef AC_NATIVE
s32 SysEnqIntRP(s32 arg0, void *arg1);
#endif
#ifndef AC_NATIVE
s32 SysDeqIntRP(s32 arg0, void *arg1);
#endif
#ifndef AC_NATIVE
s32 DeliverEvent(u32 ev, s32 spec);
#endif

/* A file request as the kernel hands it to a device driver (Psy-Q's iob): flags, buffer, length, error code. */
typedef struct Iob800314A0 {
    s32 flags;    /* 0x00: 0x8000 for a non-blocking request */
    s32 unit;     /* 0x04 */
    s32 buf;      /* 0x08 */
    s32 size;     /* 0x0C */
    s32 head;     /* 0x10 */
    s32 fd;       /* 0x14 */
    s32 err;      /* 0x18 */
} Iob800314A0;
s32 func_800303E8(s32 arg0, s32 arg1);
s32 func_80030448(s32 arg0, s32 arg1);
s32 func_800306C8(s32 arg0, s32 arg1);
s32 func_8003072C(s32 arg0, s32 arg1);

/* fork: the link call's (func_800309A8) */
extern volatile u16 D_80040806_a[]; /* D_80040806 as an array, via c_syms.main.txt */
/* The port settings as one block shaped like the port (mode D_80040800, control D_80040802, baud D_80040806). */
extern volatile SioPort D_800407F8_s;
/* The control bits for each character length setting (1..8; -1 for none). */
extern s16 D_80039BF0[];
extern s32 D_80040808_a[]; /* the link callback as a plain word array, via c_syms.main.txt */
#ifdef AC_NATIVE
extern u16 D_80031764[][18];
#define JTBL_PAD()
#else
#define JTBL_PAD() __asm__(".section .rodata\n\t.word 0\n.section .text")
#endif

#endif /* MAIN_H */
