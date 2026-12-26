#ifndef MISSION_H
#define MISSION_H

/* Fork header for the mission overlays (FDAT_000-186): the types their shared engine code uses.
   31 of the overlays carry the same ~22 bodies (func_801C5834 .. func_801C91CC in FDAT_000) at
   different addresses; upstream's per-unit headers name the same objects differently in each, so the
   shared C is written with these fork types and ported with tools/twins.py. Field names keep upstream's
   offset spelling (unk8, unk126, ...) so m2c output and upstream's matched code read alike.
   MsnActor is the mission overlays' view of the 0x170-byte actor slot that include/engine.h calls Actor. */

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
#endif

/* render.h's: a matched function whose retail jump table ends in a zero pad word is followed by JTBL_PAD(). */
#ifndef JTBL_PAD
#ifdef AC_NATIVE
#define JTBL_PAD()
#else
#define JTBL_PAD() __asm__(".section .rodata\n\t.word 0\n.section .text")
#endif
#endif

typedef struct MsnVec {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} MsnVec;

/* A waypoint of the mission's node graph (D_80198B08, 0x200 nodes): position, area and two links. */
typedef struct MsnNode {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    s16 unk6;          /* 0x06: area index (-1: none); its area's byte 0xE must be 0xF8 for a goal */
    s16 unk8;          /* 0x08: rotation */
    s16 unkA;
    s16 unkC;
    u16 unkE;          /* 0x0E: bit index in the "visited" bitmap func_801C6D10 is handed */
    void * __ptr32 unk10;       /* 0x10: its model (func_800564AC) */
    u8 unk14[0x8];
    u16 unk1C;         /* 0x1C: bit 15 cleared once a turret on it is destroyed */
    u8 unk1E[0x4];
    s8 unk22;          /* 0x22-0x24: the goal box's low corner from the position, x256 */
    s8 unk23;
    s8 unk24;
    s8 unk25;          /* 0x25-0x27: its high corner */
    s8 unk26;
    s8 unk27;
    u8 unk28;          /* 0x28: linked node (0: none) */
    u8 unk29;          /* 0x29: second link (0: none) */
    u8 unk2A;          /* 0x2A: group; matched against the actor's unkFE */
    u8 unk2B;          /* 0x2B: the state an actor takes on reaching it (MsnActor.unk42) */
    u8 unk2C;          /* 0x2C: how func_801C6ED8 scores it as a goal (1: by health, 3: at random; 0: never) */
    u8 unk2D;          /* 0x2D: 1: an actor keeps it as its goal */
    u8 unk2E;          /* 0x2E: the score's base */
    u8 unk2F;          /* 0x2F: added for the current goal */
    u8 unk30[0x4];
} MsnNode;

/* An area's 64-byte record (D_801D0B68) that func_8006E780 makes the reachable-node bitmap from. */
typedef struct MsnArea {
    u8 unk0[0x6];
    s16 unk6;          /* 0x06: -1 for a free-standing area */
    u8 unk8[0x8];
    s16 unk10;         /* 0x10: its position (unk10-unk14) */
    s16 unk12;
    s16 unk14;
    s16 unk16;         /* 0x16: its facing, in quarter turns */
    s16 unk18;         /* 0x18: its box's low corner (unk18-unk1C) */
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;         /* 0x20: its high corner (unk20-unk24) */
    s16 unk22;
    s16 unk24;
    s16 unk26;         /* 0x26: how many areas it moves together */
    u16 * __ptr32 unk28;        /* 0x28: their indices, its own first */
    struct MsnLift * __ptr32 unk2C; /* 0x2C: a lift's state (a script object's task in other kinds) */
    s32 unk30;         /* 0x30: flags; 0x100: a lift at rest */
    s32 unk34;         /* 0x34: low 12 bits a range (x16) */
    struct MsnSwitch * __ptr32 unk38; /* 0x38: its parameters */
    u8 unk3C;
    u8 unk3D;          /* 0x3D: its kind's row in D_8019F51C (0xFF: none) */
    u8 unk3E[0x2];
} MsnArea;

/* An area's flags word seen as its own table (the areas' unk30, from 0x30 into the area table): retail indexes it by
   area as a separate symbol. */
typedef struct MsnAreaFlags {
    s32 unk0;
    u8 unk4[0x3C];
} MsnAreaFlags;

/* A lift's state (an area's unk2C; upstream's Obj801C4EB8 in FDAT_002): it moves in unk11 steps, at unk1A per frame, or
   unk1C on the frames its timer unk1E (less unk20 each frame, plus unk12 when it runs out) allows. */
typedef struct MsnLift {
    void (* __ptr32 unk0)();    /* 0x00: its step (func_801C6324) */
    void (* __ptr32 unk4)();    /* 0x04: its handler (func_801C5EF8) */
    u8 unk8[0x2];      /* 0x08: handed to func_8001380C */
    s16 unkA;          /* 0x0A: its speed */
    u8 unkC[0x4];
    u8 unk10;          /* 0x10: state: 1, 4 moving out, 2 moving back, 3 waiting, 0 at rest */
    u8 unk11;          /* 0x11: steps taken */
    u8 unk12;          /* 0x12: steps out; the timer's reload */
    u8 unk13;          /* 0x13: the step that asks the player (func_801C6014) */
    u8 unk14[0x2];
    s16 unk16;         /* 0x16: the area's larger flat extent */
    s16 unk18;         /* 0x18: its height */
    u16 unk1A;         /* 0x1A: the timer block func_800131D0 fills */
    s16 unk1C;
    u16 unk1E;
    u16 unk20;
    MsnVec unk22;      /* 0x22: the area's position */
    u8 unk2A[0x2];
} MsnLift;

