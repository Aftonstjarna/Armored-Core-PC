#include "common.h"
#include "main.h"
#ifdef AC_NATIVE
#include "ac1_mods.h"
#include "ac1_coop.h"
#include "host/disc_fs.h"
#endif
#include "host/sio_lan.h"
#include "psyq_gte_types.h"
#include "gte.h"

void __main(void) {
}

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", __SN_ENTRY_POINT);

/* The game's main: clears memory from D_80039CC0 up to 0x801F8000, starts the CD, the pads (two 8-byte buffers at
   D_8004A268) and the memory cards, leaves the critical section and runs func_800122A8. */
void func_80011F28(void) {
    __main();
#ifdef AC_NATIVE
    func_80015538(&D_80039CC0, 0, ((uptr)PS1_RAM(0x801F8000) - (uptr)&D_80039CC0) >> 2);
#else
    func_80015538(&D_80039CC0, 0, ((s32)0x801F8000 - (s32)&D_80039CC0) >> 2);
#endif
    CdInit();
    func_8002A490(D_8004A268, 0, 0x10);
    InitPAD(D_8004A268, 8, &D_8004A268[1], 8);
    InitCARD(0);
    StartCARD();
    _bu_init();
    StartPAD();
    ChangeClearPAD(0);
    ExitCriticalSection();
#ifdef AC_NATIVE
    Ac1_ModsInit();
#endif
    func_800122A8();
}

/* Loads every image of a TIM bundle at arg0 into VRAM: each record's CLUT, then its pixels, where present. */
void func_80011FD8(u32 *arg0) {
    MainTim tim;

    OpenTIM(arg0);
    while (ReadTIM(&tim) != NULL) {
        if (tim.caddr != NULL) {
            LoadImage(tim.crect, tim.caddr);
        }
        if (tim.paddr != NULL) {
            LoadImage(tim.prect, tim.paddr);
        }
    }
}

#ifdef AC_NATIVE
void Ac1_LoadFirstTim(u32 *arg0) {
    MainTim tim;

    OpenTIM(arg0);
    if (ReadTIM(&tim) != NULL) {
        if (tim.caddr != NULL) {
            LoadImage(tim.crect, tim.caddr);
        }
        if (tim.paddr != NULL) {
            LoadImage(tim.prect, tim.paddr);
        }
    }
}

void Ac1_LoadTimsSkipFirst(u32 *arg0) {
    MainTim tim;

    OpenTIM(arg0);
    if (ReadTIM(&tim) == NULL) {
        return;
    }
    while (ReadTIM(&tim) != NULL) {
        if (tim.caddr != NULL) {
            LoadImage(tim.crect, tim.caddr);
        }
        if (tim.paddr != NULL) {
            LoadImage(tim.prect, tim.paddr);
        }
    }
}
#endif

/* The loading screen's vsync callback: on the first quarter of every 0x100 steps of its phase (D_80049FA0, +0x40 a
   call) it redraws the 256x48 band at x 32, y 96 as a textured quad (POLY_FT4) whose grey level pulses with rsin of the phase
   (100 +- 42). The fields are written as setXY4/setUV4/setPolyFT4 would, after the clut and tpage. */
void func_80012048(void) {
    MainLoadPulse *s = &D_80049FA0_s;
    s32 c;

    if (!(s->phase & 0xC0)) {
        DrawSync(0);
        c = rsin(s->phase) / 96 + 100;
        s->quad.clut = 0xC00;
        s->quad.tpage = 0x20;
        s->quad.x0 = 0x20;
        s->quad.y0 = 0x60;
        s->quad.x1 = 0x11F;
        s->quad.y1 = 0x60;
        s->quad.x2 = 0x20;
        s->quad.y2 = 0x90;
        s->quad.x3 = 0x11F;
        s->quad.y3 = 0x90;
        s->quad.u0 = 0;
        s->quad.v0 = 0;
        s->quad.u1 = 0xFF;
        s->quad.v1 = 0;
        s->quad.u2 = 0;
        s->quad.v2 = 0x30;
        s->quad.u3 = 0xFF;
        s->quad.v3 = 0x30;
        s->quad.len = 9;
        s->quad.code = 0x2C;
        s->quad.r0 = c;
        s->quad.g0 = c;
        s->quad.b0 = c;
        DrawPrim(&s->quad);
    }
    s->phase += 0x40;
}

void func_800121AC(void) {
    Obj800121AC disp;
    Sub800121AC draw;

    SetDispMask(0);
    DrawSync(0);
    ClearImage(D_80039C60, 0, 0, 0);
    func_800165E4(1, 0x65, D_800112C8);
    DrawSync(0);
    func_80011FD8(D_800112C8);
    DrawSync(0);
    SetDefDispEnv(&disp, 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&draw, 0, 0xF0, 0x140, 0xF0);
    PutDispEnv(&disp);
    PutDrawEnv(&draw);
#ifdef AC_PIE
    D_80049F98 = Ac_FnTo32((const void *)func_80012048);
#elif defined(AC_NATIVE)
    D_80049F98 = (u32)(uptr)func_80012048;
#else
    D_80049F98 = (s32)func_80012048;
#endif
    D_80049FA0 = 0;
    SetDispMask(1);
}

void func_80012298(void) {
    D_80049F98 = 0;
}

/* The screen choice and two per-run flags: tentative definitions, so maspsx reaches them through $gp (they are
 * defined in .sdata). */
#ifndef AC_NATIVE
u8 D_80039C5E;
u8 D_80039D00;
u8 D_80039D2A;
#endif

/* The game loop: resets graphics and geometry, mounts the CD's archives (COM\RTIM.T, COM\FDAT.T and the menu's
   MS\*.T files), then for ever: clears the work area, loads and runs the AC build menu (FDAT 0xC9), then runs the
   chosen screen's overlay (0xCA-0xCC by D_80039C5E) until its step function returns 0, and puts the loading screen
   back up unless the mission result says to go straight back. The loading screen is func_800121AC: it blanks the
   display, loads the screen's TIMs (file 0x65 of archive 1) into VRAM, sets the display and draw areas and installs
   func_80012048 as the vertical-blank hook. It is also run once after COM\RTIM.T is mounted and after every menu. */
void func_800122A8(void) {
    ResetGraph(0);
    SetDispMask(0);
    InitGeom();
    func_800167D0();
    func_80016ACC();
    ClearImage(D_80039C68, 0, 0, 0);
    func_80016678(1, "COM\\RTIM.T");
    func_800121AC();
    func_80016678(2, "COM\\FDAT.T");
    func_80016678(4, "MS\\MENU_TIM.T");
    func_80016678(6, "MS\\MENU_VAB.T");
    func_80016678(5, "MS\\MENU_TMD.T");
    func_80016678(7, "MS\\CORE_T.T");
    func_80016678(8, "MS\\LEG_T.T");
    func_80016678(9, "MS\\ARMS_T.T");
    func_80016678(0xA, "MS\\HEAD_T.T");
    func_80016678(0xB, "MS\\BST_T.T");
    func_80016678(0xC, "MS\\BWL_T.T");
    func_80016678(0xD, "MS\\BWR_T.T");
    func_80016678(0xE, "MS\\WEL_T.T");
    func_80016678(0xF, "MS\\WER_T.T");
    func_80016678(0x10, "MS\\COMP_T.T");
    func_80016678(0x11, "MS\\SPEC_T.T");
    func_80016678(0x12, "MS\\GENE_T.T");
    func_80016678(0x13, "MS\\MIS.T");
    D_80041590 = 0;
    D_800411F4 = 0;
    while (1) {
#ifdef AC_NATIVE
        func_80015538((s32 *)D_800112C8, 0, ((uptr)PS1_RAM(0x801F8000) - (uptr)D_800112C8) >> 2);
#else
        func_80015538((s32 *)D_800112C8, 0, ((s32)0x801F8000 - (s32)D_800112C8) >> 2);
#endif
        func_800165E4(2, 0xC9, D_800112C8);
#ifdef AC_NATIVE
        Ac1_RelocateFdat201();
#endif
        func_8009B414();
        func_800121AC();
        D_80039D2A = 0;
        D_80039D00 = 0;
        D_800416CC = 0;
        D_80041330 = 0;
        do {
#ifdef AC_NATIVE
            func_80015538((s32 *)D_800112C8, 0, ((uptr)PS1_RAM(0x801F8000) - (uptr)D_800112C8) >> 2);
#else
            func_80015538((s32 *)D_800112C8, 0, ((s32)0x801F8000 - (s32)D_800112C8) >> 2);
#endif
            switch (D_80039C5E) {
            case 0:
                func_800165E4(2, 0xCA, D_800112C8);
                break;
            case 1:
                func_800165E4(2, 0xCB, D_800112C8);
                break;
            case 2:
                func_800165E4(2, 0xCC, D_800112C8);
                break;
            }
#ifdef AC_NATIVE
        } while (Ac1_RunModeOverlay(D_80039C5E) != 0);
#else
        } while (D_8004ADA4() != 0);
#endif
        func_800309A8(2, 0, 0);
#ifdef AC_NATIVE
        if (!Ac1_CoopIsActive()) {
            if ((D_800411F8 == 0x15 || D_800411F8 == 0x16 || D_800411F8 == 0x31) && D_80048610 != 1) {
                continue;
            }
            if ((D_800411F8 == 0x2F || D_800411F8 == 0x30) && D_80048610 == 2) {
                continue;
            }
        }
#else
        if ((D_800411F8 == 0x15 || D_800411F8 == 0x16 || D_800411F8 == 0x31) && D_80048610 != 1) {
            continue;
        }
        if ((D_800411F8 == 0x2F || D_800411F8 == 0x30) && D_80048610 == 2) {
            continue;
        }
#endif
        func_800121AC();
    }
}

/* Writes n in decimal (at most six digits, leading zeros dropped, a '-' first when negative) to buf with a closing
   zero, and returns how many characters it wrote. */
s32 func_800125D0(char *buf, s32 n) {
    s32 div;
    s32 len;
    s32 started;
    s32 i;
    s32 d;

    div = 100000;
    len = 0;
    started = 0;
    if (n < 0) {
        *buf++ = '-';
        len = 1;
        n = -n;
    }
    for (i = 0; i < 6; i++) {
        d = n / div;
        n = n % div;
        if (d != 0 || started || i == 5) {
            *buf++ = d + '0';
            len++;
            started = 1;
        }
        div /= 10;
    }
    *buf = 0;
    return len;
}

void func_80012670(u8 *arg0, s32 arg1, s32 arg2) {
    arg0 += arg2;
    *arg0-- = 0;
    for (arg2--; arg2 != -1; arg2--) {
        *arg0-- = arg1 % 10 + '0';
        arg1 /= 10;
    }
}

/* How near `to` is to `from`: the squared distance of the halved offsets when `to` lies inside the cube of half-size
   `range` around `from` and that distance is at most `limit`, else -1. */
s32 func_800126D8(SVECTOR *from, s32 range, s32 limit, SVECTOR *to) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d;

    dx = to->vx - from->vx;
    if (dx >= -range && range >= dx) {
        dz = to->vz - from->vz;
        if (dz >= -range && range >= dz) {
            dy = to->vy - from->vy;
            if (dy >= -range && range >= dy) {
                dx >>= 1;
                dz >>= 1;
                dy >>= 1;
                d = dx * dx + dz * dz + dy * dy;
                if (limit >= d) {
                    return d;
                }
            }
        }
    }
    return -1;
}

/* Pushes a moving cylinder (position p, radius r, height h below p, velocity v) out of another (o, radius orad, height
   oh below o). Returns 0 when they do not touch. Otherwise, with no velocity it only reports the hit. When the
   vertical step that caused the overlap lands on o's top or underside, p and v are moved back along y. Else p is put
   back on the rim, at 5/4 of the summed radii, along the horizontal line from o.
   Every failure is a `goto fail` to one `return 0` at the end, and the hit
   paths share the `return 1` written inside `if (v == NULL)`, as in retail's block order. */
s32 func_80012794(SVECTOR *p, s32 r, s32 h, SVECTOR *v, SVECTOR *o, s32 orad, s32 oh) {
    s32 rr;
    s32 dx;
    s32 dz;
    s32 dd;
    s32 lim;
    s32 d;
    s32 ad;
    s32 ay;
    s32 a;
    s32 b;
    s32 s;
    s16 t;

    rr = r + orad;
    dx = o->vx - p->vx;
    if (dx < -rr || rr < dx) {
        goto fail;
    }
    dz = o->vz - p->vz;
    if (dz < -rr || rr < dz) {
        goto fail;
    }
    if (o->vy > p->vy) {
        if (p->vy >= o->vy - oh) {
            goto hit;
        }
        goto fail;
    }
    if (o->vy < p->vy - h) {
        goto fail;
    }
hit:
    dd = dx * dx + dz * dz;
    lim = rr * rr;
    if (lim < dd) {
        goto fail;
    }
    if (v == NULL) {
    ret1:
        return 1;
    }
    if (v->vy <= 0) {
        goto neg;
    }
    d = p->vy - (o->vy - oh) + 1;
calc:
    ad = abs(d);
    ay = abs(v->vy);
    a = (abs(v->vx) * ad / ay + abs(dx)) >> 2;
    b = (abs(v->vz) * ad / ay + abs(dz)) >> 2;
    if (lim >> 4 >= a * a + b * b) {
        p->vy -= d;
        v->vy -= d;
        goto ret1;
    }
push:
    s = SquareRoot0(dd);
    if (s == 0) {
        goto fail;
    }
    rr += rr >> 2;
    dx = dx * rr / s;
    dz = dz * rr / s;
    t = p->vx - v->vx;
    p->vx = o->vx - dx;
    v->vx = p->vx - t;
    t = p->vz - v->vz;
    p->vz = o->vz - dz;
    v->vz = p->vz - t;
    goto ret1;
neg:
    if (v->vy >= 0) {
        goto push;
    }
    d = p->vy - h - o->vy - 1;
    goto calc;
fail:
#ifdef AC_NATIVE
    if (v == NULL) {
        const void *p2_pos;
        int32_t p2_rad, p2_h;
        if (Ac1_CoopGetDoorPlayer2(o, &p2_pos, &p2_rad, &p2_h)) {
            return func_80012794(p, r, h, NULL, (SVECTOR *)p2_pos, p2_rad, p2_h);
        }
    }
#endif
    return 0;
}

