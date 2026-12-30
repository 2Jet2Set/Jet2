#include <string.h>
#include "CBenz.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000D77D0
void CBenz::UpdatePose() {
	this->UpdateAnimations();
	this->lastYaw = this->owner->angles.y;
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + DEG(180));
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->QueueFootQueries();
	if (g_frame && this->tag != -1 && !(this->owner->flags & eOBJECTFLAG_WAITS)) {
		if (this->owner->playerDistance < 100.0f) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
		} else {
			g_lpTagManager.SetTagActive(this->tag, FALSE);
		}
	}
	PopMatrix();
}

// Address: 0x000D7880
void CBenz::UpdateContacts() {
	this->SettleOnFloor();
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		// the tag and points update once a frame
		if (g_frame) {
			if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
				this->owner->flags |= eOBJECTFLAG_BEATEN;
				this->state = STATE_STOP_TAGGED;
				this->owner->CountDefeated(1);
				this->releasePoint = 1;
			} else {
				AddMapObject(this->owner->kind, &this->owner->position);
			}
			if (this->point != -1) {
				D3DVECTOR place = this->owner->position;
				place.y += 10.0f;
				g_pointRegistry.SetPointPosition(this->point, &place);
			}
		}
		this->lastSpeed = this->owner->speed;
	}
}

// Address: 0x000D7950
void CBenz::Patrol() {
	CPointWalker::Patrol();
	if (this->owner->IsPlayerInRegion()) {
		if (this->IsPlayerNearRoute(0)) {
			this->state = STATE_CHASE_PLAYER;
		}
	}
	if (!g_frame) return;
	if (this->owner->IsSoundHandlePlaying(this->handle)) {
		this->owner->MoveSoundHandle(this->handle, &this->owner->position);
	} else {
		this->handle = this->owner->PlayEventSound(eENEMYSOUND_CARENGINE, &this->owner->position);
	}
}

// Address: 0x000D79B0
void CBenz::ChasePlayer() {
	this->WalkToPlayer();
	if (!this->IsPlayerNearRoute(1) || !this->owner->IsPlayerInRegion()) {
		this->state = STATE_PATROL;
	}
}
