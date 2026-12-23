#ifndef HOST_CUTSCENE_H
#define HOST_CUTSCENE_H

#include <stddef.h>

int Host_CutsceneFind(const char *stem, int lba, char *out, size_t out_sz);
int Host_CutscenePlay(const char *stem, int lba);

#endif /* HOST_CUTSCENE_H */
