/* A child action of the save menu (CSaveMenu::children[1], vtable 0x001D8CD0, 0xA0 bytes, SaveSlots):
the three save slots, following the cursor of the menu. */
#ifndef CSAVESLOTS_HPP
#define CSAVESLOTS_HPP

#include "../Event/Action.hpp"


struct CSaveSlots : CActBase {
	DWORD            unused_0x44;
	int              selected;     // 0x48, slot under the cursor
	int              previous;     // 0x4C, the slot of the last frame
	DWORD            pictureSet_MAYBE;
	UINT             mode;         // 0x54, constructor argument
	Progress * modeTitle;
	Progress *       slots[3];     // 0x5C, a picture per slot
	Progress * headerSprite;
	Motion * headerAnim;
	float            headerFrame;     // frame of headerAnim
	DWORD            unused_0x74;
	DWORD            unused_0x78;
	DWORD            unused_0x7C;
	Progress * background;
	Motion * backgroundAnim;
	float            backgroundFrame;     // frame of backgroundAnim
	D3DVECTOR        position;     // 0x8C
	UINT             state;        // 0x98, 0 and 1 start, 3 runs
	DWORD            timer_MAYBE;

	CSaveSlots(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, int pictureSet_MAYBE);   // 0x0011DA60
	virtual ~CSaveSlots();                                       // 0x0011DC20, scalar deleting destructor 0x0011E0E0
	virtual void Exec0Default();                                   // 0x0011DC30
	virtual void DrawListDefault(unsigned phase);                // 0x0011DD10

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
