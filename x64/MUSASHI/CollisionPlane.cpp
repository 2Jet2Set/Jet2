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
BOOL __fastcall SpheresOverlap(float *out, float *sphereA, float *sphereB) {
	float x = sphereA[0] - sphereB[0], y = sphereA[1] - sphereB[1], z = sphereA[2] - sphereB[2];
	float radius = sphereA[3] + sphereB[3];
	float distance2 = (x * x + y * y) + z * z;
	radius = radius * radius;
	if (out != NULL) {
		*out = distance2;
	}
	return !(distance2 > radius);
}

// Whether the point lies between the ends of the segment
BOOL __fastcall IsPointBetween(float *segment, float *point) {
	const SegmentRecord * s = (const SegmentRecord *)segment;
	float a0 = s->start.x - point[0], a1 = s->start.y - point[1], a2 = s->start.z - point[2];
	float b0 = s->end.x - point[0], b1 = s->end.y - point[1], b2 = s->end.z - point[2];
	float dot = (a0 * b0 + a1 * b1) + a2 * b2;
	return !(dot > 0.0f);
}

// Distance from the point to the line (a point and a unit direction). out gets the nearest point on the line.
float __fastcall DistanceToLine(float *out, float *point, float *line) {
	const PlaneLine * l = (const PlaneLine *)line;
	float d0 = l->point.x - point[0], d1 = l->point.y - point[1], d2 = l->point.z - point[2];
	float along = (d0 * l->direction.x + d1 * l->direction.y) + d2 * l->direction.z;
	along = 0.0f - along;
	float x = l->direction.x * along + l->point.x;
	float y = l->direction.y * along + l->point.y;
	float z = l->direction.z * along + l->point.z;
	if (out != NULL) {
		out[0] = x;
		out[1] = y;
		out[2] = z;
	}
	x = x - point[0];
	y = y - point[1];
	z = z - point[2];
	return CpSqrt((x * x + y * y) + z * z);
}

// Segment from start to end: both ends and the unit direction
void __cdecl MakeSegment(float *out, float *start, float *end) {
	SegmentRecord * s = (SegmentRecord *)out;
	float s0 = start[0], s1 = start[1], s2 = start[2];
	float e0 = end[0], e1 = end[1], e2 = end[2];
	s->start.x = s0;
	s->start.y = s1;
	s->start.z = s2;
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
	const float * b = t->cornerB;
	const float * c = t->cornerC;
	float a0 = a[i0] - p[i0], a1 = a[i1] - p[i1];
	float b0 = b[i0] - p[i0], b1 = b[i1] - p[i1];
	float c0 = c[i0] - p[i0], c1 = c[i1] - p[i1];
	if (normal >= 0.0f) {
		return (a0 * b1 >= a1 * b0) && (b0 * c1 >= b1 * c0) && (c0 * a1 >= c1 * a0);
	}
	return !(a0 * b1 > a1 * b0) && !(b0 * c1 > b1 * c0) && !(c0 * a1 > c1 * a0);
}

BOOL __fastcall IsInTriangleYZ(float *triangle, float *point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 1, 2, t->normal.x);
}

BOOL __fastcall IsInTriangleXZ(float *triangle, float *point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 2, 0, t->normal.y);
}

BOOL __fastcall IsInTriangleXY(float *triangle, float *point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	return CpInTriangle(t, point, 0, 1, t->normal.z);
}

// Tests along the axis where the plane's normal is largest
BOOL __fastcall IsInTriangle(float *triangle, float *point) {
	const TrianglePlane * t = (const TrianglePlane *)triangle;
	float x = fabsf(t->normal.x), y = fabsf(t->normal.y), z = fabsf(t->normal.z);
	if (x >= y) {
		if (x >= z) {
			return IsInTriangleYZ(triangle, point);
		}
	} else if (y >= z) {
		return IsInTriangleXZ(triangle, point);
	}
	return IsInTriangleXY(triangle, point);
}

