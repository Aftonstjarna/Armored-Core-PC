#ifndef HOST_INSTALLER_H
#define HOST_INSTALLER_H

#include <stddef.h>

#define AC_INSTALLER_CANCELLED   0
#define AC_INSTALLER_LAUNCH_DIR  1
#define AC_INSTALLER_LAUNCH_DISC 2
#define AC_INSTALLER_ERROR       (-1)

#ifdef __cplusplus
extern "C" {
#endif

/* Launch the embedded Rust disc installer GUI.
 * Returns AC_INSTALLER_LAUNCH_DIR (1) to boot from an extracted assets dir,
 * AC_INSTALLER_LAUNCH_DISC (2) to read directly from a disc image,
 * AC_INSTALLER_CANCELLED (0) when closed without launching, or
 * AC_INSTALLER_ERROR (-1) on failure. */
int ac_installer_run_gui(
    const char *default_out_dir,
    int first_run,
    char *out_path_buf,
    size_t out_path_buf_len
);

/* Extract or verify a disc image headlessly (returns 0 on success, 1 on error). */
int ac_installer_extract_cli(
    const char *image_path,
    const char *out_dir,
    int verify_only
);

/* Extract a .chd disc image to .cue/.bin headlessly (returns 0 on success, 1 on error). */
int ac_installer_extract_chd_cli(
    const char *chd_path,
    const char *out_path
);

/* Direct disc image reading (.chd, .cue, .bin, .img, .iso). */
void *ac_disc_open(const char *image_path, char *err_buf, size_t err_buf_len);
void ac_disc_close(void *handle);
int ac_disc_file_count(const void *handle);
int ac_disc_get_file(
    const void *handle,
    int index,
    int *lba_out,
    int *sectors_out,
    int *size_out,
    int *is_xa_out,
    char *path_buf,
    size_t path_buf_len
);
int ac_disc_read_sector(void *handle, int lba, int is_xa, unsigned char *body_2336);

#ifdef __cplusplus
}
#endif

#endif /* HOST_INSTALLER_H */
