#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define test_mkdir(p) _mkdir(p)
#define test_rmdir(p) _rmdir(p)
#define test_pid() _getpid()
#else
#include <unistd.h>
#define test_mkdir(p) mkdir((p), 0700)
#define test_rmdir(p) rmdir(p)
#define test_pid() ((int)getpid())
#endif

#include "host/disc_fs.h"

static int g_failures;

#define CHECK(cond, ...)                                            \
    do {                                                            \
        if (!(cond)) {                                              \
            g_failures++;                                           \
            printf("FAIL: ");                                       \
            printf(__VA_ARGS__);                                    \
            printf("\n");                                           \
        }                                                           \
    } while (0)

static void test_synthetic(void) {
    char dir[512];
    char p[768];
    const char *base = getenv("TEMP");
    unsigned char f1_data[3000];
    unsigned char xa_data[2336 * 2];
    unsigned char body[2336];
    int i, id, lba, size, sectors;
    FILE *fp;

    if (!base || !base[0]) {
        base = getenv("TMP");
    }
    if (!base || !base[0]) {
        base = "/tmp";
    }
    snprintf(dir, sizeof(dir), "%s/ac_disc_fs_test_%d", base, test_pid());
    test_mkdir(dir);
    CHECK(dir[0] != '\0', "temp dir setup failed");
    snprintf(p, sizeof(p), "%s/disc", dir);
    test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir);
    test_mkdir(p);

    for (i = 0; i < (int)sizeof(f1_data); i++) {
        f1_data[i] = (unsigned char)((i * 37 + 13) & 0xFF);
    }
    for (i = 0; i < (int)sizeof(xa_data); i++) {
        xa_data[i] = (unsigned char)((i * 19 + 5) & 0xFF);
    }

    snprintf(p, sizeof(p), "%s/disc/GG/TEST.T", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write synthetic TEST.T");
    if (fp) {
        fwrite(f1_data, 1, sizeof(f1_data), fp);
        fclose(fp);
    }

    snprintf(p, sizeof(p), "%s/disc/GG/SND.XA", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write synthetic SND.XA");
    if (fp) {
        fwrite(xa_data, 1, sizeof(xa_data), fp);
        fclose(fp);
    }

    snprintf(p, sizeof(p), "%s/disc_index.txt", dir);
    fp = fopen(p, "w");
    CHECK(fp != NULL, "write synthetic disc_index.txt");
    if (fp) {
        fprintf(fp, "# game=ac1\n");
        fprintf(fp, "100 2 3000 f1 0000000000000000000000000000000000000000 GG/TEST.T\n");
        fprintf(fp, "200 2 4096 xa 0000000000000000000000000000000000000000 GG/SND.XA\n");
        fclose(fp);
    }

    CHECK(Host_PakOpenDir(dir) == 2, "Host_PakOpenDir returned expected count");

    /* Path normalization: leading slash, backslashes, lowercase, version ;1 */
    id = Host_PakFind("\\gg\\test.t;1", &lba, &size);
    CHECK(id == 0 && lba == 100 && size == 3000, "Host_PakFind TEST.T id=%d lba=%d size=%d", id, lba, size);
    CHECK(Host_PakFind("\\GG\\MISSING.T;1", NULL, NULL) == -1, "Host_PakFind missing file");

    /* LBA lookup */
    CHECK(Host_PakFileAt(99, &sectors) == -1, "Host_PakFileAt before range");
    CHECK(Host_PakFileAt(101, &sectors) == 0 && sectors == 2, "Host_PakFileAt TEST.T sector 1");
    CHECK(Host_PakFileAt(102, &sectors) == -1, "Host_PakFileAt gap");
    CHECK(Host_PakFileAt(200, &sectors) == 1 && sectors == 2, "Host_PakFileAt SND.XA sector 0");
    CHECK(Host_PakFileAt(202, &sectors) == -1, "Host_PakFileAt after range");

    /* Form 1 sector 0: 8 zero subheader bytes + 2048 payload + 280 zero tail */
    CHECK(Host_PakSector(100, body) == 0, "Host_PakSector TEST.T[0]");
    CHECK(body[0] == 0 && body[7] == 0, "Form 1 subheader zeroed");
    CHECK(memcmp(body + 8, f1_data, 2048) == 0, "Form 1 sector 0 payload matches");
    CHECK(body[2056] == 0 && body[2335] == 0, "Form 1 tail zeroed");

    /* Form 1 partial final sector: remaining 952 bytes + zero padded */
    CHECK(Host_PakSector(101, body) == 0, "Host_PakSector TEST.T[1]");
    CHECK(memcmp(body + 8, f1_data + 2048, 952) == 0, "Form 1 sector 1 payload matches");
    CHECK(body[8 + 952] == 0 && body[2055] == 0, "Form 1 partial sector zero padded");

    /* XA raw 2336-byte sector read */
    CHECK(Host_PakSector(201, body) == 1, "Host_PakSector SND.XA[1]");
    CHECK(memcmp(body, xa_data + 2336, 2336) == 0, "XA sector 1 raw bytes match");

    CHECK(Host_PakSector(999, body) == -1, "Host_PakSector out of range");

    Host_PakClose();

    snprintf(p, sizeof(p), "%s/disc/GG/TEST.T", dir);
    remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/SND.XA", dir);
    remove(p);
    snprintf(p, sizeof(p), "%s/disc_index.txt", dir);
    remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir);
    test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc", dir);
    test_rmdir(p);
    test_rmdir(dir);

    printf("disc_fs synthetic tests: done\n");
}

