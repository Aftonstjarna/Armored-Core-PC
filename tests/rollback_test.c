#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        exit(1); \
    } \
} while (0)

#include "host/config.h"
#include "host/host.h"
#include "host/rollback.h"
#include "host/sio_lan.h"

/* Minimal stubs so tests/rollback_test.c links host/rollback.c without the full runtime. */
static AcConfig g_test_cfg;
static int g_test_desync_logs;

AcConfig *Host_Config(void) { return &g_test_cfg; }
void Host_Log(const char *fmt, ...) {
    if (fmt && strstr(fmt, "DESYNC")) {
        g_test_desync_logs++;
    }
}
void Host_PumpNetworkTick(void) {}
int Host_SioIsConnected(void) { return 0; }
int Host_SioGetPort(void) { return HOST_SIO_DEFAULT_PORT; }
int Host_SioGetPeerIp(char *out, size_t out_sz) {
    if (out && out_sz > 0) out[0] = '\0';
    return -1;
}
int Host_SioGetLatencyStats(int *out_rtt_ms, int *out_jitter_ms) {
    if (out_rtt_ms) *out_rtt_ms = -1;
    if (out_jitter_ms) *out_jitter_ms = 0;
    return 0;
}
int Host_SioSendRbFrame(uint8_t msg_type, const uint8_t *payload, uint8_t len) {
    (void)msg_type; (void)payload; (void)len;
    return -1;
}
int Host_SioPopRbFrame(uint8_t msg_type, uint8_t *out, uint8_t max_len) {
    (void)msg_type; (void)out; (void)max_len;
    return -1;
}

/* Deterministic toy 2-player combat state for rollback verification. */
typedef struct {
    int32_t x[2];
    int32_t y[2];
    int32_t vx[2];
    int32_t yaw[2];
    int32_t pitch[2];
    int32_t hp[2];
    uint32_t rng;
} ToyState;

static void toy_init(ToyState *s) {
    s->x[0] = 0;
    s->x[1] = 1000;
    s->y[0] = 0;
    s->y[1] = 0;
    s->vx[0] = 0;
    s->vx[1] = 0;
    s->yaw[0] = 0;
    s->yaw[1] = 0;
    s->pitch[0] = 0;
    s->pitch[1] = 0;
    s->hp[0] = 5000;
    s->hp[1] = 5000;
    s->rng = 1u;
}

static void toy_step(ToyState *s, const AcRbInput *p0, const AcRbInput *p1) {
    const AcRbInput *pads[2] = { p0, p1 };
    int i;
    s->rng = s->rng * 1103515245u + 12345u;
    for (i = 0; i < 2; i++) {
        if (pads[i]->flags & AC_RB_IN_ANALOG_MOVE) {
            s->vx[i] += AcRb_DequantizeAxis(pads[i]->move_fwd) / 256;
            s->y[i]  += AcRb_DequantizeAxis(pads[i]->move_left) / 256;
        } else {
            if (pads[i]->buttons & 1u) s->vx[i] += 3;
            if (pads[i]->buttons & 2u) s->vx[i] -= 3;
        }
        s->yaw[i]   += AcRb_DequantizeAxis(pads[i]->yaw) / 512;
        s->pitch[i] += AcRb_DequantizeAxis(pads[i]->pitch) / 512;
        if (pads[i]->buttons & 4u) s->hp[1 - i] -= (int32_t)((s->rng >> 16) & 7u) + 1;
        s->x[i] += s->vx[i];
        s->vx[i] -= s->vx[i] / 8;
    }
}

static uint32_t toy_hash(const ToyState *s) {
    const uint8_t *b = (const uint8_t *)s;
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < sizeof(*s); i++) {
        h ^= b[i];
        h *= 16777619u;
    }
    return h;
}

static uint32_t xorshift(uint32_t *st) {
    uint32_t x = *st ? *st : 0x12345678u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *st = x;
    return x;
}

typedef struct {
    int used;
    int deliver_at;
    int to_peer;
    int32_t newest;
    int32_t ack;
    int32_t sync_f;
    uint32_t sync_h;
    int8_t adv;
    int count;
    AcRbInput inputs[RB_REDUNDANCY];
} NetPkt;

