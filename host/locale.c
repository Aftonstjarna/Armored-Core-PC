#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#include "host/locale.h"
#ifdef AC_PIE
#include "psyq/ps1mem.h"
#endif

#define LOC_MAX_STRINGS      512
#define LOC_MAX_TRANSLATIONS 512
#define LOC_STR_POOL_SIZE    131072

typedef struct {
    const char *key;
    const char *val;
} LocaleStrEntry;

static AcLocaleInfo g_locales[AC_LOC_MAX_LOCALES];
static int g_locale_count;
static int g_locale_inited;

static char g_ui_code[16] = "en";
static int g_ui_literal_braces;
#ifdef AC_PIE
static char *g_ui_str_pool;
#else
static char g_ui_str_pool[LOC_STR_POOL_SIZE];
#endif
static size_t g_ui_str_used;
static LocaleStrEntry g_ui_strings[LOC_MAX_STRINGS];
static int g_ui_string_count;
static LocaleStrEntry g_tr_strings[LOC_MAX_TRANSLATIONS];
static int g_tr_string_count;

#define LOC_MAX_MOD_OVERRIDES 512
#define LOC_MOD_POOL_SIZE     32768
static char g_mod_str_pool[LOC_MOD_POOL_SIZE];
static size_t g_mod_str_used;
static LocaleStrEntry g_mod_strings[LOC_MAX_MOD_OVERRIDES];
static int g_mod_string_count;

static const char *const k_voice_xa_paths[18] = {
    "GG/BGM/TALK00.XA", "GG/BGM/TALK01.XA", "GG/BGM/TALK02.XA",
    "GG/BGM/TALK03.XA", "GG/BGM/TALK04.XA", "GG/BGM/TALK05.XA",
    "GG/BGM/CPU00.XA",  "GG/BGM/CPU01.XA",  "GG/BGM/CPU02.XA",  "GG/BGM/CPU03.XA",
    "GG/BGM/CPU10.XA",  "GG/BGM/CPU11.XA",  "GG/BGM/CPU12.XA",  "GG/BGM/CPU13.XA",
    "GG/BGM/CPU20.XA",  "GG/BGM/CPU21.XA",  "GG/BGM/CPU22.XA",  "GG/BGM/CPU23.XA",
};

static const char *const k_fmv_str_paths[9] = {
    "GG/STR/ACOPA.STR", "GG/STR/ACOPB.STR", "GG/STR/DEMOPLAY.STR", "GG/STR/STAFF.STR",
    "GG/STR/ACED1.STR", "GG/STR/ACED2.STR", "GG/STR/ACED3.STR",    "GG/STR/ACED4.STR",
    "GG/STR/ACED5.STR",
};

