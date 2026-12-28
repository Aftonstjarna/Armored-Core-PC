#ifndef AC1_PGXP_VTX_H
#define AC1_PGXP_VTX_H

#ifdef AC_NATIVE

#include <stddef.h>
#include <stdint.h>
#include "backend/pgxp.h"
#include "backend/psxgpu_hd.h"

extern void Gte_SetPreciseTransform(const int16_t rot[3][3], const double trans[3], double scale);
extern void Gte_ClearPreciseTransform(void);

#define AC1_PGXP_VTX_MAX 2048
#define AC1_PGXP_DIV_MAX 256

typedef struct {
    float x, y, z;
    int src;
    int valid;
} Ac1PgxpVtx;

extern Ac1PgxpVtx g_ac1_vtx_pgxp[AC1_PGXP_VTX_MAX];
extern Ac1PgxpVtx g_ac1_div_pgxp[AC1_PGXP_DIV_MAX];
extern s8 g_ac1_div_zbias;
#ifdef AC_PIE
#ifndef Ac1_Scratchpad
#define Ac1_Scratchpad (*(u8 (*)[0x400])Ps1_Scratchpad)
#endif
#else
extern u8 Ac1_Scratchpad[0x400];
#endif

static inline void ac1_pgxp_capture_last(Ac1PgxpVtx *out) {
    Pgxp_GetLast(&out->x, &out->y, &out->z, &out->src, &out->valid);
}

static inline void ac1_pgxp_store_vtx(size_t idx) {
    if (idx < AC1_PGXP_VTX_MAX) {
        Pgxp_GetLast(&g_ac1_vtx_pgxp[idx].x, &g_ac1_vtx_pgxp[idx].y, &g_ac1_vtx_pgxp[idx].z,
                     &g_ac1_vtx_pgxp[idx].src, &g_ac1_vtx_pgxp[idx].valid);
    }
}

static inline void ac1_pgxp_put_vtx(size_t idx, const Ac1PgxpVtx *v) {
    if (idx < AC1_PGXP_VTX_MAX) {
        g_ac1_vtx_pgxp[idx] = *v;
    }
}

static inline float ac1_pgxp_zbias_mul(s8 zbias) {
    float zmul = 1.0f + (float)zbias * 2e-5f;
    return zmul < 0.5f ? 0.5f : zmul;
}

static inline void ac1_pgxp_tag_tri_v_zb(const void *ot, const void *prim, const Ac1PgxpVtx *a, const Ac1PgxpVtx *b,
                                         const Ac1PgxpVtx *c, s8 zbias) {
    const Ac1PgxpVtx *vs[3] = { a, b, c };
    float fx[3] = { 0 }, fy[3] = { 0 }, fz[3] = { 0 };
    int src[3] = { -1, -1, -1 };
    int k, mask = 0;
    float zmul = ac1_pgxp_zbias_mul(zbias);
    for (k = 0; k < 3; k++) {
        if (vs[k] != NULL && vs[k]->valid) {
            fx[k] = vs[k]->x;
            fy[k] = vs[k]->y;
            fz[k] = vs[k]->z * zmul;
            src[k] = vs[k]->src;
            mask |= 1 << k;
        }
    }
    Pgxp_TagPacketExact(ot, prim, 3, fx, fy, fz, src, mask);
}

static inline void ac1_pgxp_tag_quad_v_zb(const void *ot, const void *prim, const Ac1PgxpVtx *a, const Ac1PgxpVtx *b,
                                          const Ac1PgxpVtx *c, const Ac1PgxpVtx *d, s8 zbias) {
    const Ac1PgxpVtx *vs[4] = { a, b, c, d };
    float fx[4] = { 0 }, fy[4] = { 0 }, fz[4] = { 0 };
    int src[4] = { -1, -1, -1, -1 };
    int k, mask = 0;
    float zmul = ac1_pgxp_zbias_mul(zbias);
    for (k = 0; k < 4; k++) {
        if (vs[k] != NULL && vs[k]->valid) {
            fx[k] = vs[k]->x;
            fy[k] = vs[k]->y;
            fz[k] = vs[k]->z * zmul;
            src[k] = vs[k]->src;
            mask |= 1 << k;
        }
    }
    Pgxp_TagPacketExact(ot, prim, 4, fx, fy, fz, src, mask);
}

