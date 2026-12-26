/* Cross-mode wrapper: FDAT_184 (stage 0x5C Desert Base) compiled for FDAT_204 (Splitscreen VS). */

/* Map FDAT_203 engine calls to FDAT_204 counterparts. */
#define func_8004D04C func_8004CECC
#define func_8004D82C func_8004D710
#define func_80056668 func_80055CB8
#define func_8006C83C func_8006C678
#define func_8006C8FC func_8006C738
#define func_800714A4 func_800712E0
#define func_800729F8 func_80072834
#define func_8008569C func_8008544C
#define func_800860A4 func_80085E54
#define func_80086444 func_800861F4
#define func_80088D2C func_80088ADC

/* Map FDAT_203 engine globals to FDAT_204 counterparts. */
#define D_8019B492 D_801AB68A
#define D_8019B4F8 D_801AB6F0
#define D_801A3DE8 D_801B4158
#define D_801C40F0 D_801D4488

/* Shift overlay-local data by +0x10398 (0x801C8460 - 0x801B80C8). */
#define D_801B874C D_801C8AE4
#define D_801B8750 D_801C8AE8

/* Prefix local functions so they do not collide with native fdat184. */
#define func_801B81E8 f184_204_func_801B81E8
#define func_801B8440 f184_204_func_801B8440
#define func_801B847C f184_204_func_801B847C
#define func_801B8490 f184_204_func_801B8490
#define func_801B84CC f184_204_func_801B84CC
#define func_801B8618 f184_204_func_801B8618
#define func_801B8708 f184_204_func_801B8708
#define func_801B8744 f184_204_func_801B8744

#include "../fdat184/fdat184.c"