/* Line against circle: where the line through (x, z) along (dx, dz) meets the circle of radius sqrt(r2) round the
   origin, solved along the major axis (6-bit fixed-point slope, 5-bit quotients) and, of the two roots, the one
   inside the segment (both inside: the nearer). Stores it to *ox, *oz and returns 1 (x major) or 2 (z major), or 0
   for a miss or a zero direction. Each half has its own locals except flags (retail's registers); the x-major half
   is shared by goto for the diagonal case. The code-less test on oz at the end ranks oz above ox, so oz gets fp and
   ox is reloaded from its stack slot as in retail. */
s32 func_80012A78(s32 x, s32 z, s32 dx, s32 dz, s32 r2, s32 *ox, s32 *oz) {
    s32 m;
    s32 c;
    s32 flags;
    s32 b;
    s32 mb2;
    s32 a;
    s32 disc;

    if (abs(dx) > abs(dz)) {
        s32 sq;
        s32 ta;
        s32 tb;
        s32 ea;
        s32 eb;

    xmajor:
        m = (dz << 6) / dx;
        b = ((-m * x) >> 6) + z;
        a = m * m + 0x1000;
        mb2 = (m * b) << 1;
        c = b * b - r2;
        disc = (mb2 >> 6) * (mb2 >> 6) - (a >> 4) * (c >> 6);
        if (disc < 0) {
            return 0;
        }
        sq = SquareRoot0(disc);
        sq <<= 6;
        ta = ((-mb2 + sq) << 5) / a;
        flags = 0;
        tb = ((-mb2 - sq) << 5) / a;
        ea = ta - x;
        if (dx >= 0) {
            if (ea < 0 || dx < ea) {
                flags = 1;
            }
        } else {
            if (ea > 0 || ea < dx) {
                flags = 1;
            } else {
                ea = -ea;
            }
        }
        eb = tb - x;
        if (dx > 0) {
            if (eb < 0 || dx < eb) {
                flags |= 2;
            }
        } else {
            if (eb > 0 || eb < dx) {
                flags |= 2;
            } else {
                eb = -eb;
            }
        }
        switch (flags) {
        case 0:
            if (eb >= ea) {
                break;
            }
        case 1:
            ta = tb;
            break;
        case 2:
            break;
        case 3:
            return 0;
        }
        *ox = ta;
        *oz = ((m * ta) >> 6) + b;
        return 1;
    }
    if (abs(dx) < abs(dz)) {
        s32 sq;
        s32 ta;
        s32 tb;
        s32 ea;
        s32 eb;

        m = (dx << 6) / dz;
        b = ((-m * z) >> 6) + x;
        a = m * m + 0x1000;
        mb2 = (m * b) << 1;
        c = b * b - r2;
        disc = (mb2 >> 6) * (mb2 >> 6) - (a >> 4) * (c >> 6);
        if (disc < 0) {
            return 0;
        }
        sq = SquareRoot0(disc);
        sq <<= 6;
        ta = ((-mb2 + sq) << 5) / a;
        flags = 0;
        tb = ((-mb2 - sq) << 5) / a;
        ea = ta - z;
        if (dz >= 0) {
            if (ea < 0 || dz < ea) {
                flags = 1;
            }
        } else {
            if (ea > 0 || ea < dz) {
                flags = 1;
            } else {
                ea = -ea;
            }
        }
        eb = tb - z;
        if (dz > 0) {
            if (eb < 0 || dz < eb) {
                flags |= 2;
            }
        } else {
            if (eb > 0 || eb < dz) {
                flags |= 2;
            } else {
                eb = -eb;
            }
        }
        switch (flags) {
        case 0:
            if (eb >= ea) {
                break;
            }
        case 1:
            ta = tb;
            break;
        case 2:
            break;
        case 3:
            return 0;
        }
        *oz = ta;
        *ox = ((m * ta) >> 6) + b;
        return 2;
    }
    if (dx != 0) {
        goto xmajor;
    }
    if ((u8)(u32)oz & 0x100) {
        oz = 0;
    }
    return 0;
}

/* Segment-against-cylinder test: the segment from p along d against the upright cylinder at c (radius r, from c.y - h
   up to c.y). Rejects on the bounding boxes axis by axis; a rising or falling segment is first tried against the cap
   it meets (the plane test works in quarter units against r * r / 16), and otherwise, as for a level segment,
   func_80012A78 finds where it meets the side, with y taken along the steeper of x and z. Writes the hit to out and
   returns 1, or returns 0. The level case is written as `if (hit) { ...; return 1; } return 0;` so that its last
   store is the one the cap hit jumps to (retail's shared `sh`), and the cap's shared code is reached by `goto`. */
s32 func_80012E5C(SVECTOR *p, SVECTOR *d, SVECTOR *out, SVECTOR *c, s32 r, s32 h) {
    s32 lo;
    s32 hi;
    s32 cl;
    s32 ch;
    s32 r2;
    s32 dx;
    s32 dz;
    s32 dy;
    s32 ax;
    s32 az;
    s32 hx;
    s32 hz;

    if (d->vx >= 0) {
        lo = p->vx;
        hi = lo + d->vx;
    } else {
        hi = p->vx;
        lo = hi + d->vx;
    }
    cl = c->vx - r;
    ch = c->vx + r;
    if (lo < cl ? hi < cl : ch < lo) {
        return 0;
    }
    if (d->vz >= 0) {
        lo = p->vz;
        hi = lo + d->vz;
    } else {
        hi = p->vz;
        lo = hi + d->vz;
    }
    cl = c->vz - r;
    ch = c->vz + r;
    if (lo < cl ? hi < cl : ch < lo) {
        return 0;
    }
    if (d->vy >= 0) {
        lo = p->vy;
        hi = lo + d->vy;
    } else {
        hi = p->vy;
        lo = hi + d->vy;
    }
    cl = c->vy - h;
    ch = c->vy;
    if (lo < cl ? hi < cl : ch < lo) {
        return 0;
    }
    r2 = r * r;
    dx = c->vx - p->vx;
    dz = c->vz - p->vz;
    if (d->vy <= 0) {
        goto notup;
    }
    dy = c->vy - p->vy;
calc:
    ax = (d->vx * dy / d->vy + dx) >> 2;
    az = (d->vz * dy / d->vy + dz) >> 2;
    if (ax * ax + az * az <= r2 >> 4) {
        out->vx = p->vx + ax;
        out->vy = p->vy + dy;
        out->vz = p->vz + az;
        return 1;
    }
    if (func_80012A78(-dx, -dz, d->vx, d->vz, r2, &hx, &hz) == 0) {
        return 0;
    }
    out->vx = c->vx + hx;
    out->vz = c->vz + hz;
    dx = out->vx - p->vx;
    dz = out->vz - p->vz;
    if (abs(dx) >= abs(dz)) {
        out->vy = p->vy + d->vy * dx / d->vx;
    } else {
        out->vy = p->vy + d->vy * dz / d->vz;
    }
    return 1;
notup:
    if (d->vy < 0) {
        dy = c->vy - h - p->vy;
        goto calc;
    }
    if (func_80012A78(-dx, -dz, d->vx, d->vz, r2, &hx, &hz) != 0) {
        out->vy = p->vy;
        out->vx = c->vx + hx;
        out->vz = c->vz + hz;
        return 1;
    }
    return 0;
}

void func_800131D0(Obj800131D0 *arg0, s32 arg1, s32 arg2) {
    s32 tmp;

#ifdef AC_NATIVE
    if (arg1 == 0) {
        arg0->unk4 = (arg1 + 1) >> 1;
        arg0->unk0 = (arg2 >= 0) ? -1 : 1;
        arg0->unk6 = abs(arg2);
        arg0->unk2 = arg0->unk0 + ((arg2 >= 0) ? 1 : -1);
        return;
    }
#endif
    tmp = abs(arg2 % arg1);
    arg0->unk4 = (arg1 + 1) >> 1;
    arg0->unk0 = arg2 / arg1;
    arg0->unk6 = tmp;
    tmp = arg0->unk0;
    if (arg2 >= 0) {
        tmp++;
    } else {
        tmp--;
    }
    arg0->unk2 = tmp;
}

void func_8001321C(s32 arg0, s32 *arg1, s32 *arg2) {
    if (arg0 < *arg1) {
        *arg1 = arg0;
    } else if (*arg2 < arg0) {
        *arg2 = arg0;
    }
}

void func_80013258(s32 arg0, s32 *arg1, s32 arg2, s32 *arg3) {
    if (*arg1 < arg0) {
        *arg1 = arg0;
        *arg3 = arg2;
    }
}

void func_8001327C(s32 arg0, s32 *arg1, s32 arg2, s32 *arg3) {
    if (arg0 < *arg1) {
        *arg1 = arg0;
        *arg3 = arg2;
    }
}

s32 func_800132A0(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg0 < arg2) {
        return arg1 >= arg2;
    }
    if (arg2 < arg0) {
        return arg3 >= arg0;
    }
    return 1;
}

/* Turns a 12-bit angle a toward b by step along the shorter way round (the circle is 0x1000), wrapping at 0xFFF and
   stopping at b when the step would pass it. */
s16 func_800132CC(s16 a, s16 b, s32 step) {
    a &= 0xFFF;
    b &= 0xFFF;
    if (b == a) {
        return b;
    }
    if (a < b) {
        if (b - a < 0x801) {
            a += step;
            if (b < a) {
                return b;
            }
        } else {
            a = (a - step) & 0xFFF;
            if (a >= 0x800 && b >= a) {
                return b;
            }
        }
    } else {
        if (a - b < 0x801) {
            a -= step;
            if (a < b) {
                return b;
            }
        } else {
            a = (a + step) & 0xFFF;
            if (a < 0x801 && a >= b) {
                return b;
            }
        }
    }
    return a;
}

s32 func_80013390(s32 arg0, s32 arg1, s32 arg2) {
    if (arg2 > 0) {
        if (arg0 < arg1) {
            arg0 += arg2;
            if (arg1 < arg0) {
                arg0 = arg1;
            }
        } else if (arg1 < arg0) {
            arg0 -= arg2;
            if (arg0 < arg1) {
                arg0 = arg1;
            }
        }
    } else {
        if (arg1 < arg0) {
            arg0 += arg2;
            if (arg0 < arg1) {
                arg0 = arg1;
            }
        } else if (arg0 < arg1) {
            arg0 -= arg2;
            if (arg1 < arg0) {
                arg0 = arg1;
            }
        }
    }
    return arg0;
}

s32 func_800133F8(s32 arg0, s32 arg1) {
    if (arg0 > 0) {
        arg0 += arg1;
        if (arg0 < 0) {
            arg0 = 0;
        }
    } else {
        arg0 += arg1;
        if (arg0 > 0) {
            arg0 = 0;
        }
    }
    return arg0;
}

s32 func_80013430(Obj80013430 *arg0, Obj80013430 *arg1, s32 arg2, Obj800138F0 *arg3) {
    s32 x;
    s32 y;
    s32 z;
    s32 len;

    x = arg1->unk0 - arg0->unk0;
    y = arg1->unk4 - arg0->unk4;
    z = arg1->unk8 - arg0->unk8;
    len = func_80014988(x, y, z);
    arg3->unk0 = x * arg2 / len;
    arg3->unk2 = y * arg2 / len;
    arg3->unk4 = z * arg2 / len;
    return len;
}

/* A turn-rate step toward heading b from a: once a is within half of acc of b and the rate v is no more than acc
   either way, returns the remaining angle a - b; otherwise adds acc to v toward b the shorter way round, then eases v
   toward zero by dec. The callees are not declared before this point, so the s16 casts are written out. */
s32 func_80013510(s32 a, s32 b, s32 v, s32 acc, s32 dec) {
    if (func_800148E4((s16)a, (s16)b, (s16)(acc >> 1)) && v <= acc && v >= -acc) {
        return a - b;
    }
    if (b != a) {
        if (func_80014920((s16)b, (s16)a)) {
            v -= acc;
        } else {
            v += acc;
        }
    }
    if (v > 0) {
        v -= dec;
    } else if (v < 0) {
        v += dec;
    }
    return v;
}

/* The MATRIX form of func_8001380C: rotates the rotation part of src about the y axis by rot quarter turns (0-3) into
   dst, row by row. */
void func_800135E8(MATRIX *src, MATRIX *dst, s32 rot) {
    switch (rot) {
    case 0:
        dst->m[0][0] = src->m[0][0];
        dst->m[0][1] = src->m[0][1];
        dst->m[0][2] = src->m[0][2];
        dst->m[1][0] = src->m[1][0];
        dst->m[1][1] = src->m[1][1];
        dst->m[1][2] = src->m[1][2];
        dst->m[2][0] = src->m[2][0];
        dst->m[2][1] = src->m[2][1];
        dst->m[2][2] = src->m[2][2];
        break;
    case 1:
        dst->m[0][0] = -src->m[0][2];
        dst->m[0][1] = src->m[0][1];
        dst->m[0][2] = src->m[0][0];
        dst->m[1][0] = -src->m[1][2];
        dst->m[1][1] = src->m[1][1];
        dst->m[1][2] = src->m[1][0];
        dst->m[2][0] = -src->m[2][2];
        dst->m[2][1] = src->m[2][1];
        dst->m[2][2] = src->m[2][0];
        break;
    case 2:
        dst->m[0][0] = -src->m[0][0];
        dst->m[0][1] = src->m[0][1];
        dst->m[0][2] = -src->m[0][2];
        dst->m[1][0] = -src->m[1][0];
        dst->m[1][1] = src->m[1][1];
        dst->m[1][2] = -src->m[1][2];
        dst->m[2][0] = -src->m[2][0];
        dst->m[2][1] = src->m[2][1];
        dst->m[2][2] = -src->m[2][2];
        break;
    case 3:
        dst->m[0][0] = src->m[0][2];
        dst->m[0][1] = src->m[0][1];
        dst->m[0][2] = -src->m[0][0];
        dst->m[1][0] = src->m[1][2];
        dst->m[1][1] = src->m[1][1];
        dst->m[1][2] = -src->m[1][0];
        dst->m[2][0] = src->m[2][2];
        dst->m[2][1] = src->m[2][1];
        dst->m[2][2] = -src->m[2][0];
        break;
    }
}

/* Rotates src about the y axis by rot quarter turns (0-3) into dst; arg3 is unused.
   CAVEAT: FDAT_202-204 call it with three arguments (their headers' prototype); the mission overlays pass four. */