/* An area's parameters (unk38). */
typedef struct MsnSwitch {
    u16 unk0;          /* 0x00: a step's length */
    u16 unk2;          /* 0x02: the way out */
    u16 unk4;          /* 0x04: where it asks the player */
    u8 unk6;           /* 0x06: a hit's message (func_800529F0) instead of moving */
    u8 unk7;           /* 0x07: the message its step hands func_801C6064 */
    u8 unk8;           /* 0x08: the sound while it moves */
    u8 unk9;           /* 0x09: the sound when it stops */
    u8 unkA;           /* 0x0A: nonzero: the lift does not wait for the player */
} MsnSwitch;

/* A message's sender as a hit hands it (a lift's handler reads its kind at unkC). */
typedef struct MsnMsgSrc {
    u8 unk0[0xC];
    s32 unkC;
} MsnMsgSrc;

/* Six bytes a definition hands func_801C62A8 (copied, the middle word scaled by 4). */
typedef struct MsnBurst {
    u16 unk0;
    u16 unk2;
    s16 unk4;
} MsnBurst;

/* The shot that hit an actor, as its hit callback (MsnActor.unk5C) is handed it. */
typedef struct MsnShot {
    u8 unk0[0x4];
    u8 unk4;           /* 0x04: the shot's kind (0: no knock-back); func_80075750 maps it */
    u8 unk5[0x3];
} MsnShot;

/* An attack record func_801C7B1C is handed (and func_801C857C fires). */
typedef struct MsnAttack {
    u16 unk0;
    u16 unk2;          /* 0x02: bits 12-15 the weapon table (0: the gun rows), 8-11 its row, 0-3 the gun row;
                          0x40: alternate the muzzles (unk5/unk6, unk7/unk8); 0x20: flag 0x8000 */
    u8 unk4;
    u8 unk5;           /* 0x05: muzzle (marker, point) */
    u8 unk6;
    u8 unk7;           /* 0x07: the second muzzle */
    u8 unk8;
    u8 unk9[0x2];
    s8 unkB;           /* 0x0B: the motion's unk18 while attacking */
    u8 unkC;           /* 0x0C: the motion's unk1 after the burst */
    u8 unkD;           /* 0x0D: its weight in the attack pick (func_801C75BC) */
    u8 unkE;           /* 0x0E: how long it is kept, in seconds */
    u8 unkF;           /* 0x0F: the chance (of 255) to start a burst */
    u8 unk10;          /* 0x10: the burst's shots */
    u8 unk11;
    s16 unk12;
    u16 unk14;
    s16 unk16;
    u16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    u8 unk20;          /* 0x20: the pause after a burst */
    u8 unk21;
    u8 unk22;          /* 0x22: func_80077B78's arguments */
    u8 unk23;
    u16 unk24;
    u8 unk26;
    u8 unk27;
} MsnAttack;

/* Two halfwords copied as one (2-aligned, so by lwl/lwr). */
typedef struct MsnPair {
    s16 unk0;
    s16 unk2;
} MsnPair;

/* A gun's row (D_8008E530, 0x1C bytes). */
typedef struct MsnGun {
    s32 unk0;
    s32 unk4;
    s16 unk8;          /* 0x08: the shot's speed */
    u8 unkA[0x2];
    u16 unkC;
    u16 unkE;
    u16 unk10;
    u16 unk12;
    u8 unk14[0x4];
    MsnPair unk18;
} MsnGun;

/* The other weapon tables' rows as func_801C857C reads them: the speed first (engine.h's VolleyKind,
   D_8008FC48, 40 bytes; MissileKind, D_8008FEE8, 36; BoltKind, D_8008FB58, 24). */
typedef struct MsnVolley {
    s16 unk0;
    u8 unk2[0x26];
} MsnVolley;

typedef struct MsnMissile {
    s16 unk0;
    u8 unk2[0x22];
} MsnMissile;

typedef struct MsnBolt {
    s16 unk0;
    u8 unk2[0x16];
} MsnBolt;

/* A gun's spread (D_8008E610, 8 bytes a row, rows 0-9). */
typedef struct MsnSpread {
    u8 unk0;
    u8 unk1;
    u8 unk2[0x2];
    u16 unk4;          /* 0x04: the random spread on each axis (centred) */
    u16 unk6;
} MsnSpread;

/* A point func_800564AC hands back (0x20 bytes). */
typedef struct MsnPoint {
    s32 unk0;
    MsnVec unk4;
    s32 unkC;          /* 0x0C: -1: none */
    u8 unk10[0x4];     /* 0x10-0x1D: a face's texture coordinates (u, v at each corner); unk1A 0: a quad */
    u8 unk14[0x4];
    u8 unk18[0x2];
    u16 unk1A;
    u8 unk1C[0x4];
} MsnPoint;

/* The block at 0x801987D8 (upstream's D_801987D8 and D_801987EC): flags, then at 0x14 a saved player position. */
typedef struct MsnSaved {
    u16 unk0;
    u8 unk2[0x12];
    MsnVec unk14;
} MsnSaved;

