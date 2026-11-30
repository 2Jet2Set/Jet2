/* JSRF Decompilation: MUSASHI/MMath.cpp
Smilebit's MUSASHI math library: the random number generator, vector arithmetic in SSE
assembly, the 4096-entry sine/cosine table indexed by 16-bit angles (the 0x10000 = full circle
unit of the game) and a few scalar helpers. Object 0x0014C2A0-0x0014CDAF.

Like MMatrix, the vector routines are hand-written assembly (hence __asm and
__declspec(naked): the register use and the early `ret N` are the author's); the ones that
look like plain C (SeedRandom, Random, Sin, Cos, the table and library setup) are C++.
Every asm routine ends in `ALIGN 16`: the original pads each of them with the assembler's
`jmp`/`lea` alignment filler rather than int3, which match.py would otherwise report as
foreign code after the function.

Evidence for the edges. SeedRandom (0x0014C2A0) is the first user of g_dwRandom, which in
.data follows the four geometry constants of CollisionPlane (0x0022E57C-0x0022E588); the .rdata
constants 0x001E0E9C-0x001E0EC4 (1/65536, the three radian-to-angle factors and the table
snapping epsilons) are all read only here, and the bss block 0x00264BA4-0x00264BD7 (the table
pointer, the export block, the result floats) all belongs to this object. The object ends with
Hypot; CMGameGL's constructor follows at 0x0014CDB0 and starts the graphics object
(vtable 0x001E0F00 stored by that constructor).

Results of the float-returning functions pass through the g_floatResults scratch floats
(store, then fld) as in the original.
*/

#include <xtl.h>
#include "MMatrix.hpp"
#include "MMath.hpp"

// [.rdata]
// Address: 0x001E0E9C
const float g_inv65536 = 1.5259022e-05f;
// Address: 0x001E0EA0
const float g_radToU16Angle1 = 10430.378f;
// Address: 0x001E0EA4
const float g_radToU16Angle2 = 10430.378f;
// Address: 0x001E0EA8
const float g_radToU16Angle3 = 10430.378f;
// Address: 0x001E0EAC
const float g_snapNegOneLow = -1.0000001f;
// Address: 0x001E0EB0
const float g_snapNegOneHigh = -0.9999999f;
// Address: 0x001E0EB4
const float g_snapOneLow = 0.9999999f;
// Address: 0x001E0EB8
const float g_snapOneHigh = 1.0000001f;
// Address: 0x001E0EBC
const float epsilon_neg = -1.1920929e-07f;
// Address: 0x001E0EC0
const float epsilon_pos = 1.1920929e-07f;
// Address: 0x001E0EC4
const float g_degreesToAngle = 182.04445f;
// Address: 0x001E0EC8
extern const float g_angleScaleAndHalf_MAYBE[2] = { 182.04445f, 0.5f };

extern unsigned int g_dwRandom;

extern __declspec(align(16)) D3DVECTOR4 g_zeroAndOneVectors[2];
#define g_oneVector (g_zeroAndOneVectors + 1)
// Address: 0x0022E590
__declspec(align(16)) D3DVECTOR4 g_zeroAndOneVectors[2] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };

extern D3DVECTOR4* g_lpMMatrix1Vector;
// Address: 0x0022E5B0
D3DVECTOR4* g_lpMMatrix1Vector = (D3DVECTOR4 *)g_oneVector;


// Address: 0x0022E5C0
__declspec(align(16)) float g_identityFloats[16] = {
	1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
	0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f
};

extern __declspec(align(16)) float g_identityFloats[16];
extern float g_identityFloats[16];
// Address: 0x0022E600
float** g_lpMMatrixLookAt = (float* *)&g_identityFloats;

// Address: 0x0022E604
float g_one_MAYBE = 1.0f;

// [.bss]
// Address: 0x00264BA4
MGLSINCOS * s_lpSinCosTable = 0;
// Address: 0x00264BA8
unsigned int g_dwMMathVersion = 0;
// Address: 0x00264BAC
MGLSINCOS * g_lpSinCosTable = 0;
// Address: 0x00264BB0
unsigned int g_scratchStateCopy_MAYBE = 0;
// Address: 0x00264BB4
float g_floatResults[8] = { 0 };
// Address: 0x00264BD4
unsigned int g_scratchState_MAYBE = 0;

// Address: 0x0014C2A0
// Status: matching
void __cdecl SeedRandom(unsigned int seed) {
	g_dwRandom = seed;
}

