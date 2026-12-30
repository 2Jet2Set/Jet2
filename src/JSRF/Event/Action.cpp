/* Base classes of every game object: CActBase, CDrawBase and CPlayerBase */

#include <string.h>
#include <stddef.h>
#include "Action.hpp"
#include "../Core/TickRate.hpp"
#include "ActSequence.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// The action being drawn, for the widescreen HUD (HostGlue.cpp, host/device.cpp). Restored after each draw because a
// parent can draw after its children.
CActBase * g_hostDrawAction;
struct HostDrawScope {
	CActBase * previous;
	HostDrawScope(CActBase * action) : previous(g_hostDrawAction) { g_hostDrawAction = action; }
	~HostDrawScope() { g_hostDrawAction = previous; }
};

// Address: 0x00012100
CActBase::CActBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) {
	g_lpActMan->RegisterAction(ActID, this);

	this->m_lpParent        = NULL;
	this->m_lpChild         = NULL;
	this->m_lpSiblingBefore = NULL;
	this->m_lpSiblingNext   = NULL;
	this->m_ActID           = ActID;
	this->m_ActFlag         = ActFlag;

	this->insertActionTree(lpParent);

	this->m_dwZSort         = 0;
	this->m_dwDrawChildMask = 1;

	g_lpActMan->m_dwActCount += 1;
}

// Address: 0x00011000
CActBase::~CActBase() {
	if (m_lpSiblingBefore) {
		// Unlink this from its siblings
		if (m_lpSiblingNext) m_lpSiblingNext->m_lpSiblingBefore = m_lpSiblingBefore;
		m_lpSiblingBefore->m_lpSiblingNext = m_lpSiblingNext;
	} else {
		if (m_lpSiblingNext) m_lpSiblingNext->m_lpSiblingBefore = NULL;

		// The next sibling becomes the parent's first child
		if (m_lpParent) m_lpParent->m_lpChild       = m_lpSiblingNext;
		else            g_lpActMan->m_lpActExecRoot = m_lpSiblingNext;
	}

	g_lpActMan->m_dwActCount--;
}

// Address: 0x00011070
void CActBase::recursiveExec0Default() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			continue;
		}

		if (TickRateEnter(lpAct)) {
			IdentityMatrix();
			lpAct->Exec0Default();
			TickRateLeave();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->recursiveExec0Default();
		}
	}
}

// Address: 0x00011D00
void CActBase::recursiveExec1Default() {
	CActBase* lpAct = this;
	while (lpAct) {
		CActBase* lpSibling = lpAct->m_lpSiblingNext;
		
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			if (g_tick60) {   // see deleteActionChild
				deleteActionChild(lpAct->m_lpChild);
				delete lpAct;
			}
		}

		else {
			if (TickRateEnter(lpAct)) {
				IdentityMatrix();
				lpAct->Exec1Default();
				TickRateLeave();
			}

			CActBase* lpChild = lpAct->m_lpChild;
			if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
				if (g_tick60) {   // see deleteActionChild
					deleteActionChild(lpChild);
					delete lpAct;
				}
			}
			
			else if (lpChild) {
				lpChild->recursiveExec1Default();
			}
		}
		
		lpAct = lpSibling;
	}
}

