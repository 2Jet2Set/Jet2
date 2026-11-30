/* JSRF Decompilation: JSRF/Hud/CNumberPair.hpp
Declarations for the object at 0x00103D60 (see CNumberPair.cpp): the action
CNumberPair (vtable 0x001D1E98, 16 slots), two numbers of two digits and a label that
fade in a window of the mission manager: it shows them for 120 frames and fades out.
The quad object and the tables are those of CSlotGlyphs_MAYBE.
*/

#ifndef CNUMBERPAIR_HPP
#define CNUMBERPAIR_HPP

#include "CSummaryGlyphs_MAYBE.hpp"   // the quad object, the tables of glyphs

// Where the two digits of each number are put (x, y per digit; the label origin is the fifth entry)
extern float g_numberPairPlaces[][2];

struct CNumberPair : CActBase {
	CQuadBatch *   quad;            // 0x44, g_drawFactory slot 0x24 (kind 5)
	int             value0;          // 0x48, constructor argument 5
	int             value1;          // 0x4C, constructor argument 6
	int             digits0[2];      // 0x50, glyph per digit of value0 (-1 none), WriteDigits with 2 digits
	int             digits1[2];      // 0x58, glyph per digit of value1 (0 fill)
	MenuVertex  vertices[4];     // 0x60, one glyph
	MenuVertex  frame[4];        // 0xC0, the label
	int             texIndex;        // 0x120, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;           // 0x124, state of the quad object
	DWORD           unused_0x128;
	UINT            state;           // 0x12C
	UINT            counter;         // 0x130
	float           alpha;           // 0x134
	eACTID          ownerId;         // 0x138, constructor argument 4

	CNumberPair(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int first, int second);   // 0x00103D60
	virtual ~CNumberPair();                                       // 0x00103F50, scalar deleting destructor 0x00104470
	virtual void Exec0Default();                                   // 0x00103FB0
	virtual void DrawListDefault(unsigned phase);                // 0x001040B0

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
