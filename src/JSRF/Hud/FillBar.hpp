/* JSRF Decompilation: JSRF/Hud/FillBar.hpp
Declarations for the object at 0x0010CF70 (see FillBar.cpp): the action
CFillBar (vtable 0x001D2328, 16 slots), a gauge of the mission manager that fills in
proportion to a value of the owner (value 3 of maximum 2) and changes its colour from blue to
green as it fills. A relative of CTickGauge (CTickGauge).
*/

#ifndef FILLBAR_HPP
#define FILLBAR_HPP

#include "CTickGauge.hpp"   // the quad object, the tables of glyphs, g_alphaBlendEnabled
#include "../Mission/CMissionWindow.hpp"   // CMissionWindow (the owner)

// Truncates to an int (cdecl, 0x0014C6A0)
int __cdecl tint(float x);

// Cells of the second table of parts (x, y, glyph, width, height; 32 bytes each): 0 and 6 are used
extern HudCell g_fillBarCells[];

struct CFillBar : CActBase {
	CQuadBatch *   quad;           // 0x44, g_drawFactory slot 0x24 (kind 10): the bar
	MenuVertex  vertices[3][4]; // 0x48, frame, fill (the right side follows the value), cap
	CQuadBatch *   outline;        // 0x168, g_drawFactory slot 0x24 (kind 1)
	MenuVertex  lines[4];       // 0x16C, drawn with the outline
	int             texIndex;       // 0x1CC, FileGet(eFILETYPE_SPRNORM, 0, 0, 0)
	float           value;          // 0x1D0, owner's GetPlayerWord(3)
	float           maximum;        // 0x1D4, owner's GetPlayerWord(2)
	eACTID          ownerId;        // 0x1D8, constructor argument 4

	CFillBar(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);   // 0x0010CF70
	virtual ~CFillBar();                                       // 0x0010D300, scalar deleting destructor 0x0010D800
	virtual void Exec0Default();                                   // 0x0010D380
	virtual void DrawListDefault(unsigned phase);                // 0x0010D480

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
};

#endif
