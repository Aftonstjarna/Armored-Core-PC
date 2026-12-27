#include "ac1_mods.h"
#include "ac1_missions.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/mod.h"
#include "third_party/cjson/cJSON.h"

#define AC1_LEFT_ARM_CAT   9
#define AC1_LEFT_ARM_SUB   1
#define AC1_REC_SIZE       52
#define AC1_COMBAT_SLOTS   4

static const char *const k_blade_ids[AC1_VANILLA_LEFT_ARM_COUNT] = {
    "LS-2001",
    "LS-200G",
    "LS-3303",
    "LS-99-MOONLIGHT",
};

/* Vanilla AC1 blade wave parameters matching fdat202.c, fdat203.c, and fdat204.c. */
static const Ac1BladeWaveSpec k_vanilla_blade_waves[AC1_VANILLA_LEFT_ARM_COUNT] = {
    { 1, 1, 0, 0x0400, 0x10, 0x0E10, 7, 1, 0x80 },
    { 1, 1, 0, 0x0700, 0x10, 0x0E10, 7, 1, 0x80 },
    { 1, 1, 0, 0x0400, 0x10, 0x0E10, 7, 3, 0x80 },
    { 1, 1, 0, 0x1400, 0x20, 0x2710, 6, 1, 0x80 },
};

/* Fallback 52-byte records for headless unit tests when retail FDAT_201 isn't loaded. */
typedef struct {
    const char *name;
    const char *name2;
    int32_t price;
    uint16_t wt;
    uint16_t en;
    uint16_t chg_drain;
    uint16_t x2e;
    uint16_t power;
    uint16_t x32;
} Ac1BladeFallback;

static const Ac1BladeFallback k_blade_fallbacks[AC1_VANILLA_LEFT_ARM_COUNT] = {
    { "LS-2001",         "LASERBLADE", 11000, 260, 60, 320, 0, 1025, 0 },
    { "LS-200G",         "LASERBLADE", 22000, 290, 72, 480, 1, 1400, 0 },
    { "LS-3303",         "LASERBLADE", 34000, 315, 80, 620, 2, 1850, 0 },
    { "LS-99-MOONLIGHT", "LASERBLADE", 54000, 336, 93, 810, 3, 2801, 0 },
};

typedef struct {
    int has_price;
    int32_t price;
    int has_wt;
    uint16_t wt;
    int has_en;
    uint16_t en;
    int has_chg_drain;
    uint16_t chg_drain;
    int has_power;
    uint16_t power;
    int has_name;
    char name[18];
    int has_name2;
    char name2[18];
    int has_desc;
    char desc[256];
} Ac1BladeStatOverride;

typedef struct {
    char mod_id[64];
    char part_id[64];
    char full_key[128];
    int base_blade; /* 0..3 */
    int default_avail;
    int part_reg_idx;
    Ac1BladeStatOverride ov;
    Ac1BladeWaveSpec wave;
    uint8_t rec[AC1_REC_SIZE];
} Ac1LeftArmCustom;

static Ac1BladeWaveSpec g_vanilla_waves[AC1_VANILLA_LEFT_ARM_COUNT];
static Ac1BladeStatOverride g_vanilla_ov[AC1_VANILLA_LEFT_ARM_COUNT];
static uint8_t g_vanilla_rec[AC1_VANILLA_LEFT_ARM_COUNT][AC1_REC_SIZE];
static int g_inited = 0;

static Ac1LeftArmCustom *g_custom = NULL;
static int32_t g_custom_count = 0;
static int32_t g_custom_cap = 0;

static int32_t g_equipped_left_arm = -1;
static int32_t g_combat_left_arm[AC1_COMBAT_SLOTS] = { -1, -1, -1, -1 };