// Distance from the point to the plane, always positive. out gets the nearest point on the plane.
float __fastcall DistanceToPlane(float *out, float *point, float *plane) {
	const CollisionPlane * p = (const CollisionPlane *)plane;
	float n0 = p->normal.x, n1 = p->normal.y, n2 = p->normal.z;
	float dot = (n0 * point[0] + n1 * point[1]) + n2 * point[2];
	float distance = p->distance - dot;
	if (out != NULL) {
		out[0] = n0 * distance + point[0];
		out[1] = n1 * distance + point[1];
		out[2] = n2 * distance + point[2];
	}
	return fabsf(distance);
}

// Plane through three points: the first point, the unit normal and dot(point, normal)
void __cdecl MakePlane(float *out, float *vertexA, float *vertexB, float *vertexC) {
	CollisionPlane * plane = (CollisionPlane *)out;
	float b0 = vertexB[0], b1 = vertexB[1], b2 = vertexB[2];
	float v0 = vertexC[0] - b0, v1 = vertexC[1] - b1, v2 = vertexC[2] - b2;   // B to C
	float u0 = b0 - vertexA[0], u1 = b1 - vertexA[1], u2 = b2 - vertexA[2];   // A to B
	float a0 = vertexA[0], a1 = vertexA[1], a2 = vertexA[2];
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
void __cdecl MakeTriangle(float *plane, float *cornerA, float *cornerB, float *cornerC) {
	TrianglePlane * t = (TrianglePlane *)plane;
	t->cornerB = cornerB;
	t->cornerC = cornerC;
	MakePlane(plane, cornerA, cornerB, cornerC);
}

// Shortest distance between two lines. The outputs, if not NULL, get the nearest point on each. Nearly parallel lines
// use the first line's point.
float __cdecl DistanceBetweenLines(float *outPointA, float *outPointB, float *lineA, float *lineB) {
	const PlaneLine * a = (const PlaneLine *)lineA;
	const PlaneLine * b = (const PlaneLine *)lineB;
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
		outPointA[0] = pa[0];
		outPointA[1] = pa[1];
		outPointA[2] = pa[2];
	}
	if (outPointB != NULL) {
		outPointB[0] = pb[0];
		outPointB[1] = pb[1];
		outPointB[2] = pb[2];
	}
	float x = pb[0] - pa[0], y = pb[1] - pa[1], z = pb[2] - pa[2];
	return CpSqrt((x * x + y * y) + z * z);
}

// Where the line meets the plane. FALSE if they are parallel, and out is not written.
BOOL __fastcall IntersectLinePlane(float *out, float *line, float *plane) {
	const CollisionPlane * p = (const CollisionPlane *)plane;
	const PlaneLine * l = (const PlaneLine *)line;
	float n0 = p->normal.x, n1 = p->normal.y, n2 = p->normal.z;
	float denominator = (n0 * l->direction.x + n1 * l->direction.y) + n2 * l->direction.z;
	if (!(denominator < 0.0f || denominator > 0.0f)) {
		return FALSE;
	}
	float reciprocal = PiiiRcp(denominator);
	float t = (p->distance - ((n0 * l->point.x + n1 * l->point.y) + n2 * l->point.z)) * reciprocal;
	out[0] = l->direction.x * t + l->point.x;
	out[1] = l->direction.y * t + l->point.y;
	out[2] = l->direction.z * t + l->point.z;
	return TRUE;
}

// Line from start to end: the start and the unit direction
void __cdecl MakeLine(float *out, float *start, float *end) {
	PlaneLine * l = (PlaneLine *)out;
	float s0 = start[0], s1 = start[1], s2 = start[2];
	float e0 = end[0], e1 = end[1], e2 = end[2];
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
BOOL __fastcall AreParallel(float *a, float *b) {
	const float * da = &((const PlaneLine *)a)->direction.x;
	const float * db = &((const PlaneLine *)b)->direction.x;
	float cosine = (da[0] * db[0] + da[1] * db[1]) + da[2] * db[2];
	return fabsf(cosine) >= g_one - g_tolerance;
}
