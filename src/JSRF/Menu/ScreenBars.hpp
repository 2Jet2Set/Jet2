/* JSRF Decompilation: JSRF/Menu/ScreenBars.hpp
Declarations for the object at 0x000F74E0 (see ScreenBars.cpp): the action
CScreenBars (vtable 0x001CF338, 16 slots, 0x130 bytes), two bars of a
640 by 480 screen (the top and the bottom one) that slide in from the edges
and out again, with the functions that find it by its action id 0x1164.
*/

#ifndef SCREENBARS_HPP
#define SCREENBARS_HPP

#include "../Event/Action.hpp"
#include "../Core/CBatchBuffer.hpp" // g_texIndexPerStage

// A vertex of the bars (0x18 bytes) as the COM child draws it
struct BarVertex {
	float x;
	float y;
	DWORD diffuse;     // 0x08, the alpha is in the top byte
	DWORD specular;    // 0x0C
	float u;
	float v;
};

#include "../../MUSASHI/CQuadBatch.hpp"

// Slot 9 of the vtable of g_drawFactory: makes the child
// Layout: stand-in (an interface of nine nameless slots made up to call the draw factory's createChild)
struct QuadBatchMaker {
	virtual void __stdcall UnusedSlot_0x00() = 0;
	virtual void __stdcall UnusedSlot_0x04() = 0;
	virtual void __stdcall UnusedSlot_0x08() = 0;
	virtual void __stdcall UnusedSlot_0x0C() = 0;
	virtual void __stdcall UnusedSlot_0x10() = 0;
	virtual void __stdcall UnusedSlot_0x14() = 0;
	virtual void __stdcall UnusedSlot_0x18() = 0;
	virtual void __stdcall UnusedSlot_0x1C() = 0;
	virtual void __stdcall UnusedSlot_0x20() = 0;
	virtual HRESULT __stdcall CreateChild(UINT quads, UINT unused, CQuadBatch * * out) = 0;
};

struct CScreenBars : CActBase {
	UINT                 closeFlags;       // 0x44, constructor argument; bit 31 deletes the action after the bars have moved
	CQuadBatch *  child;          // 0x48
	BarVertex   top[4];         // 0x4C
	BarVertex   bottom[4];      // 0xAC
	int                  target;      // 0x10C, where the bars should be: 0 closed, 1 and 2 partly open
	int                  lastTarget;      // 0x110, where they are going
	int                  state;          // 0x114
	int                  spare_MAYBE;      // 0x118
	float                step;      // 0x11C, the step per frame
	float                moveFrames;      // 0x120, the frames a move takes
	float                moveEnd;      // 0x124, where the move ends
	float                scale;      // 0x128, constructor argument, the sort key
	float                alpha;      // 0x12C, the alpha

	CScreenBars(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int target, float scale, UINT closeFlags);   // 0x000F7990
	virtual ~CScreenBars();                                       // 0x000F74E0, scalar deleting destructor 0x000F7AD0
	virtual void Exec0Default();                                   // 0x000F7540
	virtual void DrawListDefault(unsigned phase);                // 0x000F7720

	// Inline slots, folded into 0x000AECC0 and 0x000B3DE0
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void SetBarVertices();
};

int rint(float x);

void __cdecl SetBarsTarget(int target);
void __cdecl SetBarsFrames(float frames);
void __cdecl SetBarsAlpha(float alpha);
void __cdecl CloseBars(float frames);

#endif
