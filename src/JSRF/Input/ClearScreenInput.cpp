/* JSRF Decompilation: JSRF/Input/ClearScreenInput.cpp
CClearScreen, 0x00072990-0x000729B0.
*/

#include "../Menu/CEndingScene_MAYBE.hpp"
#include "PadHost.hpp"


// Address: 0x00072990
// Status: matching
BOOL CClearScreen::IsSelectPressed() {
	BOOL pressed = FALSE;
	if (g_inputs[this->controllerId].pressedButtonMask & 4) {
		pressed = TRUE;
	}
	return pressed;
}

// Address: 0x000729B0
// Status: matching
void CClearScreen::UpdateChildren() {
	this->revealFlags |= 0x40000000;
	if (this->childIds[0] != 0) {
		CClearSprites * a = (CClearSprites *)g_lpActMan->GetAction(this->childIds[0]);
		if (a != NULL) {
			a->StartSpriteFade();
		}
	} else if (this->options & 0x800000) {
		this->childIds[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		new CClearSprites(this, this->childIds[0], (eACTFLAG)0x300, this->timeRank, 0);
	} else if (this->options & 0x20000) {
		this->childIds[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		new CClearSprites(this, this->childIds[0], (eACTFLAG)0x300, this->scoreRank, 0);
	}
	if (this->childIds[1] != 0) {
		CResultCounters * b = (CResultCounters *)g_lpActMan->GetAction(this->childIds[1]);
		if (b != NULL) {
			b->FinishRows();
		}
	} else if (this->options & 0x400) {
		this->childIds[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		new CResultCounters(this, this->childIds[1], (eACTFLAG)0x300, 0, 0);
	} else if (this->options & 0x200) {
		this->childIds[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		new CResultCounters(this, this->childIds[1], (eACTFLAG)0x300, 1, 0);
	}
}
