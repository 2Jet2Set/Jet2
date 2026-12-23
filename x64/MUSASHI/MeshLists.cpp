/* x64 versions of the assembly in Jet2's MUSASHI/MeshLists.cpp. Same float operations in the same order, so results
match.

The original loops 2^32 times for a count of 0 (or 1 in CopyRows and the outline edges). No caller passes one. */

#include <stdint.h>
#include <string.h>
#include <xmmintrin.h>
#include "piii.h"
#include "MMatrix.hpp"  // SMMatrixExport and MGLSINCOS

typedef decltype(((SMMatrixExport *)0)->m_lplpCurrentMatrix) MeshMatrixSlot;

// p must be 16-byte aligned
static inline __m128 MeshLoad(const void * p) { return _mm_load_ps((const float *)p); }

static inline __m128 MeshSplat(const float * p) { return _mm_set1_ps(*p); }

// Stores three lanes. The fourth float belongs to someone else.
static inline void MeshStore3(void * p, __m128 v) {
	float * f = (float *)p;
	_mm_store_ss(f, v);
	_mm_store_ss(f + 1, _mm_shuffle_ps(v, v, 1));
	_mm_store_ss(f + 2, _mm_shuffle_ps(v, v, 2));
}

// Transforms point v by the 4x4 matrix m. Add order matters for rounding.
static inline __m128 MeshPoint(const float * v, const BYTE * m) {
	__m128 x = _mm_mul_ps(MeshSplat(v), MeshLoad(m));
	__m128 y = _mm_mul_ps(MeshSplat(v + 1), MeshLoad(m + 0x10));
	__m128 z = _mm_mul_ps(MeshSplat(v + 2), MeshLoad(m + 0x20));
	x = _mm_add_ps(x, MeshLoad(m + 0x30));
	y = _mm_add_ps(y, z);
	return _mm_add_ps(x, y);
}

// Rotates direction v by m, without the translation
static inline __m128 MeshDirection(const float * v, const BYTE * m) {
	__m128 x = _mm_mul_ps(MeshSplat(v), MeshLoad(m));
	__m128 y = _mm_mul_ps(MeshSplat(v + 1), MeshLoad(m + 0x10));
	__m128 z = _mm_mul_ps(MeshSplat(v + 2), MeshLoad(m + 0x20));
	return _mm_add_ps(_mm_add_ps(x, y), z);
}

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

// Copies `rows` rows of 16 bytes, `stride` bytes apart in `source`
void __cdecl CopyRows(void *dest, const void *source, UINT rows, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	if (rows & 1) {
		_mm_store_ps((float *)d, MeshLoad(s));
		s += stride;
		d += 0x10;
		rows--;
	}
	for (; rows != 0; rows -= 2) {
		__m128 a = MeshLoad(s);
		__m128 b = MeshLoad(s + stride);
		_mm_store_ps((float *)d, a);
		_mm_store_ps((float *)(d + 0x10), b);
		s += (ptrdiff_t)stride * 2;
		d += 0x20;
	}
}

// One outline segment of six corner pairs: source -+ scale / 2, with table[selector & 1] in the middle
void __cdecl WriteOutlineSegment(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(scale), m);
}

void __cdecl WriteOutlineSegmentSwapped(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(scale), m);
}

// WriteOutlineSegment with table[0], then adds table[1] to it
void __cdecl WriteOutlineSegmentAdvance(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(scale), m);
	_mm_store_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

void __cdecl WriteOutlineSegmentAdvanceSwapped(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(scale), m);
	_mm_store_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

