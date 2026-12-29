#include <string.h>
#include "CHeli.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


extern HeliState g_heliStates[13];

// Address: 0x000E1450
// Runs the mode's state, then the animation, collider, tag and sounds. In mode 0 it starts the attack once the player
// is in front.
void CHeli::UpdatePose() {
	if (this->state == 4 && this->mode == 0) {
		D3DVECTOR offset;
		vDiff(&offset, &this->owner->position, &g_missionPlayer->playerPosition);
		HeliRecord * record = this->record;
		offset.y = 0.0f;
		if (vNormalizedEx(&offset, &offset) < record->playerRange) {
			D3DVECTOR facing;
			g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &facing.x);
			facing.y = 0.0f;
			vNormalized(&facing, &facing);
			if (vDot(&offset, &facing) > 0.7f) {
				this->mode = 1;
			}
		}
	} else {
		(this->*g_heliStates[9 + this->mode])();
	}
	this->PlayAnimation();
	PushIdentityMatrix();
	if (this->owner->flags & 0x1000000) {
		AnimPose place;
		SampleBonePose(this->blend, 0.0f, 0, &place);
		this->owner->position.x = place.translation.x;
		this->owner->position.y = place.translation.y;
		this->owner->position.z = place.translation.z;
		this->owner->angles = *(Angles *)place.rotation;
	}
	TranslateCoord(&this->owner->position.x);
	RotateCoord(&this->owner->angles.x, 0);
	g_collisionManager.TransformSphereCollider(this->collider, this->shape);
	this->sphereQuery.collider = this->collider;
	g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
	if (g_frame && this->tag != -1 && !(this->owner->flags & 1)) {
		if (this->owner->playerDistance < 200.0f) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
		} else {
			g_lpTagManager.SetTagActive(this->tag, FALSE);
		}
	}
	PopMatrix();
	if (!g_frame) return;
	if (this->state != 3) {
		if (this->owner->IsSoundHandlePlaying(this->engineSounds[1])) {
			this->owner->StopSoundHandle(&this->engineSounds[1]);
		}
		if (!this->owner->IsSoundHandlePlaying(this->engineSounds[0])) {
			this->engineSounds[0] = this->owner->RunCallback(0x24, &this->owner->position);
		} else {
			this->owner->MoveSoundHandle(this->engineSounds[0], &this->owner->position);
		}
		return;
	}
	if (this->owner->IsSoundHandlePlaying(this->engineSounds[0])) {
		this->owner->StopSoundHandle(&this->engineSounds[0]);
	}
	if (this->owner->IsSoundHandlePlaying(this->engineSounds[1])) {
		this->owner->MoveSoundHandle(this->engineSounds[1], &this->owner->position);
	} else {
		this->engineSounds[1] = this->owner->RunCallback(0x23, &this->owner->position);
	}
}

// Address: 0x000E16F0
// Checks whether the tag was hit, and moves the object's point
void CHeli::UpdateContacts() {
	if (!g_frame) return;
	if (!(this->owner->flags & 0x4000000)) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->owner->flags |= 0x4000000;
			this->owner->CountDefeated(1);
			this->releasePoint = 1;
		} else {
			AddMapObject(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointPosition(this->point, &this->owner->position);
		}
	}
}

// Address: 0x000E1780
// Starts the point's animation (state 3) once turned to its heading
void CHeli::Patrol() {
	if (this->TurnToStartHeading()) {
		this->pointAnimation = this->animations->entries[this->nearest + this->pointIndex * 2];
		this->animationFrame = 0.0f;
		this->owner->flags |= 0x1000000;
		this->state = 3;
	}
}

// Address: 0x000E17D0
// Turns toward the player. Goes to state 2 once the player is nearer the other end of the point's animation.
void CHeli::HoverAtPoint() {
	if (!(this->owner->flags & 0x4000000)) {
		int angles[3];
		angles[0] = 0;
		angles[1] = this->owner->angles.y;
		angles[2] = 0;
		D3DVECTOR direction;
		vDiff(&direction, &this->owner->position, &g_missionPlayer->playerPosition);
		this->TurnTowardPoint(angles, this->owner->playerDistance, &direction.x);
		this->owner->angles.y = angles[1];
		int level = TickWhole(TickRest(this, 104), (float)this->params->turnStep);
		this->owner->angles.x = g_missionGeometry->MoveAngleTowards(this->owner->angles.x, 0, level);
		this->owner->angles.z = g_missionGeometry->MoveAngleTowards(this->owner->angles.z, 0, level);
		this->AimGunAtPlayer();
		if (this->owner->playerDistance > this->record->playerRange && this->IsPlayerNearOtherEnd()) {
			this->state = 2;
			this->counter = 0;
		}
	} else {
		this->state = 6;
	}
}

// Address: 0x000E18D0
// Turns toward the player
void CHeli::HoverInPlace() {
	if (!(this->owner->flags & 0x4000000)) {
		int angles[3];
		angles[0] = 0;
		angles[1] = this->owner->angles.y;
		angles[2] = 0;
		D3DVECTOR direction;
		vDiff(&direction, &this->owner->position, &g_missionPlayer->playerPosition);
		this->TurnTowardPoint(angles, this->owner->playerDistance, &direction.x);
		this->owner->angles.y = angles[1];
		int level = TickWhole(TickRest(this, 104), (float)this->params->turnStep);
		this->owner->angles.x = g_missionGeometry->MoveAngleTowards(this->owner->angles.x, 0, level);
		this->owner->angles.z = g_missionGeometry->MoveAngleTowards(this->owner->angles.z, 0, level);
		this->AimGunAtPlayer();
	} else {
		this->state = 6;
	}
}