static int loc_stricmp(const char *a, const char *b) {
    if (!a || !b) {
        return (a == b) ? 0 : (a ? 1 : -1);
    }
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static void trim_whitespace(char *s) {
    size_t len;
    char *p = s;
    if (!s) {
        return;
    }
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
    }
    if (p != s) {
        memmove(s, p, strlen(p) + 1);
    }
    len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

static void copy_lower(char *dst, size_t dst_sz, const char *src) {
    size_t i = 0;
    if (!dst || dst_sz == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (src[i] && i + 1 < dst_sz) {
        dst[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

static void copy_upper(char *dst, size_t dst_sz, const char *src) {
    size_t i = 0;
    if (!dst || dst_sz == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (src[i] && i + 1 < dst_sz) {
        dst[i] = (char)toupper((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

static int valid_code(const char *code) {
    size_t len = 0;
    if (!code || !code[0]) {
        return 0;
    }
    while (code[len]) {
        unsigned char ch = (unsigned char)code[len];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) {
            return 0;
        }
        len++;
        if (len >= 16) {
            return 0;
        }
    }
    return 1;
}

static int join_path(char *out, size_t out_sz, const char *base, const char *rel) {
    size_t blen;
    int need_sep;
    if (!out || out_sz == 0 || !base || !base[0] || !rel || !rel[0]) {
        if (out && out_sz > 0) {
            out[0] = '\0';
        }
        return 0;
    }
    blen = strlen(base);
    need_sep = (base[blen - 1] != '/' && base[blen - 1] != '\\') ? 1 : 0;
    if (need_sep) {
        return snprintf(out, out_sz, "%s/%s", base, rel) < (int)out_sz;
    }
    return snprintf(out, out_sz, "%s%s", base, rel) < (int)out_sz;
}

static int is_dir_path(const char *path) {
    if (!path || !path[0]) {
        return 0;
    }
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) ? 1 : 0;
#else
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) ? 1 : 0;
#endif
}

static long file_size_if_exists(const char *dir, const char *rel) {
    char full[1600];
    FILE *fp;
    long sz = -1;
    if (!join_path(full, sizeof(full), dir, rel)) {
        return -1;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return -1;
    }
    if (fseek(fp, 0, SEEK_END) == 0) {
        sz = ftell(fp);
    }
    fclose(fp);
    return sz;
}

static const char *default_name_for_code(const char *code) {
    if (!code) return "";
    if (strcmp(code, "en") == 0) return "ENGLISH";
    if (strcmp(code, "jp") == 0) return "JAPANESE";
    if (strcmp(code, "es") == 0) return "SPANISH";
    if (strcmp(code, "fr") == 0) return "FRENCH";
    if (strcmp(code, "de") == 0) return "GERMAN";
    if (strcmp(code, "it") == 0) return "ITALIAN";
    if (strcmp(code, "pt") == 0) return "PORTUGUESE";
    if (strcmp(code, "pt-br") == 0) return "PT-BR";
    if (strcmp(code, "ko") == 0) return "KOREAN";
    if (strcmp(code, "zh") == 0) return "CHINESE";
    return NULL;
}

static void ui_strings_clear(void) {
    g_ui_str_used = 0;
    g_ui_string_count = 0;
    g_tr_string_count = 0;
}

static int hex_nibble(unsigned char ch) {
    if (ch >= '0' && ch <= '9') return (int)(ch - '0');
    if (ch >= 'a' && ch <= 'f') return (int)(ch - 'a') + 10;
    if (ch >= 'A' && ch <= 'F') return (int)(ch - 'A') + 10;
    return -1;
}

static const char *pool_store_bytes(const char *src, size_t len) {
    char *dst;
#ifdef AC_PIE
    if (!g_ui_str_pool) {
        g_ui_str_pool = (char *)Ps1_LowAlloc(LOC_STR_POOL_SIZE, 16);
        if (!g_ui_str_pool) {
            return NULL;
        }
    }
#endif
    if (g_ui_str_used + len + 1 > LOC_STR_POOL_SIZE) {
        return NULL;
    }
    dst = g_ui_str_pool + g_ui_str_used;
    if (len > 0) {
        memcpy(dst, src, len);
    }
    dst[len] = '\0';
    g_ui_str_used += len + 1;
    return dst;
}

static const char *pool_store_decoded(const char *raw, size_t len, int is_quoted) {
    char tmp[1024];
    size_t i = 0, out = 0;
    if (!is_quoted) {
        return pool_store_bytes(raw, len);
    }
    while (i < len && out + 1 < sizeof(tmp)) {
        if (raw[i] == '\\' && i + 1 < len) {
            unsigned char nx = (unsigned char)raw[i + 1];
            if (nx == '\\') {
                tmp[out++] = '\\';
                i += 2;
                continue;
            }
            if (nx == '"') {
                tmp[out++] = '"';
                i += 2;
                continue;
            }
            if (nx == 'x' && i + 3 < len) {
                int hi = hex_nibble((unsigned char)raw[i + 2]);
                int lo = hex_nibble((unsigned char)raw[i + 3]);
                if (hi >= 0 && lo >= 0) {
                    tmp[out++] = (char)((hi << 4) | lo);
                    i += 4;
                    continue;
                }
            }
        }
        tmp[out++] = raw[i++];
    }
    return pool_store_bytes(tmp, out);
}

static void strip_trailing_eol(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

static void trim_ascii_ws(char *s) {
    size_t len;
    char *p = s;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (p != s) {
        memmove(s, p, strlen(p) + 1);
    }
    len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static void ensure_en_registered(void) {
    if (g_locale_inited) {
        return;
    }
    memset(g_locales, 0, sizeof(g_locales));
    snprintf(g_locales[0].code, sizeof(g_locales[0].code), "en");
    snprintf(g_locales[0].name, sizeof(g_locales[0].name), "ENGLISH");
    snprintf(g_locales[0].encoding, sizeof(g_locales[0].encoding), "ascii");
    g_locales[0].dir[0] = '\0';
    g_locales[0].caps = AC_LOC_HAS_VOICE | AC_LOC_HAS_SUB | AC_LOC_HAS_FONT | AC_LOC_HAS_MENUS | AC_LOC_HAS_FMV;
    g_locale_count = 1;
    g_locale_inited = 1;
}

static int find_index(const char *code) {
    int i;
    if (!code || !code[0]) {
        return -1;
    }
    ensure_en_registered();
    for (i = 0; i < g_locale_count; i++) {
        if (loc_stricmp(g_locales[i].code, code) == 0) {
            return i;
        }
    }
    return -1;
}

static unsigned int probe_dir_caps(const char *dir, const char *encoding) {
    unsigned int caps = 0;
    int i;
    int has_sub_file = 0;

    if (file_size_if_exists(dir, "GG/COM/FDAT.T") > 0) {
        caps |= AC_LOC_HAS_VOICE;
    } else {
        for (i = 0; i < 18; i++) {
            if (file_size_if_exists(dir, k_voice_xa_paths[i]) > 0) {
                caps |= AC_LOC_HAS_VOICE;
                break;
            }
        }
    }

    if (file_size_if_exists(dir, "GG/COM/RTIM_100_FONT.TIM") > 20 ||
        file_size_if_exists(dir, "GG/COM/RTIM_100_JP_FONT.TIM") > 20) {
        caps |= AC_LOC_HAS_FONT;
    }

    if (file_size_if_exists(dir, "GG/COM/FDAT_200_SUB.BIN") > 12 ||
        file_size_if_exists(dir, "GG/COM/FDAT_200_JP_SUB.BIN") > 12) {
        has_sub_file = 1;
    }
    if (has_sub_file) {
        if (encoding && strcmp(encoding, "sjis") == 0) {
            if (caps & AC_LOC_HAS_FONT) {
                caps |= AC_LOC_HAS_SUB;
            }
        } else {
            caps |= AC_LOC_HAS_SUB;
        }
    }

    if (file_size_if_exists(dir, "GG/MS/MIS.T") > 0 ||
        file_size_if_exists(dir, "GG/MS/MENU_TIM.T") > 0 ||
        file_size_if_exists(dir, "GG/MS/MENU_TMD.T") > 0 ||
        file_size_if_exists(dir, "GG/MS/SPEC_T.T") > 0) {
        caps |= AC_LOC_HAS_MENUS;
    }

    for (i = 0; i < 9; i++) {
        if (file_size_if_exists(dir, k_fmv_str_paths[i]) > 0) {
            caps |= AC_LOC_HAS_FMV;
            break;
        }
    }

    if (file_size_if_exists(dir, "strings.ini") > 0) {
        caps |= AC_LOC_HAS_STRINGS;
    }

    return caps;
}

static void parse_locale_ini(const char *dir, char *code, size_t code_sz,
                             char *name, size_t name_sz,
                             char *encoding, size_t enc_sz,
                             int *literal_braces_out) {
    char ini_path[1600];
    char line[512];
    FILE *fp;

    if (literal_braces_out) {
        *literal_braces_out = 0;
    }
    if (!join_path(ini_path, sizeof(ini_path), dir, "locale.ini")) {
        return;
    }
    fp = fopen(ini_path, "r");
    if (!fp) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *eq;
        char *key;
        char *val;
        trim_whitespace(line);
        if (!line[0] || line[0] == '#' || line[0] == ';' || line[0] == '[') {
            continue;
        }
        eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        key = line;
        val = eq + 1;
        trim_whitespace(key);
        trim_whitespace(val);
        if (loc_stricmp(key, "code") == 0) {
            char tmp[16];
            copy_lower(tmp, sizeof(tmp), val);
            if (valid_code(tmp) && strcmp(tmp, "en") != 0 && strcmp(tmp, "off") != 0) {
                snprintf(code, code_sz, "%s", tmp);
            }
        } else if (loc_stricmp(key, "name") == 0 && val[0]) {
            copy_upper(name, name_sz, val);
        } else if (loc_stricmp(key, "encoding") == 0 && val[0]) {
            copy_lower(encoding, enc_sz, val);
        } else if (loc_stricmp(key, "literal_braces") == 0 && literal_braces_out) {
            *literal_braces_out = (strcmp(val, "1") == 0 ||
                                   loc_stricmp(val, "true") == 0 ||
                                   loc_stricmp(val, "yes") == 0) ? 1 : 0;
        }
    }
    fclose(fp);
}

static void try_register_dir(const char *dir, const char *default_code,
                             const char *force_name, const char *force_encoding) {
    char code[16];
    char name[32];
    char encoding[16];
    int literal_braces = 0;
    unsigned int caps;
    AcLocaleInfo *slot;

    if (g_locale_count >= AC_LOC_MAX_LOCALES || !is_dir_path(dir)) {
        return;
    }
    copy_lower(code, sizeof(code), default_code);
    if (!valid_code(code) || strcmp(code, "en") == 0 || strcmp(code, "off") == 0) {
        return;
    }
    name[0] = '\0';
    encoding[0] = '\0';
    parse_locale_ini(dir, code, sizeof(code), name, sizeof(name), encoding, sizeof(encoding), &literal_braces);
    if (find_index(code) >= 0) {
        return;
    }
    if (!encoding[0]) {
        if (force_encoding && force_encoding[0]) {
            copy_lower(encoding, sizeof(encoding), force_encoding);
        } else if (strcmp(code, "jp") == 0) {
            snprintf(encoding, sizeof(encoding), "sjis");
        } else {
            snprintf(encoding, sizeof(encoding), "ascii");
        }
    }
    if (!name[0]) {
        const char *dn = (force_name && force_name[0]) ? force_name : default_name_for_code(code);
        if (dn) {
            copy_upper(name, sizeof(name), dn);
        } else {
            copy_upper(name, sizeof(name), code);
        }
    }
    caps = probe_dir_caps(dir, encoding);
    if (caps == 0) {
        return;
    }
    if (strlen(dir) >= sizeof(slot->dir)) {
        return;
    }
    slot = &g_locales[g_locale_count++];
    memset(slot, 0, sizeof(*slot));
    snprintf(slot->code, sizeof(slot->code), "%s", code);
    snprintf(slot->name, sizeof(slot->name), "%s", name);
    snprintf(slot->encoding, sizeof(slot->encoding), "%s", encoding);
    snprintf(slot->dir, sizeof(slot->dir), "%s", dir);
    slot->literal_braces = literal_braces;
    slot->caps = caps;
}

static void scan_locale_parent(const char *parent_dir) {
    char child[1600];
    if (!is_dir_path(parent_dir)) {
        return;
    }
#ifdef _WIN32
    {
        char pattern[1600];
        WIN32_FIND_DATAA fd;
        HANDLE h;
        if (!join_path(pattern, sizeof(pattern), parent_dir, "*")) {
            return;
        }
        h = FindFirstFileA(pattern, &fd);
        if (h == INVALID_HANDLE_VALUE) {
            return;
        }
        do {
            if (fd.cFileName[0] == '.' || !(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                continue;
            }
            if (join_path(child, sizeof(child), parent_dir, fd.cFileName)) {
                try_register_dir(child, fd.cFileName, NULL, NULL);
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    {
        DIR *dp = opendir(parent_dir);
        struct dirent *de;
        if (!dp) {
            return;
        }
        while ((de = readdir(dp)) != NULL) {
            if (de->d_name[0] == '.') {
                continue;
            }
            if (join_path(child, sizeof(child), parent_dir, de->d_name)) {
                try_register_dir(child, de->d_name, NULL, NULL);
            }
        }
        closedir(dp);
    }
#endif
}

static int cmp_locale_code(const void *a, const void *b) {
    const AcLocaleInfo *la = (const AcLocaleInfo *)a;
    const AcLocaleInfo *lb = (const AcLocaleInfo *)b;
    return strcmp(la->code, lb->code);
}

int Host_LocaleScan(const char *assets_dir, const char *exe_dir, const char *data_dir) {
    char cand[1280];
    char prev_ui[16];

    snprintf(prev_ui, sizeof(prev_ui), "%s", g_ui_code);
    ui_strings_clear();
    g_locale_inited = 0;
    ensure_en_registered();

    if (assets_dir && assets_dir[0] && join_path(cand, sizeof(cand), assets_dir, "locale")) {
        scan_locale_parent(cand);
    }
    if (exe_dir && exe_dir[0] && join_path(cand, sizeof(cand), exe_dir, "assets/ac1/locale")) {
        scan_locale_parent(cand);
    }
    if (data_dir && data_dir[0] && join_path(cand, sizeof(cand), data_dir, "assets/ac1/locale")) {
        scan_locale_parent(cand);
    }
    if (data_dir && data_dir[0] && join_path(cand, sizeof(cand), data_dir, "locale")) {
        scan_locale_parent(cand);
    }

    /* Legacy fallback: register undub/ as "jp" when no locale/jp/ was found. */
    if (find_index("jp") < 0) {
        if (assets_dir && assets_dir[0] && join_path(cand, sizeof(cand), assets_dir, "undub")) {
            try_register_dir(cand, "jp", "JAPANESE", "sjis");
        }
    }
    if (find_index("jp") < 0) {
        if (exe_dir && exe_dir[0] && join_path(cand, sizeof(cand), exe_dir, "assets/ac1/undub")) {
            try_register_dir(cand, "jp", "JAPANESE", "sjis");
        }
    }
    if (find_index("jp") < 0) {
        if (data_dir && data_dir[0] && join_path(cand, sizeof(cand), data_dir, "assets/ac1/undub")) {
            try_register_dir(cand, "jp", "JAPANESE", "sjis");
        }
    }
    if (find_index("jp") < 0) {
        if (data_dir && data_dir[0] && join_path(cand, sizeof(cand), data_dir, "undub")) {
            try_register_dir(cand, "jp", "JAPANESE", "sjis");
        }
    }

    if (g_locale_count > 2) {
        qsort(&g_locales[1], (size_t)(g_locale_count - 1), sizeof(AcLocaleInfo), cmp_locale_code);
    }

    /* Restore previously active UI strings table if still available. */
    if (prev_ui[0] && loc_stricmp(prev_ui, "en") != 0) {
        Host_LocaleSetUi(prev_ui);
    }
    return g_locale_count;
}

int Host_LocaleCount(void) {
    ensure_en_registered();
    return g_locale_count;
}

const AcLocaleInfo *Host_LocaleGet(int idx) {
    ensure_en_registered();
    if (idx < 0 || idx >= g_locale_count) {
        return NULL;
    }
    return &g_locales[idx];
}

const AcLocaleInfo *Host_LocaleFind(const char *code) {
    int idx = find_index(code);
    return (idx >= 0) ? &g_locales[idx] : NULL;
}

int Host_LocaleHasCap(const char *code, unsigned int cap) {
    const AcLocaleInfo *info = Host_LocaleFind(code);
    return (info && (info->caps & cap) == cap) ? 1 : 0;
}

int Host_LocaleHasAnyCap(const char *code, unsigned int cap_mask) {
    const AcLocaleInfo *info = Host_LocaleFind(code);
    return (info && (info->caps & cap_mask) != 0) ? 1 : 0;
}

int Host_LocaleCountWithCap(unsigned int cap) {
    int i, n = 0;
    ensure_en_registered();
    for (i = 0; i < g_locale_count; i++) {
        if ((g_locales[i].caps & cap) == cap) {
            n++;
        }
    }
    return n;
}

int Host_LocaleCountWithAnyCap(unsigned int cap_mask) {
    int i, n = 0;
    ensure_en_registered();
    for (i = 0; i < g_locale_count; i++) {
        if ((g_locales[i].caps & cap_mask) != 0) {
            n++;
        }
    }
    return n;
}

const char *Host_LocaleDir(const char *code) {
    const AcLocaleInfo *info = Host_LocaleFind(code);
    return info ? info->dir : "";
}

const char *Host_LocaleDisplayName(const char *code) {
    static char upper_buf[4][32];
    static int upper_idx;
    const AcLocaleInfo *info;
    const char *dn;
    char low[16];

    if (!code || !code[0]) {
        return "ENGLISH";
    }
    if (loc_stricmp(code, "off") == 0) {
        return "OFF";
    }
    if (loc_stricmp(code, "auto") == 0) {
        return "MATCH DUB";
    }
    info = Host_LocaleFind(code);
    if (info && info->name[0]) {
        return info->name;
    }
    copy_lower(low, sizeof(low), code);
    dn = default_name_for_code(low);
    if (dn) {
        return dn;
    }
    upper_idx = (upper_idx + 1) & 3;
    copy_upper(upper_buf[upper_idx], sizeof(upper_buf[upper_idx]), code);
    return upper_buf[upper_idx];
}

const char *Host_LocaleNextWithCap(const char *cur_code, unsigned int cap, int delta, int include_off) {
    return Host_LocaleNextWithAnyCap(cur_code, cap, delta, include_off ? "off" : NULL);
}

const char *Host_LocaleNextWithAnyCap(const char *cur_code, unsigned int cap_mask, int delta, const char *leading_special) {
    const char *cands[AC_LOC_MAX_LOCALES + 1];
    int n = 0;
    int i;
    int cur_idx = -1;
    int step = (delta < 0) ? -1 : 1;

    ensure_en_registered();
    if (leading_special && leading_special[0]) {
        cands[n++] = leading_special;
    }
    for (i = 0; i < g_locale_count; i++) {
        if ((g_locales[i].caps & cap_mask) != 0) {
            cands[n++] = g_locales[i].code;
        }
    }
    if (n == 0) {
        return (leading_special && leading_special[0]) ? leading_special : "en";
    }
    if (cur_code && cur_code[0]) {
        for (i = 0; i < n; i++) {
            if (loc_stricmp(cands[i], cur_code) == 0) {
                cur_idx = i;
                break;
            }
        }
    }
    if (cur_idx < 0) {
        return cands[0];
    }
    cur_idx = (cur_idx + step + n) % n;
    return cands[cur_idx];
}

int Host_LocaleSetUi(const char *code) {
    char low[16];
    const AcLocaleInfo *info;
    char path[1600];
    char line[1024];
    FILE *fp;
    int in_translate = 0;

    copy_lower(low, sizeof(low), (code && code[0]) ? code : "en");
    ui_strings_clear();
    g_ui_literal_braces = 0;
    if (!low[0] || strcmp(low, "en") == 0) {
        snprintf(g_ui_code, sizeof(g_ui_code), "en");
        return 1;
    }
    snprintf(g_ui_code, sizeof(g_ui_code), "%s", low);
    info = Host_LocaleFind(low);
    if (!info || !info->dir[0]) {
        return 0;
    }
    g_ui_literal_braces = info->literal_braces ? 1 : 0;
    if (!(info->caps & AC_LOC_HAS_STRINGS)) {
        return 0;
    }
    if (!join_path(path, sizeof(path), info->dir, "strings.ini")) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *eq;
        char *key;
        char *val;
        const char *kstored;
        const char *vstored;
        size_t klen, vlen;
        int kquoted = 0, vquoted = 0;

        strip_trailing_eol(line);
        if (!line[0]) {
            continue;
        }
        /* Skip comments/sections when line starts with optional ASCII ws followed by #, ;, or [. */
        {
            char *p = line;
            while (*p == ' ' || *p == '\t') {
                p++;
            }
            if (!*p || *p == '#' || *p == ';') {
                continue;
            }
            if (*p == '[') {
                char *rb = strchr(p + 1, ']');
                if (rb) {
                    *rb = '\0';
                    trim_ascii_ws(p + 1);
                    in_translate = (loc_stricmp(p + 1, "translate") == 0) ? 1 : 0;
                    continue;
                }
            }
        }
        if (in_translate && line[0] == '"') {
            char *p = line + 1;
            eq = NULL;
            while (*p) {
                if (*p == '\\' && p[1]) {
                    p += 2;
                    continue;
                }
                if (*p == '"') {
                    p++;
                    eq = strchr(p, '=');
                    break;
                }
                p++;
            }
        } else {
            eq = strchr(line, '=');
        }
        if (!eq) {
            continue;
        }
        *eq = '\0';
        key = line;
        val = eq + 1;
        if (!in_translate) {
            trim_ascii_ws(key);
        } else {
            klen = strlen(key);
            if (klen >= 2 && key[0] == '"' && key[klen - 1] == '"') {
                key[klen - 1] = '\0';
                key++;
                kquoted = 1;
            }
        }
        klen = strlen(key);
        if (klen == 0) {
            continue;
        }
        vlen = strlen(val);
        if (vlen >= 2 && val[0] == '"' && val[vlen - 1] == '"') {
            val[vlen - 1] = '\0';
            val++;
            vlen -= 2;
            vquoted = 1;
        } else {
            trim_ascii_ws(val);
            vlen = strlen(val);
        }
        if (in_translate) {
            if (g_tr_string_count >= LOC_MAX_TRANSLATIONS) {
                continue;
            }
            kstored = pool_store_decoded(key, klen, kquoted);
            vstored = pool_store_decoded(val, vlen, vquoted);
            if (!kstored || !vstored) {
                break;
            }
            g_tr_strings[g_tr_string_count].key = kstored;
            g_tr_strings[g_tr_string_count].val = vstored;
            g_tr_string_count++;
        } else {
            if (g_ui_string_count >= LOC_MAX_STRINGS) {
                continue;
            }
            kstored = pool_store_bytes(key, klen);
            vstored = pool_store_decoded(val, vlen, vquoted);
            if (!kstored || !vstored) {
                break;
            }
            g_ui_strings[g_ui_string_count].key = kstored;
            g_ui_strings[g_ui_string_count].val = vstored;
            g_ui_string_count++;
        }
    }
    fclose(fp);
    return 1;
}

const char *Host_LocaleUiCode(void) {
    return g_ui_code[0] ? g_ui_code : "en";
}

int Host_LocaleLiteralBraces(void) {
    return g_ui_literal_braces;
}

void Host_LocaleClearModOverrides(void) {
    g_mod_str_used = 0;
    g_mod_string_count = 0;
}

static char *mod_pool_store(const char *s) {
    size_t len = strlen(s);
    char *dst;
    if (g_mod_str_used + len + 1 > LOC_MOD_POOL_SIZE) {
        return NULL;
    }
    dst = g_mod_str_pool + g_mod_str_used;
    memcpy(dst, s, len + 1);
    g_mod_str_used += len + 1;
    return dst;
}

void Host_LocaleSetModOverride(const char *key, const char *val) {
    int i;
    char *kstored, *vstored;
    if (!key || !key[0] || !val) {
        return;
    }
    for (i = 0; i < g_mod_string_count; i++) {
        if (strcmp(g_mod_strings[i].key, key) == 0) {
            vstored = mod_pool_store(val);
            if (vstored) {
                g_mod_strings[i].val = vstored;
            }
            return;
        }
    }
    if (g_mod_string_count >= LOC_MAX_MOD_OVERRIDES) {
        return;
    }
    kstored = mod_pool_store(key);
    vstored = mod_pool_store(val);
    if (!kstored || !vstored) {
        return;
    }
    g_mod_strings[g_mod_string_count].key = kstored;
    g_mod_strings[g_mod_string_count].val = vstored;
    g_mod_string_count++;
}

const char *Host_LocaleStr(const char *key, const char *fallback_en) {
    int i;
    if (!key || !key[0]) {
        return fallback_en;
    }
    for (i = 0; i < g_mod_string_count; i++) {
        if (strcmp(g_mod_strings[i].key, key) == 0) {
            return g_mod_strings[i].val;
        }
    }
    if (g_ui_string_count == 0) {
        return fallback_en;
    }
    for (i = 0; i < g_ui_string_count; i++) {
        if (strcmp(g_ui_strings[i].key, key) == 0) {
            return g_ui_strings[i].val;
        }
    }
    return fallback_en;
}

const char *Host_LocaleTranslate(const char *en_text) {
    int i;
    if (!en_text || !en_text[0] || g_tr_string_count == 0) {
        return en_text;
    }
    for (i = 0; i < g_tr_string_count; i++) {
        if (strcmp(g_tr_strings[i].key, en_text) == 0) {
            return g_tr_strings[i].val;
        }
    }
    return en_text;
}
