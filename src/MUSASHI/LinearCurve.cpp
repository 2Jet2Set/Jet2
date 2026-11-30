/* JSRF Decompilation: MUSASHI/LinearCurve.cpp
MUSASHI, 0x0015F390-0x0015FA5F: the methods of the curve objects (the linear curve CLinearCurve,
the cubic curve CCubicCurve and its base CCubicCurveBase), then the vertical blank counter, the time
stamp counter and a comparison of interface ids. See CManagerFactory.hpp. The file keeps the name it
had when it began at 0x0015F3D0.

Evidence for the edges. Below: Release 0x0015F2A0 of the linear curve calls 0x0015F3C0, a call
forward, so the object that makes and frees the curves (CurveFactory.cpp) ends ahead of it;
0x0015F390, slot 3 of the linear curve, keeps the counter that 0x0015F3C0 counts down, and the
vtables 0x001E1798-0x001E1814 point into 0x0015F390-0x0015F9A0 without a gap. Above: the class
factory of the input wrapper begins at 0x0015FA60 (InputManagerFactory.cpp).

Compiler facts used for the curves. The classes have virtual functions in slot order, so the
vtables are emitted with the constructors and verified by match.py. The shared part of both kinds
(keys, scale, count) is a base without virtual functions: its constructor runs first and the
derived constructor stores the vtable pointer after it.
*/

#include "CManagerFactory.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The device whose vertical blank callback setVBlankCallback sets
#include <xtl.h>

extern UINT g_vblankCount;

// Address: 0x0015F390
// Status: matching
// Slot 3 of the linear curve: sets up the table of keys (the shared initializer) and counts the
// object.
HRESULT __stdcall CLinearCurve::Initialize(void * points, UINT stride, UINT count) {
	HRESULT hr = this->InitKeys(points, stride, count);
	if (hr >= 0) {
		g_linearCurveCount++;
	}
	return hr;
}

// Address: 0x0015F3C0
// Status: matching
// Counts the object off; Release calls it before it frees the curve.
void __stdcall CLinearCurve::DecrementCurveCount() {
	g_linearCurveCount--;
}

// Address: 0x0015F3D0
// Status: matching
// Makes segment `segment` the current one (if the table has it): its two end keys.
__declspec(naked) void __fastcall SetCurrentSegment(CurveKeys * keys, int segment) {
__asm {
	mov eax, dword ptr [ecx+4]
	cmp eax, edx
	jle done
	push ebx
	mov eax, dword ptr [ecx+0xC]
	mov ebx, dword ptr [ecx+8]
	imul edx, eax
	add ebx, edx
	add eax, ebx
	mov dword ptr [ecx+0x10], ebx
	mov dword ptr [ecx+0x14], eax
	pop ebx
done:
	ret
}
}

// Address: 0x0015F3F0
// Status: matching
// Linear interpolation of the current segment: out = key0 + (key1 - key0) * t, with the end keys
// returned without computing at t = 0 and t = 1.
__declspec(naked) void __fastcall InterpolateLinear(CurveKeys * keys, float * out, float t) {
__asm {
	mov eax, dword ptr [esp+4]
	cmp eax, 0
	je atstart
	cmp eax, 0x3f800000
	je atend
	movss xmm7, dword ptr [esp+4]
	mov eax, dword ptr [ecx+0x10]
	movaps xmm0, [eax]
	mov eax, dword ptr [ecx+0x14]
	movaps xmm1, [eax]
	shufps xmm7, xmm7, 0
	subps xmm1, xmm0
	mulps xmm1, xmm7
	addps xmm0, xmm1
	movaps [edx], xmm0
	ret 4
	ALIGN 16
atstart:
	mov eax, dword ptr [ecx+0x10]
	movaps xmm0, [eax]
	movaps [edx], xmm0
	ret 4
	ALIGN 16
atend:
	mov eax, dword ptr [ecx+0x14]
	movaps xmm0, [eax]
	movaps [edx], xmm0
	ret 4
	ALIGN 16
}
}

// Address: 0x0015F450
// Status: matching
// Slots 6 and 7: gives the curve its table of keys (the descriptor was made by the initializer).
void __stdcall CLinearCurve::ReplaceKeys(void * points, UINT stride, UINT count) {
	SetKeys(points, stride, count);
}

