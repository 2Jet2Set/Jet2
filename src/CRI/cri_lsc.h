/* CRI linked stream control (LSC): the handle and its file list, shared by the LSC objects. */
#ifndef CRI_LSC_H
#define CRI_LSC_H

#include "cri_ext.h"

typedef struct {
	Sint32 stmId;
	char name[0x28];
	Sint32 openMode_MAYBE;
	Sint32 rangeOfst_MAYBE;
	Sint32 rangeSct_MAYBE;
	Sint32 stmStat;
	Sint32 rdSct;
} LSC_ENT;

typedef struct {
	Sint8 used;
	Sint8 stat;
	Sint8 busy;
	Sint8 lpFlg;
	Sint8 pauseFlg;
	Sint8 pad_0x05[3];
	SJ sj;
	Sint32 unused_0x0c;
	Sint32 unused_0x10;
	Sint32 reloadSct;
	Sint32 ibufSize;
	Sint32 appendIdx;
	Sint32 curIdx;
	Sint32 nstm;
	void *stm;
	Sint32 nsct;
	Sint32 unused_0x30;
	Sint32 lpCnt_MAYBE;
	LSC_ENT ent[16];
} LSC;

extern void LSC_LockCrs(Sint32 *lock);
extern void LSC_UnlockCrs(Sint32 *lock);

#endif