/* A drifting effect's head (FDAT_024's func_801C6C5C): position, velocity and acceleration, and a frame count. */
typedef struct MsnMote {
    MsnVec unk0;       /* 0x00: position */
    u8 unk8[0x10];
    MsnVec unk18;      /* 0x18: velocity */
    MsnVec unk20;      /* 0x20: acceleration */
    u8 unk28[0x94];
    u16 unkBC;         /* 0xBC: frames */
} MsnMote;

/* The object kinds' callbacks (D_8019F51C): unk20 starts an actor of the kind, unk60 an area's task step. */
typedef struct MsnKindProcs {
    u8 unk0[0x20];
    void (* __ptr32 unk20[0x10])();
    void (* __ptr32 unk60[0x10])();
} MsnKindProcs;

/* A tracked object (engine.h's Target): func_8006D4BC's and func_80075030's result. */
typedef struct MsnTarget {
    void * __ptr32 unk0;
    struct MsnArea * __ptr32 unk4; /* 0x04: the area it stands on */
    u8 unk8[0x4];
    MsnVec unkC;       /* 0x0C: unkC.unk2 its height */
    MsnVec unk14;
} MsnTarget;

/* A step of FDAT_004's carrier path (D_801C70E8, 16 bytes): unk8 frames easing climb, speed and the engine sound
   from the previous step's values; on entering it a music cue (unkB, 0xFF: none) and a sound (unkE); its motion (unkF)
   and what it does with the player (unkA). */
typedef struct MsnRideStep {
    s16 unk0;
    s16 unk2;          /* 0x02: climb per frame */
    s16 unk4;          /* 0x04: speed */
    s16 unk6;
    u16 unk8;          /* 0x08: frames */
    u8 unkA;           /* 0x0A: 0 carry the player, 1 lift it, 2 drop it, 9 leave once out of range */
    u8 unkB;
    u8 unkC;           /* 0x0C: the engine sound's volume and pan */
    u8 unkD;
    u8 unkE;
    u8 unkF;
} MsnRideStep;

/* A falling piece of debris (func_80087070; engine.h's EObj80085510). */
typedef struct MsnPiece {
    u8 unk0[0x12];
    s16 unk12;         /* 0x12: its life */
} MsnPiece;

/* An effect func_80086F20 starts. */
typedef struct MsnEffect {
    u8 unk0[0x12];
    s16 unk12;         /* 0x12: its life */
    void (* __ptr32 unk14)();   /* 0x14: its step */
    u8 unk18[0xE];
    s16 unk26;
    u8 unk28[0x96];
    u16 unkBE;
    s16 unkC0;
} MsnEffect;

/* A hit func_800835E8 deals (its third argument): kind, damage. */
typedef struct MsnHitArg {
    u8 unk0;
    u8 unk1;
    u16 unk2;          /* 0x02: the damage */
    u8 unk4;
    u8 unk5[0x3];
} MsnHitArg;

/* A hazard zone (a map object, FDAT_024's func_801C6498): its box (the corners x256 from the position) hurts the
   player every unk28 frames, with sparks (unk29 0) or debris off the player's model (1). */
typedef struct MsnHazard {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    u8 unk6[0xE];
    struct MsnHazardTask * __ptr32 unk14; /* 0x14: its task */
    u8 unk18[0xA];
    s8 unk22;          /* 0x22-0x27: the box's corners, x256 */
    s8 unk23;
    s8 unk24;
    s8 unk25;
    s8 unk26;
    s8 unk27;
    u8 unk28;          /* 0x28: frames between hits */
    u8 unk29;
    u16 unk2A;         /* 0x2A: the damage */
} MsnHazard;

typedef struct MsnHazardTask {
    u8 unk0[0x8];
    s32 unk8;          /* 0x08: frames to the next hit */
} MsnHazardTask;

/* The shot func_80077B78 fires (0x20 bytes, built on the stack). */
typedef struct MsnFire {
    u16 unk0;          /* 0x00: the muzzle's marker, the attack's flags 0x8000, 0xFF00 */
    u16 unk2;          /* 0x02: the muzzle's point */
    s16 unk4;          /* 0x04: the speed */
    s16 unk6;
    u16 unk8;
    u16 unkA;
    u16 unkC;
    u16 unkE;
    s16 unk10;
    MsnPair unk12;
    u8 unk16[0x2];
    s32 unk18;
    s32 unk1C;
} MsnFire;

/* func_80073C2C's result (0x30 bytes). */
/* A cannon's row (engine.h's CannonRow; the executable's D_8008E658, by MsnAttack.unk2 & 0xF). */
typedef struct MsnCannon {
    u16 unk0;          /* 0x00: shot speed */
    u16 unk2;          /* 0x02: recoil */
    u8 unk4;
    u8 unk5;           /* 0x05: the pause after a shot */
} MsnCannon;

/* A model part (render.h's AnimPart), 0x7C bytes. */
typedef struct MsnPart {
    u8 unk0[0x8];
    s16 unk8;          /* 0x08: a spin (FDAT_004's turret turns part 5 by 0x40 a frame) */
    u8 unkA[0x1C];
    u16 unk26;         /* 0x26: bit 0: spinning; bit 2: rotation still easing */
    u8 unk28[0x54];
} MsnPart;

/* A model instance (render.h's ModelInst). */
typedef struct MsnInst {
    u8 unk0[0xE];
    s16 unkE;          /* 0x0E: the aimed chain, -1 = none */
    u8 unk10[0x10];
    MsnPart * __ptr32 unk20;    /* 0x20: its parts */
} MsnInst;

