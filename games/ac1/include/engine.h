#ifndef ENGINE_H
#define ENGINE_H

/*
 * Mission-engine types shared by FDAT_202-204 (fork). Upstream's per-unit headers describe the
 * same objects with their own sparse views (FDAT_203 / 204 often only the fields their matched
 * code reads); these are complete where the fork's functions need them, so one body ports to all
 * three units. Where an upstream prototype names its own type, the body casts to these.
 */

/* What a motion channel plays: an offset (from the clip) to its frame counts (u16), and the
   offsets (from the clip) to each mode's MotionAnim. */
typedef struct MotionClip {
    u8 unk0[0x8];
    s32 lenOff;        /* 0x08 */
    u16 anims[1];      /* 0x0C: by mode (upstream's Sub8004ECA8.unkC) */
} MotionClip;

typedef struct MotionAnim {
    u8 unk0[0xC];
    u16 unkC;          /* 0x0C: / 4 is the channel's unk6 */
    u16 unkE;          /* 0x0E: / 4 is its unk8 */
    s16 nframes;       /* 0x10 (upstream's Elem8004ECA8.unk10) */
} MotionAnim;

/* A key of a mode's key list (8 bytes): the frame it falls on and the root's offset there
   (func_8004E22C). */
typedef struct MotionMark {
    u16 frame;
    s16 x;
    s16 y;
    s16 z;
} MotionMark;

/* A mode's frame count and marks, from its 0x10 (func_8004EADC). */
typedef struct MotionMarks {
    s16 nframes;       /* 0x10 */
    s16 nmarks;        /* 0x12 */
    MotionMark marks[1]; /* 0x14 */
} MotionMarks;

/* A two-value oscillator (upstream's Sub8004EFB8, at MotionCh + 0x20 / + 0x28): the timer counts down by
   step; while it is positive the value is base + a, when it runs out base + b and it reloads. */
typedef struct Osc {
    s16 a;             /* 0x00 */
    s16 b;             /* 0x02 */
    u16 timer;         /* 0x04 */
    u16 step;          /* 0x06 */
} Osc;

/* One key of a motion channel's key list (func_8004EA3C copies them in, func_8004EDAC plays them). */
typedef struct MotionKey {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    s8 unk3;           /* < 0x40 and >= 0x40 are played differently */
} MotionKey;

/* Three shorts without SVECTOR's pad (copied as 6 bytes). */
typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

/* A motion channel (upstream's Sub8007618C, at Obj8007618C + 0x64): what it plays and toward what. */
typedef struct MotionCh {
    u8 mode;           /* 0x00: the current mode / clip */
    u8 unk1;           /* 0x01: 0xFF once the clip has run out (func_8004ED5C) */
    u8 unk2;           /* 0x02 */
    u8 unk3;
    u8 unk4[0x2];
    u16 unk6;          /* 0x06: with unk8, passed on by func_80074FA4 */
    u16 unk8;          /* 0x08 */
    s16 frame;         /* 0x0A: the current frame (upstream's unkA) */
    s16 val;           /* 0x0C: the value the mode was set with */
    s16 aux;           /* 0x0E: set when the mode changes (func_8004EA98) */
    u16 time;          /* 0x10: frames played */
    SVECTOR unk12;     /* 0x12 */
    u8 unk1A[0x2];
    MotionClip * __ptr32 clip;  /* 0x1C */
    Osc osc[6];        /* 0x20 */
    u8 unk50[0x4];
    u8 nkeys;          /* 0x54: how many keys (0xFF: one, held) */
    u8 key;            /* 0x55: the key being played */
    MotionKey keys[4]; /* 0x56 */
} MotionCh;

/* The engine's actor (upstream's Obj8007618C; its FDAT_203 / 204 views leave most of it padding). */
typedef struct ActorDef {
    u16 width;         /* 0x00: the actor's width and height (func_80077894) */
    u16 height;
    u16 unk4;          /* 0x04: the actor's unk18.pad */
    u8 unk6[0x2];
    s16 unk8;          /* 0x08: passed to func_800132CC with the actor's heading */
    u8 unkA[0x1E];
    void * __ptr32 clip;        /* 0x28: the actor's first motion clip */
} ActorDef;

/* Five halfwords a spawn record hands its actor (copied whole). */
typedef struct Half5 {
    s16 h[5];
} Half5;

/* An actor's spawn record (Actor.rec): its state and what is kept when the actor goes. */
typedef struct SpawnRec {
    u8 state;          /* 0x00: 0 = gone (func_80078D78), 3 = removed (func_80078E1C) */
    u8 unk1;
    u16 hp;            /* 0x02: kept from the actor */
    s16 x;             /* 0x04: its position, kept */
    s16 y;
    s16 z;
    s16 def;           /* 0x0A: its kind (the index of its ActorDef) */
    SVECTOR rot;       /* 0x0C: its angles, kept */
    u16 flags;         /* 0x14: bit 4 = keeps nothing; bits 8-11 = armour (func_800752F4) */
    u8 unk16[0x4];
    u16 unk1A;         /* 0x1A: / 200 is added to D_80048614 when it is removed */
    u8 unk1C[0x6];
    Half5 unk22;       /* 0x22: the actor's unkFC (func_80077894) */
} SpawnRec;

typedef struct Actor {
    SpawnRec * __ptr32 rec;     /* 0x00: NULL = free slot */
    ActorDef * __ptr32 def;     /* 0x04 */
    SVECTOR unk8;      /* 0x08 */
    SVECTOR unk10;     /* 0x10: unk10.vy is turned by func_80075FC0; unk10.pad is its area */
    SVECTOR unk18;     /* 0x18: takes unk10 when the motion mode is entered (func_80076C48) */
    SVECTOR prev;      /* 0x20: unk8 before this frame's update (func_80078970) */
    u16 width;         /* 0x28: func_8007A218 passes width / 2 and height / 2 */
    u16 height;        /* 0x2A: its centre is at unk8.vy - height / 2 */
    s16 unk2C;         /* 0x2C: func_80078598: the nearest target's d.vy (0x7FFF: none) */
    s16 unk2E;         /* 0x2E: the same for side 1 */
    s16 unk30;         /* 0x30: the nearest target's area (-1: none) */
    u16 unk32;         /* 0x32: bit 1 from bit 5 of its record's flags (func_80077894) */
    u8 unk34[0x2];
    u16 unk36;         /* 0x36: bit 1 = counts toward D_80048614 */
    u16 unk38;
    u8 side;           /* 0x3A */
    u8 unk3B;
    u8 unk3C;
    u8 unk3D;          /* 0x3D: the motion mode (0x10, 0x11, ...) */
    u8 unk3E;
    u8 unk3F;
    u8 unk40;          /* 0x40: counts down once it is destroyed; func_800754D0 bursts at 0 */
    u8 mode;           /* 0x41 */
    u8 unk42[0x6];
    void * __ptr32 link;        /* 0x48 */
    void (* __ptr32 think)();   /* 0x4C: run each frame by func_80078970, which then updates the area */
    void (* __ptr32 unk50)();
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();   /* 0x58: run each frame after think */
    void (* __ptr32 unk5C)();
    void * __ptr32 model;       /* 0x60: freed with func_800558A8 */
    MotionCh motion;   /* 0x64 */
    s16 unkCC[3];      /* 0xCC */
    s16 timer;         /* 0xD2: counted down per frame; func_800778B8 sets it */
    u8 unkD4[0x8];
    u8 aim;            /* 0xDC: what the actor faces (func_80075EB4): 0-5 = aimLink plus aimPos,
                          turned by 0 / 180 / 90 / 270 / 0 / 180 degrees; 6 = aimPos itself */
    u8 unkDD[0x3];
    struct Actor * __ptr32 aimLink; /* 0xE0 */
    SVECTOR aimPos;    /* 0xE4 */
    u8 goal;           /* 0xEC: the goal kind, 0-6 (func_800759A4 .. func_80075B08) */
    u8 unkED[0x3];
    void * __ptr32 goalLink;    /* 0xF0: link when the goal was set */
    SVECTOR goalPos;   /* 0xF4 */
    Half5 unkFC;       /* 0xFC: from its record's unk22 */
    u8 unk106[0x2];
    Vec3s unk108;      /* 0x108: the ground's lean, eased (func_80081358) */
    s16 unk10E;        /* 0x10E: eased by its speed (func_8007F9D8) */
    s32 unk110;
    u8 unk114[0x34];
    u16 unk148;
    u8 unk14A[0x4];
    u8 flash[0x3];     /* 0x14E: its muzzle flash's colour (func_8007B318) */
    u8 unk151[0xB];
    s32 unk15C;
    u16 hp;            /* 0x160 */
    u16 unk162;
    u16 unk164;        /* 0x164: an actor slot is 0x170 bytes (func_8006D628 steps over them) */
    u8 unk166[0xA];
} Actor;

/* How an actor bursts as it is destroyed (FDAT_202 D_8008EC30, func_800754D0): word 0 is the
   sparks' spec, whose bits 17-26 also size the debris; then the small sparks of the countdown. */