#define NET_Q_SIZE 256

static AcRbInput gen_input(uint32_t tick, int player) {
    AcRbInput in;
    memset(&in, 0, sizeof(in));
    if (((tick + (uint32_t)player * 3u) % 7u) < 3u) in.buttons |= 1u;
    if (((tick + (uint32_t)player * 5u) % 11u) < 2u) in.buttons |= 2u;
    if (((tick + (uint32_t)player * 2u) % 5u) == 0u) in.buttons |= 4u;
    if (((tick + (uint32_t)player) % 3u) != 0u) {
        int32_t fwd = (int32_t)(((tick * 73u + (uint32_t)player * 911u) % 8193u)) - 4096;
        int32_t left = (int32_t)(((tick * 137u + (uint32_t)player * 541u) % 8193u)) - 4096;
        in.move_fwd = AcRb_QuantizeAxis(fwd);
        in.move_left = AcRb_QuantizeAxis(left);
        in.flags |= AC_RB_IN_ANALOG_MOVE;
    }
    in.yaw = AcRb_QuantizeAxis((int32_t)(((tick * 53u + (uint32_t)player * 313u) % 8193u)) - 4096);
    in.pitch = AcRb_QuantizeAxis((int32_t)(((tick * 29u + (uint32_t)player * 617u) % 8193u)) - 4096);
    return in;
}

