/* JSRF Decompilation: JSRF/CTitleScreen.hpp
Types of the object at 0x0007D5D0-0x0007E0DD (provisional name until evidence
names the object): CTitleScreen, the title screen action (a state machine over
the sprites of the title file, with a three-entry menu), and CTitleScreenHost, the
draw-tree action that makes it.

The classes named unk_<address> take the address of their vtable.
*/

#ifndef CTITLESCREEN_HPP
#define CTITLESCREEN_HPP

#include "Action.hpp"
#include "CLensFlare.hpp" // Progress

#include "Motion.hpp"
struct TitleSprites {
	Progress * sprites[7]; // 0..2: logo parts, 4..6: menu entries
};
struct TitleFile {
	TitleSprites *    sprites;       // 0x00
	DWORD                 pad_0x04[5];
	Motion ** animation;     // 0x18
};

// The title screen (vtable 0x001CCEF8). A state machine: Exec0Default calls
// the entry of the exec table for the state (+0x44) and counts frames (+0x48);
// DrawListDefault calls the entry of the draw table.
struct CTitleScreen : CActBase {
	UINT              state;  // state, index of the exec and draw tables
	UINT              frameCount;  // frames since the start
	UINT              stateFrames;  // frames in the state
	BOOL              pressSeen_MAYBE;
	int               menuCursor;  // cursor of the menu, 0 to 2
	float             fadeAmount_MAYBE;
	float             animFrame;  // frame value of the animation
	float             fadeStep;  // step of the fade of a sprite (+0x58 of sprite 1 or 2)
	UINT              lastDirection;  // last direction pressed: 1 up, 2 down
	UINT              directionFrames;  // frames since that press
	UINT              menuFrames;  // frames in the menu state
	BOOL              chosen;  // set when an entry was chosen
	BOOL              saveExists;  // CXboxSaveManager::SaveDataExists, entry 1 is skipped without
	UINT              padConnected;  // bit per connected pad
	TitleSprites * titleSprites; // from the title file
	Motion ** animation; // from the title file

	CTitleScreen(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CTitleScreen();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);

	void WaitOneSecond();
	void PlayAnimationForward();
	void WaitForPress();
	void PulsePressStart();
	void RunTitleMenu();
	void PlayAnimationBackward();
	void PulseUntilPress();
	void DeleteDemoWhenReady();
	void DrawAnimationFrame();
	void DrawLogoParts();
	void DrawAnimationAtStart();
	void DrawPressStart();
	void DrawMenuItems();
	void DrawPressStartScreen();
	void DrawMenuScreen();
	BOOL UpdateControllerConnections();
	void nop();
	void SetView();
};

#include "CTitleScreenHost.hpp"

#endif
