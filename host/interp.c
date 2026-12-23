#include <stdlib.h>
#include <string.h>

#include "host/config.h"
#include "host/interp.h"
#include "psyq/libgte.h"

int Host_InterpMode(void) {
    int mode = Host_Config()->framerate;
    if (mode < 0 || mode >= AC_FPS_COUNT) {
        return AC_FPS_60;
    }
    return mode;
}

int Host_InterpIsEnabled(void) {
    return Host_InterpMode() != AC_FPS_ORIGINAL;
}

int16_t Ac1Interp_LerpS16(int16_t a, int16_t b, int num, int den) {
    return (int16_t)((int)a + (((int)b - (int)a) * num) / den);
}

int16_t Ac1Interp_LerpAngle12(int16_t a, int16_t b, int num, int den) {
    int d = ((int)b - (int)a) & 0xFFF;
    if (d >= 0x800) {
        d -= 0x1000;
    }
    return (int16_t)((int)a + (d * num) / den);
}

int Ac1Interp_JumpTooFar(const int16_t a[3], const int16_t b[3], int max_manhattan) {
    int dx = abs((int)b[0] - (int)a[0]);
    int dy = abs((int)b[1] - (int)a[1]);
    int dz = abs((int)b[2] - (int)a[2]);
    return (dx + dy + dz) > max_manhattan;
}

static void copy_vec3s_from_ptr(Ac1InterpVec3s *dst, const int16_t *src) {
    dst->vx = src[0];
    dst->vy = src[1];
    dst->vz = src[2];
}

static void copy_vec3s_to_ptr(int16_t *dst, const Ac1InterpVec3s *src) {
    dst[0] = src->vx;
    dst[1] = src->vy;
    dst[2] = src->vz;
}

static void lerp_vec3s_to_ptr(int16_t *dst, const Ac1InterpVec3s *a, const Ac1InterpVec3s *b,
                              int num, int den) {
    dst[0] = Ac1Interp_LerpS16(a->vx, b->vx, num, den);
    dst[1] = Ac1Interp_LerpS16(a->vy, b->vy, num, den);
    dst[2] = Ac1Interp_LerpS16(a->vz, b->vz, num, den);
}

static void lerp_angle3s_to_ptr(int16_t *dst, const Ac1InterpVec3s *a, const Ac1InterpVec3s *b,
                                int num, int den) {
    dst[0] = Ac1Interp_LerpAngle12(a->vx, b->vx, num, den);
    dst[1] = Ac1Interp_LerpAngle12(a->vy, b->vy, num, den);
    dst[2] = Ac1Interp_LerpAngle12(a->vz, b->vz, num, den);
}

static int vec3s_jump(const Ac1InterpVec3s *a, const Ac1InterpVec3s *b, int max_manhattan) {
    int16_t pa[3] = { a->vx, a->vy, a->vz };
    int16_t pb[3] = { b->vx, b->vy, b->vz };
    return Ac1Interp_JumpTooFar(pa, pb, max_manhattan);
}

void Ac1Interp_Reset(Ac1InterpState *st) {
    if (!st) {
        return;
    }
    st->has_prev = 0;
    st->can_interp = 0;
    st->prev_frame = 0;
}

