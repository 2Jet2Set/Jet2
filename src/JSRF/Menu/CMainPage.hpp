/* A page of the full garage menu CRoboyMenuFull (vtable 0x001D8638, 0xAC bytes, MainPage): a row of six
sprites and a frame. */
#ifndef CMAINPAGE_HPP
#define CMAINPAGE_HPP

#include "../Event/Action.hpp"


struct CMainPage : CActBase {
	DWORD            unused_0x44;
	int              selected;      // the menu's page 0 selection, PageSelection(0)
	int              previous;      // same, the one that is shown
	Progress * sprites[6];    // 0x50, FileGet(eFILETYPE_MAP, 0, 1, 8 + i) or (eFILETYPE_GARAGE, 0, 2, 0x44 + i)
	BYTE             pad_0x68[0x80 - 0x68];
	D3DVECTOR        position;      // 0x80
	Progress * frame;         // 0x8C
	Motion * anim;         // 0x90, FileGet(eFILETYPE_MAP, 0, 2, 0) or (eFILETYPE_GARAGE, 0, 3, 4)
	float            animFrame;     // 0x94
	float            amount;        // 0x98, how far the highlighted sprite is lit
	float            step;          // 0x9C, 1.0
	float            flash;         // 0xA0, 0.5
	UINT             state;         // 0xA4
	DWORD            timer_MAYBE;

	CMainPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CMainPage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteLit(int index, float amount);
	void DrawSpriteDim(int index);

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