static int str_eq_ci(const char *a, const char *b) {
    if (!a || !b) {
        return 0;
    }
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static void copy_fixed(char *dst, size_t dst_sz, const char *src) {
    if (!dst || dst_sz == 0) {
        return;
    }
    memset(dst, 0, dst_sz);
    if (!src) {
        return;
    }
    snprintf(dst, dst_sz, "%s", src);
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void wr_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void wr_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int ensure_custom_cap(int32_t need) {
    int32_t ncap;
    Ac1LeftArmCustom *np;
    if (need <= g_custom_cap) {
        return 1;
    }
    ncap = g_custom_cap > 0 ? g_custom_cap * 2 : 16;
    while (ncap < need) {
        ncap *= 2;
    }
    np = (Ac1LeftArmCustom *)realloc(g_custom, (size_t)ncap * sizeof(Ac1LeftArmCustom));
    if (!np) {
        return 0;
    }
    g_custom = np;
    g_custom_cap = ncap;
    return 1;
}

static void ensure_defaults(void) {
    if (!g_inited) {
        memcpy(g_vanilla_waves, k_vanilla_blade_waves, sizeof(g_vanilla_waves));
        memset(g_vanilla_ov, 0, sizeof(g_vanilla_ov));
        g_inited = 1;
    }
}

static int find_vanilla_blade_by_name(const char *name) {
    int i;
    if (!name || !name[0]) {
        return -1;
    }
    for (i = 0; i < AC1_VANILLA_LEFT_ARM_COUNT; i++) {
        if (str_eq_ci(name, k_blade_ids[i])) {
            return i;
        }
    }
    return -1;
}

static int resolve_base_blade(const cJSON *part) {
    const cJSON *clone_from = cJSON_GetObjectItemCaseSensitive(part, "clone_from");
    if (cJSON_IsString(clone_from) && clone_from->valuestring) {
        int idx = find_vanilla_blade_by_name(clone_from->valuestring);
        if (idx >= 0) {
            return idx;
        }
    } else if (cJSON_IsNumber(clone_from)) {
        int idx = clone_from->valueint;
        if (idx >= 0 && idx < AC1_VANILLA_LEFT_ARM_COUNT) {
            return idx;
        }
    }
    return 3; /* Default clone base: LS-99-MOONLIGHT */
}

static int parse_avail(const cJSON *part) {
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(part, "availability");
    if (cJSON_IsString(it) && it->valuestring) {
        if (str_eq_ci(it->valuestring, "owned")) {
            return AC_MOD_AVAIL_OWNED;
        }
        if (str_eq_ci(it->valuestring, "hidden")) {
            return AC_MOD_AVAIL_HIDDEN;
        }
    }
    return AC_MOD_AVAIL_SHOP;
}

static void apply_stat_overrides(Ac1BladeStatOverride *ov, const cJSON *part) {
    const cJSON *it;

    it = cJSON_GetObjectItemCaseSensitive(part, "name");
    if (cJSON_IsString(it) && it->valuestring && it->valuestring[0]) {
        copy_fixed(ov->name, sizeof(ov->name), it->valuestring);
        ov->has_name = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "type_label");
    if (cJSON_IsString(it) && it->valuestring && it->valuestring[0]) {
        copy_fixed(ov->name2, sizeof(ov->name2), it->valuestring);
        ov->has_name2 = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "description");
    if (cJSON_IsString(it) && it->valuestring) {
        copy_fixed(ov->desc, sizeof(ov->desc), it->valuestring);
        ov->has_desc = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "price");
    if (cJSON_IsNumber(it)) {
        ov->price = (int32_t)it->valueint;
        if (ov->price < 0) ov->price = 0;
        ov->has_price = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "weight");
    if (cJSON_IsNumber(it)) {
        ov->wt = (uint16_t)clamp_int(it->valueint, 0, 65535);
        ov->has_wt = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "energy_drain");
    if (cJSON_IsNumber(it)) {
        ov->en = (uint16_t)clamp_int(it->valueint, 0, 65535);
        ov->has_en = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "charge_drain");
    if (cJSON_IsNumber(it)) {
        ov->chg_drain = (uint16_t)clamp_int(it->valueint, 0, 65535);
        ov->has_chg_drain = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(part, "attack_power");
    if (cJSON_IsNumber(it)) {
        ov->power = (uint16_t)clamp_int(it->valueint, 0, 65535);
        ov->has_power = 1;
    }
}

static void apply_blade_wave_override(Ac1BladeWaveSpec *spec, const cJSON *bw) {
    const cJSON *it;

    it = cJSON_GetObjectItemCaseSensitive(bw, "enabled");
    if (cJSON_IsBool(it)) {
        spec->enabled = cJSON_IsTrue(it) ? 1 : 0;
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "requires_human_plus");
    if (cJSON_IsBool(it)) {
        spec->requires_human_plus = cJSON_IsTrue(it) ? 1 : 0;
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "trigger");
    if (cJSON_IsString(it) && it->valuestring) {
        if (str_eq_ci(it->valuestring, "boost")) {
            spec->trigger_always = 0;
        } else if (str_eq_ci(it->valuestring, "always")) {
            spec->trigger_always = 1;
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "damage");
    if (cJSON_IsNumber(it)) {
        spec->damage = (int16_t)clamp_int(it->valueint, 0, 32767);
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "radius");
    if (cJSON_IsNumber(it)) {
        spec->radius = (int16_t)clamp_int(it->valueint, 1, 4096);
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "range");
    if (cJSON_IsNumber(it)) {
        spec->range = (int32_t)clamp_int(it->valueint, 1, 65535);
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "kind");
    if (cJSON_IsNumber(it)) {
        int kind = it->valueint;
        if (kind == 6 || kind == 7) {
            spec->kind = kind;
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "count");
    if (cJSON_IsNumber(it)) {
        int count = it->valueint;
        if (count == 1 || count == 3) {
            spec->count = count;
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(bw, "spread");
    if (cJSON_IsNumber(it)) {
        spec->spread = (int32_t)clamp_int(it->valueint, 0, 1024);
    }
}

static void materialize_rec(uint8_t out[AC1_REC_SIZE], int base_blade,
                            const void *vanilla_4x52, const Ac1BladeStatOverride *ov) {
    if (base_blade < 0 || base_blade >= AC1_VANILLA_LEFT_ARM_COUNT) {
        base_blade = 3;
    }
    if (vanilla_4x52) {
        memcpy(out, (const uint8_t *)vanilla_4x52 + base_blade * AC1_REC_SIZE, AC1_REC_SIZE);
    } else {
        const Ac1BladeFallback *fb = &k_blade_fallbacks[base_blade];
        memset(out, 0, AC1_REC_SIZE);
        copy_fixed((char *)out + 0x00, 18, fb->name);
        copy_fixed((char *)out + 0x12, 18, fb->name2);
        wr_le32(out + 0x24, (uint32_t)fb->price);
        wr_le16(out + 0x28, fb->wt);
        wr_le16(out + 0x2A, fb->en);
        wr_le16(out + 0x2C, fb->chg_drain);
        wr_le16(out + 0x2E, fb->x2e);
        wr_le16(out + 0x30, fb->power);
        wr_le16(out + 0x32, fb->x32);
    }
    if (ov) {
        if (ov->has_name) {
            memcpy(out + 0x00, ov->name, 18);
        }
        if (ov->has_name2) {
            memcpy(out + 0x12, ov->name2, 18);
        }
        if (ov->has_price) {
            wr_le32(out + 0x24, (uint32_t)ov->price);
        }
        if (ov->has_wt) {
            wr_le16(out + 0x28, ov->wt);
        }
        if (ov->has_en) {
            wr_le16(out + 0x2A, ov->en);
        }
        if (ov->has_chg_drain) {
            wr_le16(out + 0x2C, ov->chg_drain);
        }
        if (ov->has_power) {
            wr_le16(out + 0x30, ov->power);
        }
    }
}

static int32_t find_custom_by_key_or_id(const char *full_key, const char *part_id) {
    int32_t i;
    for (i = 0; i < g_custom_count; i++) {
        if (strcmp(g_custom[i].full_key, full_key) == 0) {
            return i;
        }
    }
    for (i = 0; i < g_custom_count; i++) {
        if (str_eq_ci(g_custom[i].part_id, part_id)) {
            return i;
        }
    }
    return -1;
}

static int parse_mail_trigger(const cJSON *obj, int32_t *out_param) {
    const cJSON *trig = cJSON_GetObjectItemCaseSensitive(obj, "trigger");
    *out_param = 0;
    if (cJSON_IsString(trig) && trig->valuestring) {
        if (str_eq_ci(trig->valuestring, "final_mission_complete")) {
            return AC_MOD_MAIL_TRIG_FINAL_COMPLETE;
        }
        if (str_eq_ci(trig->valuestring, "mission_clear")) {
            const cJSON *m = cJSON_GetObjectItemCaseSensitive(obj, "mission");
            if (cJSON_IsNumber(m)) {
                *out_param = (int32_t)m->valueint;
            }
            return AC_MOD_MAIL_TRIG_MISSION_CLEAR;
        }
        if (str_eq_ci(trig->valuestring, "sorties")) {
            const cJSON *n = cJSON_GetObjectItemCaseSensitive(obj, "count");
            if (cJSON_IsNumber(n)) {
                *out_param = (int32_t)n->valueint;
            }
            return AC_MOD_MAIL_TRIG_SORTIES;
        }
    }
    return AC_MOD_MAIL_TRIG_ALWAYS;
}

static void register_mail_object(const char *mod_id, const cJSON *mo,
                                 const char *default_mail_id,
                                 const char *reward_part_key) {
    const cJSON *id_it = cJSON_GetObjectItemCaseSensitive(mo, "id");
    const cJSON *subj  = cJSON_GetObjectItemCaseSensitive(mo, "subject");
    const cJSON *hdr   = cJSON_GetObjectItemCaseSensitive(mo, "header");
    const cJSON *body  = cJSON_GetObjectItemCaseSensitive(mo, "body");
    const char *mid = (cJSON_IsString(id_it) && id_it->valuestring && id_it->valuestring[0])
                          ? id_it->valuestring
                          : default_mail_id;
    int32_t param = 0;
    int trig;
    if (!mid || !mid[0]) {
        return;
    }
    trig = parse_mail_trigger(mo, &param);
    Host_ModMailsRegister(mod_id, mid,
                          (cJSON_IsString(subj) && subj->valuestring) ? subj->valuestring : mid,
                          (cJSON_IsString(hdr)  && hdr->valuestring)  ? hdr->valuestring  : NULL,
                          (cJSON_IsString(body) && body->valuestring) ? body->valuestring : "",
                          trig, param, reward_part_key);
}

static void parse_part_file_cb(const char *mod_id, const char *file_path,
                               const void *cjson_root, void *user) {
    const cJSON *root = (const cJSON *)cjson_root;
    const cJSON *parts;
    const cJSON *mails;
    const cJSON *part = NULL;
    const cJSON *mo = NULL;

    (void)file_path;
    (void)user;

    if (!cJSON_IsObject(root)) {
        return;
    }
    parts = cJSON_GetObjectItemCaseSensitive(root, "parts");
    if (cJSON_IsArray(parts)) {
        cJSON_ArrayForEach(part, parts) {
            const cJSON *cat;
            const cJSON *id_item;
            const cJSON *clone_from;
            const cJSON *index_item;
            const cJSON *bw;
            const cJSON *rmail;
            const char *part_id = NULL;
            int vanilla_idx = -1;
            int is_custom = 0;

            if (!cJSON_IsObject(part)) {
                continue;
            }
            cat = cJSON_GetObjectItemCaseSensitive(part, "category");
            if (!cJSON_IsString(cat) || !str_eq_ci(cat->valuestring, "left_arm")) {
                continue;
            }
            id_item = cJSON_GetObjectItemCaseSensitive(part, "id");
            clone_from = cJSON_GetObjectItemCaseSensitive(part, "clone_from");
            index_item = cJSON_GetObjectItemCaseSensitive(part, "index");
            bw = cJSON_GetObjectItemCaseSensitive(part, "blade_wave");
            rmail = cJSON_GetObjectItemCaseSensitive(part, "reward_mail");

            if (cJSON_IsString(id_item) && id_item->valuestring && id_item->valuestring[0]) {
                part_id = id_item->valuestring;
                vanilla_idx = find_vanilla_blade_by_name(part_id);
            } else if (cJSON_IsNumber(index_item)) {
                int idx = index_item->valueint;
                if (idx >= 0 && idx < AC1_VANILLA_LEFT_ARM_COUNT) {
                    vanilla_idx = idx;
                }
            }

            if (clone_from != NULL || (part_id != NULL && vanilla_idx < 0)) {
                is_custom = 1;
            }

            if (is_custom) {
                char full_key[128];
                int32_t ci;
                Ac1LeftArmCustom *c;
                if (!part_id || !part_id[0]) {
                    continue;
                }
                snprintf(full_key, sizeof(full_key), "%s:%s", mod_id, part_id);
                ci = find_custom_by_key_or_id(full_key, part_id);
                if (ci < 0) {
                    int base = resolve_base_blade(part);
                    int avail = parse_avail(part);
                    int reg_idx;
                    if (!ensure_custom_cap(g_custom_count + 1)) {
                        continue;
                    }
                    ci = g_custom_count++;
                    c = &g_custom[ci];
                    memset(c, 0, sizeof(*c));
                    copy_fixed(c->mod_id, sizeof(c->mod_id), mod_id);
                    copy_fixed(c->part_id, sizeof(c->part_id), part_id);
                    copy_fixed(c->full_key, sizeof(c->full_key), full_key);
                    c->base_blade = base;
                    c->default_avail = avail;
                    c->wave = k_vanilla_blade_waves[base];
                    reg_idx = Host_ModPartsRegister(mod_id, part_id, AC1_LEFT_ARM_CAT,
                                                    AC1_LEFT_ARM_SUB,
                                                    AC1_VANILLA_LEFT_ARM_COUNT + ci,
                                                    avail);
                    c->part_reg_idx = reg_idx;
                    if (!c->ov.has_name) {
                        copy_fixed(c->ov.name, sizeof(c->ov.name), part_id);
                        c->ov.has_name = 1;
                    }
                } else {
                    c = &g_custom[ci];
                    if (clone_from != NULL) {
                        c->base_blade = resolve_base_blade(part);
                    }
                    if (cJSON_GetObjectItemCaseSensitive(part, "availability") != NULL) {
                        c->default_avail = parse_avail(part);
                    }
                }
                apply_stat_overrides(&c->ov, part);
                if (cJSON_IsObject(bw)) {
                    apply_blade_wave_override(&c->wave, bw);
                }
                if (cJSON_IsObject(rmail)) {
                    char def_mid[96];
                    snprintf(def_mid, sizeof(def_mid), "reward_%s", part_id);
                    register_mail_object(mod_id, rmail, def_mid, c->full_key);
                }
            } else if (vanilla_idx >= 0) {
                apply_stat_overrides(&g_vanilla_ov[vanilla_idx], part);
                if (cJSON_IsObject(bw)) {
                    apply_blade_wave_override(&g_vanilla_waves[vanilla_idx], bw);
                }
            }
        }
    }

    mails = cJSON_GetObjectItemCaseSensitive(root, "mails");
    if (cJSON_IsArray(mails)) {
        cJSON_ArrayForEach(mo, mails) {
            const cJSON *rp;
            char reward_key[128];
            if (!cJSON_IsObject(mo)) {
                continue;
            }
            reward_key[0] = '\0';
            rp = cJSON_GetObjectItemCaseSensitive(mo, "reward_part");
            if (cJSON_IsString(rp) && rp->valuestring && rp->valuestring[0]) {
                if (strchr(rp->valuestring, ':') != NULL) {
                    copy_fixed(reward_key, sizeof(reward_key), rp->valuestring);
                } else {
                    snprintf(reward_key, sizeof(reward_key), "%s:%s", mod_id, rp->valuestring);
                }
            }
            register_mail_object(mod_id, mo, NULL, reward_key[0] ? reward_key : NULL);
        }
    }
}

typedef struct {
    char full_key[128];
    int32_t owned;
    int32_t shop;
} SavedCount;

typedef struct {
    char full_key[128];
    int delivered;
    int read;
    int claimed;
} SavedMailState;

void Ac1_ModsApply(void) {
    int prev_part_count = Host_ModPartsCount();
    int prev_mail_count = Host_ModMailsCount();
    SavedCount *saved = NULL;
    SavedMailState *saved_mails = NULL;
    char prev_eq_key[128];
    int32_t i;

    prev_eq_key[0] = '\0';
    {
        const char *ek = Host_ModPartsGetEquipped("left_arm");
        if (ek && ek[0]) {
            copy_fixed(prev_eq_key, sizeof(prev_eq_key), ek);
        } else if (g_equipped_left_arm >= AC1_VANILLA_LEFT_ARM_COUNT &&
                   g_equipped_left_arm < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
            copy_fixed(prev_eq_key, sizeof(prev_eq_key),
                       g_custom[g_equipped_left_arm - AC1_VANILLA_LEFT_ARM_COUNT].full_key);
        }
    }
    if (prev_part_count > 0) {
        saved = (SavedCount *)calloc((size_t)prev_part_count, sizeof(SavedCount));
        if (saved) {
            for (i = 0; i < prev_part_count; i++) {
                const AcModPartEntry *e = Host_ModPartsGet(i);
                if (e) {
                    copy_fixed(saved[i].full_key, sizeof(saved[i].full_key), e->full_key);
                    saved[i].owned = e->owned_count;
                    saved[i].shop = e->shop_count;
                }
            }
        }
    }
    if (prev_mail_count > 0) {
        saved_mails = (SavedMailState *)calloc((size_t)prev_mail_count, sizeof(SavedMailState));
        if (saved_mails) {
            for (i = 0; i < prev_mail_count; i++) {
                const AcModMailEntry *m = Host_ModMailsGet(i);
                if (m) {
                    copy_fixed(saved_mails[i].full_key, sizeof(saved_mails[i].full_key), m->full_key);
                    saved_mails[i].delivered = m->delivered;
                    saved_mails[i].read = m->read;
                    saved_mails[i].claimed = m->claimed;
                }
            }
        }
    }

    memcpy(g_vanilla_waves, k_vanilla_blade_waves, sizeof(g_vanilla_waves));
    memset(g_vanilla_ov, 0, sizeof(g_vanilla_ov));
    g_custom_count = 0;
    g_inited = 1;
    Host_ModPartsClear();
    Host_ModMailsClear();

    Host_ModForEachPartFile(parse_part_file_cb, NULL);
    Ac1_MissionsLoadAll();

    if (saved) {
        for (i = 0; i < prev_part_count; i++) {
            int idx = Host_ModPartsFindByKey(saved[i].full_key);
            if (idx >= 0) {
                Host_ModPartsSetCounts(idx, saved[i].owned, saved[i].shop);
            }
        }
        free(saved);
    }
    if (saved_mails) {
        for (i = 0; i < prev_mail_count; i++) {
            int idx = Host_ModMailsFindByKey(saved_mails[i].full_key);
            if (idx >= 0) {
                Host_ModMailsSetState(idx, saved_mails[i].delivered,
                                      saved_mails[i].read, saved_mails[i].claimed);
            }
        }
        free(saved_mails);
    }

    /* Re-resolve equipped custom left arm by full_key across reloads. */
    if (prev_eq_key[0]) {
        int found = 0;
        for (i = 0; i < g_custom_count; i++) {
            if (strcmp(g_custom[i].full_key, prev_eq_key) == 0) {
                const AcModPartEntry *e = Host_ModPartsGet(g_custom[i].part_reg_idx);
                if (e && e->owned_count > 0) {
                    g_equipped_left_arm = AC1_VANILLA_LEFT_ARM_COUNT + i;
                    Host_ModPartsSetEquipped("left_arm", prev_eq_key);
                    found = 1;
                }
                break;
            }
        }
        if (!found) {
            g_equipped_left_arm = -1;
            Host_ModPartsSetEquipped("left_arm", NULL);
        }
    } else if (g_equipped_left_arm >= AC1_VANILLA_LEFT_ARM_COUNT) {
        g_equipped_left_arm = -1;
    }
}

void Ac1_ModsInit(void) {
    Host_ModSetGameApplyCallback(Ac1_ModsApply);
    Ac1_ModsApply();
}

int32_t Ac1_ModsLeftArmCount(void) {
    return AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count;
}

int32_t Ac1_ModsExtraLeftArmCount(void) {
    return g_custom_count;
}

int Ac1_ModsBladeModelIndex(int32_t blade_id) {
    if (blade_id >= 0 && blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        return (int)blade_id;
    }
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        return g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].base_blade;
    }
    return 3;
}

const uint8_t *Ac1_ModsGetLeftArmRec(int32_t blade_id, const void *vanilla_4x52) {
    ensure_defaults();
    if (blade_id >= 0 && blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        materialize_rec(g_vanilla_rec[blade_id], (int)blade_id, vanilla_4x52,
                        &g_vanilla_ov[blade_id]);
        return g_vanilla_rec[blade_id];
    }
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        Ac1LeftArmCustom *c = &g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT];
        materialize_rec(c->rec, c->base_blade, vanilla_4x52, &c->ov);
        return c->rec;
    }
    materialize_rec(g_vanilla_rec[0], 0, vanilla_4x52, NULL);
    return g_vanilla_rec[0];
}

const char *Ac1_ModsLeftArmDesc(int32_t blade_id) {
    if (blade_id >= 0 && blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        return g_vanilla_ov[blade_id].has_desc ? g_vanilla_ov[blade_id].desc : NULL;
    }
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        const Ac1LeftArmCustom *c = &g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT];
        return c->ov.has_desc ? c->ov.desc : NULL;
    }
    return NULL;
}

int32_t Ac1_ModsLeftArmOwnedCount(int32_t blade_id) {
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        const AcModPartEntry *e = Host_ModPartsGet(g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].part_reg_idx);
        return e ? e->owned_count : 0;
    }
    return 0;
}

