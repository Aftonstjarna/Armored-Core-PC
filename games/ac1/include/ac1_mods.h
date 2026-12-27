#ifndef AC1_MODS_H
#define AC1_MODS_H

#include <stdint.h>

#define AC1_VANILLA_LEFT_ARM_COUNT 4
#define AC1_SHOP_LEFT_ARM_BASE     16
#define AC1_EQUIP_CUSTOM_SENTINEL  0xFE

#include <stddef.h>

typedef struct {
    int enabled;
    int requires_human_plus;
    int trigger_always;
    int16_t damage;
    int16_t radius;
    int32_t range;
    int32_t kind;
    int32_t count;
    int32_t spread;
} Ac1BladeWaveSpec;

void Ac1_ModsInit(void);
void Ac1_ModsApply(void);

/* Left-arm count & metadata (no 8-bit/160-entry ceiling). */
int32_t Ac1_ModsLeftArmCount(void);
int32_t Ac1_ModsExtraLeftArmCount(void);
int Ac1_ModsBladeModelIndex(int32_t blade_id);
const uint8_t *Ac1_ModsGetLeftArmRec(int32_t blade_id, const void *vanilla_4x52);
const char *Ac1_ModsLeftArmDesc(int32_t blade_id);

/* Inventory & shop transactions for custom left-arm parts (blade_id >= 4). */
int32_t Ac1_ModsLeftArmOwnedCount(int32_t blade_id);
int32_t Ac1_ModsLeftArmShopCount(int32_t blade_id);
int Ac1_ModsHasAnyOwnedLeftArm(void);
int32_t Ac1_ModsBuyLeftArm(int32_t blade_id);
int32_t Ac1_ModsSellLeftArm(int32_t blade_id);

/* Equipped state & circular garage navigation across vanilla + custom blades. */
int32_t Ac1_ModsGetEquippedLeftArm(uint8_t vanilla_byte);
void Ac1_ModsSetEquippedLeftArm(int32_t blade_id, uint8_t *vanilla_byte);
int32_t Ac1_ModsStepOwnedLeftArm(uint32_t vanilla_mask, int32_t cur, char dir);

/* Combat blade lookup & wave resolution. */
void Ac1_ModsSetCombatLeftArm(int player_slot, int32_t blade_id);
int32_t Ac1_ModsGetCombatLeftArm(int player_slot, int fallback_vanilla_idx);
int Ac1_ModsGetBladeWave(int32_t blade_id, int human_plus_level, int ready,
                         int boost_pressed, Ac1BladeWaveSpec *out);

/* Save sidecar & new-game reset helpers. */
void Ac1_ModsNewGameReset(uint8_t *vanilla_left_arm_byte);
int Ac1_ModsSaveToPath(const char *path, uint8_t vanilla_left_arm_byte);
int Ac1_ModsLoadFromPath(const char *path, uint8_t *vanilla_left_arm_byte);

/* Custom mail triggers, inbox helpers, viewer formatting & reward claims. */
int Ac1_ModsHasDueMail(const uint8_t *mission_flags, int32_t sorties);
int Ac1_ModsDeliverDueMails(const uint8_t *mission_flags, int32_t sorties);
int32_t Ac1_ModsDeliveredMailCount(void);
int Ac1_ModsMailIsRead(int32_t mod_mail_idx);
const char *Ac1_ModsMailSubject(int32_t mod_mail_idx);
void Ac1_ModsFormatMailViewer(int32_t mod_mail_idx, char *hdr_out, size_t hdr_sz,
                              char *body_out, size_t body_sz);
int Ac1_ModsOpenMail(int32_t mod_mail_idx);

#endif /* AC1_MODS_H */
