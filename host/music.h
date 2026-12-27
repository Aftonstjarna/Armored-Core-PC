#ifndef HOST_MUSIC_H
#define HOST_MUSIC_H

#include <stddef.h>
#include <stdint.h>

void Host_MusicSetDir(const char *dir);
void Host_MusicClearModDirs(void);
int Host_MusicAddModDir(const char *dir);
void Host_MusicRefresh(void);
void Host_MusicInit(void);
void Host_MusicShutdown(void);
void Host_MusicOnXaStart(int bank, int chan);
void Host_MusicOnXaStop(void);
void Host_MusicOnNestStart(void);
void Host_MusicOnNestStop(void);
void Host_MusicNextTrack(void);
void Host_MusicGetNowPlaying(char *out, size_t out_sz);
int Host_MusicIsActive(void);
int Host_MusicShouldMuteOrig(void);
int Host_MusicIsCompanion(void);
int Host_MusicIsXaSlot(void);
void Host_MusicWaitIdle(void);
void Host_MusicSetGameMasterVol(int vol127);
void Host_MusicSetGameBgmVol(int vol127);
int Host_MusicEffectiveGainQ12(void);
int Host_MusicComputeNormGainQ12(const int16_t *pcm, size_t frames);
void Host_MusicMix(int16_t *stereo_buf, int frames);

#endif /* HOST_MUSIC_H */
