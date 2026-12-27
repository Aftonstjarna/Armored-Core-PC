#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/card.h"
#include "host/save.h"

#define AC_MIGRATE_MAX 256
#define AC_SAVE_SUM_OFF 0x200
#define AC_SAVE_DATA_OFF 0x230
#define AC_SAVE_DATA_LEN 0xBE4

typedef struct {
    char name[128];
    long long size;
    long long mtime;
} MigratedEntry;

static int g_run_ids[AC_SAVE_MAX_RUNS];
static int g_run_count;
static int g_active_run; /* 0 = none/title, -1 = unsaved new game, >0 = bound run_id */

static uint32_t rd_le32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static int16_t rd_le16s(const uint8_t *p) {
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t save_checksum(const uint8_t *buf) {
    uint32_t s = 0;
    size_t i;
    for (i = 0; i < AC_SAVE_DATA_LEN; i++) {
        s += buf[AC_SAVE_DATA_OFF + i];
    }
    return s;
}

static void playthroughs_root(char *out, size_t out_sz) {
    const char *base = Host_CardGetDir();
    snprintf(out, out_sz, "%splaythroughs", base ? base : "");
    SDL_CreateDirectory(out);
}

static void run_dir_path(int run_id, char *out, size_t out_sz) {
    char root[1100];
    playthroughs_root(root, sizeof(root));
    snprintf(out, out_sz, "%s/run_%03d", root, run_id);
}

static int slot_file_path(int run_id, int slot_idx, char *out, size_t out_sz) {
    char rdir[1200];
    if (run_id <= 0 || slot_idx < 0 || slot_idx > AC_SAVE_MAX_MANUAL_SLOTS) {
        return 0;
    }
    run_dir_path(run_id, rdir, sizeof(rdir));
    if (slot_idx == AC_SAVE_SLOT_AUTO) {
        snprintf(out, out_sz, "%s/auto.sav", rdir);
    } else {
        snprintf(out, out_sz, "%s/slot_%02d.sav", rdir, slot_idx);
    }
    return 1;
}

int Host_SaveModStatePath(int run_id, int slot_idx, char *out, size_t out_sz) {
    char rdir[1200];
    if (!out || out_sz == 0 || run_id <= 0) {
        return 0;
    }
    if (slot_idx < 0 || slot_idx > AC_SAVE_MAX_MANUAL_SLOTS) {
        return 0;
    }
    run_dir_path(run_id, rdir, sizeof(rdir));
    if (slot_idx == AC_SAVE_SLOT_AUTO) {
        snprintf(out, out_sz, "%s/auto.mods.json", rdir);
    } else {
        snprintf(out, out_sz, "%s/slot_%02d.mods.json", rdir, slot_idx);
    }
    return 1;
}

static int file_exists_regular(const char *path) {
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static int parse_run_dirname(const char *name) {
    int id = 0;
    int i;
    if (strncmp(name, "run_", 4) != 0 || name[4] == '\0') {
        return 0;
    }
    for (i = 4; name[i] != '\0'; i++) {
        if (name[i] < '0' || name[i] > '9') {
            return 0;
        }
        id = id * 10 + (name[i] - '0');
        if (id > 9999) {
            return 0;
        }
    }
    return id > 0 ? id : 0;
}

static int is_valid_save_buf(const uint8_t *buf, size_t len) {
    if (len != AC_SAVE_PAYLOAD_SIZE) {
        return 0;
    }
    if (buf[0] != 'S' || buf[1] != 'C') {
        return 0;
    }
    if (save_checksum(buf) != rd_le32(buf + AC_SAVE_SUM_OFF)) {
        return 0;
    }
    return 1;
}

static int is_valid_save_file(const char *path) {
    SDL_PathInfo info;
    uint8_t buf[AC_SAVE_PAYLOAD_SIZE];
    FILE *fp;
    size_t got;

    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size != AC_SAVE_PAYLOAD_SIZE) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    got = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    return is_valid_save_buf(buf, got);
}

static int file_matches_bytes(const char *path, const uint8_t *data, size_t len) {
    SDL_PathInfo info;
    FILE *fp;
    uint8_t tmp[AC_SAVE_PAYLOAD_SIZE];
    int match = 0;

    if (len > sizeof(tmp) || !SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || (size_t)info.size != len) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fread(tmp, 1, len, fp) == len && memcmp(tmp, data, len) == 0) {
        match = 1;
    }
    fclose(fp);
    return match;
}

