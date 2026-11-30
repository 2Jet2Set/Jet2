/* JSRF Decompilation: JSRF/CarriedBall.cpp
Object part 0x00014960-0x00014EC6 (provisional name): the class of the global
at 0x001EB938 (vtable 0x001C4540), see CarriedBall.hpp. Functions are in
original address order; the scalar deleting destructor 0x00014E80 is
generated with the global.

Edges. Everything here is a member of that one class, and it has no call to a
later function of its own (calls go to the actions, the race path manager and
CBall, all elsewhere). The group before it, CRibbonTrail
(RibbonTrail.cpp), ends at 0x14954; tools/objects.py cuts this class at
0x14A05 instead. The next group, the member list of
CSysChallengeRegionManager (CSysChallengeRegionManager.cpp), starts at 0x14ED0.
*/

#include "CarriedBall.hpp"

// Address: 0x00014960
// Status: matching
// Resets the object: not carried, no point (the action with id 0x50 moves to
// the zero point).
void CCarriedBall::Reset() {
	this->active = 0;
	this->state = 0;
	this->position.x = 0.0f;
	this->position.y = 0.0f;
	this->position.z = 0.0f;
	this->unusedIndex_MAYBE = -1;
	this->controllerIndex = -1;
	this->team = -1;
	if (g_lpActMan != NULL) {
		CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
		if (action != NULL) {
			action->SetRestPosition(&this->position);
		}
	}
}

// Address: 0x000149B0
// Status: matching
// Turns the object on and makes the action with id 0x50.
void CCarriedBall::Activate() {
	this->active = 1;
	CreateBall(NULL, (eACTID)0x50);
}

// Address: 0x000149D0
// Status: matching
// Symbol: ?GetFirstDWORDMember@CCarriedBall@@QAEKXZ
// The surviving copy of the getter that the linker folded with the identical
// getters of other classes.
DWORD CCarriedBall::GetFirstDWORDMember() {
	return this->active;
}

// Address: 0x000149E0
// Status: matching
// Symbol: ?GetSecondDWORDMember@CCarriedBall@@QAEKXZ
// The surviving copy of the folded getter of the second dword.
DWORD CCarriedBall::GetSecondDWORDMember() {
	return this->state;
}

// Address: 0x000149F0
// Status: matching
// Sets the state (the carrier is forgotten when it is set to 0).
void CCarriedBall::SetState(int newState) {
	this->state = newState;
	if (newState == 0) {
		this->team = -1;
	}
}

// Address: 0x00014A10
// Status: matching
// The point of the object, unless it is carried.
BOOL CCarriedBall::GetPosition(D3DVECTOR * out) {
	if (this->state == 2) {
		return FALSE;
	}
	*out = this->position;
	return TRUE;
}

// Address: 0x00014A40
// Status: matching
// Moves the object to a point and tells the action with id 0x50.
void CCarriedBall::SetPosition(D3DVECTOR * position) {
	this->position = *position;
	CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
	if (action != NULL) {
		action->SetRestPosition(position);
	}
}

// Address: 0x00014A80
// Status: matching
void CCarriedBall::SetPositionOnly(D3DVECTOR * point) {
	this->position = *point;
}

// Address: 0x00014AA0
// Status: matching
// Picks up the object for the player with the controller index, on a team:
// the team mates are noted (the carrier among them) with the lap and section
// the carrier is on, and the action with id 0x50 is told which player carries
// it. Does nothing if it is carried already.
BOOL CCarriedBall::PickUp(int controllerIndex, int team) {
	if (this->state == 2) {
		return FALSE;
	}
	this->state = 2;
	this->controllerIndex = controllerIndex;
	if (this->team == team) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(controllerIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CActBase * player = g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
				if (action != NULL) {
					action->PlaceAt(player->m_ActID, &this->position);
					return TRUE;
				}
			}
		}
	} else {
		this->team = team;
		this->entryCount = 0;
		for (UINT i = 0; i < 4; i++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL && player->team == this->team) {
					if (player->controllerIndex == this->controllerIndex) {
						this->entries[this->entryCount].isCarrier = TRUE;
						this->entries[this->entryCount].controllerIndex = player->controllerIndex;
						this->carrierStartLap = ((CSysRacePathManagerMember *)player->racePathMember)->lap;
						this->carrierStartSection = ((CSysRacePathManagerMember *)player->racePathMember)->section;
						this->section = ((CSysRacePathManagerMember *)player->racePathMember)->section;
						this->progress = 0;
						CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
						if (action != NULL) {
							action->PlaceAt(player->m_ActID, &this->position);
						}
					} else {
						this->lastMateLap = ((CSysRacePathManagerMember *)player->racePathMember)->lap;
						this->entries[this->entryCount].isCarrier = FALSE;
						this->entries[this->entryCount].controllerIndex = player->controllerIndex;
					}
					this->entryCount++;
				}
			}
		}
	}
	return TRUE;
}