int32_t Ac1_ModsLeftArmShopCount(int32_t blade_id) {
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        const AcModPartEntry *e = Host_ModPartsGet(g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].part_reg_idx);
        return e ? e->shop_count : 0;
    }
    return 0;
}

int Ac1_ModsHasAnyOwnedLeftArm(void) {
    int32_t i;
    for (i = 0; i < g_custom_count; i++) {
        const AcModPartEntry *e = Host_ModPartsGet(g_custom[i].part_reg_idx);
        if (e && e->owned_count > 0) {
            return 1;
        }
    }
    return 0;
}

int32_t Ac1_ModsBuyLeftArm(int32_t blade_id) {
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        int reg = g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].part_reg_idx;
        const AcModPartEntry *e = Host_ModPartsGet(reg);
        if (e && e->shop_count > 0) {
            Host_ModPartsSetCounts(reg, e->owned_count + 1, e->shop_count - 1);
            return 1;
        }
    }
    return 0;
}

int32_t Ac1_ModsSellLeftArm(int32_t blade_id) {
    if (blade_id >= AC1_VANILLA_LEFT_ARM_COUNT &&
        blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        int reg = g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].part_reg_idx;
        const AcModPartEntry *e = Host_ModPartsGet(reg);
        if (e && e->owned_count > 0) {
            Host_ModPartsSetCounts(reg, e->owned_count - 1, e->shop_count + 1);
            return 1;
        }
    }
    return 0;
}

