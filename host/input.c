#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "host/host.h"
#include "host/input.h"

/* Multi-controller SDL3 input modeled on khdays-libntr's sim_Input.cpp:
 * - Track all connected SDL_Gamepads plus unmapped fallback SDL_Joysticks.
 * - Deduplicate by instance ID so a mapped gamepad never double-reports as a raw joystick.
 * - Handle hotplug events AND prune detached handles every frame.
 * - By default (single-player), OR all connected devices + keyboard into Port 0 so idle or
 *   virtual secondary controllers never steal or cancel Player 1 input.
 * - With --split-pads (2P VS mode), slot 0 + keyboard drive Port 0 and slot 1 drives Port 1. */

#define AC_MAX_CONTROLLERS 16
#define AC_MAX_PRESSES     32
#define AC_STICK_DEADZONE  16384
#define AC_TRIGGER_ON      8192

/* PS1 digital pad button bit order (active high here; psyq/libapi.c inverts to active low). */
#define PS1_BTN_SELECT   (1u << 0)
#define PS1_BTN_L3       (1u << 1)
#define PS1_BTN_R3       (1u << 2)
#define PS1_BTN_START    (1u << 3)
#define PS1_BTN_UP       (1u << 4)
#define PS1_BTN_RIGHT    (1u << 5)
#define PS1_BTN_DOWN     (1u << 6)
#define PS1_BTN_LEFT     (1u << 7)
#define PS1_BTN_L2       (1u << 8)
#define PS1_BTN_R2       (1u << 9)
#define PS1_BTN_L1       (1u << 10)
#define PS1_BTN_R1       (1u << 11)
#define PS1_BTN_TRIANGLE (1u << 12)
#define PS1_BTN_CIRCLE   (1u << 13)
#define PS1_BTN_CROSS    (1u << 14)
#define PS1_BTN_SQUARE   (1u << 15)

typedef struct {
    SDL_Gamepad *pad;
    SDL_JoystickID id;
} GamepadSlot;

typedef struct {
    SDL_Joystick *joy;
    SDL_JoystickID id;
} JoystickSlot;

static GamepadSlot g_gamepads[AC_MAX_CONTROLLERS];
static int g_gamepad_count;
static JoystickSlot g_joysticks[AC_MAX_CONTROLLERS];
static int g_joystick_count;
static int g_split_pads;
static unsigned short g_pad_buttons[2];
static unsigned int g_pad_rstick[2];

typedef struct {
    unsigned long long start_vb;
    unsigned long long end_vb;
    unsigned int mask;
} ScriptedPress;

static ScriptedPress g_presses[AC_MAX_PRESSES];
static int g_press_count;

static unsigned int parse_button_name(const char *name) {
    if (strcasecmp(name, "Start") == 0)    return PS1_BTN_START;
    if (strcasecmp(name, "Select") == 0)   return PS1_BTN_SELECT;
    if (strcasecmp(name, "Cross") == 0)    return PS1_BTN_CROSS;
    if (strcasecmp(name, "Circle") == 0)   return PS1_BTN_CIRCLE;
    if (strcasecmp(name, "Square") == 0)   return PS1_BTN_SQUARE;
    if (strcasecmp(name, "Triangle") == 0) return PS1_BTN_TRIANGLE;
    if (strcasecmp(name, "Up") == 0)       return PS1_BTN_UP;
    if (strcasecmp(name, "Down") == 0)     return PS1_BTN_DOWN;
    if (strcasecmp(name, "Left") == 0)     return PS1_BTN_LEFT;
    if (strcasecmp(name, "Right") == 0)    return PS1_BTN_RIGHT;
    if (strcasecmp(name, "L1") == 0)       return PS1_BTN_L1;
    if (strcasecmp(name, "R1") == 0)       return PS1_BTN_R1;
    if (strcasecmp(name, "L2") == 0)       return PS1_BTN_L2;
    if (strcasecmp(name, "R2") == 0)       return PS1_BTN_R2;
    if (strcasecmp(name, "L3") == 0)       return PS1_BTN_L3;
    if (strcasecmp(name, "R3") == 0)       return PS1_BTN_R3;
    if (strcasecmp(name, "RUp") == 0)      return AC_KEY_RS_UP;
    if (strcasecmp(name, "RDown") == 0)    return AC_KEY_RS_DOWN;
    if (strcasecmp(name, "RLeft") == 0)    return AC_KEY_RS_LEFT;
    if (strcasecmp(name, "RRight") == 0)   return AC_KEY_RS_RIGHT;
    return 0;
}

