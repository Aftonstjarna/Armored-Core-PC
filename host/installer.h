#ifndef HOST_INSTALLER_H
#define HOST_INSTALLER_H

#include <stddef.h>

#define AC_INSTALLER_CANCELLED 0
#define AC_INSTALLER_LAUNCH    1
#define AC_INSTALLER_ERROR    (-1)

#ifdef __cplusplus
extern "C" {
#endif

/* Launch the embedded Rust disc installer GUI.
 * Returns AC_INSTALLER_LAUNCH (1) when the user clicks "Launch Game",
 * AC_INSTALLER_CANCELLED (0) when closed without launching, or
 * AC_INSTALLER_ERROR (-1) on failure. */
int ac_installer_run_gui(
    const char *default_out_dir,
    int first_run,
    char *out_dir_buf,
    size_t out_dir_buf_len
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

#ifdef __cplusplus
}
#endif

#endif /* HOST_INSTALLER_H */