void func_8001380C(SVECTOR *src, SVECTOR *dst, s32 rot, s32 arg3) {
    switch (rot) {
    case 0:
        dst->vx = src->vx;
        dst->vy = src->vy;
        dst->vz = src->vz;
        break;
    case 1:
        dst->vx = -src->vz;
        dst->vy = src->vy;
        dst->vz = src->vx;
        break;
    case 2:
        dst->vx = -src->vx;
        dst->vy = src->vy;
        dst->vz = -src->vz;
        break;
    case 3:
        dst->vx = src->vz;
        dst->vy = src->vy;
        dst->vz = -src->vx;
        break;
    }
}

void func_800138F0(Obj800138F0 *arg0, Obj800138F0 *arg1, s32 arg2) {
    s32 s;
    s32 c;

    s = rsin(arg2);
    c = rcos(arg2);
    arg1->unk0 = (arg0->unk0 * c - arg0->unk4 * s) >> 12;
    arg1->unk4 = (arg0->unk0 * s + arg0->unk4 * c) >> 12;
    arg1->unk2 = arg0->unk2;
}

/* The VECTOR form of func_8001380C: rotates src about the y axis by rot quarter turns (0-3) into dst; arg3 is unused. */
void func_800139A4(VECTOR *src, VECTOR *dst, s32 rot, s32 arg3) {
    switch (rot) {
    case 0:
        dst->vx = src->vx;
        dst->vy = src->vy;
        dst->vz = src->vz;
        break;
    case 1:
        dst->vx = -src->vz;
        dst->vy = src->vy;
        dst->vz = src->vx;
        break;
    case 2:
        dst->vx = -src->vx;
        dst->vy = src->vy;
        dst->vz = -src->vz;
        break;
    case 3:
        dst->vx = src->vz;
        dst->vy = src->vy;
        dst->vz = -src->vx;
        break;
    }
}

void func_80013A88(s16 arg0, Obj80013A88 *arg1) {
    s16 s;
    s16 c;

    s = rsin(arg0);
    c = rcos(arg0);
    arg1->unk0 = 0x1000;
    arg1->unk2 = 0;
    arg1->unk4 = 0;
    arg1->unk6 = 0;
    arg1->unk8 = c;
    arg1->unkA = -s;
    arg1->unkC = 0;
    arg1->unkE = s;
    arg1->unk10 = c;
}

void func_80013AFC(s16 arg0, Obj80013A88 *arg1) {
    s16 s;
    s16 c;

    s = rsin(arg0);
    c = rcos(arg0);
    arg1->unk4 = s;
    arg1->unk0 = c;
    arg1->unk2 = 0;
    arg1->unk6 = 0;
    arg1->unk8 = 0x1000;
    arg1->unkA = 0;
    arg1->unkC = -s;
    arg1->unkE = 0;
    arg1->unk10 = c;
}

void func_80013B74(s16 arg0, Obj80013A88 *arg1) {
    s16 s;
    s16 c;

    s = rsin(arg0);
    c = rcos(arg0);
    arg1->unk0 = c;
    arg1->unk2 = -s;
    arg1->unk8 = c;
    arg1->unk4 = 0;
    arg1->unk6 = s;
    arg1->unkA = 0;
    arg1->unkC = 0;
    arg1->unkE = 0;
    arg1->unk10 = 0x1000;
}

void func_80013BE8(Obj800138F0 *arg0, Obj80013A88 *arg1) {
    Obj80013A88 m;

    func_80013AFC(arg0->unk2, &m);
    func_80013A88(arg0->unk0, arg1);
    MulMatrix(arg1, &m);
    func_80013B74(arg0->unk4, &m);
    MulMatrix2(&m, arg1);
}

void func_80013C54(Obj800138F0 *arg0, Obj80013A88 *arg1) {
    Obj80013A88 m;

    func_80013AFC(arg0->unk2, &m);
    func_80013B74(arg0->unk4, arg1);
    MulMatrix(arg1, &m);
    func_80013A88(arg0->unk0, &m);
    MulMatrix2(&m, arg1);
}

/* The rotation for direction v: m = Rx (pitch: cos = |xy| / |v|, sin = z / |v|) times Rz (heading:
   cos = y / |xy|, sin = x / |xy|), through MulMatrix. Nothing is written when v lies on the z axis or is zero. Each cosine
   goes through one s16 k, set twice, which keeps retail's copy into t0 before its two stores. */
void func_80013CC0(Obj800138F0 *v, Obj80013A88 *m) {
    s32 x;
    s32 y;
    s32 z;
    s32 xy;
    s32 h;
    s32 d;
    s32 s;
    s32 c;
    s32 sz;
    s32 cz;
    s16 k;
    Obj80013A88 t;

    x = v->unk0;
    y = v->unk2;
    z = v->unk4;
    xy = x * x + y * y;
    h = SquareRoot0(xy);
    if (h == 0) {
        return;
    }
    d = SquareRoot0(xy + z * z);
    if (d == 0) {
        return;
    }
    s = (z << 12) / d;
    c = (h << 12) / d;
    cz = (y << 12) / h;
    sz = (x << 12) / h;
    m->unk0 = 0x1000;
    m->unk2 = 0;
    m->unk4 = 0;
    m->unk6 = 0;
    m->unkC = 0;
    k = c;
    m->unk8 = k;
    m->unk10 = k;
    k = cz;
    m->unkA = -s;
    m->unkE = s;
    t.unk0 = k;
    t.unk2 = sz;
    t.unk4 = 0;
    t.unk6 = -sz;
    t.unk8 = k;
    t.unkA = 0;
    t.unkC = 0;
    t.unkE = 0;
    t.unk10 = 0x1000;
    MulMatrix(m, &t);
}

/* The rotation that looks from a toward b: m = Rx (pitch: cos = |xz| / |d|, sin = dy / |d|) times Ry (heading:
   cos = dz / |xz|, sin = dx / |xz|), through MulMatrix; nothing is written when d is vertical or zero. As in
   func_80013CC0, each cosine goes through one s16 k, set twice. */
void func_80013E04(Obj800138F0 *a, Obj800138F0 *b, Obj80013A88 *m) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 xz;
    s32 h;
    s32 d;
    s32 s;
    s32 c;
    s32 sy;
    s32 cy;
    s16 k;
    Obj80013A88 t;

    dx = b->unk0 - a->unk0;
    dz = b->unk4 - a->unk4;
    xz = dx * dx + dz * dz;
    dy = b->unk2 - a->unk2;
    h = SquareRoot0(xz);
    if (h == 0) {
        return;
    }
    d = SquareRoot0(xz + dy * dy);
    if (d == 0) {
        return;
    }
    s = (dy << 12) / d;
    c = (h << 12) / d;
    cy = (dz << 12) / h;
    sy = (dx << 12) / h;
    m->unk0 = 0x1000;
    m->unk2 = 0;
    m->unk4 = 0;
    m->unk6 = 0;
    m->unkC = 0;
    k = c;
    m->unk8 = k;
    m->unk10 = k;
    k = cy;
    m->unkA = -s;
    m->unkE = s;
    t.unk0 = k;
    t.unk2 = 0;
    t.unk4 = -sy;
    t.unk6 = 0;
    t.unk8 = 0x1000;
    t.unkA = 0;
    t.unkC = sy;
    t.unkE = 0;
    t.unk10 = k;
    MulMatrix(m, &t);
}

/* func_80013E04 into a caller's work matrix: the look rotation from a toward b is Rx (pitch) in m and Ry (heading) in
   work, and their product goes to out through MulMatrix0 (m is left as Rx). */
void func_80013F5C(Obj800138F0 *a, Obj800138F0 *b, Obj80013A88 *m, Obj80013A88 *work, Obj80013A88 *out) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 xz;
    s32 h;
    s32 d;
    s32 s;
    s32 c;
    s32 sy;
    s32 cy;
    s16 k;

    dx = b->unk0 - a->unk0;
    dz = b->unk4 - a->unk4;
    xz = dx * dx + dz * dz;
    dy = b->unk2 - a->unk2;
    h = SquareRoot0(xz);
    if (h == 0) {
        return;
    }
    d = SquareRoot0(xz + dy * dy);
    if (d == 0) {
        return;
    }
    s = (dy << 12) / d;
    c = (h << 12) / d;
    cy = (dz << 12) / h;
    sy = (dx << 12) / h;
    m->unk0 = 0x1000;
    m->unk2 = 0;
    m->unk4 = 0;
    m->unk6 = 0;
    m->unkC = 0;
    k = c;
    m->unk8 = k;
    m->unk10 = k;
    k = cy;
    m->unkA = -s;
    m->unkE = s;
    work->unk0 = k;
    work->unk2 = 0;
    work->unk4 = -sy;
    work->unk6 = 0;
    work->unk8 = 0x1000;
    work->unkA = 0;
    work->unkC = sy;
    work->unkE = 0;
    work->unk10 = k;
    MulMatrix0(m, work, out);
}

void func_800140C4(Obj80013A88 *arg0, Obj80013A88 *arg1) {
    arg1->unk0 = (arg0->unk8 * arg0->unk10 - arg0->unkA * arg0->unkE) >> 12;
    arg1->unk6 = (arg0->unkA * arg0->unkC - arg0->unk6 * arg0->unk10) >> 12;
    arg1->unkC = (arg0->unk6 * arg0->unkE - arg0->unk8 * arg0->unkC) >> 12;
    arg1->unk2 = (arg0->unk4 * arg0->unkE - arg0->unk2 * arg0->unk10) >> 12;
    arg1->unk8 = (arg0->unk0 * arg0->unk10 - arg0->unk4 * arg0->unkC) >> 12;
    arg1->unkE = (arg0->unk2 * arg0->unkC - arg0->unk0 * arg0->unkE) >> 12;
    arg1->unk4 = (arg0->unk2 * arg0->unkA - arg0->unk4 * arg0->unk8) >> 12;
    arg1->unkA = (arg0->unk4 * arg0->unk6 - arg0->unk0 * arg0->unkA) >> 12;
    arg1->unk10 = (arg0->unk0 * arg0->unk8 - arg0->unk2 * arg0->unk6) >> 12;
}

/* Normalizes each row of a 3x3 matrix in place: the row is copied out and VectorNormalSS writes the unit vector back. */
void func_8001429C(Obj80013A88 *m) {
    Obj800138F0 v;

    v.unk0 = m->unk0;
    v.unk2 = m->unk2;
    v.unk4 = m->unk4;
    VectorNormalSS((Obj80013430 *)&v, (Obj800138F0 *)&m->unk0);
    v.unk0 = m->unk6;
    v.unk2 = m->unk8;
    v.unk4 = m->unkA;
    VectorNormalSS((Obj80013430 *)&v, (Obj800138F0 *)&m->unk6);
    v.unk0 = m->unkC;
    v.unk2 = m->unkE;
    v.unk4 = m->unk10;
    VectorNormalSS((Obj80013430 *)&v, (Obj800138F0 *)&m->unkC);
}

void func_80014338(Obj80013430 *arg0, s32 arg1, Obj800138F0 *arg2) {
    VectorNormalSS(arg0, arg2);
    arg2->unk0 = arg2->unk0 * arg1 >> 12;
    arg2->unk2 = arg2->unk2 * arg1 >> 12;
    arg2->unk4 = arg2->unk4 * arg1 >> 12;
}

s32 func_800143B8(Obj800138F0 *arg0, s32 arg1, s32 arg2, Obj800138F0 *arg3) {
    s32 len;
    s32 div;

    len = SquareRoot0(arg0->unk0 * arg0->unk0 + arg0->unk4 * arg0->unk4);
    div = len;
    if (arg2 < len) {
        arg3->unk0 = arg0->unk0 * arg2 / len;
        arg3->unk4 = arg0->unk4 * arg2 / len;
        len = arg2;
        div = len;
    }
    len -= arg1;
    if (len <= 0) {
        len = 0;
        arg3->unk4 = 0;
        arg3->unk0 = 0;
    } else {
        arg3->unk0 = arg0->unk0 * len / div;
        arg3->unk4 = arg0->unk4 * len / div;
    }
    return len;
}

/* The Euler angles of a rotation matrix: vy = atan2(m02, cos), with cos = sqrt(1 - m02^2) (1 if zero), then vx from
   -m12 and m22 and vz from -m01 and m00, each scaled by 1/cos. Each ratan2's second argument is computed first. */
void func_800144FC(MATRIX *m, SVECTOR *ang) {
    s16 s;
    s32 c;
    s32 x;
    s32 y;

    s = m->m[0][2];
    c = SquareRoot0(0x1000000 - s * s);
    ang->vy = ratan2(s, c);
    if (c == 0) {
        c = 1;
    }
    y = (m->m[2][2] << 12) / c;
    x = (-m->m[1][2] << 12) / c;
    ang->vx = ratan2(x, y);
    y = (m->m[0][0] << 12) / c;
    x = (-m->m[0][1] << 12) / c;
    ang->vz = ratan2(x, y);
}

/* Scales a short vector in place by a 4.12 factor through the GTE: IR0 = scale, IR1-3 = v, gpf with sf = 1, back to v. */
void func_800145E4(SVECTOR *v, s32 scale) {
    gte_lddp(scale);
    gte_ldsv(v);
    gte_gpf12();
    gte_stsv(v);
}

/* Scales each row of a 3x3 matrix by the matching component of s (4.12), through func_800145E4. */
void func_8001462C(MATRIX *m, SVECTOR *s) {
    func_800145E4((SVECTOR *)m->m[0], s->vx);
    func_800145E4((SVECTOR *)m->m[1], s->vy);
    func_800145E4((SVECTOR *)m->m[2], s->vz);
}

void func_8001467C(Obj800138F0 *arg0, Obj800138F0 *arg1, Obj800138F0 *arg2, Obj800138F0 *arg3) {
    s32 ax;
    s32 ay;
    s32 az;
    s32 bx;
    s32 by;
    s32 bz;

    ay = arg1->unk2 - arg0->unk2;
    az = arg1->unk4 - arg0->unk4;
    by = arg2->unk2 - arg0->unk2;
    bx = arg2->unk0 - arg0->unk0;
    bz = arg2->unk4 - arg0->unk4;
    ax = arg1->unk0 - arg0->unk0;
    arg3->unk0 = (ay * bz - az * by) >> 6;
    arg3->unk2 = (az * bx - ax * bz) >> 6;
    arg3->unk4 = (ax * by - ay * bx) >> 6;
}

