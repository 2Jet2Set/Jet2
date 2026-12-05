/* x64 versions of the functions of Jet2's MUSASHI/GraphicsInitialize.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp). */
#include <intrin.h>

// Address: 0x00154C10
// cvtss2si: rounds by the MXCSR.
int ROUND(float value) {
	return _mm_cvtss_si32(_mm_set_ss(value));
}
