/* A child action of the save menu (CSaveMenu::children[0], vtable 0x001D8E88, 0xD8 bytes, SaveFileMenu):
the nine items of the first menu of the save screen, its decorations and titles. */
#ifndef CSAVEFILEMENU_HPP
#define CSAVEFILEMENU_HPP

#include "../Event/Action.hpp"


struct CSaveFileMenu : CActBase {
	UINT             mode;         // 0x44, constructor argument
	DWORD            unused_0x48;
	int              selected;     // 0x4C, item under the cursor
	int              previous;     // 0x50, the item of the last frame
	Progress *       modeTitle;     // FileGet(eFILETYPE_SPRNORM, 0, 1, mode + 0x91)
	Progress *       firstItem;     // FileGet(eFILETYPE_SPRNORM, 0, 1, 0x94), item 0
	Progress *       otherItems;     // FileGet(eFILETYPE_SPRNORM, 0, 1, 0x95), items 1-8
	Progress *       decorations;     // FileGet(eFILETYPE_SPRNORM, 0, 1, 0x93), the four decorations
	BYTE             pad_0x64[0x88 - 0x64];
	D3DVECTOR        position;     // 0x88
	Progress * background;     // FileGet(eFILETYPE_SPRNORM, 0, 1, 0x90)
	Motion * backgroundAnim;     // FileGet(eFILETYPE_SPRNORM, 0, 2, 0x15)
	float            frame;        // 0x9C, of backgroundAnim
	float            blend;        // 0xA0, 0 to 1 and back
	float            step;         // 0xA4, direction of blend
	float            pulse;        // 0xA8, counts down from 0.5 and grows the selected item
	UINT             state;        // 0xAC, 0 and 1 start, 3 runs
	DWORD            timer_MAYBE;
	BYTE             pad_0xB4[0xD8 - 0xB4];

	CSaveFileMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode);   // 0x0011E100
	virtual ~CSaveFileMenu();                                       // 0x0011E2A0, scalar deleting destructor 0x0011E8C0
	virtual void Exec0Default();                                   // 0x0011E2B0
	virtual void DrawListDefault(unsigned phase);                // 0x0011E420

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
