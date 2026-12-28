#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/card.h"

#define AC_CARD_MAX_FDS   16
#define AC_CARD_MAX_FILES 64

typedef struct {
    char name[20];
    int32_t attr;
    int32_t size;
    uint32_t next; /* __ptr32 */
    int32_t head;
    char system[4];
} Ps1DirEntry;

static char g_card_base[1024];
static int g_card_base_ready;
static FILE *g_fds[AC_CARD_MAX_FDS];

static char g_list_names[AC_CARD_MAX_FILES][20];
static int32_t g_list_sizes[AC_CARD_MAX_FILES];
static int g_list_count;
static int g_list_pos;

void Host_CardSetDir(const char *dir) {
    size_t n;
    if (!dir || !dir[0]) {
        return;
    }
    n = strlen(dir);
    if (n >= sizeof(g_card_base) - 16) {
        n = sizeof(g_card_base) - 16;
    }
    memcpy(g_card_base, dir, n);
    if (n > 0 && g_card_base[n - 1] != '/' && g_card_base[n - 1] != '\\') {
        g_card_base[n++] = '/';
    }
    g_card_base[n] = '\0';
    g_card_base_ready = 1;
}

void Host_CardResetDir(void) {
    g_card_base[0] = '\0';
    g_card_base_ready = 0;
}

static const char *card_base_dir(void) {
    if (!g_card_base_ready) {
#ifdef __ANDROID__
        const char *root = NULL;
        if ((SDL_GetAndroidExternalStorageState() & SDL_ANDROID_EXTERNAL_STORAGE_WRITE) != 0) {
            root = SDL_GetAndroidExternalStoragePath();
        }
        if (!root || !root[0]) {
            root = SDL_GetAndroidInternalStoragePath();
        }
        if (root && root[0]) {
            size_t len = strlen(root);
            if (len > 0 && root[len - 1] == '/') {
                snprintf(g_card_base, sizeof(g_card_base), "%ssaves/", root);
            } else {
                snprintf(g_card_base, sizeof(g_card_base), "%s/saves/", root);
            }
            g_card_base_ready = 1;
            return g_card_base;
        }
#endif
        char *pref = SDL_GetPrefPath("", "armored-core-pc");
        if (pref) {
            snprintf(g_card_base, sizeof(g_card_base), "%ssaves/", pref);
            SDL_free(pref);
        } else {
            snprintf(g_card_base, sizeof(g_card_base), "saves/");
        }
        g_card_base_ready = 1;
    }
    return g_card_base;
}

const char *Host_CardGetDir(void) {
    const char *dir = card_base_dir();
    SDL_CreateDirectory(dir);
    return dir;
}

static void ensure_slot_dir(int slot, char *out, size_t out_sz) {
    snprintf(out, out_sz, "%sslot%d", card_base_dir(), slot);
    SDL_CreateDirectory(out);
}

#define AC_MCD_RAW_SIZE    131072
#define AC_MCD_BLOCK_SIZE  8192
#define AC_MCD_MAX_BLOCKS  15
#define AC_MCD_GME_SIZE    134976
#define AC_MCD_GME_OFFSET  0xF40
#define AC_MCD_VMP_SIZE    131200
#define AC_MCD_VMP_OFFSET  0x80
#define AC_SAVE_SIZE       0xE80
#define AC_EMBLEM_SIZE     0x3B00
#define AC_IMPORT_MAX      256

typedef struct {
    char name[320];
    long long size;
    long long mtime;
} ImportedEntry;

static uint16_t rd_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_le32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static uint32_t sum_bytes(const uint8_t *buf, size_t len) {
    uint32_t s = 0;
    size_t i;
    for (i = 0; i < len; i++) {
        s += buf[i];
    }
    return s;
}

static int file_exists_regular(const char *path) {
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static int file_matches_bytes(const char *path, const uint8_t *data, size_t len) {
    SDL_PathInfo info;
    FILE *fp;
    uint8_t *tmp;
    int match = 0;

    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || (size_t)info.size != len) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    tmp = (uint8_t *)malloc(len);
    if (tmp && fread(tmp, 1, len, fp) == len && memcmp(tmp, data, len) == 0) {
        match = 1;
    }
    free(tmp);
    fclose(fp);
    return match;
}