int Host_InputAddPress(const char *spec) {
    char btn[32];
    unsigned long long vb = 0, len = 0;
    unsigned int mask;

    if (!spec || g_press_count >= AC_MAX_PRESSES) {
        return -1;
    }
    if (sscanf(spec, "%llu:%31[^:]:%llu", &vb, btn, &len) != 3 || len == 0) {
        return -1;
    }
    mask = parse_button_name(btn);
    if (!mask) {
        return -1;
    }
    g_presses[g_press_count].start_vb = vb;
    g_presses[g_press_count].end_vb = vb + len;
    g_presses[g_press_count].mask = mask;
    g_press_count++;
    return 0;
}

static unsigned short poll_scripted(unsigned long long vb) {
    unsigned short btns = 0;
    int i;
    for (i = 0; i < g_press_count; i++) {
        if (vb >= g_presses[i].start_vb && vb < g_presses[i].end_vb) {
            btns |= (unsigned short)(g_presses[i].mask & 0xFFFFu);
        }
    }
    return btns;
}

static unsigned int poll_scripted_rstick(unsigned long long vb) {
    unsigned int rs = 0;
    int i;
    for (i = 0; i < g_press_count; i++) {
        if (vb >= g_presses[i].start_vb && vb < g_presses[i].end_vb) {
            rs |= (g_presses[i].mask & AC_KEY_RS_MASK);
        }
    }
    return rs;
}

