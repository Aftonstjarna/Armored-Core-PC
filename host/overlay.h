#ifndef HOST_OVERLAY_H
#define HOST_OVERLAY_H

#include <SDL3/SDL.h>
#include <stdint.h>

void Host_OverlayOpen(int tab);
void Host_OverlayClose(void);
void Host_OverlaySaveIfDirty(void);
void Host_OverlayToggle(void);
int Host_OverlayIsOpen(void);
int Host_OverlayIsVisible(void);
int Host_OverlayIsEditing(void);
int Host_OverlayHandleEvent(const SDL_Event *ev);
void Host_OverlayTick(void);
void Host_OverlayToast(const char *title, const char *desc);
void Host_OverlayComposite(uint32_t *px, int w, int h);
void Host_OverlayRenderArgb(uint32_t *px, int w, int h);

/* Weak achievement provider hooks overridden by host/achievements.c when linked. */
int Host_AchCount(void);
int Host_AchInfo(int idx, const char **title, const char **desc, int *unlocked);

#endif /* HOST_OVERLAY_H */
