/* x64 versions of the assembly in Jet2's MUSASHI/MMatrix.cpp */
#include "matrixrows.h"

#define S g_MMatrixScratchVectors

// Sine and cosine of a 16-bit angle, at byte offset (angle >> 1) & 0x7ff8 of the table
static inline const MGLSINCOS * SinCosOf(int angle) {
	return (const MGLSINCOS *)((const char *)s_lpSinCosTable + ((angle >> 1) & 0x7ff8));
}

// Sets nine floats of g_lpMMatrixLookAt (the others are kept) and multiplies it into the current matrix
static void LookAtRotation(float a, float b, float c, float d, float e, float f, float g, float h, float i) {
	float * l = g_lpMMatrixLookAt;
	l[0] = a; l[1] = b; l[2] = c;
	l[4] = d; l[5] = e; l[6] = f;
	l[8] = g; l[9] = h; l[10] = i;
	MultiMatrixReverse((D3DMATRIX *)l);
}

// One elimination step of InverseMatrix: row k, in the shuffle's lane order, becomes -(its first lane * pivot) from
// its other lanes and zero, then goes back in the original order
template <int ORDER>
static inline void Eliminate(float * m, int k, __m128 pivot, __m128 zero) {
	__m128 row = _mm_shuffle_ps(Row(m, k), Row(m, k), ORDER);
	__m128 first = _mm_shuffle_ps(row, row, 0);
	row = _mm_move_ss(row, zero);
	first = _mm_mul_ps(first, pivot);
	row = _mm_sub_ps(row, first);
	SetRow(m, k, _mm_shuffle_ps(row, row, ORDER));
}

// The elimination's pivot row: the row in the shuffle's lane order, scaled by the Pentium III's reciprocal of its
// first lane, which replaces that lane
template <int ORDER>
static inline __m128 Pivot(__m128 row) {
	row = _mm_shuffle_ps(row, row, ORDER);
	__m128 r = Splat(PiiiRcp(_mm_cvtss_f32(row)));
	row = _mm_mul_ps(row, r);
	return _mm_move_ss(row, r);
}

// Address: 0x001BB630
// Shift the current matrix's translation by a along its x, y or z axis: row 3 = a * row k + row 3
static inline void TranslateAlong(float a, int k) {
	float * m = CurrentMatrix();
	__m128 v = _mm_mul_ps(Splat(a), Row(m, k));
	SetRow(m, 3, _mm_add_ps(v, Row(m, 3)));
}

// Address: 0x001BB960
// Scale the current matrix's row 0, 1 or 2 (the x, y or z axis) by a
static inline void ScaleRow(float a, int k) {
	float * m = *g_lplpCurrentMatrix;
	SetRow(m, k, _mm_mul_ps(Splat(a), Row(m, k)));
}

