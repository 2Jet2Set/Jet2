/* Makes a group of CObjectiveTarget, and runs its members' idle state */

#include "CObjectiveTarget.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000E7CA0
// Slot 2: when the sphere has touched something, plays the sound and counts the objective
void CObjectiveTarget::Exec1Default() {
	if (!g_frame) {
		return;
	}
	if (this->state == 1) {
		if (this->body.results != NULL) {
			this->state = 2;
			this->owner->RunCallback(0x11, &this->position);
		}
		AddManagerPoint(this->owner->kind, &this->position);
	}
}

// Address: 0x000E7CF0
// Idle state: loops the animation and, unless hidden, keeps the member colliding
void CObjectiveTarget::LoopIdle() {
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, 0);
	if ((float)this->animation->frames - 1.0f < this->frame) {
		this->frame = 0.0f;
	}
	// register the sphere and read its touch once a frame
	if (!g_frame) {
		return;
	}
	if (this->flags & 0x100) {
		this->body.results = NULL;
	} else {
		g_collisionManager.addColliderSphereQuery(&this->body);
	}
}

// Address: 0x000E7D70
// Makes the group's drawer and a member for each record whose objective isn't done, and gives the owner the sound
// callback
void __cdecl MakeObjectiveGroup(CFlock * owner, ObjectiveGroupRecord * record) {
	ObjectiveMember * entry = record->records;
	CPathNode * prev = NULL;
	DWORD objective = entry->flags / 10;
	for (UINT i = 0; i < record->count; i++, entry++, objective++) {
		if (!g_SaveData.GetMiscObjective(objective)) {
			CObjectiveTarget * member = new CObjectiveTarget(owner, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)0, entry, objective);
			member->AddToPath(prev, owner, i);
			prev = member;
		}
	}
	owner->callback = PlayObjectiveSound;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | 0x100);
	CMemberDrawer * machine = new CMemberDrawer;
	owner->walker = machine;
	machine->owner = owner;
	if (prev == NULL) {
		owner->flags |= 0x2020;
	}
}

inline void CMemberDrawer::DrawEvent_MAYBE(unsigned phase) {
	this->Draw(phase);
}
