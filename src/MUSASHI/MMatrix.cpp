/* JSRF Decompilation: MUSASHI/MMatrix.cpp
Smilebit's stack-based matrix math library.

The idea is that there's a stack of matrices, and the various functions can
push new ones onto the stack, pop the top matrix from the stack, or perform
calculations with the matrix on top of the stack (potentially modifying it in
place).

The functions not using __stdcall were written in assembly: MatrixStack.asm and
MatrixQuaternions.asm, around the C functions here. The fill between them is an assembler's.
The two constant tables are read only by them.
*/

#pragma code_seg("MMATRIX")

#include <stddef.h>
#include <xtl.h>
#include "MMatrix.hpp"

// Address: 0x001E0ED0
extern __declspec(align(16)) float const g_zeroVector[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

// Address: 0x001E0EE0
// Declared as DWORD because -0.f still emits a positive zero, and the type
// doesn't matter since it's only accessed via asm
extern __declspec(align(16)) DWORD const g_fNegZeros[] = { 0x80000000, 0x80000000, 0x80000000, 0x80000000 };

// Address: 0x001E0EF0
extern float const g_fThrees[] = { 3.3333f, 0.3f };

// Address: 0x00264BD8
float g_MMatrixScratchVectors[2][4] = {0};

// Address: 0x00264BF8
SMVersion g_MMatrixVersion = {0};

extern MGLSINCOS * s_lpSinCosTable;

// Address: 0x00264BFC
float * * g_lplpCurrentMatrixExported = {0};

// Address: 0x00264C00
float * g_lpMatrixStackBaseExported = {0};

// Address: 0x00264C04
float * * g_lplpCurrentMatrix = {0};

// Address: 0x00264C08
float * g_lpMatrixStackBase = {0};

// Address: 0x00264C0C
float * g_lpMatrixStackAllocation = {0};

// Address: 0x00264C10
float * g_lpMatrixStackHead = {0};

// Address: 0x001BB690
// Status: matching
// Quality: stand-in (the matrices are set up in a guarded countdown loop with a walked pointer where a plain loop belongs)
HRESULT __stdcall MMatrix_Initialize(DWORD dwMatrixCount) {
/*
Initialize the matrix stack used by MMatrix functions, allocating as many
matrices for it as requested

Actually allocates slightly more than requested and sets the head of
the stack two elements above the base.  These extra matrices "under"
the stack appear to be used as scratch space by MMatrix functions.
*/
	// Allocate matrices
	DWORD  i    = (dwMatrixCount + 1) & 0xFFFFFFFE; // Round up
	FLOAT *mats = (FLOAT *)VirtualAlloc(
		NULL,
		(i + 2) * (sizeof *mats) * 16,
		MEM_COMMIT|MEM_RESERVE,
		PAGE_READWRITE
	);
	if (mats != NULL) {
		FLOAT *mat = mats + 2 * 16;

		// Initialize each matrix to identity
		if (i > 0) for (; i > 0; i--) {
			FLOAT *entry = mat;

			for (DWORD j = 0; j < 16; j++) {
				*entry  = 0;
				entry  += 1;
			}

			mat[15] = 1;
			mat[10] = 1;
			mat[ 5] = 1;
			mat[ 0] = 1;
			mat += 16;
		}

		// Assign to g_matrices for later access
		g_lpMatrixStackAllocation = mats;
		g_lpMatrixStackHead       = mats + 32;
		g_lpMatrixStackBase       = mats;
		g_lplpCurrentMatrix       = &g_lpMatrixStackHead;

		return ERROR_SUCCESS;
	}

	return E_OUTOFMEMORY;
}

// Address: 0x001BB720
// Status: matching
void __stdcall MMatrix_Uninitialize() {
	if (g_lpMatrixStackAllocation != NULL) {
		VirtualFree(g_lpMatrixStackAllocation, 0, MEM_RELEASE);
		g_lpMatrixStackAllocation = NULL;
	}

	g_lpMatrixStackBase = NULL;
	g_lplpCurrentMatrix = NULL;
}

// Address: 0x001BB750
// Status: matching
// Quality: stand-in (the version is written as one DWORD through a cast where its members belong)
SMVersion * __stdcall MMatrix_ExportLibrary() {
/* Save the values of a couple MMatrix globals
Seems to serve to save the state of the matrix stack.
*/
	g_lplpCurrentMatrixExported  = g_lplpCurrentMatrix;
	*((DWORD*)&g_MMatrixVersion) = 0x200;
	g_lpMatrixStackBaseExported  = g_lpMatrixStackBase;
	return &g_MMatrixVersion;
}

// Address: 0x001BB780
// Status: matching
// Quality: stand-in (the version's second half is read as a WORD through a cast where its member belongs)
DWORD __stdcall MMatrix_ImportLibrary(SMMatrixExport * lpState) {
/* Set the values of a couple MMatrix globals
Seems to serve to restore the state of the matrix stack.  A version check is
included, seeming to suggest one could build in multiple versions
simultaneously, and this would protect against saving the state of one and
restoring it into another.
*/
	if (*((WORD*)&lpState->m_Version+1) == 0) {
		if ((lpState->m_Version).m_cVersionMajor == 2) {
			g_lplpCurrentMatrix = lpState->m_lplpCurrentMatrix;
			g_lpMatrixStackBase = lpState->m_lpMatrixStack;
			return S_OK;
		} else return E_FAIL;
	} else return E_UNEXPECTED;

}
