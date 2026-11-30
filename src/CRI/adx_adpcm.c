// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADX ADPCM block decoders (ADX_DecodeMono3, ADX_DecodeSte3AsSte,
   ADX_DecodeSte3AsMono) and the dispatch ADX_DecodeSte4_MAYBE: the object that follows
   adx_bfmt.obj. Written from the disassembly (the XBE has no source for it).
   The expander handles of adx_xpnd.c call it. A frame is a 16 bit big-endian
   header (bit 15 set marks the end; the low 13 bits plus one are the scale) and
   16 bytes of 4 bit samples, high nibble first. The predictor is the two tap
   filter of ADX_GetCoefficient with 12 bit coefficients and a 16 bit clip. */
#include "cri_ext.h"

extern const Sint32 AdxQtbl[16];

#define SWAP16(x) ((Uint16)(((x) >> 8) | ((x) << 8)))
// Out of range first, then which side: VC7 threads the second low test of the low side into a copy of the store.
#define CLIP(x) if ((x) > 32767 || (x) < -32768) { if ((x) < -32768) (x) = -32768; else (x) = 32767; }

// Decodes n frames of one channel; hist holds the two previous samples. Returns n, or the
// number of frames decoded when an end marker is met.
// Address: 0x00144E00
// Status: matching
Sint32 ADX_DecodeMono3(Uint8 *src, Sint32 n, Sint16 *dst, Sint16 *hist, Sint16 coef_a, Sint16 coef_b)
{
	Uint8 *p = src;
	Sint32 h0 = hist[0];
	Sint32 h1 = hist[1];
	Sint32 i;
	for (i = 0; i < n; i++) {
		Uint16 sc = SWAP16(*(Uint16 *)p);
		Sint32 scale;
		Sint32 j;
		if (sc & 0x8000)
			return i;
		scale = (sc & 0x1fff) + 1;
		p += 2;
		for (j = 0; j < 16; j++) {
			Sint32 b = *(Sint8 *)p++;
			Sint32 s0 = ((coef_a * h0 + coef_b * h1) >> 12) + (b >> 4) * scale;
			Sint32 s1;
			CLIP(s0);
			*dst++ = (Sint16)s0;
			s1 = ((coef_a * s0 + coef_b * h0) >> 12) + AdxQtbl[b & 0xf] * scale;
			CLIP(s1);
			*dst++ = (Sint16)s1;
			h1 = s0;
			h0 = s1;
		}
	}
	hist[0] = (Sint16)h0;
	hist[1] = (Sint16)h1;
	return n;
}

// Decodes n frames (n / 2 frame pairs) of two channels stored one after the other in 18 byte
// frames: the first channel's samples go to dst0, the second's to dst1. hist0 and hist1 hold
// each channel's two previous samples. Returns n, or twice the number of pairs decoded when
// an end marker is met in either header.
// Address: 0x00144F60
// Status: matching
// The byte of each channel is split into its two steps first, then every sample is made in one temporary, clipped
// and moved into its channel's history, and the output is written from the history.
Sint32 ADX_DecodeSte3AsSte(Uint8 *src, Sint32 n, Sint16 *dst0, Sint16 *hist0, Sint16 *dst1, Sint16 *hist1, Sint16 coef_a, Sint16 coef_b)
{
	Uint8 *p = src;
	Sint32 a0 = hist0[0];
	Sint32 a1 = hist0[1];
	Sint32 b0 = hist1[0];
	Sint32 b1 = hist1[1];
	Sint32 i;
	Sint32 pairs = n / 2;
	for (i = 0; i < pairs; i++) {
		Uint16 sc0 = SWAP16(*(Uint16 *)p);
		Uint16 sc1;
		Sint32 scale0;
		Sint32 scale1;
		Sint32 j;
		if (sc0 & 0x8000)
			return i * 2;
		scale0 = (sc0 & 0x1fff) + 1;
		sc1 = SWAP16(*(Uint16 *)(p + 0x12));
		if (sc1 & 0x8000)
			return i * 2;
		scale1 = (sc1 & 0x1fff) + 1;
		p += 2;
		for (j = 0; j < 16; j++) {
			Sint32 x;
			Sint32 y;
			Sint32 nx;
			Sint32 ny;
			Sint32 t;
			x = *(Sint8 *)p;
			y = *(Sint8 *)(p + 0x12);
			nx = x >> 4;
			ny = y >> 4;
			p++;
			t = ((coef_a * a0 + coef_b * a1) >> 12) + nx * scale0;
			CLIP(t);
			a1 = a0;
			a0 = t;
			t = ((coef_a * b0 + coef_b * b1) >> 12) + ny * scale1;
			CLIP(t);
			b1 = b0;
			b0 = t;
			*dst0++ = (Sint16)a0;
			*dst1++ = (Sint16)b0;
			nx = AdxQtbl[x & 0xf];
			ny = AdxQtbl[y & 0xf];
			t = ((coef_a * a0 + coef_b * a1) >> 12) + nx * scale0;
			CLIP(t);
			a1 = a0;
			a0 = t;
			t = ((coef_a * b0 + coef_b * b1) >> 12) + ny * scale1;
			CLIP(t);
			b1 = b0;
			b0 = t;
			*dst0++ = (Sint16)a0;
			*dst1++ = (Sint16)b0;
		}
		p += 0x12;
	}
	hist0[0] = (Sint16)a0;
	hist0[1] = (Sint16)a1;
	hist1[0] = (Sint16)b0;
	hist1[1] = (Sint16)b1;
	return n;
}

