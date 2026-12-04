// CompileFlags: /O2 /Ob0 /Gy
/* CRI stream joint over a fixed memory block (SJMEM): sj_mem.obj of the CRI
   SJ library. Only id 1 (data) is served; a pool of 32 objects at 0x276D00.
   Written from the disassembly; the SJ vtable slots confirm the identities
   (GetNumData, GetChunk, UngetChunk, PutChunk, IsGetChunk). */
#include "cri.h"

typedef struct {
	void *vtbl;
	Sint32 used;
	void *uuid;
	Sint32 ndata;
	Sint32 readpos;
	Sint8 *buf;
	Sint32 size;
	void (*errfn)(void *obj, Sint32 ecode);
	void *errobj;
} SJMEM;

extern SJMEM sjmem_obj[32];
extern Sint32 sjmem_init_cnt;

extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)

extern void SJCRS_Lock(void);
extern void SJCRS_Unlock(void);

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_mem.obj).
void SJMEM_Error(void *obj, Sint32 ecode)
{
	while (1)
		;
}

// Address: 0x0013FE40
// Status: matching
void SJMEM_Init(void)
{
	if (sjmem_init_cnt == 0)
		memset(sjmem_obj, 0, sizeof(sjmem_obj));
	sjmem_init_cnt++;
}

// Address: 0x0013FE60
// Status: matching
void SJMEM_Finish(void)
{
	sjmem_init_cnt--;
	if (sjmem_init_cnt == 0)
		memset(sjmem_obj, 0, sizeof(sjmem_obj));
}

// Address: 0x0013FE80
// Status: matching
void SJMEM_Destroy(SJMEM *sj)
{
	if (sj != 0) {
		memset(sj, 0, sizeof(SJMEM));
		sj->used = 0;
	}
}

void *SJMEM_GetUuid(SJMEM *sj)
{
	return sj->uuid;
}

// Address: 0x0013FEA0
// Status: matching
void SJMEM_EntryErrFunc(SJMEM *sj, void (*func)(void *obj, Sint32 ecode), void *obj)
{
	sj->errfn = func;
	sj->errobj = obj;
}

// Address: 0x0013FEC0
// Status: matching
void SJMEM_Reset(SJMEM *sj)
{
	sj->ndata = sj->size;
	sj->readpos = 0;
}

// Address: 0x0013FEE0
// Status: matching
Sint32 SJMEM_GetNumData(SJMEM *sj, Sint32 id)
{
	if (id == 1)
		return sj->ndata;
	if (id != 0 && sj->errfn != 0)
		sj->errfn(sj->errobj, -3);
	return 0;
}

// Address: 0x0013FF10
// Status: matching
void SJMEM_GetChunk(SJMEM *sj, Sint32 id, Sint32 nbyte, SJCK *ck)
{
	Sint32 n;
	SJCRS_Lock();
	if (id == 0) {
		ck->len = 0;
		ck->data = 0;
		SJCRS_Unlock();
		return;
	}
	if (id == 1) {
		n = sj->ndata;
		if (n >= nbyte)
			n = nbyte;
		ck->len = n;
		ck->data = sj->buf + sj->readpos;
		sj->readpos += n;
		sj->ndata -= ck->len;
		SJCRS_Unlock();
		return;
	}
	ck->len = 0;
	ck->data = 0;
	if (sj->errfn != 0)
		sj->errfn(sj->errobj, -3);
	SJCRS_Unlock();
}

// Address: 0x0013FF90
// Status: matching
void SJMEM_PutChunk(SJMEM *sj, Sint32 id, SJCK *ck)
{
	if (ck->len <= 0 || ck->data == 0)
		return;
	SJCRS_Lock();
	if (id != 0 && id != 1) {
		ck->len = 0;
		ck->data = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	SJCRS_Unlock();
}

// Address: 0x0013FFE0
// Status: matching
// One unlock after the id chain, and the two clamps written as MIN/MAX style ternaries on the members.
void SJMEM_UngetChunk(SJMEM *sj, Sint32 id, SJCK *ck)
{
	if (ck->len <= 0 || ck->data == 0)
		return;
	SJCRS_Lock();
	if (id == 0) {
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	} else if (id == 1) {
		sj->readpos = (sj->readpos - ck->len <= 0) ? 0 : sj->readpos - ck->len;
		sj->ndata = (sj->size < sj->ndata + ck->len) ? sj->size : sj->ndata + ck->len;
		if (sj->readpos != ck->data - sj->buf && sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	} else {
		ck->len = 0;
		ck->data = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	SJCRS_Unlock();
}

// Address: 0x00140090
// Status: matching
Sint32 SJMEM_IsGetChunk(SJMEM *sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
	Sint32 n;
	SJCRS_Lock();
	if (id == 0) {
		n = 0;
	} else if (id == 1) {
		n = sj->ndata;
		if (n >= nbyte)
			n = nbyte;
	} else {
		n = 0;
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
	}
	*rbyte = n;
	SJCRS_Unlock();
	return n == nbyte;
}


// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_mem.obj).
Sint8 *SJMEM_GetBufPtr(SJMEM *sj)
{
	return sj->buf;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_mem.obj).
Sint32 SJMEM_GetBufSize(SJMEM *sj)
{
	return sj->size;
}

extern void *sjmem_vtbl[12];
extern const Uint32 sjmem_uuid[4];

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_mem.obj).
SJMEM *SJMEM_Create(Sint8 *buf, Sint32 size)
{
	SJMEM *sj;
	Sint32 i;
	for (i = 0; i < 32; i++) {
		if (sjmem_obj[i].used == 0)
			break;
	}
	if (i == 32)
		return 0;
	sj = &sjmem_obj[i];
	sj->used = 1;
	sj->vtbl = sjmem_vtbl;
	sj->buf = buf;
	sj->size = size;
	sj->uuid = (void *)sjmem_uuid;
	sj->errfn = (void (*)(void *, Sint32))SJMEM_Error;
	sj->errobj = sj;
	SJMEM_Reset(sj);
	return sj;
}


// Address: 0x0022DB68
// Layout: stand-in (a table of void pointers cast from functions where SJ_IF belongs)
void *sjmem_vtbl[12] = {
	0, 0, 0, (void *)SJMEM_Destroy,
	(void *)SJMEM_GetUuid, (void *)SJMEM_Reset, (void *)SJMEM_GetChunk, (void *)SJMEM_UngetChunk,
	(void *)SJMEM_PutChunk, (void *)SJMEM_GetNumData, (void *)SJMEM_IsGetChunk, (void *)SJMEM_EntryErrFunc
};

extern const Uint32 sjmem_uuid[4];
// Address: 0x001DF784
const Uint32 sjmem_uuid[4] = { 0xdd9eee41, 0x11d21679, 0x60006c93, 0xbc489408 };

// Address: 0x002615BC
Sint32 sjmem_init_cnt = {0};