int32_t Ac1_ModsGetEquippedLeftArm(uint8_t vanilla_byte) {
    if (vanilla_byte == AC1_EQUIP_CUSTOM_SENTINEL) {
        if (g_equipped_left_arm >= AC1_VANILLA_LEFT_ARM_COUNT &&
            g_equipped_left_arm < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
            return g_equipped_left_arm;
        }
        return -1;
    }
    if (vanilla_byte == 0xFF) {
        return -1;
    }
    return (int32_t)vanilla_byte;
}

void Ac1_ModsSetEquippedLeftArm(int32_t blade_id, uint8_t *vanilla_byte) {
    if (blade_id < 0) {
        g_equipped_left_arm = -1;
        Host_ModPartsSetEquipped("left_arm", NULL);
        if (vanilla_byte) {
            *vanilla_byte = 0xFF;
        }
    } else if (blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        g_equipped_left_arm = blade_id;
        Host_ModPartsSetEquipped("left_arm", NULL);
        if (vanilla_byte) {
            *vanilla_byte = (uint8_t)blade_id;
        }
    } else if (blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        g_equipped_left_arm = blade_id;
        Host_ModPartsSetEquipped("left_arm",
                                 g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].full_key);
        if (vanilla_byte) {
            *vanilla_byte = AC1_EQUIP_CUSTOM_SENTINEL;
        }
    } else {
        g_equipped_left_arm = -1;
        Host_ModPartsSetEquipped("left_arm", NULL);
        if (vanilla_byte) {
            *vanilla_byte = 0xFF;
        }
    }
}

