/* JSRF Decompilation: MUSASHI/MatrixAngles.cpp
The last function of the matrix library, in C.
*/

#pragma code_seg("MMATRIX")

#include <stddef.h>
#include <xtl.h>
#include "MMatrix.hpp"
#include "MMath.hpp"

extern float * * g_lplpCurrentMatrix;

// Address: 0x001BB9C0
// Status: matching
void GetRotationCoord(int * out, int ignored) {
/* Get the three 16-bit rotation angles represented by the current matrix */
	float* m = *g_lplpCurrentMatrix;
	float abs_1 = FAbs(m[1]);
	float abs_0 = FAbs(m[0]);

	if (abs_0 + abs_1 >= 0.0007669704f) {
		out[0] = ATan(m[6], m[10]);
		out[1] = ACos(-FSat(m[2], -1.0f, 1.0f));
		out[2] = ATan(m[1], m[0]);
	}

	else if (m[2] < 0.0f) {
		out[0] = ATan(m[4], m[5]);
		out[1] = 0x4000;
		out[2] = 0;
	}

	else {
		out[0] = ATan(-m[4], m[5]);
		out[1] = -0x4000;
		out[2] = 0;
	}
}