static int write_exact_file(const char *path, const uint8_t *data, size_t len) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        return 0;
    }
    if (fwrite(data, 1, len, fp) != len) {
        fclose(fp);
        remove(path);
        return 0;
    }
    if (fclose(fp) != 0) {
        return 0;
    }
    return 1;
}

static int load_manifest(const char *path, ImportedEntry *entries, int max_entries) {
    FILE *fp = fopen(path, "r");
    char line[512];
    int count = 0;

    if (!fp) {
        return 0;
    }
    while (count < max_entries && fgets(line, sizeof(line), fp)) {
        char *t1, *t2;
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
            line[--n] = '\0';
        }
        t1 = strchr(line, '\t');
        if (!t1) {
            continue;
        }
        *t1++ = '\0';
        t2 = strchr(t1, '\t');
        if (!t2) {
            continue;
        }
        *t2++ = '\0';
        if (!line[0] || strlen(line) >= sizeof(entries[0].name)) {
            continue;
        }
        memcpy(entries[count].name, line, strlen(line) + 1);
        entries[count].size = strtoll(t1, NULL, 10);
        entries[count].mtime = strtoll(t2, NULL, 10);
        count++;
    }
    fclose(fp);
    return count;
}

static void save_manifest(const char *path, const ImportedEntry *entries, int count) {
    char tmp_path[1500];
    FILE *fp;
    int i;

    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);
    fp = fopen(tmp_path, "w");
    if (!fp) {
        return;
    }
    for (i = 0; i < count; i++) {
        fprintf(fp, "%s\t%lld\t%lld\n", entries[i].name, entries[i].size, entries[i].mtime);
    }
    if (fclose(fp) == 0) {
        if (!SDL_RenamePath(tmp_path, path)) {
            remove(tmp_path);
        }
    } else {
        remove(tmp_path);
    }
}

