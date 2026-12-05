/* JSRF Decompilation: MUSASHI/MatrixStack.asm, for x64: Smilebit's matrix code, written in x86
   assembly, generated as C++ by tools/asm2c.py: each instruction of the original, in order (see that file). */

#include <xtl.h>
#include "MMatrix.hpp"
#include "MMath.hpp"

// asm2c: the x86 state as C. Every address is below 2 GB (/LARGEADDRESSAWARE:NO), so a register holds one.
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <intrin.h>
#include "piii.h"   // the Pentium III's rcpss and rsqrtss (x64/include)
#ifndef ASM2C_HELPERS
#define ASM2C_HELPERS
#define U32(x) ((uint32_t)(uintptr_t)(x))
#define P(a) ((void *)(uintptr_t)(uint32_t)(a))
#define M32(a) (*(uint32_t *)P(a))
#define M16(a) (*(uint16_t *)P(a))
#define M8(a) (*(uint8_t *)P(a))
#define MF(a) (*(float *)P(a))
#define MD(a) (*(double *)P(a))
#define FPUSH(v) (ft = (ft - 1) & 7, fpu[ft] = (v))
static inline uint32_t FBITS(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static inline float BITF(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
#endif

extern float g_MMatrixScratchVectors[2][4];   // MUSASHI/MMatrix.cpp
extern DWORD const g_fNegZeros[];   // MUSASHI/MMatrix.cpp
extern float const g_fThrees[];   // MUSASHI/MMatrix.cpp
extern D3DVECTOR4* g_lpMMatrix1Vector;   // MUSASHI/MMath.cpp
extern float** g_lpMMatrixLookAt;   // MUSASHI/MMath.cpp
extern float * g_lpMatrixStackBase;   // MUSASHI/MMatrix.cpp
extern float * * g_lplpCurrentMatrix;   // MUSASHI/MatrixAngles.cpp
extern MGLSINCOS * s_lpSinCosTable;   // MUSASHI/MMath.cpp
// Jet2: ?IdentityMatrix@@YAXXZ
void __cdecl IdentityMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h
	M32((( eax + 0u * 4u ))) = edx;                                        // mov [eax + 00h * 4], edx
	M32((( eax + 1u * 4u ))) = ecx;                                        // mov [eax + 01h * 4], ecx
	M32((( eax + 2u * 4u ))) = ecx;                                        // mov [eax + 02h * 4], ecx
	M32((( eax + 3u * 4u ))) = ecx;                                        // mov [eax + 03h * 4], ecx
	M32((( eax + 4u * 4u ))) = ecx;                                        // mov [eax + 04h * 4], ecx
	M32((( eax + 5u * 4u ))) = edx;                                        // mov [eax + 05h * 4], edx
	M32((( eax + 6u * 4u ))) = ecx;                                        // mov [eax + 06h * 4], ecx
	M32((( eax + 7u * 4u ))) = ecx;                                        // mov [eax + 07h * 4], ecx
	M32((( eax + 8u * 4u ))) = ecx;                                        // mov [eax + 08h * 4], ecx
	M32((( eax + 9u * 4u ))) = ecx;                                        // mov [eax + 09h * 4], ecx
	M32((( eax + 10u * 4u ))) = edx;                                       // mov [eax + 0Ah * 4], edx
	M32((( eax + 11u * 4u ))) = ecx;                                       // mov [eax + 0Bh * 4], ecx
	M32((( eax + 12u * 4u ))) = ecx;                                       // mov [eax + 0Ch * 4], ecx
	M32((( eax + 13u * 4u ))) = ecx;                                       // mov [eax + 0Dh * 4], ecx
	M32((( eax + 14u * 4u ))) = ecx;                                       // mov [eax + 0Eh * 4], ecx
	M32((( eax + 15u * 4u ))) = edx;                                       // mov [eax + 0Fh * 4], edx
	return;                                                                // ret
}

// Jet2: ?LoadMatrix@@YIXPAM@Z
void __fastcall LoadMatrix(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	fa = (ecx & (uint32_t)(15u));                                          // test ecx, 0fh
	if (fa != 0) goto L_use_movups;                                        // jne short use_movups
	xmm0 = _mm_loadu_ps((const float *)P((( ecx + 0u * 16u ))));           // movaps xmm0, [ecx + 0 * 16]
	xmm1 = _mm_loadu_ps((const float *)P((( ecx + 1u * 16u ))));           // movaps xmm1, [ecx + 1 * 16]
	xmm2 = _mm_loadu_ps((const float *)P((( ecx + 2u * 16u ))));           // movaps xmm2, [ecx + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( ecx + 3u * 16u ))));           // movaps xmm3, [ecx + 3 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm3);                 // movaps [eax + 3 * 16], xmm3
	return;                                                                // ret
L_use_movups:;
	xmm0 = _mm_loadu_ps((const float *)P((( ecx + 0u * 16u ))));           // movups xmm0, [ecx + 0 * 16]
	xmm1 = _mm_loadu_ps((const float *)P((( ecx + 1u * 16u ))));           // movups xmm1, [ecx + 1 * 16]
	xmm2 = _mm_loadu_ps((const float *)P((( ecx + 2u * 16u ))));           // movups xmm2, [ecx + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( ecx + 3u * 16u ))));           // movups xmm3, [ecx + 3 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm3);                 // movaps [eax + 3 * 16], xmm3
	return;                                                                // ret
}

// Jet2: ?StoreMatrix@@YIXPAM@Z
void __fastcall StoreMatrix(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	fa = (ecx & (uint32_t)(15u));                                          // test ecx, 0fh
	if (fa != 0) goto L_use_movups;                                        // jne short use_movups
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm0, [eax + 0 * 16]
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm1, [eax + 1 * 16]
	xmm2 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm2, [eax + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm3, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( ecx + 0u * 16u ))), xmm0);                 // movaps [ecx + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( ecx + 1u * 16u ))), xmm1);                 // movaps [ecx + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( ecx + 2u * 16u ))), xmm2);                 // movaps [ecx + 2 * 16], xmm2
	_mm_storeu_ps((float *)P((( ecx + 3u * 16u ))), xmm3);                 // movaps [ecx + 3 * 16], xmm3
	return;                                                                // ret
L_use_movups:;
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm0, [eax + 0 * 16]
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm1, [eax + 1 * 16]
	xmm2 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm2, [eax + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm3, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( ecx + 0u * 16u ))), xmm0);                 // movups [ecx + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( ecx + 1u * 16u ))), xmm1);                 // movups [ecx + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( ecx + 2u * 16u ))), xmm2);                 // movups [ecx + 2 * 16], xmm2
	_mm_storeu_ps((float *)P((( ecx + 3u * 16u ))), xmm3);                 // movups [ecx + 3 * 16], xmm3
	return;                                                                // ret
}

// Jet2: ?GetCurrentMatrixPointer@@YAPAMXZ
float * __cdecl GetCurrentMatrixPointer() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	return (float *)P(eax);                                                // ret
}

// Jet2: ?PushMatrix@@YIXXZ
void __fastcall PushMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	edx = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( edx )));                                                  // mov eax, [edx]
	ecx = eax;                                                             // mov ecx, eax
	ecx = ecx + (uint32_t)(64u);                                           // add ecx, 040h
	fa = ecx;                                                              // 
	M32((( edx ))) = ecx;                                                  // mov [edx], ecx
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm0, [eax + 0 * 16]
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm1, [eax + 1 * 16]
	xmm2 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm2, [eax + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm3, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( ecx + 0u * 16u ))), xmm0);                 // movaps [ecx + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( ecx + 1u * 16u ))), xmm1);                 // movaps [ecx + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( ecx + 2u * 16u ))), xmm2);                 // movaps [ecx + 2 * 16], xmm2
	_mm_storeu_ps((float *)P((( ecx + 3u * 16u ))), xmm3);                 // movaps [ecx + 3 * 16], xmm3
	return;                                                                // ret
}

