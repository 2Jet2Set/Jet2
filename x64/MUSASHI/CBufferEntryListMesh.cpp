/* x64 versions of the assembly in Jet2's MUSASHI/CBufferEntryListMesh.cpp */

#include <stdint.h>
#include <string.h>
#include <xmmintrin.h>
#include "piii.h"
#include "MMatrix.hpp"  // SMMatrixExport and MGLSINCOS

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

// Skins `count` vertices by two bones. Source: position, weight (+0xC), two bone index bytes (+0x10, +0x11),
// direction, `stride` bytes in all. The result is only position and direction, 8 bytes shorter.
void SkinVertices(float * dest, const float * source, const float * matrices, UINT count, int stride) {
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
		__m128 width = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), width));
		MeshStore3(d, position1);
		direction1 = _mm_add_ps(direction1, _mm_mul_ps(_mm_sub_ps(direction0, direction1), width));
		MeshStore3(d + 0xc, direction1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// SkinVertices for positions only
void SkinPositions(float * dest, const float * source, const float * matrices, UINT count, int stride) {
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
		__m128 width = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), width));
		MeshStore3(d, position1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// Transforms position and direction (+0x10) by the bone in the low byte of +0xC. The result is 4 bytes shorter.
void TransformVerticesByBone(float * dest, const float * source, const float * matrices, UINT count,
		int stride) {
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
void TransformPositionsByBone(float * dest, const float * source, const float * matrices, UINT count,
		int stride) {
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
void InterpolatePositions(float * dest, const float * from, const float * to, UINT count, int stride,
		float t) {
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
void InterpolateVertices(float * dest, const float * from, const float * to, UINT count, int stride,
		float t, int directionOffset) {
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
