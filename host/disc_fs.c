#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/disc_fs.h"

#define DISC_SECTOR_F1 2048
#define DISC_SECTOR_XA 2336
#define DISC_CACHE_SIZE 8
#define DISC_OVERLAY_FDAT_LBA 260000 /* valid BCD MSF 57:48:50, strictly above retail USA disc */

typedef struct {
    int lba;
    int sectors;
    int size;
    int is_xa;
    int overlay_sectors;
    int jp_dur_scanned;
    unsigned short jp_dur[16];
    char *rel_path; /* relative to <assets_dir>/disc/ */
} DiscEntry;

typedef struct {
    int file_id;
    int is_overlay;
    unsigned int last_use;
    FILE *fp;
} CacheSlot;

static char g_disc_root[1024];
static char g_overlay_root[1024];
static int g_voice_lang;
static int g_has_voice_pack;
static int g_has_jp_sub_pack;
static unsigned short (*g_xa_table)[18];
static unsigned short g_xa_orig[18][16];
static int g_xa_orig_valid;
static int g_fdat_file_id = -1;
static unsigned char *g_fdat_loc4;
static int *g_fdat_size_ptr;
static unsigned short *g_fdat_tbl;
static int g_fdat_entry_count;
static unsigned char g_fdat_orig_loc[4];
static int g_fdat_orig_size;
static unsigned short g_fdat_orig_tbl[512];
static int g_fdat_orig_valid;
static unsigned short g_fdat_jp_tbl[512];
static int g_fdat_jp_count;
static int g_fdat_jp_scanned;
static DiscEntry *g_entries;
static int g_count;
static int g_cap;
static CacheSlot g_cache[DISC_CACHE_SIZE];
static unsigned int g_tick;
static HostPakImageOps g_image_ops;
static void *g_image_handle;

static const char *const k_voice_xa_paths[18] = {
    "GG/BGM/TALK00.XA", "GG/BGM/TALK01.XA", "GG/BGM/TALK02.XA",
    "GG/BGM/TALK03.XA", "GG/BGM/TALK04.XA", "GG/BGM/TALK05.XA",
    "GG/BGM/CPU00.XA",  "GG/BGM/CPU01.XA",  "GG/BGM/CPU02.XA",  "GG/BGM/CPU03.XA",
    "GG/BGM/CPU10.XA",  "GG/BGM/CPU11.XA",  "GG/BGM/CPU12.XA",  "GG/BGM/CPU13.XA",
    "GG/BGM/CPU20.XA",  "GG/BGM/CPU21.XA",  "GG/BGM/CPU22.XA",  "GG/BGM/CPU23.XA",
};

static const char *const k_ending_str_paths[5] = {
    "GG/STR/ACED1.STR", "GG/STR/ACED2.STR", "GG/STR/ACED3.STR",
    "GG/STR/ACED4.STR", "GG/STR/ACED5.STR",
};

static const char k_voice_fdat_path[] = "GG/COM/FDAT.T";
static const char k_jp_sub_fdat_path[] = "GG/COM/FDAT_200_JP_SUB.BIN";
static const char k_jp_sub_font_path[] = "GG/COM/RTIM_100_JP_FONT.TIM";

static int eq_normalized_rel(const char *rel, const char *norm_target);

static unsigned char bcd_byte(int v) {
    return (unsigned char)(((v / 10) << 4) | (v % 10));
}

static void lba_to_bcd_msf(int lba, unsigned char out4[4]) {
    int i = lba + 150;
    out4[0] = bcd_byte(i / (60 * 75));
    out4[1] = bcd_byte((i / 75) % 60);
    out4[2] = bcd_byte(i % 75);
    out4[3] = 0;
}

static int is_voice_overlay_path(const char *rel) {
    int i;
    if (!rel) {
        return 0;
    }
    for (i = 0; i < 18; i++) {
        if (eq_normalized_rel(rel, k_voice_xa_paths[i])) {
            return 1;
        }
    }
    for (i = 0; i < 5; i++) {
        if (eq_normalized_rel(rel, k_ending_str_paths[i])) {
            return 1;
        }
    }
    if (eq_normalized_rel(rel, k_voice_fdat_path)) {
        return 1;
    }
    return 0;
}

