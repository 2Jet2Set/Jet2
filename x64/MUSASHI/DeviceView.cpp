/* x64 versions of the assembly in Jet2's MUSASHI/DeviceView.cpp */
#include <intrin.h>
#include "piii.h"

static inline float RcpSS(float x) { return _mm_cvtss_f32(PiiiRcpSS(_mm_set_ss(x))); }

// Address: 0x00154130
// Slot 0x90: projects a view-space point to the screen
void __stdcall CMGameGL::ProjectToScreen(float * out, D3DVECTOR * v) {
	float rz = RcpSS(v->z);
	out[0] = v->x * rz * g_viewportScaleX + g_viewportCentreX;
	out[1] = v->y * rz * g_viewportScaleY + g_viewportCentreY;
}

// Address: 0x00154180
// Slot 0x94: screen position and depth to view space
void __stdcall CMGameGL::UnprojectFromScreen(D3DVECTOR * out, float * position, float depth) {
	float x = (position[0] - g_viewportCentreX) * depth * RcpSS(g_viewportScaleX);
	float y = (position[1] - g_viewportCentreY) * depth * RcpSS(g_viewportScaleY);
	out->x = x;
	out->y = y;
	out->z = depth;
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
