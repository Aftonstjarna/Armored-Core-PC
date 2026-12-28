#ifndef HOST_TOUCH_CONTROLS_H
#define HOST_TOUCH_CONTROLS_H

/* Thread-safe input and mode bridge between RetroTouch (Android UI thread)
 * and the SDL/game thread (host/host.c + host/input.c). */

unsigned short Host_TouchActionBit(const char *action_id);

void Host_TouchOnAction(const char *action_id, int pressed);
void Host_TouchOnMove(float x, float y);
void Host_TouchOnStick(const char *action_id, float x, float y);
void Host_TouchOnLook(float dx, float dy);
void Host_TouchOnEditorChanged(int editing);

int Host_TouchIsEditing(void);
void Host_TouchSetPlatformDefault(int is_mobile);
int Host_TouchWantOverlay(int is_mobile, int ctrl_count, int pause_overlay_open, int text_input_active);
void Host_TouchSyncOverlay(int pause_overlay_open, int text_input_active);

void Host_TouchClearLocal(void);
void Host_TouchResetState(void);
void Host_TouchResetLayout(void);
void Host_TouchOpenEditor(void);

void Host_TouchTick(void);
void Host_TouchGetState(unsigned short *out_buttons, int *out_lx, int *out_ly, int *out_rx, int *out_ry);

#endif /* HOST_TOUCH_CONTROLS_H */
