#ifndef PSYQ_GTE_H
#define PSYQ_GTE_H

#include "psyq_gte_types.h"

#ifndef AC_NATIVE
void SetColorMatrix(MATRIX *m);
void RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
void SetFogNearFar(long a, long b, long h);
#endif

#endif /* PSYQ_GTE_H */