// Address: 0x000110A0
// Draws the list from this action on (m_lpDrawNext). When the first filter has any of the bits 0x1110, objects go to
// the sort list keyed by m_fZ and are drawn back to front, otherwise they draw in list order. The second filter
// selects an extra draw with the object's stored translation applied.
void CActBase::drawManyDefault(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	CActBase * lpAct;

	if (flagFilterAny1 & (eACTFLAG_SORTED1 | eACTFLAG_SORTED2 | eACTFLAG_SORTED3)) {
		g_lpActMan->initSortDrawList();
		if (this != NULL) {
			lpAct = this;
			do {
				if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
				    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
				    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
					PushMatrix();
					if ((lpAct->m_ActFlag & flagFilterNone) == 0) {
						{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(drawArg1); }
						// The sort key is the float's bits: negated for negative z, sign bit set otherwise
						if (lpAct->m_fZ >= 0.0f) {
							lpAct->m_dwZSort = *(DWORD *)&lpAct->m_fZ | 0x80000000;
						} else {
							lpAct->m_dwZSort = 0 - *(DWORD *)&lpAct->m_fZ;
						}
						g_lpActMan->InsertDrawSortList(lpAct);
					}
					PopMatrix();
				}
				lpAct = lpAct->m_lpDrawNext;
			} while (lpAct != NULL);
		}
		g_lpActMan->sortDrawList();
		for (lpAct = g_lpActMan->getSortList(); lpAct != NULL; lpAct = lpAct->m_lpZSort) {
			PushMatrix();
			if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
				PushMatrix();
				if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
					PushMatrix();
					TranslateCoord(&lpAct->m_vPortalOffset);
					{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(drawArg2); }
					PopMatrix();
				}
				{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(drawArg2); }
				PopMatrix();
			}
			lpAct->DrawListDefault(drawArg2);
			PopMatrix();
		}
	} else {
		for (lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpDrawNext) {
			if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
			    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
			    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
				PushMatrix();
				if ((flagFilterNone & lpAct->m_ActFlag) == 0) {
					if ((flagFilterAny2 & lpAct->m_ActFlag) != 0) {
						PushMatrix();
						TranslateCoord(&lpAct->m_vPortalOffset);
						{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(drawArg1); }
						PopMatrix();
					}
					{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(drawArg1); }
				}
				PopMatrix();
			}
		}
	}
}

// Address: 0x00011220
void CActBase::drawLateTreeDefault() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (!(lpAct->m_ActFlag & eACTFLAG_DRAWEARLY)) {
			PushMatrix();
			{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(0); }
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawLateTreeDefault();
		}
	}
}

// Address: 0x00011260
void CActBase::drawEarlyTreeDefault() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DRAWEARLY) {
			PushMatrix();
			{ HostDrawScope scope(lpAct); lpAct->DrawListDefault(0); }
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawEarlyTreeDefault();
		}
	}
}

// Address: 0x000112A0
void CActBase::recursiveExec0Event() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			continue;
		}

		IdentityMatrix();
		if (TickRateEnter(lpAct)) { lpAct->Exec0Event(); TickRateLeave(); }

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->recursiveExec0Event();
		}
	}
}

// Address: 0x00011DA0
void CActBase::recursiveExec1Event() {
	CActBase* lpAct = this;
	while (lpAct) {
		CActBase* lpSibling = lpAct->m_lpSiblingNext;
		
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			if (g_tick60) {   // see deleteActionChild
				deleteActionChild(lpAct->m_lpChild);
				delete lpAct;
			}
		}

		else {
			IdentityMatrix();
			if (TickRateEnter(lpAct)) { lpAct->Exec1Event(); TickRateLeave(); }

			CActBase* lpChild = lpAct->m_lpChild;
			if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
				if (g_tick60) {   // see deleteActionChild
					deleteActionChild(lpChild);
					delete lpAct;
				}
			}
			
			else if (lpChild) {
				lpChild->recursiveExec1Event();
			}
		}
		
		lpAct = lpSibling;
	}
}

