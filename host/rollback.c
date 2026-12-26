#include "host/rollback.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/config.h"
#include "host/host.h"
#include "host/sio_lan.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET rb_sock_t;
#define RB_INVALID_SOCK INVALID_SOCKET
#define rb_close(s) closesocket(s)
static int rb_net_init(void) {
    static int ready = 0;
    if (!ready) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return -1;
        }
        ready = 1;
    }
    return 0;
}
static int rb_would_block(void) {
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINTR;
}
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int rb_sock_t;
#define RB_INVALID_SOCK (-1)
#define rb_close(s) close(s)
static int rb_net_init(void) { return 0; }
static int rb_would_block(void) {
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}
#endif

static void rb_set_nonblock(rb_sock_t fd) {
#ifdef _WIN32
    u_long one = 1;
    (void)ioctlsocket(fd, FIONBIO, &one);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }
#endif
}

static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint16_t get_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* ---------- Pure socket-agnostic rollback helpers ---------- */

int8_t AcRb_QuantizeAxis(int32_t v) {
    int32_t q;
    if (v > 4096) v = 4096;
    if (v < -4096) v = -4096;
    if (v == 0) {
        return 0;
    }
    q = (v > 0) ? ((v * 127 + 2048) / 4096) : -(((-v) * 127 + 2048) / 4096);
    if (q == 0) {
        q = (v > 0) ? 1 : -1;
    }
    if (q > 127) q = 127;
    if (q < -127) q = -127;
    return (int8_t)q;
}

int32_t AcRb_DequantizeAxis(int8_t q) {
    int32_t qi = (int32_t)q;
    if (qi > 127) qi = 127;
    if (qi < -127) qi = -127;
    return (qi * 4096) / 127;
}

static AcRbInput rb_input_zero(void) {
    AcRbInput z;
    memset(&z, 0, sizeof(z));
    return z;
}

static int rb_input_eq(const AcRbInput *a, const AcRbInput *b) {
    return a->buttons == b->buttons &&
           a->move_fwd == b->move_fwd &&
           a->move_left == b->move_left &&
           a->yaw == b->yaw &&
           a->pitch == b->pitch &&
           a->flags == b->flags;
}

static AcRbInput rb_predict_from_last(const AcRbInput *last) {
    AcRbInput p = *last;
    p.buttons = (uint16_t)(p.buttons & ~RB_START_BTN_MASK);
    p.pad = 0u;
    return p;
}

int AcRollback_AutoDelayFromRtt(int rtt_ms) {
    if (rtt_ms < 90) {
        return 0;
    }
    if (rtt_ms < 180) {
        return 1;
    }
    return 2;
}

int AcRollback_NegotiateMode(uint8_t local_mode, uint8_t peer_mode) {
    if (local_mode == AC_NETCODE_ORIGINAL || peer_mode == AC_NETCODE_ORIGINAL) {
        return AC_NETCODE_ORIGINAL;
    }
    if (local_mode >= AC_NETCODE_RB_FAST && peer_mode >= AC_NETCODE_RB_FAST) {
        return AC_NETCODE_RB_FAST;
    }
    return AC_NETCODE_ROLLBACK;
}

void AcLossTracker_Reset(AcLossTracker *t) {
    if (t) {
        memset(t, 0, sizeof(*t));
    }
}

void AcLossTracker_OnSeq(AcLossTracker *t, uint16_t seq) {
    int32_t diff;
    int received = 0;
    int i;

    if (!t) {
        return;
    }
    if (!t->init) {
        t->init = 1;
        t->max_seq = seq;
        t->mask = 1ULL;
        t->window = 1;
        t->loss_pct = 0;
        return;
    }
    diff = (int32_t)(int16_t)(seq - t->max_seq);
    if (diff > 0) {
        if (diff >= 64) {
            t->mask = 1ULL;
            t->window = 64;
        } else {
            t->mask = (t->mask << diff) | 1ULL;
            t->window += diff;
            if (t->window > 64) {
                t->window = 64;
            }
        }
        t->max_seq = seq;
    } else if (-diff < 64) {
        t->mask |= (1ULL << (-diff));
    }
    for (i = 0; i < t->window; i++) {
        if (t->mask & (1ULL << i)) {
            received++;
        }
    }
    if (t->window > 0) {
        int lost = t->window - received;
        t->loss_pct = (lost * 100 + t->window / 2) / t->window;
    } else {
        t->loss_pct = 0;
    }
}

/* ---------- Pure socket-agnostic rollback state machine ---------- */

static void rb_verify_sync_frame(AcRollbackCore *c, int32_t frame) {
    uint32_t idx;
    if (frame < 0 || frame > c->confirmed_frame) {
        return;
    }
    idx = (uint32_t)frame & RB_HISTORY_MASK;
    if (c->local_hash_frame[idx] != frame || c->peer_hash_frame[idx] != frame) {
        return;
    }
    if (c->peer_hash_checked[idx] == frame) {
        return;
    }
    c->peer_hash_checked[idx] = frame;
    if (c->local_hash[idx] != c->peer_hash[idx]) {
        c->desync_count++;
        if (c->first_desync_frame < 0) {
            c->first_desync_frame = frame;
        }
        Host_Log("[rollback] DESYNC at frame %d: local=%08X peer=%08X\n",
                 frame, c->local_hash[idx], c->peer_hash[idx]);
    } else if (frame > c->last_verified_frame) {
        c->last_verified_frame = frame;
    }
}

int AcRollbackCore_Init(AcRollbackCore *c, size_t state_size, int input_delay, int max_rollback) {
    return AcRollbackCore_InitEx(c, state_size, input_delay, max_rollback, 0);
}

int AcRollbackCore_InitEx(AcRollbackCore *c, size_t state_size, int input_delay, int max_rollback, int fast_mode) {
    int i;
    if (!c) {
        return -1;
    }
    memset(c, 0, sizeof(*c));
    if (input_delay < 0) input_delay = 0;
    if (input_delay > 4) input_delay = 4;
    if (max_rollback < 1) max_rollback = 1;
    if (max_rollback > RB_MAX_WINDOW) max_rollback = RB_MAX_WINDOW;

    c->input_delay = input_delay;
    c->max_rollback = max_rollback;
    c->fast_mode = fast_mode ? 1 : 0;
    c->state_size = state_size;
    c->confirmed_frame = -1;
    c->remote_recv_frame = -1;
    c->peer_ack_frame = -1;
    c->last_verified_frame = -1;
    c->first_desync_frame = -1;

    for (i = 0; i < RB_SNAPSHOT_SLOTS; i++) {
        c->snap_frame[i] = -1;
        if (state_size > 0) {
            c->snapshots[i] = (uint8_t *)malloc(state_size);
            if (!c->snapshots[i]) {
                AcRollbackCore_Destroy(c);
                return -1;
            }
        }
    }
    for (i = 0; i < RB_HISTORY_SIZE; i++) {
        c->local_in_frame[i] = -1;
        c->remote_in_frame[i] = -1;
        c->pred_in_frame[i] = -1;
        c->local_hash_frame[i] = -1;
        c->peer_hash_frame[i] = -1;
        c->peer_hash_checked[i] = -1;
    }
    /* Pre-seed initial delay ticks with neutral input. */
    for (i = 0; i < input_delay; i++) {
        c->local_in[i & RB_HISTORY_MASK] = rb_input_zero();
        c->local_in_frame[i & RB_HISTORY_MASK] = i;
    }
    return 0;
}

