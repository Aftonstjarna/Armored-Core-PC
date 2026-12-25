#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/disc_fs.h"

#define DISC_SECTOR_F1 2048
#define DISC_SECTOR_XA 2336
#define DISC_CACHE_SIZE 8

typedef struct {
    int lba;
    int sectors;
    int size;
    int is_xa;
    char *rel_path; /* relative to <assets_dir>/disc/ */
} DiscEntry;

typedef struct {
    int file_id;
    unsigned int last_use;
    FILE *fp;
} CacheSlot;

static char g_disc_root[1024];
static DiscEntry *g_entries;
static int g_count;
static int g_cap;
static CacheSlot g_cache[DISC_CACHE_SIZE];
static unsigned int g_tick;
static HostPakImageOps g_image_ops;
static void *g_image_handle;

void Host_PakRegisterImageOps(const HostPakImageOps *ops) {
    if (ops) {
        g_image_ops = *ops;
    } else {
        memset(&g_image_ops, 0, sizeof(g_image_ops));
    }
}

static void cache_close_all(void) {
    int i;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].fp != NULL) {
            fclose(g_cache[i].fp);
            g_cache[i].fp = NULL;
        }
        g_cache[i].file_id = -1;
        g_cache[i].last_use = 0;
    }
}

void Host_PakClose(void) {
    int i;
    cache_close_all();
    if (g_image_handle != NULL) {
        if (g_image_ops.close) {
            g_image_ops.close(g_image_handle);
        }
        g_image_handle = NULL;
    }
    for (i = 0; i < g_count; i++) {
        free(g_entries[i].rel_path);
    }
    free(g_entries);
    g_entries = NULL;
    g_count = 0;
    g_cap = 0;
    g_disc_root[0] = '\0';
}

static int cmp_entry_lba(const void *a, const void *b) {
    const DiscEntry *ea = (const DiscEntry *)a;
    const DiscEntry *eb = (const DiscEntry *)b;
    return (ea->lba > eb->lba) - (ea->lba < eb->lba);
}

static int push_entry(int lba, int sectors, int size, int is_xa, const char *rel_path) {
    DiscEntry *next;
    if (g_count == g_cap) {
        int new_cap = g_cap == 0 ? 64 : g_cap * 2;
        next = (DiscEntry *)realloc(g_entries, (size_t)new_cap * sizeof(DiscEntry));
        if (!next) {
            return -1;
        }
        g_entries = next;
        g_cap = new_cap;
    }
    g_entries[g_count].lba = lba;
    g_entries[g_count].sectors = sectors;
    g_entries[g_count].size = size;
    g_entries[g_count].is_xa = is_xa;
    g_entries[g_count].rel_path = (char *)malloc(strlen(rel_path) + 1);
    if (!g_entries[g_count].rel_path) {
        return -1;
    }
    strcpy(g_entries[g_count].rel_path, rel_path);
    g_count++;
    return 0;
}

int Host_PakOpenDir(const char *assets_dir) {
    char idx_path[1152];
    char line[1024];
    FILE *fp;
    int i;

    Host_PakClose();
    if (!assets_dir || !assets_dir[0]) {
        return -1;
    }
    if (snprintf(g_disc_root, sizeof(g_disc_root), "%s/disc", assets_dir) >= (int)sizeof(g_disc_root)) {
        return -1;
    }
    if (snprintf(idx_path, sizeof(idx_path), "%s/disc_index.txt", assets_dir) >= (int)sizeof(idx_path)) {
        return -1;
    }
    fp = fopen(idx_path, "r");
    if (!fp) {
        g_disc_root[0] = '\0';
        return -1;
    }
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        g_cache[i].file_id = -1;
        g_cache[i].last_use = 0;
        g_cache[i].fp = NULL;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *p = line;
        char mode[8];
        char sha1[64];
        char rel[512];
        int lba = 0, sectors = 0, size = 0;
        size_t len;

        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0' || *p == '\n' || *p == '\r' || *p == '#') {
            continue;
        }
        len = strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r')) {
            p[--len] = '\0';
        }
        if (sscanf(p, "%d %d %d %7s %63s %511[^\n]", &lba, &sectors, &size, mode, sha1, rel) != 6) {
            fclose(fp);
            Host_PakClose();
            return -1;
        }
        if (push_entry(lba, sectors, size, strcmp(mode, "xa") == 0, rel) != 0) {
            fclose(fp);
            Host_PakClose();
            return -1;
        }
    }
    fclose(fp);
    if (g_count > 1) {
        qsort(g_entries, (size_t)g_count, sizeof(DiscEntry), cmp_entry_lba);
    }
    return g_count;
}

int Host_PakOpenImage(const char *image_path) {
    char err[512];
    char rel[512];
    int n, i;

    Host_PakClose();
    if (!image_path || !image_path[0]) {
        return -1;
    }
    if (!g_image_ops.open || !g_image_ops.close || !g_image_ops.file_count ||
        !g_image_ops.get_file || !g_image_ops.read_sector) {
        fprintf(stderr, "[disc_fs] direct disc image backend is not registered\n");
        return -1;
    }
    err[0] = '\0';
    g_image_handle = g_image_ops.open(image_path, err, sizeof(err));
    if (!g_image_handle) {
        fprintf(stderr, "[disc_fs] failed to open disc image %s: %s\n",
                image_path, err[0] ? err : "unknown error");
        return -1;
    }
    n = g_image_ops.file_count(g_image_handle);
    if (n <= 0) {
        Host_PakClose();
        return -1;
    }
    for (i = 0; i < n; i++) {
        int lba = 0, sectors = 0, size = 0, is_xa = 0;
        rel[0] = '\0';
        if (g_image_ops.get_file(g_image_handle, i, &lba, &sectors, &size, &is_xa, rel, sizeof(rel)) != 0 ||
            push_entry(lba, sectors, size, is_xa != 0, rel) != 0) {
            Host_PakClose();
            return -1;
        }
    }
    if (g_count > 1) {
        qsort(g_entries, (size_t)g_count, sizeof(DiscEntry), cmp_entry_lba);
    }
    return g_count;
}

