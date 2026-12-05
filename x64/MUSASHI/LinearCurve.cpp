/* x64 versions of the functions of Jet2's MUSASHI/LinearCurve.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp).
The 16-byte moves are unaligned ones: the same where the original's are aligned. */
#include <intrin.h>

// Address: 0x0015F3D0
// Makes segment `segment` the current one (if the table has it): its two end keys.
void __fastcall SetCurrentSegment(CurveKeys * keys, int segment) {
	if (keys->last > segment) {
		BYTE * key = keys->first + (INT_PTR)segment * keys->stride;
		keys->key0 = key;
		keys->key1 = key + keys->stride;
	}
}

// Address: 0x0015F3F0
// Linear interpolation of the current segment: out = key0 + (key1 - key0) * t, with the end keys
// returned without computing at t = 0 and t = 1.
void __fastcall InterpolateLinear(CurveKeys * keys, float * out, float t) {
	DWORD bits = *(DWORD *)&t;
	if (bits == 0) {
		_mm_storeu_ps(out, _mm_loadu_ps((float *)keys->key0));
	} else if (bits == 0x3f800000) {
		_mm_storeu_ps(out, _mm_loadu_ps((float *)keys->key1));
	} else {
		__m128 a = _mm_loadu_ps((float *)keys->key0);
		__m128 b = _mm_loadu_ps((float *)keys->key1);
		_mm_storeu_ps(out, _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(t))));
	}
}

// Address: 0x0015F600
// out = *src (16 bytes)
void __fastcall CopyVector16(float * out, const float * src) {
	_mm_storeu_ps(out, _mm_loadu_ps(src));
}

// Address: 0x0015F610
// out = the last key
void __fastcall CopyLastKey(float * out, CurveKeys * keys) {
	_mm_storeu_ps(out, _mm_loadu_ps((float *)(keys->first + (INT_PTR)(keys->last * (int)keys->stride))));
}

// Address: 0x0015F630
// Makes segment `segment` the current one: the four keys around it, the first and the last
// segment repeating their end key.
void __fastcall SetCubicSegment(CurveKeys * keys, int segment) {
	int lastSegment = keys->last - 1;
	INT_PTR stride = keys->stride;
	BYTE * key = keys->first + segment * stride;
	if (segment == 0) {
		keys->key0 = key;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride * 2;
	} else if (segment == lastSegment) {
		keys->key0 = key - stride;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride;
	} else if (segment < lastSegment) {
		keys->key0 = key - stride;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride * 2;
	}
}

// Address: 0x0015F6B0
// Cubic interpolation of the current segment: out = sum of the four keys, each times its weight
// from the table at the position 255 * t.
void __fastcall InterpolateCubic(CurveKeys * keys, float * out, float t) {
	int i = _mm_cvtt_ss2si(_mm_set_ss(255.0f * t));
	const float * w = keys->weights + i * 4;
	__m128 r = _mm_add_ps(
		_mm_add_ps(_mm_mul_ps(_mm_loadu_ps((float *)keys->key0), _mm_set1_ps(w[0])),
		           _mm_mul_ps(_mm_loadu_ps((float *)keys->key1), _mm_set1_ps(w[1]))),
		_mm_add_ps(_mm_mul_ps(_mm_loadu_ps((float *)keys->key2), _mm_set1_ps(w[2])),
		           _mm_mul_ps(_mm_loadu_ps((float *)keys->key3), _mm_set1_ps(w[3]))));
	_mm_storeu_ps(out, r);
}

// Address: 0x0015FA20
ULONGLONG __cdecl rdtsc() {
	return __rdtsc();
}