void AcRollbackCore_Destroy(AcRollbackCore *c) {
    int i;
    if (!c) {
        return;
    }
    for (i = 0; i < RB_SNAPSHOT_SLOTS; i++) {
        free(c->snapshots[i]);
        c->snapshots[i] = NULL;
        c->snap_frame[i] = -1;
    }
    c->state_size = 0;
}

void *AcRollbackCore_AllocSnapshot(AcRollbackCore *c, int32_t frame) {
    uint32_t slot;
    if (!c || frame < 0 || c->state_size == 0) {
        return NULL;
    }
    slot = (uint32_t)frame % RB_SNAPSHOT_SLOTS;
    c->snap_frame[slot] = frame;
    return c->snapshots[slot];
}

void *AcRollbackCore_GetSnapshot(AcRollbackCore *c, int32_t frame) {
    uint32_t slot;
    if (!c || frame < 0 || c->state_size == 0) {
        return NULL;
    }
    slot = (uint32_t)frame % RB_SNAPSHOT_SLOTS;
    if (c->snap_frame[slot] != frame) {
        return NULL;
    }
    return c->snapshots[slot];
}

void AcRollbackCore_OnRemotePacket(AcRollbackCore *c, int32_t newest_frame, int32_t peer_ack,
                                   int32_t sync_frame, uint32_t sync_hash, int8_t peer_adv,
                                   const AcRbInput *inputs, int count) {
    int i;
    if (!c) {
        return;
    }
    if (peer_ack > c->peer_ack_frame) {
        c->peer_ack_frame = peer_ack;
    }
    if (inputs && count > 0) {
        for (i = 0; i < count; i++) {
            int32_t f = newest_frame - i;
            uint32_t idx;
            if (f < 0 || f <= c->confirmed_frame) {
                continue;
            }
            if ((f - c->confirmed_frame) >= RB_HISTORY_SIZE) {
                continue;
            }
            idx = (uint32_t)f & RB_HISTORY_MASK;
            if (c->remote_in_frame[idx] != f) {
                c->remote_in[idx] = inputs[i];
                c->remote_in_frame[idx] = f;
            }
        }
    }
    while (c->remote_in_frame[(uint32_t)(c->remote_recv_frame + 1) & RB_HISTORY_MASK] ==
           (c->remote_recv_frame + 1)) {
        c->remote_recv_frame++;
    }
    if (sync_frame >= 0 && sync_frame >= c->last_verified_frame &&
        (c->confirmed_frame < 0 || sync_frame <= c->confirmed_frame + RB_HISTORY_SIZE - 1) &&
        (c->last_verified_frame < 0 || (sync_frame - c->last_verified_frame) < RB_HISTORY_SIZE)) {
        uint32_t idx = (uint32_t)sync_frame & RB_HISTORY_MASK;
        if (c->peer_hash_frame[idx] != sync_frame) {
            c->peer_hash[idx] = sync_hash;
            c->peer_hash_frame[idx] = sync_frame;
            c->peer_hash_checked[idx] = -1;
        }
        rb_verify_sync_frame(c, sync_frame);
    }
    {
        int32_t adv_q8 = (int32_t)peer_adv * 256;
        if (!c->have_remote_adv) {
            c->remote_frame_adv_q8 = adv_q8;
            c->have_remote_adv = 1;
        } else {
            c->remote_frame_adv_q8 = (c->remote_frame_adv_q8 * 7 + adv_q8) / 8;
        }
    }
}

int32_t AcRollbackCore_NeedsRollback(AcRollbackCore *c) {
    int32_t limit;
    int32_t f;
    if (!c) {
        return -1;
    }
    limit = c->remote_recv_frame;
    if (limit > c->current_frame - 1) {
        limit = c->current_frame - 1;
    }
    for (f = c->confirmed_frame + 1; f <= limit; f++) {
        uint32_t idx = (uint32_t)f & RB_HISTORY_MASK;
        if (c->pred_in_frame[idx] == f && !rb_input_eq(&c->pred_in[idx], &c->remote_in[idx])) {
            return f;
        }
        c->last_known_remote = c->remote_in[idx];
        c->confirmed_frame = f;
        rb_verify_sync_frame(c, f);
    }
    return -1;
}

void AcRollbackCore_PrepareResimFrame(AcRollbackCore *c, int32_t frame,
                                      AcRbInput *out_local, AcRbInput *out_remote) {
    uint32_t idx;
    AcRbInput rpad;
    if (!c) {
        if (out_local) *out_local = rb_input_zero();
        if (out_remote) *out_remote = rb_input_zero();
        return;
    }
    idx = (uint32_t)frame & RB_HISTORY_MASK;
    if (out_local) {
        *out_local = (c->local_in_frame[idx] == frame) ? c->local_in[idx] : rb_input_zero();
    }
    if (c->remote_in_frame[idx] == frame) {
        rpad = c->remote_in[idx];
        c->last_known_remote = rpad;
        c->pred_in_frame[idx] = -1;
    } else {
        rpad = rb_predict_from_last(&c->last_known_remote);
        c->pred_in[idx] = rpad;
        c->pred_in_frame[idx] = frame;
    }
    if (out_remote) {
        *out_remote = rpad;
    }
}

void AcRollbackCore_FinishResim(AcRollbackCore *c, int32_t rollback_from) {
    int32_t limit;
    int32_t f;
    int32_t depth;
    if (!c) {
        return;
    }
    depth = c->current_frame - rollback_from;
    if (depth > 0) {
        c->rollback_count++;
        if (depth > c->max_rollback_depth) {
            c->max_rollback_depth = depth;
        }
    }
    limit = c->remote_recv_frame;
    if (limit > c->current_frame - 1) {
        limit = c->current_frame - 1;
    }
    for (f = c->confirmed_frame + 1; f <= limit; f++) {
        uint32_t idx = (uint32_t)f & RB_HISTORY_MASK;
        c->last_known_remote = c->remote_in[idx];
        c->pred_in_frame[idx] = -1;
        c->confirmed_frame = f;
        rb_verify_sync_frame(c, f);
    }
}

int AcRollbackCore_CanAdvance(const AcRollbackCore *c) {
    if (!c) {
        return 0;
    }
    return (c->current_frame - (c->remote_recv_frame + 1)) < c->max_rollback;
}

void AcRollbackCore_AdvanceInput(AcRollbackCore *c, const AcRbInput *raw_local,
                                 AcRbInput *out_local, AcRbInput *out_remote) {
    int32_t f;
    int32_t send_f;
    uint32_t idx;
    uint32_t send_idx;
    AcRbInput lpad;
    AcRbInput rpad;

    if (!c) {
        if (out_local) *out_local = rb_input_zero();
        if (out_remote) *out_remote = rb_input_zero();
        return;
    }
    f = c->current_frame;
    send_f = f + c->input_delay;
    send_idx = (uint32_t)send_f & RB_HISTORY_MASK;
    c->local_in[send_idx] = raw_local ? *raw_local : rb_input_zero();
    c->local_in[send_idx].pad = 0u;
    c->local_in_frame[send_idx] = send_f;

    idx = (uint32_t)f & RB_HISTORY_MASK;
    lpad = (c->local_in_frame[idx] == f) ? c->local_in[idx] : rb_input_zero();
    if (c->remote_in_frame[idx] == f) {
        rpad = c->remote_in[idx];
        c->last_known_remote = rpad;
        c->pred_in_frame[idx] = -1;
        if (c->confirmed_frame == f - 1) {
            c->confirmed_frame = f;
            rb_verify_sync_frame(c, f);
        }
    } else {
        rpad = rb_predict_from_last(&c->last_known_remote);
        c->pred_in[idx] = rpad;
        c->pred_in_frame[idx] = f;
    }
    c->current_frame = f + 1;
    if (out_local) *out_local = lpad;
    if (out_remote) *out_remote = rpad;
}

