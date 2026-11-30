/* A page of the full garage menu CRoboyMenuFull (vtable 0x001D8C90, 0xB0 bytes, TutorialPage): one tutorial
entry out of 13, with two sprites picked by the entry, a name and a description. */
#ifndef CTUTORIALPAGE_HPP
#define CTUTORIALPAGE_HPP

#include "../Event/Action.hpp"


struct CTutorialPage : CActBase {
	DWORD            unused_0x44;
	int              selected;      // the menu's page 3 selection, PageSelection(3)
	int              previous;      // same, the one that is shown
	Progress * background;    // 0x50, FileGet(eFILETYPE_MAP, 0, 1, 0x13) or (eFILETYPE_GARAGE, 0, 2, 0x4F)
	Progress * sprites[2];    // 0x54, the two pictures a tutorial entry can show
	BYTE             pad_0x5C[0x80 - 0x5C];
	D3DVECTOR        position;      // 0x80
	Progress * frame;         // 0x8C
	Motion * anim;          // 0x90, animation of the frame
	float            animFrame;     // 0x94
	Progress * overlay;       // 0x98
	float            amount;        // 0x9C, how far the picture is lit
	float            step;          // 0xA0, 1.0
	float            flash;         // 0xA4, 0.5
	UINT             state;         // 0xA8
	DWORD            timer_MAYBE;

	CTutorialPage(CActBase * parent, eACTID index, UINT bitfieldValue);
	virtual ~CTutorialPage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteHighlight(int index, float amount);

	// Not overridden: execute and draw as in the Default state
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
