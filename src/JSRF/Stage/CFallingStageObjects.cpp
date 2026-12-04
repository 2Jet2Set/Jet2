/* JSRF Decompilation: JSRF/Stage/CFallingStageObjects.cpp
Object 0x000A82D0-0x000A873F: CPlayerSlots. Its
scalar deleting destructor waits for the destructor, defined behind the
constructor, and ends the object.
*/

#include <string.h>
#include "CFallingStageObjects.hpp"
#include "../Menu/CUncoveredPauseMenu.hpp" // IsMissionSetUp

// Address: 0x000A82D0
// Status: matching
// Quality: stand-in (the slot is cleared by a count of ten words where its size is meant)
CPlayerSlots::CPlayerSlots(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags)
	: CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	for (int i = 0; i < 32; i++) {
		memset(&this->arr[i], 0, 10 * sizeof(DWORD));
		memset(&this->perPlayer[i], 0, sizeof(SomePerPlayerObjMember));
		memset(&this->perPlayer[i + 32], 0, sizeof(SomePerPlayerObjMember));
		this->arr[i].member = &this->perPlayer[i];
		this->stateIDs[i] = (eACTID)-1;
	}
}

// Address: 0x000A8360
// Status: matching
CPlayerSlots::~CPlayerSlots() {
}

// Address: 0x000A8370
// Status: matching
// Quality: stand-in (the globals of the second loop are reached by adding 0x141 and 0x21 to an action id)
// Index-based loops reproduce the hoisted, biased pointers (+0x4c) of the
// original; the store order of controller, reserved_MAYBE and charId_MAYBE picks that
// bias. The id of the second loop steps with the loop (a recomputed id gives a
// different register for the perPlayer pointer).
// Hands the globals of every controller (0..3) and every other player slot
// (4..31) to the player state of the slot, making the state when there is
// none. The globals of controller n are at fixed distances from
// eGLOBAL_CONTROLLER_BASE + n: the player's block (-0x40), the character
// (-0x80), the walk target (-0x20), the controller (0) and three values
// (+0x20, +0x60, +0x80).
void CPlayerSlots::Exec0Default() {
	UINT controllerCount = 0;
	for (UINT i = 0; i < 32; i++) {
		SomePerPlayerObjMember * src = (SomePerPlayerObjMember *)g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + i));
		UINT charId = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CHARID_ALSO_MAYBE + i));
		CPlayerInput * playerState = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (src != NULL && (charId != (UINT)-1 || playerState != NULL)) {
			int ctrl = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + i));
			if (src->state == 0xA) {
				this->perPlayer[i + 32] = *src;
				this->arr[i].member = &this->perPlayer[i + 32];
			} else {
				this->perPlayer[i] = *src;
				this->arr[i].member = &this->perPlayer[i];
			}
			this->arr[i].charId_MAYBE = charId;
			this->arr[i].reserved_MAYBE = 0;
			this->arr[i].controller = ctrl;
			this->arr[i].controllerIndex = i;
			this->arr[i].team = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x60 + i));
			this->arr[i].hasBackTag = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x80 + i));
			this->arr[i].willPlayVictoryDance = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x20 + i));
			if (ctrl != -1) {
				if (i < 4) {
					this->arr[i].screenIndex_MAYBE = controllerCount;
					controllerCount++;
				}
			} else {
				this->arr[i].screenIndex_MAYBE = 4;
			}
			if (playerState != NULL) {
				playerState->RestartFromSlot(&this->arr[i]);
			} else {
				this->stateIDs[i] = (eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i);
				CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
				playerState = new CPlayerInput(mission, this->stateIDs[i], eFLAGLIST_MISSION, &this->arr[i]);
			}
			D3DVECTOR * target = (D3DVECTOR *)g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + i));
			if (target != NULL) {
				playerState->setAutoskate(target);
			}
		}
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + i), 0);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + i), 0);
	}
	UINT players = g_lpActMan->GetGlobal((eGLOBAL)0xB);
	if (players >= 2 && players <= 3) {
		eACTID id = eACTID_SOMEPLAYERSTATE_MIN;
		for (UINT k = 0; k < 4; k++) {
			SomePerPlayerObjMember * src = (SomePerPlayerObjMember *)g_lpActMan->GetGlobal((eGLOBAL)(id + 0x141));
			UINT charId = g_lpActMan->GetGlobal((eGLOBAL)(id + 0x21));
			if (src != NULL && charId != (UINT)-1) {
				CActBase * mission;
				if (g_lpActMan->GetAction(id) == NULL && (mission = g_lpActMan->GetAction(eACTID_MISSION)) != NULL && IsMissionSetUp()) {
					this->perPlayer[k] = *src;
					this->arr[k].charId_MAYBE = charId;
					this->arr[k].reserved_MAYBE = 0;
					this->arr[k].controller = -1;
					this->arr[k].screenIndex_MAYBE = 4;
					this->stateIDs[k] = id;
					new CPlayerInput(mission, this->stateIDs[k], eFLAGLIST_MISSION, &this->arr[k]);
				}
			}
			id = (eACTID)(id + 1);
		}
	}
	UINT cameras = 0;
	for (int cam = eACTID_PLAYERCAMERA_MIN; cam <= eACTID_PLAYERCAMERA_MAX; cam++) {
		if (g_lpActMan->GetAction((eACTID)cam) != NULL) {
			cameras++;
		}
	}
	if (cameras <= 4) {
		g_lpActMan->SetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED, cameras);
	}
}

// Address: 0x000A8720
// Status: matching
// CPlayerSlots::`scalar_deleting_destructor', generated with the
// vtable by the constructor.

// Slot 4: not in this object's code; folded into the identical body at
// 0x000AECC0 (CActBase::callExec0Default)
inline void CPlayerSlots::Exec0Event() {
	this->Exec0Default();
}