void func_80014728(s32 arg0, Obj800138F0 *arg1) {
    arg1->unk0 = -rsin(arg0);
    arg1->unk4 = rcos(arg0);
    arg1->unk2 = 0;
}

void func_80014774(Obj800138F0 *arg0, Obj800138F0 *arg1) {
    s32 c;

    c = rcos(arg0->unk0);
    arg1->unk2 = -rsin(arg0->unk0);
    arg1->unk0 = (-rsin(arg0->unk2) * c) >> 12;
    arg1->unk4 = (rcos(arg0->unk2) * c) >> 12;
}

void func_80014804(Obj800138F0 *arg0, Obj800138F0 *arg1, Obj800138F0 *arg2) {
    Obj80013A88 m;

    func_80013BE8(arg0, &m);
    ApplyMatrixSV(&m, arg1, arg2);
}

void func_8001484C(s32 arg0, Obj800138F0 *arg1) {
    arg1->unk0 = (arg1->unk0 * arg0) >> 12;
    arg1->unk2 = (arg1->unk2 * arg0) >> 12;
    arg1->unk4 = (arg1->unk4 * arg0) >> 12;
}

void func_80014898(s32 arg0, Obj800138F0 *arg1) {
    arg1->unk0 = (arg1->unk0 * arg0) >> 12;
    arg1->unk2 = (arg1->unk2 * arg0) >> 12;
    arg1->unk4 = (arg1->unk4 * arg0) >> 12;
}

s32 func_800148E4(s32 arg0, s32 arg1, s16 arg2) {
    s32 diff;
    s32 ret;

    diff = (arg0 - arg1) & 0xFFF;
    ret = 0;
    if (arg2 >= diff || diff >= 0x1000 - arg2) {
        ret = 1;
    }
    return ret;
}

s32 func_80014920(s32 arg0, s32 arg1) {
    return ((arg0 - arg1) & 0xFFF) < 0x801;
}

s32 func_80014930(s32 arg0, s32 arg1) {
    s32 d;

    d = (arg1 - arg0) & 0xFFF;
    if (d > 0x800) {
        return d - 0x1000;
    }
    return d;
}

s32 func_80014950(s32 arg0, s32 arg1) {
    return SquareRoot0(arg0 * arg0 + arg1 * arg1);
}

s32 func_80014988(s32 arg0, s32 arg1, s32 arg2) {
    return SquareRoot0(arg0 * arg0 + arg1 * arg1 + arg2 * arg2);
}

/* The distance from a to b: the squares by the GTE (sqr), the root by SquareRoot0. */
s32 func_800149D4(SVECTOR *a, SVECTOR *b) {
    VECTOR d;

    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    gte_ldlvl(&d);
    gte_sqr0();
    gte_stlvnl(&d);
    return SquareRoot0(d.vx + d.vy + d.vz);
}

/* The length of v, the same way. */
s32 func_80014A68(SVECTOR *v) {
    VECTOR d;

    d.vx = v->vx;
    d.vy = v->vy;
    d.vz = v->vz;
    gte_ldlvl(&d);
    gte_sqr0();
    gte_stlvnl(&d);
    return SquareRoot0(d.vx + d.vy + d.vz);
}

/* The rotation that points along (x, y, z): heading vy = -atan2(x, z), pitch vx = atan2(y, |xz|) wrapped to 12 bits,
   no roll. */
void func_80014AE4(s32 x, s32 y, s32 z, Obj800138F0 *rot) {
    rot->unk2 = -ratan2(x, z);
    rot->unk0 = ratan2(y, SquareRoot0(x * x + z * z)) & 0xFFF;
    rot->unk4 = 0;
}

void func_80014B74(Obj800138F0 *arg0, Obj800138F0 *arg1, Obj800138F0 *arg2) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = arg1->unk0 - arg0->unk0;
    dz = arg1->unk4 - arg0->unk4;
    dy = arg1->unk2 - arg0->unk2;
    arg2->unk2 = -ratan2(dx, dz);
    arg2->unk0 = ratan2(dy, func_80014950(dx, dz)) & 0xFFF;
    arg2->unk4 = 0;
}

s32 func_80014C10(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg2 < arg0) {
        if (arg2 < arg0 - arg1) {
            return 0;
        }
    } else if (arg0 < arg2 - arg3) {
        return 0;
    }
    return 1;
}

/* Whether p is within reach of (x, y, z): |dx| and |dz| at most r, and unless y is 0xFFFF, p's height no more than
   down below y nor up above it; returns the horizontal distance (computed at 1/8 scale) if it is at most r, else -1.
   The y window's upper failure jumps to a label in the last test's `return -1`, so jump2 does not cross-jump it
   with the lower failure's copy, and reorg sends it to the epilogue with -1 in its delay slot, as retail. */
s32 func_80014C40(VECTOR *p, s32 x, s32 y, s32 z, s32 r, s32 up, s32 down) {
    s32 dx;
    s32 dz;
    s32 d;

    dx = p->vx - x;
    if (dx < -r || r < dx) {
        return -1;
    }
    dz = p->vz - z;
    if (dz < -r || r < dz) {
        return -1;
    }
    if (y != 0xFFFF) {
        if (p->vy < y) {
            if (p->vy >= y - down) {
                goto ok;
            }
            return -1;
        }
        if (y < p->vy - up) {
            goto fail;
        }
    }
ok:
    dx >>= 3;
    dz >>= 3;
    d = SquareRoot0(dx * dx + dz * dz) << 3;
    if (r < d) {
    fail:
        return -1;
    }
    return d;
}

s32 func_80014D30(s32 arg0) {
    s32 r;

    r = rand();
    return ((r + rand()) * arg0) >> 15;
}

s32 func_80014D78(s32 arg0) {
    return (rand() * arg0) >> 15;
}

s32 func_80014DAC(s32 arg0) {
    s32 r;

    r = rand();
    return ((r + rand() - 0x8000) * arg0) >> 15;
}

/* Picks an index at random by weight: n byte weights stride bytes apart, a draw of rand() * total / 0x8000, the first
   index whose running sum exceeds it (-1 if none, as for an empty table). */
s32 func_80014DFC(s32 n, u8 *w, s32 stride) {
    s32 i;
    s32 sum;
    s32 acc;
    s32 r;
    u8 *p;

    p = w;
    sum = 0;
    for (i = n - 1; i != -1; i--) {
        sum += *p;
        p += stride;
    }
    r = rand() * sum >> 15;
    p = w;
    acc = 0;
    for (i = 0; i < n; i++) {
        acc += *p;
        p += stride;
        if (r < acc) {
            return i;
        }
    }
    return -1;
}

s32 func_80014EC0(s32 arg0, s32 arg1, s32 arg2) {
    return (((arg1 - arg0) * arg2) >> 12) + arg0;
}

u16 func_80014ED8(s16 arg0, s16 arg1, s32 arg2) {
    s32 diff;

    diff = (arg1 - arg0) & 0xFFF;
    if (diff > 0x800) {
        diff -= 0x1000;
    }
    return (arg0 + ((diff * arg2) >> 12)) & 0xFFF;
}

/* a + (b - a) * t / 4096 on halfwords. The parameters stay s16, so each is extended at its use from an lhu (an s32
   local would be read with lh). b is the first parameter: the arguments are evaluated last to first, so p++ comes before b++. */
static inline s16 lerp_80014F18(s16 b, s16 a, s16 t) {
    return a + ((b - a) * t >> 12);
}

/* Blends nine halfwords: out[i] = a[i] + (b[i] - a[i]) * t / 4096. a is walked through a copy p, which gives the
   counter the lower register, as retail. */
void func_80014F18(s16 *a, s16 *b, s16 *out, s16 t) {
    s32 i;
    s16 *p;

    p = a;
    for (i = 8; i != -1; i--) {
        *out++ = lerp_80014F18(*b++, *p++, t);
    }
}

/* The ballistic aim solver: for a target dx away and dy up, gravity g and launch speed v, the discriminant d of the
   flight-time quadratic (-1 if negative), the two times t1, t2 from b +- sqrt(d), the earlier positive one (arg0 == 0)
   or the later, then *arg5 = SquareRoot0(t << 14) and *arg6 = the launch angle from ratan2. -1 if neither time is
   positive.
   The root reuses d (`d = SquareRoot0(d << 4) << 2;`): with d set twice, the root is not tied to the call's v0 and d
   keeps a0, as retail; a separate r is either tied to v0 or, split in two statements, left live from the block start. */
s32 func_80014F78(s32 arg0, s32 dx, s32 dy, s32 g, s32 v, s32 *arg5, s32 *arg6) {
    s32 v2;
    s32 g2;
    s32 q;
    s32 d;
    s32 b;
    s32 t1;
    s32 t2;
    s32 t;
    s32 s;

    v2 = v * v;
    g2 = g * g;
    q = v2 >> 6;
    d = q * q - ((g2 * dx) >> 10) * (dx >> 2) - ((g * q) >> 3) * (dy >> 2);
    if (d < 0) {
        return -1;
    }
    d = SquareRoot0(d << 4) << 2;
    b = (v2 >> 2) - ((dy * g) >> 2);
    t1 = ((b + d) << 1) / g2;
    t2 = ((b - d) << 1) / g2;
    if (t1 <= 0 && t2 <= 0) {
        return -1;
    }
    if (arg0 == 0) {
        t = t2;
        if (t1 > 0 && t2 >= t1) {
            t = t1;
        }
    } else {
        t = t2;
        if (t1 >= t2) {
            t = t1;
        }
    }
    s = SquareRoot0(t << 14);
    *arg5 = s;
    {
        s32 x;

        x = ((dx << 14) / v) / s;
        *arg6 = -ratan2((((dy + g * t * 2) << 12) / (v >> 1)) / (s >> 1), x);
    }
    return 0;
}

s32 func_8001514C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s16 *arg9, s16 *arg10, s16 *arg11) {
    s32 sp20;
    s32 sp24;
    s32 ret;

    ret = func_80014F78(arg0, func_80014950(arg4 - arg1, arg6 - arg3), arg2 - arg5, arg7, arg8, &sp20, &sp24);
    if (ret == 0) {
        *arg10 = (arg8 * rcos(sp24)) >> 12;
        *arg11 = (arg8 * -rsin(sp24)) >> 12;
        *arg9 = sp20;
    }
    return ret;
}

/* Leads a shot from arg0 at speed arg2: the aim point starts at the target arg3 and is moved n times to where the
   target (velocity arg4) will be after the flight time to it; the aim point is left in arg5, the pitch and heading
   towards it (heading relative to arg1's, both wrapped to +-0x800) in arg6 when given, and the flight time returned. */
s32 func_80015258(SVECTOR *arg0, SVECTOR *arg1, s32 arg2, SVECTOR *arg3, SVECTOR *arg4, SVECTOR *arg5, SVECTOR *arg6, s32 n) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 t;

    *arg5 = *arg3;
    for (;;) {
        dx = arg5->vx - arg0->vx;
        dy = arg5->vy - arg0->vy;
        dz = arg5->vz - arg0->vz;
#ifdef AC_NATIVE
        {
            s32 dist = SquareRoot0(dx * dx + dy * dy + dz * dz);
            t = (arg2 == 0) ? ((dist >= 0) ? -1 : 1) : (dist / arg2);
        }
#else
        t = SquareRoot0(dx * dx + dy * dy + dz * dz) / arg2;
#endif
        if (--n == -1) {
            break;
        }
        arg5->vx = arg3->vx + arg4->vx * t;
        arg5->vy = arg3->vy + arg4->vy * t;
        arg5->vz = arg3->vz + arg4->vz * t;
    }
    if (arg6 != NULL) {
        func_80014AE4(dx, dy, dz, arg6);
        if (arg6->vx >= 0x800) {
            arg6->vx -= 0x1000;
        }
        arg6->vy = (arg6->vy - arg1->vy) & 0xFFF;
        if (arg6->vy >= 0x800) {
            arg6->vy -= 0x1000;
        }
    }
    return t;
}

/* The best of n elements of size bytes from arg0: an element replaces the best so far when cmp(best, element, arg4)
   is positive (the contact rankers of FDAT_202-204). The cursor is the parameter itself. */
void *func_80015440(u8 *arg0, s32 n, s32 size, s32 (*cmp)(void *, void *, void *), void *arg4) {
    u8 *best;

    best = arg0;
    for (n--; n != 0; n--) {
        arg0 += size;
        if (cmp(best, arg0, arg4) > 0) {
            best = arg0;
        }
    }
    return best;
}

s32 *func_800154D8(s32 *arg0, s32 *arg1, s32 arg2) {
    while (arg2--) {
        *arg0++ = *arg1++;
    }
    return arg1;
}

u16 *func_80015508(u16 *arg0, u16 *arg1, s32 arg2) {
    while (arg2--) {
        *arg0++ = *arg1++;
    }
    return arg1;
}

/* Fills n words from p with v; returns the end. */
s32 *func_80015538(s32 *p, s32 v, s32 n) {
    while (n--) {
        *p++ = v;
    }
    return p;
}

/* Fills n halfwords from p with v; returns the end. */
s16 *func_8001555C(s16 *p, s32 v, s32 n) {
    while (n--) {
        *p++ = v;
    }
    return p;
}

void func_80015580(Elem80015580 *arg0) {
    arg0->unk0 = 0;
    arg0->unk1 = 0;
    arg0++;
    if (arg0 == (Elem80015580 *)&D_8004A260) {
        arg0 -= 16;
    }
    D_8004A264 = arg0;
    if (arg0->unk0 != 0) {
        while (CdControl(0x16, arg0->unk2, 0) == 0) {
        }
    }
}

void func_800155F0(void) {
    CdReq e;
    Elem80015580 *p;
    Elem80015580 *q;
#ifdef AC_NATIVE
    Elem80015580 * __ptr32 *cur;
#else
    Elem80015580 **cur;
#endif
    s32 i;

    EnterCriticalSection();
    e = *(CdReq *)D_8004A264;
    p = D_80049FE0;
    i = 0;
    do {
        i++;
        p->unk0 = 0;
        p->unk1 = 0;
        p++;
    } while (i < 16);
    cur = &D_8004A260;
    q = (Elem80015580 *)cur - 16;
    D_8004A264 = q;
    *cur = q;
    if (e.cmd != 0) {
        e.cmd = 0x60;
        *(CdReq *)q = e;
        D_8004A260_q.w++;
    }
    ExitCriticalSection();
}

