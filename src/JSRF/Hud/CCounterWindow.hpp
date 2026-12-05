/* The counter of collected souls shown beside a window of the mission manager (vtable 0x001D1CB0,
CounterWindow): three groups of digit sprites and a label. */
#ifndef CCOUNTERWINDOW_HPP
#define CCOUNTERWINDOW_HPP

#include "../Event/Action.hpp"


struct CCounterWindow : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (0x10 bytes, 0)
	int             digits0[4];     // 0x48, glyph per digit (-1 none) of value0, WriteDigits with 4 digits
	int             digits1[4];     // 0x58, of value1
	int             digits2[4];     // 0x68, of value2 (8 digits, only the first four are drawn)
	BYTE            pad_0x78[0x88 - 0x78];
	int             value0;         // 0x88, owner's GetPlayerWord(0xD)
	int             shown0;         // 0x8C, value0 when the digits were made
	int             value1;         // 0x90, GetPlayerWord(0xE)
	int             shown1;         // 0x94
	int             value2;         // 0x98, GetPlayerWord(0xF)
	int             shown2;         // 0x9C
	MenuVertex  vertices[4];    // 0xA0, one glyph
	int             texIndex;       // 0x100, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;          // 0x104, state of the quad object
	int             kind;           // 0x108, constructor argument 4: the row of g_textRowPositions_MAYBE
	UINT            state;          // 0x10C
	UINT            counter;        // 0x110
	float           alpha;          // 0x114
	float           slide;          // 0x118, 0 hidden to the left, 1 in place
	float           alpha2;         // 0x11C
	eACTID          ownerId;        // 0x120, constructor argument 5: the object that counts

	CCounterWindow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row, eACTID ownerId);   // 0x000FFB90
	virtual ~CCounterWindow();                                       // 0x000FFD10, scalar deleting destructor 0x001005D0
	virtual void Exec0Default();                                   // 0x000FFD70
	virtual void DrawListDefault(unsigned phase);                // 0x000FFFD0

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
