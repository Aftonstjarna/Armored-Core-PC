#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "host/config.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/psyq_vblank.h"

/* Minimal host stubs for testing psyq/libcd.c timing in isolation. */
static unsigned long long g_vb;
static int g_vblank_calls;

void Host_VBlank(void) {
    g_vb++;
    g_vblank_calls++;
    Psyq_CdVBlank();
}

unsigned long long Host_VBlankCount(void) {
    return g_vb;
}

int Host_PakSector(int lba, unsigned char *body2336) {
    memset(body2336, 0, 2336);
    body2336[8] = (unsigned char)(lba & 0xFF);
    return 0;
}

int Host_PakFileSector(int file_id, int rel_sector, unsigned char *body2336) {
    (void)file_id;
    return Host_PakSector(rel_sector, body2336);
}

int Host_PakFileBaseLba(int file_id) {
    (void)file_id;
    return 0;
}

int Host_PakFind(const char *name, int *lba, int *size) {
    (void)name;
    (void)lba;
    (void)size;
    return -1;
}

int Host_PakFileAt(int lba, int *sectors) {
    (void)lba;
    if (sectors) *sectors = 0;
    return -1;
}

const char *Host_PakFilePath(int id) {
    (void)id;
    return NULL;
}

int Host_MoviesOn(void) { return 0; }
void Host_MusicOnXaStart(int bgm_idx, int channel) { (void)bgm_idx; (void)channel; }
void Host_MusicOnXaStop(void) {}
int Host_MusicShouldMuteOrig(void) { return 0; }
int Host_CutscenePlay(const char *stem, int lba) { (void)stem; (void)lba; return 0; }
void Host_CutsceneLogMovie(const char *stem, int lba, int replaced) { (void)stem; (void)lba; (void)replaced; }
int Host_SioPoll(int blocking) { (void)blocking; return 0; }
int Host_PadConnected(int port) { (void)port; return 0; }
unsigned short Host_PadButtons(int port) { (void)port; return 0xFFFFu; }
void DecDCToutCallback(void (*func)(void)) { (void)func; }
#ifdef AC_PIE
static unsigned char g_test_heap[1024];
unsigned char *Ps1_Heap = g_test_heap;
#else
unsigned char Ps1_Heap[1024];
#endif

/* Async CD state machine mirroring func_80015710 in games/ac1/src/main/1664.c. */
static int g_ev_phase;
static int g_ev_done;
static int g_ev_sectors;
static u_long g_read_buf[64 * 512];

static void async_cd_cb(void) {
    if (g_ev_phase == 0) {
        g_ev_phase = 1;
        CdRead(g_ev_sectors, g_read_buf, 0x80);
    } else {
        g_ev_phase = 2;
        g_ev_done = 1;
    }
}

static int g_fails;

static void check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        g_fails++;
    }
}

static void test_calc_helpers(void) {
    int s_inst = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_INSTANT, 0, 10000);
    int s_fast = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_FAST, 0, 10000);
    int s_med  = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_MEDIUM, 0, 10000);
    int s_ps1  = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_PS1, 0, 10000);

    int r_inst = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_INSTANT, 40);
    int r_fast = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_FAST, 40);
    int r_med  = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_MEDIUM, 40);
    int r_ps1  = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_PS1, 40);

    int d_near = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_PS1, 100, 105);
    int d_mid  = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_PS1, 100, 1000);
    int d_far  = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_PS1, 100, 50000);

    int r_small = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_PS1, 2);
    int r_large = Psyq_CdCalcReadVBlanks(AC_CD_SPEED_PS1, 100);

    check(s_inst == 0, "seek vblanks is 0 in instant mode");
    check(r_inst == 0, "read vblanks is 0 in instant mode");
    check(s_fast > 0 && s_fast <= s_med && s_med <= s_ps1,
          "seek vblanks monotonic across FAST <= MEDIUM <= PS1");
    check(r_fast > 0 && r_fast <= r_med && r_med <= r_ps1,
          "read vblanks monotonic across FAST <= MEDIUM <= PS1");
    check(d_near < d_mid && d_mid < d_far,
          "seek vblanks monotonic across near < mid < far distance");
    check(r_small > 0 && r_small < r_large,
          "read vblanks monotonic across small < large sector count");
    check(Psyq_CdCalcReadVBlanks(AC_CD_SPEED_PS1, 0) == 0,
          "read vblanks is 0 for 0 sectors");
}

static int run_async_seek_read(int speed, int from_lba, int to_lba, int sectors, int *out_done_immediately) {
    CdlLOC loc;
    long ev;
    int ticks = 0;

    Psyq_CdReset();
    Psyq_ApiReset();
    Psyq_CdSetBypass(0);
    Psyq_CdSetLoadSpeed(AC_CD_SPEED_INSTANT);
    CdIntToPos(from_lba, &loc);
    CdControl(CdlSetloc, (u_char *)&loc, NULL);

    Psyq_CdSetLoadSpeed(speed);
    ev = OpenEvent(0xF0000003ul, 0x20, 0x1000, async_cd_cb);
    EnableEvent(ev);

    g_ev_phase = 0;
    g_ev_done = 0;
    g_ev_sectors = sectors;

    CdIntToPos(to_lba, &loc);
    CdControl(CdlSeekP, (u_char *)&loc, NULL);
    *out_done_immediately = g_ev_done;

    while (!g_ev_done && ticks < 500) {
        g_vb++;
        Psyq_CdVBlank();
        ticks++;
    }
    return ticks;
}