/* Steps the CD request at the read cursor D_8004A264 when the drive is ready: requests 0x10, 0x30 and 0x40 start their
   read (state 0, retried until CdRead takes it) or, once read (state 1), finish: 0x10 checks the sum of what arrived
   (func_80015B24) and seeks again on a mismatch, else calls back with the destination and moves on (func_80015580);
   0x30 and 0x40 call back with the request. Request 0x60 just moves on. Declared s32 with no return value: v0 stays
   live to the end, so reorg leaves the compare tree's delay slots empty as retail. Case 0x60 jumps to the 0x10 path's
   call, whose copy retail keeps. */
s32 func_80015710(void) {
    CdReq *e;

    e = (CdReq *)D_8004A264;
    switch (e->cmd) {
    case 0:
        break;
    case 0x10:
    case 0x30:
    case 0x40:
        switch (e->state) {
        case 0:
            while (CdRead(e->len, (u32 *)e->dst, 0x80) == 0) {
            }
            e->state = 1;
            break;
        case 1:
            if (e->cmd == 0x10) {
                if (func_80015B24((u32 *)e->dst, e->len) != 0) {
                    e->state = 0;
                    while (CdControl(0x16, e->pos2, 0) == 0) {
                    }
                    break;
                }
                if (e->cb != 0) {
#ifdef AC_PIE
                    ((void (*)(void *))Ac_FnFrom32((u32)e->cb))(Ps1_PtrFrom32((u32)e->dst));
#else
                    ((void (*)(s32))e->cb)(e->dst);
#endif
                }
            next:
                func_80015580((Elem80015580 *)e);
            } else if (e->cb != 0) {
#ifdef AC_PIE
                ((void (*)(CdReq *))Ac_FnFrom32((u32)e->cb))(e);
#else
                ((void (*)(CdReq *))e->cb)(e);
#endif
            }
            break;
        }
        break;
    case 0x60:
        goto next;
    }
#ifdef AC_NATIVE
    return 0;
#endif
}

void func_80015854(void) {
}

void func_8001585C(void) {
}

void func_80015864(void) {
}

s32 func_8001586C(u8 arg0) {
    return (arg0 >> 4) * 10 + (arg0 & 0xF);
}

s32 func_8001588C(u8 arg0) {
    return ((u8)(arg0 / 10) << 4) | (u8)(arg0 % 10);
}

s32 func_800158C8(Obj800158C8 *arg0) {
    s32 min;
    s32 sec;

    min = func_8001586C(arg0->unk0);
    sec = func_8001586C(arg0->unk1);
    return min * 4500 + sec * 75 + func_8001586C(arg0->unk2);
}

/* Sector number arg1 as a CD position at arg0: minute, second and sector in BCD (75 sectors a second, 4500 a minute),
   then a zero byte. The remainders are written with %=. */
void func_8001594C(Obj800158C8 *arg0, u32 arg1) {
    u32 m;
    u32 s;

    m = arg1 / 4500;
    arg0->unk0 = func_8001588C(m);
    arg1 %= 4500;
    s = arg1 / 75;
    arg0->unk1 = func_8001588C(s);
    arg1 %= 75;
    arg0->unk2 = func_8001588C(arg1);
    ((u8 *)arg0)[3] = 0;
}

void func_80015A08(Obj800158C8 *arg0, s32 arg1, Obj800158C8 *arg2) {
    func_8001594C(arg2, func_800158C8(arg0) + arg1);
}

/* Waits, outside a critical section, until the CD request queue is empty (the write and read cursors D_8004A260 and
   D_8004A264 meet with no request pending at the cursor), running func_800161F8 between checks. The cursors are
   compared through the struct view D_8004A260_q (one base register, read cursor first) and the pending flag read
   through the plain D_8004A264, which reloads it. */
void func_80015A48(void) {
    for (;;) {
        EnterCriticalSection();
        if (D_8004A260_q.r == D_8004A260_q.w && D_8004A264->unk0 == 0) {
            break;
        }
        ExitCriticalSection();
        func_800161F8();
    }
    ExitCriticalSection();
}

void func_80015AC8(u8 *arg0) {
    for (;;) {
        EnterCriticalSection();
        if (*arg0 == 0) {
            break;
        }
        ExitCriticalSection();
        func_800161F8();
    }
    ExitCriticalSection();
}

s32 func_80015B24(u32 *arg0, s32 arg1) {
    u32 sum;
    u32 *p;
    s32 i;
    s32 last;

    sum = 0x12345678;
    p = arg0;
    arg1 <<= 9;
    last = arg1 - 1;
    for (i = arg1 - 2; i != -1; i--) {
        sum += *p++;
    }
    return sum != arg0[last];
}

/* Queues a CD request of kind arg0 (the callers pass 0x10, a checked read) at the write cursor D_8004A260 once that
   slot is free: the position arg1 (twice), the destination arg3, the length arg2 in sectors (rounded up) and the
   callback arg4; the cursor wraps after 16 entries. When the queue was empty (the read cursor at this entry) the request
   is started at once with CdControl command 0x16 (seek) to arg1. The cursor is reached through a pointer to it (its
   address held across the call) and the advanced entry is a block-local. */