void AcRollbackCore_RecordHash(AcRollbackCore *c, int32_t frame, uint32_t hash) {
    uint32_t idx;
    if (!c || frame < 0) {
        return;
    }
    idx = (uint32_t)frame & RB_HISTORY_MASK;
    c->local_hash[idx] = hash;
    c->local_hash_frame[idx] = frame;
    rb_verify_sync_frame(c, frame);
}

int AcRollbackCore_BuildInputPacket(const AcRollbackCore *c, int32_t *out_newest,
                                    int32_t *out_ack, int32_t *out_sync_frame,
                                    uint32_t *out_sync_hash, int8_t *out_adv,
                                    AcRbInput *out_inputs, int max_inputs) {
    int32_t newest;
    int32_t sync_f = -1;
    uint32_t sync_h = 0;
    int32_t local_adv;
    int count = 0;
    int limit;
    int i;

    if (!c) {
        return 0;
    }
    newest = (c->current_frame - 1) + c->input_delay;
    if (out_ack) {
        *out_ack = c->remote_recv_frame;
    }
    if (c->confirmed_frame >= 0) {
        uint32_t sidx = (uint32_t)c->confirmed_frame & RB_HISTORY_MASK;
        if (c->local_hash_frame[sidx] == c->confirmed_frame) {
            sync_f = c->confirmed_frame;
            sync_h = c->local_hash[sidx];
        } else if (c->confirmed_frame - 1 >= 0) {
            int32_t pf = c->confirmed_frame - 1;
            uint32_t pidx = (uint32_t)pf & RB_HISTORY_MASK;
            if (c->local_hash_frame[pidx] == pf) {
                sync_f = pf;
                sync_h = c->local_hash[pidx];
            }
        }
    }
    if (out_sync_frame) *out_sync_frame = sync_f;
    if (out_sync_hash) *out_sync_hash = sync_h;

    local_adv = (c->current_frame - 1) - c->remote_recv_frame;
    if (out_adv) {
        *out_adv = (int8_t)clamp_i32(local_adv, -16, 16);
    }

    limit = max_inputs;
    if (limit > RB_REDUNDANCY) limit = RB_REDUNDANCY;
    if (newest >= 0 && out_inputs && limit > 0) {
        for (i = 0; i < limit; i++) {
            int32_t f = newest - i;
            uint32_t idx;
            if (f < 0) {
                break;
            }
            idx = (uint32_t)f & RB_HISTORY_MASK;
            if (c->local_in_frame[idx] != f) {
                break;
            }
            out_inputs[count++] = c->local_in[idx];
        }
    }
    if (out_newest) {
        *out_newest = newest;
    }
    return count;
}

int64_t AcRollbackCore_SuggestedNudgeNs(const AcRollbackCore *c) {
    int32_t local_adv_q8;
    int32_t diff_q8;
    int64_t nudge;
    if (!c || c->fast_mode || !c->have_remote_adv) {
        return 0;
    }
    local_adv_q8 = clamp_i32((c->current_frame - 1) - c->remote_recv_frame, -16, 16) * 256;
    diff_q8 = local_adv_q8 - c->remote_frame_adv_q8;
    if (diff_q8 < 256) {
        return 0;
    }
    nudge = 1000000LL + ((int64_t)(diff_q8 - 256) * 4000000LL) / 512LL;
    if (nudge > 5000000LL) {
        nudge = 5000000LL;
    }
    return nudge;
}

/* ---------- UDP Match Session Wrapper ---------- */

#define RB_PKT_PING     1u
#define RB_PKT_PONG     2u
#define RB_PKT_PONG_ACK 3u
#define RB_PKT_INPUT    4u
#define RB_PKT_END      5u

#define RB_PROTO_VERSION   2u
#define RB_HDR_SIZE        8
#define RB_PROBE_SIZE      12
#define RB_INPUT_HDR       23
#define RB_INPUT_WIRE_SIZE 7
#define RB_SETUP_SIZE      10
#define RB_READY_SIZE      1
#define RB_DELAY_SLOTS     64
#define RB_PKT_MAX         128
#define RB_PROBE_MS     1500u
#define RB_SETUP_MS     2000u
#define RB_TIMEOUT_MS   5000u

typedef struct {
    int used;
    uint64_t release_ms;
    uint8_t len;
    uint8_t data[RB_PKT_MAX];
} RbDelayedPkt;

static struct {
    int active;
    int in_match;
    HostNetMode net_mode;
    int delay_auto;
    int is_master;
    int has_peer_addr;
    int peer_ended;
    int udp_port;
    uint32_t session_id;
    rb_sock_t sock;
    struct sockaddr_in peer_addr;
    uint64_t last_rx_ms;
    uint64_t last_tx_ms;
    int32_t last_log_frame;
    int32_t last_sample_frame;
    int tick_rb_depth;
    uint32_t prev_sample_stalls;
    int prev_sample_loss_pct;
    uint64_t resim_t0_ns;
    uint64_t resim_total_us;
    uint32_t resim_max_us;

    /* Live RTT/jitter/loss telemetry. */
    uint16_t tx_seq;
    int have_peer_ts;
    uint16_t peer_tx_ms_lo;
    uint64_t peer_rx_ms;
    int rtt_valid;
    int rtt_q4;
    int jitter_q4;
    AcLossTracker loss;

    /* Netgraph scrolling sample buffer. */
    HostNetSample hist[HOST_NETGRAPH_SAMPLES];
    int hist_head;
    int hist_count;

    AcRollbackCore core;

    /* Test-only packet impairment (enabled via env vars). */
    int sim_latency_ms;
    int sim_jitter_ms;
    int sim_loss_pct;
    int sim_probe;
    uint32_t sim_rng;
    RbDelayedPkt sim_q[RB_DELAY_SLOTS];
} g_rb;

static uint64_t rb_now_ms(void) {
    return (uint64_t)SDL_GetTicks();
}

static uint16_t rb_ts_now(uint64_t now_ms) {
    uint16_t t = (uint16_t)(now_ms & 0xFFFFu);
    return (t == 0xFFFFu) ? 0xFFFEu : t;
}

static void rb_record_rtt_sample(int rtt_ms) {
    int sample_q4;
    if (rtt_ms < 0 || rtt_ms > 2000) {
        return;
    }
    sample_q4 = rtt_ms << 4;
    if (!g_rb.rtt_valid) {
        g_rb.rtt_q4 = sample_q4;
        g_rb.jitter_q4 = 0;
        g_rb.rtt_valid = 1;
    } else {
        int delta = sample_q4 - g_rb.rtt_q4;
        int ad = delta < 0 ? -delta : delta;
        g_rb.rtt_q4 += delta / 8;
        g_rb.jitter_q4 += (ad - g_rb.jitter_q4) / 8;
    }
}

static void rb_push_hist(uint16_t rtt_ms, uint8_t rb_depth, uint8_t flags) {
    g_rb.hist[g_rb.hist_head].rtt_ms = rtt_ms;
    g_rb.hist[g_rb.hist_head].rb_depth = rb_depth;
    g_rb.hist[g_rb.hist_head].flags = flags;
    g_rb.hist_head = (g_rb.hist_head + 1) % HOST_NETGRAPH_SAMPLES;
    if (g_rb.hist_count < HOST_NETGRAPH_SAMPLES) {
        g_rb.hist_count++;
    }
}

