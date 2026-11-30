// CompileFlags: /O2 /Gy
/* CRI ADX header decoders (adx_dcd.obj): parse the big-endian ADX file header
   and the ADPCM2 / footer variants. Written from the disassembly. */
#include "cri_ext.h"
#include "cri_be.h"

extern int memcmp(const void *, const void *, unsigned int);
extern double sqrt(double);
extern double cos(double);
#pragma intrinsic(sqrt, cos)

/* The 32 bit swap, masked on every byte. Applied to a signed field the masks stay, and the
   compiler reads bytes 2 and 3 back from a stack image of the word (adx_bau.c has the same). */
#define SWAP32(x) ((((x) << 24) & 0xff000000) | (((x) << 8) & 0xff0000) | (((x) >> 8) & 0xff00) | (((x) >> 24) & 0xff))

// Address: 0x0013F510
// Status: matching
void ADX_GetCoefficient(Sint32 cutoff, Sint32 freq, Sint16 *c1, Sint16 *c2)
{
	double a = sqrt(2.0);
	double b = a - cos(cutoff * 6.28318530717958 / freq);
	double c = a - 1.0;
	double d = (b - sqrt((b + c) * (b - c))) / c;
	*c1 = (Sint16)(d * 8192.0);
	*c2 = (Sint16)(d * d * -4096.0);
}

// Address: 0x0013F580
// Status: matching
Sint32 ADX_ScanInfoCode(Uint8 *buf, Sint32 siz, Sint16 *ofst)
{
	Sint32 i;
	for (i = 0; i < siz - 1; i += 2) {
		if (*(Uint16 *)(buf + i) == 0x80) {
			if (i < 0x7fffffff) {
				*ofst = (Sint16)i;
				return 0;
			}
			break;
		}
	}
	*ofst = 0;
	return -1;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_dcd.obj).
Sint32 ADX_IsAdxFmt(Uint8 *buf, Sint32 siz, Sint16 *ofst)
{
	Sint32 len;
	if (siz < 0x10)
		return 0;
	if (CRI_BE16(buf) != 0x8000)
		return 0;
	len = CRI_BE16(buf + 2) + 4;
	if (siz < 0x8000)
		return 0;
	if (memcmp(buf + len - 6, "(c)CRI", 6) != 0)
		return 0;
	if (ofst != 0)
		*ofst = (Sint16)len;
	return 1;
}

// Address: 0x0013F5C0
// Status: matching
// Symbol: _ADX_DecodeInfo
// Reads the basic ADX fields and samples per block. The sample rate's high half is a short read with
// CRI_BE16S and its low bytes are plain; the magic and the sample count are unsigned byte pairs.
Sint32 ADX_DecodeInfo(Uint8 *buf, Sint32 siz, Sint16 *dataofst, Sint8 *fmt, Sint8 *bps, Sint8 *bsize, Sint8 *nch, Uint32 *sfreq, Uint32 *nsmpl, Sint32 *smplblk)
{
	if (siz < 0x10)
		return -1;
	if (CRI_BE16(buf) != 0x8000)
		return -2;
	*dataofst = (Sint16)(CRI_BE16S(buf + 2) + 4);
	*fmt = buf[4];
	*bsize = buf[5];
	*bps = buf[6];
	*nch = buf[7];
	*sfreq = (CRI_BE16S(buf + 8) << 16) | (buf[10] << 8) | buf[11];
	*nsmpl = CRI_BE32(buf + 12);
	if (*bps == 0) {
		*smplblk = 0;
		return 0;
	}
	*smplblk = (*bsize * 8 - 16) / *bps;
	return 0;
}

// Address: 0x0013F690
// Status: matching
// Checks the ADPCM2 header (header size at least 0xE) and returns its loop flag.
// The magic is read with CRI_BE16S (movzx r16,[p+1]; mov rh,[p]).
Sint32 ADX_DecodeInfoExADPCM2(Uint8 *buf, Sint32 siz, Sint16 *lpflg)
{
	if (siz < 0x12)
		return -1;
	if (CRI_BE16S(buf) != 0x8000)
		return -2;
	{
		Uint16 v = *(Uint16 *)(buf + 2);
		if (((v >> 8) | (Sint16)(v << 8)) < 0xe)
			return -1;
	}
	{
		Uint16 v = *(Uint16 *)(buf + 0x10);
		*lpflg = (Sint16)(((v >> 8) | (v << 8)));
	}
	return 0;
}

// Address: 0x0013F6E0
// Status: matching
// Reads the fields of an ADX header that the AHX/ADPCM2 decoder needs: a count from offset
// 0x14 (header must announce at least 0x2c), the version word at 0x16 (must be 1), a short
// at 0x1a and four signed 32 bit values at 0x1c, 0x20, 0x24 and 0x28. Returns -1 (too short),
// -2 (not ADX or wrong version) or 0.
Sint32 ADX_DecodeInfoExLoop_MAYBE(Uint8 *buf, Sint32 siz, Sint32 *count, Sint16 *version, Sint16 *w1a, Sint32 *v1c,
                    Sint32 *v20, Sint32 *v24, Sint32 *v28)
{
	*version = 0;
	if (siz < 0x30)
		return -1;
	if (CRI_BE16S(buf) != 0x8000)
		return -2;
	{
		Uint16 v = *(Uint16 *)(buf + 2);
		if (((v >> 8) | (Sint16)(v << 8)) < 0x2c)
			return -1;
	}
	{
		Uint16 v = *(Uint16 *)(buf + 0x14);
		*count = (v >> 8) | (Sint16)(v << 8);
	}
	{
		Uint16 v = *(Uint16 *)(buf + 0x16);
		*version = (Sint16)((v >> 8) | (v << 8));
	}
	if (*version != 1)
		return -2;
	{
		Uint16 v = *(Uint16 *)(buf + 0x1a);
		*w1a = (Sint16)((v >> 8) | (v << 8));
	}
	*v1c = SWAP32(*(Sint32 *)(buf + 0x1c));
	*v20 = SWAP32(*(Sint32 *)(buf + 0x20));
	*v24 = SWAP32(*(Sint32 *)(buf + 0x24));
	*v28 = SWAP32(*(Sint32 *)(buf + 0x28));
	return 0;
}

// Address: 0x0013F840
// Status: matching
// Checks the 0x8001 footer magic and returns the footer size (+4).
Sint32 ADX_DecodeFooter(Uint8 *buf, Sint32 siz, Sint16 *footsiz)
{
	if (siz < 0x10)
		return -1;
	if (CRI_BE16S(buf) != 0x8001)
		return -2;
	{
		Uint16 v = *(Uint16 *)(buf + 2);
		*footsiz = (Sint16)(((v >> 8) | (v << 8)) + 4);
	}
	return 0;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_dcd.obj).
Sint32 ADX_CalcHdrInfoLen(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
{
	if (a == 0)
		return (b + c + d + 0x21) / d * d - c;
	return (b + c + d + 0x39) / d * d - c;
}

// Address: 0x002615B0
Sint32 adx_decode_output_mono_flag = {0};

// Layout: stand-in (a word of this object's .bss, or of the next, that no code reads; its name and owner are not known)
// Address: 0x002615B4
Sint32 adx_dcd_unread_MAYBE = {0};
