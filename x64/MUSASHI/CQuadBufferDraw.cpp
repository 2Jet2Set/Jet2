/* x64 versions of the assembly in Jet2's MUSASHI/CQuadBufferDraw.cpp */

#include <stdint.h>
#include <string.h>
#include <xmmintrin.h>
#include "piii.h"
#include "MMatrix.hpp"  // SMMatrixExport and MGLSINCOS

typedef decltype(((SMMatrixExport *)0)->m_lplpCurrentMatrix) MeshMatrixSlot;

// p must be 16-byte aligned
static inline __m128 MeshLoad(const void * p) { return _mm_load_ps((const float *)p); }

static inline __m128 MeshSplat(const float * p) { return _mm_set1_ps(*p); }

// Transforms point v by the 4x4 matrix m. Add order matters for rounding.
static inline __m128 MeshPoint(const float * v, const BYTE * m) {
	__m128 x = _mm_mul_ps(MeshSplat(v), MeshLoad(m));
	__m128 y = _mm_mul_ps(MeshSplat(v + 1), MeshLoad(m + 0x10));
	__m128 z = _mm_mul_ps(MeshSplat(v + 2), MeshLoad(m + 0x20));
	x = _mm_add_ps(x, MeshLoad(m + 0x30));
	y = _mm_add_ps(y, z);
	return _mm_add_ps(x, y);
}

// Writes a quad's four vertices (0x18 bytes: position, colour, two words) from desc->block: scaled by scaleX and
// scaleY, turned by desc->angle, moved by desc->xyz times the current matrix. (angle >> 1) & 0x7FF8 is the byte
// offset into the sine table.
void __fastcall BuildQuadVertices(DWORD * dest, const QuadDesc * desc, const BYTE * memory) {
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