static void run_sim_scenario(const char *name, int total_frames, int delay, int max_rb,
                             int base_lat, int jitter, int loss_pct, int inject_desync_frame) {
    AcRollbackCore peers[2];
    ToyState state[2];
    ToyState truth;
    NetPkt netq[NET_Q_SIZE];
    uint32_t rng = 0xC0DEC0DEu ^ (uint32_t)(base_lat * 31 + loss_pct * 7 + delay * 13);
    int tick;
    int finished_all = 0;

    memset(netq, 0, sizeof(netq));
    g_test_desync_logs = 0;
    toy_init(&truth);
    for (int p = 0; p < 2; p++) {
        CHECK(AcRollbackCore_Init(&peers[p], sizeof(ToyState), delay, max_rb) == 0);
        toy_init(&state[p]);
    }

    for (tick = 0; tick < total_frames * (base_lat + 2) + 80; tick++) {
        /* Deliver due packets. */
        for (int i = 0; i < NET_Q_SIZE; i++) {
            if (netq[i].used && netq[i].deliver_at <= tick) {
                NetPkt *k = &netq[i];
                AcRollbackCore_OnRemotePacket(&peers[k->to_peer], k->newest, k->ack,
                                              k->sync_f, k->sync_h, k->adv,
                                              k->inputs, k->count);
                k->used = 0;
            }
        }

        for (int p = 0; p < 2; p++) {
            int32_t rb_from;
            /* Handle rollbacks. */
            while ((rb_from = AcRollbackCore_NeedsRollback(&peers[p])) >= 0) {
                const ToyState *snap = (const ToyState *)AcRollbackCore_GetSnapshot(&peers[p], rb_from);
                int32_t cur_f = peers[p].current_frame;
                CHECK(snap != NULL);
                state[p] = *snap;
                for (int32_t rf = rb_from; rf < cur_f; rf++) {
                    ToyState *ws = (ToyState *)AcRollbackCore_AllocSnapshot(&peers[p], rf);
                    AcRbInput lp, rp;
                    *ws = state[p];
                    AcRollbackCore_PrepareResimFrame(&peers[p], rf, &lp, &rp);
                    if (p == 0) toy_step(&state[p], &lp, &rp);
                    else        toy_step(&state[p], &rp, &lp);
                    if (inject_desync_frame >= 0 && p == 1 && rf == inject_desync_frame) {
                        state[p].hp[0] -= 1;
                    }
                    AcRollbackCore_RecordHash(&peers[p], rf, toy_hash(&state[p]));
                }
                AcRollbackCore_FinishResim(&peers[p], rb_from);
            }

            /* Advance if under total_frames and within rollback window. */
            if (peers[p].current_frame < total_frames) {
                if (!AcRollbackCore_CanAdvance(&peers[p])) {
                    peers[p].stall_count++;
                } else {
                    int32_t f = peers[p].current_frame;
                    ToyState *ws = (ToyState *)AcRollbackCore_AllocSnapshot(&peers[p], f);
                    AcRbInput raw = gen_input((uint32_t)f, p);
                    AcRbInput lp, rp;
                    *ws = state[p];
                    AcRollbackCore_AdvanceInput(&peers[p], &raw, &lp, &rp);
                    if (p == 0) toy_step(&state[p], &lp, &rp);
                    else        toy_step(&state[p], &rp, &lp);
                    if (inject_desync_frame >= 0 && p == 1 && f == inject_desync_frame) {
                        state[p].hp[0] -= 1;
                    }
                    AcRollbackCore_RecordHash(&peers[p], f, toy_hash(&state[p]));
                }
            }

            /* Emit redundant input packet (even while stalled or draining). */
            if (loss_pct == 0 || (int)(xorshift(&rng) % 100u) >= loss_pct) {
                for (int i = 0; i < NET_Q_SIZE; i++) {
                    if (!netq[i].used) {
                        int d = base_lat;
                        if (jitter > 0) {
                            d += (int)(xorshift(&rng) % (uint32_t)(jitter * 2 + 1)) - jitter;
                            if (d < 0) d = 0;
                        }
                        netq[i].used = 1;
                        netq[i].deliver_at = tick + d;
                        netq[i].to_peer = 1 - p;
                        netq[i].count = AcRollbackCore_BuildInputPacket(
                            &peers[p], &netq[i].newest, &netq[i].ack,
                            &netq[i].sync_f, &netq[i].sync_h, &netq[i].adv,
                            netq[i].inputs, RB_REDUNDANCY);
                        break;
                    }
                }
            }
        }

        if (peers[0].confirmed_frame >= total_frames - 1 &&
            peers[1].confirmed_frame >= total_frames - 1) {
            finished_all = 1;
            break;
        }
    }

    CHECK(finished_all);

    /* Compute ground truth using the exact delayed input streams. */
    {
        AcRbInput zero;
        memset(&zero, 0, sizeof(zero));
        for (int f = 0; f < total_frames; f++) {
            AcRbInput p0 = (f < delay) ? zero : gen_input((uint32_t)(f - delay), 0);
            AcRbInput p1 = (f < delay) ? zero : gen_input((uint32_t)(f - delay), 1);
            toy_step(&truth, &p0, &p1);
        }
    }

    if (inject_desync_frame >= 0) {
        CHECK(peers[0].desync_count > 0 || peers[1].desync_count > 0);
        CHECK(g_test_desync_logs > 0);
        printf("[PASS] %-28s desync detected (p0=%u@%d p1=%u@%d)\n",
               name, peers[0].desync_count, peers[0].first_desync_frame,
               peers[1].desync_count, peers[1].first_desync_frame);
    } else {
        CHECK(memcmp(&state[0], &truth, sizeof(truth)) == 0);
        CHECK(memcmp(&state[1], &truth, sizeof(truth)) == 0);
        CHECK(peers[0].desync_count == 0);
        CHECK(peers[1].desync_count == 0);
        if (base_lat > 0 || loss_pct > 0) {
            CHECK(peers[0].rollback_count + peers[1].rollback_count > 0);
        } else if (delay >= 1) {
            CHECK(peers[0].rollback_count == 0 && peers[1].rollback_count == 0);
        }
        printf("[PASS] %-28s frames=%d rb=%u/%u max=%d/%d stalls=%u/%u desyncs=0\n",
               name, total_frames,
               peers[0].rollback_count, peers[1].rollback_count,
               peers[0].max_rollback_depth, peers[1].max_rollback_depth,
               peers[0].stall_count, peers[1].stall_count);
    }

    AcRollbackCore_Destroy(&peers[0]);
    AcRollbackCore_Destroy(&peers[1]);
}

