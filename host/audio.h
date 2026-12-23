#ifndef HOST_AUDIO_H
#define HOST_AUDIO_H

/* SDL3 44.1 kHz stereo s16 audio stream driven by backend/psxspu.c. */

void Host_AudioOpen(int no_window);
void Host_AudioFeed(void);
void Host_AudioClose(void);
void Host_AudioClear(void);
void Host_AudioPushPcm(const int16_t *stereo, int frames);
void Host_AudioSetMasterVolume(int pct);
void Host_AudioPlayChime(void);

#endif /* HOST_AUDIO_H */
