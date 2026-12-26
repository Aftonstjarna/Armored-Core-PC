#include "host/sio_lan.h"
#include "host/host.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET sio_sock_t;
#define SIO_INVALID_SOCK INVALID_SOCKET
#define sio_close(s) closesocket(s)
#define sio_poll WSAPoll
#define sio_pid() ((unsigned int)GetCurrentProcessId())
#define SIO_SEND_FLAGS 0
#define SIO_RECV_FLAGS 0
static int g_wsa_ready = 0;
static int sio_net_init(void) {
    if (!g_wsa_ready) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return -1;
        }
        g_wsa_ready = 1;
    }
    return 0;
}
static int sio_would_block(void) {
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINTR;
}
static int sio_in_progress(void) {
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINPROGRESS;
}
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sio_sock_t;
#define SIO_INVALID_SOCK (-1)
#define sio_close(s) close(s)
#define sio_poll poll
#define sio_pid() ((unsigned int)getpid())
#define SIO_SEND_FLAGS MSG_NOSIGNAL
#define SIO_RECV_FLAGS MSG_DONTWAIT
static int sio_net_init(void) { return 0; }
static int sio_would_block(void) {
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}
static int sio_in_progress(void) {
    return errno == EINPROGRESS;
}
#endif

extern void DeliverEvent(unsigned long ev1, long ev2);
extern void psyq_srand(unsigned int seed);

#define SIO_MSG_CTRL      0x01u
#define SIO_MSG_DATA      0x02u
#define SIO_MSG_RX_GRANT  0x03u
#define SIO_MSG_RX_CANCEL 0x04u

#define SIO_FD_WRITE      0x4001
#define SIO_FD_READ_ASYNC 0x4002
#define SIO_FD_READ_SYNC  0x4003

#define SIO_RING_SIZE 4096u
#define SIO_EV_CLASS  0xF000000Bul
#define SIO_EV_RXDONE 0x400
#define SIO_EV_ERROR  0x8000
#define SIO_EV_ABORT  0x100

#define SIO_CLOCK_BASE 0x1FA400u

typedef enum {
    SIO_MODE_OFF = 0,
    SIO_MODE_HOST,
    SIO_MODE_JOIN,
} SioMode;

typedef int32_t (*SioPollCb)(int32_t dir, int32_t count);

static SioMode g_mode = SIO_MODE_OFF;
static int g_port = HOST_SIO_DEFAULT_PORT;
static char g_join_host[256];
static sio_sock_t g_listen_fd = SIO_INVALID_SOCK;
static sio_sock_t g_peer_fd = SIO_INVALID_SOCK;
static int g_connecting = 0;
static int g_connected = 0;
static uint64_t g_last_connect_try_ms = 0;
static uint64_t g_last_tick_ms = 0;
static uint64_t g_last_pump_ms = 0;

/* Local/peer serial control state (RTS/DTR/CTS/mode/baud). */
static uint8_t g_local_dtr = 0;
static uint8_t g_local_rts = 0;
static uint8_t g_peer_rts = 0;
static uint8_t g_peer_rts_latched = 0;
static int g_peer_rx_credits = 0;
static uint16_t g_sio_mode = 0xCEu;
static uint32_t g_sio_baud = SIO_CLOCK_BASE / 0xD8u;
static uint8_t g_sio_charlen = 8u;
static SioPollCb g_poll_cb = NULL;
static int g_trace = -1;

static int trace_on(void) {
    if (g_trace < 0) {
        const char *e = getenv("AC_SIO_TRACE");
        g_trace = (e && e[0] && e[0] != '0') ? 1 : 0;
    }
    return g_trace;
}

/* Framed TCP receive decoder state. */
static uint8_t g_hdr_buf[2];
static int g_hdr_pos = 0;
static uint8_t g_frame_type = 0;
static int g_frame_len = 0;
static int g_frame_pos = 0;
static uint8_t g_frame_buf[256];

/* Incoming serial byte ring buffer. */
static uint8_t g_rx_ring[SIO_RING_SIZE];
static size_t g_rx_head = 0;
static size_t g_rx_tail = 0;
static size_t g_rx_count = 0;

/* Pending non-blocking "sio:" read state. */
static uint8_t *g_rx_pending_buf = NULL;
static int g_rx_pending_len = 0;

/* Out-of-band rollback handshake frames over the existing TCP connection. */
static uint8_t g_rb_setup_buf[32];
static uint8_t g_rb_setup_len = 0;
static uint8_t g_rb_setup_valid = 0;
static uint8_t g_rb_ready_buf[32];
static uint8_t g_rb_ready_len = 0;
static uint8_t g_rb_ready_valid = 0;

/* Non-blocking background DNS resolution state for hostname joins. */
typedef enum {
    SIO_DNS_IDLE = 0,
    SIO_DNS_RESOLVING,
    SIO_DNS_OK,
    SIO_DNS_FAILED,
} SioDnsState;

typedef struct {
    uint32_t gen;
    char host[256];
} SioDnsJob;

static SDL_Mutex *g_dns_mtx = NULL;
static SioDnsState g_dns_state = SIO_DNS_IDLE;
static uint32_t g_dns_gen = 0;
static struct in_addr g_dns_addr;
static uint64_t g_dns_retry_ms = 0;

