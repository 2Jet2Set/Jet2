/* x64 versions of the assembly in Jet2's MUSASHI/CWideLineBuffer.cpp */

#include <stdint.h>
#include <string.h>
#include <xmmintrin.h>
#include "piii.h"
#include "MMatrix.hpp"  // SMMatrixExport and MGLSINCOS

// p must be 16-byte aligned
static inline __m128 MeshLoad(const void * p) { return _mm_load_ps((const float *)p); }

// One outline segment, 0x30 bytes: c - h, c + h, with m between them
static inline void MeshSegment(BYTE * d, __m128 c, __m128 h, __m128 m) {
	__m128 low = _mm_sub_ps(c, h), high = _mm_add_ps(c, h);
	_mm_storel_pi((__m64 *)d, low);
	_mm_storeh_pi((__m64 *)(d + 8), low);
	_mm_storel_pi((__m64 *)(d + 0x10), m);
	_mm_storel_pi((__m64 *)(d + 0x18), high);
	_mm_storeh_pi((__m64 *)(d + 0x20), high);
	_mm_storeh_pi((__m64 *)(d + 0x28), m);
}

// Half width, in the first lane
static inline __m128 MeshHalf(float scale) { return _mm_mul_ss(_mm_set_ss(scale), _mm_set_ss(0.5f)); }

static inline __m128 MeshHalfSwapped(float scale) { __m128 h = MeshHalf(scale); return _mm_shuffle_ps(h, h, 0xE1); }

// One outline segment of six corner pairs: source -+ scale / 2, with table[selector & 1] in the middle
void WriteWidePointX(float * dest, const float * source, UINT selector, const float * table,
		float width) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(width), m);
}

void WriteWidePointY(float * dest, const float * source, UINT selector, const float * table,
		float width) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(width), m);
}

// WriteWidePointX with table[0], then adds table[1] to it
void WriteWidePointAdvanceX(float * dest, const float * source, UINT selector, const float * table,
		float width) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(width), m);
	_mm_store_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

void WriteWidePointAdvanceY(float * dest, const float * source, UINT selector, const float * table,
		float width) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(width), m);
	_mm_store_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

// `count` segments, alternating table[0] and table[1] in the middle
void WriteWidePointsX(float * dest, const float * source, UINT count, int stride, const float * table,
		float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(width);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

void WriteWidePointsY(float * dest, const float * source, UINT count, int stride, const float * table,
		float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(width);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

// `count` segments, adding table[1] to table[0] after each
void WriteWidePointsAdvanceX(float * dest, const float * source, UINT count, int stride,
		const float * table, float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(width);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}

void WriteWidePointsAdvanceY(float * dest, const float * source, UINT count, int stride,
		const float * table, float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(width);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}
