// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADXB Sun/NeXT .snd (AU) header support: adx_bau.obj of the CRI ADX
   library. Written from the disassembly. The sample converters ADXB_ExecOneAu16 /
   ADXB_ExecOneAu8 / ADXB_ExecOneAuUlaw are also called by the AIFF dispatch in
   adx_bfmt.c. */
#include "cri_ext.h"
#include "cri_adxb.h"

/* A header word is read as a little-endian 32 bit value assembled from bytes and
   swapped where it lands. On an unsigned local the masks of the swap fall away
   and the compiler pairs the shifts; on the signed outputs they stay, the word
   gets a stack image and bytes 2 and 3 are read back from it. */
#define RD32(p) ((Uint32)((p)[0] | ((p)[1] << 8) | ((p)[2] << 16) | ((p)[3] << 24)))
#define SWAP32(x) ((((x) << 24) & 0xff000000) | (((x) << 8) & 0xff0000) | (((x) >> 8) & 0xff00) | (((x) >> 24) & 0xff))

// Parses the header of an AU (.snd) stream: offset of the sample data, sample rate,
// channel count, bits per sample, sample count and the encoding (0 16 bit, 1 8 bit, 2 companded).
// Returns the address of the sample data or 0. Static, as in CRI's later library.
// Address: 0x00143AC0
// Status: matching
static Uint8 *AU_GetInfo(Uint8 *buf, Sint32 siz, Sint32 *sfreq, Sint32 *nch, Sint32 *bps, Sint32 *nsmpl, Sint32 *enc)
{
	Uint8 *p;
	Uint32 magic;
	Uint32 ofst;
	Uint32 size;
	Uint32 code;
	p = buf;
	magic = RD32(p);
	p += 4;
	if (magic != 0x0064732e && magic != 0x646e732e)
		return 0;
	ofst = RD32(p);
	ofst = SWAP32(ofst);
	p += 4;
	if ((Sint32)ofst > siz)
		return 0;
	size = RD32(p);
	size = SWAP32(size);
	p += 4;
	code = RD32(p);
	code = SWAP32(code);
	p += 4;
	switch (code) {
	case 1:
		*enc = 2;
		*bps = 8;
		break;
	case 2:
		*enc = 1;
		*bps = 8;
		break;
	case 3:
		*enc = 0;
		*bps = 16;
		break;
	default:
		return 0;
	}
	*sfreq = RD32(p);
	*sfreq = SWAP32(*sfreq);
	p += 4;
	*nch = RD32(p);
	*nch = SWAP32(*nch);
	if (*enc == 2)
		*nsmpl = size / *nch;
	else if (*enc == 1)
		*nsmpl = size / *nch;
	else if (*enc == 0)
		*nsmpl = (size >> 1) / *nch;
	else
		*nsmpl = 0x7fff0000;
	return buf + ofst;
}

extern Sint32 ADXPD_GetStat(void *pd);

extern int memcmp(const void *, const void *, unsigned int);

// Address: 0x00143CE0
// Status: matching
// Checks for the AU magic ".snd" (or ".sd" with its terminator). The four
// byte memcmp is expanded inline as a dword compare through the literal's
// address (mov ecx, offset; cmp edx, [ecx]).
Sint32 ADXB_CheckAu(Sint32 *buf)
{
	if (memcmp(buf, ".snd", 4) == 0 || memcmp(buf, ".sd", 4) == 0)
		return 1;
	return 0;
}

