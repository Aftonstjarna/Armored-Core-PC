#ifndef HOST_INSTALLER_H
#define HOST_INSTALLER_H

#include <stddef.h>

#define AC_INSTALLER_CANCELLED   0
#define AC_INSTALLER_LAUNCH_DIR  1
#define AC_INSTALLER_LAUNCH_DISC 2
#define AC_INSTALLER_ERROR       (-1)

#define AC_INSTALLER_PRESET_KEEP     0
#define AC_INSTALLER_PRESET_MODERN   1
#define AC_INSTALLER_PRESET_ORIGINAL 2

typedef struct {
    int preset;          /* in/out: AC_INSTALLER_PRESET_* */
    int portable;        /* in/out: 0 = standard user data dir, 1 = portable next to binary */
    int apply_options;   /* out: 1 if user launched or completed asset extraction */
    const char *game_id; /* in: optional game id for mod filtering (e.g. "ac1") */
    const char *exe_dir; /* in: optional executable directory for companion mods/ */
    const char *data_dir;/* in: optional user data directory for user mods/ */
} AcInstallerOptions;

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
    size_t out_path_buf_len,
    AcInstallerOptions *opts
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

typedef void (*AcInstallerProgressFn)(float fraction, const char *message, void *user_data);

/* Install a Japanese voice pack overlay from an .xdelta/.vcdiff patch (with a clean USA disc),
 * a Japan retail disc (spliced onto USA GG/COM/FDAT.T, plus JP subtitles and font), a PT-BR
 * fan translation disc, or a pre-patched disc image.
 * If out_dir ends with "/locale", installs into "<out_dir>/<code>".
 * base_disc_path is optional when "<assets>/disc/GG/COM/FDAT.T" exists.
 * Returns 0 on success, 1 on error. */
int ac_installer_install_undub_cli(
    const char *disc_path,
    const char *patch_path,
    const char *base_disc_path,
    const char *out_dir
);

/* Extended locale pack installer with progress callback and output code/message buffers.
 * Returns 0 on success, 1 on error. */
int ac_installer_install_locale_ex(
    const char *disc_path,
    const char *patch_path,
    const char *base_disc_path,
    const char *out_dir,
    AcInstallerProgressFn progress_cb,
    void *user_data,
    char *out_code_buf,
    size_t out_code_buf_len,
    char *out_msg_buf,
    size_t out_msg_buf_len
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
