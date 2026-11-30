/* JSRF Decompilation: JSRF/MissionOverlayObjects.cpp
Object 0x000FF390-0x000FF8DF: three more methods of CMissionOverlay
(class in MissionOverlay.hpp) as their own object: SetObjects, which makes
and deletes the objects of the screen by kinds, and its two callers
ClearObjectsIfReady and SetKinds.

Evidence for the edges. The previous object (MissionOverlay) ends with the
constructor 0x000FF230 and its scalar deleting destructor 0x000FF370, which the
compiler emits as the last thing of the object that holds the constructor.
0x000FF390 is a function with its own exception handler (0x001897F2) that stores
no vtable and is not part of that object (it follows the generated destructor,
which a function of the same source file would precede). The next object, the
action with the vtable 0x001D1C70, starts with its constructor at 0x000FF8E0
(handler 0x00189808). ClearObjectsIfReady and SetKinds call SetObjects.
*/

#include "MissionOverlay.hpp"
#include "MissionClock.hpp"
#include "CPlayerBadges.hpp"
#include "CLapMarkers.hpp"
#include "CRaceMarkers.hpp"

// Address: 0x000FF390
// Status: matching
// Makes (make not zero) or deletes the objects of the kinds given:
// bit 31 and bit 30 the two of type Child1, 0x6600000 / 0x1100000 / 0x880000 one
// of Child2, Child3 and Child4 (children[4]), bit 1 the sprite action CAnimatedSprite
// (children[3]), 0x20000000, 0x10000000 and 0x8000000 the three states of
// SetMenuFlag and, when deleting, bit 0 ClearWindows. The second argument is not read.
// The original tests the id of the sprite action with GetGlobal when deleting
// (where every other object is tested with GetAction); the bytes keep that.
void CMissionOverlay::SetObjects(int kinds, DWORD unused, int make) {
	if (make != 0) {
		if ((kinds & 0x80000000) && this->children[0] == eACTID_ACTSEQUENCE) {
			this->children[0] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
			new CMissionClock(this, this->children[0], (eACTFLAG)0x100, 0, 2, 0, this->m_ActID, 0);
		}
		if ((kinds & 0x40000000) && this->children[1] == eACTID_ACTSEQUENCE) {
			this->children[1] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
			new CMissionClock(this, this->children[1], (eACTFLAG)0x100, 0, 3, 0, this->m_ActID, 0);
		}
		if (kinds & 0x6600000) {
			this->SetPlayerGlobals();
			if (this->children[4] == eACTID_ACTSEQUENCE) {
				this->children[4] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
				new CPlayerBadges(this, this->children[4], (eACTFLAG)0x100, this->m_ActID);
			}
		}
		if (kinds & 0x1100000) {
			this->SetPlayerGlobals();
			if (this->children[4] == eACTID_ACTSEQUENCE) {
				this->children[4] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
				new CLapMarkers(this, this->children[4], (eACTFLAG)0x100, this->m_ActID);
			}
		}
		if (kinds & 0x880000) {
			this->SetPlayerGlobals();
			if (this->children[4] == eACTID_ACTSEQUENCE) {
				this->children[4] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
				new CRaceMarkers(this, this->children[4], (eACTFLAG)0x100, this->m_ActID);
			}
		}
		if ((kinds & 2) && this->children[3] == eACTID_ACTSEQUENCE) {
			this->children[3] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x1208, (eACTID)0x1288);
			new CAnimatedSprite(g_lpActMan->GetAction(eACTID_MISSION), this->children[3], (eACTFLAG)4);
		}
		if (kinds & 0x20000000) {
			SetMenuFlag(0, 1);
		}
		if (kinds & 0x10000000) {
			SetMenuFlag(2, 1);
		}
		if (kinds & 0x8000000) {
			SetMenuFlag(3, 1);
		}
	} else {
		if ((kinds & 0x80000000) && this->children[0] != eACTID_ACTSEQUENCE) {
			if (g_lpActMan->GetAction(this->children[0]) != NULL) {
				CActBase * action = g_lpActMan->GetAction(this->children[0]);
				if (action != NULL) {
					action->SetDelete(action);
					action->SetDeleteChild(action->m_lpChild);
				}
			}
			this->children[0] = eACTID_ACTSEQUENCE;
		}
		if ((kinds & 0x40000000) && this->children[1] != eACTID_ACTSEQUENCE) {
			if (g_lpActMan->GetAction(this->children[1]) != NULL) {
				CActBase * action = g_lpActMan->GetAction(this->children[1]);
				if (action != NULL) {
					action->SetDelete(action);
					action->SetDeleteChild(action->m_lpChild);
				}
			}
			this->children[1] = eACTID_ACTSEQUENCE;
		}
		if ((kinds & 0x7F80000) && this->children[4] != eACTID_ACTSEQUENCE) {
			if (g_lpActMan->GetAction(this->children[4]) != NULL) {
				CActBase * action = g_lpActMan->GetAction(this->children[4]);
				if (action != NULL) {
					action->SetDelete(action);
					action->SetDeleteChild(action->m_lpChild);
				}
			}
			this->children[4] = eACTID_ACTSEQUENCE;
		}
		if ((kinds & 2) && this->children[3] != eACTID_ACTSEQUENCE) {
			if (g_lpActMan->GetGlobal((eGLOBAL)this->children[3]) != 0) {
				CActBase * action = g_lpActMan->GetAction(this->children[3]);
				if (action != NULL) {
					action->SetDelete(action);
					action->SetDeleteChild(action->m_lpChild);
				}
			}
			this->children[3] = eACTID_ACTSEQUENCE;
		}
		if (kinds & 0x20000000) {
			SetMenuFlag(0, 0);
		}
		if (kinds & 0x10000000) {
			SetMenuFlag(2, 0);
		}
		if (kinds & 0x8000000) {
			SetMenuFlag(3, 0);
		}
		if (kinds & 1) {
			ClearWindows();
		}
	}
}

// Address: 0x000FF820
// Status: matching
// Deletes every kind but the pad ones when there is one player or when every
// player confirmed.
void CMissionOverlay::ClearObjectsIfReady() {
	if (g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) <= 1) {
		this->SetObjects(0xFFF80001, 0, 0);
	} else if (this->allConfirmed != 0) {
		this->SetObjects(0xFFF80001, 0, 0);
	}
}

// Address: 0x000FF860
// Status: matching
// Turns the given kinds on (on not zero) or off in flags and makes or
// deletes the objects of those that SetObjects makes. Bit 18 tells
// SetCancelAllowed which way.
void CMissionOverlay::SetKinds(UINT kinds, int on) {
	if (on != 0) {
		this->flags |= kinds;
		this->SetObjects(kinds & 0xF8000000, 0, 1);
		if (kinds & 0x40000) {
			SetCancelAllowed(1);
		} else {
			SetCancelAllowed(0);
		}
	} else {
		this->flags &= ~kinds;
		this->SetObjects(kinds & 0xFFF80001, 0, 0);
	}
}