static void test_helpers(void) {
    /* Auto delay thresholds from probe RTT. */
    CHECK(AcRollback_AutoDelayFromRtt(0) == 0);
    CHECK(AcRollback_AutoDelayFromRtt(45) == 0);
    CHECK(AcRollback_AutoDelayFromRtt(89) == 0);
    CHECK(AcRollback_AutoDelayFromRtt(90) == 1);
    CHECK(AcRollback_AutoDelayFromRtt(179) == 1);
    CHECK(AcRollback_AutoDelayFromRtt(180) == 2);
    CHECK(AcRollback_AutoDelayFromRtt(250) == 2);
    printf("[PASS] auto_delay_thresholds\n");

    /* Loss tracker: clean, 10% drops, out-of-order recovery, 16-bit wraparound. */
    {
        AcLossTracker lt;
        uint16_t s;
        AcLossTracker_Reset(&lt);
        for (s = 0; s < 40; s++) {
            AcLossTracker_OnSeq(&lt, s);
        }
        CHECK(lt.loss_pct == 0);

        AcLossTracker_Reset(&lt);
        for (s = 0; s < 60; s++) {
            if ((s % 10) == 5) continue;
            AcLossTracker_OnSeq(&lt, s);
        }
        CHECK(lt.loss_pct >= 9 && lt.loss_pct <= 11);

        /* Recover dropped seqs out-of-order -> back to 0% loss. */
        for (s = 5; s < 60; s += 10) {
            AcLossTracker_OnSeq(&lt, s);
        }
        CHECK(lt.loss_pct == 0);

        /* Wrap across 65535 -> 0 cleanly. */
        AcLossTracker_Reset(&lt);
        for (s = 65520; s != 20; s++) {
            AcLossTracker_OnSeq(&lt, s);
        }
        CHECK(lt.loss_pct == 0);
        printf("[PASS] loss_tracker\n");
    }

    /* Fast rollback disables pacing nudge even when ahead. */
    {
        AcRollbackCore bal, fast;
        AcRbInput zero, lp, rp;
        memset(&zero, 0, sizeof(zero));
        CHECK(AcRollbackCore_InitEx(&bal, 16, 0, 6, 0) == 0);
        CHECK(AcRollbackCore_InitEx(&fast, 16, 0, 6, 1) == 0);
        AcRollbackCore_OnRemotePacket(&bal, -1, -1, -1, 0, -4, NULL, 0);
        AcRollbackCore_OnRemotePacket(&fast, -1, -1, -1, 0, -4, NULL, 0);
        for (int i = 0; i < 4; i++) {
            AcRollbackCore_AdvanceInput(&bal, &zero, &lp, &rp);
            AcRollbackCore_AdvanceInput(&fast, &zero, &lp, &rp);
        }
        CHECK(AcRollbackCore_SuggestedNudgeNs(&bal) > 0);
        CHECK(AcRollbackCore_SuggestedNudgeNs(&fast) == 0);
        AcRollbackCore_Destroy(&bal);
        AcRollbackCore_Destroy(&fast);
        printf("[PASS] fast_rollback_no_nudge\n");
    }

    /* Gentle phase-alignment nudge engages at 1-tick skew (diff_q8 >= 256). */
    {
        AcRollbackCore c;
        AcRbInput zero, lp, rp;
        memset(&zero, 0, sizeof(zero));
        CHECK(AcRollbackCore_InitEx(&c, 16, 0, 6, 0) == 0);
        /* Advance frame 0 with no remote input: local_adv = (1 - 1) - (-1) = 1. */
        AcRollbackCore_AdvanceInput(&c, &zero, &lp, &rp);
        AcRollbackCore_OnRemotePacket(&c, -1, -1, -1, 0, 1, NULL, 0);
        /* diff_q8 = 256 - 256 = 0 -> no nudge. */
        CHECK(AcRollbackCore_SuggestedNudgeNs(&c) == 0);
        /* Reset smoothed remote_adv to 0 via fresh init: diff_q8 = 256 - 0 = 256 -> nudge > 0. */
        AcRollbackCore_Destroy(&c);
        CHECK(AcRollbackCore_InitEx(&c, 16, 0, 6, 0) == 0);
        AcRollbackCore_AdvanceInput(&c, &zero, &lp, &rp);
        AcRollbackCore_OnRemotePacket(&c, -1, -1, -1, 0, 0, NULL, 0);
        CHECK(AcRollbackCore_SuggestedNudgeNs(&c) > 0);
        AcRollbackCore_Destroy(&c);
        printf("[PASS] nudge_1tick_threshold\n");
    }

    /* Sync-hash fallback emits confirmed_frame - 1 when confirmed_frame hash is not yet recorded. */
    {
        AcRollbackCore c;
        AcRbInput zero, lp, rp;
        AcRbInput inputs[RB_REDUNDANCY];
        AcRbInput rin;
        int32_t newest = -1, ack = -1, sync_f = -1;
        uint32_t sync_h = 0u;
        int8_t adv = 0;

        memset(&zero, 0, sizeof(zero));
        memset(&rin, 0, sizeof(rin));
        CHECK(AcRollbackCore_InitEx(&c, 16, 0, 6, 0) == 0);
        /* Frame 0 simulated, confirmed, and hashed. */
        AcRollbackCore_OnRemotePacket(&c, 0, -1, -1, 0, 0, &rin, 1);
        AcRollbackCore_AdvanceInput(&c, &zero, &lp, &rp);
        AcRollbackCore_RecordHash(&c, 0, 0xCAFEBABEu);
        /* Frame 1 remote arrives, AdvanceInput confirms frame 1 BEFORE RecordHash(1, ...). */
        AcRollbackCore_OnRemotePacket(&c, 1, 0, -1, 0, 0, &rin, 1);
        AcRollbackCore_AdvanceInput(&c, &zero, &lp, &rp);
        CHECK(c.confirmed_frame == 1);
        (void)AcRollbackCore_BuildInputPacket(&c, &newest, &ack, &sync_f, &sync_h,
                                              &adv, inputs, RB_REDUNDANCY);
        CHECK(sync_f == 0);
        CHECK(sync_h == 0xCAFEBABEu);
        /* Once frame 1 hash is recorded, packet emits frame 1. */
        AcRollbackCore_RecordHash(&c, 1, 0xDEADBEEFu);
        (void)AcRollbackCore_BuildInputPacket(&c, &newest, &ack, &sync_f, &sync_h,
                                              &adv, inputs, RB_REDUNDANCY);
        CHECK(sync_f == 1);
        CHECK(sync_h == 0xDEADBEEFu);
        AcRollbackCore_Destroy(&c);
        printf("[PASS] sync_hash_prev_fallback\n");
    }

    /* Axis quantization roundtrip, sign preservation, and monotonicity. */
    {
        int8_t prev_q = -127;
        CHECK(AcRb_QuantizeAxis(0) == 0);
        CHECK(AcRb_DequantizeAxis(0) == 0);
        CHECK(AcRb_QuantizeAxis(4096) == 127);
        CHECK(AcRb_QuantizeAxis(-4096) == -127);
        CHECK(AcRb_DequantizeAxis(127) == 4096);
        CHECK(AcRb_DequantizeAxis(-127) == -4096);
        CHECK(AcRb_QuantizeAxis(1) == 1);
        CHECK(AcRb_QuantizeAxis(-1) == -1);
        for (int v = -4096; v <= 4096; v++) {
            int8_t q = AcRb_QuantizeAxis(v);
            CHECK(q >= prev_q);
            CHECK(q >= -127 && q <= 127);
            if (v > 0) CHECK(q > 0);
            if (v < 0) CHECK(q < 0);
            prev_q = q;
        }
        printf("[PASS] quantize_axis_roundtrip\n");
    }
}