// Address: 0x000112D0
// drawManyDefault with DrawListEvent
void CActBase::drawManyEvent(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	CActBase * lpAct;

	if (flagFilterAny1 & (eACTFLAG_SORTED1 | eACTFLAG_SORTED2 | eACTFLAG_SORTED3)) {
		g_lpActMan->initSortDrawList();
		if (this != NULL) {
			lpAct = this;
			do {
				if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
				    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
				    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
					PushMatrix();
					if ((lpAct->m_ActFlag & flagFilterNone) == 0) {
						lpAct->DrawListEvent(drawArg1);
						if (lpAct->m_fZ >= 0.0f) {
							lpAct->m_dwZSort = *(DWORD *)&lpAct->m_fZ | 0x80000000;
						} else {
							lpAct->m_dwZSort = 0 - *(DWORD *)&lpAct->m_fZ;
						}
						g_lpActMan->InsertDrawSortList(lpAct);
					}
					PopMatrix();
				}
				lpAct = lpAct->m_lpDrawNext;
			} while (lpAct != NULL);
		}
		g_lpActMan->sortDrawList();
		for (lpAct = g_lpActMan->getSortList(); lpAct != NULL; lpAct = lpAct->m_lpZSort) {
			PushMatrix();
			if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
				PushMatrix();
				TranslateCoord(&lpAct->m_vPortalOffset);
				lpAct->DrawListEvent(drawArg2);
				PopMatrix();
			}
			lpAct->DrawListEvent(drawArg2);
			PopMatrix();
		}
	} else {
		for (lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpDrawNext) {
			if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
			    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
			    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
				PushMatrix();
				if ((flagFilterNone & lpAct->m_ActFlag) == 0) {
					if ((flagFilterAny2 & lpAct->m_ActFlag) != 0) {
						PushMatrix();
						TranslateCoord(&lpAct->m_vPortalOffset);
						lpAct->DrawListEvent(drawArg1);
						PopMatrix();
					}
					lpAct->DrawListEvent(drawArg1);
				}
				PopMatrix();
			}
		}
	}
}

// Address: 0x00011450
void CActBase::drawLateTreeEvent() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (!(lpAct->m_ActFlag & eACTFLAG_DRAWEARLY)) {
			PushMatrix();
			lpAct->DrawListEvent(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawLateTreeEvent();
		}
	}
}

// Address: 0x00011490
void CActBase::drawEarlyTreeEvent() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DRAWEARLY) {
			PushMatrix();
			lpAct->DrawListEvent(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawEarlyTreeEvent();
		}
	}
}

// Address: 0x000114D0
void CActBase::recursiveExec0CoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			continue;
		}

		IdentityMatrix();
		if (TickRateEnter(lpAct)) { lpAct->Exec0CoveredPause(); TickRateLeave(); }

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->recursiveExec0CoveredPause();
		}
	}
}

// Address: 0x00011E40
void CActBase::recursiveExec1CoveredPause() {
	CActBase* lpAct = this;
	while (lpAct) {
		CActBase* lpSibling = lpAct->m_lpSiblingNext;
		
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			if (g_tick60) {   // see deleteActionChild
				deleteActionChild(lpAct->m_lpChild);
				delete lpAct;
			}
		}

		else {
			IdentityMatrix();
			if (TickRateEnter(lpAct)) { lpAct->Exec1CoveredPause(); TickRateLeave(); }

			CActBase* lpChild = lpAct->m_lpChild;
			if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
				if (g_tick60) {   // see deleteActionChild
					deleteActionChild(lpChild);
					delete lpAct;
				}
			}
			
			else if (lpChild) {
				lpChild->recursiveExec1CoveredPause();
			}
		}
		
		lpAct = lpSibling;
	}
}

