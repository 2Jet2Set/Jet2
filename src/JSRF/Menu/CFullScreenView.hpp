/* JSRF Decompilation: JSRF/Menu/CFullScreenView.hpp
The action CFullScreenView (vtable 0x001C4580), the full screen drawing parent of the text
renderer.
*/

#ifndef CFULLSCREENVIEW_HPP
#define CFULLSCREENVIEW_HPP

#include "../Event/Action.hpp"

struct CFullScreenView : CDrawBase {
	UINT childActID;

	virtual ~CFullScreenView();
	void Exec0Default() { copySomeVectors(); } // tail call to CDrawBase::copySomeVectors
	void DrawListDefault(unsigned);

	// execute in Event/CoveredPause/FreezeCam/UncoveredPause states as normal
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	// draw in Event/CoveredPause/FreezeCam/UncoveredPause states as normal
	void DrawListEvent          (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause   (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam      (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause (unsigned phase) { DrawListDefault(phase); }

	CFullScreenView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

#endif
