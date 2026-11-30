/* JSRF Decompilation: MUSASHI/CollisionPlane.cpp
Object 0x0014B7A0-0x0014C29F: MUSASHI's collision geometry helpers (sphere and line tests, a
triangle containment test, plane and line construction). Smilebit wrote these in SSE assembly:
the register use (xmm4-xmm6 skipping xmm3, xmm7 as a spare) and the hand-placed early exits are
not compiler output, so the bodies are __asm blocks like MMatrix. They are __declspec(naked)
because several contain their own `push ebx` or `ret N`, and the compiler's own epilogue would
double them.

Evidence for the edges. 0x0014BCB0 tail-jumps into 0x0014B9B0, 0x0014BAB0 and 0x0014BBB0, and
0x0014BE70 into 0x0014BD80 (callers lie below callees, the rule of docs/layout.md, but these
are jumps from inline assembly, which the compiler cannot see, so the order is the author's).
0x0014B860, 0x0014BD00 and 0x0014BE90 all write their float result to the scratch float at
0x00264B80 before pushing it on the x87 stack (the x87 return of a float is the original's
convention for these). The initialized data 0x0022E57C-0x0022E588 (an abs mask, 0.0078f, 1.0f,
the mask again) ends where MMath's g_dwRandom begins (0x0022E58C), and the constants
0x001E0E90-0x001E0E98 (the same three values in .rdata) end where FRandom's 1/65536 starts
(0x001E0E9C); the next function, SeedRandom (0x0014C2A0), is the first user of g_dwRandom, so
the object ends at 0x0014C29F and MMath.cpp starts there.

Every routine ends in `ALIGN 16`. The original pads each routine to 16 bytes with the
assembler's `jmp`/`lea` alignment filler (not int3), and the blocks inside a routine are
aligned the same way (the routines with early exits, 0x0014B9B0 on). Without the trailing
ALIGN the next routine would not start on a 16-byte boundary in our object, so the alignment
inside it would come out different, and match.py would note foreign code after each function.

The two copies of the constants (one writable, one const) are used by different functions:
0x0014BCB0 and 0x0014BE90 read the .data ones, 0x0014C250 the .rdata ones. They look like a
file-scope `float` and a `const float` of the same value; kept as separate symbols because the
bytes of each user pin which one it reads.
*/

#include "CollisionPlane.hpp"

#include <xtl.h>

// Address: 0x001E0E90
const float g_tolerance = 0.0078f;
// Address: 0x001E0E94
const float g_one = 1.0f;
// Address: 0x001E0E98
const DWORD g_absMask = 0x7FFFFFFF;

// Address: 0x0022E57C
DWORD g_absMaskData = 0x7FFFFFFF;
// Address: 0x0022E580
float g_toleranceData = 0.0078f;
// Address: 0x0022E584
float g_oneData = 1.0f;
// Address: 0x0022E588
DWORD g_absMaskData2_MAYBE = 0x7FFFFFFF;

extern unsigned int g_dwRandom;
// Address: 0x0022E58C
unsigned int g_dwRandom = 1;


// Address: 0x00264B7C
// Layout: stand-in (four bytes of the original's .bss that no code reads, between the USB stack's IsrEntryCount
// and the scratch float; an 8-aligned .bss of this object would place the float there as well)
DWORD g_scratchDword_MAYBE = 0;
// Address: 0x00264B80
float g_scratchFloat = 0;

// Address: 0x0014B7A0
// Status: matching
__declspec(naked) BOOL __fastcall SpheresOverlap(float * out, float * sphereA, float * sphereB) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [edx]
	subss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [edx+4]
	subss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [edx+8]
	subss xmm2, dword ptr [eax+8]
	movss xmm3, dword ptr [edx+0xc]
	addss xmm3, dword ptr [eax+0xc]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	mulss xmm3, xmm3
	addss xmm0, xmm1
	addss xmm0, xmm2
	test ecx, ecx
	je L_14B7EA
	movss dword ptr [ecx], xmm0
