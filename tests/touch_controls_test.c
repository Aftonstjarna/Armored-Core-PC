#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define test_mkdir(p) _mkdir(p)
#define test_rmdir(p) _rmdir(p)
#define test_pid() _getpid()
#else
#include <sys/stat.h>
#include <unistd.h>
#define test_mkdir(p) mkdir((p), 0700)
#define test_rmdir(p) rmdir(p)
#define test_pid() ((int)getpid())
#endif

#include "host/android_bridge.h"
#include "host/config.h"
#include "host/host.h"
#include "host/input.h"
#include "host/overlay.h"
#include "host/rollback.h"
#include "host/sio_lan.h"
#include "host/touch_controls.h"

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        exit(1); \
    } \
} while (0)

/* Minimal stubs so touch_controls.c + overlay.c + config.c link headless. */
static int g_mock_ctrl_count;
static int g_mock_lan_enabled;
static int g_quit_count;
static int g_lan_disc_count;
static int g_haptic_count;
static char g_test_data_dir[384];

void (*Gte_PreciseHook)(int, int, int, int, int, int) = NULL;
void PsxHd_SetGpu(int on) { (void)on; }
void PsxHd_SetScale(int scale) { (void)scale; }
void PsxHd_SetWide(int wide) { (void)wide; }
void PsxHd_SetPgxp(int on) { (void)on; }
void PsxHd_SetPgxpTex(int on) { (void)on; }
void PsxHd_SetPgxpZbuf(int on) { (void)on; }
void PsxHd_SetMipmaps(int on) { (void)on; }
void PsxHd_SetAnisotropy(int level) { (void)level; }
void PsxHd_SetMsaa(int samples) { (void)samples; }
void PsxHd_SetHdTextures(int on) { (void)on; }
void PsxHd_SetDumpTextures(int on) { (void)on; }
void PsxHd_SetTrueColor(int on) { (void)on; }
void PsxHd_SetTexturesDir(const char *dir) { (void)dir; }
void PsxHd_SetSharpen(int pct) { (void)pct; }
int PsxHd_On(void) { return 0; }
void Pgxp_Record(int a, int b, int c, int d, int e, int f) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
}
void PsxSpu_SetHqAudio(int on) { (void)on; }
void Host_InputSetDeadzonePct(int pct) { (void)pct; }
void Host_InputSetAnalogCurve(int blended) { (void)blended; }
void Host_InputSetMouseAim(int enabled, int sens, int invert_y) {
    (void)enabled; (void)sens; (void)invert_y;
}
void Host_InputSetKbmBinds(const int *binds, int count) { (void)binds; (void)count; }
void Host_InputSetTouchState(unsigned short buttons, int lx, int ly, int rx, int ry) {
    (void)buttons; (void)lx; (void)ly; (void)rx; (void)ry;
}
int Host_InputControllerCount(void) { return g_mock_ctrl_count; }
void Host_AudioSetMasterVolume(int vol) { (void)vol; }
const char *Host_LocaleDir(const char *code) { (void)code; return ""; }
int Host_LocaleSetUi(const char *code) { (void)code; return 1; }
void Host_PakSetVoiceOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetSubOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetFmvOverlayDir(const char *dir) { (void)dir; }
void Host_PakSetUiOverlayDir(const char *dir) { (void)dir; }
const char *Host_PakGetVoiceOverlayDir(void) { return ""; }
const char *Host_PakGetSubOverlayDir(void) { return ""; }
const char *Host_PakGetFmvOverlayDir(void) { return ""; }
const char *Host_PakGetUiOverlayDir(void) { return ""; }
void Host_PakSetVoiceLang(int lang) { (void)lang; }
void Host_MusicSetDir(const char *dir) { (void)dir; }
void Host_MusicRefresh(void) {}
void Psyq_CdSetLoadSpeed(int speed) { (void)speed; }
void Host_ApplyWindowConfig(void) {}
void Host_LogSyncConfig(void) {}
const char *Host_DataDir(void) { return g_test_data_dir; }
const char *Host_ExeDir(void) { return ""; }
int Host_IsPortable(void) { return 0; }
int Host_ResolveAutoScale(void) { return 2; }
int Host_SioIsEnabled(void) { return g_mock_lan_enabled; }
void Host_RequestLanDisconnect(void) { g_lan_disc_count++; }
void Host_Quit(const char *why) { (void)why; g_quit_count++; }
void Host_NetGetTelemetry(HostNetTelemetry *out) { memset(out, 0, sizeof(*out)); }
void Host_AndroidHapticTick(int duration_ms) { (void)duration_ms; g_haptic_count++; }

