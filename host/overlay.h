#ifndef HOST_OVERLAY_H
#define HOST_OVERLAY_H

#include <SDL3/SDL.h>
#include <stdint.h>

void Host_OverlayClose(void);
void Host_OverlayToggle(void);
int Host_OverlayIsOpen(void);
int Host_OverlayIsVisible(void);
int Host_OverlayHandleEvent(const SDL_Event *ev);
void Host_OverlayTick(void);
void Host_OverlayToast(const char *title, const char *desc);
void Host_OverlayComposite(uint32_t *px, int w, int h);
void Host_OverlayRenderArgb(uint32_t *px, int w, int h);

#endif /* HOST_OVERLAY_H */
