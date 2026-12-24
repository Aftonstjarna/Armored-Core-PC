#ifndef HOST_CARD_H
#define HOST_CARD_H

/* Host directory-backed virtual PS1 memory cards for bu00: (slot 0) and bu10: (slot 1). */

void Host_CardSetDir(const char *dir);
void Host_CardResetDir(void);
const char *Host_CardGetDir(void);
int Host_CardImportMcds(void);
int Host_CardOpen(const char *path, int flags);
int Host_CardRead(int fd, void *buf, int len);
int Host_CardWrite(int fd, const void *buf, int len);
int Host_CardWriteAtomic(int slot, const char *name, const void *buf, int len);
void Host_CardClose(int fd);
int Host_CardFormat(const char *dev);
void *Host_CardFirstFile(const char *pattern, void *dir_out);
void *Host_CardNextFile(void *dir_out);

#endif /* HOST_CARD_H */