/* Passive TCP lockstep exchange RTT/jitter estimate (no extra wire traffic). */
static uint64_t g_last_tx_data_ms = 0;
static int g_tcp_rtt_valid = 0;
static int g_tcp_rtt_q4 = 0;
static int g_tcp_jitter_q4 = 0;

static uint64_t now_ms(void) {
    return (uint64_t)SDL_GetTicks();
}

static void sio_dns_ensure_mtx(void) {
    if (!g_dns_mtx) {
        g_dns_mtx = SDL_CreateMutex();
    }
}

static void sio_dns_reset(void) {
    sio_dns_ensure_mtx();
    if (g_dns_mtx) SDL_LockMutex(g_dns_mtx);
    g_dns_gen++;
    g_dns_state = SIO_DNS_IDLE;
    g_dns_retry_ms = 0;
    if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
}

static int SDLCALL sio_dns_worker(void *arg) {
    SioDnsJob *job = (SioDnsJob *)arg;
    struct addrinfo hints, *res = NULL, *it;
    struct in_addr found_addr;
    int found = 0;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(job->host, NULL, &hints, &res) == 0 && res) {
        for (it = res; it != NULL; it = it->ai_next) {
            if (it->ai_family == AF_INET && it->ai_addr && it->ai_addrlen >= (socklen_t)sizeof(struct sockaddr_in)) {
                found_addr = ((const struct sockaddr_in *)it->ai_addr)->sin_addr;
                found = 1;
                break;
            }
        }
    }
    if (res) {
        freeaddrinfo(res);
    }

    if (g_dns_mtx) SDL_LockMutex(g_dns_mtx);
    if (job->gen == g_dns_gen) {
        if (found) {
            g_dns_addr = found_addr;
            g_dns_state = SIO_DNS_OK;
        } else {
            g_dns_state = SIO_DNS_FAILED;
            g_dns_retry_ms = now_ms();
        }
    }
    if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);

    free(job);
    return 0;
}

static void sio_maybe_pump_host(void) {
    uint64_t t = now_ms();
    if (g_last_pump_ms == 0 || t < g_last_pump_ms || t - g_last_pump_ms >= 16ull) {
        g_last_pump_ms = t;
        Host_PumpNetworkTick();
    }
}

static void set_nonblock(sio_sock_t fd) {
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

static void set_nodelay(sio_sock_t fd) {
    int one = 1;
    (void)setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, (int)sizeof(one));
}

static void ring_reset(void) {
    g_rx_head = 0;
    g_rx_tail = 0;
    g_rx_count = 0;
}

static void ring_push(const uint8_t *src, int n) {
    int i;
    for (i = 0; i < n; i++) {
        if (g_rx_count >= SIO_RING_SIZE) {
            /* Drop oldest byte if peer floods faster than game reads. */
            g_rx_tail = (g_rx_tail + 1u) % SIO_RING_SIZE;
            g_rx_count--;
        }
        g_rx_ring[g_rx_head] = src[i];
        g_rx_head = (g_rx_head + 1u) % SIO_RING_SIZE;
        g_rx_count++;
    }
}

static int ring_pop(uint8_t *dst, int n) {
    int i;
    if (n <= 0 || g_rx_count < (size_t)n) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        dst[i] = g_rx_ring[g_rx_tail];
        g_rx_tail = (g_rx_tail + 1u) % SIO_RING_SIZE;
        g_rx_count--;
    }
    return n;
}

static void frame_decoder_reset(void) {
    g_hdr_pos = 0;
    g_frame_type = 0;
    g_frame_len = 0;
    g_frame_pos = 0;
}

void Host_SioClearRbFrames(void) {
    g_rb_setup_len = 0;
    g_rb_setup_valid = 0;
    g_rb_ready_len = 0;
    g_rb_ready_valid = 0;
}

static void sio_reset_latency(void) {
    g_last_tx_data_ms = 0;
    g_tcp_rtt_valid = 0;
    g_tcp_rtt_q4 = 0;
    g_tcp_jitter_q4 = 0;
}

int Host_SioGetLatencyStats(int *out_rtt_ms, int *out_jitter_ms) {
    if (!g_tcp_rtt_valid) {
        if (out_rtt_ms) *out_rtt_ms = -1;
        if (out_jitter_ms) *out_jitter_ms = 0;
        return 0;
    }
    if (out_rtt_ms) *out_rtt_ms = (g_tcp_rtt_q4 + 8) >> 4;
    if (out_jitter_ms) *out_jitter_ms = (g_tcp_jitter_q4 + 8) >> 4;
    return 1;
}

static void disconnect_peer(const char *reason) {
    int had_rx = (g_rx_pending_buf != NULL);
    if (g_peer_fd != SIO_INVALID_SOCK) {
        sio_close(g_peer_fd);
        g_peer_fd = SIO_INVALID_SOCK;
    }
    if (g_connected) {
        printf("[sio-lan] peer disconnected (%s)\n", reason ? reason : "closed");
        fflush(stdout);
    }
    g_connecting = 0;
    g_connected = 0;
    g_peer_rts = 0;
    g_peer_rts_latched = 0;
    g_peer_rx_credits = 0;
    g_rx_pending_buf = NULL;
    g_rx_pending_len = 0;
    ring_reset();
    frame_decoder_reset();
    Host_SioClearRbFrames();
    sio_reset_latency();
    Host_SioResetSpinTick();
    if (had_rx) {
        DeliverEvent(SIO_EV_CLASS, SIO_EV_ERROR);
    }
}

