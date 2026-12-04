// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADX bitstream decoder control (ADXB): the ADXB handle pool and the ADX
   (format 0) decode driver. A handle is a 0xB8 byte slot of a 16 entry pool
   at 0x26A4A0; the handle's fields are named in cri_adxb.h. Written from the
   disassembly. */
#include "fold_adx_bsc.h"
#include "cri_ext.h"
#include "cri_adxb.h"
#include "cri_be.h"

extern ADXB_OBJ adxb_obj[16];
extern void (*ahxdetachfunc_MAYBE)(Sint32 arg);

extern Sint32 ADX_DecodeInfo(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *nch, Sint8 *bsize, Sint32 *sfreq, Sint32 *nsmpl, Sint32 *smplblk);
extern Sint32 ADX_DecodeInfoExADPCM2(Uint8 *buf, Sint32 siz, Sint16 *lpflg);
extern Sint32 ADX_DecodeInfoExLoop_MAYBE(Uint8 *buf, Sint32 siz, void *a, void *b, void *c, void *d, void *e, void *f, void *g);
extern void ADXPD_SetCoef(void *pd, Sint32 sfreq, Sint32 coef);
extern void ADXPD_EntryMono(void *pd, Sint32 a, Sint32 n, Sint16 *buf);
extern void ADXPD_EntrySte(void *pd, Sint32 a, Sint32 n, Sint16 *buf0, Sint16 *buf1);
extern void ADXPD_Start(void *pd);
extern void *ADXPD_Create(void);
extern void ADXPD_Destroy(void *pd);
extern Sint32 ADXPD_GetStat(void *pd);
extern Sint32 ADXPD_GetNumBlk(void *pd);
extern void ADXPD_ExecHndl(void *pd);
extern void ADXPD_Stop(void *pd);
extern void ADXPD_Reset(void *pd);
extern void ADXPD_Init(void);
extern void AdxbExecOneSpsd(ADXB_OBJ *b);
extern void ADXB_ExecOneAiff(ADXB_OBJ *b);
extern void ADXB_ExecOneAu(ADXB_OBJ *b);
extern void ADXB_ExecOneWav(ADXB_OBJ *b);
extern void ADXB_ExecOneAhx(ADXB_OBJ *b);

// Address: 0x00142550
// Status: matching
void ADXB_Init(void)
{
	ADXPD_Init();
	memset(adxb_obj, 0, sizeof(adxb_obj));
}

// Address: 0x00142570
// Status: matching
Sint32 AdxbGetWr(ADXB_OBJ *b, Sint32 *p, Sint32 *n, Sint32 *total)
{
	*p = b->wrofst;
	*n = b->pcmhalf - b->wrofst;
	*total = b->nsmpl - b->wrtotal;
	return b->pcmbuf;
}

// Address: 0x001425B0
// Status: matching
void AdxbAddWr(ADXB_OBJ *b, Sint32 a, Sint32 n)
{
	b->wrofst += n;
	b->wrtotal += n;
}

// Address: 0x001425D0
// Status: matching
void ADXB_Destroy(ADXB_OBJ *b)
{
	if (b != 0) {
		ADXPD_Destroy(b->pd);
		memset(b, 0, sizeof(ADXB_OBJ));
		b->used = 0;
	}
}

// Address: 0x00142600
// Status: matching
Sint32 ADXB_DecodeHeaderAdx(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	Sint16 dataofst;
	b->hdrset_MAYBE = 1;
	if (ADX_DecodeInfo(buf, siz, &dataofst, &b->fmt, &b->bps, &b->bsize, &b->nch, &b->sfreq, &b->nsmpl, &b->smplblk) < 0)
		return 0;
	if (b->fmt > 4) {
		if (b->ahxinsj == 0) {
			ADXERR_CallErrFunc2("E1060101 ADXB_DecodeHeaderAdx: ", "can't play AHX data by this handle");
			return 0;
		}
		b->bps = 8;
		b->bsize = b->nch * 0xc0;
		b->smplblk = 0x60;
		b->format = 10;
	} else {
		if (ADX_DecodeInfoExADPCM2(buf, siz, &b->lpflg) < 0)
			return 0;
		ADXPD_SetCoef(b->pd, b->sfreq, b->lpflg);
		ADX_DecodeInfoExLoop_MAYBE(buf, siz, &b->lpinsnsmpl, &b->numloop, &b->hdr1a_MAYBE, &b->lpstartpos, &b->lpstartofst, &b->lpendpos, &b->lpendofst);
		b->format = 0;
	}
	b->dec.nch = b->nch;
	b->dec.bsize = b->bsize;
	b->dec.smplblk = b->smplblk;
	b->dec.buf = (Sint16 *)b->pcmbuf;
	b->dec.end = b->pcmhalf;
	b->dec.stride = b->pcmstride;
	b->cntPtr_MAYBE = &b->cnt_MAYBE;
	b->dly0_MAYBE = b->idly0_MAYBE;
	b->dly1_MAYBE = b->idly1_MAYBE;
	b->wrofst = 0;
	*b->cntPtr_MAYBE = 0;
	return dataofst;
}