typedef struct BurstSpec {
    union {
        s32 spec;      /* 0x00: the sparks' spec (func_800869F0) */
        struct {
            u32 unk0 : 17;
            u32 size : 10; /* bits 17-26: the debris size (func_80086DDC) */
            u32 unk27 : 5;
        } b;
    } spark;
    s32 spark2;        /* 0x04: the countdown's small sparks (func_80086854) */
    s16 growArg;       /* 0x08: the growth effect (func_80086AD8): its argument, row, scale */
    s16 growRow;
    s16 growScale;     /* 0x0C: 0: none */
    s16 n;             /* 0x0E: how many sparks, and pieces of debris */
    s16 snd;           /* 0x10: the burst's sound (func_8004CC30) */
    u8 sndArg;         /* 0x12 */
    s8 sndPan;         /* 0x13 */
    s16 settle[3];     /* 0x14: func_800873F8's arguments */
    s16 snd2;          /* 0x1A: the countdown's sound, every fourth frame */
    u8 snd2Arg;        /* 0x1C */
    s8 snd2Pan;        /* 0x1D */
    s16 settle2[3];    /* 0x1E */
} BurstSpec;

/* The object func_800857EC initialises (called from func_800862E8 / func_80086448). */
typedef struct EObj800857EC {
    u8 unk0[0x10];
    u8 unk10;          /* 0x10 */
    u8 unk11[0xA7];
    SVECTOR unkB8;     /* 0xB8 */
    s16 unkC0;         /* 0xC0 */
    s16 unkC2;
    s16 unkC4;
    s16 unkC6;
    s16 unkC8;
    u8 unkCA[0x12];
    s32 unkDC;         /* 0xDC */
} EObj800857EC;

/* Two offsets from the start of their table, turned into addresses once (func_8006D9DC). */
typedef struct RelPair {
    u32 a;
    u32 b;
} RelPair;

/* An area of the map (upstream's Elem800730DC, D_801D0B68[]): its neighbours and its handler. */
typedef struct Area {
    s16 unk0;          /* 0x00 .. 0x24: five triples, reset to 0x7FFF by func_8006D39C */
    s16 unk2;
    s16 unk4;
    s16 unk6;          /* 0x06: -1 after a reset */
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;          /* 0x0E: the link list holds nlinks + unkE entries (func_80071E14) */
    s16 unk10;
    s16 unk12;
    s16 unk14;
    s16 unk16;         /* 0x16: passed to func_8006FA30 with a target in the area (func_8006DA98) */
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 tmd;           /* 0x1E: its model, D_801A5F34[0x104 + tmd]: it lists its lamps (func_80062974) */
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 nlinks;        /* 0x26 */
    u16 * __ptr32 links;        /* 0x28: the neighbouring areas' indices */
    void * __ptr32 ops;         /* 0x2C: the handler while something holds the area, else NULL */
    u32 flags;         /* 0x30: 0x200: its own box is the one at 0x18; 0x8000: unk34's low 12 bits squared */
    u32 unk34;         /* 0x34 */
    u16 * __ptr32 unk38;        /* 0x38: unk3C entries, or NULL */
    u8 unk3C;          /* 0x3C */
    u8 kind;           /* 0x3D: its handler (D_8019F51C from 0x60), 0xFF none */
    u8 unk3E[0x2];
} Area;

/* A box, two corners (an area's unk18-unk26, func_80071638's box). */
typedef struct SBox {
    SVECTOR lo;
    SVECTOR hi;
} SBox;

/* What func_80072120 hands out: a task block's header (the mission units' Sub801C5550 etc.). */
typedef struct Task {
    void (* __ptr32 func)();    /* 0x00 */
    void (* __ptr32 unk4)();    /* 0x04 */
    SVECTOR pos;       /* 0x08: starts as D_80039C78 */
} Task;

/* A tracked object (D_801E8B74[], ended by a NULL obj) and where it is relative to the player. */
typedef struct TargetObj {
    u8 unk0[0xE];
    u16 flags;         /* 0x0E: bits 0-2: the side */
    u8 unk10[0x2];
    u16 unk12;         /* 0x12: bits 0-2: its size, 64 units each */
    u8 unk14[0x2];
    s16 unk16;
} TargetObj;

/* A tracked object's word at 0x0C as func_80074CA0 reads it: bits 0-2 are its kind (TargetObj.flags
   is its top half). */
typedef struct TargetObjK {
    u8 unk0[0xC];
    u32 kind;          /* 0x0C */
} TargetObjK;

typedef struct Target {
    TargetObj * __ptr32 obj;    /* 0x00 */
    void * __ptr32 unk4;        /* 0x04 */
    u8 unk8[0x4];
    SVECTOR d;         /* 0x0C */
    SVECTOR unk14;     /* 0x14 */
} Target;

/* Effect objects (func_80089ECC's pool; D_8008EC88 is the dummy handed out when it is full). Like
   upstream, one view per function: the fields past 0xB8 depend on the kind at 0x10. */
typedef struct EObj80085328 {
    u8 unk0[0x12];
    s16 life;          /* 0x12: 0 ends the effect */
    void (* __ptr32 tick)();    /* 0x14 */
    u8 unk18;
    u8 row;            /* 0x19: its row of the unit's growth table */
    s16 size;          /* 0x1A */
    s16 grow;          /* 0x1C: added to size per frame */
    u16 scale;         /* 0x1E: 4.12 */
    u8 unk20[0x98];
    s16 unkB8;         /* 0xB8 */
    s16 unkBA;         /* 0xBA: size * scale */
    s16 unkBC;
} EObj80085328;

/* A row of the growth table (FDAT_202 D_800906C4): life, size, growth and its change per frame. */
typedef struct EffGrow {
    u16 life;
    s16 size;
    s16 grow;
    s16 accel;
} EffGrow;

typedef struct EObj8008582C {
    u8 unk0[0x10];
    u8 kind;           /* 0x10 */
    u8 unk11[0xA7];
    s16 unkB8;
    s16 unkBA;
    SVECTOR unkBC;
    SVECTOR unkC4;
    CVECTOR unkCC;
} EObj8008582C;

/* A hit as the damage helpers read it (upstream's FDAT_202 Obj80075280; FDAT_203 / 204 have no view). */
typedef struct Hit {
    u8 flags;          /* bits 4-5: the kind (0x20: scaled by the target's armour) */
    u8 unk1;
    u16 val;           /* the damage */
    u8 unk4;           /* scaled with it by a blast's falloff (func_800823E4) */
} Hit;

/* An effect that fires func_80087798 every `every` frames, `n` times (func_8008399C, ticked by
   func_80083928, upstream's Obj80083928). */
typedef struct EObj8008399C {
    u8 unk0[0x6];
    s16 unk6;          /* 0x06 */
    u8 unk8[0xA];
    s16 life;          /* 0x12 */
    void (* __ptr32 tick)();    /* 0x14 */
    Vec3s pos;         /* 0x18 */
    u8 every;          /* 0x1E */
    u8 kind;           /* 0x1F */
    u8 last;           /* 0x20: the count of the last firing */
    u8 count;          /* 0x21 */
} EObj8008399C;

/* The common head of an effect object (func_80085764 sets it up; FDAT_202's pool is
   upstream's Elem800835A0 D_801AEB3C[0x100]). */
typedef struct EffHead {
    SVECTOR pos;       /* 0x00: pos.pad is the slot's state: -1 = free (func_80089ECC) */
    s32 unk8;          /* 0x08 */
    s16 unkC;          /* 0x0C */
    s16 area;          /* 0x0E: from func_8006E6B4 unless given */
    u8 kind;           /* 0x10 */
    u8 unk11;          /* 0x11 */
    s16 life;          /* 0x12 */
    void (* __ptr32 tick)();    /* 0x14 */
} EffHead;

/* FDAT_202 D_801AD82C[0x100], unpacked by func_80056AD0 from 14-byte records. */
typedef struct Elem80056AD0 {
    SVECTOR unk0;
    u16 unk8;
    u8 unkA;
    u8 unkB;
    u8 unkC;
    u8 unkD;           /* cleared */
    u8 unkE[0x2];
} Elem80056AD0;

/* FDAT_202 D_80198808[0x20], filled by func_8007334C from a counted list. */
typedef struct Elem8007334C {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    u16 unk8[8];
} Elem8007334C;

#ifndef AC_NATIVE
/* libspu (in the executable) */
void SpuGetAllKeysStatus(char *status);

/* libsnd (in the executable) */
s16 SsUtKeyOnV(s16 voice, s16 vabId, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);
s16 SsUtSetVVol(s16 vc, s16 voll, s16 volr);
s16 SsUtChangePitch(s16 voice, s16 vabId, s16 prog, s16 old_note, s16 old_fine, s16 new_note,
                    s16 new_fine);
#endif

/* A loaded data block's slot (FDAT_202 D_8019F538[], func_80073AD8). */
typedef struct BlockSlot {
    u16 unk0;          /* 0x00: data[2] / 4 */
    u16 unk2;          /* 0x02: data[3] / 4 */
    s16 unk4;          /* 0x04: the slot's index */
    u8 unk6[0x22];
    u16 * __ptr32 data;         /* 0x28: its copy on the D_801A5DB8 heap */
} BlockSlot;

/* The area-mask builder's scratchpad (func_8006DE54, func_8006DEF4): the result and the x / y
   rows it is made from. */
