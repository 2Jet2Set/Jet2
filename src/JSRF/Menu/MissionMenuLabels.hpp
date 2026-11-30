/* A line of text with two sprites at the bottom of the screen, made for a mission-manager window (vtable
0x001D24F0, MissionMenuLabel); it starts its timer again when the mode of its parent changes. */
#ifndef MISSIONMENULABELS_HPP
#define MISSIONMENULABELS_HPP

#include "../Event/Action.hpp"


struct MissionMenuLabel : CActBase {
	Progress *  sprite0;       // 0x44, FileGet(eFILETYPE_SPRNORM, 0, 1, 4), drawn always
	Progress *  sprite1;       // 0x48, FileGet(eFILETYPE_SPRNORM, 0, 1, 7), drawn in mode 1
	Progress *  sprite2;       // 0x4C, FileGet(eFILETYPE_SPRNORM, 0, 1, 5), drawn in mode 0
	D3DVECTOR         position;      // 0x50, g_defaultPosition_MAYBE
	UINT              message;       // 0x5C, first dword the mission block points at (9 to 12 use the third text in mode 0)
	DWORD             unusedA_MAYBE;      // 0
	DWORD             unusedB_MAYBE;      // 0
	UINT              shownMode;     // 0x68, mode of the parent when the timer started
	float             timer;         // 0x6C, in seconds, up to half a second

	MissionMenuLabel(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x0010F500
	virtual ~MissionMenuLabel();                                       // 0x0010F610, scalar deleting destructor 0x0010F850
	virtual void Exec0Default();                                   // 0x0010F620
	virtual void DrawListDefault(unsigned phase);                // 0x0010F670

	// Inline slots (the Exec0 passes call Exec0Default; the draw passes of the events and the covered pause call DrawListDefault)
	void Exec0Event();
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListEvent(unsigned phase)        { DrawListDefault(phase); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
