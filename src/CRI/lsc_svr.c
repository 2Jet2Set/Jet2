// CompileFlags: /O2 /Ob0 /Gy
/* CRI linked stream control (LSC): the server's per-entry states, start, read, end and the handle's
   execution (lsc_svr.obj of the SDK), on the slot layout of lsc.c (entry list at +0x38, stride 0x40);
   lsc_ExecHndl is called only from LSC_ExecServer of lsc.c. The image keeps lsc.c's copy of its message
   E0004: in the SDK lsc.obj's LSC_EntryFname uses it too, a function the game never calls, which the link
   drops while keeping its string; lsc.c stands for that use. Written from the disassembly. */
#include "cri_ext.h"

typedef struct {
	Sint32 stmId;
	char name[39];
	Sint8 pad_0x2b;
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

extern char lsc_fname[39];
extern void LSC_CallErrFunc(const char *fmt, ...);
extern Sint32 ADXT_GetStat(void *stm);
extern void *ADXSTM_OpenFnameRangeExRt(const char *fname, Sint32 a, Sint32 b, Sint32 c, SJ sj);
extern void ADXSTM_SetBufSize(void *stm, Sint32 minlen, Sint32 maxlen);
extern Sint32 ADXSTM_Seek(void *stm, Sint32 off);
extern Sint32 ADXSTM_Tell(void *stm);
extern void ADXSTM_Start(void *stm);
extern void ADXSTM_Close(void *stm);
extern void LSC_CallStatFunc(void);
extern Sint32 LSC_EntryFileRange(LSC *lsc, char *name, Sint32 a, Sint32 b, Sint32 c);
extern void *memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
extern Sint32 ADXB_GetSfreq(void *stm);

// Address: 0x00142F90
// Status: matching
// Starts the current list entry: opens the stream on first use (message E0004 when
// the open fails), sizes its buffer, seeks to 0 and starts it, then marks the entry
// as started. With an empty list a leftover stream is reported (E0006).
void lsc_StatWait(LSC *lsc)
{
	LSC_ENT *ent = &lsc->ent[lsc->curIdx];
	Sint32 nsct;
	if (lsc->nstm > 0) {
		if (lsc->stm == 0) {
			lsc->stm = ADXSTM_OpenFnameRangeExRt(ent->name, ent->openMode_MAYBE, ent->rangeOfst_MAYBE, ent->rangeSct_MAYBE, lsc->sj);
			if (lsc->stm == 0)
				LSC_CallErrFunc("E0004: Can not open '%s'", ent->name);
			nsct = (ADXB_GetSfreq(lsc->stm) + 2047) / 2048;
			lsc->busy = 0;
			lsc->nsct = nsct;
			ent->rdSct = 0;
		}
		if (lsc->busy == 0) {
			ADXSTM_SetBufSize(lsc->stm, lsc->reloadSct, lsc->ibufSize);
			ADXSTM_Seek(lsc->stm, 0);
			ADXSTM_Start(lsc->stm);
			lsc->busy = 1;
		}
		ent->stmStat = 1;
	} else if (lsc->stm != 0) {
		LSC_CallErrFunc("E0006: Illigal member nstm='%d' fp='%08x'h", lsc->nstm, lsc->stm);
	}
}

// Address: 0x00143070
// Status: matching
// Polls the stream of the current entry (E0007 without one): an error state ends
// the whole list, reading records the stream position, end of data marks the
// entry finished.
void lsc_StatRead(LSC *lsc)
{
	LSC_ENT *ent;
	Sint32 stat;
	if (lsc->stm == 0) {
		LSC_CallErrFunc("E0007: lsc->fp=NULL");
		return;
	}
	ent = &lsc->ent[lsc->curIdx];
	stat = ADXT_GetStat(lsc->stm);
	if (stat == 4) {
		lsc->stat = 3;
	} else if (stat == 2) {
		ent->rdSct = ADXSTM_Tell(lsc->stm);
	} else if (stat == 3) {
		ent->rdSct = lsc->nsct;
		ent->stmStat = 2;
	}
}

// Address: 0x001430E0
// Status: matching
// Closes the finished entry, advances the ring of 16 entries, ends the list when it
// ran out and, in mode 1, reports the finished entry through LSC_EntryFileRange.
void lsc_StatEnd(LSC *lsc)
{
	Sint32 a = 0;
	Sint32 b = 0;
	Sint32 c = 0;
	if (lsc->stm != 0) {
		ADXSTM_Close(lsc->stm);
		lsc->stm = 0;
		if (lsc->lpFlg == 1) {
			LSC_ENT *ent = &lsc->ent[lsc->curIdx];
			memcpy(lsc_fname, ent->name, 39);
			a = ent->openMode_MAYBE;
			b = ent->rangeOfst_MAYBE;
			c = ent->rangeSct_MAYBE;
		}
		lsc->nstm--;
		lsc->curIdx = (lsc->curIdx + 1) % 16;
		if (lsc->nstm <= 0) {
			LSC_CallStatFunc();
			lsc->stat = 1;
		}
		if (lsc->lpFlg == 1)
			LSC_EntryFileRange(lsc, lsc_fname, a, b, c);
	}
}

// Address: 0x00143180
// Status: matching
// Server step of an active list: dispatches on the state of the current entry
// (0 start, 1 poll, 2 finish).
void lsc_ExecHndl(LSC *lsc)
{
	if (lsc->pauseFlg != 1 && lsc->stat == 2 && lsc->nstm > 0) {
		if (lsc->ent[lsc->curIdx].stmStat == 1)
			lsc_StatRead(lsc);
		if (lsc->ent[lsc->curIdx].stmStat == 2)
			lsc_StatEnd(lsc);
		if (lsc->ent[lsc->curIdx].stmStat == 0)
			lsc_StatWait(lsc);
	}
}

// Address: 0x00261754
char lsc_fname[39] = {0};
