#include <SDL3/SDL.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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

static const char *card_base_dir(void) {
    if (!g_card_base_ready) {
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

void *Host_CardFirstFile(const char *pattern, void *dir_out) {
    int slot = 0;
    const char *pat = NULL;
    char slot_dir[1100];
    DIR *dp;
    struct dirent *de;
    int order[AC_CARD_MAX_FILES];
    char sorted_names[AC_CARD_MAX_FILES][20];
    int32_t sorted_sizes[AC_CARD_MAX_FILES];
    int i;

    g_list_count = 0;
    g_list_pos = 0;
    if (!dir_out || parse_card_path(pattern, &slot, &pat) != 0) {
        return NULL;
    }
    ensure_slot_dir(slot, slot_dir, sizeof(slot_dir));
    dp = opendir(slot_dir);
    if (!dp) {
        return NULL;
    }
    while ((de = readdir(dp)) != NULL && g_list_count < AC_CARD_MAX_FILES) {
        char full[1300];
        struct stat st;
        if (de->d_name[0] == '.') {
            continue;
        }
        if (strlen(de->d_name) >= 20) {
            continue;
        }
        if (!glob_match(pat, de->d_name)) {
            continue;
        }
        snprintf(full, sizeof(full), "%s/%s", slot_dir, de->d_name);
        if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) {
            continue;
        }
        strncpy(g_list_names[g_list_count], de->d_name, 19);
        g_list_names[g_list_count][19] = '\0';
        g_list_sizes[g_list_count] = (st.st_size <= 0)
            ? 8192
            : (int32_t)(((st.st_size + 8191) / 8192) * 8192);
        order[g_list_count] = g_list_count;
        g_list_count++;
    }
    closedir(dp);

    if (g_list_count == 0) {
        return NULL;
    }
    qsort(order, (size_t)g_list_count, sizeof(order[0]), cmp_entry_idx);
    for (i = 0; i < g_list_count; i++) {
        memcpy(sorted_names[i], g_list_names[order[i]], 20);
        sorted_sizes[i] = g_list_sizes[order[i]];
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
