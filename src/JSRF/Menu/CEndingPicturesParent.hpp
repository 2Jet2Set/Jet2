/* The parent of the ending pictures (vtable 0x001CCB28, 0xB0 bytes, CEndingScene_MAYBE). */
#ifndef CENDINGPICTURESPARENT_HPP
#define CENDINGPICTURESPARENT_HPP

#include "../Event/Action.hpp"

// Parent of the ending pictures: a CDrawBase that draws its children and
// creates the CEndingPictures object (vtable 0x001CCB28; created by
// DemoInitializer::Exec0Default).
struct CEndingPicturesParent : CDrawBase {
	BYTE pad_0x98[0xB0 - 0x98];

	CEndingPicturesParent(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CEndingPicturesParent();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);  // inline, folded into 0x0007E020
};

#endif
