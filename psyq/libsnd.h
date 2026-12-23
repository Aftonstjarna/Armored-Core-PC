#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "psyq_types.h"

/* Psy-Q 4.7 libsnd / libspu interface for AC1 (Psy-Q long = int). */

#define SS_NOTICK 0x1000
#define SS_SERIAL_A 0
#define SS_MIX 0

void SsInit(void);
void SsStart(void);
void SsStart2(void);
void SsEnd(void);
void SsSetTickMode(int tick_mode);
void SsSeqCalledTbyT(void);
void SsSetTableSize(char *table, short s_max, short t_max);
void SsSetMVol(short voll, short volr);
void SsSetRVol(short voll, short volr);
void SsSetSerialAttr(char s_num, char attr, char mode);
void SsSetSerialVol(char s_num, short voll, short volr);
short SsSepOpen(u_long *addr, short vab_id, short seq_num);
void SsSepClose(short sep_access_num);
void SsSepPlay(short sep_access_num, short seq_num, char play_mode, short l_count);
void SsSepStop(short sep_access_num, short seq_num);
void SsSepSetVol(short sep_access_num, short seq_num, short voll, short volr);
short SsSeqOpen(u_long *addr, short vab_id);
void SsSeqClose(short seq);
void SsSeqPlay(short seq, char mode, short count);
void SsSeqStop(short seq);
void SsSeqSetVol(short seq, short voll, short volr);
long SsUtKeyOn(short vabid, short prog, short tone, short note, short fine, short voll, short volr);
long SsUtKeyOnV(short voice, short vabid, short prog, short tone, short note, short fine, short voll, short volr);
short SsUtKeyOffV(short voice);
short SsUtSetVVol(short voice, short voll, short volr);
short SsUtChangePitch(short voice, short vabid, short prog, short old_note, short old_fine, short new_note, short new_fine);
void SsUtAllKeyOff(short mode);
short SsUtSetReverbType(short type);
short SsUtSetReverbDepth(short ldepth, short rdepth);
short SsUtSetReverbDelay(short delay);
short SsUtSetReverbFeedback(short feedback);
void SsUtReverbOn(void);
short SsVabOpenHead(u_char *addr, short vabid);
short SsVabTransBody(u_char *addr, short vabid);
short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid);
short SsVabTransCompleted(short immediateFlag);
void SsVabClose(short vab_id);
void SpuGetAllKeysStatus(char *status);

#endif /* PSYQ_LIBSND_H */
