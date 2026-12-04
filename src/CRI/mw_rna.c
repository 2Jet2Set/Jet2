// CompileFlags: /O2 /Gy
/* CRI middleware audio renderer (mwRna): mw_rna.obj of the CRI ADX library.
   An instance is a 0xA4 byte slot of a 16 entry table at mwRnaInstances
   (0x27B1C0); it drives a sound output object (drv) with one SJ per channel.
   The service and position helpers are written from the disassembly. */
#include "cri_ext.h"

typedef struct {
	void *unusedSlots[3];
	void (*destroy)(void *drv);
	void (*start)(void *drv);
	void (*halt_MAYBE)(void *drv);
	Sint32 (*getBufSize)(void *drv);
	void (*setNumChan)(void *drv, Sint32 n);
	Sint32 (*getPlayPos)(void *drv, Sint32 n);
	void (*setSfreq)(void *drv, Sint32 v);
	Sint32 (*getSfreq)(void *drv);
	void (*setBitPerSmpl)(void *drv, Sint32 v);
	Sint32 (*getBitPerSmpl)(void *drv);
	void (*setOutVol)(void *drv, Sint32 v);
	Sint32 (*getOutVol)(void *drv);
	void (*setOutPan)(void *drv, Sint32 ch, Sint32 pan);
	Sint32 (*getOutPan)(void *drv, Sint32 ch);
	void (*setStmInfo_MAYBE)(void *drv, Sint32 a, Sint32 b, Sint32 c);
	void (*getStmInfo_MAYBE)(void *drv, Sint32 a, Sint32 *b, Sint32 *c);
	void (*copyData)(void *drv, Sint32 ch, Sint32 pos, void *data, Sint32 len);
	void (*stop)(void *drv, Sint32 arg);
	Sint32 (*isdone)(void *drv, Sint32 ch);
	Sint32 (*adjustBuf_MAYBE)(void *drv, Sint32 a, Sint32 *b);
} MWRNA_DRV_VTBL;

typedef struct {
	MWRNA_DRV_VTBL *vtbl;
} MWRNA_DRV;

typedef struct {
	Sint8 used;
	union {
		Uint8 state;
		struct {
			Uint8 b0 : 1;
			Uint8 b1 : 1;
			Uint8 b2 : 1;
		} f;
	};
	Uint8 maxNch;
	Uint8 nch;
	Sint8 posResync_MAYBE;
	Sint8 transPending;
	Sint8 stopWhenDry_MAYBE;
	Sint8 preRollDone_MAYBE;
	Sint32 bitPerSmpl;
	Sint32 sfreq;
	SJ sjo[2];
	SJCK ck[2];
	Sint32 bufSize;
	Sint32 wrPos;
	Sint32 rdPos;
	Sint32 numData;
	MWRNA_DRV *drv;
	Sint32 transLen;
	Sint32 playStartNum;
	Sint32 preRoll_MAYBE;
	Sint32 rdTotal;
	Sint32 wrTotal;
	Sint32 flshPos;
	Sint32 flshTotal;
	Sint32 flshLen;
	Sint32 copyPending;
	Sint32 outVol;
	Sint32 pan[2];
	Sint32 stmY_MAYBE;
	Sint32 stmV0_MAYBE;
	Sint32 unused_0x74;
	Sint32 unused_0x78;
	Sint32 stmV1_MAYBE;
	Sint32 stmV2_MAYBE;
	Sint32 unused_0x84;
	Sint32 flshRewind_MAYBE;
	Sint32 swBusy_MAYBE;
	Sint32 playMode;
	Sint32 playApplied;
	Sint32 relatch_MAYBE;
	Sint32 outVolCmd;
	Sint32 outVolApplied;
} MWRNA;

