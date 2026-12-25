/* Cross-mode wrapper: FDAT_180 (stage 0x5A Offshore Base) compiled for FDAT_204 (Splitscreen VS). */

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

/* Prefix local functions so they do not collide with native fdat180. */
#define func_801B81E8 f180_204_func_801B81E8
#define func_801B8280 f180_204_func_801B8280
#define func_801B82C8 f180_204_func_801B82C8
#define func_801B82DC f180_204_func_801B82DC
#define func_801B8318 f180_204_func_801B8318
#define func_801B83F8 f180_204_func_801B83F8
#define func_801B8434 f180_204_func_801B8434
#define func_801B8580 f180_204_func_801B8580
#define func_801B8670 f180_204_func_801B8670
#define func_801B86AC f180_204_func_801B86AC
#define func_801B86B4 f180_204_func_801B86B4

#include "../fdat180/fdat180.c"
