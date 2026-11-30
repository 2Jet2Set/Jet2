/* A page of the full garage menu CRoboyMenuFull (page 8 + n, vtable 0x001D7C20, 0x98 bytes, StageScores): the
stage under the cursor with a preview sprite, its name and the five rows of its best scores. */
#ifndef CSTAGESCORES_HPP
#define CSTAGESCORES_HPP

#include "../Event/Action.hpp"


struct CStageScores : CActBase {
	UINT             page;         // 0x44, 0-3, from the menu's page 6 selection; the page of the menu is 8 + page
	DWORD            unused_0x48;
	int              cell;         // 0x4C, selected item of the page
	int              previous;     // 0x50, the cell that the rows were made for
	Progress * pageTitle;     // FileGet(eFILETYPE_GARAGE, 0, 2, 10, 12 or 11), by page
	Progress * cellMarker;     // FileGet(eFILETYPE_GARAGE, 0, 2, 13)
	Progress * preview;     // FileGet(eFILETYPE_GARAGE, 0, 2, 0x15, 0x19, 0x17 or 0x13), by page
	Progress * background;     // FileGet(eFILETYPE_GARAGE, 0, 2, 0x42)
	Motion * backgroundAnim;     // FileGet(eFILETYPE_GARAGE, 0, 3, 0)
	float            frame;        // 0x68, of the animation backgroundAnim
	D3DVECTOR        position;     // 0x6C
	UINT             state;     // 0 and 1 start, 3 runs
	DWORD            timer_MAYBE;
	int              alpha;        // 0x80, 0-255 in steps of 4
	eACTID           children[5];  // 0x84

	CStageScores(CActBase * parent, eACTID ActID, eACTFLAG ActFlag);   // 0x0011A8B0
	virtual ~CStageScores();                                           // 0x0011A210, scalar deleting destructor 0x0011AC20
	virtual void Exec0Default();                                       // 0x0011A2C0
	virtual void DrawListDefault(unsigned phase);                    // 0x0011A490

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }

	BOOL IsStageComplete();
};

#endif