extern MWRNA mwRnaInstances[16];
extern Sint32 mwg_rna_wait_cnt;
extern Sint32 mwg_rna_not_end_cnt;
extern Sint32 mwg_rna_tcnt0_MAYBE;
extern Sint32 mwg_rna_tcnt1_MAYBE;
extern Sint32 mwg_rna_init_cnt;
extern Sint32 mwg_rna_exec_flag;
extern void mwlRnaExecSvrHndl(MWRNA *rna);
extern void mwRnaSetOutPan(MWRNA *rna, Sint32 ch, Sint32 pan);
struct MWRNA_LOCK_IF {
	void *unusedSlots[3];
	void (*init)(void *arg);
	void (*finish_MAYBE)(void);
	MWRNA_DRV *(*create)(Sint32 nch);
};
extern struct MWRNA_LOCK_IF *mwg_sndlib_vtbl;
extern void *mwg_sndlib_obj;
extern void (*mwg_dmy_tmr_func)(void);
extern void *mwg_dmylib_vtbl[6];
extern Sint32 mwg_rna_zero[0x208];
extern Sint32 mwg_rna_zero_adpcm[0x200];
extern Sint32 mwTmrGetTime(void);
extern void NoOp(void);
extern struct MWRNA_LOCK_IF *mwSndGetLibHn(void);
extern void mwRnaErrEntryFunc(Sint32 a, Sint32 b);
extern void mwRnaErrCallFunc(const char *msg);
extern void wxCrsLock(Sint32 *state);
extern void wxCrsUnlock(Sint32 *state);
extern void SJ_SplitChunk(SJCK *src, Sint32 nbyte, SJCK *first, SJCK *rest);
// Layout: stand-in (the image keeps E1205 right behind the version string: mwRnaFlush, which the link dropped, used it
// first, behind mwRnaStop as in the SDK's mw_rna.obj; written out it is one more entry in the linker's sort of identical
// functions, which moves kept copies, and no single fold stand-in it could replace keeps them all)
extern __declspec(selectany) const char * const mwrna_illegal_handle = "E1205:Illigal parameter (MWRNA=NULL)";
static const char *const volatile mwg_rna_build = "\nRNA Ver.3.14 Build:Dec 10 2001 17:51:38\n";

// Address: 0x0013E440
// Status: matching
void mwRnaInit(void)
{
	(void)mwg_rna_build;
	if (mwg_rna_init_cnt == 0) {
		NoOp();
		memset(mwRnaInstances, 0, sizeof(mwRnaInstances));
		memset(mwg_rna_zero, 0, sizeof(mwg_rna_zero));
		memset(mwg_rna_zero_adpcm, 0x80, sizeof(mwg_rna_zero_adpcm));
		if (mwg_sndlib_vtbl == 0)
			mwg_sndlib_vtbl = mwSndGetLibHn();
		mwg_sndlib_vtbl->init(mwg_sndlib_obj);
		mwRnaErrEntryFunc(0, 0);
	}
	mwg_rna_init_cnt++;
}

// Address: 0x0013E4B0
// Status: matching
void mwRnaSetupSnd(struct MWRNA_LOCK_IF *iface, void *arg)
{
	if (arg == 0) {
		mwg_sndlib_vtbl = &mwg_dmylib_vtbl;
		mwg_sndlib_obj = 0;
		mwg_dmy_tmr_func = (void (*)(void))mwTmrGetTime;
		return;
	}
	mwg_sndlib_vtbl = iface;
	mwg_sndlib_obj = arg;
}

// Address: 0x0013E4F0
// Status: matching
void mwlRnaSetInitMember(MWRNA *rna)
{
	rna->state = 0;
	rna->posResync_MAYBE = 0;
	rna->transPending = 0;
	rna->stopWhenDry_MAYBE = 0;
	rna->numData = 0;
	rna->wrPos = 0;
	rna->rdPos = 0;
	rna->playStartNum = 0x2000;
	rna->preRoll_MAYBE = 0x2000;
	rna->rdTotal = 0;
	rna->outVol = 0;
	rna->stmY_MAYBE = 0;
	rna->stmV0_MAYBE = -45;
	rna->unused_0x74 = 0;
	rna->unused_0x78 = 0;
	rna->stmV1_MAYBE = 0;
	rna->stmV2_MAYBE = 0;
	rna->unused_0x84 = 0;
	rna->swBusy_MAYBE = 0;
	rna->preRollDone_MAYBE = 0;
	rna->flshRewind_MAYBE = 0;
}

// Address: 0x0013E550
// Status: matching
MWRNA *getMwRnaInstance(void)
{
	MWRNA *rna = 0;
	Sint32 i;
	for (i = 0; i < 16; i++) {
		if (mwRnaInstances[i].used == 0) {
			rna = &mwRnaInstances[i];
			break;
		}
	}
	return rna;
}

// Address: 0x0013E590
// Status: matching
void mwRnaStop(MWRNA *rna)
{
	MWRNA_DRV *drv = rna->drv;
	drv->vtbl->stop(drv, 0);
}

