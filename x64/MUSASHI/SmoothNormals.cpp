/* x64 versions of the functions of Jet2's MUSASHI/SmoothNormals.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp). */
#include <intrin.h>

// Address: 0x0015F0F0
// Sets up the key descriptor for `count` keys at `points` (16 byte aligned, at least 4 keys): stores the SSE
// control register and refuses (0x8000FFFF) when exception bits 13-14 are set.
HRESULT __stdcall CurveBase::InitKeys(void * points, UINT stride, UINT count) {
	g_mxcsr = _mm_getcsr();
	if (g_mxcsr & 0x6000) {
		return 0x8000FFFF;
	}
	if (points != NULL && (stride & 3) == 0 && ((UINT_PTR)points & 0xF) == 0) {
		if (count >= 4) {
			this->keys = (CurveKeys *)(((UINT_PTR)this + 0x1F) & ~(UINT_PTR)0x1F);
			memset(this->keys, 0, sizeof(CurveKeys));
			this->keys->weights = NULL;
			this->keys->last = count - 1;
			this->keys->first = (BYTE *)points;
			this->keys->stride = stride;
			this->scale = (float)(UINT)this->keys->last;
			return 0;
		}
		return 0x80070057;
	}
	return 0x80070057;
}