typedef struct MaskScratch {
    u32 z[0x10];       /* 0x00: the z rows, then x & y & z */
    s32 w;             /* 0x40: words per mask row */
    s32 stride;        /* 0x44: words from the end of one row to the next */
    u8 unk48[0x38];
    u32 x[0x10];       /* 0x80 */
    u32 y[0x10];       /* 0xC0 */
} MaskScratch;

#ifdef AC_NATIVE
#ifdef AC_PIE
#ifndef Ac1_Scratchpad
#define Ac1_Scratchpad (*(u8 (*)[0x400])Ps1_Scratchpad)
#endif
#else
extern u8 Ac1_Scratchpad[0x400];
#endif
#define MSCRATCH ((MaskScratch *)Ac1_Scratchpad)
#else
#define MSCRATCH ((MaskScratch *)0x1F800000)
#endif

/* func_8005CE3C's distance test: a vector squared in place in the scratchpad (Square0). */
#ifdef AC_NATIVE
#define VSCRATCH ((VECTOR *)Ac1_Scratchpad)
#else
#define VSCRATCH ((VECTOR *)0x1F800000)
void Square0(VECTOR *v0, VECTOR *v1); /* libgte */
#endif

/* A sound slot (the executable's D_80041DE0[23]; upstream's Elem8004CF0C / Elem80016D64). */
typedef struct SndSlot {
    u16 unk0;          /* 0x00: 0 = not held */
    s8 voice;          /* 0x02: -1 = free */
    u8 sub;            /* 0x03: ranks slots of equal priority (func_8004D044) */
    u8 unk4[0x2];
    s16 id;            /* 0x06: the sound it plays */
    s16 prio;          /* 0x08 */
} SndSlot;

/* The executable's sound definitions (10 bytes each; upstream's Sub8004CF0C D_80042086[]). Retail
   reaches them and the bank table D_80041BD0 from one base: SND_DEF gives them from that base. */
typedef struct SndDef {
    s16 vab;           /* 0x0: its bank, an index into D_80041BD0 */
    s16 prog;          /* 0x2 */
    s16 tone;          /* 0x4 */
    s16 note;          /* 0x6: the note at pitch 0 */
    u16 prio;          /* 0x8 */
} SndDef;

#define SND_DEF ((SndDef *)((u8 *)D_80041BD0 + 0x4B6))

/* The executable's sound definitions (10 bytes each), seen from their priority (D_8004208E). */
typedef struct SndPrio {
    u16 prio;
    u8 unk2[0x8];
} SndPrio;

/* The actor kinds' handlers (FDAT_202 D_8019F51C; upstream's Sub80078CFC names only spawn). */
typedef struct ActorOps {
    u8 unk0[0x10];
    void (* __ptr32 remove)();  /* 0x10: called by func_80078E1C */
    u8 unk14[0xC];
    void (* __ptr32 spawn[1])(); /* 0x20: by kind */
} ActorOps;

/* The executable's func_800138F0: in turned about y by angle, into out (vx, vy, vz only). */
void func_800138F0(SVECTOR *in, SVECTOR *out, s32 angle);

/* A pending sound request (the executable's D_80042A86[4]). */
typedef struct SndReq {
    s16 id;            /* -1 = free */
    u16 unk2;
    u8 unk4;
    u8 unk5;
    s8 unk6;           /* signed: func_8004DCF8 passes it on with lb */
    u8 unk7;
} SndReq;

/* The engine globals from FDAT_202's D_801A5DB8. Upstream declares them one by one (D_801A5DB8,
   D_801A5DC0, D_801A5DC8); retail's code treats them as one block (its accesses don't move past
   stores the way separate globals' do), so fork code reaches them through this view of the first. */
typedef struct EngGlobals {
    s32 * __ptr32 heap;         /* D_801A5DB8: the block heap (func_80073AD8) */
    void * __ptr32 cur;         /* D_801A5DBC: the actor being updated (func_80078970) */
    void * __ptr32 curArg;      /* D_801A5DC0 */
    s32 unkC;          /* D_801A5DC4 */
    s32 busy;          /* D_801A5DC8: 1 while func_80078598 looks for targets: func_80075030's
                          box is then half as wide */
} EngGlobals;

/* Two shorts (copied as 4 bytes). */
typedef struct Vec2s {
    s16 x;
    s16 y;
} Vec2s;

/* A kind-2 effect with a vector (func_80089A80, ticked by func_800899E8). */
typedef struct EObj80089A80 {
    EffHead h;
    u8 unk18[0xC];
    SVECTOR unk24;     /* 0x24: its pad is set to 4 */
} EObj80089A80;

/* A kind-6 effect (func_80085948, func_80089DE4, func_80089484). */
typedef struct EObj80085948 {
    EffHead h;
    u8 unk18[0x2];
    s16 unk1A;         /* 0x1A: func_80089484's arguments, kept so it can spawn again */
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    u8 unk22[0x2];
    SVECTOR unk24;     /* 0x24: the effect's vector; its pad is set too */
    u8 unk2C[0x8C];
    CVECTOR col;       /* 0xB8 */
    s16 unkBC;
    s16 unkBE;
    s16 unkC0;
} EObj80085948;

/* A spark (the effect func_80086854 makes, ticked by func_8008523C). */
typedef struct Spark {
    EffHead h;         /* h.area is drawn with */
    u8 kind;           /* 0x18: its row of the kinds table (FDAT_202 D_80090164) */
    u8 step;           /* 0x19: added to frame and unkB8 each tick */
    u8 frame;          /* 0x1A */
    u8 col;            /* 0x1B: its colour (D_8008FB48[]); 7 = not drawn */
    u8 delay;          /* 0x1C: ticks before it starts */
    u8 unk1D[0x9B];
    s16 unkB8;         /* 0xB8: its size */
    s16 unkBA;         /* 0xBA: scales the kind's sizes, 6.10 */
    s16 unkBC;
} Spark;

/* A row of the spark kinds (upstream's Sub80086854 names only unk0). */
typedef struct SparkKind {
    u8 unk0;
    u8 unk1[0x3];
    u16 * __ptr32 sizes;        /* 0x04: by frame */
} SparkKind;

/* One sprite of a list (func_800513EC; upstream's Elem80051CDC names fields 2-8): its texture
   (D_8008ED68[]), flip, offset and colour (D_8008DA1C[]). */
typedef struct SprItem {
    s16 tex;
    s16 flip;
    u16 dx;
    u16 dy;
    s16 col;
} SprItem;

/* A part's start time (Obj800563DC.unk88[], 0x20 apart; func_80056304 spreads them). */
typedef struct PartTime {
    u32 * __ptr32 prim;         /* 0x00: the packet it takes (func_800560F4) */
    SVECTOR centre;    /* 0x04: the packet's vertices' average, transformed */
    s32 t;             /* 0x0C: the packet number it starts at; -1 ends the list (or no packet) */
    u32 uv0;           /* 0x10: the packet's texture words */
    u32 uv1;
    u16 uv2;
    u16 tri;           /* 0x1A: 1 = a triangle, 0 = a quad */
    u16 uv3;           /* 0x1C: quads only */
    u8 pad1E[0x2];
} PartTime;

/* The executable's func_80014D78: a random number below n. */
s32 func_80014D78(s32 n);

/* The executable's func_80014774: the direction a rotation (vx pitch, vy heading) points in. */
void func_80014774(SVECTOR *rot, SVECTOR *out);

/* The executable's func_80014AE4: the rotation (vx pitch, vy heading) that points along a vector. */
void func_80014AE4(s32 x, s32 y, s32 z, SVECTOR *rot);

/* The executable's func_800126D8: how well `to` scores from `from` (negative: not at all). */
s32 func_800126D8(SVECTOR *from, s32 arg1, s32 arg2, SVECTOR *to);

/* A kind-1 effect (func_80085A14). */
typedef struct EObj80085A14 {
    EffHead h;
    u8 unk18[0xA0];
    SVECTOR unkB8;     /* 0xB8 */
    Vec2s unkC0;       /* 0xC0 */
    s16 unkC4;
    s16 unkC6;
} EObj80085A14;

/* A 20-byte block (byte-aligned) and a rotation (s16 m[3][3]), copied as blocks. */
typedef struct Blk20 {
    u8 b[0x14];
} Blk20;

typedef struct Rot18 {
    s16 m[3][3];
} Rot18;

/* FDAT_202 D_800B1248[32]: what func_80056958 copies into D_801AC964[] (upstream's Elem80056A54,
   whose 0x50-0x67 it leaves padding: Slot80056958 is that view). */
typedef struct Tmpl80056958 {
    Blk20 m;           /* 0x00 */
    Rot18 r;           /* 0x14 */
    Vec2s d;           /* 0x26 */
    u16 e;             /* 0x2A */
} Tmpl80056958;

typedef struct Slot80056958 {
    Blk20 m;           /* 0x00 */
    u8 unk14[0x3C];
    Rot18 r;           /* 0x50 */
    Vec2s d;           /* 0x62 */
    u16 e;             /* 0x66 */
} Slot80056958;

/* A contact (func_80073F38 fills them, 0x30 apart; func_800743A0 ranks two for func_80015440). */
typedef struct Contact {
    void * __ptr32 obj;         /* 0x00: NULL = none (ranked last) */
    s32 dist;          /* 0x04 */
    u8 unk8[0xE];
    u16 flags;         /* 0x16: bit 1 = counts a quarter */
    s16 dx;            /* 0x18 */
    s16 dy;            /* 0x1A */
    u8 unk1C[0x14];
} Contact;

