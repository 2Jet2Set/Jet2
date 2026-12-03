// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADXB RIFF WAVE support of the CRI ADX library (adx_bwav.obj of the SDK): the header parser, whose
   statics hold the chunk names (their strings open the object's read-only data, "data" first, as in the
   image), the setup, the converters, the magic check and the decode dispatch. Written from the
   disassembly. */
#include "fold_adx_bwav.h"
#include "cri_ext.h"
#include "cri_adxb.h"


extern void AdxbExecOneSpsd(ADXB_OBJ *b);
extern Sint32 ADXPD_GetStat(void *pd);
extern int memcmp(const void *, const void *, unsigned int);

// Parses a RIFF WAVE file: the "fmt " chunk (format tag at most 1) and the "data" chunk are
// searched byte by byte on a 4 byte boundary. enc: 0 16 bit, 1 8 bit, 2 4 bit ADPCM.
// Address: 0x00144670
// Status: matching
// The tag compares are four byte memcmp calls (expanded inline); the second search reuses i,
// which is why f stays a pointer of its own.
Sint32 ADX_DecodeInfoWav(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *bsize, Sint8 *nch, Sint32 *sfreq, Sint32 *nsmpl, Sint32 *smplblk, Sint16 *enc)
{
	// Address: 0x0022DF98
	// Symbol: ?riffFmtTag@?1??ADX_DecodeInfoWav@@9@9
	static char *riffFmtTag = "fmt ";
	// Address: 0x0022DF9C
	// Symbol: ?riffDataTag@?1??ADX_DecodeInfoWav@@9@9
	static char *riffDataTag = "data";
	Uint8 *f;
	Sint32 dsize;
	Sint32 i;
	for (i = 0; i < siz; i++) {
		if (memcmp(buf + i, riffFmtTag, 4) == 0)
			break;
	}
	if (i == siz)
		return -1;
	if (i % 4 != 0)
		return -1;
	f = buf + i + 8;
	if (*(Sint16 *)f > 1)
		return -1;
	for (i = 0; i < siz; i++) {
		if (memcmp(buf + i, riffDataTag, 4) == 0)
			break;
	}
	if (i == siz)
		return -1;
	dsize = *(Sint32 *)(buf + i + 4);
	*dataofst = (Sint16)(i + 8);
	*fmt = -1;
	*sfreq = *(Sint32 *)(f + 4);
	*nch = f[2];
	*bps = f[0xe];
	*bsize = f[0xc];
	*nsmpl = dsize / *bsize;
	*smplblk = 1;
	if (*bps == 16) {
		*enc = 0;
	} else if (*bps == 8) {
		*enc = 1;
	} else if (*bps == 4) {
		*bsize = *nch << 1;
		*smplblk = 4;
		*nsmpl = ((Uint32)dsize >> 1) / (Uint32)*nch;
		*bps = 16;
		*enc = 2;
	}
	if (*bps == 0)
		return -1;
	if (*bsize == 0)
		return -1;
	if (*nch <= 0 || *nch > 2)
		return -1;
	return (*sfreq != 0) - 1;
}

// Fills the ADXB handle from a WAVE header; returns the data offset or 0.
// Address: 0x001447C0
// Status: matching
// The copies are in the order of ADXB_DecodeHeaderAiff.
Sint32 ADXB_DecodeHeaderWav(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	Sint16 dataofst;
	b->hdrset_MAYBE = 1;
	if (ADX_DecodeInfoWav(buf, siz, &dataofst, &b->fmt, &b->bps, &b->bsize, &b->nch, &b->sfreq, &b->nsmpl, &b->smplblk, &b->enc) < 0)
		return 0;
	b->dec.nch = b->nch;
	b->lpflg = 0;
	b->dec.bsize = b->bsize;
	b->dec.smplblk = b->smplblk;
	b->dec.buf = (Sint16 *)b->pcmbuf;
	b->dec.end = b->pcmhalf;
	b->dec.stride = b->pcmstride;
	b->idly1_MAYBE = 0;
	b->idly0_MAYBE = 0;
	b->hdr1a_MAYBE = 0;
	b->numloop = 0;
	b->lpendofst = 0;
	b->lpendpos = 0;
	b->lpstartofst = 0;
	b->lpstartpos = 0;
	b->lpinsnsmpl = 0;
	b->dly0_MAYBE = 0;
	b->dly1_MAYBE = 0;
	b->wrofst = 0;
	b->wrtotal = 0;
	b->cntPtr_MAYBE = &b->cnt_MAYBE;
	b->format = 1;
	*b->cntPtr_MAYBE = 0;
	return dataofst;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_bwav.obj). The live copy of its body is
