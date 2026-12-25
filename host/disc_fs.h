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

#endif /* HOST_DISC_FS_H */