static void rb_reset_telemetry(HostNetMode mode) {
    g_rb.in_match = (mode != HOST_NET_NONE) ? 1 : 0;
    g_rb.net_mode = mode;
    g_rb.delay_auto = 0;
    g_rb.rtt_valid = 0;
    g_rb.rtt_q4 = 0;
    g_rb.jitter_q4 = 0;
    g_rb.tx_seq = 0;
    g_rb.have_peer_ts = 0;
    g_rb.peer_tx_ms_lo = 0;
    g_rb.peer_rx_ms = 0;
    g_rb.last_sample_frame = -1;
    g_rb.tick_rb_depth = 0;
    g_rb.prev_sample_stalls = 0;
    g_rb.prev_sample_loss_pct = 0;
    g_rb.hist_head = 0;
    g_rb.hist_count = 0;
    memset(g_rb.hist, 0, sizeof(g_rb.hist));
    AcLossTracker_Reset(&g_rb.loss);
}

static uint32_t rb_xorshift(uint32_t *st) {
    uint32_t x = *st ? *st : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *st = x;
    return x;
}

static void rb_load_impairment_env(void) {
    const char *e;
    g_rb.sim_latency_ms = 0;
    g_rb.sim_jitter_ms = 0;
    g_rb.sim_loss_pct = 0;
    g_rb.sim_probe = 0;
    memset(g_rb.sim_q, 0, sizeof(g_rb.sim_q));
    g_rb.sim_rng = (uint32_t)(SDL_GetTicksNS() ^ (uint64_t)g_rb.session_id ^ 0xA5A55A5Au);
    if ((e = getenv("AC_RB_SIM_LATENCY_MS")) != NULL) {
        g_rb.sim_latency_ms = clamp_i32(atoi(e), 0, 500);
    }
    if ((e = getenv("AC_RB_SIM_JITTER_MS")) != NULL) {
        g_rb.sim_jitter_ms = clamp_i32(atoi(e), 0, 200);
    }
    if ((e = getenv("AC_RB_SIM_LOSS_PCT")) != NULL) {
        g_rb.sim_loss_pct = clamp_i32(atoi(e), 0, 50);
    }
    if ((e = getenv("AC_RB_SIM_PROBE")) != NULL && e[0] && e[0] != '0') {
        g_rb.sim_probe = 1;
    }
}

static void rb_send_immediate(const uint8_t *pkt, int len) {
    if (g_rb.sock == RB_INVALID_SOCK || !g_rb.has_peer_addr || len <= 0) {
        return;
    }
    (void)sendto(g_rb.sock, (const char *)pkt, len, 0,
                 (const struct sockaddr *)&g_rb.peer_addr, (int)sizeof(g_rb.peer_addr));
}

static void rb_flush_delayed_tx(uint64_t now_ms) {
    int i;
    if (g_rb.sim_latency_ms == 0 && g_rb.sim_jitter_ms == 0) {
        return;
    }
    for (i = 0; i < RB_DELAY_SLOTS; i++) {
        if (g_rb.sim_q[i].used && now_ms >= g_rb.sim_q[i].release_ms) {
            rb_send_immediate(g_rb.sim_q[i].data, (int)g_rb.sim_q[i].len);
            g_rb.sim_q[i].used = 0;
        }
    }
}

static void rb_send_packet(const uint8_t *pkt, int len, int impairable) {
    uint64_t now;
    if (g_rb.sock == RB_INVALID_SOCK || !g_rb.has_peer_addr || len <= 0 || len > RB_PKT_MAX) {
        return;
    }
    now = rb_now_ms();
    if (impairable && (g_rb.sim_loss_pct > 0 || g_rb.sim_latency_ms > 0 || g_rb.sim_jitter_ms > 0)) {
        int i;
        int delay = g_rb.sim_latency_ms;
        if (g_rb.sim_loss_pct > 0 && (int)(rb_xorshift(&g_rb.sim_rng) % 100u) < g_rb.sim_loss_pct) {
            return;
        }
        if (g_rb.sim_jitter_ms > 0) {
            int span = g_rb.sim_jitter_ms * 2 + 1;
            int j = (int)(rb_xorshift(&g_rb.sim_rng) % (uint32_t)span) - g_rb.sim_jitter_ms;
            delay += j;
            if (delay < 0) delay = 0;
        }
        if (delay > 0) {
            for (i = 0; i < RB_DELAY_SLOTS; i++) {
                if (!g_rb.sim_q[i].used) {
                    g_rb.sim_q[i].used = 1;
                    g_rb.sim_q[i].release_ms = now + (uint64_t)delay;
                    g_rb.sim_q[i].len = (uint8_t)len;
                    memcpy(g_rb.sim_q[i].data, pkt, (size_t)len);
                    return;
                }
            }
        }
    }
    rb_send_immediate(pkt, len);
}

static void rb_build_hdr(uint8_t *pkt, uint8_t type, uint8_t count) {
    pkt[0] = 'A';
    pkt[1] = 'R';
    pkt[2] = type;
    pkt[3] = count;
    put_le32(pkt + 4, g_rb.session_id);
}

static void rb_send_probe_pkt(uint8_t type, uint16_t slave_ts, uint16_t master_ts) {
    uint8_t pkt[RB_PROBE_SIZE];
    rb_build_hdr(pkt, type, 0);
    put_le16(pkt + RB_HDR_SIZE + 0, slave_ts);
    put_le16(pkt + RB_HDR_SIZE + 2, master_ts);
    rb_send_packet(pkt, RB_PROBE_SIZE, g_rb.sim_probe);
}

static void rb_send_ctrl_pkt(uint8_t type) {
    uint8_t pkt[RB_HDR_SIZE];
    rb_build_hdr(pkt, type, 0);
    rb_send_packet(pkt, RB_HDR_SIZE, type == RB_PKT_END);
}

static void rb_close_socket(void) {
    if (g_rb.sock != RB_INVALID_SOCK) {
        rb_close(g_rb.sock);
        g_rb.sock = RB_INVALID_SOCK;
    }
    g_rb.has_peer_addr = 0;
    g_rb.udp_port = 0;
}

static int rb_bind_udp(int prefer_port, int *out_port) {
    struct sockaddr_in addr;
    socklen_t alen = (socklen_t)sizeof(addr);
    rb_sock_t fd;

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == RB_INVALID_SOCK) {
        return -1;
    }
    rb_set_nonblock(fd);
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)(prefer_port > 0 && prefer_port <= 65535 ? prefer_port : 0));
    if (bind(fd, (struct sockaddr *)&addr, (int)sizeof(addr)) != 0) {
        if (prefer_port == 0) {
            rb_close(fd);
            return -1;
        }
        addr.sin_port = htons(0);
        if (bind(fd, (struct sockaddr *)&addr, (int)sizeof(addr)) != 0) {
            rb_close(fd);
            return -1;
        }
    }
    if (getsockname(fd, (struct sockaddr *)&addr, &alen) != 0) {
        rb_close(fd);
        return -1;
    }
    g_rb.sock = fd;
    *out_port = (int)ntohs(addr.sin_port);
    g_rb.udp_port = *out_port;
    return 0;
}

static int rb_recv_one(uint8_t *buf, int max_len, struct sockaddr_in *from) {
    socklen_t flen = (socklen_t)sizeof(*from);
    int n;
    if (g_rb.sock == RB_INVALID_SOCK) {
        return -1;
    }
    n = (int)recvfrom(g_rb.sock, (char *)buf, max_len, 0, (struct sockaddr *)from, &flen);
    if (n <= 0) {
        if (n < 0 && rb_would_block()) {
            return 0;
        }
        return -1;
    }
    if (n < RB_HDR_SIZE || buf[0] != 'A' || buf[1] != 'R') {
        return 0;
    }
    if (get_le32(buf + 4) != g_rb.session_id) {
        return 0;
    }
    return n;
}

