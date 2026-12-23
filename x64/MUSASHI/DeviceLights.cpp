/* x64 versions of the assembly in Jet2's MUSASHI/DeviceLights.cpp */
#include <intrin.h>
#include "piii.h"

static inline float RcpSS(float x) { return _mm_cvtss_f32(PiiiRcpSS(_mm_set_ss(x))); }

// Address: 0x00153180
// Whether the sphere reaches into the point light's range
static BOOL __cdecl IsSphereInLightRange(D3DLIGHT8 * light, D3DVECTOR4 * sphere) {
	float x = light->Position.x - sphere->x;
	float y = light->Position.y - sphere->y;
	float z = light->Position.z - sphere->z;
	float reach = light->Range + sphere->w;
	return x * x + y * y + z * z > reach * reach ? 0 : 1;
}

// Address: 0x00153B70
// Whether a view-space sphere is in the view volume: 0 outside, 1 inside, 2 if it reaches in front of the near plane.
// g_viewVolume holds (secant, slope) for 0 top, 1 left, 2 right, 3 bottom.
UINT __fastcall ClassifySphere(D3DVECTOR4 * sphere) {
	float x = sphere->x, y = sphere->y, z = sphere->z, r = sphere->w;
	if (x > 0.0f) {
		if (!(x - r * g_viewVolume[2][0] < z * g_viewVolume[2][1])) return 0;
	} else {
		if (!(x + r * g_viewVolume[1][0] > z * g_viewVolume[1][1])) return 0;
	}
	if (y < 0.0f) {
		if (!(y + r * g_viewVolume[3][0] > z * g_viewVolume[3][1])) return 0;
	} else {
		if (!(y - r * g_viewVolume[0][0] < z * g_viewVolume[0][1])) return 0;
	}
	return z - r < g_someMin ? 2 : 1;
}

// Address: 0x00153C50
// Slot 0x9C: visibility of a view-space sphere, 0 outside the clip distances
UINT __stdcall CMGameGL::SphereVisibility(D3DVECTOR4 * sphere) {
	if (sphere->z + sphere->w <= g_someMin || sphere->z - sphere->w >= g_someMax) {
		return 0;
	}
	return ClassifySphere(sphere);
}

// Address: 0x00153CA0
// Slot 0xA4: the same for a world-space sphere
UINT __stdcall CMGameGL::WorldSphereVisibility(D3DVECTOR4 * sphere) {
	TransformVertex(&g_viewSphere.x, &sphere->x);
	g_viewSphere.w = sphere->w;
	if (g_viewSphere.z + sphere->w <= g_someMin || g_viewSphere.z - sphere->w >= g_someMax) {
		return 0;
	}
	return ClassifySphere(&g_viewSphere);
}

// Address: 0x00153D00
// Whether a view-space point is in the view volume
UINT __fastcall IsPointInView(D3DVECTOR4 * point) {
	float x = point->x, y = point->y, z = point->z;
	if (x > 0.0f) {
		if (!(x < z * g_viewVolume[2][1])) return 0;
	} else {
		if (!(x > z * g_viewVolume[1][1])) return 0;
	}
	if (y < 0.0f) {
		if (!(y > z * g_viewVolume[3][1])) return 0;
	} else {
		if (!(y < z * g_viewVolume[0][1])) return 0;
	}
	return 1;
}

// Address: 0x00153DB0
// Slot 0x98: visibility of a view-space point
UINT __stdcall CMGameGL::PointVisibility(D3DVECTOR4 * point) {
	if (point->z <= g_someMin || point->z >= g_someMax) {
		return 0;
	}
	return IsPointInView(point);
}

// Address: 0x00153DF0
// Slot 0xA0: the same for a world-space point
UINT __stdcall CMGameGL::WorldPointVisibility(D3DVECTOR4 * point) {
	TransformVertex(&g_viewPoint.x, &point->x);
	if (g_viewPoint.z <= g_someMin || g_viewPoint.z >= g_someMax) {
		return 0;
	}
	return IsPointInView(&g_viewPoint);
}

// Address: 0x00154130
// Slot 0x90: projects a view-space point to the screen
void __stdcall CMGameGL::projectHomogeneous(float * out, D3DVECTOR * v) {
	float rz = RcpSS(v->z);
	out[0] = v->x * rz * g_someHomogeneousScalingFactorX + g_viewportCentreX;
	out[1] = v->y * rz * g_someHomogeneousScalingFactorY + g_viewportCentreY;
}

// Address: 0x00154180
// Slot 0x94: screen position and depth to view space
void __stdcall CMGameGL::UnprojectHomogeneous(float * out, float * position, float size) {
	float x = (position[0] - g_viewportCentreX) * size * RcpSS(g_someHomogeneousScalingFactorX);
	float y = (position[1] - g_viewportCentreY) * size * RcpSS(g_someHomogeneousScalingFactorY);
	out[0] = x;
	out[1] = y;
	out[2] = size;
}

// Address: 0x00154250
// In place
void __fastcall transpose(D3DMATRIX * mat) {
	float * m = &mat->_11;
	for (int r = 0; r < 4; r++) {
		for (int c = r + 1; c < 4; c++) {
			float t = m[r * 4 + c];
			m[r * 4 + c] = m[c * 4 + r];
			m[c * 4 + r] = t;
		}
	}
}
