#ifndef HOST_INPUT_H
#define HOST_INPUT_H

#include <stdint.h>
#include <SDL3/SDL.h>

/* Multi-controller SDL3 input + keyboard mapping for PS1 digital pads. */

void Host_InputInit(int split_pads);
void Host_InputSetSplitPads(int enable);
int Host_InputGetSplitPads(void);
void Host_InputShutdown(void);
void Host_InputHandleEvent(const SDL_Event *ev);
void Host_InputPoll(int no_window);
void Host_InputOnFocusLost(void);
void Host_InputOnFocusGained(void);
int Host_InputAddPress(const char *spec);
void Host_InputSetDeadzonePct(int pct);
void Host_InputSetAnalogCurve(int blended);
void Host_InputSetVibration(int enabled);
void Host_RumbleDebugState(int port, uint8_t *out_small, uint8_t *out_large, int *out_frames);
void Host_InputSetMouseAim(int enabled, int sens, int invert_y);
void Host_InputSetKbmBinds(const int *binds, int count);
void Host_InputSetMouseCaptured(int captured);
int Host_InputShouldCaptureMouse(void);
unsigned short Host_InputMapKbmMenu(const int *binds, int mouse_aim, const bool *keys,
                                    unsigned int mouse_buttons, int wheel_up, int wheel_dn);
unsigned short Host_InputMapTextNav(int flags, const bool *keys);
void Host_InputResetLogBudget(void);
int Host_InputControllerCount(void);
void Host_InputSetTouchState(unsigned short buttons, int lx, int ly, int rx, int ry);

#endif /* HOST_INPUT_H */
