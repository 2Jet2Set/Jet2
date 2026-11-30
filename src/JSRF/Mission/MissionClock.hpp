/* JSRF Decompilation: JSRF/Mission/MissionClock.hpp
Declarations for the object at 0x0010E8F0 (see MissionClock.cpp): the action
CMissionClock (vtable 0x001D23F0, 16 slots), a clock of a mission
window: minutes, seconds and hundredths as three pairs of glyph quads and a label.
*/

#ifndef MISSIONCLOCK_HPP
#define MISSIONCLOCK_HPP

#include "../Hud/CSlotGlyphs_MAYBE.hpp"   // the quad object and the glyph tables

extern HudGlyph g_hudGlyphs[];
extern float g_gaugeSizes[][2];
// Where the clock sits: x and y of the origin per (player + 4 * cameras allocated), 12 bytes each
extern float g_playerOriginOffsets_MAYBE[][3];
// Offsets of the glyphs by (pair + 2 * type): minutes, seconds, hundredths, label (8 bytes each)
extern float g_glyphPositions1_MAYBE[][2];
extern float g_glyphPositions2_MAYBE[][2];
extern float g_glyphPositions3_MAYBE[][2];
extern float g_labelPositions_MAYBE[][2];

struct CMissionClock : CActBase {
	DWORD           flags;          // 0x44, constructor argument 8: bit 31 follows the window of the owner's player
	DWORD           hidden;         // 0x48, bit 31 hides the clock (SetClockHidden)
	CQuadBatch *   quad;           // 0x4C, g_drawFactory slot 0x24 (kind 0x10)
	int             digits[3][4];   // 0x50, minutes, seconds, hundredths: WriteDigits with 2 digits
	float           total;          // 0x80, constructor argument 4
	float           time;           // 0x84, in seconds, -1 at first
	DWORD           lastTime_MAYBE;       // 0
	MenuVertex  label[4];       // 0x8C
	MenuVertex  glyph[4];       // 0xEC
	float           yOffset;        // 0x14C, 0 or 40
	int             texIndex;       // 0x150, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;          // 0x154, state of the quad object
	DWORD           colour;         // 0x158
	DWORD           playerKnown_MAYBE;      // 0
	int             type;           // 0x160, constructor argument 5: the row of the tables and the method that sets the time
	DWORD           wholeSeconds_MAYBE;      // constructor argument 6
	DWORD           extraFlags_MAYBE;      // 0
	eACTID          ownerId;        // 0x16C, constructor argument 7
	int             player;         // 0x170, owner's PlayerCursor (the cursor of the player)

	CMissionClock(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD frames, int kind, DWORD wholeSeconds, eACTID ownerId, DWORD flags);   // 0x0010E8F0
	virtual ~CMissionClock();                  // 0x0010EAB0, scalar deleting destructor 0x0010F4E0
	virtual void Exec0Default();                                   // 0x0010EB10
	virtual void DrawListDefault(unsigned phase);                // 0x0010EC10

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void SetTimeFromTotal();
	void SetTimeFromCounter();
};

// The method that sets the time, by kind (0x0010F3F0 for 0, 1 and 4-6, 0x0010F410 for 2 and 3)
extern void (CMissionClock::* g_missionClockMethods[])();

// Hides (hidden) or shows the clock
void __cdecl SetClockHidden(CMissionClock * clock, BOOL hidden);

int __cdecl tint(float x);

#endif
