/* JSRF Decompilation: JSRF/Hud/CCanCounter.hpp
Declarations for the object at 0x0010D820 (see CCanCounter.cpp): the action
CCanCounter (vtable 0x001D2370, 16 slots), the counter of the cans of the window of a player
in the mission manager: a number of two digits and a can sprite that plays its animation
whenever the number goes up or down. The window (CMissionWindow, part 4 at 0x54) asks it to
start the animation (0x0010E070), to add cans that appear one by one (0x0010E0A0) and to set
the number (0x0010E0C0).
*/

#ifndef CCANCOUNTER_HPP
#define CCANCOUNTER_HPP

#include "CTickGauge.hpp"   // the quad object, the tables of glyphs, g_alphaBlendEnabled
#include "../Mission/CMissionWindow.hpp"   // CMissionWindow (the owner)

// Used by the window and the counters of its parts (cdecl, MissionWindowInterface)
void __cdecl MakeWindowThrowOrFall(UINT ActID, int type, int modelKind, float throwAngle);

// Places of the counter by the window layout (player + 4 * cameras allocated; twelve bytes each: x, y,
// z) and the origin they are added to; the places of the can sprite
extern float g_canCounterX;
extern float g_canCounterY;
extern float g_canCounterPlaces[][3];
extern float g_canSpriteOffsets[][3];

struct CCanCounter : CActBase {
	Progress *   sprite;      // 0x44, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x3C): the can
	Motion *   animation;   // 0x48, FileGet(eFILETYPE_SPRNORM, 0, 2, 6)
	float              frame;       // 0x4C
	CQuadBatch *      quad;        // 0x50, g_drawFactory slot 0x24 (kind 20): the digits
	UINT               saved;       // 0x54, state of the quad object
	MenuVertex     vertices[4]; // 0x58, one digit
	int                value;       // 0xB8, owner's GetPlayerWord(5): the cans
	int                shown;       // 0xBC, value when the owner was last asked
	int                startCans_MAYBE;
	UINT               up;          // 0xC4, cans gained at the last change
	UINT               down;        // 0xC8, cans lost at the last change, in fives
	int                pending;     // 0xCC, cans still to add one by one
	int                digits[2];   // 0xD0, glyph per digit of value (0 fill), WriteDigits with 2 digits
	int                limit;       // 0xD8, owner's GetPlayerWord(4)
	int                player;      // 0xDC, owner's PlayerCursor (the cursor of the player)
	float              scale;       // 0xE0, 1.0, 1.4 with more than one camera
	int                texIndex;    // 0xE4, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	DWORD              unused_0xE8;
	int                state;       // 0xEC, 0 starts, 1 waits, 2 plays the animation
	UINT               counter;     // 0xF0
	float              position[3]; // 0xF4
	eACTID             ownerId;     // 0x100, constructor argument 4

	CCanCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010D820
	virtual ~CCanCounter();                                       // 0x0010D9D0, scalar deleting destructor 0x0010E100
	virtual void Exec0Default();                                   // 0x0010DA30
	virtual void DrawListDefault(unsigned phase);                // 0x0010DC60

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void PlayCanAnimation();
	void UseCanPowerUp_overlaychild_MAYBE(int count);
	void SetCanCount(UINT cans);
};

#endif
