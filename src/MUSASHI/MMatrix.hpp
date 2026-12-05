/* JSRF Decompilation: MUSASHI/MMatrix.hpp
Smilebit's stack-based matrix math library.
*/

#ifndef MMATRIX_HPP
#define MMATRIX_HPP

#include <xtl.h>

// The four floats of a vector or a sphere, as MUSASHI passes them around
struct D3DVECTOR4 {
	float x, y, z, w;
};

// These should be moved to another MUSASHI related object
// [.data]
// Address: 0x0022E5B0
extern D3DVECTOR4* g_lpMMatrix1Vector;

// Address: 0x0022E600
extern float** g_lpMMatrixLookAt;

struct SMVersion { // This should probably be in a more general MUSASHI header
	union {
		DWORD m_dwVersion;
		struct {
			char unused;
			char m_cVersionMajor;
			WORD m_wVersionMinor;
		};
	};
};

struct SMMatrixExport {
	SMVersion     m_Version;
	float     * * m_lplpCurrentMatrix;
	float     *   m_lpMatrixStack;
};

struct MGLTRANSFORMVERTICES {
	float * m_lpfDst;
	float * m_lpfSrc;
	float * m_lpfDstStrideBytes;
	float * m_lpfSrcStrideBytes;
};

struct MGLROTATE {
	float axis[3];
	int   angle;
};

struct MGLQUATERNION {
	float w, x, y, z;
};

struct MGLSINCOS {
	float sin;
	float cos;
};

void                   IdentityMatrix();
void        __fastcall LoadMatrix(float * m);
void        __fastcall StoreMatrix(float * out);
float *                GetCurrentMatrixPointer();
void        __fastcall PushMatrix();
void                   PushIdentityMatrix();
void        __fastcall PopMatrix();
void                   SetTranslateTransformed(float x, float y, float z);
void        __fastcall SetTranslateTransformedCoord(float * v);
void        __fastcall TranslateTransformed(float * v);
void        __fastcall TransformVertex(float * out, float * v);
void        __fastcall TransformVertices(MGLTRANSFORMVERTICES * srcDst, DWORD n);
void        __fastcall TransformNormal(float * out, float * v);
void        __fastcall RotateCoord(int * angles, int order_MAYBE);
void        __fastcall Rotate(MGLROTATE * rotation);
void        __fastcall MultiMatrix(float * m);
void        __fastcall MultiMatrixReverse(float * m);
void        __fastcall LookAt(float * from, float * to, int angle);
void                   Scale(float x, float y, float z);
void        __fastcall ScaleCoord(float * v);
void                   ProportionalScale(float a);
void        __fastcall RotateX(int angle);
void        __fastcall RotateY(int angle);
void        __fastcall RotateZ(int angle);
void                   IdentityRotate();
void        __fastcall GetTranslate(float * out);
void        __fastcall SetTranslate(float * v);
void                   InverseMatrix();
void                   TransposeMatrix();
void                   TranslateX(float a);
void                   TranslateY(float a);
void                   TranslateZ(float a);
HRESULT     __stdcall  MMatrix_Initialize(DWORD dwMatrixCount);
void        __stdcall  MMatrix_Uninitialize();
SMVersion * __stdcall  MMatrix_ExportLibrary();
DWORD       __stdcall  MMatrix_ImportLibrary(SMMatrixExport *lpState);
void        __fastcall Quaternion(MGLQUATERNION * q);
void                   ScaleX(float a);
void                   ScaleY(float a);
void                   ScaleZ(float a);
void                   GetRotationCoord(int * out, int ignored);

#endif
