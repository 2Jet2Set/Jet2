/* A page of the full garage menu CRoboyMenuFull (vtable 0x001D8898, 0xCC bytes, OptionsPage): a row of three
sprites, two icons and two sliders. */
#ifndef COPTIONSPAGE_HPP
#define COPTIONSPAGE_HPP

#include "../Event/Action.hpp"


struct COptionsPage : CActBase {
	DWORD            unused_0x44;
	int              selected;      // the menu's page 13 selection, PageSelection(13)
	int              previous;      // same, the one that is shown
	union {                  // 0x50, ItemValue(13, i); the first is the highlighted icon, the others are
		int   value;         //       the frames of the sliders, read as floats by DrawListDefault
		float fValue;
	}                values[3];
	int              shown[3];      // 0x5C, the values that were last shown (a change plays a sound)
	Progress * background;    // 0x68, FileGet(eFILETYPE_GARAGE, 0, 2, 0x37)
	Progress * sprites[3];    // 0x6C, FileGet(eFILETYPE_GARAGE, 0, 2, 0x3A - i)
	BYTE             pad_0x78[0x84 - 0x78];
	D3DVECTOR        position;      // 0x84
	Progress * icons[2];      // 0x90, FileGet(eFILETYPE_GARAGE, 0, 2, 0x3B / 0x3C)
	Progress * sliders[2];    // 0x98, FileGet(eFILETYPE_GARAGE, 0, 2, 0x3D / 0x3E)
	Motion * sliderAnim;    // 0xA0, FileGet(eFILETYPE_GARAGE, 0, 3, 1)
	DWORD            timer_MAYBE;
	DWORD            counter_MAYBE;
	Progress * frame;         // 0xAC, FileGet(eFILETYPE_GARAGE, 0, 2, 0x36)
	Motion * anim;          // 0xB0, FileGet(eFILETYPE_GARAGE, 0, 3, 0)
	float            animFrame;     // 0xB4
	DWORD            delay_MAYBE;
	float            step;          // 0xBC, 1.0
	float            flash;         // 0xC0, 0.5
	UINT             state;         // 0xC4
	int              musicShuffleShown;

	COptionsPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~COptionsPage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteTinted(Progress * sprite, float amount);

	// Not overridden: execute and draw as in the Default state
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
