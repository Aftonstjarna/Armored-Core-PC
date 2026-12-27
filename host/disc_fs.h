#ifndef HOST_DISC_FS_H
#define HOST_DISC_FS_H

#include <stddef.h>

/* Disc filesystem backend implementing the Host_Pak* interface used by psyq/libcd.c.
 * Supports both extracted directories (<assets_dir>/disc_index.txt + disc/) and direct
 * disc image reading (.chd, .cue, .bin, .img, .iso) via registered HostPakImageOps. */

typedef struct {
    void *(*open)(const char *image_path, char *err_buf, size_t err_buf_len);
    void (*close)(void *handle);
    int (*file_count)(const void *handle);
    int (*get_file)(
        const void *handle,
        int index,
        int *lba_out,
        int *sectors_out,
        int *size_out,
        int *is_xa_out,
        char *path_buf,
        size_t path_buf_len
    );
    int (*read_sector)(void *handle, int lba, int is_xa, unsigned char *body_2336);
} HostPakImageOps;

void Host_PakRegisterImageOps(const HostPakImageOps *ops);
int Host_PakOpenDir(const char *assets_dir);
int Host_PakOpenImage(const char *image_path);
void Host_PakClose(void);
int Host_PakFind(const char *ps1_path, int *lba_out, int *size_out);
int Host_PakFileAt(int lba, int *sectors_out);
const char *Host_PakFilePath(int file_id);
int Host_PakEntryCount(void);
int Host_PakGetEntry(int index, int *lba_out, int *sectors_out, int *is_xa_out, char *path_out, size_t path_out_sz);
int Host_PakSector(int lba, unsigned char *body);

/* Voice/FMV, subtitle, and UI menu locale overlay support (e.g. assets/ac1/locale/jp/). */
void Host_PakSetOverlayDir(const char *dir);
void Host_PakSetVoiceOverlayDir(const char *dir);
void Host_PakSetSubOverlayDir(const char *dir);
void Host_PakSetFmvOverlayDir(const char *dir);
void Host_PakSetUiOverlayDir(const char *dir);
const char *Host_PakGetVoiceOverlayDir(void);
const char *Host_PakGetSubOverlayDir(void);
const char *Host_PakGetFmvOverlayDir(void);
const char *Host_PakGetUiOverlayDir(void);
void Host_PakSetVoiceLang(int lang);
int Host_PakHasVoicePack(void);
int Host_PakHasFmvPack(void);
int Host_PakHasUiPack(void);
int Host_PakHasSubPack(void);
int Host_PakHasSubFont(void);
int Host_PakLoadSubFont(void *dst, int max_bytes);
int Host_PakLoadSubTable(int diff_idx, void *dst, int max_bytes);
int Host_PakHasJpSubPack(void);
int Host_PakLoadJpSubFont(void *dst, int max_bytes);
int Host_PakLoadJpSubTable(int diff_idx, void *dst, int max_bytes);
int Host_PakFileSectors(int file_id);
int Host_PakFileBaseLba(int file_id);
int Host_PakFileSector(int file_id, int rel_sector, unsigned char *body);
void Host_PakBindXaTable(unsigned short (*xa_table)[18]);
void Host_PakBindFdatMount(unsigned char *loc4, int *size_out, unsigned short *tbl, int entry_count);
void Host_PakBindUiArchiveMount(int slot_idx, const char *rel_path, unsigned char *loc4, int *size_out, unsigned short *tbl, int entry_count);
void Host_PakSyncXaDurations(void);

/* Layered mod disc/ overrides (highest priority above locale overlays and base disc). */
void Host_PakClearModOverlays(void);
int Host_PakAddModOverlay(const char *disc_dir);
void Host_PakCommitModOverlays(void);

#endif /* HOST_DISC_FS_H */