// Jet2: ?PushIdentityMatrix@@YAXXZ
void __cdecl PushIdentityMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	edx = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( edx )));                                                  // mov eax, [edx]
	ecx = 0;                                                               // xor ecx, ecx
	fa = ecx;                                                              // 
	eax = eax + (uint32_t)(64u);                                           // add eax, 040h
	fa = eax;                                                              // 
	M32((( edx ))) = eax;                                                  // mov [edx], eax
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h
	M32((( eax + 0u * 4u ))) = edx;                                        // mov [eax + 00h * 4], edx
	M32((( eax + 1u * 4u ))) = ecx;                                        // mov [eax + 01h * 4], ecx
	M32((( eax + 2u * 4u ))) = ecx;                                        // mov [eax + 02h * 4], ecx
	M32((( eax + 3u * 4u ))) = ecx;                                        // mov [eax + 03h * 4], ecx
	M32((( eax + 4u * 4u ))) = ecx;                                        // mov [eax + 04h * 4], ecx
	M32((( eax + 5u * 4u ))) = edx;                                        // mov [eax + 05h * 4], edx
	M32((( eax + 6u * 4u ))) = ecx;                                        // mov [eax + 06h * 4], ecx
	M32((( eax + 7u * 4u ))) = ecx;                                        // mov [eax + 07h * 4], ecx
	M32((( eax + 8u * 4u ))) = ecx;                                        // mov [eax + 08h * 4], ecx
	M32((( eax + 9u * 4u ))) = ecx;                                        // mov [eax + 09h * 4], ecx
	M32((( eax + 10u * 4u ))) = edx;                                       // mov [eax + 0Ah * 4], edx
	M32((( eax + 11u * 4u ))) = ecx;                                       // mov [eax + 0Bh * 4], ecx
	M32((( eax + 12u * 4u ))) = ecx;                                       // mov [eax + 0Ch * 4], ecx
	M32((( eax + 13u * 4u ))) = ecx;                                       // mov [eax + 0Dh * 4], ecx
	M32((( eax + 14u * 4u ))) = ecx;                                       // mov [eax + 0Eh * 4], ecx
	M32((( eax + 15u * 4u ))) = edx;                                       // mov [eax + 0Fh * 4], edx
	return;                                                                // ret
}

// Jet2: ?PopMatrix@@YIXXZ
void __fastcall PopMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	ecx = M32((( eax )));                                                  // mov ecx, [eax]
	fa = ecx; fb = (uint32_t)(64u);                                        // sub ecx, 040h
	ecx = fa - fb;                                                         // 
	M32((( eax ))) = ecx;                                                  // mov [eax], ecx
	return;                                                                // ret
}

// Jet2: ?SetTranslateTransformed@@YAXMMM@Z
void __cdecl SetTranslateTransformed(float p0, float p1, float p2) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	M32(esp + 8u) = FBITS(p1);
	M32(esp + 12u) = FBITS(p2);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4] ; xmm0 = x
	xmm1 = _mm_load_ss((const float *)P((( esp + 2u * 4u ))));             // movss xmm1, [esp + 2 * 4] ; xmm1 = y
	xmm2 = _mm_load_ss((const float *)P((( esp + 3u * 4u ))));             // movss xmm2, [esp + 3 * 4] ; xmm2 = z
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?SetTranslateTransformedCoord@@YIXPAM@Z
void __fastcall SetTranslateTransformedCoord(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( ecx + 0u * 4u ))));             // movss xmm0, [ecx + 0 * 4] ; xmm0 = x
	xmm1 = _mm_load_ss((const float *)P((( ecx + 1u * 4u ))));             // movss xmm1, [ecx + 1 * 4] ; xmm1 = y
	xmm2 = _mm_load_ss((const float *)P((( ecx + 2u * 4u ))));             // movss xmm2, [ecx + 2 * 4] ; xmm2 = z
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?TranslateTransformed@@YIXPAM@Z
void __fastcall TranslateTransformed(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( ecx + 0u * 4u ))));             // movss xmm0, [ecx + 0 * 4] ; xmm0 = x
	xmm1 = _mm_load_ss((const float *)P((( ecx + 1u * 4u ))));             // movss xmm1, [ecx + 1 * 4] ; xmm1 = y
	xmm2 = _mm_load_ss((const float *)P((( ecx + 2u * 4u ))));             // movss xmm2, [ecx + 2 * 4] ; xmm2 = z
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm3 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm3, [eax + 3 * 16]
	xmm3 = _mm_sub_ps(xmm3, xmm0);                                         // subps xmm3, xmm0
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm3 = _mm_sub_ps(xmm3, xmm1);                                         // subps xmm3, xmm1
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm3);                 // movaps [eax + 3 * 16], xmm3
	return;                                                                // ret
}

// Jet2: ?TransformVertex@@YIXPAM0@Z
void __fastcall TransformVertex(float *p0, float *p1) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	edx = U32(p1);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	fa = (edx & edx);                                                      // test edx, edx
	if (fa == 0) goto L_zero_vector;                                       // je short zero_vector
	xmm0 = _mm_load_ss((const float *)P((( edx + 0u * 4u ))));             // movss xmm0, [edx + 0 * 4]
	xmm1 = _mm_load_ss((const float *)P((( edx + 1u * 4u ))));             // movss xmm1, [edx + 1 * 4]
	xmm2 = _mm_load_ss((const float *)P((( edx + 2u * 4u ))));             // movss xmm2, [edx + 2 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm1 = xmm0;                                                           // movaps xmm1, xmm0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (85u));                              // shufps xmm1, xmm1, 055h
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (170u));                             // shufps xmm2, xmm2, 0aah
	_mm_store_ss((float *)P((( ecx + 0u * 4u ))), xmm0);                   // movss [ecx + 0 * 4], xmm0
	_mm_store_ss((float *)P((( ecx + 1u * 4u ))), xmm1);                   // movss [ecx + 1 * 4], xmm1
	_mm_store_ss((float *)P((( ecx + 2u * 4u ))), xmm2);                   // movss [ecx + 2 * 4], xmm2
	return;                                                                // ret
L_zero_vector:;
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (3 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (3 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (3 * 16) + (2 * 4)]
	_mm_store_ss((float *)P((( ecx + 0u * 4u ))), xmm0);                   // movss [ecx + 0 * 4], xmm0
	_mm_store_ss((float *)P((( ecx + 1u * 4u ))), xmm1);                   // movss [ecx + 1 * 4], xmm1
	_mm_store_ss((float *)P((( ecx + 2u * 4u ))), xmm2);                   // movss [ecx + 2 * 4], xmm2
	return;                                                                // ret
}

// Jet2: ?TransformVertices@@YIXPAUMGLTRANSFORMVERTICES@@K@Z
void __fastcall TransformVertices(struct MGLTRANSFORMVERTICES *p0, unsigned long p1) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	edx = U32(p1);
	esp -= 4u; M32(esp) = ebx;                                             // push ebx
	esp -= 4u; M32(esp) = esi;                                             // push esi
	esp -= 4u; M32(esp) = edi;                                             // push edi
	eax = M32((( ecx + 0u * 4u )));                                        // mov eax, [ecx + 0 * 4] ; eax = m_lpfDst
	ebx = M32((( ecx + 1u * 4u )));                                        // mov ebx, [ecx + 1 * 4] ; ebx = m_lpfSrc
	esi = M32((( ecx + 2u * 4u )));                                        // mov esi, [ecx + 2 * 4] ; esi = m_lpfDstStrideBytes
	ecx = M32((( ecx + 3u * 4u )));                                        // mov ecx, [ecx + 3 * 4] ; ecx = m_lpfSrcStrideBytes
	edi = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov edi, [?g_lplpCurrentMatrix@@3PAPAMA]
	edi = M32((( edi )));                                                  // mov edi, [edi]
