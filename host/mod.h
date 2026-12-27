#ifndef HOST_MOD_H
#define HOST_MOD_H

#include <stdint.h>

#define AC_MOD_MAX       64
#define AC_MOD_MAX_DEPS  16
#define AC_MOD_MAX_FILES 32

typedef enum {
    AC_MOD_SCOPE_COSMETIC = 0,
    AC_MOD_SCOPE_GAMEPLAY = 1
} AcModScope;

typedef enum {
    AC_MOD_OK              = 0,
    AC_MOD_ERR_JSON        = 1,
    AC_MOD_ERR_VERSION     = 2,
    AC_MOD_ERR_MISSING_DEP = 3,
    AC_MOD_ERR_CONFLICT    = 4
} AcModStatus;

typedef struct {
    char id[64];
    char name[64];
    char version[32];
    char author[64];
    char description[192];
    char dir[1024];
    char min_port_version[32];
    AcModScope scope;
    int enabled;
    int active;
    AcModStatus status;
    char status_detail[128];
    int has_disc;
    int has_textures;
    int has_music;
    int has_cutscenes;
    int has_locale;
    int require_count;
    char requires_ids[AC_MOD_MAX_DEPS][64];
    int conflict_count;
    char conflicts_ids[AC_MOD_MAX_DEPS][64];
    int part_file_count;
    char part_files[AC_MOD_MAX_FILES][256];
    int mission_file_count;
    char mission_files[AC_MOD_MAX_FILES][256];
} AcModInfo;

typedef void (*AcModJsonFileFn)(const char *mod_id, const char *file_path,
                                const void *cjson_root, void *user);

/* Lifecycle. game_id is e.g. "ac1", "acpp", or "moa". */
int Host_ModInit(const char *game_id, const char *port_version,
                 const char *exe_dir, const char *data_dir,
                 const char *override_mods_dir, int disabled_safe_mode);
int Host_ModReload(void);
void Host_ModRevalidate(void);
void Host_ModApply(void);
int Host_ModSaveOrder(void);
void Host_ModShutdown(void);

/* Optional hook fired at the end of Host_ModApply() for host subsystems
 * (music, cutscenes, achievements) without linking them into standalone tests. */
void Host_ModSetApplyCallback(void (*cb)(void));

/* Optional game-side hook fired right after the host callback in Host_ModApply()
 * so game code (e.g. AC1 part/mission overrides) can rebuild its tables. */
void Host_ModSetGameApplyCallback(void (*cb)(void));

/* Inspection and UI controls. Order is low-to-high priority. */
int Host_ModCount(void);
const AcModInfo *Host_ModGet(int idx);
const AcModInfo *Host_ModFind(const char *id);
int Host_ModSetEnabled(int idx, int enabled);
int Host_ModMove(int idx, int delta);
int Host_ModIsSafeMode(void);
const char *Host_ModOrderPath(void);
const char *Host_ModStatusLabel(AcModStatus status);

/* Safety and multiplayer sync. */
int Host_ModHasGameplayMods(void);
uint64_t Host_ModGameplayHash(void);
int Host_ModCompareSemver(const char *a, const char *b);

/* Extension iterators for game-specific part and mission loaders. */
int Host_ModForEachPartFile(AcModJsonFileFn cb, void *user);
int Host_ModForEachMissionFile(AcModJsonFileFn cb, void *user);

/* Game-agnostic unlimited custom part registry & JSON save sidecar. */
typedef enum {
    AC_MOD_AVAIL_SHOP   = 0,
    AC_MOD_AVAIL_OWNED  = 1,
    AC_MOD_AVAIL_HIDDEN = 2
} AcModPartAvail;

typedef struct {
    char full_key[128];   /* "<mod_id>:<part_id>" */
    char mod_id[64];
    char part_id[64];
    int32_t category;     /* game-defined category */
    int32_t sub_category; /* game-defined subcategory */
    int32_t local_id;     /* game-defined 32-bit ID (no u8/s8 limit) */
    int default_avail;    /* AcModPartAvail */
    int32_t owned_count;
    int32_t shop_count;
} AcModPartEntry;

void Host_ModPartsClear(void);
int Host_ModPartsRegister(const char *mod_id, const char *part_id,
                          int32_t category, int32_t sub_category,
                          int32_t local_id, int default_avail);
int Host_ModPartsCount(void);
const AcModPartEntry *Host_ModPartsGet(int idx);
int Host_ModPartsFindByKey(const char *full_key);
int Host_ModPartsFindByLocal(int32_t category, int32_t sub_category, int32_t local_id);
int Host_ModPartsSetCounts(int idx, int32_t owned_count, int32_t shop_count);
void Host_ModPartsResetInventory(void);
void Host_ModPartsSetEquipped(const char *slot_name, const char *full_key);
const char *Host_ModPartsGetEquipped(const char *slot_name);
int Host_ModStateSave(const char *path);
int Host_ModStateLoad(const char *path);

/* Game-agnostic unlimited custom mail registry (persisted in save sidecar). */
typedef enum {
    AC_MOD_MAIL_TRIG_ALWAYS               = 0,
    AC_MOD_MAIL_TRIG_FINAL_COMPLETE       = 1,
    AC_MOD_MAIL_TRIG_MISSION_CLEAR        = 2,
    AC_MOD_MAIL_TRIG_SORTIES              = 3,
    AC_MOD_MAIL_TRIG_CUSTOM_MISSION_CLEAR = 4
} AcModMailTrigger;

typedef struct {
    char full_key[128];        /* "<mod_id>:<mail_id>" */
    char mod_id[64];
    char mail_id[64];
    char subject[64];
    char header[128];
    char body[1024];
    char reward_part_key[128]; /* optional "<mod_id>:<part_id>" */
    char trigger_key[128];     /* optional custom mission full_key */
    int trigger_type;          /* AcModMailTrigger */
    int32_t trigger_param;
    int delivered;
    int read;
    int claimed;
} AcModMailEntry;

void Host_ModMailsClear(void);
int Host_ModMailsRegister(const char *mod_id, const char *mail_id,
                          const char *subject, const char *header,
                          const char *body, int trigger_type,
                          int32_t trigger_param, const char *reward_part_key);
int Host_ModMailsSetTriggerKey(int idx, const char *trigger_key);
int Host_ModMailsCount(void);
const AcModMailEntry *Host_ModMailsGet(int idx);
int Host_ModMailsFindByKey(const char *full_key);
int Host_ModMailsSetState(int idx, int delivered, int read, int claimed);
void Host_ModMailsResetState(void);
int Host_ModMailsClaimReward(int idx);

/* Game-agnostic unlimited custom mission registry (persisted in save sidecar). */
typedef struct {
    char full_key[128]; /* "<mod_id>:<mission_id>" */
    char mod_id[64];
    char mission_id[64];
    int32_t local_id;   /* game-assigned 32-bit index */
    int accepted;
    int cleared;
    int failed;
    int32_t plays;
} AcModMissionEntry;

void Host_ModMissionsClear(void);
int Host_ModMissionsRegister(const char *mod_id, const char *mission_id, int32_t local_id);
int Host_ModMissionsCount(void);
const AcModMissionEntry *Host_ModMissionsGet(int idx);
int Host_ModMissionsFindByKey(const char *full_key);
int Host_ModMissionsFindByLocal(int32_t local_id);
int Host_ModMissionsSetAccepted(int idx, int accepted);
int Host_ModMissionsRecordResult(int idx, int won);
int Host_ModMissionsSetState(int idx, int accepted, int cleared, int failed, int32_t plays);
void Host_ModMissionsResetState(void);

#endif /* HOST_MOD_H */