static void test_sio_spin_clock(void) {
    uint64_t last_ms = 0;

    /* First call initializes baseline and returns 0. */
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1000ull) == 0);
    CHECK(last_ms == 1000ull);

    /* Sub-16 ms calls return 0 and keep baseline. */
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1015ull) == 0);
    CHECK(last_ms == 1000ull);

    /* Normal spin intervals advance by 16 ms steps and preserve remainder. */
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1016ull) == 1);
    CHECK(last_ms == 1016ull);
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1048ull) == 2);
    CHECK(last_ms == 1048ull);
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1098ull) == 3);
    CHECK(last_ms == 1096ull);

    /* Stale gaps > 250 ms (e.g. after rollback match or menu idle) reset baseline instead of dumping ticks. */
    CHECK(Host_SioSpinClockAdvance(&last_ms, 1347ull) == 0);
    CHECK(last_ms == 1347ull);
    CHECK(Host_SioSpinClockAdvance(&last_ms, 6347ull) == 0);
    CHECK(last_ms == 6347ull);
    CHECK(Host_SioSpinClockAdvance(&last_ms, 45347ull) == 0);
    CHECK(last_ms == 45347ull);

    /* Clock regression / wrap resets baseline and returns 0. */
    CHECK(Host_SioSpinClockAdvance(&last_ms, 100ull) == 0);
    CHECK(last_ms == 100ull);

    /* NULL pointer is ignored safely. */
    CHECK(Host_SioSpinClockAdvance(NULL, 500ull) == 0);
    printf("[PASS] sio_spin_clock\n");
}

