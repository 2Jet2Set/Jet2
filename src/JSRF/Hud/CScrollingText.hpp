/* A scrolling line of text of the mission menu (vtable 0x001D3770, CharacterPortraits), like CMarquee. */
#ifndef CSCROLLINGTEXT_HPP
#define CSCROLLINGTEXT_HPP

#include "../Event/Action.hpp"

// Scrolling line of text (vtable 0x1D3770), like CMarquee
struct CScrollingText : CActBase {
	char * text;     // 0x44
	float  gap_MAYBE; // constructor argument
	float  y;        // 0x4C
	void * link_MAYBE;
	float  x;        // 0x54, starts at 640.0
	float  y2;       // 0x58
	BYTE   pad_0x5C[4];
	float  speed;    // 0x60
	float  width;    // 0x64
	BYTE   pad_0x68[4];
	int    state;    // 0x6C
	int    timer_MAYBE;

	CScrollingText(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, float gap_MAYBE, float y, float speed, char * text);
	virtual ~CScrollingText();
	virtual void Exec0Default();
	virtual void Exec0CoveredPause();
	virtual void DrawListCoveredPause(unsigned pass);
	void Exec0Event() { Exec0Default(); }
	void Exec0FreezeCam() { Exec0Default(); }
};

#endif
