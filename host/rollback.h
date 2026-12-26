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
#define HOST_NETGRAPH_SAMPLES  64

#define AC_RB_IN_ANALOG_MOVE   (1u << 0)
#define AC_RB_IN_ANALOG_TURN   (1u << 1)

typedef struct {
    uint16_t buttons;   /* translated PS1 action carrier word */
    int8_t   move_fwd;  /* -127..+127 (forward positive) */
    int8_t   move_left; /* -127..+127 (strafe-left positive) */
    int8_t   yaw;       /* -127..+127 (turn-left positive) */
    int8_t   pitch;     /* -127..+127 (look-down positive) */
    uint8_t  flags;     /* AC_RB_IN_* */
    uint8_t  pad;       /* reserved, 0 */
} AcRbInput;

int8_t AcRb_QuantizeAxis(int32_t v);
int32_t AcRb_DequantizeAxis(int8_t q);

typedef enum {
    HOST_NET_NONE = 0,
    HOST_NET_ORIGINAL,
    HOST_NET_ORIGINAL_FALLBACK,
    HOST_NET_ROLLBACK,
    HOST_NET_RB_FAST,
} HostNetMode;

#define HOST_NET_FLAG_STALL  (1u << 0)
#define HOST_NET_FLAG_LOSS   (1u << 1)
#define HOST_NET_FLAG_DESYNC (1u << 2)

typedef struct {
    uint16_t rtt_ms;
    uint8_t rb_depth;
    uint8_t flags;
} HostNetSample;

typedef struct {
    int in_match;
    HostNetMode mode;
    int rtt_ms;       /* -1 if not yet measured */
    int jitter_ms;
    int loss_pct;     /* -1 for TCP lockstep */
    int input_delay;
    int delay_auto;
    int last_rb_depth;
    int max_rb_depth;
    uint32_t rollbacks;
    uint32_t stalls;
    uint32_t desyncs;
    int32_t first_desync_frame;
    int sample_count;
    HostNetSample samples[HOST_NETGRAPH_SAMPLES]; /* oldest -> newest */
} HostNetTelemetry;

typedef struct {
    int init;
    uint16_t max_seq;
    uint64_t mask;
    int window;
    int loss_pct;
} AcLossTracker;

typedef struct {
    int input_delay;
    int max_rollback;
    int fast_mode;
    size_t state_size;

    uint8_t *snapshots[RB_SNAPSHOT_SLOTS];
    int32_t snap_frame[RB_SNAPSHOT_SLOTS];

    int32_t current_frame;
    int32_t confirmed_frame;
    int32_t remote_recv_frame;
    int32_t peer_ack_frame;
    int32_t last_verified_frame;

    AcRbInput local_in[RB_HISTORY_SIZE];
    int32_t local_in_frame[RB_HISTORY_SIZE];

    AcRbInput remote_in[RB_HISTORY_SIZE];
    int32_t remote_in_frame[RB_HISTORY_SIZE];

    AcRbInput pred_in[RB_HISTORY_SIZE];
    int32_t pred_in_frame[RB_HISTORY_SIZE];

    uint32_t local_hash[RB_HISTORY_SIZE];
    int32_t local_hash_frame[RB_HISTORY_SIZE];

    uint32_t peer_hash[RB_HISTORY_SIZE];
    int32_t peer_hash_frame[RB_HISTORY_SIZE];
    int32_t peer_hash_checked[RB_HISTORY_SIZE];

    AcRbInput last_known_remote;
    int32_t remote_frame_adv_q8;
    int have_remote_adv;

    uint32_t rollback_count;
    int32_t max_rollback_depth;
    uint32_t stall_count;
    uint32_t desync_count;
    int32_t first_desync_frame;
} AcRollbackCore;

int AcRollback_AutoDelayFromRtt(int rtt_ms);
int AcRollback_NegotiateMode(uint8_t local_mode, uint8_t peer_mode);
void AcLossTracker_Reset(AcLossTracker *t);
void AcLossTracker_OnSeq(AcLossTracker *t, uint16_t seq);

int AcRollbackCore_Init(AcRollbackCore *c, size_t state_size, int input_delay, int max_rollback);
int AcRollbackCore_InitEx(AcRollbackCore *c, size_t state_size, int input_delay, int max_rollback, int fast_mode);
void AcRollbackCore_Destroy(AcRollbackCore *c);
void *AcRollbackCore_AllocSnapshot(AcRollbackCore *c, int32_t frame);
void *AcRollbackCore_GetSnapshot(AcRollbackCore *c, int32_t frame);
void AcRollbackCore_OnRemotePacket(AcRollbackCore *c, int32_t newest_frame, int32_t peer_ack,
                                   int32_t sync_frame, uint32_t sync_hash, int8_t peer_adv,
                                   const AcRbInput *inputs, int count);
int32_t AcRollbackCore_NeedsRollback(AcRollbackCore *c);
void AcRollbackCore_PrepareResimFrame(AcRollbackCore *c, int32_t frame,
                                      AcRbInput *out_local, AcRbInput *out_remote);
void AcRollbackCore_FinishResim(AcRollbackCore *c, int32_t rollback_from);
int AcRollbackCore_CanAdvance(const AcRollbackCore *c);
void AcRollbackCore_AdvanceInput(AcRollbackCore *c, const AcRbInput *raw_local,
                                 AcRbInput *out_local, AcRbInput *out_remote);
void AcRollbackCore_RecordHash(AcRollbackCore *c, int32_t frame, uint32_t hash);
int AcRollbackCore_BuildInputPacket(const AcRollbackCore *c, int32_t *out_newest,
                                    int32_t *out_ack, int32_t *out_sync_frame,
                                    uint32_t *out_sync_hash, int8_t *out_adv,
                                    AcRbInput *out_inputs, int max_inputs);
int64_t AcRollbackCore_SuggestedNudgeNs(const AcRollbackCore *c);

/* Match-level UDP rollback session (uses host/sio_lan.h TCP sideband for handshake). */
int Host_RollbackBeginMatch(int is_master, size_t state_size);
int Host_RollbackIsActive(void);
void Host_RollbackPollRx(void);
int Host_RollbackPoll(void);
int32_t Host_RollbackNeedsResim(void);
int32_t Host_RollbackCurrentFrame(void);
void *Host_RollbackAllocSnapshot(int32_t frame);
void *Host_RollbackGetSnapshot(int32_t frame);
void Host_RollbackBeginResim(void);
void Host_RollbackPrepareResimFrame(int32_t frame, AcRbInput *out_local, AcRbInput *out_remote);
void Host_RollbackFinishResim(int32_t rollback_from);
int Host_RollbackCanAdvance(void);
int Host_RollbackWaitToAdvance(void);
void Host_RollbackAdvanceInput(const AcRbInput *raw_local, AcRbInput *out_local, AcRbInput *out_remote);
void Host_RollbackRecordHash(int32_t frame, uint32_t hash);
void Host_RollbackSendInputs(void);
int64_t Host_RollbackSuggestedNudgeNs(void);
int Host_RollbackConfirmFrame(int32_t frame);
void Host_RollbackEndMatch(int32_t final_frame);

/* Shared Link VS telemetry (both UDP rollback and TCP lockstep). */
void Host_NetBeginLockstep(int was_fallback);
void Host_NetLockstepTick(void);
void Host_NetEndLockstep(void);
void Host_NetGetTelemetry(HostNetTelemetry *out);

#endif /* HOST_ROLLBACK_H */