static int manifest_find(const ImportedEntry *entries, int count, const char *name) {
    int i;
    for (i = 0; i < count; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void manifest_upsert(ImportedEntry *entries, int *count, int max_entries,
                            const char *name, long long size, long long mtime) {
    int idx = manifest_find(entries, *count, name);
    if (idx >= 0) {
        entries[idx].size = size;
        entries[idx].mtime = mtime;
        return;
    }
    if (*count >= max_entries) {
        return;
    }
    strncpy(entries[*count].name, name, sizeof(entries[0].name) - 1);
    entries[*count].name[sizeof(entries[0].name) - 1] = '\0';
    entries[*count].size = size;
    entries[*count].mtime = mtime;
    (*count)++;
}

static const uint8_t *parse_mcd_image(const uint8_t *raw, size_t len) {
    if (len == AC_MCD_RAW_SIZE && raw[0] == 'M' && raw[1] == 'C') {
        return raw;
    }
    if (len == AC_MCD_GME_SIZE && memcmp(raw, "123-456-STD", 11) == 0 &&
        raw[AC_MCD_GME_OFFSET] == 'M' && raw[AC_MCD_GME_OFFSET + 1] == 'C') {
        return raw + AC_MCD_GME_OFFSET;
    }
    if (len == AC_MCD_VMP_SIZE && memcmp(raw, "\0PMV", 4) == 0 &&
        raw[AC_MCD_VMP_OFFSET] == 'M' && raw[AC_MCD_VMP_OFFSET + 1] == 'C') {
        return raw + AC_MCD_VMP_OFFSET;
    }
    return NULL;
}

static int import_mcd_file(const char *path, const char *rel_name, int slot) {
    SDL_PathInfo info;
    FILE *fp;
    uint8_t *raw = NULL;
    const uint8_t *card;
    uint8_t chain_buf[AC_MCD_MAX_BLOCKS * AC_MCD_BLOCK_SIZE];
    char slot_dir[1100];
    int blk;
    int imported = 0;

    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        return -1;
    }
    if (info.size != AC_MCD_RAW_SIZE &&
        info.size != AC_MCD_GME_SIZE &&
        info.size != AC_MCD_VMP_SIZE) {
        return -1;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return -1;
    }
    raw = (uint8_t *)malloc((size_t)info.size);
    if (!raw || fread(raw, 1, (size_t)info.size, fp) != (size_t)info.size) {
        free(raw);
        fclose(fp);
        return -1;
    }
    fclose(fp);

    card = parse_mcd_image(raw, (size_t)info.size);
    if (!card) {
        free(raw);
        return -1;
    }

    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));

    for (blk = 1; blk <= AC_MCD_MAX_BLOCKS; blk++) {
        const uint8_t *frame = card + blk * 128;
        uint32_t state = rd_le32(frame);
        char name[21];
        char letter;
        uint16_t visited = 0;
        int cur = blk;
        int nblocks = 0;
        size_t total_bytes;
        uint32_t stored_sum;
        char dst_name[20];
        char dst_path[1200];

        if (state != 0x51u) {
            continue;
        }
        memcpy(name, frame + 10, 20);
        name[20] = '\0';
        if (strlen(name) != 13 || strncmp(name, "BASCUS-94182", 12) != 0) {
            continue;
        }
        letter = name[12];
        if (!((letter >= 'A' && letter <= 'O') || letter == 'Z')) {
            continue;
        }

        while (cur >= 1 && cur <= AC_MCD_MAX_BLOCKS) {
            const uint8_t *cframe = card + cur * 128;
            uint32_t cstate = rd_le32(cframe);
            uint16_t nxt = rd_le16(cframe + 8);

            if (visited & (uint16_t)(1u << cur)) {
                nblocks = 0;
                break;
            }
            if (cur == blk) {
                if (cstate != 0x51u) {
                    nblocks = 0;
                    break;
                }
            } else if (cstate != 0x52u && cstate != 0x53u) {
                nblocks = 0;
                break;
            }
            visited |= (uint16_t)(1u << cur);
            memcpy(chain_buf + nblocks * AC_MCD_BLOCK_SIZE,
                   card + cur * AC_MCD_BLOCK_SIZE, AC_MCD_BLOCK_SIZE);
            nblocks++;

            if (nxt == 0xFFFFu) {
                break;
            }
            cur = (int)nxt + 1;
            if (cur < 1 || cur > AC_MCD_MAX_BLOCKS) {
                nblocks = 0;
                break;
            }
        }

        if (nblocks == 0 || chain_buf[0] != 'S' || chain_buf[1] != 'C') {
            continue;
        }
        total_bytes = (size_t)nblocks * AC_MCD_BLOCK_SIZE;
        stored_sum = rd_le32(chain_buf + 0x200);

        if (letter == 'Z') {
            if (total_bytes < AC_EMBLEM_SIZE) {
                continue;
            }
            if (sum_bytes(chain_buf + 0x204, 0x38E2) != stored_sum) {
                continue;
            }
            snprintf(dst_path, sizeof(dst_path), "%s/BASCUS-94182Z", slot_dir);
            if (file_exists_regular(dst_path)) {
                continue;
            }
            if (write_exact_file(dst_path, chain_buf, AC_EMBLEM_SIZE)) {
                printf("[card] imported %s -> slot%d/BASCUS-94182Z (from %s)\n",
                       name, slot, rel_name);
                fflush(stdout);
                imported++;
            }
        } else {
            char ch;
            int dup = 0;
            int placed = 0;

            if (total_bytes < AC_SAVE_SIZE) {
                continue;
            }
            if (sum_bytes(chain_buf + 0x230, 0xBE4) != stored_sum) {
                continue;
            }
            for (ch = 'A'; ch <= 'O'; ch++) {
                snprintf(dst_path, sizeof(dst_path), "%s/BASCUS-94182%c", slot_dir, ch);
                if (file_matches_bytes(dst_path, chain_buf, AC_SAVE_SIZE)) {
                    dup = 1;
                    break;
                }
            }
            if (dup) {
                continue;
            }
            snprintf(dst_name, sizeof(dst_name), "BASCUS-94182%c", letter);
            snprintf(dst_path, sizeof(dst_path), "%s/%s", slot_dir, dst_name);
            if (!file_exists_regular(dst_path)) {
                placed = 1;
            } else {
                for (ch = 'A'; ch <= 'O'; ch++) {
                    snprintf(dst_name, sizeof(dst_name), "BASCUS-94182%c", ch);
                    snprintf(dst_path, sizeof(dst_path), "%s/%s", slot_dir, dst_name);
                    if (!file_exists_regular(dst_path)) {
                        placed = 1;
                        break;
                    }
                }
            }
            if (placed && write_exact_file(dst_path, chain_buf, AC_SAVE_SIZE)) {
                printf("[card] imported %s -> slot%d/%s (from %s)\n",
                       name, slot, dst_name, rel_name);
                fflush(stdout);
                imported++;
            }
        }
    }

    free(raw);
    return imported;
}

