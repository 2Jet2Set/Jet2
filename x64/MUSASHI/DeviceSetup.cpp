/* x64 versions of the assembly in Jet2's MUSASHI/DeviceSetup.cpp */
#include <intrin.h>
#include "piii.h"

// Address: 0x00156120
// out = (red, green, blue), each times alpha / 255. Alpha is a signed byte, and 0 counts as 1.
void __fastcall UnpackColourRGBScaled(D3DVECTOR * out, DWORD packed) {
	DWORD alpha = packed >> 24;
	if (alpha == 0) {
		alpha = 1;
	}
	float s = (float)(signed char)alpha * _mm_cvtss_f32(PiiiRcpSS(_mm_set_ss(255.0f)));
	out->x = (float)(((int)packed >> 16) & 0xFF) * s;
	out->y = (float)(((int)packed >> 8) & 0xFF) * s;
	out->z = (float)(packed & 0xFF) * s;
}