// Address: 0x0015F480
// Status: matching
// The index of the current segment.
UINT __stdcall CLinearCurve::GetSegment() {
	CurveKeys * keys = this->keys;
	return (UINT)(keys->key0 - keys->first) / keys->stride;
}

// Address: 0x0015F4A0
// Status: matching
void __stdcall CLinearCurve::SelectSegment(int segment) {
	SetCurrentSegment(this->keys, segment);
}

// Address: 0x0015F4C0
// Status: matching
// Interpolates inside the current segment.
void __stdcall CLinearCurve::InterpolateSegment(float * out, float t) {
	InterpolateLinear(this->keys, out, t);
}

// Copies the position of a key (its first three floats).
static inline void CopyKey(D3DVECTOR * out, const BYTE * key) {
	const D3DVECTOR * k = (const D3DVECTOR *)key;
	out->x = k->x;
	out->y = k->y;
	out->z = k->z;
}

// Address: 0x0015F4E0
// Status: matching
// The key copies go through the inline CopyKey (as the cubic curve calls its key routines);
// copied in place, VC7 assigns other registers to the t == 0 exit.
// Position on the whole curve for t in 0..1: the two ends are keys, in between the segment and
// the fraction come from t * scale.
void __stdcall CLinearCurve::GetPoint(D3DVECTOR * out, float t) {
	if (t != 0.0f) {
		if (t != 1.0f) {
			float position = t * this->scale;
			int segment = tint(position);
			SetCurrentSegment(this->keys, segment);
			InterpolateLinear(this->keys, (float *)out, position - segment);
		} else {
			CopyKey(out, this->keys->first + this->keys->stride * this->keys->last);
		}
	} else {
		CopyKey(out, this->keys->first);
	}
}

// Address: 0x0015F580
// Status: matching
HRESULT __stdcall CLinearCurve::QueryInterface(const IID * riid, void * * ppvObject) {
	if (!memcmp(riid, &g_iidLinearCurve, sizeof(IID)) || !memcmp(riid, &IID_IUnknown, sizeof(IID))) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = NULL;
	return E_NOINTERFACE;
}

// Address: 0x0015F5E0
// Status: matching
// The index of the current segment (the keys around it start one before it: key1 is its start).
UINT __stdcall CCubicCurveBase::GetSegment() {
	CurveKeys * keys = this->keys;
	return (UINT)(keys->key1 - keys->first) / keys->stride;
}

// Address: 0x0015F600
// Status: matching
// out = *src (16 bytes)
__declspec(naked) void __fastcall CopyVector16(float * out, const float * src) {
__asm {
	movaps xmm0, [edx]
	movaps [ecx], xmm0
	ret
}
}

// Address: 0x0015F610
// Status: matching
// out = the last key
__declspec(naked) void __fastcall CopyLastKey(float * out, CurveKeys * keys) {
__asm {
	mov eax, dword ptr [edx+4]
	imul eax, dword ptr [edx+0xC]
	mov edx, dword ptr [edx+8]
	add eax, edx
	movaps xmm0, [eax]
	movaps [ecx], xmm0
	ret
}
}

// Address: 0x0015F630
// Status: matching
// Makes segment `segment` the current one: the four keys around it, the first and the last
// segment repeating their end key.
__declspec(naked) void __fastcall SetCubicSegment(CurveKeys * keys, int segment) {
__asm {
	push ebx
	mov eax, dword ptr [ecx+4]
	test edx, edx
	je atstart
	dec eax
	cmp eax, edx
	je atend
	jl done
	mov eax, dword ptr [ecx+0xC]
	mov ebx, dword ptr [ecx+8]
	imul edx, eax
	add ebx, edx
	mov edx, ebx
	add edx, eax
	mov dword ptr [ecx+0x14], ebx
	mov dword ptr [ecx+0x18], edx
	sub ebx, eax
	add edx, eax
	mov dword ptr [ecx+0x10], ebx
	mov dword ptr [ecx+0x1C], edx
	pop ebx
	ret
atstart:
	mov eax, dword ptr [ecx+0xC]
	mov ebx, dword ptr [ecx+8]
	imul edx, eax
	add ebx, edx
	mov edx, ebx
	add edx, eax
	mov dword ptr [ecx+0x10], ebx
	mov dword ptr [ecx+0x14], ebx
	mov dword ptr [ecx+0x18], edx
	add edx, eax
	mov dword ptr [ecx+0x1C], edx
	pop ebx
	ret
	ALIGN 16
atend:
	mov eax, dword ptr [ecx+0xC]
	mov ebx, dword ptr [ecx+8]
	imul edx, eax
	add ebx, edx
	mov edx, ebx
	add edx, eax
	mov dword ptr [ecx+0x14], ebx
	mov dword ptr [ecx+0x18], edx
	mov dword ptr [ecx+0x1C], edx
	sub ebx, eax
	mov dword ptr [ecx+0x10], ebx
	pop ebx
	ret
	ALIGN 16
done:
	pop ebx
	ret
}
}