static int rb_wait_tcp_frame_ex(uint8_t msg_type, uint8_t *out, uint8_t max_len, uint32_t timeout_ms,
                                int resend_pong_ack, uint16_t slave_ts, uint16_t master_ts) {
    uint64_t t0 = rb_now_ms();
    uint64_t last_resend = t0;
    while (rb_now_ms() - t0 < timeout_ms) {
        int n;
        uint64_t now = rb_now_ms();
        if (g_rb.sim_probe) {
            rb_flush_delayed_tx(now);
        }
        if (resend_pong_ack && now - last_resend >= 40u) {
            rb_send_probe_pkt(RB_PKT_PONG_ACK, slave_ts, master_ts);
            last_resend = now;
        }
        Host_PumpNetworkTick();
        if (!Host_SioIsConnected()) {
            return -1;
        }
        n = Host_SioPopRbFrame(msg_type, out, max_len);
        if (n >= 0) {
            return n;
        }
        SDL_Delay(1);
    }
    return -1;
}

static int rb_wait_tcp_frame(uint8_t msg_type, uint8_t *out, uint8_t max_len, uint32_t timeout_ms) {
    return rb_wait_tcp_frame_ex(msg_type, out, max_len, timeout_ms, 0, 0u, 0u);
}

static void rb_handle_input_pkt(const uint8_t *buf, int n, uint64_t now) {
    uint8_t count = buf[3];
    int32_t newest;
    int32_t peer_ack;
    int32_t sync_f;
    uint32_t sync_h;
    int8_t peer_adv;
    uint16_t seq;
    uint16_t tx_ts;
    uint16_t echo_ts;
    AcRbInput inputs[RB_REDUNDANCY];
    int i;

    if (n < RB_HDR_SIZE + RB_INPUT_HDR) {
        return;
    }
    if (count > RB_REDUNDANCY) {
        count = RB_REDUNDANCY;
    }
    if (n < RB_HDR_SIZE + RB_INPUT_HDR + (int)count * RB_INPUT_WIRE_SIZE) {
        return;
    }
    newest = (int32_t)get_le32(buf + RB_HDR_SIZE + 0);
    peer_ack = (int32_t)get_le32(buf + RB_HDR_SIZE + 4);
    sync_f = (int32_t)get_le32(buf + RB_HDR_SIZE + 8);
    sync_h = get_le32(buf + RB_HDR_SIZE + 12);
    peer_adv = (int8_t)buf[RB_HDR_SIZE + 16];
    seq = get_le16(buf + RB_HDR_SIZE + 17);
    tx_ts = get_le16(buf + RB_HDR_SIZE + 19);
    echo_ts = get_le16(buf + RB_HDR_SIZE + 21);

    AcLossTracker_OnSeq(&g_rb.loss, seq);
    g_rb.peer_tx_ms_lo = tx_ts;
    g_rb.peer_rx_ms = now;
    g_rb.have_peer_ts = 1;
    if (echo_ts != 0xFFFFu) {
        uint16_t now_lo = rb_ts_now(now);
        uint16_t rtt = (uint16_t)(now_lo - echo_ts);
        if (rtt <= 2000u) {
            rb_record_rtt_sample((int)rtt);
        }
    }

    for (i = 0; i < (int)count; i++) {
        const uint8_t *ip = buf + RB_HDR_SIZE + RB_INPUT_HDR + i * RB_INPUT_WIRE_SIZE;
        inputs[i].buttons = get_le16(ip + 0);
        inputs[i].move_fwd = (int8_t)ip[2];
        inputs[i].move_left = (int8_t)ip[3];
        inputs[i].yaw = (int8_t)ip[4];
        inputs[i].pitch = (int8_t)ip[5];
        inputs[i].flags = ip[6];
        inputs[i].pad = 0u;
    }
    AcRollbackCore_OnRemotePacket(&g_rb.core, newest, peer_ack, sync_f, sync_h,
                                  peer_adv, inputs, (int)count);
}

