#ifndef FDAT166_H
#define FDAT166_H

#include "common.h"

#ifdef AC_NATIVE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psyq_open(const char *path, int flags);
#define open psyq_open
#define D_8004A260_a (&D_8004A260)
#endif

/* @types */
typedef struct Sub801C5550 {
    void (* __ptr32 unk0)();
    void (* __ptr32 unk4)();
} Sub801C5550;

typedef struct Obj801B82DC {
    u8 _pad0[0x14];
    Sub801C5550 * __ptr32 unk14;
} Obj801B82DC;

/* @externs */
Sub801C5550 *func_80072834(s32 arg0);
void func_801C86CC();

/* @externs: GTE render paths (fork) */
extern MsnGame D_80040FA0[];
extern u16 D_801AB68A;

#endif /* FDAT166_H */
