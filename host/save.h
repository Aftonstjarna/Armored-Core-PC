#ifndef HOST_SAVE_H
#define HOST_SAVE_H

#include <stddef.h>
#include <stdint.h>

#define AC_SAVE_PAYLOAD_SIZE     0xE80
#define AC_SAVE_SLOT_AUTO        0
#define AC_SAVE_MAX_MANUAL_SLOTS 99
#define AC_SAVE_ROWS_PER_PAGE    100 /* 0 = AUTO, 1..99 = manual slots */
#define AC_SAVE_MAX_RUNS         128

typedef struct {
    int occupied;
    uint8_t title[0x24];
    int16_t sorties;
    int32_t credits;
    int64_t mtime;
} AcSaveSlotMeta;

void Host_SaveRefresh(void);
int Host_SaveRunCount(void);
int Host_SaveRunIdAt(int page_idx);
int Host_SaveFindRunPage(int run_id);

int Host_SaveActiveRunId(void);
void Host_SaveClearActiveRun(void);
void Host_SaveStartNewGame(void);
void Host_SaveSetActiveRun(int run_id);
int Host_SaveAllocRun(void);
int Host_SaveEnsureActiveRun(void);

void Host_SaveAchPath(int run_id, char *out, size_t out_sz);
int Host_SaveModStatePath(int run_id, int slot_idx, char *out, size_t out_sz);

int Host_SaveGetSlotMeta(int run_id, int slot_idx, AcSaveSlotMeta *out);
int Host_SaveBestLoadRow(int run_id);
int Host_SaveBestSaveRow(int run_id);
int Host_SaveFirstSlot(int run_id);

int Host_SaveReadSlot(int run_id, int slot_idx, void *buf, int len);
int Host_SaveWriteSlot(int run_id, int slot_idx, const void *buf, int len);
int Host_SaveDeleteSlot(int run_id, int slot_idx);

#endif /* HOST_SAVE_H */
