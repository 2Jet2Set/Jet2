// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADXB SPSD support of the CRI ADX library (adx_bsps.obj of the SDK): the header parser and setup.
   Written from the disassembly. */
#include "cri_ext.h"
#include "cri_adxb.h"

// Parses an SPSD header (fields at fixed offsets). The switch only sets *enc usefully: the
// stores after it overwrite the case values (original behaviour).
// Address: 0x00144B20
// Status: matching
Sint32 ADX_DecodeInfoSpsd(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *bsize, Sint8 *nch, Sint32 *sfreq, Sint32 *nsmpl, Sint32 *smplblk, Sint16 *enc)
{
	*dataofst = (Sint16)(buf[7] << 4);
	*nch = (buf[9] & 3) + 1;
	*sfreq = *(Uint16 *)(buf + 0x2a);
	switch (buf[8]) {
	case 0:
		*bps = 16;
		*bsize = *nch << 1;
		*smplblk = 1;
		*nsmpl = *(Sint32 *)(buf + 0xc) / 2;
		*enc = 0;
		break;
	case 1:
		*bps = 8;
		*bsize = *nch;
		*smplblk = 1;
		*nsmpl = *(Sint32 *)(buf + 0xc);
		*enc = 1;
		break;
	case 2:
	case 3:
		*bps = 4;
		*bsize = *nch;
		*smplblk = 2;
		*nsmpl = *(Sint32 *)(buf + 0xc) * 2;
		*enc = 2;
		break;
	}
	*bsize = 2;
	*smplblk = 1;
	*nsmpl = *(Sint32 *)(buf + 0xc) / 2;
	*bps = 16;
	*fmt = -1;
	return 0;
}

// Fills the ADXB handle from an SPSD header; returns the data offset or 0.
// Address: 0x00144C10
// Status: matching
// The copies are in the order of ADXB_DecodeHeaderAiff.
Sint32 ADXB_DecodeHeaderSpsd(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	Sint16 dataofst;
	b->hdrset_MAYBE = 1;
	if (ADX_DecodeInfoSpsd(buf, siz, &dataofst, &b->fmt, &b->bps, &b->bsize, &b->nch, &b->sfreq, &b->nsmpl, &b->smplblk, &b->enc) < 0)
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
	b->format = 2;
	*b->cntPtr_MAYBE = 0;
	return dataofst;
}