// Address: 0x001BAC70
// Rotate the current matrix by a 16-bit angle about an axis (Rodrigues' formula), built in the stack base's first
// matrix. The angle's bits are loaded as a fourth float, so that matrix's last column gets garbage, as in the
// assembly.
void __fastcall Rotate(MGLROTATE * rotation) {
	const D3DVECTOR4 * one = g_lpMMatrix1Vector;
	const MGLSINCOS * sc = SinCosOf(rotation->angle);
	float cs = sc->cos, sn = sc->sin;
	float * b = g_lpMatrixStackBase;
	S[0][0] = cs;

	__m128 oneMinusCos = _mm_loadu_ps(&one->x);
	__m128 axis = _mm_loadu_ps((const float *)rotation);
	__m128 sine = Splat(sn);
	oneMinusCos = _mm_sub_ps(oneMinusCos, Splat(cs));
	sine = _mm_mul_ps(sine, axis);
	oneMinusCos = _mm_mul_ps(oneMinusCos, axis);
	SetRow(b, 3, sine);
	__m128 ax = _mm_shuffle_ps(axis, axis, 0x00), ay = _mm_shuffle_ps(axis, axis, 0x55), az = _mm_shuffle_ps(axis, axis, 0xaa);
	ax = _mm_mul_ps(ax, oneMinusCos);
	ay = _mm_mul_ps(ay, oneMinusCos);
	az = _mm_mul_ps(az, oneMinusCos);
	SetRow(b, 0, ax);
	SetRow(b, 1, ay);
	SetRow(b, 2, az);

	float * m = CurrentMatrix();
	__m128 a, c, d;
	a = Splat(b[0] + S[0][0]);
	c = Splat(b[1] + b[14]);
	d = Splat(b[2] - b[13]);
	a = _mm_mul_ps(a, Row(m, 0));
	c = _mm_mul_ps(c, Row(m, 1));
	d = _mm_mul_ps(d, Row(m, 2));
	a = _mm_add_ps(a, c);
	a = _mm_add_ps(a, d);

	__m128 e, f, g;
	e = Splat(b[4] - b[14]);
	f = Splat(b[5] + S[0][0]);
	g = Splat(b[6] + b[12]);
	e = _mm_mul_ps(e, Row(m, 0));
	f = _mm_mul_ps(f, Row(m, 1));
	g = _mm_mul_ps(g, Row(m, 2));
	e = _mm_add_ps(e, f);
	e = _mm_add_ps(e, g);

	__m128 h, i, j;
	h = Splat(b[8] + b[13]);
	i = Splat(b[9] - b[12]);
	j = Splat(b[10] + S[0][0]);
	h = _mm_mul_ps(h, Row(m, 0));
	i = _mm_mul_ps(i, Row(m, 1));
	j = _mm_mul_ps(j, Row(m, 2));
	h = _mm_add_ps(h, i);
	h = _mm_add_ps(h, j);

	SetRow(m, 0, a);
	SetRow(m, 1, e);
	SetRow(m, 2, h);
}

// Address: 0x001BADB0
// Multiply the top of the stack by m. Each row (a, b, c) of m gives a * row 0 + b * row 1 + c * row 2 of the old top,
// the translation row also + d * row 3.
void __fastcall MultiMatrix(D3DMATRIX * matrix) {
	const float * f = &matrix->_11;
	float * m = CurrentMatrix();
	__m128 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	for (int k = 0; k < 3; k++) {
		__m128 x = Splat(f[k * 4 + 0]), y = Splat(f[k * 4 + 1]), z = Splat(f[k * 4 + 2]);
		x = _mm_mul_ps(x, r0);
		y = _mm_mul_ps(y, r1);
		z = _mm_mul_ps(z, r2);
		x = _mm_add_ps(x, y);
		x = _mm_add_ps(x, z);
		SetRow(m, k, x);
	}
	__m128 x = Splat(f[12]), y = Splat(f[13]), z = Splat(f[14]), w = Splat(f[15]);
	x = _mm_mul_ps(x, r0);
	y = _mm_mul_ps(y, r1);
	z = _mm_mul_ps(z, r2);
	w = _mm_mul_ps(w, r3);
	x = _mm_add_ps(x, y);
	z = _mm_add_ps(z, w);
	x = _mm_add_ps(x, z);
	SetRow(m, 3, x);
}

// Address: 0x001BAE90
// MultiMatrix with the order swapped. Each row (a, b, c) of the old top gives a * row 0 + b * row 1 + c * row 2 of m,
// the translation row also + d * row 3.
void __fastcall MultiMatrixReverse(D3DMATRIX * matrix) {
	const float * f = &matrix->_11;
	float * m = CurrentMatrix();
	__m128 r0 = Row(f, 0), r1 = Row(f, 1), r2 = Row(f, 2), r3 = Row(f, 3);
	for (int k = 0; k < 3; k++) {
		__m128 x = Splat(m[k * 4 + 0]), y = Splat(m[k * 4 + 1]), z = Splat(m[k * 4 + 2]);
		x = _mm_mul_ps(x, r0);
		y = _mm_mul_ps(y, r1);
		z = _mm_mul_ps(z, r2);
		x = _mm_add_ps(x, y);
		x = _mm_add_ps(x, z);
		SetRow(m, k, x);
	}
	__m128 x = Splat(m[12]), y = Splat(m[13]), z = Splat(m[14]), w = Splat(m[15]);
	x = _mm_mul_ps(x, r0);
	y = _mm_mul_ps(y, r1);
	z = _mm_mul_ps(z, r2);
	w = _mm_mul_ps(w, r3);
	x = _mm_add_ps(x, y);
	z = _mm_add_ps(z, w);
	x = _mm_add_ps(x, z);
	SetRow(m, 3, x);
}