static int send_raw_all(const uint8_t *buf, int len) {
    int sent = 0;
    int poll_count = 0;

    while (sent < len) {
        int n;
        if (!g_connected || g_peer_fd == SIO_INVALID_SOCK) {
            return -1;
        }
        n = (int)send(g_peer_fd, (const char *)(buf + sent), (int)(len - sent), SIO_SEND_FLAGS);
        if (n > 0) {
            sent += n;
            continue;
        }
        if (n < 0 && sio_would_block()) {
            if (g_poll_cb && g_poll_cb(2, poll_count++) == 0) {
                DeliverEvent(SIO_EV_CLASS, SIO_EV_ABORT);
                return -1;
            }
            struct pollfd pfd;
            pfd.fd = g_peer_fd;
            pfd.events = POLLOUT;
            pfd.revents = 0;
            (void)sio_poll(&pfd, 1, 1);
            continue;
        }
        disconnect_peer("send error");
        return -1;
    }
    return sent;
}

static void send_ctrl_rts(uint8_t rts, uint8_t manual) {
    uint8_t pkt[3];
    if (!g_connected || g_peer_fd == SIO_INVALID_SOCK) {
        return;
    }
    pkt[0] = SIO_MSG_CTRL;
    pkt[1] = 1u;
    pkt[2] = (rts ? 1u : 0u) | ((rts && manual) ? 2u : 0u);
    if (trace_on()) {
        fprintf(stderr, "[sio-trace] TX CTRL rts=%u manual=%u\n",
                (unsigned)(rts ? 1u : 0u), (unsigned)((rts && manual) ? 1u : 0u));
    }
    (void)send_raw_all(pkt, 3);
}

static void send_rx_grant(uint16_t len) {
    uint8_t pkt[4];
    if (!g_connected || g_peer_fd == SIO_INVALID_SOCK || len == 0) {
        return;
    }
    pkt[0] = SIO_MSG_RX_GRANT;
    pkt[1] = 2u;
    pkt[2] = (uint8_t)(len & 0xFFu);
    pkt[3] = (uint8_t)((len >> 8) & 0xFFu);
    if (trace_on()) {
        fprintf(stderr, "[sio-trace] TX RX_GRANT len=%u\n", (unsigned)len);
    }
    (void)send_raw_all(pkt, 4);
}

static void send_rx_cancel(void) {
    uint8_t pkt[3];
    if (!g_connected || g_peer_fd == SIO_INVALID_SOCK) {
        return;
    }
    pkt[0] = SIO_MSG_RX_CANCEL;
    pkt[1] = 1u;
    pkt[2] = 0u;
    if (trace_on()) {
        fprintf(stderr, "[sio-trace] TX RX_CANCEL\n");
    }
    (void)send_raw_all(pkt, 3);
}

static void try_complete_async_rx(void) {
    if (g_rx_pending_buf != NULL && g_rx_pending_len > 0 &&
        g_rx_count >= (size_t)g_rx_pending_len) {
        uint8_t *dst = g_rx_pending_buf;
        int n = g_rx_pending_len;
        g_rx_pending_buf = NULL;
        g_rx_pending_len = 0;
        (void)ring_pop(dst, n);
        if (g_local_rts != 0) {
            g_local_rts = 0;
            send_ctrl_rts(0, 0);
        }
        DeliverEvent(SIO_EV_CLASS, SIO_EV_RXDONE);
    }
}

static void set_local_rts(uint8_t rts, uint8_t manual) {
    uint8_t v = rts ? 1u : 0u;
    if (g_local_rts != v || (v && manual)) {
        g_local_rts = v;
        send_ctrl_rts(v, manual);
    }
}

static int try_connect_sockaddr(int family, int socktype, int protocol,
                                const struct sockaddr *sa, int sa_len) {
    sio_sock_t fd = socket(family, socktype, protocol);
    int rc;

    if (fd == SIO_INVALID_SOCK) {
        return 0;
    }
    set_nonblock(fd);
    set_nodelay(fd);
    rc = connect(fd, sa, sa_len);
    if (rc == 0) {
        g_peer_fd = fd;
        g_connecting = 0;
        g_connected = 1;
        g_peer_rts = 0;
        g_peer_rts_latched = 0;
        g_peer_rx_credits = 0;
        ring_reset();
        frame_decoder_reset();
        printf("[sio-lan] connected to %s:%d\n", g_join_host, g_port);
        fflush(stdout);
        if (g_local_rts) {
            send_ctrl_rts(g_local_rts, 0);
        }
        if (g_rx_pending_buf != NULL && g_rx_pending_len > 0) {
            send_rx_grant((uint16_t)g_rx_pending_len);
        }
        return 1;
    }
    if (sio_in_progress()) {
        g_peer_fd = fd;
        g_connecting = 1;
        g_connected = 0;
        return 1;
    }
    sio_close(fd);
    return 0;
}

