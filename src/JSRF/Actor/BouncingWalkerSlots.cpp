/* JSRF Decompilation: JSRF/Actor/BouncingWalkerSlots.cpp
Object 0x000D62C0-0x000D7CEA: the sound helper of the owner and the mission
object CBouncingWalker (vtable 0x001CE5F0, 0x2E0 bytes) that walks a list of
points and bounces off the stage, derived from CPointWalker.
*/

#include <string.h>
#include "CBouncingWalker.hpp"

extern PointWalkerState g_bouncingStates[];
extern ColliderSphere g_bouncingCollider;
extern TagData g_bouncingTag;
extern D3DVECTOR g_bouncingBoxTops[4];
extern D3DVECTOR g_bouncingFeet[4];
extern WalkerParams g_bouncingParams;
// Layout: stand-in (the angles are reached as an int array through a cast macro)
#define ANGLES(o) ((int *)&(o)->angles)
// Address: 0x000D77D0
// Status: matching
// Quality: stand-in (the owner's angles reached through the ANGLES cast)
void CBouncingWalker::Animate_MAYBE() {
	this->UpdateAnimations();
	this->lastYaw_MAYBE = ANGLES(this->owner)[1];
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateY(ANGLES(this->owner)[1] + 0x8000);
	RotateX(ANGLES(this->owner)[0]);
	RotateZ(ANGLES(this->owner)[2]);
	this->QueueFootQueries();
	if (this->tag != -1 && !(this->owner->flags & 1)) {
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
// Status: matching
// Quality: stand-in (a float written through a cast over a member declared with another type)
void CBouncingWalker::Settle_MAYBE() {
	this->SettleOnFloor();
	if (!(this->owner->flags & 0x2000)) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagFrame_MAYBE, &this->tagFraction)) {
			this->owner->flags |= 0x2000;
			this->state = 6;
			this->owner->GiveBackCount(1);
			this->pointHeld = 1;
		} else {
			AddManagerPoint(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			D3DVECTOR place = this->owner->position;
			place.y += 10.0f;
			g_pointRegistry.SetPointPosition(this->point, &place);
		}
		*(float *)&this->lastSpeed_MAYBE = this->owner->speed;
	}
}

// Address: 0x000D7950
// Status: matching
void CBouncingWalker::State2() {
	CPointWalker::State2();
	if (this->owner->IsPlayerInRegion()) {
		if (this->IsOnRoute(0)) {
			this->state = 3;
		}
	}
	if (this->owner->IsSoundHandlePlaying(this->handle)) {
		this->owner->PlaySoundAt(this->handle, &this->owner->position);
	} else {
		this->handle = this->owner->RunCallback(0x1E, (int)&this->owner->position);
	}
}

// Address: 0x000D79B0
// Status: matching
void CBouncingWalker::State3() {
	this->WalkToPlayer();
	if (!this->IsOnRoute(1) || !this->owner->IsPlayerInRegion()) {
		this->state = 2;
	}
}