// Address: 0x001BAF70
// Subtracts from from the translation, then multiplies in two or three rotations that turn the direction to - from
// toward an axis, then the angle about z
void __fastcall LookAt(D3DVECTOR * from, D3DVECTOR * to, int angle) {
	float * m = CurrentMatrix();
	{
		float x = m[12], y = m[13], z = m[14];
		x = x - from->x;
		y = y - from->y;
		z = z - from->z;
		m[12] = x; m[13] = y; m[14] = z;
	}
	float dx = to->x - from->x, dy = to->y - from->y, dz = to->z - from->z;
	S[1][2] = dx; S[0][1] = dy; S[1][0] = dz;
	float xx = dx * dx, yy = dy * dy, zz = dz * dz;
	S[1][3] = xx; S[0][2] = yy; S[1][1] = zz;

	float r = PiiiRsqrt(xx + zz);
	if (!(r > g_lookAtDistances[0])) {
		// turn about y first
		S[0][3] = PiiiRcp(r);
		float u = r * S[1][2], w = r * S[1][0];
		LookAtRotation(w, 0.0f, u, 0.0f, 1.0f, 0.0f, -u, 0.0f, w);
		float t = S[1][3];
		t = t + S[0][2];
		t = t + S[1][1];
		float r2 = PiiiRsqrt(t);
		float v = r2 * S[0][1], q = r2 * S[0][3];
		LookAtRotation(1.0f, 0.0f, 0.0f, 0.0f, q, v, 0.0f, -v, q);
	} else {
		// turn about x first
		r = PiiiRsqrt(yy + zz);
		S[0][3] = PiiiRcp(r);
		float u = r * S[0][1], w = r * S[1][0];
		LookAtRotation(1.0f, 0.0f, 0.0f, 0.0f, w, u, 0.0f, -u, w);
		float t = S[1][3];
		t = t + S[0][2];
		t = t + S[1][1];
		float r2 = PiiiRsqrt(t);
		float v = r2 * S[1][2], q = r2 * S[0][3];
		LookAtRotation(q, 0.0f, v, 0.0f, 1.0f, 0.0f, -v, 0.0f, q);
	}

	if (angle == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(angle);
	float sn = sc->sin, cs = sc->cos;
	float * l = g_lpMMatrixLookAt;
	l[2] = 0.0f; l[6] = 0.0f; l[8] = 0.0f; l[9] = 0.0f; l[10] = 1.0f;
	l[0] = cs;
	l[5] = cs;
	l[4] = sn;
	l[1] = -sn;
	MultiMatrixReverse((D3DMATRIX *)l);
}

// Address: 0x001BB230
// Scale the current matrix by a value per axis
void Scale(float xScale, float yScale, float zScale) {
	float * m = CurrentMatrix();
	__m128 x = Splat(xScale), y = Splat(yScale), z = Splat(zScale);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB270
void __fastcall ScaleCoord(float * v) {
	float * m = CurrentMatrix();
	__m128 x = Splat(v[0]), y = Splat(v[1]), z = Splat(v[2]);
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB2B0
// Scale the current matrix by a value
void ProportionalScale(float a) {
	float * m = CurrentMatrix();
	__m128 x = Splat(a), y = x, z = x;
	x = _mm_mul_ps(x, Row(m, 0));
	y = _mm_mul_ps(y, Row(m, 1));
	z = _mm_mul_ps(z, Row(m, 2));
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB2E0
// Rotate the current matrix about x by a 16-bit angle: row 1 = cos * row 1 + sin * row 2, row 2 = cos * row 2 - sin *
// row 1. Zero does nothing.
void __fastcall RotateX(int angle) {
	if (angle == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(angle);
	float * m = CurrentMatrix();
	__m128 cs = Splat(sc->cos), sn = Splat(sc->sin);
	__m128 cs2 = cs, sn2 = sn;
	cs = _mm_mul_ps(cs, Row(m, 1));
	sn = _mm_mul_ps(sn, Row(m, 2));
	cs2 = _mm_mul_ps(cs2, Row(m, 2));
	sn2 = _mm_mul_ps(sn2, Row(m, 1));
	cs = _mm_add_ps(cs, sn);
	cs2 = _mm_sub_ps(cs2, sn2);
	SetRow(m, 1, cs);
	SetRow(m, 2, cs2);
}

// Address: 0x001BB330
// About the y-axis: row 0 = cos * row 0 - sin * row 2, row 2 = cos * row 2 + sin * row 0
void __fastcall RotateY(int angle) {
	if (angle == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(angle);
	float * m = CurrentMatrix();
	__m128 cs = Splat(sc->cos), sn = Splat(sc->sin);
	__m128 cs2 = cs, sn2 = sn;
	cs = _mm_mul_ps(cs, Row(m, 0));
	sn = _mm_mul_ps(sn, Row(m, 2));
	cs2 = _mm_mul_ps(cs2, Row(m, 2));
	sn2 = _mm_mul_ps(sn2, Row(m, 0));
	cs = _mm_sub_ps(cs, sn);
	cs2 = _mm_add_ps(cs2, sn2);
	SetRow(m, 0, cs);
	SetRow(m, 2, cs2);
}

// Address: 0x001BB380
// About the z-axis: row 0 = cos * row 0 + sin * row 1, row 1 = cos * row 1 - sin * row 0
void __fastcall RotateZ(int angle) {
	if (angle == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(angle);
	float * m = CurrentMatrix();
	__m128 cs = Splat(sc->cos), sn = Splat(sc->sin);
	__m128 cs2 = cs, sn2 = sn;
	cs = _mm_mul_ps(cs, Row(m, 0));
	sn = _mm_mul_ps(sn, Row(m, 1));
	cs2 = _mm_mul_ps(cs2, Row(m, 1));
	sn2 = _mm_mul_ps(sn2, Row(m, 0));
	cs = _mm_add_ps(cs, sn);
	cs2 = _mm_sub_ps(cs2, sn2);
	SetRow(m, 0, cs);
	SetRow(m, 1, cs2);
}

// Address: 0x001BB3D0
// Set the current matrix's first three rows to the identity
void IdentityRotate() {
	SetIdentityRotation(CurrentMatrix());
}

// Address: 0x001BB410
// Get the current matrix's translation
void __fastcall GetTranslate(D3DVECTOR * out) {
	const float * m = CurrentMatrix();
	float x = m[12], y = m[13], z = m[14];
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x001BB430
// Set the current matrix's translation, to zero for NULL
void __fastcall SetTranslate(float * v) {
	float * m = CurrentMatrix();
	if (v == NULL) {
		m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f;
		return;
	}
	float x = v[0], y = v[1], z = v[2];
	m[12] = x; m[13] = y; m[14] = z;
}

// Address: 0x001BB460
// Invert the current matrix in place by Gauss-Jordan elimination on three lane orders. The pivots use the Pentium
// III's reciprocal, so the result is an estimate.
void InverseMatrix() {
	float * m = CurrentMatrix();
	__m128 zero = _mm_setzero_ps();

	__m128 p = Pivot<0xe4>(Row(m, 0));
	SetRow(m, 0, p);
	Eliminate<0xe4>(m, 1, p, zero);
	Eliminate<0xe4>(m, 2, p, zero);
	Eliminate<0xe4>(m, 3, p, zero);

	p = Pivot<0xe1>(Row(m, 1));
	Eliminate<0xe1>(m, 0, p, zero);
	Eliminate<0xe1>(m, 2, p, zero);
	Eliminate<0xe1>(m, 3, p, zero);
	SetRow(m, 1, _mm_shuffle_ps(p, p, 0xe1));

	p = Pivot<0xc6>(Row(m, 2));
	Eliminate<0xc6>(m, 0, p, zero);
	Eliminate<0xc6>(m, 1, p, zero);
	Eliminate<0xc6>(m, 3, p, zero);
	SetRow(m, 2, _mm_shuffle_ps(p, p, 0xc6));
}

// Address: 0x001BB5E0
// Transpose the current matrix
void TransposeMatrix() {
	float * m = CurrentMatrix();
	for (int i = 0; i < 4; i++) {
		for (int j = i + 1; j < 4; j++) {
			float a = m[i * 4 + j], b = m[j * 4 + i];
			m[j * 4 + i] = a;
			m[i * 4 + j] = b;
		}
	}
}

void TranslateX(float a) { TranslateAlong(a, 0); }   // Address: 0x001BB630

void TranslateY(float a) { TranslateAlong(a, 1); }   // Address: 0x001BB650

void TranslateZ(float a) { TranslateAlong(a, 2); }   // Address: 0x001BB670

// Address: 0x001BB7C0
// Rotate the current matrix by a quaternion (w, x, y, z). The rotation is built in the first matrix of the stack's
// base (nine of its floats, the others are kept).
void __fastcall RotateQuaternion(MGLQUATERNION * rotation) {
	float * m = *g_lplpCurrentMatrix;
	float * b = g_lpMatrixStackBase;
	const float * q = (const float *)rotation;

	// the diagonal: 1 - 2y^2 - 2z^2, 1 - 2z^2 - 2x^2, 1 - 2x^2 - 2y^2
	float x2 = q[1] * q[1], y2 = q[2] * q[2], z2 = q[3] * q[3];
	x2 = x2 + x2;
	y2 = y2 + y2;
	z2 = z2 + z2;
	float d0 = 1.0f, d1 = 1.0f, d2 = 1.0f;
	d0 = d0 - y2;
	d1 = d1 - z2;
	d2 = d2 - x2;
	d0 = d0 - z2;
	d1 = d1 - x2;
	d2 = d2 - y2;
	b[0] = d0;
	b[5] = d1;
	b[10] = d2;

	// the pairs about the diagonal: 2xy -+ 2wz, 2xz +- 2wy, 2yz -+ 2wx
	float w = q[0], x = q[1], y = q[2], z = q[3];
	float p = x * y, s = z * w;
	p = p + p;
	s = s + s;
	b[1] = p - s;
	b[4] = p + s;
	p = z * x;
	s = y * w;
	p = p + p;
	s = s + s;
	b[8] = p - s;
	b[2] = p + s;
	p = y * z;
	s = x * w;
	p = p + p;
	s = s + s;
	b[6] = p - s;
	b[9] = p + s;

	// the current matrix's new rows 0 to 2, combined from its old rows by the base's rows
	__m128 r[3];
	for (int k = 0; k < 3; k++) {
		__m128 u = Splat(b[k * 4 + 0]), v = Splat(b[k * 4 + 1]), t = Splat(b[k * 4 + 2]);
		u = _mm_mul_ps(u, Row(m, 0));
		v = _mm_mul_ps(v, Row(m, 1));
		t = _mm_mul_ps(t, Row(m, 2));
		u = _mm_add_ps(u, v);
		u = _mm_add_ps(u, t);
		r[k] = u;
	}
	SetRow(m, 0, r[0]);
	SetRow(m, 1, r[1]);
	SetRow(m, 2, r[2]);
}

void ScaleX(float a) { ScaleRow(a, 0); }   // Address: 0x001BB960

void ScaleY(float a) { ScaleRow(a, 1); }   // Address: 0x001BB980

void ScaleZ(float a) { ScaleRow(a, 2); }   // Address: 0x001BB9A0