static void start_join_connect(void) {
    struct sockaddr_in sa4;
    SioDnsState dns_state;
    struct in_addr dns_addr;
    uint64_t dns_retry_ms;
    uint32_t dns_gen;

    if (g_peer_fd != SIO_INVALID_SOCK) {
        return;
    }
    g_last_connect_try_ms = now_ms();

    memset(&sa4, 0, sizeof(sa4));
    sa4.sin_family = AF_INET;
    sa4.sin_port = htons((uint16_t)g_port);
    if (inet_pton(AF_INET, g_join_host, &sa4.sin_addr) == 1) {
        (void)try_connect_sockaddr(AF_INET, SOCK_STREAM, 0,
                                   (const struct sockaddr *)&sa4, (int)sizeof(sa4));
        return;
    }

    sio_dns_ensure_mtx();
    if (g_dns_mtx) SDL_LockMutex(g_dns_mtx);
    dns_state = g_dns_state;
    dns_addr = g_dns_addr;
    dns_retry_ms = g_dns_retry_ms;
    dns_gen = g_dns_gen;

    if (dns_state == SIO_DNS_OK) {
        if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
        sa4.sin_addr = dns_addr;
        (void)try_connect_sockaddr(AF_INET, SOCK_STREAM, 0,
                                   (const struct sockaddr *)&sa4, (int)sizeof(sa4));
        return;
    }
    if (dns_state == SIO_DNS_RESOLVING) {
        if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
        return;
    }
    if (dns_state == SIO_DNS_IDLE ||
        (dns_state == SIO_DNS_FAILED && now_ms() - dns_retry_ms >= 2000ull)) {
        SioDnsJob *job = (SioDnsJob *)malloc(sizeof(SioDnsJob));
        SDL_Thread *t;
        if (!job) {
            g_dns_state = SIO_DNS_FAILED;
            g_dns_retry_ms = now_ms();
            if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
            return;
        }
        job->gen = dns_gen;
        snprintf(job->host, sizeof(job->host), "%s", g_join_host);
        g_dns_state = SIO_DNS_RESOLVING;
        if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);

        t = SDL_CreateThread(sio_dns_worker, "sio-dns", job);
        if (t) {
            SDL_DetachThread(t);
        } else {
            if (g_dns_mtx) SDL_LockMutex(g_dns_mtx);
            if (job->gen == g_dns_gen) {
                g_dns_state = SIO_DNS_FAILED;
                g_dns_retry_ms = now_ms();
            }
            if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
            free(job);
        }
        return;
    }
    if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
}

int Host_SioConfigureHost(int port) {
    struct sockaddr_in addr;
    sio_sock_t fd;
    int one = 1;

    Host_SioShutdown();
    if (sio_net_init() != 0) {
        fprintf(stderr, "[sio-lan] failed to initialize network stack\n");
        return -1;
    }
    g_port = (port > 0 && port <= 65535) ? port : HOST_SIO_DEFAULT_PORT;
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == SIO_INVALID_SOCK) {
        fprintf(stderr, "[sio-lan] failed to create listening socket\n");
        return -1;
    }
    (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, (int)sizeof(one));
    set_nonblock(fd);
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)g_port);
    if (bind(fd, (struct sockaddr *)&addr, (int)sizeof(addr)) != 0) {
        fprintf(stderr, "[sio-lan] bind port %d failed\n", g_port);
        sio_close(fd);
        return -1;
    }
    if (listen(fd, 1) != 0) {
        fprintf(stderr, "[sio-lan] listen failed\n");
        sio_close(fd);
        return -1;
    }
    g_listen_fd = fd;
    g_mode = SIO_MODE_HOST;
    psyq_srand((unsigned int)time(NULL) ^ (sio_pid() << 4) ^ 0x13579BDFu);
    printf("[sio-lan] hosting on TCP port %d (waiting for peer)\n", g_port);
    fflush(stdout);
    return 0;
}

int Host_SioConfigureJoin(const char *host_port) {
    const char *colon;

    Host_SioShutdown();
    if (!host_port || !host_port[0]) {
        return -1;
    }
    if (sio_net_init() != 0) {
        fprintf(stderr, "[sio-lan] failed to initialize network stack\n");
        return -1;
    }
    colon = strrchr(host_port, ':');
    if (colon && colon != host_port) {
        size_t hlen = (size_t)(colon - host_port);
        int parsed = atoi(colon + 1);
        if (hlen >= sizeof(g_join_host)) {
            hlen = sizeof(g_join_host) - 1u;
        }
        memcpy(g_join_host, host_port, hlen);
        g_join_host[hlen] = '\0';
        g_port = (parsed > 0 && parsed <= 65535) ? parsed : HOST_SIO_DEFAULT_PORT;
    } else {
        snprintf(g_join_host, sizeof(g_join_host), "%s", host_port);
        g_port = HOST_SIO_DEFAULT_PORT;
    }
    g_mode = SIO_MODE_JOIN;
    psyq_srand((unsigned int)time(NULL) ^ (sio_pid() << 4) ^ 0x2468ACE1u);
    printf("[sio-lan] joining %s:%d\n", g_join_host, g_port);
    fflush(stdout);
    start_join_connect();
    return 0;
}

int Host_SioIsEnabled(void) {
    return g_mode != SIO_MODE_OFF;
}

int Host_SioIsConnected(void) {
    return g_connected;
}

int Host_SioIsHost(void) {
    return g_mode == SIO_MODE_HOST;
}

int Host_SioGetPort(void) {
    return g_port;
}

