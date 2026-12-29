#ifndef HOST_ANDROID_BRIDGE_H
#define HOST_ANDROID_BRIDGE_H

#include <stddef.h>

/* Returns the app's persistent writable storage root with trailing '/' on Android,
 * or "" on non-Android platforms. */
const char *Host_AndroidStorageRoot(void);

/* Shows the Android first-run preset + Storage Access Framework disc picker on the UI thread.
 * Returns 1 when a disc path was selected (filling out_path and *out_preset: 1=Modern, 2=Original),
 * 0 when cancelled by the user, or -1 on error / non-Android platforms. */
int Host_AndroidPickDisc(const char *default_out_dir, char *out_path, size_t out_path_len, int *out_preset);

/* Triggers a short haptic tick on Android (duration in ms); no-op elsewhere. */
void Host_AndroidHapticTick(int duration_ms);

/* RetroTouch overlay control hooks (no-op on non-Android platforms). */
void Host_AndroidTouchSetMode(int mode);      /* 0 = OFF, 1 = GAMEPLAY */
void Host_AndroidTouchSetHaptics(int enabled);
void Host_AndroidTouchResetInput(void);
void Host_AndroidTouchResetLayout(void);
void Host_AndroidTouchOpenEditor(void);

/* Opens the Android locale pack installer dialog (Japanese or PT-BR) on the UI thread;
 * no-op on non-Android platforms. */
void Host_AndroidOpenLocaleInstaller(const char *base_disc_path, const char *locale_root_dir);

#endif /* HOST_ANDROID_BRIDGE_H */
