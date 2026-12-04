// CompileFlags: /O2 /Gy
/* CRI mwSnd/mwlDs: DirectSound output port of the CRI ADX library (the
   "RNADS" object). A port is a 0x30 byte slot of a table of 16 at 0x272900
   that owns one streaming IDirectSoundBuffer and a copy of its WAVEFORMATEX.
   Written from the disassembly. */
#include "fold_mw_snd.h"
#include "cri.h"

// Layout: stand-in (own copies of WAVEFORMATEX and DSBUFFERDESC under a pragma, where dsound.h's types belong)
#pragma pack(push, 2)
typedef struct {
	Uint16 tag;
	Uint16 nch;
	Uint32 rate;
	Uint32 avg;
	Uint16 block;
	Uint16 bits;
	Uint16 cb;
} MWWFX;
#pragma pack(pop)

typedef struct {
	Uint32 size;
	Uint32 flags;
	Uint32 bytes;
	MWWFX *wfx;
	void *mixbins;
	Uint32 inputbin;
} MWDSBDESC;

typedef struct {
	void *vtbl;
	Sint32 used;
	void *dsb;
	MWWFX wfx;
	Sint16 unused_0x1e;
	// Layout: stand-in (the locked pointer is kept as a Sint32 word)
	Sint32 lockPtr_MAYBE;
	Sint32 nch;
	Sint32 chanSet_MAYBE;
	Sint32 rewindOnPlay_MAYBE;
} MWSND;

typedef __int64 Sint64;

extern MWSND mwg_ds_obj[16];
extern void *mwg_ds_dsound;
extern Sint64 mwg_ds_wait_ticks;
extern Sint32 mwg_ds_3dbuffer_flag;
extern void *mwg_dslib_vtbl[6];
extern void *mwg_ds_vtbl[24];

extern void mwRnaErrCallFunc(const char *msg, ...);
extern void mwlDsCopy1(Sint16 *dst, Sint16 *src, Sint32 nbyte);
extern void mwlDsCopy2(Sint16 *dst, Sint16 *src, Sint32 nbyte);

extern long __stdcall IDirectSound_CreateSoundBuffer(void *ds, MWDSBDESC *desc, void **ppbuf, void *outer);
extern long __stdcall IDirectSoundBuffer_SetHeadroom(void *buf, Uint32 headroom);
extern long __stdcall IDirectSoundBuffer_SetFrequency(void *buf, Uint32 freq);
extern long __stdcall IDirectSoundBuffer_Play(void *buf, Uint32 r1, Uint32 r2, Uint32 flags);
extern long __stdcall IDirectSoundBuffer_Stop(void *buf);
extern long __stdcall IDirectSoundBuffer_GetStatus(void *buf, Uint32 *status);
extern long __stdcall IDirectSoundBuffer_SetCurrentPosition(void *buf, Uint32 pos);
extern long __stdcall IDirectSoundBuffer_SetVolume(void *buf, Sint32 vol);
extern long __stdcall IDirectSoundBuffer_GetCurrentPosition(void *buf, Uint32 *play, Uint32 *write);
extern long __stdcall IDirectSoundBuffer_Lock(void *buf, Uint32 off, Uint32 len, void **p1, Uint32 *len1, void **p2, Uint32 *len2, Uint32 flags);
extern long __stdcall IDirectSoundBuffer_Unlock(void *buf, void *p1, Uint32 len1, void *p2, Uint32 len2);
extern unsigned long __stdcall IDirectSoundBuffer_Release(void *buf);
extern int __stdcall QueryPerformanceCounter(Sint64 *);
extern int __stdcall QueryPerformanceFrequency(Sint64 *);
extern void *memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)

static const char *const volatile mwg_ds_build = "\nRNADS Ver.3.05 Build:Dec 10 2001 17:51:38\n";

// Address: 0x00141270
// Status: matching
void MwSndInit(void *ds)
{
	Sint32 i;
	(void)mwg_ds_build;
	mwg_ds_dsound = ds;
	for (i = 0; i < 16; i++) {
		mwg_ds_obj[i].used = 0;
		mwg_ds_obj[i].dsb = 0;
	}
	QueryPerformanceFrequency(&mwg_ds_wait_ticks);
	mwg_ds_wait_ticks = mwg_ds_wait_ticks / 1500;
}

// Address: 0x001412E0
// Status: matching
void MwSndFinish(void)
{
	Sint32 i;
	mwg_ds_dsound = 0;
	for (i = 0; i < 16; i++) {
		mwg_ds_obj[i].used = 0;
		mwg_ds_obj[i].dsb = 0;
	}
}

// Address: 0x00141300
// Status: matching
MWSND *MwSndAllocPort(void)
{
	MWSND *h = 0;
	Sint32 i;
	for (i = 0; i < 16; i++) {
		if (mwg_ds_obj[i].used == 0) {
			h = &mwg_ds_obj[i];
			break;
		}
	}
	return h;
}