static void test_assets(const char *assets_dir) {
    unsigned char body[2336];
    int fdat_lba = 0, fdat_size = 0, rtim_lba = 0, rtim_size = 0;
    int xa_lba = 0, xa_size = 0;
    uint16_t count, start_sec, end_sec;
    int nsecs, i;
    char ref_path[1024];
    FILE *fp;
    unsigned char *ref_buf;
    long ref_len;

    CHECK(Host_PakOpenDir(assets_dir) > 0, "Host_PakOpenDir(%s) failed", assets_dir);
    CHECK(Host_PakFind("\\GG\\COM\\FDAT.T;1", &fdat_lba, &fdat_size) >= 0, "find FDAT.T");
    CHECK(Host_PakFind("\\GG\\COM\\RTIM.T;1", &rtim_lba, &rtim_size) >= 0, "find RTIM.T");
    CHECK(Host_PakSector(fdat_lba, body) >= 0, "read FDAT.T sector 0");

    count = (uint16_t)(body[8] | (body[9] << 8));
    CHECK(count > 201, "FDAT.T entry count=%u", count);
    start_sec = (uint16_t)(body[8 + 2 + 201 * 2] | (body[8 + 2 + 201 * 2 + 1] << 8));
    end_sec = (uint16_t)(body[8 + 2 + 202 * 2] | (body[8 + 2 + 202 * 2 + 1] << 8));
    nsecs = (int)(end_sec - start_sec);
    CHECK(nsecs > 0, "FDAT_201 sectors=%d", nsecs);

    snprintf(ref_path, sizeof(ref_path), "%s/fdat/FDAT_201.BIN", assets_dir);
    fp = fopen(ref_path, "rb");
    CHECK(fp != NULL, "open %s", ref_path);
    if (fp) {
        fseek(fp, 0, SEEK_END);
        ref_len = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        CHECK(ref_len == (long)nsecs * 2048L, "FDAT_201 len=%ld want=%ld", ref_len, (long)nsecs * 2048L);
        ref_buf = (unsigned char *)malloc((size_t)ref_len);
        CHECK(ref_buf != NULL && fread(ref_buf, 1, (size_t)ref_len, fp) == (size_t)ref_len, "read FDAT_201.BIN");
        fclose(fp);
        if (ref_buf) {
            for (i = 0; i < nsecs; i++) {
                CHECK(Host_PakSector(fdat_lba + start_sec + i, body) >= 0, "read FDAT_201 sector %d", i);
                if (memcmp(body + 8, ref_buf + i * 2048, 2048) != 0) {
                    CHECK(0, "FDAT_201 sector %d mismatch", i);
                    break;
                }
            }
            free(ref_buf);
        }
    }

    if (Host_PakFind("\\GG\\BGM\\BGM00.XA;1", &xa_lba, &xa_size) >= 0) {
        CHECK(Host_PakSector(xa_lba, body) >= 0, "read BGM00.XA sector 0");
    } else if (Host_PakFind("\\GG\\STR\\ACOPA.STR;1", &xa_lba, &xa_size) >= 0) {
        CHECK(Host_PakSector(xa_lba, body) >= 0, "read ACOPA.STR sector 0");
    } else {
        CHECK(0, "no XA/STR file found in %s", assets_dir);
    }

    Host_PakClose();
    printf("disc_fs assets tests (%s): done\n", assets_dir);
}

