/* x64 versions of the assembly in Jet2's MUSASHI/CollisionPlane.cpp. Same float operations in the same order, so
results match. */

#include <math.h>
#include <xmmintrin.h>
#include "piii.h"

// sqrtss
static inline float CpSqrt(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }

// add order matters for rounding
static inline float CpDot(const float * a, const float * b) {
	return (a[0] * b[0] + a[1] * b[1]) + a[2] * b[2];
}

// Squared distance from b to a
static inline float CpDistance2(const float * a, const float * b) {
	float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
	return (x * x + y * y) + z * z;
}

// Whether two spheres (x, y, z, radius) overlap. out, if not NULL, gets the squared distance of their centres.
BOOL __fastcall SpheresOverlap(float * out, Sphere * sphereA, Sphere * sphereB) {
	float x = sphereA->centre.x - sphereB->centre.x, y = sphereA->centre.y - sphereB->centre.y, z = sphereA->centre.z - sphereB->centre.z;
	float radius = sphereA->radius + sphereB->radius;
	float distance2 = (x * x + y * y) + z * z;
	radius = radius * radius;
	if (out != NULL) {
		*out = distance2;
	}
	return !(distance2 > radius);
}

// Whether the point lies between the ends of the segment
BOOL __fastcall IsPointBetween(CollisionSegment * segment, D3DVECTOR * point) {
	const CollisionSegment * s = (const CollisionSegment *)segment;
	float a0 = s->point.x - point->x, a1 = s->point.y - point->y, a2 = s->point.z - point->z;
	float b0 = s->end.x - point->x, b1 = s->end.y - point->y, b2 = s->end.z - point->z;
	float dot = (a0 * b0 + a1 * b1) + a2 * b2;
	return !(dot > 0.0f);
}

// Distance from the point to the line (a point and a unit direction). out gets the nearest point on the line.
float __fastcall DistanceToLine(D3DVECTOR * out, D3DVECTOR * point, CollisionLine * line) {
	const CollisionLine * l = (const CollisionLine *)line;
	float d0 = l->point.x - point->x, d1 = l->point.y - point->y, d2 = l->point.z - point->z;
	float along = (d0 * l->direction.x + d1 * l->direction.y) + d2 * l->direction.z;
	along = 0.0f - along;
	float x = l->direction.x * along + l->point.x;
	float y = l->direction.y * along + l->point.y;
	float z = l->direction.z * along + l->point.z;
	if (out != NULL) {
		out->x = x;
		out->y = y;
		out->z = z;
	}
	x = x - point->x;
	y = y - point->y;
	z = z - point->z;
	return CpSqrt((x * x + y * y) + z * z);
}

// Segment from start to end: both ends and the unit direction
void __cdecl MakeSegment(CollisionSegment * out, D3DVECTOR * start, D3DVECTOR * end) {
	CollisionSegment * s = (CollisionSegment *)out;
	float s0 = start->x, s1 = start->y, s2 = start->z;
	float e0 = end->x, e1 = end->y, e2 = end->z;
	s->point.x = s0;
	s->point.y = s1;
	s->point.z = s2;
	s->end.x = e0;
	s->end.y = e1;
	s->end.z = e2;
	float d0 = e0 - s0, d1 = e1 - s1, d2 = e2 - s2;
	float r = PiiiRsqrt((d0 * d0 + d1 * d1) + d2 * d2);
	s->direction.x = d0 * r;
	s->direction.y = d1 * r;
	s->direction.z = d2 * r;
}

// Whether the point is in the triangle, seen along one axis. i0 and i1 are the other two axes, normal is the plane's
// normal along the dropped one.
static inline BOOL CpInTriangle(const TrianglePlane * t, const float * p, int i0, int i1, float normal) {
	const float * a = (const float *)&t->point;
	const float * b = &t->cornerB->x;
	const float * c = &t->cornerC->x;
	float a0 = a[i0] - p[i0], a1 = a[i1] - p[i1];
	float b0 = b[i0] - p[i0], b1 = b[i1] - p[i1];
	float c0 = c[i0] - p[i0], c1 = c[i1] - p[i1];
	if (normal >= 0.0f) {
		return (a0 * b1 >= a1 * b0) && (b0 * c1 >= b1 * c0) && (c0 * a1 >= c1 * a0);
	}
	return !(a0 * b1 > a1 * b0) && !(b0 * c1 > b1 * c0) && !(c0 * a1 > c1 * a0);
}

