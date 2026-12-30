/* x64 versions of the assembly in Jet2's MUSASHI/ViewVolume.cpp */
#include <intrin.h>
#include "piii.h"

// Address: 0x00153B70
// Whether a view-space sphere is in the view volume: 0 outside, 1 inside, 2 if it reaches in front of the near plane.
// g_viewVolume holds (secant, slope) for 0 top, 1 left, 2 right, 3 bottom.
UINT __fastcall ClassifySphere(Sphere * sphere) {
	float x = sphere->centre.x, y = sphere->centre.y, z = sphere->centre.z, r = sphere->radius;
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
	return z - r < g_viewNearZ ? 2 : 1;
}

// Address: 0x00153C50
// Slot 0x9C: visibility of a view-space sphere, 0 outside the clip distances
UINT __stdcall CMGameGL::SphereVisibility(Sphere * sphere) {
	if (sphere->centre.z + sphere->radius <= g_viewNearZ || sphere->centre.z - sphere->radius >= g_viewFarZ) {
		return 0;
	}
	return ClassifySphere(sphere);
}

// Address: 0x00153CA0
// Slot 0xA4: the same for a world-space sphere
UINT __stdcall CMGameGL::WorldSphereVisibility(Sphere * sphere) {
	TransformVertex(&g_viewSphere.centre, &sphere->centre);
	g_viewSphere.radius = sphere->radius;
	if (g_viewSphere.centre.z + sphere->radius <= g_viewNearZ || g_viewSphere.centre.z - sphere->radius >= g_viewFarZ) {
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
	if (point->z <= g_viewNearZ || point->z >= g_viewFarZ) {
		return 0;
	}
	return IsPointInView(point);
}

// Address: 0x00153DF0
// Slot 0xA0: the same for a world-space point
UINT __stdcall CMGameGL::WorldPointVisibility(D3DVECTOR4 * point) {
	TransformVertex((D3DVECTOR *)&g_viewPoint, (D3DVECTOR *)point);
	if (g_viewPoint.z <= g_viewNearZ || g_viewPoint.z >= g_viewFarZ) {
		return 0;
	}
	return IsPointInView(&g_viewPoint);
}
