/* JSRF Decompilation: JSRF/Hud/CTickGauge.hpp
Declarations for the object at 0x001052D0 (see CTickGauge.cpp): the action
CTickGauge (vtable 0x001D1F98, 16 slots), a gauge of the mission-manager window of a
player: a frame, a fill and a row of tick marks made of glyph quads, filled in
proportion to a value of the owner. A relative of CSummaryGlyphs_MAYBE (CSummaryGlyphs_MAYBE).
*/

#ifndef CTICKGAUGE_HPP
#define CTICKGAUGE_HPP

#include "NumberCounter.hpp"   // the quad object, the tables of glyphs

// One part of the gauge in the table at g_hudCells: where it sits (relative to the window),
// its glyph and its size (32 bytes each)
struct HudCell {
	float       x;
	float       y;
	HudGlyph glyph;
	float       width;
	float       height;
};
extern HudCell g_hudCells[];

// Where the window of each camera layout sits: x, y and a third value per (player + 4 * cameras
// allocated), 12 bytes each
extern float g_playerHudOffsets_MAYBE[][3];
// Offsets and sizes by the slot of the window (8 bytes each)
extern float g_gaugeOffsets[][2];
extern float g_gaugeSizes[][2];
// Glyphs of the frame of the gauge by slot; the fill scale by variant
extern HudGlyph g_hudGlyphs[];
extern float g_variantWidthScales_MAYBE[];

struct CTickGauge : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (kind 4)
	MenuVertex  vertices[6][4]; // 0x48, frame, fill, fill end, tick, left cap, right cap (0x60 bytes each)
	int             texIndex;       // 0x288, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	int             phase;          // 0x28C, 0 first pass, 1 made, 2 follows the value
	UINT            variant;        // 0x290, owner's GetPlayerWord(0x10): the scale of the fill
	float           value;          // 0x294, owner's GetPlayerWord(1), at most maximum
	float           maximum;        // 0x298, owner's GetPlayerWord(0)
	float           valueAtStart_MAYBE;      // the value at the start
	DWORD           unused_0x2A0;
	int             player;         // 0x2A4, owner's PlayerCursor (the cursor of the player)
	int             slot;           // 0x2A8, 0 or 12 with more than one camera: the row of the offset tables
	int             cell;           // 0x2AC, 0 or 3: the first row of the table of parts
	UINT            ticks;          // 0x2B0, number of tick marks: 46, 30 with more than one camera
	eACTID          ownerId;        // 0x2B4, constructor argument 4

	CTickGauge(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x001052D0
	virtual ~CTickGauge();                                       // 0x00105A00, scalar deleting destructor 0x00106370
	virtual void Exec0Default();                                   // 0x00105A60
	virtual void DrawListDefault(unsigned phase);                // 0x001060B0

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
