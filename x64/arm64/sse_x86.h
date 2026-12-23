// On x86 converting NaN or an out-of-range float to int gives 0x80000000. ARM saturates or gives 0. The game depends
// on x86's result for angles and table indexes. Include after <sse2neon.h>.
#pragma once
#include <math.h>
static inline int jet2_cvtss_si32(__m128 a) {
	float f = vgetq_lane_f32(vreinterpretq_f32_m128(a), 0);
	if (!(f >= -2147483648.0f && f < 2147483648.0f)) return (int)0x80000000;
	return (int)lrintf(f);   // current rounding mode, like cvtss2si
}
static inline int jet2_cvttss_si32(__m128 a) {
	float f = vgetq_lane_f32(vreinterpretq_f32_m128(a), 0);
	if (!(f >= -2147483648.0f && f < 2147483648.0f)) return (int)0x80000000;
	return (int)f;
}
#undef _mm_cvtss_si32
#undef _mm_cvt_ss2si
#undef _mm_cvttss_si32
#undef _mm_cvtt_ss2si
#define _mm_cvtss_si32 jet2_cvtss_si32
#define _mm_cvt_ss2si jet2_cvtss_si32
#define _mm_cvttss_si32 jet2_cvttss_si32
#define _mm_cvtt_ss2si jet2_cvttss_si32