BOOL __fastcall IsInTriangleYZ(float * triangle, float * point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 1, 2, t->normal.x);
}

BOOL __fastcall IsInTriangleXZ(float * triangle, float * point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 2, 0, t->normal.y);
}

BOOL __fastcall IsInTriangleXY(float * triangle, float * point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 0, 1, t->normal.z);
}

// Tests along the axis where the plane's normal is largest
BOOL __fastcall IsInTriangle(TrianglePlane * triangle, D3DVECTOR * point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	float x = fabsf(t->normal.x), y = fabsf(t->normal.y), z = fabsf(t->normal.z);
	if (x >= y) {
		if (x >= z) {
			return IsInTriangleYZ((float *)triangle, &point->x);
		}
	} else if (y >= z) {
		return IsInTriangleXZ((float *)triangle, &point->x);
	}
	return IsInTriangleXY((float *)triangle, &point->x);
}

// Distance from the point to the plane, always positive. out gets the nearest point on the plane.
float __fastcall DistanceToPlane(D3DVECTOR * out, D3DVECTOR * point, CollisionPlane * plane) {
	const CollisionPlane * p = (const CollisionPlane *)plane;
	float n0 = p->normal.x, n1 = p->normal.y, n2 = p->normal.z;
	float dot = (n0 * point->x + n1 * point->y) + n2 * point->z;
	float distance = p->distance - dot;
	if (out != NULL) {
		out->x = n0 * distance + point->x;
		out->y = n1 * distance + point->y;
		out->z = n2 * distance + point->z;
	}
	return fabsf(distance);
}

// Plane through three points: the first point, the unit normal and dot(point, normal)
void __cdecl MakePlane(CollisionPlane * out, D3DVECTOR * vertexA, D3DVECTOR * vertexB, D3DVECTOR * vertexC) {
	CollisionPlane * plane = (CollisionPlane *)out;
	float b0 = vertexB->x, b1 = vertexB->y, b2 = vertexB->z;
	float v0 = vertexC->x - b0, v1 = vertexC->y - b1, v2 = vertexC->z - b2;   // B to C
	float u0 = b0 - vertexA->x, u1 = b1 - vertexA->y, u2 = b2 - vertexA->z;   // A to B
	float a0 = vertexA->x, a1 = vertexA->y, a2 = vertexA->z;
	plane->point.x = a0;
	plane->point.y = a1;
	plane->point.z = a2;
	float nx = u1 * v2 - v1 * u2;
	float ny = u2 * v0 - v2 * u0;
	float nz = u0 * v1 - v0 * u1;
	float r = PiiiRsqrt((nz * nz + nx * nx) + ny * ny);
	nx = nx * r;
	ny = ny * r;
	nz = nz * r;
	plane->normal.x = nx;
	plane->normal.y = ny;
	plane->normal.z = nz;
	plane->distance = (a0 * nx + a1 * ny) + a2 * nz;
}

// Plane through three points that keeps the second and third for IsInTriangle
void __cdecl MakeTriangle(TrianglePlane * plane, D3DVECTOR * cornerA, D3DVECTOR * cornerB, D3DVECTOR * cornerC) {
	TrianglePlane * t = (TrianglePlane *)plane;
	t->cornerB = cornerB;
	t->cornerC = cornerC;
	MakePlane(plane, cornerA, cornerB, cornerC);
}