static void scan_overlay_entries(void) {
    int i;
    int xa_found = 0;
    char full[1600];

    g_has_voice_pack = 0;
    g_has_jp_sub_pack = 0;
    g_fdat_file_id = -1;
    g_fdat_jp_scanned = 0;
    g_fdat_jp_count = 0;
    for (i = 0; i < g_count; i++) {
        g_entries[i].overlay_sectors = 0;
        g_entries[i].jp_dur_scanned = 0;
        memset(g_entries[i].jp_dur, 0, sizeof(g_entries[i].jp_dur));
    }
    if (!g_overlay_root[0]) {
        return;
    }
    for (i = 0; i < g_count; i++) {
        FILE *fp;
        long bytes;
        int sec_sz;
        if (!is_voice_overlay_path(g_entries[i].rel_path)) {
            continue;
        }
        if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, g_entries[i].rel_path) >= (int)sizeof(full)) {
            continue;
        }
        fp = fopen(full, "rb");
        if (!fp) {
            continue;
        }
        sec_sz = g_entries[i].is_xa ? DISC_SECTOR_XA : DISC_SECTOR_F1;
        if (fseek(fp, 0, SEEK_END) == 0) {
            bytes = ftell(fp);
            if (bytes >= sec_sz) {
                g_entries[i].overlay_sectors = (int)(bytes / sec_sz);
                if (eq_normalized_rel(g_entries[i].rel_path, k_voice_fdat_path)) {
                    g_fdat_file_id = i;
                } else if (g_entries[i].is_xa) {
                    int k;
                    for (k = 0; k < 18; k++) {
                        if (eq_normalized_rel(g_entries[i].rel_path, k_voice_xa_paths[k])) {
                            xa_found++;
                            break;
                        }
                    }
                }
            }
        }
        fclose(fp);
    }
    g_has_voice_pack = (xa_found > 0 || g_fdat_file_id >= 0) ? 1 : 0;
    {
        FILE *fs_sub = NULL;
        FILE *fs_fnt = NULL;
        long sub_sz = 0, fnt_sz = 0;
        if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, k_jp_sub_fdat_path) < (int)sizeof(full)) {
            fs_sub = fopen(full, "rb");
            if (fs_sub) {
                if (fseek(fs_sub, 0, SEEK_END) == 0) sub_sz = ftell(fs_sub);
                fclose(fs_sub);
            }
        }
        if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, k_jp_sub_font_path) < (int)sizeof(full)) {
            fs_fnt = fopen(full, "rb");
            if (fs_fnt) {
                if (fseek(fs_fnt, 0, SEEK_END) == 0) fnt_sz = ftell(fs_fnt);
                fclose(fs_fnt);
            }
        }
        g_has_jp_sub_pack = (sub_sz > 12 && fnt_sz > 20) ? 1 : 0;
    }
}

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
        g_cache[i].is_overlay = 0;
        g_cache[i].last_use = 0;
    }
}