/* An effect that lays a trail (func_800841F8): each step spawns a segment (func_800866F0) from the
   last one, which moves with vel. */
typedef struct TrailEff {
    EffHead h;         /* 0x00 */
    u8 unk18[0x4];
    SVECTOR vel;       /* 0x1C */
    u8 unk24[0xC];
    struct TrailEff * __ptr32 last; /* 0x30: the last segment */
} TrailEff;

/* What a trail is drawn with (func_800841F8's second argument). */
typedef struct TrailSpec {
    u8 unk0[0x4];
    u16 unk4;
    u16 unk6;
    u8 unk8[0x10];
    CVECTOR col;       /* 0x18: col.cd is a segment's life */
    CVECTOR col2;      /* 0x1C */
} TrailSpec;

/* A projectile effect (func_80084DAC) and its kind's row (FDAT_202 D_80090354[], 14 bytes). */
typedef struct ShotKind {
    s16 unk0;          /* 0x00: func_80084B58's arguments */
    s16 unk2;
    s16 unk4;          /* 0x04: drawn with */
    u8 unk6;           /* 0x06: the burst it leaves (func_8008399C) */
    u8 unk7;
    u8 unk8;
    u8 unk9[0x5];      /* 0x09: passed to func_80056B54 */
} ShotKind;

typedef struct EObj80084DAC {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18: where the burst is laid (func_8008399C) */
    SVECTOR unk1E;     /* 0x1E: the direction it was fired in (func_80086448); func_80084B58's */
    SVECTOR unk26;     /* 0x26: its step along it (func_80084A98) */
    u16 kind;          /* 0x2E: its row of the kinds */
    u8 unk30[0x96];
    u16 blink;         /* 0xC6: toggled each tick */
} EObj80084DAC;

/* A kind-5 effect (debris; func_80086C9C, ticked by func_800853D4). */
typedef struct EObj80086C9C {
    EffHead h;         /* 0x00 */
    s16 unk18;         /* 0x18 */
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    u8 unk22[0x96];
    s16 unkB8;         /* 0xB8 */
    s16 unkBA;
    s16 unkBC;
    s16 unkBE;
} EObj80086C9C;

/* A flying effect (func_800898A4, ticked by func_80089758). */
typedef struct EObj800898A4 {
    EffHead h;         /* 0x00 */
    Vec3s unk18;       /* 0x18 */
    SVECTOR unk1E;     /* 0x1E */
    u8 unk26[0xA];
    s32 unk30;         /* 0x30 */
    s32 unk34;         /* 0x34 */
} EObj800898A4;

/* A collision polygon (20 bytes, word-aligned): its header word, facing and packed vertex
   indices (upstream's Obj80071610 bitfields at 0xA8 / 0xAC once copied there). */
typedef struct CollPoly {
    u32 hdr;           /* 0x00: bits 0 (a fourth vertex), 4-15: which vertices give each axis */
    s16 unk4;          /* 0x04: its facing: only polygons facing the query's dir are tested */
    s16 unk6;
    s32 d;             /* 0x08: the plane's offset (its normal: hdr >> 16, unk4, unk6) */
    u32 i0_0 : 3;      /* 0x0C: the vertices' indices, 12 bits each (upstream's unkA8_* / unkAC_*) */
    u32 v0 : 12;
    u32 i0_15 : 4;
    u32 v1 : 12;
    u32 i0_31 : 1;
    u32 i1_0 : 3;      /* 0x10 */
    u32 v2 : 12;
    u32 i1_15 : 4;
    u32 v3 : 12;       /* 0xFFF: no fourth vertex */
    u32 i1_31 : 1;
} CollPoly;

/* The polygon collision query (upstream's Obj80071610) with the fields its padding hides. */
typedef struct CollQuery {
    u8 unk0[0x48];
    struct BoxHit * __ptr32 out; /* 0x48: the next hit record */
    s32 dir;           /* 0x4C: the facing tested (0: both) */
    u8 unk50[0xC];
    s32 lo[3];         /* 0x5C: the query box */
    s32 hi[3];         /* 0x68 */
    SVECTOR alo;       /* 0x74: the area's box in its own frame (func_80071904) */
    SVECTOR ahi;       /* 0x7C */
    struct CollMesh * __ptr32 meshes; /* 0x84: the areas' meshes (D_80091228[]) */
    s32 areaIdx;       /* 0x88: the area being tested (func_8006FB6C) */
    s32 nper;          /* 0x8C: polygons per group */
    struct Area * __ptr32 area; /* 0x90: D_801D0B68[areaIdx] */
    struct CollMesh * __ptr32 mesh; /* 0x94: meshes[area->tmd] */
    u8 * __ptr32 polys;         /* 0x98: its polygons: a count, three axis tables (4, 0x24, 0x44), the list (0x64) */
    CollPoly poly;     /* 0x9C: the polygon being tested (func_80071610) */
    CollPoly * __ptr32 cur;     /* 0xB0 */
    CollPoly * __ptr32 end;     /* 0xB4 */
    CollPoly * __ptr32 gend;    /* 0xB8: the end of the current group */
    u32 groups;        /* 0xBC: which groups to test, bit 0 = the current one */
    SVECTOR * __ptr32 v[4];     /* 0xC0: the polygon's vertices */
    u8 unkD0[0x4];
    s32 side[4];       /* 0xD4: the point's side of each edge (func_80071220) */
    SVECTOR tmp2;      /* 0xE4: func_80071904's scratch */
    VECTOR tmp;        /* 0xEC */
    s16 corner[4][2];  /* 0xFC: each vertex's z and x */
    s16 unk10C;        /* 0x10C: the polygon's unk4 */
    s16 unk10E;        /* 0x10E: its header's top half */
    s16 unk110;        /* 0x110: its unk6 */
    s16 unk112;        /* 0x112: the box's y range */
    s16 unk114;
} CollQuery;

/* The 6-byte record a shot carries at 0x18 (the projectile views' "pos"; func_800835E8's arg2):
   func_80084EE0 hands its blast a copy with the halfword at +2 over 8 and the byte at +4 over 4. */
typedef struct ShotRec {
    s16 unk0;
    u16 unk2;
    u8 unk4;
    u8 unk5;
} ShotRec;

/* The second projectile (func_80086598, ticked by func_80084EE0). */
typedef struct EObj80084EE0 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18: its hit record (a ShotRec), func_800835E8's */
    SVECTOR dir;       /* 0x1E: its pad is cleared before the copy */
    SVECTOR unk26;     /* 0x26: func_80085AFC's */
    u8 unk2E[0x2];
    s32 unk30;         /* 0x30 */
    s32 unk34;         /* 0x34 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x80];
    u16 unkBC;         /* 0xBC: turns by 0x80 a tick (func_80084EE0) */
    s16 unkBE;         /* 0xBE: whether its kind is not 0x37 */
    u8 unkC0[0x6];
    u16 blink;         /* 0xC6 */
} EObj80084EE0;

/* The third projectile (func_800862E8, ticked by func_80084314), which follows a target, and its
   kind's row (FDAT_202 D_8009019C[], 40 bytes). */
typedef struct HomingKind {
    u16 unk0;          /* 0x00: from this tick on it no longer homes */
    u16 life;          /* 0x02 */
    u16 unk4;          /* 0x04: the row is also its trail's TrailSpec (func_800841F8) */
    u16 unk6;          /* 0x06 */
    u16 unk8;          /* 0x08: its glow's (func_8008589C) */
    u16 unkA;          /* 0x0A */
    u16 trail;         /* 0x0C: nonzero: it trails and glows */
    u16 unkE;          /* 0x0E: its speed (func_80083FA0, func_80015258) */
    s16 turn;          /* 0x10: its turn rate (func_800132CC) */
    s16 cone;          /* 0x12: how near its heading the aim counts as reached (func_800148E4) */
    u16 unk14;         /* 0x14: func_80015258's */
    u16 unk16;         /* 0x16: its debris count (func_80086DDC) */
    CVECTOR col;       /* 0x18: the trail's colours (TrailSpec) */
    CVECTOR col2;      /* 0x1C */
    s32 spark;         /* 0x20: its spark spec (func_80086854); bits 17-26 size its debris */
    s32 unk24;         /* 0x24: func_800873F8's packed arguments */
} HomingKind;

typedef struct EObj80084314 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    SVECTOR dir;       /* 0x1E */
    SVECTOR aim;       /* 0x26: the target's aim point (func_800742DC) */
    u8 unk2E[0x2];
    s32 unk30;         /* 0x30 */
    void * __ptr32 target;      /* 0x34 */
    u16 unk38;         /* 0x38: its age in ticks */
    u16 unk3A;         /* 0x3A: the tick it starts homing */
    u16 kind;          /* 0x3C: its row of the kinds */
    u16 unk3E;         /* 0x3E: bit 0: its heading reached the aim; bit 1: then lost it */
    u8 unk40[0x78];
    SVECTOR rot;       /* 0xB8: its heading (vx, vy); rot.pad nonzero: it sounds as it starts homing */
    u8 unkC0[0x6];
    u16 blink;         /* 0xC6 */
} EObj80084314;