static inline void ac1_pgxp_tag_tri_idx(const void *ot, const void *prim, size_t i0, size_t i1, size_t i2) {
    ac1_pgxp_tag_tri_v_zb(ot, prim, i0 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i0] : NULL,
                          i1 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i1] : NULL,
                          i2 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i2] : NULL, 0);
}

static inline void ac1_pgxp_tag_quad_idx(const void *ot, const void *prim, size_t i0, size_t i1, size_t i2,
                                         size_t i3) {
    ac1_pgxp_tag_quad_v_zb(ot, prim, i0 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i0] : NULL,
                           i1 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i1] : NULL,
                           i2 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i2] : NULL,
                           i3 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i3] : NULL, 0);
}

static inline void ac1_pgxp_tag_tri_idx_zb(const void *ot, const void *prim, size_t i0, size_t i1, size_t i2,
                                           s8 zbias) {
    ac1_pgxp_tag_tri_v_zb(ot, prim, i0 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i0] : NULL,
                          i1 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i1] : NULL,
                          i2 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i2] : NULL, zbias);
}

static inline void ac1_pgxp_tag_quad_idx_zb(const void *ot, const void *prim, size_t i0, size_t i1, size_t i2,
                                            size_t i3, s8 zbias) {
    ac1_pgxp_tag_quad_v_zb(ot, prim, i0 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i0] : NULL,
                           i1 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i1] : NULL,
                           i2 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i2] : NULL,
                           i3 < AC1_PGXP_VTX_MAX ? &g_ac1_vtx_pgxp[i3] : NULL, zbias);
}

static inline s32 ac1_pgxp_nclip_idx(size_t i0, size_t i1, size_t i2, s32 int_opz) {
    if (PsxHd_Pgxp() && i0 < AC1_PGXP_VTX_MAX && i1 < AC1_PGXP_VTX_MAX && i2 < AC1_PGXP_VTX_MAX &&
        g_ac1_vtx_pgxp[i0].valid && g_ac1_vtx_pgxp[i1].valid && g_ac1_vtx_pgxp[i2].valid) {
        double x0 = (double)g_ac1_vtx_pgxp[i0].x, y0 = (double)g_ac1_vtx_pgxp[i0].y;
        double x1 = (double)g_ac1_vtx_pgxp[i1].x, y1 = (double)g_ac1_vtx_pgxp[i1].y;
        double x2 = (double)g_ac1_vtx_pgxp[i2].x, y2 = (double)g_ac1_vtx_pgxp[i2].y;
        double area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
        return area > 0.0 ? 1 : -1;
    }
    return int_opz;
}

static inline void ac1_set_terrain_precise_transform(const MATRIX *view, const MATRIX *rot_full, const VECTOR *rel,
                                                     double scale) {
    double tr[3];
    tr[0] = ((double)view->m[0][0] * rel->vx + (double)view->m[0][1] * rel->vy + (double)view->m[0][2] * rel->vz) /
            4096.0;
    tr[1] = ((double)view->m[1][0] * rel->vx + (double)view->m[1][1] * rel->vy + (double)view->m[1][2] * rel->vz) /
            4096.0;
    tr[2] = ((double)view->m[2][0] * rel->vx + (double)view->m[2][1] * rel->vy + (double)view->m[2][2] * rel->vz) /
            4096.0;
    Gte_SetPreciseTransform(rot_full->m, tr, scale);
}

static inline Ac1PgxpVtx *ac1_pgxp_div_slot(const void *dv) {
    ptrdiff_t off = (const u8 *)dv - Ac1_Scratchpad;
    if (off >= 0 && off < (ptrdiff_t)sizeof(Ac1_Scratchpad)) {
        return &g_ac1_div_pgxp[(size_t)off >> 2];
    }
    return NULL;
}

static inline void ac1_pgxp_div_copy_from_vtx(const void *dv, size_t idx) {
    Ac1PgxpVtx *slot = ac1_pgxp_div_slot(dv);
    if (slot != NULL) {
        if (idx < AC1_PGXP_VTX_MAX) {
            *slot = g_ac1_vtx_pgxp[idx];
        } else {
            slot->valid = 0;
        }
    }
}

static inline void ac1_pgxp_div_store_last(const void *dv) {
    Ac1PgxpVtx *slot = ac1_pgxp_div_slot(dv);
    if (slot != NULL) {
        ac1_pgxp_capture_last(slot);
    }
}