// Address: 0x00141330
// Status: matching
void mwlDsMakeDmyWfx(Sint32 nch, MWWFX *wfx)
{
	memset(wfx, 0, sizeof(MWWFX));
	wfx->nch = (Uint16)nch;
	wfx->block = (Uint16)(nch * 2);
	wfx->tag = 1;
	wfx->rate = 44100;
	wfx->bits = 16;
	wfx->cb = 0;
	wfx->avg = wfx->block * 44100;
}

// Address: 0x00141380
// Status: matching
// Quality: stand-in (the description's size is the number 0x18 where sizeof belongs)
void *mwSndOpenPort_child(Sint32 nch, Sint32 size)
{
	void *buf = 0;
	MWWFX wfx;
	MWDSBDESC desc;
	memset(&desc, 0, sizeof(desc));
	memset(&wfx, 0, sizeof(wfx));
	wfx.tag = 1;
	wfx.nch = (Uint16)nch;
	wfx.rate = 44100;
	wfx.block = (Uint16)(nch * 2);
	wfx.avg = wfx.block * 44100;
	wfx.bits = 16;
	wfx.cb = 0;
	desc.size = 0x18;
	desc.flags = 0x400a0;
	desc.wfx = &wfx;
	desc.bytes = size;
	if (mwg_ds_3dbuffer_flag == 1 && nch == 1)
		desc.flags = 0x400b0;
	if (IDirectSound_CreateSoundBuffer(mwg_ds_dsound, &desc, &buf, 0) != 0) {
		mwRnaErrCallFunc("E1223:Cannot create DirectSoundBuffer in mwSndOpenPort");
		buf = 0;
	}
	IDirectSoundBuffer_SetHeadroom(buf, 0);
	return buf;
}

// Address: 0x00141470
// Symbol: _mwSndOpenPort
// Status: matching
MWSND *mwSndOpenPort(Sint32 nch)
{
	MWSND *h;
	void *buf;
	MWWFX wfx;
	if (nch < 1 || nch > 2) {
		mwRnaErrCallFunc("E1221:Illigal parameter(MAXNCH) in mwSndOpenPort");
		return 0;
	}
	h = MwSndAllocPort();
	if (h == 0) {
		mwRnaErrCallFunc("E1222:Not enough instance(MWSND) in mwSndOpenPort");
		return 0;
	}
	h->vtbl = mwg_ds_vtbl;
	buf = mwSndOpenPort_child(nch, nch << 15);
	if (buf == 0) {
		h->used = 0;
		return 0;
	}
	h->dsb = buf;
	mwlDsMakeDmyWfx(nch, &wfx);
	h->wfx = wfx;
	h->chanSet_MAYBE = nch;
	h->nch = nch;
	h->used = 1;
	return h;
}

// Address: 0x00141530
// Status: matching
void MwSndClosePort(MWSND *h)
{
	if (h->used != 0) {
		if (h->dsb != 0) {
			IDirectSoundBuffer_Release(h->dsb);
			h->dsb = 0;
		}
		h->used = 0;
	}
}

// Address: 0x00141560
// Status: matching
// Quality: stand-in (the rate is copied into a block-scope local only for where the buffer is reloaded)
void mwSndPlay(MWSND *h)
{
	Sint64 t0, t1;
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	} else {
		/* The block-scope copy of the rate is what lets the compiler reload h->dsb for Play after pushing its constant arguments, as the original does. */
		Uint32 rate = h->wfx.rate;
		if (IDirectSoundBuffer_SetFrequency(h->dsb, rate) == 0) {
			if (IDirectSoundBuffer_Play(h->dsb, 0, 0, 1) != 0)
				mwRnaErrCallFunc("E1226:IDirectSoundBuffer_Play return error in mwSndPlay");
			if (h->rewindOnPlay_MAYBE == 1) {
				if (IDirectSoundBuffer_SetCurrentPosition(h->dsb, 0) != 0)
					mwRnaErrCallFunc("E1227:IDirectSoundBuffer_SetCurrentPosition return error");
				h->rewindOnPlay_MAYBE = 0;
			}
			QueryPerformanceCounter(&t0);
			do {
				QueryPerformanceCounter(&t1);
			} while (t1 - t0 <= mwg_ds_wait_ticks);
		} else {
			mwRnaErrCallFunc("E1228:IDirectSoundBuffer_SetFrequency return error in mwSndPlay");
		}
	}
}

