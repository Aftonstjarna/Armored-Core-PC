#ifndef HOST_OVERLAY_H
#define HOST_OVERLAY_H

#include <SDL3/SDL.h>
#include <stdint.h>

void Host_OverlayOpen(void);
void Host_OverlayClose(void);
void Host_OverlayToggle(void);
int Host_OverlayIsOpen(void);
int Host_OverlayIsVisible(void);
int Host_OverlayIsHudVisible(void);
void Host_OverlaySetTouchMenu(int enabled);
void Host_OverlaySetViewport(int rw, int rh);
int Host_OverlayHandleEvent(const SDL_Event *ev);
void Host_OverlayTick(void);
void Host_OverlayToast(const char *title, const char *desc);
void Host_OverlayComposite(uint32_t *px, int w, int h);
void Host_OverlayRenderArgb(uint32_t *px, int w, int h);
void Host_OverlayRenderSdl(SDL_Renderer *renderer);
void Host_OverlayDrawTextSdl(SDL_Renderer *renderer, int x, int y, int s, const char *txt, uint32_t rgb, float alpha);

#endif /* HOST_OVERLAY_H */