int Host_SioGetPeerIp(char *out, size_t out_sz) {
    struct sockaddr_in addr;
    socklen_t len = (socklen_t)sizeof(addr);
    if (!out || out_sz == 0) {
        return -1;
    }
    out[0] = '\0';
    if (!g_connected || g_peer_fd == SIO_INVALID_SOCK) {
        return -1;
    }
    memset(&addr, 0, sizeof(addr));
    if (getpeername(g_peer_fd, (struct sockaddr *)&addr, &len) != 0) {
        return -1;
    }
    if (!inet_ntop(AF_INET, &addr.sin_addr, out, (socklen_t)out_sz)) {
        out[0] = '\0';
        return -1;
    }
    return 0;
}

int Host_SioSendRbFrame(uint8_t msg_type, const uint8_t *payload, uint8_t len) {
    uint8_t pkt[34];
    if (msg_type != SIO_MSG_RB_SETUP && msg_type != SIO_MSG_RB_READY) {
        return -1;
    }
    if (len == 0 || len > 32 || !payload || !g_connected || g_peer_fd == SIO_INVALID_SOCK) {
        return -1;
    }
    pkt[0] = msg_type;
    pkt[1] = len;
    memcpy(pkt + 2, payload, len);
    return (send_raw_all(pkt, (int)len + 2) == (int)len + 2) ? 0 : -1;
}

int Host_SioPopRbFrame(uint8_t msg_type, uint8_t *out, uint8_t max_len) {
    uint8_t *src = NULL;
    uint8_t *slen = NULL;
    uint8_t *svalid = NULL;
    int n;

    if (msg_type == SIO_MSG_RB_SETUP) {
        src = g_rb_setup_buf;
        slen = &g_rb_setup_len;
        svalid = &g_rb_setup_valid;
    } else if (msg_type == SIO_MSG_RB_READY) {
        src = g_rb_ready_buf;
        slen = &g_rb_ready_len;
        svalid = &g_rb_ready_valid;
    } else {
        return -1;
    }
    if (!*svalid) {
        return -1;
    }
    n = (int)*slen;
    if (n > (int)max_len) {
        n = (int)max_len;
    }
    if (out && n > 0) {
        memcpy(out, src, (size_t)n);
    }
    *slen = 0;
    *svalid = 0;
    return n;
}

void Host_SioGetStatus(char *out, size_t out_sz) {
    if (!out || out_sz == 0) {
        return;
    }
    if (g_mode == SIO_MODE_OFF) {
        snprintf(out, out_sz, "Idle (Split-Screen VS)");
    } else if (g_mode == SIO_MODE_HOST) {
        if (g_connected) {
            snprintf(out, out_sz, "Connected (Host :%d)", g_port);
        } else {
            snprintf(out, out_sz, "Hosting on :%d (waiting...)", g_port);
        }
    } else if (g_mode == SIO_MODE_JOIN) {
        if (g_connected) {
            snprintf(out, out_sz, "Connected (%s:%d)", g_join_host, g_port);
        } else {
            SioDnsState dns_state;
            sio_dns_ensure_mtx();
            if (g_dns_mtx) SDL_LockMutex(g_dns_mtx);
            dns_state = g_dns_state;
            if (g_dns_mtx) SDL_UnlockMutex(g_dns_mtx);
            if (dns_state == SIO_DNS_RESOLVING) {
                snprintf(out, out_sz, "Resolving %s...", g_join_host);
            } else if (dns_state == SIO_DNS_FAILED) {
                snprintf(out, out_sz, "DNS failed: %s", g_join_host);
            } else {
                snprintf(out, out_sz, "Connecting to %s:%d...", g_join_host, g_port);
            }
        }
    } else {
        snprintf(out, out_sz, "Idle");
    }
}

void Host_SioGetLocalIp(char *out, size_t out_sz) {
    if (!out || out_sz == 0) {
        return;
    }
    snprintf(out, out_sz, "127.0.0.1");
#ifdef _WIN32
    {
        char hostname[256];
        struct addrinfo hints, *res = NULL, *it;
        if (sio_net_init() != 0 || gethostname(hostname, sizeof(hostname)) != 0) {
            return;
        }
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(hostname, NULL, &hints, &res) != 0 || !res) {
            return;
        }
        for (it = res; it != NULL; it = it->ai_next) {
            char buf[INET_ADDRSTRLEN];
            struct sockaddr_in *sa = (struct sockaddr_in *)it->ai_addr;
            if (sa && inet_ntop(AF_INET, &sa->sin_addr, buf, sizeof(buf))) {
                if (strncmp(buf, "127.", 4) != 0) {
                    snprintf(out, out_sz, "%s", buf);
                    break;
                }
            }
        }
        freeaddrinfo(res);
    }
#else
    {
        struct ifaddrs *ifaddr = NULL;
        struct ifaddrs *ifa;
        if (getifaddrs(&ifaddr) != 0) {
            return;
        }
        for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
            char buf[INET_ADDRSTRLEN];
            struct sockaddr_in *sa;
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) {
                continue;
            }
            if (!(ifa->ifa_flags & IFF_UP) || (ifa->ifa_flags & IFF_LOOPBACK)) {
                continue;
            }
            sa = (struct sockaddr_in *)ifa->ifa_addr;
            if (inet_ntop(AF_INET, &sa->sin_addr, buf, sizeof(buf))) {
                snprintf(out, out_sz, "%s", buf);
                break;
            }
        }
        freeifaddrs(ifaddr);
    }
#endif
}