// Address: 0x00011500
// drawManyDefault with DrawListCoveredPause
void CActBase::drawManyCoveredPause(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	CActBase * lpAct;

	if (flagFilterAny1 & (eACTFLAG_SORTED1 | eACTFLAG_SORTED2 | eACTFLAG_SORTED3)) {
		g_lpActMan->initSortDrawList();
		if (this != NULL) {
			lpAct = this;
			do {
				if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
				    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
				    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
					PushMatrix();
					if ((lpAct->m_ActFlag & flagFilterNone) == 0) {
						lpAct->DrawListCoveredPause(drawArg1);
						if (lpAct->m_fZ >= 0.0f) {
							lpAct->m_dwZSort = *(DWORD *)&lpAct->m_fZ | 0x80000000;
						} else {
							lpAct->m_dwZSort = 0 - *(DWORD *)&lpAct->m_fZ;
						}
						g_lpActMan->InsertDrawSortList(lpAct);
					}
					PopMatrix();
				}
				lpAct = lpAct->m_lpDrawNext;
			} while (lpAct != NULL);
		}
		g_lpActMan->sortDrawList();
		for (lpAct = g_lpActMan->getSortList(); lpAct != NULL; lpAct = lpAct->m_lpZSort) {
			PushMatrix();
			if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
				PushMatrix();
				TranslateCoord(&lpAct->m_vPortalOffset);
				lpAct->DrawListCoveredPause(drawArg2);
				PopMatrix();
			}
			lpAct->DrawListCoveredPause(drawArg2);
			PopMatrix();
		}
	} else {
		for (lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpDrawNext) {
			if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
			    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
			    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
				PushMatrix();
				if ((flagFilterNone & lpAct->m_ActFlag) == 0) {
					if ((flagFilterAny2 & lpAct->m_ActFlag) != 0) {
						PushMatrix();
						TranslateCoord(&lpAct->m_vPortalOffset);
						lpAct->DrawListCoveredPause(drawArg1);
						PopMatrix();
					}
					lpAct->DrawListCoveredPause(drawArg1);
				}
				PopMatrix();
			}
		}
	}
}

// Address: 0x00011680
void CActBase::drawLateTreeCoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (!(lpAct->m_ActFlag & eACTFLAG_DRAWEARLY)) {
			PushMatrix();
			lpAct->DrawListCoveredPause(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawLateTreeCoveredPause();
		}
	}
}

// Address: 0x000116C0
void CActBase::drawEarlyTreeCoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DRAWEARLY) {
			PushMatrix();
			lpAct->DrawListCoveredPause(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawEarlyTreeCoveredPause();
		}
	}
}

// Address: 0x00011700
void CActBase::recursiveExec0FreezeCam() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			continue;
		}

		IdentityMatrix();
		if (TickRateEnter(lpAct)) { lpAct->Exec0FreezeCam(); TickRateLeave(); }

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->recursiveExec0FreezeCam();
		}
	}
}

// Address: 0x00011EE0
void CActBase::recursiveExec1FreezeCam() {
	CActBase* lpAct = this;
	while (lpAct) {
		CActBase* lpSibling = lpAct->m_lpSiblingNext;
		
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			if (g_tick60) {   // see deleteActionChild
				deleteActionChild(lpAct->m_lpChild);
				delete lpAct;
			}
		}

		else {
			IdentityMatrix();
			if (TickRateEnter(lpAct)) { lpAct->Exec1FreezeCam(); TickRateLeave(); }

			CActBase* lpChild = lpAct->m_lpChild;
			if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
				if (g_tick60) {   // see deleteActionChild
					deleteActionChild(lpChild);
					delete lpAct;
				}
			}
			
			else if (lpChild) {
				lpChild->recursiveExec1FreezeCam();
			}
		}
		
		lpAct = lpSibling;
	}
}

