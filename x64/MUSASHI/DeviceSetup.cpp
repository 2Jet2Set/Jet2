/* x64 versions of the functions of Jet2's MUSASHI/DeviceSetup.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp). */
#include <intrin.h>
#include "piii.h"   // the Pentium III's rcpss and rsqrtss (x64/include)

// Address: 0x00156120
// out = (red, green, blue) of the packed colour, each scaled by (alpha, 1 when it is 0, as a
// signed byte) / 255 with the reciprocal estimate rcpss.
void __fastcall unpack3Scaled(D3DVECTOR * out, DWORD packed) {
	DWORD alpha = packed >> 24;
	if (alpha == 0) {
		alpha = 1;
	}
	float s = (float)(signed char)alpha * _mm_cvtss_f32(PiiiRcpSS(_mm_set_ss(255.0f)));
	out->x = (float)(((int)packed >> 16) & 0xFF) * s;
	out->y = (float)(((int)packed >> 8) & 0xFF) * s;
	out->z = (float)(packed & 0xFF) * s;
}