/* A model chain entry (render.h's AnimChain), 20 bytes. */
typedef struct MsnChain {
    u16 unk0;          /* header: entries that follow; entry: the part index */
    s16 unk2[9];
} MsnChain;

/* A model (render.h's ModelInfo): its chains' offsets sit at unk14 from its start. */
typedef struct MsnModel {
    u8 unk0[0x14];
    s32 unk14;
} MsnModel;

typedef struct MsnHit {
    u8 unk0[0x10];
    MsnVec unk10;      /* 0x10: the hit point; unk10.unk6 bit 1 = hit */
    MsnVec unk18;
    u8 unk20[0x10];
} MsnHit;

/* A range band of an actor's definition (MsnDef.unkD8), 0x58 bytes: it is picked while the link is nearer than unk0
   (unk4 for the band it is in) and kept at least unkC frames; the half (unkE) by unk8 picks the moves. */
typedef struct MsnBandHalf {
    u8 unk0[0xC];      /* 0x00: each move's weight */
    u16 unkC[0xC];     /* 0x0C: how long each move is kept */
} MsnBandHalf;

typedef struct MsnBand {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    u16 unkC;
    MsnBandHalf unkE[2];
    u8 unk56[0x2];
} MsnBand;

/* An actor's definition record (upstream's Elem801C52C0 / Sub801C5634), 0x544 bytes, from the unit's table. */
typedef struct MsnDef {
    u8 unk0;           /* 0x00: 0: mode 0x22 turns to 0x23 */
    u8 unk1[0x5];
    u8 unk6;
    u8 unk7[0x2];
    u8 unk9;
    u8 unkA[0x3];
    u8 unkD[0x9];      /* 0x0D: func_80076A84's (the state callback's mode 0x40) */
    u16 unk16;         /* 0x16: hover fall rate (x4) */
    u16 unk18;         /* 0x18: hover's lowest rate */
    u16 unk1A;         /* 0x1A: hover thrust */
    u16 unk1C;         /* 0x1C: hover speed limit */
    u16 unk1E;         /* 0x1E: thrust (func_801C59EC) */
    u16 unk20;         /* 0x20: speed limit */
    u16 unk22;         /* 0x22: the motion's unkE when a landing starts (func_801C96F4) */
    u16 unk24;         /* 0x24: recoil scale (x/256, func_801C7DA8) */
    u8 unk26[0x6];
    u8 unk2C;
    u8 unk2D;
    u8 unk2E;
    u8 unk2F;          /* 0x2F: count of the shot pairs at unk30 */
    u8 unk30[0x8];     /* 0x30: (kind, variant) pairs for func_80078250 */
    u16 unk38;         /* 0x38: the hit-mark bits MsnActor.unk15C keeps */
    u8 unk3A;
    u8 unk3B;
    MsnBurst unk3C;    /* 0x3C: handed to func_801C62A8 */
    u16 unk42;         /* 0x42: bit 15: func_801C62A8 strikes at the low 12 bits' range, else casts at the link */
    u16 unk44;         /* 0x44: the pause after a sighting (MsnActor.unk12E) */
    u8 unk46;
    u8 unk47;
    u8 unk48;
    u8 unk49;
    u8 unk4A;
    u8 unk4B;          /* 0x4B: the hit sound's pick (func_801C91CC) */
    u16 unk4C;         /* 0x4C: nonzero: it attacks; the count of attacks func_801C75BC picks among */
    MsnAttack unk4E[3]; /* 0x4E: its attacks, picked by MsnActor.unk131 / unk132 */
    u8 unkC6[0x2];
    u16 unkC8;         /* 0xC8: count of its range bands */
    u16 unkCA;         /* 0xCA: count of a band's moves */
    u16 unkCC;         /* 0xCC: count of the actions at unk397 */
    u8 unkCE;          /* 0xCE: the steer kind a message 8 hands func_80075B08 */
    u8 unkCF[0x9];     /* 0xCF: each band's weight */
    MsnBand unkD8[7];  /* 0xD8: its range bands (MsnActor.unk42) */
    u8 unk340[0x57];
    u8 unk397[0x21];   /* 0x397: the action of each pick (0: none), for func_801C737C */
    u8 unk3B8[12][0x21]; /* 0x3B8: each move's action weights */
} MsnDef;

/* The motion channel at MsnActor.unk64 (upstream's Sub801C5798), 0x68 bytes. */
typedef struct MsnMotion {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u16 unk8;
    u16 unkA;           /* 0x0A: the motion's phase; func_801C6598 keys the actor's flags off it */
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;          /* 0x12 (actor 0x76): aim set by func_801C7B1C */
    s16 unk14;
    s16 unk16;
    s16 unk18;          /* 0x18 (actor 0x7C): the attack's unkB while it fires (func_801C857C) */
    u8 unk1A[0x4E];
} MsnMotion;

/* A scheduled task (upstream's Sub801C5550), from func_80072120. */
typedef struct MsnTask {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    u8 unk8[0x8];
    u16 unk10;
    u8 unk12[0x2];
} MsnTask;

/* A timed trigger's parameters (an object's unk38 for FDAT_002's func_801C6504): when the countdown unk0 runs out
   it plays its sound, burst, effect and spark, then reports to the area and runs func_8008A0B0 with unk6-unkB. */
