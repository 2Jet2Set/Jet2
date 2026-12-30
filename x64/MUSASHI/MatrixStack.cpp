/* x64 versions of the assembly in Jet2's MUSASHI/MatrixStack.cpp */
#include "matrixrows.h"

// Address: 0x001BA8A0
void IdentityMatrix() {
	float * m = CurrentMatrix();
	SetIdentityRotation(m);
	m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

// Address: 0x001BA8F0
void __fastcall LoadMatrix(D3DMATRIX * matrix) {
	const float * f = &matrix->_11;
	float * m = CurrentMatrix();
	__m128 r0 = Row(f, 0), r1 = Row(f, 1), r2 = Row(f, 2), r3 = Row(f, 3);
	SetRow(m, 0, r0); SetRow(m, 1, r1); SetRow(m, 2, r2); SetRow(m, 3, r3);
}

// Address: 0x001BA950
// Copy the top of the matrix stack to out
void __fastcall StoreMatrix(D3DMATRIX * out) {
	float * f = &out->_11;
	float * m = CurrentMatrix();
	__m128 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	SetRow(f, 0, r0); SetRow(f, 1, r1); SetRow(f, 2, r2); SetRow(f, 3, r3);
}

// Address: 0x001BA9B0
float * GetCurrentMatrixPointer() {
	return CurrentMatrix();
}

// Address: 0x001BA9C0
// Push a new matrix onto the stack, a copy of the previous top
void __fastcall PushMatrix() {
	float * __ptr32 * slot = g_lplpCurrentMatrix;   // 32-bit slot, converted by the offset builds (build.py)
	float * m = *slot;
	float * pushed = m + 16;
	*slot = pushed;
	__m128 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	SetRow(pushed, 0, r0); SetRow(pushed, 1, r1); SetRow(pushed, 2, r2); SetRow(pushed, 3, r3);
}

// Address: 0x001BAA00
// Push an identity matrix onto the stack
void PushIdentityMatrix() {
	float * __ptr32 * slot = g_lplpCurrentMatrix;   // see PushMatrix
	float * m = *slot + 16;
	*slot = m;
	SetIdentityRotation(m);
	m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

// Address: 0x001BAA50
// Remove the top of the matrix stack
void __fastcall PopMatrix() throw() {
	float * __ptr32 * slot = g_lplpCurrentMatrix;   // see PushMatrix
	*slot = *slot - 16;
}

// Address: 0x001BAA60
// Set the translation to (x, y, z) taken through the matrix: row 3 + x * row 0 + (y * row 1 + z * row 2)
void Translate(float xBy, float yBy, float zBy) {
	float * m = CurrentMatrix();
	__m128 x = _mm_mul_ps(Splat(xBy), Row(m, 0));
	__m128 y = _mm_mul_ps(Splat(yBy), Row(m, 1));
	__m128 z = _mm_mul_ps(Splat(zBy), Row(m, 2));
	x = _mm_add_ps(x, Row(m, 3));
	y = _mm_add_ps(y, z);
	SetRow(m, 3, _mm_add_ps(x, y));
}

// Address: 0x001BAAA0
void __fastcall TranslateCoord(D3DVECTOR * vector) {
	float * m = CurrentMatrix();
	__m128 x = Splat(vector->x), y = Splat(vector->y), z = Splat(vector->z);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	x = _mm_add_ps(x, Row(m, 3));
	y = _mm_add_ps(y, z);
	SetRow(m, 3, _mm_add_ps(x, y));
}

// Address: 0x001BAAE0
// Subtract v, taken through the matrix, from the translation: row 3 - x * row 0 - (y * row 1 + z * row 2)
void __fastcall TranslateNegativeCoord(D3DVECTOR * vector) {
	float * m = CurrentMatrix();
	__m128 x = Splat(vector->x), y = Splat(vector->y), z = Splat(vector->z);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	__m128 t = Row(m, 3);
	t = _mm_sub_ps(t, x);
	y = _mm_add_ps(y, z);
	SetRow(m, 3, _mm_sub_ps(t, y));
}

// Address: 0x001BAB20
// Transform v by the matrix into out. NULL is the zero vector, which gives the translation.
void __fastcall TransformVertex(D3DVECTOR * out, D3DVECTOR * v) {
	float * m = CurrentMatrix();
	if (v == NULL) {
		float x = m[12], y = m[13], z = m[14];
		out->x = x; out->y = y; out->z = z;
		return;
	}
	__m128 x = Splat(v->x), y = Splat(v->y), z = Splat(v->z);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	x = _mm_add_ps(x, Row(m, 3));
	y = _mm_add_ps(y, z);
	x = _mm_add_ps(x, y);
	StoreVector(out, x);
}

// Address: 0x001BABA0
// Transform n 3D vectors from src to dst, stepping by their strides in bytes. Writes four floats per vertex, the last
// being the matrix's own (1 if affine). n is decremented before the test, so 0 means 2^32 vertices.
void __fastcall TransformVertices(MGLTRANSFORMVERTICES * srcDst, DWORD n) {
	char * dst = (char *)srcDst->m_lpDst;
	const char * src = (const char *)srcDst->m_lpSrc;
	INT_PTR dstStride = (int)(size_t)srcDst->m_dwDstStrideBytes;
	INT_PTR srcStride = (int)(size_t)srcDst->m_dwSrcStrideBytes;
	const float * m = CurrentMatrix();
	do {
		const float * v = (const float *)src;
		__m128 x = Splat(v[0]), y = Splat(v[1]), z = Splat(v[2]);
		x = _mm_mul_ps(x, Row(m, 0));
		y = _mm_mul_ps(y, Row(m, 1));
		z = _mm_mul_ps(z, Row(m, 2));
		x = _mm_add_ps(x, Row(m, 3));
		y = _mm_add_ps(y, z);
		x = _mm_add_ps(x, y);
		_mm_storeu_ps((float *)dst, x);
		src += srcStride;
		dst += dstStride;
	} while (--n != 0);
}

// Address: 0x001BAC00
// Transform v by the linear part of the current matrix into out
void __fastcall TransformNormal(D3DVECTOR * out, D3DVECTOR * v) {
	float * m = CurrentMatrix();
	__m128 x = Splat(v->x), y = Splat(v->y), z = Splat(v->z);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	x = _mm_add_ps(x, y);
	x = _mm_add_ps(x, z);
	StoreVector(out, x);
}

// Address: 0x001BAC50
// Rotate the current matrix by three 16-bit angles (about z, then y, then x)
void __fastcall RotateCoord(int * angles, int unused) {
	int ax = angles[0], ay = angles[1], az = angles[2];
	RotateZ(az);
	RotateY(ay);
	RotateX(ax);
}