/* A trail segment (func_800866F0, ticked by func_800851A8: upstream's Obj800851A8). */
typedef struct TrailSeg {
    EffHead h;         /* 0x00 */
    CVECTOR col;       /* 0x18 */
    SVECTOR vel;       /* 0x1C */
    SVECTOR unk24;     /* 0x24 */
    u8 unk2C[0x8C];
    SVECTOR unkB8;     /* 0xB8 */
    CVECTOR col2;      /* 0xC0 */
    s16 unkC4;         /* 0xC4 */
    s16 unkC6;         /* 0xC6 */
} TrailSeg;

/* A kind-6 drifting particle (func_80086F20, ticked by func_80085454: upstream's Obj80087A24): it
   moves by vel >> 8, speeding up by acc, while it turns and its colour steps by dcol. */
typedef struct EObj80085454 {
    EffHead h;         /* 0x00 */
    SVECTOR vel;       /* 0x18: vel.pad is its turn rate */
    SVECTOR acc;       /* 0x20 */
    CVECTOR dcol;      /* 0x28: added to col each tick */
    u8 unk2C[0x8C];
    CVECTOR col;       /* 0xB8 */
    s16 unkBC;         /* 0xBC */
    s16 angle;         /* 0xBE */
    s16 unkC0;         /* 0xC0 */
} EObj80085454;

/* A 14-byte block, copied whole. */
typedef struct Blk14 {
    s16 v[7];
} Blk14;

/* A kind-3 falling piece (func_80087070, ticked by func_80085510: upstream's Obj80085510): it falls
   with vel and turns by spin. */
typedef struct EObj80085510 {
    EffHead h;         /* 0x00 */
    SVECTOR vel;       /* 0x18 */
    SVECTOR spin;      /* 0x20 */
    u8 unk28[0x90];
    Blk14 unkB8;       /* 0xB8 */
    SVECTOR rot;       /* 0xC6 */
    s16 unkCE;         /* 0xCE */
} EObj80085510;

/* An expanding blast (func_80087798, ticked by func_80085580: upstream's Obj80085580) and its
   kind's row (FDAT_202 D_80090364[], 48 bytes: upstream's Elem80085580 names what the tick reads). */
typedef struct BlastKind {
    u8 unk0;           /* 0x00: 0xFF: the blast is marked (pos.pad = 1) */
    u8 life;           /* 0x01 */
    u16 size;          /* 0x02: its starting size */
    u16 grow;          /* 0x04: added to the size each tick */
    u8 unk6[0xE];
    u16 unk14;         /* 0x14: with a position only */
    u16 unk16;         /* 0x16 */
    u8 unk18[0xA];
    CVECTOR col;       /* 0x22: its starting colour */
    u8 unk26[0x6];
    s32 unk2C;         /* 0x2C */
} BlastKind;

typedef struct EObj80085580 {
    EffHead h;         /* 0x00 */
    union {
        Vec3s pos;     /* where it is, when it is given one */
        u8 given;      /* 0: none (the byte func_80085580 tests, upstream's unk18) */
    } at;              /* 0x18 */
    u8 unk1E[0x2];
    s32 unk20;         /* 0x20 */
    u16 grow;          /* 0x24 */
    s16 unk26;         /* 0x26 */
    u16 unk28;         /* 0x28 */
    u16 unk2A;         /* 0x2A */
    u8 life;           /* 0x2C: its full life */
    u8 kind;           /* 0x2D: its row of the kinds */
    u8 unk2E[0x8A];
    s16 unkB8;         /* 0xB8: the kind's unk0 */
    s16 unkBA;         /* 0xBA */
    s16 rot[3];        /* 0xBC: random */
    u8 unkC2[0x2];
    u16 size[3];       /* 0xC4 */
    u8 unkCA[0x2];
    CVECTOR col;       /* 0xCC */
} EObj80085580;

/* A tracked object as func_8008A464 reads it: which way it faces, and its kind. */
typedef struct TargetFace {
    s16 unk0;
    s16 nx;            /* 0x02: with nz, the way it faces (x 4096) */
    s16 unk4;
    s16 nz;            /* 0x06 */
    u8 unk8[0x4];
    u32 kind;          /* 0x0C: bits 0-2: kinds 2 and 3 are only offered when they face the probe */
} TargetFace;

/* An area's handler block (Area.ops). */
typedef struct AreaOps {
    void * __ptr32 unk0;
    s32 (* __ptr32 offer)();    /* 0x04: (area, arg, target): non-zero when it takes the target */
    SVECTOR vel;       /* 0x08: how a lift moves (func_800718CC) */
} AreaOps;

/* A map object (FDAT_202 D_80198B08[0x200], 52 bytes: upstream's Elem800736AC), loaded by
   func_800731E8 from 32-byte records. */
typedef struct MapObj {
    SVECTOR pos;       /* 0x00: pos.pad is its kind (-1: none) */
    SVECTOR rot;       /* 0x08 */
    s32 unk10;         /* 0x10 */
    void * __ptr32 unk14;       /* 0x14 */
    u8 unk18;          /* 0x18 */
    u8 unk19;          /* 0x19 */
    s16 unk1A;         /* 0x1A */
    u16 unk1C;         /* 0x1C: from its kind's row (D_80198808[]); 0xC000 without a kind */
    u16 unk1E;         /* 0x1E */
    u16 unk20;         /* 0x20 */
    u16 unk22[8];      /* 0x22 */
    u8 unk32[0x2];
} MapObj;

/* A 44-byte record the mission loader fills from 20 halfwords of its data (FDAT_202 D_8019FAB8[0x100],
   func_80073B74; FDAT_203/204 keep two). */
typedef struct Elem80073B74 {
    u8 unk0;           /* 0x00: cleared */
    u8 unk1;
    u16 unk2;          /* 0x02: a copy of unk4[11] */
    u16 unk4[20];      /* 0x04 */
} Elem80073B74;

/* What func_8007B27C (FDAT_203/204) charges: a cost, when bit 5 of its flags asks for it. */
typedef struct Charge8007B27C {
    u8 unk0[0x12];
    u16 cost;          /* 0x12 */
    u8 unk14[0x10];
    u8 flags;          /* 0x24 */
} Charge8007B27C;

/* A HUD target marker (FDAT_202 D_80041024[8], upstream's Elem8007BA2C), drawn by func_80051D04. */
typedef struct Marker {
    void * __ptr32 target;      /* 0x00: what it marks; NULL: unused */
    s32 val;           /* 0x04: the number shown beside it */
    s16 unk8;          /* 0x08: frames until the lock lands (func_8007A5EC) */
    s16 unkA;          /* 0x0A: frames it has been held */
    s16 x;             /* 0x0C: its screen position, eased toward the projection by quarters */
    s16 y;
    SVECTOR pos;       /* 0x10: where it is; pos.pad bit 3: "LOCK" in place of the number, locked */
    SVECTOR rel;       /* 0x18: its angles off the view (func_80072C98); a missile's aim adds a quarter (func_8007B8CC) */
    u8 unk20[0x6];
    s16 unk26;         /* 0x26: its locks (func_8007BBC4); passed to func_80051CDC */
    SVECTOR vel;       /* 0x28: how far it moved last frame (func_8007A5EC) */
} Marker;

/* A gun's bullet (FDAT_203 D_8008A220, by WeaponSpec.row under 0x14). */
typedef struct GunKind {
    s32 unk0;          /* 0x00: read by func_80084B44 */
    s32 unk4;
    s16 speed;         /* 0x08 */
    s16 jitter;        /* 0x0A */
    s16 unkC;
    s16 unkE;
    s16 unk10;
    u8 unk12[0x3];
    u8 snd;            /* 0x15 */
    u8 unk16[0x2];
    CVECTOR col;       /* 0x18 */
} GunKind;

/* One shot of a volley (func_800768F8): bits 15 and 12-14 of unk0 pick how it aims and what it fires. */
typedef struct ShotSpec {
    u16 flags;         /* 0x00: bits 0-7: the part it fires from; 8-11: the kind; 12-14: the family; 15: straight ahead */
    u16 unk2;          /* 0x02: the part it aims along */
    s16 speed;         /* 0x04 */
    s16 unk6;          /* 0x06 */
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 snd;           /* 0x10 */
    u8 col[0x6];       /* 0x12: a CVECTOR */
    s32 unk18;
    s32 unk1C;
} ShotSpec;

/* A shoulder cannon's row (FDAT_203 D_8008A348, by WeaponSpec.row). */
typedef struct CannonRow {
    u16 speed;         /* 0x00 */
    u16 recoil;        /* 0x02 */
    u8 trigger;        /* 0x04: 0: fires on the press; 1: while held */
    u8 unk5;
} CannonRow;

/* A missile launcher's row of its table (FDAT_203 D_8008A300, by WeaponSpec.row). */
typedef struct WeaponRow {
    u8 kind;           /* 0x00: the missile's kind and its next argument (func_80084F94) */
    u8 unk1;
    u8 n[2];           /* 0x02: how many each pair of parts fires */
    u16 spreadX;       /* 0x04: the random spread of a missile's pitch */
    u16 spreadY;       /* 0x06: and of its heading */
} WeaponRow;