void Ac1Interp_Capture(Ac1InterpState *st, const Ac1InterpDesc *desc, uint32_t frame_num) {
    Ac1InterpSnap *c;
    int i, j;

    if (!st || !desc) {
        return;
    }
    c = &st->curr;
    c->cam_count = desc->cam_count < AC1_INTERP_MAX_CAMS ? desc->cam_count : AC1_INTERP_MAX_CAMS;
    for (i = 0; i < c->cam_count; i++) {
        if (desc->cams[i].pos && desc->cams[i].ang) {
            copy_vec3s_from_ptr(&c->cams[i].pos, desc->cams[i].pos);
            copy_vec3s_from_ptr(&c->cams[i].ang, desc->cams[i].ang);
        }
        if (desc->cams[i].sight_pitch) {
            c->cams[i].has_sight_pitch = 1;
            c->cams[i].sight_pitch = *desc->cams[i].sight_pitch;
        } else {
            c->cams[i].has_sight_pitch = 0;
        }
    }

    c->actor_count = desc->actor_count < AC1_INTERP_MAX_ACTORS ? desc->actor_count : AC1_INTERP_MAX_ACTORS;
    for (i = 0; i < c->actor_count; i++) {
        const Ac1InterpActorRef *ar = &desc->actors[i];
        Ac1InterpActorSnap *as = &c->actors[i];
        as->key = ar->key;
        as->tmd = ar->tmd;
        if (ar->key && ar->pos && ar->rot) {
            copy_vec3s_from_ptr(&as->pos, ar->pos);
            copy_vec3s_from_ptr(&as->rot, ar->rot);
            as->shadow_y = ar->shadow_y ? *ar->shadow_y : 0;
        }
    }

    c->inst_count = desc->inst_count < AC1_INTERP_MAX_INSTS ? desc->inst_count : AC1_INTERP_MAX_INSTS;
    for (i = 0; i < c->inst_count; i++) {
        const Ac1InterpInstRef *ir = &desc->insts[i];
        Ac1InterpInstSnap *is = &c->insts[i];
        is->valid = 0;
        is->slot = ir->slot;
        is->model = ir->model;
        if (ir->valid && ir->parts && desc->get_part && ir->nparts > 0) {
            int np = ir->nparts < AC1_INTERP_MAX_PARTS ? ir->nparts : AC1_INTERP_MAX_PARTS;
            is->valid = 1;
            is->nparts = (uint8_t)np;
            for (j = 0; j < np; j++) {
                Ac1InterpPartPtrs pv;
                Ac1InterpPartSnap *ps = &is->parts[j];
                desc->get_part(ir->parts, j, &pv);
                memcpy(ps->trans, pv.trans, sizeof(ps->trans));
                memcpy(ps->rot, pv.rot, sizeof(ps->rot));
                memcpy(ps->scale, pv.scale, sizeof(ps->scale));
                memcpy(ps->m, pv.m, sizeof(ps->m));
                memcpy(ps->world_m, pv.world_m, sizeof(ps->world_m));
                memcpy(ps->world_t, pv.world_t, sizeof(ps->world_t));
                ps->flags = *pv.flags;
            }
        }
    }

    c->wobj_count = desc->wobj_count < AC1_INTERP_MAX_WOBJS ? desc->wobj_count : AC1_INTERP_MAX_WOBJS;
    for (i = 0; i < c->wobj_count; i++) {
        const Ac1InterpWorldObjRef *wr = &desc->wobjs[i];
        Ac1InterpWorldObjSnap *ws = &c->wobjs[i];
        ws->active = wr->active;
        ws->tmd = wr->tmd;
        if (wr->active && wr->pos && wr->rot) {
            copy_vec3s_from_ptr(&ws->pos, wr->pos);
            copy_vec3s_from_ptr(&ws->rot, wr->rot);
        }
    }

    c->eff_count = desc->eff_count < AC1_INTERP_MAX_EFFS ? desc->eff_count : AC1_INTERP_MAX_EFFS;
    for (i = 0; i < c->eff_count; i++) {
        const Ac1InterpEffRef *er = &desc->effs[i];
        Ac1InterpEffSnap *es = &c->effs[i];
        es->active = er->active;
        es->kind = er->kind;
        es->has_vec = er->has_vec;
        es->vec_is_angle = er->vec_is_angle;
        if (er->active && er->pos) {
            copy_vec3s_from_ptr(&es->pos, er->pos);
            if (er->has_vec && er->vec) {
                copy_vec3s_from_ptr(&es->vec, er->vec);
            }
        }
    }

    c->spr_count = desc->spr_count < AC1_INTERP_MAX_SPRS ? desc->spr_count : AC1_INTERP_MAX_SPRS;
    for (i = 0; i < c->spr_count; i++) {
        const Ac1InterpSprRef *sr = &desc->sprs[i];
        Ac1InterpSprSnap *ss = &c->sprs[i];
        ss->type = sr->type;
        ss->id = sr->id;
        if (sr->type != -1 && sr->pos) {
            copy_vec3s_from_ptr(&ss->pos, sr->pos);
        }
    }

    c->mark_count = desc->mark_count < AC1_INTERP_MAX_MARKS ? desc->mark_count : AC1_INTERP_MAX_MARKS;
    for (i = 0; i < c->mark_count; i++) {
        const Ac1InterpMarkRef *mr = &desc->marks[i];
        Ac1InterpMarkSnap *ms = &c->marks[i];
        ms->target = mr->target;
        if (mr->target && mr->pos) {
            copy_vec3s_from_ptr(&ms->pos, mr->pos);
        }
    }

    if (desc->compass) {
        c->has_compass = 1;
        c->compass = *desc->compass;
    } else {
        c->has_compass = 0;
    }

    st->can_interp = (st->has_prev && frame_num == st->prev_frame + 1u);
}

