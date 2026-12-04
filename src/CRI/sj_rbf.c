// CompileFlags: /O2 /Gy
/* CRI stream joint ring buffer (SJRBF): sj_rbf.obj of the CRI SJ library.
   A ring buffer of bufsize bytes followed by xsize mirror bytes; id 0 is the
   free area, id 1 the data. Objects come from a 256 entry pool at 0x277180.
   Written from the disassembly and checked against the vtable at 0x22DB38. */
#include "fold_sj_rbf.h"
#include "cri.h"

typedef struct {
	void *vtbl;
	Sint32 used;
	void *uuid;
	Sint32 ndata;
	Sint32 nfree;
	Sint32 freepos;
	Sint32 datapos;
	Sint8 *buf;
	Sint32 bufsize;
	Sint32 xsize;
	void (*errfn)(void *obj, Sint32 ecode);
	void *errobj;
} SJRBF;

extern SJRBF sjrbf_obj[256];
extern Sint32 sjrbf_init_cnt;
extern void *sjrbf_vtbl[12];
extern const Uint32 sjrbf_uuid[4];
extern void SjErrorHang_MAYBE(void);

extern void *memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)

extern void SJCRS_Lock(void);
extern void SJCRS_Unlock(void);

// Address: 0x0013F910
// Status: matching
void SJRBF_Init(void)
{
	if (sjrbf_init_cnt == 0)
		memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
	sjrbf_init_cnt++;
}

// Address: 0x0013F930
// Status: matching
void SJRBF_Finish(void)
{
	sjrbf_init_cnt--;
	if (sjrbf_init_cnt == 0)
		memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
}

void *SJRBF_GetUuid(SJRBF *sj)
{
	return sj->uuid;
}

void SJRBF_EntryErrFunc(SJRBF *sj, void (*func)(void *obj, Sint32 ecode), void *obj)
{
	sj->errfn = func;
	sj->errobj = obj;
}

// Address: 0x0013F950
// Status: matching
void SJRBF_Destroy(SJRBF *sj)
{
	SJCRS_Lock();
	if (sj != 0) {
		memset(sj, 0, sizeof(SJRBF));
		sj->used = 0;
	}
	SJCRS_Unlock();
}

// Address: 0x0013F980
// Status: matching
void SJRBF_Reset(SJRBF *sj)
{
	sj->ndata = 0;
	sj->nfree = sj->bufsize;
	sj->freepos = 0;
	sj->datapos = 0;
}

// Address: 0x0013F9A0
// Status: matching
Sint32 SJRBF_GetNumData(SJRBF *sj, Sint32 id)
{
	if (id == 1)
		return sj->ndata;
	if (id == 0)
		return sj->nfree;
	if (sj->errfn != 0)
		sj->errfn(sj->errobj, -3);
	return 0;
}