typedef struct {
    int closed;
    unsigned char f1_sec[2048];
    unsigned char xa_sec[2336];
} MockDisc;

static void *mock_open(const char *image_path, char *err_buf, size_t err_buf_len) {
    MockDisc *m;
    int i;
    (void)err_buf;
    (void)err_buf_len;
    if (!image_path || strcmp(image_path, "mock.chd") != 0) {
        return NULL;
    }
    m = (MockDisc *)calloc(1, sizeof(*m));
    if (!m) {
        return NULL;
    }
    for (i = 0; i < 2048; i++) m->f1_sec[i] = (unsigned char)((i * 13 + 7) & 0xFF);
    for (i = 0; i < 2336; i++) m->xa_sec[i] = (unsigned char)((i * 29 + 1) & 0xFF);
    return m;
}

static void mock_close(void *handle) {
    free(handle);
}

static int mock_file_count(const void *handle) {
    (void)handle;
    return 2;
}

static int mock_get_file(
    const void *handle,
    int index,
    int *lba_out,
    int *sectors_out,
    int *size_out,
    int *is_xa_out,
    char *path_buf,
    size_t path_buf_len
) {
    (void)handle;
    if (index == 0) {
        *lba_out = 500;
        *sectors_out = 1;
        *size_out = 2048;
        *is_xa_out = 1;
        snprintf(path_buf, path_buf_len, "GG/BGM/BGM00.XA");
        return 0;
    }
    if (index == 1) {
        *lba_out = 100;
        *sectors_out = 1;
        *size_out = 2048;
        *is_xa_out = 0;
        snprintf(path_buf, path_buf_len, "SLUS_013.23");
        return 0;
    }
    return -1;
}

static int mock_read_sector(void *handle, int lba, int is_xa, unsigned char *body_2336) {
    MockDisc *m = (MockDisc *)handle;
    if (is_xa && lba == 500) {
        memcpy(body_2336, m->xa_sec, 2336);
        return 0;
    }
    if (!is_xa && lba == 100) {
        memset(body_2336, 0, 2336);
        memcpy(body_2336 + 8, m->f1_sec, 2048);
        return 0;
    }
    return -1;
}

static void test_direct_image_ops(void) {
    static const HostPakImageOps ops = {
        mock_open, mock_close, mock_file_count, mock_get_file, mock_read_sector
    };
    unsigned char body[2336];
    int lba = 0, size = 0, sectors = 0;
    int i;

    Host_PakRegisterImageOps(&ops);
    CHECK(Host_PakOpenImage("mock.chd") == 2, "Host_PakOpenImage mock count");
    CHECK(Host_PakFind("\\slus_013.23;1", &lba, &size) == 0 && lba == 100 && size == 2048,
          "Host_PakFind direct sorted F1");
    CHECK(Host_PakFileAt(500, &sectors) == 1 && sectors == 1, "Host_PakFileAt direct XA");
    CHECK(Host_PakSector(100, body) == 0, "Host_PakSector direct F1");
    for (i = 0; i < 2048; i++) {
        if (body[8 + i] != (unsigned char)((i * 13 + 7) & 0xFF)) {
            CHECK(0, "direct F1 byte mismatch at %d", i);
            break;
        }
    }
    CHECK(Host_PakSector(500, body) == 1, "Host_PakSector direct XA");
    for (i = 0; i < 2336; i++) {
        if (body[i] != (unsigned char)((i * 29 + 1) & 0xFF)) {
            CHECK(0, "direct XA byte mismatch at %d", i);
            break;
        }
    }
    Host_PakClose();
    Host_PakRegisterImageOps(NULL);
    printf("disc_fs direct image tests: done\n");
}

int main(int argc, char **argv) {
    const char *assets_dir = NULL;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            assets_dir = argv[++i];
        }
    }
    test_synthetic();
    test_direct_image_ops();
    if (assets_dir) {
        test_assets(assets_dir);
    }
    printf(g_failures ? "disc_fs_test: %d FAILED\n" : "disc_fs_test: all passed\n", g_failures);
    return g_failures ? 1 : 0;
}
