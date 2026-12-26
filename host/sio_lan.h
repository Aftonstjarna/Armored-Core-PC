#ifndef HOST_SIO_LAN_H
#define HOST_SIO_LAN_H

#include <stddef.h>
#include <stdint.h>

#define HOST_SIO_DEFAULT_PORT 19970
#define SIO_MSG_RB_SETUP      0x05u
#define SIO_MSG_RB_READY      0x06u

int Host_SioConfigureHost(int port);
int Host_SioConfigureJoin(const char *host_port);
int Host_SioIsEnabled(void);
int Host_SioIsConnected(void);
int Host_SioIsHost(void);
int Host_SioGetPort(void);
int Host_SioGetPeerIp(char *out, size_t out_sz);
int Host_SioGetLatencyStats(int *out_rtt_ms, int *out_jitter_ms);
void Host_SioClearRbFrames(void);
int Host_SioSendRbFrame(uint8_t msg_type, const uint8_t *payload, uint8_t len);
int Host_SioPopRbFrame(uint8_t msg_type, uint8_t *out, uint8_t max_len);
void Host_SioGetStatus(char *out, size_t out_sz);
void Host_SioGetLocalIp(char *out, size_t out_sz);

static inline int Host_SioShouldAdoptPeerLobbySettings(int sio_enabled, int is_host, int waited_first) {
    return sio_enabled ? !is_host : (waited_first == 0);
}

static inline int Host_SioSpinClockAdvance(uint64_t *last_ms, uint64_t now_ms) {
    uint64_t diff;
    uint64_t steps;
    if (!last_ms) {
        return 0;
    }
    if (*last_ms == 0 || now_ms < *last_ms) {
        *last_ms = now_ms;
        return 0;
    }
    diff = now_ms - *last_ms;
    if (diff > 250ull) {
        /* Gap > 250 ms means we were not in an active spin-wait (e.g. rollback match, menu, or stage load). */
        *last_ms = now_ms;
        return 0;
    }
    if (diff >= 16ull) {
        steps = diff / 16ull;
        *last_ms += steps * 16ull;
        return (int)steps;
    }
    return 0;
}

void Host_SioPoll(int wait_ms);
int Host_SioSpinTick(void);
void Host_SioResetSpinTick(void);
void Host_SioShutdown(void);

int Host_SioIsFd(int fd);
int Host_SioOpen(const char *path, int flags);
int Host_SioRead(int fd, void *buf, int len);
int Host_SioWrite(int fd, const void *buf, int len);
void Host_SioClose(int fd);

intptr_t Host_SioControl(uint32_t cmd, uint32_t sub, uintptr_t arg);

#endif /* HOST_SIO_LAN_H */