static int find_gamepad_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_gamepad_count; i++) {
        if (g_gamepads[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int find_joystick_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void close_joystick_at(int idx, int log_removal) {
    SDL_JoystickID id = g_joysticks[idx].id;
    int i;
    if (g_joysticks[idx].joy) {
        SDL_CloseJoystick(g_joysticks[idx].joy);
    }
    for (i = idx; i + 1 < g_joystick_count; i++) {
        g_joysticks[i] = g_joysticks[i + 1];
    }
    g_joystick_count--;
    if (log_removal) {
        printf("[input] joystick removed (id=%u, remaining=%d)\n", (unsigned)id, g_joystick_count);
        fflush(stdout);
    }
}

static void close_gamepad_at(int idx, int log_removal) {
    SDL_JoystickID id = g_gamepads[idx].id;
    int i;
    if (g_gamepads[idx].pad) {
        SDL_CloseGamepad(g_gamepads[idx].pad);
    }
    for (i = idx; i + 1 < g_gamepad_count; i++) {
        g_gamepads[i] = g_gamepads[i + 1];
    }
    g_gamepad_count--;
    if (log_removal) {
        printf("[input] gamepad removed (id=%u, remaining=%d)\n", (unsigned)id, g_gamepad_count);
        fflush(stdout);
    }
}

static void close_joystick_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_joystick_index(id);
    if (idx >= 0) {
        close_joystick_at(idx, log_removal);
    }
}

static void close_gamepad_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_gamepad_index(id);
    if (idx >= 0) {
        close_gamepad_at(idx, log_removal);
    }
}

static void open_device_by_id(SDL_JoystickID id) {
    if (id == 0) {
        return;
    }
    if (SDL_IsGamepad(id)) {
        SDL_Gamepad *pad;
        if (find_gamepad_index(id) >= 0) {
            return;
        }
        if (g_gamepad_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        pad = SDL_OpenGamepad(id);
        if (!pad) {
            printf("[input] gamepad open failed (id=%u): %s\n", (unsigned)id, SDL_GetError());
            fflush(stdout);
            return;
        }
        /* Upgrade/deduplicate if this device was previously opened as a raw joystick. */
        close_joystick_by_id(id, 0);
        g_gamepads[g_gamepad_count].pad = pad;
        g_gamepads[g_gamepad_count].id = id;
        g_gamepad_count++;
        printf("[input] gamepad added (id=%u, total=%d): %s\n",
               (unsigned)id, g_gamepad_count, SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "Unknown");
        fflush(stdout);
    } else {
        SDL_Joystick *joy;
        if (find_gamepad_index(id) >= 0 || find_joystick_index(id) >= 0) {
            return;
        }
        if (g_joystick_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        joy = SDL_OpenJoystick(id);
        if (!joy) {
            return;
        }
        g_joysticks[g_joystick_count].joy = joy;
        g_joysticks[g_joystick_count].id = id;
        g_joystick_count++;
        printf("[input] joystick added (id=%u, total=%d): %s\n",
               (unsigned)id, g_joystick_count, SDL_GetJoystickName(joy) ? SDL_GetJoystickName(joy) : "Unknown");
        fflush(stdout);
    }
}

void Host_InputInit(int split_pads) {
    int count = 0;
    int i;
    SDL_JoystickID *ids;

    g_split_pads = split_pads ? 1 : 0;
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;

    ids = SDL_GetJoysticks(&count);
    if (ids) {
        for (i = 0; i < count; i++) {
            open_device_by_id(ids[i]);
        }
        SDL_free(ids);
    }
}

void Host_InputShutdown(void) {
    while (g_gamepad_count > 0) {
        close_gamepad_at(g_gamepad_count - 1, 0);
    }
    while (g_joystick_count > 0) {
        close_joystick_at(g_joystick_count - 1, 0);
    }
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;
}

void Host_InputHandleEvent(const SDL_Event *ev) {
    if (!ev) {
        return;
    }
    switch (ev->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        open_device_by_id(ev->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        close_gamepad_by_id(ev->gdevice.which, 1);
        break;
    case SDL_EVENT_JOYSTICK_ADDED:
        open_device_by_id(ev->jdevice.which);
        break;
    case SDL_EVENT_JOYSTICK_REMOVED:
        close_joystick_by_id(ev->jdevice.which, 1);
        break;
    default:
        break;
    }
}

static unsigned short poll_keyboard(void) {
    unsigned short btns = 0;
    const bool *keys = SDL_GetKeyboardState(NULL);
    if (!keys) {
        return 0;
    }
    if (keys[SDL_SCANCODE_RETURN])    btns |= PS1_BTN_START;
    if (keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_BACKSPACE]) btns |= PS1_BTN_SELECT;
    if (keys[SDL_SCANCODE_UP])        btns |= PS1_BTN_UP;
    if (keys[SDL_SCANCODE_RIGHT])     btns |= PS1_BTN_RIGHT;
    if (keys[SDL_SCANCODE_DOWN])      btns |= PS1_BTN_DOWN;
    if (keys[SDL_SCANCODE_LEFT])      btns |= PS1_BTN_LEFT;
    if (keys[SDL_SCANCODE_Z])         btns |= PS1_BTN_CROSS;
    if (keys[SDL_SCANCODE_X])         btns |= PS1_BTN_CIRCLE;
    if (keys[SDL_SCANCODE_A])         btns |= PS1_BTN_SQUARE;
    if (keys[SDL_SCANCODE_S])         btns |= PS1_BTN_TRIANGLE;
    if (keys[SDL_SCANCODE_Q])         btns |= PS1_BTN_L1;
    if (keys[SDL_SCANCODE_E])         btns |= PS1_BTN_R1;
    if (keys[SDL_SCANCODE_1] || keys[SDL_SCANCODE_TAB])    btns |= PS1_BTN_L2;
    if (keys[SDL_SCANCODE_3] || keys[SDL_SCANCODE_LSHIFT]) btns |= PS1_BTN_R2;
    return btns;
}

static unsigned int poll_keyboard_rstick(void) {
    unsigned int rs = 0;
    const bool *keys = SDL_GetKeyboardState(NULL);
    if (!keys) {
        return 0;
    }
    if (keys[SDL_SCANCODE_I]) rs |= AC_KEY_RS_UP;
    if (keys[SDL_SCANCODE_K]) rs |= AC_KEY_RS_DOWN;
    if (keys[SDL_SCANCODE_J]) rs |= AC_KEY_RS_LEFT;
    if (keys[SDL_SCANCODE_L]) rs |= AC_KEY_RS_RIGHT;
    return rs;
}

static unsigned int poll_gamepad_rstick(SDL_Gamepad *pad) {
    unsigned int rs = 0;
    Sint16 rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
    Sint16 ry = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    if (ry < -AC_STICK_DEADZONE) rs |= AC_KEY_RS_UP;
    if (ry >  AC_STICK_DEADZONE) rs |= AC_KEY_RS_DOWN;
    if (rx < -AC_STICK_DEADZONE) rs |= AC_KEY_RS_LEFT;
    if (rx >  AC_STICK_DEADZONE) rs |= AC_KEY_RS_RIGHT;
    return rs;
}

static unsigned int poll_joystick_rstick(SDL_Joystick *joy) {
    unsigned int rs = 0;
    if (SDL_GetNumJoystickAxes(joy) >= 4) {
        Sint16 rx = SDL_GetJoystickAxis(joy, 2);
        Sint16 ry = SDL_GetJoystickAxis(joy, 3);
        if (ry < -AC_STICK_DEADZONE) rs |= AC_KEY_RS_UP;
        if (ry >  AC_STICK_DEADZONE) rs |= AC_KEY_RS_DOWN;
        if (rx < -AC_STICK_DEADZONE) rs |= AC_KEY_RS_LEFT;
        if (rx >  AC_STICK_DEADZONE) rs |= AC_KEY_RS_RIGHT;
    }
    return rs;
}

static unsigned short poll_gamepad(SDL_Gamepad *pad) {
    unsigned short btns = 0;
    Sint16 lx, ly, lt, rt;

    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH))          btns |= PS1_BTN_CROSS;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))           btns |= PS1_BTN_CIRCLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST))           btns |= PS1_BTN_SQUARE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH))          btns |= PS1_BTN_TRIANGLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  btns |= PS1_BTN_L1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) btns |= PS1_BTN_R1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START))          btns |= PS1_BTN_START;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK))           btns |= PS1_BTN_SELECT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK))     btns |= PS1_BTN_L3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))    btns |= PS1_BTN_R3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP))        btns |= PS1_BTN_UP;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))     btns |= PS1_BTN_RIGHT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))      btns |= PS1_BTN_DOWN;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))      btns |= PS1_BTN_LEFT;

    lt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    rt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    if (lt > AC_TRIGGER_ON) btns |= PS1_BTN_L2;
    if (rt > AC_TRIGGER_ON) btns |= PS1_BTN_R2;

    lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    if (ly < -AC_STICK_DEADZONE) btns |= PS1_BTN_UP;
    if (lx >  AC_STICK_DEADZONE) btns |= PS1_BTN_RIGHT;
    if (ly >  AC_STICK_DEADZONE) btns |= PS1_BTN_DOWN;
    if (lx < -AC_STICK_DEADZONE) btns |= PS1_BTN_LEFT;

    return btns;
}