// Address: 0x0013F9E0
// Status: matching
// Both clamps are MIN style ternaries assigned straight to ck->len: the macro evaluates the sum where the
// comparison needs it, which sets the load order an if statement on a local does not.
void SJRBF_GetChunk(SJRBF *sj, Sint32 id, Sint32 nbyte, SJCK *ck)
{
	SJCRS_Lock();
	if (id == 0) {
		ck->len = (sj->nfree < (sj->xsize - sj->freepos + sj->bufsize)) ? sj->nfree : (sj->xsize - sj->freepos + sj->bufsize);
		ck->len = (ck->len < nbyte) ? ck->len : nbyte;
		ck->data = sj->buf + sj->freepos;
		sj->freepos = (sj->freepos + ck->len) % sj->bufsize;
		sj->nfree -= ck->len;
	} else if (id == 1) {
		ck->len = (sj->ndata < (sj->xsize - sj->datapos + sj->bufsize)) ? sj->ndata : (sj->xsize - sj->datapos + sj->bufsize);
		ck->len = (ck->len < nbyte) ? ck->len : nbyte;
		ck->data = sj->buf + sj->datapos;
		sj->datapos = (sj->datapos + ck->len) % sj->bufsize;
		sj->ndata -= ck->len;
	} else {
		ck->len = 0;
		ck->data = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	SJCRS_Unlock();
}

// Address: 0x0013FAD0
// Status: matching
// The wrap-around end is recomputed from ck (not from pos), and the two clamps are written
// in opposite senses: both are what the register choice in the copies requires.
void SJRBF_PutChunk(SJRBF *sj, Sint32 id, SJCK *ck)
{
	Sint32 pos;
	Sint32 end;
	Sint32 n;
	if (ck->len <= 0 || ck->data == 0)
		return;
	SJCRS_Lock();
	if (id == 1) {
		sj->ndata += ck->len;
		pos = ck->data - sj->buf;
		if (pos < sj->xsize) {
			n = sj->xsize - pos;
			if (ck->len < n)
				n = ck->len;
			memcpy(sj->buf + sj->bufsize + pos, ck->data, n);
		}
		end = ck->len + (ck->data - sj->buf);
		if (end > sj->bufsize) {
			n = ck->len;
			if (n >= end - sj->bufsize)
				n = end - sj->bufsize;
			memcpy(sj->buf, sj->buf + end - n, n);
		}
	} else if (id == 0) {
		sj->nfree += ck->len;
	} else {
		ck->len = 0;
		ck->data = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	SJCRS_Unlock();
}

// Address: 0x0013FBC0
// Status: matching
// Quality: stand-in (the handle argument is copied into a local of its own only for the registers)
// The handle is a local copy of the argument: that gives the original register assignment in the data
// branch (bufsize - len + pos, as the free branch). One spelling that gives these bytes.
void SJRBF_UngetChunk(SJRBF *sj, Sint32 id, SJCK *ck)
{
	SJRBF * rbf = sj;
	Sint32 pos;
	if (ck->len <= 0 || ck->data == 0)
		return;
	SJCRS_Lock();
	if (id == 0) {
		pos = (rbf->bufsize - ck->len + rbf->freepos) % rbf->bufsize;
		if (pos == (ck->data - rbf->buf) % rbf->bufsize) {
			rbf->freepos = pos;
			rbf->nfree += ck->len;
		} else if (rbf->errfn != 0) {
			rbf->errfn(rbf->errobj, -3);
		}
	} else if (id == 1) {
		pos = (rbf->bufsize - ck->len + rbf->datapos) % rbf->bufsize;
		if (pos == (ck->data - rbf->buf) % rbf->bufsize) {
			rbf->datapos = pos;
			rbf->ndata += ck->len;
		} else if (rbf->errfn != 0) {
			rbf->errfn(rbf->errobj, -3);
		}
	} else {
		ck->len = 0;
		ck->data = 0;
		if (rbf->errfn != 0)
			rbf->errfn(rbf->errobj, -3);
	}
	SJCRS_Unlock();
}

// Address: 0x0013FCA0
// Status: matching
Sint32 SJRBF_IsGetChunk(SJRBF *sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
	Sint32 len;
	SJCRS_Lock();
	if (id == 0) {
		len = (sj->nfree < (sj->xsize - sj->freepos + sj->bufsize)) ? sj->nfree : (sj->xsize - sj->freepos + sj->bufsize);
		len = (len < nbyte) ? len : nbyte;
	} else if (id == 1) {
		len = (sj->ndata < (sj->xsize - sj->datapos + sj->bufsize)) ? sj->ndata : (sj->xsize - sj->datapos + sj->bufsize);
		len = (len < nbyte) ? len : nbyte;
	} else {
		len = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	*rbyte = len;
	SJCRS_Unlock();
	return len == nbyte;
}

// Address: 0x0013FD30
// Status: matching
Sint8 *SJRBF_GetBufPtr(SJRBF *sj)
{
	return sj->buf;
}

// Address: 0x0013FD40
// Status: matching
Sint32 SJRBF_GetBufSize(SJRBF *sj)
{
	return sj->bufsize;
}

// Address: 0x0013FD50
// Status: matching
Sint32 SJRBF_GetXtrSize(SJRBF *sj)
{
	return sj->xsize;
}

// Address: 0x0013FD60
// Status: matching
// One shared unlock and return of sj: with an early return of 0 the null result is folded
// into eax instead of living in esi.
SJRBF *SJRBF_Create(Sint8 *buf, Sint32 bufsize, Sint32 xsize)
{
	SJRBF *sj;
	Sint32 i;
	SJCRS_Lock();
	for (i = 0; i < 256; i++) {
		if (sjrbf_obj[i].used == 0)
			break;
	}
	if (i == 256) {
		sj = 0;
	} else {
		sj = &sjrbf_obj[i];
		sj->buf = buf;
		sj->used = 1;
		sj->vtbl = sjrbf_vtbl;
		sj->bufsize = bufsize;
		sj->xsize = xsize;
		sj->uuid = (void *)sjrbf_uuid;
		sj->errfn = (void (*)(void *, Sint32))SjErrorHang_MAYBE;
		sj->errobj = sj;
		sj->ndata = 0;
		sj->nfree = bufsize;
		sj->freepos = 0;
		sj->datapos = 0;
	}
	SJCRS_Unlock();
	return sj;
}

// Address: 0x0022DB34
char *sj_build = "\nSJ Ver.6.02 Build:Dec 10 2001 17:51:36\n";

// Address: 0x0022DB38
// Layout: stand-in (a table of void pointers cast from functions where SJ_IF belongs)
void *sjrbf_vtbl[12] = {
	0, 0, 0, (void *)SJRBF_Destroy,
	(void *)SJRBF_GetUuid, (void *)SJRBF_Reset, (void *)SJRBF_GetChunk, (void *)SJRBF_UngetChunk,
	(void *)SJRBF_PutChunk, (void *)SJRBF_GetNumData, (void *)SJRBF_IsGetChunk, (void *)SJRBF_EntryErrFunc
};



// Address: 0x001DF748
const Uint32 sjrbf_uuid[4] = { 0x3b9a9e81, 0x11d20dbb, 0x4544bfa6, 0x00005453 };

// Address: 0x002615B8
Sint32 sjrbf_init_cnt = {0};