// Hands one channel's data to the output. Expanded at both of its uses, so it has no address; CRI's later library
// keeps it as mwlRnaStartCopy ahead of mwlRnaIsCopyEnd. The test is never true where it is expanded.
static Sint32 mwlRnaStartCopy(MWRNA *rna, Sint32 ch, Sint32 pos, void *data, Sint32 n)
{
	if (n <= 0)
		return 0;
	rna->drv->vtbl->copyData(rna->drv, ch, pos, data, n);
	rna->copyPending = 1;
	return n;
}

// Address: 0x0013E5B0
// Status: matching
// Returns 1 once every channel's driver reports the copy done, clearing the
// pending flag (copyPending). Matching shape: ret is assigned after the early
// return, the flags are set high index first, and the final test re-reads
// ret (`if (ret == 1)`); that keeps 1 live in ebp and the failure arm first.
Sint32 mwlRnaIsCopyEnd(MWRNA *rna)
{
	Sint32 flag[2];
	Sint32 i;
	Sint32 ret;
	if (rna->copyPending == 0)
		return 0;
	ret = 1;
	flag[1] = 1;
	flag[0] = 1;
	for (i = 0; i < rna->nch; i++) {
		if (rna->drv->vtbl->isdone(rna->drv, i) != 1)
			flag[i] = 0;
	}
	if (flag[0] == 0 || flag[1] == 0)
		ret = 0;
	if (ret == 1)
		rna->copyPending = 0;
	return ret;
}

// Address: 0x0013E630
// Status: matching
// The chunk is copied field by field (data, then len); a struct assignment
// swapped the sjo and chunk cursor registers and anchored the cursor on data.
void mwlRnaAddWrPos(MWRNA *rna)
{
	Sint32 lock;
	Sint32 i;
	SJCK src;
	SJCK put;
	SJCK rest;
	wxCrsLock(&lock);
	for (i = 0; i < rna->nch; i++) {
		if (rna->sjo[i] == 0)
			mwRnaErrCallFunc("E1213:mwlRnaAddWrPos rna->sj=NULL");
	}
	for (i = 0; i < rna->nch; i++) {
		src.data = rna->ck[i].data;
		src.len = rna->ck[i].len;
		SJ_SplitChunk(&src, rna->bitPerSmpl * rna->transLen / 8, &put, &rest);
		rna->sjo[i]->vtbl->PutChunk(rna->sjo[i], 0, &put);
		rna->sjo[i]->vtbl->UngetChunk(rna->sjo[i], 1, &rest);
	}
	{
		Sint32 n = rna->transLen;
		rna->numData += n;
		rna->transLen = 0;
		rna->wrPos = (rna->wrPos + n) % rna->bufSize;
		rna->wrTotal += n;
	}
	wxCrsUnlock(&lock);
}

// Address: 0x0013E730
// Status: matching
// Moves the flush position on by the pending count (flshLen). Assigning the
// wrapped position straight to flshPos keeps the count update after the
// division, as in the original (a separate position local moved it before).
// /O2 also inlines this body into mwRnaSetTransSw and mwRnaAdjustBuf.
void mwlRnaAddFlshPos(MWRNA *rna)
{
	Sint32 n = rna->flshLen;
	rna->flshPos = (rna->flshPos + n) % rna->bufSize;
	rna->flshTotal += n;
	rna->flshLen = 0;
}

// Address: 0x0013E750
// Status: matching
// Polls mwlRnaIsCopyEnd up to 200 times, counting the polls in mwg_rna_wait_cnt.
// The counter is a plain global (volatile gave inc in eax instead of edx).
void mwlRnaWaitTransEnd(MWRNA *rna)
{
	Sint32 i;
	mwg_rna_wait_cnt = 0;
	for (i = 0; i < 200; i++) {
		if (mwlRnaIsCopyEnd(rna) == 1)
			break;
		mwg_rna_wait_cnt++;
	}
}

