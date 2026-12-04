/* JSRF Decompilation: JSRF/Hud/CPlayerSprite.hpp
Declarations for the object at 0x001005F0 (see CPlayerSprite.cpp): the action
CPlayerSprite (vtable 0x001D1D00, 16 slots), a sprite that follows the screen
position of the player's camera target and is drawn beside it. It has three
versions (kind 0, 1 and 2) with a state function each.
*/

#ifndef CPLAYERSPRITE_HPP
#define CPLAYERSPRITE_HPP

#include "../Menu/CClearScreen.hpp"   // CMissionWindow, and CharacterGridMenu.hpp (Progress, Motion)

// The camera of the owner's player (found by the id at CMissionWindow::cameraId); only
// the fields read by the draw are named
// Layout: stand-in (the player's camera seen through pads to the members the huds read)
struct HudCameraView : CActBase {
	float  position[3];                 // 0x44, LookAt from
	BYTE   pad_0x50[0x5C - 0x50];
	float  target[3];                   // 0x5C, LookAt to
	BYTE   pad_0x68[0x7C - 0x68];
	int    angle;                       // 0x7C, LookAt roll
	BYTE   pad_0x80[0x208 - 0x80];
	int    mode;                        // 0x208, 0xE hides the sprite
	BYTE   pad_0x20C[0x22C - 0x20C];
	UINT   projection;                 // first argument of CMGameGL slot 0x7C
};

void SetMenuFlag(int kind, BOOL set);

struct CPlayerSprite : CActBase {
	int               state;        // 0x44, of the state function
	int               player;       // 0x48, CMissionWindow::PlayerCursor (the cursor of the player, 0-3)
	Progress *  sprite;       // 0x4C, FileGet(eFILETYPE_SPRNORM, 0, 1, n)
	Motion *  animation;    // 0x50, the one that runs
	float             frame;        // 0x54
	Motion *  animation2;   // 0x58, kind 2: FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2D)
	Motion *  animation3;   // 0x5C, kind 2: FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2E)
	int               kind;         // 0x60, constructor argument 5 (0, 1 or 2): the state function and the files
	int               lastPick_MAYBE; // -1 at first
	int               spare1_MAYBE;
	float             screen[2];    // 0x6C, the camera target on the screen (CMGameGL slot 0x90)
	D3DVECTOR         offset;       // 0x74, (-32, 24, 1220)
	DWORD             spare2_MAYBE;
	DWORD             spare3_MAYBE;
	DWORD             spare4_MAYBE;
	int               shown;        // 0x8C, 1 when the sprite is drawn
	eACTID            ownerId;      // 0x90, constructor argument 4

	CPlayerSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int kind);   // 0x001005F0
	virtual ~CPlayerSprite();                                       // 0x00100710, scalar deleting destructor 0x00100D60
	virtual void Exec0Default();                                   // 0x00100770
	virtual void DrawListDefault(unsigned phase);                // 0x00100D80

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void PlaceSprite(float * out);
	void State0();
	void State1();
	void State2();
};

typedef void (CPlayerSprite::*PlayerSpriteState)();

#endif
