/* The garage menu's options page: three sprites, two icons and two sliders */
#ifndef COPTIONSPAGE_HPP
#define COPTIONSPAGE_HPP

#include "../Event/Action.hpp"


struct COptionsPage : CActBase {
	enum {
		STATE_NEW,
		STATE_START,
		STATE_RUNS = 3
	};

	DWORD            unused_0x44;
	int              selected;      // PageSelection(13)
	int              previous;      // the selection currently shown
	union {                  // ItemValue(13, i): the first is the highlighted icon,
		int   value;         // the others are slider frames, read as floats
		float fValue;
	}                values[3];
	int              shown[3];      // 0x5C, as last drawn; a change plays a sound
	CModel * pageTitle;       // 0x68
	CModel * sprites[3];      // 0x6C
	DWORD            unused_0x78[3];
	D3DVECTOR        position;      // 0x84
	CModel * icons[2];      // FileGet(eFILETYPE_GARAGE, 0, 2, 0x3B / 0x3C)
	CModel * sliders[2];    // FileGet(eFILETYPE_GARAGE, 0, 2, 0x3D / 0x3E)
	Motion * sliderAnim;    // FileGet(eFILETYPE_GARAGE, 0, 3, 1)
	DWORD            unused_0xA4;
	DWORD            unused_0xA8;
	CModel * background;         // FileGet(eFILETYPE_GARAGE, 0, 2, 0x36)
	Motion * anim;          // FileGet(eFILETYPE_GARAGE, 0, 3, 0)
	float            animFrame;     // 0xB4
	DWORD            amount;
	float            step;          // 1.0
	float            flash;         // 0.5
	UINT             state;         // 0xC4
	int              musicShuffleShown;

	COptionsPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~COptionsPage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	void DrawSpriteTinted(CModel * sprite, float amount);

	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