// Address: 0x00143D10
// Status: matching
// Quality: stand-in (the encoding is declared Sint16 * and cast to Sint32 * for the call, where Sint32 * belongs)
// Parses an AU header into the common ADXB info contract. enc is handed to
// AU_GetInfo, which writes the encoding through it as an int (the caller's
// enc is an int local); smplblk is only written at the end.
Sint32 ADX_DecodeInfoAu(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *bsize, Sint8 *nch, Sint32 *sfreq, Sint32 *nsmpl, Sint32 *smplblk, Sint16 *enc)
{
	Sint32 nsm;
	Sint32 bits;
	Sint32 chans;
	Uint8 *end;
	if (siz < 8) {
		*dataofst = 0;
		return -1;
	}
	end = AU_GetInfo(buf, siz, &siz, &chans, &bits, &nsm, (Sint32 *)enc);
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

// Address: 0x00143DD0
// Status: matching
// Quality: stand-in (the Sint32 encoding is passed through a cast to Sint16 * to meet the parameter declared wrong)
// enc is written as a 32 bit value: ADX_DecodeInfoAu hands its Sint16 *enc on to
// AU_GetInfo, which stores an int through it. A Sint32 local reproduces the
// slots (enc in the push ecx slot, dataofst in the dead argument slot of b).
// The lpflg clear sits right after the dec.nch copy: that is what makes VC7
// zero eax before the copies (family 3), as in the original.
Sint32 ADXB_DecodeHeaderAu(ADXB_OBJ *b, Uint8 *buf, Sint32 siz)
{
	Sint32 enc;
	Sint16 dataofst;
	b->hdrset_MAYBE = 1;
	if (ADX_DecodeInfoAu(buf, siz, &dataofst, &b->fmt, &b->bps, &b->bsize, &b->nch, &b->sfreq, &b->nsmpl, &b->smplblk, (Sint16 *)&enc) < 0)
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
	b->format = 4;
	b->enc = enc;
	*b->cntPtr_MAYBE = 0;
	return dataofst;
}

extern Sint16 adxbau_expand_table[256];

// Copies the decoded sample block of an AU stream with 16 bit big-endian samples to the
// output ring (swapping the bytes). Stereo input is interleaved and is split into two channel
// planes dec.buf + dec.stride.
// Address: 0x00143EB0
// Status: matching
void ADXB_ExecOneAu16(ADXB_OBJ *b)
{
	Uint16 *src = (Uint16 *)b->dec.src;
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
					Uint16 l = src[i * 2];
					dst[i] = (Uint16)((l >> 8) | (l << 8));
					l = src[i * 2 + 1];
					dst2[i] = (Uint16)((l >> 8) | (l << 8));
				}
			} else {
				for (i = 0; i < n; i++) {
					Uint16 v = src[i];
					dst[i] = (Uint16)((v >> 8) | (v << 8));
				}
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

// 8 bit linear PCM variant of ADXB_ExecOneAu16: each input byte becomes the high byte of a sample.
// Address: 0x00143FD0
// Status: matching
void ADXB_ExecOneAu8(ADXB_OBJ *b)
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
					dst[i] = (Sint16)(src[i * 2] << 8);
					dst2[i] = (Sint16)(src[i * 2 + 1] << 8);
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = (Sint16)(src[i] << 8);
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

// 8 bit companded variant: the samples are expanded through adxbau_expand_table.
// Address: 0x001440D0
// Status: matching
void ADXB_ExecOneAuUlaw(ADXB_OBJ *b)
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
					dst[i] = adxbau_expand_table[src[i * 2]];
					dst2[i] = adxbau_expand_table[src[i * 2 + 1]];
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = adxbau_expand_table[src[i]];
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

// Picks the sample converter by the encoding (enc: 2 companded, 1 8 bit, else 16 bit).
// Address: 0x001441E0
// Status: matching
// Symbol: _ADXB_ExecOneAu
void ADXB_ExecOneAu(ADXB_OBJ *b)
{
	if (b->enc == 2)
		ADXB_ExecOneAuUlaw(b);
	else if (b->enc == 1)
		ADXB_ExecOneAu8(b);
	else
		ADXB_ExecOneAu16(b);
}

// Address: 0x0022DD98
Sint16 adxbau_expand_table[256] = { -32124, -31100, -30076, -29052, -28028, -27004, -25980, -24956, -23932, -22908, -21884, -20860, -19836, -18812, -17788, -16764, -15996, -15484, -14972, -14460, -13948, -13436, -12924, -12412, -11900, -11388, -10876, -10364, -9852, -9340, -8828, -8316, -7932, -7676, -7420, -7164, -6908, -6652, -6396, -6140, -5884, -5628, -5372, -5116, -4860, -4604, -4348, -4092, -3900, -3772, -3644, -3516, -3388, -3260, -3132, -3004, -2876, -2748, -2620, -2492, -2364, -2236, -2108, -1980, -1884, -1820, -1756, -1692, -1628, -1564, -1500, -1436, -1372, -1308, -1244, -1180, -1116, -1052, -988, -924, -876, -844, -812, -780, -748, -716, -684, -652, -620, -588, -556, -524, -492, -460, -428, -396, -372, -356, -340, -324, -308, -292, -276, -260, -244, -228, -212, -196, -180, -164, -148, -132, -120, -112, -104, -96, -88, -80, -72, -64, -56, -48, -40, -32, -24, -16, -8, 0, 0x7d7c, 0x797c, 0x757c, 0x717c, 0x6d7c, 0x697c, 0x657c, 0x617c, 0x5d7c, 0x597c, 0x557c, 0x517c, 0x4d7c, 0x497c, 0x457c, 0x417c, 0x3e7c, 0x3c7c, 0x3a7c, 0x387c, 0x367c, 0x347c, 0x327c, 0x307c, 0x2e7c, 0x2c7c, 0x2a7c, 0x287c, 0x267c, 0x247c, 0x227c, 0x207c, 0x1efc, 0x1dfc, 0x1cfc, 0x1bfc, 0x1afc, 0x19fc, 0x18fc, 0x17fc, 0x16fc, 0x15fc, 0x14fc, 0x13fc, 0x12fc, 0x11fc, 0x10fc, 0xffc, 0xf3c, 0xebc, 0xe3c, 0xdbc, 0xd3c, 0xcbc, 0xc3c, 0xbbc, 0xb3c, 0xabc, 0xa3c, 0x9bc, 0x93c, 0x8bc, 0x83c, 0x7bc, 0x75c, 0x71c, 0x6dc, 0x69c, 0x65c, 0x61c, 0x5dc, 0x59c, 0x55c, 0x51c, 0x4dc, 0x49c, 0x45c, 0x41c, 0x3dc, 0x39c, 0x36c, 0x34c, 0x32c, 0x30c, 0x2ec, 0x2cc, 0x2ac, 0x28c, 0x26c, 0x24c, 0x22c, 0x20c, 0x1ec, 0x1cc, 0x1ac, 0x18c, 0x174, 0x164, 0x154, 0x144, 0x134, 0x124, 0x114, 0x104, 0xf4, 0xe4, 0xd4, 0xc4, 0xb4, 0xa4, 0x94, 0x84, 0x78, 0x70, 0x68, 0x60, 0x58, 0x50, 0x48, 0x40, 0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 8, 0 };