static void normalize_ps1_path(const char *in, char *out, size_t out_size) {
    size_t j = 0;
    const char *p = in;

    if (!in || out_size == 0) {
        if (out_size > 0) {
            out[0] = '\0';
        }
        return;
    }
    while (*p == '\\' || *p == '/') {
        p++;
    }
    while (*p != '\0' && *p != ';' && j + 1 < out_size) {
        unsigned char ch = (unsigned char)*p++;
        out[j++] = (ch == '\\') ? '/' : (char)toupper(ch);
    }
    out[j] = '\0';
}

static int eq_normalized_rel(const char *rel, const char *norm_target) {
    size_t i = 0;
    while (rel[i] != '\0' && norm_target[i] != '\0') {
        unsigned char a = (unsigned char)rel[i];
        unsigned char b = (unsigned char)norm_target[i];
        if (a == '\\') {
            a = '/';
        }
        if ((char)toupper(a) != (char)b) {
            return 0;
        }
        i++;
    }
    return rel[i] == '\0' && norm_target[i] == '\0';
}

int Host_PakFind(const char *ps1_path, int *lba_out, int *size_out) {
    char norm[512];
    int i;

    if (!ps1_path || g_count == 0) {
        return -1;
    }
    normalize_ps1_path(ps1_path, norm, sizeof(norm));
    for (i = 0; i < g_count; i++) {
        if (eq_normalized_rel(g_entries[i].rel_path, norm)) {
            if (lba_out) {
                *lba_out = g_entries[i].lba;
            }
            if (size_out) {
                *size_out = g_entries[i].size;
            }
            return i;
        }
    }
    return -1;
}

int Host_PakFileAt(int lba, int *sectors_out) {
    int lo = 0;
    int hi = g_count - 1;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        const DiscEntry *e = &g_entries[mid];
        if (lba < e->lba) {
            hi = mid - 1;
        } else if (lba >= e->lba + e->sectors) {
            lo = mid + 1;
        } else {
            if (sectors_out) {
                *sectors_out = e->sectors;
            }
            return mid;
        }
    }
    return -1;
}

const char *Host_PakFilePath(int file_id) {
    if (file_id < 0 || file_id >= g_count) {
        return NULL;
    }
    return g_entries[file_id].rel_path;
}

int Host_PakEntryCount(void) {
    return g_count;
}

int Host_PakGetEntry(int index, int *lba_out, int *sectors_out, int *is_xa_out, char *path_out, size_t path_out_sz) {
    const DiscEntry *e;
    if (index < 0 || index >= g_count) {
        return -1;
    }
    e = &g_entries[index];
    if (lba_out) *lba_out = e->lba;
    if (sectors_out) *sectors_out = e->sectors;
    if (is_xa_out) *is_xa_out = e->is_xa;
    if (path_out && path_out_sz > 0) {
        snprintf(path_out, path_out_sz, "%s", e->rel_path ? e->rel_path : "");
    }
    return 0;
}

static FILE *open_cached(int file_id) {
    int i;
    int lru = 0;
    char full[1600];
    FILE *fp;

    g_tick++;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].file_id == file_id && g_cache[i].fp != NULL) {
            g_cache[i].last_use = g_tick;
            return g_cache[i].fp;
        }
        if (g_cache[i].fp == NULL) {
            lru = i;
            break;
        }
        if (g_cache[i].last_use < g_cache[lru].last_use) {
            lru = i;
        }
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_disc_root, g_entries[file_id].rel_path) >= (int)sizeof(full)) {
        return NULL;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return NULL;
    }
    if (g_cache[lru].fp != NULL) {
        fclose(g_cache[lru].fp);
    }
    g_cache[lru].file_id = file_id;
    g_cache[lru].last_use = g_tick;
    g_cache[lru].fp = fp;
    return fp;
}

int Host_PakSector(int lba, unsigned char *body) {
    int id;
    const DiscEntry *e;
    FILE *fp;
    long off;
    size_t got;

    if (!body) {
        return -1;
    }
    memset(body, 0, DISC_SECTOR_XA);
    id = Host_PakFileAt(lba, NULL);
    if (id < 0) {
        return -1;
    }
    e = &g_entries[id];
    if (g_image_handle != NULL) {
        if (g_image_ops.read_sector(g_image_handle, lba, e->is_xa, body) != 0) {
            return -1;
        }
        return id;
    }
    fp = open_cached(id);
    if (!fp) {
        return -1;
    }
    if (e->is_xa) {
        off = (long)(lba - e->lba) * DISC_SECTOR_XA;
        if (fseek(fp, off, SEEK_SET) != 0) {
            return -1;
        }
        got = fread(body, 1, DISC_SECTOR_XA, fp);
        (void)got;
    } else {
        off = (long)(lba - e->lba) * DISC_SECTOR_F1;
        if (fseek(fp, off, SEEK_SET) != 0) {
            return -1;
        }
        got = fread(body + 8, 1, DISC_SECTOR_F1, fp);
        (void)got;
    }
    return id;
}
