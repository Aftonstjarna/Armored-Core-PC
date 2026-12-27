#include "ac1_missions.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/mod.h"
#include "third_party/cjson/cJSON.h"

#define AC1_SPAWN_COUNT 256
#define AC1_SPAWN_FIRST 4

/* RAM layout of SpawnRec in D_8019FAB8[] (0x2C = 44 bytes). */
typedef struct {
    uint8_t state;     /* 0x00: 0=ready/retired, 1=active, 3=removed/killed */
    uint8_t unk1;      /* 0x01 */
    uint16_t hp;       /* 0x02 */
    int16_t x;         /* 0x04 */
    int16_t y;         /* 0x06 */
    int16_t z;         /* 0x08 */
    int16_t def;       /* 0x0A: -1 = unused */
    int16_t rot_x;     /* 0x0C */
    int16_t rot_y;     /* 0x0E: yaw (4096 = 360 deg) */
    int16_t rot_z;     /* 0x10 */
    int16_t area;      /* 0x12: rot.pad */
    uint16_t flags;    /* 0x14: 0x40=disabled, 0x80=always active */
    uint8_t unk16[4];  /* 0x16 */
    uint16_t unk1A;    /* 0x1A: max hp / bounty base (/200 added to D_80048614) */
    uint8_t unk1C[6];  /* 0x1C */
    int16_t unk22[5];  /* 0x22 */
} Ac1RawSpawnRec;

_Static_assert(sizeof(Ac1RawSpawnRec) == 0x2C, "Ac1RawSpawnRec must match RAM SpawnRec (0x2C)");

typedef enum {
    AC1_UNLOCK_ALWAYS               = 0,
    AC1_UNLOCK_AFTER_MISSION        = 1,
    AC1_UNLOCK_AFTER_CUSTOM_MISSION = 2,
    AC1_UNLOCK_FINAL_COMPLETE       = 3,
    AC1_UNLOCK_SORTIES              = 4
} Ac1UnlockType;

typedef enum {
    AC1_OBJ_VANILLA           = 0,
    AC1_OBJ_ELIMINATE_TARGETS = 1,
    AC1_OBJ_ELIMINATE_ALL     = 2,
    AC1_OBJ_SURVIVE           = 3,
    AC1_OBJ_REACH_GOAL        = 4
} Ac1ObjectiveType;

typedef struct {
    int slot;
    int has_hp;
    int hp;
    int has_hp_scale;
    double hp_scale;
    int has_x;
    int16_t x;
    int has_y;
    int16_t y;
    int has_z;
    int16_t z;
    int has_yaw;
    int16_t yaw;
    int has_bounty;
    int bounty;
    int disabled;
    int has_target;
    int target;
} Ac1SpawnOverride;

typedef struct {
    int slot;          /* -1 = auto free slot 4..255 */
    int template_slot; /* -1 = none, else 4..255 */
    int has_def;
    int16_t def;
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t yaw;
    int has_hp;
    int hp;
    int has_bounty;
    int bounty;
    int target;
    int always_active;
} Ac1SpawnAdd;

typedef struct {
    char mod_id[64];
    char mission_id[64];
    char full_key[128];
    char title[48];
    char client[64];
    char custom_stage[256];
    char reward_part_key[128];
    int has_reward_mail;
    uint8_t base_mission;
    int16_t music;
    int32_t advance;
    int32_t reward;
    int32_t rank_points;
    int repeatable;
    int unlock_type;
    int32_t unlock_param;
    char unlock_key[128];
    int page_count;
    char pages[AC1_MISSION_MAX_PAGES][AC1_MISSION_PAGE_BYTES];
    int clear_vanilla_spawns;
    int skip_intro_carrier;
    int has_player_spawn;
    int16_t player_x;
    int16_t player_y;
    int16_t player_z;
    int16_t player_yaw;
    Ac1SpawnOverride *overrides;
    int override_count;
    Ac1SpawnAdd *spawns;
    int spawn_count;
    int obj_type;
    int32_t time_limit_frames; /* 30 fps ticks */
    int require_targets_cleared;
    int has_goal_box;
    int16_t goal_min[3];
    int16_t goal_max[3];
    int reg_idx;
} Ac1CustomMission;

typedef struct {
    char full_key[128];
    int accepted;
    int cleared;
    int failed;
    int32_t plays;
} SavedMissionState;

static const uint8_t k_valid_vanilla_missions[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
    0x19, 0x1A, 0x1B, 0x1C,
    0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
    0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31,
    0x3C, 0x46,
};

static Ac1CustomMission *g_missions = NULL;
static int32_t g_mission_count = 0;
static int32_t g_mission_cap = 0;

/* Active runtime state for currently running custom mission. */
static int32_t g_active_local_id = -1;
static int g_active_custom_end_triggered = 0;
static int32_t g_active_frame = 0;
static uint8_t g_active_target_mask[AC1_SPAWN_COUNT];

/* Pending finished result consumed by Nest func_80086838. */
static int32_t g_finished_local_id = -1;
static int g_finished_won = 0;