// Address: 0x00011730
// drawManyDefault with DrawListFreezeCam
void CActBase::drawManyFreezeCam(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	CActBase * lpAct;

	if (flagFilterAny1 & (eACTFLAG_SORTED1 | eACTFLAG_SORTED2 | eACTFLAG_SORTED3)) {
		g_lpActMan->initSortDrawList();
		if (this != NULL) {
			lpAct = this;
			do {
				if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
				    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
				    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
					PushMatrix();
					if ((lpAct->m_ActFlag & flagFilterNone) == 0) {
						lpAct->DrawListFreezeCam(drawArg1);
						if (lpAct->m_fZ >= 0.0f) {
							lpAct->m_dwZSort = *(DWORD *)&lpAct->m_fZ | 0x80000000;
						} else {
							lpAct->m_dwZSort = 0 - *(DWORD *)&lpAct->m_fZ;
						}
						g_lpActMan->InsertDrawSortList(lpAct);
					}
					PopMatrix();
				}
				lpAct = lpAct->m_lpDrawNext;
			} while (lpAct != NULL);
		}
		g_lpActMan->sortDrawList();
		for (lpAct = g_lpActMan->getSortList(); lpAct != NULL; lpAct = lpAct->m_lpZSort) {
			PushMatrix();
			if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
				PushMatrix();
				TranslateCoord(&lpAct->m_vPortalOffset);
				lpAct->DrawListFreezeCam(drawArg2);
				PopMatrix();
			}
			lpAct->DrawListFreezeCam(drawArg2);
			PopMatrix();
		}
	} else {
		for (lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpDrawNext) {
			if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
			    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
			    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
				PushMatrix();
				if ((flagFilterNone & lpAct->m_ActFlag) == 0) {
					if ((flagFilterAny2 & lpAct->m_ActFlag) != 0) {
						PushMatrix();
						TranslateCoord(&lpAct->m_vPortalOffset);
						lpAct->DrawListFreezeCam(drawArg1);
						PopMatrix();
					}
					lpAct->DrawListFreezeCam(drawArg1);
				}
				PopMatrix();
			}
		}
	}
}

// Address: 0x000118B0
void CActBase::drawLateTreeFreezeCam() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (!(lpAct->m_ActFlag & eACTFLAG_DRAWEARLY)) {
			PushMatrix();
			lpAct->DrawListFreezeCam(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawLateTreeFreezeCam();
		}
	}
}

// Address: 0x000118F0
void CActBase::drawEarlyTreeFreezeCam() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DRAWEARLY) {
			PushMatrix();
			lpAct->DrawListFreezeCam(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawEarlyTreeFreezeCam();
		}
	}
}

// Address: 0x00011930
void CActBase::recursiveExec0UncoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			continue;
		}

		IdentityMatrix();
		if (TickRateEnter(lpAct)) { lpAct->Exec0UncoveredPause(); TickRateLeave(); }

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->recursiveExec0UncoveredPause();
		}
	}
}

// Address: 0x00011F80
void CActBase::recursiveExec1UncoveredPause() {
	CActBase* lpAct = this;
	while (lpAct) {
		CActBase* lpSibling = lpAct->m_lpSiblingNext;
		
		if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
			if (g_tick60) {   // see deleteActionChild
				deleteActionChild(lpAct->m_lpChild);
				delete lpAct;
			}
		}

		else {
			IdentityMatrix();
			if (TickRateEnter(lpAct)) { lpAct->Exec1UncoveredPause(); TickRateLeave(); }

			CActBase* lpChild = lpAct->m_lpChild;
			if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
				if (g_tick60) {   // see deleteActionChild
					deleteActionChild(lpChild);
					delete lpAct;
				}
			}
			
			else if (lpChild) {
				lpChild->recursiveExec1UncoveredPause();
			}
		}
		
		lpAct = lpSibling;
	}
}

