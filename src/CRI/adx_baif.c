// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADXB AIFF support of the CRI ADX library (adx_baif.obj of the SDK): the chunk walker, the magic
   check, the header parser and setup and the converter. AIFF_GetInfo takes the buffer in eax: a static
   function of this unit, so the compiler picks a register convention for it. An AIFF word is read as a
   little-endian value assembled from bytes into its destination and swapped there, like the AU header
   (adx_bau.c has what the swap compiles to). The magic words are read from the literal pool through a
   register, like ADXB_CheckAu. Written from the disassembly. */
#include "cri_ext.h"
#include "cri_adxb.h"

#define LE16(p) ((p)[0] | ((p)[1] << 8))
#define LE32(p) ((Uint32)((p)[0] | ((p)[1] << 8) | ((p)[2] << 16) | ((p)[3] << 24)))
#define SWAP16(x) ((((x) << 8) & 0xff00) | (((x) >> 8) & 0xff))
#define SWAP32(x) ((((x) << 24) & 0xff000000) | (((x) << 8) & 0xff0000) | (((x) >> 8) & 0xff00) | (((x) >> 24) & 0xff))

extern void ADXB_ExecOneAu16(ADXB_OBJ *b);
extern void ADXB_ExecOneAu8(ADXB_OBJ *b);
extern int memcmp(const void *, const void *, unsigned int);

// Walks the chunks of an AIFF file: the COMM chunk gives the channel count, the sample
// count, the bits per sample and the sample rate (80 bit extended float, converted by a
// shift); the SSND chunk gives the sample data. Returns the address of the sample data or 0.
// A COMM chunk longer than 0x12 bytes is not skipped (original defect).
// Address: 0x00144210
// Status: matching
// The chunk dispatch is a switch (the original tests SSND, then COMM, default inline).
static Uint8 *AIFF_GetInfo(Uint8 *buf, Sint32 *sfreq, Sint32 *nch, Sint32 *bps, Sint32 *nsmpl)
{
	Uint8 *p = buf;
	Sint32 comm = 0;
	Sint32 ssnd = 0;
	Uint8 *data = 0;
	Uint8 *end;
	Uint32 form = LE32(p);
	Sint32 len;
	Uint32 type;
	Uint32 ofst;
	p += 4;
	len = LE32(p);
	p += 4;
	type = LE32(p);
	p += 4;
	if (form != 0x4d524f46)
		return 0;
	if (type != 0x46464941)
		return 0;
	end = p + SWAP32(len) - 4;
	while (p < end) {
		Uint32 tag = LE32(p);
		p += 4;
		len = LE32(p);
		len = SWAP32(len);
		p += 4;
		switch (tag) {
		case 0x444e5353:
			if (!ssnd) {
				ofst = LE32(p);
				ofst = SWAP32(ofst);
				p += 4;
				ssnd = 1;
				data = (Uint8 *)ofst + (Uint32)p;
				if (comm)
					goto done;
			}
			break;
		case 0x4d4d4f43:
			if (!comm) {
				Uint16 e;
				Uint16 m;
				if (len < 0x12)
					return 0;
				*nch = LE16(p);
				*nch = SWAP16(*nch);
				p += 2;
				*nsmpl = LE32(p);
				*nsmpl = SWAP32(*nsmpl);
				p += 4;
				*bps = LE16(p);
				*bps = SWAP16(*bps);
				p += 2;
				e = LE16(p);
				e = SWAP16(e);
				p += 2;
				m = LE16(p);
				m = SWAP16(m);
				p += 8;
				*sfreq = m >> (0x400e - e);
				comm = 1;
				if (ssnd)
					goto done;
			}
			break;
		default:
			p += (len + 1) & ~1;
			break;
		}
	}
done:
	return data;
}
// Address: 0x00144480
// Status: matching
// Checks for "FORM" and "AIFF". The four byte memcmp is expanded inline as a dword
// compare through the literal's address, as in ADXB_CheckAu.
Sint32 ADXB_CheckAiff(Sint32 *buf)
{
	if (memcmp(buf, "FORM", 4) == 0) {
		buf += 2;
		if (memcmp(buf, "AIFF", 4) == 0)
			return 1;
	}
	return 0;
}

// Parses the header of an AIFF file; the same output contract as ADX_DecodeInfoAu.
// Address: 0x001444B0
// Status: matching
Sint32 ADX_DecodeInfoAiff(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *bsize, Sint8 *nch, Sint32 *sfreq, Sint32 *nsmpl, Sint32 *smplblk)
{
	Sint32 chans;
	Sint32 bits;
	Sint32 nsm;
	Uint8 *end;
	if (siz < 0x1000) {
		*dataofst = 0;
		return -1;
	}
	end = AIFF_GetInfo(buf, &siz, &chans, &bits, &nsm);
	if (end == 0)
		return -1;
	*dataofst = (Sint16)(end - buf);
	if (*dataofst <= 0)
		return -1;
	*sfreq = siz;
	*nch = (Sint8)chans;
	*bps = (Sint8)bits;
	*nsmpl = nsm;
	*fmt = -1;
	*bsize = *bps * *nch / 8;
	*smplblk = 1;
	return 0;
}

// Fills the ADXB handle from an AIFF header; returns the data offset or 0.
// Address: 0x00144570
// Status: matching
// The copies follow the order of ADXB_DecodeHeaderAu (adx_bau.c): dec.nch, lpflg, dec.bsize ... dec.stride.
Sint32 ADXB_DecodeHeaderAiff(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	Sint16 dataofst;
	b->hdrset_MAYBE = 1;
	if (ADX_DecodeInfoAiff(buf, siz, &dataofst, &b->fmt, &b->bps, &b->bsize, &b->nch, &b->sfreq, &b->nsmpl, &b->smplblk) < 0)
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
	b->format = 3;
	b->enc = (b->bps == 8);
	*b->cntPtr_MAYBE = 0;
	return dataofst;
}

// Selects the sample converter of an AIFF stream (8 bit or 16 bit big-endian).
// Address: 0x00144650
// Status: matching
void ADXB_ExecOneAiff(ADXB_OBJ *b)
{
	if (b->enc == 1)
		ADXB_ExecOneAu8(b);
	else
		ADXB_ExecOneAu16(b);
}