typedef struct {
    const char *dir;
    const char *rel_prefix;
    int slot;
    ImportedEntry *entries;
    int *entry_count;
    int *manifest_dirty;
    int total;
} ScanMcdCtx;

static SDL_EnumerationResult SDLCALL scan_mcd_cb(void *userdata, const char *dirname, const char *fname) {
    ScanMcdCtx *ctx = (ScanMcdCtx *)userdata;
    char full[1400];
    char rel[320];
    SDL_PathInfo info;
    long long mtime_sec;
    int idx;
    int n;

    (void)dirname;
    if (!fname || fname[0] == '.') {
        return SDL_ENUM_CONTINUE;
    }
    if (snprintf(full, sizeof(full), "%s/%s", ctx->dir, fname) >= (int)sizeof(full)) {
        return SDL_ENUM_CONTINUE;
    }
    if (!SDL_GetPathInfo(full, &info) || info.type != SDL_PATHTYPE_FILE) {
        return SDL_ENUM_CONTINUE;
    }
    if (snprintf(rel, sizeof(rel), "%s%s", ctx->rel_prefix, fname) >= (int)sizeof(rel)) {
        return SDL_ENUM_CONTINUE;
    }
    mtime_sec = (long long)(info.modify_time / 1000000000LL);
    idx = manifest_find(ctx->entries, *ctx->entry_count, rel);
    if (idx >= 0 &&
        ctx->entries[idx].size == (long long)info.size &&
        ctx->entries[idx].mtime == mtime_sec) {
        return SDL_ENUM_CONTINUE;
    }
    n = import_mcd_file(full, rel, ctx->slot);
    if (n >= 0) {
        ctx->total += n;
        manifest_upsert(ctx->entries, ctx->entry_count, AC_IMPORT_MAX,
                        rel, (long long)info.size, mtime_sec);
        *ctx->manifest_dirty = 1;
    }
    return SDL_ENUM_CONTINUE;
}

static int scan_mcd_dir(const char *dir, const char *rel_prefix, int slot,
                        ImportedEntry *entries, int *entry_count,
                        int *manifest_dirty) {
    ScanMcdCtx ctx;
    ctx.dir = dir;
    ctx.rel_prefix = rel_prefix;
    ctx.slot = slot;
    ctx.entries = entries;
    ctx.entry_count = entry_count;
    ctx.manifest_dirty = manifest_dirty;
    ctx.total = 0;
    (void)SDL_EnumerateDirectory(dir, scan_mcd_cb, &ctx);
    return ctx.total;
}

