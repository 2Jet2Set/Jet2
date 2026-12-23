/* x64 versions of the assembly in Jet2's MUSASHI/GraphicsInitialize.cpp */
#include <intrin.h>

// Address: 0x00154C10
// uses the MXCSR's rounding mode
int ROUND(float value) {
	return _mm_cvtss_si32(_mm_set_ss(value));
}