typedef struct MsnTrig {
    u16 unk0;          /* 0x00: frames left; 0xFFFF: done */
    u8 unk2;           /* 0x02: func_800873F8's kind */
    u8 unk3;           /* 0x03: the burst's size (func_800869F0) */
    u8 unk4;           /* 0x04: sound (func_8004CE44) and its volume */
    u8 unk5;
    u8 unk6;
    u8 unk7;
    u16 unk8;
    u8 unkA;
    u8 unkB;
    u8 unkC;           /* 0x0C: effect kind (func_80087798); 0x63: the object stays */
    u8 unkD;
    u16 unkE;
} MsnTrig;

/* An effect's argument block (func_80087798's third). */
typedef struct MsnFxArg {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5[0x3];
} MsnFxArg;

/* A burst's shape word (func_800869F0's fifth argument): bits 17-26 its size. */
typedef struct MsnFx {
    u32 unk0 : 17;
    u32 unk11 : 10;
    u32 unk1B : 5;
} MsnFx;

/* How an actor bursts as it is destroyed (engine.h's BurstSpec; the unit's D_801CBB7C rows, 0x24 bytes). */
typedef struct MsnDeath {
    MsnFx unk0;        /* 0x00: the sparks' spec (func_800869F0); bits 17-26 the debris size (func_80086DDC) */
    s32 unk4;          /* 0x04: the countdown's small sparks (func_80086854) */
    s16 unk8;          /* 0x08-0x0C: the growth effect (func_80086AD8); unkC 0: none */
    s16 unkA;
    s16 unkC;
    s16 unkE;          /* 0x0E: how many sparks, and pieces of debris */
    s16 unk10;         /* 0x10: the burst's sound (func_8004CC30), its argument and pan */
    u8 unk12;
    s8 unk13;
    s16 unk14[3];      /* 0x14: the debris (func_801C64E8 in FDAT_014) */
    s16 unk1A;         /* 0x1A: the countdown's sound, every fourth frame */
    u8 unk1C;
    s8 unk1D;
    s16 unk1E[3];      /* 0x1E: func_800873F8's arguments */
} MsnDeath;

/* A box: its low and high corners (a node's goal box, func_801C6A64). */
typedef struct MsnBox {
    MsnVec unk0;
    MsnVec unk8;
} MsnBox;

/* A fog or light zone (a map object, read as a node): its box from the position and the corners x256, and what
   func_8004D610 makes of it. */
typedef struct MsnZone {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
    u8 unk8[0x1A];
    s8 unk22;          /* 0x22-0x27: the box's corners, x256 */
    s8 unk23;
    s8 unk24;
    s8 unk25;
    s8 unk26;
    s8 unk27;
    u16 unk28;
    u8 unk2A;
    u8 unk2B;
    u8 unk2C;
    s8 unk2D;
    u8 unk2E;
    u8 unk2F;
} MsnZone;

/* A bot's muzzle (func_800745D0's marker and point). */
typedef struct MsnMuzzle {
    u8 unk0;
    u8 unk1;
    u16 unk2;
} MsnMuzzle;

/* A mine or a drone (a map object, FDAT_008's func_801C6D74): its task and its node-following state. */
typedef struct MsnMine {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    s16 unk6;          /* 0x06: its node kind (-1: gone) */
    s16 unk8;          /* 0x08: rotation */
    s16 unkA;
    s16 unkC;
    s16 unkE;          /* 0x0E: area index (-1: none) / bit in the visibility bitmap D_801AC860 */
    u8 unk10[0x4];
    struct MsnMineTask * __ptr32 unk14; /* 0x14: its task */
    u8 unk18[0x4];
    u16 unk1C;         /* 0x1C: flags; 0x4000 triggered, 0x8000 gone */
    u8 unk1E[0x2];
    u16 unk20;         /* 0x20: its height */
    u8 unk22;          /* 0x22: the node it turns into once triggered (0: none) */
    u8 unk23;          /* 0x23: kind: 1 spinner, 2 drone, 3 mine */
    u8 unk24;          /* 0x24: its effect kind (func_80087798) */
    u8 unk25;
    u16 unk26;
    u16 unk28;         /* 0x28: a drone's first node; a mine's radius */
    u16 unk2A;         /* 0x2A: a drone's speed */
    s16 unk2C;         /* 0x2C: its turn rate */
    u8 unk2E[0x6];
} MsnMine;

typedef struct MsnMineTask {
    void (* __ptr32 unk0)();    /* 0x00: its step */
    void (* __ptr32 unk4)();    /* 0x04: its hit callback (func_801C6BBC) */
    u8 unk8;           /* 0x08: frames */
    u8 unk9;           /* 0x09: triggered */
    u8 unkA[0x2];
    MsnNode * __ptr32 unkC;     /* 0x0C: a drone's node; a mine's radius squared / 16 */
} MsnMineTask;

/* An effect (func_80086854's result): its kind and three sizes. */
typedef struct MsnSmoke {
    u8 unk0[0x10];
    u8 unk10;
    u8 unk11[0xA9];
    s16 unkBA;
    s16 unkBC;
    s16 unkBE;
} MsnSmoke;

/* An effect's argument block with a position (func_80087798's third). */
typedef struct MsnFxPos {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u8 unk4;
    u8 unk5[0x3];
    MsnVec unk8;
} MsnFxPos;

