/* Cross-mode wrapper: FDAT_164 (stage 0x52 Steel Frame) compiled for FDAT_203 (Link VS). */
#define AC1_STAGE_FOR_FDAT203 1

/* Map FDAT_204 engine calls to FDAT_203 counterparts. */
#define func_8004CDE8 f203_func_8004CE38
#define func_8004CECC f203_func_8004D04C
#define func_8004D710 f203_func_8004D82C
#define func_8006C678 f203_func_8006C83C
#define func_8006D990 f203_func_8006DB54
#define func_800712E0 f203_func_800714A4
#define func_80071340 f203_func_80071504
#define func_80071BC0 f203_func_80071D84
#define func_80072330 f203_func_800724F4
#define func_80072834 f203_func_800729F8
#define func_800852B0 f203_func_80085500
#define func_8008544C f203_func_8008569C
#define func_80085E54 f203_func_800860A4
#define func_800861F4 f203_func_80086444

/* Map FDAT_204 engine globals to FDAT_203 counterparts. */
#define gMsnActors f203_gMsnActors
#define gMsnNodes  f203_gMsnNodes
#define D_801A4C68 D_80194A70
#define D_801AB68A D_8019B492
#define D_801B4158 D_801A3DE8
#define D_801D4488 D_801C40F0
#define D_801D44B8 D_801C4120

/* Shift overlay-local data by -0x10398 (0x801B80C8 - 0x801C8460). */
#define D_801C8E3C D_801B8AA4
#define D_801C8E40 D_801B8AA8

/* Prefix local functions so they do not collide with native fdat164. */
#define func_801C8580 f164_203_func_801C8580
#define func_801C87F4 f164_203_func_801C87F4
#define func_801C89D4 f164_203_func_801C89D4
#define func_801C8B44 f164_203_func_801C8B44
#define func_801C8C90 f164_203_func_801C8C90
#define func_801C8D88 f164_203_func_801C8D88
#define func_801C8DC4 f164_203_func_801C8DC4
#define func_801C8DCC f164_203_func_801C8DCC

#include "../fdat164/fdat164.c"