// Address: 0x0015F6B0
// Status: matching
// Cubic interpolation of the current segment: out = sum of the four keys, each times its weight
// from the table at the position 255 * t.
__declspec(naked) void __fastcall InterpolateCubic(CurveKeys * keys, float * out, float t) {
__asm {
	push ebx
	mov eax, 0xff
	cvtsi2ss xmm7, eax
	mulss xmm7, dword ptr [esp+8]
	cvttss2si eax, xmm7
	mov ebx, dword ptr [ecx]
	shl eax, 4
	movss xmm0, dword ptr [ebx+eax]
	movss xmm1, dword ptr [ebx+eax+4]
	movss xmm2, dword ptr [ebx+eax+8]
	movss xmm3, dword ptr [ebx+eax+0xC]
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0
	mov eax, dword ptr [ecx+0x10]
	mov ebx, dword ptr [ecx+0x14]
	movaps xmm4, [eax]
	movaps xmm5, [ebx]
	mov eax, dword ptr [ecx+0x18]
	mov ebx, dword ptr [ecx+0x1C]
	movaps xmm6, [eax]
	movaps xmm7, [ebx]
	prefetchnta [edx]
	mulps xmm4, xmm0
	mulps xmm5, xmm1
	mulps xmm6, xmm2
	mulps xmm7, xmm3
	addps xmm4, xmm5
	addps xmm6, xmm7
	addps xmm4, xmm6
	movaps [edx], xmm4
	pop ebx
	ret 4
	ALIGN 16
}
}

// Address: 0x0015F730
// Status: matching
void __stdcall CCubicCurveBase::SelectSegment(int segment) {
	SetCubicSegment(this->keys, segment);
}

// Address: 0x0015F750
// Status: matching
void __stdcall CCubicCurveBase::InterpolateSegment(float * out, float t) {
	InterpolateCubic(this->keys, out, t);
}

// Address: 0x0015F770
// Status: matching
// The cubic counterpart of the linear curve's slot 8. At t = 0 the original hands the descriptor itself
// (not its first key) to the 16 byte copy.
void __stdcall CCubicCurve::GetPoint(D3DVECTOR * out, float t) {
	if (t != 0.0f) {
		if (t != 1.0f) {
			float position = t * this->scale;
			int segment = tint(position);
			SetCubicSegment(this->keys, segment);
			InterpolateCubic(this->keys, (float *)out, position - segment);
		} else {
			CopyLastKey((float *)out, this->keys);
		}
	} else {
		CopyVector16((float *)out, (const float *)this->keys);
	}
}

// Address: 0x0015F800
// Status: matching
HRESULT __stdcall CCubicCurve::QueryInterface(const IID * riid, void * * ppvObject) {
	if (!memcmp(riid, &g_iidCubicCurve, sizeof(IID)) || !memcmp(riid, &IID_IUnknown, sizeof(IID))) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = NULL;
	return E_NOINTERFACE;
}

