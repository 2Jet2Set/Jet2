/* JSRF Decompilation: JSRF/Menu/CMarquee.hpp
Declarations for the object at 0x000F97D0 (see CMarquee.cpp): the action
CMarquee (vtable 0x001D07F8, 0x74 bytes), a line of text that scrolls from
the right edge of the screen to the left.
*/

#ifndef CMARQUEE_HPP
#define CMARQUEE_HPP

#include "../Event/Action.hpp"

// Width of a string in pixels at a scale (cdecl, also in CUncoveredPauseMenu.hpp)
float TextStringWidth(float scale, char * text);
// Draws a string; cdecl, x/y in 640x480 pixels
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

struct CMarquee : CActBase {
	char * text;     // 0x44
	float  gap_MAYBE; // constructor argument (5.0f from PauseWindow, the only caller)
	float  y;        // 0x4C
	void * link_MAYBE; // 0 at first
	float  x;        // 0x54, starts at 640.0
	float  y2;       // 0x58, copy of y
	BYTE   pad_0x5C[4];
	float  speed;    // 0x60, pixels per frame
	float  width;    // 0x64, width of the text
	BYTE   pad_0x68[4];
	int    state;    // 0x6C
	int    frame_MAYBE;

	CMarquee(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, float gap_MAYBE, float y, float speed, char * text);   // 0x000F97D0
	virtual ~CMarquee();                                       // 0x000F9820, scalar deleting destructor 0x000F9890
	virtual void Exec0Default();                                   // 0x000F9830
	virtual void DrawListDefault(unsigned phase);                // inline, folded from 0x00115F40

	// run in the other passes as in the default pass
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void DrawListEvent        (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam    (unsigned phase) { DrawListDefault(phase); }
};

#endif