L_transform_vertex:;
	xmm0 = _mm_load_ss((const float *)P((( ebx + 0u * 4u ))));             // movss xmm0, [ebx + 0 * 4]
	xmm1 = _mm_load_ss((const float *)P((( ebx + 1u * 4u ))));             // movss xmm1, [ebx + 1 * 4]
	xmm2 = _mm_load_ss((const float *)P((( ebx + 2u * 4u ))));             // movss xmm2, [ebx + 2 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( edi + 0u * 16u ))))); // mulps xmm0, [edi + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( edi + 1u * 16u ))))); // mulps xmm1, [edi + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( edi + 2u * 16u ))))); // mulps xmm2, [edi + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( edi + 3u * 16u ))))); // addps xmm0, [edi + 3 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	_mm_storeu_ps((float *)P((( eax ))), xmm0);                            // movaps [eax], xmm0
	ebx = ebx + ecx;                                                       // add ebx, ecx
	fa = ebx;                                                              // 
	eax = eax + esi;                                                       // add eax, esi
	fa = eax;                                                              // 
	edx = edx - 1u;                                                        // dec edx
	fa = edx;                                                              // 
	if (fa != 0) goto L_transform_vertex;                                  // jne short transform_vertex
	edi = M32(esp); esp += 4u;                                             // pop edi
	esi = M32(esp); esp += 4u;                                             // pop esi
	ebx = M32(esp); esp += 4u;                                             // pop ebx
	return;                                                                // ret
}

// Jet2: ?TransformNormal@@YIXPAM0@Z
void __fastcall TransformNormal(float *p0, float *p1) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	edx = U32(p1);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( edx + 0u * 4u ))));             // movss xmm0, [edx + 0 * 4]
	xmm1 = _mm_load_ss((const float *)P((( edx + 1u * 4u ))));             // movss xmm1, [edx + 1 * 4]
	xmm2 = _mm_load_ss((const float *)P((( edx + 2u * 4u ))));             // movss xmm2, [edx + 2 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	xmm1 = xmm0;                                                           // movaps xmm1, xmm0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (85u));                              // shufps xmm1, xmm1, 055h
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (170u));                             // shufps xmm2, xmm2, 0aah
	_mm_store_ss((float *)P((( ecx + 0u * 4u ))), xmm0);                   // movss [ecx + 0 * 4], xmm0
	_mm_store_ss((float *)P((( ecx + 1u * 4u ))), xmm1);                   // movss [ecx + 1 * 4], xmm1
	_mm_store_ss((float *)P((( ecx + 2u * 4u ))), xmm2);                   // movss [ecx + 2 * 4], xmm2
	return;                                                                // ret
}

// Jet2: ?RotateCoord@@YIXPAHH@Z
void __fastcall RotateCoord(int *p0, int p1) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	edx = U32(p1);
	eax = M32((( ecx + 0u * 4u )));                                        // mov eax, [ecx + 0 * 4] ; angles[0]
	edx = M32((( ecx + 1u * 4u )));                                        // mov edx, [ecx + 1 * 4] ; angles[1]
	ecx = M32((( ecx + 2u * 4u )));                                        // mov ecx, [ecx + 2 * 4] ; angles[2]
	esp -= 4u; M32(esp) = eax;                                             // push eax
	esp -= 4u; M32(esp) = edx;                                             // push edx
	RotateZ((int)(ecx));                                                   // call ?RotateZ@@YIXH@Z ; ecx = angles[2]
	ecx = M32(esp); esp += 4u;                                             // pop ecx
	RotateY((int)(ecx));                                                   // call ?RotateY@@YIXH@Z ; ecx = angles[1]
	ecx = M32(esp); esp += 4u;                                             // pop ecx
	RotateX((int)(ecx));                                                   // call ?RotateX@@YIXH@Z ; ecx = angles[0]
	return;                                                                // ret
}