static int is_owned_left_arm(uint32_t vanilla_mask, int32_t blade_id) {
    if (blade_id < 0) {
        return 0;
    }
    if (blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        return (vanilla_mask & (1u << blade_id)) != 0;
    }
    return Ac1_ModsLeftArmOwnedCount(blade_id) > 0;
}

int32_t Ac1_ModsStepOwnedLeftArm(uint32_t vanilla_mask, int32_t cur, char dir) {
    int32_t total = Ac1_ModsLeftArmCount();
    int32_t step;
    if (total <= 0) {
        return -1;
    }
    if (dir == 'P') {
        int32_t start = (cur < 0 || cur >= total) ? total - 1 : cur - 1;
        for (step = 0; step < total; step++) {
            int32_t idx = (start - step + total) % total;
            if (is_owned_left_arm(vanilla_mask, idx)) {
                return idx;
            }
        }
    } else {
        int32_t start = (cur < 0 || cur >= total) ? 0 : (cur + 1) % total;
        for (step = 0; step < total; step++) {
            int32_t idx = (start + step) % total;
            if (is_owned_left_arm(vanilla_mask, idx)) {
                return idx;
            }
        }
    }
    return -1;
}

void Ac1_ModsSetCombatLeftArm(int player_slot, int32_t blade_id) {
    if (player_slot >= 0 && player_slot < AC1_COMBAT_SLOTS) {
        g_combat_left_arm[player_slot] = blade_id;
    }
}

