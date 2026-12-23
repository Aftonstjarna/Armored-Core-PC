#include <stdio.h>
#include <string.h>

#include "common.h"
#include "main.h"
#include "psyq/libapi.h"

_Static_assert(sizeof(Elem80015D80) == 12, "Elem80015D80 must match PS1 size (12)");
_Static_assert(sizeof(Elem80015D80) == sizeof(Elem80015D80b), "Elem80015D80 layout mismatch");
_Static_assert(sizeof(Elem8004C840) == 8, "Elem8004C840 must match PS1 size (8)");
_Static_assert(sizeof(Elem80015580) == 0x28, "Elem80015580 must match PS1 size (0x28)");
_Static_assert(sizeof(CdQueue) == 8, "CdQueue must match PS1 size (8)");

/* PsyQ libc wrappers called by AC1 main and overlays. */
void *func_8002A490(void *dst, int val, unsigned int n) {
    return memset(dst, val, n);
}

char *func_8002A470(char *dst, char *src) {
    return strcpy(dst, src);
}

/* Stub for SIO / memory-card open() so libc open() is never shadowed. */
int psyq_open(const char *path, int flags) {
    (void)path; (void)flags;
    return -1;
}

/* BIOS / card helpers in main called by FDAT_201. */
s32 func_80029AD0(s32 ev) {
    return TestEvent(ev);
}

s32 func_80029B70(s32 fd, u8 *buf, s32 len) {
    (void)fd; (void)buf; (void)len;
    return -1;
}

s32 func_80029B80(s32 fd, const u8 *buf, s32 len) {
    (void)fd; (void)buf; (void)len;
    return -1;
}

void func_80029B90(s32 fd) {
    (void)fd;
}

s32 func_80029BA0(char *dev) {
    (void)dev;
    return 0;
}

void *func_80029BB0(char *name, void *dir) {
    (void)name; (void)dir;
    return NULL;
}

void *func_80029BC0(void *dir) {
    (void)dir;
    return NULL;
}

/* _card_info: report no card inserted (event spec 0x100 -> func_80068828 returns 2). */
void func_80016EE8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 0x100);
}

/* _card_load: report no card inserted (event spec 0x100). */
void func_80016EF8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 0x100);
}

/* Mode overlays FDAT_202..204 are not yet compiled (Milestone 1C). */
s32 Ac1_RunModeOverlay(s32 mode) {
    printf("[ac1] mode overlay %d (mission 0x%02X) not yet compiled (Milestone 1C); returning to menu\n",
           mode, (unsigned)D_800411F8);
    fflush(stdout);
    return 0;
}