/* A switch panel (a map object, FDAT_012's func_801C715C): two events, the second for kind 2 as it blows up. */
typedef struct MsnPanel {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    s16 unk6;          /* 0x06: its node kind (-1: gone) */
    u8 unk8[0x6];
    u16 unkE;          /* 0x0E: its bit in the visibility bitmap */
    u8 unk10[0x4];
    void * __ptr32 unk14;       /* 0x14: its task */
    u8 unk18[0x4];
    u16 unk1C;         /* 0x1C: flags */
    u8 unk1E[0x2];
    u16 unk20;         /* 0x20: its height */
    u8 unk22;          /* 0x22-0x27: the event func_8008A0B0 runs when it is used */
    u8 unk23;
    u16 unk24;
    u8 unk26;
    u8 unk27;
    u8 unk28;          /* 0x28: kind (2: a target with a second event) */
    u8 unk29;
    u8 unk2A;          /* 0x2A-0x2F: the second event */
    u8 unk2B;
    u16 unk2C;
    u8 unk2E;
    u8 unk2F;
} MsnPanel;

/* An area zone's settings (an area's unk38 for FDAT_002's func_801C68AC), func_8004D610's arguments. */
typedef struct MsnZoneArg {
    u16 unk0;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    s8 unk5;
    u8 unk6;
} MsnZoneArg;

/* An emitter (a map object, FDAT_010's func_801C5FD4): every unk28 frames it fires its kind unk22 along its
   rotation at speed unk24. */
typedef struct MsnEmitter {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    s16 unk6;
    s16 unk8;          /* 0x08: rotation */
    s16 unkA;
    s16 unkC;
    u16 unkE;          /* 0x0E: its bit in the visibility bitmap */
    u8 unk10[0x4];
    struct MsnEmitTask * __ptr32 unk14; /* 0x14: its task */
    u8 unk18[0xA];
    u8 unk22;          /* 0x22: kind 0-6 */
    u8 unk23;
    u16 unk24;         /* 0x24: speed (x/4096) */
    u16 unk26;         /* 0x26: count (kind 6) */
    u8 unk28;          /* 0x28: the interval, in frames */
    u8 unk29;
    u16 unk2A;
    u8 unk2C[0x8];
} MsnEmitter;

typedef struct MsnEmitTask {
    u8 unk0[0x8];
    s32 unk8;          /* 0x08: frames to the next shot (-1: stopped) */
} MsnEmitTask;

/* The mission state FDAT_160-186 hand their node steps (func_801C8CBC): the player-in-box bits, the two published goal
   boxes and the player. */
typedef struct MsnGame {
    u8 unk0[0x10];
    u16 unk10;         /* 0x10: bit n: the player stood in node n's goal box */
    u8 unk12[0x214];
    MsnBox unk226;     /* 0x226: node 1's goal box */
    MsnBox unk236;     /* 0x236: node 2's */
    u8 unk246[0x14E];
    struct MsnActor * __ptr32 unk394; /* 0x394: the player */
    u8 unk398[0x4];
} MsnGame;

/* A sliding door's state (an area's unk2C in FDAT_040's func_801C5CE0) and its parameters (unk38). */
typedef struct MsnDoor {
    u8 unk0[0xA];
    s16 unkA;          /* 0x0A: the step handed on (speed / 32, signed) */
    u8 unkC[0x4];
    u8 unk10;          /* 0x10: which way it moves */
    u8 unk11;
    s16 unk12;         /* 0x12: its speed */
    s16 unk14;         /* 0x14: its acceleration */
    u16 unk16;         /* 0x16: its top speed */
    u16 unk18;         /* 0x18: the distance it starts to slow at */
    u16 unk1A;         /* 0x1A: frames blocked */
} MsnDoor;

typedef struct MsnDoorArg {
    u8 unk0;           /* 0x00: its sound */
    u8 unk1;
    s16 unk2;          /* 0x02: its low stop */
    s16 unk4;          /* 0x04: its high stop */
    u8 unk6[0x2];
    u8 unk8;           /* 0x08: the sound while it moves */
    u8 unk9;           /* 0x09: the sound when it stops */
} MsnDoorArg;

/* A spinner's parameters (an object's unk38 for FDAT_096's func_801C623C): spin rates, and a timed blast
   (func_801C605C) when unkC is set. */
typedef struct MsnSpinArg {
    s16 unk0;          /* 0x00-0x04: spin rates (made positive at start; the task keeps the signs) */
    s16 unk2;
    s16 unk4;
    s16 unk6;          /* 0x06-0x0A: their accelerations (reversed at the bounds) */
    s16 unk8;
    s16 unkA;
    u16 unkC;          /* 0x0C: frames to the blast; 0xFFFF: done */
    u8 unkE;           /* 0x0E: func_800873F8's kind */
    u8 unkF;           /* 0x0F: the burst's size */
    u8 unk10;          /* 0x10: sound and its volume */
    u8 unk11;
    u8 unk12;          /* 0x12: effect kind */
    u8 unk13;
    u16 unk14;
} MsnSpinArg;

typedef struct MsnSpinTask {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
    MsnVec unk8;       /* 0x08: the spin handed on (the default aim when func_80072A00 refuses) */
    s16 unk10;         /* 0x10: the spin rates */
    s16 unk12;
    s16 unk14;
    s16 unk16;
    s16 unk18;         /* 0x18: the object's position and rotation at start */
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
} MsnSpinTask;