int32_t Ac1_ModsGetCombatLeftArm(int player_slot, int fallback_vanilla_idx) {
    if (player_slot >= 0 && player_slot < AC1_COMBAT_SLOTS && g_combat_left_arm[player_slot] >= 0) {
        return g_combat_left_arm[player_slot];
    }
    return (int32_t)fallback_vanilla_idx;
}

int Ac1_ModsGetBladeWave(int32_t blade_id, int human_plus_level, int ready,
                         int boost_pressed, Ac1BladeWaveSpec *out) {
    const Ac1BladeWaveSpec *s;
    if (!ready || !out || blade_id < 0) {
        return 0;
    }
    ensure_defaults();
    if (blade_id < AC1_VANILLA_LEFT_ARM_COUNT) {
        s = &g_vanilla_waves[blade_id];
    } else if (blade_id < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        s = &g_custom[blade_id - AC1_VANILLA_LEFT_ARM_COUNT].wave;
    } else {
        return 0;
    }
    if (!s->enabled) {
        return 0;
    }
    if (s->requires_human_plus && human_plus_level == 0) {
        return 0;
    }
    if (!s->trigger_always && !boost_pressed) {
        return 0;
    }
    *out = *s;
    return 1;
}

void Ac1_ModsNewGameReset(uint8_t *vanilla_left_arm_byte) {
    Host_ModPartsResetInventory();
    Host_ModMailsResetState();
    Host_ModMissionsResetState();
    Ac1_MissionsClearActive();
    g_equipped_left_arm = -1;
    if (vanilla_left_arm_byte && *vanilla_left_arm_byte == AC1_EQUIP_CUSTOM_SENTINEL) {
        *vanilla_left_arm_byte = 0xFF;
    }
}