#ifdef AC_PIE
Elem80015580 *func_80015B78(s32 arg0, u8 *arg1, s32 arg2, s32 arg3, uptr arg4) {
#else
Elem80015580 *func_80015B78(s32 arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4) {
#endif
    Elem80015580 *e;
#ifdef AC_NATIVE
    Elem80015580 * __ptr32 *cur;
#else
    Elem80015580 **cur;
#endif
    cur = &D_8004A260;
    e = *cur;
    func_80015AC8(&e->unk0);
    EnterCriticalSection();
    e->unk0 = arg0;
    e->unk1 = 0;
    *(Blk4 *)e->unk2 = *(Blk4 *)arg1;
    *(Blk4 *)((u8 *)e + 6) = *(Blk4 *)e->unk2;
    *(s32 *)((u8 *)e + 0xC) = arg3;
    *(u32 *)((u8 *)e + 0x10) = (u32)(arg2 + 0x7FF) >> 11;
#ifdef AC_PIE
    *(u32 *)((u8 *)e + 0x14) = Ac_FnTo32((const void *)arg4);
#else
    *(s32 *)((u8 *)e + 0x14) = arg4;
#endif
    {
        Elem80015580 *n;

        n = *cur + 1;
        *cur = n;
        if (n == (Elem80015580 *)cur) {
            *cur = n - 16;
        }
    }
    if (D_8004A264 == e) {
        ExitCriticalSection();
        while (CdControl(0x16, arg1, 0) == 0) {
        }
        return e;
    }
    ExitCriticalSection();
    return e;
}

/* The size in bytes (2048 a sector) of file arg1 in CD directory arg0, from its sector table; when arg2 is given, the
   file's start position (minute, second, sector) is written there (func_80015A08 from the directory's base). */
s32 func_80015C9C(u16 arg0, u16 arg1, u8 *arg2) {
    Elem80015D80 *e;
    s32 start;

    e = &D_8004A2A4[arg0];
    start = e->unk0[arg1];
    if (arg2 != NULL) {
        func_80015A08(&e->unk4, start, (Obj800158C8 *)arg2);
    }
    return (e->unk0[arg1 + 1] - start) << 11;
}

void func_80015D28(u16 arg0, u16 arg1, s32 arg2, s32 arg3) {
    u8 loc[4];

    func_80015B78(0x10, loc, func_80015C9C(arg0, arg1, loc), arg2, arg3);
}

s32 func_80015D80(u16 arg0, u16 arg1) {
    u16 *tbl;
    s32 start;
    s32 end;

    tbl = D_8004A2A4[arg0].unk0;
    start = tbl[arg1];
    end = tbl[arg1 + 1];
    return (end - start) << 11;
}

void func_80015DC0(s32 arg0) {
}

void func_80015DC8(Obj80015E48 *arg0) {
    Obj80015E48 *p;
    u8 state;

    p = arg0;
    state = p->unk0;
    while (state != 0xFF) {
        if (state == 0) {
            p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
            if (p->unk0 != 0) {
                return;
            }
            arg0->unk4 += p->unk4 + sizeof(Obj80015E48);
        } else {
            p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
        }
        state = p->unk0;
    }
}

void func_80015E48(Obj80015E48 *arg0) {
    s32 *ptr;

    ptr = arg0->unk8;
    arg0->unk0 = 0;
    if (ptr != NULL) {
        *ptr = 0;
        arg0->unk8 = NULL;
    }
}

/* Finds room for size bytes in the heap at arg0: the first free block (state 0) big enough, else the first run of
   purgeable blocks (state 1) whose span is: those are released (func_80015E48) and merged into one free block
   (func_80015DC8), which is returned. NULL when neither exists. The run scan compares with a variable k = 1: a user
   variable set in conditional code is not moved out of the outer loop by loop.c, so the scan keeps its own 1 (retail's
   v1) instead of sharing the outer loop's hoisted one. */
Obj80015E48 *func_80015E68(Obj80015E48 *arg0, s32 arg1) {
    Obj80015E48 *p;
    Obj80015E48 *run;
    u8 state;
    s32 k;

    p = arg0;
    state = p->unk0;
    while (state != 0xFF) {
        if (state == 0 && (u32)p->unk4 >= (u32)arg1) {
            return p;
        }
        p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
        state = p->unk0;
    }
    p = arg0;
    while (p->unk0 != 0xFF) {
        if (p->unk0 == 1) {
            run = p;
            k = 1;
            do {
                p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
            } while (p->unk0 == k);
            if ((u32)((u8 *)p - (u8 *)run - sizeof(Obj80015E48)) >= (u32)arg1) {
                p = run;
                while (p->unk0 == 1) {
                    func_80015E48(p);
                    p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
                }
                func_80015DC8(run);
                return run;
            }
        } else {
            p = (Obj80015E48 *)((u8 *)p + (p->unk4 + sizeof(Obj80015E48)));
        }
    }
    return NULL;
}

void func_80015FB4(Obj80015E48 *arg0) {
    u8 state;

    state = arg0->unk0;
    while (state != 0xFF) {
        while (state == 3) {
            func_80015A48();
            state = arg0->unk0;
        }
        arg0 = (Obj80015E48 *)((u8 *)arg0 + (arg0->unk4 + sizeof(Obj80015E48)));
        state = arg0->unk0;
    }
}

/* Starts a heap of size bytes at arg0: one free block (state 0) over all of it but its header and the end marker,
   and the end marker (state 0xFF) in the last word. */
void func_8001604C(Obj80015E48 *arg0, s32 size) {
    arg0->unk0 = 0;
    arg0->unk4 = size - 0x14;
    size -= 4;
    ((u8 *)arg0)[size] = 0xFF;
}

Obj80015E48 *func_8001606C(Obj80015E48 *arg0, s32 arg1, s32 *arg2, s32 arg3) {
    Obj80015E48 *blk;
    Obj80015E48 *next;
    s32 size;
    s32 rest;
    s32 total;
    s32 avail;
    Obj80015E48 *data;

    size = (arg1 + 3) & ~3;
    blk = func_80015E68(arg0, size);
    if (blk == NULL) {
        return NULL;
    }
    total = blk->unk4;
    avail = total - sizeof(Obj80015E48);
    rest = avail - size;
    if (rest >= 0x810) {
        next = (Obj80015E48 *)((u8 *)blk + size) + 1;
        next->unk0 = 0;
        next->unk4 = rest;
        next->unk8 = NULL;
    } else {
        size = total;
    }
    blk->unk0 = 2;
    data = &blk[1];
    blk->unk4 = size;
    blk->unk8 = arg2;
    blk->unkC = arg3;
    if (arg2 != NULL) {
        *arg2 = (s32)data;
    }
    return data;
}

void func_80016114(Obj80015E48 *arg0) {
    func_80015E48(&arg0[-1]);
}

void func_80016134(Obj80015E48 *arg0, u8 arg1) {
    arg0[-1].unk0 = arg1;
}

u8 func_8001613C(Obj80015E48 *arg0) {
    return arg0[-1].unk0;
}

void func_80016148(Obj80015E48 *arg0, u8 arg1) {
    arg0[-1].unk1 = arg1;
}

u8 func_80016150(Obj80015E48 *arg0) {
    return arg0[-1].unk1;
}

void func_8001615C(Obj80015E48 *arg0, u16 arg1) {
    arg0[-1].unk2 = arg1;
}

u16 func_80016164(Obj80015E48 *arg0) {
    return arg0[-1].unk2;
}

u32 *func_80016170(s32 arg0) {
    return malloc2(arg0);
}

u32 *func_80016190(s32 arg0) {
    return malloc2((arg0 + 3) & ~3);
}

void func_800161B8(u32 *arg0) {
    free2(arg0);
}

void func_800161D8(u32 *arg0) {
    free2(arg0);
}

void func_800161F8(void) {
    DrawSync(0);
    VSync(0);
}

/* The vertical-blank callback: counts frames in D_80049F94 and calls the hook in D_80049F98 when one is set. */
void func_80016220(void) {
    D_80049F94++;
#ifdef AC_NATIVE
    Host_SioResetSpinTick();
#endif
    if (D_80049F98 != 0) {
#ifdef AC_PIE
        ((void (*)(void))Ac_FnFrom32(D_80049F98))();
#elif defined(AC_NATIVE)
        ((void (*)(void))(uptr)D_80049F98)();
#else
        ((void (*)(void))D_80049F98)();
#endif
    }
}

s32 func_80016278(s32 arg0) {
    volatile s32 *counter;

#ifdef AC_NATIVE
    {
        int ticks = Host_SioSpinTick();
        if (ticks > 0) {
            D_80049F94 += ticks;
        }
    }
#endif
    counter = &D_80049F94;
    return *counter - arg0;
}

s32 func_8001628C(void) {
    volatile s32 *counter;

#ifdef AC_NATIVE
    Host_SioResetSpinTick();
#endif
    counter = &D_80049F94;
    return *counter;
}

s32 func_800162A0(s32 arg0) {
    s32 diff;

#ifdef AC_NATIVE
    Host_SioPoll(1);
#endif
    diff = GetRCnt(0xF2000001) - arg0;
    if (diff < 0) {
        diff += 0x10000;
    }
    return diff;
}

/* Looks a file up on the disc (CdSearchFile) and stores its position. */
void func_800162E8(CdlLOCm *loc, char *name) {
    CdlFILEm file;

    CdSearchFile(&file, name);
    *loc = file.pos;
}

void func_80016328(Obj8001654C *arg0, u32 *arg1, s32 arg2) {
    s32 retry;
    s32 failed;
    s32 ret;

    func_80015A48();
    retry = 0;
    failed = 1;
    do {
        while (CdControl(2, (u8 *)arg0, 0) == 0) {
        }
        while (CdRead(arg2, arg1, 0x80) == 0) {
        }
        while ((ret = CdReadSync(1, 0)) > 0) {
        }
        if (ret == 0) {
            failed = 0;
            break;
        }
        retry++;
    } while (retry < 3);
    if (failed == 1) {
        func_80015DC0(1);
    }
}

/* The path prefix "\\GG\\" (5 bytes): a tentative definition, so maspsx reaches it through $gp (it is defined in
 * .sdata, where the original's literal was). */
#ifndef AC_NATIVE
char D_80039C8C[5] __attribute__((aligned(4)));
#endif

/* Loads a file from the disc's GG directory into a new buffer: builds the path from the prefix at D_80039C8C, the name
 * and ";1", looks it up (func_80015DC0(0) when it is missing), allocates its size rounded up to whole sectors
 * (func_80016190), reads it (func_80016328) and returns the buffer. The prefix copy is an inlined memcpy (one block
 * move: lw, lb through $gp), as the original's strcpy of a small literal was. */
u32 *func_800163F8(char *name) {
    char path[64];
    CdlFILEm file;
    u32 size;
    u32 *buf;
    char *p;
    CdlFILEm *f;

    memcpy(path, D_80039C8C, 5);
    p = path;
    strcat(p, name);
    strcat(p, D_80039C94);
    f = &file;
    if (CdSearchFile(f, p) == 0) {
        func_80015DC0(0);
    }
    size = (file.size + 0x7FF) & ~0x7FF;
    buf = func_80016190(size);
    func_80016328((Obj8001654C *)f, buf, size >> 11);
    return buf;
}

/* Reads a file from the disc's GG directory into buf: builds the path as func_800163F8 does, looks it up (func_80015DC0(0)
 * when it is missing) and reads size bytes of it, the whole file when size is 0, in whole sectors (func_80016328).
 * pad is never used: retail's frame has 8 more bytes after file. */
s32 func_800164A0(u32 *buf, char *name, s32 size) {
    char path[64];
    CdlFILEm file;
    s32 pad[2];
    char *p;
    CdlFILEm *f;

    memcpy(path, D_80039C8C, 5);
    p = path;
    strcat(p, name);
    strcat(p, D_80039C94);
    f = &file;
    if (CdSearchFile(f, p) == 0) {
        func_80015DC0(0);
    }
    if (size == 0) {
        size = file.size;
    }
    func_80016328((Obj8001654C *)f, buf, (u32)(size + 0x7FF) >> 11);
    return 0;
}

u32 *func_8001654C(Obj8001654C *arg0) {
    s32 size;
    u32 *buf;

    size = (arg0->unk4 + 0x7FF) & ~0x7FF;
    buf = func_80016190(size);
    func_80016328(arg0, buf, size >> 11);
    return buf;
}

void func_800165A8(u32 *arg0, Obj8001654C *arg1, s32 arg2) {
    if (arg2 == 0) {
        arg2 = arg1->unk4;
    }
    func_80016328(arg1, arg0, (u32)(arg2 + 0x7FF) >> 11);
}

void func_800165E4(u16 arg0, u16 arg1, u32 *arg2) {
    Obj8001654C loc;
    Elem80015D80 *e;
    u16 *tbl;
    s32 start;
    s32 n;

    e = &D_8004A2A4[arg0];
    tbl = e->unk0;
    start = tbl[arg1];
    n = tbl[arg1 + 1] - start;
    func_80015A08(&e->unk4, start, &loc.unk0);
    do {
        func_80016328(&loc, arg2, n);
    } while (func_80015B24(arg2, n) != 0);
}

/* Mounts a .T archive as directory id (func_800122A8 mounts RTIM, FDAT, the menu's and the parts' archives): finds the
 * disc file (the GG prefix, the name, ";1"; a printf when it is missing), keeps its position and size in
 * D_8004A2A4[id], reads its first sector into buf, then copies the archive's sector table (its first halfword
 * + 1 halfwords) to the work area at D_8004A394 and moves that on (a printf when it passes D_80048508). The count is read
 * through a cast (not in-struct, so it passes the store through e) and D_8004A394 again as D_8004A394_a[0] (in-struct,
 * so it stays behind that store), as retail. */
void func_80016678(u16 id, char *name) {
    u32 buf[0x210];
    CdlFILEm file;
    char path[64];
    Elem80015D80b *e;

    e = &((Elem80015D80b *)D_8004A2A4)[id];
    memcpy(path, D_80039C8C, 5);
    strcat(path, name);
    strcat(path, D_80039C94);
    if (CdSearchFile(&file, path) == 0) {
        printf("CdSearchFile error  FileName=%s\n", path);
    }
    e->loc = file.pos;
    e->size = file.size;
    func_800165A8(buf, (Obj8001654C *)&e->loc, 0x800);
    e->tbl = (u16 *)D_8004A394;
    D_8004A394 = D_8004A394_a[0] + (*(u16 *)buf * 2 + 2);
    if (D_8004A394 >= D_80048508) {
        printf("ERROR!!! over mxt_head_work  mxtid=%d  tsu=%d\n", id, *(u16 *)buf + 1);
    }
    func_80015508(e->tbl, (u16 *)buf + 1, *(u16 *)buf + 1);
#ifdef AC_NATIVE
    if (id == 2) {
        Host_PakBindFdatMount((unsigned char *)&e->loc, &e->size, e->tbl, (int)(*(u16 *)buf));
    } else if (id == 4) {
        Host_PakBindUiArchiveMount(1, "GG/MS/MENU_TIM.T", (unsigned char *)&e->loc, &e->size, e->tbl, (int)(*(u16 *)buf));
    } else if (id == 0x13) {
        Host_PakBindUiArchiveMount(2, "GG/MS/MIS.T", (unsigned char *)&e->loc, &e->size, e->tbl, (int)(*(u16 *)buf));
    } else if (id == 5) {
        Host_PakBindUiArchiveMount(3, "GG/MS/MENU_TMD.T", (unsigned char *)&e->loc, &e->size, e->tbl, (int)(*(u16 *)buf));
    }
#endif
}

void func_800167A8(void) {
    func_800309A8(2, 3, 0);
}

/* The system set-up: the vertical-blank event (func_80016220), root counter 1, the CD request ring (16 records after
 * D_80049F90's first 0x50 bytes, head and tail at its start), the three CD events (class 0xF0000003) and the two link
 * events (class 0xF000000B), the link driver (func_80030368) and its device "sio:" opened twice, for the link's write
 * (D_8004A288) and read (D_8004A284) descriptors, set to baud rate 0x1FA400 and character length 8 (func_800309A8), then
 * waits for the CD to take mode 0x80. The block's address held in q (stored through, then stepped after EnableEvent) and
 * the head written through pp keep retail's base registers; mode is a 16-byte buffer (the frame). */
void func_800167D0(void) {
    u8 mode[16];
    Elem80015580 *p;
#ifdef AC_NATIVE
    Elem80015580 * __ptr32 *pp;
#else
    Elem80015580 **pp;
#endif
    s32 *q;
    s32 ev;
    s32 i;

    EnterCriticalSection();
    D_80049F98 = 0;
    ev = OpenEvent(0xF2000003, 2, 0x1000, func_80016220);
    q = &D_80049F90;
    *q = ev;
    D_80049F94 = ev;
    EnableEvent(ev);
    p = (Elem80015580 *)(q + 20);
    SetRCnt(0xF2000001, 0xFFFF, 0x2000);
    StartRCnt(0xF2000001);
    D_80049FCC = 0;
    i = 0;
    do {
        i++;
        p->unk0 = 0;
        p->unk1 = 0;
        p++;
    } while (i < 16);
    pp = &D_8004A260;
    D_8004A264 = (Elem80015580 *)pp - 16;
    *pp = D_8004A264;
    D_80049FD0 = OpenEvent(0xF0000003, 0x8000, 0x1000, func_8001585C);
    D_80049FD4 = OpenEvent(0xF0000003, 0x20, 0x1000, func_80015710);
    D_80049FDC = OpenEvent(0xF0000003, 0x40, 0x1000, func_80015854);
    EnableEvent(D_80049FD0);
    EnableEvent(D_80049FD4);
    EnableEvent(D_80049FDC);
    D_8004A278 = OpenEvent(0xF000000B, 0x400, 0x2000, NULL);
    D_8004A27C = OpenEvent(0xF000000B, 0x8000, 0x1000, func_80015864);
    EnableEvent(D_8004A278);
    EnableEvent(D_8004A27C);
    func_80030368();
    D_8004A288 = open(D_80039C98, 2);
    D_8004A284 = open(D_80039C98, 0x8001);
    func_800309A8(1, 3, 0x1FA400);
    func_800309A8(1, 4, 8);
    ExitCriticalSection();
    D_8004A394 = D_80043508;
    mode[0] = 0x80;
    while (CdControl(0xE, mode, 0) == 0) {
    }
    VSync(0);
    VSync(3);
}

s32 func_80016A3C(Obj80016A3C *arg0) {
    if (arg0->unk0 == 0) {
        if ((arg0->unk1 & 0xF0) == 0x40) {
            return (u16)~((arg0->unk2 << 8) | arg0->unk3);
        }
        return 0;
    }
    return 0;
}

s32 func_80016A84(void) {
    s32 lo;

    lo = func_80016A3C(&D_8004A268[0]);
    return (lo & 0xFFFF) | (func_80016A3C(&D_8004A268[1]) << 16);
}

/* The sound set-up: finds the XA music, briefing and CPU voice files on the disc (their positions in D_80031784's
 * records; slot 2 is left alone), starts the sound library (table, tick mode, reverb off, CD audio in at full
 * volume), frees the 66 VAB slots, the 23 voice slots and the 4 sound requests, and sets the volumes to 0x7F.
 * D_80041BBA is written twice through pa, which keeps its address in a register as retail does. */
void func_80016ACC(void) {
    Elem8004C840 *v;
    Elem80016D64 *k;
    Elem80042A86 *r;
    s32 i;
    u8 *pa;

    func_800162E8(&D_80031784[0].loc, "\\GG\\BGM\\BGM00.XA;1");
    func_800162E8(&D_80031784[1].loc, "\\GG\\BGM\\BGM01.XA;1");
    func_800162E8(&D_80031784[3].loc, "\\GG\\BGM\\TALK00.XA;1");
    func_800162E8(&D_80031784[4].loc, "\\GG\\BGM\\TALK01.XA;1");
    func_800162E8(&D_80031784[5].loc, "\\GG\\BGM\\TALK02.XA;1");
    func_800162E8(&D_80031784[6].loc, "\\GG\\BGM\\TALK03.XA;1");
    func_800162E8(&D_80031784[7].loc, "\\GG\\BGM\\TALK04.XA;1");
    func_800162E8(&D_80031784[8].loc, "\\GG\\BGM\\TALK05.XA;1");
    func_800162E8(&D_80031784[9].loc, "\\GG\\BGM\\CPU00.XA;1");
    func_800162E8(&D_80031784[10].loc, "\\GG\\BGM\\CPU01.XA;1");
    func_800162E8(&D_80031784[11].loc, "\\GG\\BGM\\CPU02.XA;1");
    func_800162E8(&D_80031784[12].loc, "\\GG\\BGM\\CPU03.XA;1");
    func_800162E8(&D_80031784[13].loc, "\\GG\\BGM\\CPU10.XA;1");
    func_800162E8(&D_80031784[14].loc, "\\GG\\BGM\\CPU11.XA;1");
    func_800162E8(&D_80031784[15].loc, "\\GG\\BGM\\CPU12.XA;1");
    func_800162E8(&D_80031784[16].loc, "\\GG\\BGM\\CPU13.XA;1");
    func_800162E8(&D_80031784[17].loc, "\\GG\\BGM\\CPU20.XA;1");
    func_800162E8(&D_80031784[18].loc, "\\GG\\BGM\\CPU21.XA;1");
    func_800162E8(&D_80031784[19].loc, "\\GG\\BGM\\CPU22.XA;1");
    func_800162E8(&D_80031784[20].loc, "\\GG\\BGM\\CPU23.XA;1");
#ifdef AC_NATIVE
    {
#ifndef AC_PIE
        extern u16 D_80031764[][18];
#endif
        Host_PakBindXaTable(D_80031764);
    }
#endif
    SsInit();
    SsSetMVol(0, 0);
    SsSetTableSize(D_80041720, 1, 1);
    SsSetTickMode(1);
    SsStart2();
    SsUtSetReverbType(0);
    func_800228E4();
    SsUtSetReverbDepth(0, 0);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    SsUtAllKeyOff(0);
    v = D_80041BD0;
    for (i = 65; i != -1; i--) {
        v->unk0 = -1;
        v->unk4 = NULL;
        v++;
    }
    k = D_80041DE0;
    for (i = 22; i != -1; i--) {
        k->unk2 = -1;
        k++;
    }
    r = D_80042A86;
    for (i = 3; i != -1; i--) {
        r->id = -1;
        r++;
    }
    pa = &D_80041BBA;
    D_80041BBD = 0x7F;
    D_80041BBC = 0x7F;
    D_80041BBB = 0x7F;
    *pa = 0x7F;
    D_80041BB9 = 0x7F;
    D_80041BB8 = 0x7F;
    *pa = 0x7F;
    D_80041BBE = 0xFFFF;
    D_80041BC0 = 0;
}

void func_80016D64(void) {
    Elem80016D64 *p;
    s32 i;

    SsUtAllKeyOff(0);
    p = D_80041DE0;
    for (i = 22; i != -1; i--) {
        p->unk2 = -1;
        p->unk0 = 0;
        p++;
    }
}

void func_80016DA8(void) {
    Elem8004C840 *p;
    s32 i;

    SsUtAllKeyOff(0);
    p = D_80041BD0;
    for (i = 65; i != -1; i--) {
        if (p->unk0 != -1) {
            SsVabClose(p->unk0);
        }
        p++;
    }
}

/* The current player's record: a tentative definition, so maspsx reaches it through $gp (it is defined in .sdata). */
#ifndef AC_NATIVE
Obj80039D18 *D_80039D18;
#endif

/* Clears the current player's record up to 0x254 (0x12A halfwords), then clears bits 16 and 17 of its word at 0x254 and
 * sets bit 18. */
void func_80016E14(void) {
    func_8001555C((s16 *)D_80039D18, 0, 0x12A);
    D_80039D18->unk254 &= ~0x10000;
    D_80039D18->unk254 &= ~0x20000;
    D_80039D18->unk254 |= 0x40000;
}

/* Clears both player records (func_80016E14 on each of D_80040FA0's two, through D_80039D18). */
void func_80016E64(void) {
    Obj80039D18 *p;

    p = D_80040FA0;
    D_80039D18 = p;
    func_80016E14();
    p++;
    D_80039D18 = p;
    func_80016E14();
}

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _card_clear);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _bu_init);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _card_write);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _new_card);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitCARD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StartCARD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopCARD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitCARD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StartCARD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopCARD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _patch_card);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_800170F4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _patch_card2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80017190);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _ExitCard);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StSetRing);

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_800112C8);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdInit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_800172F4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001731C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80017344);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdStatus);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdLastCom);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdLastPos);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReset);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdFlush);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdSetDebug);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdComstr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdIntstr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReady);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdSyncCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReadyCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdControl);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdControlF);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdControlB);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdMix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdGetSector);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdDataCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdDataSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdIntToPos);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdPosToInt);

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_800112E8);
INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_8001142C);
INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_8001143C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", getintr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_sync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_ready);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_cw);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_vol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_flush);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_initvol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_initintr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_init);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_datasync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_getsector);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_set_test_parmnum);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", callback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdSearchFile);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _cmp);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_newmedia);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_searchdir);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CD_cachefile);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", cd_read);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80019B4C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", cb_read);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", cd_read_retry);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReadBreak);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdRead);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReadSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdReadCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CdRead2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StCdInterrupt2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StClearRing);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StUnSetRing);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001A2E0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StGetBackloc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StSetStream);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StFreeRing);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", init_ring_status);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StGetNext);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StSetMask);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StCdInterrupt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", mem2mem);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", dma_execute);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuRGetAllKeysStatus);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuGetAllKeysStatus);

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_80011788);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_init);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_writeByIO);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FiDMA);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_r_);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_t);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_write);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_read);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FsetRXX);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FsetRXXa);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FgetRXXa);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FsetPCR);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FsetDelayW);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FsetDelayR);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_FwaitFs);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SpuInit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuStart);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SpuDataCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsClose);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqClose);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSepClose);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsEnd);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsInit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsInit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001C3CC);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqOpen);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContBankChange);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContDataEntry);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContMainVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContPanpot);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001CD40);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContDamper);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContExternal);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContNrpn1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContNrpn2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContRpn1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContRpn2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsContResetAll);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsUtResolveADSR);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsUtBuildADSR);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr5);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr6);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr7);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr8);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr9);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr10);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr11);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr12);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr13);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr14);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001DDC0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetNrpnVabAttr16);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001DE0C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001DE30);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001DE54);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetPitchBend);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetControlChange);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsGetMetaEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsNoteOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSetProgramChange);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsReadDeltaValue);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsInitSoundSeq);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqPlay);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSepPlay);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", Snd_SetPlayMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetSerialAttr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetCommonAttr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetMVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetRVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetReverbDepth);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsStart);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsStart);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsStart2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsTrapIntrVSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSeqCalledTbyT_1per2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqCalledTbyT);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndCrescendo);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndDecrescendo);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndPause);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8001FB30);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSeqPlay);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSeqGetEof);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsGetSeqData);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndNextSep);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndReplay);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndStop);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqStop);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSepStop);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetSerialVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetTableSize);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSetTickMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndSetVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqSetVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSepSetVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsSeqGetVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsSndTempo);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtAllKeyOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtChangePitch);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtGetProgAtr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtGetVagAtr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtKeyOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtKeyOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtKeyOnV);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtKeyOffV);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetReverbDelay);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetReverbModeParam);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SpuIsInAllocateArea);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SpuIsInAllocateArea_);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_setReverbAttr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuClearReverbWorkArea);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetReverbDepth);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetReverbType);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtGetReverbType);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetReverb);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetReverbFeedback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_800228C4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_800228E4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetVagAtr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtGetDetVVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetDetVVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtGetVVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsUtSetVVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmAlloc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetNoiseVoice);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SpuSetAnyVoice);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmDoAllocate);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmDamperOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmDamperOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmFlush);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmInit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuInitMalloc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_setInTransfer);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_getInTransfer);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmKeyOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmKeyOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSeKeyOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSeKeyOff);

