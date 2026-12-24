#include "psyq_types.h"
#include "ps1mem.h"

/* PS1 main RAM (2 MB) and low-window heap (2 MB).
 * On ELF targets, keeping Ps1_Ram and Ps1_Heap in one 16 MB-aligned nobits section guarantees that
 * all 24-bit GPU OT packet links stay in the same 16 MB window. On COFF/PE targets, section
 * alignment is capped at 8192 bytes, so ac1 uses generated assembly (ac1_syms.S) and tools/check_pe_layout.py
 * verifies the 16 MB window; this file satisfies non-game targets (tests) that link ac_gte alone. */
#ifdef _WIN32
u_char Ps1_Ram[PS1_RAM_SIZE] __attribute__((section(".bss.ps1arena"), aligned(4096)));
#else
u_char Ps1_Ram[PS1_RAM_SIZE] __attribute__((section(".bss.ps1arena"), aligned(0x1000000)));
#endif
u_char Ps1_Heap[PS1_HEAP_SIZE] __attribute__((section(".bss.ps1arena"), aligned(16)));
