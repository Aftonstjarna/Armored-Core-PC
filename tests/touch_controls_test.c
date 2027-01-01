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
static int g_android_mode_calls;
static int g_android_last_mode = -1;
static int g_android_haptics_calls;
static int g_android_last_haptics = -1;
static int g_android_reset_input_calls;
static int g_android_reset_layout_calls;
static int g_android_open_editor_calls;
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
void PsxFilter_SetDir(const char *dir) { (void)dir; }
void PsxFilter_SetPreset(const char *rel_or_abs) { (void)rel_or_abs; }
int PsxHd_On(void) { return 0; }
void Pgxp_Record(int a, int b, int c, int d, int e, int f) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
}
void PsxSpu_SetHqAudio(int on) { (void)on; }
void Host_InputSetDeadzonePct(int pct) { (void)pct; }
void Host_InputSetAnalogCurve(int blended) { (void)blended; }
void Host_InputSetVibration(int enabled) { (void)enabled; }
void Host_RumbleStopAll(void) {}
void Host_InputSetMouseAim(int enabled, int sens, int invert_y) {
    (void)enabled; (void)sens; (void)invert_y;
}
void Host_InputSetKbmBinds(const int *binds, int count) { (void)binds; (void)count; }
void Host_InputSetFlightStickConfig(int enabled, int deadzone_pct, int twist_deadzone_pct,
                                    int curve, int invert_y, int twist_enabled,
                                    int throttle_mode, int sens) {
    (void)enabled; (void)deadzone_pct; (void)twist_deadzone_pct; (void)curve;
    (void)invert_y; (void)twist_enabled; (void)throttle_mode; (void)sens;
}
void Host_InputSetStickBinds(const int *binds, int count) { (void)binds; (void)count; }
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
void Host_AndroidHapticTick(int duration_ms) { (void)duration_ms; }
void Host_AndroidTouchSetMode(int mode) { g_android_mode_calls++; g_android_last_mode = mode; }
void Host_AndroidTouchSetHaptics(int enabled) { g_android_haptics_calls++; g_android_last_haptics = enabled; }
void Host_AndroidTouchResetInput(void) { g_android_reset_input_calls++; }
void Host_AndroidTouchResetLayout(void) { g_android_reset_layout_calls++; }
void Host_AndroidTouchOpenEditor(void) { g_android_open_editor_calls++; }

static SDL_Event make_key(SDL_Scancode sc) {
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.scancode = sc;
    return ev;
}

static void init_temp_dir(void) {
    const char *base = getenv("TMPDIR");
#ifdef _WIN32
    if (!base || !base[0]) base = getenv("TEMP");
    if (!base || !base[0]) base = getenv("TMP");
#endif
    if (!base || !base[0]) base = "/tmp";
    snprintf(g_test_data_dir, sizeof(g_test_data_dir), "%s/ac1_tc_test_%d", base, test_pid());
    test_mkdir(g_test_data_dir);
}

static void cleanup_temp_dir(void) {
    char ini[512];
    snprintf(ini, sizeof(ini), "%s/settings.ini", g_test_data_dir);
    remove(ini);
    test_rmdir(g_test_data_dir);
}

static void test_action_bits(void) {
    CHECK(Host_TouchActionBit("select") == (1u << 0));
    CHECK(Host_TouchActionBit("l3") == (1u << 1));
    CHECK(Host_TouchActionBit("r3") == (1u << 2));
    CHECK(Host_TouchActionBit("start") == (1u << 3));
    CHECK(Host_TouchActionBit("up") == (1u << 4));
    CHECK(Host_TouchActionBit("nav_up") == (1u << 4));
    CHECK(Host_TouchActionBit("right") == (1u << 5));
    CHECK(Host_TouchActionBit("nav_right") == (1u << 5));
    CHECK(Host_TouchActionBit("down") == (1u << 6));
    CHECK(Host_TouchActionBit("nav_down") == (1u << 6));
    CHECK(Host_TouchActionBit("left") == (1u << 7));
    CHECK(Host_TouchActionBit("nav_left") == (1u << 7));
    CHECK(Host_TouchActionBit("l2") == (1u << 8));
    CHECK(Host_TouchActionBit("r2") == (1u << 9));
    CHECK(Host_TouchActionBit("l1") == (1u << 10));
    CHECK(Host_TouchActionBit("r1") == (1u << 11));
    CHECK(Host_TouchActionBit("triangle") == (1u << 12));
    CHECK(Host_TouchActionBit("circle") == (1u << 13));
    CHECK(Host_TouchActionBit("cross") == (1u << 14));
    CHECK(Host_TouchActionBit("square") == (1u << 15));
    CHECK(Host_TouchActionBit("unknown") == 0);
    CHECK(Host_TouchActionBit(NULL) == 0);
}

