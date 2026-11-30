/* JSRF Decompilation: JSRF/MissionOverlay.cpp
Object 0x000FEC60-0x000FF38F: the action CMissionOverlay (vtable
0x001D1C30, 16 slots, 0xD50 bytes; the exception handlers 0x00189758-0x00189798
serve its destructor, ShowOverlay2 and constructor). Functions are in original
address order, except that the constructor is defined first (see there).

Evidence for the edges. The functions in front (0x000FEA80-0x000FEC5F) are
global wrappers that only look an action up and call a method of it
(MessageWindowCalls); the one at 0x000FEB90 has the handler 0x0018973B, which this
object's functions do not share. 0x000FEC60 is the destructor, which stores the
vtable 0x001D1C30 (its handler 0x00189758). The vtable slots 0, 1, 2 and 3 are
0x000FF370 (the scalar deleting destructor, generated after the constructor),
0x000FECC0 (Exec0Default), 0x000FEDB0 (Exec1Default) and 0x000FEDC0
(DrawListDefault); slots 4-15 are the base bodies (0x00011C90) and the inline
copy of the draw pass (0x000B3DE0). The object ends with the scalar deleting
destructor at 0x000FF370; 0x000FF390 starts another object (MissionOverlayObjects,
handler 0x001897F2), which holds the other methods of this class.

Slot 3 is also the slot 3 of the vtable 0x001D1BF0 of the action
CMessageWindowManager (the object before the wrappers): the linker kept
this body and dropped that class's identical copy, so that class defines its
slot inline.

The five ids of the objects it makes sit at 0x124-0x134; SetObjects makes them
(make not zero) or deletes them from the kinds given.
*/

#include "MissionOverlay.hpp"
#include "Countdown.hpp"
#include "CSummaryGlyphs_MAYBE.hpp"   // MissionStats
#include "PadHost.hpp"

// Address: 0x000FF230
// Status: matching
// Defined first: VC7 emits the first function that stores the vtable after the rest of
// the object, followed by the scalar deleting destructor (0x000FF370). The five ids
// are cleared in a loop; five separate stores give another zero register.
CMissionOverlay::CMissionOverlay(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->flags = 0;
	this->flags2_MAYBE = 0;
	this->flags3_MAYBE = 0;
	this->choiceFlags = 0;
	this->pauseWindowClosed = 0;
	this->m_dwZSort = 0x19;
	for (int i = 0; i < 5; i++) {
		this->children[i] = eACTID_ACTSEQUENCE;
	}
	for (int i = 0; i < 8; i++) {
		this->slots[i].key = eACTID_NOTINDEXED;
		this->slots[i].actId = eACTID_NOTINDEXED;
		this->slots[i].set = 0;
	}
	this->count = 0;
	this->allConfirmed = 0;
	this->padsReset = 0;
	this->pointCount = 0;
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.lightDirection1.x = 0.0f;
	part.lightDirection1.y = 0.0f;
	part.lightDirection1.z = 1.0f;
	part.fogEnable = 0;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0;
	g_lightStack.SetBasePart(&part);
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
}

// Address: 0x000FEC60
// Status: matching
CMissionOverlay::~CMissionOverlay() {
	this->SetDelete(this);
	this->SetDeleteChild(this->m_lpChild);
}

// Address: 0x000FECC0
// Status: matching
// Waits for a pad of a player to press 1 or 4 once every player confirmed (allConfirmed),
// then resets the slots and deletes the objects they made.
void CMissionOverlay::Exec0Default() {
	if (this->allConfirmed != 0 && IsMessageBoxAbsent() && !(this->choiceFlags & 0x80000000)) {
		for (UINT i = 0; i < 4; i++) {
			if ((int)g_lpActMan->GetGlobal((eGLOBAL)(0x1BC + i)) > 0 && (g_inputs[i].pressedButtonMask & 5)) {
				this->allConfirmed = 0;
				this->padsReset = 1;
				this->count = 0;
				for (int j = 0; j < 8; j++) {
					if (g_lpActMan->GetAction(this->slots[j].actId) != NULL) {
						CActBase * action = g_lpActMan->GetAction(this->slots[j].actId);
						if (action != NULL) {
							action->SetDelete(action);
							action->SetDeleteChild(action->m_lpChild);
						}
					}
					this->slots[j].key = eACTID_NOTINDEXED;
					this->slots[j].actId = eACTID_NOTINDEXED;
					this->slots[j].set = 0;
				}
				return;
			}
		}
	}
}

// Address: 0x000FEDB0
// Status: matching
void CMissionOverlay::Exec1Default() {
	this->pointCount = 0;
}

