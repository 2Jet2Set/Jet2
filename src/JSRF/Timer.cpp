/* JSRF Decompilation: JSRF/Timer.cpp
Object 0x0006E910-0x0006F9DF (provisional name): Timer, helpers for loaded
files and texture handles, the message box CMessageBox with ShowMessage
and the functions that show its messages, and CSysPortalManager.

Object edges: the start follows tools/objects.py (no EH block, call or private
data ties these functions to CTextureSlots before them); open: the .bss
table of CreateGLHandle (0x002537D0) directly follows g_textureSlots, and
.data (0x0020CC40 table of CTextureSlots, g_timer, g_PortalManager) and
.rdata (vtables of CPointRegistry, CTextureSlots, Timer, CMessageBox,
CSysPortalManager) run on without a gap, so 0x0006DA80-0x0006F9DF may be one
object. The end is main (Jet2.cpp, 0x0006F9E0). The destructor and the
constructor of CMessageBox share one EH block (0x001876D8); ShowMessage
has its own operator-delete block (0x001876FB).

g_timer is defined here: its inline destructor makes VC7 emit Timer's scalar
deleting destructor where the global is defined (0x0006E950, right behind
calculateElapsedTime), and the image keeps Timer's vtable from this object
(0x001CC620, behind CTextureSlots's and ahead of the message box's strings).
*/

#include <string.h>
#include "Timer.hpp"

// Address: 0x0006E910
// Status: matching
// Microseconds between two performance counter values.
void Timer::calculateElapsedTime(LARGE_INTEGER * out, LARGE_INTEGER start, LARGE_INTEGER end) {
	out->QuadPart = (end.QuadPart - start.QuadPart) * 1000000 / this->frequency.QuadPart;
}

inline Timer::Timer() {
	QueryPerformanceFrequency(&this->frequency);
}

// Inline: the scalar deleting destructor 0x0006E950 stores the vtable only
inline Timer::~Timer() {
}

// Address: 0x0006E950
// Status: matching
// Timer::`scalar_deleting_destructor', generated with the global.

// Address: 0x0018AF70
// Status: matching
// Symbol: _$E1
// Address: 0x0018CB10
// Status: matching
// Symbol: _$E2
// Address: 0x0020CC48
Timer g_timer;

// Layout: stand-in (the image keeps 3.0f and a third here, behind Timer's vtable and ahead of the next object's
// strings, though the first function left that uses either is two objects on: a function the link dropped used
// them first, and nothing shows its body)
#pragma code_seg(push, ".text$s")
float ScaleAndAdd_MAYBE(float a, float b) {
	return a * 0.33333334f + b * 3.0f;
}
#pragma code_seg(pop)