void KeyOnCheck(void) {
}

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", note2pitch);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", note2pitch2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", vmNoiseOn);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", vmNoiseOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmKeyOffNow);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmKeyOnNow);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmPBVoice);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmPitchBend);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSetSeqVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmGetSeqVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmGetSeqLVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmGetSeqRVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSeqKeyOff);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSelectToneAndVag);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmSetVol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _SsVmVSetUp);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabClose);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuFree);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _spu_gcSPU);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabOpenHead);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabOpenHeadSticky);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabFakeHead);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabOpenHeadWithMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuMalloc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabTransBody);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuRead);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetTransferStartAddr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuSetTransferMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabTransBodyPartly);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuWritePartly);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SsVabTransCompleted);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SpuIsTransferCompleted);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", __fixunsdfsi);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", rsin);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", sin_1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", rcos);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetFogNearFar);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80027294);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitGeom);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SquareRoot0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InvSquareRoot);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", VectorNormalS);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", VectorNormalSS);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_800274B0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MatrixNormal);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverage12);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverage0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverageShort12);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverageShort0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverageByte);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadAverageCol);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MulMatrix0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MulRotMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CompMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ApplyMatrixLV);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MulMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MulMatrix2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ApplyMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ApplyMatrixSV);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", TransMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ScaleMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetRotMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLightMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetColorMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTransMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetVertex0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetVertex1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetVertex2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetVertexTri);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetRGBfifo);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetIR123);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetIR0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSZfifo3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSZfifo4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSXSYfifo);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetRii);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetMAC123);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetData32);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDQA);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDQB);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetBackColor);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetFarColor);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetGeomOffset);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetGeomScreen);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LightColor);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DpqColorLight);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DpqColor3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", Intpl);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", Square12);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", Square0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", AverageZ3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", AverageZ4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", OuterProduct12);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", OuterProduct0);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", Lzc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", RotTrans);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", RotMatrix);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", RotMatrixYXZ);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ratan2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _patch_gte);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80028D54);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", VSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", v_wait);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ResetCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InterruptCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DMACallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", VSyncCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", VSyncCallbacks);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", RestartCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CheckCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetIntrMask);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetIntrMask);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", startIntr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", trapIntr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", setIntr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", stopIntr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", restartIntr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8002964C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", startIntrVSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", trapIntrVSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", setIntrVSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80029774);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", startIntrDMA);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", trapIntrDMA);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", setIntrDMA);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_80029A1C);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetVideoMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetVideoMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitHeap);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", FlushCache);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _96_remove);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DeliverEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", OpenEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", WaitEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", TestEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", EnableEvent);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ReturnFromException);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ResetEntryInt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", HookEntryInt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", EnterCriticalSection);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ExitCriticalSection);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", open);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ChangeClearPAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ChangeClearRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StartRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ResetRCnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetInitPadFlag);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ReadInitPadFlag);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", PAD_init);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitPAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StartPAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopPAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPatchPad);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", RemovePatchPad);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _Pad1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _IsVSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitPAD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StartPAD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StopPAD2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", PAD_init2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SysEnqIntRP);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SysDeqIntRP);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", EnablePAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DesablePAD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _patch_pad);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", InitHeap2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", malloc2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _ExpAndAlloc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", free2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", exit);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", puts);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", setjmp);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", strcat);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", strcmp);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", strncmp);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8002A480);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8002A490);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", rand);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", printf);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadTPage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadClut);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadClut2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDefDrawEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDefDispEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDumpFnt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", FntLoad);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", FntOpen);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", FntFlush);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", FntPrint);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", strlen);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetTPage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetClut);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DumpTPage);

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_800119CC);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DumpClut);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", NextPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", IsEndPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", AddPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", AddPrims);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", CatPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", TermPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSemiTrans);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetShadeTex);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyF3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyFT3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyG3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyGT3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyF4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyFT4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyG4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPolyGT4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSprt8);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSprt16);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetSprt);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTile1);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTile8);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTile16);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTile);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineF2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineG2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineF3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineG3);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineF4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetLineG4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawTPage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawMove);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawLoad);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MargePrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DumpDrawEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DumpDispEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ResetGraph);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetGraphReverse);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetGraphDebug);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetGraphQueue);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetGraphType);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetGraphDebug);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DrawSyncCallback);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDispMask);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DrawSync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", checkRECT);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ClearImage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ClearImage2);

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_80011BC4);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", LoadImage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", StoreImage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", MoveImage);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ClearOTag);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ClearOTagR);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DrawPrim);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DrawOTag);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", PutDrawEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DrawOTagEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetDrawEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", PutDispEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetDispEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GetODE);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetTexWindow);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawArea);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawOffset);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetPriority);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawMode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawEnv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", SetDrawEnv2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_mode);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_cs);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_ce);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_ofs);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_tw);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_dx);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _status);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _otc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _clr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _dws);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _drs);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _ctl);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _getctl);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _cwb);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _cwc);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _param);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _addque);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _addque2);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _exeque);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _reset);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _sync);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", set_alarm);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_alarm);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", _version);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", func_8002EB90);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", GPU_cw);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", OpenTIM);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ReadTIM);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", OpenTMD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", ReadTMD);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_tim_addr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", get_tmd_addr);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", unpack_packet);

void func_80030368(void) {
#ifndef AC_NATIVE
    EnterCriticalSection();
    AddDrv(&D_80039C0C);
    ExitCriticalSection();
#endif
}

void func_800303A0(void) {
    EnterCriticalSection();
    DelDrv(&D_80011E14);
    FlushCache();
    ExitCriticalSection();
}

void func_800303E0(void) {
}

/* Starts a receive over the link (the device's non-blocking read): when no receive is pending, records the buffer and
   length, marks the receive busy, enables the port's receive interrupt (0x800 in its control) and raises RTS (0x20).
   Returns 0, or -1 when a receive is in progress. */
s32 func_800303E8(s32 arg0, s32 arg1) {
    volatile SioPort *s;

    if (D_8004081C[0] != 0) {
        return -1;
    }
    D_80040824 = arg1;
    D_80040820 = arg0;
    s = D_80039BD4;
    D_8004081C[0] = 1;
    s->ctrl |= 0x800;
    s->ctrl |= 0x20;
    return 0;
}

/* The link's blocking receive: reads arg1 bytes into arg0 with RTS raised, waiting for RX ready (status 2) before each byte
   and toggling DTR (0x2 in the control) after every D_80039C04[character length] bytes. A receive error (0x38 of the
   status) resets the port with its saved mode and baud and raises the link event (0xF000000B, 0x8000); a 0 from the poll
   callback D_80040808 (1, count) raises (0xF000000B, 0x100). Returns the bytes received, or -1 when a receive is pending.
   The early returns repeat the final one only in the error path (more uses of arg1, which retail ranks above lim), and
   the port pointer before the loop is a variable of its own. */
s32 func_80030448(s32 arg0, s32 arg1) {
    s32 k;
    s32 n;
    s32 lim;
    volatile SioPort *s;
    volatile SioPort *p;
    u16 ctrl;

    k = 0;
    if (D_8004081C_s.busy != 0) {
        return -1;
    }
    lim = D_80039C04[(D_80040802_a[0] & 0x300) >> 8];
    p = D_80039BD4;
    D_8004081C_s.len = arg1;
    D_8004081C_s.buf = (u8 *)arg0;
    D_8004081C_s.busy = 0;
    p->ctrl |= 0x20;
    n = 0;
    while (D_8004081C_s.len != 0) {
        s = D_80039BD4;
        if (s->stat & 0x38) {
            ctrl = s->ctrl;
            s->ctrl = 0x50;
            s->mode = D_80040800_a[0];
            s->baud = D_80040806;
            s->ctrl |= 0x10;
            s->ctrl = ctrl;
            s->ctrl &= ~0x20;
            DeliverEvent(0xF000000B, 0x8000);
            return arg1 - D_8004081C_s.len;
        }
        if (!(s->stat & 2)) {
            do {
                if (D_80040808 != 0 && D_80040808(1, k++) == 0) {
                    D_80039BD4->ctrl &= ~0x20;
                    DeliverEvent(0xF000000B, 0x100);
                    goto end;
                }
            } while (!(D_80039BD4->stat & 2));
        }
        {
            volatile SioPort *t = D_80039BD4;
            *(u8 *)D_80040820 = t->data;
        }
        D_8004081C_s.buf++;
        D_8004081C_s.len--;
        n++;
        if (n == lim) {
            D_80039BD4->ctrl ^= 2;
            n = 0;
        }
    }
    D_80039BD4->ctrl &= ~0x20;
end:
    return arg1 - D_8004081C_s.len;
}

/* Starts a send over the link (the device's non-blocking write): when no send is pending, records the buffer and length,
   marks the send busy, keeps the port's DSR bit (0x80 of its status) and enables the transmit interrupt (0x400 in its
   control). Returns 0, or -1 when a send is in progress. */
s32 func_800306C8(s32 arg0, s32 arg1) {
    volatile SioPort *s;

    if (D_8004080C[0] != 0) {
        return -1;
    }
    D_80040814 = arg1;
    D_80040810 = arg0;
    s = D_80039BD4;
    D_8004080C[0] = 1;
    D_80040818 = s->stat & 0x80;
    s->ctrl |= 0x400;
    return 0;
}

/* The link's blocking send: writes arg1 bytes from arg0 to the serial port, waiting for TX ready (status 5) before each
   byte and, after every D_80039C04[character length] bytes, for the DSR level to change. While waiting it calls the poll
   callback D_80040808 (2, count); a 0 from it raises the link event (0xF000000B, 0x100) and stops. Returns the bytes
   sent, or -1 when a send is already pending. The send block is read as the struct D_8004080C_s (its members by base
   register in the loop, as retail), except the buffer read for the byte, a plain scalar copied to a pointer first so the
   port pointer is read after it. */
