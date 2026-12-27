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

#endif /* HOST_MOD_H */
