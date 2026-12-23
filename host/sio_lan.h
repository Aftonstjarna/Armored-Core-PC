#ifndef HOST_SIO_LAN_H
#define HOST_SIO_LAN_H

#include <stddef.h>
#include <stdint.h>

#define HOST_SIO_DEFAULT_PORT 19970

int Host_SioConfigureHost(int port);
int Host_SioConfigureJoin(const char *host_port);
int Host_SioIsEnabled(void);
int Host_SioIsConnected(void);
void Host_SioGetStatus(char *out, size_t out_sz);
void Host_SioGetLocalIp(char *out, size_t out_sz);

void Host_SioPoll(int wait_ms);
int Host_SioSpinTick(void);
void Host_SioShutdown(void);

int Host_SioIsFd(int fd);
int Host_SioOpen(const char *path, int flags);
int Host_SioRead(int fd, void *buf, int len);
int Host_SioWrite(int fd, const void *buf, int len);
void Host_SioClose(int fd);

int32_t Host_SioControl(uint32_t cmd, uint32_t sub, uintptr_t arg);

#endif /* HOST_SIO_LAN_H */