void Ac1Interp_Apply(Ac1InterpState *st, const Ac1InterpDesc *desc, int num, int den) {
    const Ac1InterpSnap *p;
    const Ac1InterpSnap *c;
    int i, j;

    if (!st || !desc || !st->can_interp || den <= 0) {
        return;
    }
    p = &st->prev;
    c = &st->curr;

    for (i = 0; i < c->cam_count && i < p->cam_count; i++) {
        int cut = 0;
        if (!desc->cams[i].pos || !desc->cams[i].ang) {
            continue;
        }
        if (vec3s_jump(&p->cams[i].pos, &c->cams[i].pos, AC1_INTERP_CUT_CAM) ||
            vec3s_jump(&p->cams[i].ang, &c->cams[i].ang, AC1_INTERP_CUT_CAM)) {
            copy_vec3s_to_ptr(desc->cams[i].pos, &c->cams[i].pos);
            copy_vec3s_to_ptr(desc->cams[i].ang, &c->cams[i].ang);
            cut = 1;
        } else {
            lerp_vec3s_to_ptr(desc->cams[i].pos, &p->cams[i].pos, &c->cams[i].pos, num, den);
            lerp_vec3s_to_ptr(desc->cams[i].ang, &p->cams[i].ang, &c->cams[i].ang, num, den);
        }
        if (desc->cams[i].sight_pitch && c->cams[i].has_sight_pitch) {
            if (cut || !p->cams[i].has_sight_pitch) {
                *desc->cams[i].sight_pitch = c->cams[i].sight_pitch;
            } else {
                *desc->cams[i].sight_pitch = Ac1Interp_LerpAngle12(p->cams[i].sight_pitch, c->cams[i].sight_pitch, num, den);
            }
        }
    }

    for (i = 0; i < c->actor_count && i < p->actor_count; i++) {
        const Ac1InterpActorRef *ar = &desc->actors[i];
        const Ac1InterpActorSnap *pa = &p->actors[i];
        const Ac1InterpActorSnap *ca = &c->actors[i];
        if (!ca->key || !ar->pos || !ar->rot) {
            continue;
        }
        if (pa->key == ca->key && pa->tmd == ca->tmd &&
            !vec3s_jump(&pa->pos, &ca->pos, AC1_INTERP_CUT_ACTOR)) {
            lerp_vec3s_to_ptr(ar->pos, &pa->pos, &ca->pos, num, den);
            lerp_angle3s_to_ptr(ar->rot, &pa->rot, &ca->rot, num, den);
            if (ar->shadow_y) {
                *ar->shadow_y = Ac1Interp_LerpS16(pa->shadow_y, ca->shadow_y, num, den);
            }
        }
    }

    if (desc->get_part && desc->compose_fn) {
        for (i = 0; i < c->inst_count && i < p->inst_count; i++) {
            const Ac1InterpInstRef *ir = &desc->insts[i];
            const Ac1InterpInstSnap *pi = &p->insts[i];
            const Ac1InterpInstSnap *ci = &c->insts[i];
            if (!ci->valid || !pi->valid || !ir->parts) {
                continue;
            }
            if (pi->slot != ci->slot || pi->model != ci->model || pi->nparts != ci->nparts) {
                continue;
            }
            for (j = 0; j < ci->nparts; j++) {
                const Ac1InterpPartSnap *pp = &pi->parts[j];
                const Ac1InterpPartSnap *cp = &ci->parts[j];
                Ac1InterpPartPtrs pv;
                SVECTOR rot_v;
                MATRIX mat;
                int k;

                desc->get_part(ir->parts, j, &pv);
                for (k = 0; k < 3; k++) {
                    pv.trans[k] = (uint16_t)Ac1Interp_LerpS16((int16_t)pp->trans[k], (int16_t)cp->trans[k], num, den);
                    pv.rot[k] = (uint16_t)Ac1Interp_LerpAngle12((int16_t)pp->rot[k], (int16_t)cp->rot[k], num, den);
                    pv.scale[k] = Ac1Interp_LerpS16(pp->scale[k], cp->scale[k], num, den);
                }
                rot_v.vx = (short)pv.rot[0];
                rot_v.vy = (short)pv.rot[1];
                rot_v.vz = (short)pv.rot[2];
                rot_v.pad = 0;
                memset(&mat, 0, sizeof(mat));
                RotMatrix(&rot_v, &mat);
                if (pv.scale[0] != 0x1000) {
                    mat.m[0][0] = (short)((mat.m[0][0] * pv.scale[0]) >> 12);
                    mat.m[1][0] = (short)((mat.m[1][0] * pv.scale[0]) >> 12);
                    mat.m[2][0] = (short)((mat.m[2][0] * pv.scale[0]) >> 12);
                }
                if (pv.scale[1] != 0x1000) {
                    mat.m[0][1] = (short)((mat.m[0][1] * pv.scale[1]) >> 12);
                    mat.m[1][1] = (short)((mat.m[1][1] * pv.scale[1]) >> 12);
                    mat.m[2][1] = (short)((mat.m[2][1] * pv.scale[1]) >> 12);
                }
                if (pv.scale[2] != 0x1000) {
                    mat.m[0][2] = (short)((mat.m[0][2] * pv.scale[2]) >> 12);
                    mat.m[1][2] = (short)((mat.m[1][2] * pv.scale[2]) >> 12);
                    mat.m[2][2] = (short)((mat.m[2][2] * pv.scale[2]) >> 12);
                }
                memcpy(pv.m, mat.m, sizeof(mat.m));
                *pv.flags = (uint16_t)((cp->flags & ~1u) | 2u);
            }
            desc->compose_fn(ir->parts, ci->nparts);
        }
    }

    for (i = 0; i < c->wobj_count && i < p->wobj_count; i++) {
        const Ac1InterpWorldObjRef *wr = &desc->wobjs[i];
        const Ac1InterpWorldObjSnap *pw = &p->wobjs[i];
        const Ac1InterpWorldObjSnap *cw = &c->wobjs[i];
        if (!cw->active || !pw->active || cw->tmd != pw->tmd || !wr->pos || !wr->rot) {
            continue;
        }
        if (!vec3s_jump(&pw->pos, &cw->pos, AC1_INTERP_CUT_WOBJ)) {
            lerp_vec3s_to_ptr(wr->pos, &pw->pos, &cw->pos, num, den);
            lerp_angle3s_to_ptr(wr->rot, &pw->rot, &cw->rot, num, den);
        }
    }

    for (i = 0; i < c->eff_count && i < p->eff_count; i++) {
        const Ac1InterpEffRef *er = &desc->effs[i];
        const Ac1InterpEffSnap *pe = &p->effs[i];
        const Ac1InterpEffSnap *ce = &c->effs[i];
        if (!ce->active || !pe->active || ce->kind != pe->kind || !er->pos) {
            continue;
        }
        if (vec3s_jump(&pe->pos, &ce->pos, AC1_INTERP_CUT_EFF)) {
            continue;
        }
        if (ce->has_vec && pe->has_vec && !ce->vec_is_angle &&
            vec3s_jump(&pe->vec, &ce->vec, AC1_INTERP_CUT_EFF)) {
            continue;
        }
        lerp_vec3s_to_ptr(er->pos, &pe->pos, &ce->pos, num, den);
        if (ce->has_vec && pe->has_vec && er->vec) {
            if (ce->vec_is_angle) {
                lerp_angle3s_to_ptr(er->vec, &pe->vec, &ce->vec, num, den);
            } else {
                lerp_vec3s_to_ptr(er->vec, &pe->vec, &ce->vec, num, den);
            }
        }
    }

    for (i = 0; i < c->spr_count && i < p->spr_count; i++) {
        const Ac1InterpSprRef *sr = &desc->sprs[i];
        const Ac1InterpSprSnap *ps = &p->sprs[i];
        const Ac1InterpSprSnap *cs = &c->sprs[i];
        if (cs->type == -1 || ps->type != cs->type || ps->id != cs->id || !sr->pos) {
            continue;
        }
        if (!vec3s_jump(&ps->pos, &cs->pos, AC1_INTERP_CUT_SPR)) {
            lerp_vec3s_to_ptr(sr->pos, &ps->pos, &cs->pos, num, den);
        }
    }

    for (i = 0; i < c->mark_count && i < p->mark_count; i++) {
        const Ac1InterpMarkRef *mr = &desc->marks[i];
        const Ac1InterpMarkSnap *pm = &p->marks[i];
        const Ac1InterpMarkSnap *cm = &c->marks[i];
        if (!cm->target || pm->target != cm->target || !mr->pos) {
            continue;
        }
        if (!vec3s_jump(&pm->pos, &cm->pos, AC1_INTERP_CUT_MARK)) {
            lerp_vec3s_to_ptr(mr->pos, &pm->pos, &cm->pos, num, den);
        }
    }

    if (desc->compass && c->has_compass && p->has_compass) {
        *desc->compass = Ac1Interp_LerpAngle12(p->compass, c->compass, num, den);
    }
}

