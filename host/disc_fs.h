#ifndef HOST_DISC_FS_H
#define HOST_DISC_FS_H

/* Extracted-disc backend implementing the Host_Pak* interface used by psyq/libcd.c.
 * Reads files produced by the built-in ac1 installer (<assets_dir>/disc_index.txt + disc/). */

int Host_PakOpenDir(const char *assets_dir);
void Host_PakClose(void);
int Host_PakFind(const char *ps1_path, int *lba_out, int *size_out);
int Host_PakFileAt(int lba, int *sectors_out);
const char *Host_PakFilePath(int file_id);
int Host_PakSector(int lba, unsigned char *body);

#endif /* HOST_DISC_FS_H */
