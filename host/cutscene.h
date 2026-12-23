#ifndef HOST_CUTSCENE_H
#define HOST_CUTSCENE_H

#include <stddef.h>

int Host_CutsceneFind(const char *stem, char *out, size_t out_sz);
int Host_CutscenePlay(const char *stem);

#endif /* HOST_CUTSCENE_H */