static void test_negotiate_mode(void) {
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ORIGINAL, AC_NETCODE_ORIGINAL) == AC_NETCODE_ORIGINAL);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ORIGINAL, AC_NETCODE_ROLLBACK) == AC_NETCODE_ORIGINAL);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ORIGINAL, AC_NETCODE_RB_FAST) == AC_NETCODE_ORIGINAL);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ROLLBACK, AC_NETCODE_ORIGINAL) == AC_NETCODE_ORIGINAL);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_RB_FAST, AC_NETCODE_ORIGINAL) == AC_NETCODE_ORIGINAL);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ROLLBACK, AC_NETCODE_ROLLBACK) == AC_NETCODE_ROLLBACK);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_ROLLBACK, AC_NETCODE_RB_FAST) == AC_NETCODE_ROLLBACK);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_RB_FAST, AC_NETCODE_ROLLBACK) == AC_NETCODE_ROLLBACK);
    CHECK(AcRollback_NegotiateMode(AC_NETCODE_RB_FAST, AC_NETCODE_RB_FAST) == AC_NETCODE_RB_FAST);
    printf("[PASS] negotiate_mode\n");
}

static void test_link_lobby_adopt(void) {
    /* Active LAN session: TCP host is always authoritative, regardless of who entered first. */
    CHECK(Host_SioShouldAdoptPeerLobbySettings(1, 1, 0) == 0);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(1, 1, 1) == 0);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(1, 0, 0) == 1);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(1, 0, 1) == 1);
    /* Non-LAN fallback preserves retail waited_first == 0 behavior. */
    CHECK(Host_SioShouldAdoptPeerLobbySettings(0, 0, 0) == 1);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(0, 0, 1) == 0);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(0, 1, 0) == 1);
    CHECK(Host_SioShouldAdoptPeerLobbySettings(0, 1, 1) == 0);
    printf("[PASS] link_lobby_adopt\n");
}

int main(void) {
    test_helpers();
    test_sio_spin_clock();
    test_negotiate_mode();
    test_link_lobby_adopt();
    run_sim_scenario("zero_latency",       120, 0, 6, 0, 0,  0, -1);
    run_sim_scenario("zero_lat_delay1",    120, 1, 6, 0, 0,  0, -1);
    run_sim_scenario("latency_2t",         120, 0, 6, 2, 0,  0, -1);
    run_sim_scenario("latency_5t",         120, 0, 6, 5, 0,  0, -1);
    run_sim_scenario("loss_15pct_jitter",  160, 0, 6, 2, 2, 15, -1);
    run_sim_scenario("delay_1f_loss",      140, 1, 6, 2, 1, 10, -1);
    run_sim_scenario("delay_2f_loss",      140, 2, 6, 3, 1, 10, -1);
    run_sim_scenario("max_rb_stall",       120, 0, 3, 5, 0,  0, -1);
    run_sim_scenario("desync_detection",    80, 0, 6, 2, 0,  0, 25);
    printf("All rollback unit tests passed.\n");
    return 0;
}