static SDL_Event make_finger(Uint32 type, SDL_FingerID fid, float x, float y, float dx, float dy) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.tfinger.fingerID = fid;
    ev.tfinger.x = x;
    ev.tfinger.y = y;
    ev.tfinger.dx = dx;
    ev.tfinger.dy = dy;
    return ev;
}

static SDL_Event make_key(SDL_Scancode sc) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.scancode = sc;
    return ev;
}

static void reset_all(void) {
    Host_ConfigDefaults(Host_Config());
    Host_Config()->touch_controls = AC_TOUCH_AUTO;
    Host_Config()->touch_left_mode = AC_TOUCH_LEFT_STICK;
    Host_TouchSetPlatformDefault(1);
    Host_TouchSetViewport(1280, 720);
    Host_TouchResetLayout();
    Host_TouchResetFingers();
    Host_TouchExitEdit(0);
    Host_OverlaySetTouchMenu(1);
    Host_OverlaySetViewport(1280, 720);
    Host_OverlayClose();
    g_mock_ctrl_count = 0;
    g_mock_lan_enabled = 0;
    g_quit_count = 0;
    g_lan_disc_count = 0;
    g_haptic_count = 0;
}

static void test_visibility_modes(void) {
    reset_all();
    Host_TouchSetPlatformDefault(1);
    Host_Config()->touch_controls = AC_TOUCH_AUTO;
    g_mock_ctrl_count = 0;
    CHECK(Host_TouchIsVisible() == 1);
    g_mock_ctrl_count = 1;
    CHECK(Host_TouchIsVisible() == 0);
    Host_Config()->touch_controls = AC_TOUCH_ON;
    CHECK(Host_TouchIsVisible() == 1);
    Host_Config()->touch_controls = AC_TOUCH_OFF;
    g_mock_ctrl_count = 0;
    CHECK(Host_TouchIsVisible() == 0);

    Host_TouchSetPlatformDefault(0);
    Host_Config()->touch_controls = AC_TOUCH_AUTO;
    CHECK(Host_TouchIsVisible() == 0);
    Host_Config()->touch_controls = AC_TOUCH_ON;
    CHECK(Host_TouchIsVisible() == 1);
    printf("[PASS] visibility_modes\n");
}