extern Sint32 ADXB_CheckSpsd(Uint8 *buf);
extern Sint32 ADXB_DecodeHeaderSpsd(ADXB_OBJ *b, Uint8 *buf, Sint32 siz);
extern Sint32 ADXB_CheckWav(Uint8 *buf);
extern Sint32 ADXB_DecodeHeaderWav(ADXB_OBJ *b, Uint8 *buf, Sint32 siz);
extern Sint32 ADXB_CheckAiff(Uint8 *buf);
extern Sint32 ADXB_DecodeHeaderAiff(ADXB_OBJ *b, Uint8 *buf, Sint32 siz);
extern Sint32 ADXB_CheckAu(Uint8 *buf);
extern Sint32 ADXB_DecodeHeaderAu(ADXB_OBJ *b, Uint8 *buf, Sint32 siz);

// Address: 0x00142750
// Status: matching
// Symbol: _ADXB_DecodeHeader
// Header format dispatcher: the ADX 0x8000 magic (read with CRI_BE16S), then
// the other formats' probes in turn; returns the decoder's data offset, or 0
// when no format recognises the header.
Sint32 ADXB_DecodeHeader(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	if (CRI_BE16S(buf) == 0x8000)
		return ADXB_DecodeHeaderAdx(b, buf, siz);
	if (ADXB_CheckSpsd(buf))
		return ADXB_DecodeHeaderSpsd(b, buf, siz);
	if (ADXB_CheckWav(buf))
		return ADXB_DecodeHeaderWav(b, buf, siz);
	if (ADXB_CheckAiff(buf))
		return ADXB_DecodeHeaderAiff(b, buf, siz);
	if (ADXB_CheckAu(buf))
		return ADXB_DecodeHeaderAu(b, buf, siz);
	return 0;
}

// Address: 0x00142810
// Status: matching
void ADXB_EntryGetWrFunc_MAYBE(ADXB_OBJ *b, Sint32 (*func)(ADXB_OBJ *, Sint32 *, Sint32 *, Sint32 *), ADXB_OBJ *obj)
{
	b->getwr = func;
	b->getwr_obj = obj;
}

// Address: 0x00142830
// Status: matching
Sint32 ADXB_GetPcmBuf(ADXB_OBJ *b)
{
	return b->pcmbuf;
}

// Address: 0x00142840
// Status: matching
Sint32 ADXB_GetFormat(ADXB_OBJ *b)
{
	return b->format;
}

// Address: 0x00142850
// Status: matching
Sint32 ADXB_GetSfreq(ADXB_OBJ *b)
{
	return b->sfreq;
}

// Address: 0x00142860
// Status: matching
Sint32 ADXB_GetNumChan(ADXB_OBJ *b)
{
	return b->nch;
}

// Address: 0x00142870
// Status: matching
Sint32 ADXB_GetOutBps(ADXB_OBJ *b)
{
	Sint32 r;
	if (b->format == 0)
		return 16;
	if (b->format == 2) {
		if (b->enc == 2)
			return 4;
		r = (b->enc == 1) ? 8 : 16;
		return r;
	}
	if (b->format == 1)
		return (b->enc == 2) ? 4 : 16;
	return 16;
}

// Address: 0x001428D0
// Status: matching
Sint32 ADXB_GetTotalNumSmpl(ADXB_OBJ *b)
{
	return b->nsmpl;
}

// Address: 0x001428E0
// Status: matching
Sint32 ADXB_GetNumLoop(ADXB_OBJ *b)
{
	return b->numloop;
}

// Address: 0x001428F0
// Status: matching
Sint32 ADXB_GetLpStartPos(ADXB_OBJ *b)
{
	return b->lpstartpos;
}

