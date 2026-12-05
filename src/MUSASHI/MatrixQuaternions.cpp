/* JSRF Decompilation: MUSASHI/MatrixQuaternions.asm, for x64: Smilebit's matrix code, written in x86
   assembly, generated as C++ by tools/asm2c.py: each instruction of the original, in order (see that file). */

#include <xtl.h>
#include "MMatrix.hpp"
#include "MMath.hpp"

// asm2c: the x86 state as C. Every address is below 2 GB (/LARGEADDRESSAWARE:NO), so a register holds one.
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <intrin.h>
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

extern float * g_lpMatrixStackBase;   // MUSASHI/MMatrix.cpp
extern float * * g_lplpCurrentMatrix;   // MUSASHI/MatrixAngles.cpp
// Jet2: ?Quaternion@@YIXPAUMGLQUATERNION@@@Z
void __fastcall Quaternion(struct MGLQUATERNION *p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	ecx = U32(p0);
	edx = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	eax = ecx;                                                             // mov eax, ecx
	ecx = (uint32_t)(1u);                                                  // mov ecx, 1
	xmm4 = _mm_cvtsi32_ss(xmm4, (int32_t)ecx);                             // cvtsi2ss xmm4, ecx
	edx = M32((( edx )));                                                  // mov edx, [edx]
	ecx = M32((( U32(&g_lpMatrixStackBase) )));                            // mov ecx, [?g_lpMatrixStackBase@@3PAMA]
	xmm0 = _mm_load_ss((const float *)P((( eax + 1u * 4u ))));             // movss xmm0, [eax + 1 * 4]
	xmm1 = _mm_load_ss((const float *)P((( eax + 2u * 4u ))));             // movss xmm1, [eax + 2 * 4]
	xmm2 = _mm_load_ss((const float *)P((( eax + 3u * 4u ))));             // movss xmm2, [eax + 3 * 4]
	xmm0 = _mm_mul_ss(xmm0, xmm0);                                         // mulss xmm0, xmm0
	xmm1 = _mm_mul_ss(xmm1, xmm1);                                         // mulss xmm1, xmm1
	xmm2 = _mm_mul_ss(xmm2, xmm2);                                         // mulss xmm2, xmm2
	xmm0 = _mm_add_ss(xmm0, xmm0);                                         // addss xmm0, xmm0
	xmm1 = _mm_add_ss(xmm1, xmm1);                                         // addss xmm1, xmm1
	xmm2 = _mm_add_ss(xmm2, xmm2);                                         // addss xmm2, xmm2
	xmm5 = _mm_move_ss(xmm5, xmm4);                                        // movss xmm5, xmm4
	xmm6 = _mm_move_ss(xmm6, xmm4);                                        // movss xmm6, xmm4
	xmm4 = _mm_sub_ss(xmm4, xmm1);                                         // subss xmm4, xmm1
	xmm5 = _mm_sub_ss(xmm5, xmm2);                                         // subss xmm5, xmm2
	xmm6 = _mm_sub_ss(xmm6, xmm0);                                         // subss xmm6, xmm0
	xmm4 = _mm_sub_ss(xmm4, xmm2);                                         // subss xmm4, xmm2
	xmm5 = _mm_sub_ss(xmm5, xmm0);                                         // subss xmm5, xmm0
	xmm6 = _mm_sub_ss(xmm6, xmm1);                                         // subss xmm6, xmm1
	_mm_store_ss((float *)P((( ecx + ( 0u * 16u ) + ( 0u * 4u ) ))), xmm4); // movss [ecx + (0 * 16) + (0 * 4)], xmm4
	_mm_store_ss((float *)P((( ecx + ( 1u * 16u ) + ( 1u * 4u ) ))), xmm5); // movss [ecx + (1 * 16) + (1 * 4)], xmm5
	_mm_store_ss((float *)P((( ecx + ( 2u * 16u ) + ( 2u * 4u ) ))), xmm6); // movss [ecx + (2 * 16) + (2 * 4)], xmm6
	xmm7 = _mm_load_ss((const float *)P((( eax + 0u * 4u ))));             // movss xmm7, [eax + 0 * 4]
	xmm4 = _mm_load_ss((const float *)P((( eax + 1u * 4u ))));             // movss xmm4, [eax + 1 * 4]
	xmm5 = _mm_load_ss((const float *)P((( eax + 2u * 4u ))));             // movss xmm5, [eax + 2 * 4]
	xmm6 = _mm_load_ss((const float *)P((( eax + 3u * 4u ))));             // movss xmm6, [eax + 3 * 4]
	xmm0 = _mm_move_ss(xmm0, xmm4);                                        // movss xmm0, xmm4
	xmm2 = _mm_move_ss(xmm2, xmm6);                                        // movss xmm2, xmm6
	xmm0 = _mm_mul_ss(xmm0, xmm5);                                         // mulss xmm0, xmm5
	xmm2 = _mm_mul_ss(xmm2, xmm7);                                         // mulss xmm2, xmm7
	xmm0 = _mm_add_ss(xmm0, xmm0);                                         // addss xmm0, xmm0
	xmm2 = _mm_add_ss(xmm2, xmm2);                                         // addss xmm2, xmm2
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	xmm0 = _mm_sub_ss(xmm0, xmm2);                                         // subss xmm0, xmm2
	xmm1 = _mm_add_ss(xmm1, xmm2);                                         // addss xmm1, xmm2
	_mm_store_ss((float *)P((( ecx + ( 0u * 16u ) + ( 1u * 4u ) ))), xmm0); // movss [ecx + (0 * 16) + (1 * 4)], xmm0
	_mm_store_ss((float *)P((( ecx + ( 1u * 16u ) + ( 0u * 4u ) ))), xmm1); // movss [ecx + (1 * 16) + (0 * 4)], xmm1
	xmm0 = _mm_move_ss(xmm0, xmm6);                                        // movss xmm0, xmm6
	xmm2 = _mm_move_ss(xmm2, xmm5);                                        // movss xmm2, xmm5
	xmm0 = _mm_mul_ss(xmm0, xmm4);                                         // mulss xmm0, xmm4
	xmm2 = _mm_mul_ss(xmm2, xmm7);                                         // mulss xmm2, xmm7
	xmm0 = _mm_add_ss(xmm0, xmm0);                                         // addss xmm0, xmm0
	xmm2 = _mm_add_ss(xmm2, xmm2);                                         // addss xmm2, xmm2
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	xmm0 = _mm_sub_ss(xmm0, xmm2);                                         // subss xmm0, xmm2
	xmm1 = _mm_add_ss(xmm1, xmm2);                                         // addss xmm1, xmm2
	_mm_store_ss((float *)P((( ecx + ( 2u * 16u ) + ( 0u * 4u ) ))), xmm0); // movss [ecx + (2 * 16) + (0 * 4)], xmm0
	_mm_store_ss((float *)P((( ecx + ( 0u * 16u ) + ( 2u * 4u ) ))), xmm1); // movss [ecx + (0 * 16) + (2 * 4)], xmm1
	xmm0 = _mm_move_ss(xmm0, xmm5);                                        // movss xmm0, xmm5
	xmm2 = _mm_move_ss(xmm2, xmm4);                                        // movss xmm2, xmm4
	xmm0 = _mm_mul_ss(xmm0, xmm6);                                         // mulss xmm0, xmm6
	xmm2 = _mm_mul_ss(xmm2, xmm7);                                         // mulss xmm2, xmm7
	xmm0 = _mm_add_ss(xmm0, xmm0);                                         // addss xmm0, xmm0
	xmm2 = _mm_add_ss(xmm2, xmm2);                                         // addss xmm2, xmm2
	xmm1 = _mm_move_ss(xmm1, xmm0);                                        // movss xmm1, xmm0
	xmm0 = _mm_sub_ss(xmm0, xmm2);                                         // subss xmm0, xmm2
	xmm1 = _mm_add_ss(xmm1, xmm2);                                         // addss xmm1, xmm2
	_mm_store_ss((float *)P((( ecx + ( 1u * 16u ) + ( 2u * 4u ) ))), xmm0); // movss [ecx + (1 * 16) + (2 * 4)], xmm0
	_mm_store_ss((float *)P((( ecx + ( 2u * 16u ) + ( 1u * 4u ) ))), xmm1); // movss [ecx + (2 * 16) + (1 * 4)], xmm1
	xmm0 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 0u * 4u ) )))); // movss xmm0, [ecx + (0 * 16) + (0 * 4)]
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 1u * 4u ) )))); // movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 0u * 16u ) + ( 2u * 4u ) )))); // movss xmm2, [ecx + (0 * 16) + (2 * 4)]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( edx + 0u * 16u ))))); // mulps xmm0, [edx + 0 * 16]
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( edx + 1u * 16u ))))); // mulps xmm1, [edx + 1 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( edx + 2u * 16u ))))); // mulps xmm2, [edx + 2 * 16]
	xmm0 = _mm_add_ps(xmm0, xmm1);                                         // addps xmm0, xmm1
	xmm0 = _mm_add_ps(xmm0, xmm2);                                         // addps xmm0, xmm2
	xmm1 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 0u * 4u ) )))); // movss xmm1, [ecx + (1 * 16) + (0 * 4)]
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 1u * 4u ) )))); // movss xmm2, [ecx + (1 * 16) + (1 * 4)]
	xmm3 = _mm_load_ss((const float *)P((( ecx + ( 1u * 16u ) + ( 2u * 4u ) )))); // movss xmm3, [ecx + (1 * 16) + (2 * 4)]
	xmm1 = _mm_shuffle_ps(xmm1, xmm1, (0u));                               // shufps xmm1, xmm1, 0
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm1 = _mm_mul_ps(xmm1, _mm_loadu_ps((const float *)P((( edx + 0u * 16u ))))); // mulps xmm1, [edx + 0 * 16]
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( edx + 1u * 16u ))))); // mulps xmm2, [edx + 1 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( edx + 2u * 16u ))))); // mulps xmm3, [edx + 2 * 16]
	xmm1 = _mm_add_ps(xmm1, xmm2);                                         // addps xmm1, xmm2
	xmm1 = _mm_add_ps(xmm1, xmm3);                                         // addps xmm1, xmm3
	xmm2 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 0u * 4u ) )))); // movss xmm2, [ecx + (2 * 16) + (0 * 4)]
	xmm3 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 1u * 4u ) )))); // movss xmm3, [ecx + (2 * 16) + (1 * 4)]
	xmm4 = _mm_load_ss((const float *)P((( ecx + ( 2u * 16u ) + ( 2u * 4u ) )))); // movss xmm4, [ecx + (2 * 16) + (2 * 4)]
	xmm2 = _mm_shuffle_ps(xmm2, xmm2, (0u));                               // shufps xmm2, xmm2, 0
	xmm3 = _mm_shuffle_ps(xmm3, xmm3, (0u));                               // shufps xmm3, xmm3, 0
	xmm4 = _mm_shuffle_ps(xmm4, xmm4, (0u));                               // shufps xmm4, xmm4, 0
	xmm2 = _mm_mul_ps(xmm2, _mm_loadu_ps((const float *)P((( edx + 0u * 16u ))))); // mulps xmm2, [edx + 0 * 16]
	xmm3 = _mm_mul_ps(xmm3, _mm_loadu_ps((const float *)P((( edx + 1u * 16u ))))); // mulps xmm3, [edx + 1 * 16]
	xmm4 = _mm_mul_ps(xmm4, _mm_loadu_ps((const float *)P((( edx + 2u * 16u ))))); // mulps xmm4, [edx + 2 * 16]
	xmm2 = _mm_add_ps(xmm2, xmm3);                                         // addps xmm2, xmm3
	xmm2 = _mm_add_ps(xmm2, xmm4);                                         // addps xmm2, xmm4
	_mm_storeu_ps((float *)P((( edx + 0u * 16u ))), xmm0);                 // movaps [edx + 0 * 16], xmm0
	_mm_storeu_ps((float *)P((( edx + 1u * 16u ))), xmm1);                 // movaps [edx + 1 * 16], xmm1
	_mm_storeu_ps((float *)P((( edx + 2u * 16u ))), xmm2);                 // movaps [edx + 2 * 16], xmm2
	return;                                                                // ret
}