// Address: 0x00141640
// Status: matching
// Symbol: _mwSndStop
void mwSndStop(MWSND *h)
{
	Sint64 t0, t1;
	Uint32 status;
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	if (IDirectSoundBuffer_Stop(h->dsb) == 0) {
		QueryPerformanceCounter(&t0);
		IDirectSoundBuffer_GetStatus(h->dsb, &status);
		if (status != 0) {
			do {
				QueryPerformanceCounter(&t1);
				if (t0 - t1 > mwg_ds_wait_ticks)
					break;
				IDirectSoundBuffer_GetStatus(h->dsb, &status);
			} while (status != 0);
		}
	} else {
		mwRnaErrCallFunc("E1229:IDirectSoundBuffer_Stop return error in mwSndStop");
	}
}

// Address: 0x00141700
// Status: matching
Sint32 mwSndGetBufSize(MWSND *h)
{
	void *p1, *p2;
	Uint32 len1, len2;
	if (IDirectSoundBuffer_Lock(h->dsb, 0, 4, &p1, &len1, &p2, &len2, 0) != 0) {
		mwRnaErrCallFunc("E1234:IDirectSoundBuffer_Lock return error");
		return 0;
	}
	IDirectSoundBuffer_Unlock(h->dsb, p1, len1, p2, len2);
	h->lockPtr_MAYBE = (Sint32)p1;
	return 0x8000 / h->wfx.bits * 8;
}

// Address: 0x00141780
// Status: matching
void mwSndSetNumChan(MWSND *h, Sint32 n)
{
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	h->chanSet_MAYBE = n;
}

// Address: 0x001417B0
// Status: matching
Sint32 mwSndGetPlayPos(MWSND *h)
{
	Sint32 ret = 0;
	Uint32 play, write;
	if (h->used == 0)
		return 0;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return 0;
	}
	if (IDirectSoundBuffer_GetCurrentPosition(h->dsb, &play, &write) == 0)
		ret = play / (h->wfx.bits >> 3) / h->nch;
	return ret;
}

// Address: 0x00141810
// Status: matching
void MwSndSetSfreq(MWSND *h, Uint32 rate)
{
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	h->wfx.rate = rate;
}

// Address: 0x00141840
// Status: matching
Uint32 mwSndGetSfreq(MWSND *h)
{
	if (h->used == 0)
		return 0;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return 0;
	}
	return h->wfx.rate;
}

// Address: 0x00141870
// Status: matching
void mwSndSetBitPerSmpl(MWSND *h, Sint32 bits)
{
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	h->wfx.bits = (Uint16)bits;
}

// Address: 0x001418A0
// Status: matching
Sint32 mwSndGetBitPerSmpl(MWSND *h)
{
	if (h->used == 0)
		return 0;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return 0;
	}
	return h->wfx.bits;
}

// Address: 0x001418D0
// Status: matching
void mwSndSetVol(MWSND *h, Sint32 vol)
{
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	if (IDirectSoundBuffer_SetVolume(h->dsb, vol * 10) != 0)
		mwRnaErrCallFunc("E1230:IDirectSoundBuffer_SetVolume return error in mwSndSetVol");
}

// Address: 0x00141910
// Status: matching
Sint32 mwSndGetVol(MWSND *h)
{
	if (h->used == 0)
		return 0;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return 0;
	}
	return 0;
}