// Address: 0x00011960
// drawManyDefault with DrawListUncoveredPause
void CActBase::drawManyUncoveredPause(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	CActBase * lpAct;

	if (flagFilterAny1 & (eACTFLAG_SORTED1 | eACTFLAG_SORTED2 | eACTFLAG_SORTED3)) {
		g_lpActMan->initSortDrawList();
		if (this != NULL) {
			lpAct = this;
			do {
				if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
				    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
				    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
					PushMatrix();
					if ((lpAct->m_ActFlag & flagFilterNone) == 0) {
						lpAct->DrawListUncoveredPause(drawArg1);
						if (lpAct->m_fZ >= 0.0f) {
							lpAct->m_dwZSort = *(DWORD *)&lpAct->m_fZ | 0x80000000;
						} else {
							lpAct->m_dwZSort = 0 - *(DWORD *)&lpAct->m_fZ;
						}
						g_lpActMan->InsertDrawSortList(lpAct);
					}
					PopMatrix();
				}
				lpAct = lpAct->m_lpDrawNext;
			} while (lpAct != NULL);
		}
		g_lpActMan->sortDrawList();
		for (lpAct = g_lpActMan->getSortList(); lpAct != NULL; lpAct = lpAct->m_lpZSort) {
			PushMatrix();
			if ((lpAct->m_ActFlag & flagFilterAny2) != 0) {
				PushMatrix();
				TranslateCoord(&lpAct->m_vPortalOffset);
				lpAct->DrawListUncoveredPause(drawArg2);
				PopMatrix();
			}
			lpAct->DrawListUncoveredPause(drawArg2);
			PopMatrix();
		}
	} else {
		for (lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpDrawNext) {
			if ((flagFilterAny1 & lpAct->m_ActFlag) != 0 &&
			    (lpAct->m_dwDrawChildMask & otherBitfieldFilterAny) != 0 &&
			    (lpAct->m_ActFlag & flagFilterAll) == flagFilterAll) {
				PushMatrix();
				if ((flagFilterNone & lpAct->m_ActFlag) == 0) {
					if ((flagFilterAny2 & lpAct->m_ActFlag) != 0) {
						PushMatrix();
						TranslateCoord(&lpAct->m_vPortalOffset);
						lpAct->DrawListUncoveredPause(drawArg1);
						PopMatrix();
					}
					lpAct->DrawListUncoveredPause(drawArg1);
				}
				PopMatrix();
			}
		}
	}
}

// Address: 0x00011AE0
void CActBase::drawLateTreeUncoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (!(lpAct->m_ActFlag & eACTFLAG_DRAWEARLY)) {
			PushMatrix();
			lpAct->DrawListUncoveredPause(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawLateTreeUncoveredPause();
		}
	}
}

// Address: 0x00011B20
void CActBase::drawEarlyTreeUncoveredPause() {
	for (CActBase* lpAct = this; lpAct != NULL; lpAct = lpAct->m_lpSiblingNext) {
		if (lpAct->m_ActFlag & eACTFLAG_DRAWEARLY) {
			PushMatrix();
			lpAct->DrawListUncoveredPause(0);
			PopMatrix();
		}

		if (lpAct->m_lpChild) {
			lpAct->m_lpChild->drawEarlyTreeUncoveredPause();
		}
	}
}

// Address: 0x00012020
void CActBase::insertActionTree(CActBase * lpParent) {
	if (lpParent) {
		// Children of a camera inherit the CAMERACHILD flag
		if (lpParent->m_ActFlag & (eACTFLAG_CAMERACHILD | eACTFLAG_CAMERA)) {
			m_ActFlag = eACTFLAG(m_ActFlag | eACTFLAG_CAMERACHILD);
		}

		CActBase* lpChild = lpParent->m_lpChild;
		if (lpChild) {
			while (lpChild->m_lpSiblingNext) {
				lpChild = lpChild->m_lpSiblingNext;
			}

			lpChild->m_lpSiblingNext = this;
			m_lpSiblingBefore = lpChild;
			m_lpParent = lpParent;
			g_lpActMan->InsertDrawList(this);
			return;
		}

		lpParent->m_lpChild = this;
		m_lpParent = lpParent;
		g_lpActMan->InsertDrawList(this);
		return;
	}

	// Without a parent, become a child of ActSequence once a root exists
	if (g_lpActMan->m_lpActExecRoot) {
		CActBase* lpActSequence = g_lpActMan->GetAction(eACTID_ACTSEQUENCE);
		if (lpActSequence->m_lpChild) {
			appendSibling(lpActSequence->m_lpChild, lpActSequence);
			g_lpActMan->InsertDrawList(this);
			return;
		}

		lpActSequence->m_lpChild = this;
		m_lpParent = lpActSequence;
		g_lpActMan->InsertDrawList(this);
		return;
	}

	g_lpActMan->m_lpActExecRoot = this;
	m_lpParent = NULL;
	g_lpActMan->InsertDrawList(this);
}