// Address: 0x0013E790
// Status: matching
// A mono output sends what its one chunk holds, a stereo one the shorter of its two chunks, and the first chunk's
// length is written in each arm. With it assigned once ahead of an `&&` the instructions are the same but max
// crosses three blocks on its way to the clamp instead of five, outranks the cursor over the joints and takes its
// register in the first loop. The data and the position of the copy are locals read ahead of the first counter
// store, where the original has their loads. CRI's later library has this function with the copy as a real call, and
// this source built that way is its code. The two counters are one array there, mwg_rna_tcnt[2].
Sint32 mwlRnaStartTrans(MWRNA *rna)
{
	Sint32 ret = 0;
	Sint32 unit = 32 / rna->bitPerSmpl * 8;
	Sint32 max = (rna->bufSize - rna->numData) / unit * unit;
	Sint32 n;
	Sint32 i;
	for (i = 0; i < rna->nch; i++) {
		if (rna->sjo[i] == 0)
			mwRnaErrCallFunc("E1212:mwlRnaStartTrans rna->sj=NULL");
		rna->sjo[i]->vtbl->GetChunk(rna->sjo[i], 1, rna->bitPerSmpl * max / 8, &rna->ck[i]);
	}
	if (rna->nch == 1)
		n = rna->ck[0].len;
	else if (rna->ck[0].len < rna->ck[1].len)
		n = rna->ck[0].len;
	else
		n = rna->ck[1].len;
	n = n / rna->bitPerSmpl * 8;
	if (n >= max)
		n = max;
	if (n >= rna->bufSize - rna->wrPos)
		n = rna->bufSize - rna->wrPos;
	n = n / unit * unit;
	if (n <= 0) {
		for (i = 0; i < rna->nch; i++) {
			if (rna->sjo[i] == 0)
				mwRnaErrCallFunc("E1212:mwlRnaStartTrans rna->sj=NULL");
			rna->sjo[i]->vtbl->UngetChunk(rna->sjo[i], 1, &rna->ck[i]);
		}
		return 0;
	}
	for (i = 0; i < rna->nch; i++) {
		void *data = rna->ck[i].data;
		Sint32 pos = rna->wrPos;
		mwg_rna_tcnt0_MAYBE = 0;
		ret = mwlRnaStartCopy(rna, i, pos, data, n);
		mwg_rna_tcnt1_MAYBE = 0;
	}
	rna->transLen = ret;
	return ret;
}

// Address: 0x0013E920
// Status: matching
// ret is declared (and zeroed) first, so it gets a frame slot instead of the dead rna argument slot, and the clamp
// to the ring space writes a second variable (len) from either arm.
Sint32 mwlRnaInsrtSlntDat(MWRNA *rna)
{
	Sint32 ret = 0;
	Sint32 unit = 32 / rna->bitPerSmpl * 8;
	Sint32 n = (rna->bufSize - rna->flshTotal - rna->numData) / unit * unit;
	Sint32 lim;
	Sint32 len;
	Sint32 i;
	Sint32 buf;
	if (n < rna->bufSize - rna->flshPos)
		len = n;
	else
		len = rna->bufSize - rna->flshPos;
	lim = 0x800 / rna->bitPerSmpl * 8;
	if (len >= lim)
		len = lim;
	n = len / unit * unit;
	if (n <= 0)
		return 0;
	if (rna->bitPerSmpl == 4)
		buf = (Sint32)mwg_rna_zero_adpcm;
	else
		buf = (Sint32)mwg_rna_zero;
	buf = (buf + 0x20) & ~0x1f;
	for (i = 0; i < rna->nch; i++)
		ret = mwlRnaStartCopy(rna, i, rna->flshPos, (void *)buf, n);
	rna->flshLen = ret;
	return ret;
}

// Address: 0x0013E9E0
// Status: matching
// Applies a changed playMode (1: vf4, otherwise vf5) and the outVolCmd value to
// the driver. The playApplied update is written once after the if/else; copied
// into both arms it moved the drv load before the compare.
void mwlRnaExecCmd(MWRNA *rna)
{
	if (rna->playMode != rna->playApplied) {
		if (rna->playMode == 1)
			rna->drv->vtbl->start(rna->drv);
		else {
			rna->drv->vtbl->halt_MAYBE(rna->drv);
			rna->relatch_MAYBE = 0;
		}
		rna->playApplied = rna->playMode;
	} else if (rna->playApplied == 1 && rna->relatch_MAYBE == 1) {
		rna->drv->vtbl->halt_MAYBE(rna->drv);
		rna->drv->vtbl->start(rna->drv);
		rna->relatch_MAYBE = 0;
	}
	if (rna->outVolCmd != rna->outVolApplied) {
		rna->drv->vtbl->setOutVol(rna->drv, rna->outVolCmd);
		rna->outVolApplied = rna->outVolCmd;
	}
}

