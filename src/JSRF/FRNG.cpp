// CompileFlags: /Ogityb2 /GF /GX /Gy
// Layout: stand-in (/Ob2 for this unit alone; a game project is built with one set of flags)
/* JSRF Decompilation: JSRF/FRNG.cpp
Object 0x00066920-0x0006698F: FRNG (global g_fRng at 0x00251F28), see
FRNG.hpp. A linear congruential generator: state * 141 + 971, kept
to 15 bits.

Edges. The part in front is CProgress (CProgressObject.cpp), whose scalar
deleting destructor ends at 0x6691D; FRNG's functions carry no EH handler. The
part behind starts at 0x66990 (CSysBoxRegionManager, vtable 0x001CB0F0). The
float 1/32768 (0x001CB0EC) lies in .rdata between the vtables of CProgress and
CSysBoxRegionManager and is first used here.

Built with /Ob2: the constructor is expanded into g_fRng's initializer, which folds into zero storage, so g_fRng has
none, as in the image; it is still compiled out of line, where SparksUpdate's g_stageObjectRng calls it.
*/

#include "FRNG.hpp"

// Address: 0x00066920
// Status: matching
FRNG::FRNG() {
	this->state = 0;
}

// Address: 0x00066930
// Status: matching
UINT __fastcall StepRng(void * random) {
	FRNG * rng = (FRNG *)random;
	rng->state = (rng->state * 0x8D + 0x3CB) & 0x7FFF;
	return rng->state;
}

// Address: 0x00066950
// Status: matching
// Steps the generator and returns a value from 0.0 up to (not including) 1.0.
float FRNG::get() {
	UINT next = (this->state * 0x8D + 0x3CB) & 0x7FFF;
	this->state = next;
	return (float)next * (1.0f / 32768.0f);
}

// Address: 0x00066980
// Status: matching
void FRNG::seed(UINT seed) {
	this->state = seed & 0x7FFF;
}

// Address: 0x00251F28
FRNG g_fRng;