// Address: 0x00142900
// Status: matching
Sint32 ADXB_GetLpStartOfst(ADXB_OBJ *b)
{
	return b->lpstartofst;
}

// Address: 0x00142910
// Status: matching
Sint32 ADXB_GetLpEndPos(ADXB_OBJ *b)
{
	return b->lpendpos;
}

// Address: 0x00142920
// Status: matching
Sint32 ADXB_GetLpEndOfst(ADXB_OBJ *b)
{
	return b->lpendofst;
}

// Address: 0x00142930
// Status: matching
Sint32 ADXB_GetStat(ADXB_OBJ *b)
{
	return b->stat;
}

// Address: 0x00142940
// Status: matching
// The last clear comes after the if, and VC7 copies it into both arms: the zero then has enough uses for a register.
void ADXB_EntryData(ADXB_OBJ *b, Sint32 a, Sint32 n)
{
	b->decdtlen = 0;
	b->decnsmpl = 0;
	if (b->format == 0) {
		b->dec.src = a;
		b->dec.srcblk = n / b->bsize;
	} else {
		b->dec.src = a;
		b->dec.srcblk = n / (b->bps / 8 * b->nch);
	}
	b->entrysmpl_MAYBE = 0;
}

// Address: 0x001429B0
// Status: matching
void ADXB_Start(ADXB_OBJ *b)
{
	if (b->stat == 0)
		b->stat = 1;
}

// Address: 0x001429D0
// Status: matching
void ADXB_Stop(ADXB_OBJ *b)
{
	ADXPD_Stop(b->pd);
	b->stat = 0;
}

// Address: 0x001429F0
// Status: matching
void ADXB_Reset(ADXB_OBJ *b)
{
	if (b->stat == 3) {
		ADXPD_Reset(b->pd);
		b->wrofst = 0;
		b->stat = 0;
	}
}

// Address: 0x00142A20
// Status: matching
Sint32 ADXB_GetDecDtLen(ADXB_OBJ *b)
{
	return b->decdtlen;
}

// Address: 0x00142A30
// Status: matching
Sint32 ADXB_GetDecNumSmpl(ADXB_OBJ *b)
{
	return b->decnsmpl;
}

// Address: 0x00142A40
// Status: matching
// Quality: stand-in (the decode is read both through a pointer local and through the handle, buf is worked out in each arm and skip is stepped apart from its definition, only for the registers)
// The counts are worked out through the decode's own pointer and the request in each arm through the handle: the
// position read again there keeps w0 in a register to the end of the counts. buf is worked out in each arm, and the
// moved load is what puts dec.nch in eax ahead of the compare. skip-- sits right after its definition, otherwise the
// subtraction moves past the second divide and the remainder is spilled.
void ADXB_EvokeDecode_MAYBE(ADXB_OBJ *b)
{
	ADXB_DEC *dec = &b->dec;
	Sint32 n;
	Sint32 blk;
	Sint32 w0;
	Sint32 end;
	Sint32 w1;
	Sint32 q1;
	Sint32 skip;
	Sint32 q2;
	Sint16 *buf;
	void *pd;
	n = dec->srcblk / dec->nch;
	blk = dec->smplblk;
	w0 = dec->pos;
	end = dec->end;
	w1 = dec->room;
	q1 = (dec->total + blk - 1) / blk;
	skip = blk - (dec->total + blk - 1) % blk;
	skip--;
	q2 = (end - w0 + blk - 1) / blk;
	if (q1 < q2) {
		if (q2 * blk - skip + w0 < end)
			q2++;
	}
	if (dec->total < w1)
		w1 += skip;
	w1 /= blk;
	if (n > w1)
		n = w1;
	if (n > q1)
		n = q1;
	if (n > q2)
		n = q2;
	pd = b->pd;
	if (dec->nch == 2) {
		buf = b->dec.buf + b->dec.pos;
		ADXPD_EntrySte(pd, b->dec.src, n * 2, buf, buf + b->dec.stride);
		ADXPD_Start(pd);
	} else {
		buf = b->dec.buf + b->dec.pos;
		ADXPD_EntryMono(pd, b->dec.src, n, buf);
		ADXPD_Start(pd);
	}
}

// Address: 0x00142B40
// Status: matching
void ADXB_CopyExtraBufMono_MAYBE(Sint16 *base, Sint32 off1, Sint32 off2, Sint32 n)
{
	Sint16 *src = base + off1;
	Sint16 *dst = base;
	Sint32 i;
	for (i = n; i > 0; i--)
		*dst++ = *src++;
	src = base + off1 + off2;
	dst = base + off2;
	for (i = n; i > 0; i--)
		*dst++ = *src++;
}

