/* x64 versions of the functions of Jet2's MUSASHI/QuadDrawing.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp).
The vertex builders follow the assembly instruction by instruction in intrinsics (movlps/movhps, shufps), so the
vertices come out as the original makes them; the aligned stores are unaligned ones. */
#include <intrin.h>

#define LOADL(x, p) x = _mm_loadl_pi(x, (const __m64 *)(p))
#define LOADH(x, p) x = _mm_loadh_pi(x, (const __m64 *)(p))
#define STOREL(p, x) _mm_storel_pi((__m64 *)(p), x)
#define STOREH(p, x) _mm_storeh_pi((__m64 *)(p), x)
#define STORE(p, x) _mm_storeu_ps((float *)(p), x)

// (0, 0, u, v): the texture coordinates in the upper half, under the vertex's first two floats
static inline __m128 UV(float u, float v) {
	__m128 x = _mm_unpacklo_ps(_mm_set_ss(u), _mm_set_ss(v));
	return _mm_shuffle_ps(x, x, 0x4e);
}

// One vertex: the first two floats of the source and (u, v) of x0, then the source's other four.
static inline void Vertex(BYTE * d, const BYTE * s, __m128 & x0, __m128 & x1) {
	LOADL(x0, s);
	LOADL(x1, s + 8);
	LOADH(x1, s + 0x10);
	STORE(d, x0);
	STORE(d + 0x10, x1);
}

// The four vertices of a quad given by two corners (BuildCornerQuad's shuffles; x0 keeps (u, v) above).
static inline void CornerQuad(BYTE * d, const BYTE * s, __m128 & x0) {
	__m128 x1 = _mm_setzero_ps(), x3 = _mm_setzero_ps();
	LOADL(x0, s);
	LOADL(x1, s + 8);
	LOADH(x1, s + 0x10);
	STORE(d, x0);
	STORE(d + 0x10, x1);
	__m128 x2 = x0;
	LOADL(x2, s + 0x18);
	LOADL(x3, s + 0x20);
	LOADH(x3, s + 0x28);
	STORE(d + 0x60, x2);
	STORE(d + 0x70, x3);
	__m128 x4 = x0, x5 = x1, x6 = x3;
	x4 = _mm_shuffle_ps(x4, x2, 0x44);
	x1 = _mm_shuffle_ps(x1, x3, 0xee);
	x4 = _mm_shuffle_ps(x4, x4, 0x6c);
	x1 = _mm_shuffle_ps(x1, x3, 0x6c);
	STOREH(d + 0x20, x4);
	STOREH(d + 0x28, x0);
	STOREL(d + 0x30, x5);
	STOREH(d + 0x38, x1);
	STOREL(d + 0x40, x4);
	STOREH(d + 0x48, x0);
	STOREL(d + 0x50, x6);
	STOREL(d + 0x58, x1);
}

// Address: 0x0015A170
// Copies 24 triples of 16 byte vectors from `table` to `dest` (`stride` bytes apart); the vectors are picked by
// the byte indices (three per triple).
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

// Address: 0x0015A3A0
// Builds `count` quads of four vertices (8 floats each) from `source` (6 floats per vertex): the
// first two floats of a vertex, then the texture coordinates (u, v), then the other four. u advances
// by du per quad.
void __fastcall BuildQuads(float * dest, const float * source, float u, float v, int count, float du) {
	__m128 step = _mm_setr_ps(0.0f, 0.0f, du, 0.0f);
	__m128 x0 = UV(u, v), x1 = _mm_setzero_ps();
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	do {
		Vertex(d, s, x0, x1);
		Vertex(d + 0x20, s + 0x18, x0, x1);
		Vertex(d + 0x40, s + 0x30, x0, x1);
		Vertex(d + 0x60, s + 0x48, x0, x1);
		x0 = _mm_add_ps(x0, step);
		s += 0x60;
		d += 0x80;
	} while (--count);
}

// Address: 0x0015A430
// Like BuildQuads for quads given by two corners (12 floats): the other two vertices are built
// from them.
void __fastcall BuildCornerQuads(float * dest, const float * source, float u, float v, int count, float du) {
	__m128 step = _mm_setr_ps(0.0f, 0.0f, du, 0.0f);
	__m128 x0 = UV(u, v);
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	do {
		CornerQuad(d, s, x0);
		x0 = _mm_add_ps(x0, step);
		s += 0x30;
		d += 0x80;
	} while (--count);
}

// Address: 0x0015A4D0
// Like BuildQuads for triangles given by three vertices (18 floats): the fourth vertex repeats
// the third.
void __fastcall BuildTriangleQuads(float * dest, const float * source, float u, float v, int count, float du) {
	__m128 step = _mm_setr_ps(0.0f, 0.0f, du, 0.0f);
	__m128 x0 = UV(u, v), x1 = _mm_setzero_ps();
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	do {
		Vertex(d, s, x0, x1);
		Vertex(d + 0x20, s + 0x18, x0, x1);
		Vertex(d + 0x40, s + 0x30, x0, x1);
		STORE(d + 0x60, x0);
		STORE(d + 0x70, x1);
		x0 = _mm_add_ps(x0, step);
		s += 0x48;
		d += 0x80;
	} while (--count);
}

// Address: 0x0015A6A0
// One quad of BuildQuads.
void __fastcall BuildQuad(float * dest, const float * source, float u, float v) {
	__m128 x0 = UV(u, v), x1 = _mm_setzero_ps();
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	Vertex(d, s, x0, x1);
	Vertex(d + 0x20, s + 0x18, x0, x1);
	Vertex(d + 0x40, s + 0x30, x0, x1);
	Vertex(d + 0x60, s + 0x48, x0, x1);
}

// Address: 0x0015A720
// One quad of BuildCornerQuads.
void __fastcall BuildCornerQuad(float * dest, const float * source, float u, float v) {
	__m128 x0 = UV(u, v);
	CornerQuad((BYTE *)dest, (const BYTE *)source, x0);
}

// Address: 0x0015A7B0
// The first three vertices of BuildQuads for one quad (a triangle).
void __fastcall BuildTriangle(float * dest, const float * source, float u, float v) {
	__m128 x0 = UV(u, v), x1 = _mm_setzero_ps();
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	Vertex(d, s, x0, x1);
	Vertex(d + 0x20, s + 0x18, x0, x1);
	Vertex(d + 0x40, s + 0x30, x0, x1);
}

// Address: 0x0015A810
// One quad of BuildTriangleQuads (the third vertex given once, stored twice).
void __fastcall BuildTriangleQuad(float * dest, const float * source, float u, float v) {
	__m128 x0 = UV(u, v), x1 = _mm_setzero_ps();
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	Vertex(d, s, x0, x1);
	Vertex(d + 0x20, s + 0x18, x0, x1);
	Vertex(d + 0x40, s + 0x30, x0, x1);
	STORE(d + 0x60, x0);
	STORE(d + 0x70, x1);
}
