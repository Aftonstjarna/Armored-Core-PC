#ifndef HOST_MUSIC_H
#define HOST_MUSIC_H

#include <stdint.h>

void Host_MusicSetDir(const char *dir);
void Host_MusicRefresh(void);
void Host_MusicInit(void);
void Host_MusicShutdown(void);
void Host_MusicOnXaStart(int bank, int chan);
void Host_MusicOnXaStop(void);
void Host_MusicOnNestStart(void);
void Host_MusicOnNestStop(void);
int Host_MusicIsActive(void);
int Host_MusicIsCompanion(void);
void Host_MusicMix(int16_t *stereo_buf, int frames);

#endif /* HOST_MUSIC_H */
