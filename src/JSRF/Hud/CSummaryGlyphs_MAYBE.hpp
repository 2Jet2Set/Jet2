/* JSRF Decompilation: JSRF/Hud/CSummaryGlyphs_MAYBE.hpp
Declarations for the object at 0x00103040 (see CSummaryGlyphs_MAYBE.cpp): the action
CSummaryGlyphs_MAYBE (vtable 0x001D1E58, 16 slots), the larger relative of
CSlotGlyphs_MAYBE (CSlotGlyphs_MAYBE): four glyph quads instead of two, for the player of
a mission-manager window.
*/

#ifndef CSUMMARYGLYPHS_MAYBE_HPP
#define CSUMMARYGLYPHS_MAYBE_HPP

#include "CSlotGlyphs_MAYBE.hpp"   // the quad object, the tables of glyphs

#include "../Mission/MissionStats.hpp"
void FillPauseSummary(struct MissionStats * out);

// Offsets of the strips by the camera layout (x, then y)
extern float g_frameOriginX;
extern float g_frameOriginY;
extern float g_glyphOriginX;
extern float g_glyphOriginY;
extern float g_summaryLayoutOffsets[][3];
extern float g_platePosX_MAYBE;
extern float g_platePosY_MAYBE;
extern float g_plateWidth_MAYBE;
extern float g_plateHeight_MAYBE;
extern HudGlyph g_iconGlyph_MAYBE;

struct CSummaryGlyphs_MAYBE : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (kind 4)
	int             slot;           // 0x48, owner's GetPlayerWord(9)
	int             slotMade;       // 0x4C
	int             glyph;          // 0x50, the 4th dword of the block that FillPauseSummary fills: the row of g_hudDigitGlyphs
	MenuVertex  vertices[4][4]; // 0x54, four quads
	int             texIndex;       // 0x1D4, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;          // 0x1D8, state of the quad object
	int             player;         // 0x1DC, owner's PlayerCursor (the cursor of the player)
	DWORD           unused_0x1E0;
	int             phase;          // 0x1E4
	DWORD           spare_MAYBE;
	int             alpha;          // 0x1EC, 0xFF
	eACTID          ownerId;        // 0x1F0, constructor argument 4

	CSummaryGlyphs_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x00103040
	virtual ~CSummaryGlyphs_MAYBE();                                       // 0x00103560, scalar deleting destructor 0x00103D40
	virtual void Exec0Default();                                   // 0x001035C0
	virtual void DrawListDefault(unsigned phase);                // 0x00103AE0

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
