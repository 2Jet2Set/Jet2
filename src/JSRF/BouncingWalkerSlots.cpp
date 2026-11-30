/* JSRF Decompilation: JSRF/BouncingWalkerSlots.cpp
Object 0x000D62C0-0x000D7CEA: the sound helper of the owner and the mission
object CBouncingWalker (vtable 0x001CE5F0, 0x2E0 bytes) that walks a list of
points and bounces off the stage, derived from CPointWalker.

Evidence for the edges. The scalar deleting destructor 0x000D62A0 ends the
previous object (CPlacedModel) at 0x000D62BD. The function at 0x000D62C0 has
no vtable, no exception handler and its switch table (0x000D632C) follows it
up to the constructor 0x000D6350 (vtable 0x001CE5F0, a class derived from
CPointWalker) in the same exception handler sequence; it is the sound
callback that the factory 0x000D7720 stores in the owner (0xE8), the
counterpart of RequestEventSound. The constructor (0x000D6350), the
destructor (0x000D6530), the slots 2, 3, 5 and 6 (0x000D6640, 0x000D6830,
0x000D6980, 0x000D6A00), the states that the table at 0x0021718C lists
(0x000D6A70, 0x000D6AE0, 0x000D6B50, 0x000D6B90, 0x000D6C50; the first three
entries are in the object of CRouteWalker, the fourth, 0x000D79B0, in the
next one), the methods 0x000D6C70 (called by slot 8) and 0x000D6D80, the
walk helper 0x000D7540 (called by slot 7 and the table state 0x000D79B0; the
copy of CPaintWalker_MAYBE folds into it) and the factory 0x000D7720
follow, then the scalar deleting destructor 0x000D77B0 (slot 4), the slots
8, 9 and 7 (0x000D77D0, 0x000D7880, 0x000D7950), the state 0x000D79B0 and the
animation helper 0x000D79E0, to 0x000D7CEA; 0x000D7CF0 starts the next object
(CStopWalker_MAYBE). The last five share the constant pool of the object
(0x001CE624-0x001CE638: -2.3148148 of SettleOnFloor, then the constants of
UpdateAnimations), which is how they were placed here (they were a separate
BouncingWalkerSlots until SettleOnFloor was written). The data of the
object is 0x00216F18-0x0021718B (the tag mark and the tag, the parameters,
the sphere of the collider, the corners of the boxes); the table at
0x0021718C follows it. Its exception handler stubs are 0x00188BC8 (constructor
and destructor) and 0x00188BEB (factory).
*/

#include <string.h>
#include "CBouncingWalker.hpp"

extern PointWalkerState g_bouncingStates[];
extern ColliderSphere g_bouncingCollider;
extern TagData g_bouncingTag;
extern D3DVECTOR g_bouncingBoxTops[4];
extern D3DVECTOR g_bouncingFeet[4];
extern WalkerParams g_bouncingParams;
#define ANGLES(o) ((int *)&(o)->angles)
// Address: 0x000D77D0
// Status: matching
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