int Ac1_ModsSaveToPath(const char *path, uint8_t vanilla_left_arm_byte) {
    if (vanilla_left_arm_byte == AC1_EQUIP_CUSTOM_SENTINEL &&
        g_equipped_left_arm >= AC1_VANILLA_LEFT_ARM_COUNT &&
        g_equipped_left_arm < AC1_VANILLA_LEFT_ARM_COUNT + g_custom_count) {
        Host_ModPartsSetEquipped("left_arm",
                                 g_custom[g_equipped_left_arm - AC1_VANILLA_LEFT_ARM_COUNT].full_key);
    } else {
        Host_ModPartsSetEquipped("left_arm", NULL);
    }
    return Host_ModStateSave(path);
}

int Ac1_ModsLoadFromPath(const char *path, uint8_t *vanilla_left_arm_byte) {
    int rc = Host_ModStateLoad(path);
    const char *eq = Host_ModPartsGetEquipped("left_arm");
    g_equipped_left_arm = -1;
    if (eq && eq[0]) {
        int32_t i;
        for (i = 0; i < g_custom_count; i++) {
            if (strcmp(g_custom[i].full_key, eq) == 0) {
                const AcModPartEntry *e = Host_ModPartsGet(g_custom[i].part_reg_idx);
                if (e && e->owned_count > 0) {
                    g_equipped_left_arm = AC1_VANILLA_LEFT_ARM_COUNT + i;
                    if (vanilla_left_arm_byte) {
                        *vanilla_left_arm_byte = AC1_EQUIP_CUSTOM_SENTINEL;
                    }
                    return rc;
                }
                break;
            }
        }
        Host_ModPartsSetEquipped("left_arm", NULL);
    }
    if (vanilla_left_arm_byte && *vanilla_left_arm_byte == AC1_EQUIP_CUSTOM_SENTINEL) {
        *vanilla_left_arm_byte = 0xFF;
    }
    return rc;
}

static int mail_trigger_met(const AcModMailEntry *m, const uint8_t *mission_flags, int32_t sorties) {
    if (!m) {
        return 0;
    }
    switch (m->trigger_type) {
    case AC_MOD_MAIL_TRIG_ALWAYS:
        return 1;
    case AC_MOD_MAIL_TRIG_FINAL_COMPLETE:
        return (mission_flags != NULL &&
                ((mission_flags[0x30] & 2) || (mission_flags[0x31] & 2)))
                   ? 1
                   : 0;
    case AC_MOD_MAIL_TRIG_MISSION_CLEAR:
        return (mission_flags != NULL &&
                m->trigger_param >= 0 && m->trigger_param < 0x40 &&
                (mission_flags[m->trigger_param] & 2))
                   ? 1
                   : 0;
    case AC_MOD_MAIL_TRIG_SORTIES:
        return (sorties >= m->trigger_param) ? 1 : 0;
    case AC_MOD_MAIL_TRIG_CUSTOM_MISSION_CLEAR: {
        int idx = Host_ModMissionsFindByKey(m->trigger_key);
        const AcModMissionEntry *me = idx >= 0 ? Host_ModMissionsGet(idx) : NULL;
        return (me && me->cleared) ? 1 : 0;
    }
    default:
        return 0;
    }
}

