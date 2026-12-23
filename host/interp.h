#ifndef HOST_INTERP_H
#define HOST_INTERP_H

#include <stdint.h>

#define AC1_INTERP_MAX_CAMS   2
#define AC1_INTERP_MAX_ACTORS 16
#define AC1_INTERP_MAX_INSTS  32
#define AC1_INTERP_MAX_PARTS  64
#define AC1_INTERP_MAX_WOBJS  512
#define AC1_INTERP_MAX_EFFS   256
#define AC1_INTERP_MAX_SPRS   256
#define AC1_INTERP_MAX_MARKS  8

#define AC1_INTERP_CUT_CAM    3072
#define AC1_INTERP_CUT_ACTOR  2048
#define AC1_INTERP_CUT_WOBJ   1024
#define AC1_INTERP_CUT_EFF    2048
#define AC1_INTERP_CUT_SPR    1024
#define AC1_INTERP_CUT_MARK   2048

typedef struct Ac1InterpVec3s {
    int16_t vx, vy, vz;
} Ac1InterpVec3s;

typedef struct Ac1InterpCamRef {
    int16_t *pos;         /* vx, vy, vz */
    int16_t *ang;         /* world-space look-at target (vx, vy, vz) */
    int16_t *sight_pitch; /* optional per-camera sight pitch */
} Ac1InterpCamRef;

typedef struct Ac1InterpActorRef {
    const void *key;
    int16_t *pos;      /* vx, vy, vz */
    int16_t *rot;      /* vx, vy, vz */
    int16_t *shadow_y; /* optional, may be NULL */
    int16_t tmd;
} Ac1InterpActorRef;

typedef struct Ac1InterpPartPtrs {
    uint16_t *trans;   /* 3 elements */
    uint16_t *rot;     /* 3 elements */
    int16_t *scale;    /* 3 elements */
    int16_t *m;        /* 3x3 row-major */
    int16_t *world_m;  /* 3x3 row-major */
    int32_t *world_t;  /* 3 elements */
    uint16_t *flags;
} Ac1InterpPartPtrs;

typedef struct Ac1InterpInstRef {
    const void *slot;
    void *parts;
    uint16_t model;
    uint8_t valid;
    uint8_t nparts;
} Ac1InterpInstRef;

typedef struct Ac1InterpWorldObjRef {
    int16_t *pos; /* vx, vy, vz */
    int16_t *rot; /* vx, vy, vz */
    int16_t tmd;
    uint8_t active;
} Ac1InterpWorldObjRef;

typedef struct Ac1InterpEffRef {
    int16_t *pos;     /* vx, vy, vz */
    int16_t *vec;     /* optional secondary vector (endpos or rot) */
    uint8_t active;
    uint8_t kind;
    uint8_t has_vec;
    uint8_t vec_is_angle;
} Ac1InterpEffRef;

typedef struct Ac1InterpSprRef {
    int16_t *pos; /* x, y, z */
    int16_t type;
    uint16_t id;
} Ac1InterpSprRef;

typedef struct Ac1InterpMarkRef {
    const void *target;
    int16_t *pos; /* vx, vy, vz */
} Ac1InterpMarkRef;

typedef struct Ac1InterpDesc {
    int cam_count;
    Ac1InterpCamRef cams[AC1_INTERP_MAX_CAMS];

    int actor_count;
    Ac1InterpActorRef actors[AC1_INTERP_MAX_ACTORS];

    int inst_count;
    Ac1InterpInstRef insts[AC1_INTERP_MAX_INSTS];
    void (*get_part)(void *parts, int idx, Ac1InterpPartPtrs *out);
    void (*compose_fn)(void *parts, int nparts);

    int wobj_count;
    Ac1InterpWorldObjRef wobjs[AC1_INTERP_MAX_WOBJS];

    int eff_count;
    Ac1InterpEffRef effs[AC1_INTERP_MAX_EFFS];

    int spr_count;
    Ac1InterpSprRef sprs[AC1_INTERP_MAX_SPRS];

    int mark_count;
    Ac1InterpMarkRef marks[AC1_INTERP_MAX_MARKS];

    int16_t *compass;     /* optional */
} Ac1InterpDesc;

