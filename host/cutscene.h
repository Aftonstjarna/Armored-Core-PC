#ifndef HOST_CUTSCENE_H
#define HOST_CUTSCENE_H

#include <stddef.h>

int Host_CutsceneFind(const char *stem, int lba, char *out, size_t out_sz);
void Host_CutsceneClearModDirs(void);
int Host_CutsceneAddModDir(const char *dir);
int Host_CutscenePlay(const char *stem, int lba);
void Host_CutsceneLogMovie(const char *stem, int lba, int replaced);
int Host_CutsceneDumpAll(int raw_str, int *out_dumped, int *out_skipped, char *out_dir, size_t out_dir_sz);

#endif /* HOST_CUTSCENE_H */
