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
typedef struct {
    int deadzone_pct;
    int twist_deadzone_pct;
    int curve;
    int invert_y;
    int twist_enabled;
    int throttle_mode;
    int sens;
} HostStickEvalConfig;
void Host_InputSetFlightStickConfig(int enabled, int deadzone_pct, int twist_deadzone_pct,
                                    int curve, int invert_y, int twist_enabled,
                                    int throttle_mode, int sens);
void Host_InputSetStickBinds(const int *binds, int count);
int Host_InputRescaleAxis1D(int raw, int deadzone_pct, int analog_curve);
void Host_InputAxisLatchInit(int *latched, int *init_val, int raw_val, int is_trigger);
int Host_InputAxisLatchFilter(int *latched, int init_val, int raw_val, int is_trigger);
void Host_InputEvalFlightStick(const int *axes, int naxes, uint32_t btn_mask, Uint8 hat0,
                               const HostStickEvalConfig *cfg, const int *binds,
                               unsigned int *out_action_mask, int *out_strength,
                               unsigned int *out_analog_mask);
int Host_InputFlightStickIsActive(const int *axes, int naxes, uint32_t btn_mask,
                                  Uint8 hat0, int twist_enabled);
void Host_InputSetMouseCaptured(int captured);
int Host_InputShouldCaptureMouse(void);
unsigned short Host_InputMapKbmMenu(const int *binds, int mouse_aim, const bool *keys,
                                    unsigned int mouse_buttons, int wheel_up, int wheel_dn);
unsigned short Host_InputMapTextNav(int flags, const bool *keys);
void Host_InputResetLogBudget(void);
int Host_InputControllerCount(void);
void Host_InputSetTouchState(unsigned short buttons, int lx, int ly, int rx, int ry);

#endif /* HOST_INPUT_H */