typedef struct Ac1InterpCamSnap {
    Ac1InterpVec3s pos;
    Ac1InterpVec3s ang;
    int16_t sight_pitch;
    uint8_t has_sight_pitch;
} Ac1InterpCamSnap;

typedef struct Ac1InterpActorSnap {
    const void *key;
    Ac1InterpVec3s pos;
    Ac1InterpVec3s rot;
    int16_t shadow_y;
    int16_t tmd;
} Ac1InterpActorSnap;

typedef struct Ac1InterpPartSnap {
    uint16_t trans[3];
    uint16_t rot[3];
    int16_t scale[3];
    int16_t m[9];
    int16_t world_m[9];
    int32_t world_t[3];
    uint16_t flags;
} Ac1InterpPartSnap;

typedef struct Ac1InterpInstSnap {
    const void *slot;
    uint16_t model;
    uint8_t valid;
    uint8_t nparts;
    Ac1InterpPartSnap parts[AC1_INTERP_MAX_PARTS];
} Ac1InterpInstSnap;

typedef struct Ac1InterpWorldObjSnap {
    Ac1InterpVec3s pos;
    Ac1InterpVec3s rot;
    int16_t tmd;
    uint8_t active;
} Ac1InterpWorldObjSnap;

typedef struct Ac1InterpEffSnap {
    Ac1InterpVec3s pos;
    Ac1InterpVec3s vec;
    uint8_t active;
    uint8_t kind;
    uint8_t has_vec;
    uint8_t vec_is_angle;
} Ac1InterpEffSnap;

typedef struct Ac1InterpSprSnap {
    Ac1InterpVec3s pos;
    int16_t type;
    uint16_t id;
} Ac1InterpSprSnap;

typedef struct Ac1InterpMarkSnap {
    const void *target;
    Ac1InterpVec3s pos;
} Ac1InterpMarkSnap;

typedef struct Ac1InterpSnap {
    int cam_count;
    Ac1InterpCamSnap cams[AC1_INTERP_MAX_CAMS];
    int actor_count;
    Ac1InterpActorSnap actors[AC1_INTERP_MAX_ACTORS];
    int inst_count;
    Ac1InterpInstSnap insts[AC1_INTERP_MAX_INSTS];
    int wobj_count;
    Ac1InterpWorldObjSnap wobjs[AC1_INTERP_MAX_WOBJS];
    int eff_count;
    Ac1InterpEffSnap effs[AC1_INTERP_MAX_EFFS];
    int spr_count;
    Ac1InterpSprSnap sprs[AC1_INTERP_MAX_SPRS];
    int mark_count;
    Ac1InterpMarkSnap marks[AC1_INTERP_MAX_MARKS];
    int16_t compass;
    uint8_t has_compass;
} Ac1InterpSnap;

typedef struct Ac1InterpState {
    int has_prev;
    int can_interp;
    uint32_t prev_frame;
    Ac1InterpSnap prev;
    Ac1InterpSnap curr;
} Ac1InterpState;

int Host_InterpMode(void);
int Host_InterpIsEnabled(void);
int16_t Ac1Interp_LerpS16(int16_t a, int16_t b, int num, int den);
int16_t Ac1Interp_LerpAngle12(int16_t a, int16_t b, int num, int den);
int Ac1Interp_JumpTooFar(const int16_t a[3], const int16_t b[3], int max_manhattan);

void Ac1Interp_Reset(Ac1InterpState *st);
void Ac1Interp_Capture(Ac1InterpState *st, const Ac1InterpDesc *desc, uint32_t frame_num);
void Ac1Interp_Apply(Ac1InterpState *st, const Ac1InterpDesc *desc, int num, int den);
void Ac1Interp_Restore(Ac1InterpState *st, const Ac1InterpDesc *desc);
void Ac1Interp_CaptureCompass(Ac1InterpState *st, const Ac1InterpDesc *desc);
void Ac1Interp_Commit(Ac1InterpState *st, uint32_t frame_num);

#endif /* HOST_INTERP_H */