L_14B7EA:
	xor ecx, ecx
	mov eax, 1
	comiss xmm0, xmm3
	cmova eax, ecx
	ret 4
	ALIGN 16
}
}

// Address: 0x0014B800
// Status: matching
__declspec(naked) BOOL __fastcall IsPointBetween(float * segment, float * point) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	movss xmm3, dword ptr [ecx+0x20]
	movss xmm4, dword ptr [ecx+0x24]
	movss xmm5, dword ptr [ecx+0x28]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	subss xmm3, dword ptr [edx]
	subss xmm4, dword ptr [edx+4]
	subss xmm5, dword ptr [edx+8]
	mulss xmm0, xmm3
	mulss xmm1, xmm4
	mulss xmm2, xmm5
	addss xmm0, xmm1
	xorps xmm6, xmm6
	addss xmm0, xmm2
	comiss xmm0, xmm6
	ja L_14B85B
	mov eax, 1
	ret
L_14B85B:
	xor eax, eax
	ret
	ALIGN 16
}
}

// Address: 0x0014B860
// Status: matching
__declspec(naked) float __fastcall DistanceToLine(float * out, float * point, float * line) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	subss xmm0, dword ptr [edx]
	subss xmm1, dword ptr [edx+4]
	subss xmm2, dword ptr [edx+8]
	movss xmm4, dword ptr [eax+0x10]
	movss xmm5, dword ptr [eax+0x14]
	movss xmm6, dword ptr [eax+0x18]
	mulss xmm0, xmm4
	mulss xmm1, xmm5
	mulss xmm2, xmm6
	addss xmm1, xmm0
	addss xmm1, xmm2
	xorps xmm0, xmm0
	subss xmm0, xmm1
	mulss xmm4, xmm0
	mulss xmm5, xmm0
	mulss xmm6, xmm0
	addss xmm4, dword ptr [eax]
	addss xmm5, dword ptr [eax+4]
	addss xmm6, dword ptr [eax+8]
	test ecx, ecx
	je L_14B8D6
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
L_14B8D6:
	subss xmm4, dword ptr [edx]
	subss xmm5, dword ptr [edx+4]
	subss xmm6, dword ptr [edx+8]
	mulss xmm4, xmm4
	mulss xmm5, xmm5
	mulss xmm6, xmm6
	addss xmm4, xmm5
	addss xmm4, xmm6
	sqrtss xmm4, xmm4
	movss dword ptr [g_scratchFloat], xmm4
	fld dword ptr [g_scratchFloat]
	ret 4
	ALIGN 16
}
}

// Address: 0x0014B910
// Status: matching
__declspec(naked) void __cdecl MakeSegment(float * out, float * start, float * end) {
__asm {
	mov eax, dword ptr [esp+8]
	mov ecx, dword ptr [esp+0xc]
	mov edx, dword ptr [esp+4]
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	movss xmm4, dword ptr [ecx]
	movss xmm5, dword ptr [ecx+4]
	movss xmm6, dword ptr [ecx+8]
	movss dword ptr [edx], xmm0
	movss dword ptr [edx+4], xmm1
	movss dword ptr [edx+8], xmm2
	movss dword ptr [edx+0x20], xmm4
	movss dword ptr [edx+0x24], xmm5
	movss dword ptr [edx+0x28], xmm6
	subss xmm4, xmm0
	subss xmm5, xmm1
	subss xmm6, xmm2
	movss xmm0, xmm4
	movss xmm1, xmm5
	movss xmm2, xmm6
	mulss xmm4, xmm4
	mulss xmm5, xmm5
	mulss xmm6, xmm6
	addss xmm4, xmm5
	addss xmm4, xmm6
	rsqrtss xmm4, xmm4
	mulss xmm0, xmm4
	mulss xmm1, xmm4
	mulss xmm2, xmm4
	movss dword ptr [edx+0x10], xmm0
	movss dword ptr [edx+0x14], xmm1
	movss dword ptr [edx+0x18], xmm2
	ret
	ALIGN 16
}
}