// Jet2: ?ScaleX@@YAXM@Z
void __cdecl ScaleX(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 0u * 16u ))))); // mulps xmm0, [eax + 0 * 16]
	_mm_storeu_ps((float *)P((( eax + 0u * 16u ))), xmm0);                 // movaps [eax + 0 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?ScaleY@@YAXM@Z
void __cdecl ScaleY(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 1u * 16u ))))); // mulps xmm0, [eax + 1 * 16]
	_mm_storeu_ps((float *)P((( eax + 1u * 16u ))), xmm0);                 // movaps [eax + 1 * 16], xmm0
	return;                                                                // ret
}

// Jet2: ?ScaleZ@@YAXM@Z
void __cdecl ScaleZ(float p0) {
	uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
	uint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
	__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
	double fpu[8] = { 0 }; unsigned ft = 0;
	uint32_t stk[64]; uint32_t esp = U32(&stk[56]);
	M32(esp) = 0;   // the return address
	M32(esp + 4u) = FBITS(p0);
	eax = M32((( U32(&g_lplpCurrentMatrix) )));                            // mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	xmm0 = _mm_load_ss((const float *)P((( esp + 1u * 4u ))));             // movss xmm0, [esp + 1 * 4]
	eax = M32((( eax )));                                                  // mov eax, [eax]
	xmm0 = _mm_shuffle_ps(xmm0, xmm0, (0u));                               // shufps xmm0, xmm0, 0
	xmm0 = _mm_mul_ps(xmm0, _mm_loadu_ps((const float *)P((( eax + 2u * 16u ))))); // mulps xmm0, [eax + 2 * 16]
	_mm_storeu_ps((float *)P((( eax + 2u * 16u ))), xmm0);                 // movaps [eax + 2 * 16], xmm0
	return;                                                                // ret
}