// Address: 0x00011B60
void CActBase::appendSibling(CActBase * lpSibling, CActBase * lpParent) {
	while (lpSibling->m_lpSiblingNext) {
		lpSibling = lpSibling->m_lpSiblingNext;
	}

	lpSibling->m_lpSiblingNext = this;
	m_lpSiblingBefore = lpSibling;
	m_lpParent = lpParent;
}

// Address: 0x00011B90
// Actions flagged for deletion are only freed on 60 Hz frames (the g_tick60 tests in recursiveExec1*), right after
// the collision manager resets. Freed on a tick in between, they'd still be in its lists. Until then they and their
// children are skipped.
inline void CActBase::deleteActionChild(CActBase * lpChild) {
	while (lpChild) {
		CActBase* lpSibling = lpChild->m_lpSiblingNext;

		if (lpChild->m_lpChild) {
			deleteActionChild(lpChild->m_lpChild);
		}

		delete lpChild;
		lpChild = lpSibling;
	}
}

// Address: 0x00011BD0
CActBase * CActBase::getParentAction() {
	return this->m_lpParent;
}

// Address: 0x00011BE0
void CActBase::SetDelete(CActBase * lpAct) {
	if (lpAct->m_ActFlag & eACTFLAG_DELETE) {
		return;
	}

	lpAct->m_ActFlag = eACTFLAG(lpAct->m_ActFlag | eACTFLAG_DELETE);
	g_lpActMan->DeleteDrawList(lpAct);
	g_lpActMan->FreeActID(lpAct->m_ActID);
}

// Address: 0x00011C20
void CActBase::SetDeleteChild(CActBase * lpChild) {
	if (lpChild != NULL) do {
		if (!(lpChild->m_ActFlag & eACTFLAG_DELETE)) {
			lpChild->m_ActFlag = eACTFLAG(lpChild->m_ActFlag | eACTFLAG_DELETE);
			g_lpActMan->DeleteDrawList(lpChild);
			g_lpActMan->FreeActID(lpChild->m_ActID);
		}

		this->SetDeleteChild(lpChild->m_lpChild);
		lpChild = lpChild->m_lpSiblingNext;
	} while (lpChild != NULL);
}

void CActBase::DrawListEvent(unsigned phase) {}

void CActBase::DrawListCoveredPause(unsigned phase) {}

void CActBase::DrawListUncoveredPause(unsigned phase) {}

void CActBase::DrawListFreezeCam(unsigned phase) {}

// Address: 0x00011C80
void CActBase::DrawListDefault(unsigned phase) {}

// Address: 0x00011C90
void CActBase::Exec0Default() {}

void CActBase::Exec1Default() {}

void CActBase::Exec0Event() {}

void CActBase::Exec1Event() {}

void CActBase::Exec0CoveredPause() {}

void CActBase::Exec1CoveredPause() {}

void CActBase::Exec0FreezeCam() {}

void CActBase::Exec1FreezeCam() {}

void CActBase::Exec0UncoveredPause() {}

void CActBase::Exec1UncoveredPause() {}

// Address: 0x00011CA0
void CDrawBase::SaveLastCamera() {
	lastCameraPosition.x = cameraPosition.x;
	lastCameraPosition.y = cameraPosition.y;
	lastCameraPosition.z = cameraPosition.z;

	lastCameraTarget.x = cameraTarget.x;
	lastCameraTarget.y = cameraTarget.y;
	lastCameraTarget.z = cameraTarget.z;

	// a defect: these two are copied the wrong way round. Every camera sets both again before it draws.
	cameraFov = lastCameraFov;
	cameraRoll = lastCameraRoll;
}

// Address: 0x00012170
CDrawBase::CDrawBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_dwDrawChildMask = 7;
	this->m_ViewIndex       = eACTID(0);
}

// Address: 0x000121E0
CPlayerBase::CPlayerBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	memset(&this->unused_0x44, 0, sizeof(CPlayerBase) - sizeof(CActBase));
}
