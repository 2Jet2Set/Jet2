/* JSRF Decompilation: JSRF/CFullScreenView.hpp
The action CFullScreenView (vtable 0x001C4580), the full screen drawing parent of the text
renderer.
*/

#ifndef CFULLSCREENVIEW_HPP
#define CFULLSCREENVIEW_HPP

#include "Action.hpp"

struct CFullScreenView : CDrawBase {
	UINT unknown;

	virtual ~CFullScreenView();
	void Exec0Default() { copySomeVectors(); } // tail call to CDrawBase::copySomeVectors
	void DrawListDefault(unsigned);

	// execute in Event/CoveredPause/FreezeCam/UncoveredPause states as normal
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	// draw in Event/CoveredPause/FreezeCam/UncoveredPause states as normal
	void DrawListEvent          (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListCoveredPause   (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListFreezeCam      (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListUncoveredPause (unsigned unknown) { DrawListDefault(unknown); }

	CFullScreenView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

#endif
