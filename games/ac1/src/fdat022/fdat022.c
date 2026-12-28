#include "common.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#endif
#include "mission.h"
#include "fdat022.h"

INCLUDE_RODATA("asm/USA/fdat022/nonmatchings/fdat022", D_801C4B40);

/* A flyer's motion step (func_8007732C's end callback): its steering (func_80075FC0); a footstep sound by the frame
   (func_80078250); by its state it drifts along its heading (1; 2 and 3 an eighth turn either way, 4 and 6 and 5
   three eighths, a half and five eighths round) at 5/64 of its step, held to 3200 (SquareRoot0), or in a held climb
   (7, unkD2 frames) keeps last frame's step, or slows (func_800143B8); at the motion's end (func_8004F080) its state
   callback. */
void func_801C4CFC(MsnActor *arg0) {
    MsnVec v;
    s32 a;
    s32 b;
    s32 n;

    func_80075FC0(arg0);
    switch (D_801A5DC4 % 3) {
    case 0:
        a = 9;
        b = 0;
        break;
    case 1:
        a = 8;
        b = 1;
        break;
    case 2:
        a = 5;
        b = 4;
        break;
    }
    func_80078250(arg0, a, b, 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, D_801A5DC0 + 0x1F00);
    switch (arg0->unk3C) {
    case 1:
        func_80014728(arg0->unk10.unk2, &v);
    drift:
        arg0->unkCC += (v.unk0 * 5) >> 6;
        arg0->unkD0 += (v.unk4 * 5) >> 6;
        n = SquareRoot0((s16)arg0->unkCC * (s16)arg0->unkCC + (s16)arg0->unkD0 * (s16)arg0->unkD0);
        if (n > 3200) {
            arg0->unkCC = (s16)arg0->unkCC * 3200 / n;
            arg0->unkD0 = (s16)arg0->unkD0 * 3200 / n;
        }
        break;
    case 2:
        func_80014728(arg0->unk10.unk2 + 0x200, &v);
        goto drift;
    case 3:
        func_80014728(arg0->unk10.unk2 - 0x200, &v);
        goto drift;
    case 6:
        func_80014728(arg0->unk10.unk2 + 0x800, &v);
        goto drift;
    case 4:
        func_80014728(arg0->unk10.unk2 + 0x600, &v);
        goto drift;
    case 5:
        func_80014728(arg0->unk10.unk2 + 0xA00, &v);
        goto drift;
    case 7:
        if (arg0->unkD2 == 0) {
            arg0->unk36 &= ~0x10;
        } else {
            arg0->unkD2--;
        }
        goto drift;
    default:
        func_800143B8((MsnVec *)&arg0->unkCC, 0x140, 0xC80, (MsnVec *)&arg0->unkCC);
        break;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* An actor's state callback (unk50): by its state (arg1, or the one it holds while flag 0x10 is set) starts motion 0-6
   along its spin (func_8007732C, func_801C4CFC); keeps the state in unk3C. */
void func_801C4FD0(MsnActor *arg0, s32 arg1) {
    s32 m;

    m = arg1;
    if (arg0->unk36 & 0x10) {
        m = arg0->unk3C;
    }
    func_80078598(arg0);
    switch (m) {
    case 0:
        func_8007732C(arg0, 0, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 1:
        func_8007732C(arg0, 1, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 2:
        func_8007732C(arg0, 2, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 3:
        func_8007732C(arg0, 3, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 4:
        func_8007732C(arg0, 4, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 5:
        func_8007732C(arg0, 5, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    case 6:
        func_8007732C(arg0, 6, 1, 0x200, (MsnVec *)&arg0->unkCC, func_801C4CFC);
        break;
    }
    if (!(arg0->unk36 & 0x10)) {
        arg0->unk3C = m;
    }
}

/* An aim check: with a sighting point (func_800745D0) and the link in sight from it (func_80073C2C), aims at the hit
   (height negated) and returns 1; else clears the aim. */
s32 func_801C50C8(MsnActor *arg0) {
    MsnHit hit;
    MsnVec v;

    if (func_800745D0(arg0, &v, 1, 8, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &v, arg0->unk10.unk2, 0, 0, arg0->unk36, 0x1F40, -0x400, 0x200, -0x640, 0x640, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = -hit.unk18.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

/* A bot's frame step (unk58): not yet placed it waits to be destroyed (func_800754D0); placed, now and then with the
   link in sight from its sighting point (func_800745D0, func_80073C2C) a pair of shots either side (D_801C748C); then,
   rested (unk3F) and aimed (func_801C50C8), sometimes a burst of single shots (D_801C74AC) counted down in unk3E, a
   rest of 10 after it. */
void func_801C51B8(MsnActor *arg0) {
    MsnHit hit;
    MsnVec v;

    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C7468) != 0) {
            func_80078E1C((Obj801C53A0 *)arg0);
        }
        return;
    }
    if (rand() < 0x148 && func_800745D0(arg0, &v, 0, 9, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &v, arg0->unk10.unk2, 0, 8, arg0->unk36, 10000, -800, 800, -500, 500, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, &D_801C748C, 1, 0, 1,
                      0, -0x100, arg0->unk48);
        func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, &D_801C748C, 1, 2, 3,
                      0, 0x100, arg0->unk48);
        arg0->unk15C = 0x200;
    }
    if (arg0->unk3F != 0) {
        arg0->unk3F = arg0->unk3F - 1;
        return;
    }
    if (func_801C50C8(arg0) == 0) {
        return;
    }
    if (arg0->unk3E == 0) {
        if (rand() < 0x290) {
            arg0->unk3E = 1;
        }
        return;
    }
    func_80077B78(arg0, 0x27, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20, &D_801C74AC, 1, 0, 1);
    arg0->unk148 = 0xF;
    arg0->unk14A = 0xB4;
    arg0->unk14B = 0xA0;
    arg0->unk14C = 0x8C;
    arg0->unk15C = 0x100;
    if (arg0->unk3E-- == 0) {
        arg0->unk3F = 10;
    }
}

void func_801C5418(uptr arg0, s32 arg1) {
    Sub801C4C94 vec;

    vec.unk0 = func_80014D78(100) - 50;
    vec.unk4 = func_80014D78(100) - 50;
    vec.unk2 = 0;
    func_800759A4(arg0, arg1, &vec);
}

/* A walker's message handler (unk54): 5 stops it and mirrors its stance (unk41 1-6 to 6-1); 1 and 2 at random (one in
   three) start move 1 or 6 (func_801C5418); 0x8100 nothing; others, while free (unk42 1), beyond 6000 from its target
   or within 3000 sometimes move 1 or 6, else one picked from 30 (pairs of values for moves 1, 2, 3, 6, 4, 5). */
s32 func_801C547C(MsnActor *arg0, s32 arg1, ...) {
    s32 d;
    s32 k;

    d = func_80073714(arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0x8100:
        return 0;
    case 5:
        arg0->unkCC = arg0->unkCE = arg0->unkD0 = 0;
        switch (arg0->unk41) {
        case 1:
            k = 6;
            break;
        case 2:
            k = 5;
            break;
        case 3:
            k = 4;
            break;
        case 6:
            k = 1;
            break;
        case 4:
            k = 3;
            break;
        case 5:
            k = 2;
            break;
        default:
            return 0;
        }
        arg0->unk41 = k;
        break;
    case 1:
    case 2:
        if (rand() >= 0x2A3E) {
            return 0;
        }
        if (rand() < 0x4000) {
            func_801C5418(arg0, 1);
        } else {
            func_801C5418(arg0, 6);
        }
        break;
    default:
        if (arg0->unk42 != 1) {
            return 0;
        }
        if (d > 6000) {
            if (rand() < 0x199A) {
                func_801C5418(arg0, 1);
                break;
            }
        } else if (d < 3000) {
            if (rand() < 0x199A) {
                func_801C5418(arg0, 6);
                break;
            }
        }
        switch (func_80014D78(30)) {
        case 0:
        case 1:
            func_801C5418(arg0, 1);
            break;
        case 2:
        case 3:
            func_801C5418(arg0, 2);
            break;
        case 4:
        case 5:
            func_801C5418(arg0, 3);
            break;
        case 6:
        case 7:
            func_801C5418(arg0, 6);
            break;
        case 8:
        case 9:
            func_801C5418(arg0, 4);
            break;
        case 10:
        case 11:
            func_801C5418(arg0, 5);
            break;
        }
        break;
    }
    return 0;
}

/* A hit callback: an actor at full strength takes the hit (func_80075418, 0x28) and drops to mode 0; a shot with a
   kind knocks it back (func_80075798, scaled by 64) with the hit counted into unkD2, its motion cleared. */
void func_801C5688(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    MsnVec unused; /* retail's frame has an 8-byte slot nothing touches */

    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
    if (arg1->unk4 != 0) {
        func_80075798(arg0, arg1, arg2, arg3, 0xCCC, &arg0->unkCC);
        arg0->unkCC <<= 6;
        arg0->unkCE <<= 6;
        arg0->unkD0 <<= 6;
        arg0->unkD2 = func_80075750(arg0, arg4);
        arg0->unk64.unk0 = 0;
    }
}

void func_801C5770(MsnActor *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C4FD0;
    arg0->unk54 = func_801C547C;
    arg0->unk58 = func_801C51B8;
    arg0->unk5C = func_801C5688;
    arg0->unk64.unk0 = 0;
    arg0->unk42 = 1;
    arg0->unk164 *= 4;
    arg0->unk44 = func_80073904();
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    *(MsnVec *)&arg0->unk64.unk12 = *(MsnVec *)&D_80039C78;
}

/* A walker's motion step (func_801C5A0C's end callback): a footstep (func_80078250) while its feet are at the ground
   (unk2E); then by its state (unk3C) it turns toward its target (func_80075EB4; 2 and 3 a quarter turn off either way)
   and steps 4000 along its heading, or slows (func_800143B8); its sound (func_8004C98C) and, at the motion's end
   (func_8004F080), its state callback. */
void func_801C5848(MsnActor *arg0) {
    MsnVec v;
    s32 h;

    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk2E >= arg0->unk8.unk2 - arg0->unk2A) {
        func_80078250(arg0, 0, 2, 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, D_801A5DC0 + 0x1F00);
    }
    h = func_80075EB4(arg0);
    switch (arg0->unk3C) {
    case 1:
    turn:
        arg0->unk10.unk2 = func_800132CC(arg0->unk10.unk2, h, ((MsnActorDef *)arg0->unk4)->unk8);
        func_80014728(arg0->unk10.unk2, &v);
        func_80014338(&v, 4000, (MsnVec *)&arg0->unkCC);
        break;
    case 2:
        h += 0x200;
        goto turn;
    case 3:
        h -= 0x200;
        goto turn;
    default:
        func_800143B8((MsnVec *)&arg0->unkCC, 2000, 4000, (MsnVec *)&arg0->unkCC);
        break;
    }
    func_8004C98C(0x5C, D_801A5DC0 + 0x1300, &arg0->unk8, &arg0->unkCC, 100, 7000, 8000, 0, 0x50);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* An actor's state callback (unk50): checks a box just ahead of it (its spin step, func_80014338, around its position)
   for ground (func_80071DC4); without it the actor turns (func_801C5E40, 5) and keeps its state; then starts the
   motion along its spin (func_8007732C, func_801C5848). */
void func_801C5A0C(MsnActor *arg0, s32 arg1) {
    MsnBox b;
    MsnVec v;
    s32 m;

    m = arg1;
    func_80014338((MsnVec *)&arg0->unkCC, 500, &v);
    v.unk0 += arg0->unk8.unk0;
    v.unk4 += arg0->unk8.unk4;
    b.unk0.unk0 = v.unk0 - 50;
    b.unk8.unk0 = v.unk0 + 50;
    b.unk0.unk4 = v.unk4 - 50;
    b.unk8.unk4 = v.unk4 + 50;
    b.unk0.unk2 = arg0->unk8.unk2 - arg0->unk2A;
    b.unk8.unk2 = arg0->unk8.unk2 + 100;
    if (func_80071DC4(&b, arg0->unk3A) == 0) {
        func_801C5E40(arg0, 5);
        m = arg0->unk41;
    }
    arg0->unk3C = m;
    func_80078598(arg0);
    func_8007732C(arg0, 0, 0, 0, (MsnVec *)&arg0->unkCC, func_801C5848);
}

/* An aim check: with a sighting point (func_800745D0) and the link in sight from it (func_80073C2C), aims at the hit
   (height negated) and returns 1; else clears the aim. */
s32 func_801C5B10(MsnActor *arg0) {
    MsnHit hit;
    MsnVec v;

    if (func_800745D0(arg0, &v, 1, 1, 1, 1) != 0
        && func_80073C2C(arg0->unk48, &v, arg0->unk10.unk2, 0, 0, arg0->unk36, 0x2710, -0x258, 0xC8, -0x200, 0x200, &hit) != 0
        && (hit.unk10.unk6 & 2)) {
        arg0->unk64.unk12 = hit.unk18.unk0;
        arg0->unk64.unk14 = -hit.unk18.unk2;
        arg0->unk64.unk16 = 0;
        return 1;
    }
    arg0->unk64.unk16 = 0;
    arg0->unk64.unk14 = 0;
    arg0->unk64.unk12 = 0;
    return 0;
}

/* A bot's frame step (unk58): not yet placed it waits to be destroyed (func_800754D0); placed, with a target, no attack
   running and its aim on the link (func_801C5B10), now and then (unless the link is guarded, unk38 bit 3, half the time)
   a pair of shots either side (D_801C74F0), and every so often a burst of four single shots, one every other frame
   (D_801C7510, unk3E counting down from 8). */
void func_801C5C00(MsnActor *arg0) {
    arg0->unk148 = 0;
    arg0->unk15C = 0;
    if (arg0->unk40 != 0xFF) {
        if (func_800754D0(arg0, D_801C74CC) != 0) {
            func_80078E1C((Obj801C53A0 *)arg0);
        }
        return;
    }
    if (func_80073714(arg0, 0x7FFFFFFF) == -1 || arg0->unk64.unk18 != 0 || func_801C5B10(arg0) == 0) {
        return;
    }
    if (rand() < 0x148 && (!(arg0->unk48->unk38 & 8) || rand() >= 0x4000)) {
        func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, &D_801C74F0, 1, 0, 1,
                      0, 0x100, arg0->unk48);
        func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1E, ((MsnBotDef *)arg0->unk0)->unk21, &D_801C74F0, 1, 2, 3,
                      0, -0x100, arg0->unk48);
        arg0->unk148 = 0xF0;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xA0;
        arg0->unk14C = 0x8C;
        arg0->unk15C = 1;
    }
    if (arg0->unk3E == 0) {
        if (rand() >= 0x290) {
            return;
        }
        arg0->unk3E = 8;
    }
    if (!(arg0->unk3E & 1)) {
        func_80077B78(arg0, 0x17, ((MsnBotDef *)arg0->unk0)->unk1C, ((MsnBotDef *)arg0->unk0)->unk20, &D_801C7510, 1, 0, 1);
        arg0->unk148 = 0xF;
        arg0->unk14A = 0xB4;
        arg0->unk14B = 0xA0;
        arg0->unk14C = 0x8C;
        arg0->unk15C = 2;
    }
    arg0->unk3E--;
}

/* A bot's message handler (unk54). 0: beyond 5000 from its target (func_80073714) it starts move 1, nearer a move
   picked from D_801C7530's weights (func_80014DFC, 0: none); cases 5 and 6 left no code but shape the compare tree. */
s32 func_801C5E40(Obj801C53A0 *arg0, s32 arg1, ...) {
    s32 d;
    s32 k;

    d = func_80073714((MsnActor *)arg0, 0x7FFFFFFF);
    switch (arg1) {
    case 0:
        if (d > 5000) {
            func_800759A4((uptr)arg0, 1, (Sub801C4C94 *)&D_80039C78);
        } else {
            k = func_80014DFC(4, D_801C7530, 1);
            if (k != 0) {
                func_800759A4((uptr)arg0, D_801C7534[k], (Sub801C4C94 *)&D_80039C78);
            }
        }
        break;
    case 5:
        break;
    case 6:
        return 0;
    }
    return 0;
}

/* A hit callback: at full strength the hit lands (func_80075418, 0x28). */
void func_801C5EF8(MsnActor *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (arg0->unk160 == 0) {
        func_80075418(arg0, arg1, arg4, 0x28, 0x100);
    }
}

void func_801C5F30(Obj801C53A0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk50 = func_801C5A0C;
    arg0->unk54 = func_801C5E40;
    arg0->unk58 = func_801C5C00;
    arg0->unk5C = func_801C5EF8;
    arg0->unk41 = 1;
    arg0->unk64.unk18 = 0;
    arg0->unk164 *= 4;
    if (arg0->unk54 != NULL) {
        arg0->unk54(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_801C5FD0(Obj801C53A0 *arg0) {
    if (D_801D0B94[arg0->unkFC].unk0 == 0) {
        func_80078E1C(arg0);
    }
}

void func_801C6014(Obj801C5C4C *arg0) {
    if (arg0->unkFE != 0) {
        arg0->unk36 = 1;
    } else {
        arg0->unk36 = 2;
    }
    arg0->unk32 = 5;
    arg0->unk58 = func_801C5FD0;
}

Obj801C53A0 *func_801C6044(u8 *arg0) {
    Obj801C53A0 *obj;

    if (arg0 >= D_8019FB68) {
        obj = func_80078A2C(arg0);
        if (obj != NULL) {
            func_80078B14(obj, arg0);
            obj->unk36 = 2;
            return obj;
        }
    }
    return NULL;
}

/* FDAT_022's carrier (MsnPathStep table D_801C7538_p): FDAT_004's carrier plus a loop that lets its group's actors fall
   to the drop height and hands each one to its landing handler. `g` takes the drop height after the compare (`c`) is made,
   so the compare reads the load's register and the store and the handler's argument read the copy (a1); the dead `g = 0`
   before the loop makes the copy outlive cse2's block, so CSE keeps it canonical instead of folding it back into `h`.
   Retail's own bug: `if (b->unk100 == 1)` reads through b before b is first set; retail loads 0x100($s3) with s3 still
   holding the caller's value. */
void func_801C60B0(MsnActor *arg0) {
    MsnVec v;
    MsnVec unused[2]; /* retail's frame has 16 bytes here nothing touches */
    MsnPathStep *st;
    MsnTarget *t;
    MsnRec *r;
    MsnActor *a;
    MsnActor *b;
    s32 n;
    s32 spd;
    s32 clb;
    s32 q;
    s32 g;

    if (arg0->unkFC != 0) {
        arg0->unkFC--;
        return;
    }
    g = 0;
    n = arg0->unkFF;
    r = &D_8019FAB8.unk0[arg0->unkFE];
    while (--n != -1) {
        if (r->unk0 == 1) {
            a = &gMsnActors[r->unk1];
            if (a->unk58 == NULL) {
                s32 h;
                s32 c;

                a->unk8.unk2 += (s16)a->unkCE >> 6;
                h = *(s16 *)&arg0->unk108;
                c = a->unk8.unk2 < h;
                g = h;
                if (!c) {
                    if (a->unk100 == 0) {
                        a->unk8.unk2 = g;
                    }
                    r++;
                    D_8019F51C->unk20[a->unk8.unk6](a, g);
                    ((u8 *)&arg0->unk108)[3]++;
                    continue;
                }
                a->unkCE += 0x100;
            }
        }
        r++;
    }
    if (arg0->unk40 != 0xFF) {
        t = func_8006D4BC(1);
        if (t != NULL) {
            arg0->unk2E = t->unkC.unk2;
        } else {
            arg0->unk2E = 0x7FFF;
        }
        arg0->unk8.unk2 += 50;
        if (arg0->unk8.unk2 >= (s16)arg0->unk2C) {
            arg0->unk40 = 0;
        }
        if (func_800754D0(arg0, D_801C75F0) != 0) {
            func_80078E1C((void *)arg0);
        }
        return;
    }
    if ((u16)arg0->unk44 == 0) {
        st = &D_801C7538_p[++arg0->unk42];
        arg0->unk44 = st->unk8;
    } else {
        st = &D_801C7538_p[arg0->unk42];
    }
    func_80014728(arg0->unk10.unk2, &v);
    spd = (st[-1].unk4 - st->unk4) * (u16)arg0->unk44 / st->unk8 + st->unk4;
    arg0->unk8.unk0 += (v.unk0 * spd) >> 12;
    arg0->unk8.unk4 += (v.unk4 * spd) >> 12;
    q = (st[-1].unk2 - st->unk2) * (u16)arg0->unk44 / st->unk8;
    clb = st->unk2 + q;
    arg0->unk8.unk2 += clb;
    arg0->unk10.unk6 = func_8006E6B4(arg0->unk10.unk6, &arg0->unk8);
    func_8004CC30(0x85, D_801A5DC0 + 0x1000, &arg0->unk8, (st[-1].unkB - st->unkB) * (u16)arg0->unk44 / st->unk8 + st->unkB,
                  13000, 14000, (st[-1].unkC - st->unkC) * (u16)arg0->unk44 / st->unk8 + st->unkC);
    D_801A5DC8 = 1;
    t = func_80075030(arg0, 0x1800);
    if (t != NULL) {
        arg0->unk2C = t->unkC.unk2;
        arg0->unk30 = t->unk4 - D_801D0B68;
    } else {
        arg0->unk2C = 0x7FFF;
        arg0->unk30 = -1;
    }
    D_801A5DC8 = 0;
    switch (st->unkD) {
    case 0:
        func_8004E98C((void *)&arg0->unk64, 0, 0, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 1:
        func_8004E98C((void *)&arg0->unk64, 1, 1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 2:
        func_8004E98C((void *)&arg0->unk64, 1, -1, 0);
        func_8004ECA8(&arg0->unk64);
        break;
    case 3:
        func_8004E98C((void *)&arg0->unk64, 2, 1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004CC30(0x86, D_801A5DC0 + 0x1100, &arg0->unk8, 0x7F, 13000, 14000, 0);
        }
        break;
    case 4:
        func_8004E98C((void *)&arg0->unk64, 2, -1, 0);
        func_8004ECA8(&arg0->unk64);
        if (func_8004EBF8(&arg0->unk64) == 0) {
            func_8004CC30(0x86, D_801A5DC0 + 0x1100, &arg0->unk8, 0x7F, 13000, 14000, 0);
        }
        break;
    }
    switch (st->unkA) {
    case 1:
        if (((u8 *)&arg0->unk108)[2] != arg0->unkFF && (u16)arg0->unk44 == 2) {
            s32 h;

            h = arg0->unk2C;
            *(s16 *)&arg0->unk108 = h;
            if (b->unk100 == 1) {
                *(s16 *)&arg0->unk108 = h - 2000;
            }
            b = (MsnActor *)func_801C6044((u8 *)&D_8019FAB8.unk0[arg0->unkFE + ((u8 *)&arg0->unk108)[2]]);
            b->unk8.unk0 = arg0->unk8.unk0;
            b->unk8.unk2 = arg0->unk8.unk2;
            b->unk8.unk4 = arg0->unk8.unk4;
            b->unk10.unk6 = arg0->unk10.unk6;
            b->unkCE = 0;
            arg0->unk44 = 0x14;
            ((u8 *)&arg0->unk108)[2]++;
        }
        break;
    case 9:
        if ((u16)(arg0->unk8.unk0 + 32000) > 64000 || (u16)(arg0->unk8.unk4 + 32000) > 64000) {
            func_80078E1C((void *)arg0);
        }
        break;
    }
    arg0->unk44--;
}

/* A hit callback: on a path step marked 9, with unk10A and unk10B equal and at full strength, it takes the hit
   (func_80075418, 200) and clears its mode under flag 0x10. */
void func_801C66C4(MsnBot *arg0, MsnShot *arg1, uptr arg2, uptr arg3, s32 arg4) {
    if (D_801C7538_p[arg0->unk42].unkA == 9 && arg0->unk10A == arg0->unk10B && arg0->unk160 == 0) {
        func_80075418((MsnActor *)arg0, arg1, arg4, 0xC8, -1);
        arg0->unk3C = 0;
        arg0->unk36 |= 0x10;
    }
}

void func_801C6758(Obj801C53A0 *arg0) {
    arg0->unk36 = 2;
    arg0->unk58 = func_801C60B0;
    arg0->unk50 = NULL;
    arg0->unk54 = NULL;
    arg0->unk5C = func_801C66C4;
    arg0->unk42 = 0;
    arg0->unk44 = 0;
    func_8004E98C(&arg0->unk64, 0, 0, 0);
    arg0->unk10B = 0;
    arg0->unk10A = 0;
}

s32 func_801C67C8(MsnObj *arg0, s32 arg1, s32 arg2, ...) {
    MsnVec v;
    MsnFxArg fx;
    MsnTrig *t;
    s32 d;

    if (arg1 == 0x8000) {
        t = (MsnTrig *)arg0->unk38;
        d = t->unk0;
        if (d != 0xFFFF) {
#ifdef AC_NATIVE
            {
                va_list ap;
                va_start(ap, arg2);
                d -= va_arg(ap, u16 *)[1];
                va_end(ap);
            }
#else
            d -= ((u16 **)&arg2)[1][1];
#endif
            if (d <= 0) {
            v.unk0 = (arg0->unk18.unk0 + arg0->unk20.unk0) >> 1;
            v.unk2 = (arg0->unk18.unk2 + arg0->unk20.unk2) >> 1;
            v.unk4 = (arg0->unk18.unk4 + arg0->unk20.unk4) >> 1;
            t->unk0 = 0xFFFF;
            if (t->unk4 != 0) {
                func_8004CE44(t->unk4, &arg0->unk10, t->unk5, 0);
            }
            if (t->unk3 != 0) {
                D_801C7614.unk11 = D_801C7618.unk11 = t->unk3 * 100;
                func_800869F0(0, &v, D_801C7614.unk11 & 0x3FC, t->unk3 * 2 - 1, &D_801C7614);
            }
            if (t->unk2 != 0) {
                func_800873F8(arg0, &arg0->unk10, 0x1E, 0x14, t->unk2, 0);
            }
            if (t->unkC != 0 && t->unkC != 0x63) {
                fx.unk0 = 0x17;
                fx.unk2 = t->unkE;
                fx.unk4 = t->unkD;
                func_80087798(0, &v, &fx, t->unkC, 1);
            }
            if (func_8006D45C(arg0) != 0) {
                if (t->unkC != 0x63) {
                    func_8006D39C(arg0);
                } else {
                    arg0->unk2C = NULL;
                }
                func_8008A0B0(t->unk6, t->unk7, t->unk8, t->unkA, t->unkB);
                return 0;
            }
            if (t->unkC != 0x63) {
                func_8006D39C(arg0);
                return 0;
            }
            arg0->unk2C = NULL;
            } else {
                t->unk0 = d;
            }
        }
    }
    return 0;
}

void func_801C6A20(Obj801C53A0 *arg0) {
    Sub801C6060 *task;

    task = func_80072120(0);
    arg0->unk2C = task;
    task->unk4 = func_801C67C8;
}

void func_801C6A5C(Obj801C53A0 *arg0) {
    Sub801C6060 *task;
    Sub801C6A5C *data;
    s32 timer;

    if (arg0->unk38->unk0 == 1) {
        task = arg0->unk2C;
        timer = task->unk10;
        if (timer == 0) {
            if (func_8006D45C(arg0) != 0) {
                func_8006D39C(arg0);
                data = arg0->unk38;
                func_8008A0B0(data->unk4, data->unk5, data->unk6, data->unk8, data->unk9);
            }
        } else {
            task->unk10 = timer - 1;
        }
    }
}

s32 func_801C6AF8(Obj801C730C *arg0, s32 arg1, s32 arg2, ...) {
    if (arg1 == 0x8200) {
        arg0->unk38->unk0 = 1;
    }
    return 0;
}

void func_801C6B1C(Obj801C53A0 *arg0) {
    u8 unused[0x90];
    Sub801C6060 *task;

    task = func_80072120(4);
    arg0->unk2C = task;
    task->unk10 = arg0->unk38->unk2 * 22;
    arg0->unk2C->unk0 = func_801C6A5C;
    arg0->unk2C->unk4 = func_801C6AF8;
}

void func_801C6B90(Obj801C6720 *arg0) {
    arg0->unkA += 0x20;
}

void func_801C6BA4(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6B90;
}

void func_801C6BE0(MsnZone *arg0) {
    MsnBox b;

    b.unk0.unk0 = arg0->unk0 + (arg0->unk22 << 8);
    b.unk0.unk2 = arg0->unk2 + (arg0->unk23 << 8);
    b.unk0.unk4 = arg0->unk4 + (arg0->unk24 << 8);
    b.unk8.unk0 = arg0->unk0 + (arg0->unk25 << 8);
    b.unk8.unk2 = arg0->unk2 + (arg0->unk26 << 8);
    b.unk8.unk4 = arg0->unk4 + (arg0->unk27 << 8);
    func_8004D610(&b.unk0, &b.unk8, arg0->unk28, arg0->unk2A, arg0->unk2B, arg0->unk2C, arg0->unk2D, arg0->unk2E);
}

void func_801C6CC0(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6BE0;
}

void func_801C6CFC(MsnNode *arg0) {
    MsnBox b;
    MsnActor *a;
    s32 i;

    b.unk0.unk0 = arg0->unk0 + ((s8)arg0->unk22 << 8);
    b.unk8.unk0 = arg0->unk0 + ((s8)arg0->unk25 << 8);
    b.unk0.unk2 = arg0->unk2 + ((s8)arg0->unk23 << 8);
    b.unk8.unk2 = arg0->unk2 + ((s8)arg0->unk26 << 8);
    b.unk0.unk4 = arg0->unk4 + ((s8)arg0->unk24 << 8);
    b.unk8.unk4 = arg0->unk4 + ((s8)arg0->unk27 << 8);
    if (D_8019F52A != 0xFFFF) {
        if (gMsnActors[0].unk8.unk0 >= b.unk0.unk0 && b.unk8.unk0 >= gMsnActors[0].unk8.unk0
            && gMsnActors[0].unk8.unk2 >= b.unk0.unk2 && b.unk8.unk2 >= gMsnActors[0].unk8.unk2
            && gMsnActors[0].unk8.unk4 >= b.unk0.unk4 && b.unk8.unk4 >= gMsnActors[0].unk8.unk4) {
            D_80040FB0[0] |= 1 << arg0->unk28;
        }
        switch (arg0->unk28) {
        case 1:
            D_800411C6 = b;
            break;
        case 2:
            D_800411D6 = b;
            break;
        }
    }
    if (arg0->unk28 == 1) {
        a = &gMsnActors[1];
        i = 15;
        do {
            if (a->unk0 != NULL && (a->unk36 & 0x100)
                && (a->unk8.unk0 < b.unk0.unk0 || b.unk8.unk0 < a->unk8.unk0 || a->unk8.unk2 < b.unk0.unk2
                    || b.unk8.unk2 < a->unk8.unk2 || a->unk8.unk4 < b.unk0.unk4 || b.unk8.unk4 < a->unk8.unk4)
                && a->unk54 != NULL) {
                a->unk54(a, 8, &b);
            }
            a++;
        } while (--i != 0);
    }
}

void func_801C7018(Obj801C6360 *arg0) {
    Sub801C6360 *task;

    task = func_80073674(0);
    arg0->unk14 = task;
    task->unk0 = func_801C6CFC;
}

void func_801C7054(void) {
}

void func_801C705C(void) {
    func_800529F0(0, 0, 0x1B);
    func_800529F0(0, 0, 0x1C);
    D_801C761C = 3;
}

/* A mission's frame step: func_8008A80C; while D_8019F528 is 0, by stage (D_801C761C): 0, once three of records 7-12
   are met, resets record 16 and moves to 1; 1, once record 15 is an actor, music 0x48 and stage 2; 2, once seven of
   records 7-15 are met, func_801C705C; later (while func_80052338 allows) a frame counter: at 0x42 the blast at area
   D_801D5868 (sound, func_800873F8, func_80087798, func_8006D39C), from 0x85 while actor 0 stands a counter
   D_801C7620 with music 0x68 and sound 0x80 at 10. */
void func_801C70A0(void) {
    MsnFxArg fx;
    MsnVec p;
    s32 i;
    s32 n;
    MsnObj *a;

    func_8008A80C();
    if (D_8019F528 != 0) {
        return;
    }
    if (D_801C761C == 0) {
        i = 0;
        n = 0;
        for (; i < 6; i++) {
            if (D_8019FAB8.unk0[7 + i].unk4[3] != -1 && D_8019FAB8.unk0[7 + i].unk0 == 3) {
                n++;
            }
        }
        if (n >= 3) {
            func_80078CFC(&D_8019FAB8.unk0[16]);
            D_801C761C = 1;
        }
    } else if (D_801C761C == 1) {
        if (D_8019FAB8.unk0[15].unk0 == 1) {
            func_800529F0(0, 0, 0x48);
            D_801C761C = 2;
        }
    } else if (D_801C761C == 2) {
        i = 0;
        n = 0;
        for (; i < 9; i++) {
            if (D_8019FAB8.unk0[7 + i].unk4[3] != -1 && D_8019FAB8.unk0[7 + i].unk0 == 3) {
                n++;
            }
        }
        if (n >= 7) {
            func_801C705C();
        }
    } else if (func_80052338() != 0) {
        if (D_801C761C == 0x42) {
            a = &D_801D5868;
            fx.unk0 = 0x17;
            fx.unk2 = 30000;
            fx.unk4 = 0x40;
            p.unk0 = (a->unk18.unk0 + a->unk20.unk0) >> 1;
            p.unk2 = (a->unk18.unk2 + a->unk20.unk2) >> 1;
            p.unk4 = (a->unk18.unk4 + a->unk20.unk4) >> 1;
            func_8004CC30(7, 0, &p, 0x7F, 30000, 35000, -20);
            func_800873F8(a, &a->unk10, 0x32, 0x14, 0x3C, 0);
            func_80087798(0, &p, &fx, 0x10, 1);
            func_8006D39C((Obj801C53A0 *)a);
        } else if (D_801C761C >= 0x85 && gMsnActors[0].unk160 != 0) {
            if (D_801C7620 == 10) {
                func_800529F0(0, 0, 0x68);
                func_8004C318(0x80);
            }
            D_801C7620++;
        }
        D_801C761C++;
    }
}

s32 func_801C73A4(s32 arg0) {
    if (D_8019F528 == 0 && arg0 == 0 && D_801C761C != 3) {
        func_801C705C();
    }
}

void func_801C73EC(Obj801C53A0 *arg0) {
    if (arg0->unk160 == 0 && D_8019F51C->unk20[arg0->unk0->unkA] == func_801C6758) {
        D_801C7624 += 0x1388;
    }
}

void func_801C744C(s32 *arg0) {
    *arg0 += D_801C7624;
}
