/* JSRF Decompilation: JSRF/Menu/CClearSprites.hpp
Declarations for the object at 0x0010F870 (see CClearSprites.cpp): the action
CClearSprites (vtable 0x001D2538, 16 slots), six sprites of the clear screen (SPRNORM files 0xF4
to 0xF9) of which one is shown at a time: it steps through them, then holds one and fades it
in and out.
*/

#ifndef CCLEARSPRITES_HPP
#define CCLEARSPRITES_HPP

#include "../Effect/EffectModel.hpp"   // Progress, LightStack, sprites and FileGet
#include "../../MUSASHI/MMatrix.hpp"

extern D3DVECTOR g_defaultPosition_MAYBE;

struct CClearSprites : CActBase {
	UINT              count;         // 0x44, constructor argument 4: the sprite that is held at the end (0: the first)
	UINT              hold;          // 0x48, constructor argument 5: 0 holds the sprite of count at once
	UINT              index;         // 0x4C, the sprite that shows
	Progress *  sprites[6];    // 0x50, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF4 + n), flag 1 set
	UINT              state;         // 0x68, 0 starts, 1 steps, 2 steps up to count, 3 fades, 4 holds, 5 deletes
	UINT              counter;       // 0x6C, frames of a step (10)
	UINT              loops;         // 0x70, rounds of the six sprites (4)
	D3DVECTOR         position;      // 0x74, g_defaultPosition_MAYBE
	float             fade;          // 0x80, 0 to 1 in state 3

	CClearSprites(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT sprite, UINT hold);   // 0x0010F870
	virtual ~CClearSprites();                                       // 0x0010F950, scalar deleting destructor 0x0010FD10
	virtual void Exec0Default();                                   // 0x0010F960
	virtual void DrawListDefault(unsigned phase);                // 0x0010FA60

	// Inline slots (the events call Exec0Default and DrawListDefault; the other slots are the base bodies)
	void Exec0Event()                    { Exec0Default(); }
	void DrawListEvent(unsigned phase) { DrawListDefault(phase); }

	void StartSpriteFade();
	int  IsSpriteHeld();
};

#endif