void Ac1Interp_Restore(Ac1InterpState *st, const Ac1InterpDesc *desc) {
    const Ac1InterpSnap *c;
    int i, j;

    if (!st || !desc) {
        return;
    }
    c = &st->curr;

    for (i = 0; i < c->cam_count; i++) {
        if (desc->cams[i].pos && desc->cams[i].ang) {
            copy_vec3s_to_ptr(desc->cams[i].pos, &c->cams[i].pos);
            copy_vec3s_to_ptr(desc->cams[i].ang, &c->cams[i].ang);
        }
        if (desc->cams[i].sight_pitch && c->cams[i].has_sight_pitch) {
            *desc->cams[i].sight_pitch = c->cams[i].sight_pitch;
        }
    }

    for (i = 0; i < c->actor_count; i++) {
        const Ac1InterpActorRef *ar = &desc->actors[i];
        const Ac1InterpActorSnap *ca = &c->actors[i];
        if (ca->key && ar->pos && ar->rot) {
            copy_vec3s_to_ptr(ar->pos, &ca->pos);
            copy_vec3s_to_ptr(ar->rot, &ca->rot);
            if (ar->shadow_y) {
                *ar->shadow_y = ca->shadow_y;
            }
        }
    }

    if (desc->get_part) {
        for (i = 0; i < c->inst_count; i++) {
            const Ac1InterpInstRef *ir = &desc->insts[i];
            const Ac1InterpInstSnap *ci = &c->insts[i];
            if (!ci->valid || !ir->parts || ir->slot != ci->slot || ir->model != ci->model) {
                continue;
            }
            for (j = 0; j < ci->nparts; j++) {
                Ac1InterpPartPtrs pv;
                const Ac1InterpPartSnap *cp = &ci->parts[j];
                desc->get_part(ir->parts, j, &pv);
                memcpy(pv.trans, cp->trans, sizeof(cp->trans));
                memcpy(pv.rot, cp->rot, sizeof(cp->rot));
                memcpy(pv.scale, cp->scale, sizeof(cp->scale));
                memcpy(pv.m, cp->m, sizeof(cp->m));
                memcpy(pv.world_m, cp->world_m, sizeof(cp->world_m));
                memcpy(pv.world_t, cp->world_t, sizeof(cp->world_t));
                *pv.flags = cp->flags;
            }
        }
    }

    for (i = 0; i < c->wobj_count; i++) {
        const Ac1InterpWorldObjRef *wr = &desc->wobjs[i];
        const Ac1InterpWorldObjSnap *cw = &c->wobjs[i];
        if (cw->active && wr->pos && wr->rot) {
            copy_vec3s_to_ptr(wr->pos, &cw->pos);
            copy_vec3s_to_ptr(wr->rot, &cw->rot);
        }
    }

    for (i = 0; i < c->eff_count; i++) {
        const Ac1InterpEffRef *er = &desc->effs[i];
        const Ac1InterpEffSnap *ce = &c->effs[i];
        if (ce->active && er->pos) {
            copy_vec3s_to_ptr(er->pos, &ce->pos);
            if (ce->has_vec && er->vec) {
                copy_vec3s_to_ptr(er->vec, &ce->vec);
            }
        }
    }

    for (i = 0; i < c->spr_count; i++) {
        const Ac1InterpSprRef *sr = &desc->sprs[i];
        const Ac1InterpSprSnap *cs = &c->sprs[i];
        if (cs->type != -1 && sr->pos) {
            copy_vec3s_to_ptr(sr->pos, &cs->pos);
        }
    }

    for (i = 0; i < c->mark_count; i++) {
        const Ac1InterpMarkRef *mr = &desc->marks[i];
        const Ac1InterpMarkSnap *cm = &c->marks[i];
        if (cm->target && mr->pos) {
            copy_vec3s_to_ptr(mr->pos, &cm->pos);
        }
    }

    if (desc->compass && c->has_compass) {
        *desc->compass = c->compass;
    }
}

void Ac1Interp_CaptureCompass(Ac1InterpState *st, const Ac1InterpDesc *desc) {
    if (!st || !desc || !desc->compass) {
        return;
    }
    st->curr.has_compass = 1;
    st->curr.compass = *desc->compass;
}

void Ac1Interp_Commit(Ac1InterpState *st, uint32_t frame_num) {
    if (!st) {
        return;
    }
    st->prev = st->curr;
    st->has_prev = 1;
    st->prev_frame = frame_num;
}