/* A weapon as its launcher reads it (func_8007BBC4). */
typedef struct WeaponSpec {
    u8 unk0;
    u8 row;            /* 0x01: its WeaponRow */
    u8 parts[4];       /* 0x02: the two pairs of parts it fires from */
    u8 unk6[0x3];
    u8 unk9;           /* 0x09: bits 0-1: 1, 2 or 4 shots a volley (func_8007B318); bit 2: fires straight along its parts; bit 3 */
    u8 unkA;           /* 0x0A: as a signed byte, the pad of its motion's unk12 */
    u8 unkB;
    u8 flags;          /* 0x0C: bit 7: takes the locks without the fire buttons */
    u8 unkD[0x3];
    u16 ammo;          /* 0x10 */
    u8 unk12[0x2];
    s16 unk14;         /* 0x14: its reach (func_80072C98) */
    s16 unk16;         /* 0x16: passed to the shot (func_8007B318) */
    s16 unk18;         /* 0x18, 0x1A: the angles off the view it marks within */
    s16 unk1A;
    s16 unk1C;         /* 0x1C, 0x1E: the angles it locks within */
    s16 unk1E;
    s16 unk20;         /* 0x20: how long a lock takes, by the target's speed */
    u8 unk22;
    u8 wait;           /* 0x23: frames between its volleys */
    Vec3s unk24;       /* 0x24: passed to func_80084F94 */
} WeaponSpec;

/* A row of the player's table (Player80039D18.rows): the values one of its modes uses. */
typedef struct PlayerRow {
    u8 unk0[0x7];
    u8 unk7;           /* 0x07-0x09: func_8007CB08 scales its unk218 / 21A / 21C from these */
    u8 unk8;
    u8 unk9;
    u8 unkA[0x4];
    u16 unkE;          /* 0x0E: unk10 starts from this (func_8007D704) */
    u16 unk10;
    u8 unk12[0xA];
    s16 unk1C;         /* 0x1C, 0x1E: the angles of the waves that squeeze its sight (func_80052238) */
    s16 unk1E;
    u8 unk20[0x1C];
} PlayerRow;

/* The executable's D_80039D18 as FDAT_203/204 read it further on (upstream's Obj800781F0 /
   Obj80077EAC). */
typedef struct Player80039D18 {
    u32 unk0;          /* 0x00: the pad as read over the link (unk4: the frame before) */
    u32 unk4;
    u32 unk8;          /* 0x08: the pad's buttons held (unkC: last frame's) */
    u32 unkC;
    u8 unk10[0x2];
    s16 unk12;
    u8 unk14[0x4];
    u8 unk18;          /* 0x18: its row of unk2DA (func_8007CB08) */
    u8 unk19;
    u8 unk1A;          /* 0x1A: the motion a shoulder cannon kneels with (func_8007BE54) */
    u8 unk1B[0x3];
    u16 unk1E;
    u16 unk20;         /* 0x20: bit 0, bit 1: held over from func_80080FE4's fire button */
    u16 unk22;         /* 0x22: 0 lets a weapon with bit 7 of its byte 0xC lock without the button */
    EffHead * __ptr32 unk24;    /* 0x24: a shot it tracks, dropped once its slot is free */
    SVECTOR aim;       /* 0x28: the launcher's sight, eased to its marker's angles; pad: 1 while it is on one (func_8007AB4C) */
    SVECTOR aimAt;     /* 0x30: where the sight points */
    SVECTOR seg[2];    /* 0x38: the segment func_80078FE4 swept last */
    u8 unk48;          /* 0x48: 1 from the blade's first frame until the fire button is pressed (func_80079144) */
    u8 unk49[0x3];
    void * __ptr32 unk4C;       /* 0x4C: its row of D_8008A374 (func_8007D704) */
    u8 unk50[0x30];
    Marker * __ptr32 unk80;     /* 0x80: the marker with the most locks (func_8007BBC4) */
    Marker marks[8];   /* 0x84: the HUD target markers (FDAT_202 D_80041024) */
    u32 unk204;        /* 0x204: unk270 squared (func_8007D704) */
    u16 unk208;
    u16 unk20A;
    u16 unk20C;
    u16 unk20E;
    u16 unk210;        /* 0x210: its walking acceleration (func_8007F9D8) */
    u16 unk212;        /* 0x212: and its top speed */
    u16 unk214;
    u16 unk216;
    u16 unk218;        /* 0x218: from that row (func_8007CB08) */
    u16 unk21A;
    u16 unk21C;
    u16 unk21E;
    s16 unk220;        /* 0x220: the turn rate func_80077C80 drives (within 0x300 either way) */
    s16 unk222;        /* 0x222: its acceleration (within 0x30) */
    s16 unk224;        /* 0x224: frames the turn input is ignored for */
    SVECTOR unk226[4]; /* 0x226: its sight's boxes; 2 and 3 give the lock's distance (func_80050888) */
    s16 unk246;        /* 0x246: the beat of the warning under its reserve */
    s16 unk248;        /* 0x248: the energy spent last frame */
    s16 unk24A;        /* 0x24A: the lock warning's beat, unk24C: from when it shows */
    s16 unk24C;
    s16 unk24E;        /* 0x24E: a flash's frames */
    s16 unk250;        /* 0x250: the hit flash's frames (func_8007C740) */
    u8 unk252[0x2];
    u8 unk254[0x3];    /* 0x254: a word with unk257, bit 16 of it cleared at death (func_8007CB90) */
    u8 unk257;         /* 0x257: its weight class: 4 and up, 6 and up change what it can do */
    u8 unk258;
    u8 unk259;         /* 0x259-0x261: the build's bytes its stats are scaled from (func_8007D704) */
    u8 unk25A;
    u8 unk25B;
    u8 unk25C;
    u8 unk25D;
    u8 unk25E;
    u8 unk25F;
    u8 unk260;
    u8 unk261;
    u8 unk262;         /* 0x262: the chance a frame of shooting down a shot (func_8007CB90) */
    u8 unk263;         /* 0x263: how far off its view it can (x 8) */
    u16 unk264;
    u16 unk266;
    u16 unk268;
    u16 unk26A;        /* 0x26A: under this charge, it recovers and burns at a quarter */
    u16 unk26C;
    u16 unk26E;        /* 0x26E: the blade lunge's cost */
    u16 unk270;
    u16 unk272;        /* 0x272: its hit points */
    u8 unk274;         /* 0x274: func_80073FAC's scale (/ 64) for kind 1 */
    u8 unk275;         /* 0x275: and for kind 2 */
    u8 unk276;
    u8 unk277[0x3];
    u8 unk27A;         /* 0x27A */
    u8 unk27B;
    u8 unk27C;
    u8 unk27D[0x8];    /* 0x27D: the parts it wears (0xFF: none), each added to its model (func_8004F7C8) */
    u8 unk285;
    u16 unk286;
    u8 unk288[0x8];
    u16 unk290;        /* 0x290, 0x292, 0x2A0, 0x2A4: the direction buttons (func_80080FE4) */
    u16 unk292;
    u16 unk294;        /* 0x294, 0x296: two more it tests */
    u16 unk296;
    u16 unk298;        /* 0x298: the button that changes weapons */
    u16 unk29A;        /* 0x29A: the button that gives motion 0x40 */
    u16 unk29C;        /* 0x29C: the buttons that fire the locked missiles (func_8007BBC4) */
    u16 unk29E;        /* 0x29E: the button that swings the blade */
    u16 unk2A0;
    u16 unk2A2;        /* 0x2A2, 0x2A6: the buttons that turn one way and the other */
    u16 unk2A4;
    u16 unk2A6;
    u8 unk2A8;         /* 0x2A8, 0x2A9: the parts its interceptor fires between */
    u8 unk2A9;
    u8 unk2AA;         /* 0x2AA, 0x2AB: the parts func_80078FE4's segment runs between */
    u8 unk2AB;
    u8 unk2AC[0x2];
    u8 unk2AE;         /* 0x2AE: the part that leans with the ground (func_80081358) */
    u8 nparts;         /* 0x2AF: how many pairs of parts[] the thrust effect picks from (func_8007F9D8) */
    u8 parts[4][2];    /* 0x2B0: pairs of parts (func_8007843C's shots) */
    Vec3s blade;       /* 0x2B8: what the blade's sweep hits with (func_80078FE4, func_80079624) */
    u16 unk2BE;        /* 0x2BE: the bits func_80078B38 toggles */
    u8 unk2C0[0x18];
    u8 unk2D8;         /* 0x2D8: how many rows of unk2DA */
    u8 unk2D9;
    PlayerRow rows[1]; /* 0x2DA: unk2D8 of them */
} Player80039D18;
/* A word read as a struct member, not through a plain pointer: the scheduler treats their aliasing differently. */
typedef struct Word32 {
    s32 v;
} Word32;

/* A flag word set and cleared as a bit field: `lhu; andi; sh` through one base register. */
/* The mission's globals as a block (D_8019F518 in FDAT_202, D_801AB678 in FDAT_204). */
typedef struct MissionState {
    u8 arena;          /* 0x00: its number */
    u8 unk1[0x3];
    void * __ptr32 ops;         /* 0x04: its handlers (FDAT_202 D_8019F51C, FDAT_204 D_801AB67C) */
    u8 unk8[0x4];
    s32 flags;         /* 0x0C: FDAT_202 D_8019F524, FDAT_204 D_801AB684 */
    u16 fade;          /* 0x10: frames left once it has ended */
    u16 time;          /* 0x12: frames it has run */
    u16 hold;          /* 0x14: >1: frames until it may be cleared; 1: the event ends it */
} MissionState;

