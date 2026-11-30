/* JSRF Decompilation: JSRF/Core/GameHelpers.cpp
Small helpers ahead of CMission: the plane volume test, angle steps and the game's
allocation operators, which forward to the CRT heap. The operators cannot share an
object with code that uses them: VC7 would see they do not throw and drop EH states
the original has in CMissionManager's constructor.
*/

#include <stdlib.h>
#include "../Mission/CMission.hpp"
void __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CSysBoxRegionManager.hpp"
#include "../Event/CSysCameraRegionManager.hpp"
#include "../Stage/CSysChallengeRegionManager.hpp"
#include "../Stage/CSysRouteSectionManager.hpp"
#include "../Stage/ExitNameRegionManager.hpp"
#include "../../MUSASHI/MMath.hpp"

// Address: 0x0004A6F0
// Status: matching
// Tests a point against a convex volume of six planes: the volume holds the
// six plane points followed by the six plane normals (0x90 bytes), and the
// point is inside when it lies on the positive side of every plane.
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume) {
	D3DVECTOR diff;
	for (UINT i = 0; i < 6; i++) {
		vDiff(&diff, &volume[i], ref);
		if (vDot(&diff, &volume[i + 6]) < 0.0f) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x0004A750
// Status: matching
// Carries a six-plane volume (points, then normals) through the current matrix.
void TransformVolume(D3DVECTOR * out, D3DVECTOR * in) {
	for (UINT i = 0; i < 6; i++) {
		TransformVertex((float *)&out[i], (float *)&in[i]);
		TransformNormal((float *)&out[i + 6], (float *)&in[i + 6]);
	}
}

// Address: 0x0004A7A0
// Status: matching
// Angle of the vector (x, y) in the game's 16-bit angle units.
int xyToAngle(float x, float y) {
	int angle = ATan(x, FAbs(y));
	if (y < 0.0f) {
		if (angle < 0) {
			return -0x8000 - angle;
		}
		return 0x8000 - angle;
	}
	return angle;
}

// Address: 0x0004A7F0
// Status: matching
// Signed difference b - a of two 16-bit angles, in -0x8000..0x7FFF.
int AngleDiff(int a, int b) {
	int diff = (b & 0xFFFF) - (a & 0xFFFF);
	if (diff > 0x7FFF) {
		diff -= 0x10000;
	}
	if (diff < -0x8000) {
		diff += 0x10000;
	}
	return diff;
}

// Address: 0x0004A820
// Status: matching
// Turns the 16-bit angle a towards b by at most step, the short way round.
int TurnAngle(int a, int b, int step) {
	a &= 0xFFFF;
	b &= 0xFFFF;
	if (b > a) {
		int diff = b - a;
		if (diff < 0x8000) {
			if (diff < step) {
				return b;
			}
			return a + step;
		}
		diff = a - b + 0x10000;
		if (diff < step) {
			return b;
		}
		return a - step;
	}
	int diff = a - b;
	if (diff < 0x8000) {
		if (diff < step) {
			return b;
		}
		return a - step;
	}
	diff = b - a + 0x10000;
	if (diff < step) {
		return b;
	}
	return a + step;
}

// Address: 0x0004A8A0
// Status: matching
// Moves a towards b by at most step.
float Approach(float a, float b, float step) {
	float diff = b - a;
	if (FAbs(diff) < step) {
		return b;
	}
	if (diff >= 0.0f) {
		return a + step;
	}
	return a - step;
}

// Address: 0x0004A8F0
// Symbol: ??2@YAPAXI@Z
// Status: matching
void * __cdecl operator new(unsigned int size) {
	return malloc(size);
}

// Address: 0x0004A900
// Symbol: ??3@YAXPAX@Z
// Status: matching
void __cdecl operator delete(void * ptr) {
	free(ptr);
}

