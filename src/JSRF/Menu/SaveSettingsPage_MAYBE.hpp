/* A page of the full garage menu CRoboyMenuFull (page 1, vtable 0x001D9090, 0x90 bytes, CSaveSettingsPage_MAYBE): a
background, two sprites and a frame. CStageListPage has the same lighting helper DrawSpriteLit. */
#ifndef SAVESETTINGSPAGE_MAYBE_HPP
#define SAVESETTINGSPAGE_MAYBE_HPP

#include "../Event/Action.hpp"


struct CSaveSettingsPage_MAYBE : CActBase {
	DWORD            unused_0x44;
	int              selected;      // the menu's page 1 selection, PageSelection(1)
	int              previous;      // same, the one that is shown
	Progress * background;    // 0x50
	Progress * sprites[2];    // 0x54
	BYTE             pad_0x5C[0x64 - 0x5C];
	D3DVECTOR        position;      // 0x64
	Progress * frame;         // 0x70
	Motion * anim;          // 0x74
	float            animFrame;     // 0x78
	float            amount;        // 0x7C, how far the selected sprite is lit
	float            step;          // 0x80
	float            flash;         // 0x84
	UINT             state;         // 0x88
	DWORD            timer_MAYBE;

	CSaveSettingsPage_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x0011FA50
	virtual ~CSaveSettingsPage_MAYBE();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteLit(int index, float amount);

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