// Address: 0x0014B9B0
// Status: matching
__declspec(naked) BOOL __fastcall IsInTriangleYZ(float * triangle, float * point) {
__asm {
	movss xmm0, dword ptr [ecx+4]
	movss xmm1, dword ptr [ecx+8]
	mov eax, dword ptr [ecx+0x20]
	movss xmm2, dword ptr [eax+4]
	movss xmm3, dword ptr [eax+8]
	mov eax, dword ptr [ecx+0x24]
	movss xmm4, dword ptr [eax+4]
	movss xmm5, dword ptr [eax+8]
	movss xmm6, dword ptr [edx+4]
	movss xmm7, dword ptr [edx+8]
	subss xmm0, xmm6
	subss xmm1, xmm7
	subss xmm2, xmm6
	subss xmm3, xmm7
	subss xmm4, xmm6
	subss xmm5, xmm7
	movss xmm7, dword ptr [ecx+0x10]
	xorps xmm6, xmm6
	comiss xmm7, xmm6
	jb L_14BA50
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	jb L_14BAA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	jb L_14BAA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	jb L_14BAA0
	mov eax, 1
	ret
	ALIGN 16
L_14BA50:
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	ja L_14BAA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	ja L_14BAA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	ja L_14BAA0
	mov eax, 1
	ret
	ALIGN 16
L_14BAA0:
	xor eax, eax
	ret
	ALIGN 16
}
}

// Address: 0x0014BAB0
// Status: matching
__declspec(naked) BOOL __fastcall IsInTriangleXZ(float * triangle, float * point) {
__asm {
	movss xmm0, dword ptr [ecx+8]
	movss xmm1, dword ptr [ecx]
	mov eax, dword ptr [ecx+0x20]
	movss xmm2, dword ptr [eax+8]
	movss xmm3, dword ptr [eax]
	mov eax, dword ptr [ecx+0x24]
	movss xmm4, dword ptr [eax+8]
	movss xmm5, dword ptr [eax]
	movss xmm6, dword ptr [edx+8]
	movss xmm7, dword ptr [edx]
	subss xmm0, xmm6
	subss xmm1, xmm7
	subss xmm2, xmm6
	subss xmm3, xmm7
	subss xmm4, xmm6
	subss xmm5, xmm7
	movss xmm7, dword ptr [ecx+0x14]
	xorps xmm6, xmm6
	comiss xmm7, xmm6
	jb L_14BB50
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	jb L_14BBA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	jb L_14BBA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	jb L_14BBA0
	mov eax, 1
	ret
	ALIGN 16
L_14BB50:
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	ja L_14BBA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	ja L_14BBA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	ja L_14BBA0
	mov eax, 1
	ret
	ALIGN 16
L_14BBA0:
	xor eax, eax
	ret
	ALIGN 16
}
}

// Address: 0x0014BBB0
// Status: matching
__declspec(naked) BOOL __fastcall IsInTriangleXY(float * triangle, float * point) {
__asm {
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	mov eax, dword ptr [ecx+0x20]
	movss xmm2, dword ptr [eax]
	movss xmm3, dword ptr [eax+4]
	mov eax, dword ptr [ecx+0x24]
	movss xmm4, dword ptr [eax]
	movss xmm5, dword ptr [eax+4]
	movss xmm6, dword ptr [edx]
	movss xmm7, dword ptr [edx+4]
	subss xmm0, xmm6
	subss xmm1, xmm7
	subss xmm2, xmm6
	subss xmm3, xmm7
	subss xmm4, xmm6
	subss xmm5, xmm7
	movss xmm7, dword ptr [ecx+0x18]
	xorps xmm6, xmm6
	comiss xmm7, xmm6
	jb L_14BC50
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	jb L_14BCA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	jb L_14BCA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	jb L_14BCA0
	mov eax, 1
	ret
	ALIGN 16
L_14BC50:
	movss xmm6, xmm0
	movss xmm7, xmm1
	mulss xmm6, xmm3
	mulss xmm7, xmm2
	comiss xmm6, xmm7
	ja L_14BCA0
	movss xmm6, xmm2
	movss xmm7, xmm3
	mulss xmm6, xmm5
	mulss xmm7, xmm4
	comiss xmm6, xmm7
	ja L_14BCA0
	movss xmm6, xmm4
	movss xmm7, xmm5
	mulss xmm6, xmm1
	mulss xmm7, xmm0
	comiss xmm6, xmm7
	ja L_14BCA0
	mov eax, 1
	ret
	ALIGN 16
L_14BCA0:
	xor eax, eax
	ret
	ALIGN 16
}
}