int Host_RollbackBeginMatch(int is_master, size_t state_size) {
    AcConfig *cfg = Host_Config();
    uint8_t setup_tx[RB_SETUP_SIZE];
    uint8_t setup_rx[RB_SETUP_SIZE];
    uint8_t ready_tx = 0;
    uint8_t ready_rx = 0;
    uint8_t local_mode = (uint8_t)clamp_i32(cfg->lan_rollback, 0, AC_NETCODE_COUNT - 1);
    uint8_t max_rb = RB_DEFAULT_MAX_RB;
    int fast_mode = (local_mode == AC_NETCODE_RB_FAST);
    int local_udp_port = 0;
    int host_udp_port = 0;
    int udp_ok = 0;
    int probe_rtt_ms = -1;
    uint16_t probe_slave_ts = 0;
    uint16_t probe_master_ts = 0;
    int delay;
    int delay_auto = 0;
    int n;

    Host_RollbackEndMatch(-1);
    memset(&g_rb, 0, sizeof(g_rb));
    g_rb.sock = RB_INVALID_SOCK;
    g_rb.is_master = is_master ? 1 : 0;

    if (!Host_SioIsConnected()) {
        return 0;
    }
    if (rb_net_init() != 0) {
        Host_Log("[rollback] fallback to TCP lockstep (network init failed)\n");
        return 0;
    }

    if (g_rb.is_master) {
        g_rb.session_id = (uint32_t)(SDL_GetTicksNS() ^ ((uint64_t)SDL_GetTicks() << 16) ^ 0x41433937u);
        if (g_rb.session_id == 0) g_rb.session_id = 0x19970710u;
        if (local_mode > 0 && rb_bind_udp(Host_SioGetPort(), &local_udp_port) != 0) {
            local_mode = 0;
            fast_mode = 0;
        }
    }

    setup_tx[0] = RB_PROTO_VERSION; /* protocol version */
    setup_tx[1] = local_mode;
    setup_tx[2] = max_rb;
    setup_tx[3] = 0u;
    put_le32(setup_tx + 4, g_rb.session_id);
    put_le16(setup_tx + 8, (uint16_t)local_udp_port);

    if (Host_SioSendRbFrame(SIO_MSG_RB_SETUP, setup_tx, RB_SETUP_SIZE) != 0) {
        rb_close_socket();
        Host_Log("[rollback] fallback to TCP lockstep (setup send failed)\n");
        return 0;
    }
    n = rb_wait_tcp_frame(SIO_MSG_RB_SETUP, setup_rx, RB_SETUP_SIZE, RB_SETUP_MS);
    if (n != RB_SETUP_SIZE) {
        rb_close_socket();
        Host_Log("[rollback] fallback to TCP lockstep (setup timeout)\n");
        return 0;
    }
    {
        int agreed_mode = AcRollback_NegotiateMode(local_mode, setup_rx[1]);
        if (setup_rx[0] != RB_PROTO_VERSION || agreed_mode == AC_NETCODE_ORIGINAL) {
            rb_close_socket();
            Host_Log("[rollback] fallback to TCP lockstep (local=%u peer=%u ver=%u)\n",
                     (unsigned)local_mode, (unsigned)setup_rx[1], (unsigned)setup_rx[0]);
            return 0;
        }
        fast_mode = (agreed_mode == AC_NETCODE_RB_FAST);
    }
    if (setup_rx[2] > 0 && setup_rx[2] < max_rb) {
        max_rb = setup_rx[2];
    }

    rb_load_impairment_env();

    if (!g_rb.is_master) {
        char peer_ip[64];
        g_rb.session_id = get_le32(setup_rx + 4);
        host_udp_port = (int)get_le16(setup_rx + 8);
        if (host_udp_port <= 0 || host_udp_port > 65535 ||
            Host_SioGetPeerIp(peer_ip, sizeof(peer_ip)) != 0 ||
            rb_bind_udp(0, &local_udp_port) != 0) {
            rb_close_socket();
            Host_Log("[rollback] fallback to TCP lockstep (slave UDP bind/peer IP failed)\n");
            goto send_ready;
        }
        memset(&g_rb.peer_addr, 0, sizeof(g_rb.peer_addr));
        g_rb.peer_addr.sin_family = AF_INET;
        g_rb.peer_addr.sin_port = htons((uint16_t)host_udp_port);
        if (inet_pton(AF_INET, peer_ip, &g_rb.peer_addr.sin_addr) != 1) {
            rb_close_socket();
            Host_Log("[rollback] fallback to TCP lockstep (invalid peer IP '%s')\n", peer_ip);
            goto send_ready;
        }
        g_rb.has_peer_addr = 1;
    }

    /* UDP reachability + RTT probe: Slave PING -> Master PONG -> Slave PONG_ACK. */
    {
        uint64_t t0 = rb_now_ms();
        uint64_t last_send = 0;
        uint16_t last_slave_ts = 0;
        uint16_t last_master_ts = 0;
        while (rb_now_ms() - t0 < RB_PROBE_MS) {
            uint8_t buf[RB_PKT_MAX];
            struct sockaddr_in from;
            uint64_t now = rb_now_ms();

            if (g_rb.sim_probe) {
                rb_flush_delayed_tx(now);
            }
            Host_PumpNetworkTick();
            if (!Host_SioIsConnected()) {
                udp_ok = 0;
                break;
            }
            if (!g_rb.is_master && now - last_send >= 40u) {
                if (udp_ok) {
                    rb_send_probe_pkt(RB_PKT_PONG_ACK, last_slave_ts, last_master_ts);
                } else {
                    last_slave_ts = rb_ts_now(now);
                    rb_send_probe_pkt(RB_PKT_PING, last_slave_ts, 0u);
                }
                last_send = now;
            } else if (g_rb.is_master && g_rb.has_peer_addr && !udp_ok && now - last_send >= 40u) {
                last_master_ts = rb_ts_now(now);
                rb_send_probe_pkt(RB_PKT_PONG, last_slave_ts, last_master_ts);
                last_send = now;
            }
            while ((n = rb_recv_one(buf, sizeof(buf), &from)) > 0) {
                uint8_t type = buf[2];
                uint16_t s_ts = (n >= RB_PROBE_SIZE) ? get_le16(buf + RB_HDR_SIZE + 0) : 0u;
                uint16_t m_ts = (n >= RB_PROBE_SIZE) ? get_le16(buf + RB_HDR_SIZE + 2) : 0u;
                if (g_rb.is_master) {
                    if (type == RB_PKT_PING) {
                        g_rb.peer_addr = from;
                        g_rb.has_peer_addr = 1;
                        last_slave_ts = s_ts;
                        last_master_ts = rb_ts_now(now);
                        rb_send_probe_pkt(RB_PKT_PONG, last_slave_ts, last_master_ts);
                        last_send = now;
                    } else if (type == RB_PKT_PONG_ACK) {
                        uint16_t rtt = (uint16_t)(rb_ts_now(now) - m_ts);
                        g_rb.peer_addr = from;
                        g_rb.has_peer_addr = 1;
                        if (n >= RB_PROBE_SIZE && rtt <= 2000u) {
                            probe_rtt_ms = (int)rtt;
                        }
                        udp_ok = 1;
                    }
                } else {
                    if (type == RB_PKT_PONG) {
                        uint16_t rtt = (uint16_t)(rb_ts_now(now) - s_ts);
                        last_master_ts = m_ts;
                        probe_slave_ts = s_ts;
                        probe_master_ts = m_ts;
                        if (n >= RB_PROBE_SIZE && rtt <= 2000u) {
                            probe_rtt_ms = (int)rtt;
                        }
                        udp_ok = 1;
                        rb_send_probe_pkt(RB_PKT_PONG_ACK, s_ts, m_ts);
                        rb_send_probe_pkt(RB_PKT_PONG_ACK, s_ts, m_ts);
                        last_send = now;
                    }
                }
            }
            if (udp_ok) {
                break;
            }
            SDL_Delay(2);
        }
    }

send_ready:
    ready_tx = udp_ok ? 1u : 0u;
    if (Host_SioSendRbFrame(SIO_MSG_RB_READY, &ready_tx, RB_READY_SIZE) != 0 ||
        rb_wait_tcp_frame_ex(SIO_MSG_RB_READY, &ready_rx, RB_READY_SIZE, RB_SETUP_MS,
                             (!g_rb.is_master && udp_ok), probe_slave_ts, probe_master_ts) != RB_READY_SIZE ||
        !udp_ok || !ready_rx) {
        rb_close_socket();
        Host_Log("[rollback] fallback to TCP lockstep (udp_ok=%d peer_ready=%u)\n",
                 udp_ok, (unsigned)ready_rx);
        return 0;
    }

    if (cfg->lan_input_delay < 0) {
        delay = AcRollback_AutoDelayFromRtt(probe_rtt_ms >= 0 ? probe_rtt_ms : 0);
        delay_auto = 1;
    } else {
        delay = clamp_i32(cfg->lan_input_delay, 0, 4);
        delay_auto = 0;
    }

    if (AcRollbackCore_InitEx(&g_rb.core, state_size, delay, (int)max_rb, fast_mode) != 0) {
        rb_close_socket();
        Host_Log("[rollback] fallback to TCP lockstep (snapshot alloc failed)\n");
        return 0;
    }

    rb_reset_telemetry(fast_mode ? HOST_NET_RB_FAST : HOST_NET_ROLLBACK);
    g_rb.delay_auto = delay_auto;
    if (probe_rtt_ms >= 0) {
        rb_record_rtt_sample(probe_rtt_ms);
    }
    g_rb.active = 1;
    g_rb.peer_ended = 0;
    g_rb.last_rx_ms = rb_now_ms();
    g_rb.last_tx_ms = g_rb.last_rx_ms;
    g_rb.last_log_frame = -1;
    Host_Log("[rollback] active (mode=%s, UDP port=%d, delay=%d%s, probe_rtt=%dms, max_rb=%d, role=%s, sid=%08X, sim=%d/%d/%d%%)\n",
             fast_mode ? "rb-fast" : "rollback",
             g_rb.udp_port, g_rb.core.input_delay, delay_auto ? "(auto)" : "",
             probe_rtt_ms, g_rb.core.max_rollback,
             g_rb.is_master ? "master" : "slave", g_rb.session_id,
             g_rb.sim_latency_ms, g_rb.sim_jitter_ms, g_rb.sim_loss_pct);
    return 1;
}

int Host_RollbackIsActive(void) {
    return g_rb.active;
}