static void test_inputs_and_look(void) {
    unsigned short btns = 0;
    int lx = 0, ly = 0, rx = 0, ry = 0;
    int prev_rx, prev_ry;

    Host_ConfigDefaults(Host_Config());
    Host_TouchResetState();
    CHECK(g_android_reset_input_calls == 1);

    Host_TouchOnAction("square", 1);
    Host_TouchOnAction("nav_up", 1);
    Host_TouchOnAction("l1", 1);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK((btns & (1u << 15)) != 0);
    CHECK((btns & (1u << 4)) != 0);
    CHECK((btns & (1u << 10)) != 0);

    Host_TouchOnAction("square", 0);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK((btns & (1u << 15)) == 0);
    CHECK((btns & (1u << 4)) != 0);

    Host_TouchOnMove(0.5f, -2.0f);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(lx == 16384);
    CHECK(ly == -32767);

    /* Right stick overrides look delta when active. */
    Host_TouchOnStick("rstick", -0.5f, 0.25f);
    Host_TouchOnLook(0.05f, -0.05f);
    Host_TouchTick();
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx == -16384);
    CHECK(ry == 8192);

    /* Releasing right stick lets look delta drive output and decay smoothly. */
    Host_TouchOnStick("rstick", 0.0f, 0.0f);
    Host_TouchOnLook(0.04f, -0.02f);
    Host_TouchTick();
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx > 0);
    CHECK(ry < 0);
    prev_rx = rx;
    prev_ry = ry;

    Host_TouchTick();
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx > 0 && rx < prev_rx);
    CHECK(ry < 0 && ry > prev_ry);

    /* Disabling touch_look clears pending look deltas. */
    Host_Config()->touch_look = 0;
    Host_TouchOnLook(0.5f, 0.5f);
    Host_TouchTick();
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(rx == 0 && ry == 0);
    Host_Config()->touch_look = 1;

    /* Editor state pauses gameplay and clears held inputs. */
    Host_TouchOnAction("cross", 1);
    Host_TouchOnMove(1.0f, 1.0f);
    Host_TouchOnEditorChanged(1);
    CHECK(Host_TouchIsEditing() == 1);
    Host_TouchGetState(&btns, &lx, &ly, &rx, &ry);
    CHECK(btns == 0 && lx == 0 && ly == 0 && rx == 0 && ry == 0);
    Host_TouchOnEditorChanged(0);
    CHECK(Host_TouchIsEditing() == 0);

    /* Menu button latches overlay open on next tick. */
    Host_OverlayClose();
    Host_TouchOnAction("menu", 1);
    CHECK(!Host_OverlayIsOpen());
    Host_TouchTick();
    CHECK(Host_OverlayIsOpen());
    Host_OverlayClose();
}