// Address: 0x0015F860
// Status: matching
// Slot 3 of the cubic curve: the shared initializer, then the weights. The first object makes the
// table (4096 bytes, 256 sets of the weights of the cubic through the points at -1, 0, 1, 2 for
// the parameter i / 256, computed through the scratch float g_weightScratch: the bits of 1 + i / 256
// are built from the integer); the others share it.
HRESULT __stdcall CCubicCurve::Initialize(void * points, UINT stride, UINT count) {
	HRESULT hr = this->InitKeys(points, stride, count);
	if (hr < 0) {
		return hr;
	}
	if (g_cubicCurveCount == 0) {
		float (*weights)[4] = (float (*)[4])VirtualAlloc(NULL, 0x1000, 0x3000, 4);
		if (weights != NULL) {
			memset(weights, 0, 0x1000);
		}
		g_cubicWeights = (float *)weights;
		if (weights != NULL) {
			float (*w)[4] = weights;
			for (UINT i = 0; i < 256; w++, i++) {
				*(DWORD *)&g_weightScratch = (i | 0x7F00) << 15;
				g_weightScratch = g_weightScratch - 1.0f;
				float a = g_weightScratch - 1.0f;
				float b = g_weightScratch - 2.0f;
				float c = g_weightScratch + 1.0f;
				float w0 = -(g_weightScratch * b * a);
				(*w)[0] = w0 * 0.16666667f;
				(*w)[1] = c * b * a * 0.5f;
				float w2 = -(g_weightScratch * c * b);
				(*w)[2] = w2 * 0.5f;
				(*w)[3] = g_weightScratch * c * a * 0.16666667f;
			}
		} else {
			return E_OUTOFMEMORY;
		}
	}
	this->keys->weights = g_cubicWeights;
	g_cubicCurveCount++;
	return S_OK;
}

// Address: 0x0015F9A0
// Status: matching
// Called by the destructor of the cubic curve: the last one frees the shared weights.
void __stdcall CCubicCurve::ReleaseWeights() {
	if (--g_cubicCurveCount == 0 && g_cubicWeights != NULL) {
		VirtualFree(g_cubicWeights, 0, 0x8000);
		g_cubicWeights = NULL;
	}
}

// Address: 0x0015F9D0
// Status: matching
// The default vertical blank callback: counts the blanks.
void __stdcall incrementFrameCount() {
	g_vblankCount++;
}

// Address: 0x0015F9E0
// Status: matching
// 0 selects the counting callback, -1 removes the callback.
void __stdcall setVBlankCallback(D3DVBLANKCALLBACK callback) {
	if (callback == NULL) {
		callback = (D3DVBLANKCALLBACK)incrementFrameCount;
	} else if (callback == (D3DVBLANKCALLBACK)-1) {
		callback = NULL;
	}
	D3DDevice_SetVerticalBlankCallback(callback);
}

// Address: 0x0015FA10
// Status: matching
UINT __cdecl getVblankCount() {
	return g_vblankCount;
}

// Address: 0x0015FA20
// Status: matching
// Assembly: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
__declspec(naked) ULONGLONG __cdecl rdtsc() {
__asm {
	rdtsc
	ret
	ALIGN 16
}
}

// Address: 0x0015FA30
// Status: matching
BOOL __cdecl IsSameIID(const IID * a, const IID * b) {
	if (a == b) {
		return TRUE;
	}
	return memcmp(a, b, sizeof(IID)) == 0;
}

// The interface ids of the two curves, behind their vtables.
// Address: 0x001E1804
const IID g_iidCubicCurve = { 0xc0399bc9, 0x594e, 0x4d5d, { 0xa8, 0x31, 0xf8, 0x9f, 0x9d, 0xee, 0x3a, 0x95 } };

// Address: 0x001E1814
const IID g_iidLinearCurve = { 0x7a333cdb, 0x8a29, 0x4b21, { 0xa3, 0x7f, 0x75, 0x3, 0x10, 0x83, 0x88, 0x3 } };

// The counts and the shared weights of the curves, and the vertical blank count.
// Address: 0x00265154
int g_linearCurveCount = {0};

// Address: 0x00265158
// Layout: stand-in (sixteen bytes of the original's .bss that no code reads, between two words of this object)
int g_curveScratch_MAYBE[4] = {0};

// Address: 0x00265168
int g_cubicCurveCount = {0};

// Address: 0x0026516C
float * g_cubicWeights = {0};

// Address: 0x00265170
float g_weightScratch = {0};

// Address: 0x00265174
UINT g_vblankCount = {0};