static void cache_close_overlays(void) {
    int i;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].fp != NULL && g_cache[i].is_overlay) {
            fclose(g_cache[i].fp);
            g_cache[i].fp = NULL;
            g_cache[i].file_id = -1;
            g_cache[i].is_overlay = 0;
            g_cache[i].last_use = 0;
        }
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
    g_has_voice_pack = 0;
    g_xa_table = NULL;
    g_xa_orig_valid = 0;
    g_fdat_file_id = -1;
    g_fdat_loc4 = NULL;
    g_fdat_size_ptr = NULL;
    g_fdat_tbl = NULL;
    g_fdat_entry_count = 0;
    g_fdat_orig_size = 0;
    g_fdat_orig_valid = 0;
    g_fdat_jp_count = 0;
    g_fdat_jp_scanned = 0;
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
    g_entries[g_count].overlay_sectors = 0;
    g_entries[g_count].jp_dur_scanned = 0;
    memset(g_entries[g_count].jp_dur, 0, sizeof(g_entries[g_count].jp_dur));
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
        g_cache[i].is_overlay = 0;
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
    if (g_overlay_root[0]) {
        scan_overlay_entries();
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
    if (g_overlay_root[0]) {
        scan_overlay_entries();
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

int Host_PakFileSectors(int file_id) {
    const DiscEntry *e;
    if (file_id < 0 || file_id >= g_count) {
        return 0;
    }
    e = &g_entries[file_id];
    return (g_voice_lang == 1 && e->overlay_sectors > 0) ? e->overlay_sectors : e->sectors;
}

int Host_PakFileBaseLba(int file_id) {
    if (file_id < 0 || file_id >= g_count) {
        return -1;
    }
    return g_entries[file_id].lba;
}

int Host_PakFileAt(int lba, int *sectors_out) {
    int lo = 0;
    int hi = g_count - 1;

    if (g_voice_lang == 1 && g_fdat_file_id >= 0 && g_fdat_file_id < g_count) {
        int ov_secs = g_entries[g_fdat_file_id].overlay_sectors;
        if (ov_secs > 0 && lba >= DISC_OVERLAY_FDAT_LBA && lba < DISC_OVERLAY_FDAT_LBA + ov_secs) {
            if (sectors_out) {
                *sectors_out = ov_secs;
            }
            return g_fdat_file_id;
        }
    }

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        const DiscEntry *e = &g_entries[mid];
        if (lba < e->lba) {
            hi = mid - 1;
        } else if (lba >= e->lba + e->sectors) {
            lo = mid + 1;
        } else {
            if (sectors_out) {
                *sectors_out = Host_PakFileSectors(mid);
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

static FILE *open_cached(int file_id, int is_overlay) {
    int i;
    int lru = 0;
    char full[1600];
    const char *root = is_overlay ? g_overlay_root : g_disc_root;
    FILE *fp;

    g_tick++;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].file_id == file_id && g_cache[i].is_overlay == is_overlay && g_cache[i].fp != NULL) {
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
    if (!root[0]) {
        return NULL;
    }
    if (snprintf(full, sizeof(full), "%s/%s", root, g_entries[file_id].rel_path) >= (int)sizeof(full)) {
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
    g_cache[lru].is_overlay = is_overlay;
    g_cache[lru].last_use = g_tick;
    g_cache[lru].fp = fp;
    return fp;
}

int Host_PakFileSector(int file_id, int rel_sector, unsigned char *body) {
    const DiscEntry *e;
    FILE *fp;
    long off;
    size_t got;
    int use_overlay;
    int max_sectors;

    if (!body) {
        return -1;
    }
    memset(body, 0, DISC_SECTOR_XA);
    if (file_id < 0 || file_id >= g_count || rel_sector < 0) {
        return -1;
    }
    e = &g_entries[file_id];
    use_overlay = (g_voice_lang == 1 && e->overlay_sectors > 0);
    max_sectors = use_overlay ? e->overlay_sectors : e->sectors;
    if (rel_sector >= max_sectors) {
        return -1;
    }
    if (use_overlay) {
        fp = open_cached(file_id, 1);
        if (!fp) {
            return -1;
        }
        if (e->is_xa) {
            off = (long)rel_sector * DISC_SECTOR_XA;
            if (fseek(fp, off, SEEK_SET) != 0) {
                return -1;
            }
            got = fread(body, 1, DISC_SECTOR_XA, fp);
            return (got == DISC_SECTOR_XA) ? file_id : -1;
        } else {
            off = (long)rel_sector * DISC_SECTOR_F1;
            if (fseek(fp, off, SEEK_SET) != 0) {
                return -1;
            }
            got = fread(body + 8, 1, DISC_SECTOR_F1, fp);
            return (got > 0) ? file_id : -1;
        }
    }
    if (g_image_handle != NULL) {
        if (g_image_ops.read_sector(g_image_handle, e->lba + rel_sector, e->is_xa, body) != 0) {
            return -1;
        }
        return file_id;
    }
    fp = open_cached(file_id, 0);
    if (!fp) {
        return -1;
    }
    if (e->is_xa) {
        off = (long)rel_sector * DISC_SECTOR_XA;
        if (fseek(fp, off, SEEK_SET) != 0) {
            return -1;
        }
        got = fread(body, 1, DISC_SECTOR_XA, fp);
        (void)got;
    } else {
        off = (long)rel_sector * DISC_SECTOR_F1;
        if (fseek(fp, off, SEEK_SET) != 0) {
            return -1;
        }
        got = fread(body + 8, 1, DISC_SECTOR_F1, fp);
        (void)got;
    }
    return file_id;
}

int Host_PakSector(int lba, unsigned char *body) {
    int id;

    if (!body) {
        return -1;
    }
    if (g_voice_lang == 1 && g_fdat_file_id >= 0 && g_fdat_file_id < g_count) {
        int ov_secs = g_entries[g_fdat_file_id].overlay_sectors;
        if (ov_secs > 0 && lba >= DISC_OVERLAY_FDAT_LBA && lba < DISC_OVERLAY_FDAT_LBA + ov_secs) {
            return Host_PakFileSector(g_fdat_file_id, lba - DISC_OVERLAY_FDAT_LBA, body);
        }
    }
    id = Host_PakFileAt(lba, NULL);
    if (id < 0) {
        memset(body, 0, DISC_SECTOR_XA);
        return -1;
    }
    return Host_PakFileSector(id, lba - g_entries[id].lba, body);
}

static void scan_overlay_xa_durations(DiscEntry *e) {
    char full[1600];
    FILE *fp;
    unsigned char sec[DISC_SECTOR_XA];
    int last_audio[16];
    int eof_sec[16];
    int s, ch;

    if (!e || e->jp_dur_scanned || e->overlay_sectors <= 0) {
        return;
    }
    e->jp_dur_scanned = 1;
    memset(e->jp_dur, 0, sizeof(e->jp_dur));
    for (ch = 0; ch < 16; ch++) {
        last_audio[ch] = -1;
        eof_sec[ch] = -1;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, e->rel_path) >= (int)sizeof(full)) {
        return;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return;
    }
    for (s = 0; s < e->overlay_sectors; s++) {
        if (fread(sec, 1, DISC_SECTOR_XA, fp) != DISC_SECTOR_XA) {
            break;
        }
        if ((sec[2] & 0x04) && sec[1] < 16) {
            ch = (int)sec[1];
            last_audio[ch] = s;
            if (sec[2] & 0x80) {
                eof_sec[ch] = s;
            }
        }
    }
    fclose(fp);
    for (ch = 0; ch < 16; ch++) {
        int end_sec = (eof_sec[ch] >= 0) ? eof_sec[ch] : last_audio[ch];
        if (end_sec >= 0) {
            int units = (end_sec + 14) / 15 + 3;
            if (units < 1) units = 1;
            if (units > 0x0FFF) units = 0x0FFF;
            e->jp_dur[ch] = (unsigned short)units;
        }
    }
}

void Host_PakSyncXaDurations(void) {
    int k, ch, updated = 0, extended = 0;

    if (!g_xa_table || !g_xa_orig_valid) {
        return;
    }
    if (g_voice_lang != 1 || !g_has_voice_pack) {
        for (k = 0; k < 18; k++) {
            for (ch = 0; ch < 16; ch++) {
                g_xa_table[3 + k][ch] = g_xa_orig[k][ch];
            }
        }
        return;
    }
    for (k = 0; k < 18; k++) {
        int id = Host_PakFind(k_voice_xa_paths[k], NULL, NULL);
        if (id < 0 || g_entries[id].overlay_sectors <= 0) {
            for (ch = 0; ch < 16; ch++) {
                g_xa_table[3 + k][ch] = g_xa_orig[k][ch];
            }
            continue;
        }
        scan_overlay_xa_durations(&g_entries[id]);
        for (ch = 0; ch < 16; ch++) {
            unsigned short orig = g_xa_orig[k][ch];
            unsigned short jp_u = g_entries[id].jp_dur[ch];
            if (orig == 0 || jp_u == 0) {
                g_xa_table[3 + k][ch] = orig;
            } else {
                unsigned short orig_u = (unsigned short)(orig & 0x0FFFu);
                g_xa_table[3 + k][ch] = (unsigned short)((orig & 0xF000u) | jp_u);
                updated++;
                if (jp_u > orig_u) {
                    extended++;
                }
            }
        }
    }
    printf("[disc_fs] voice overlay XA durations synced: %d clips updated (%d extended vs USA)\n",
           updated, extended);
}

static void sync_fdat_mount(void) {
    if (!g_fdat_orig_valid || !g_fdat_loc4 || !g_fdat_size_ptr || !g_fdat_tbl) {
        return;
    }
    if (g_voice_lang == 1 && g_fdat_file_id >= 0 && g_fdat_file_id < g_count &&
        g_entries[g_fdat_file_id].overlay_sectors > 0) {
        if (!g_fdat_jp_scanned) {
            char full[1600];
            FILE *fp;
            unsigned char sec[DISC_SECTOR_F1];
            g_fdat_jp_scanned = 1;
            g_fdat_jp_count = 0;
            if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, g_entries[g_fdat_file_id].rel_path) < (int)sizeof(full)) {
                fp = fopen(full, "rb");
                if (fp) {
                    if (fread(sec, 1, DISC_SECTOR_F1, fp) == DISC_SECTOR_F1) {
                        int count = (int)(sec[0] | (sec[1] << 8));
                        if (count > 0 && count <= 511 && (count + 1) * 2 + 2 <= DISC_SECTOR_F1) {
                            int i;
                            for (i = 0; i <= count; i++) {
                                int off = 2 + i * 2;
                                g_fdat_jp_tbl[i] = (unsigned short)(sec[off] | (sec[off + 1] << 8));
                            }
                            g_fdat_jp_count = count;
                        }
                    }
                    fclose(fp);
                }
            }
        }
        if (g_fdat_jp_count > 0 && g_fdat_jp_count <= g_fdat_entry_count) {
            lba_to_bcd_msf(DISC_OVERLAY_FDAT_LBA, g_fdat_loc4);
            *g_fdat_size_ptr = g_entries[g_fdat_file_id].overlay_sectors * DISC_SECTOR_F1;
            memcpy(g_fdat_tbl, g_fdat_jp_tbl, (size_t)(g_fdat_jp_count + 1) * sizeof(unsigned short));
            printf("[disc_fs] voice overlay FDAT.T active (%d entries, %d sectors at virtual LBA %d)\n",
                   g_fdat_jp_count, g_entries[g_fdat_file_id].overlay_sectors, DISC_OVERLAY_FDAT_LBA);
            return;
        }
    }
    memcpy(g_fdat_loc4, g_fdat_orig_loc, 4);
    *g_fdat_size_ptr = g_fdat_orig_size;
    memcpy(g_fdat_tbl, g_fdat_orig_tbl, (size_t)(g_fdat_entry_count + 1) * sizeof(unsigned short));
}

void Host_PakBindFdatMount(unsigned char *loc4, int *size_out, unsigned short *tbl, int entry_count) {
    if (!loc4 || !size_out || !tbl || entry_count <= 0 || entry_count > 511) {
        return;
    }
    g_fdat_loc4 = loc4;
    g_fdat_size_ptr = size_out;
    g_fdat_tbl = tbl;
    g_fdat_entry_count = entry_count;
    if (!g_fdat_orig_valid) {
        memcpy(g_fdat_orig_loc, loc4, 4);
        g_fdat_orig_size = *size_out;
        memcpy(g_fdat_orig_tbl, tbl, (size_t)(entry_count + 1) * sizeof(unsigned short));
        g_fdat_orig_valid = 1;
    }
    sync_fdat_mount();
}

void Host_PakSetOverlayDir(const char *dir) {
    cache_close_overlays();
    if (!dir || !dir[0]) {
        g_overlay_root[0] = '\0';
    } else if (snprintf(g_overlay_root, sizeof(g_overlay_root), "%s", dir) >= (int)sizeof(g_overlay_root)) {
        g_overlay_root[0] = '\0';
    }
    scan_overlay_entries();
    Host_PakSyncXaDurations();
    sync_fdat_mount();
}

void Host_PakSetVoiceLang(int lang) {
    int next = (lang != 0) ? 1 : 0;
    if (next == g_voice_lang) {
        return;
    }
    g_voice_lang = next;
    cache_close_overlays();
    Host_PakSyncXaDurations();
    sync_fdat_mount();
}

int Host_PakHasVoicePack(void) {
    return g_has_voice_pack;
}

int Host_PakHasJpSubPack(void) {
    return g_has_jp_sub_pack;
}

int Host_PakLoadJpSubFont(void *dst, int max_bytes) {
    char full[1600];
    FILE *fp;
    long sz;
    size_t nread;
    unsigned char *out = (unsigned char *)dst;

    if (!g_overlay_root[0] || !dst || max_bytes < 20) {
        return 0;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, k_jp_sub_font_path) >= (int)sizeof(full)) {
        return 0;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    sz = ftell(fp);
    if (sz < 20 || sz > max_bytes || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    nread = fread(out, 1, (size_t)sz, fp);
    fclose(fp);
    if (nread != (size_t)sz) {
        return 0;
    }
    /* Validate PS1 TIM magic (little-endian 0x00000010). */
    if (out[0] != 0x10 || out[1] != 0x00 || out[2] != 0x00 || out[3] != 0x00) {
        return 0;
    }
    return (int)sz;
}

int Host_PakLoadJpSubTable(int diff_idx, void *dst, int max_bytes) {
    char full[1600];
    FILE *fp;
    int i;
    unsigned char hdr[4];

    if (diff_idx < 0 || diff_idx > 2 || !g_overlay_root[0] || !dst || max_bytes <= 0) {
        return 0;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_overlay_root, k_jp_sub_fdat_path) >= (int)sizeof(full)) {
        return 0;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return 0;
    }
    for (i = 0; i <= diff_idx; i++) {
        unsigned int len;
        if (fread(hdr, 1, 4, fp) != 4) {
            fclose(fp);
            return 0;
        }
        len = (unsigned int)hdr[0]
            | ((unsigned int)hdr[1] << 8)
            | ((unsigned int)hdr[2] << 16)
            | ((unsigned int)hdr[3] << 24);
        if (len == 0) {
            fclose(fp);
            return 0;
        }
        if (i < diff_idx) {
            if (fseek(fp, (long)len, SEEK_CUR) != 0) {
                fclose(fp);
                return 0;
            }
        } else {
            size_t nread;
            if (len > (unsigned int)max_bytes) {
                fclose(fp);
                return 0;
            }
            nread = fread(dst, 1, len, fp);
            fclose(fp);
            return (nread == len) ? (int)len : 0;
        }
    }
    fclose(fp);
    return 0;
}

void Host_PakBindXaTable(unsigned short (*xa_table)[18]) {
    int k, ch;
    g_xa_table = xa_table;
    if (!xa_table) {
        return;
    }
    if (!g_xa_orig_valid) {
        for (k = 0; k < 18; k++) {
            for (ch = 0; ch < 16; ch++) {
                g_xa_orig[k][ch] = xa_table[3 + k][ch];
            }
        }
        g_xa_orig_valid = 1;
    }
    Host_PakSyncXaDurations();
}