// Address: 0x0014BCB0
// Status: matching
__declspec(naked) BOOL __fastcall IsInTriangle(float * triangle, float * point) {
__asm {
	movss xmm3, dword ptr [g_absMaskData]
	movss xmm0, dword ptr [ecx+0x10]
	movss xmm1, dword ptr [ecx+0x14]
	movss xmm2, dword ptr [ecx+0x18]
	andps xmm0, xmm3
	andps xmm1, xmm3
	andps xmm2, xmm3
	comiss xmm0, xmm1
	jb L_14BCE0
	comiss xmm0, xmm2
	jb L_14BCF0
	jmp IsInTriangleYZ
	ALIGN 16
L_14BCE0:
	comiss xmm1, xmm2
	jb L_14BCF0
	jmp IsInTriangleXZ
	ALIGN 16
L_14BCF0:
	jmp IsInTriangleXY
	ALIGN 16
}
}

// Address: 0x0014BD00
// Status: matching
__declspec(naked) float __fastcall DistanceToPlane(float * out, float * point, float * plane) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [eax+0x10]
	movss xmm1, dword ptr [eax+0x14]
	movss xmm2, dword ptr [eax+0x18]
	movss xmm3, dword ptr [eax+0xc]
	movss xmm4, xmm0
	movss xmm5, xmm1
	movss xmm6, xmm2
	mulss xmm0, dword ptr [edx]
	mulss xmm1, dword ptr [edx+4]
	mulss xmm2, dword ptr [edx+8]
	addss xmm0, xmm1
	addss xmm0, xmm2
	subss xmm3, xmm0
	movss dword ptr [g_scratchFloat], xmm3
	test ecx, ecx
	je L_14BD72
	mulss xmm4, xmm3
	mulss xmm5, xmm3
	mulss xmm6, xmm3
	addss xmm4, dword ptr [edx]
	addss xmm5, dword ptr [edx+4]
	addss xmm6, dword ptr [edx+8]
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
L_14BD72:
	fld dword ptr [g_scratchFloat]
	fabs
	ret 4
	ALIGN 16
}
}

// Address: 0x0014BD80
// Status: matching
__declspec(naked) void __cdecl MakePlane(float * out, float * vertexA, float * vertexB, float * vertexC) {
__asm {
	mov eax, dword ptr [esp+8]
	mov edx, dword ptr [esp+0xc]
	mov ecx, dword ptr [esp+0x10]
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss xmm4, dword ptr [ecx]
	movss xmm5, dword ptr [ecx+4]
	movss xmm6, dword ptr [ecx+8]
	subss xmm4, xmm0
	subss xmm5, xmm1
	subss xmm6, xmm2
	subss xmm0, dword ptr [eax]
	subss xmm1, dword ptr [eax+4]
	subss xmm2, dword ptr [eax+8]
	mov edx, dword ptr [esp+4]
	push ebx
	mov ebx, dword ptr [eax+4]
	mov ecx, dword ptr [eax+8]
	mov eax, dword ptr [eax]
	mov dword ptr [edx+4], ebx
	mov dword ptr [edx+8], ecx
	mov dword ptr [edx], eax
	pop ebx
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
	movss xmm4, xmm1
	movss xmm5, xmm2
	movss xmm6, xmm0
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	rsqrtss xmm0, xmm0
	mulss xmm4, xmm0
	mulss xmm5, xmm0
	mulss xmm6, xmm0
	movss xmm0, dword ptr [edx]
	movss xmm1, dword ptr [edx+4]
	movss xmm2, dword ptr [edx+8]
	movss dword ptr [edx+0x10], xmm4
	movss dword ptr [edx+0x14], xmm5
	movss dword ptr [edx+0x18], xmm6
	mulss xmm0, xmm4
	mulss xmm1, xmm5
	mulss xmm2, xmm6
	addss xmm0, xmm1
	addss xmm0, xmm2
	movss dword ptr [edx+0xc], xmm0
	ret
	ALIGN 16
}
}

