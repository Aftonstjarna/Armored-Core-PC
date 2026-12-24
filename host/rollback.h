#ifndef HOST_ROLLBACK_H
#define HOST_ROLLBACK_H

#include <stddef.h>
#include <stdint.h>

#define RB_MAX_WINDOW          8
#define RB_DEFAULT_MAX_RB      6
#define RB_HISTORY_SIZE        32
#define RB_HISTORY_MASK        (RB_HISTORY_SIZE - 1)
#define RB_SNAPSHOT_SLOTS      12
#define RB_REDUNDANCY          10
#define RB_START_BTN_MASK      0x0800u

typedef struct {
    int input_delay;
    int max_rollback;
    size_t state_size;

    uint8_t *snapshots[RB_SNAPSHOT_SLOTS];
    int32_t snap_frame[RB_SNAPSHOT_SLOTS];

    int32_t current_frame;
    int32_t confirmed_frame;
    int32_t remote_recv_frame;
    int32_t peer_ack_frame;
    int32_t last_verified_frame;

    uint16_t local_in[RB_HISTORY_SIZE];
    int32_t local_in_frame[RB_HISTORY_SIZE];

    uint16_t remote_in[RB_HISTORY_SIZE];
    int32_t remote_in_frame[RB_HISTORY_SIZE];

    uint16_t pred_in[RB_HISTORY_SIZE];
    int32_t pred_in_frame[RB_HISTORY_SIZE];

    uint32_t local_hash[RB_HISTORY_SIZE];
    int32_t local_hash_frame[RB_HISTORY_SIZE];

    uint32_t peer_hash[RB_HISTORY_SIZE];
    int32_t peer_hash_frame[RB_HISTORY_SIZE];
    int32_t peer_hash_checked[RB_HISTORY_SIZE];

    uint16_t last_known_remote;
    int32_t remote_frame_adv_q8;
    int have_remote_adv;

    uint32_t rollback_count;
    int32_t max_rollback_depth;
    uint32_t stall_count;
    uint32_t desync_count;
    int32_t first_desync_frame;
} AcRollbackCore;

int AcRollbackCore_Init(AcRollbackCore *c, size_t state_size, int input_delay, int max_rollback);
void AcRollbackCore_Destroy(AcRollbackCore *c);
void *AcRollbackCore_AllocSnapshot(AcRollbackCore *c, int32_t frame);
void *AcRollbackCore_GetSnapshot(AcRollbackCore *c, int32_t frame);
void AcRollbackCore_OnRemotePacket(AcRollbackCore *c, int32_t newest_frame, int32_t peer_ack,
                                   int32_t sync_frame, uint32_t sync_hash, int8_t peer_adv,
                                   const uint16_t *inputs, int count);
int32_t AcRollbackCore_NeedsRollback(AcRollbackCore *c);
void AcRollbackCore_PrepareResimFrame(AcRollbackCore *c, int32_t frame,
                                      uint16_t *out_local, uint16_t *out_remote);
void AcRollbackCore_FinishResim(AcRollbackCore *c, int32_t rollback_from);
int AcRollbackCore_CanAdvance(const AcRollbackCore *c);
void AcRollbackCore_AdvanceInput(AcRollbackCore *c, uint16_t raw_local_pad,
                                 uint16_t *out_local, uint16_t *out_remote);
void AcRollbackCore_RecordHash(AcRollbackCore *c, int32_t frame, uint32_t hash);
int AcRollbackCore_BuildInputPacket(const AcRollbackCore *c, int32_t *out_newest,
                                    int32_t *out_ack, int32_t *out_sync_frame,
                                    uint32_t *out_sync_hash, int8_t *out_adv,
                                    uint16_t *out_inputs, int max_inputs);
int64_t AcRollbackCore_SuggestedNudgeNs(const AcRollbackCore *c);

/* Match-level UDP rollback session (uses host/sio_lan.h TCP sideband for handshake). */
int Host_RollbackBeginMatch(int is_master, size_t state_size);
int Host_RollbackIsActive(void);
int Host_RollbackPoll(void);
int32_t Host_RollbackNeedsResim(void);
int32_t Host_RollbackCurrentFrame(void);
void *Host_RollbackAllocSnapshot(int32_t frame);
void *Host_RollbackGetSnapshot(int32_t frame);
void Host_RollbackPrepareResimFrame(int32_t frame, uint16_t *out_local, uint16_t *out_remote);
void Host_RollbackFinishResim(int32_t rollback_from);
int Host_RollbackCanAdvance(void);
int Host_RollbackWaitToAdvance(void);
void Host_RollbackAdvanceInput(uint16_t raw_local_pad, uint16_t *out_local, uint16_t *out_remote);
void Host_RollbackRecordHash(int32_t frame, uint32_t hash);
void Host_RollbackSendInputs(void);
int64_t Host_RollbackSuggestedNudgeNs(void);
int Host_RollbackConfirmFrame(int32_t frame);
void Host_RollbackEndMatch(int32_t final_frame);

#endif /* HOST_ROLLBACK_H */