// `count` segments, alternating table[0] and table[1] in the middle
void __cdecl WriteOutlineSegments(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(scale);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

void __cdecl WriteOutlineSegmentsSwapped(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(scale);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

// `count` segments, adding table[1] to table[0] after each
void __cdecl WriteOutlineSegmentsAdvance(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(scale);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}

void __cdecl WriteOutlineSegmentsAdvanceSwapped(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(scale);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}

// Outline of a polyline of `count` points, two segments per edge. The width goes along x, or y where the edge is
// mostly horizontal.
void __cdecl WriteOutlineEdges(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(scale), across = MeshHalfSwapped(scale);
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

// WriteOutlineEdges, adding table[1] to table[0] after each segment
void __cdecl WriteOutlineEdgesAdvance(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(scale), across = MeshHalfSwapped(scale);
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

// Writes a quad's four vertices (0x18 bytes: position, colour, two words) from desc->block: scaled by scaleX and
// scaleY, turned by desc->angle, moved by desc->xyz times the current matrix. (angle >> 1) & 0x7FF8 is the byte
// offset into the sine table.
void __fastcall BuildQuadVertices(DWORD *dest, const QuadDesc *desc, const BYTE *memory) {
	MeshMatrixSlot slot = (MeshMatrixSlot)g_currentMatrixSlot;
	const BYTE * matrix = (const BYTE *)*slot;
	__m128 moved = MeshPoint(&desc->x, matrix);
	float tx = _mm_cvtss_f32(moved);
	float ty = _mm_cvtss_f32(_mm_shuffle_ps(moved, moved, 1));
	float tz = _mm_cvtss_f32(_mm_shuffle_ps(moved, moved, 2));
	const BYTE * block = memory + (size_t)desc->block * 0x60;
	const float scaleX = desc->scaleX, scaleY = desc->scaleY;
	BYTE * out = (BYTE *)dest;
	if (desc->angle == 0) {
		for (int i = 0; i < 4; i++, block += 0x18, out += 0x18) {
			const float * v = (const float *)block;
			((float *)out)[0] = v[0] * scaleX + tx;
			((float *)out)[1] = v[1] * scaleY + ty;
			((float *)out)[2] = v[2] + tz;
			((DWORD *)out)[3] = desc->color;
			((DWORD *)out)[4] = ((const DWORD *)block)[3];
			((DWORD *)out)[5] = ((const DWORD *)block)[4];
		}
	} else {
		const MGLSINCOS * angle = (const MGLSINCOS *)((const BYTE *)g_sinCosTable + ((((int)desc->angle >> 1)) & 0x7ff8));
		const float sine = angle->sin, cosine = angle->cos;
		for (int i = 0; i < 4; i++, block += 0x18, out += 0x18) {
			const float * v = (const float *)block;
			float px = v[0] * scaleX, py = v[1] * scaleY;
			((float *)out)[0] = (px * cosine - py * sine) + tx;
			((float *)out)[1] = (py * cosine + px * sine) + ty;
			((float *)out)[2] = v[2] + tz;
			((DWORD *)out)[3] = desc->color;
			((DWORD *)out)[4] = ((const DWORD *)block)[3];
			((DWORD *)out)[5] = ((const DWORD *)block)[4];
		}
	}
}

// Skins `count` vertices by two bones. Source: position, weight (+0xC), two bone index bytes (+0x10, +0x11),
// direction, `stride` bytes in all. The result is only position and direction, 8 bytes shorter.
void __cdecl SkinVertices(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		UINT index = ((const DWORD *)s)[4];
		const BYTE * first = bones + ((index & 0xff) << 6);
		const BYTE * second = bones + (((index >> 8) & 0xff) << 6);
		__m128 position0 = MeshPoint(v, first);
		__m128 direction0 = MeshDirection(v + 5, first);
		__m128 position1 = MeshPoint(v, second);
		__m128 direction1 = MeshDirection(v + 5, second);
		__m128 weight = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), weight));
		MeshStore3(d, position1);
		direction1 = _mm_add_ps(direction1, _mm_mul_ps(_mm_sub_ps(direction0, direction1), weight));
		MeshStore3(d + 0xc, direction1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// SkinVertices for positions only
void __cdecl SkinPositions(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		UINT index = ((const DWORD *)s)[4];
		const BYTE * first = bones + ((index & 0xff) << 6);
		const BYTE * second = bones + (((index >> 8) & 0xff) << 6);
		__m128 position0 = MeshPoint(v, first);
		__m128 position1 = MeshPoint(v, second);
		__m128 weight = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), weight));
		MeshStore3(d, position1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// Transforms position and direction (+0x10) by the bone in the low byte of +0xC. The result is 4 bytes shorter.
void __cdecl TransformVerticesByBone(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		const BYTE * m = bones + ((((const DWORD *)s)[3] & 0xff) << 6);
		__m128 position = MeshPoint(v, m);
		__m128 direction = MeshDirection(v + 4, m);
		MeshStore3(d, position);
		MeshStore3(d + 0xc, direction);
		d += (ptrdiff_t)stride - 4;
		s += stride;
	}
}

// TransformVerticesByBone for positions only
void __cdecl TransformPositionsByBone(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		const BYTE * m = bones + ((((const DWORD *)s)[3] & 0xff) << 6);
		MeshStore3(d, MeshPoint(v, m));
		d += (ptrdiff_t)stride - 4;
		s += stride;
	}
}

// from + (to - from) * t
void __cdecl InterpolatePositions(float *dest, const float *from, const float *to, UINT count, int stride, float t) {
	BYTE * d = (BYTE *)dest;
	const BYTE * a = (const BYTE *)from;
	const BYTE * b = (const BYTE *)to;
	__m128 factor = _mm_set1_ps(t);
	for (UINT i = 0; i < count; i++) {
		__m128 f = _mm_loadu_ps((const float *)a);
		__m128 r = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(_mm_loadu_ps((const float *)b), f), factor), f);
		MeshStore3(d, r);
		a += stride;
		b += stride;
		d += stride;
	}
}

// Interpolates positions, and directions at directionOffset, which are normalized
void __cdecl InterpolateVertices(float *dest, const float *from, const float *to, UINT count, int stride, float t, int directionOffset) {
	BYTE * d = (BYTE *)dest;
	const BYTE * a = (const BYTE *)from;
	const BYTE * b = (const BYTE *)to;
	__m128 factor = _mm_set1_ps(t);
	for (UINT i = 0; i < count; i++) {
		__m128 fromPosition = _mm_loadu_ps((const float *)a);
		__m128 toPosition = _mm_loadu_ps((const float *)b);
		__m128 fromDirection = _mm_loadu_ps((const float *)(a + directionOffset));
		__m128 toDirection = _mm_loadu_ps((const float *)(b + directionOffset));
		_mm_prefetch((const char *)d, _MM_HINT_NTA);
		__m128 position = _mm_add_ps(fromPosition, _mm_mul_ps(_mm_sub_ps(toPosition, fromPosition), factor));
		__m128 direction = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(toDirection, fromDirection), factor), fromDirection);
		float x = _mm_cvtss_f32(direction);
		float y = _mm_cvtss_f32(_mm_shuffle_ps(direction, direction, 1));
		float z = _mm_cvtss_f32(_mm_shuffle_ps(direction, direction, 2));
		float r = PiiiRsqrt((x * x + y * y) + z * z);
		MeshStore3(d, position);
		float * out = (float *)(d + directionOffset);
		out[0] = x * r;
		out[1] = y * r;
		out[2] = z * r;
		a += stride;
		b += stride;
		d += stride;
	}
}
