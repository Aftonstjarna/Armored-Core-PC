#include "psyq_types.h"
#include "ps1mem.h"

/* PS1 main RAM (2 MB), low-window heap (2 MB), and scratchpad.
 * Keeping Ps1_Ram and Ps1_Heap in one 16 MB-aligned nobits section guarantees that all 24-bit
 * GPU OT packet links stay in the same 16 MB window regardless of executable/overlay growth. */
u_char Ps1_Ram[PS1_RAM_SIZE] __attribute__((section(".bss.ps1arena"), aligned(0x1000000)));
u_char Ps1_Heap[PS1_HEAP_SIZE] __attribute__((section(".bss.ps1arena"), aligned(16)));
u_char Ps1_Scratchpad[PS1_SCRATCHPAD_SIZE] __attribute__((aligned(16)));