/* A script object's head (upstream's Obj801C52C0 where it is an area or a goal watch): its task and parameters. */
typedef struct MsnObj {
    s16 unk0;          /* 0x00: position */
    s16 unk2;
    s16 unk4;
    s16 unk6;
    s16 unk8;          /* 0x08: rotation */
    s16 unkA;
    s16 unkC;
    u16 unkE;
    MsnVec unk10;      /* 0x10: its position */
    MsnVec unk18;      /* 0x18: its box's corners */
    MsnVec unk20;
    u8 unk28[0x4];
    MsnTask * __ptr32 unk2C;    /* 0x2C: its task (func_80072120) */
    u8 unk30[0x8];
    void * __ptr32 unk38;       /* 0x38: its parameters */
} MsnObj;

/* An actor's ActorDef (MsnActor.unk4), as far as the mission code reads it. */
typedef struct MsnActorDef {
    u8 unk0[8];
    s16 unk8;          /* 0x08: turn rate (func_800132CC) */
} MsnActorDef;

typedef struct MsnActor {
    void * __ptr32 unk0;            /* 0x00: spawn record (NULL = free slot) */
    void * __ptr32 unk4;            /* 0x04: its ActorDef */
    MsnVec unk8;           /* 0x08: position */
    MsnVec unk10;          /* 0x10: angles; unk10.unk2 is the heading func_80075FC0 turns */
    MsnVec unk18;
    MsnVec unk20;          /* 0x20: last frame's position */
    u16 unk28;
    u16 unk2A;
    u16 unk2C;             /* 0x2C: also a MsnTask * in upstream's script objects */
    s16 unk2E;
    s16 unk30;
    u16 unk32;
    u8 unk34[0x2];
    u16 unk36;
    u16 unk38;
    u8 unk3A;
    u8 unk3B;
    u8 unk3C;
    u8 unk3D;              /* 0x3D: the motion mode (0xB0, 0xC0, ...) */
    u8 unk3E;
    u8 unk3F;
    u8 unk40;
    u8 unk41;              /* 0x41: the state passed to the callbacks */
    u8 unk42;
    u8 unk43;
    s16 unk44;
    u8 unk46[0x2];
    struct MsnActor * __ptr32 unk48; /* 0x48: linked actor */
    void (* __ptr32 unk4C)();
    void (* __ptr32 unk50)();       /* 0x50: state callback (actor, unk41) */
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    struct MsnInst * __ptr32 unk60; /* 0x60: its model instance */
    MsnMotion unk64;       /* 0x64 */
    u16 unkCC;             /* 0xCC: spin rates decayed by func_801C6A28 */
    u16 unkCE;
    u16 unkD0;
    s16 unkD2;
    u8 unkD4[0x8];
    u8 unkDC;
    u8 unkDD[0x3];
    struct MsnActor * __ptr32 unkE0;
    MsnVec unkE4;
    u8 unkEC;              /* 0xEC: the goal kind */
    u8 unkED[0x3];
    void * __ptr32 unkF0;
    MsnVec unkF4;
    u16 unkFC;
    u8 unkFE;              /* 0xFE: node group */
    u8 unkFF;
    u8 unk100;
    u8 unk101[0x7];
    MsnDef * __ptr32 unk108;        /* 0x108: its definition record */
    MsnVec unk10C;         /* 0x10C: last hit point (func_801C7B1C); with unk114, func_800745D0's result */
    MsnVec unk114;
    u8 unk11C[0x6];
    s16 unk122;            /* 0x122: eased speed (func_80013390) */
    s16 unk124;
    s16 unk126;            /* 0x126: the node steered to (-1: none) */
    s16 unk128;
    s16 unk12A;
    s16 unk12C;
    u16 unk12E;            /* 0x12E: the pause after a sighting, counted down */
    u8 unk130;
    u8 unk131;
    u8 unk132;
    u8 unk133;
    u8 unk134;
    u8 unk135;
    u8 unk136;
    u8 unk137[0x11];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 unk14D;
    u8 unk14E[0x3];        /* 0x14E: set 0xB4, 0xA0, 0x8C as a burst fires */
    u8 unk151[0xB];
    s32 unk15C;
    u16 unk160;
    u16 unk162;
    u16 unk164;
    u8 unk166[0xA];
} MsnActor;

/* A bot's spawn record (MsnBot.unk0): its two shots' sounds and a sniper flag. */
typedef struct MsnBotDef {
    u8 unk0[0x1C];
    u16 unk1C;         /* 0x1C: the burst's func_80077B78 arguments */
    u16 unk1E;         /* 0x1E: the snipe's */
    u8 unk20;
    u8 unk21;
    u8 unk22[0x2];
    u8 unk24;          /* 0x24: nonzero: it snipes more often */
} MsnBotDef;

/* FDAT_002's actors (the second AI, in 11 overlays): MsnActor's layout with a byte at 0x108 where the mission
   engine keeps its definition. */