s32 func_8003072C(s32 arg0, s32 arg1) {
    s32 k;
    s32 n;
    s32 lim;
    u8 *p;

    k = 0;
    if (D_8004080C_s.busy != 0) {
        return -1;
    }
    lim = D_80039C04[(D_80040802_a[0] & 0x300) >> 8];
    D_8004080C_s.len = arg1;
    D_8004080C_s.buf = (u8 *)arg0;
    n = 0;
    while (D_8004080C_s.len != 0) {
        while ((D_80039BD4->stat & 5) != 5) {
            if (D_80040808 != 0 && D_80040808(2, k++) == 0) {
                DeliverEvent(0xF000000B, 0x100);
                goto end;
            }
        }
        if (n == 0) {
            D_80040818 = D_80039BD4->stat & 0x80;
        }
        p = (u8 *)D_80040810;
        D_80039BD4->data = *p;
        D_8004080C_s.buf++;
        D_8004080C_s.len--;
        n++;
        if (n == lim) {
            while ((D_80039BD4->stat & 0x80) == D_8004080C_s.dsr) {
                if (D_80040808 != 0 && D_80040808(2, k++) == 0) {
                    DeliverEvent(0xF000000B, 0x100);
                    return arg1 - D_8004080C_s.len - 1;
                }
            }
            n = 0;
        }
    }
end:
    return arg1 - D_8004080C_s.len;
}

INCLUDE_RODATA("asm/USA/main/nonmatchings/1664", D_80011E14);

/* The link driver's control call (Psy-Q's _sio_control: command, subcommand, argument). Command 0 reads the status,
   the DTR/RTS state, the mode, the baud rate (0x1FA400 / divisor), a constant 1, a transfer's bytes left (arg2: 0 send,
   1 receive) or whether it is busy; 1 sets DTR/RTS (bits 0 and 1 of arg2) through the port-shaped shadow D_800407F8_s,
   the mode, the baud rate (-1 unless it divides 0x1FA400) or the character length (D_80039BF0); 2 resets the port,
   acknowledges it, or cancels the send or the receive; 3 sets RTS or reads CTS (0x100 of the status; DSR is 0x80, as
   in func_800306C8); 4 swaps the poll callback and returns the old one; 5 calls ResetGraph(5). The arguments are unsigned (divu, sltiu, and an equality-only compare tree), and
   its divisions carry the assembler's checks (UNIT_EXPAND_DIV in build_ac.py). In the DTR/RTS case retail keeps the
   shadow's address in a register to a store at the join: the code-less boundary `(u8)v & 0x100` resets both the
   pointer and b's copy, so CSE forgets them at the join; the copy then outranks b and the pointer in global alloc. */
#ifdef AC_NATIVE
intptr_t func_800309A8(u32 arg0, u32 arg1, uptr arg2) {
    return Host_SioControl(arg0, arg1, arg2);
}
#else
s32 func_800309A8(u32 arg0, u32 arg1, u32 arg2) {
    s32 r;
    s32 v;
    volatile SioPort *sh;
    s32 b;
    s32 q;
    s32 x;
    s32 c;

    r = 0;
    switch (arg0) {
    case 0:
        switch (arg1) {
        case 0:
            r = D_80039BD4->stat;
            break;
        case 1:
            r = (D_80039BD4->ctrl >> 1) & 1;
            if (D_80039BD4->ctrl & 0x20) {
                r |= 2;
            }
            break;
        case 2:
            r = D_80040800_a[0];
            break;
        case 3:
            r = 0x1FA400 / D_80040806_a[0];
            break;
        case 4:
            r = 1;
            break;
        case 5:
            if (arg2 == 0) {
                r = *(volatile s32 *)&D_80040814;
                break;
            }
            r = *(volatile s32 *)&D_80040824;
            break;
        case 6:
            r = *(arg2 == 0 ? D_8004080C : D_8004081C) != 0;
            break;
        }
        break;
    case 1:
        JTBL_PAD();
        switch (arg1) {
        case 0:
            break;
        case 1:
            sh = &D_800407F8_s;
            D_80040802 = D_80039BD4->ctrl & ~0x22;
            b = (arg2 & 1) << 1;
            v = D_80040802;
            c = b;
            if ((u8)v & 0x100) {
                sh = 0;
                c = 0;
            }
            if (arg2 & 2) {
                x = v | 0x20;
                x |= b;
            } else {
                x = v | c;
            }
            sh->ctrl = x;
            D_80039BD4->ctrl = D_80040802_a[0];
            break;
        case 2:
            D_80040800 = arg2;
            D_80039BD4->mode = D_80040800;
            break;
        case 3:
            q = 0x1FA400 / arg2;
            if (0x1FA400 % arg2 != 0) {
                r = -1;
                break;
            }
            D_80040806 = q;
            D_80039BD4->baud = D_80040806;
            D_80039BD4->ctrl |= 0x10;
            break;
        case 4:
            if (arg2 == 0 || arg2 >= 9) {
                break;
            }
            r = D_80039BF0[arg2];
            if (r < 0) {
                break;
            }
            D_80040802 &= ~0x300;
            D_80040802 |= r;
            D_80039BD4->ctrl = D_80040802;
            break;
        }
        break;
    case 2:
        switch (arg1) {
        case 0:
            EnterCriticalSection();
            D_80039BD4->ctrl |= 0x50;
            D_80039BD4->mode = D_80040800_a[0];
            D_80039BD4->ctrl = D_80040802;
            D_80039BD4->baud = D_80040806;
            D_80039BD4->ctrl |= 0x10;
            r = 0;
            ExitCriticalSection();
            break;
        case 1:
            D_80039BD4->ctrl |= 0x10;
            r = 0;
            break;
        case 2:
            EnterCriticalSection();
            D_80039BD4->ctrl &= ~0x400;
            D_8004080C[0] = 0;
            D_80040814 = 0;
            ExitCriticalSection();
            break;
        case 3:
            EnterCriticalSection();
            D_80039BD4->ctrl &= ~0x820;
            D_8004081C[0] = 0;
            D_80040824 = 0;
            ExitCriticalSection();
            break;
        }
        break;
    case 3:
        switch (arg1) {
        case 0:
            if (arg2 != 0) {
                D_80039BD4->ctrl |= 0x20;
            } else {
                D_80039BD4->ctrl &= ~0x20;
            }
            break;
        case 1:
            if (D_80039BD4->stat & 0x100) {
                r = 1;
            }
            break;
        }
        break;
    case 4:
        if (arg1 == 0) {
#ifdef AC_PIE
            r = (intptr_t)Ac_FnFrom32((u32)D_80040808_a[0]);
            D_80040808_a[0] = (s32)Ac_FnTo32((const void *)arg2);
#else
            r = D_80040808_a[0];
            D_80040808_a[0] = arg2;
#endif
        }
        break;
    case 5:
        if (arg1 == 0) {
            ResetGraph(5);
        }
        break;
    }
    return r;
}
#endif

/* The link driver's interrupt test (the first function of its node in D_80039BDC): returns 0 unless the serial
   interrupt (0x100) is both raised and enabled in the interrupt status and mask words at D_80039BEC. With it, and a
   send busy (D_8004080C[0]) while the port is ready to transmit (bit 0 of its status), turns the transmit interrupt
   off (0x400 of the control). Returns 1 when the interrupt is the link's. */
s32 func_80030EBC(void) {
    volatile SioPort *s;

    if (!(D_80039BEC->now & D_80039BEC->mask & 0x100)) {
        return 0;
    }
    if (D_8004080C[0] != 0) {
        s = D_80039BD4;
        if (s->stat & 1) {
            s->ctrl &= ~0x400;
        }
    }
    return 1;
}

/* The link driver's interrupt handler (its node in D_80039BDC with func_80030EBC): acknowledges the serial interrupt; on
   a receive error (0x38 of the status) drops the receive, resets the port and raises (0xF000000B, 0x8000); otherwise
   stores the D_80039C04[character length] bytes that arrived (by bytes, or by words through D_80039BD8), raising
   (0xF000000B, 0x400) when the receive is complete and toggling DTR, then sends the next byte when the DSR level has
   changed (0x800 when the send is complete), and acknowledges the port (0x10). D_80039BD4 is a plain pointer variable:
   volatile, its read could not pass the volatile store of the send's length the way retail's does. */
s32 func_80030F38(void) {
    volatile SioPort *s;
    volatile SioPort *t;
    Pad80039BEC *ic;
    s32 n;
    u16 ctrl;

    ic = D_80039BEC;
    if (ic->now & 0x100) {
        ic->now = ~0x100;
    }
    s = D_80039BD4;
    if (s->stat & 0x38) {
        s->ctrl &= ~0x820;
        D_80040824 = 0;
        D_8004081C[0] = 0;
        ctrl = s->ctrl;
        s->ctrl = 0x50;
        s->mode = D_80040800_a[0];
        s->baud = D_80040806;
        s->ctrl |= 0x10;
        DeliverEvent(0xF000000B, 0x8000);
        return 0;
    }
    if (D_8004081C[0] != 0 && D_80040824 != 0 && (s->stat & 2)) {
        n = D_80039C04[(D_80040802_a[0] & 0x300) >> 8];
        switch (n) {
        case 1:
            *(u8 *)D_80040820 = s->data;
            break;
        case 2:
            ((u8 *)D_80040820)[0] = s->data;
            t = D_80039BD4;
            ((u8 *)D_80040820)[1] = t->data;
            break;
        case 4:
            *(u32 *)D_80040820 = *D_80039BD8;
            break;
        case 8:
            ((u32 *)D_80040820)[0] = *D_80039BD8;
            ((u32 *)D_80040820)[1] = *D_80039BD8;
            break;
        }
        D_80040820 += n;
        D_80040824 -= n;
        if (D_80040824 == 0) {
            volatile SioPort *r = D_80039BD4;
            D_8004081C_v = 0;
            r->ctrl &= ~0x820;
            DeliverEvent(0xF000000B, 0x400);
        }
        D_80039BD4->ctrl ^= 2;
    }
    if (D_8004080C_s.busy != 0) {
        volatile SioPort *u = D_80039BD4;
        if (u->stat & 1) {
            if ((u->stat & 0x80) == D_8004080C_s.dsr) {
                if (D_8004080C_s.len == 0) {
                    D_8004080C_s.busy = 0;
                    DeliverEvent(0xF000000B, 0x800);
                } else {
                    D_8004080C_s.dsr ^= 0x80;
                    u->data = *(u8 *)D_80040810;
                    D_80040810++;
                    D_8004080C_s.len--;
                    D_80039BD4->ctrl |= 0x400;
                }
            }
        }
    }
    D_80039BD4->ctrl |= 0x10;
    return 0;
}

/* Opens the link: sets the port's saved mode (0xCE), baud divisor (0xD8) and control (5), resets the port, installs the
   driver's interrupt handler, unmasks the serial interrupt (0x100) and clears both transfers. D_80040802 is read here
   as a plain variable (stores by `lui $at`), and as the array D_80040802_a where retail keeps its address in a register;
   D_80040808 is not volatile, so its clear may pass the volatile reload of D_80040820. */
s32 func_800312D0(void) {
    volatile SioPort *s;

    s = D_80039BD4;
    D_80040802 = 5;
    D_80040800 = 0xCE;
    D_80040806 = 0xD8;
    s->ctrl = 0x50;
    s->mode = D_80040800;
    s->baud = D_80040806;
    s->ctrl |= 0x10;
    s->ctrl = D_80040802;
    SysDeqIntRP(3, D_80039BDC);
    SysEnqIntRP(3, D_80039BDC);
    D_80039BEC->mask |= 0x100;
    D_8004080C[0] = D_8004081C[0] = 0;
    D_80040810 = D_80040820 = 0;
    D_80040808 = 0;
    D_80040814 = D_80040824 = 0;
    return 0;
}

Obj80077854 *func_800313F0(void) {
    return NULL;
}

Obj80077854 *func_800313F8(void) {
    return NULL;
}

/* Closes the link driver: masks the serial interrupts (0x100 of the interrupt mask), resets the port's control (0x50, then
   the saved control word D_80040802), removes its interrupt handler and clears both transfers' flags and lengths. */
s32 func_80031400(void) {
    volatile SioPort *s;

    D_80039BEC->mask &= ~0x100;
    s = D_80039BD4;
    s->ctrl |= 0x50;
    s->ctrl = D_80040802_a[0];
    SysDeqIntRP(3, D_80039BDC);
    D_8004080C[0] = D_8004081C[0] = 0;
    D_80040814 = D_80040824 = 0;
    return 0;
}

/* The link device's read/write handler (the kernel's iob, arg1 1 for a read, 2 for a write). A non-blocking request
   (0x8000 in flags) starts the transfer and fails with EBUSY (0x10) when one is pending; a blocking one runs it and
   sets EIO (5) on a negative result; any other request fails with EINVAL (0x16). Each case ends in its own returns and
   the EINVAL return comes last: cross-jumping then merges the error stores into that final tail, and no busy path jumps
   into another case's block (a shared `goto fail` leaves a label that stops reorg filling case 1's branch). */
s32 func_800314A0(Iob800314A0 *arg0, s32 arg1) {
    s32 r;

    arg0->err = 0;
    if (arg1 == 1) {
        if (arg0->flags & 0x8000) {
            if (func_800303E8(arg0->buf, arg0->size) != 0) {
                arg0->err = 0x10;
                return -1;
            }
            return 0;
        }
        r = func_80030448(arg0->buf, arg0->size);
        if (r < 0) {
            arg0->err = 5;
        }
        return r;
    }
    if (arg1 == 2) {
        if (arg0->flags & 0x8000) {
            if (func_800306C8(arg0->buf, arg0->size) != 0) {
                arg0->err = 0x10;
                return -1;
            }
            return 0;
        }
        r = func_8003072C(arg0->buf, arg0->size);
        if (r < 0) {
            arg0->err = 5;
        }
        return r;
    }
    arg0->err = 0x16;
    return -1;
}

Obj80077854 *func_8003158C(void) {
    return NULL;
}

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", AddDrv);

INCLUDE_ASM("asm/USA/main/nonmatchings/1664", DelDrv);