static void test_multitouch_stick_and_face(void) {
    float sx, sy, fx, fy;
    unsigned short btns = 0;
    int lx = 0, ly = 0, rx = 0, ry = 0;
    SDL_Event ev;

    reset_all();
    Host_TouchGetElemPos(AC_TC_LSTICK, &sx, &sy);
    Host_TouchGetElemPos(AC_TC_FACE, &fx, &fy);

    /* Finger 1 grabs left stick and pulls right + up. */
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 1, sx, sy, 0.0f, 0.0f);
    CHECK(Host_TouchHandleEvent(&ev) == 1);
    ev = make_finger(SDL_EVENT_FINGER_MOTION, 1, sx + 0.08f, sy - 0.06f, 0.08f, -0.06f);
    CHECK(Host_TouchHandleEvent(&ev) == 1);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(lx > 20000 && ly < -10000);

    /* Finger 2 simultaneously presses Cross (bottom of face cluster). */
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 2, fx, fy + 0.09f, 0.0f, 0.0f);
    CHECK(Host_TouchHandleEvent(&ev) == 1);
    /* Finger 3 simultaneously presses Square (left of face cluster). */
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 3, fx - 0.055f, fy, 0.0f, 0.0f);
    CHECK(Host_TouchHandleEvent(&ev) == 1);

    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK((btns & (1u << 14)) != 0); /* CROSS */
    CHECK((btns & (1u << 15)) != 0); /* SQUARE */
    CHECK(lx > 20000 && ly < -10000);
    CHECK(g_haptic_count >= 1);

    /* Releasing finger 2 releases Cross while Square and stick stay active. */
    ev = make_finger(SDL_EVENT_FINGER_UP, 2, fx, fy + 0.09f, 0.0f, 0.0f);
    Host_TouchHandleEvent(&ev);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK((btns & (1u << 14)) == 0);
    CHECK((btns & (1u << 15)) != 0);
    CHECK(lx > 20000);

    /* Releasing finger 1 centers left stick. */
    ev = make_finger(SDL_EVENT_FINGER_UP, 1, sx, sy, 0.0f, 0.0f);
    Host_TouchHandleEvent(&ev);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(lx == 0 && ly == 0);
    printf("[PASS] multitouch_stick_and_face\n");
}

static void test_dpad_and_right_look(void) {
    float dx, dy;
    unsigned short btns = 0;
    int lx = 0, ly = 0, rx = 0, ry = 0;
    SDL_Event ev;

    reset_all();
    Host_Config()->touch_left_mode = AC_TOUCH_LEFT_DPAD;
    Host_TouchGetElemPos(AC_TC_DPAD, &dx, &dy);

    ev = make_finger(SDL_EVENT_FINGER_DOWN, 1, dx + 0.04f, dy - 0.07f, 0.0f, 0.0f);
    Host_TouchHandleEvent(&ev);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK((btns & (1u << 4)) != 0); /* UP */
    CHECK((btns & (1u << 5)) != 0); /* RIGHT */

    /* Right-screen drag in open space drives right stick look. */
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 2, 0.65f, 0.50f, 0.0f, 0.0f);
    Host_TouchHandleEvent(&ev);
    ev = make_finger(SDL_EVENT_FINGER_MOTION, 2, 0.665f, 0.495f, 0.015f, -0.005f);
    Host_TouchHandleEvent(&ev);
    Host_TouchTick();
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx > 2000 && ry < -500);

    /* Release snaps look cleanly to zero. */
    ev = make_finger(SDL_EVENT_FINGER_UP, 2, 0.665f, 0.495f, 0.0f, 0.0f);
    Host_TouchHandleEvent(&ev);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx == 0 && ry == 0);
    printf("[PASS] dpad_and_right_look\n");
}

