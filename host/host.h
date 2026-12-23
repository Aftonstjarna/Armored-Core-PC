#ifndef HOST_HOST_H
#define HOST_HOST_H

#include <stdint.h>

/* Minimal host interface shared by psyq/ and backend/.
 * Expanded in Milestone 1A-2 when the SDL3 window, input, audio, CD, and card host are wired. */

void Host_DisplayOn(void);
void Host_Frame(int x, int y, int w, int h);
int Host_VBlankWait(void);
void Host_PadRead(int port, uint8_t *buf, int len);
int Host_CardPath(int slot, char *out, int out_size);
int Host_DiscRead(int lba, void *buf, int sectors);

#endif /* HOST_HOST_H */
