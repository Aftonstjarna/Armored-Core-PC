#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "backend/psxgpu_tex.h"
#include "host/disc_fs.h"
#include "host/locale.h"
#include "host/mod.h"
#include "third_party/cjson/cJSON.h"

#define FNV1A_OFFSET_BASIS 14695981039346656037ULL
#define FNV1A_PRIME        1099511628211ULL
#define MOD_MAX_HASH_FILES 1024

static char g_game_id[32];
static char g_port_version[32];
static char g_exe_mods_dir[1024];
static char g_data_mods_dir[1024];
static char g_override_mods_dir[1024];
static char g_order_path[1152];
static int g_safe_mode;

static AcModInfo g_mods[AC_MOD_MAX];
static int g_mod_count;
static uint64_t g_gameplay_hash;
static void (*g_apply_cb)(void);

static void copy_str(char *dst, size_t dst_sz, const char *src) {
    if (!dst || dst_sz == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dst_sz, "%s", src);
}

static void trim_trailing_sep(char *path) {
    size_t n;
    if (!path) {
        return;
    }
    n = strlen(path);
    while (n > 1 && (path[n - 1] == '/' || path[n - 1] == '\\')) {
        path[--n] = '\0';
    }
}

static int join_path(char *out, size_t out_sz, const char *a, const char *b) {
    size_t la;
    int need_sep;
    if (!out || out_sz == 0 || !a || !b) {
        return 0;
    }
    la = strlen(a);
    need_sep = (la > 0 && a[la - 1] != '/' && a[la - 1] != '\\');
    if (snprintf(out, out_sz, "%s%s%s", a, need_sep ? "/" : "", b) >= (int)out_sz) {
        out[0] = '\0';
        return 0;
    }
    return 1;
}

