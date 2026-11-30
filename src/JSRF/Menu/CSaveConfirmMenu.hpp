/* A child action of the save menu (CSaveMenu::children[2], vtable 0x001D8EC8, 0x84 bytes, SaveConfirmMenu):
the two buttons of the last menu of the save screen and the message SetMessage sets. */
#ifndef CSAVECONFIRMMENU_HPP
#define CSAVECONFIRMMENU_HPP

#include "../Event/Action.hpp"

struct CSaveConfirmMenu : CActBase {
	DWORD      unused_0x44;
	int        selected;     // 0x48, button under the cursor
	int        previous;     // 0x4C, the button of the last frame
	Progress * buttons[2];   // 0x50, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9A and 0x9B)
	BYTE       pad_0x58[0x60 - 0x58];
	D3DVECTOR  position;     // 0x60
	UINT       state;        // 0x6C, 0 and 1 start, 3 runs
	DWORD      previousState_MAYBE; // 0x70, set to 0 by the constructor only
	float      blend;        // 0x74, 0 to 1 and back
	float      step;         // 0x78, direction of blend
	float      pulse;        // 0x7C, counts down from 0.5 and grows the selected button
	int        message;      // 0x80, index in saveScreenMessages, or -1 for none

	CSaveConfirmMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x0011E8E0
	virtual ~CSaveConfirmMenu();                                       // 0x0011E9D0, scalar deleting destructor 0x0011ED80
	virtual void Exec0Default();                                   // 0x0011E9E0
	virtual void DrawListDefault(unsigned phase);                // 0x0011EAF0

	void SetMessage(int messageIndex);

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
