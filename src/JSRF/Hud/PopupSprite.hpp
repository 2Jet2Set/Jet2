/* JSRF Decompilation: JSRF/Hud/PopupSprite.hpp
Declarations for the object at 0x00106390 (see PopupSprite.cpp): the action
CPopupSprite (vtable 0x001D1FD8, 16 slots), a sprite model that pops up at the projected
position of a point (the camera target of the player, or a position given by the creator),
grows to its size, plays its animation in a loop and shrinks away. A relative of
CPlayerSprite (CPlayerSprite) and CTargetSprite (TargetSprite).
*/

#ifndef POPUPSPRITE_HPP
#define POPUPSPRITE_HPP

#include "CPlayerSprite.hpp"   // HudCameraView, the sprite types, FileGet

// The owner of the windows 0x115E-0x1162 is the class CMissionWindow (vtable 0x001D2020, CMissionWindow.hpp)

struct CPopupSprite : CActBase {
	DWORD             flags;         // 0x44, constructor argument 6: bit 31 clear follows the position at target, bit 30 shows the sprite
	int               state;         // 0x48, 0 starts, 2 grows, 3 plays, 5 shrinks, 6 deletes
	int               player;        // 0x4C, CMissionWindow::PlayerCursor (the cursor of the player, 0-3)
	Progress *  sprite;        // 0x50, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x3A)
	Motion *  animation;     // 0x54, FileGet(eFILETYPE_SPRNORM, 0, 2, 5)
	float             frame;         // 0x58
	float             speed;         // 0x5C, frames per step: 1, or 2 (SetPace)
	DWORD             colour;        // 0x60, tint of the sprite
	float             alpha;         // 0x64, 0 to 1
	float             alphaStep;     // 0x68, 1 / 15
	D3DVECTOR *       target;        // 0x6C, constructor argument 5 (when bit 31 of flags is clear)
	D3DVECTOR         position;      // 0x70, copy of the position
	float             screen[2];     // 0x7C, the position on the screen (CMGameGL slot 0x90)
	float             scale;         // 0x84, 10 at first, 1 when grown
	UINT              counter;       // 0x88
	D3DVECTOR         offset;        // 0x8C, (-32, 24, 1220)
	eACTID            ownerId;       // 0x98, constructor argument 4

	// The plain action constructor, in the class as CTouchTrigger has it; nothing here calls it, but being in
	// the class it holds the scalar deleting destructor back behind the destructor.
	// Layout: stand-in (a constructor nothing calls, kept to hold the scalar deleting destructor back)
	CPopupSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {}
	CPopupSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, D3DVECTOR * position, DWORD flags);   // 0x001067A0
	virtual ~CPopupSprite();                                       // 0x00106390, scalar deleting destructor 0x001068C0
	virtual void Exec0Default();                                   // 0x001063A0
	virtual void DrawListDefault(unsigned phase);                // 0x001068E0

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void EndSprite();
	void SetPace(BOOL fast);
	void PlaceSprite(float * out);
};

#endif