static void drain_peer_rx(void) {
    uint8_t tmp[512];
    int n;
    int i;

    while (g_connected && g_peer_fd != SIO_INVALID_SOCK) {
        n = (int)recv(g_peer_fd, (char *)tmp, (int)sizeof(tmp), SIO_RECV_FLAGS);
        if (n == 0) {
            disconnect_peer("EOF");
            return;
        }
        if (n < 0) {
            if (sio_would_block()) {
                break;
            }
            disconnect_peer("recv error");
            return;
        }
        for (i = 0; i < n; i++) {
            uint8_t b = tmp[i];
            if (g_hdr_pos < 2) {
                g_hdr_buf[g_hdr_pos++] = b;
                if (g_hdr_pos == 2) {
                    g_frame_type = g_hdr_buf[0];
                    g_frame_len = g_hdr_buf[1];
                    g_frame_pos = 0;
                    if (g_frame_len == 0) {
                        g_hdr_pos = 0;
                    }
                }
                continue;
            }
            g_frame_buf[g_frame_pos++] = b;
            if (g_frame_pos >= g_frame_len) {
                if (g_frame_type == SIO_MSG_CTRL && g_frame_len >= 1) {
                    uint8_t flags = g_frame_buf[0];
                    uint8_t v = (flags & 1u) ? 1u : 0u;
                    if (trace_on()) {
                        fprintf(stderr, "[sio-trace] RX CTRL rts=%u manual=%u\n",
                                (unsigned)v, (unsigned)((flags & 2u) ? 1u : 0u));
                    }
                    g_peer_rts = v;
                    if ((flags & 3u) == 3u) {
                        g_peer_rts_latched = 1u;
                    }
                } else if (g_frame_type == SIO_MSG_DATA) {
                    if (g_last_tx_data_ms != 0) {
                        uint64_t diff = now_ms() - g_last_tx_data_ms;
                        int sample = (diff > 2000u) ? 2000 : (int)diff;
                        int sample_q4 = sample << 4;
                        g_last_tx_data_ms = 0;
                        if (!g_tcp_rtt_valid) {
                            g_tcp_rtt_q4 = sample_q4;
                            g_tcp_jitter_q4 = 0;
                            g_tcp_rtt_valid = 1;
                        } else {
                            int delta = sample_q4 - g_tcp_rtt_q4;
                            int ad = delta < 0 ? -delta : delta;
                            g_tcp_rtt_q4 += delta / 8;
                            g_tcp_jitter_q4 += (ad - g_tcp_jitter_q4) / 8;
                        }
                    }
                    if (trace_on()) {
                        fprintf(stderr, "[sio-trace] RX DATA len=%d [0]=%02X [1]=%02X [7]=%02X\n",
                                g_frame_len, g_frame_buf[0], g_frame_buf[1],
                                g_frame_len > 7 ? g_frame_buf[7] : 0);
                    }
                    ring_push(g_frame_buf, g_frame_len);
                } else if (g_frame_type == SIO_MSG_RX_GRANT && g_frame_len >= 2) {
                    uint16_t grant = (uint16_t)g_frame_buf[0] | ((uint16_t)g_frame_buf[1] << 8);
                    g_peer_rx_credits += (int)grant;
                    if (trace_on()) {
                        fprintf(stderr, "[sio-trace] RX RX_GRANT len=%u credits=%d\n",
                                (unsigned)grant, g_peer_rx_credits);
                    }
                } else if (g_frame_type == SIO_MSG_RX_CANCEL) {
                    g_peer_rx_credits = 0;
                    if (trace_on()) {
                        fprintf(stderr, "[sio-trace] RX RX_CANCEL\n");
                    }
                } else if (g_frame_type == SIO_MSG_RB_SETUP) {
                    int cp = g_frame_len < (int)sizeof(g_rb_setup_buf) ? g_frame_len : (int)sizeof(g_rb_setup_buf);
                    memcpy(g_rb_setup_buf, g_frame_buf, (size_t)cp);
                    g_rb_setup_len = (uint8_t)cp;
                    g_rb_setup_valid = 1u;
                } else if (g_frame_type == SIO_MSG_RB_READY) {
                    int cp = g_frame_len < (int)sizeof(g_rb_ready_buf) ? g_frame_len : (int)sizeof(g_rb_ready_buf);
                    memcpy(g_rb_ready_buf, g_frame_buf, (size_t)cp);
                    g_rb_ready_len = (uint8_t)cp;
                    g_rb_ready_valid = 1u;
                }
                g_hdr_pos = 0;
                g_frame_type = 0;
                g_frame_len = 0;
                g_frame_pos = 0;
                try_complete_async_rx();
            }
        }
    }
    try_complete_async_rx();
}