static int is_dir(const char *path) {
    SDL_PathInfo info;
    return path && path[0] && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static int is_file(const char *path) {
    SDL_PathInfo info;
    return path && path[0] && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static char *read_text_file(const char *path, size_t *out_len) {
    FILE *fp;
    long sz;
    char *buf;
    size_t got;
    if (out_len) {
        *out_len = 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    sz = ftell(fp);
    if (sz < 0 || sz > (16L * 1024L * 1024L) || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[got] = '\0';
    if (out_len) {
        *out_len = got;
    }
    return buf;
}

static int valid_mod_id(const char *id) {
    size_t i, len;
    if (!id) {
        return 0;
    }
    len = strlen(id);
    if (len == 0 || len > 63) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)id[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '.' || c == '_' || c == '-')) {
            return 0;
        }
    }
    return 1;
}

static int valid_rel_subpath(const char *rel) {
    if (!rel || !rel[0] || rel[0] == '/' || rel[0] == '\\') {
        return 0;
    }
    if (strstr(rel, "..") != NULL) {
        return 0;
    }
    return 1;
}

static void parse_semver(const char *s, int *maj, int *min, int *pat) {
    int a = 0, b = 0, c = 0;
    *maj = 0;
    *min = 0;
    *pat = 0;
    if (!s || !s[0]) {
        return;
    }
    if (*s == 'v' || *s == 'V') {
        s++;
    }
    if (sscanf(s, "%d.%d.%d", &a, &b, &c) >= 1) {
        *maj = a;
        *min = b;
        *pat = c;
    }
}

int Host_ModCompareSemver(const char *a, const char *b) {
    int am, an, ap, bm, bn, bp;
    parse_semver(a, &am, &an, &ap);
    parse_semver(b, &bm, &bn, &bp);
    if (am != bm) return (am < bm) ? -1 : 1;
    if (an != bn) return (an < bn) ? -1 : 1;
    if (ap != bp) return (ap < bp) ? -1 : 1;
    return 0;
}

const char *Host_ModStatusLabel(AcModStatus status) {
    switch (status) {
    case AC_MOD_OK:              return "OK";
    case AC_MOD_ERR_JSON:        return "ERR";
    case AC_MOD_ERR_VERSION:     return "VER";
    case AC_MOD_ERR_MISSING_DEP: return "DEP";
    case AC_MOD_ERR_CONFLICT:    return "CONFLICT";
    default:                     return "ERR";
    }
}

static int find_mod_index(const char *id) {
    int i;
    if (!id || !id[0]) {
        return -1;
    }
    for (i = 0; i < g_mod_count; i++) {
        if (strcmp(g_mods[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

static int read_str_array(const cJSON *arr, char out[][64], int max_items) {
    int count = 0;
    const cJSON *it = NULL;
    if (!cJSON_IsArray(arr)) {
        return 0;
    }
    cJSON_ArrayForEach(it, arr) {
        if (count >= max_items) {
            break;
        }
        if (cJSON_IsString(it) && it->valuestring && it->valuestring[0]) {
            copy_str(out[count], 64, it->valuestring);
            count++;
        }
    }
    return count;
}

static int read_path_array(const cJSON *arr, char out[][256], int max_items) {
    int count = 0;
    const cJSON *it = NULL;
    if (!cJSON_IsArray(arr)) {
        return 0;
    }
    cJSON_ArrayForEach(it, arr) {
        if (count >= max_items) {
            break;
        }
        if (cJSON_IsString(it) && valid_rel_subpath(it->valuestring)) {
            copy_str(out[count], 256, it->valuestring);
            count++;
        }
    }
    return count;
}

/* Parse a single mod folder. Returns:
 *   1 = parsed and matches game_id (out populated, possibly with AC_MOD_ERR_JSON)
 *   0 = skipped (no mod.json or does not target g_game_id) */
static int load_mod_folder(const char *mod_dir, const char *folder_name, AcModInfo *out) {
    char manifest_path[1280];
    char sub[1280];
    char *text;
    cJSON *root;
    const cJSON *schema, *id, *name, *ver, *author, *desc, *games, *min_ver, *scope;
    const cJSON *req, *conf, *parts, *missions;
    int game_match = 0;

    memset(out, 0, sizeof(*out));
    copy_str(out->dir, sizeof(out->dir), mod_dir);
    trim_trailing_sep(out->dir);

    if (!join_path(manifest_path, sizeof(manifest_path), out->dir, "mod.json") ||
        !is_file(manifest_path)) {
        return 0;
    }

    text = read_text_file(manifest_path, NULL);
    if (!text) {
        copy_str(out->id, sizeof(out->id), folder_name);
        copy_str(out->name, sizeof(out->name), folder_name);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Could not read mod.json.");
        return 1;
    }

    root = cJSON_Parse(text);
    free(text);
    if (!root || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        copy_str(out->id, sizeof(out->id), folder_name);
        copy_str(out->name, sizeof(out->name), folder_name);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Invalid JSON in mod.json.");
        return 1;
    }

    id = cJSON_GetObjectItemCaseSensitive(root, "id");
    name = cJSON_GetObjectItemCaseSensitive(root, "name");
    ver = cJSON_GetObjectItemCaseSensitive(root, "version");
    author = cJSON_GetObjectItemCaseSensitive(root, "author");
    desc = cJSON_GetObjectItemCaseSensitive(root, "description");
    schema = cJSON_GetObjectItemCaseSensitive(root, "schema");
    games = cJSON_GetObjectItemCaseSensitive(root, "games");
    min_ver = cJSON_GetObjectItemCaseSensitive(root, "min_port_version");
    scope = cJSON_GetObjectItemCaseSensitive(root, "scope");
    req = cJSON_GetObjectItemCaseSensitive(root, "requires");
    conf = cJSON_GetObjectItemCaseSensitive(root, "conflicts");
    parts = cJSON_GetObjectItemCaseSensitive(root, "parts");
    missions = cJSON_GetObjectItemCaseSensitive(root, "missions");

    if (cJSON_IsArray(games) && cJSON_GetArraySize(games) > 0) {
        const cJSON *g = NULL;
        cJSON_ArrayForEach(g, games) {
            if (cJSON_IsString(g) && g->valuestring &&
                SDL_strcasecmp(g->valuestring, g_game_id) == 0) {
                game_match = 1;
                break;
            }
        }
        if (!game_match) {
            cJSON_Delete(root);
            return 0;
        }
    } else {
        copy_str(out->id, sizeof(out->id), cJSON_IsString(id) ? id->valuestring : folder_name);
        copy_str(out->name, sizeof(out->name), cJSON_IsString(name) ? name->valuestring : folder_name);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Missing or empty 'games' list.");
        cJSON_Delete(root);
        return 1;
    }

    if (!cJSON_IsNumber(schema) || schema->valueint != 1) {
        copy_str(out->id, sizeof(out->id), cJSON_IsString(id) ? id->valuestring : folder_name);
        copy_str(out->name, sizeof(out->name), cJSON_IsString(name) ? name->valuestring : folder_name);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Unsupported mod.json schema.");
        cJSON_Delete(root);
        return 1;
    }

    if (!cJSON_IsString(id) || !valid_mod_id(id->valuestring)) {
        copy_str(out->id, sizeof(out->id), folder_name);
        copy_str(out->name, sizeof(out->name), cJSON_IsString(name) ? name->valuestring : folder_name);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Invalid mod 'id'.");
        cJSON_Delete(root);
        return 1;
    }
    copy_str(out->id, sizeof(out->id), id->valuestring);

    if (!cJSON_IsString(name) || !name->valuestring[0] ||
        !cJSON_IsString(ver) || !ver->valuestring[0]) {
        copy_str(out->name, sizeof(out->name), cJSON_IsString(name) ? name->valuestring : out->id);
        out->status = AC_MOD_ERR_JSON;
        copy_str(out->status_detail, sizeof(out->status_detail), "Missing 'name' or 'version'.");
        cJSON_Delete(root);
        return 1;
    }

    copy_str(out->name, sizeof(out->name), name->valuestring);
    copy_str(out->version, sizeof(out->version), ver->valuestring);
    if (cJSON_IsString(author)) {
        copy_str(out->author, sizeof(out->author), author->valuestring);
    }
    if (cJSON_IsString(desc)) {
        copy_str(out->description, sizeof(out->description), desc->valuestring);
    }
    if (cJSON_IsString(min_ver)) {
        copy_str(out->min_port_version, sizeof(out->min_port_version), min_ver->valuestring);
    }

    out->require_count = read_str_array(req, out->requires_ids, AC_MOD_MAX_DEPS);
    out->conflict_count = read_str_array(conf, out->conflicts_ids, AC_MOD_MAX_DEPS);
    out->part_file_count = read_path_array(parts, out->part_files, AC_MOD_MAX_FILES);
    out->mission_file_count = read_path_array(missions, out->mission_files, AC_MOD_MAX_FILES);

    out->scope = AC_MOD_SCOPE_COSMETIC;
    if (cJSON_IsString(scope) && SDL_strcasecmp(scope->valuestring, "gameplay") == 0) {
        out->scope = AC_MOD_SCOPE_GAMEPLAY;
    }

    if (join_path(sub, sizeof(sub), out->dir, "disc") && is_dir(sub)) {
        out->has_disc = 1;
    }
    if (join_path(sub, sizeof(sub), out->dir, "textures") && is_dir(sub)) {
        out->has_textures = 1;
    }
    if (join_path(sub, sizeof(sub), out->dir, "music") && is_dir(sub)) {
        out->has_music = 1;
    }
    if (join_path(sub, sizeof(sub), out->dir, "cutscenes") && is_dir(sub)) {
        out->has_cutscenes = 1;
    }
    if (join_path(sub, sizeof(sub), out->dir, "locale") && is_dir(sub)) {
        out->has_locale = 1;
    }

    /* Auto-promote to gameplay whenever parts, missions, or disc/ overrides exist. */
    if (out->part_file_count > 0 || out->mission_file_count > 0 || out->has_disc) {
        out->scope = AC_MOD_SCOPE_GAMEPLAY;
    }

    cJSON_Delete(root);
    out->status = AC_MOD_OK;
    return 1;
}

typedef struct {
    AcModInfo *list;
    int count;
    int cap;
} DiscoveredList;

static SDL_EnumerationResult SDLCALL scan_mods_cb(void *userdata, const char *dirname, const char *fname) {
    DiscoveredList *dl = (DiscoveredList *)userdata;
    char child[1280];
    AcModInfo info;
    int i;

    if (!fname || !fname[0] || fname[0] == '.') {
        return SDL_ENUM_CONTINUE;
    }
    if (!join_path(child, sizeof(child), dirname, fname) || !is_dir(child)) {
        return SDL_ENUM_CONTINUE;
    }
    if (!load_mod_folder(child, fname, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    /* Duplicate ID: later scan dir (user data_dir) wins over exe_dir. */
    for (i = 0; i < dl->count; i++) {
        if (strcmp(dl->list[i].id, info.id) == 0) {
            dl->list[i] = info;
            return SDL_ENUM_CONTINUE;
        }
    }
    if (dl->count < dl->cap) {
        dl->list[dl->count++] = info;
    }
    return SDL_ENUM_CONTINUE;
}

static int cmp_mod_id(const void *a, const void *b) {
    const AcModInfo *ma = (const AcModInfo *)a;
    const AcModInfo *mb = (const AcModInfo *)b;
    return strcmp(ma->id, mb->id);
}

static void fnv_bytes(uint64_t *h, const void *data, size_t len) {
    const unsigned char *p = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < len; i++) {
        *h ^= (uint64_t)p[i];
        *h *= FNV1A_PRIME;
    }
}

static void fnv_str(uint64_t *h, const char *s) {
    if (!s) {
        return;
    }
    fnv_bytes(h, s, strlen(s) + 1);
}

static void fnv_file(uint64_t *h, const char *path) {
    FILE *fp = fopen(path, "rb");
    unsigned char buf[4096];
    size_t n;
    if (!fp) {
        fnv_str(h, "<missing>");
        return;
    }
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        fnv_bytes(h, buf, n);
    }
    fclose(fp);
}

typedef struct {
    char base[1152];
    char rels[MOD_MAX_HASH_FILES][256];
    int count;
} HashDirList;

static void hash_disc_walk(HashDirList *hl, const char *rel_prefix);

typedef struct {
    HashDirList *hl;
    const char *rel_prefix;
    char subdirs[64][256];
    int sub_count;
} DiscWalkCtx;

static SDL_EnumerationResult SDLCALL disc_walk_cb(void *ud, const char *dir, const char *fname) {
    DiscWalkCtx *ctx = (DiscWalkCtx *)ud;
    char full[1408];
    char rel[256];
    if (!fname || !fname[0] || fname[0] == '.') {
        return SDL_ENUM_CONTINUE;
    }
    if (!join_path(full, sizeof(full), dir, fname)) {
        return SDL_ENUM_CONTINUE;
    }
    if (ctx->rel_prefix && ctx->rel_prefix[0]) {
        if (snprintf(rel, sizeof(rel), "%s/%s", ctx->rel_prefix, fname) >= (int)sizeof(rel)) {
            return SDL_ENUM_CONTINUE;
        }
    } else {
        copy_str(rel, sizeof(rel), fname);
    }
    if (is_dir(full)) {
        if (ctx->sub_count < 64) {
            copy_str(ctx->subdirs[ctx->sub_count++], sizeof(ctx->subdirs[0]), rel);
        }
    } else if (is_file(full)) {
        if (ctx->hl->count < MOD_MAX_HASH_FILES) {
            copy_str(ctx->hl->rels[ctx->hl->count++], sizeof(ctx->hl->rels[0]), rel);
        }
    }
    return SDL_ENUM_CONTINUE;
}

static void hash_disc_walk(HashDirList *hl, const char *rel_prefix) {
    DiscWalkCtx ctx;
    char dir_path[1408];
    int i;
    ctx.hl = hl;
    ctx.rel_prefix = rel_prefix;
    ctx.sub_count = 0;
    if (rel_prefix && rel_prefix[0]) {
        if (!join_path(dir_path, sizeof(dir_path), hl->base, rel_prefix)) {
            return;
        }
    } else {
        copy_str(dir_path, sizeof(dir_path), hl->base);
    }
    SDL_EnumerateDirectory(dir_path, disc_walk_cb, &ctx);
    for (i = 0; i < ctx.sub_count; i++) {
        hash_disc_walk(hl, ctx.subdirs[i]);
    }
}

static int cmp_rel_path(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

static void compute_gameplay_hash(void) {
    uint64_t h = FNV1A_OFFSET_BASIS;
    int any = 0;
    int i, j;

    for (i = 0; i < g_mod_count; i++) {
        const AcModInfo *m = &g_mods[i];
        char full[1408];
        if (!m->active || m->scope != AC_MOD_SCOPE_GAMEPLAY) {
            continue;
        }
        any = 1;
        fnv_str(&h, m->id);
        fnv_str(&h, m->version);
        for (j = 0; j < m->part_file_count; j++) {
            fnv_str(&h, "part");
            fnv_str(&h, m->part_files[j]);
            if (join_path(full, sizeof(full), m->dir, m->part_files[j])) {
                fnv_file(&h, full);
            }
        }
        for (j = 0; j < m->mission_file_count; j++) {
            fnv_str(&h, "mission");
            fnv_str(&h, m->mission_files[j]);
            if (join_path(full, sizeof(full), m->dir, m->mission_files[j])) {
                fnv_file(&h, full);
            }
        }
        if (m->has_disc) {
            HashDirList *hl = (HashDirList *)calloc(1, sizeof(*hl));
            if (hl) {
                if (join_path(hl->base, sizeof(hl->base), m->dir, "disc")) {
                    hash_disc_walk(hl, "");
                    if (hl->count > 1) {
                        qsort(hl->rels, (size_t)hl->count, sizeof(hl->rels[0]), cmp_rel_path);
                    }
                    for (j = 0; j < hl->count; j++) {
                        fnv_str(&h, "disc");
                        fnv_str(&h, hl->rels[j]);
                        if (join_path(full, sizeof(full), hl->base, hl->rels[j])) {
                            fnv_file(&h, full);
                        }
                    }
                }
                free(hl);
            }
        }
    }
    g_gameplay_hash = any ? h : 0ULL;
}

void Host_ModRevalidate(void) {
    int i, j, changed;

    for (i = 0; i < g_mod_count; i++) {
        AcModInfo *m = &g_mods[i];
        m->active = 0;
        if (m->status != AC_MOD_ERR_JSON) {
            m->status = AC_MOD_OK;
            m->status_detail[0] = '\0';
        }
        if (m->status == AC_MOD_OK && m->min_port_version[0] && g_port_version[0]) {
            if (Host_ModCompareSemver(g_port_version, m->min_port_version) < 0) {
                m->status = AC_MOD_ERR_VERSION;
                snprintf(m->status_detail, sizeof(m->status_detail),
                         "Requires port v%s or newer.", m->min_port_version);
            }
        }
    }

    if (g_safe_mode) {
        g_gameplay_hash = 0ULL;
        return;
    }

    /* Check conflicts among enabled mods. */
    for (i = 0; i < g_mod_count; i++) {
        AcModInfo *m = &g_mods[i];
        if (!m->enabled || m->status != AC_MOD_OK) {
            continue;
        }
        for (j = 0; j < m->conflict_count; j++) {
            int idx = find_mod_index(m->conflicts_ids[j]);
            if (idx >= 0 && g_mods[idx].enabled) {
                m->status = AC_MOD_ERR_CONFLICT;
                snprintf(m->status_detail, sizeof(m->status_detail),
                         "Conflicts with %s.", m->conflicts_ids[j]);
                if (g_mods[idx].status == AC_MOD_OK) {
                    g_mods[idx].status = AC_MOD_ERR_CONFLICT;
                    snprintf(g_mods[idx].status_detail, sizeof(g_mods[idx].status_detail),
                             "Conflicts with %s.", m->id);
                }
                break;
            }
        }
    }

    /* Iteratively resolve dependencies to fixed point. */
    do {
        changed = 0;
        for (i = 0; i < g_mod_count; i++) {
            AcModInfo *m = &g_mods[i];
            if (!m->enabled || m->status != AC_MOD_OK) {
                continue;
            }
            for (j = 0; j < m->require_count; j++) {
                int idx = find_mod_index(m->requires_ids[j]);
                if (idx < 0 || !g_mods[idx].enabled || g_mods[idx].status != AC_MOD_OK) {
                    m->status = AC_MOD_ERR_MISSING_DEP;
                    snprintf(m->status_detail, sizeof(m->status_detail),
                             "Requires %s.", m->requires_ids[j]);
                    changed = 1;
                    break;
                }
            }
        }
    } while (changed);

    for (i = 0; i < g_mod_count; i++) {
        g_mods[i].active = (g_mods[i].enabled && g_mods[i].status == AC_MOD_OK) ? 1 : 0;
    }
    compute_gameplay_hash();
}

static void apply_locale_json(const char *path) {
    char *text = read_text_file(path, NULL);
    cJSON *root;
    const cJSON *item = NULL;
    if (!text) {
        return;
    }
    root = cJSON_Parse(text);
    free(text);
    if (!root || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return;
    }
    cJSON_ArrayForEach(item, root) {
        if (item->string && cJSON_IsString(item) && item->valuestring) {
            Host_LocaleSetModOverride(item->string, item->valuestring);
        }
    }
    cJSON_Delete(root);
}

void Host_ModApply(void) {
    int i;
    int any_tex = 0;
    char sub[1280];

    Host_PakClearModOverlays();
    PsxTex_ClearExtraDirs();
    Host_LocaleClearModOverrides();

    if (!g_safe_mode) {
        const char *ui_code = Host_LocaleUiCode();
        for (i = 0; i < g_mod_count; i++) {
            const AcModInfo *m = &g_mods[i];
            if (!m->active) {
                continue;
            }
            if (m->has_disc && join_path(sub, sizeof(sub), m->dir, "disc")) {
                Host_PakAddModOverlay(sub);
            }
            if (m->has_textures && join_path(sub, sizeof(sub), m->dir, "textures")) {
                if (PsxTex_AddExtraDir(sub) >= 0) {
                    any_tex = 1;
                }
            }
            if (m->has_locale) {
                char fname[64];
                if (join_path(sub, sizeof(sub), m->dir, "locale/en.json") && is_file(sub)) {
                    apply_locale_json(sub);
                }
                if (ui_code && ui_code[0] && strcmp(ui_code, "en") != 0) {
                    snprintf(fname, sizeof(fname), "locale/%s.json", ui_code);
                    if (join_path(sub, sizeof(sub), m->dir, fname) && is_file(sub)) {
                        apply_locale_json(sub);
                    }
                }
            }
        }
    }

    Host_PakCommitModOverlays();
    if (any_tex || PsxTex_HdEnabled()) {
        PsxTex_ScanPackDir(PsxTex_Dir());
    }
    if (g_apply_cb) {
        g_apply_cb();
    }
}

void Host_ModSetApplyCallback(void (*cb)(void)) {
    g_apply_cb = cb;
}

static void apply_saved_order(DiscoveredList *disc) {
    char *text = NULL;
    cJSON *root = NULL;
    const cJSON *mods_arr = NULL;
    int used[AC_MOD_MAX];
    int i, j;

    memset(used, 0, sizeof(used));
    g_mod_count = 0;

    if (g_order_path[0] && is_file(g_order_path)) {
        text = read_text_file(g_order_path, NULL);
        if (text) {
            root = cJSON_Parse(text);
            free(text);
        }
    }

    if (root && cJSON_IsObject(root)) {
        mods_arr = cJSON_GetObjectItemCaseSensitive(root, "mods");
        if (cJSON_IsArray(mods_arr)) {
            const cJSON *it = NULL;
            cJSON_ArrayForEach(it, mods_arr) {
                const cJSON *id_item = cJSON_GetObjectItemCaseSensitive(it, "id");
                const cJSON *en_item = cJSON_GetObjectItemCaseSensitive(it, "enabled");
                if (!cJSON_IsString(id_item) || !id_item->valuestring) {
                    continue;
                }
                for (i = 0; i < disc->count; i++) {
                    if (!used[i] && strcmp(disc->list[i].id, id_item->valuestring) == 0) {
                        if (g_mod_count < AC_MOD_MAX) {
                            g_mods[g_mod_count] = disc->list[i];
                            g_mods[g_mod_count].enabled = cJSON_IsBool(en_item)
                                                              ? (cJSON_IsTrue(en_item) ? 1 : 0)
                                                              : 0;
                            g_mod_count++;
                        }
                        used[i] = 1;
                        break;
                    }
                }
            }
        }
    }
    cJSON_Delete(root);

    /* Newly discovered mods default to OFF and sort alphabetically by id. */
    {
        AcModInfo remaining[AC_MOD_MAX];
        int rem_count = 0;
        for (i = 0; i < disc->count; i++) {
            if (!used[i] && rem_count < AC_MOD_MAX) {
                remaining[rem_count] = disc->list[i];
                remaining[rem_count].enabled = 0;
                rem_count++;
            }
        }
        if (rem_count > 1) {
            qsort(remaining, (size_t)rem_count, sizeof(remaining[0]), cmp_mod_id);
        }
        for (j = 0; j < rem_count && g_mod_count < AC_MOD_MAX; j++) {
            g_mods[g_mod_count++] = remaining[j];
        }
    }
}

int Host_ModReload(void) {
    DiscoveredList dl;
    dl.list = (AcModInfo *)calloc(AC_MOD_MAX, sizeof(AcModInfo));
    if (!dl.list) {
        return -1;
    }
    dl.count = 0;
    dl.cap = AC_MOD_MAX;

    if (g_override_mods_dir[0]) {
        if (is_dir(g_override_mods_dir)) {
            SDL_EnumerateDirectory(g_override_mods_dir, scan_mods_cb, &dl);
        }
    } else {
        if (g_exe_mods_dir[0] && is_dir(g_exe_mods_dir)) {
            SDL_EnumerateDirectory(g_exe_mods_dir, scan_mods_cb, &dl);
        }
        if (g_data_mods_dir[0] &&
            strcmp(g_data_mods_dir, g_exe_mods_dir) != 0 &&
            is_dir(g_data_mods_dir)) {
            SDL_EnumerateDirectory(g_data_mods_dir, scan_mods_cb, &dl);
        }
    }

    apply_saved_order(&dl);
    free(dl.list);
    Host_ModRevalidate();
    return g_mod_count;
}

int Host_ModInit(const char *game_id, const char *port_version,
                 const char *exe_dir, const char *data_dir,
                 const char *override_mods_dir, int disabled_safe_mode) {
    g_safe_mode = disabled_safe_mode ? 1 : 0;
    copy_str(g_game_id, sizeof(g_game_id), (game_id && game_id[0]) ? game_id : "ac1");
    copy_str(g_port_version, sizeof(g_port_version), port_version ? port_version : "0.0.0");

    g_exe_mods_dir[0] = '\0';
    g_data_mods_dir[0] = '\0';
    g_override_mods_dir[0] = '\0';
    g_order_path[0] = '\0';

    if (override_mods_dir && override_mods_dir[0]) {
        copy_str(g_override_mods_dir, sizeof(g_override_mods_dir), override_mods_dir);
        trim_trailing_sep(g_override_mods_dir);
        join_path(g_order_path, sizeof(g_order_path), g_override_mods_dir, "load_order.json");
    } else {
        if (exe_dir && exe_dir[0]) {
            join_path(g_exe_mods_dir, sizeof(g_exe_mods_dir), exe_dir, "mods");
            trim_trailing_sep(g_exe_mods_dir);
        }
        if (data_dir && data_dir[0]) {
            join_path(g_data_mods_dir, sizeof(g_data_mods_dir), data_dir, "mods");
            trim_trailing_sep(g_data_mods_dir);
        }
        if (g_data_mods_dir[0]) {
            join_path(g_order_path, sizeof(g_order_path), g_data_mods_dir, "load_order.json");
        } else if (g_exe_mods_dir[0]) {
            join_path(g_order_path, sizeof(g_order_path), g_exe_mods_dir, "load_order.json");
        }
    }

    return Host_ModReload();
}

int Host_ModSaveOrder(void) {
    char dir_buf[1152];
    char tmp_path[1200];
    char *slash;
    cJSON *root, *arr;
    char *json;
    FILE *fp;
    int i;

    if (!g_order_path[0]) {
        return -1;
    }
    copy_str(dir_buf, sizeof(dir_buf), g_order_path);
    slash = strrchr(dir_buf, '/');
    if (slash && slash != dir_buf) {
        *slash = '\0';
        SDL_CreateDirectory(dir_buf);
    }

    root = cJSON_CreateObject();
    if (!root) {
        return -1;
    }
    cJSON_AddNumberToObject(root, "schema", 1);
    arr = cJSON_AddArrayToObject(root, "mods");
    if (!arr) {
        cJSON_Delete(root);
        return -1;
    }
    for (i = 0; i < g_mod_count; i++) {
        cJSON *entry = cJSON_CreateObject();
        if (!entry) {
            cJSON_Delete(root);
            return -1;
        }
        cJSON_AddStringToObject(entry, "id", g_mods[i].id);
        cJSON_AddBoolToObject(entry, "enabled", g_mods[i].enabled ? 1 : 0);
        cJSON_AddItemToArray(arr, entry);
    }

    json = cJSON_Print(root);
    cJSON_Delete(root);
    if (!json) {
        return -1;
    }

    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", g_order_path) >= (int)sizeof(tmp_path)) {
        free(json);
        return -1;
    }
    fp = fopen(tmp_path, "wb");
    if (!fp) {
        free(json);
        return -1;
    }
    fputs(json, fp);
    fputc('\n', fp);
    free(json);
    if (fclose(fp) != 0) {
        remove(tmp_path);
        return -1;
    }
    remove(g_order_path);
    if (rename(tmp_path, g_order_path) != 0) {
        remove(tmp_path);
        return -1;
    }
    return 0;
}

void Host_ModShutdown(void) {
    Host_PakClearModOverlays();
    PsxTex_ClearExtraDirs();
    Host_LocaleClearModOverrides();
    g_mod_count = 0;
    g_gameplay_hash = 0ULL;
    g_apply_cb = NULL;
    g_safe_mode = 0;
}

int Host_ModCount(void) {
    return g_mod_count;
}

const AcModInfo *Host_ModGet(int idx) {
    if (idx < 0 || idx >= g_mod_count) {
        return NULL;
    }
    return &g_mods[idx];
}

const AcModInfo *Host_ModFind(const char *id) {
    int idx = find_mod_index(id);
    return (idx >= 0) ? &g_mods[idx] : NULL;
}

int Host_ModSetEnabled(int idx, int enabled) {
    if (idx < 0 || idx >= g_mod_count) {
        return -1;
    }
    g_mods[idx].enabled = enabled ? 1 : 0;
    return 0;
}

int Host_ModMove(int idx, int delta) {
    int target;
    AcModInfo tmp;
    if (idx < 0 || idx >= g_mod_count || delta == 0) {
        return idx;
    }
    target = idx + delta;
    if (target < 0) target = 0;
    if (target >= g_mod_count) target = g_mod_count - 1;
    if (target == idx) {
        return idx;
    }
    tmp = g_mods[idx];
    if (target < idx) {
        memmove(&g_mods[target + 1], &g_mods[target], (size_t)(idx - target) * sizeof(AcModInfo));
    } else {
        memmove(&g_mods[idx], &g_mods[idx + 1], (size_t)(target - idx) * sizeof(AcModInfo));
    }
    g_mods[target] = tmp;
    return target;
}

int Host_ModIsSafeMode(void) {
    return g_safe_mode ? 1 : 0;
}

const char *Host_ModOrderPath(void) {
    return g_order_path;
}

int Host_ModHasGameplayMods(void) {
    int i;
    if (g_safe_mode) {
        return 0;
    }
    for (i = 0; i < g_mod_count; i++) {
        if (g_mods[i].active && g_mods[i].scope == AC_MOD_SCOPE_GAMEPLAY) {
            return 1;
        }
    }
    return 0;
}

uint64_t Host_ModGameplayHash(void) {
    return g_gameplay_hash;
}

static int iterate_json_list(int is_mission, AcModJsonFileFn cb, void *user) {
    int i, j, visited = 0;
    if (!cb || g_safe_mode) {
        return 0;
    }
    for (i = 0; i < g_mod_count; i++) {
        const AcModInfo *m = &g_mods[i];
        int fcount;
        if (!m->active) {
            continue;
        }
        fcount = is_mission ? m->mission_file_count : m->part_file_count;
        for (j = 0; j < fcount; j++) {
            const char *rel = is_mission ? m->mission_files[j] : m->part_files[j];
            char full[1408];
            char *text;
            cJSON *root;
            if (!join_path(full, sizeof(full), m->dir, rel)) {
                continue;
            }
            text = read_text_file(full, NULL);
            if (!text) {
                continue;
            }
            root = cJSON_Parse(text);
            free(text);
            if (!root) {
                continue;
            }
            cb(m->id, full, root, user);
            cJSON_Delete(root);
            visited++;
        }
    }
    return visited;
}

int Host_ModForEachPartFile(AcModJsonFileFn cb, void *user) {
    return iterate_json_list(0, cb, user);
}

int Host_ModForEachMissionFile(AcModJsonFileFn cb, void *user) {
    return iterate_json_list(1, cb, user);
}
