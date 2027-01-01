#ifndef HOST_HOST_H
#define HOST_HOST_H

#include <stdint.h>

#include "host/disc_fs.h"
#include "host/shot.h"

/* Host interface shared by psyq/, backend/, and game code. */

const char *Host_ExeDir(void);
const char *Host_DataDir(void);
const char *Host_AssetsDir(void);
const char *Host_BaseDiscPath(void);
void Host_RescanLocales(void);
void Host_RequestLocaleRescan(const char *toast_title, const char *toast_desc);
int Host_IsPortable(void);
void Host_SetPortable(int on);
int Host_IsHeadless(void);
void Host_PresentRgb32(const uint32_t *pixels, int w, int h);
int Host_PollCutsceneSkip(void);

void Host_DisplayOn(void);
void Host_VBlank(void);
void Host_CombatTickWait(void);
void Host_SubframeBegin(int fps_mode);
int Host_SubframeNext(int *out_num, int *out_den);
void Host_SubframeSync(void);
void Host_SubframeFinish(void);
void Host_PacerSetNudgeNs(int64_t nudge_ns);
void Host_PumpNetworkTick(void);
void Host_ResetVBlankClock(void);
unsigned long long Host_VBlankCount(void);
int Host_MoviesOn(void);
int Host_SkipStartupFmvs(void);
int Host_SkipStartupAll(void);
int Host_SoftResetConsumeSkipStartup(void);
int Host_CameraDistanceStep(void);
void Host_ApplyWindowConfig(void);
int Host_ResolveAutoScale(void);
void Host_UpdateAutoScale(void);
int Host_UiMargin(int w);
void Host_RequestLanDisconnect(void);
void Ac1_ApplyControlPreset(int analog);

#define AC_KEY_RS_UP       0x00010000u
#define AC_KEY_RS_DOWN     0x00020000u
#define AC_KEY_RS_LEFT     0x00040000u
#define AC_KEY_RS_RIGHT    0x00080000u
#define AC_KEY_RS_MASK     0x000F0000u
#define AC_KEY_LS_UP       0x00100000u
#define AC_KEY_LS_DOWN     0x00200000u
#define AC_KEY_LS_LEFT     0x00400000u
#define AC_KEY_LS_RIGHT    0x00800000u
#define AC_KEY_LS_MASK     0x00F00000u
#define AC_KEY_ANALOG_MASK (AC_KEY_RS_MASK | AC_KEY_LS_MASK)
#define AC_KEY_ALT_SHIFT   24u
#define AC_KEY_ALT_MASK    0x0F000000u
#define AC_KEY_PRI_MASK    0x00FFFFFFu

int Host_PadConnected(int port);
unsigned short Host_PadButtons(int port);
unsigned short Host_PadRawButtons(int port);
unsigned int Host_PadLeftStick(int port);
unsigned int Host_PadRightStick(int port);
unsigned int Host_PadStickBindMask(int port, int stick);
void Host_PadStickAxes(int port, int stick, int *out_x, int *out_y);
void Host_InputRescaleStick2D(int raw_x, int raw_y, int deadzone_pct, int analog_curve,
                              int *out_x, int *out_y);
unsigned int Host_InputStickToFourWayMask(int ax, int ay);
void Host_InputResetLogBudget(void);
void Host_InputSetCombatMode(int mode);
unsigned int Host_InputKbmActionMask(void);
unsigned int Host_InputStickActionMask(void);
int Host_InputStickActionStrength(int act);
int Host_InputStickActionIsAnalog(int act);
int Host_InputStickHasAnalogTurn(void);
int Host_InputFlightStickCount(void);
const char *Host_InputFlightStickName(void);
void Host_InputBeginRebind(void);
void Host_InputBeginStickRebind(void);
int Host_InputIsRebinding(void);
int Host_InputPollRebind(int *out_code);
void Host_InputCancelRebind(void);
void Host_InputRescanDevices(void);
void Host_RumbleTrigger(int port, int intensity, int frames);
void Host_RumbleTick(void);
void Host_RumbleStop(int port);
void Host_RumbleStopAll(void);

#define HOST_TEXT_FLAG_CAPTURE_ESC  1
#define HOST_TEXT_FLAG_ALLOW_ARROWS 2

#define HOST_TEXT_KEY_NONE      0
#define HOST_TEXT_KEY_BACKSPACE 1
#define HOST_TEXT_KEY_DELETE    2
#define HOST_TEXT_KEY_ENTER     3
#define HOST_TEXT_KEY_ESCAPE    4
#define HOST_TEXT_KEY_END       5
#define HOST_TEXT_KEY_CONFIRM   6

typedef struct {
    int key;
    char ch;
} HostTextEvent;

void Host_TextInputStart(int flags);
void Host_TextInputKeepAlive(int flags);
void Host_TextInputStop(void);
int Host_TextInputIsActive(void);
int Host_TextInputCapturesEscape(void);
int Host_TextInputPoll(HostTextEvent *out);
void Host_MouseAimReset(void);
void Host_MouseAimTick(int active, int cockpit, int current_ac_pitch);
void Host_MouseAimGetCameraOffset(int *out_yaw_off, int *out_pitch_off);
int Host_MouseAimIsActive(void);
int Host_MouseAimOwnsCamera(void);
int Host_MouseAimStepAxis(float *offset, int max_accel, int max_vel, int cur_vel, int manual_axis);
int Host_MouseAimSteerYaw(int max_accel, int max_vel, int cur_vel, int manual_yaw);
void Host_MouseAimOnAcTurned(int actual_delta_yaw);
int Host_MouseAimSteerPitch(int max_accel, int max_vel, int cur_vel, int manual_pitch);
void Host_MouseAimOnAcPitched(int actual_delta_pitch);
void Host_MouseAimClearPitch(void);

#define AC1_OCT_NONE       (-1)
#define AC1_OCT_FWD        0
#define AC1_OCT_FWD_LEFT   1
#define AC1_OCT_LEFT       2
#define AC1_OCT_BACK_LEFT  3
#define AC1_OCT_BACK       4
#define AC1_OCT_BACK_RIGHT 5
#define AC1_OCT_RIGHT      6
#define AC1_OCT_FWD_RIGHT  7

int Ac1_MoveOctant(int32_t fwd, int32_t left);

int Host_CardLoad(int port, unsigned char *buf, int size);
int Host_CardStore(int port, const unsigned char *buf, int size);

void Host_Log(const char *fmt, ...);
const char *Host_LogPath(void);
void Host_LogSyncConfig(void);
void Host_SetCrashContext(const char *overlay, int mission_id);
int Host_DiagInput(void);
int Host_DiagCollision(void);
void Host_Quit(const char *why);

#endif /* HOST_HOST_H */