void Host_RollbackPollRx(void) {
    uint8_t buf[RB_PKT_MAX];
    struct sockaddr_in from;
    uint64_t now;
    int n;

    if (!g_rb.active) {
        return;
    }
    now = rb_now_ms();
    rb_flush_delayed_tx(now);

    while ((n = rb_recv_one(buf, sizeof(buf), &from)) > 0) {
        uint8_t type = buf[2];
        g_rb.last_rx_ms = now;
        if (type == RB_PKT_INPUT) {
            rb_handle_input_pkt(buf, n, now);
        } else if (type == RB_PKT_PING) {
            uint16_t s_ts = (n >= RB_PROBE_SIZE) ? get_le16(buf + RB_HDR_SIZE + 0) : 0u;
            rb_send_probe_pkt(RB_PKT_PONG, s_ts, rb_ts_now(now));
        } else if (type == RB_PKT_END) {
            g_rb.peer_ended = 1;
        }
    }
}

int Host_RollbackPoll(void) {
    uint64_t now;

    if (!g_rb.active) {
        return 0;
    }
    Host_RollbackPollRx();
    now = rb_now_ms();
    if (!Host_SioIsConnected() && !g_rb.peer_ended) {
        Host_Log("[rollback] peer TCP disconnected\n");
        return -1;
    }
    if (!g_rb.peer_ended && now - g_rb.last_rx_ms >= RB_TIMEOUT_MS) {
        Host_Log("[rollback] peer UDP timeout (%llu ms)\n",
                 (unsigned long long)(now - g_rb.last_rx_ms));
        return -1;
    }
    return 0;
}

int32_t Host_RollbackNeedsResim(void) {
    return g_rb.active ? AcRollbackCore_NeedsRollback(&g_rb.core) : -1;
}

int32_t Host_RollbackCurrentFrame(void) {
    return g_rb.active ? g_rb.core.current_frame : 0;
}

void *Host_RollbackAllocSnapshot(int32_t frame) {
    return g_rb.active ? AcRollbackCore_AllocSnapshot(&g_rb.core, frame) : NULL;
}

void *Host_RollbackGetSnapshot(int32_t frame) {
    return g_rb.active ? AcRollbackCore_GetSnapshot(&g_rb.core, frame) : NULL;
}

void Host_RollbackBeginResim(void) {
    if (g_rb.active) {
        g_rb.resim_t0_ns = SDL_GetTicksNS();
    }
}

void Host_RollbackPrepareResimFrame(int32_t frame, AcRbInput *out_local, AcRbInput *out_remote) {
    if (g_rb.active) {
        AcRollbackCore_PrepareResimFrame(&g_rb.core, frame, out_local, out_remote);
    }
}

void Host_RollbackFinishResim(int32_t rollback_from) {
    if (g_rb.active) {
        int32_t depth = g_rb.core.current_frame - rollback_from;
        if (depth > g_rb.tick_rb_depth) {
            g_rb.tick_rb_depth = depth;
        }
        if (g_rb.resim_t0_ns != 0) {
            uint64_t elapsed_ns = SDL_GetTicksNS() - g_rb.resim_t0_ns;
            uint32_t us = (uint32_t)(elapsed_ns / 1000ULL);
            g_rb.resim_total_us += (uint64_t)us;
            if (us > g_rb.resim_max_us) {
                g_rb.resim_max_us = us;
            }
            g_rb.resim_t0_ns = 0;
        }
        AcRollbackCore_FinishResim(&g_rb.core, rollback_from);
    }
}

int Host_RollbackCanAdvance(void) {
    return g_rb.active ? AcRollbackCore_CanAdvance(&g_rb.core) : 1;
}

int Host_RollbackWaitToAdvance(void) {
    if (!g_rb.active) {
        return 0;
    }
    if (!AcRollbackCore_CanAdvance(&g_rb.core)) {
        g_rb.core.stall_count++;
    }
    while (!AcRollbackCore_CanAdvance(&g_rb.core)) {
        uint64_t now;
        if (Host_RollbackPoll() < 0) {
            return -1;
        }
        if (AcRollbackCore_NeedsRollback(&g_rb.core) >= 0) {
            return 0;
        }
        now = rb_now_ms();
        if (now - g_rb.last_tx_ms >= 16u) {
            Host_RollbackSendInputs();
        }
        Host_PumpNetworkTick();
        SDL_Delay(1);
    }
    return 0;
}

void Host_RollbackAdvanceInput(const AcRbInput *raw_local, AcRbInput *out_local, AcRbInput *out_remote) {
    if (g_rb.active) {
        AcRollbackCore_AdvanceInput(&g_rb.core, raw_local, out_local, out_remote);
    }
}

void Host_RollbackRecordHash(int32_t frame, uint32_t hash) {
    if (g_rb.active) {
        AcRollbackCore_RecordHash(&g_rb.core, frame, hash);
    }
}

void Host_RollbackSendInputs(void) {
    uint8_t pkt[RB_PKT_MAX];
    int32_t newest = -1;
    int32_t ack = -1;
    int32_t sync_f = -1;
    uint32_t sync_h = 0;
    int8_t adv = 0;
    AcRbInput inputs[RB_REDUNDANCY];
    uint64_t now;
    uint16_t tx_ts;
    uint16_t echo_ts = 0xFFFFu;
    int count;
    int i;

    if (!g_rb.active) {
        return;
    }
    Host_RollbackPollRx();
    now = rb_now_ms();
    tx_ts = rb_ts_now(now);
    if (g_rb.have_peer_ts) {
        uint64_t hold = (now >= g_rb.peer_rx_ms) ? (now - g_rb.peer_rx_ms) : 0u;
        if (hold > 5000u) {
            hold = 5000u;
        }
        echo_ts = (uint16_t)((g_rb.peer_tx_ms_lo + (uint16_t)hold) & 0xFFFFu);
        if (echo_ts == 0xFFFFu) {
            echo_ts = 0xFFFEu;
        }
    }
    count = AcRollbackCore_BuildInputPacket(&g_rb.core, &newest, &ack, &sync_f, &sync_h,
                                            &adv, inputs, RB_REDUNDANCY);
    rb_build_hdr(pkt, RB_PKT_INPUT, (uint8_t)count);
    put_le32(pkt + RB_HDR_SIZE + 0, (uint32_t)newest);
    put_le32(pkt + RB_HDR_SIZE + 4, (uint32_t)ack);
    put_le32(pkt + RB_HDR_SIZE + 8, (uint32_t)sync_f);
    put_le32(pkt + RB_HDR_SIZE + 12, sync_h);
    pkt[RB_HDR_SIZE + 16] = (uint8_t)adv;
    put_le16(pkt + RB_HDR_SIZE + 17, g_rb.tx_seq++);
    put_le16(pkt + RB_HDR_SIZE + 19, tx_ts);
    put_le16(pkt + RB_HDR_SIZE + 21, echo_ts);
    for (i = 0; i < count; i++) {
        uint8_t *ip = pkt + RB_HDR_SIZE + RB_INPUT_HDR + i * RB_INPUT_WIRE_SIZE;
        put_le16(ip + 0, inputs[i].buttons);
        ip[2] = (uint8_t)inputs[i].move_fwd;
        ip[3] = (uint8_t)inputs[i].move_left;
        ip[4] = (uint8_t)inputs[i].yaw;
        ip[5] = (uint8_t)inputs[i].pitch;
        ip[6] = inputs[i].flags;
    }
    g_rb.last_tx_ms = now;
    rb_send_packet(pkt, RB_HDR_SIZE + RB_INPUT_HDR + count * RB_INPUT_WIRE_SIZE, 1);

    if (g_rb.core.current_frame != g_rb.last_sample_frame) {
        uint8_t flags = 0u;
        int cur_rtt = g_rb.rtt_valid ? ((g_rb.rtt_q4 + 8) >> 4) : 0;
        int cur_loss = g_rb.loss.loss_pct;
        if (g_rb.core.stall_count > g_rb.prev_sample_stalls) {
            flags |= HOST_NET_FLAG_STALL;
        }
        if (cur_loss > g_rb.prev_sample_loss_pct || (cur_loss > 0 && g_rb.tick_rb_depth > 0)) {
            flags |= HOST_NET_FLAG_LOSS;
        }
        if (g_rb.core.desync_count > 0) {
            flags |= HOST_NET_FLAG_DESYNC;
        }
        rb_push_hist((uint16_t)(cur_rtt > 65535 ? 65535 : cur_rtt),
                     (uint8_t)(g_rb.tick_rb_depth > 255 ? 255 : g_rb.tick_rb_depth),
                     flags);
        g_rb.prev_sample_stalls = g_rb.core.stall_count;
        g_rb.prev_sample_loss_pct = cur_loss;
        g_rb.tick_rb_depth = 0;
        g_rb.last_sample_frame = g_rb.core.current_frame;
    }

    if (g_rb.core.confirmed_frame >= g_rb.last_log_frame + 50) {
        int rtt = g_rb.rtt_valid ? ((g_rb.rtt_q4 + 8) >> 4) : -1;
        int jit = g_rb.rtt_valid ? ((g_rb.jitter_q4 + 8) >> 4) : 0;
        g_rb.last_log_frame = g_rb.core.confirmed_frame;
        Host_Log("[rollback] stats: frames=%d confirmed=%d rtt=%dms jit=%dms loss=%d%% rollbacks=%u max_depth=%d stalls=%u desyncs=%u verified=%d resim_max=%uus\n",
                 g_rb.core.current_frame, g_rb.core.confirmed_frame,
                 rtt, jit, g_rb.loss.loss_pct,
                 g_rb.core.rollback_count, g_rb.core.max_rollback_depth,
                 g_rb.core.stall_count, g_rb.core.desync_count,
                 g_rb.core.last_verified_frame, g_rb.resim_max_us);
    }
}

