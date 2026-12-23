#ifndef PSYQ_GTE_TYPES_H
#define PSYQ_GTE_TYPES_H

#ifndef AC_NATIVE

/*
 * The public libgte.h types of the Psy-Q SDK, which the game's GTE code passes around.
 * Layouts are the SDK's; the GTE macros in gte.h read and write them at these offsets.
 * Kept apart from psyq_gte.h's prototypes so units whose own headers declare libgte
 * functions with their own types (main.h's MulMatrix2) can still use these.
 */

typedef struct MATRIX {
    short m[3][3];
    long t[3];
} MATRIX;

typedef struct VECTOR {
    long vx, vy, vz;
    long pad;
} VECTOR;

typedef struct SVECTOR {
    short vx, vy, vz;
    short pad;
} SVECTOR;

typedef struct CVECTOR {
    unsigned char r, g, b, cd;
} CVECTOR;

#endif /* !AC_NATIVE */
#endif /* PSYQ_GTE_TYPES_H */
