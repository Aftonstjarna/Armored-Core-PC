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

#define AC_KEY_RS_UP    0x00010000u
#define AC_KEY_RS_DOWN  0x00020000u
#define AC_KEY_RS_LEFT  0x00040000u
#define AC_KEY_RS_RIGHT 0x00080000u
#define AC_KEY_RS_MASK  0x000F0000u

int Host_PadConnected(int port);
unsigned short Host_PadButtons(int port);
unsigned int Host_PadRightStick(int port);

int Host_CardLoad(int port, unsigned char *buf, int size);
int Host_CardStore(int port, const unsigned char *buf, int size);

void Host_Quit(const char *why);

#endif /* HOST_HOST_H */
