/* JSRF Decompilation: JSRF/Actor/AimingWalkerStates.cpp
The object after CAimingWalker: the order the compiler emits CAimingWalker in ends there.
*/

#include <string.h>
#include "CAimingWalker.hpp"

// Layout: stand-in (the angles are reached as an int array through a cast macro)
#define ANGLES(o) ((int *)&(o)->angles)

extern AimingWalkerState g_aimingStates[13];

// Address: 0x000E1450
// Status: matching
// Quality: stand-in (the pose read into a float array cast to AnimPose, the blend pose cast through short, and the angles reached through the ANGLES cast)
// Runs the state of the mode (the machine starts the attack when the player is
// in front of it), then the animation, the collider, the tag and the sounds.
void CAimingWalker::Animate_MAYBE() {
	if (this->state == 4 && this->mode == 0) {
		D3DVECTOR offset;
		vDiff(&offset, &this->owner->position, &g_missionPlayer->playerPosition);
		AimingWalkerRecord * record = this->record;
		offset.y = 0.0f;
		if (vNormalizedEx(&offset, &offset) < record->playerRange) {
			D3DVECTOR facing;
			g_missionGeometry->DirectionFromAngles(ANGLES(this->owner), &facing.x);
			facing.y = 0.0f;
			vNormalized(&facing, &facing);
			if (vDot(&offset, &facing) > 0.7f) {
				this->mode = 1;
			}
		}
	} else {
		(this->*g_aimingStates[9 + this->mode])();
	}
	this->PlayAnimation();
	PushIdentityMatrix();
	if (this->owner->flags & 0x1000000) {
		float place[9];
		SampleBonePose((Motion *)((short *)this->blend), 0.0f, 0, (AnimPose *)place);
		this->owner->position.x = place[0];
		this->owner->position.y = place[1];
		this->owner->position.z = place[2];
		*(Angles *)ANGLES(this->owner) = *(Angles *)&place[3];
	}
	SetTranslateTransformedCoord(&this->owner->position.x);
	RotateCoord(ANGLES(this->owner), 0);
	g_collisionManager.setupSphereCollider(this->collider, this->shape);
	this->sphereQuery.collider = this->collider;
	g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
	if (this->tag != -1 && !(this->owner->flags & 1)) {
		if (this->owner->playerDistance < 200.0f) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
		} else {
			g_lpTagManager.SetTagActive(this->tag, FALSE);
		}
	}
	PopMatrix();
	if (this->state != 3) {
		if (this->owner->IsSoundHandlePlaying(this->effectsB[1])) {
			this->owner->StopSoundHandle(&this->effectsB[1]);
		}
		if (!this->owner->IsSoundHandlePlaying(this->effectsB[0])) {
			this->effectsB[0] = this->owner->RunCallback(0x24, (int)&this->owner->position);
		} else {
			this->owner->PlaySoundAt(this->effectsB[0], &this->owner->position);
		}
		return;
	}
	if (this->owner->IsSoundHandlePlaying(this->effectsB[0])) {
		this->owner->StopSoundHandle(&this->effectsB[0]);
	}
	if (this->owner->IsSoundHandlePlaying(this->effectsB[1])) {
		this->owner->PlaySoundAt(this->effectsB[1], &this->owner->position);
	} else {
		this->effectsB[1] = this->owner->RunCallback(0x23, (int)&this->owner->position);
	}
}

// Address: 0x000E16F0
// Status: matching
// Catches the tag once it is hit, and moves the point of the object.
void CAimingWalker::Settle_MAYBE() {
	if (!(this->owner->flags & 0x4000000)) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->modelSize_MAYBE, &this->modelRange_MAYBE)) {
			this->owner->flags |= 0x4000000;
			this->owner->GiveBackCount(1);
			this->pointHeld = 1;
		} else {
			AddManagerPoint(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointPosition(this->point, &this->owner->position);
		}
	}
}

// Address: 0x000E1780
// Status: matching
// State 1: when the object has turned to the point, it starts the animation
// of the point (state 3).
void CAimingWalker::State2() {
	if (this->TurnToStartHeading()) {
		this->pointAnimation = this->animations->entries[this->nearest + this->pointIndex * 2];
		this->animationFrame = 0.0f;
		this->owner->flags |= 0x1000000;
		this->state = 3;
	}
}

// Address: 0x000E17D0
// Status: matching
// Quality: stand-in (the angles reached through the ANGLES cast)
// State 4: turns toward the player; state 2 once the player is within the
// range at the other end of the animation of the point.
void CAimingWalker::State4() {
	if (!(this->owner->flags & 0x4000000)) {
		int angles[3];
		angles[0] = 0;
		angles[1] = ANGLES(this->owner)[1];
		angles[2] = 0;
		D3DVECTOR direction;
		vDiff(&direction, &this->owner->position, &g_missionPlayer->playerPosition);
		this->TurnTowardPoint(angles, this->owner->playerDistance, &direction.x);
		ANGLES(this->owner)[1] = angles[1];
		ANGLES(this->owner)[0] = g_missionGeometry->MoveAngleTowards(ANGLES(this->owner)[0], 0, this->params->turnStep);
		ANGLES(this->owner)[2] = g_missionGeometry->MoveAngleTowards(ANGLES(this->owner)[2], 0, this->params->turnStep);
		this->TurnHeadToPlayer();
		if (this->owner->playerDistance > this->record->playerRange && this->IsPlayerNearOtherEnd()) {
			this->state = 2;
			this->counter = 0;
		}
	} else {
		this->state = 6;
	}
}

// Address: 0x000E18D0
// Status: matching
// Quality: stand-in (the angles reached through the ANGLES cast)
// State 5: turns toward the player.
void CAimingWalker::State5() {
	if (!(this->owner->flags & 0x4000000)) {
		int angles[3];
		angles[0] = 0;
		angles[1] = ANGLES(this->owner)[1];
		angles[2] = 0;
		D3DVECTOR direction;
		vDiff(&direction, &this->owner->position, &g_missionPlayer->playerPosition);
		this->TurnTowardPoint(angles, this->owner->playerDistance, &direction.x);
		ANGLES(this->owner)[1] = angles[1];
		ANGLES(this->owner)[0] = g_missionGeometry->MoveAngleTowards(ANGLES(this->owner)[0], 0, this->params->turnStep);
		ANGLES(this->owner)[2] = g_missionGeometry->MoveAngleTowards(ANGLES(this->owner)[2], 0, this->params->turnStep);
		this->TurnHeadToPlayer();
	} else {
		this->state = 6;
	}
}