static void test_async_queue_pacing(void) {
    int imm_inst = 0, imm_fast = 0, imm_med = 0, imm_ps1 = 0;
    int vb_inst, vb_fast, vb_med, vb_ps1;
    CdlLOC loc;
    long ev;

    vb_inst = run_async_seek_read(AC_CD_SPEED_INSTANT, 0, 20000, 40, &imm_inst);
    vb_fast = run_async_seek_read(AC_CD_SPEED_FAST,    0, 20000, 40, &imm_fast);
    vb_med  = run_async_seek_read(AC_CD_SPEED_MEDIUM,  0, 20000, 40, &imm_med);
    vb_ps1  = run_async_seek_read(AC_CD_SPEED_PS1,     0, 20000, 40, &imm_ps1);

    check(imm_inst == 1 && vb_inst == 0, "INSTANT completes async seek+read synchronously inside CdControl");
    check(imm_fast == 0 && vb_fast > 0, "FAST does not complete synchronously and takes >0 VBlanks");
    check(imm_med  == 0 && vb_med  > 0, "MEDIUM does not complete synchronously and takes >0 VBlanks");
    check(imm_ps1  == 0 && vb_ps1  > 0, "PS1 does not complete synchronously and takes >0 VBlanks");
    check(vb_fast <= vb_med && vb_med <= vb_ps1,
          "async seek+read VBlanks monotonic across FAST <= MEDIUM <= PS1");
    check(vb_fast < vb_ps1, "PS1 mode takes strictly more VBlanks than FAST mode");

    /* Bypass drains a pending PS1 seek+read in one VBlank. */
    Psyq_CdReset();
    Psyq_ApiReset();
    Psyq_CdSetBypass(0);
    Psyq_CdSetLoadSpeed(AC_CD_SPEED_PS1);
    ev = OpenEvent(0xF0000003ul, 0x20, 0x1000, async_cd_cb);
    EnableEvent(ev);
    g_ev_phase = 0;
    g_ev_done = 0;
    g_ev_sectors = 40;
    CdIntToPos(20000, &loc);
    CdControl(CdlSeekP, (u_char *)&loc, NULL);
    check(g_ev_done == 0, "PS1 seek pending before bypass");
    Psyq_CdSetBypass(1);
    g_vb++;
    Psyq_CdVBlank();
    check(g_ev_done == 1, "bypass drains pending async seek+read in one VBlank");
    Psyq_CdSetBypass(0);
}

static void test_sync_read_pacing(void) {
    CdlLOC loc;
    u_char res[8];
    int ret, expected;

    /* INSTANT mode: 0 VBlanks elapsed. */
    Psyq_CdReset();
    Psyq_ApiReset();
    Psyq_CdSetBypass(0);
    Psyq_CdSetLoadSpeed(AC_CD_SPEED_INSTANT);
    g_vblank_calls = 0;
    CdIntToPos(5000, &loc);
    CdControl(CdlSetloc, (u_char *)&loc, NULL);
    CdRead(25, g_read_buf, 0x80);
    memset(res, 0, sizeof(res));
    ret = CdReadSync(1, res);
    check(ret == 0, "INSTANT CdReadSync returns 0 immediately");
    check(res[0] == 0x02, "INSTANT CdReadSync sets status 0x02");
    check(g_vblank_calls == 0, "INSTANT CdReadSync calls Host_VBlank 0 times");

    /* PS1 mode: calls Host_VBlank exactly seek_vb + read_vb times. */
    Psyq_CdReset();
    Psyq_ApiReset();
    Psyq_CdSetBypass(0);
    Psyq_CdSetLoadSpeed(AC_CD_SPEED_PS1);
    g_vblank_calls = 0;
    CdIntToPos(5000, &loc);
    expected = Psyq_CdCalcSeekVBlanks(AC_CD_SPEED_PS1, 0, 5000) +
               Psyq_CdCalcReadVBlanks(AC_CD_SPEED_PS1, 25);
    CdControl(CdlSetloc, (u_char *)&loc, NULL);
    CdRead(25, g_read_buf, 0x80);
    memset(res, 0, sizeof(res));
    while ((ret = CdReadSync(1, res)) > 0) {
    }
    check(ret == 0, "PS1 CdReadSync eventually returns 0");
    check(res[0] == 0x02, "PS1 CdReadSync sets completion status 0x02");
    check(g_vblank_calls == expected, "PS1 CdReadSync elapsed exactly seek_vb + read_vb Host_VBlanks");
}

int main(void) {
    test_calc_helpers();
    test_async_queue_pacing();
    test_sync_read_pacing();
    if (g_fails != 0) {
        fprintf(stderr, "cd_speed_test: %d failure(s)\n", g_fails);
        return 1;
    }
    printf("cd_speed_test: all checks passed\n");
    return 0;
}
