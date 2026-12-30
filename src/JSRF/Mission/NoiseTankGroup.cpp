/* Makes a group of CNoiseTank, and runs its members' idle state */

#include "CNoiseTank.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000E7CA0
// Slot 2: when the sphere has touched something, plays the sound and counts the objective
void CNoiseTank::Exec1Default() {
	if (!g_frame) {
		return;
	}
	if (this->state == STATE_LOOP_IDLE) {
		if (this->body.results != NULL) {
			this->state = STATE_VANISH;
			this->owner->PlayEventSound(eENEMYSOUND_BEATEN, &this->position);
		}
		AddMapObject(this->owner->kind, &this->position);
	}
}

// Address: 0x000E7CF0
// Idle state: loops the animation and, unless hidden, keeps the member colliding
void CNoiseTank::LoopIdle() {
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, 0);
	if ((float)this->animation->frames - 1.0f < this->frame) {
		this->frame = 0.0f;
	}
	// register the sphere and read its touch once a frame
	if (!g_frame) {
		return;
	}
	if (this->flags & eMEMBERFLAG_HIDDEN) {
		this->body.results = NULL;
	} else {
		g_collisionManager.addColliderSphereQuery(&this->body);
	}
}

// Address: 0x000E7D70
// Makes the group's drawer and a member for each record whose objective isn't done, and gives the owner the sound
// callback
void __cdecl MakeNoiseTank(CMissionObject * owner, NoiseTankRecords * record) {
	NoiseTankRecord * entry = record->records;
	CMissionMember * prev = NULL;
	DWORD index = entry->flags / 10;
	for (UINT i = 0; i < record->count; i++, entry++, index++) {
		if (!g_SaveData.GetNoiseTankDone(index)) {
			CNoiseTank * member = new CNoiseTank(owner, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), eACTFLAG_NONE, entry, index);
			member->AddToOwner(prev, owner, i);
			prev = member;
		}
	}
	owner->playEventSound = PlayNoiseTankSound;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | eACTFLAG_SORTED2);
	CNoiseTankDrawer * machine = new CNoiseTankDrawer;
	owner->walker = machine;
	machine->owner = owner;
	if (prev == NULL) {
		owner->flags |= eOBJECTFLAG_BEATEN | eOBJECTFLAG_OVER;
	}
}

inline void CNoiseTankDrawer::DrawFreezeCam(unsigned phase) {
	this->Draw(phase);
}