// Address: 0x000FEDC0
// Status: matching
// The full screen, then the children. Also the slot of the action 0x1165 (see above).
void CMissionOverlay::DrawListDefault(unsigned pass) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
}

// Address: 0x000FEE20
// Status: matching
// Makes the overlay of the kind Type. The three other arguments are not read.
void CMissionOverlay::ShowOverlay2(eOVERLAY2 Type, UINT unused1, UINT unused2, int unused3) {
	switch (Type) {
	case eOVERLAY2_COUNTDOWN:
		new CCountdown(this, (eACTID)-1, (eACTFLAG)0x100, 0, 0);
		break;
	case eOVERLAY2_CHARACTERSELECT:
		new CCharacterSelectOverlay(this, (eACTID)-1, (eACTFLAG)0x100);
		break;
	case eOVERLAY2_ROBOYMENU:
		CreateFullRoboyMenu(NULL, 0);
		break;
	}
}

// Address: 0x000FEEF0
// Status: matching
// With keep zero, lets go of the object that children[2] names.
void CMissionOverlay::ReleaseActor(int keep) {
	if (keep == 0 && this->children[2] != eACTID_ACTSEQUENCE) {
		if (g_lpActMan->GetAction(this->children[2]) != NULL) {
			DeleteActor((DeletableActor *)g_lpActMan->GetAction(this->children[2]));
		}
		this->children[2] = eACTID_ACTSEQUENCE;
	}
}

// Address: 0x000FEF40
// Status: matching
// Remembers the action of the pad (a new slot if there is none yet).
void CMissionOverlay::SetPadAction(eACTID action, int pad) {
	g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED);
	for (UINT i = 0; i < this->count; i++) {
		if (this->slots[i].key == pad) {
			this->slots[i].set = 0;
			this->slots[i].actId = action;
			return;
		}
	}
	this->slots[this->count].key = (eACTID)pad;
	this->slots[this->count].actId = action;
	this->slots[this->count].set = 0;
	this->count++;
}

// Address: 0x000FEFE0
// Status: matching
// Marks the pad as confirmed; once as many as there are players
// (global 12) are, allConfirmed is set.
void CMissionOverlay::ConfirmPad(eACTID actId, int pad) {
	for (UINT i = 0; i < 8; i++) {
		if (this->slots[i].key == pad) {
			this->slots[i].set = 1;
			break;
		}
	}
	UINT confirmed = 0;
	if (this->slots[0].set == 1) {
		confirmed = 1;
	}
	if (this->slots[1].set == 1) {
		confirmed++;
	}
	if (this->slots[2].set == 1) {
		confirmed++;
	}
	if (this->slots[3].set == 1) {
		confirmed++;
	}
	if (confirmed >= g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED)) {
		this->allConfirmed = 1;
	}
}

// Address: 0x000FF060
// Status: matching
void CMissionOverlay::SetChoicesOpen(int open) {
	if (open != 0) {
		this->choiceFlags |= 0x80000000;
	} else {
		this->choiceFlags &= 0x7FFFFFFF;
	}
}

// Address: 0x000FF090
// Status: matching
// Adds a point for the draw (at most 0xBF).
void CMissionOverlay::AddPoint(UINT kind, D3DVECTOR * position) {
	if (this->pointCount < 0xBF) {
		this->points[this->pointCount].kind = kind;
		this->points[this->pointCount].position.x = position->x;
		this->points[this->pointCount].position.y = position->y;
		this->points[this->pointCount].position.z = position->z;
		this->pointCount++;
	}
}

// Address: 0x000FF100
// Status: matching
// With one controller, sets the globals of the players from the vs. settings
// of the mission: kind 4 or 7 of the first word of the block FillPauseSummary fills.
// Does not read this.
void CMissionOverlay::SetPlayerGlobals() {
	CMissionView * mission = (CMissionView *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->missionBin->multipleControllers == 0) {
		MissionStats out;
		FillPauseSummary(&out);
		if (out.pauseOptions != NULL) {
			switch (out.pauseOptions->showPauseIntro) {
			case 7:
				g_lpActMan->SetGlobal((eGLOBAL)0x1B6, 6);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BC, 1);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BD, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BE, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BF, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BA, 1);
				break;
			case 4:
				g_lpActMan->SetGlobal((eGLOBAL)0x1B6, 5);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BC, 1);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BD, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BE, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BF, 0);
				g_lpActMan->SetGlobal((eGLOBAL)0x1BA, 4);
				break;
			}
		}
	}
}

inline void CMissionOverlay::DrawListUncoveredPause(unsigned pass) {
	DrawListDefault(pass);
}

// Address: 0x000FF370
// Status: matching
// CMissionOverlay::`scalar_deleting_destructor', generated here with
// the vtable by the constructor 0x000FF230.