int Host_CardImportMcds(void) {
    char mcd_dir[1100];
    char sub_dir[1200];
    char manifest_path[1200];
    ImportedEntry entries[AC_IMPORT_MAX];
    int entry_count;
    int dirty = 0;
    int imported = 0;
    SDL_PathInfo info;

    snprintf(mcd_dir, sizeof(mcd_dir), "%smcd", card_base_dir());
    SDL_CreateDirectory(mcd_dir);

    snprintf(manifest_path, sizeof(manifest_path), "%s/.imported", mcd_dir);
    entry_count = load_manifest(manifest_path, entries, AC_IMPORT_MAX);

    imported += scan_mcd_dir(mcd_dir, "", 1, entries, &entry_count, &dirty);

    snprintf(sub_dir, sizeof(sub_dir), "%s/slot0", mcd_dir);
    if (SDL_GetPathInfo(sub_dir, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        imported += scan_mcd_dir(sub_dir, "slot0/", 0, entries, &entry_count, &dirty);
    }
    snprintf(sub_dir, sizeof(sub_dir), "%s/slot1", mcd_dir);
    if (SDL_GetPathInfo(sub_dir, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        imported += scan_mcd_dir(sub_dir, "slot1/", 1, entries, &entry_count, &dirty);
    }

    if (dirty) {
        save_manifest(manifest_path, entries, entry_count);
    }
    return imported;
}

static int parse_card_path(const char *path, int *slot_out, const char **name_out) {
    int slot;
    const char *name;
    if (!path) {
        return -1;
    }
    if (strncmp(path, "bu00:", 5) == 0) {
        slot = 0;
        name = path + 5;
    } else if (strncmp(path, "bu10:", 5) == 0) {
        slot = 1;
        name = path + 5;
    } else {
        return -1;
    }
    if (strstr(name, "..") != NULL || strchr(name, '/') != NULL || strchr(name, '\\') != NULL) {
        return -1;
    }
    *slot_out = slot;
    *name_out = name;
    return 0;
}

static int alloc_fd(FILE *fp) {
    int i;
    for (i = 0; i < AC_CARD_MAX_FDS; i++) {
        if (!g_fds[i]) {
            g_fds[i] = fp;
            return i + 1;
        }
    }
    return -1;
}

static FILE *get_fp(int fd) {
    if (fd < 1 || fd > AC_CARD_MAX_FDS) {
        return NULL;
    }
    return g_fds[fd - 1];
}

int Host_CardOpen(const char *path, int flags) {
    int slot = 0;
    const char *name = NULL;
    char slot_dir[1100];
    char full[1200];
    FILE *fp = NULL;
    int fd;

    if (parse_card_path(path, &slot, &name) != 0 || !name[0]) {
        return -1;
    }
    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));
    snprintf(full, sizeof(full), "%s/%s", slot_dir, name);

    if (flags & 0x200) {
        /* O_CREAT: create/truncate file */
        fp = fopen(full, "wb");
    } else if ((flags & 3) == 2) {
        /* O_WRONLY */
        fp = fopen(full, "r+b");
        if (!fp) {
            fp = fopen(full, "wb");
        }
    } else if ((flags & 3) == 1) {
        /* O_RDONLY */
        fp = fopen(full, "rb");
    } else {
        fp = fopen(full, "rb");
    }

    if (!fp) {
        return -1;
    }
    fd = alloc_fd(fp);
    if (fd < 0) {
        fclose(fp);
        return -1;
    }
    return fd;
}

int Host_CardRead(int fd, void *buf, int len) {
    FILE *fp = get_fp(fd);
    if (!fp || !buf || len < 0) {
        return -1;
    }
    return (int)fread(buf, 1, (size_t)len, fp);
}

int Host_CardWrite(int fd, const void *buf, int len) {
    FILE *fp = get_fp(fd);
    size_t wrote;
    if (!fp || !buf || len < 0) {
        return -1;
    }
    wrote = fwrite(buf, 1, (size_t)len, fp);
    fflush(fp);
    return (int)wrote;
}

int Host_CardWriteAtomic(int slot, const char *name, const void *buf, int len) {
    char slot_dir[1100];
    char tmp_path[1300];
    char dst_path[1300];
    FILE *fp;
    size_t wrote;

    if ((slot != 0 && slot != 1) || !name || !name[0] || !buf || len <= 0) {
        return 0;
    }
    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));
    snprintf(dst_path, sizeof(dst_path), "%s/%s", slot_dir, name);
    snprintf(tmp_path, sizeof(tmp_path), "%s/%s.tmp", slot_dir, name);
    fp = fopen(tmp_path, "wb");
    if (!fp) {
        return 0;
    }
    wrote = fwrite(buf, 1, (size_t)len, fp);
    if (fflush(fp) != 0 || fclose(fp) != 0 || wrote != (size_t)len) {
        remove(tmp_path);
        return 0;
    }
    if (!SDL_RenamePath(tmp_path, dst_path)) {
        remove(tmp_path);
        return 0;
    }
    return 1;
}

void Host_CardClose(int fd) {
    if (fd < 1 || fd > AC_CARD_MAX_FDS) {
        return;
    }
    if (g_fds[fd - 1]) {
        fclose(g_fds[fd - 1]);
        g_fds[fd - 1] = NULL;
    }
}