static unsigned short poll_joystick(SDL_Joystick *joy) {
    static const unsigned short btn_map[12] = {
        PS1_BTN_CROSS, PS1_BTN_CIRCLE, PS1_BTN_SQUARE, PS1_BTN_TRIANGLE,
        PS1_BTN_L1, PS1_BTN_R1, PS1_BTN_L2, PS1_BTN_R2,
        PS1_BTN_SELECT, PS1_BTN_START, PS1_BTN_L3, PS1_BTN_R3,
    };
    unsigned short btns = 0;
    int nbtns, i;

    if (SDL_GetNumJoystickHats(joy) > 0) {
        Uint8 hat = SDL_GetJoystickHat(joy, 0);
        if (hat & SDL_HAT_UP)    btns |= PS1_BTN_UP;
        if (hat & SDL_HAT_RIGHT) btns |= PS1_BTN_RIGHT;
        if (hat & SDL_HAT_DOWN)  btns |= PS1_BTN_DOWN;
        if (hat & SDL_HAT_LEFT)  btns |= PS1_BTN_LEFT;
    }
    if (SDL_GetNumJoystickAxes(joy) >= 2) {
        Sint16 ax = SDL_GetJoystickAxis(joy, 0);
        Sint16 ay = SDL_GetJoystickAxis(joy, 1);
        if (ay < -AC_STICK_DEADZONE) btns |= PS1_BTN_UP;
        if (ax >  AC_STICK_DEADZONE) btns |= PS1_BTN_RIGHT;
        if (ay >  AC_STICK_DEADZONE) btns |= PS1_BTN_DOWN;
        if (ax < -AC_STICK_DEADZONE) btns |= PS1_BTN_LEFT;
    }
    nbtns = SDL_GetNumJoystickButtons(joy);
    if (nbtns > 12) {
        nbtns = 12;
    }
    for (i = 0; i < nbtns; i++) {
        if (SDL_GetJoystickButton(joy, i)) {
            btns |= btn_map[i];
        }
    }
    return btns;
}

