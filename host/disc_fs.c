#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/disc_fs.h"

#define DISC_SECTOR_F1 2048
#define DISC_SECTOR_XA 2336
#define DISC_CACHE_SIZE 8
#define DISC_MAX_ARCHIVE_MOUNTS 4
#define DISC_ARCHIVE_MAX_ENTRIES 1024 /* MIS.T has 884 entries (885 offset halfwords) */
#define DISC_OVERLAY_BASE_LBA 260000 /* valid BCD MSF 57:48:50, strictly above retail USA disc */
#define DISC_OVERLAY_STRIDE 32768
#define DISC_MAX_MOD_OVERLAYS 32
#define DISC_MOD_VLBA_BASE 392000 /* above locale mount slots, below PS1 BCD 99:59:74 (445500) */

enum {
    DISC_DOM_BASE     = 0,
    DISC_DOM_VOICE    = 1,
    DISC_DOM_FMV      = 2,
    DISC_DOM_UI       = 3,
    DISC_DOM_MOD_BASE = 10
};

typedef struct {
    int lba;
    int sectors;
    int size;
    int is_xa;
    int voice_ov_sectors;
    int fmv_ov_sectors;
    int ui_ov_sectors;
    int mod_ov_idx;
    int mod_ov_sectors;
    int mod_ov_size;
    int mod_vlba;
    int jp_dur_scanned;
    unsigned short jp_dur[16];
    char *rel_path; /* relative to <assets_dir>/disc/ */
} DiscEntry;

typedef struct {
    int file_id;
    int domain; /* DISC_DOM_* */
    unsigned int last_use;
    FILE *fp;
} CacheSlot;

typedef struct {
    const char *rel_path;
    int virtual_lba;
    int file_id;
    unsigned char *loc4;
    int *size_ptr;
    unsigned short *tbl;
    int entry_count;
    unsigned char orig_loc[4];
    int orig_size;
    unsigned short orig_tbl[DISC_ARCHIVE_MAX_ENTRIES];
    int orig_valid;
    unsigned short ov_tbl[DISC_ARCHIVE_MAX_ENTRIES];
    int ov_count;
    int ov_scanned;
} ArchiveMountSlot;

static char g_disc_root[1024];
static char g_voice_overlay_root[1024];
static char g_sub_overlay_root[1024];
static char g_fmv_overlay_root[1024];
static char g_ui_overlay_root[1024];
static char g_mod_roots[DISC_MAX_MOD_OVERLAYS][1024];
static int g_mod_count;
static int g_voice_lang;
static int g_fmv_lang = -1; /* -1 = follow g_voice_lang (legacy Host_PakSetOverlayDir), 0 = base, 1 = overlay */
static int g_ui_lang;       /* 0 = base, 1 = overlay */
static int g_has_voice_pack;
static int g_has_fmv_pack;
static int g_has_ui_pack;
static int g_has_sub_table;
static int g_has_sub_font;
static const char *g_sub_table_rel;
static const char *g_sub_font_rel;
static unsigned short (*g_xa_table)[18];
static unsigned short g_xa_orig[18][16];
static int g_xa_orig_valid;
static ArchiveMountSlot g_mounts[DISC_MAX_ARCHIVE_MOUNTS];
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

static const char *const k_fmv_str_paths[9] = {
    "GG/STR/ACOPA.STR", "GG/STR/ACOPB.STR", "GG/STR/DEMOPLAY.STR", "GG/STR/STAFF.STR",
    "GG/STR/ACED1.STR", "GG/STR/ACED2.STR", "GG/STR/ACED3.STR",    "GG/STR/ACED4.STR",
    "GG/STR/ACED5.STR",
};

static const char *const k_ui_archive_paths[3] = {
    "GG/MS/MENU_TIM.T",
    "GG/MS/MIS.T",
    "GG/MS/MENU_TMD.T",
};

static const char k_voice_fdat_path[] = "GG/COM/FDAT.T";
static const char k_sub_fdat_canon[] = "GG/COM/FDAT_200_SUB.BIN";
static const char k_sub_fdat_legacy[] = "GG/COM/FDAT_200_JP_SUB.BIN";
static const char k_sub_font_canon[] = "GG/COM/RTIM_100_FONT.TIM";
static const char k_sub_font_legacy[] = "GG/COM/RTIM_100_JP_FONT.TIM";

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

static int fmv_overlay_active(void) {
    return (g_fmv_lang == 1 || (g_fmv_lang < 0 && g_voice_lang == 1)) ? 1 : 0;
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
    if (eq_normalized_rel(rel, k_voice_fdat_path)) {
        return 1;
    }
    return 0;
}

