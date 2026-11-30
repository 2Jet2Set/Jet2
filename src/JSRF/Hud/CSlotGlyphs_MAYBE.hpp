/* JSRF Decompilation: JSRF/Hud/CSlotGlyphs_MAYBE.hpp
Declarations for the object at 0x00102920 (see CSlotGlyphs_MAYBE.cpp): the action
CSlotGlyphs_MAYBE (vtable 0x001D1E18, 16 slots), a two-quad strip of glyph sprites
drawn at a fixed place of the screen (by the number of cameras) for the player
of a mission-manager window.

It also holds the types that the neighbouring objects of the same family use
(unit_00101DC0, CSummaryGlyphs_MAYBE): the 2D quad object that slot 0x24 of
g_drawFactory makes, and the tables of glyph coordinates.
*/

#ifndef CSLOTGLYPHS_MAYBE_HPP
#define CSLOTGLYPHS_MAYBE_HPP

#include "../Menu/CClearScreen.hpp"   // CMissionWindow, MenuVertex, and EffectModel.hpp
#include "CTextBox.hpp"   // rint, WriteDigits

extern BOOL g_alphaBlendEnabled;

#include "HudQuad.hpp"

#include "HudGlyph.hpp"
extern HudGlyph g_hudSlotGlyphs[];
extern HudGlyph g_plateGlyphs_MAYBE[];
extern HudGlyph g_hudDigitGlyphs[];

// Where the window of each camera layout sits: x and y of the origin per
// (player + 4 * cameras allocated), 12 bytes each
extern float g_windowOriginX;
extern float g_windowOriginY;
extern float g_cameraLayoutOffsets[][3];
// Offsets by the slot of the window (8 bytes each)
extern float g_slotOffsets[][2];
extern float g_slotSizes[][2];

struct CSlotGlyphs_MAYBE : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (kind 3)
	int             slot;           // 0x48, owner's GetPlayerWord(8): the row of the glyph and offset tables
	int             slotMade;       // 0x4C, the slot of the first pass
	MenuVertex  vertices[2][4]; // 0x50, two quads (0xB0 for the second)
	int             texIndex;       // 0x110, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	UINT            saved;          // 0x114, state of the quad object
	int             player;         // 0x118, owner's PlayerCursor (the cursor of the player)
	DWORD           unused_0x11C;
	int             phase;          // 0x120, 0 first pass, 1 made, 3 deletes
	DWORD           spare_MAYBE;
	int             alpha;          // 0x128, 0xFF
	eACTID          ownerId;        // 0x12C, constructor argument 4

	CSlotGlyphs_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x00102920
	virtual ~CSlotGlyphs_MAYBE();                                       // 0x00102B90, scalar deleting destructor 0x00103020
	virtual void Exec0Default();                                   // 0x00102BF0
	virtual void DrawListDefault(unsigned phase);                // 0x00102DB0

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