void Host_SioPoll(int wait_ms) {
    if (g_mode == SIO_MODE_OFF) {
        return;
    }

    if (wait_ms > 0) {
        struct pollfd pfd;
        if (g_peer_fd != SIO_INVALID_SOCK) {
            pfd.fd = g_peer_fd;
            pfd.events = g_connecting ? POLLOUT : POLLIN;
            pfd.revents = 0;
            (void)sio_poll(&pfd, 1, wait_ms);
        } else if (g_listen_fd != SIO_INVALID_SOCK) {
            pfd.fd = g_listen_fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            (void)sio_poll(&pfd, 1, wait_ms);
        }
    }

    if (g_mode == SIO_MODE_HOST && g_peer_fd == SIO_INVALID_SOCK && g_listen_fd != SIO_INVALID_SOCK) {
        struct sockaddr_in peer_addr;
        socklen_t plen = sizeof(peer_addr);
        sio_sock_t cfd = accept(g_listen_fd, (struct sockaddr *)&peer_addr, &plen);
        if (cfd != SIO_INVALID_SOCK) {
            set_nonblock(cfd);
            set_nodelay(cfd);
            g_peer_fd = cfd;
            g_connected = 1;
            g_connecting = 0;
            g_peer_rts = 0;
            g_peer_rts_latched = 0;
            g_peer_rx_credits = 0;
            ring_reset();
            frame_decoder_reset();
            printf("[sio-lan] peer connected from %s:%d\n",
                   inet_ntoa(peer_addr.sin_addr), (int)ntohs(peer_addr.sin_port));
            fflush(stdout);
            if (g_local_rts) {
                send_ctrl_rts(g_local_rts, 0);
            }
            if (g_rx_pending_buf != NULL && g_rx_pending_len > 0) {
                send_rx_grant((uint16_t)g_rx_pending_len);
            }
        }
    } else if (g_mode == SIO_MODE_JOIN && g_peer_fd == SIO_INVALID_SOCK) {
        if (now_ms() - g_last_connect_try_ms >= 200ull) {
            start_join_connect();
        }
    } else if (g_connecting && g_peer_fd != SIO_INVALID_SOCK) {
        struct pollfd pfd;
        pfd.fd = g_peer_fd;
        pfd.events = POLLOUT;
        pfd.revents = 0;
        if (sio_poll(&pfd, 1, 0) > 0 && (pfd.revents & (POLLOUT | POLLERR | POLLHUP))) {
            int err = 0;
            socklen_t elen = sizeof(err);
            if (!(pfd.revents & (POLLERR | POLLHUP)) &&
                getsockopt(g_peer_fd, SOL_SOCKET, SO_ERROR, (char *)&err, &elen) == 0 && err == 0) {
                g_connecting = 0;
                g_connected = 1;
                g_peer_rts = 0;
                g_peer_rts_latched = 0;
                g_peer_rx_credits = 0;
                ring_reset();
                frame_decoder_reset();
                printf("[sio-lan] connected to %s:%d\n", g_join_host, g_port);
                fflush(stdout);
                if (g_local_rts) {
                    send_ctrl_rts(g_local_rts, 0);
                }
                if (g_rx_pending_buf != NULL && g_rx_pending_len > 0) {
                    send_rx_grant((uint16_t)g_rx_pending_len);
                }
            } else {
                sio_close(g_peer_fd);
                g_peer_fd = SIO_INVALID_SOCK;
                g_connecting = 0;
            }
        }
    }

    if (g_connected) {
        drain_peer_rx();
    }
}

void Host_SioResetSpinTick(void) {
    g_last_tick_ms = 0;
}

int Host_SioSpinTick(void) {
    if (g_mode == SIO_MODE_OFF) {
        return 0;
    }
    Host_SioPoll(1);
    sio_maybe_pump_host();
    return Host_SioSpinClockAdvance(&g_last_tick_ms, now_ms());
}

void Host_SioShutdown(void) {
    sio_dns_reset();
    disconnect_peer("shutdown");
    if (g_listen_fd != SIO_INVALID_SOCK) {
        sio_close(g_listen_fd);
        g_listen_fd = SIO_INVALID_SOCK;
    }
    g_mode = SIO_MODE_OFF;
    g_local_dtr = 0;
    g_local_rts = 0;
    g_peer_rx_credits = 0;
    g_poll_cb = NULL;
    g_last_tick_ms = 0;
    g_last_pump_ms = 0;
    Host_SioClearRbFrames();
    sio_reset_latency();
}

int Host_SioIsFd(int fd) {
    return (fd >= SIO_FD_WRITE && fd <= SIO_FD_READ_SYNC);
}

int Host_SioOpen(const char *path, int flags) {
    (void)path;
    if ((flags & 3) == 2) {
        return SIO_FD_WRITE;
    }
    if (flags & 0x8000) {
        return SIO_FD_READ_ASYNC;
    }
    return SIO_FD_READ_SYNC;
}

int Host_SioRead(int fd, void *buf, int len) {
    int poll_count = 0;
    if (!buf || len <= 0) {
        return 0;
    }
    if (fd == SIO_FD_READ_ASYNC) {
        if (g_rx_pending_buf != NULL) {
            return -1;
        }
        g_rx_pending_buf = (uint8_t *)buf;
        g_rx_pending_len = len;
        set_local_rts(1, 0);
        send_rx_grant((uint16_t)len);
        Host_SioPoll(0);
        return 0;
    }
    if (fd == SIO_FD_READ_SYNC) {
        set_local_rts(1, 0);
        send_rx_grant((uint16_t)len);
        while (g_rx_count < (size_t)len) {
            if (!g_connected) {
                set_local_rts(0, 0);
                DeliverEvent(SIO_EV_CLASS, SIO_EV_ERROR);
                return -1;
            }
            if (g_poll_cb && g_poll_cb(1, poll_count++) == 0) {
                set_local_rts(0, 0);
                DeliverEvent(SIO_EV_CLASS, SIO_EV_ABORT);
                return 0;
            }
            Host_SioPoll(1);
            sio_maybe_pump_host();
        }
        (void)ring_pop((uint8_t *)buf, len);
        set_local_rts(0, 0);
        return len;
    }
    return -1;
}

