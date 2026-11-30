/* JSRF Decompilation: JSRF/Hud/TargetSprite.hpp
Declarations for the object at 0x00104E00 (see TargetSprite.cpp): the action
CTargetSprite (vtable 0x001D1F58, 16 slots), a sprite model that follows the screen
position of the target of the player's camera and is drawn beside it, tinted by how
far the target is (a relative of CPlayerSprite, CPlayerSprite). It has no Exec0Default.
*/

#ifndef TARGETSPRITE_HPP
#define TARGETSPRITE_HPP

#include "NumberCounter.hpp"   // the quad object, the tables of glyphs
#include "CPlayerSprite.hpp"   // HudCameraView, the sprite types, FileGet
#include "../Mission/CTalkEvent.hpp"   // PlayerCamera

struct CTargetSprite : CActBase {
	DWORD             quadSlot_MAYBE;
	int               player;         // 0x48, the cursor of the player (PlayerCamera::GetPlayerCursor), set by the draw
	Progress *  files[3];       // 0x4C, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFB + n), picked by the camera parent's word at 0x1030
	Motion *  animation;      // 0x58, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2C)
	D3DVECTOR         offset;         // 0x5C, (-32, 24, 1220)
	D3DVECTOR         secondOffset_MAYBE;       // zero
	float             screen[2];      // 0x74, the camera target on the screen (CMGameGL slot 0x90)

	CTargetSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00104E00
	virtual ~CTargetSprite();                                       // 0x00104EE0, scalar deleting destructor 0x00105050
	virtual void DrawListDefault(unsigned phase);                // 0x00105070

	// Inline slots (the Exec0 passes of the other states call Exec0Default, the base no-op)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void PlaceSprite(float * out);
};

#endif
