#ifndef HOST_HOST_H
#define HOST_HOST_H

#include <stdint.h>

#include "host/disc_fs.h"
#include "host/shot.h"

/* Host interface shared by psyq/, backend/, and game code. */

void Host_DisplayOn(void);
void Host_VBlank(void);
unsigned long long Host_VBlankCount(void);
int Host_MoviesOn(void);

int Host_PadConnected(int port);
unsigned short Host_PadButtons(int port);

int Host_CardLoad(int port, unsigned char *buf, int size);
int Host_CardStore(int port, const unsigned char *buf, int size);

void Host_Quit(const char *why);

#endif /* HOST_HOST_H */
