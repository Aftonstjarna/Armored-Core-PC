#ifndef HOST_TOUCH_CONTROLS_H
#define HOST_TOUCH_CONTROLS_H

#include <SDL3/SDL.h>
#include <stddef.h>

typedef enum {
    AC_TC_LSTICK = 0,
    AC_TC_DPAD,
    AC_TC_L1,
    AC_TC_L2,
    AC_TC_R1,
    AC_TC_R2,
    AC_TC_FACE,
    AC_TC_SELECT,
    AC_TC_MENU,
    AC_TC_START,
    AC_TC_COUNT
} AcTouchElemId;

void Host_TouchSyncConfig(void);
void Host_TouchResetLayout(void);
void Host_TouchSerializeLayout(char *out, size_t out_sz);
void Host_TouchGetElemPos(AcTouchElemId id, float *out_nx, float *out_ny);
void Host_TouchSetElemPos(AcTouchElemId id, float nx, float ny);

void Host_TouchSetPlatformDefault(int is_mobile);
int Host_TouchIsVisible(void);
void Host_TouchSetViewport(int rw, int rh);

void Host_TouchEnterEdit(void);
void Host_TouchExitEdit(int save);
int Host_TouchIsEditing(void);

void Host_TouchResetFingers(void);
void Host_TouchTick(void);
int Host_TouchHandleEvent(const SDL_Event *ev);
int Host_TouchHandleEditEvent(const SDL_Event *ev);
void Host_TouchGetState(unsigned short *out_buttons, int *out_lx, int *out_ly, int *out_rx, int *out_ry);
void Host_TouchRender(SDL_Renderer *renderer);

#endif /* HOST_TOUCH_CONTROLS_H */
