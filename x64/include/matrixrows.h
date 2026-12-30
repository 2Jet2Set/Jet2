// The rows of the matrix on top of MUSASHI's stack, for x64/MUSASHI/MatrixStack.cpp and MMatrix.cpp. Keep the
// floating-point operations in the assembly's order.
#pragma once
#include <xmmintrin.h>
#include "piii.h"

static inline float * CurrentMatrix() { return *g_lplpCurrentMatrix; }
static inline __m128 Row(const float * m, int row) { return _mm_loadu_ps(m + row * 4); }
static inline void SetRow(float * m, int row, __m128 v) { _mm_storeu_ps(m + row * 4, v); }
static inline __m128 Splat(float f) { return _mm_set1_ps(f); }

static inline void SetIdentityRotation(float * m) {
	m[0] = 1.0f; m[1] = 0.0f; m[2] = 0.0f; m[3] = 0.0f;
	m[4] = 0.0f; m[5] = 1.0f; m[6] = 0.0f; m[7] = 0.0f;
	m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
}

static inline void StoreVector(D3DVECTOR * out, __m128 v) {
	_mm_store_ss(&out->x, v);
	_mm_store_ss(&out->y, _mm_shuffle_ps(v, v, 0x55));
	_mm_store_ss(&out->z, _mm_shuffle_ps(v, v, 0xaa));
}