// Shortest distance between two lines. The outputs, if not NULL, get the nearest point on each. Nearly parallel lines
// use the first line's point.
float __cdecl DistanceBetweenLines(D3DVECTOR * outPointA, D3DVECTOR * outPointB, CollisionLine * lineA, CollisionLine * lineB) {
	const CollisionLine * a = (const CollisionLine *)lineA;
	const CollisionLine * b = (const CollisionLine *)lineB;
	const float * da = &a->direction.x;
	const float * db = &b->direction.x;
	float cosine = (da[0] * db[0] + da[1] * db[1]) + da[2] * db[2];
	float limit = g_oneData - g_toleranceData;
	float pa[3], pb[3];
	if (!(fabsf(cosine) > limit)) {
		float w0 = b->point.x - a->point.x, w1 = b->point.y - a->point.y, w2 = b->point.z - a->point.z;
		float wa = (da[0] * w0 + da[1] * w1) + da[2] * w2;
		float wb = (db[0] * w0 + db[1] * w1) + db[2] * w2;
		float s = (wa - cosine * wb) / (1.0f - cosine * cosine);
		float t = cosine * s - wb;
		pa[0] = da[0] * s + a->point.x;
		pa[1] = da[1] * s + a->point.y;
		pa[2] = da[2] * s + a->point.z;
		pb[0] = db[0] * t + b->point.x;
		pb[1] = db[1] * t + b->point.y;
		pb[2] = db[2] * t + b->point.z;
	} else {
		pa[0] = a->point.x;
		pa[1] = a->point.y;
		pa[2] = a->point.z;
		float w0 = pa[0] - b->point.x, w1 = pa[1] - b->point.y, w2 = pa[2] - b->point.z;
		float t = (w0 * db[0] + w1 * db[1]) + w2 * db[2];
		pb[0] = db[0] * t + b->point.x;
		pb[1] = db[1] * t + b->point.y;
		pb[2] = db[2] * t + b->point.z;
	}
	if (outPointA != NULL) {
		outPointA->x = pa[0];
		outPointA->y = pa[1];
		outPointA->z = pa[2];
	}
	if (outPointB != NULL) {
		outPointB->x = pb[0];
		outPointB->y = pb[1];
		outPointB->z = pb[2];
	}
	float x = pb[0] - pa[0], y = pb[1] - pa[1], z = pb[2] - pa[2];
	return CpSqrt((x * x + y * y) + z * z);
}

// Where the line meets the plane. FALSE if they are parallel, and out is not written.
BOOL __fastcall IntersectLinePlane(D3DVECTOR * out, CollisionLine * line, CollisionPlane * plane) {
	const CollisionPlane * p = (const CollisionPlane *)plane;
	const CollisionLine * l = (const CollisionLine *)line;
	float n0 = p->normal.x, n1 = p->normal.y, n2 = p->normal.z;
	float denominator = (n0 * l->direction.x + n1 * l->direction.y) + n2 * l->direction.z;
	if (!(denominator < 0.0f || denominator > 0.0f)) {
		return FALSE;
	}
	float reciprocal = PiiiRcp(denominator);
	float t = (p->distance - ((n0 * l->point.x + n1 * l->point.y) + n2 * l->point.z)) * reciprocal;
	out->x = l->direction.x * t + l->point.x;
	out->y = l->direction.y * t + l->point.y;
	out->z = l->direction.z * t + l->point.z;
	return TRUE;
}

// Line from start to end: the start and the unit direction
void __cdecl MakeLine(CollisionLine * out, D3DVECTOR * start, D3DVECTOR * end) {
	CollisionLine * l = (CollisionLine *)out;
	float s0 = start->x, s1 = start->y, s2 = start->z;
	float e0 = end->x, e1 = end->y, e2 = end->z;
	l->point.x = s0;
	l->point.y = s1;
	l->point.z = s2;
	float d0 = e0 - s0, d1 = e1 - s1, d2 = e2 - s2;
	float r = PiiiRsqrt((d0 * d0 + d1 * d1) + d2 * d2);
	l->direction.x = d0 * r;
	l->direction.y = d1 * r;
	l->direction.z = d2 * r;
}

// Whether two directions or normals are parallel: |dot| >= 1 - tolerance
BOOL __fastcall AreParallel(CollisionLine * a, CollisionLine * b) {
	const float * da = &((const CollisionLine *)a)->direction.x;
	const float * db = &((const CollisionLine *)b)->direction.x;
	float cosine = (da[0] * db[0] + da[1] * db[1]) + da[2] * db[2];
	return fabsf(cosine) >= g_one - g_tolerance;
}