// The two switches of the state byte. Expanded at every use, so they have no address; CRI's later library keeps
// them as mwRnaGetTransSw and mwRnaGetPlaySw. The check for a NULL handle goes where they are expanded, but the
// result it would have set to -1 keeps its place on the stack: that is the store of the bit ahead of each test.
static Sint32 mwRnaGetTransSw(MWRNA *rna)
{
	if (rna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return -1;
	}
	return rna->state & 1;
}

static Sint32 mwRnaGetPlaySw(MWRNA *rna)
{
	if (rna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return -1;
	}
	return (rna->state >> 1) & 1;
}

// Address: 0x0013EA90
// Status: matching
Sint32 mwRnaGetNumData(MWRNA *mwrna)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return -1;
	}
	return mwrna->numData;
}

// Address: 0x0013EAB0
// Status: matching
// Rescales the buffer length bufSize to the new sample width v. The byte
// count needs its own local: written as one expression, bitPerSmpl loads first.
void mwRnaSetBitPerSmpl(MWRNA *mwrna, Sint32 v)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	{
		Sint32 bytes = mwrna->bufSize * mwrna->bitPerSmpl / 8;
		mwrna->bufSize = bytes / v * 8;
	}
	mwrna->drv->vtbl->setBitPerSmpl(mwrna->drv, v);
	mwrna->bitPerSmpl = v;
}

// Address: 0x0013EB00
// Status: matching
void mwRnaSetSfreq(MWRNA *mwrna, Sint32 v)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	mwrna->drv->vtbl->setSfreq(mwrna->drv, v);
	mwrna->sfreq = v;
}

// Address: 0x0013EB30
// Status: matching
void mwRnaSetOutVol(MWRNA *mwrna, Sint32 v)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	if (v >= 0) {
		v = 0;
	} else if (v <= -999) {
		v = -999;
	}
	mwrna->outVolCmd = v;
	mwrna->outVol = v;
}

// Address: 0x0013EB70
// Status: matching
void mwRnaSetOutPan(MWRNA *mwrna, Sint32 ch, Sint32 pan)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	if (ch >= 0 && ch < mwrna->nch) {
		if (pan < -15)
			pan = -15;
		else if (pan > 15)
			pan = 15;
		mwrna->drv->vtbl->setOutPan(mwrna->drv, ch, pan);
		mwrna->pan[ch] = pan;
	}
}

// Address: 0x0013EBD0
// Status: matching
// Reads the state of the sound output (frequency, bits, volume, the pan of both channels and
// two more pairs of values) back into the instance after the output was reset.
// Slots (families.md 5, rule 1): v0..v2 are scalars with two references each,
// x has one and pan is an 8-byte array, giving v0, v1, v2, x, pan from the
// bottom of the frame; y takes the dead mwrna argument slot.
void mwRnaSetStmHdInfo(MWRNA *mwrna, Sint32 a, Sint32 *b)
{
	Sint32 v0;
	Sint32 v1;
	Sint32 v2;
	Sint32 x;
	Sint32 pan[2];
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	mwrna->drv->vtbl->setStmInfo_MAYBE(mwrna->drv, 4, a, 0);
	mwrna->drv->vtbl->getStmInfo_MAYBE(mwrna->drv, 4, b, &x);
	if (*b > 0) {
		Sint32 bits = mwrna->drv->vtbl->getBitPerSmpl(mwrna->drv);
		Sint32 freq = mwrna->drv->vtbl->getSfreq(mwrna->drv);
		Sint32 vol = mwrna->drv->vtbl->getOutVol(mwrna->drv);
		Sint32 y;
		pan[0] = mwrna->drv->vtbl->getOutPan(mwrna->drv, 0);
		pan[1] = mwrna->drv->vtbl->getOutPan(mwrna->drv, 1);
		mwrna->drv->vtbl->getStmInfo_MAYBE(mwrna->drv, 0, &y, &v0);
		mwrna->drv->vtbl->getStmInfo_MAYBE(mwrna->drv, 3, &v1, &v2);
		mwRnaSetBitPerSmpl(mwrna, bits);
		mwrna->drv->vtbl->setSfreq(mwrna->drv, freq);
		mwrna->outVol = vol;
		mwrna->pan[0] = pan[0];
		mwrna->pan[1] = pan[1];
		mwrna->stmY_MAYBE = y;
		mwrna->sfreq = freq;
		mwrna->stmV0_MAYBE = v0;
		mwrna->stmV1_MAYBE = v1;
		mwrna->stmV2_MAYBE = v2;
	}
}