// Like ADX_DecodeSte3AsSte, but the two decoded channels are mixed to one signal,
// (left + right) * 7 / 10, which is written to both outputs.
// Address: 0x00145210
// Status: matching
Sint32 ADX_DecodeSte3AsMono(Uint8 *src, Sint32 n, Sint16 *dst0, Sint16 *hist0, Sint16 *dst1, Sint16 *hist1, Sint16 coef_a, Sint16 coef_b)
{
	Uint8 *p = src;
	Sint32 a0 = hist0[0];
	Sint32 a1 = hist0[1];
	Sint32 b0 = hist1[0];
	Sint32 b1 = hist1[1];
	Sint32 i;
	Sint32 pairs = n / 2;
	for (i = 0; i < pairs; i++) {
		Uint16 sc0 = SWAP16(*(Uint16 *)p);
		Uint16 sc1;
		Sint32 scale0;
		Sint32 scale1;
		Sint32 j;
		if (sc0 & 0x8000)
			return i * 2;
		scale0 = (sc0 & 0x1fff) + 1;
		sc1 = SWAP16(*(Uint16 *)(p + 0x12));
		if (sc1 & 0x8000)
			return i * 2;
		scale1 = (sc1 & 0x1fff) + 1;
		p += 2;
		for (j = 0; j < 16; j++) {
			Sint32 x;
			Sint32 y;
			Sint32 nx;
			Sint32 ny;
			Sint32 t;
			Sint32 m;
			x = *(Sint8 *)p;
			y = *(Sint8 *)(p + 0x12);
			nx = x >> 4;
			ny = y >> 4;
			p++;
			t = ((coef_a * a0 + coef_b * a1) >> 12) + nx * scale0;
			CLIP(t);
			a1 = a0;
			a0 = t;
			t = ((coef_a * b0 + coef_b * b1) >> 12) + ny * scale1;
			CLIP(t);
			b1 = b0;
			b0 = t;
			m = (a0 + b0) * 7 / 10;
			CLIP(m);
			*dst0++ = *dst1++ = (Sint16)m;
			nx = AdxQtbl[x & 0xf];
			ny = AdxQtbl[y & 0xf];
			t = ((coef_a * a0 + coef_b * a1) >> 12) + nx * scale0;
			CLIP(t);
			a1 = a0;
			a0 = t;
			t = ((coef_a * b0 + coef_b * b1) >> 12) + ny * scale1;
			CLIP(t);
			b1 = b0;
			b0 = t;
			m = (a0 + b0) * 7 / 10;
			CLIP(m);
			*dst0++ = *dst1++ = (Sint16)m;
		}
		p += 0x12;
	}
	hist0[0] = (Sint16)a0;
	hist0[1] = (Sint16)a1;
	hist1[0] = (Sint16)b0;
	hist1[1] = (Sint16)b1;
	return n;
}

extern Sint32 adx_decode_output_mono_flag;

// Chooses between the stereo and the mono-mix decoder by the global adx_decode_output_mono_flag (the mono
// output setting); the arguments pass through unchanged (tail jumps).
// Address: 0x00145540
// Status: matching
Sint32 ADX_DecodeSte4_MAYBE(Uint8 *src, Sint32 n, Sint16 *dst0, Sint16 *hist0, Sint16 *dst1, Sint16 *hist1, Sint16 coef_a, Sint16 coef_b)
{
	if (adx_decode_output_mono_flag == 0)
		return ADX_DecodeSte3AsSte(src, n, dst0, hist0, dst1, hist1, coef_a, coef_b);
	return ADX_DecodeSte3AsMono(src, n, dst0, hist0, dst1, hist1, coef_a, coef_b);
}

// Address: 0x001E0918
const Sint32 AdxQtbl[16] = { 0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1 };