static void test_menu_button_and_layout_roundtrip(void) {
    float mx, my, sx, sy, nx, ny;
    char buf[256];
    SDL_Event ev;

    reset_all();
    Host_TouchGetElemPos(AC_TC_MENU, &mx, &my);
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 1, mx, my, 0.0f, 0.0f);
    CHECK(Host_TouchHandleEvent(&ev) == 1);
    CHECK(Host_OverlayIsOpen() == 1);

    /* Navigate touch menu with AC_BACK closes it. */
    ev = make_key(SDL_SCANCODE_AC_BACK);
    CHECK(Host_OverlayHandleEvent(&ev) == 1);
    CHECK(Host_OverlayIsOpen() == 0);

    /* Custom layout drag + serialize + reload roundtrip. */
    Host_TouchEnterEdit();
    CHECK(Host_TouchIsEditing() == 1);
    Host_TouchGetElemPos(AC_TC_LSTICK, &sx, &sy);
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 1, sx, sy, 0.0f, 0.0f);
    Host_TouchHandleEditEvent(&ev);
    ev = make_finger(SDL_EVENT_FINGER_MOTION, 1, 0.22f, 0.64f, 0.0f, 0.0f);
    Host_TouchHandleEditEvent(&ev);
    ev = make_finger(SDL_EVENT_FINGER_UP, 1, 0.22f, 0.64f, 0.0f, 0.0f);
    Host_TouchHandleEditEvent(&ev);
    Host_TouchExitEdit(1);
    Host_TouchSerializeLayout(buf, sizeof(buf));
    CHECK(strstr(buf, "0:") != NULL);

    Host_TouchSetElemPos(AC_TC_LSTICK, 0.10f, 0.80f);
    snprintf(Host_Config()->touch_layout, sizeof(Host_Config()->touch_layout), "%s", buf);
    Host_TouchSyncConfig();
    Host_TouchGetElemPos(AC_TC_LSTICK, &nx, &ny);
    CHECK(fabsf(nx - 0.22f) < 0.01f);
    CHECK(fabsf(ny - 0.64f) < 0.01f);

    /* Tapping outside the open overlay panel closes it. */
    Host_OverlayOpen();
    ev = make_finger(SDL_EVENT_FINGER_DOWN, 1, 0.02f, 0.02f, 0.0f, 0.0f);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_OverlayIsOpen() == 0);

    /* Reset layout restores defaults. */
    Host_TouchResetLayout();
    CHECK(Host_Config()->touch_layout[0] == '\0');
    Host_TouchGetElemPos(AC_TC_LSTICK, &nx, &ny);
    CHECK(fabsf(nx - 0.135f) < 0.005f);
    printf("[PASS] menu_button_and_layout_roundtrip\n");
}

static void test_overlay_stepping_and_edit_entry(void) {
    SDL_Event ev;

    reset_all();
    Host_OverlayOpen();
    /* Row 0 = RESUME, Row 1 = TOUCH CONTROLS, Row 2 = LEFT PAD, Row 3 = OPACITY, Row 4 = SCALE */
    ev = make_key(SDL_SCANCODE_DOWN);
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RIGHT);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_Config()->touch_controls == AC_TOUCH_ON);

    ev = make_key(SDL_SCANCODE_DOWN); /* LEFT PAD */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RIGHT);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_Config()->touch_left_mode == AC_TOUCH_LEFT_DPAD);

    ev = make_key(SDL_SCANCODE_DOWN); /* OPACITY */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_LEFT);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_Config()->touch_opacity == 55);

    ev = make_key(SDL_SCANCODE_DOWN); /* SCALE */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RIGHT);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_Config()->touch_scale == 105);

    /* Jump to EDIT TOUCH LAYOUT (row 7). */
    ev = make_key(SDL_SCANCODE_DOWN); /* LOOK */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_DOWN); /* HAPTICS */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_DOWN); /* EDIT */
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(Host_OverlayIsOpen() == 0);
    CHECK(Host_TouchIsEditing() == 1);
    Host_TouchExitEdit(0);
    printf("[PASS] overlay_stepping_and_edit_entry\n");
}

int main(void) {
    char tmp_dir[360];
    char tmp_ini[420];
    const char *env_tmp = getenv("TEMP");
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = getenv("TMP");
    }
    if (!env_tmp || !env_tmp[0]) {
        env_tmp = "/tmp";
    }
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/ac_touch_test_%d", env_tmp, test_pid());
    test_mkdir(tmp_dir);
    snprintf(g_test_data_dir, sizeof(g_test_data_dir), "%s/", tmp_dir);

    test_visibility_modes();
    test_multitouch_stick_and_face();
    test_dpad_and_right_look();
    test_menu_button_and_layout_roundtrip();
    test_overlay_stepping_and_edit_entry();

    snprintf(tmp_ini, sizeof(tmp_ini), "%s/settings.ini", tmp_dir);
    remove(tmp_ini);
    test_rmdir(tmp_dir);
    printf("All touch controls unit tests passed.\n");
    return 0;
}