// Address: 0x00014C30
// Status: matching
// The carrier's controller index and team, if the object is carried.
BOOL CCarriedBall::GetCarrier(int * controllerIndex, int * team) {
	if (this->state == 2) {
		*controllerIndex = this->controllerIndex;
		*team = this->team;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00014C60
// Status: matching
// Whether the player with the controller index carries the object.
BOOL CCarriedBall::IsCarriedBy(int controllerIndex) {
	if (this->state == 2 && controllerIndex == this->controllerIndex) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00014C80
// Status: matching
// Whether the team carries the object.
BOOL CCarriedBall::IsCarriedByTeam(int team) {
	if (this->state == 2 && team == this->team) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00014CA0
// Status: matching
// As GetCarrier, once the carrier has moved a whole lap length.
BOOL CCarriedBall::GetCarrierAfterLap(int * controllerIndex, int * team) {
	if (this->state == 2 && this->progress >= g_RacePathManager.getLapLength_MAYBE()) {
		*controllerIndex = this->controllerIndex;
		*team = this->team;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00014CE0
// Status: matching
// The state store is written in each release arm. VC7 merges the copies
// after allocating registers; sharing it in the source instead swaps the
// action and carrier registers (edi and ebx).
// Throws the object from the carrier. When the carrier throws it to (or
// drops it for) a team mate (mode is 0 and receiverIndex is a player of the same
// team) the object goes to that player, otherwise it is let go.
int CCarriedBall::ThrowBall(UINT controllerIndex, int receiverIndex, D3DVECTOR * position, D3DVECTOR * direction, D3DVECTOR * previousPosition, int mode) {
	CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
	if (this->state != 2 || action == NULL || controllerIndex != this->controllerIndex) {
		return 0;
	}
	CPlayerInput * carrierState = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(controllerIndex + eACTID_SOMEPLAYERSTATE_MIN));
	if (carrierState == NULL) {
		return 0;
	}
	CPlayer * carrier = (CPlayer *)g_lpActMan->GetAction(carrierState->childActID);
	if (carrier == NULL) {
		return 0;
	}
	if (mode == 0) {
		CPlayerInput * receiverState = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(receiverIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (receiverState != NULL) {
			CPlayer * receiver = (CPlayer *)g_lpActMan->GetAction(receiverState->childActID);
			if (receiver != NULL && carrier->team == receiver->team) {
				action->Throw(drawFuncArgs[14].flagFilterAny, position, direction, previousPosition, receiver->m_ActID);
				this->state = 1;
				return 1;
			}
		}
		action->Throw(drawFuncArgs[14].arg1, position, direction, previousPosition, eACTID_NOTINDEXED);
		this->state = 0;
	} else {
		action->Throw((&drawFuncArgs[14].flagFilterAny)[mode], position, direction, previousPosition, eACTID_NOTINDEXED);
		this->state = 0;
	}
	this->team = -1;
	return 1;
}

// Address: 0x00014E20
// Status: matching
// One shared tail after an if/else-if (VC7 duplicates it into the first
// branch); an early return in the first branch saved esi before the section
// test and added in another register order.
// Moves the carrier on to a section of the race path and adds the distance
// (the shorter way round the lap) to its progress.
void CCarriedBall::MoveToSection(int section) {
	if (this->state == 2) {
		if (section != this->section) {
			int delta = section - this->section;
			int lap = g_RacePathManager.getLapLength_MAYBE();
			if (delta <= -(lap >> 1)) {
				delta += lap;
			} else if (delta >= (lap >> 1)) {
				delta -= lap;
			}
			this->progress += delta;
			this->section = section;
		}
	}
}

// Ends the action with id 0x50.
inline CCarriedBall::~CCarriedBall() {
	CActBase * action = g_lpActMan->GetAction((eACTID)0x50);
	if (action != NULL) {
		action->SetDelete(action);
		action->SetDeleteChild(action->m_lpChild);
	}
}

// Address: 0x00014E80
// Status: matching
// CCarriedBall::`scalar_deleting_destructor', generated with the global.

// Address: 0x0018ACC0
// Status: matching
// Symbol: _$E1
// Address: 0x0018C900
// Status: matching
// Symbol: _$E2
// Address: 0x001EB938
CCarriedBall g_CarriedBall;

