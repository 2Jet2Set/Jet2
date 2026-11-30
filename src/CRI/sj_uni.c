// CompileFlags: /O2 /Ob0 /Gy
/* CRI stream joint over a list of chunks (SJUNI): sj_uni.obj of the CRI SJ
   library. Four lists (ids 0..3) of memory chunks are drawn from a node pool
   (one array of nodes per object); in mode 1 adjacent chunks are merged.
   Written from the disassembly; the pool bookkeeping is used by the unmerged
   chunk objects only (SJUNI_Create is dropped from the image). */
#include "cri_ext.h"

typedef struct _sjuni_ck {
	struct _sjuni_ck *next;
	Sint32 unused_0x04;
	SJCK ck;
} SJUNI_CK;

typedef struct {
	void *vtbl;
	Sint8 used;
	Sint8 mode;
	void *uuid;
	SJUNI_CK *pool;
	Sint32 npool;
	SJUNI_CK *freelist;
	SJUNI_CK *list[4];
	void (*errfn)(void *obj, Sint32 ecode);
	void *errobj;
} SJUNI;

extern Sint32 sjuni_init_cnt;
extern SJUNI sjuni_obj[64];
extern void SJCRS_Lock(void);
extern void SJCRS_Unlock(void);
extern void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_uni.obj).
void SJUNI_Error(void *obj, Sint32 ecode)
{
	while (1)
		;
}

// Address: 0x001420D0
// Status: matching
void SJUNI_Init(void)
{
	if (sjuni_init_cnt == 0)
		memset(sjuni_obj, 0, sizeof(sjuni_obj));
	sjuni_init_cnt++;
}

// Address: 0x001420F0
// Status: matching
void SJUNI_Finish(void)
{
	sjuni_init_cnt--;
	if (sjuni_init_cnt == 0)
		memset(sjuni_obj, 0, sizeof(sjuni_obj));
}

// Address: 0x00142110
// Status: matching
void SJUNI_Destroy(SJUNI *sj)
{
	if (sj != 0) {
		memset(sj, 0, sizeof(SJUNI));
		sj->used = 0;
	}
}

// Address: 0x00142130
// Status: matching
void *SJUNI_GetUuid(SJUNI *sj)
{
	return sj->uuid;
}

// Address: 0x00142140
// Status: matching
void SJUNI_EntryErrFunc(SJUNI *sj, void (*func)(void *obj, Sint32 ecode), void *obj)
{
	sj->errfn = func;
	sj->errobj = obj;
}

// Address: 0x00142160
// Status: matching
void SJUNI_Reset(SJUNI *sj)
{
	SJUNI_CK *ck = sj->pool;
	Sint32 i;
	sj->freelist = ck;
	for (i = 0; i < sj->npool - 1; i++) {
		ck[i].next = &ck[i + 1];
		ck[i].ck.data = 0;
		ck[i].ck.len = 0;
	}
	ck[i].next = 0;
	ck[i].ck.data = 0;
	ck[i].ck.len = 0;
	for (i = 0; i < 4; i++)
		sj->list[i] = 0;
}

// Address: 0x001421C0
// Status: matching
Sint32 SJUNI_GetNumData(SJUNI *sj, Sint32 id)
{
	if (id >= 0 && id < 4) {
		Sint32 n = 0;
		SJUNI_CK *ck = sj->list[id];
		while (ck != 0) {
			n += ck->ck.len;
			ck = ck->next;
		}
		return n;
	}
	if (sj->errfn != 0)
		sj->errfn(sj->errobj, -3);
	return 0;
}

// Address: 0x00142210
// Status: matching
// One unlock at the end of the locked region: early returns inside it move the pushes to entry.
void SJUNI_GetChunk(SJUNI *sj, Sint32 id, Sint32 nbyte, SJCK *ck)
{
	SJCK src;
	SJCK rest;
	SJUNI_CK *node;
	if (id < 0 || id >= 4) {
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
		ck->data = 0;
		ck->len = 0;
		return;
	}
	SJCRS_Lock();
	node = sj->list[id];
	if (node == 0) {
		ck->data = 0;
		ck->len = 0;
	} else {
		src.data = node->ck.data;
		src.len = node->ck.len;
		if (src.len <= nbyte) {
			ck->data = src.data;
			ck->len = src.len;
			sj->list[id] = node->next;
			node->next = sj->freelist;
			sj->freelist = node;
		} else if (sj->mode == 1) {
			SJ_SplitChunk(&src, nbyte, &src, &rest);
			ck->data = src.data;
			ck->len = src.len;
			node->ck.data = rest.data;
			node->ck.len = rest.len;
		} else {
			ck->data = 0;
			ck->len = 0;
		}
	}
	SJCRS_Unlock();
}

