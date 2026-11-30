/* JSRF Decompilation: JSRF/Hud/CScoreCounter.hpp
Declarations for the object at 0x0010A390 (see CScoreCounter.cpp): the action
CScoreCounter (vtable 0x001D20A0, 16 slots), the counter of a seven-digit number (the
score of the window of the mission manager) that rolls to a new value digit by digit.

The shared quad and glyph types come from CSlotGlyphs_MAYBE.hpp.
*/

#ifndef CSCORECOUNTER_HPP
#define CSCORECOUNTER_HPP

#include "../Mission/CMissionWindow.hpp"   // CMissionWindow (the window), Progress, MenuVertex
#include "CSlotGlyphs_MAYBE.hpp"   // quad objects and glyph tables
#include "CTextBox.hpp"   // rint, WriteDigits

extern BOOL g_alphaBlendEnabled;

// Where the seven digits sit: x and y of each (8 bytes), and the viewport of each player's
// window (16 bytes each, after them)
extern float  g_digitPositions[][2];
extern D3DRECT g_playerViewports[];

struct CScoreCounter : CActBase {
	CQuadBatch *   quad;            // 0x44, g_drawFactory slot 0x24 (kind 0xF)
	UINT            saved;           // 0x48, state of the quad object
	int             digits[7];       // 0x4C, glyph per digit (-1 none) of shown, WriteDigits with 7 digits
	int             next[7];         // 0x68, glyph per digit of value that differs from digits (-1 where equal)
	BYTE            pad_0x84[0xA0 - 0x84];
	int             shown;           // 0xA0, the number the digits show
	int             value;           // 0xA4, owner's GetPlayerWord(6)
	MenuVertex  frame[4];        // 0xA8, the label
	MenuVertex  vertices[4];     // 0x108, one glyph
	int             texIndex;        // 0x168, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            state;           // 0x16C, 0 starts, 1 waits for a new number, 3 rolls
	UINT            counter;         // 0x170
	float           slide;           // 0x174, how far the digits have rolled (19 pixels at the end)
	eACTID          ownerId;         // 0x178, constructor argument 4

	CScoreCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010A390
	virtual ~CScoreCounter();                                       // 0x0010A580, scalar deleting destructor 0x0010ABB0
	virtual void Exec0Default();                                   // 0x0010A5E0
	virtual void DrawListDefault(unsigned phase);                // 0x0010A750

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
