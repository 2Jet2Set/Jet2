/* JSRF Decompilation: JSRF/Core/FRNG.hpp
Types of the object 0x00066920-0x0006698F: FRNG (global g_fRng at 0x00251F28),
the game's random number generator. Several objects keep an FRNG of their own
(ClothGrid_MAYBE, PlayerSnapshot).
*/

#ifndef FRNG_HPP
#define FRNG_HPP

#include <stddef.h>
#include <xtl.h>

struct FRNG {
	UINT state; // 0x00, 15 bits

	FRNG();
	float get();
	void seed(UINT seed);
};
extern FRNG g_fRng;

// The generator without the conversion to a float: steps the state and
// returns it (called with the generator in ecx, as CScatterEffect_MAYBE.hpp declares it)
UINT __fastcall StepRng(void * random);

#endif
