/* JSRF Decompilation: JSRF/CTitleScreenHost.cpp
Object 0x0007E010-0x0007E0DD (provisional name): the draw-tree action
CTitleScreenHost, which makes the title screen action CTitleScreen
(CTitleScreen.cpp).

Edges. The object before it ends with the functions of CTitleScreen that
waited (0x0007DA10-0x0007DFD0). The object ends in front of 0x0007E0E0: the
EH block of the destructor 0x0007E120 (0x00187D28) has the same content as
0x00187CE8 and so is in another object.

Order. The constructor is the first to need ~CDrawBase, which the compiler
writes behind it, so it waits and comes out behind the destructor and the draw
function, with the scalar deleting destructor.
*/

#include "CTitleScreen.hpp"

// Address: 0x0007E030
// Status: matching
CTitleScreenHost::CTitleScreenHost(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	new CTitleScreen(this, (eACTID)0x1DD9, (eACTFLAG)0x80);
}

// Address: 0x0007E010
// Status: matching
CTitleScreenHost::~CTitleScreenHost() {
}

// Address: 0x0007E020
// Status: matching
void CTitleScreenHost::DrawListDefault(unsigned) {
	g_lpActMan->DrawChildren();
}

// Address: 0x0007E0C0
// Status: matching
// CTitleScreenHost::`scalar_deleting_destructor', generated here with the vtable
// by the constructor 0x0007E030.

// Slot 12: not in this object's code; folded into the identical body at
// 0x00011C80 (CActBase::DrawListFreezeCam)
inline void CTitleScreenHost::DrawListFreezeCam(unsigned) {
}
