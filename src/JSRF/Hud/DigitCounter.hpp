/* JSRF Decompilation: JSRF/Hud/DigitCounter.hpp
Declarations for the object at 0x00101BE0 (see DigitCounter.cpp): the action
CDigitCounter (vtable 0x001D1D90, 16 slots), the counter of a number (four
digits) that slides in beside a window of the mission manager, stays for 120
frames and fades out. Its sibling CCounterWindow (CounterWindow) shows three
numbers; the quad object and the tables are those of CSlotGlyphs_MAYBE.
*/

#ifndef DIGITCOUNTER_HPP
#define DIGITCOUNTER_HPP

#include "CSlotGlyphs_MAYBE.hpp"   // the quad object and the glyph tables

// Where the glyphs of the four digits are put (x, and a y that nothing reads)
extern HudGlyph g_hudFrameGlyph;
extern float g_hudSlotPositions_MAYBE[][2];
extern HudGlyph g_plateGlyphs_MAYBE[];
extern float g_labelFrameWidth;
extern float g_labelFrameHeight;
extern float g_textRowPositions_MAYBE[45][2];
// Layout: stand-in (a macro that views the table shifted by one float and cast to rows, to read its second column)
#define g_textRowYs_MAYBE ((float (*)[2])((float *)g_textRowPositions_MAYBE + 1)) // the second column of the same table

struct CDigitCounter : CActBase {
	CQuadBatch *   quad;            // 0x44, g_drawFactory slot 0x24
	int             digits[4];       // 0x48, glyph per digit (-1 none) of value, WriteDigits with 4 digits
	int             shown;           // 0x58, value when the digits were made
	int             value;           // 0x5C, owner's GetPlayerWord(10)
	MenuVertex  frame[4];        // 0x60, the label
	MenuVertex  vertices[4];     // 0xC0, one glyph
	int             texIndex;        // 0x120, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;           // 0x124, state of the quad object
	int             kind;            // 0x128, the row of g_textRowYs_MAYBE
	UINT            state;           // 0x12C
	UINT            counter;         // 0x130
	float           alpha;           // 0x134
	eACTID          ownerId;         // 0x138, the object that counts
	float           slide;           // 0x13C, 0 hidden to the left, 1 in place

	CDigitCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, eACTID ownerId);   // 0x00101BE0
	virtual ~CDigitCounter();                                       // 0x00101D60, scalar deleting destructor 0x001022A0
	virtual void Exec0Default();                                   // 0x00101DC0
	virtual void DrawListDefault(unsigned phase);                // 0x00101F20

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