// Address: 0x0014BE70
// Status: matching
__declspec(naked) void __cdecl MakeTriangle(float * plane, float * cornerA, float * cornerB, float * cornerC) {
__asm {
	mov edx, dword ptr [esp+4]
	mov eax, dword ptr [esp+0xc]
	mov ecx, dword ptr [esp+0x10]
	mov dword ptr [edx+0x20], eax
	mov dword ptr [edx+0x24], ecx
	jmp MakePlane
	ALIGN 16
}
}

// Address: 0x0014BE90
// Status: matching
__declspec(naked) float __cdecl DistanceBetweenLines(float * outPointA, float * outPointB, float * lineA, float * lineB) {
__asm {
	mov eax, dword ptr [esp+0xc]
	mov ecx, dword ptr [esp+0x10]
	movss xmm0, dword ptr [eax+0x10]
	movss xmm1, dword ptr [eax+0x14]
	movss xmm2, dword ptr [eax+0x18]
	movss xmm3, dword ptr [g_oneData]
	movss xmm4, dword ptr [g_absMaskData2_MAYBE]
	mulss xmm0, dword ptr [ecx+0x10]
	mulss xmm1, dword ptr [ecx+0x14]
	mulss xmm2, dword ptr [ecx+0x18]
	subss xmm3, dword ptr [g_toleranceData]
	addss xmm0, xmm1
	addss xmm0, xmm2
	movss xmm7, xmm0
	andps xmm0, xmm4
	comiss xmm0, xmm3
	ja L_14C030
	movss xmm0, dword ptr [ecx]
	movss xmm1, dword ptr [ecx+4]
	movss xmm2, dword ptr [ecx+8]
	subss xmm0, dword ptr [eax]
	subss xmm1, dword ptr [eax+4]
	subss xmm2, dword ptr [eax+8]
	movss xmm3, dword ptr [eax+0x10]
	movss xmm4, dword ptr [eax+0x14]
	movss xmm5, dword ptr [eax+0x18]
	mulss xmm3, xmm0
	mulss xmm4, xmm1
	mulss xmm5, xmm2
	addss xmm3, xmm4
	addss xmm3, xmm5
	movss xmm4, dword ptr [ecx+0x10]
	movss xmm5, dword ptr [ecx+0x14]
	movss xmm6, dword ptr [ecx+0x18]
	mulss xmm4, xmm0
	mulss xmm5, xmm1
	mulss xmm6, xmm2
	addss xmm4, xmm5
	addss xmm4, xmm6
	movss xmm0, xmm7
	movss xmm2, xmm7
	movss xmm1, dword ptr [g_oneData]
	mulss xmm0, xmm4
	mulss xmm2, xmm2
	subss xmm3, xmm0
	subss xmm1, xmm2
	divss xmm3, xmm1
	mulss xmm7, xmm3
	subss xmm7, xmm4
	movss xmm0, dword ptr [eax+0x10]
	movss xmm1, dword ptr [eax+0x14]
	movss xmm2, dword ptr [eax+0x18]
	mulss xmm0, xmm3
	mulss xmm1, xmm3
	mulss xmm2, xmm3
	addss xmm0, dword ptr [eax]
	addss xmm1, dword ptr [eax+4]
	addss xmm2, dword ptr [eax+8]
	movss xmm3, dword ptr [ecx+0x10]
	movss xmm4, dword ptr [ecx+0x14]
	movss xmm5, dword ptr [ecx+0x18]
	mulss xmm3, xmm7
	mulss xmm4, xmm7
	mulss xmm5, xmm7
	addss xmm3, dword ptr [ecx]
	addss xmm4, dword ptr [ecx+4]
	addss xmm5, dword ptr [ecx+8]
	mov eax, dword ptr [esp+4]
	mov ecx, dword ptr [esp+8]
	test eax, eax
	je L_14BFE0
	movss dword ptr [eax], xmm0
	movss dword ptr [eax+4], xmm1
	movss dword ptr [eax+8], xmm2
L_14BFE0:
	test ecx, ecx
	je L_14BFF2
	movss dword ptr [ecx], xmm3
	movss dword ptr [ecx+4], xmm4
	movss dword ptr [ecx+8], xmm5
L_14BFF2:
	subss xmm3, xmm0
	subss xmm4, xmm1
	subss xmm5, xmm2
	mulss xmm3, xmm3
	mulss xmm4, xmm4
	mulss xmm5, xmm5
	addss xmm3, xmm4
	addss xmm3, xmm5
	sqrtss xmm3, xmm3
	movss dword ptr [g_scratchFloat], xmm3
	fld dword ptr [g_scratchFloat]
	ret
	ALIGN 16
L_14C030:
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	movss xmm3, xmm0
	movss xmm4, xmm1
	movss xmm5, xmm2
	subss xmm3, dword ptr [ecx]
	subss xmm4, dword ptr [ecx+4]
	subss xmm5, dword ptr [ecx+8]
	mulss xmm3, dword ptr [ecx+0x10]
	mulss xmm4, dword ptr [ecx+0x14]
	mulss xmm5, dword ptr [ecx+0x18]
	addss xmm3, xmm4
	addss xmm3, xmm5
	movss xmm4, dword ptr [ecx+0x10]
	movss xmm5, dword ptr [ecx+0x14]
	movss xmm6, dword ptr [ecx+0x18]
	mulss xmm4, xmm3
	mulss xmm5, xmm3
	mulss xmm6, xmm3
	addss xmm4, dword ptr [ecx]
	addss xmm5, dword ptr [ecx+4]
	addss xmm6, dword ptr [ecx+8]
	mov eax, dword ptr [esp+4]
	mov ecx, dword ptr [esp+8]
	test eax, eax
	je L_14C0B2
	movss dword ptr [eax], xmm0
	movss dword ptr [eax+4], xmm1
	movss dword ptr [eax+8], xmm2
L_14C0B2:
	test ecx, ecx
	je L_14C0C4
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
L_14C0C4:
	subss xmm0, xmm4
	subss xmm1, xmm5
	subss xmm2, xmm6
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm1
	addss xmm0, xmm2
	sqrtss xmm0, xmm0
	movss dword ptr [g_scratchFloat], xmm0
	fld dword ptr [g_scratchFloat]
	ret
	ALIGN 16
}
}