int Host_SioWrite(int fd, const void *buf, int len) {
    const uint8_t *src = (const uint8_t *)buf;
    int off = 0;

    if (fd != SIO_FD_WRITE || !buf || len <= 0) {
        return -1;
    }
    Host_SioPoll(0);
    if (!g_connected) {
        DeliverEvent(SIO_EV_CLASS, SIO_EV_ABORT);
        return -1;
    }
    while (off < len) {
        uint8_t pkt[257];
        int chunk = len - off;
        int poll_count = 0;
        if (chunk > 255) {
            chunk = 255;
        }
        while (g_peer_rx_credits < chunk) {
            if (!g_connected) {
                DeliverEvent(SIO_EV_CLASS, SIO_EV_ABORT);
                return (off > 0) ? off : -1;
            }
            if (g_poll_cb && g_poll_cb(2, poll_count++) == 0) {
                DeliverEvent(SIO_EV_CLASS, SIO_EV_ABORT);
                return (off > 0) ? off : -1;
            }
            Host_SioPoll(1);
            sio_maybe_pump_host();
        }
        g_peer_rx_credits -= chunk;
        pkt[0] = SIO_MSG_DATA;
        pkt[1] = (uint8_t)chunk;
        memcpy(pkt + 2, src + off, (size_t)chunk);
        if (trace_on()) {
            fprintf(stderr, "[sio-trace] TX DATA len=%d [0]=%02X [1]=%02X [7]=%02X\n",
                    chunk, pkt[2], chunk > 1 ? pkt[3] : 0, chunk > 7 ? pkt[9] : 0);
        }
        if (send_raw_all(pkt, chunk + 2) < 0) {
            return (off > 0) ? off : -1;
        }
        g_last_tx_data_ms = now_ms();
        off += chunk;
    }
    Host_SioPoll(0);
    return off;
}

void Host_SioClose(int fd) {
    (void)fd;
}

intptr_t Host_SioControl(uint32_t cmd, uint32_t sub, uintptr_t arg) {
    Host_SioPoll(0);

    switch (cmd) {
    case 0:
        switch (sub) {
        case 0: {
            int32_t st = 0;
            if (!g_connected) {
                st |= 0x80; /* DSR high = no link cable attached */
            } else {
                st |= 0x05; /* TXRDY | TXEMPTY */
                if (g_peer_rts) {
                    st |= 0x100; /* CTS */
                }
                if (g_rx_count > 0) {
                    st |= 0x02; /* RXRDY */
                }
            }
            return st;
        }
        case 1:
            return (g_local_dtr ? 1 : 0) | (g_local_rts ? 2 : 0);
        case 2:
            return (int32_t)g_sio_mode;
        case 3:
            return (int32_t)g_sio_baud;
        case 4:
            return 1;
        case 5:
            return (arg == 0) ? 0 : g_rx_pending_len;
        case 6:
            return (arg == 0) ? 0 : (g_rx_pending_buf != NULL);
        default:
            return 0;
        }
    case 1:
        switch (sub) {
        case 1:
            g_local_dtr = (arg & 1u) != 0;
            set_local_rts((arg & 2u) != 0, 1);
            return 0;
        case 2:
            g_sio_mode = (uint16_t)arg;
            return 0;
        case 3:
            if (arg == 0 || (SIO_CLOCK_BASE % (uint32_t)arg) != 0) {
                return -1;
            }
            g_sio_baud = (uint32_t)arg;
            return 0;
        case 4:
            if (arg >= 5 && arg <= 8) {
                g_sio_charlen = (uint8_t)arg;
            }
            (void)g_sio_charlen;
            return 0;
        default:
            return 0;
        }
    case 2:
        switch (sub) {
        case 0:
            set_local_rts(0, 0);
            if (g_rx_pending_buf != NULL) {
                send_rx_cancel();
            }
            g_rx_pending_buf = NULL;
            g_rx_pending_len = 0;
            g_peer_rts_latched = 0;
            ring_reset();
            Host_SioResetSpinTick();
            return 0;
        case 1:
        case 2:
            return 0;
        case 3:
            if (g_rx_pending_buf != NULL) {
                send_rx_cancel();
            }
            g_rx_pending_buf = NULL;
            g_rx_pending_len = 0;
            set_local_rts(0, 0);
            Host_SioResetSpinTick();
            return 0;
        default:
            return 0;
        }
    case 3:
        switch (sub) {
        case 0:
            set_local_rts(arg != 0, 1);
            return 0;
        case 1:
            if (!g_connected || (!g_peer_rts && !g_peer_rts_latched)) {
                Host_SioPoll(1);
                sio_maybe_pump_host();
            }
            if (g_connected && (g_peer_rts || g_peer_rts_latched)) {
                g_peer_rts_latched = 0;
                return 1;
            }
            return 0;
        default:
            return 0;
        }
    case 4:
        if (sub == 0) {
            intptr_t prev = (intptr_t)(uintptr_t)g_poll_cb;
            g_poll_cb = (SioPollCb)arg;
            return prev;
        }
        return 0;
    case 5:
        return 0;
    default:
        return 0;
    }
}