#define AC1_PGXP_STORE(p) ac1_pgxp_store_vtx((size_t)((p) - gRenderGlobal.vtx))
#define AC1_PGXP_PUT(p, v) ac1_pgxp_put_vtx((size_t)((p) - gRenderGlobal.vtx), &(v))
#define AC1_PGXP_TAG3(ot, prim, v0, v1, v2) \
    ac1_pgxp_tag_tri_idx((ot), (prim), (size_t)((v0) - gRenderGlobal.vtx), (size_t)((v1) - gRenderGlobal.vtx), \
                         (size_t)((v2) - gRenderGlobal.vtx))
#define AC1_PGXP_TAG4(ot, prim, v0, v1, v2, v3) \
    ac1_pgxp_tag_quad_idx((ot), (prim), (size_t)((v0) - gRenderGlobal.vtx), (size_t)((v1) - gRenderGlobal.vtx), \
                          (size_t)((v2) - gRenderGlobal.vtx), (size_t)((v3) - gRenderGlobal.vtx))
#define AC1_PGXP_TAG3_ZB(ot, prim, v0, v1, v2, zb) \
    ac1_pgxp_tag_tri_idx_zb((ot), (prim), (size_t)((v0) - gRenderGlobal.vtx), (size_t)((v1) - gRenderGlobal.vtx), \
                            (size_t)((v2) - gRenderGlobal.vtx), (s8)(zb))
#define AC1_PGXP_TAG4_ZB(ot, prim, v0, v1, v2, v3, zb) \
    ac1_pgxp_tag_quad_idx_zb((ot), (prim), (size_t)((v0) - gRenderGlobal.vtx), (size_t)((v1) - gRenderGlobal.vtx), \
                             (size_t)((v2) - gRenderGlobal.vtx), (size_t)((v3) - gRenderGlobal.vtx), (s8)(zb))
#define AC1_PGXP_NCLIP(v0, v1, v2, int_opz) \
    ac1_pgxp_nclip_idx((size_t)((v0) - gRenderGlobal.vtx), (size_t)((v1) - gRenderGlobal.vtx), \
                       (size_t)((v2) - gRenderGlobal.vtx), (int_opz))
#define AC1_DIV_SET_ZBIAS(zb) (g_ac1_div_zbias = (s8)(zb))
#define AC1_DIV_COPY(dv, p) ac1_pgxp_div_copy_from_vtx((dv), (size_t)((p) - gRenderGlobal.vtx))
#define AC1_DIV_STORE(dv) ac1_pgxp_div_store_last((dv))
#define AC1_DIV_TAG3(ot, prim, dv0, dv1, dv2) \
    ac1_pgxp_tag_tri_v_zb((ot), (prim), ac1_pgxp_div_slot(dv0), ac1_pgxp_div_slot(dv1), ac1_pgxp_div_slot(dv2), \
                          g_ac1_div_zbias)
#define AC1_DIV_TAG4(ot, prim, dv0, dv1, dv2, dv3) \
    ac1_pgxp_tag_quad_v_zb((ot), (prim), ac1_pgxp_div_slot(dv0), ac1_pgxp_div_slot(dv1), ac1_pgxp_div_slot(dv2), \
                           ac1_pgxp_div_slot(dv3), g_ac1_div_zbias)

#else

#define AC1_PGXP_STORE(p) ((void)0)
#define AC1_PGXP_PUT(p, v) ((void)0)
#define AC1_PGXP_TAG3(ot, prim, v0, v1, v2) ((void)0)
#define AC1_PGXP_TAG4(ot, prim, v0, v1, v2, v3) ((void)0)
#define AC1_PGXP_TAG3_ZB(ot, prim, v0, v1, v2, zb) ((void)0)
#define AC1_PGXP_TAG4_ZB(ot, prim, v0, v1, v2, v3, zb) ((void)0)
#define AC1_PGXP_NCLIP(v0, v1, v2, int_opz) (int_opz)
#define AC1_DIV_SET_ZBIAS(zb) ((void)0)
#define AC1_DIV_COPY(dv, p) ((void)0)
#define AC1_DIV_STORE(dv) ((void)0)
#define AC1_DIV_TAG3(ot, prim, dv0, dv1, dv2) ((void)0)
#define AC1_DIV_TAG4(ot, prim, dv0, dv1, dv2, dv3) ((void)0)

#endif /* AC_NATIVE */

#endif /* AC1_PGXP_VTX_H */