// Address: 0x0014C100
// Status: matching
__declspec(naked) BOOL __fastcall IntersectLinePlane(float * out, float * line, float * plane) {
__asm {
	mov eax, dword ptr [esp+4]
	movss xmm0, dword ptr [eax+0x10]
	movss xmm1, dword ptr [eax+0x14]
	movss xmm2, dword ptr [eax+0x18]
	movss xmm4, xmm0
	movss xmm5, xmm1
	movss xmm6, xmm2
	mulss xmm0, dword ptr [edx+0x10]
	mulss xmm1, dword ptr [edx+0x14]
	mulss xmm2, dword ptr [edx+0x18]
	addss xmm0, xmm1
	addss xmm0, xmm2
	xorps xmm7, xmm7
	comiss xmm0, xmm7
	je L_14C1B0
	rcpss xmm0, xmm0
	mulss xmm4, dword ptr [edx]
	mulss xmm5, dword ptr [edx+4]
	mulss xmm6, dword ptr [edx+8]
	movss xmm3, dword ptr [eax+0xc]
	addss xmm4, xmm5
	addss xmm4, xmm6
	subss xmm3, xmm4
	mulss xmm3, xmm0
	movss xmm4, dword ptr [edx+0x10]
	movss xmm5, dword ptr [edx+0x14]
	movss xmm6, dword ptr [edx+0x18]
	mulss xmm4, xmm3
	mulss xmm5, xmm3
	mulss xmm6, xmm3
	addss xmm4, dword ptr [edx]
	addss xmm5, dword ptr [edx+4]
	addss xmm6, dword ptr [edx+8]
	movss dword ptr [ecx], xmm4
	movss dword ptr [ecx+4], xmm5
	movss dword ptr [ecx+8], xmm6
	mov eax, 1
	ret 4
	ALIGN 16
L_14C1B0:
	xor eax, eax
	ret 4
	ALIGN 16
}
}

