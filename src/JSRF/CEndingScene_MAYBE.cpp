/* JSRF Decompilation: JSRF/CEndingScene_MAYBE.cpp
Object 0x000728C0-0x00072990 (provisional name): CEndingPicturesParent, the parent that
makes the ending-picture object CEndingPictures (CEndingPictures).
*/

#include "CEndingScene_MAYBE.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x000728E0
// Status: matching
CEndingPicturesParent::CEndingPicturesParent(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	new CEndingPictures(this, (eACTID)0x1DEE, (eACTFLAG)0x80);
}

// Address: 0x000728C0
// Status: matching
CEndingPicturesParent::~CEndingPicturesParent() {
}

// Address: 0x000728D0
// Status: matching
void CEndingPicturesParent::Exec0Default() {
	g_lpActMan->DrawChildren();
}

// Address: 0x00072970
// Status: matching
// CEndingPicturesParent::`scalar_deleting_destructor', generated here with the vtable
// by the constructor 0x000728E0.

// Slot 3: not in this object's code; folded into the identical body at
// 0x0007E020.
inline void CEndingPicturesParent::DrawListDefault(unsigned phase) {
	g_lpActMan->DrawChildren();
}
