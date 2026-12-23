#include "psyq/psyq_log.h"

/* Clean AC1 libsnd stubs for Milestone 1A-2 (full SPU/VAB playback wires in next milestone). */

void SsInit(void) { PSYQ_LOG(""); }
void SsSetTableSize(char *table, short s_max, short t_max) { (void)table; (void)s_max; (void)t_max; }
void SsSetTickMode(long tick_mode) { (void)tick_mode; }
void SsStart2(void) { PSYQ_LOG(""); }
void SsSetMVol(short voll, short volr) { (void)voll; (void)volr; }
void SsSetSerialAttr(char s_num, char attr, char mode) { (void)s_num; (void)attr; (void)mode; }
void SsSetSerialVol(char s_num, short voll, short volr) { (void)s_num; (void)voll; (void)volr; }
void SsUtAllKeyOff(short mode) { (void)mode; }
short SsUtSetReverbDepth(short ldepth, short rdepth) { (void)ldepth; (void)rdepth; return 0; }
short SsUtSetReverbType(short type) { (void)type; return 0; }
void func_800228E4(void) {} /* SsUtReverbOn -> SpuSetReverb(1) */
void SsVabClose(short vab_id) { (void)vab_id; }
short SsVabOpenHead(unsigned char *addr, short vabid) { (void)addr; return vabid >= 0 ? vabid : 0; }
short SsVabTransBody(unsigned char *addr, short vabid) { (void)addr; return vabid >= 0 ? vabid : 0; }
short SsVabTransCompleted(short immediateFlag) { (void)immediateFlag; return 1; }
short SsSeqOpen(unsigned int *addr, short vab_id) { (void)addr; (void)vab_id; return 0; }
void SsSeqClose(short seq) { (void)seq; }
void SsSeqPlay(short seq, char mode, short count) { (void)seq; (void)mode; (void)count; }
void SsSeqStop(short seq) { (void)seq; }
void SsSeqSetVol(short seq, short voll, short volr) { (void)seq; (void)voll; (void)volr; }
void SsSetRVol(short voll, short volr) { (void)voll; (void)volr; }
long SsUtKeyOn(short vabid, short prog, short tone, short note, short fine, short voll, short volr) {
    (void)vabid; (void)prog; (void)tone; (void)note; (void)fine; (void)voll; (void)volr;
    return -1;
}

void Snd_HwVBlank(void) {}
