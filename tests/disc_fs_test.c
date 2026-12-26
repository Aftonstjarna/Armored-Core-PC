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

static void test_voice_overlay_and_xa_durations(void) {
    char dir[512];
    char p[768];
    const char *base = getenv("TEMP");
    unsigned char sec[2336];
    unsigned char body[2336];
    unsigned short xa_table[21][18];
    int i, talk_id, adj_id, str_id, sectors;
    FILE *fp;

    if (!base || !base[0]) base = getenv("TMP");
    if (!base || !base[0]) base = "/tmp";
    snprintf(dir, sizeof(dir), "%s/ac_disc_fs_ovl_%d", base, test_pid());
    test_mkdir(dir);
    snprintf(p, sizeof(p), "%s/disc", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/BGM", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/STR", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/BGM", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/STR", dir); test_mkdir(p);

    /* Base USA TALK00.XA: 2 sectors filled with 0x11; adjacent TALK01.XA: 1 sector filled with 0x22. */
    snprintf(p, sizeof(p), "%s/disc/GG/BGM/TALK00.XA", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write base TALK00.XA");
    if (fp) {
        memset(sec, 0x11, sizeof(sec));
        sec[1] = 0; sec[2] = 0x44;
        for (i = 0; i < 2; i++) fwrite(sec, 1, sizeof(sec), fp);
        fclose(fp);
    }
    snprintf(p, sizeof(p), "%s/disc/GG/BGM/TALK01.XA", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write base TALK01.XA");
    if (fp) {
        memset(sec, 0x22, sizeof(sec));
        sec[1] = 0; sec[2] = 0x44;
        fwrite(sec, 1, sizeof(sec), fp);
        fclose(fp);
    }
    snprintf(p, sizeof(p), "%s/disc/GG/STR/ACED1.STR", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write base ACED1.STR");
    if (fp) {
        memset(sec, 0x33, sizeof(sec));
        fwrite(sec, 1, sizeof(sec), fp);
        fclose(fp);
    }

    /* Overlay JP TALK00.XA: 40 sectors (> USA 2 sectors!), ch 0 EOF at sector 35, ch 1 last audio at 20. */
    snprintf(p, sizeof(p), "%s/undub/GG/BGM/TALK00.XA", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write overlay TALK00.XA");
    if (fp) {
        for (i = 0; i < 40; i++) {
            memset(sec, 0xAA, sizeof(sec));
            sec[0] = 1;
            if (i <= 35 && (i % 2 == 0)) {
                sec[1] = 0;
                sec[2] = (i == 34) ? (unsigned char)(0x44 | 0x80) : 0x44;
            } else if (i == 35) {
                sec[1] = 0;
                sec[2] = (unsigned char)(0x44 | 0x80);
            } else if (i <= 20) {
                sec[1] = 1;
                sec[2] = 0x44;
            } else {
                sec[1] = 2;
                sec[2] = 0x00; /* non-audio padding */
            }
            sec[8] = (unsigned char)(i & 0xFF);
            fwrite(sec, 1, sizeof(sec), fp);
        }
        fclose(fp);
    }
    snprintf(p, sizeof(p), "%s/undub/GG/STR/ACED1.STR", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write overlay ACED1.STR");
    if (fp) {
        for (i = 0; i < 3; i++) {
            memset(sec, 0xDD, sizeof(sec));
            sec[8] = (unsigned char)(0x50 + i);
            fwrite(sec, 1, sizeof(sec), fp);
        }
        fclose(fp);
    }

    snprintf(p, sizeof(p), "%s/disc_index.txt", dir);
    fp = fopen(p, "w");
    CHECK(fp != NULL, "write overlay disc_index.txt");
    if (fp) {
        fprintf(fp, "100 2 4096 xa 0000000000000000000000000000000000000000 GG/BGM/TALK00.XA\n");
        fprintf(fp, "102 1 2048 xa 0000000000000000000000000000000000000000 GG/BGM/TALK01.XA\n");
        fprintf(fp, "200 1 2048 xa 0000000000000000000000000000000000000000 GG/STR/ACED1.STR\n");
        fclose(fp);
    }

    memset(xa_table, 0, sizeof(xa_table));
    /* Row 3 (TALK00.XA): top flag bits 0xE000, USA short duration 0x0002; loc words at [16..17]. */
    xa_table[3][0] = 0xE002u;
    xa_table[3][1] = 0xE001u;
    xa_table[3][2] = 0x0000u; /* unused channel must stay 0 */
    xa_table[3][16] = 0x1234u;
    xa_table[3][17] = 0x5678u;

    CHECK(Host_PakOpenDir(dir) == 3, "open overlay test dir");
    talk_id = Host_PakFind("\\GG\\BGM\\TALK00.XA;1", NULL, NULL);
    adj_id = Host_PakFind("\\GG\\BGM\\TALK01.XA;1", NULL, NULL);
    str_id = Host_PakFind("\\GG\\STR\\ACED1.STR;1", NULL, NULL);
    CHECK(talk_id >= 0 && adj_id >= 0 && str_id >= 0, "find overlay test files");

    Host_PakBindXaTable(xa_table);
    snprintf(p, sizeof(p), "%s/undub", dir);
    Host_PakSetOverlayDir(p);
    CHECK(Host_PakHasVoicePack() == 1, "voice pack detected");

    /* Voice lang 0 (English): returns base USA sectors and durations. */
    Host_PakSetVoiceLang(0);
    CHECK(Host_PakFileSectors(talk_id) == 2, "EN TALK00 sectors == 2");
    CHECK(Host_PakFileSector(talk_id, 0, body) == talk_id && body[0] == 0x11, "EN TALK00 reads base");
    CHECK(Host_PakFileSector(talk_id, 2, body) == -1, "EN TALK00 stops at EOF");
    CHECK(xa_table[3][0] == 0xE002u && xa_table[3][1] == 0xE001u, "EN durations untouched");

    /* Voice lang 1 (Japanese): returns overlay sectors, prevents LBA bleed into TALK01.XA, patches durations. */
    Host_PakSetVoiceLang(1);
    CHECK(Host_PakFileSectors(talk_id) == 40, "JP TALK00 sectors == 40");
    CHECK(Host_PakFileAt(100, &sectors) == talk_id && sectors == 40, "Host_PakFileAt reports overlay sectors");
    CHECK(Host_PakFileSector(talk_id, 2, body) == talk_id && body[0] == 1 && body[3] == 0xAA && body[8] == 2,
          "JP TALK00 sector 2 reads overlay instead of TALK01.XA");
    CHECK(Host_PakFileSector(talk_id, 39, body) == talk_id && body[8] == 39, "JP TALK00 sector 39 valid");
    CHECK(Host_PakFileSector(talk_id, 40, body) == -1, "JP TALK00 sector 40 EOF");
    CHECK(Host_PakFileSector(adj_id, 0, body) == adj_id && body[0] == 0x22, "TALK01.XA unaffected");
    CHECK(Host_PakFileSectors(str_id) == 3, "JP ACED1.STR sectors == 3");
    CHECK(Host_PakFileSector(str_id, 2, body) == str_id && body[0] == 0xDD && body[8] == 0x52,
          "JP ACED1.STR sector 2 reads overlay");

    /* ch0: end_sec=35 => (35+14)/15 + 3 = 6; ch1: end_sec=19 => (19+14)/15 + 3 = 5. */
    CHECK(xa_table[3][0] == 0xE006u, "JP ch0 duration patched (got 0x%04X)", xa_table[3][0]);
    CHECK(xa_table[3][1] == 0xE005u, "JP ch1 duration patched (got 0x%04X)", xa_table[3][1]);
    CHECK(xa_table[3][2] == 0x0000u, "JP unused ch2 stays 0");
    CHECK(xa_table[3][16] == 0x1234u && xa_table[3][17] == 0x5678u, "CdlLOC words [16..17] untouched");

    /* Simulate soft-reset rebinding while JP durations are active: must not corrupt USA snapshot. */
    Host_PakBindXaTable(xa_table);
    Host_PakSetVoiceLang(0);
    CHECK(xa_table[3][0] == 0xE002u && xa_table[3][1] == 0xE001u,
          "restored USA durations after soft-reset rebind (got 0x%04X 0x%04X)", xa_table[3][0], xa_table[3][1]);

    Host_PakSetOverlayDir(NULL);
    CHECK(Host_PakHasVoicePack() == 0, "clearing overlay clears voice pack flag");
    Host_PakClose();

    snprintf(p, sizeof(p), "%s/disc/GG/BGM/TALK00.XA", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/BGM/TALK01.XA", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/STR/ACED1.STR", dir); remove(p);
    snprintf(p, sizeof(p), "%s/undub/GG/BGM/TALK00.XA", dir); remove(p);
    snprintf(p, sizeof(p), "%s/undub/GG/STR/ACED1.STR", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc_index.txt", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/BGM", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/STR", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/BGM", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/STR", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub", dir); test_rmdir(p);
    test_rmdir(dir);

    printf("disc_fs voice overlay tests: done\n");
}

static void test_fdat_overlay_mount(void) {
    char dir[512];
    char p[768];
    const char *base = getenv("TEMP");
    unsigned char sec[2048];
    unsigned char body[2336];
    unsigned char loc[4];
    int size = 3 * 2048;
    unsigned short tbl[3];
    int i, fdat_id, rtim_id, sectors;
    FILE *fp;

    if (!base || !base[0]) base = getenv("TMP");
    if (!base || !base[0]) base = "/tmp";
    snprintf(dir, sizeof(dir), "%s/ac_disc_fs_fdat_%d", base, test_pid());
    test_mkdir(dir);
    snprintf(p, sizeof(p), "%s/disc", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/COM", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/COM", dir); test_mkdir(p);

    /* Base USA GG/COM/FDAT.T: 3 sectors, 2 entries: [1, 2, 3]. */
    snprintf(p, sizeof(p), "%s/disc/GG/COM/FDAT.T", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write base FDAT.T");
    if (fp) {
        memset(sec, 0, sizeof(sec));
        sec[0] = 2; sec[2] = 1; sec[4] = 2; sec[6] = 3;
        fwrite(sec, 1, sizeof(sec), fp);
        for (i = 1; i < 3; i++) {
            memset(sec, (unsigned char)(0x10 + i), sizeof(sec));
            fwrite(sec, 1, sizeof(sec), fp);
        }
        fclose(fp);
    }
    /* Adjacent USA GG/COM/RTIM.T: 1 sector filled with 0x77. */
    snprintf(p, sizeof(p), "%s/disc/GG/COM/RTIM.T", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write base RTIM.T");
    if (fp) {
        memset(sec, 0x77, sizeof(sec));
        fwrite(sec, 1, sizeof(sec), fp);
        fclose(fp);
    }
    /* Overlay JP GG/COM/FDAT.T: 5 sectors (> USA 3), 2 entries: [1, 3, 5]. */
    snprintf(p, sizeof(p), "%s/undub/GG/COM/FDAT.T", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write overlay FDAT.T");
    if (fp) {
        memset(sec, 0, sizeof(sec));
        sec[0] = 2; sec[2] = 1; sec[4] = 3; sec[6] = 5;
        fwrite(sec, 1, sizeof(sec), fp);
        for (i = 1; i < 5; i++) {
            memset(sec, (unsigned char)(0xA0 + i), sizeof(sec));
            fwrite(sec, 1, sizeof(sec), fp);
        }
        fclose(fp);
    }

    snprintf(p, sizeof(p), "%s/disc_index.txt", dir);
    fp = fopen(p, "w");
    CHECK(fp != NULL, "write fdat overlay disc_index.txt");
    if (fp) {
        fprintf(fp, "100 3 6144 f1 0000000000000000000000000000000000000000 GG/COM/FDAT.T\n");
        fprintf(fp, "103 1 2048 f1 0000000000000000000000000000000000000000 GG/COM/RTIM.T\n");
        fclose(fp);
    }

    /* Initial USA mount: LBA 100 => MSF 00:03:25 (BCD 0x00,0x03,0x25,0x00). */
    loc[0] = 0x00; loc[1] = 0x03; loc[2] = 0x25; loc[3] = 0x00;
    tbl[0] = 1; tbl[1] = 2; tbl[2] = 3;

    CHECK(Host_PakOpenDir(dir) == 2, "open fdat overlay test dir");
    fdat_id = Host_PakFind("\\GG\\COM\\FDAT.T;1", NULL, NULL);
    rtim_id = Host_PakFind("\\GG\\COM\\RTIM.T;1", NULL, NULL);
    CHECK(fdat_id >= 0 && rtim_id >= 0, "find FDAT.T and RTIM.T");

    Host_PakBindFdatMount(loc, &size, tbl, 2);
    snprintf(p, sizeof(p), "%s/undub", dir);
    Host_PakSetOverlayDir(p);
    CHECK(Host_PakHasVoicePack() == 1, "FDAT.T-only overlay detected");

    Host_PakSetVoiceLang(0);
    CHECK(loc[0] == 0x00 && loc[1] == 0x03 && loc[2] == 0x25 && size == 6144 && tbl[1] == 2 && tbl[2] == 3,
          "EN FDAT mount intact");
    CHECK(Host_PakSector(101, body) == fdat_id && body[8] == 0x11, "EN FDAT sector 1 reads base");

    Host_PakSetVoiceLang(1);
    /* Virtual LBA 260000 => +150 = 260150 => 57m 48s 50f => BCD 0x57,0x48,0x50,0x00. */
    CHECK(loc[0] == 0x57 && loc[1] == 0x48 && loc[2] == 0x50 && loc[3] == 0x00,
          "JP FDAT loc switched to virtual LBA 260000 (got %02X:%02X:%02X)", loc[0], loc[1], loc[2]);
    CHECK(size == 5 * 2048, "JP FDAT size == 5 * 2048 (got %d)", size);
    CHECK(tbl[0] == 1 && tbl[1] == 3 && tbl[2] == 5, "JP FDAT table updated (%u,%u,%u)", tbl[0], tbl[1], tbl[2]);
    CHECK(Host_PakFileAt(260000 + 4, &sectors) == fdat_id && sectors == 5, "Host_PakFileAt virtual FDAT");
    CHECK(Host_PakSector(260000 + 4, body) == fdat_id && body[8] == 0xA4,
          "JP FDAT sector 4 reads overlay without bleeding into RTIM.T");
    CHECK(Host_PakSector(103, body) == rtim_id && body[8] == 0x77, "adjacent RTIM.T untouched");

    /* Soft-reset rebind while JP active must not overwrite USA snapshot. */
    Host_PakBindFdatMount(loc, &size, tbl, 2);
    Host_PakSetVoiceLang(0);
    CHECK(loc[0] == 0x00 && loc[1] == 0x03 && loc[2] == 0x25 && size == 6144 && tbl[1] == 2 && tbl[2] == 3,
          "USA FDAT mount restored after rebind");

    Host_PakSetOverlayDir(NULL);
    Host_PakClose();

    snprintf(p, sizeof(p), "%s/disc/GG/COM/FDAT.T", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/COM/RTIM.T", dir); remove(p);
    snprintf(p, sizeof(p), "%s/undub/GG/COM/FDAT.T", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc_index.txt", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/COM", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG/COM", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub/GG", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/undub", dir); test_rmdir(p);
    test_rmdir(dir);

    printf("disc_fs fdat overlay tests: done\n");
}

static void test_jp_sub_pack(void) {
    char dir[512];
    char p[768];
    const char *base = getenv("TEMP");
    unsigned char buf[256];
    unsigned char tim[64];
    FILE *fp;
    int len;

    if (!base || !base[0]) base = getenv("TMP");
    if (!base || !base[0]) base = "/tmp";
    snprintf(dir, sizeof(dir), "%s/ac_disc_fs_jpsub_%d", base, test_pid());
    test_mkdir(dir);
    snprintf(p, sizeof(p), "%s/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", dir); test_mkdir(p);

    /* Write valid 3-block JP subtitle table (len 4, 6, 8). */
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_JP_SUB.BIN", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write JP sub table");
    if (fp) {
        const unsigned char hdr0[4] = { 4, 0, 0, 0 };
        const unsigned char hdr1[4] = { 6, 0, 0, 0 };
        const unsigned char hdr2[4] = { 8, 0, 0, 0 };
        const unsigned char b0[4] = { 0xA0, 0xA1, 0xA2, 0xA3 };
        const unsigned char b1[6] = { 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5 };
        const unsigned char b2[8] = { 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7 };
        fwrite(hdr0, 1, 4, fp); fwrite(b0, 1, 4, fp);
        fwrite(hdr1, 1, 4, fp); fwrite(b1, 1, 6, fp);
        fwrite(hdr2, 1, 4, fp); fwrite(b2, 1, 8, fp);
        fclose(fp);
    }

    /* Missing font TIM => pack must report unavailable. */
    Host_PakSetOverlayDir(dir);
    CHECK(Host_PakHasJpSubPack() == 0, "JP sub pack unavailable without font TIM");

    /* Write valid TIM (magic 0x10). */
    memset(tim, 0x55, sizeof(tim));
    tim[0] = 0x10; tim[1] = 0; tim[2] = 0; tim[3] = 0;
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_JP_FONT.TIM", dir);
    fp = fopen(p, "wb");
    CHECK(fp != NULL, "write JP font TIM");
    if (fp) {
        fwrite(tim, 1, sizeof(tim), fp);
        fclose(fp);
    }

    Host_PakSetOverlayDir(dir);
    CHECK(Host_PakHasJpSubPack() == 1, "JP sub pack detected with both files");
    len = Host_PakLoadJpSubFont(buf, sizeof(buf));
    CHECK(len == (int)sizeof(tim) && buf[0] == 0x10 && buf[10] == 0x55, "load valid JP font TIM");
    CHECK(Host_PakLoadJpSubFont(buf, 16) == 0, "reject too-small font buffer");

    CHECK(Host_PakLoadJpSubTable(0, buf, sizeof(buf)) == 4 && buf[0] == 0xA0 && buf[3] == 0xA3, "load JP sub table 0");
    CHECK(Host_PakLoadJpSubTable(1, buf, sizeof(buf)) == 6 && buf[0] == 0xB0 && buf[5] == 0xB5, "load JP sub table 1");
    CHECK(Host_PakLoadJpSubTable(2, buf, sizeof(buf)) == 8 && buf[0] == 0xC0 && buf[7] == 0xC7, "load JP sub table 2");
    CHECK(Host_PakLoadJpSubTable(-1, buf, sizeof(buf)) == 0, "reject negative diff_idx");
    CHECK(Host_PakLoadJpSubTable(3, buf, sizeof(buf)) == 0, "reject out-of-range diff_idx");

    /* Bad TIM magic rejected by loader. */
    tim[0] = 0x99;
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_JP_FONT.TIM", dir);
    fp = fopen(p, "wb");
    if (fp) { fwrite(tim, 1, sizeof(tim), fp); fclose(fp); }
    CHECK(Host_PakLoadJpSubFont(buf, sizeof(buf)) == 0, "reject invalid TIM magic");

    Host_PakSetOverlayDir(NULL);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_JP_SUB.BIN", dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_JP_FONT.TIM", dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", dir); test_rmdir(p);
    test_rmdir(dir);

    printf("disc_fs JP sub pack tests: done\n");
}

static void test_decoupled_voice_and_sub_overlays(void) {
    char root[512], vdir[640], sdir[640], p[768];
    const char *base = getenv("TEMP");
    unsigned char buf[128];
    unsigned char tim[64];
    unsigned char sec[2048];
    FILE *fp;

    if (!base || !base[0]) base = getenv("TMP");
    if (!base || !base[0]) base = "/tmp";
    snprintf(root, sizeof(root), "%s/ac_disc_fs_split_%d", base, test_pid());
    snprintf(vdir, sizeof(vdir), "%s/jp", root);
    snprintf(sdir, sizeof(sdir), "%s/es", root);
    test_mkdir(root);
    test_mkdir(vdir);
    snprintf(p, sizeof(p), "%s/GG", vdir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", vdir); test_mkdir(p);
    test_mkdir(sdir);
    snprintf(p, sizeof(p), "%s/GG", sdir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/COM", sdir); test_mkdir(p);

    /* Voice dir has only FDAT.T; sub dir has canonical FDAT_200_SUB.BIN + RTIM_100_FONT.TIM. */
    memset(sec, 0x33, sizeof(sec));
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", vdir);
    fp = fopen(p, "wb");
    if (fp) { fwrite(sec, 1, sizeof(sec), fp); fclose(fp); }

    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", sdir);
    fp = fopen(p, "wb");
    if (fp) {
        const unsigned char h0[4] = { 4, 0, 0, 0 };
        const unsigned char h1[4] = { 4, 0, 0, 0 };
        const unsigned char h2[4] = { 4, 0, 0, 0 };
        const unsigned char b0[4] = { 0x11, 0x22, 0x33, 0x44 };
        fwrite(h0, 1, 4, fp); fwrite(b0, 1, 4, fp);
        fwrite(h1, 1, 4, fp); fwrite(b0, 1, 4, fp);
        fwrite(h2, 1, 4, fp); fwrite(b0, 1, 4, fp);
        fclose(fp);
    }

    Host_PakSetVoiceOverlayDir(vdir);
    Host_PakSetSubOverlayDir(sdir);
    CHECK(strcmp(Host_PakGetVoiceOverlayDir(), vdir) == 0, "voice overlay root stored independently");
    CHECK(strcmp(Host_PakGetSubOverlayDir(), sdir) == 0, "sub overlay root stored independently");
    CHECK(Host_PakHasSubPack() == 1, "canonical FDAT_200_SUB.BIN detected without font");
    CHECK(Host_PakHasSubFont() == 0, "font absent reported accurately");
    CHECK(Host_PakHasJpSubPack() == 0, "JP sub pack still requires font TIM");
    CHECK(Host_PakLoadSubTable(0, buf, sizeof(buf)) == 4 && buf[0] == 0x11 && buf[3] == 0x44,
          "load canonical FDAT_200_SUB.BIN table 0");

    memset(tim, 0x66, sizeof(tim));
    tim[0] = 0x10; tim[1] = 0; tim[2] = 0; tim[3] = 0;
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_FONT.TIM", sdir);
    fp = fopen(p, "wb");
    if (fp) { fwrite(tim, 1, sizeof(tim), fp); fclose(fp); }

    Host_PakSetSubOverlayDir(sdir);
    CHECK(Host_PakHasSubFont() == 1, "canonical RTIM_100_FONT.TIM detected");
    CHECK(Host_PakLoadSubFont(buf, sizeof(buf)) == (int)sizeof(tim) && buf[10] == 0x66,
          "load canonical RTIM_100_FONT.TIM");

    Host_PakSetOverlayDir(NULL);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT.T", vdir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", vdir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", vdir); test_rmdir(p);
    test_rmdir(vdir);
    snprintf(p, sizeof(p), "%s/GG/COM/FDAT_200_SUB.BIN", sdir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM/RTIM_100_FONT.TIM", sdir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/COM", sdir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", sdir); test_rmdir(p);
    test_rmdir(sdir);
    test_rmdir(root);

    printf("disc_fs decoupled overlay tests: done\n");
}

static void test_fmv_and_ui_archive_overlays(void) {
    char dir[512], jp_dir[640], p[768];
    const char *base = getenv("TEMP");
    unsigned char sec[2336], f1_sec[2048], body[2336];
    unsigned char loc[4] = { 0x01, 0x02, 0x03, 0x00 };
    int size = 2048 * 3;
    unsigned short tbl[885];
    int i, acopa_id, mis_id, sectors = 0;
    FILE *fp;

    if (!base || !base[0]) base = getenv("TMP");
    if (!base || !base[0]) base = "/tmp";
    snprintf(dir, sizeof(dir), "%s/ac_disc_fs_ui_%d", base, test_pid());
    snprintf(jp_dir, sizeof(jp_dir), "%s/jp", dir);
    test_mkdir(dir);
    snprintf(p, sizeof(p), "%s/disc", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/STR", dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/MS", dir); test_mkdir(p);
    test_mkdir(jp_dir);
    snprintf(p, sizeof(p), "%s/GG", jp_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/STR", jp_dir); test_mkdir(p);
    snprintf(p, sizeof(p), "%s/GG/MS", jp_dir); test_mkdir(p);

    /* Base USA ACOPA.STR (1 sector of 0x22) and MIS.T (2 sectors of 0x33). */
    memset(sec, 0x22, sizeof(sec));
    snprintf(p, sizeof(p), "%s/disc/GG/STR/ACOPA.STR", dir);
    fp = fopen(p, "wb"); if (fp) { fwrite(sec, 1, sizeof(sec), fp); fclose(fp); }

    memset(f1_sec, 0x33, sizeof(f1_sec));
    snprintf(p, sizeof(p), "%s/disc/GG/MS/MIS.T", dir);
    fp = fopen(p, "wb"); if (fp) { fwrite(f1_sec, 1, sizeof(f1_sec), fp); fwrite(f1_sec, 1, sizeof(f1_sec), fp); fclose(fp); }

    /* Overlay JP ACOPA.STR (2 sectors of 0x99). */
    memset(sec, 0x99, sizeof(sec));
    snprintf(p, sizeof(p), "%s/GG/STR/ACOPA.STR", jp_dir);
    fp = fopen(p, "wb"); if (fp) { fwrite(sec, 1, sizeof(sec), fp); sec[8] = 0x9A; fwrite(sec, 1, sizeof(sec), fp); fclose(fp); }

    /* Overlay JP MIS.T: 864 entries (< USA 884 entries!), 3 sectors total. */
    memset(f1_sec, 0, sizeof(f1_sec));
    f1_sec[0] = (unsigned char)(864 & 0xFF);
    f1_sec[1] = (unsigned char)((864 >> 8) & 0xFF);
    for (i = 0; i <= 864; i++) {
        unsigned short v = (i == 864) ? 3 : 1;
        f1_sec[2 + i * 2] = (unsigned char)(v & 0xFF);
        f1_sec[2 + i * 2 + 1] = (unsigned char)((v >> 8) & 0xFF);
    }
    snprintf(p, sizeof(p), "%s/GG/MS/MIS.T", jp_dir);
    fp = fopen(p, "wb");
    if (fp) {
        fwrite(f1_sec, 1, sizeof(f1_sec), fp);
        memset(f1_sec, 0xC1, sizeof(f1_sec)); fwrite(f1_sec, 1, sizeof(f1_sec), fp);
        memset(f1_sec, 0xC2, sizeof(f1_sec)); fwrite(f1_sec, 1, sizeof(f1_sec), fp);
        fclose(fp);
    }

    snprintf(p, sizeof(p), "%s/disc_index.txt", dir);
    fp = fopen(p, "w");
    if (fp) {
        fprintf(fp, "100 1 2048 xa 0000000000000000000000000000000000000000 GG/STR/ACOPA.STR\n");
        fprintf(fp, "200 2 4096 f1 0000000000000000000000000000000000000000 GG/MS/MIS.T\n");
        fclose(fp);
    }

    for (i = 0; i <= 884; i++) tbl[i] = (unsigned short)(i < 884 ? 1 : 2);
    CHECK(Host_PakOpenDir(dir) == 2, "open fmv/ui test dir");
    acopa_id = Host_PakFind("\\GG\\STR\\ACOPA.STR;1", NULL, NULL);
    mis_id = Host_PakFind("\\GG\\MS\\MIS.T;1", NULL, NULL);
    CHECK(acopa_id >= 0 && mis_id >= 0, "find ACOPA.STR and MIS.T");

    Host_PakBindUiArchiveMount(2, "GG/MS/MIS.T", loc, &size, tbl, 884);
    Host_PakSetFmvOverlayDir(jp_dir);
    Host_PakSetUiOverlayDir(jp_dir);
    CHECK(Host_PakHasFmvPack() == 1, "FMV overlay pack detected");
    CHECK(Host_PakHasUiPack() == 1, "UI overlay pack detected");

    /* Independent FMV domain works even when voice_lang == 0. */
    Host_PakSetVoiceLang(0);
    CHECK(Host_PakFileSectors(acopa_id) == 2, "JP ACOPA.STR sectors == 2 with EN voice");
    CHECK(Host_PakFileSector(acopa_id, 1, body) == acopa_id && body[8] == 0x9A, "JP ACOPA.STR sector 1 reads overlay");

    /* MIS.T slot 2 mounted at virtual LBA 260000 + 2 * 32768 = 325536; trailing entries 865..884 padded to end=3. */
    CHECK(size == 3 * 2048, "JP MIS.T size == 3 * 2048 (got %d)", size);
    CHECK(tbl[864] == 3 && tbl[884] == 3, "JP MIS.T trailing entries padded to end sector");
    CHECK(Host_PakFileAt(325536 + 2, &sectors) == mis_id && sectors == 3, "Host_PakFileAt virtual MIS.T");
    CHECK(Host_PakSector(325536 + 2, body) == mis_id && body[8] == 0xC2, "JP MIS.T virtual sector 2 reads overlay");

    Host_PakSetFmvOverlayDir(NULL);
    Host_PakSetUiOverlayDir(NULL);
    CHECK(Host_PakFileSectors(acopa_id) == 1, "ACOPA.STR restored to USA");
    CHECK(loc[0] == 0x01 && loc[1] == 0x02 && loc[2] == 0x03 && size == 2048 * 3, "MIS.T mount restored to USA");

    Host_PakClose();
    snprintf(p, sizeof(p), "%s/disc/GG/STR/ACOPA.STR", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/MS/MIS.T", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc_index.txt", dir); remove(p);
    snprintf(p, sizeof(p), "%s/disc/GG/STR", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG/MS", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc/GG", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/disc", dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG/STR/ACOPA.STR", jp_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/MS/MIS.T", jp_dir); remove(p);
    snprintf(p, sizeof(p), "%s/GG/STR", jp_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG/MS", jp_dir); test_rmdir(p);
    snprintf(p, sizeof(p), "%s/GG", jp_dir); test_rmdir(p);
    test_rmdir(jp_dir);
    test_rmdir(dir);

    printf("disc_fs FMV and UI archive overlay tests: done\n");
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
    test_voice_overlay_and_xa_durations();
    test_fdat_overlay_mount();
    test_jp_sub_pack();
    test_decoupled_voice_and_sub_overlays();
    test_fmv_and_ui_archive_overlays();
    if (assets_dir) {
        test_assets(assets_dir);
    }
    printf(g_failures ? "disc_fs_test: %d FAILED\n" : "disc_fs_test: all passed\n", g_failures);
    return g_failures ? 1 : 0;
}
