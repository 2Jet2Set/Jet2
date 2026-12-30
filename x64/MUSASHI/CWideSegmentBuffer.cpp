/* x64 versions of the assembly in Jet2's MUSASHI/CWideSegmentBuffer.cpp */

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

// Outline of a polyline of `count` points, two segments per edge. The width goes along x, or y where the edge is
// mostly horizontal.
void WriteWideSegments(float * dest, const float * source, UINT count, int stride, const float * table,
		float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(width), across = MeshHalfSwapped(width);
	__m128 m0 = MeshLoad(table), m1 = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 1; i < count; i++) {
		const float * p = (const float *)s;
		const float * q = (const float *)(s + stride);
		__m128 h = fabsf(q[0] - p[0]) > fabsf(q[1] - p[1]) ? across : along;
		MeshSegment(d, MeshLoad(p), h, m0);
		MeshSegment(d + 0x30, MeshLoad(q), h, m1);
		s += stride;
		d += 0x60;
	}
}

// WriteWideSegments, adding table[1] to table[0] after each segment
void WriteWideSegmentsAdvance(float * dest, const float * source, UINT count, int stride,
		const float * table, float width) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(width), across = MeshHalfSwapped(width);
	__m128 m = MeshLoad(table), step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 1; i < count; i++) {
		const float * p = (const float *)s;
		const float * q = (const float *)(s + stride);
		__m128 h = fabsf(q[0] - p[0]) > fabsf(q[1] - p[1]) ? across : along;
		MeshSegment(d, MeshLoad(p), h, m);
		m = _mm_add_ps(m, step);
		MeshSegment(d + 0x30, MeshLoad(q), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x60;
	}
}