int64_t Host_RollbackSuggestedNudgeNs(void) {
    return g_rb.active ? AcRollbackCore_SuggestedNudgeNs(&g_rb.core) : 0;
}

int Host_RollbackConfirmFrame(int32_t frame) {
    if (!g_rb.active) {
        return 0;
    }
    while (g_rb.core.remote_recv_frame < frame) {
        uint64_t now;
        if (Host_RollbackPoll() < 0) {
            return -1;
        }
        now = rb_now_ms();
        if (now - g_rb.last_tx_ms >= 16u) {
            Host_RollbackSendInputs();
        }
        Host_PumpNetworkTick();
        SDL_Delay(1);
    }
    return 0;
}

void Host_RollbackEndMatch(int32_t final_frame) {
    if (!g_rb.active) {
        rb_close_socket();
        AcRollbackCore_Destroy(&g_rb.core);
        return;
    }
    if (final_frame >= 0 && Host_SioIsConnected()) {
        uint64_t t0 = rb_now_ms();
        while (rb_now_ms() - t0 < 300u) {
            uint8_t buf[RB_PKT_MAX];
            struct sockaddr_in from;
            int n;
            Host_RollbackSendInputs();
            rb_send_ctrl_pkt(RB_PKT_END);
            rb_flush_delayed_tx(rb_now_ms());
            while ((n = rb_recv_one(buf, sizeof(buf), &from)) > 0) {
                if (buf[2] == RB_PKT_INPUT) {
                    rb_handle_input_pkt(buf, n, rb_now_ms());
                } else if (buf[2] == RB_PKT_END) {
                    g_rb.peer_ended = 1;
                }
            }
            if (g_rb.core.peer_ack_frame >= final_frame && g_rb.peer_ended) {
                break;
            }
            Host_PumpNetworkTick();
            SDL_Delay(10);
        }
    }
    {
        int rtt = g_rb.rtt_valid ? ((g_rb.rtt_q4 + 8) >> 4) : -1;
        int jit = g_rb.rtt_valid ? ((g_rb.jitter_q4 + 8) >> 4) : 0;
        uint32_t resim_avg = g_rb.core.rollback_count
            ? (uint32_t)(g_rb.resim_total_us / (uint64_t)g_rb.core.rollback_count)
            : 0u;
        Host_Log("[rollback] match end: frames=%d confirmed=%d rtt=%dms jit=%dms loss=%d%% rollbacks=%u max_depth=%d stalls=%u desyncs=%u first_desync=%d verified=%d resim_avg=%uus resim_max=%uus\n",
                 g_rb.core.current_frame, g_rb.core.confirmed_frame,
                 rtt, jit, g_rb.loss.loss_pct,
                 g_rb.core.rollback_count, g_rb.core.max_rollback_depth,
                 g_rb.core.stall_count, g_rb.core.desync_count,
                 g_rb.core.first_desync_frame, g_rb.core.last_verified_frame,
                 resim_avg, g_rb.resim_max_us);
    }
    g_rb.active = 0;
    g_rb.in_match = 0;
    g_rb.net_mode = HOST_NET_NONE;
    rb_close_socket();
    AcRollbackCore_Destroy(&g_rb.core);
}

void Host_NetBeginLockstep(int was_fallback) {
    rb_reset_telemetry(was_fallback ? HOST_NET_ORIGINAL_FALLBACK : HOST_NET_ORIGINAL);
}

void Host_NetLockstepTick(void) {
    int rtt = -1;
    int jit = 0;
    if (!g_rb.in_match) {
        return;
    }
    if (Host_SioGetLatencyStats(&rtt, &jit) && rtt >= 0) {
        g_rb.rtt_valid = 1;
        g_rb.rtt_q4 = rtt << 4;
        g_rb.jitter_q4 = jit << 4;
    } else {
        rtt = 0;
    }
    rb_push_hist((uint16_t)(rtt > 65535 ? 65535 : rtt), 0u, 0u);
}

void Host_NetEndLockstep(void) {
    if (!g_rb.active) {
        g_rb.in_match = 0;
        g_rb.net_mode = HOST_NET_NONE;
    }
}

void Host_NetGetTelemetry(HostNetTelemetry *out) {
    int i;
    if (!out) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->in_match = g_rb.in_match;
    out->mode = g_rb.net_mode;
    out->rtt_ms = g_rb.rtt_valid ? ((g_rb.rtt_q4 + 8) >> 4) : -1;
    out->jitter_ms = g_rb.rtt_valid ? ((g_rb.jitter_q4 + 8) >> 4) : 0;
    out->first_desync_frame = -1;
    if (g_rb.active) {
        out->loss_pct = g_rb.loss.loss_pct;
        out->input_delay = g_rb.core.input_delay;
        out->delay_auto = g_rb.delay_auto;
        out->max_rb_depth = g_rb.core.max_rollback_depth;
        out->rollbacks = g_rb.core.rollback_count;
        out->stalls = g_rb.core.stall_count;
        out->desyncs = g_rb.core.desync_count;
        out->first_desync_frame = g_rb.core.first_desync_frame;
    } else {
        out->loss_pct = -1;
    }
    out->sample_count = g_rb.hist_count;
    for (i = 0; i < g_rb.hist_count; i++) {
        int idx = (g_rb.hist_head - g_rb.hist_count + i + HOST_NETGRAPH_SAMPLES) % HOST_NETGRAPH_SAMPLES;
        out->samples[i] = g_rb.hist[idx];
    }
    if (out->sample_count > 0) {
        out->last_rb_depth = (int)out->samples[out->sample_count - 1].rb_depth;
    }
}