static void test_overlay_mode_policy(void) {
    AcConfig *c = Host_Config();
    Host_ConfigDefaults(c);

    c->touch_controls = AC_TOUCH_AUTO;
    CHECK(Host_TouchWantOverlay(1, 0, 0, 0) == 1);
    CHECK(Host_TouchWantOverlay(1, 1, 0, 0) == 0);
    CHECK(Host_TouchWantOverlay(0, 0, 0, 0) == 0);
    CHECK(Host_TouchWantOverlay(1, 0, 1, 0) == 0);
    CHECK(Host_TouchWantOverlay(1, 0, 0, 1) == 0);

    c->touch_controls = AC_TOUCH_ON;
    CHECK(Host_TouchWantOverlay(0, 2, 0, 0) == 1);
    CHECK(Host_TouchWantOverlay(0, 2, 1, 0) == 0);

    c->touch_controls = AC_TOUCH_OFF;
    CHECK(Host_TouchWantOverlay(1, 0, 0, 0) == 0);

    /* Sync invokes JNI hooks only on change. */
    c->touch_controls = AC_TOUCH_AUTO;
    c->touch_haptics = 1;
    g_mock_ctrl_count = 0;
    g_android_mode_calls = 0;
    g_android_haptics_calls = 0;
    Host_TouchSetPlatformDefault(1);
    Host_TouchSyncOverlay(0, 0);
    CHECK(g_android_mode_calls == 1 && g_android_last_mode == 1);
    CHECK(g_android_haptics_calls == 1 && g_android_last_haptics == 1);

    Host_TouchSyncOverlay(0, 0);
    CHECK(g_android_mode_calls == 1);
    CHECK(g_android_haptics_calls == 1);

    c->touch_haptics = 0;
    Host_TouchSyncOverlay(1, 0);
    CHECK(g_android_mode_calls == 2 && g_android_last_mode == 0);
    CHECK(g_android_haptics_calls == 2 && g_android_last_haptics == 0);
}

static void test_back_overlay_menu(void) {
    AcConfig *c = Host_Config();
    SDL_Event ev;
    int i;

    Host_ConfigDefaults(c);
    Host_OverlaySetTouchMenu(1);
    Host_OverlaySetViewport(1280, 720);
    g_quit_count = 0;
    g_lan_disc_count = 0;
    g_android_open_editor_calls = 0;
    g_android_reset_layout_calls = 0;
    g_mock_lan_enabled = 0;

    /* Row 0: RESUME */
    Host_OverlayOpen();
    CHECK(Host_OverlayIsOpen());
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(!Host_OverlayIsOpen());

    /* Row 1: TOUCH CONTROLS (AUTO -> ON -> OFF) */
    Host_OverlayOpen();
    ev = make_key(SDL_SCANCODE_DOWN);
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RIGHT);
    Host_OverlayHandleEvent(&ev);
    CHECK(c->touch_controls == AC_TOUCH_ON);
    Host_OverlayHandleEvent(&ev);
    CHECK(c->touch_controls == AC_TOUCH_OFF);

    /* Row 2: TOUCH LOOK (ON -> OFF) */
    ev = make_key(SDL_SCANCODE_DOWN);
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(c->touch_look == 0);

    /* Row 3: TOUCH HAPTICS (ON -> OFF) */
    ev = make_key(SDL_SCANCODE_DOWN);
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(c->touch_haptics == 0);

    /* Row 4: EDIT TOUCH LAYOUT */
    ev = make_key(SDL_SCANCODE_DOWN);
    Host_OverlayHandleEvent(&ev);
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(!Host_OverlayIsOpen());
    CHECK(g_android_open_editor_calls == 1);

    /* Row 5: RESET LAYOUT */
    Host_OverlayOpen();
    for (i = 0; i < 5; i++) {
        ev = make_key(SDL_SCANCODE_DOWN);
        Host_OverlayHandleEvent(&ev);
    }
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(g_android_reset_layout_calls == 1);

    /* LAN mode adds DISCONNECT LAN before EXIT GAME. */
    g_mock_lan_enabled = 1;
    Host_OverlayOpen();
    for (i = 0; i < 6; i++) {
        ev = make_key(SDL_SCANCODE_DOWN);
        Host_OverlayHandleEvent(&ev);
    }
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(g_lan_disc_count == 1);
    CHECK(!Host_OverlayIsOpen());

    /* Row 7 in LAN mode: EXIT GAME */
    Host_OverlayOpen();
    for (i = 0; i < 7; i++) {
        ev = make_key(SDL_SCANCODE_DOWN);
        Host_OverlayHandleEvent(&ev);
    }
    ev = make_key(SDL_SCANCODE_RETURN);
    Host_OverlayHandleEvent(&ev);
    CHECK(g_quit_count == 1);
}

int main(void) {
    init_temp_dir();
    test_action_bits();
    test_inputs_and_look();
    test_overlay_mode_policy();
    test_back_overlay_menu();
    cleanup_temp_dir();
    printf("touch_controls_test: all checks passed\n");
    return 0;
}
