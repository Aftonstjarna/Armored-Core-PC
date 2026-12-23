#ifndef PSYQ_LIBGTE_H
#define PSYQ_LIBGTE_H

#include "psyq_types.h"

/* Psy-Q 4.7 libgte: the types and the 14 functions the game calls (Psy-Q long = int). */

typedef struct {
    short m[3][3]; /* 3x3 rotation, 4.12 fixed point */
    int t[3];      /* translation */
} MATRIX;

typedef struct {
    int vx, vy, vz, pad;
} VECTOR;

typedef struct {
    short vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    u_char r, g, b, cd;
} CVECTOR;

int rsin(int a);
int rcos(int a);
void InitGeom(void);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
void PushMatrix(void);
void PopMatrix(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
void SetLightMatrix(MATRIX *m);
void SetColorMatrix(MATRIX *m);
void SetBackColor(int rbk, int gbk, int bbk);
void SetGeomOffset(int ofx, int ofy);
void SetGeomScreen(int h);
int RotTransPers(SVECTOR *v0, int *sxy, int *p, int *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);
int ratan2(int y, int x);
SVECTOR *VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
MATRIX *MulRotMatrix(MATRIX *m0);
MATRIX *TransMatrix(MATRIX *m, VECTOR *v);
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
void RotTrans(SVECTOR *v0, VECTOR *v1, int *flag);
void SetFarColor(int rfc, int gfc, int bfc);
void SetFogNearFar(int a, int b, int h);
VECTOR *Square0(VECTOR *v0, VECTOR *v1);
void LoadAverageCol(u_char *v0, u_char *v1, int p0, int p1, u_char *v2);
void LoadAverageShort12(SVECTOR *v0, SVECTOR *v1, int p0, int p1, SVECTOR *v2);

#endif /* PSYQ_LIBGTE_H */
