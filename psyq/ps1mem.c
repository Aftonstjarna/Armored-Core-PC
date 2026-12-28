#include "psyq_types.h"
#include "ps1mem.h"

/* PS1 scratchpad (kept separate from Ps1_Ram/Ps1_Heap so Windows COFF builds can provide
 * Ps1_Ram/Ps1_Heap and weak D_80xxxxxx aliases from generated assembly). */
#ifndef AC_PIE
u_char Ps1_Scratchpad[PS1_SCRATCHPAD_SIZE] __attribute__((aligned(16)));
#endif