typedef struct BitFlag3 {
    u16 b0 : 3;
    u16 rest : 13;
} BitFlag3;

typedef struct BitFlag0 {
    u16 b0 : 1;
    u16 rest : 15;
} BitFlag0;

#define PLAYER ((Player80039D18 *)D_80039D18)

/* The count func_8007B27C charges it from (the executable's D_80039D18, upstream's Obj800781F0). */
typedef struct Count8007B27C {
    u8 unk0[0x1E];
    u16 left;          /* 0x1E */
    u16 flags;         /* 0x20: bit 0: nothing may be charged */
} Count8007B27C;

/* A listed position (FDAT_203/204's D_8019B270[] / D_801AB468[], FDAT_202's Obj80073598): what
   func_8007291C offers func_80012E5C. */
typedef struct ListPos {
    SVECTOR pos;       /* 0x00 */
    u8 unk8[0x16];
    u16 unk1E;         /* 0x1E */
    u16 unk20;         /* 0x20 */
} ListPos;

/* The handler table (D_8019F51C) as the map objects and areas use it. */
typedef struct MapOps {
    u8 unk0[0x60];
    void (* __ptr32 area[0x10])(); /* 0x60: by kind, run as each area is loaded (func_80071E14) */
    void (* __ptr32 init[1])(); /* 0xA0: by kind, run as each map object is loaded (func_800731E8) */
} MapOps;

/* A collision mesh (the queries' unk94): its vertices. */
typedef struct CollMesh {
    SVECTOR * __ptr32 verts;
    u8 * __ptr32 polys;         /* the polygon data (CollQuery.polys) */
} CollMesh;

/* A box query's hit record (BoxObj.out, 28 bytes). */
typedef struct BoxHit {
    CollPoly * __ptr32 poly;    /* 0x00: the polygon hit */
    struct Area * __ptr32 area; /* 0x04: the query's area */
    CollMesh * __ptr32 mesh;    /* 0x08 */
    SVECTOR unkC;      /* 0x0C: the query's unk50 (modes 0 and 1) */
    u8 unk14[0x8];
} BoxHit;

/* The box query (func_8006F08C: a box against the polygons; upstream's Obj8006F234, which leaves
   0x64-0x73 padding; its polygon fields from 0x8C are CollQuery's) and the corner func_8006F300
   picks for func_8006F234. */
typedef struct BoxObj {
    u8 unk0[0x48];
    BoxHit * __ptr32 out;       /* 0x48: the next hit record */
    s32 mode;          /* 0x4C */
    SVECTOR unk50;     /* 0x50 */
    u8 unk58[0x8];     /* 0x58: func_8006EB10's */
    SVECTOR * __ptr32 dir;      /* 0x60: where func_8006F83C turns a direction into (func_8006EB10 tests it) */
    SVECTOR lo;        /* 0x64: the box */
    SVECTOR hi;        /* 0x6C */
    SVECTOR alo;       /* 0x74: the area's box in its own frame (func_8006F83C) */
    SVECTOR ahi;       /* 0x7C */
    struct CollMesh * __ptr32 meshes; /* 0x84: D_80091228 (func_800722B4) */
    s32 areaIdx;       /* 0x88: the area being tested (func_8006F4D8; func_8006FB6C's) */
    s32 nper;          /* 0x8C: polygons per group */
    struct Area * __ptr32 area; /* 0x90: the area being tested */
    CollMesh * __ptr32 mesh;    /* 0x94 */
    u8 * __ptr32 polys;         /* 0x98: the mesh's polygon block */
    CollPoly poly;     /* 0x9C: the polygon being tested */
    CollPoly * __ptr32 cur;     /* 0xB0 */
    CollPoly * __ptr32 end;     /* 0xB4 */
    CollPoly * __ptr32 gend;    /* 0xB8 */
    u32 groups;        /* 0xBC */
    SVECTOR * __ptr32 v[4];     /* 0xC0: the polygon's vertices */
    s32 unkD0;         /* 0xD0: dir against the polygon's facing (func_8006EB10) */
    s32 side[4];       /* 0xD4: a point's side of each edge (func_8006E8D4) */
    SVECTOR corner;    /* 0xE4: also func_8006F83C's scratch */
    s16 pt[4][2];      /* 0xEC: the vertices across the axis func_8006EB10 solves the plane on */
    s16 unkFC;         /* 0xFC: the plane normal's component on that axis */
    s16 unkFE;         /* 0xFE: and the two across it */
    s16 unk100;
    s16 unk102;        /* 0x102: the box's range on that axis */
    s16 unk104;
} BoxObj;

/* libgpu's RECT. */
typedef struct VramRect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} VramRect;

/* A VRAM capture slot (FDAT_202 D_801AC8A4[8], 24 bytes: upstream's Elem80057134; mode 0xFF:
   free). func_80056C6C reads a rectangle of VRAM into its buffers. */
typedef struct CapSlot {
    u8 mode;           /* 0x00: 1: 4-bit, 2: 16-bit, 3: 8-bit */
    u8 unk1;           /* 0x01 */
    u8 unk2;           /* 0x02 */
    u8 unk3;           /* 0x03 */
    VramRect rect;     /* 0x04: w in halfwords */
    s16 unkC;          /* 0x0C */
    u8 unkE[0x2];
    u32 * __ptr32 buf;          /* 0x10 */
    u32 * __ptr32 buf2;         /* 0x14: the 8-bit mode's second buffer */
} CapSlot;

/* The CD music state (the executable's data at 0x80041BBE: upstream's D_80041BBE, D_80041BC0,
   D_80041BC1, D_80041BC2). A struct in the original: func_8004DB18 reaches its fields as
   offsets of one symbol (configs/USA/c_syms.*.txt: gCdState). */
typedef struct CdState {
    u16 track;         /* D_80041BBE: file << 4 | channel (0xFFFF: none) */
    u8 playing;        /* D_80041BC0 */
    u8 flags;          /* D_80041BC1: bit 0: the track loops */
    volatile u8 status; /* D_80041BC2: 0xFF while busy; the CD callback func_8004DA1C bumps it */
} CdState;

extern CdState gCdState;

/* A reverb setting (the executable's D_80041EC6[] rows, 7 bytes; D_80041BC8 holds the current
   one, upstream's seven s8s). */
typedef struct Reverb {
    u8 type;
    u8 depth[2];       /* left, right */
    u8 vol[2];         /* left, right */
    u8 feedback;
    u8 delay;
} Reverb;

/* The room the player is in (FDAT_202 D_801AD668, upstream an s32) as func_8004DCF8 reads it. */
typedef struct RoomInfo {
    u8 unk0[0x30];
    u32 flags;         /* 0x30: bits 18-23: its reverb (D_80041EC6[]) */
} RoomInfo;

/* A projectile with a velocity (func_800860EC, ticked by func_80083D38). */
typedef struct EObj80083D38 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    s16 unk1E;         /* 0x1E */
    SVECTOR vel;       /* 0x20: its jittered direction times its speed (>> 12) */
    Vec3s unk28;       /* 0x28: func_80085AFC's */
    s16 unk2E;         /* 0x2E */
    s32 unk30;         /* 0x30 */
    s32 unk34;         /* 0x34 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x7C];
    u16 unkB8;         /* 0xB8: the trail's (func_80086BC4) */
    s16 unkBA;         /* 0xBA */
    s16 unkBC;         /* 0xBC: 100 */
} EObj80083D38;

/* A kind of falling piece (FDAT_202 D_8008FC18[], 24 bytes; func_80087DEC). */
typedef struct PieceKind {
    s16 speed;         /* 0x00 */
    u8 unk2[0x2];
    u16 life;          /* 0x04 */
    u8 snd;            /* 0x06 */
    u8 unk7;
    s16 count;         /* 0x08: pieces at once */
    s16 spread;        /* 0x0A: the jitter mask of each piece's heading */
    u16 turn;          /* 0x0C: added to the heading */
    u8 unkE[0x2];
    s32 spark;         /* 0x10 */
    u32 settle;        /* 0x14 */
} PieceKind;

/* A falling piece (func_80087BC8's object; func_80087DEC sets it up): it falls with vel (vy gains 8
   a tick, at most 500) until it lands on the ground (func_8006D534) or a tracked object
   (func_800705D8), then settles there and bursts by what it hit. */
typedef struct EObj80087BC8 {
    EffHead h;         /* 0x00: h.unk8 is its owner */
    s16 unk18[3];      /* 0x18: func_800835E8's */
    s16 vel[3];        /* 0x1E */
    u8 unk24[0x2];
    SVECTOR hit;       /* 0x26: where it hit; hit.pad (0x2C): 2 on a solid object, else 1 */
    u8 unk2E[0x2];
    s32 spark;         /* 0x30: its spark spec (func_80086854) */
    u32 settle;        /* 0x34: func_800873F8's arguments: bits 0-9, 10-17 and 18-22 */
    u8 unk38[0x80];
    u16 unkB8;         /* 0xB8: 0x11A */
    u16 unkBA;         /* 0xBA: 0x38 */
    s16 unkBC;         /* 0xBC: 100 */
} EObj80087BC8;