int Host_CardFormat(const char *dev) {
    int slot = 0;
    const char *name = NULL;
    char slot_dir[1100];
    if (parse_card_path(dev, &slot, &name) != 0) {
        return 0;
    }
    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));
    return 1;
}

static int glob_match(const char *pat, const char *str) {
    while (*pat && *str) {
        if (*pat == '*') {
            pat++;
            if (!*pat) {
                return 1;
            }
            while (*str) {
                if (glob_match(pat, str)) {
                    return 1;
                }
                str++;
            }
            return 0;
        }
        if (*pat != '?' && *pat != *str) {
            return 0;
        }
        pat++;
        str++;
    }
    while (*pat == '*') {
        pat++;
    }
    return (*pat == '\0' && *str == '\0');
}

static int cmp_entry_idx(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return strcmp(g_list_names[ia], g_list_names[ib]);
}

typedef struct {
    const char *slot_dir;
    const char *pat;
    int order[AC_CARD_MAX_FILES];
} ListCardCtx;

static SDL_EnumerationResult SDLCALL list_card_cb(void *userdata, const char *dirname, const char *fname) {
    ListCardCtx *ctx = (ListCardCtx *)userdata;
    char full[1300];
    SDL_PathInfo info;

    (void)dirname;
    if (g_list_count >= AC_CARD_MAX_FILES) {
        return SDL_ENUM_SUCCESS;
    }
    if (!fname || fname[0] == '.' || strlen(fname) >= 20) {
        return SDL_ENUM_CONTINUE;
    }
    if (!glob_match(ctx->pat, fname)) {
        return SDL_ENUM_CONTINUE;
    }
    snprintf(full, sizeof(full), "%s/%s", ctx->slot_dir, fname);
    if (!SDL_GetPathInfo(full, &info) || info.type != SDL_PATHTYPE_FILE) {
        return SDL_ENUM_CONTINUE;
    }
    strncpy(g_list_names[g_list_count], fname, 19);
    g_list_names[g_list_count][19] = '\0';
    g_list_sizes[g_list_count] = (info.size == 0)
        ? 8192
        : (int32_t)(((info.size + 8191) / 8192) * 8192);
    ctx->order[g_list_count] = g_list_count;
    g_list_count++;
    return SDL_ENUM_CONTINUE;
}

void *Host_CardFirstFile(const char *pattern, void *dir_out) {
    int slot = 0;
    const char *pat = NULL;
    char slot_dir[1100];
    ListCardCtx ctx;
    char sorted_names[AC_CARD_MAX_FILES][20];
    int32_t sorted_sizes[AC_CARD_MAX_FILES];
    int i;

    g_list_count = 0;
    g_list_pos = 0;
    if (!dir_out || parse_card_path(pattern, &slot, &pat) != 0) {
        return NULL;
    }
    Host_CardImportMcds();
    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));
    ctx.slot_dir = slot_dir;
    ctx.pat = pat;
    if (!SDL_EnumerateDirectory(slot_dir, list_card_cb, &ctx)) {
        return NULL;
    }

    if (g_list_count == 0) {
        return NULL;
    }
    qsort(ctx.order, (size_t)g_list_count, sizeof(ctx.order[0]), cmp_entry_idx);
    for (i = 0; i < g_list_count; i++) {
        memcpy(sorted_names[i], g_list_names[ctx.order[i]], 20);
        sorted_sizes[i] = g_list_sizes[ctx.order[i]];
    }
    memcpy(g_list_names, sorted_names, sizeof(g_list_names[0]) * (size_t)g_list_count);
    memcpy(g_list_sizes, sorted_sizes, sizeof(g_list_sizes[0]) * (size_t)g_list_count);

    return Host_CardNextFile(dir_out);
}

void *Host_CardNextFile(void *dir_out) {
    Ps1DirEntry *out = (Ps1DirEntry *)dir_out;
    if (!out || g_list_pos >= g_list_count) {
        return NULL;
    }
    memset(out, 0, sizeof(*out));
    strncpy(out->name, g_list_names[g_list_pos], 19);
    out->attr = 0x51;
    out->size = g_list_sizes[g_list_pos];
    out->next = 0;
    out->head = g_list_pos;
    g_list_pos++;
    return dir_out;
}
