/* x64 versions of the assembly in Jet2's MUSASHI/CDeviceLights.cpp */
#include <intrin.h>
#include "piii.h"

// Address: 0x00153180
// Whether the sphere reaches into the point light's range
static BOOL __cdecl IsSphereInLightRange(D3DLIGHT8 * light, Sphere * sphere) {
	float x = light->Position.x - sphere->centre.x;
	float y = light->Position.y - sphere->centre.y;
	float z = light->Position.z - sphere->centre.z;
	float reach = light->Range + sphere->radius;
	return x * x + y * y + z * z > reach * reach ? 0 : 1;
}