static int write_atomic_file(const char *dst_path, const void *buf, size_t len) {
    char tmp_path[1500];
    FILE *fp;
    size_t wrote;

    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", dst_path) >= (int)sizeof(tmp_path)) {
        return 0;
    }
    fp = fopen(tmp_path, "wb");
    if (!fp) {
        return 0;
    }
    wrote = fwrite(buf, 1, len, fp);
    if (fflush(fp) != 0 || fclose(fp) != 0 || wrote != len) {
        remove(tmp_path);
        return 0;
    }
    if (!SDL_RenamePath(tmp_path, dst_path)) {
        remove(tmp_path);
        return 0;
    }
    return 1;
}

static int load_manifest(const char *path, MigratedEntry *entries, int max_entries) {
    FILE *fp = fopen(path, "r");
    char line[256];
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

static void save_manifest(const char *path, const MigratedEntry *entries, int count) {
    char tmp_path[1400];
    FILE *fp;
    int i;

    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) >= (int)sizeof(tmp_path)) {
        return;
    }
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

static int manifest_find(const MigratedEntry *entries, int count, const char *name) {
    int i;
    for (i = 0; i < count; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void manifest_upsert(MigratedEntry *entries, int *count, int max_entries,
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

static SDL_EnumerationResult SDLCALL max_run_id_cb(void *userdata, const char *dirname, const char *fname) {
    int *max_id = (int *)userdata;
    int id;
    (void)dirname;
    id = parse_run_dirname(fname);
    if (id > *max_id) {
        *max_id = id;
    }
    return SDL_ENUM_CONTINUE;
}

static int max_run_id_on_disk(void) {
    char root[1100];
    int max_id = 0;

    playthroughs_root(root, sizeof(root));
    (void)SDL_EnumerateDirectory(root, max_run_id_cb, &max_id);
    return max_id;
}

static int run_has_any_save(int run_id) {
    int slot;
    char path[1400];
    for (slot = 0; slot <= AC_SAVE_MAX_MANUAL_SLOTS; slot++) {
        if (slot_file_path(run_id, slot, path, sizeof(path)) && file_exists_regular(path)) {
            return 1;
        }
    }
    return 0;
}

static void merge_ach_file(const char *src_path, const char *dst_path) {
    char keys[64][64];
    char vals[64][64];
    int count = 0;
    const char *paths[2];
    int p, i;
    FILE *fp;

    paths[0] = dst_path;
    paths[1] = src_path;
    for (p = 0; p < 2; p++) {
        char line[160];
        fp = fopen(paths[p], "r");
        if (!fp) {
            continue;
        }
        while (fgets(line, sizeof(line), fp)) {
            char *eq;
            size_t n = strlen(line);
            int idx = -1;
            while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) {
                line[--n] = '\0';
            }
            if (!line[0] || line[0] == '#') {
                continue;
            }
            eq = strchr(line, '=');
            if (!eq) {
                continue;
            }
            *eq++ = '\0';
            for (i = 0; i < count; i++) {
                if (strcmp(keys[i], line) == 0) {
                    idx = i;
                    break;
                }
            }
            if (idx < 0) {
                if (count >= 64) {
                    continue;
                }
                idx = count++;
                strncpy(keys[idx], line, sizeof(keys[0]) - 1);
                keys[idx][sizeof(keys[0]) - 1] = '\0';
                strncpy(vals[idx], eq, sizeof(vals[0]) - 1);
                vals[idx][sizeof(vals[0]) - 1] = '\0';
            } else if (strcmp(line, "struggler_mask") == 0) {
                unsigned long long a = strtoull(vals[idx], NULL, 16);
                unsigned long long b = strtoull(eq, NULL, 16);
                snprintf(vals[idx], sizeof(vals[0]), "%llx", a | b);
            } else if (eq[0] == '1') {
                strncpy(vals[idx], "1", sizeof(vals[0]) - 1);
                vals[idx][sizeof(vals[0]) - 1] = '\0';
            }
        }
        fclose(fp);
    }
    if (count == 0) {
        return;
    }
    fp = fopen(dst_path, "w");
    if (!fp) {
        return;
    }
    fprintf(fp, "# Armored Core PC offline achievements\n");
    for (i = 0; i < count; i++) {
        fprintf(fp, "%s=%s\n", keys[i], vals[i]);
    }
    fclose(fp);
}

static void migrate_legacy_slot_dir(int legacy_slot, MigratedEntry *entries,
                                    int *entry_count, int *dirty) {
    const char *base = Host_CardGetDir();
    char ch;
    int run_id = 0;
    char run_ach[1400];

    for (ch = 'A'; ch <= 'O'; ch++) {
        char rel[64];
        char src_path[1300];
        SDL_PathInfo info;
        long long mtime_sec;
        uint8_t buf[AC_SAVE_PAYLOAD_SIZE];
        FILE *fp;
        size_t got;
        int idx;
        int target_slot;
        int dup = 0;
        char dst_path[1400];
        char old_ach[1400];

        snprintf(rel, sizeof(rel), "slot%d/BASCUS-94182%c", legacy_slot, ch);
        snprintf(src_path, sizeof(src_path), "%s%s", base ? base : "", rel);
        if (!SDL_GetPathInfo(src_path, &info) || info.type != SDL_PATHTYPE_FILE) {
            continue;
        }
        mtime_sec = (long long)(info.modify_time / 1000000000LL);
        idx = manifest_find(entries, *entry_count, rel);
        if (idx >= 0 &&
            entries[idx].size == (long long)info.size &&
            entries[idx].mtime == mtime_sec) {
            continue;
        }
        if (info.size != AC_SAVE_PAYLOAD_SIZE) {
            continue;
        }
        fp = fopen(src_path, "rb");
        if (!fp) {
            continue;
        }
        got = fread(buf, 1, sizeof(buf), fp);
        fclose(fp);
        if (!is_valid_save_buf(buf, got)) {
            continue;
        }

        if (run_id == 0) {
            run_id = Host_SaveAllocRun();
            if (run_id <= 0) {
                return;
            }
            Host_SaveAchPath(run_id, run_ach, sizeof(run_ach));
        }

        for (target_slot = 1; target_slot <= AC_SAVE_MAX_MANUAL_SLOTS; target_slot++) {
            if (slot_file_path(run_id, target_slot, dst_path, sizeof(dst_path)) &&
                file_matches_bytes(dst_path, buf, sizeof(buf))) {
                dup = 1;
                break;
            }
        }
        if (!dup) {
            int preferred = (int)(ch - 'A') + 1;
            int placed_slot = 0;
            if (slot_file_path(run_id, preferred, dst_path, sizeof(dst_path)) &&
                !file_exists_regular(dst_path)) {
                placed_slot = preferred;
            } else {
                for (target_slot = 1; target_slot <= AC_SAVE_MAX_MANUAL_SLOTS; target_slot++) {
                    if (slot_file_path(run_id, target_slot, dst_path, sizeof(dst_path)) &&
                        !file_exists_regular(dst_path)) {
                        placed_slot = target_slot;
                        break;
                    }
                }
            }
            if (placed_slot > 0 && write_atomic_file(dst_path, buf, sizeof(buf))) {
                printf("[save] migrated %s -> run_%03d/slot_%02d.sav\n",
                       rel, run_id, placed_slot);
                fflush(stdout);
            } else {
                continue;
            }
        }

        snprintf(old_ach, sizeof(old_ach), "%sachievements/slot%d_BASCUS-94182%c.txt",
                 base ? base : "", legacy_slot, ch);
        if (file_exists_regular(old_ach)) {
            merge_ach_file(old_ach, run_ach);
        }

        manifest_upsert(entries, entry_count, AC_MIGRATE_MAX,
                        rel, (long long)info.size, mtime_sec);
        *dirty = 1;
    }
}

static int cmp_int_asc(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static SDL_EnumerationResult SDLCALL collect_runs_cb(void *userdata, const char *dirname, const char *fname) {
    int id;
    (void)userdata;
    (void)dirname;
    if (g_run_count >= AC_SAVE_MAX_RUNS) {
        return SDL_ENUM_SUCCESS;
    }
    id = parse_run_dirname(fname);
    if (id <= 0 || !run_has_any_save(id)) {
        return SDL_ENUM_CONTINUE;
    }
    g_run_ids[g_run_count++] = id;
    return SDL_ENUM_CONTINUE;
}

void Host_SaveRefresh(void) {
    char root[1100];
    char manifest_path[1300];
    MigratedEntry entries[AC_MIGRATE_MAX];
    int entry_count;
    int dirty = 0;

    playthroughs_root(root, sizeof(root));
    Host_CardImportMcds();

    snprintf(manifest_path, sizeof(manifest_path), "%s/.migrated", root);
    entry_count = load_manifest(manifest_path, entries, AC_MIGRATE_MAX);
    migrate_legacy_slot_dir(0, entries, &entry_count, &dirty);
    migrate_legacy_slot_dir(1, entries, &entry_count, &dirty);
    if (dirty) {
        save_manifest(manifest_path, entries, entry_count);
    }

    g_run_count = 0;
    if (!SDL_EnumerateDirectory(root, collect_runs_cb, NULL)) {
        return;
    }

    if (g_run_count > 1) {
        qsort(g_run_ids, (size_t)g_run_count, sizeof(g_run_ids[0]), cmp_int_asc);
    }
}

int Host_SaveRunCount(void) {
    return g_run_count;
}

int Host_SaveRunIdAt(int page_idx) {
    if (page_idx < 0 || page_idx >= g_run_count) {
        return 0;
    }
    return g_run_ids[page_idx];
}

int Host_SaveFindRunPage(int run_id) {
    int i;
    if (run_id <= 0) {
        return -1;
    }
    for (i = 0; i < g_run_count; i++) {
        if (g_run_ids[i] == run_id) {
            return i;
        }
    }
    return -1;
}

int Host_SaveActiveRunId(void) {
    return g_active_run;
}

void Host_SaveClearActiveRun(void) {
    g_active_run = 0;
}

void Host_SaveStartNewGame(void) {
    g_active_run = -1;
}

void Host_SaveSetActiveRun(int run_id) {
    if (run_id > 0) {
        g_active_run = run_id;
    }
}

int Host_SaveAllocRun(void) {
    int id = max_run_id_on_disk() + 1;
    char rdir[1200];
    run_dir_path(id, rdir, sizeof(rdir));
    if (!SDL_CreateDirectory(rdir)) {
        return 0;
    }
    return id;
}

int Host_SaveEnsureActiveRun(void) {
    if (g_active_run > 0) {
        return g_active_run;
    }
    if (g_active_run == -1) {
        int id = Host_SaveAllocRun();
        if (id > 0) {
            g_active_run = id;
        }
        return id;
    }
    return 0;
}

void Host_SaveAchPath(int run_id, char *out, size_t out_sz) {
    char rdir[1200];
    run_dir_path(run_id, rdir, sizeof(rdir));
    snprintf(out, out_sz, "%s/achievements.txt", rdir);
}

int Host_SaveGetSlotMeta(int run_id, int slot_idx, AcSaveSlotMeta *out) {
    char path[1400];
    SDL_PathInfo info;
    uint8_t hdr[0x230];
    FILE *fp;

    if (!out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (!slot_file_path(run_id, slot_idx, path, sizeof(path))) {
        return 0;
    }
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size != AC_SAVE_PAYLOAD_SIZE) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    if (hdr[0] != 'S' || hdr[1] != 'C') {
        return 0;
    }
    out->occupied = 1;
    memcpy(out->title, hdr + 0x204, sizeof(out->title));
    out->sorties = rd_le16s(hdr + 0x228);
    out->credits = (int32_t)rd_le32(hdr + 0x22C);
    out->mtime = (int64_t)(info.modify_time / 1000000000LL);
    return 1;
}

int Host_SaveBestLoadRow(int run_id) {
    int slot, best = 1;
    int64_t best_mtime = -1;
    AcSaveSlotMeta meta;
    for (slot = 0; slot <= AC_SAVE_MAX_MANUAL_SLOTS; slot++) {
        if (Host_SaveGetSlotMeta(run_id, slot, &meta) && meta.occupied) {
            if (meta.mtime >= best_mtime) {
                best_mtime = meta.mtime;
                best = slot;
            }
        }
    }
    return best;
}

int Host_SaveBestSaveRow(int run_id) {
    int slot, best = 1;
    int64_t best_mtime = -1;
    AcSaveSlotMeta meta;
    for (slot = 1; slot <= AC_SAVE_MAX_MANUAL_SLOTS; slot++) {
        if (Host_SaveGetSlotMeta(run_id, slot, &meta) && meta.occupied) {
            if (meta.mtime >= best_mtime) {
                best_mtime = meta.mtime;
                best = slot;
            }
        }
    }
    return best;
}

int Host_SaveFirstSlot(int run_id) {
    AcSaveSlotMeta meta;
    int slot;

    if (run_id <= 0) {
        return -1;
    }
    if (Host_SaveGetSlotMeta(run_id, 1, &meta) && meta.occupied) {
        return 1;
    }
    if (Host_SaveGetSlotMeta(run_id, AC_SAVE_SLOT_AUTO, &meta) && meta.occupied) {
        return AC_SAVE_SLOT_AUTO;
    }
    for (slot = 2; slot <= AC_SAVE_MAX_MANUAL_SLOTS; slot++) {
        if (Host_SaveGetSlotMeta(run_id, slot, &meta) && meta.occupied) {
            return slot;
        }
    }
    return -1;
}

int Host_SaveReadSlot(int run_id, int slot_idx, void *buf, int len) {
    char path[1400];
    FILE *fp;
    size_t got;

    if (!buf || len != AC_SAVE_PAYLOAD_SIZE) {
        return 0;
    }
    if (!slot_file_path(run_id, slot_idx, path, sizeof(path))) {
        return 0;
    }
    if (!is_valid_save_file(path)) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    got = fread(buf, 1, (size_t)len, fp);
    fclose(fp);
    return got == (size_t)len ? 1 : 0;
}

int Host_SaveWriteSlot(int run_id, int slot_idx, const void *buf, int len) {
    char rdir[1200];
    char path[1400];

    if (run_id <= 0 || !buf || len != AC_SAVE_PAYLOAD_SIZE) {
        return 0;
    }
    run_dir_path(run_id, rdir, sizeof(rdir));
    SDL_CreateDirectory(rdir);
    if (!slot_file_path(run_id, slot_idx, path, sizeof(path))) {
        return 0;
    }
    return write_atomic_file(path, buf, (size_t)len);
}

int Host_SaveDeleteSlot(int run_id, int slot_idx) {
    char path[1400];

    if (!slot_file_path(run_id, slot_idx, path, sizeof(path))) {
        return 0;
    }
    if (remove(path) != 0) {
        return 0;
    }
    {
        char mod_path[1400];
        if (Host_SaveModStatePath(run_id, slot_idx, mod_path, sizeof(mod_path))) {
            remove(mod_path);
        }
    }
    if (!run_has_any_save(run_id)) {
        char rdir[1200];
        char meta_path[1400];
        run_dir_path(run_id, rdir, sizeof(rdir));
        snprintf(meta_path, sizeof(meta_path), "%s/achievements.txt", rdir);
        remove(meta_path);
        snprintf(meta_path, sizeof(meta_path), "%s/meta.ini", rdir);
        remove(meta_path);
        SDL_RemovePath(rdir);
        if (g_active_run == run_id) {
            g_active_run = -1;
        }
    }
    return 1;
}
