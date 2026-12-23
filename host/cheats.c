#include <stdint.h>

#include "host/achievements.h"
#include "host/cheats.h"
#include "host/config.h"
#include "host/sio_lan.h"
#include "psyq/ps1mem.h"

static int g_cheats_used_session;

static uint16_t rd16(uint32_t addr) {
    return (uint16_t)Ps1_Ram[addr] | ((uint16_t)Ps1_Ram[addr + 1] << 8);
}

static void wr16(uint32_t addr, uint16_t v) {
    Ps1_Ram[addr] = (uint8_t)(v & 0xFFu);
    Ps1_Ram[addr + 1] = (uint8_t)(v >> 8);
}

static void wr32(uint32_t addr, uint32_t v) {
    Ps1_Ram[addr + 0] = (uint8_t)(v & 0xFFu);
    Ps1_Ram[addr + 1] = (uint8_t)((v >> 8) & 0xFFu);
    Ps1_Ram[addr + 2] = (uint8_t)((v >> 16) & 0xFFu);
    Ps1_Ram[addr + 3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int cheats_allowed(unsigned int *flags_out) {
    AcConfig *c = Host_Config();
    if (!c->cheats_enabled || c->cheat_flags == 0) {
        return 0;
    }
    if (Host_SioIsEnabled() || Ps1_Ram[0x39C5Eu] != 0) {
        return 0;
    }
    g_cheats_used_session = 1;
    *flags_out = c->cheat_flags;
    return 1;
}

static void apply_common(unsigned int flags) {
    if (flags & AC_CHEAT_CREDITS) {
        wr32(0x39CA4u, 9999999u);
    }
    if (flags & AC_CHEAT_PLUS) {
        Ps1_Ram[0x39D20u] = 1;
    }
    if (flags & AC_CHEAT_PARTS) {
        uint32_t i;
        for (i = 0; i < (uint32_t)AC_PART_SLOT_COUNT; i++) {
            if (Host_IsObtainablePart((int)i) && Ps1_Ram[0x31A94u + i] == 0) {
                Ps1_Ram[0x31A94u + i] = 1;
            }
        }
    }
}

int Host_CheatsUsedSession(void) {
    return g_cheats_used_session;
}

void Host_CheatsTickNest(void) {
    unsigned int flags = 0;
    if (!cheats_allowed(&flags)) {
        return;
    }
    apply_common(flags);
}

void Host_CheatsTickMission(void) {
    unsigned int flags = 0;
    uint16_t energy, en_max, max_ap;
    uint32_t slot, i;
    int active;

    if (!cheats_allowed(&flags)) {
        return;
    }
    apply_common(flags);

    energy = rd16(0x40FBEu);
    en_max = rd16(0x40FBEu + 0x246u);
    active = (en_max >= 10000u && en_max <= 65000u && energy <= en_max);

    for (slot = 0; slot < 3u; slot++) {
        uint32_t a = 0x4128Au + 60u * slot;
        uint16_t cap = rd16(a - 2u);
        if (cap > 0 && cap <= 2000u && rd16(a) <= cap) {
            active = 1;
            if (flags & AC_CHEAT_AMMO) {
                wr16(a, cap);
            }
        }
    }
    if (!active) {
        return;
    }
    if ((flags & AC_CHEAT_ENERGY) && en_max >= 10000u && en_max <= 65000u) {
        wr16(0x40FBEu, en_max);
    }
    max_ap = rd16(0x1A2818u + 2u);
    if (max_ap < 4000u || max_ap > 60000u || rd16(0x1A2818u) > max_ap) {
        return;
    }
    if (flags & AC_CHEAT_ARMOR) {
        wr16(0x1A2818u, max_ap);
    }
    if ((flags & AC_CHEAT_TIME) && rd16(0x19F52Cu) > 0) {
        wr16(0x19F52Cu, 65535u);
    }
    if (flags & AC_CHEAT_WEAK) {
        for (i = 1u; i <= 6u; i++) {
            uint32_t ea = 0x1A2818u + 368u * i;
            uint16_t cur = rd16(ea);
            uint16_t cap = rd16(ea + 2u);
            if (cur > 4u && cur <= cap && cap <= 60000u) {
                wr16(ea, 4u);
            }
        }
    }
}
