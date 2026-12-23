#include <stdio.h>

#include "common.h"
#include "main.h"
#include "host/host.h"
#include "psyq/ps1mem.h"

/* Native 64-bit pointer globals that must not alias inside Ps1_Ram. */
u32 *D_800112C8;
u8 *D_8004A394;
Elem80015D80 D_8004A2A4[32];
volatile uptr D_80049F98;
Elem80015580 D_80049FE0[16];
CdQueue D_8004A260_q;
Elem8004C840 D_80041BD0[66];

/* Dummy MMIO targets for PS1 SIO and interrupt controller registers. */
static volatile SioPort g_sio_mmio;
static volatile u32 g_sio_word_mmio;
static Pad80039BEC g_irq_mmio;
volatile SioPort *D_80039BD4 = &g_sio_mmio;
volatile u32 *D_80039BD8 = &g_sio_word_mmio;
Pad80039BEC *D_80039BEC = &g_irq_mmio;

_Static_assert(sizeof(Elem80015D80) == sizeof(Elem80015D80b), "Elem80015D80 layout mismatch");

/* PsyQ libc memset alias called by AC1 main (func_80011F28). */
void *func_8002A490(void *dst, int val, unsigned int n) {
    return memset(dst, val, n);
}

/* Stub for SIO open() in func_800167D0 (link cable unused in single-player boot). */
int psyq_open(const char *path, int flags) {
    (void)path; (void)flags;
    return -1;
}

/* Milestone 1A-2b stub for FDAT_201's entry point (func_8009B414).
 * Once main finishes mounting COM\RTIM.T, COM\FDAT.T, and all 16 MS\*.T archives and
 * loading FDAT_201 into Ps1_Ram + 0x4ADA0, it calls func_8009B414().
 * Here we pump Host_VBlank() so the pulsing loading screen (func_80012048) runs cleanly. */
void func_8009B414(void) {
    printf("[ac1] main boot complete! Mounted archives & loaded FDAT_201; reached func_8009B414.\n");
    fflush(stdout);
    for (;;) {
        Host_VBlank();
    }
}