// Address: 0x00142320
// Status: matching
void SJUNI_PutChunk(SJUNI *sj, Sint32 id, SJCK *ck)
{
	SJUNI_CK **link;
	SJUNI_CK *last;
	SJUNI_CK *node;
	if (id < 0 || id >= 4) {
		if (sj->errfn != 0)
			sj->errfn(sj->errobj, -3);
		return;
	}
	if (ck->len <= 0 || ck->data == 0)
		return;
	SJCRS_Lock();
	last = 0;
	for (link = &sj->list[id]; *link != 0; link = &(*link)->next)
		last = *link;
	if (sj->mode == 1 && last != 0 && last->ck.data + last->ck.len == ck->data) {
		last->ck.len += ck->len;
	} else {
		node = sj->freelist;
		if (node == 0) {
			if (sj->errfn != 0)
				sj->errfn(sj->errobj, -3);
		} else {
			sj->freelist = node->next;
			node->next = 0;
			node->ck.data = ck->data;
			node->ck.len = ck->len;
			*link = node;
		}
	}
	SJCRS_Unlock();
}

// Address: 0x00142400
// Status: matching
// The free-list branch and the insert path share one unlock and return.
void SJUNI_UngetChunk(SJUNI *sj, Sint32 id, SJCK *ck)
{
	if (id >= 0 && id < 4) {
		SJUNI_CK *node;
		if (ck->len <= 0 || ck->data == 0)
			return;
		SJCRS_Lock();
		node = sj->list[id];
		if (sj->mode == 1 && node != 0 && ck->data + ck->len == node->ck.data) {
			node->ck.data = ck->data;
			node->ck.len += ck->len;
			SJCRS_Unlock();
			return;
		}
		node = sj->freelist;
		if (node == 0) {
			if (sj->errfn != 0)
				sj->errfn(sj->errobj, -3);
		} else {
			sj->freelist = node->next;
			node->next = 0;
			node->ck.data = ck->data;
			node->ck.len = ck->len;
			node->next = sj->list[id];
			sj->list[id] = node;
		}
		SJCRS_Unlock();
		return;
	}
	if (sj->errfn != 0)
		sj->errfn(sj->errobj, -3);
}

// Address: 0x001424D0
// Status: matching
Sint32 SJUNI_IsGetChunk(SJUNI *sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
	SJCK ck;
	*rbyte = 0;
	if (id >= 0 && id < 4) {
		SJUNI_CK *node = sj->list[id];
		if (node != 0) {
			ck = node->ck;
			*rbyte = ck.len;
			if (sj->mode == 1)
				return ck.len >= nbyte;
			return ck.len == nbyte;
		}
	} else if (sj->errfn != 0) {
		sj->errfn(sj->errobj, -3);
	}
	return 0;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_uni.obj).
Sint32 SJUNI_GetNumChunk(SJUNI *sj, Sint32 id)
{
	SJUNI_CK *ck = sj->list[id];
	Sint32 n = 0;
	while (ck != 0) {
		ck = ck->next;
		n++;
	}
	return n;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_uni.obj).
Sint32 SJUNI_GetNumChainPool(SJUNI *sj)
{
	SJUNI_CK *ck = sj->freelist;
	Sint32 n = 0;
	while (ck != 0) {
		ck = ck->next;
		n++;
	}
	return n;
}

/* The vtable is the second half of mw_snd.c's sjuni_class_MAYBE. */
extern unsigned long sjuni_class_MAYBE[16];
extern const Uint32 sjuni_uuid[4];

// Not in the image: unused, dropped by /OPT:REF (in CRI's sj_uni.obj).
SJUNI *SJUNI_Create(Sint8 mode, SJUNI_CK *pool, Sint32 size)
{
	SJUNI *sj;
	Sint32 i;
	for (i = 0; i < 64; i++) {
		if (sjuni_obj[i].used == 0)
			break;
	}
	if (i == 64)
		return 0;
	sj = &sjuni_obj[i];
	sj->mode = mode;
	sj->used = 1;
	sj->vtbl = &sjuni_class_MAYBE[4];
	sj->uuid = (void *)sjuni_uuid;
	sj->pool = pool;
	sj->npool = size / 16;
	sj->errfn = (void (*)(void *, Sint32))SJUNI_Error;
	sj->errobj = sj;
	SJUNI_Reset(sj);
	return sj;
}

/* The object's id, which SJUNI_Create stores and SJUNI_GetUuid returns; it is plain constant data and stays. */
extern const Uint32 sjuni_uuid[4];
// Address: 0x001DFFB4
const Uint32 sjuni_uuid[4] = { 0x2e534fa3, 0x11d2af97, 0x600027a5, 0xbc489408 };

// Address: 0x00261748
Sint32 sjuni_init_cnt = {0};