int Ac1_ModsHasDueMail(const uint8_t *mission_flags, int32_t sorties) {
    int i, n = Host_ModMailsCount();
    for (i = 0; i < n; i++) {
        const AcModMailEntry *m = Host_ModMailsGet(i);
        if (m && !m->delivered && mail_trigger_met(m, mission_flags, sorties)) {
            return 1;
        }
    }
    return 0;
}

int Ac1_ModsDeliverDueMails(const uint8_t *mission_flags, int32_t sorties) {
    int i, n = Host_ModMailsCount();
    int added = 0;
    for (i = 0; i < n; i++) {
        const AcModMailEntry *m = Host_ModMailsGet(i);
        if (m && !m->delivered && mail_trigger_met(m, mission_flags, sorties)) {
            Host_ModMailsSetState(i, 1, m->read, m->claimed);
            added++;
        }
    }
    return added;
}

int32_t Ac1_ModsDeliveredMailCount(void) {
    int i, n = Host_ModMailsCount();
    int32_t cnt = 0;
    for (i = 0; i < n; i++) {
        const AcModMailEntry *m = Host_ModMailsGet(i);
        if (m && m->delivered) {
            cnt++;
        }
    }
    return cnt;
}

int Ac1_ModsMailIsRead(int32_t mod_mail_idx) {
    const AcModMailEntry *m = Host_ModMailsGet((int)mod_mail_idx);
    return (m && m->read) ? 1 : 0;
}

const char *Ac1_ModsMailSubject(int32_t mod_mail_idx) {
    const AcModMailEntry *m = Host_ModMailsGet((int)mod_mail_idx);
    return m ? m->subject : "";
}

static void format_mail_text(const char *src, char *dst, size_t dst_sz) {
    size_t out = 0;
    if (!dst || dst_sz == 0) {
        return;
    }
    if (dst_sz == 1) {
        dst[0] = '\0';
        return;
    }
    if (!src || !src[0]) {
        dst[0] = '/';
        dst[1] = '\0';
        return;
    }
    while (*src && out + 2 < dst_sz) {
        if (*src == '\r') {
            if (src[1] == '\n') {
                src++;
            }
            if (out + 3 >= dst_sz) {
                break;
            }
            dst[out++] = '\r';
            dst[out++] = '\n';
            src++;
            continue;
        }
        if (*src == '\n') {
            if (out + 3 >= dst_sz) {
                break;
            }
            dst[out++] = '\r';
            dst[out++] = '\n';
            src++;
            continue;
        }
        if (*src == '/' || *src == '>') {
            src++;
            continue;
        }
        dst[out++] = *src++;
    }
    dst[out++] = '/';
    dst[out] = '\0';
}

static void format_mail_header(const char *src, char *dst, size_t dst_sz) {
    int lines = 0;
    size_t out = 0;
    const char *p = src ? src : "";
    if (!dst || dst_sz == 0) {
        return;
    }
    dst[0] = '\0';
    while (lines < 2 && out + 3 < dst_sz) {
        size_t line_start = out;
        while (*p && *p != '\r' && *p != '\n' && out + 3 < dst_sz) {
            char ch = *p++;
            if (ch == '/' || ch == '>') {
                continue;
            }
            dst[out++] = ch;
        }
        if (out == line_start && out + 3 < dst_sz) {
            dst[out++] = ' ';
        }
        dst[out++] = '\r';
        dst[out++] = '\n';
        lines++;
        if (*p == '\r') {
            p++;
            if (*p == '\n') {
                p++;
            }
        } else if (*p == '\n') {
            p++;
        } else {
            while (*p && *p != '\r' && *p != '\n') {
                p++;
            }
            if (*p == '\r') {
                p++;
                if (*p == '\n') {
                    p++;
                }
            } else if (*p == '\n') {
                p++;
            }
        }
    }
    dst[out] = '\0';
}

void Ac1_ModsFormatMailViewer(int32_t mod_mail_idx, char *hdr_out, size_t hdr_sz,
                              char *body_out, size_t body_sz) {
    const AcModMailEntry *m = Host_ModMailsGet((int)mod_mail_idx);
    if (!m) {
        format_mail_header("", hdr_out, hdr_sz);
        format_mail_text("", body_out, body_sz);
        return;
    }
    format_mail_header(m->header, hdr_out, hdr_sz);
    format_mail_text(m->body, body_out, body_sz);
}

int Ac1_ModsOpenMail(int32_t mod_mail_idx) {
    const AcModMailEntry *m = Host_ModMailsGet((int)mod_mail_idx);
    if (!m) {
        return 0;
    }
    Host_ModMailsSetState((int)mod_mail_idx, 1, 1, m->claimed);
    return Host_ModMailsClaimReward((int)mod_mail_idx);
}