// Jet2: ?Rotate@@YIXPAUMGLROTATE@@@Z
void __fastcall Rotate(struct MGLROTATE *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = ecx;                                                             // mov eax, ecx
	edx = M32((( U32(&g_lpMMatrix1Vector) )));                             // mov edx, [?g_lpMMatrix1Vector@@3PAUD3DVECTOR4@@A]
	ecx = M32((( eax + 12u )));                                            // mov ecx, [eax + 0Ch] ; MGLROTATE.angle
	ecx = (uint32_t)((int32_t)ecx >> (uint32_t)(1u));                      // sar ecx, 01h
	fa = ecx;                                                              // 
	ecx = ecx & (uint32_t)(32760u);                                        // and ecx, 07ff8h
	fa = ecx;                                                              // 
	ecx = ecx + M32((( U32(&s_lpSinCosTable) )));                          // add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fa = ecx;                                                              // 
	xmm0 = _mm_load_ss((const float *)P((( ecx + 4u ))));                  // movss xmm0, [ecx + 4] ; xmm0 = cos
	xmm1 = _mm_load_ss((const float *)P((( ecx ))));                       // movss xmm1, [ecx]     ; xmm1 = sin
	ecx = M32((( U32(&g_lpMatrixStackBase) )));                            // mov ecx, [?g_lpMatrixStackBase@@3PAMA]
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) ))), xmm0);   // movss [?g_MMatrixScratchVectors@@3PAY03MA], xmm0
	xmm2 = _mm_loadu_ps((const float *)P((( edx ))));                      // movaps xmm2, [edx]
	xmm3 = _mm_loadu_ps((const float *)P((( eax ))));                      // movups xmm3, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_sub_ps(xmm2, xmm0);                                         // subps xmm2, xmm0
	xmm1 = _mm_mul_ps(xmm1, xmm3);                                         // mulps xmm1, xmm3
	xmm2 = _mm_mul_ps(xmm2, xmm3);                                         // mulps xmm2, xmm3
	_mm_storeu_ps((float *)P((( ecx + ( 3u * 16u ) ))), xmm1);             // movaps [ecx + (3 * 16)], xmm1
	xmm4 = xmm3;                                                           // movaps xmm4, xmm3
	xmm5 = xmm3;                                                           // movaps xmm5, xmm3
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm4 = _mm_shuffle_ps(xmm4, xmm4, (85u));                              // shufps xmm4, xmm4, 055h
	xmm5 = _mm_shuffle_ps(xmm5, xmm5, (170u));                             // shufps xmm5, xmm5, 0aah
	xmm3 = _mm_mul_ps(xmm3, xmm2);                                         // mulps xmm3, xmm2
	xmm4 = _mm_mul_ps(xmm4, xmm2);                                         // mulps xmm4, xmm2
	xmm5 = _mm_mul_ps(xmm5, xmm2);                                         // mulps xmm5, xmm2
	_mm_storeu_ps((float *)P((( ecx + 0u * 16u ))), xmm3);                 // movaps [ecx + 0 * 16], xmm3
	_mm_storeu_ps((float *)P((( ecx + 1u * 16u ))), xmm4);                 // movaps [ecx + 1 * 16], xmm4
	_mm_storeu_ps((float *)P((( ecx + 2u * 16u ))), xmm5);                 // movaps [ecx + 2 * 16], xmm5
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( ecx ))));                       // movss xmm0, [ecx]
	xmm0 = _mm_add_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) ))))); // addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	xmm1 = _mm_add_ss(xmm1, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 2u * 4u ) ))))); // addss xmm1, [ecx + (3 * 16) + (2 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (0 * 16) + (2 * 4)]
	xmm2 = _mm_sub_ss(xmm2, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 1u * 4u ) ))))); // subss xmm2, [ecx + (3 * 16) + (1 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 0u * 4u ) )))); // movss xmm1, [ecx + (1 * 16) + (0 * 4)]
	xmm1 = _mm_sub_ss(xmm1, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 2u * 4u ) ))))); // subss xmm1, [ecx + (3 * 16) + (2 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 1u * 4u ) )))); // movss xmm2, [ecx + (1 * 16) + (1 * 4)]
	xmm2 = _mm_add_ss(xmm2, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) ))))); // addss xmm2, [?g_MMatrixScratchVectors@@3PAY03MA]
	xmm3 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 2u * 4u ) )))); // movss xmm3, [ecx + (1 * 16) + (2 * 4)]
	xmm3 = _mm_add_ss(xmm3, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 0u * 4u ) ))))); // addss xmm3, [ecx + (3 * 16) + (0 * 4)]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm1, [eax + 0 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm2, [eax + 1 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm3, [eax + 2 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm1 = _mm_add_ps(xmm1, xmm3);                                         // addps xmm1, xmm3
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 0u * 4u ) )))); // movss xmm2, [ecx + (2 * 16) + (0 * 4)]
	xmm2 = _mm_add_ss(xmm2, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 1u * 4u ) ))))); // addss xmm2, [ecx + (3 * 16) + (1 * 4)]
	xmm3 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 1u * 4u ) )))); // movss xmm3, [ecx + (2 * 16) + (1 * 4)]
	xmm3 = _mm_sub_ss(xmm3, _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 0u * 4u ) ))))); // subss xmm3, [ecx + (3 * 16) + (0 * 4)]
	xmm4 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 2u * 4u ) )))); // movss xmm4, [ecx + (2 * 16) + (2 * 4)]
	xmm4 = _mm_add_ss(xmm4, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) ))))); // addss xmm4, [?g_MMatrixScratchVectors@@3PAY03MA]
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm4 = _mm_shuffle_ps(xmm4, xmm4, (0u));                               // shufps xmm4, xmm4, 0
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm2, [eax + 0 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm3, [eax + 1 * 16]
	xmm4 = _mm_mul_ps(xmm4, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm4, [eax + 2 * 16]
	xmm2 = _mm_add_ps(xmm2, xmm3);                                         // addps xmm2, xmm3
	xmm2 = _mm_add_ps(xmm2, xmm4);                                         // addps xmm2, xmm4
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	return;                                                                // ret
}

// Jet2: ?MultiMatrix@@YIXPAM@Z
void __fastcall MultiMatrix(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm4 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm4, [eax + 0 * 16]
	xmm5 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm5, [eax + 1 * 16]
	xmm6 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm6, [eax + 2 * 16]
	xmm7 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm7, [eax + 3 * 16]
	xmm0 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [ecx + (0 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (0 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [ecx + (1 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (1 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (1 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm0);                 // movaps [eax + 1 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [ecx + (2 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (2 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (2 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm0);                 // movaps [eax + 2 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [ecx + (3 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (3 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (3 * 16) + (2 * 4)]
	xmm3 = _mm_load_ss((const float *)P((( ecx + ( 3u * 16u ) + ( 3u * 4u ) )))); // movss xmm3, [ecx + (3 * 16) + (3 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm3 = _mm_mul_ps(xmm3, xmm7);                                         // mulps xmm3, xmm7
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm2 = _mm_add_ps(xmm2, xmm3);                                         // addps xmm2, xmm3
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?MultiMatrixReverse@@YIXPAM@Z
void __fastcall MultiMatrixReverse(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm4 = _mm_loadu_ps((const float *)P((( ecx + 0u * 16u ))));           // movups xmm4, [ecx + 0 * 16]
	xmm5 = _mm_loadu_ps((const float *)P((( ecx + 1u * 16u ))));           // movups xmm5, [ecx + 1 * 16]
	xmm6 = _mm_loadu_ps((const float *)P((( ecx + 2u * 16u ))));           // movups xmm6, [ecx + 2 * 16]
	xmm7 = _mm_loadu_ps((const float *)P((( ecx + 3u * 16u ))));           // movups xmm7, [ecx + 3 * 16]
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 0u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (0 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 0u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (0 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 0u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (0 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 1u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (1 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 1u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (1 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 1u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (1 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm0);                 // movaps [eax + 1 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 2u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (2 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 2u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (2 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 2u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (2 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm0);                 // movaps [eax + 2 * 16], xmm0
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (3 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (3 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (3 * 16) + (2 * 4)]
	xmm3 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 3u * 4u ) )))); // movss xmm3, [eax + (3 * 16) + (3 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm0 = _mm_mul_ps(xmm0, xmm4);                                         // mulps xmm0, xmm4
	xmm1 = _mm_mul_ps(xmm1, xmm5);                                         // mulps xmm1, xmm5
	xmm2 = _mm_mul_ps(xmm2, xmm6);                                         // mulps xmm2, xmm6
	xmm3 = _mm_mul_ps(xmm3, xmm7);                                         // mulps xmm3, xmm7
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm2 = _mm_add_ps(xmm2, xmm3);                                         // addps xmm2, xmm3
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?LookAt@@YIXPAM0H@Z
void __fastcall LookAt(float *p0, float *p1, int p2) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = U32(p2);
	ecx = U32(p0);
	edx = U32(p1);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [eax + (3 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [eax + (3 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( eax + ( 3u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [eax + (3 * 16) + (2 * 4)]
	xmm0 = _mm_sub_ss(xmm0, _mm_load_ss((const float *)P((( ecx + 0u * 4u ))))); // subss xmm0, [ecx + 0 * 4]
	xmm1 = _mm_sub_ss(xmm1, _mm_load_ss((const float *)P((( ecx + 1u * 4u ))))); // subss xmm1, [ecx + 1 * 4]
	xmm2 = _mm_sub_ss(xmm2, _mm_load_ss((const float *)P((( ecx + 2u * 4u ))))); // subss xmm2, [ecx + 2 * 4]
	_mm_store_ss((float *)P((( eax + ( 3u * 16u ) + ( 0u * 4u ) ))), xmm0); // movss [eax + (3 * 16) + (0 * 4)], xmm0
	_mm_store_ss((float *)P((( eax + ( 3u * 16u ) + ( 1u * 4u ) ))), xmm1); // movss [eax + (3 * 16) + (1 * 4)], xmm1
	_mm_store_ss((float *)P((( eax + ( 3u * 16u ) + ( 2u * 4u ) ))), xmm2); // movss [eax + (3 * 16) + (2 * 4)], xmm2
	xmm0 = _mm_load_ss((const float *)P((( edx + 0u * 4u ))));             // movss xmm0, [edx + 0 * 4]
	xmm1 = _mm_load_ss((const float *)P((( edx + 1u * 4u ))));             // movss xmm1, [edx + 1 * 4]
	xmm2 = _mm_load_ss((const float *)P((( edx + 2u * 4u ))));             // movss xmm2, [edx + 2 * 4]
	xmm0 = _mm_sub_ss(xmm0, _mm_load_ss((const float *)P((( ecx + 0u * 4u ))))); // subss xmm0, [ecx + 0 * 4]
	xmm1 = _mm_sub_ss(xmm1, _mm_load_ss((const float *)P((( ecx + 1u * 4u ))))); // subss xmm1, [ecx + 1 * 4]
	xmm2 = _mm_sub_ss(xmm2, _mm_load_ss((const float *)P((( ecx + 2u * 4u ))))); // subss xmm2, [ecx + 2 * 4]
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)], xmm0
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 1u * 4u ) ))), xmm1); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)], xmm1
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 0u * 4u ) ))), xmm2); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)], xmm2
	xmm0 = _mm_mul_ss(xmm0, xmm0);                                         // mulss xmm0, xmm0
	xmm1 = _mm_mul_ss(xmm1, xmm1);                                         // mulss xmm1, xmm1
	xmm2 = _mm_mul_ss(xmm2, xmm2);                                         // mulss xmm2, xmm2
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 3u * 4u ) ))), xmm0); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)], xmm0
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)], xmm1
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 1u * 4u ) ))), xmm2); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)], xmm2
	xmm0 = _mm_add_ss(xmm0, xmm2);                                         // addss xmm0, xmm2
	xmm0 = _mm_move_ss(xmm0, PiiiRsqrtSS(xmm0));                          // rsqrtss xmm0, xmm0
	ffa = _mm_cvtss_f32(xmm0); ffb = MF((( U32(&g_fThrees) )));            // comiss xmm0, [?g_fThrees@@3QBMB]
	if (ffa > ffb) goto L_above_ten_thirds;                                // ja above_ten_thirds
	xmm2 = _mm_move_ss(xmm2, PiiiRcpSS(xmm0));                            // rcpss xmm2, xmm0
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 3u * 4u ) ))), xmm2); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)], xmm2
	xmm0 = _mm_mul_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 2u * 4u ) ))))); // mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)]
	xmm1 = _mm_mul_ss(xmm1, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 0u * 4u ) ))))); // mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)]
	xmm2 = _mm_move_ss(xmm2, xmm0);                                        // movss xmm2, xmm0
	xmm2 = _mm_xor_ps(xmm2, _mm_loadu_ps((const float *)P((( U32(&g_fNegZeros) ))))); // xorps xmm2, [?g_fNegZeros@@3QBKB]
	eax = M32((( U32(&g_lpMMatrixLookAt) )));                              // mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h ; 0.0f
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h ; 1.0f
	_mm_store_ss((float *)P((( eax + ( 0u * 16u ) + ( 0u * 4u ) ))), xmm1); // movss [eax + (0 * 16) + (0 * 4)], xmm1
	M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (1 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [eax + (0 * 16) + (2 * 4)], xmm0
	M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (0 * 4)], ecx
	M32((( eax + ( 1u * 16u ) + ( 1u * 4u ) ))) = edx;                     // mov   [eax + (1 * 16) + (1 * 4)], edx
	M32((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (2 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))), xmm2); // movss [eax + (2 * 16) + (0 * 4)], xmm2
	M32((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (2 * 16) + (1 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [eax + (2 * 16) + (2 * 4)], xmm1
	ecx = eax;                                                             // mov ecx, eax
	MultiMatrixReverse((float *)P(ecx));                                   // call ?MultiMatrixReverse@@YIXPAM@Z
	xmm0 = _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 3u * 4u ) )))); // movss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)]
	xmm0 = _mm_add_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 2u * 4u ) ))))); // addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)]
	xmm0 = _mm_add_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 1u * 4u ) ))))); // addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)]
	xmm0 = _mm_move_ss(xmm0, PiiiRsqrtSS(xmm0));                          // rsqrtss xmm0, xmm0
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	xmm0 = _mm_mul_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 1u * 4u ) ))))); // mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)]
	xmm1 = _mm_mul_ss(xmm1, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 3u * 4u ) ))))); // mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)]
	xmm2 = _mm_move_ss(xmm2, xmm0);                                        // movss xmm2, xmm0
	xmm2 = _mm_xor_ps(xmm2, _mm_loadu_ps((const float *)P((( U32(&g_fNegZeros) ))))); // xorps xmm2, [?g_fNegZeros@@3QBKB]
	eax = M32((( U32(&g_lpMMatrixLookAt) )));                              // mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h ; 1.0f
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h ; 0.0f
	M32((( eax + ( 0u * 16u ) + ( 0u * 4u ) ))) = edx;                     // mov   [eax + (0 * 16) + (0 * 4)], edx
	M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (1 * 4)], ecx
	M32((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (2 * 4)], ecx
	M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (0 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 1u * 16u ) + ( 1u * 4u ) ))), xmm1); // movss [eax + (1 * 16) + (1 * 4)], xmm1
	_mm_store_ss((float *)P((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [eax + (1 * 16) + (2 * 4)], xmm0
	M32((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (2 * 16) + (0 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))), xmm2); // movss [eax + (2 * 16) + (1 * 4)], xmm2
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [eax + (2 * 16) + (2 * 4)], xmm1
	ecx = eax;                                                             // mov ecx, eax
	MultiMatrixReverse((float *)P(ecx));                                   // call ?MultiMatrixReverse@@YIXPAM@Z
	goto L_after_sqrt_check;                                               // jmp after_sqrt_check
L_above_ten_thirds:;
	xmm1 = _mm_add_ss(xmm1, xmm2);                                         // addss xmm1, xmm2
	xmm0 = _mm_move_ss(xmm0, PiiiRsqrtSS(xmm1));                          // rsqrtss xmm0, xmm1
	xmm2 = _mm_move_ss(xmm2, PiiiRcpSS(xmm0));                            // rcpss xmm2, xmm0
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	_mm_store_ss((float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 3u * 4u ) ))), xmm2); // movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)], xmm2
	xmm0 = _mm_mul_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 1u * 4u ) ))))); // mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)]
	xmm1 = _mm_mul_ss(xmm1, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 0u * 4u ) ))))); // mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)]
	xmm2 = _mm_move_ss(xmm2, xmm0);                                        // movss xmm2, xmm0
	xmm2 = _mm_xor_ps(xmm2, _mm_loadu_ps((const float *)P((( U32(&g_fNegZeros) ))))); // xorps xmm2, [?g_fNegZeros@@3QBKB]
	eax = M32((( U32(&g_lpMMatrixLookAt) )));                              // mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h ; 1.0f
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h ; 0.0f
	M32((( eax + ( 0u * 16u ) + ( 0u * 4u ) ))) = edx;                     // mov   [eax + (0 * 16) + (0 * 4)], edx
	M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (1 * 4)], ecx
	M32((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (2 * 4)], ecx
	M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (0 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 1u * 16u ) + ( 1u * 4u ) ))), xmm1); // movss [eax + (1 * 16) + (1 * 4)], xmm1
	_mm_store_ss((float *)P((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [eax + (1 * 16) + (2 * 4)], xmm0
	M32((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (2 * 16) + (0 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))), xmm2); // movss [eax + (2 * 16) + (1 * 4)], xmm2
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [eax + (2 * 16) + (2 * 4)], xmm1
	ecx = eax;                                                             // mov ecx, eax
	MultiMatrixReverse((float *)P(ecx));                                   // call ?MultiMatrixReverse@@YIXPAM@Z
	xmm0 = _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 3u * 4u ) )))); // movss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)]
	xmm0 = _mm_add_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 2u * 4u ) ))))); // addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)]
	xmm0 = _mm_add_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 1u * 4u ) ))))); // addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)]
	xmm0 = _mm_move_ss(xmm0, PiiiRsqrtSS(xmm0));                          // rsqrtss xmm0, xmm0
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	xmm0 = _mm_mul_ss(xmm0, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 1u * 16u ) + ( 2u * 4u ) ))))); // mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)]
	xmm1 = _mm_mul_ss(xmm1, _mm_load_ss((const float *)P((( U32(&g_MMatrixScratchVectors) + ( 0u * 16u ) + ( 3u * 4u ) ))))); // mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)]
	xmm2 = _mm_move_ss(xmm2, xmm0);                                        // movss xmm2, xmm0
	xmm2 = _mm_xor_ps(xmm2, _mm_loadu_ps((const float *)P((( U32(&g_fNegZeros) ))))); // xorps xmm2, [?g_fNegZeros@@3QBKB]
	eax = M32((( U32(&g_lpMMatrixLookAt) )));                              // mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h ; 0.0f
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h ; 1.0f
	_mm_store_ss((float *)P((( eax + ( 0u * 16u ) + ( 0u * 4u ) ))), xmm1); // movss [eax + (0 * 16) + (0 * 4)], xmm1
	M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (0 * 16) + (1 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [eax + (0 * 16) + (2 * 4)], xmm0
	M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (0 * 4)], ecx
	M32((( eax + ( 1u * 16u ) + ( 1u * 4u ) ))) = edx;                     // mov   [eax + (1 * 16) + (1 * 4)], edx
	M32((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov   [eax + (1 * 16) + (2 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))), xmm2); // movss [eax + (2 * 16) + (0 * 4)], xmm2
	M32((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov   [eax + (2 * 16) + (1 * 4)], ecx
	_mm_store_ss((float *)P((( eax + ( 2u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [eax + (2 * 16) + (2 * 4)], xmm1
	ecx = eax;                                                             // mov ecx, eax
	MultiMatrixReverse((float *)P(ecx));                                   // call ?MultiMatrixReverse@@YIXPAM@Z
L_after_sqrt_check:;
	ecx = M32((( esp + 4u )));                                             // mov ecx, [esp + 04h]
	fa = (ecx & ecx);                                                      // test ecx, ecx
	if (fa != 0) goto L_continue;                                          // jne short continue
	return;                                                                // ret 04h ; clean up angle (from/to are in ecx and edx)
L_continue:;
	ecx = (uint32_t)((int32_t)ecx >> (uint32_t)(1u));                      // sar ecx, 01h
	fa = ecx;                                                              // 
	ecx = ecx & (uint32_t)(32760u);                                        // and ecx, 07ff8h
	fa = ecx;                                                              // 
	ecx = ecx + M32((( U32(&s_lpSinCosTable) )));                          // add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fa = ecx;                                                              // 
	{ double t = (double)MF((( ecx ))); FPUSH(t); }                        // fld dword ptr [ecx]     ; sine
	{ double t = (double)MF((( ecx + 4u ))); FPUSH(t); }                   // fld dword ptr [ecx + 4] ; cosine
	eax = M32((( U32(&g_lpMMatrixLookAt) )));                              // mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	ecx = (uint32_t)(0u);                                                  // mov ecx, 0
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h
	M32((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov  [eax + (0 * 16) + (2 * 4)], ecx
	M32((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov  [eax + (1 * 16) + (2 * 4)], ecx
	M32((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov  [eax + (2 * 16) + (0 * 4)], ecx
	M32((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov  [eax + (2 * 16) + (1 * 4)], ecx
	M32((( eax + ( 2u * 16u ) + ( 2u * 4u ) ))) = edx;                     // mov  [eax + (2 * 16) + (2 * 4)], edx
	MF((( eax + ( 0u * 16u ) + ( 0u * 4u ) ))) = (float)fpu[ft & 7];       // fst  dword ptr [eax + (0 * 16) + (0 * 4)] ; cos(a)
	MF((( eax + ( 1u * 16u ) + ( 1u * 4u ) ))) = (float)fpu[ft & 7]; ft++; // fstp dword ptr [eax + (1 * 16) + (1 * 4)] ; cos(a)
	MF((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = (float)fpu[ft & 7];       // fst  dword ptr [eax + (1 * 16) + (0 * 4)] ; sin(a)
	fpu[ft & 7] = -fpu[ft & 7];                                            // fchs                            ; <neg>
	MF((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = (float)fpu[ft & 7]; ft++; // fstp dword ptr [eax + (0 * 16) + (1 * 4)] ; -sin(a)
	ecx = eax;                                                             // mov ecx, eax
	MultiMatrixReverse((float *)P(ecx));                                   // call ?MultiMatrixReverse@@YIXPAM@Z
	return;                                                                // ret 4
}

// Jet2: ?Scale@@YAXMMM@Z
void __cdecl Scale(float p0, float p1, float p2) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	M32(esp + 8u) = FBITS(p1);
	M32(esp + 12u) = FBITS(p2);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4] ; xmm0 = x
	xmm1 = _mm_load_ss((const float *)P((( esp + 2u * 4u ))));             // movss xmm1, [esp + 2 * 4] ; xmm1 = y
	xmm2 = _mm_load_ss((const float *)P((( esp + 3u * 4u ))));             // movss xmm2, [esp + 3 * 4] ; xmm2 = z
	eax = M32((( eax )));                                                  // mov eax, [eax]            ; eax = *g_lplpCurrentMatrix
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	return;                                                                // ret
}

// Jet2: ?ScaleCoord@@YIXPAM@Z
void __fastcall ScaleCoord(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( ecx + 0u * 4u ))));             // movss xmm0, [ecx + 0 * 4] ; xmm0 = v[0]
	xmm1 = _mm_load_ss((const float *)P((( ecx + 1u * 4u ))));             // movss xmm1, [ecx + 1 * 4] ; xmm1 = v[1]
	xmm2 = _mm_load_ss((const float *)P((( ecx + 2u * 4u ))));             // movss xmm2, [ecx + 2 * 4] ; xmm2 = v[2]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	return;                                                                // ret
}

// Jet2: ?ProportionalScale@@YAXM@Z
void __cdecl ProportionalScale(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = xmm0;                                                           // movaps xmm1, xmm0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	eax = M32((( eax )));                                                  // mov eax, [eax] ; eax = *g_lplpCurrentMatrix
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
	return;                                                                // ret
}

// Jet2: ?RotateX@@YIXH@Z
void __fastcall RotateX(int p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	fa = (ecx & ecx);                                                      // test ecx, ecx
	if (fa == 0) goto L_exit;                                              // je short exit
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	ecx = (uint32_t)((int32_t)ecx >> (uint32_t)(1u));                      // sar ecx, 01h
	fa = ecx;                                                              // 
	ecx = ecx & (uint32_t)(32760u);                                        // and ecx, 07ff8h
	fa = ecx;                                                              // 
	ecx = ecx + M32((( U32(&s_lpSinCosTable) )));                          // add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fa = ecx;                                                              // 
	xmm0 = _mm_load_ss((const float *)P((( ecx + 4u ))));                  // movss xmm0, [ecx + 4] ; xmm0 = cos
	xmm1 = _mm_load_ss((const float *)P((( ecx ))));                       // movss xmm1, [ecx]     ; xmm1 = sin
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	xmm3 = xmm1;                                                           // movaps xmm3, xmm1
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm0, [eax + 1 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm1, [eax + 2 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm3, [eax + 1 * 16]
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm2 = _mm_sub_ps(xmm2, xmm3);                                         // subps xmm2, xmm3
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm0);                 // movaps [eax + 1 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
L_exit:;
	return;                                                                // ret
}

// Jet2: ?RotateY@@YIXH@Z
void __fastcall RotateY(int p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	fa = (ecx & ecx);                                                      // test ecx, ecx
	if (fa == 0) goto L_exit;                                              // je short exit
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	ecx = (uint32_t)((int32_t)ecx >> (uint32_t)(1u));                      // sar ecx, 01h
	fa = ecx;                                                              // 
	ecx = ecx & (uint32_t)(32760u);                                        // and ecx, 07ff8h
	fa = ecx;                                                              // 
	ecx = ecx + M32((( U32(&s_lpSinCosTable) )));                          // add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fa = ecx;                                                              // 
	xmm0 = _mm_load_ss((const float *)P((( ecx + 4u ))));                  // movss xmm0, [ecx + 4] ; xmm0 = cos
	xmm1 = _mm_load_ss((const float *)P((( ecx ))));                       // movss xmm1, [ecx]     ; xmm1 = sin
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	xmm3 = xmm1;                                                           // movaps xmm3, xmm1
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm1, [eax + 2 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm2, [eax + 2 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm3, [eax + 0 * 16]
	xmm0 = _mm_sub_ps(xmm0, xmm1);                                         // subps xmm0, xmm1
	xmm2 = _mm_add_ps(xmm2, xmm3);                                         // addps xmm2, xmm3
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm2);                 // movaps [eax + 2 * 16], xmm2
L_exit:;
	return;                                                                // ret
}

// Jet2: ?RotateZ@@YIXH@Z
void __fastcall RotateZ(int p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	fa = (ecx & ecx);                                                      // test ecx, ecx
	if (fa == 0) goto L_exit;                                              // je short exit
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	ecx = (uint32_t)((int32_t)ecx >> (uint32_t)(1u));                      // sar ecx, 01h
	fa = ecx;                                                              // 
	ecx = ecx & (uint32_t)(32760u);                                        // and ecx, 07ff8h
	fa = ecx;                                                              // 
	ecx = ecx + M32((( U32(&s_lpSinCosTable) )));                          // add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fa = ecx;                                                              // 
	xmm0 = _mm_load_ss((const float *)P((( ecx + 4u ))));                  // movss xmm0, [ecx + 4] ; xmm0 = cos
	xmm1 = _mm_load_ss((const float *)P((( ecx ))));                       // movss xmm1, [ecx]     ; xmm1 = sin
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = xmm0;                                                           // movaps xmm2, xmm0
	xmm3 = xmm1;                                                           // movaps xmm3, xmm1
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm1, [eax + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm2, [eax + 1 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm3, [eax + 0 * 16]
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm2 = _mm_sub_ps(xmm2, xmm3);                                         // subps xmm2, xmm3
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm2);                 // movaps [eax + 1 * 16], xmm2
L_exit:;
	return;                                                                // ret
}

// Jet2: ?IdentityRotate@@YAXXZ
void __cdecl IdentityRotate() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	ecx = (uint32_t)(0u);                                                  // mov ecx, 000000000h
	edx = (uint32_t)(1065353216u);                                         // mov edx, 03f800000h
	M32((( eax + 0u * 4u ))) = edx;                                        // mov [eax + 00h * 4], edx
	M32((( eax + 1u * 4u ))) = ecx;                                        // mov [eax + 01h * 4], ecx
	M32((( eax + 2u * 4u ))) = ecx;                                        // mov [eax + 02h * 4], ecx
	M32((( eax + 3u * 4u ))) = ecx;                                        // mov [eax + 03h * 4], ecx
	M32((( eax + 4u * 4u ))) = ecx;                                        // mov [eax + 04h * 4], ecx
	M32((( eax + 5u * 4u ))) = edx;                                        // mov [eax + 05h * 4], edx
	M32((( eax + 6u * 4u ))) = ecx;                                        // mov [eax + 06h * 4], ecx
	M32((( eax + 7u * 4u ))) = ecx;                                        // mov [eax + 07h * 4], ecx
	M32((( eax + 8u * 4u ))) = ecx;                                        // mov [eax + 08h * 4], ecx
	M32((( eax + 9u * 4u ))) = ecx;                                        // mov [eax + 09h * 4], ecx
	M32((( eax + 10u * 4u ))) = edx;                                       // mov [eax + 0Ah * 4], edx
	M32((( eax + 11u * 4u ))) = ecx;                                       // mov [eax + 0Bh * 4], ecx
	return;                                                                // ret
}

// Jet2: ?GetTranslate@@YIXPAM@Z
void __fastcall GetTranslate(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	{ double t = (double)MF((( eax + ( 3u * 16u ) + ( 0u * 4u ) ))); FPUSH(t); } // fld dword ptr [eax + (3 * 16) + (0 * 4)]      ; st  <- currentMatrix[3][0]
	edx = M32((( eax + ( 3u * 16u ) + ( 1u * 4u ) )));                     // mov edx, [eax + (3 * 16) + (1 * 4)] ; edx <- currentMatrix[3][1]
	eax = M32((( eax + ( 3u * 16u ) + ( 2u * 4u ) )));                     // mov eax, [eax + (3 * 16) + (2 * 4)] ; eax <- currentMatrix[3][2]
	MF((( ecx + ( 0u * 4u ) ))) = (float)fpu[ft & 7]; ft++;                // fstp dword ptr [ecx + (0 * 4)]                ; out[0] = st
	M32((( ecx + ( 1u * 4u ) ))) = edx;                                    // mov [ecx + (1 * 4)], edx            ; out[1] = edx
	M32((( ecx + ( 2u * 4u ) ))) = eax;                                    // mov [ecx + (2 * 4)], eax            ; out[2] = eax
	return;                                                                // ret
}

// Jet2: ?SetTranslate@@YIXPAM@Z
void __fastcall SetTranslate(float *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	fa = (ecx & ecx);                                                      // test ecx, ecx
	if (fa == 0) goto L_zero_vector;                                       // je short zero_vector
	{ double t = (double)MF((( ecx + 0u * 4u ))); FPUSH(t); }              // fld dword ptr [ecx + 0 * 4]      ; st  <- v[0]
	edx = M32((( ecx + 1u * 4u )));                                        // mov edx, [ecx + 1 * 4] ; edx <- v[1]
	ecx = M32((( ecx + 2u * 4u )));                                        // mov ecx, [ecx + 2 * 4] ; edx <- v[2]
	MF((( eax + ( 3u * 16u ) + ( 0u * 4u ) ))) = (float)fpu[ft & 7]; ft++; // fstp dword ptr [eax + (3 * 16) + (0 * 4)]
	M32((( eax + ( 3u * 16u ) + ( 1u * 4u ) ))) = edx;                     // mov [eax + (3 * 16) + (1 * 4)], edx
	M32((( eax + ( 3u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov [eax + (3 * 16) + (2 * 4)], ecx
	return;                                                                // ret
L_zero_vector:;
	M32((( eax + ( 3u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov [eax + (3 * 16) + (0 * 4)], ecx
	M32((( eax + ( 3u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov [eax + (3 * 16) + (1 * 4)], ecx
	M32((( eax + ( 3u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov [eax + (3 * 16) + (2 * 4)], ecx
	return;                                                                // ret
}

// Jet2: ?InverseMatrix@@YAXXZ
void __cdecl InverseMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm7 = _mm_setzero_ps();                                               // xorps xmm7, xmm7
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm0, [eax + 0 * 16]
	xmm1 = _mm_move_ss(xmm1, PiiiRcpSS(xmm0));                            // rcpss xmm1, xmm0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm0 = _mm_mul_ps(xmm0, xmm1);                                         // mulps xmm0, xmm1
	xmm0 = _mm_move_ss(xmm0, xmm1);                                        // movss xmm0, xmm1 ; discard multiplication?
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm1, [eax + 1 * 16]
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm1, [eax + 2 * 16]
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm1);                 // movaps [eax + 2 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm1, [eax + 3 * 16]
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm1);                 // movaps [eax + 3 * 16], xmm1
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm0, [eax + 1 * 16]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (225u));                             // shufps xmm0, xmm0, 0e1h
	xmm1 = _mm_move_ss(xmm1, PiiiRcpSS(xmm0));                            // rcpss xmm1, xmm0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm0 = _mm_mul_ps(xmm0, xmm1);                                         // mulps xmm0, xmm1
	xmm0 = _mm_move_ss(xmm0, xmm1);                                        // movss xmm0, xmm1 ; discard multiplication?
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm1, [eax + 0 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm1);                 // movaps [eax + 0 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm1, [eax + 2 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm1);                 // movaps [eax + 2 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm1, [eax + 3 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (225u));                             // shufps xmm1, xmm1, 0e1h
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm1);                 // movaps [eax + 3 * 16], xmm1
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (225u));                             // shufps xmm0, xmm0, 0e1h
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm0);                 // movaps [eax + 1 * 16], xmm0
	xmm0 = _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))));           // movaps xmm0, [eax + 2 * 16]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (198u));                             // shufps xmm0, xmm0, 0c6h
	xmm1 = _mm_move_ss(xmm1, PiiiRcpSS(xmm0));                            // rcpss xmm1, xmm0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm0 = _mm_mul_ps(xmm0, xmm1);                                         // mulps xmm0, xmm1
	xmm0 = _mm_move_ss(xmm0, xmm1);                                        // movss xmm0, xmm1 ; discard multiplication?
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))));           // movaps xmm1, [eax + 0 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm1);                 // movaps [eax + 0 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))));           // movaps xmm1, [eax + 1 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm1);                 // movaps [eax + 1 * 16], xmm1
	xmm1 = _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))));           // movaps xmm1, [eax + 3 * 16]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	xmm2 = _mm_move_ss(xmm2, xmm1);                                        // movss xmm2, xmm1
	xmm1 = _mm_move_ss(xmm1, xmm7);                                        // movss xmm1, xmm7
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm2 = _mm_mul_ps(xmm2, xmm0);                                         // mulps xmm2, xmm0
	xmm1 = _mm_sub_ps(xmm1, xmm2);                                         // subps xmm1, xmm2
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (198u));                             // shufps xmm1, xmm1, 0c6h
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm1);                 // movaps [eax + 3 * 16], xmm1
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (198u));                             // shufps xmm0, xmm0, 0c6h
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm0);                 // movaps [eax + 2 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?TransposeMatrix@@YAXXZ
void __cdecl TransposeMatrix() {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	ecx = M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) )));                     // mov ecx, [eax + (0 * 16) + (1 * 4)]      ; ecx = currentMatrix[0][1]
	edx = M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) )));                     // mov edx, [eax + (1 * 16) + (0 * 4)]      ; edx = currentMatrix[1][0]
	M32((( eax + ( 1u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov      [eax + (1 * 16) + (0 * 4)], ecx ; currentMatrix[1][0] = ecx
	M32((( eax + ( 0u * 16u ) + ( 1u * 4u ) ))) = edx;                     // mov      [eax + (0 * 16) + (1 * 4)], edx ; currentMatrix[0][1] = edx
	ecx = M32((( eax + ( 0u * 16u ) + ( 2u * 4u ) )));                     // mov ecx, [eax + (0 * 16) + (2 * 4)]      ; ecx = currentMatrix[0][2]
	edx = M32((( eax + ( 2u * 16u ) + ( 0u * 4u ) )));                     // mov edx, [eax + (2 * 16) + (0 * 4)]      ; edx = currentMatrix[2][0]
	M32((( eax + ( 2u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov      [eax + (2 * 16) + (0 * 4)], ecx ; currentMatrix[2][0] = ecx
	M32((( eax + ( 0u * 16u ) + ( 2u * 4u ) ))) = edx;                     // mov      [eax + (0 * 16) + (2 * 4)], edx ; currentMatrix[0][2] = edx
	ecx = M32((( eax + ( 0u * 16u ) + ( 3u * 4u ) )));                     // mov ecx, [eax + (0 * 16) + (3 * 4)]      ; ecx = currentMatrix[0][3]
	edx = M32((( eax + ( 3u * 16u ) + ( 0u * 4u ) )));                     // mov edx, [eax + (3 * 16) + (0 * 4)]      ; edx = currentMatrix[3][0]
	M32((( eax + ( 3u * 16u ) + ( 0u * 4u ) ))) = ecx;                     // mov      [eax + (3 * 16) + (0 * 4)], ecx ; currentMatrix[3][0] = ecx
	M32((( eax + ( 0u * 16u ) + ( 3u * 4u ) ))) = edx;                     // mov      [eax + (0 * 16) + (3 * 4)], edx ; currentMatrix[0][3] = edx
	ecx = M32((( eax + ( 1u * 16u ) + ( 2u * 4u ) )));                     // mov ecx, [eax + (1 * 16) + (2 * 4)]      ; ecx = currentMatrix[1][2]
	edx = M32((( eax + ( 2u * 16u ) + ( 1u * 4u ) )));                     // mov edx, [eax + (2 * 16) + (1 * 4)]      ; edx = currentMatrix[2][1]
	M32((( eax + ( 2u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov      [eax + (2 * 16) + (1 * 4)], ecx ; currentMatrix[2][1] = ecx
	M32((( eax + ( 1u * 16u ) + ( 2u * 4u ) ))) = edx;                     // mov      [eax + (1 * 16) + (2 * 4)], edx ; currentMatrix[1][2] = edx
	ecx = M32((( eax + ( 1u * 16u ) + ( 3u * 4u ) )));                     // mov ecx, [eax + (1 * 16) + (3 * 4)]      ; ecx = currentMatrix[1][3]
	edx = M32((( eax + ( 3u * 16u ) + ( 1u * 4u ) )));                     // mov edx, [eax + (3 * 16) + (1 * 4)]      ; edx = currentMatrix[3][1]
	M32((( eax + ( 3u * 16u ) + ( 1u * 4u ) ))) = ecx;                     // mov      [eax + (3 * 16) + (1 * 4)], ecx ; currentMatrix[3][1] = ecx
	M32((( eax + ( 1u * 16u ) + ( 3u * 4u ) ))) = edx;                     // mov      [eax + (1 * 16) + (3 * 4)], edx ; currentMatrix[1][3] = edx
	ecx = M32((( eax + ( 2u * 16u ) + ( 3u * 4u ) )));                     // mov ecx, [eax + (2 * 16) + (3 * 4)]      ; ecx = currentMatrix[2][3]
	edx = M32((( eax + ( 3u * 16u ) + ( 2u * 4u ) )));                     // mov edx, [eax + (3 * 16) + (2 * 4)]      ; edx = currentMatrix[3][2]
	M32((( eax + ( 3u * 16u ) + ( 2u * 4u ) ))) = ecx;                     // mov      [eax + (3 * 16) + (2 * 4)], ecx ; currentMatrix[3][2] = ecx
	M32((( eax + ( 2u * 16u ) + ( 3u * 4u ) ))) = edx;                     // mov      [eax + (2 * 16) + (3 * 4)], edx ; currentMatrix[2][3] = edx
	return;                                                                // ret
}

// Jet2: ?TranslateX@@YAXM@Z
void __cdecl TranslateX(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?TranslateY@@YAXM@Z
void __cdecl TranslateY(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm0, [eax + 1 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?TranslateZ@@YAXM@Z
void __cdecl TranslateZ(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm0, [eax + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 3u * 16u ))))); // addps xmm0, [eax + 3 * 16]
	_mm_storeu_ps((float *)P((( eax + 3u * 16u ))), xmm0);                 // movaps [eax + 3 * 16], xmm0
	return;                                                                // ret
}