typedef struct MsnBot {
    struct MsnBotDef * __ptr32 unk0; /* 0x00: spawn record (NULL = free slot) */
    void * __ptr32 unk4;            /* 0x04: its ActorDef */
    MsnVec unk8;           /* 0x08: position */
    MsnVec unk10;          /* 0x10: angles; unk10.unk2 is the heading func_80075FC0 turns */
    MsnVec unk18;
    MsnVec unk20;          /* 0x20: last frame's position */
    u16 unk28;
    u16 unk2A;
    u16 unk2C;             /* 0x2C: also a MsnTask * in upstream's script objects */
    s16 unk2E;
    s16 unk30;
    u16 unk32;
    u8 unk34[0x2];
    u16 unk36;
    u16 unk38;
    u8 unk3A;
    u8 unk3B;
    u8 unk3C;
    u8 unk3D;              /* 0x3D: the motion mode (0xB0, 0xC0, ...) */
    u8 unk3E;
    u8 unk3F;
    u8 unk40;
    u8 unk41;              /* 0x41: the state passed to the callbacks */
    u8 unk42;
    u8 unk43;
    s16 unk44;
    u8 unk46[0x2];
    struct MsnActor * __ptr32 unk48; /* 0x48: linked actor */
    void (* __ptr32 unk4C)();
    void (* __ptr32 unk50)();       /* 0x50: state callback (actor, unk41) */
    void (* __ptr32 unk54)();
    void (* __ptr32 unk58)();
    void (* __ptr32 unk5C)();
    struct MsnInst * __ptr32 unk60; /* 0x60: its model instance */
    MsnMotion unk64;       /* 0x64 */
    u16 unkCC;             /* 0xCC: spin rates decayed by func_801C6A28 */
    s16 unkCE;             /* 0xCE: a strafe's sideways speed */
    u16 unkD0;
    s16 unkD2;
    u8 unkD4[0x8];
    u8 unkDC;
    u8 unkDD[0x3];
    struct MsnActor * __ptr32 unkE0;
    MsnVec unkE4;
    u8 unkEC;              /* 0xEC: the goal kind */
    u8 unkED[0x3];
    void * __ptr32 unkF0;
    MsnVec unkF4;
    u8 unkFC;              /* 0xFC: its shot's row (D_801C6CF0) */
    u8 unkFD;
    u8 unkFE;
    u8 unkFF;
    u8 unk100;
    u8 unk101[0x7];
    u8 unk108;             /* 0x108: a burst's shots left */
    u8 unk109;
    u8 unk10A;             /* 0x10A, 0x10B: FDAT_022's hit callback takes hits only while they are equal */
    u8 unk10B;
    MsnVec unk10C;         /* 0x10C: last hit point (func_801C7B1C); with unk114, func_800745D0's result */
    MsnVec unk114;
    u8 unk11C[0x6];
    s16 unk122;            /* 0x122: eased speed (func_80013390) */
    s16 unk124;
    s16 unk126;            /* 0x126: the node steered to (-1: none) */
    s16 unk128;
    s16 unk12A;
    s16 unk12C;
    u16 unk12E;            /* 0x12E: the pause after a sighting, counted down */
    u8 unk130;
    u8 unk131;
    u8 unk132;
    u8 unk133;
    u8 unk134;
    u8 unk135;
    u8 unk136;
    u8 unk137[0x11];
    u16 unk148;
    u8 unk14A;
    u8 unk14B;
    u8 unk14C;
    u8 unk14D;
    u8 unk14E[0x3];        /* 0x14E: set 0xB4, 0xA0, 0x8C as a burst fires */
    u8 unk151[0xB];
    s32 unk15C;
    u16 unk160;
    u16 unk162;
    u16 unk164;
    u8 unk166[0xA];
} MsnBot;

/* A step of an overlay's scripted path (FDAT_022's D_801C7538), 14 bytes: climb (unk2) and speed (unk4) eased from the
   previous step's over unk8 frames; unkA 9 marks a step where the actor can be hit. */
typedef struct MsnPathStep {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
    u16 unk8;          /* 0x08: frames */
    u8 unkA;           /* 0x0A: 1 sends off the next actor of its group, 9 leaves once out of range */
    u8 unkB;           /* 0x0B: the engine sound's volume and pan */
    u8 unkC;
    u8 unkD;           /* 0x0D: its motion */
} MsnPathStep;

/* A kind's row in the executable's table of 0x20 (engine.h's Elem8007334C, D_80198808). */
typedef struct MsnKind {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    s16 unk6;          /* 0x06: 0xF8 marks the kind whose nodes func_801C6D10 may pick */
    u16 unk8[8];
} MsnKind;

extern MsnNode gMsnNodes[];
extern MsnActor gMsnActors[];  /* 0x801A26B8 (upstream's D_801A26B8), 16 slots, via c_syms */

/* The mission loader's 44-byte records (engine.h's Elem80073B74) and, right after them, the actors: one block at
   0x8019FAB8 (upstream's D_8019FAB8), read through one base where code reaches both. */
typedef struct MsnRec {
    u8 unk0;           /* 0x00: kind (1: an actor, 3: always met) */
    u8 unk1;           /* 0x01: the actor's slot */
    u16 unk2;
    s16 unk4[20];      /* 0x04: unk4[3] -1: unused */
} MsnRec;

typedef struct MsnScript {
    MsnRec unk0[0x100];
    MsnActor unk2C00[16]; /* 0x2C00: gMsnActors */
} MsnScript;

/* A goal watch's parameters (an object's unk38 for func_801C5428): unk3 records from unk2 must hold, then
   func_8008A0B0(unk4, unk5, unk6, unk8, unk9). */
typedef struct MsnWatch {
    u16 unk0;          /* 0x00: an actor record's count limit (+1) */
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u16 unk6;
    u8 unk8;
    u8 unk9;
} MsnWatch;
extern MsnKind gMsnKinds[];    /* 0x80198808 (upstream's D_80198808), via c_syms */    /* 0x80198B08 (upstream's D_80198B08), via configs/USA/c_syms.<unit>.txt */

#endif /* MISSION_H */