static int is_fmv_overlay_path(const char *rel) {
    int i;
    if (!rel) {
        return 0;
    }
    for (i = 0; i < 9; i++) {
        if (eq_normalized_rel(rel, k_fmv_str_paths[i])) {
            return 1;
        }
    }
    return 0;
}

static int ui_archive_slot_for_path(const char *rel) {
    int i;
    if (!rel) {
        return -1;
    }
    for (i = 0; i < 3; i++) {
        if (eq_normalized_rel(rel, k_ui_archive_paths[i])) {
            return 1 + i;
        }
    }
    return -1;
}

static long probe_overlay_file(const char *root, const char *rel) {
    char full[1600];
    FILE *fp;
    long sz = -1;
    if (!root || !root[0] || !rel || !rel[0]) {
        return -1;
    }
    if (snprintf(full, sizeof(full), "%s/%s", root, rel) >= (int)sizeof(full)) {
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

static void init_mount_slots(void) {
    int i;
    for (i = 0; i < DISC_MAX_ARCHIVE_MOUNTS; i++) {
        g_mounts[i].virtual_lba = DISC_OVERLAY_BASE_LBA + i * DISC_OVERLAY_STRIDE;
        g_mounts[i].file_id = -1;
        g_mounts[i].ov_scanned = 0;
        g_mounts[i].ov_count = 0;
    }
    g_mounts[0].rel_path = k_voice_fdat_path;
    g_mounts[1].rel_path = k_ui_archive_paths[0];
    g_mounts[2].rel_path = k_ui_archive_paths[1];
    g_mounts[3].rel_path = k_ui_archive_paths[2];
}

static void ensure_mount_slots_meta(void) {
    if (g_mounts[0].virtual_lba == 0) {
        init_mount_slots();
    }
}

static void scan_voice_overlay_entries(void) {
    int i;
    int xa_found = 0;
    char full[1600];

    ensure_mount_slots_meta();
    g_mounts[0].file_id = -1;
    g_mounts[0].ov_scanned = 0;
    g_mounts[0].ov_count = 0;
    g_has_voice_pack = 0;
    for (i = 0; i < g_count; i++) {
        g_entries[i].voice_ov_sectors = 0;
        g_entries[i].jp_dur_scanned = 0;
        memset(g_entries[i].jp_dur, 0, sizeof(g_entries[i].jp_dur));
    }
    if (!g_voice_overlay_root[0]) {
        return;
    }
    for (i = 0; i < g_count; i++) {
        FILE *fp;
        long bytes;
        int sec_sz;
        if (!is_voice_overlay_path(g_entries[i].rel_path)) {
            continue;
        }
        if (snprintf(full, sizeof(full), "%s/%s", g_voice_overlay_root, g_entries[i].rel_path) >= (int)sizeof(full)) {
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
                g_entries[i].voice_ov_sectors = (int)(bytes / sec_sz);
                if (eq_normalized_rel(g_entries[i].rel_path, k_voice_fdat_path)) {
                    g_mounts[0].file_id = i;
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
    g_has_voice_pack = (xa_found > 0 || g_mounts[0].file_id >= 0) ? 1 : 0;
}

static void scan_fmv_overlay_entries(void) {
    int i;
    int found = 0;
    char full[1600];

    for (i = 0; i < g_count; i++) {
        g_entries[i].fmv_ov_sectors = 0;
    }
    g_has_fmv_pack = 0;
    if (!g_fmv_overlay_root[0]) {
        return;
    }
    for (i = 0; i < g_count; i++) {
        FILE *fp;
        long bytes;
        if (!is_fmv_overlay_path(g_entries[i].rel_path)) {
            continue;
        }
        if (snprintf(full, sizeof(full), "%s/%s", g_fmv_overlay_root, g_entries[i].rel_path) >= (int)sizeof(full)) {
            continue;
        }
        fp = fopen(full, "rb");
        if (!fp) {
            continue;
        }
        if (fseek(fp, 0, SEEK_END) == 0) {
            bytes = ftell(fp);
            if (bytes >= DISC_SECTOR_XA) {
                g_entries[i].fmv_ov_sectors = (int)(bytes / DISC_SECTOR_XA);
                found++;
            }
        }
        fclose(fp);
    }
    g_has_fmv_pack = (found > 0) ? 1 : 0;
}

static void scan_ui_overlay_entries(void) {
    int i;
    int found = 0;
    char full[1600];

    ensure_mount_slots_meta();
    for (i = 1; i < DISC_MAX_ARCHIVE_MOUNTS; i++) {
        g_mounts[i].file_id = -1;
        g_mounts[i].ov_scanned = 0;
        g_mounts[i].ov_count = 0;
    }
    for (i = 0; i < g_count; i++) {
        g_entries[i].ui_ov_sectors = 0;
    }
    g_has_ui_pack = 0;
    if (!g_ui_overlay_root[0]) {
        return;
    }
    for (i = 0; i < g_count; i++) {
        FILE *fp;
        long bytes;
        int slot = ui_archive_slot_for_path(g_entries[i].rel_path);
        if (slot < 1 || slot >= DISC_MAX_ARCHIVE_MOUNTS) {
            continue;
        }
        if (snprintf(full, sizeof(full), "%s/%s", g_ui_overlay_root, g_entries[i].rel_path) >= (int)sizeof(full)) {
            continue;
        }
        fp = fopen(full, "rb");
        if (!fp) {
            continue;
        }
        if (fseek(fp, 0, SEEK_END) == 0) {
            bytes = ftell(fp);
            if (bytes >= DISC_SECTOR_F1) {
                g_entries[i].ui_ov_sectors = (int)(bytes / DISC_SECTOR_F1);
                g_mounts[slot].file_id = i;
                found++;
            }
        }
        fclose(fp);
    }
    g_has_ui_pack = (found > 0) ? 1 : 0;
}

static void scan_sub_overlay_entries(void) {
    g_has_sub_table = 0;
    g_has_sub_font = 0;
    g_sub_table_rel = NULL;
    g_sub_font_rel = NULL;

    if (!g_sub_overlay_root[0]) {
        return;
    }
    if (probe_overlay_file(g_sub_overlay_root, k_sub_fdat_canon) > 12) {
        g_has_sub_table = 1;
        g_sub_table_rel = k_sub_fdat_canon;
    } else if (probe_overlay_file(g_sub_overlay_root, k_sub_fdat_legacy) > 12) {
        g_has_sub_table = 1;
        g_sub_table_rel = k_sub_fdat_legacy;
    }

    if (probe_overlay_file(g_sub_overlay_root, k_sub_font_canon) > 20) {
        g_has_sub_font = 1;
        g_sub_font_rel = k_sub_font_canon;
    } else if (probe_overlay_file(g_sub_overlay_root, k_sub_font_legacy) > 20) {
        g_has_sub_font = 1;
        g_sub_font_rel = k_sub_font_legacy;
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
        g_cache[i].domain = DISC_DOM_BASE;
        g_cache[i].last_use = 0;
    }
}

static void cache_close_domain(int domain) {
    int i;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].fp != NULL && g_cache[i].domain == domain) {
            fclose(g_cache[i].fp);
            g_cache[i].fp = NULL;
            g_cache[i].file_id = -1;
            g_cache[i].domain = DISC_DOM_BASE;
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
    g_has_fmv_pack = 0;
    g_has_ui_pack = 0;
    g_xa_table = NULL;
    g_xa_orig_valid = 0;
    memset(g_mounts, 0, sizeof(g_mounts));
    init_mount_slots();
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
    g_entries[g_count].voice_ov_sectors = 0;
    g_entries[g_count].fmv_ov_sectors = 0;
    g_entries[g_count].ui_ov_sectors = 0;
    g_entries[g_count].mod_ov_idx = -1;
    g_entries[g_count].mod_ov_sectors = 0;
    g_entries[g_count].mod_ov_size = 0;
    g_entries[g_count].mod_vlba = -1;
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

static void scan_mod_overlay_entries(void) {
    int i, k;
    int next_vlba = DISC_MOD_VLBA_BASE;
    char full[1600];

    ensure_mount_slots_meta();
    for (i = 0; i < DISC_MAX_ARCHIVE_MOUNTS; i++) {
        g_mounts[i].ov_scanned = 0;
        g_mounts[i].ov_count = 0;
        if (g_mounts[i].file_id >= 0 && g_mounts[i].file_id < g_count &&
            g_entries[g_mounts[i].file_id].mod_ov_idx >= 0) {
            int keep = 0;
            if (i == 0 && g_entries[g_mounts[i].file_id].voice_ov_sectors > 0) keep = 1;
            if (i > 0 && g_entries[g_mounts[i].file_id].ui_ov_sectors > 0) keep = 1;
            if (!keep) {
                g_mounts[i].file_id = -1;
            }
        }
    }
    for (i = 0; i < g_count; i++) {
        g_entries[i].mod_ov_idx = -1;
        g_entries[i].mod_ov_sectors = 0;
        g_entries[i].mod_ov_size = 0;
        g_entries[i].mod_vlba = -1;
    }
    if (g_mod_count <= 0) {
        return;
    }
    for (i = 0; i < g_count; i++) {
        for (k = g_mod_count - 1; k >= 0; k--) {
            FILE *fp;
            long bytes;
            int sec_sz;
            int secs;
            if (!g_mod_roots[k][0]) {
                continue;
            }
            if (snprintf(full, sizeof(full), "%s/%s", g_mod_roots[k], g_entries[i].rel_path) >= (int)sizeof(full)) {
                continue;
            }
            fp = fopen(full, "rb");
            if (!fp) {
                continue;
            }
            bytes = -1;
            if (fseek(fp, 0, SEEK_END) == 0) {
                bytes = ftell(fp);
            }
            fclose(fp);
            if (bytes <= 0) {
                continue;
            }
            sec_sz = g_entries[i].is_xa ? DISC_SECTOR_XA : DISC_SECTOR_F1;
            secs = (int)((bytes + sec_sz - 1) / sec_sz);
            if (secs <= 0) {
                secs = 1;
            }
            g_entries[i].mod_ov_idx = k;
            g_entries[i].mod_ov_sectors = secs;
            g_entries[i].mod_ov_size = (int)bytes;
            if (secs > g_entries[i].sectors) {
                g_entries[i].mod_vlba = next_vlba;
                next_vlba += secs + 16;
            }
            {
                int slot = ui_archive_slot_for_path(g_entries[i].rel_path);
                if (slot < 0 && eq_normalized_rel(g_entries[i].rel_path, k_voice_fdat_path)) {
                    slot = 0;
                }
                if (slot >= 0 && slot < DISC_MAX_ARCHIVE_MOUNTS) {
                    g_mounts[slot].file_id = i;
                }
            }
            break;
        }
    }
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
        g_cache[i].domain = DISC_DOM_BASE;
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
    if (g_voice_overlay_root[0]) {
        scan_voice_overlay_entries();
    }
    if (g_fmv_overlay_root[0]) {
        scan_fmv_overlay_entries();
    }
    if (g_ui_overlay_root[0]) {
        scan_ui_overlay_entries();
    }
    if (g_sub_overlay_root[0]) {
        scan_sub_overlay_entries();
    }
    if (g_mod_count > 0) {
        scan_mod_overlay_entries();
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
    if (g_voice_overlay_root[0]) {
        scan_voice_overlay_entries();
    }
    if (g_fmv_overlay_root[0]) {
        scan_fmv_overlay_entries();
    }
    if (g_ui_overlay_root[0]) {
        scan_ui_overlay_entries();
    }
    if (g_sub_overlay_root[0]) {
        scan_sub_overlay_entries();
    }
    if (g_mod_count > 0) {
        scan_mod_overlay_entries();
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
                *lba_out = (g_entries[i].mod_vlba >= 0) ? g_entries[i].mod_vlba : g_entries[i].lba;
            }
            if (size_out) {
                *size_out = (g_entries[i].mod_ov_idx >= 0 && g_entries[i].mod_ov_size > 0)
                                ? g_entries[i].mod_ov_size
                                : g_entries[i].size;
            }
            return i;
        }
    }
    return -1;
}

static int entry_active_domain(const DiscEntry *e, int *sectors_out) {
    if (e->mod_ov_idx >= 0 && e->mod_ov_idx < g_mod_count && e->mod_ov_sectors > 0) {
        if (sectors_out) *sectors_out = e->mod_ov_sectors;
        return DISC_DOM_MOD_BASE + e->mod_ov_idx;
    }
    if (g_voice_lang == 1 && e->voice_ov_sectors > 0) {
        if (sectors_out) *sectors_out = e->voice_ov_sectors;
        return DISC_DOM_VOICE;
    }
    if (fmv_overlay_active() && e->fmv_ov_sectors > 0) {
        if (sectors_out) *sectors_out = e->fmv_ov_sectors;
        return DISC_DOM_FMV;
    }
    if (g_ui_lang == 1 && e->ui_ov_sectors > 0) {
        if (sectors_out) *sectors_out = e->ui_ov_sectors;
        return DISC_DOM_UI;
    }
    if (sectors_out) *sectors_out = e->sectors;
    return DISC_DOM_BASE;
}

static int mount_slot_active(int slot_idx) {
    if (slot_idx >= 0 && slot_idx < DISC_MAX_ARCHIVE_MOUNTS) {
        int fid = g_mounts[slot_idx].file_id;
        if (fid >= 0 && fid < g_count && g_entries[fid].mod_ov_idx >= 0 && g_entries[fid].mod_ov_sectors > 0) {
            return 1;
        }
    }
    return (slot_idx == 0) ? (g_voice_lang == 1) : (g_ui_lang == 1);
}

static int mount_slot_ov_sectors(int slot_idx, const DiscEntry *e) {
    if (e && e->mod_ov_idx >= 0 && e->mod_ov_sectors > 0) {
        return e->mod_ov_sectors;
    }
    return (slot_idx == 0) ? e->voice_ov_sectors : e->ui_ov_sectors;
}

static const char *domain_root(int domain) {
    if (domain >= DISC_DOM_MOD_BASE && domain < DISC_DOM_MOD_BASE + g_mod_count) {
        return g_mod_roots[domain - DISC_DOM_MOD_BASE];
    }
    switch (domain) {
    case DISC_DOM_VOICE: return g_voice_overlay_root;
    case DISC_DOM_FMV:   return g_fmv_overlay_root;
    case DISC_DOM_UI:    return g_ui_overlay_root;
    default:             return g_disc_root;
    }
}

int Host_PakFileSectors(int file_id) {
    int secs = 0;
    if (file_id < 0 || file_id >= g_count) {
        return 0;
    }
    (void)entry_active_domain(&g_entries[file_id], &secs);
    return secs;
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
    int m;

    for (m = 0; m < DISC_MAX_ARCHIVE_MOUNTS; m++) {
        int fid = g_mounts[m].file_id;
        if (mount_slot_active(m) && fid >= 0 && fid < g_count) {
            int ov_secs = mount_slot_ov_sectors(m, &g_entries[fid]);
            int vlba = g_mounts[m].virtual_lba;
            if (ov_secs > 0 && lba >= vlba && lba < vlba + ov_secs) {
                if (sectors_out) {
                    *sectors_out = ov_secs;
                }
                return fid;
            }
        }
    }
    if (lba >= DISC_MOD_VLBA_BASE) {
        for (m = 0; m < g_count; m++) {
            const DiscEntry *e = &g_entries[m];
            if (e->mod_vlba >= 0 && lba >= e->mod_vlba && lba < e->mod_vlba + e->mod_ov_sectors) {
                if (sectors_out) {
                    *sectors_out = e->mod_ov_sectors;
                }
                return m;
            }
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

static FILE *open_cached(int file_id, int domain) {
    int i;
    int lru = 0;
    char full[1600];
    const char *root = domain_root(domain);
    FILE *fp;

    g_tick++;
    for (i = 0; i < DISC_CACHE_SIZE; i++) {
        if (g_cache[i].file_id == file_id && g_cache[i].domain == domain && g_cache[i].fp != NULL) {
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
    g_cache[lru].domain = domain;
    g_cache[lru].last_use = g_tick;
    g_cache[lru].fp = fp;
    return fp;
}

int Host_PakFileSector(int file_id, int rel_sector, unsigned char *body) {
    const DiscEntry *e;
    FILE *fp;
    long off;
    size_t got;
    int domain;
    int max_sectors = 0;

    if (!body) {
        return -1;
    }
    memset(body, 0, DISC_SECTOR_XA);
    if (file_id < 0 || file_id >= g_count || rel_sector < 0) {
        return -1;
    }
    e = &g_entries[file_id];
    domain = entry_active_domain(e, &max_sectors);
    if (rel_sector >= max_sectors) {
        return -1;
    }
    if (domain != DISC_DOM_BASE) {
        fp = open_cached(file_id, domain);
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
    fp = open_cached(file_id, DISC_DOM_BASE);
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
    int m;

    if (!body) {
        return -1;
    }
    for (m = 0; m < DISC_MAX_ARCHIVE_MOUNTS; m++) {
        int fid = g_mounts[m].file_id;
        if (mount_slot_active(m) && fid >= 0 && fid < g_count) {
            int ov_secs = mount_slot_ov_sectors(m, &g_entries[fid]);
            int vlba = g_mounts[m].virtual_lba;
            if (ov_secs > 0 && lba >= vlba && lba < vlba + ov_secs) {
                return Host_PakFileSector(fid, lba - vlba, body);
            }
        }
    }
    if (lba >= DISC_MOD_VLBA_BASE) {
        for (m = 0; m < g_count; m++) {
            const DiscEntry *e = &g_entries[m];
            if (e->mod_vlba >= 0 && lba >= e->mod_vlba && lba < e->mod_vlba + e->mod_ov_sectors) {
                return Host_PakFileSector(m, lba - e->mod_vlba, body);
            }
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

    if (!e || e->jp_dur_scanned || e->voice_ov_sectors <= 0) {
        return;
    }
    e->jp_dur_scanned = 1;
    memset(e->jp_dur, 0, sizeof(e->jp_dur));
    for (ch = 0; ch < 16; ch++) {
        last_audio[ch] = -1;
        eof_sec[ch] = -1;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_voice_overlay_root, e->rel_path) >= (int)sizeof(full)) {
        return;
    }
    fp = fopen(full, "rb");
    if (!fp) {
        return;
    }
    for (s = 0; s < e->voice_ov_sectors; s++) {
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
        if (id < 0 || g_entries[id].voice_ov_sectors <= 0) {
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

static void sync_archive_mount(int slot_idx) {
    ArchiveMountSlot *ms;
    const char *root;
    int ov_secs;
    if (slot_idx < 0 || slot_idx >= DISC_MAX_ARCHIVE_MOUNTS) {
        return;
    }
    ms = &g_mounts[slot_idx];
    if (!ms->orig_valid || !ms->loc4 || !ms->size_ptr || !ms->tbl) {
        return;
    }
    if (ms->file_id >= 0 && ms->file_id < g_count &&
        g_entries[ms->file_id].mod_ov_idx >= 0 &&
        g_entries[ms->file_id].mod_ov_idx < g_mod_count) {
        root = g_mod_roots[g_entries[ms->file_id].mod_ov_idx];
    } else {
        root = (slot_idx == 0) ? g_voice_overlay_root : g_ui_overlay_root;
    }
    ov_secs = (ms->file_id >= 0 && ms->file_id < g_count) ? mount_slot_ov_sectors(slot_idx, &g_entries[ms->file_id]) : 0;
    if (mount_slot_active(slot_idx) && ms->file_id >= 0 && ms->file_id < g_count && ov_secs > 0) {
        if (!ms->ov_scanned) {
            char full[1600];
            FILE *fp;
            unsigned char sec[DISC_SECTOR_F1];
            ms->ov_scanned = 1;
            ms->ov_count = 0;
            if (root[0] && snprintf(full, sizeof(full), "%s/%s", root, g_entries[ms->file_id].rel_path) < (int)sizeof(full)) {
                fp = fopen(full, "rb");
                if (fp) {
                    if (fread(sec, 1, DISC_SECTOR_F1, fp) == DISC_SECTOR_F1) {
                        int count = (int)(sec[0] | (sec[1] << 8));
                        if (count > 0 && count < DISC_ARCHIVE_MAX_ENTRIES && (count + 1) * 2 + 2 <= DISC_SECTOR_F1) {
                            int i;
                            for (i = 0; i <= count; i++) {
                                int off = 2 + i * 2;
                                ms->ov_tbl[i] = (unsigned short)(sec[off] | (sec[off + 1] << 8));
                            }
                            ms->ov_count = count;
                        }
                    }
                    fclose(fp);
                }
            }
        }
        if (ms->ov_count > 0 && ms->ov_count <= ms->entry_count) {
            lba_to_bcd_msf(ms->virtual_lba, ms->loc4);
            *ms->size_ptr = ov_secs * DISC_SECTOR_F1;
            memcpy(ms->tbl, ms->ov_tbl, (size_t)(ms->ov_count + 1) * sizeof(unsigned short));
            if (ms->ov_count < ms->entry_count) {
                int i;
                unsigned short end_sec = ms->ov_tbl[ms->ov_count];
                for (i = ms->ov_count + 1; i <= ms->entry_count; i++) {
                    ms->tbl[i] = end_sec;
                }
            }
            printf("[disc_fs] %s overlay %s active (%d entries, %d sectors at virtual LBA %d)\n",
                   slot_idx == 0 ? "voice" : "ui",
                   ms->rel_path ? ms->rel_path : "archive",
                   ms->ov_count, ov_secs, ms->virtual_lba);
            return;
        }
    }
    memcpy(ms->loc4, ms->orig_loc, 4);
    *ms->size_ptr = ms->orig_size;
    memcpy(ms->tbl, ms->orig_tbl, (size_t)(ms->entry_count + 1) * sizeof(unsigned short));
}

static void sync_all_archive_mounts(void) {
    int i;
    for (i = 0; i < DISC_MAX_ARCHIVE_MOUNTS; i++) {
        sync_archive_mount(i);
    }
}

void Host_PakBindUiArchiveMount(int slot_idx, const char *rel_path, unsigned char *loc4, int *size_out, unsigned short *tbl, int entry_count) {
    ArchiveMountSlot *ms;
    if (slot_idx < 0 || slot_idx >= DISC_MAX_ARCHIVE_MOUNTS ||
        !loc4 || !size_out || !tbl || entry_count <= 0 || entry_count >= DISC_ARCHIVE_MAX_ENTRIES) {
        return;
    }
    ensure_mount_slots_meta();
    ms = &g_mounts[slot_idx];
    if (rel_path && rel_path[0]) {
        ms->rel_path = rel_path;
    }
    ms->loc4 = loc4;
    ms->size_ptr = size_out;
    ms->tbl = tbl;
    ms->entry_count = entry_count;
    if (!ms->orig_valid) {
        memcpy(ms->orig_loc, loc4, 4);
        ms->orig_size = *size_out;
        memcpy(ms->orig_tbl, tbl, (size_t)(entry_count + 1) * sizeof(unsigned short));
        ms->orig_valid = 1;
    }
    sync_archive_mount(slot_idx);
}

void Host_PakBindFdatMount(unsigned char *loc4, int *size_out, unsigned short *tbl, int entry_count) {
    Host_PakBindUiArchiveMount(0, k_voice_fdat_path, loc4, size_out, tbl, entry_count);
}

void Host_PakSetVoiceOverlayDir(const char *dir) {
    cache_close_domain(DISC_DOM_VOICE);
    if (!dir || !dir[0]) {
        g_voice_overlay_root[0] = '\0';
    } else if (snprintf(g_voice_overlay_root, sizeof(g_voice_overlay_root), "%s", dir) >= (int)sizeof(g_voice_overlay_root)) {
        g_voice_overlay_root[0] = '\0';
    }
    scan_voice_overlay_entries();
    Host_PakSyncXaDurations();
    sync_archive_mount(0);
}

void Host_PakSetSubOverlayDir(const char *dir) {
    if (!dir || !dir[0]) {
        g_sub_overlay_root[0] = '\0';
    } else if (snprintf(g_sub_overlay_root, sizeof(g_sub_overlay_root), "%s", dir) >= (int)sizeof(g_sub_overlay_root)) {
        g_sub_overlay_root[0] = '\0';
    }
    scan_sub_overlay_entries();
}

void Host_PakSetFmvOverlayDir(const char *dir) {
    cache_close_domain(DISC_DOM_FMV);
    if (!dir || !dir[0]) {
        g_fmv_overlay_root[0] = '\0';
        g_fmv_lang = 0;
    } else if (snprintf(g_fmv_overlay_root, sizeof(g_fmv_overlay_root), "%s", dir) >= (int)sizeof(g_fmv_overlay_root)) {
        g_fmv_overlay_root[0] = '\0';
        g_fmv_lang = 0;
    } else {
        g_fmv_lang = 1;
    }
    scan_fmv_overlay_entries();
}

void Host_PakSetUiOverlayDir(const char *dir) {
    int i;
    cache_close_domain(DISC_DOM_UI);
    if (!dir || !dir[0]) {
        g_ui_overlay_root[0] = '\0';
        g_ui_lang = 0;
    } else if (snprintf(g_ui_overlay_root, sizeof(g_ui_overlay_root), "%s", dir) >= (int)sizeof(g_ui_overlay_root)) {
        g_ui_overlay_root[0] = '\0';
        g_ui_lang = 0;
    } else {
        g_ui_lang = 1;
    }
    scan_ui_overlay_entries();
    for (i = 1; i < DISC_MAX_ARCHIVE_MOUNTS; i++) {
        sync_archive_mount(i);
    }
}

const char *Host_PakGetVoiceOverlayDir(void) {
    return g_voice_overlay_root;
}

const char *Host_PakGetSubOverlayDir(void) {
    return g_sub_overlay_root;
}

const char *Host_PakGetFmvOverlayDir(void) {
    return g_fmv_overlay_root;
}

const char *Host_PakGetUiOverlayDir(void) {
    return g_ui_overlay_root;
}

void Host_PakSetOverlayDir(const char *dir) {
    Host_PakSetVoiceOverlayDir(dir);
    Host_PakSetSubOverlayDir(dir);
    cache_close_domain(DISC_DOM_FMV);
    if (!dir || !dir[0]) {
        g_fmv_overlay_root[0] = '\0';
    } else if (snprintf(g_fmv_overlay_root, sizeof(g_fmv_overlay_root), "%s", dir) >= (int)sizeof(g_fmv_overlay_root)) {
        g_fmv_overlay_root[0] = '\0';
    }
    g_fmv_lang = -1; /* legacy: follow g_voice_lang */
    scan_fmv_overlay_entries();
    cache_close_domain(DISC_DOM_UI);
    if (!dir || !dir[0]) {
        g_ui_overlay_root[0] = '\0';
    } else if (snprintf(g_ui_overlay_root, sizeof(g_ui_overlay_root), "%s", dir) >= (int)sizeof(g_ui_overlay_root)) {
        g_ui_overlay_root[0] = '\0';
    }
    g_ui_lang = 0;
    scan_ui_overlay_entries();
    sync_all_archive_mounts();
}

void Host_PakSetVoiceLang(int lang) {
    int next = (lang != 0) ? 1 : 0;
    if (next == g_voice_lang) {
        return;
    }
    g_voice_lang = next;
    cache_close_domain(DISC_DOM_VOICE);
    if (g_fmv_lang < 0) {
        cache_close_domain(DISC_DOM_FMV);
    }
    Host_PakSyncXaDurations();
    sync_archive_mount(0);
}

int Host_PakHasVoicePack(void) {
    return g_has_voice_pack;
}

int Host_PakHasFmvPack(void) {
    return g_has_fmv_pack;
}

int Host_PakHasUiPack(void) {
    return g_has_ui_pack;
}

int Host_PakHasSubPack(void) {
    return g_has_sub_table;
}

int Host_PakHasSubFont(void) {
    return g_has_sub_font;
}

int Host_PakHasJpSubPack(void) {
    return (g_has_sub_table && g_has_sub_font) ? 1 : 0;
}

int Host_PakLoadSubFont(void *dst, int max_bytes) {
    char full[1600];
    FILE *fp;
    long sz;
    size_t nread;
    unsigned char *out = (unsigned char *)dst;

    if (!g_sub_overlay_root[0] || !g_sub_font_rel || !dst || max_bytes < 20) {
        return 0;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_sub_overlay_root, g_sub_font_rel) >= (int)sizeof(full)) {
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

int Host_PakLoadSubTable(int diff_idx, void *dst, int max_bytes) {
    char full[1600];
    FILE *fp;
    int i;
    unsigned char hdr[4];

    if (diff_idx < 0 || diff_idx > 2 || !g_sub_overlay_root[0] || !g_sub_table_rel || !dst || max_bytes <= 0) {
        return 0;
    }
    if (snprintf(full, sizeof(full), "%s/%s", g_sub_overlay_root, g_sub_table_rel) >= (int)sizeof(full)) {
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

int Host_PakLoadJpSubFont(void *dst, int max_bytes) {
    return Host_PakLoadSubFont(dst, max_bytes);
}

int Host_PakLoadJpSubTable(int diff_idx, void *dst, int max_bytes) {
    return Host_PakLoadSubTable(diff_idx, dst, max_bytes);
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

void Host_PakClearModOverlays(void) {
    int k;
    for (k = 0; k < g_mod_count; k++) {
        cache_close_domain(DISC_DOM_MOD_BASE + k);
        g_mod_roots[k][0] = '\0';
    }
    g_mod_count = 0;
}

int Host_PakAddModOverlay(const char *disc_dir) {
    size_t n;
    if (!disc_dir || !disc_dir[0] || g_mod_count >= DISC_MAX_MOD_OVERLAYS) {
        return -1;
    }
    if (snprintf(g_mod_roots[g_mod_count], sizeof(g_mod_roots[g_mod_count]), "%s", disc_dir) >=
        (int)sizeof(g_mod_roots[g_mod_count])) {
        g_mod_roots[g_mod_count][0] = '\0';
        return -1;
    }
    n = strlen(g_mod_roots[g_mod_count]);
    while (n > 1 && (g_mod_roots[g_mod_count][n - 1] == '/' || g_mod_roots[g_mod_count][n - 1] == '\\')) {
        g_mod_roots[g_mod_count][--n] = '\0';
    }
    return g_mod_count++;
}

void Host_PakCommitModOverlays(void) {
    int k;
    for (k = 0; k < DISC_MAX_MOD_OVERLAYS; k++) {
        cache_close_domain(DISC_DOM_MOD_BASE + k);
    }
    scan_mod_overlay_entries();
    sync_all_archive_mounts();
}
