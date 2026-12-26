/* Cross-mode wrapper: FDAT_182 (stage 0x5B Chrome Base) compiled for FDAT_204 (Splitscreen VS). */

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
#define D_801B89A8 D_801C8D40
#define D_801B89AC D_801C8D44

/* Prefix local functions so they do not collide with native fdat182. */
#define func_801B81E8 f182_204_func_801B81E8
#define func_801B8440 f182_204_func_801B8440
#define func_801B847C f182_204_func_801B847C
#define func_801B8560 f182_204_func_801B8560
#define func_801B859C f182_204_func_801B859C
#define func_801B85D0 f182_204_func_801B85D0
#define func_801B860C f182_204_func_801B860C
#define func_801B86EC f182_204_func_801B86EC
#define func_801B8728 f182_204_func_801B8728
#define func_801B8874 f182_204_func_801B8874
#define func_801B8964 f182_204_func_801B8964
#define func_801B89A0 f182_204_func_801B89A0

#include "../fdat182/fdat182.c"
