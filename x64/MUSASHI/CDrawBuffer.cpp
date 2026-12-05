/* x64 versions of the functions of Jet2's MUSASHI/CDrawBuffer.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp). */
#include <intrin.h>

// Address: 0x00158DF0
// Copies `rows` rows of 16 bytes from `source` (`stride` bytes apart) to `dest`, two at a time
// (an odd count starts with one); both addresses must be 16 byte aligned.
void CopyRows(void * dest, const void * source, UINT rows, int stride) {
	float * d = (float *)dest;
	const BYTE * s = (const BYTE *)source;
	for (; rows; rows--) {
		_mm_store_ps(d, _mm_load_ps((const float *)s));
		s += stride;
		d += 4;
	}
}