void Host_InputPoll(int no_window) {
    unsigned short p0 = 0;
    unsigned short p1 = 0;
    unsigned int rs0 = 0;
    unsigned int rs1 = 0;
    int slot_idx = 0;
    int i;

    if (no_window) {
        unsigned long long vb = Host_VBlankCount();
        g_pad_buttons[0] = poll_scripted(vb);
        g_pad_buttons[1] = 0;
        g_pad_rstick[0] = poll_scripted_rstick(vb);
        g_pad_rstick[1] = 0;
        return;
    }

    /* Prune any detached controllers defensively in addition to hotplug events. */
    for (i = g_gamepad_count - 1; i >= 0; i--) {
        if (!SDL_GamepadConnected(g_gamepads[i].pad)) {
            close_gamepad_at(i, 1);
        }
    }
    for (i = g_joystick_count - 1; i >= 0; i--) {
        if (!SDL_JoystickConnected(g_joysticks[i].joy)) {
            close_joystick_at(i, 1);
        }
    }

    p0 |= poll_keyboard();
    p0 |= poll_scripted(Host_VBlankCount());
    rs0 |= poll_keyboard_rstick();
    rs0 |= poll_scripted_rstick(Host_VBlankCount());

    for (i = 0; i < g_gamepad_count; i++) {
        unsigned short b = poll_gamepad(g_gamepads[i].pad);
        unsigned int rs = poll_gamepad_rstick(g_gamepads[i].pad);
        if (!g_split_pads || slot_idx == 0) {
            p0 |= b;
            rs0 |= rs;
        } else if (slot_idx == 1) {
            p1 |= b;
            rs1 |= rs;
        }
        slot_idx++;
    }
    for (i = 0; i < g_joystick_count; i++) {
        unsigned short b = poll_joystick(g_joysticks[i].joy);
        unsigned int rs = poll_joystick_rstick(g_joysticks[i].joy);
        if (!g_split_pads || slot_idx == 0) {
            p0 |= b;
            rs0 |= rs;
        } else if (slot_idx == 1) {
            p1 |= b;
            rs1 |= rs;
        }
        slot_idx++;
    }

    g_pad_buttons[0] = p0;
    g_pad_buttons[1] = p1;
    g_pad_rstick[0] = rs0;
    g_pad_rstick[1] = rs1;
}

int Host_PadConnected(int port) {
    if (port == 0) {
        return 1;
    }
    if (port == 1 && g_split_pads && (g_gamepad_count + g_joystick_count) >= 2) {
        return 1;
    }
    return 0;
}

unsigned short Host_PadButtons(int port) {
    if (port == 0 || port == 1) {
        return g_pad_buttons[port];
    }
    return 0;
}

unsigned int Host_PadRightStick(int port) {
    if (port == 0 || port == 1) {
        return g_pad_rstick[port];
    }
    return 0;
}