/* A projectile fired by kind (func_8008840C, ticked by func_800880BC) and its kind's row (FDAT_202
   D_8008FB58[], 24 bytes). */
typedef struct BoltKind {
    s16 speed;         /* 0x00 */
    s16 spread;        /* 0x02: the jitter mask on each axis of its direction (0: none) */
    u16 unk4;          /* 0x04 */
    u16 unk6;          /* 0x06 */
    s16 unk8;          /* 0x08: func_80085AFC's */
    u8 snd;            /* 0x0A */
    u8 unkB;
    CVECTOR col;       /* 0x0C */
    s32 unk10;         /* 0x10 */
    s32 unk14;         /* 0x14 */
} BoltKind;

typedef struct EObj800880BC {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    SVECTOR vel;       /* 0x1E: its jittered direction times its kind's speed (>> 12); vel.pad: 2 */
    SVECTOR unk26;     /* 0x26: func_80085AFC's */
    u8 unk2E[0x2];
    s32 unk30;         /* 0x30: its kind's unk10 */
    s32 unk34;         /* 0x34: its kind's unk14 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x7C];
    SVECTOR unkB8;     /* 0xB8: the point it was fired at */
    CVECTOR col;       /* 0xC0: its kind's */
    u16 unkC4;         /* 0xC4: its kind's unk6 */
    u16 unkC6;         /* 0xC6: its kind's unk4 */
} EObj800880BC;

/* A kind-1 projectile with a velocity (func_80085E98, ticked by func_80083A10). */
typedef struct EObj80083A10 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    s16 unk1E;         /* 0x1E */
    SVECTOR vel;       /* 0x20: its jittered direction times its speed (>> 12); vel.pad = unk1E */
    Vec3s unk28;       /* 0x28: func_80085AFC's */
    s16 unk2E;         /* 0x2E */
    s32 unk30;         /* 0x30 */
    s32 unk34;         /* 0x34 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x7C];
    SVECTOR unkB8;     /* 0xB8 */
    CVECTOR col;       /* 0xC0 */
    s16 unkC4;         /* 0xC4 */
    s16 unkC6;         /* 0xC6 */
} EObj80083A10;

/* A missile (func_8008915C, ticked by func_80088C80) and its kind's row (FDAT_202 D_8008FEE8[],
   36 bytes). */
typedef struct MissileKind {
    s16 speed;         /* 0x00 */
    u16 size;          /* 0x02: kinds 6 and up: their size on each axis (func_8008582C) */
    u8 unk4[0x2];
    s16 unk6;          /* 0x06: func_800857EC's / func_8008582C's */
    u8 snd;            /* 0x08 */
    u8 unk9;
    u8 n;              /* 0x0A: its burst's shots (func_800869F0) */
    u8 nspread;        /* 0x0B */
    s32 light;         /* 0x0C: its light's (func_80056B54), 0: none */
    u8 lcol[0x3];      /* 0x10: the light's colour */
    u8 jitter;         /* 0x13: its trail's (func_80087A68) */
    u8 unk14[0x3];
    u8 blast;          /* 0x17: nonzero: a hit leaves a blast (func_80087798) */
    u8 flash;          /* 0x18: else a flash this size / 64 (func_8008589C), 0: none */
    u8 angle;          /* 0x19: its trail's */
    u8 rate;           /* 0x1A */
    u8 life;           /* 0x1B */
    s32 unk1C;         /* 0x1C */
    s32 unk20;         /* 0x20 */
} MissileKind;

/* A volley's shot (func_800889B4 fires its kind's count at once; ticked by func_80088664) and its
   kind's row (FDAT_202 D_8008FC48[], 40 bytes). */
typedef struct VolleyKind {
    s16 speed;         /* 0x00 */
    s16 spread;        /* 0x02: the jitter mask on each axis of its direction (0 or less: none) */
    u16 unk4;          /* 0x04 */
    u16 unk6;          /* 0x06 */
    s16 unk8;          /* 0x08: func_80085AFC's */
    u8 snd;            /* 0x0A */
    u8 unkB;
    u32 n : 8;         /* 0x0C: its burst: 1 spark, or this many within spread (func_800869F0) */
    u32 nspread : 8;   /* 0x0D: their spread */
    u32 count : 8;     /* 0x0E: how many shots at once */
    u32 fx : 2;        /* bits 24-25: an effect with each shot (func_80085948) */
    u32 fxRow : 6;     /* bits 26-31: its size, a row of D_8008FEC8 */
    s16 unk10;         /* 0x10: non-zero: the shot's unkB8 counts up a tick */
    s16 unk12;         /* 0x12: added to its unkBA a tick */
    u8 unk14[0x8];
    CVECTOR col;       /* 0x1C: the effect's colour */
    s32 unk20;         /* 0x20 */
    s32 unk24;         /* 0x24 */
} VolleyKind;

typedef struct EObj80088664 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    s16 kind;          /* 0x1E: its row of the kinds */
    SVECTOR vel;       /* 0x20: its jittered direction times its kind's speed (>> 12); vel.pad: its
                          life (range / speed) */
    Vec3s unk28;       /* 0x28: func_80085AFC's */
    s16 unk2E;         /* 0x2E */
    s32 unk30;         /* 0x30: its kind's unk20 */
    s32 unk34;         /* 0x34: its kind's unk24 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x7C];
    u16 unkB8;         /* 0xB8: its kind's unk6 */
    u16 unkBA;         /* 0xBA: its kind's unk4 */
    s16 unkBC;         /* 0xBC: 100 */
} EObj80088664;

typedef struct EObj80088C80 {
    EffHead h;         /* 0x00 */
    Vec3s pos;         /* 0x18 */
    s16 kind;          /* 0x1E: its row of the kinds */
    SVECTOR vel;       /* 0x20: its direction times its kind's speed (>> 12); vel.pad: its life
                          (range / speed) */
    Vec3s unk28;       /* 0x28: func_80085AFC's */
    s16 unk2E;         /* 0x2E */
    s32 unk30;         /* 0x30 */
    s32 unk34;         /* 0x34 */
    s32 unk38;         /* 0x38: func_80085AFC's result */
    u8 unk3C[0x8A];
    u16 blink;         /* 0xC6 */
    u8 unkC8[0x4];
    CVECTOR col;       /* 0xCC: kinds 6 and 7 fade it each tick */
} EObj80088C80;

/* The segment query (func_800705D8's: what lies on a segment), in the scratchpad; func_8006FD6C
   takes it into an area's frame. */
typedef struct SegQuery {
    u8 unk0[0x44];     /* 0x00: the areas the segment crosses (func_8006E0C0's MaskScratch) */
    SVECTOR alo;       /* 0x44: the area's box in its own frame */
    SVECTOR ahi;       /* 0x4C */
    s32 a[3];          /* 0x54: the segment's ends in the area's frame */
    s32 b[3];          /* 0x60: then the end less the start */
    SVECTOR hit;       /* 0x6C: func_80070168's hit point */
    SVECTOR best;      /* 0x74: the nearest hit's */
    struct CollMesh * __ptr32 meshes; /* 0x7C: D_80091228 */
    s32 areaIdx;       /* 0x80: the area being tested (func_8006FB6C's) */
    s32 nper;          /* 0x84: polygons per group */
    s32 dist;          /* 0x88: the nearest hit's distance from the start (summed over the axes) */
    struct Area * __ptr32 area; /* 0x8C: the area being tested */
    struct Area * __ptr32 barea; /* 0x90: the nearest hit's */
    struct CollMesh * __ptr32 mesh; /* 0x94 */
    struct CollMesh * __ptr32 bmesh; /* 0x98: the nearest hit's */
    u8 * __ptr32 polys;         /* 0x9C: the mesh's polygon block */
    struct CollPoly * __ptr32 cur; /* 0xA0 */
    struct CollPoly * __ptr32 end; /* 0xA4 */
    struct CollPoly * __ptr32 gend; /* 0xA8 */
    struct CollPoly * __ptr32 bpoly; /* 0xAC: the nearest hit's, NULL when none */
    u32 groups;        /* 0xB0: the polygon groups the segment meets (func_80070A58), a bit each */
    SVECTOR tmp2;      /* 0xB4: scratch */
    VECTOR tmp;        /* 0xBC */
} SegQuery;

/* An area's lamp (12 bytes; its model lists four: func_80062974). */
typedef struct AreaLamp {
    SVECTOR pos;       /* 0x00: x 4 in the area's frame; pos.pad / 4 is its size */
    u16 kind;          /* 0x08: low byte its kind; bit 15 set: func_80056B54 gets 0xFFFF, else -2 */
    s16 col;           /* 0x0A: its colour in the area's row of D_8008E4A0 */
} AreaLamp;

/* The polygon query lives in the scratchpad while func_80071ADC runs it. */
#ifdef AC_NATIVE
#define CSCRATCH ((CollQuery *)Ac1_Scratchpad)
#else
#define CSCRATCH ((CollQuery *)0x1F800000)
#endif

/* A LINE_F2 with the SDK's short endpoints (psyq_gpu.h's keeps each as one word, for gte_stsxy). */
typedef struct LineF2 {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0, x1, y1;
} LineF2;

#endif /* ENGINE_H */
