/* A page of the full garage menu CRoboyMenuFull (vtable 0x001D8798, 0xA0 bytes, StageListPage): a frame, a
background and a row of four sprites. */
#ifndef CSTAGELISTPAGE_HPP
#define CSTAGELISTPAGE_HPP

#include "../Event/Action.hpp"


struct CStageListPage : CActBase {
	DWORD            unused_0x44;
	int              selected;      // the menu's page 6 selection, PageSelection(6)
	int              previous;      // same, the one that is shown
	Progress * background;    // 0x50, FileGet(eFILETYPE_GARAGE, 0, 2, 0x1C)
	Progress * sprites[4];    // 0x54, FileGet(eFILETYPE_GARAGE, 0, 2, n)
	BYTE             pad_0x64[0x74 - 0x64];
	D3DVECTOR        position;      // 0x74
	Progress * frame;         // 0x80, FileGet(eFILETYPE_GARAGE, 0, 2, 0x1B)
	Motion * anim;          // 0x84, FileGet(eFILETYPE_GARAGE, 0, 3, 0)
	float            animFrame;     // 0x88
	float            amount;        // 0x8C, how far the highlighted sprite is lit
	float            step;          // 0x90, 1.0
	float            flash;         // 0x94, 0.5
	UINT             state;         // 0x98
	DWORD            timer_MAYBE;

	CStageListPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CStageListPage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteLit(int index, float amount);
	void DrawSpriteDim(int index);

	// Not overridden: execute and draw as in the Default state
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