// Address: 0x00142BA0
// Status: matching
// The stores of the counts go through the handle and the channel count is read through the decode's own pointer, so
// the test reads it again after the divide.
void ADXB_EndDecode(ADXB_OBJ *b)
{
	ADXB_DEC *dec = &b->dec;
	Sint32 ch = dec->bsize;
	Sint32 blk = dec->smplblk;
	Sint32 w2 = dec->total;
	Sint16 *buf = dec->buf;
	Sint32 w0 = dec->pos;
	Sint32 end = b->pcmhalf;
	Sint32 stride = b->pcmstride;
	Sint32 r = ADXPD_GetNumBlk(b->pd);
	Sint32 n = r * blk / dec->nch;
	if ((w2 + blk - 1) / blk <= r)
		n = (w2 + blk - 1) % blk - blk + n + 1;
	b->decnsmpl = n;
	b->decdtlen = r * ch;
	w0 += n;
	if (w0 >= end) {
		w0 -= end;
		if (dec->nch == 2) {
			ADXB_CopyExtraBufMono_MAYBE(buf, end, stride, w0);
		} else {
			Sint16 *src = buf + end;
			Sint16 *dst = buf;
			Sint32 i;
			for (i = w0; i > 0; i--)
				*dst++ = *src++;
		}
	}
}

// Address: 0x00142C70
// Status: matching
void ADXB_ExecOneAdx(ADXB_OBJ *b)
{
	if (b->stat == 1) {
		if (ADXPD_GetStat(b->pd) == 0) {
			b->getwr(b->getwr_obj, &b->dec.pos, &b->dec.room, &b->dec.total);
			ADXB_EvokeDecode_MAYBE(b);
			b->stat = 2;
		}
	}
	if (b->stat == 2) {
		ADXPD_ExecHndl(b->pd);
		if (ADXPD_GetStat(b->pd) == 3) {
			ADXB_EndDecode(b);
			ADXPD_Reset(b->pd);
			b->addwr(b->addwr_obj, b->decdtlen, b->decnsmpl);
			b->stat = 3;
		}
	}
}

// Address: 0x00142D10
// Status: matching
void ADXB_ExecHndl(ADXB_OBJ *b)
{
	Sint16 f = b->format;
	if (f == 0)
		ADXB_ExecOneAdx(b);
	else if (f == 10)
		ADXB_ExecOneAhx(b);
	else if (f == 2)
		AdxbExecOneSpsd(b);
	else if (f == 3)
		ADXB_ExecOneAiff(b);
	else if (f == 4)
		ADXB_ExecOneAu(b);
	else if (f == 1)
		ADXB_ExecOneWav(b);
}

// Address: 0x00142D80
// Status: matching
ADXB_OBJ *ADXB_Create(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
{
	Sint32 i;
	ADXB_OBJ *p;
	for (i = 0; i < 16; i++) {
		if (adxb_obj[i].used == 0)
			break;
	}
	if (i == 16)
		return 0;
	p = &adxb_obj[i];
	memset(p, 0, sizeof(ADXB_OBJ));
	p->used = 1;
	p->pd = ADXPD_Create();
	if (p->pd == 0) {
		ADXPD_Destroy(0);
		memset(p, 0, sizeof(ADXB_OBJ));
		p->used = 0;
		return 0;
	}
	p->maxnch = a;
	p->pcmbuf = b;
	p->pcmhalf = c;
	p->pcmstride = d;
	p->getwr = (Sint32 (*)(ADXB_OBJ *, Sint32 *, Sint32 *, Sint32 *))AdxbGetWr;
	p->getwr_obj = p;
	p->addwr = (void (*)(ADXB_OBJ *, Sint32, Sint32))AdxbAddWr;
	p->addwr_obj = p;
	return p;
}

// Address: 0x00142EA0
// Status: matching
void AdxbSetInSj_MAYBE(ADXB_OBJ *b)
{
	if (b->ahxinsj != 0)
		ahxdetachfunc_MAYBE(b->ahxinsj);
}

// Address: 0x00142EC0
// Status: matching
void AdxbSetMaxDecSmpl(ADXB_OBJ *b, Sint32 n)
{
	b->maxdecsmpl = n;
	b->maxdecblk = n / 0x60;
}