// ADXB_ExecOneSpsd's (AdxbExecOneSpsd), which the linker folded it into.
void ADXB_ExecOneWav16(ADXB_OBJ *b)
{
	Sint16 *src = (Sint16 *)b->dec.src;
	if (b->stat == 1) {
		if (ADXPD_GetStat(b->pd) == 0) {
			Sint32 n;
			Sint32 i;
			Sint16 *dst;
			b->getwr(b->getwr_obj, &b->dec.pos, &b->dec.room, &b->dec.total);
			n = b->dec.end - b->dec.pos;
			if (n > b->dec.room)
				n = b->dec.room;
			if (n > b->dec.srcblk)
				n = b->dec.srcblk;
			dst = b->dec.buf + b->dec.pos;
			if (b->nch == 2) {
				Sint16 *dst2 = b->dec.buf + b->dec.stride + b->dec.pos;
				for (i = 0; i < n; i++) {
					dst[i] = src[i * 2];
					dst2[i] = src[i * 2 + 1];
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = src[i];
			}
			b->decnsmpl = n;
			b->decdtlen = b->nch * n * 2;
			b->stat = 2;
		}
	}
	if (b->stat == 2) {
		b->addwr(b->addwr_obj, b->decdtlen, b->decnsmpl);
		b->stat = 3;
	}
}

// Converts a block of 8 bit unsigned WAVE samples to 16 bit. The samples are written as unsigned
// words, as ADXB_ExecOneAu16 writes its own: the bias is then taken off the byte with a subtraction.
// Address: 0x00144890
// Status: matching
void ADXB_ExecOneWav8(ADXB_OBJ *b)
{
	Uint8 *src = (Uint8 *)b->dec.src;
	if (b->stat == 1) {
		if (ADXPD_GetStat(b->pd) == 0) {
			Sint32 n;
			Sint32 i;
			Uint16 *dst;
			b->getwr(b->getwr_obj, &b->dec.pos, &b->dec.room, &b->dec.total);
			n = b->dec.end - b->dec.pos;
			if (n > b->dec.room)
				n = b->dec.room;
			if (n > b->dec.srcblk)
				n = b->dec.srcblk;
			dst = (Uint16 *)b->dec.buf + b->dec.pos;
			if (b->nch == 2) {
				Uint16 *dst2 = (Uint16 *)b->dec.buf + b->dec.stride + b->dec.pos;
				for (i = 0; i < n; i++) {
					dst[i] = (Uint16)((src[i * 2] - 0x80) << 8);
					dst2[i] = (Uint16)((src[i * 2 + 1] - 0x80) << 8);
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = (Uint16)((src[i] - 0x80) << 8);
			}
			b->decnsmpl = n;
			b->decdtlen = b->nch * n;
			b->stat = 2;
		}
	}
	if (b->stat == 2) {
		b->addwr(b->addwr_obj, b->decdtlen, b->decnsmpl);
		b->stat = 3;
	}
}

// Converts a block of 16 bit little-endian WAVE samples (assembled from bytes).
// Address: 0x001449A0
// Status: matching
void ADXB_ExecOneWav4(ADXB_OBJ *b)
{
	Uint8 *src = (Uint8 *)b->dec.src;
	if (b->stat == 1) {
		if (ADXPD_GetStat(b->pd) == 0) {
			Sint32 n;
			Sint32 i;
			Sint16 *dst;
			b->getwr(b->getwr_obj, &b->dec.pos, &b->dec.room, &b->dec.total);
			n = b->dec.end - b->dec.pos;
			if (n > b->dec.room)
				n = b->dec.room;
			if (n > b->dec.srcblk)
				n = b->dec.srcblk;
			dst = b->dec.buf + b->dec.pos;
			if (b->nch == 2) {
				Sint16 *dst2 = b->dec.buf + b->dec.stride + b->dec.pos;
				for (i = 0; i < n; i++) {
					dst[i] = (Sint16)(src[i * 4] | (src[i * 4 + 2] << 8));
					dst2[i] = (Sint16)(src[i * 4 + 1] | (src[i * 4 + 3] << 8));
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = (Sint16)(src[i * 2] | (src[i * 2 + 1] << 8));
			}
			b->decnsmpl = n;
			b->decdtlen = b->nch * n * 2;
			b->stat = 2;
		}
	}
	if (b->stat == 2) {
		b->addwr(b->addwr_obj, b->decdtlen, b->decnsmpl);
		b->stat = 3;
	}
}

// Address: 0x00144AB0
// Status: matching
// Checks for "RIFF" and "WAVE"; written as ADXB_CheckAiff.
Sint32 ADXB_CheckWav(Sint32 *buf)
{
	if (memcmp(buf, "RIFF", 4) == 0) {
		buf += 2;
		if (memcmp(buf, "WAVE", 4) == 0)
			return 1;
	}
	return 0;
}

// Selects the decode function of the stream by its encoding (0 ... 2).
// Address: 0x00144AE0
// Status: matching
// Symbol: _ADXB_ExecOneWav
void ADXB_ExecOneWav(ADXB_OBJ *b)
{
	if (b->enc == 2)
		ADXB_ExecOneWav4(b);
	else if (b->enc == 1)
		ADXB_ExecOneWav8(b);
	else if (b->enc == 0)
		AdxbExecOneSpsd(b);
}
