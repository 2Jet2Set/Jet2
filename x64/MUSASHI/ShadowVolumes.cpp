/* x64 versions of the assembly in Jet2's MUSASHI/ShadowVolumes.cpp */
#include <intrin.h>
#include "piii.h"

// The two triangles between edge (a, b) and the same edge on the extruded vertices (index + 1)
static inline WORD * WriteEdge(WORD * out, DWORD edge) {
	DWORD * d = (DWORD *)out;
	d[0] = edge;
	edge++;
	d[1] = edge;
	edge = _rotl(edge, 16) + 1;
	d[2] = edge;
	return out + 6;
}

// Address: 0x0015AAC0
// Adds g_lightVector to `stride / 2` vectors and writes them to every second vector of `dest`, starting with the
// second
void __fastcall ExtrudeVertices(float * dest, const float * source, int vertexCount) {
	__m128 light = _mm_loadu_ps(g_lightVector);
	int count = vertexCount >> 1;
	dest += 4;
	do {
		_mm_storeu_ps(dest, _mm_add_ps(_mm_loadu_ps(source), light));
		source += 4;
		dest += 8;
	} while (--count);
}

// Address: 0x0015AAF0
// Sets each triangle's facing: 0 if its normal points along g_lightVector, else -1
void __fastcall MarkFacingTriangles(ShadowTriangle * triangles, UINT count) {
	float lx = g_lightVector[0], ly = g_lightVector[1], lz = g_lightVector[2];
	do {
		float dot = triangles->normal.x * lx + triangles->normal.y * ly + triangles->normal.z * lz;
		triangles->facing = dot > 0.0f ? 0 : 0xFFFFFFFF;
		triangles++;
	} while (--count);
}

// Address: 0x0015AB50
// Writes the volume's sides: two triangles for each edge between a triangle facing away from the light and one facing
// it. Returns the triangle count.
int __fastcall WriteSideFaces(WORD * out, const ShadowTriangle * t, UINT count) {
	const ShadowTriangle * all = t;
	int written = 0;
	do {
		if (t->facing == 0) {
			if (all[t->neighbour[0]].facing != 0) {
				out = WriteEdge(out, *(const DWORD *)&t->index[0]);
				written += 2;
			}
			if (all[t->neighbour[1]].facing != 0) {
				out = WriteEdge(out, t->index[1] | (DWORD)t->index[2] << 16);
				written += 2;
			}
			if (all[t->neighbour[2]].facing != 0) {
				out = WriteEdge(out, *(const DWORD *)&t->index[2]);
				written += 2;
			}
		}
		t++;
	} while (--count);
	return written;
}

// Address: 0x0015ABF0
// Closes one end of the volume with a triangle fan around the edge loop in `edges` (six-word records from
// WriteSideFaces). Returns the triangle count.
int __fastcall WriteCap(WORD * out, const WORD * edges) {
	WORD a = edges[0];
	WORD b = edges[1];
	int written = 0;
	for (;;) {
		const WORD * e = edges + 6;
		while (e[0] != b) {
			e += 6;
		}
		WORD c = e[1];
		if (c == a) {
			return written;
		}
		out[0] = a;
		out[1] = c;
		out[2] = b;
		out += 3;
		b = c;
		written++;
	}
}

// Address: 0x0015AC40
// Sets g_lightVector to `vector` times the 3x3 of `matrix`, scaled to `length`
void __fastcall SetLightVector(const float * vector, const float * matrix, float length) {
	float x = matrix[0] * vector[0] + matrix[1] * vector[1] + matrix[2] * vector[2];
	float y = matrix[4] * vector[0] + matrix[5] * vector[1] + matrix[6] * vector[2];
	float z = matrix[8] * vector[0] + matrix[9] * vector[1] + matrix[10] * vector[2];
	float s = _mm_cvtss_f32(PiiiRcpSS(_mm_set_ss(x * x + y * y + z * z))) * length;
	g_lightVector[0] = x * s;
	g_lightVector[1] = y * s;
	g_lightVector[2] = z * s;
}