// Address: 0x00141940
// Status: matching
// The second parameter is unused, and is what stops the error call being a tail jump.
void mwSndSetPan(MWSND *h, Sint32 a)
{
	if (h->used == 0)
		return;
	if (h->dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
}

// Address: 0x00141960
// Status: matching
void mwSndGetExPrm(MWSND *h, Sint32 a, Sint32 *p, Sint32 *q)
{
	*p = 0;
	*q = 0;
}

// The copy for one channel. Expanded at its one use, so it has no address; CRI's later library keeps it as
// mwlDsCopy ahead of the two below.
static void mwlDsCopy(void *dst, void *src, Sint32 nbyte)
{
	memcpy(dst, src, nbyte);
}

// Address: 0x00141980
// Status: matching
// The walking pointers are local copies of the arguments, declared before the count: that keeps
// their loads at entry, where walking the arguments themselves sinks them below the loop test.
void mwlDsCopy1(Sint16 *dst, Sint16 *src, Sint32 nbyte)
{
	Sint16 *d = dst;
	Sint16 *s = src;
	Sint32 n = (Uint32)(nbyte / 2) >> 1;
	while (n > 0) {
		*d = *s;
		d++;
		*d = *s;
		d++;
		s++;
		n--;
	}
}

// Address: 0x001419C0
// Status: matching
// Local copies of the arguments, as mwlDsCopy1.
void mwlDsCopy2(Sint16 *dst, Sint16 *src, Sint32 nbyte)
{
	Sint16 *d = dst;
	Sint16 *s = src;
	Sint32 n = (Uint32)(nbyte / 2) >> 1;
	while (n > 0) {
		*d = *s;
		s++;
		d += 2;
		n--;
	}
}

// Address: 0x00141A00
// Status: matching
// Three copy calls: the compiler pushes the two arguments they share ahead of the test and makes one call of the
// two to mwlDsCopy2.
void mwSndTrns(MWSND *h, Sint32 chan, Sint32 pos, Sint16 *src, Sint32 count)
{
	void *p1, *p2;
	Uint32 len1, len2;
	void *dsb;
	Sint32 bits, bytes, len, off;
	if (h->used == 0)
		return;
	dsb = h->dsb;
	if (dsb == 0) {
		mwRnaErrCallFunc("E1225:dsb(member in handle) is NULL");
		return;
	}
	bits = h->wfx.bits;
	bytes = bits * count / 8;
	if (bytes < 0x20)
		return;
	len = h->nch * bytes;
	off = bits * pos / 8 * h->nch;
	if (IDirectSoundBuffer_Lock(dsb, off, len, &p1, &len1, &p2, &len2, 0) != 0)
		mwRnaErrCallFunc("E1234:IDirectSoundBuffer_Lock return error");
	if (h->nch == 1) {
		mwlDsCopy(p1, src, len1);
	} else if (h->chanSet_MAYBE == 1) {
		mwlDsCopy1((Sint16 *)p1, src, len1);
	} else if (chan != 0) {
		mwlDsCopy2((Sint16 *)p1 + 1, src, len1);
	} else {
		mwlDsCopy2((Sint16 *)p1, src, len1);
	}
	if (IDirectSoundBuffer_Unlock(dsb, p1, len1, p2, len2) != 0)
		mwRnaErrCallFunc("E1235:IDirectSoundBuffer_Unlock return error");
}

// Address: 0x00141B30
// Status: matching
void mwSndStopTrns(MWSND *h)
{
	h->rewindOnPlay_MAYBE = 1;
}

// Address: 0x00141B40
// Status: matching
Sint32 mwSndAdjstBufPause(Sint32 a, Sint32 b, Sint32 *out)
{
	*out = 0;
	return 0;
}

// Address: 0x00141B50
// Status: matching
void *mwSndGetLibHn(void)
{
	return mwg_dslib_vtbl;
}

extern void SJUNI_Destroy();
extern void SJUNI_EntryErrFunc();
extern void SJUNI_GetChunk();
extern void SJUNI_GetNumData();
extern void SJUNI_GetUuid();
extern void SJUNI_IsGetChunk();
extern void SJUNI_PutChunk();
extern void SJUNI_Reset();
extern void SJUNI_UngetChunk();


extern void * mwg_ds_dsound;

// Address: 0x0022DC68
// Layout: stand-in (a table of void pointers cast from functions where the lock interface struct belongs)
void *mwg_dslib_vtbl[6] = {
	0, 0, 0, (void *)MwSndInit,
	(void *)MwSndFinish, (void *)mwSndOpenPort
};

extern void mwDmyGetTrnsStat();
static void cri_nop(void) { }
static Sint32 cri_return0(void) { return 0; }
// Address: 0x0022DC80
// Layout: stand-in (a table of void pointers cast from functions where the driver's vtable struct belongs)
void *mwg_ds_vtbl[24] = {
	0, 0, 0, (void *)MwSndClosePort,
	(void *)mwSndPlay, (void *)mwSndStop, (void *)mwSndGetBufSize, (void *)mwSndSetNumChan,
	(void *)mwSndGetPlayPos, (void *)MwSndSetSfreq, (void *)mwSndGetSfreq, (void *)mwSndSetBitPerSmpl,
	(void *)mwSndGetBitPerSmpl, (void *)mwSndSetVol, (void *)mwSndGetVol, (void *)mwSndSetPan,
	(void *)mwSndGetVol, (void *)cri_nop, (void *)mwSndGetExPrm, (void *)mwSndTrns,
	(void *)mwSndStopTrns, (void *)mwDmyGetTrnsStat, (void *)mwSndAdjstBufPause, (void *)cri_return0
};
// Layout: stand-in (the text "MARK:lsc_obj" and SJUNI's vtable as one word table of this object, which puts them behind the port's vtable; they are data of other objects)
// Address: 0x0022DCE0
unsigned long sjuni_class_MAYBE[16] = {
	0x4b52414d, 0x63736c3a, 0x6a626f5f, 0, 0, 0, 0, (unsigned long)SJUNI_Destroy,
	(unsigned long)SJUNI_GetUuid, (unsigned long)SJUNI_Reset, (unsigned long)SJUNI_GetChunk, (unsigned long)SJUNI_UngetChunk, (unsigned long)SJUNI_PutChunk, (unsigned long)SJUNI_GetNumData, (unsigned long)SJUNI_IsGetChunk, (unsigned long)SJUNI_EntryErrFunc
};

// Address: 0x002615E4
Sint32 mwg_ds_3dbuffer_flag = {0};
