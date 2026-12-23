#ifndef FDAT204_RENAME_H
#define FDAT204_RENAME_H

/* Disambiguate named overlay globals whose addresses differ from FDAT_202. */
#define gRenderGlobal f204_gRenderGlobal
#define gHeapTop f204_gHeapTop
#define gMission f204_gMission
#define gCdSyncCb f204_gCdSyncCb
#define gMsnNodes f204_gMsnNodes
#define gMsnActors f204_gMsnActors

/* Disambiguate the 12 overlay functions whose addresses overlap main/FDAT_201/FDAT_202. */
#define func_80051D14 f204_func_80051D14
#define func_80051FB0 f204_func_80051FB0
#define func_80055E20 f204_func_80055E20
#define func_800571F0 f204_func_800571F0
#define func_8006B250 f204_func_8006B250
#define func_8006D39C f204_func_8006D39C
#define func_800701D4 f204_func_800701D4
#define func_8007250C f204_func_8007250C
#define func_80074CA0 f204_func_80074CA0
#define func_800775B8 f204_func_800775B8
#define func_800783F8 f204_func_800783F8
#define func_80083DF0 f204_func_80083DF0

#endif /* FDAT204_RENAME_H */
