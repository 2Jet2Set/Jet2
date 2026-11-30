/* JSRF Decompilation: JSRF/Hud/NumberCounter.hpp
Declarations for the object at 0x001047B0 (see NumberCounter.cpp): the action
CNumberCounter (vtable 0x001D1F18, 16 slots), the counter of a number of three digits
beside a window of the mission manager: it plays a sound when the number changes, stays
for 120 frames and fades out (the alpha is a byte here, not a float). Its siblings
CDigitCounter (DigitCounter) and CCounterWindow (CounterWindow) count other things.
*/

#ifndef NUMBERCOUNTER_HPP
#define NUMBERCOUNTER_HPP

#include "TrickName.hpp"   // the quad object, the tables of glyphs, g_textRowPositions_MAYBE
// Plays a sound (CSpriteChild, whose header cannot be included together with the quad object)
void __cdecl PlaySystemSound(UINT soundId);

// The label (glyph 1 of the table at g_hudFrameGlyph), and the places of the digits and of the label
extern HudGlyph g_numberFrameGlyph;
extern float g_counterDigitOffsets[][2];
extern float g_counterFrameX;
extern float g_counterFrameWidth;
extern float g_counterFrameHeight;

struct CNumberCounter : CActBase {
	CQuadBatch *   quad;            // 0x44, g_drawFactory slot 0x24 (kind 4)
	int             digits[3];       // 0x48, glyph per digit (0 fill) of value, WriteDigits with 3 digits
	MenuVertex  frame[4];        // 0x54, the label
	MenuVertex  vertices[4];     // 0xB4, one glyph
	int             texIndex;        // 0x114, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;           // 0x118, state of the quad object
	int             value;           // 0x11C, owner's GetPlayerWord(11) + 1
	int             shown;           // 0x120, value when the digits were made
	int             row;             // 0x124, constructor argument 4, the row of g_textRowPositions_MAYBE
	UINT            state;           // 0x128
	UINT            counter;         // 0x12C
	int             alpha;           // 0x130, 0xFF to 0
	eACTID          ownerId;         // 0x134, the object that counts

	CNumberCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row, eACTID ownerId);   // 0x001047B0
	virtual ~CNumberCounter();                                       // 0x00104930, scalar deleting destructor 0x00104DE0
	virtual void Exec0Default();                                   // 0x00104990
	virtual void DrawListDefault(unsigned phase);                // 0x00104AB0

	// Inline slots (the Exec0 passes of the other states call Exec0Default; slot 10, Exec0FreezeCam, is the base no-op)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListFreezeCam(unsigned phase) { DrawListDefault(phase); }
};

#endif