// Address: 0x0014C2B0
// Status: matching
// A linear congruential generator: steps the state forward and returns a value on [0, 2^15).
// Assembly like FRandom: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
__declspec(naked) unsigned int __cdecl Random() {
__asm {
	mov eax, dword ptr [g_dwRandom]
	imul eax, eax, 0x55
	add eax, 0x7f
	mov dword ptr [g_dwRandom], eax
	and eax, 0x7fff
	ret
	ALIGN 16
}
}

// Address: 0x0014C2D0
// Status: matching
__declspec(naked) float __cdecl FRandom() {
__asm {
	mov eax, dword ptr [g_dwRandom]
	imul eax, eax, 0x55
	add eax, 0x7f
	mov dword ptr [g_dwRandom], eax
	and eax, 0xffff
	mov dword ptr [g_floatResults], eax
	fild dword ptr [g_floatResults]
	fmul dword ptr [g_inv65536]
	ret
	ALIGN 16
}
}

// Address: 0x0014C300
// Status: matching
__declspec(naked) void __fastcall vSum(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	addss xmm0, dword ptr [eax]
	addss xmm1, dword ptr [eax+4]
	addss xmm2, dword ptr [eax+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C340
// Status: matching
__declspec(naked) void __fastcall vAdd(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	addss xmm0, dword ptr [edx]
	addss xmm1, dword ptr [edx+4]
	addss xmm2, dword ptr [edx+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret
	ALIGN 16
}
}

// Address: 0x0014C370
// Status: matching
__declspec(naked) void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a) {
__asm {
	movss xmm7, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	mulss xmm0, xmm7
	mulss xmm1, xmm7
	mulss xmm2, xmm7
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C3B0
// Status: matching
__declspec(naked) void __fastcall vVecProd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss xmm4, dword ptr [eax]
	movss xmm5, dword ptr [eax+4]
	movss xmm6, dword ptr [eax+8]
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
	movss dword ptr [ecx], xmm1
	movss dword ptr [ecx+4], xmm2
	movss dword ptr [ecx+8], xmm0
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C410
// Status: matching
__declspec(naked) void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss xmm4, xmm0
	mulss xmm0, xmm0
	movss xmm5, xmm1
	mulss xmm1, xmm1
	movss xmm6, xmm2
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
	ret
	ALIGN 16
}
}

// Address: 0x0014C460
// Status: matching
__declspec(naked) float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss xmm4, xmm0
	mulss xmm0, xmm0
	movss xmm5, xmm1
	mulss xmm1, xmm1
	movss xmm6, xmm2
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	sqrtss xmm1, xmm0
	rsqrtss xmm0, xmm0
	movss dword ptr [g_floatResults], xmm1
	mulss xmm4, xmm0
	mulss xmm5, xmm0
	mulss xmm6, xmm0
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C4C0
// Status: matching
__declspec(naked) void __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	subss xmm0, dword ptr [eax]
	subss xmm1, dword ptr [eax+4]
	subss xmm2, dword ptr [eax+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C500
// Status: matching
__declspec(naked) void __fastcall vSub(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret
	ALIGN 16
}
}

// Address: 0x0014C530
// Status: matching
__declspec(naked) float __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	sqrtss xmm0, xmm0
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C580
// Status: matching
__declspec(naked) float __fastcall vDistSquared(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C5C0
// Status: matching
__declspec(naked) void __fastcall vMultNorm(D3DVECTOR * out, D3DVECTOR * v, float a) {
__asm {
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss xmm3, dword ptr [esp+4]
	movss xmm4, xmm0
	mulss xmm0, xmm0
	movss xmm5, xmm1
	mulss xmm1, xmm1
	movss xmm6, xmm2
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	rsqrtss xmm0, xmm0
	mulss xmm0, xmm3
	mulss xmm4, xmm0
	mulss xmm5, xmm0
	mulss xmm6, xmm0
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C620
// Status: matching
__declspec(naked) float __fastcall Sin(int x) {
__asm {
	mov eax, dword ptr [s_lpSinCosTable]
	and ecx, 0xffff
	sar ecx, 4
	fld dword ptr [eax+ecx*8]
	ret
	ALIGN 16
}
}

// Address: 0x0014C640
// Status: matching
__declspec(naked) float __fastcall Cos(int x) {
__asm {
	mov eax, dword ptr [s_lpSinCosTable]
	and ecx, 0xffff
	sar ecx, 4
	fld dword ptr [eax+ecx*8+4]
	ret
	ALIGN 16
}
}

// Address: 0x0014C660
// Status: matching
__declspec(naked) float __fastcall Tan(int x) {
__asm {
	mov eax, dword ptr [s_lpSinCosTable]
	and ecx, 0xffff
	sar ecx, 4
	movss xmm0, dword ptr [eax+ecx*8]
	rcpss xmm1, dword ptr [eax+ecx*8+4]
	mulss xmm0, xmm1
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C690
// Status: matching
__declspec(naked) int __cdecl rint(float x) {
__asm {
	cvtss2si eax, dword ptr [esp+4]
	ret
	ALIGN 16
}
}

// Address: 0x0014C6A0
// Status: matching
__declspec(naked) int __cdecl tint(float x) {
__asm {
	cvttss2si eax, dword ptr [esp+4]
	ret
	ALIGN 16
}
}

// Address: 0x0014C6B0
// Status: matching
__declspec(naked) float __fastcall vNorm(D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	sqrtss xmm0, xmm0
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C6F0
// Status: matching
__declspec(naked) float __fastcall vNormSquared(D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C730
// Status: matching
__declspec(naked) void __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a) {
__asm {
	movss xmm7, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	mulss xmm0, xmm7
	mulss xmm1, xmm7
	mulss xmm2, xmm7
	addss xmm0, dword ptr [ecx]
	addss xmm1, dword ptr [ecx+4]
	addss xmm2, dword ptr [ecx+8]
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C770
// Status: matching
__declspec(naked) int __cdecl ACos(float x) {
__asm {
	fld dword ptr [esp+4]
	fld1
	fld st(1)
	fmul st(0), st(0)
	fsubp st(1), st(0)
	fsqrt
	fpatan
	fmul dword ptr [g_radToU16Angle1]
	fistp dword ptr [g_floatResults]
	mov eax, dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C7A0
// Status: matching
__declspec(naked) int __cdecl ASin(float x) {
__asm {
	fld dword ptr [esp+4]
	fld1
	fld st(1)
	fmul st(0), st(0)
	fsubp st(1), st(0)
	fsqrt
	fxch st(1)
	fpatan
	fmul dword ptr [g_radToU16Angle2]
	fistp dword ptr [g_floatResults]
	mov eax, dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C7D0
// Status: matching
__declspec(naked) int __cdecl ATan(float x, float y) {
__asm {
	fld dword ptr [esp+4]
	fld dword ptr [esp+8]
	fpatan
	fmul dword ptr [g_radToU16Angle3]
	fistp dword ptr [g_floatResults]
	mov eax, dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C7F0
// Status: matching
__declspec(naked) float __cdecl FAbs(float x) {
__asm {
	fld dword ptr [esp+4]
	fabs
	ret
	ALIGN 16
}
}

// Address: 0x0014C800
// Status: matching
__declspec(naked) float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	fld dword ptr [ecx]
	fmul dword ptr [edx]
	fld dword ptr [ecx+4]
	fmul dword ptr [edx+4]
	fld dword ptr [ecx+8]
	fmul dword ptr [edx+8]
	fxch st(2)
	faddp st(1), st(0)
	faddp st(1), st(0)
	ret
	ALIGN 16
}
}

// Address: 0x0014C820
// Status: matching
__declspec(naked) float __cdecl FSqrt(float x) {
__asm {
	sqrtss xmm0, dword ptr [esp+4]
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014C840
// Status: matching
__declspec(naked) int __fastcall max(int x, int y) {
__asm {
	mov eax, edx
	cmp ecx, edx
	cmovg eax, ecx
	ret
	ALIGN 16
}
}

// Address: 0x0014C850
// Status: matching
__declspec(naked) float __cdecl fmax(float x, float y) {
__asm {
	fld dword ptr [esp+4]
	fld dword ptr [esp+8]
	fcom st(1)
	xor eax, eax
	fnstsw ax
	test ah, 1
	fcmovne st(0), st(1)
	fxch st(1)
	fstp st(0)
	ret
	ALIGN 16
}
}

// Address: 0x0014C870
// Status: matching
__declspec(naked) float __cdecl fmin(float x, float y) {
__asm {
	fld dword ptr [esp+4]
	fld dword ptr [esp+8]
	fcom st(1)
	xor eax, eax
	fnstsw ax
	test ah, 1
	fcmove st(0), st(1)
	fxch st(1)
	fstp st(0)
	ret
	ALIGN 16
}
}

// Address: 0x0014C890
// Status: matching
// It subtracts x from y, scales the difference by z and adds x back afterwards. Assembly like
// vSubScaleAdd: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
__declspec(naked) float __cdecl sub_scale_add(float x, float y, float z) {
__asm {
	fld dword ptr [esp+8]
	fsub dword ptr [esp+4]
	fmul dword ptr [esp+0xc]
	fadd dword ptr [esp+4]
	ret
	ALIGN 16
}
}

// Address: 0x0014C8B0
// Status: matching
__declspec(naked) void __fastcall vSubScaleAdd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v, float a) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm7, dword ptr [esp+8]
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	movss xmm4, dword ptr [edx]
	movss xmm5, dword ptr [edx+4]
	movss xmm6, dword ptr [edx+8]
	subss xmm0, xmm4
	subss xmm1, xmm5
	subss xmm2, xmm6
	mulss xmm0, xmm7
	mulss xmm1, xmm7
	mulss xmm2, xmm7
	addss xmm0, xmm4
	addss xmm1, xmm5
	addss xmm2, xmm6
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 8
	ALIGN 16
}
}

// Address: 0x0014C910
// Status: matching
// Fills the table with sin and cos of every 16th 16-bit angle (4096 entries of 8 bytes). Values
// within 1.2e-7 of 0, 1 or -1 are snapped to exactly those. The two loads in the asm block
// (eax from pi, ecx from the saved edi slot) are dead but pinned by the bytes: the compiler
// then keeps the loop counters in esi and edx, as in the original.
int __cdecl InitializeSinCos() {
	MGLSINCOS * table = (MGLSINCOS *)VirtualAlloc(0, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (table != 0) {
		MGLSINCOS * entry = table;
		float pi = 0.0f;
		__asm fldpi
		__asm fstp pi
		unsigned int angle = 0;
		do {
			float s = 0.0f;
			float c = 0.0f;
			float a = (float)angle * pi * 3.0517578e-05f;
			__asm {
				fld a
				fsincos
				mov eax, pi
				mov ecx, dword ptr [esp+4]
				fstp c
				fstp s
			}
			if (s < epsilon_pos && s > epsilon_neg) {
				s = 0.0f;
			} else if (s < g_snapOneHigh && s > g_snapOneLow) {
				s = 1.0f;
			} else if (s < g_snapNegOneHigh && s > g_snapNegOneLow) {
				s = -1.0f;
			}
			entry->sin = s;
			if (c < epsilon_pos && c > epsilon_neg) {
				c = 0.0f;
			} else if (c < g_snapOneHigh && c > g_snapOneLow) {
				c = 1.0f;
			} else if (c < g_snapNegOneHigh && c > g_snapNegOneLow) {
				c = -1.0f;
			}
			entry->cos = c;
			entry++;
			angle += 0x10;
		} while (angle < 0x10000);
		s_lpSinCosTable = table;
		return 0;
	}
	return E_OUTOFMEMORY;
}

// Address: 0x0014CAA0
// Status: matching
// Initializes the trigonometric table and clears the exported scratch results.
// Clearing the scratch-state word before the array keeps the rep-stos count
// load ahead of the zero-register initialization, as in the original.
int __cdecl MMath_Initialize() {
	int ret = InitializeSinCos();
	if (ret >= 0) {
		g_scratchState_MAYBE = 0;
		for (int i = 0; i < 8; i++) {
			g_floatResults[i] = 0.0f;
		}
		return 0;
	}
	return ret;
}

// Address: 0x0014CAD0
// Status: matching
void __cdecl UninitializeSinCos() {
	VirtualFree(s_lpSinCosTable, 0, MEM_RELEASE);
	s_lpSinCosTable = 0;
}

// Address: 0x0014CAF0
// Status: matching
unsigned int * __stdcall MMath_ExportLibrary() {
	g_lpSinCosTable = s_lpSinCosTable;
	g_dwMMathVersion = 0x200;
	g_scratchStateCopy_MAYBE = g_scratchState_MAYBE;
	return &g_dwMMathVersion;
}

// Address: 0x0014CB20
// Status: matching
unsigned int __stdcall MMath_ImportLibrary(SMMathExport * lib) {
	if (*((WORD *)&lib->version + 1) == 0) {
		if (lib->version.m_cVersionMajor == 2) {
			if (lib->m_lpSinCosTable != 0) {
				s_lpSinCosTable = lib->m_lpSinCosTable;
				return S_OK;
			} else return 0x80070057;
		} else return E_FAIL;
	} else return E_UNEXPECTED;
}

// Address: 0x0014CB60
// Status: matching
__declspec(naked) float __fastcall DistanceXZ(float * u, float * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	addss xmm0, xmm1
	sqrtss xmm0, xmm0
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014CBA0
// Status: matching
__declspec(naked) float __fastcall DistanceSquaredXZ(D3DVECTOR * u, D3DVECTOR * v) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	addss xmm0, xmm1
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014CBD0
// Status: matching
__declspec(naked) int __fastcall LerpColour(int a, int b, float t) {
__asm {
	push ebx
	push esi
	push edi
	mov eax, ecx
	mov ebx, eax
	mov ecx, eax
	mov esi, edx
	mov edi, edx
	and eax, 0xff0000
	and ebx, 0xff00
	and ecx, 0xff
	and edx, 0xff0000
	and esi, 0xff00
	and edi, 0xff
	sub edx, eax
	sub esi, ebx
	sub edi, ecx
	movss xmm3, dword ptr [esp+0x10]
	cvtsi2ss xmm0, edx
	cvtsi2ss xmm1, esi
	cvtsi2ss xmm2, edi
	mulss xmm0, xmm3
	mulss xmm1, xmm3
	mulss xmm2, xmm3
	cvtss2si edx, xmm0
	cvtss2si esi, xmm1
	cvtss2si edi, xmm2
	add eax, edx
	add ebx, esi
	add ecx, edi
	and eax, 0xff0000
	and ebx, 0xff00
	and ecx, 0xff
	or eax, ebx
	or eax, ecx
	pop edi
	pop esi
	pop ebx
	ret 4
	ALIGN 16
}
}

// Address: 0x0014CC60
// Status: matching
__declspec(naked) int __fastcall clamp(int x, int min, int max) {
__asm {
	mov eax, dword ptr [esp+4]
	cmp eax, ecx
	cmovg eax, ecx
	cmp eax, edx
	cmovl eax, edx
	ret 4
	ALIGN 16
}
}

// Address: 0x0014CC80
// Status: matching
__declspec(naked) int __fastcall ClampUnsigned(int x, int y, int z) {
__asm {
	mov eax, dword ptr [esp+4]
	cmp eax, ecx
	cmova eax, ecx
	cmp eax, edx
	cmovb eax, edx
	ret 4
	ALIGN 16
}
}

// Address: 0x0014CCA0
// Status: matching
__declspec(naked) float __cdecl FSat(float x, float min, float max) {
__asm {
	movss xmm0, dword ptr [esp+4]
	maxss xmm0, dword ptr [esp+8]
	minss xmm0, dword ptr [esp+0xc]
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}

// Address: 0x0014CCD0
// Status: matching
__declspec(naked) int __cdecl DegreesToAngle(float degrees) {
__asm {
	movss xmm0, dword ptr [esp+4]
	mulss xmm0, dword ptr [g_degreesToAngle]
	cvtss2si eax, xmm0
	ret
	ALIGN 16
}
}

// Address: 0x0014CCF0
// Status: matching
__declspec(naked) void __fastcall RotateVectorY(float * out, float * v, int angle) {
__asm {
	mov eax, dword ptr [esp+4]
	sar eax, 1
	and eax, 0x7ff8
	add eax, dword ptr [s_lpSinCosTable]
	movss xmm0, dword ptr [edx+8]
	mulss xmm0, dword ptr [eax]
	movss xmm3, dword ptr [edx]
	mulss xmm3, dword ptr [eax+4]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	mulss xmm2, dword ptr [eax+4]
	movss xmm4, dword ptr [edx]
	mulss xmm4, dword ptr [eax]
	addss xmm0, xmm3
	subss xmm2, xmm4
	movss dword ptr [ecx], xmm0
	movss dword ptr [ecx+4], xmm1
	movss dword ptr [ecx+8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0014CD50
// Status: matching
__declspec(naked) void __fastcall vInverse(D3DVECTOR * out, D3DVECTOR * v) {
__asm {
	push ebx
	mov eax, dword ptr [edx]
	mov ebx, dword ptr [edx+4]
	mov edx, dword ptr [edx+8]
	xor eax, 0x80000000
	xor ebx, 0x80000000
	xor edx, 0x80000000
	mov dword ptr [ecx], eax
	mov dword ptr [ecx+4], ebx
	mov dword ptr [ecx+8], edx
	pop ebx
	ret
	ALIGN 16
}
}

// Address: 0x0014CD80
// Status: matching
__declspec(naked) float __cdecl Hypot(float x, float y) {
__asm {
	movss xmm0, dword ptr [esp+4]
	movss xmm1, dword ptr [esp+8]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	addss xmm0, xmm1
	sqrtss xmm0, xmm0
	movss dword ptr [g_floatResults], xmm0
	fld dword ptr [g_floatResults]
	ret
	ALIGN 16
}
}
