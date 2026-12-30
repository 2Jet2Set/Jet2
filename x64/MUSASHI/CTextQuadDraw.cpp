/* x64 versions of the assembly in Jet2's MUSASHI/CTextQuadDraw.cpp */
#include <intrin.h>

#define LOADL(x, p) x = _mm_loadl_pi(x, (const __m64 *)(p))
#define LOADH(x, p) x = _mm_loadh_pi(x, (const __m64 *)(p))
#define STOREL(p, x) _mm_storel_pi((__m64 *)(p), x)
#define STOREH(p, x) _mm_storeh_pi((__m64 *)(p), x)
#define STORE(p, x) _mm_storeu_ps((float *)(p), x)

// Address: 0x0015A170
// Copies 24 triples of 16-byte vectors from `table`, picked by the byte indices, `stride` bytes apart in `dest`
void __fastcall CopyGlyphColours(float * dest, const BYTE * indices, const float * table, int stride) {
	BYTE * d = (BYTE *)dest;
	for (int row = 0x18; row != 0; row--) {
		STORE(d, _mm_loadu_ps(table + indices[0] * 4));
		STORE(d + 0x10, _mm_loadu_ps(table + indices[1] * 4));
		STORE(d + 0x20, _mm_loadu_ps(table + indices[2] * 4));
		indices += 3;
		d += stride;
	}
}
