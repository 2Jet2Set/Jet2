/* JSRF Decompilation: JSRF/Hud/TrickName.hpp
Declarations for the object at 0x00104490 (see TrickName.cpp): the action
CTrickName (vtable 0x001D1ED8, 16 slots), the name of the trick that a window of the
mission manager has just scored: it slides in from the left, stays for 120 frames and
fades out. The text is drawn with the game font, the names are the trick name tables.
*/

#ifndef TRICKNAME_HPP
#define TRICKNAME_HPP

#include "CNumberPair.hpp"   // the quad object, drawText, the tables of glyphs

// The names of the tricks by language, then by trick (grind: three groups of 23)
extern char ** airTrickNames[5];
extern char ** grindTrickNames[5];
extern char ** invertTrickNames[5];

// Where the text of the window of each row sits (x, y)
extern float g_textRowPositions_MAYBE[][2];

struct CTrickName : CActBase {
	int     trick;          // 0x44, the parent's word at 0x16DC (the index of the trick)
	DWORD   spare1_MAYBE;
	int     kind;           // 0x4C, the parent's word at 0x16E0: 3 invert, negative air, else the grind group
	DWORD   spare2_MAYBE;
	int     row;            // 0x54, constructor argument 4, the row of g_textRowPositions_MAYBE
	UINT    state;          // 0x58
	UINT    counter;        // 0x5C
	float   alpha;          // 0x60
	float   slide;          // 0x64, 0 hidden to the left, 1 in place

	CTrickName(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row);   // 0x00104490
	virtual ~CTrickName();                                       // 0x001044F0, scalar deleting destructor 0x00104790
	virtual void Exec0Default();                                   // 0x00104500
	virtual void DrawListDefault(unsigned phase);                // 0x001045D0

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