static int str_eq_ci(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static void copy_fixed(char *dst, size_t dst_sz, const char *src) {
    if (!dst || dst_sz == 0) return;
    memset(dst, 0, dst_sz);
    if (!src) return;
    snprintf(dst, dst_sz, "%s", src);
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void resolve_key(const char *mod_id, const char *raw, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    if (!raw || !raw[0]) return;
    if (strchr(raw, ':') != NULL) {
        copy_fixed(out, out_sz, raw);
    } else if (mod_id && mod_id[0]) {
        snprintf(out, out_sz, "%s:%s", mod_id, raw);
    } else {
        copy_fixed(out, out_sz, raw);
    }
}

int Ac1_IsValidVanillaMissionId(int mission_id) {
    size_t i;
    if (mission_id < 0 || mission_id > 0xFF) return 0;
    for (i = 0; i < sizeof(k_valid_vanilla_missions) / sizeof(k_valid_vanilla_missions[0]); i++) {
        if ((int)k_valid_vanilla_missions[i] == mission_id) {
            return 1;
        }
    }
    return 0;
}

static void free_mission_arrays(Ac1CustomMission *m) {
    if (!m) return;
    free(m->overrides);
    m->overrides = NULL;
    m->override_count = 0;
    free(m->spawns);
    m->spawns = NULL;
    m->spawn_count = 0;
}

static int ensure_mission_cap(int32_t need) {
    int32_t ncap;
    Ac1CustomMission *np;
    if (need <= g_mission_cap) return 1;
    ncap = g_mission_cap > 0 ? g_mission_cap * 2 : 16;
    while (ncap < need) ncap *= 2;
    np = (Ac1CustomMission *)realloc(g_missions, (size_t)ncap * sizeof(Ac1CustomMission));
    if (!np) return 0;
    g_missions = np;
    g_mission_cap = ncap;
    return 1;
}

void Ac1_MissionsClear(void) {
    int32_t i;
    for (i = 0; i < g_mission_count; i++) {
        free_mission_arrays(&g_missions[i]);
    }
    g_mission_count = 0;
    g_active_local_id = -1;
    g_active_custom_end_triggered = 0;
    g_active_frame = 0;
    memset(g_active_target_mask, 0, sizeof(g_active_target_mask));
    g_finished_local_id = -1;
    g_finished_won = 0;
    Host_ModMissionsClear();
}

static void format_briefing_text(const char *src, char *dst, size_t dst_sz, char term_char) {
    size_t out = 0;
    if (!dst || dst_sz == 0) return;
    if (dst_sz == 1) {
        dst[0] = '\0';
        return;
    }
    if (!src || !src[0]) {
        dst[0] = term_char;
        dst[1] = '\0';
        return;
    }
    while (*src && out + 2 < dst_sz) {
        if (*src == '\r') {
            if (src[1] == '\n') src++;
            if (out + 3 >= dst_sz) break;
            dst[out++] = '\r';
            dst[out++] = '\n';
            src++;
            continue;
        }
        if (*src == '\n') {
            if (out + 3 >= dst_sz) break;
            dst[out++] = '\r';
            dst[out++] = '\n';
            src++;
            continue;
        }
        /* Strip AC1 control terminators and picture directives. */
        if (*src == '/' || *src == '>' || *src == '%') {
            src++;
            continue;
        }
        dst[out++] = *src++;
    }
    dst[out++] = term_char;
    dst[out] = '\0';
}

static void sanitize_title(const char *src, char *dst, size_t dst_sz) {
    size_t out = 0;
    if (!dst || dst_sz == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (*src && out + 1 < dst_sz) {
        char ch = *src++;
        if (ch == '\r' || ch == '\n' || ch == '>' || ch == '/') {
            ch = ' ';
        }
        dst[out++] = ch;
    }
    while (out > 0 && dst[out - 1] == ' ') out--;
    dst[out] = '\0';
}

static int parse_unlock_type(const char *s) {
    if (!s || !s[0] || str_eq_ci(s, "always")) return AC1_UNLOCK_ALWAYS;
    if (str_eq_ci(s, "after_mission")) return AC1_UNLOCK_AFTER_MISSION;
    if (str_eq_ci(s, "after_custom_mission")) return AC1_UNLOCK_AFTER_CUSTOM_MISSION;
    if (str_eq_ci(s, "final_complete")) return AC1_UNLOCK_FINAL_COMPLETE;
    if (str_eq_ci(s, "sorties")) return AC1_UNLOCK_SORTIES;
    return AC1_UNLOCK_ALWAYS;
}

static int parse_objective_type(const char *s) {
    if (!s || !s[0] || str_eq_ci(s, "vanilla")) return AC1_OBJ_VANILLA;
    if (str_eq_ci(s, "eliminate_targets")) return AC1_OBJ_ELIMINATE_TARGETS;
    if (str_eq_ci(s, "eliminate_all")) return AC1_OBJ_ELIMINATE_ALL;
    if (str_eq_ci(s, "survive")) return AC1_OBJ_SURVIVE;
    if (str_eq_ci(s, "reach_goal")) return AC1_OBJ_REACH_GOAL;
    return AC1_OBJ_VANILLA;
}

static int find_mission_index_by_key(const char *full_key) {
    int32_t i;
    if (!full_key || !full_key[0]) return -1;
    for (i = 0; i < g_mission_count; i++) {
        if (strcmp(g_missions[i].full_key, full_key) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int json_read_int(const cJSON *obj, const char *key, int fallback, int *present) {
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (cJSON_IsNumber(it)) {
        if (present) *present = 1;
        return it->valueint;
    }
    if (present) *present = 0;
    return fallback;
}

static int json_read_bool(const cJSON *obj, const char *key, int fallback, int *present) {
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (cJSON_IsBool(it)) {
        if (present) *present = 1;
        return cJSON_IsTrue(it) ? 1 : 0;
    }
    if (present) *present = 0;
    return fallback;
}

static void parse_one_mission(const char *mod_id, const char *file_path, const cJSON *obj) {
    const cJSON *it;
    const cJSON *id_it;
    const cJSON *title_it;
    char full_key[128];
    int32_t local_id;
    int existing;
    int base_mission;
    int has_skip_intro = 0;
    Ac1CustomMission *m;

    if (!mod_id || !mod_id[0] || !cJSON_IsObject(obj)) {
        return;
    }
    id_it = cJSON_GetObjectItemCaseSensitive(obj, "id");
    title_it = cJSON_GetObjectItemCaseSensitive(obj, "title");
    if (!cJSON_IsString(id_it) || !id_it->valuestring || !id_it->valuestring[0]) {
        fprintf(stderr, "[ac1_missions] %s: missing mission id, skipping\n", file_path ? file_path : "?");
        return;
    }
    if (!cJSON_IsString(title_it) || !title_it->valuestring || !title_it->valuestring[0]) {
        fprintf(stderr, "[ac1_missions] %s:%s: missing title, skipping\n", mod_id, id_it->valuestring);
        return;
    }

    base_mission = json_read_int(obj, "base_mission", 2, NULL);
    if (!Ac1_IsValidVanillaMissionId(base_mission)) {
        fprintf(stderr, "[ac1_missions] %s:%s: invalid base_mission %d, skipping\n",
                mod_id, id_it->valuestring, base_mission);
        return;
    }

    snprintf(full_key, sizeof(full_key), "%s:%s", mod_id, id_it->valuestring);
    existing = find_mission_index_by_key(full_key);
    if (existing >= 0) {
        local_id = (int32_t)existing;
        m = &g_missions[local_id];
        free_mission_arrays(m);
    } else {
        if (!ensure_mission_cap(g_mission_count + 1)) {
            return;
        }
        local_id = g_mission_count++;
        m = &g_missions[local_id];
    }
    memset(m, 0, sizeof(*m));
    copy_fixed(m->mod_id, sizeof(m->mod_id), mod_id);
    copy_fixed(m->mission_id, sizeof(m->mission_id), id_it->valuestring);
    copy_fixed(m->full_key, sizeof(m->full_key), full_key);
    sanitize_title(title_it->valuestring, m->title, sizeof(m->title));

    it = cJSON_GetObjectItemCaseSensitive(obj, "client");
    if (cJSON_IsString(it) && it->valuestring) {
        copy_fixed(m->client, sizeof(m->client), it->valuestring);
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "custom_stage");
    if (cJSON_IsString(it) && it->valuestring) {
        copy_fixed(m->custom_stage, sizeof(m->custom_stage), it->valuestring);
    }

    m->base_mission = (uint8_t)base_mission;
    m->music = (int16_t)json_read_int(obj, "music", -1, NULL);
    m->advance = json_read_int(obj, "advance", 0, NULL);
    if (m->advance < 0) m->advance = 0;
    m->reward = json_read_int(obj, "reward", 20000, NULL);
    if (m->reward < 0) m->reward = 0;
    m->rank_points = json_read_int(obj, "rank_points", 0, NULL);
    m->repeatable = json_read_bool(obj, "repeatable", 1, NULL);
    m->clear_vanilla_spawns = json_read_bool(obj, "clear_vanilla_spawns", 0, NULL);
    m->skip_intro_carrier = json_read_bool(obj, "skip_intro_carrier", 0, &has_skip_intro);

    it = cJSON_GetObjectItemCaseSensitive(obj, "unlock");
    if (cJSON_IsObject(it)) {
        const cJSON *ut = cJSON_GetObjectItemCaseSensitive(it, "type");
        m->unlock_type = cJSON_IsString(ut) ? parse_unlock_type(ut->valuestring) : AC1_UNLOCK_ALWAYS;
        if (m->unlock_type == AC1_UNLOCK_AFTER_MISSION) {
            m->unlock_param = json_read_int(it, "mission", 0, NULL);
        } else if (m->unlock_type == AC1_UNLOCK_SORTIES) {
            m->unlock_param = json_read_int(it, "sorties", 0, NULL);
        } else if (m->unlock_type == AC1_UNLOCK_AFTER_CUSTOM_MISSION) {
            const cJSON *mk = cJSON_GetObjectItemCaseSensitive(it, "mission_key");
            if (cJSON_IsString(mk) && mk->valuestring) {
                resolve_key(mod_id, mk->valuestring, m->unlock_key, sizeof(m->unlock_key));
            }
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "player_spawn");
    if (cJSON_IsObject(it)) {
        m->has_player_spawn = 1;
        m->player_x = (int16_t)clamp_int(json_read_int(it, "x", 0, NULL), -32768, 32767);
        m->player_y = (int16_t)clamp_int(json_read_int(it, "y", 0, NULL), -32768, 32767);
        m->player_z = (int16_t)clamp_int(json_read_int(it, "z", 0, NULL), -32768, 32767);
        m->player_yaw = (int16_t)(json_read_int(it, "yaw", 0, NULL) & 0xFFF);
        if (!has_skip_intro) {
            m->skip_intro_carrier = 1;
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "briefing");
    if (cJSON_IsArray(it)) {
        int raw_count = cJSON_GetArraySize(it);
        int i, n = 0;
        if (raw_count > AC1_MISSION_MAX_PAGES) raw_count = AC1_MISSION_MAX_PAGES;
        for (i = 0; i < raw_count; i++) {
            const cJSON *pg = cJSON_GetArrayItem(it, i);
            if (cJSON_IsString(pg) && pg->valuestring) {
                n++;
            }
        }
        if (n > 0) {
            int p = 0;
            for (i = 0; i < raw_count; i++) {
                const cJSON *pg = cJSON_GetArrayItem(it, i);
                if (cJSON_IsString(pg) && pg->valuestring) {
                    char term = (p == n - 1) ? '/' : '>';
                    format_briefing_text(pg->valuestring, m->pages[p], sizeof(m->pages[p]), term);
                    p++;
                }
            }
            m->page_count = p;
        }
    } else if (cJSON_IsString(it) && it->valuestring) {
        format_briefing_text(it->valuestring, m->pages[0], sizeof(m->pages[0]), '/');
        m->page_count = 1;
    }
    if (m->page_count == 0) {
        char def_brief[256];
        snprintf(def_brief, sizeof(def_brief), "Client: %s\nMission: %s\nReward: %dC",
                 m->client[0] ? m->client : "Unknown", m->title, (int)m->reward);
        format_briefing_text(def_brief, m->pages[0], sizeof(m->pages[0]), '/');
        m->page_count = 1;
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "overrides");
    if (cJSON_IsArray(it)) {
        int cnt = cJSON_GetArraySize(it);
        if (cnt > 0) {
            m->overrides = (Ac1SpawnOverride *)calloc((size_t)cnt, sizeof(Ac1SpawnOverride));
            if (m->overrides) {
                int i;
                for (i = 0; i < cnt; i++) {
                    const cJSON *o = cJSON_GetArrayItem(it, i);
                    Ac1SpawnOverride *ov;
                    int slot;
                    if (!cJSON_IsObject(o)) continue;
                    slot = json_read_int(o, "slot", -1, NULL);
                    if (slot < AC1_SPAWN_FIRST || slot >= AC1_SPAWN_COUNT) continue;
                    ov = &m->overrides[m->override_count++];
                    ov->slot = slot;
                    ov->hp = json_read_int(o, "hp", 0, &ov->has_hp);
                    {
                        const cJSON *hs = cJSON_GetObjectItemCaseSensitive(o, "hp_scale");
                        if (cJSON_IsNumber(hs) && hs->valuedouble > 0.0) {
                            ov->has_hp_scale = 1;
                            ov->hp_scale = hs->valuedouble;
                        }
                    }
                    ov->x = (int16_t)clamp_int(json_read_int(o, "x", 0, &ov->has_x), -32768, 32767);
                    ov->y = (int16_t)clamp_int(json_read_int(o, "y", 0, &ov->has_y), -32768, 32767);
                    ov->z = (int16_t)clamp_int(json_read_int(o, "z", 0, &ov->has_z), -32768, 32767);
                    ov->yaw = (int16_t)(json_read_int(o, "yaw", 0, &ov->has_yaw) & 0xFFF);
                    ov->bounty = json_read_int(o, "bounty", 0, &ov->has_bounty);
                    ov->disabled = json_read_bool(o, "disabled", 0, NULL);
                    ov->target = json_read_bool(o, "target", 0, &ov->has_target);
                }
            }
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "spawns");
    if (cJSON_IsArray(it)) {
        int cnt = cJSON_GetArraySize(it);
        if (cnt > 0) {
            m->spawns = (Ac1SpawnAdd *)calloc((size_t)cnt, sizeof(Ac1SpawnAdd));
            if (m->spawns) {
                int i;
                for (i = 0; i < cnt; i++) {
                    const cJSON *s = cJSON_GetArrayItem(it, i);
                    Ac1SpawnAdd *sp;
                    if (!cJSON_IsObject(s)) continue;
                    sp = &m->spawns[m->spawn_count++];
                    sp->slot = json_read_int(s, "slot", -1, NULL);
                    sp->template_slot = json_read_int(s, "template_slot", -1, NULL);
                    sp->def = (int16_t)json_read_int(s, "def", 0, &sp->has_def);
                    sp->x = (int16_t)clamp_int(json_read_int(s, "x", 0, NULL), -32768, 32767);
                    sp->y = (int16_t)clamp_int(json_read_int(s, "y", 0, NULL), -32768, 32767);
                    sp->z = (int16_t)clamp_int(json_read_int(s, "z", 0, NULL), -32768, 32767);
                    sp->yaw = (int16_t)(json_read_int(s, "yaw", 0, NULL) & 0xFFF);
                    sp->hp = json_read_int(s, "hp", 0, &sp->has_hp);
                    sp->bounty = json_read_int(s, "bounty", 0, &sp->has_bounty);
                    sp->target = json_read_bool(s, "target", 1, NULL);
                    sp->always_active = json_read_bool(s, "always_active", 1, NULL);
                }
            }
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "objective");
    if (cJSON_IsObject(it)) {
        const cJSON *ot = cJSON_GetObjectItemCaseSensitive(it, "type");
        int secs;
        const cJSON *gb;
        m->obj_type = cJSON_IsString(ot) ? parse_objective_type(ot->valuestring) : AC1_OBJ_VANILLA;
        secs = json_read_int(it, "time_limit_sec", 0, NULL);
        if (secs > 0) {
            m->time_limit_frames = (secs > 36000) ? 36000 * 30 : secs * 30;
        }
        m->require_targets_cleared = json_read_bool(it, "require_targets_cleared", 0, NULL);
        gb = cJSON_GetObjectItemCaseSensitive(it, "goal_box");
        if (cJSON_IsObject(gb)) {
            const cJSON *bmin = cJSON_GetObjectItemCaseSensitive(gb, "min");
            const cJSON *bmax = cJSON_GetObjectItemCaseSensitive(gb, "max");
            if (cJSON_IsArray(bmin) && cJSON_GetArraySize(bmin) == 3 &&
                cJSON_IsArray(bmax) && cJSON_GetArraySize(bmax) == 3) {
                int k;
                for (k = 0; k < 3; k++) {
                    int16_t lo = (int16_t)clamp_int(cJSON_GetArrayItem(bmin, k)->valueint, -32768, 32767);
                    int16_t hi = (int16_t)clamp_int(cJSON_GetArrayItem(bmax, k)->valueint, -32768, 32767);
                    m->goal_min[k] = lo < hi ? lo : hi;
                    m->goal_max[k] = lo < hi ? hi : lo;
                }
                m->has_goal_box = 1;
            }
        }
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "reward_part");
    if (cJSON_IsString(it) && it->valuestring && it->valuestring[0]) {
        resolve_key(mod_id, it->valuestring, m->reward_part_key, sizeof(m->reward_part_key));
    }

    it = cJSON_GetObjectItemCaseSensitive(obj, "reward_mail");
    if (cJSON_IsObject(it)) {
        const cJSON *mid = cJSON_GetObjectItemCaseSensitive(it, "id");
        const cJSON *subj = cJSON_GetObjectItemCaseSensitive(it, "subject");
        const cJSON *hdr = cJSON_GetObjectItemCaseSensitive(it, "header");
        const cJSON *body = cJSON_GetObjectItemCaseSensitive(it, "body");
        if (cJSON_IsString(mid) && mid->valuestring && mid->valuestring[0]) {
            int mail_idx = Host_ModMailsRegister(
                mod_id,
                mid->valuestring,
                cJSON_IsString(subj) ? subj->valuestring : m->title,
                cJSON_IsString(hdr) ? hdr->valuestring : (cJSON_IsString(subj) ? subj->valuestring : m->title),
                cJSON_IsString(body) ? body->valuestring : "",
                AC_MOD_MAIL_TRIG_CUSTOM_MISSION_CLEAR,
                0,
                m->reward_part_key[0] ? m->reward_part_key : NULL);
            if (mail_idx >= 0) {
                Host_ModMailsSetTriggerKey(mail_idx, m->full_key);
                m->has_reward_mail = 1;
            }
        }
    }

    m->reg_idx = Host_ModMissionsRegister(mod_id, m->mission_id, local_id);
}

static void parse_mission_file_cb(const char *mod_id, const char *file_path,
                                  const void *cjson_root, void *user) {
    const cJSON *root = (const cJSON *)cjson_root;
    const cJSON *arr;
    (void)user;
    if (!root || !cJSON_IsObject(root)) return;

    arr = cJSON_GetObjectItemCaseSensitive(root, "missions");
    if (cJSON_IsArray(arr)) {
        const cJSON *it;
        cJSON_ArrayForEach(it, arr) {
            parse_one_mission(mod_id, file_path, it);
        }
    } else if (cJSON_GetObjectItemCaseSensitive(root, "id") != NULL) {
        parse_one_mission(mod_id, file_path, root);
    }
}

void Ac1_MissionsLoadAll(void) {
    int prev_count = Host_ModMissionsCount();
    SavedMissionState *saved = NULL;
    int i;

    if (prev_count > 0) {
        saved = (SavedMissionState *)calloc((size_t)prev_count, sizeof(SavedMissionState));
        if (saved) {
            for (i = 0; i < prev_count; i++) {
                const AcModMissionEntry *e = Host_ModMissionsGet(i);
                if (e) {
                    copy_fixed(saved[i].full_key, sizeof(saved[i].full_key), e->full_key);
                    saved[i].accepted = e->accepted;
                    saved[i].cleared = e->cleared;
                    saved[i].failed = e->failed;
                    saved[i].plays = e->plays;
                }
            }
        }
    }

    Ac1_MissionsClear();
    Host_ModForEachMissionFile(parse_mission_file_cb, NULL);

    if (saved) {
        for (i = 0; i < prev_count; i++) {
            int idx = Host_ModMissionsFindByKey(saved[i].full_key);
            if (idx >= 0) {
                Host_ModMissionsSetState(idx, saved[i].accepted, saved[i].cleared,
                                         saved[i].failed, saved[i].plays);
            }
        }
        free(saved);
    }
}

static const Ac1CustomMission *get_mission(int32_t local_id) {
    if (local_id < 0 || local_id >= g_mission_count) return NULL;
    return &g_missions[local_id];
}

int32_t Ac1_MissionsCount(void) {
    return g_mission_count;
}

int Ac1_MissionsIsCleared(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    const AcModMissionEntry *e = m ? Host_ModMissionsGet(m->reg_idx) : NULL;
    return (e && e->cleared) ? 1 : 0;
}

int Ac1_MissionsIsAccepted(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    const AcModMissionEntry *e = m ? Host_ModMissionsGet(m->reg_idx) : NULL;
    return (e && e->accepted) ? 1 : 0;
}

void Ac1_MissionsMarkAccepted(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    if (!m) return;
    Host_ModMissionsSetAccepted(m->reg_idx, 1);
}

int Ac1_MissionsIsAvailable(int32_t local_id, const uint8_t *vanilla_flags,
                            int32_t sorties, int campaign_mode) {
    const Ac1CustomMission *m = get_mission(local_id);
    const AcModMissionEntry *e;
    if (!m) return 0;
    e = Host_ModMissionsGet(m->reg_idx);
    if (campaign_mode && !m->repeatable && e && e->cleared) {
        return 0;
    }
    if (!campaign_mode) {
        return 1; /* Free play lists all loaded custom missions. */
    }
    switch (m->unlock_type) {
    case AC1_UNLOCK_ALWAYS:
        return 1;
    case AC1_UNLOCK_AFTER_MISSION:
        return (vanilla_flags && m->unlock_param >= 0 && m->unlock_param < 0x40 &&
                (vanilla_flags[m->unlock_param] & 2)) ? 1 : 0;
    case AC1_UNLOCK_AFTER_CUSTOM_MISSION: {
        int idx = Host_ModMissionsFindByKey(m->unlock_key);
        const AcModMissionEntry *req = idx >= 0 ? Host_ModMissionsGet(idx) : NULL;
        return (req && req->cleared) ? 1 : 0;
    }
    case AC1_UNLOCK_FINAL_COMPLETE:
        return (vanilla_flags && ((vanilla_flags[0x30] & 2) || (vanilla_flags[0x31] & 2))) ? 1 : 0;
    case AC1_UNLOCK_SORTIES:
        return (sorties >= m->unlock_param) ? 1 : 0;
    default:
        return 1;
    }
}

int32_t Ac1_MissionsDisplayPay(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    if (!m) return 0;
    return m->advance + m->reward;
}

int32_t Ac1_MissionsAdvance(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->advance : 0;
}

int32_t Ac1_MissionsReward(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->reward : 0;
}

int32_t Ac1_MissionsRankPoints(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->rank_points : 0;
}

uint8_t Ac1_MissionsBaseMission(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->base_mission : 2;
}

uint8_t Ac1_MissionsMusic(int32_t local_id, uint8_t vanilla_fallback) {
    const Ac1CustomMission *m = get_mission(local_id);
    if (!m || m->music < 0) return vanilla_fallback;
    return (uint8_t)(m->music & 0xFF);
}

void Ac1_MissionsFormatTitle(int32_t local_id, int free_play, char *out, size_t out_sz) {
    const Ac1CustomMission *m = get_mission(local_id);
    size_t pos = 0;
    size_t max_chars;
    const char *src;
    if (!out || out_sz < 4) return;
    if (free_play) {
        if (Ac1_MissionsIsCleared(local_id)) {
            out[pos++] = (char)0x81;
            out[pos++] = (char)0xA6;
        } else {
            out[pos++] = (char)0x81;
            out[pos++] = (char)0x40;
        }
    }
    /* Reserve 2 bytes for '>' and '\0', keep within Win87F58's 30-byte text buffer. */
    max_chars = (out_sz > pos + 2) ? (out_sz - pos - 2) : 0;
    if (max_chars > 27) max_chars = 27;
    src = m ? m->title : "CUSTOM MISSION";
    while (*src && max_chars > 0) {
        out[pos++] = *src++;
        max_chars--;
    }
    out[pos++] = '>';
    out[pos] = '\0';
}

int Ac1_MissionsPageCount(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->page_count : 0;
}

int Ac1_MissionsFormatBriefingPage(int32_t local_id, int page_idx, char *out, size_t out_sz) {
    const Ac1CustomMission *m = get_mission(local_id);
    if (!out || out_sz == 0) return 0;
    if (!m || m->page_count <= 0) {
        if (out_sz >= 2) {
            out[0] = '/';
            out[1] = '\0';
        } else {
            out[0] = '\0';
        }
        return 0;
    }
    if (page_idx < 0) page_idx = 0;
    if (page_idx >= m->page_count) page_idx = m->page_count - 1;
    copy_fixed(out, out_sz, m->pages[page_idx]);
    return 1;
}

const char *Ac1_MissionsFullKey(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->full_key : "";
}

const char *Ac1_MissionsCustomStage(int32_t local_id) {
    const Ac1CustomMission *m = get_mission(local_id);
    return m ? m->custom_stage : "";
}

void Ac1_MissionsSetActive(int32_t local_id) {
    if (get_mission(local_id) == NULL) {
        g_active_local_id = -1;
        return;
    }
    g_active_local_id = local_id;
    g_active_custom_end_triggered = 0;
    g_active_frame = 0;
    memset(g_active_target_mask, 0, sizeof(g_active_target_mask));
}

void Ac1_MissionsClearActive(void) {
    g_active_local_id = -1;
    g_active_custom_end_triggered = 0;
    g_active_frame = 0;
    memset(g_active_target_mask, 0, sizeof(g_active_target_mask));
}

int Ac1_MissionsIsActive(void) {
    return (g_active_local_id >= 0 && g_active_local_id < g_mission_count) ? 1 : 0;
}

int32_t Ac1_MissionsActiveLocalId(void) {
    return Ac1_MissionsIsActive() ? g_active_local_id : -1;
}

int Ac1_MissionsHasCustomObjective(void) {
    const Ac1CustomMission *m = get_mission(g_active_local_id);
    return (m && m->obj_type != AC1_OBJ_VANILLA) ? 1 : 0;
}

int Ac1_MissionsShouldSkipIntro(void) {
    const Ac1CustomMission *m = get_mission(g_active_local_id);
    return (m && m->skip_intro_carrier) ? 1 : 0;
}

int Ac1_MissionsAllowEndCode(int32_t end_code) {
    if (!Ac1_MissionsIsActive()) return 1;
    if (!Ac1_MissionsHasCustomObjective()) return 1;
    if (g_active_custom_end_triggered) return 1;
    /* Block premature vanilla victory (0x80), keep player death (0x101) and OOB (0x200). */
    if (end_code == 0x80) return 0;
    return 1;
}

static int find_free_spawn_slot(const Ac1RawSpawnRec *recs) {
    int i;
    for (i = AC1_SPAWN_FIRST; i < AC1_SPAWN_COUNT; i++) {
        if (recs[i].def == -1 || (recs[i].flags & 0x40)) {
            return i;
        }
    }
    return -1;
}

static void apply_area(Ac1RawSpawnRec *r, int (*find_area_fn)(int16_t, int16_t, int16_t)) {
    if (find_area_fn) {
        int a = find_area_fn(r->x, r->y, r->z);
        if (a >= 0) {
            r->area = (int16_t)a;
        }
    }
}

void Ac1_MissionsOnStageLoaded(void *spawn_recs_256,
                               int (*find_area_fn)(int16_t x, int16_t y, int16_t z)) {
    const Ac1CustomMission *m = get_mission(g_active_local_id);
    Ac1RawSpawnRec *recs = (Ac1RawSpawnRec *)spawn_recs_256;
    int i;

    if (!m || !recs) return;
    g_active_custom_end_triggered = 0;
    g_active_frame = 0;
    memset(g_active_target_mask, 0, sizeof(g_active_target_mask));

    if (m->has_player_spawn) {
        recs[0].x = m->player_x;
        recs[0].y = m->player_y;
        recs[0].z = m->player_z;
        recs[0].rot_y = m->player_yaw;
        apply_area(&recs[0], find_area_fn);
    }

    if (m->clear_vanilla_spawns) {
        for (i = AC1_SPAWN_FIRST; i < AC1_SPAWN_COUNT; i++) {
            recs[i].state = 0;
            recs[i].def = -1;
            recs[i].flags |= 0x40;
        }
    }

    for (i = 0; i < m->override_count; i++) {
        const Ac1SpawnOverride *ov = &m->overrides[i];
        Ac1RawSpawnRec *r = &recs[ov->slot];
        if (ov->disabled) {
            r->state = 0;
            r->def = -1;
            r->flags |= 0x40;
            g_active_target_mask[ov->slot] = 0;
            continue;
        }
        if (ov->has_hp) {
            uint16_t hp = (uint16_t)clamp_int(ov->hp, 1, 65535);
            r->hp = hp;
            r->unk1A = hp;
        } else if (ov->has_hp_scale && r->hp > 0) {
            int scaled = (int)((double)r->hp * ov->hp_scale + 0.5);
            uint16_t hp = (uint16_t)clamp_int(scaled, 1, 65535);
            r->hp = hp;
            r->unk1A = hp;
        }
        if (ov->has_bounty) {
            r->unk1A = (uint16_t)clamp_int(ov->bounty, 0, 65535);
        }
        if (ov->has_x) r->x = ov->x;
        if (ov->has_y) r->y = ov->y;
        if (ov->has_z) r->z = ov->z;
        if (ov->has_yaw) r->rot_y = ov->yaw;
        if (ov->has_x || ov->has_y || ov->has_z) {
            apply_area(r, find_area_fn);
        }
        if (ov->has_target) {
            g_active_target_mask[ov->slot] = ov->target ? 1 : 0;
        }
    }

    for (i = 0; i < m->spawn_count; i++) {
        const Ac1SpawnAdd *sp = &m->spawns[i];
        int slot = sp->slot;
        Ac1RawSpawnRec *r;
        if (slot < AC1_SPAWN_FIRST || slot >= AC1_SPAWN_COUNT) {
            slot = find_free_spawn_slot(recs);
        }
        if (slot < AC1_SPAWN_FIRST || slot >= AC1_SPAWN_COUNT) {
            break;
        }
        r = &recs[slot];
        if (sp->template_slot >= AC1_SPAWN_FIRST && sp->template_slot < AC1_SPAWN_COUNT) {
            *r = recs[sp->template_slot];
            r->state = 0;
            r->flags &= (uint16_t)~0x40;
        } else {
            memset(r, 0, sizeof(*r));
            r->def = sp->has_def ? sp->def : 0;
        }
        if (sp->has_def) r->def = sp->def;
        r->x = sp->x;
        r->y = sp->y;
        r->z = sp->z;
        r->rot_y = sp->yaw;
        if (sp->has_hp) {
            uint16_t hp = (uint16_t)clamp_int(sp->hp, 1, 65535);
            r->hp = hp;
            r->unk1A = hp;
        } else if (r->hp == 0) {
            r->hp = 1000;
            if (r->unk1A == 0) r->unk1A = 1000;
        }
        if (sp->has_bounty) {
            r->unk1A = (uint16_t)clamp_int(sp->bounty, 0, 65535);
        }
        if (sp->always_active) {
            r->flags |= 0x80;
        }
        r->flags &= (uint16_t)~0x40;
        r->state = 0;
        apply_area(r, find_area_fn);
        if (sp->target) {
            g_active_target_mask[slot] = 1;
        }
    }
}

static int count_remaining_targets(const Ac1RawSpawnRec *recs, int targets_only) {
    int i, remaining = 0;
    for (i = AC1_SPAWN_FIRST; i < AC1_SPAWN_COUNT; i++) {
        if (recs[i].def == -1 || (recs[i].flags & 0x40)) continue;
        if (targets_only && !g_active_target_mask[i]) continue;
        if (recs[i].state != 3) {
            remaining++;
        }
    }
    return remaining;
}

int Ac1_MissionsTickRuntime(const void *spawn_recs_256,
                            int16_t px, int16_t py, int16_t pz,
                            int32_t *out_end_code) {
    const Ac1CustomMission *m = get_mission(g_active_local_id);
    const Ac1RawSpawnRec *recs = (const Ac1RawSpawnRec *)spawn_recs_256;

    if (!m || !recs || g_active_custom_end_triggered) return 0;
    if (m->obj_type == AC1_OBJ_VANILLA) return 0;

    g_active_frame++;

    switch (m->obj_type) {
    case AC1_OBJ_ELIMINATE_TARGETS:
        if (count_remaining_targets(recs, 1) == 0) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x80;
            return 1;
        }
        if (m->time_limit_frames > 0 && g_active_frame >= m->time_limit_frames) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x101;
            return 1;
        }
        break;
    case AC1_OBJ_ELIMINATE_ALL:
        if (count_remaining_targets(recs, 0) == 0) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x80;
            return 1;
        }
        if (m->time_limit_frames > 0 && g_active_frame >= m->time_limit_frames) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x101;
            return 1;
        }
        break;
    case AC1_OBJ_SURVIVE:
        if (m->time_limit_frames > 0 && g_active_frame >= m->time_limit_frames) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x80;
            return 1;
        }
        break;
    case AC1_OBJ_REACH_GOAL:
        if (m->has_goal_box &&
            px >= m->goal_min[0] && px <= m->goal_max[0] &&
            py >= m->goal_min[1] && py <= m->goal_max[1] &&
            pz >= m->goal_min[2] && pz <= m->goal_max[2]) {
            if (!m->require_targets_cleared || count_remaining_targets(recs, 1) == 0) {
                g_active_custom_end_triggered = 1;
                if (out_end_code) *out_end_code = 0x80;
                return 1;
            }
        }
        if (m->time_limit_frames > 0 && g_active_frame >= m->time_limit_frames) {
            g_active_custom_end_triggered = 1;
            if (out_end_code) *out_end_code = 0x101;
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}

void Ac1_MissionsMarkFinished(int won) {
    if (!Ac1_MissionsIsActive()) return;
    g_finished_local_id = g_active_local_id;
    g_finished_won = won ? 1 : 0;
    Ac1_MissionsClearActive();
}

int Ac1_MissionsConsumeFinished(int32_t *out_local_id, int *out_won) {
    const Ac1CustomMission *m;
    int32_t local_id;
    int won;

    if (g_finished_local_id < 0) return 0;
    local_id = g_finished_local_id;
    won = g_finished_won;
    g_finished_local_id = -1;
    g_finished_won = 0;

    m = get_mission(local_id);
    if (m) {
        Host_ModMissionsRecordResult(m->reg_idx, won);
        if (won && !m->has_reward_mail && m->reward_part_key[0]) {
            int pidx = Host_ModPartsFindByKey(m->reward_part_key);
            if (pidx >= 0) {
                const AcModPartEntry *pe = Host_ModPartsGet(pidx);
                if (pe) {
                    Host_ModPartsSetCounts(pidx, pe->owned_count + 1, pe->shop_count);
                }
            }
        }
    }
    if (out_local_id) *out_local_id = local_id;
    if (out_won) *out_won = won;
    return 1;
}