// Address: 0x0013ECE0
// Status: matching
// Advances the play position from the driver's position (rounded down to the
// transfer unit of 0x20 / bitPerSmpl * 8 bytes) and charges the played bytes
// against numData; when more than was queued has played, bit 0 of the state
// marks the end.
void mwlRnaAddRdPos(MWRNA *rna)
{
	Sint32 lock;
	Sint32 old = rna->rdPos;
	Sint32 pos = rna->drv->vtbl->getPlayPos(rna->drv, 0);
	Sint32 unit = 0x20 / rna->bitPerSmpl * 8;
	Sint32 n;
	Sint32 rest;
	wxCrsLock(&lock);
	pos = pos / unit * unit;
	n = pos - old;
	rna->rdPos = pos;
	if (n < 0)
		n += rna->bufSize;
	rest = rna->numData - n;
	if (rest < 0) {
		rest = 0;
		n = rna->wrPos - old;
		if (mwRnaGetTransSw(rna) == 1) {
			rna->wrPos = pos;
			rna->posResync_MAYBE = 1;
		}
	}
	rna->numData = rest;
	rna->rdTotal += n;
	wxCrsUnlock(&lock);
}

// Address: 0x0013ED70
// Status: matching
// Finishes a pending transfer, then switches state bit 0: mode 0 clears it and
// rewinds the flush position, mode 1 sets it and resets the positions.
void mwRnaSetTransSw(MWRNA *rna, Sint32 mode)
{
	Sint32 lock;
	if (rna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	rna->swBusy_MAYBE = 1;
	if (rna->transPending == 1) {
		mwlRnaWaitTransEnd(rna);
		if (mwRnaGetTransSw(rna) == 1)
			mwlRnaAddWrPos(rna);
		else
			mwlRnaAddFlshPos(rna);
		rna->transPending = 0;
	}
	wxCrsLock(&lock);
	rna->swBusy_MAYBE = 0;
	if (mode == 0) {
		if (mwRnaGetTransSw(rna) == 1) {
			rna->flshPos = rna->wrPos;
			rna->flshLen = 0;
			rna->flshTotal = 0;
			rna->state &= 6;
		}
	} else if (mode == 1) {
		if (mwRnaGetTransSw(rna) == 0) {
			rna->wrPos = 0;
			rna->rdPos = 0;
			rna->numData = 0;
			rna->stopWhenDry_MAYBE = 0;
			rna->copyPending = 0;
			rna->rdTotal = 0;
			rna->wrTotal = 0;
			rna->transLen = 0;
			rna->posResync_MAYBE = 0;
			rna->flshPos = 0;
			rna->flshTotal = 0;
			rna->state |= 1;
		}
	}
	wxCrsUnlock(&lock);
}

// Address: 0x0013EE60
// Status: matching
// Records the mode in playMode and switches state bit 1: mode 0 clears it
// (and raises relatch_MAYBE), mode 1 sets it.
void mwRnaSetPlaySw(MWRNA *rna, Sint32 mode)
{
	Sint32 lock;
	if (rna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	wxCrsLock(&lock);
	rna->playMode = mode;
	if (mode == 0) {
		if (mwRnaGetPlaySw(rna) == 1) {
			rna->state &= 5;
			rna->relatch_MAYBE = 1;
		}
	} else if (mode == 1) {
		if (mwRnaGetPlaySw(rna) == 0)
			rna->state |= 2;
	}
	wxCrsUnlock(&lock);
}

// Address: 0x0013EF00
// Status: matching
// Per-instance server step (called for every used instance by mwRnaExecServer).
void mwlRnaExecSvrHndl(MWRNA *rna)
{
	if (rna->swBusy_MAYBE == 1)
		return;
	mwlRnaExecCmd(rna);
	if (mwRnaGetTransSw(rna) == 1 && rna->transPending == 1) {
		if (mwlRnaIsCopyEnd(rna) == 1) {
			mwlRnaAddWrPos(rna);
			rna->transPending = 0;
			mwg_rna_not_end_cnt = 0;
		} else {
			mwg_rna_not_end_cnt++;
		}
	}
	if (rna->stopWhenDry_MAYBE == 1 && rna->transPending == 0) {
		if (rna->sjo[0]->vtbl->GetNumData(rna->sjo[0], 1) < 0x20) {
			mwRnaSetTransSw(rna, 0);
			rna->stopWhenDry_MAYBE = 0;
		}
	}
	if (mwRnaGetPlaySw(rna) == 1)
		mwlRnaAddRdPos(rna);
	if (mwRnaGetTransSw(rna) == 1) {
		if (rna->transPending == 0 && mwlRnaStartTrans(rna) > 0)
			rna->transPending = 1;
	} else if (mwRnaGetPlaySw(rna) == 1) {
		if (rna->flshTotal < rna->bufSize) {
			if (rna->transPending == 1 && mwlRnaIsCopyEnd(rna) == 1) {
				mwlRnaAddFlshPos(rna);
				rna->transPending = 0;
			}
			if (rna->transPending == 0 && mwlRnaInsrtSlntDat(rna) > 0)
				rna->transPending = 1;
		}
	}
	if (rna->state == 5 && rna->numData >= rna->playStartNum && rna->preRollDone_MAYBE == 0) {
		mwRnaSetPlaySw(rna, 1);
		rna->playStartNum = 0x7fffffff;
	}
	if (rna->state == 6 && rna->numData == 0)
		mwRnaSetPlaySw(rna, 0);
}

// Address: 0x0013F080
// Status: matching
void mwRnaExecServer(void)
{
	Sint32 i;
	MWRNA *rna;
	if (mwg_rna_exec_flag != 1) {
		mwg_rna_exec_flag = 1;
		rna = mwRnaInstances;
		for (i = 0; i < 16; i++, rna++) {
			if (rna->used == 1)
				mwlRnaExecSvrHndl(rna);
		}
		mwg_rna_exec_flag = 0;
	}
}

// Moves a ring position back by n. The original reaches the position through the pointer: its length is
// read ahead of the position, which a field read through rna never is (CRI's later library writes the line out).
// Layout: stand-in (a made-up helper, written only to reach the position through a pointer; CRI's later library writes the line out)
static void subRingPos(MWRNA *rna, Sint32 *pos, Sint32 n)
{
	*pos = (*pos - n + rna->bufSize) % rna->bufSize;
}

// Address: 0x0013F0D0
// Status: matching
// Stops the transfer: finishes a pending one, then takes back from the driver
// what it has not played yet and rewinds the positions by that amount.
void mwRnaAdjustBuf(MWRNA *rna)
{
	Sint32 lock;
	Sint32 left;
	Sint32 done;
	if (rna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	wxCrsLock(&lock);
	if (rna->transPending == 1) {
		if (mwRnaGetTransSw(rna) == 1)
			mwlRnaAddWrPos(rna);
		else
			mwlRnaAddFlshPos(rna);
		rna->transPending = 0;
	}
	if (rna->rdPos == 0) {
		wxCrsUnlock(&lock);
		return;
	}
	if (rna->numData > 0) {
		done = rna->drv->vtbl->adjustBuf_MAYBE(rna->drv, rna->rdPos, &left);
		if (rna->flshRewind_MAYBE == 2)
			subRingPos(rna, &rna->flshPos, left);
		rna->wrPos = (rna->wrPos - left + rna->bufSize) % rna->bufSize;
		rna->rdPos += done - left;
		rna->numData -= done;
	}
	wxCrsUnlock(&lock);
}

// Address: 0x0013F1D0
// Status: matching
void mwRnaGetTime(MWRNA *mwrna, Sint32 *a, Sint32 *b)
{
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	*a = mwrna->wrTotal - mwrna->numData;
	*b = mwrna->sfreq;
}

// Address: 0x0013F200
// Status: matching
void mwRnaSetNumChan(MWRNA *mwrna, Sint32 nch)
{
	Sint32 i;
	Sint32 *pan;
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	if (nch > mwrna->maxNch) {
		mwRnaErrCallFunc("E1211:mwRnaSetNumChan Illigal parameter(NCH>MAXNCH)");
		return;
	}
	mwrna->nch = nch;
	mwrna->drv->vtbl->setNumChan(mwrna->drv, (Sint8)nch);
	if (nch == 1) {
		mwrna->pan[0] = 0;
		mwrna->pan[1] = 0;
	} else {
		mwrna->pan[0] = -15;
		mwrna->pan[1] = 15;
	}
	pan = mwrna->pan;
	for (i = 0; i < mwrna->nch; i++, pan++)
		mwRnaSetOutPan(mwrna, i, *pan);
}

// Address: 0x0013F290
// Status: matching
MWRNA *mwRnaCreate(SJ *sj, Sint32 maxnch)
{
	MWRNA *rna;
	Sint32 lock;
	Sint32 i;
	if (maxnch < 1 || maxnch > 2) {
		mwRnaErrCallFunc("E1201:mwRnaCreate Illigal parameter (MAXNCH)");
		return 0;
	}
	if (sj == 0) {
		mwRnaErrCallFunc("E1202:mwRnaCreate Illigal parameter (SJ)");
		return 0;
	}
	for (i = 0; i < maxnch; i++) {
		if (sj[i] == 0) {
			mwRnaErrCallFunc("E1202:mwRnaCreate Illigal parameter (SJ)");
			return 0;
		}
	}
	wxCrsLock(&lock);
	rna = getMwRnaInstance();
	if (rna == 0) {
		mwRnaErrCallFunc("E1203:mwRnaCreate Not enough instance (MWRNA)");
	} else {
		rna->nch = maxnch;
		rna->maxNch = maxnch;
		for (i = 0; i < maxnch; i++)
			rna->sjo[i] = sj[i];
		rna->drv = mwg_sndlib_vtbl->create(maxnch);
		if (rna->drv == 0) {
			mwRnaErrCallFunc("E1204:mwRnaCreate Cannot open MWSND");
			rna = 0;
		} else {
			mwlRnaSetInitMember(rna);
			rna->bufSize = rna->bufSize * rna->bitPerSmpl / 8 / 16 * 8;
			rna->drv->vtbl->setBitPerSmpl(rna->drv, 0x10);
			rna->bitPerSmpl = 0x10;
			rna->drv->vtbl->setSfreq(rna->drv, 0xac44);
			rna->sfreq = 0xac44;
			mwRnaSetNumChan(rna, rna->nch);
			rna->bufSize = rna->drv->vtbl->getBufSize(rna->drv);
			rna->used = 1;
		}
	}
	wxCrsUnlock(&lock);
	return rna;
}

// Address: 0x0013F3D0
// Status: matching
void mwRnaDestroy(MWRNA *mwrna)
{
	Sint32 lock;
	Sint32 i;
	if (mwrna == 0) {
		mwRnaErrCallFunc("E1205:Illigal parameter (MWRNA=NULL)");
		return;
	}
	wxCrsLock(&lock);
	if (mwrna->state != 0) {
		mwrna->drv->vtbl->stop(mwrna->drv, 0);
		while (mwrna->playApplied != 0)
			mwRnaExecServer();
	}
	mwrna->used = 0;
	for (i = 0; i < mwrna->maxNch; i++)
		mwrna->sjo[i] = 0;
	mwrna->drv->vtbl->destroy(mwrna->drv);
	memset(mwrna, 0, sizeof(MWRNA));
	wxCrsUnlock(&lock);
}

// Address: 0x0013F470
// Status: matching
void mwRnaFinish(void)
{
	Sint32 i;
	struct MWRNA_LOCK_IF *iface;
	if (--mwg_rna_init_cnt == 0) {
		for (i = 0; i < 16; i++) {
			if (mwRnaInstances[i].used == 1)
				mwRnaInstances[i].drv->vtbl->stop(mwRnaInstances[i].drv, 0);
		}
		for (i = 0; i < 16; i++) {
			if (mwRnaInstances[i].used == 1)
				mwRnaDestroy(&mwRnaInstances[i]);
		}
		iface = mwg_sndlib_vtbl;
		memset(mwRnaInstances, 0, sizeof(mwRnaInstances));
		memset(mwg_rna_zero, 0, sizeof(mwg_rna_zero));
		memset(mwg_rna_zero_adpcm, 0x80, sizeof(mwg_rna_zero_adpcm));
		iface->finish_MAYBE();
		NoOp();
	}
}

// Address: 0x00261594
Sint32 mwg_rna_init_cnt = {0};

// Address: 0x00261598
struct MWRNA_LOCK_IF * mwg_sndlib_vtbl = {0};

// Address: 0x0026159C
void * mwg_sndlib_obj = {0};

// Address: 0x002615A0
Sint32 mwg_rna_exec_flag = {0};

// Address: 0x002615A4
void (*mwg_dmy_tmr_func)(void) = {0};

// Address: 0x002615A8
Sint32 mwg_rna_wait_cnt = {0};

// Address: 0x002615AC
Sint32 mwg_rna_not_end_cnt = {0};