// Address: 0x0014C1C0
// Status: matching
__declspec(naked) void __cdecl MakeLine(float * out, float * start, float * end) {
__asm {
	mov eax, dword ptr [esp+8]
	mov ecx, dword ptr [esp+0xc]
	mov edx, dword ptr [esp+4]
	movss xmm0, dword ptr [eax]
	movss xmm1, dword ptr [eax+4]
	movss xmm2, dword ptr [eax+8]
	movss xmm4, dword ptr [ecx]
	movss xmm5, dword ptr [ecx+4]
	movss xmm6, dword ptr [ecx+8]
	movss dword ptr [edx], xmm0
	movss dword ptr [edx+4], xmm1
	movss dword ptr [edx+8], xmm2
	subss xmm4, xmm0
	subss xmm5, xmm1
	subss xmm6, xmm2
	movss xmm0, xmm4
	movss xmm1, xmm5
	movss xmm2, xmm6
	mulss xmm4, xmm4
	mulss xmm5, xmm5
	mulss xmm6, xmm6
	addss xmm4, xmm5
	addss xmm4, xmm6
	rsqrtss xmm4, xmm4
	mulss xmm0, xmm4
	mulss xmm1, xmm4
	mulss xmm2, xmm4
	movss dword ptr [edx+0x10], xmm0
	movss dword ptr [edx+0x14], xmm1
	movss dword ptr [edx+0x18], xmm2
	ret
	ALIGN 16
}
}

// Address: 0x0014C250
// Status: matching
__declspec(naked) BOOL __fastcall AreParallel(float * a, float * b) {
__asm {
	movss xmm0, dword ptr [ecx+0x10]
	movss xmm1, dword ptr [ecx+0x14]
	movss xmm2, dword ptr [ecx+0x18]
	movss xmm3, dword ptr [g_one]
	movss xmm4, dword ptr [g_absMask]
	mulss xmm0, dword ptr [edx+0x10]
	mulss xmm1, dword ptr [edx+0x14]
	mulss xmm2, dword ptr [edx+0x18]
	subss xmm3, dword ptr [g_tolerance]
	addss xmm0, xmm1
	addss xmm0, xmm2
	andps xmm0, xmm4
	comiss xmm0, xmm3
	jb L_14C29C
	mov eax, 1
	ret
L_14C29C:
	xor eax, eax
	ret
	ALIGN 16
}
}



// Address: 0x00264B84
BYTE g_scratchBytes_MAYBE[0x20] = { 0 }; // Layout: stand-in (bytes no code reads, named for the gap they fill)
