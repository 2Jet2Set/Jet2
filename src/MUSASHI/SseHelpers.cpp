/* JSRF Decompilation: MUSASHI/SseHelpers.cpp
MUSASHI, 0x00186950-0x00186B9E: the last object of the library, hand written SSE and x87 helpers
(the same kind as DeviceSetup.cpp and MMath.cpp: scalar SSE with fixed registers and no frame,
which this compiler cannot produce) followed by the exception frame helper. See
SseHelpers.hpp.

Evidence for the edges. The region lies after the C runtime (the last runtime function, the
unwinder thunk RtlUnwind, ends at 0x0018694F) and before the generated exception handler blocks
(0x00186BA0 is the first of them). The eight functions are called from
MGameGL (elementMul, ElementMulAdd, unpack3, unpack4 and ReciprocalEstimate from the light and material
setup, FloatPow for the specular power, TriangleNormal for triangle normals), so the run
0x00186950-0x00186AD0 belongs to the math library; 0x00186B80 is the compiler's __EH_prolog
(push -1, the old fs:[0], linking the new frame), emitted into the object that first used it.
unpack3 runs from 0x001869E0 to its
ret at 0x00186A2D.
*/

#include "SseHelpers.hpp"

// Address: 0x00186950
// Status: matching
// out = u * v, component by component.
__declspec(naked) D3DVECTOR * __fastcall elementMul(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	mulss xmm0, dword ptr [eax]
	mulss xmm1, dword ptr [eax+4]
	mulss xmm2, dword ptr [eax+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x00186990
// Status: matching
// out = a * b + c, component by component.
__declspec(naked) void __fastcall ElementMulAdd(float * out, float * a, float * b, float * c) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	mov edx, dword ptr [esp+8]
	mulss xmm0, dword ptr [eax]
	mulss xmm1, dword ptr [eax+4]
	mulss xmm2, dword ptr [eax+8]
	addss xmm0, dword ptr [edx]
	addss xmm1, dword ptr [edx+4]
	addss xmm2, dword ptr [edx+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 8
	ALIGN 16
}
}

// Address: 0x001869E0
// Status: matching
// out = (red, green, blue) of the packed colour, each divided by 255 (as the reciprocal estimate
// rcpss, multiplied).
__declspec(naked) void __fastcall unpack3(D3DVECTOR * out, UINT packed) {
__asm {
	mov eax, 0xFF
	cvtsi2ss xmm3, eax
	mov eax, edx
	sar eax, 0x10
	and eax, 0xFF
	cvtsi2ss xmm0, eax
	mov eax, edx
	sar eax, 8
	and edx, 0xFF
	and eax, 0xFF
	rcpss xmm3, xmm3
	cvtsi2ss xmm2, edx
	cvtsi2ss xmm1, eax
	mulss xmm0, xmm3
	mulss xmm1, xmm3
	mulss xmm2, xmm3
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret
	ALIGN 16
}
}

// Address: 0x00186A30
// Status: matching
// out = (red, green, blue, alpha) of the packed colour, each divided by 255 (rcpss).
__declspec(naked) void __fastcall unpack4(D3DVECTOR4 * out, UINT packed) {
__asm {
	mov eax, 0xFF
	cvtsi2ss xmm4, eax
	mov eax, edx
	shr eax, 0x18
	cvtsi2ss xmm3, eax
	mov eax, edx
	sar eax, 0x10
	and eax, 0xFF
	cvtsi2ss xmm0, eax
	mov eax, edx
	sar eax, 8
	and edx, 0xFF
	and eax, 0xFF
	rcpss xmm4, xmm4
	cvtsi2ss xmm2, edx
	cvtsi2ss xmm1, eax
	mulss xmm0, xmm4
	mulss xmm1, xmm4
	mulss xmm2, xmm4
	mulss xmm3, xmm4
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	movss dword ptr [ecx+12], xmm3
	ret
	ALIGN 16
}
}

// Address: 0x00186A90
// Status: matching
// The reciprocal estimate 1 / x (rcpss, about 12 bits), returned in st(0) through g_floatResults.
__declspec(naked) float __cdecl ReciprocalEstimate(float x) {
__asm {
	rcpss xmm0, dword ptr [esp+4]
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x00186AB0
// Status: matching
// x raised to the power exponent with the x87 instructions: 2 ^ (exponent * log2 x), split into
// the integer and fractional parts for f2xm1 and fscale.
__declspec(naked) float __cdecl FloatPow(float x, float exponent) {
__asm {
	fld dword ptr [esp+8]
	fld dword ptr [esp+4]
	fyl2x
	fld st(0)
	frndint
	fsubr st(1), st(0)
	fxch st(1)
	fchs
	f2xm1
	fld1
	faddp st(1), st(0)
	fscale
	fstp st(1)
	ret
	ALIGN 16
}
}

// Address: 0x00186AD0
// Status: matching
// The unit normal of the triangle (a, b, c): the cross product of (b - a) and (c - b), scaled by
// the reciprocal square root estimate rsqrtss of its squared length.
__declspec(naked) void __fastcall TriangleNormal(D3DVECTOR * out, const D3DVECTOR * a, const D3DVECTOR * b, const D3DVECTOR * c) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	mov eax, dword ptr [esp+8]
	movss xmm4, dword ptr [eax]
	movss xmm5, dword ptr [eax+4]
	movss xmm6, dword ptr [eax+8]
	subss xmm4, xmm0
	subss xmm5, xmm1
	subss xmm6, xmm2
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	movss xmm7, xmm1
	mulss xmm1, xmm6
	mulss xmm6, xmm0
	mulss xmm0, xmm5
	mulss xmm5, xmm2
	mulss xmm2, xmm4
	mulss xmm4, xmm7
	subss xmm1, xmm5
	subss xmm2, xmm6
	subss xmm0, xmm4
	movss xmm6, xmm0
	mulss xmm0, xmm0
	movss xmm4, xmm1
	mulss xmm1, xmm1
	movss xmm5, xmm2
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	rsqrtss xmm0, xmm0
	mulss xmm4, xmm0
	mulss xmm5, xmm0
	mulss xmm6, xmm0
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
	ret 8
	ALIGN 16
}
}

// Address: 0x00186B80
// Status: matching
// Layout: stand-in (the runtime's ehprolog object, written into a MUSASHI unit)
// The exception frame helper of the compiler (__EH_prolog): eax is the handler's address; links
// a frame of the form (-1, handler, old fs:[0]) into the thread's exception list and sets ebp
// to the frame. It returns to the caller through the handler address that it pushes last.
// The original ends this object with one int3 byte; ALIGN 16 emits a nop here.
extern "C" __declspec(naked) void _EH_prolog() {
__asm {
	push -1
	push eax
	mov eax, dword ptr fs:[0]
	push eax
	mov eax, dword ptr [esp+0xC]
	mov dword ptr fs:[0], esp
	mov dword ptr [esp+0xC], ebp
	lea ebp, [esp+0xC]
	push eax
	ret
	int 3
}
}
