/* JSRF Decompilation: JSRF/CRailSlider.cpp
Object 0x000F3E60-0x000F46AB: the action CRailSlider (vtable 0x001CF098, 16
slots), a model that slides along a rail of the stage, started at a place by
the function at 0x000F43D0. It has five states (table at 0x0021B2DC, run by
Exec0Default): 0 starts the sound, 1 looks for a rail, 2 follows it, 3 bursts
when the collider touched something and 4 deletes the action.

Evidence for the edges. The previous object is CRibbon (CRibbon),
whose scalar deleting destructor 0x000F3E40 ends at 0x000F3E5D. 0x000F3E60 is
the constructor of the vtable 0x001CF098 (exception handler 0x00189398, which
the destructor 0x000F3F70 shares). Then come DrawListDefault (0x000F3FE0),
DrawListFreezeCam (0x000F4050), the five states and their helpers
(0x000F40E0-0x000F4390), the function that makes the action (0x000F43D0,
exception handler 0x001893BB, it calls the constructor), the scalar deleting
destructor (0x000F4460, slot 0), Exec0Default (0x000F4480) and Exec1Default
(0x000F44E0), then the states 0, 2 and 1 and the rail test they use
(0x000F4500-0x000F46AB). The slot 15 is a folded body (0x000B3DE0). Data:
0x0021B258-0x0021B2EF (the collider sphere, its template and the state table).
The object ends at 0x000F46AB: 0x000F46B0 is a sound callback that only
CreateFlock (the next object) stores, and the data from 0x0021B2F0 on is
read by that object's functions only (CFlockWalker_MAYBE).
*/

#include <string.h>
#include "RailModel.hpp"
#include "KeyframeAnimation.hpp"

// The collider sphere of the body: three parts along z
// Address: 0x0021B258
static ColliderSpherePart g_railSliderBodyParts[3] = {
	{ { 8.27f, 6.0f, 0.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD },
	{ { 8.27f, 6.0f, 10.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD },
	{ { 8.27f, 6.0f, 20.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD }
};
// Address: 0x0021B2C4
ColliderSphere g_railSliderBody = { g_railSliderBodyParts, 3, { 8.27f, 6.0f, 10.0f, 15.0f } };

// The states, indexed by state (0x0021B2DC)
static void (CRailSlider::* g_railSliderStates[5])() = {
	&CRailSlider::State0,
	&CRailSlider::State1,
	&CRailSlider::State2,
	&CRailSlider::State3,
	&CRailSlider::State4
};

// Address: 0x000F4480
// Status: matching
void CRailSlider::Exec0Default() {
	(this->*g_railSliderStates[this->state])();
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	if (this->state < 3) {
		this->UpdateCollider();
		g_missionPlayer->MoveRequest(this->handle, &this->position);
	}
}

// Address: 0x000F44E0
// Status: matching
void CRailSlider::Exec1Default() {
	if (this->state < 3 && this->body.results != NULL) {
		this->state = 3;
	}
}

// State 0
// Address: 0x000F4500
// Status: matching
void CRailSlider::State0() {
	this->angle = ATan(this->direction.x, this->direction.z);
	this->SearchRail();
	this->state = 1;
	this->handle = g_missionPlayer->RequestSound(0x30, 8, &this->position);
}

// State 2
// Address: 0x000F4540
// Status: matching
void CRailSlider::State2() {
	this->FollowRail();
	this->counter++;
	if (this->counter > 600) {
		this->state = 3;
	}
}

// Looks for a rail of the stage under the segment from the position to the
// target; the nearest becomes the rail to follow (a rail record is a walker)
// Address: 0x000F4570
// Status: matching
BOOL CRailSlider::FindRail() {
	if (this->railQuery.results.stageGrindPathResultCnt > 0) {
		D3DVECTOR segment[2];
		GrindPathHits hits;
		segment[0] = this->position;
		segment[0].y += 10.0f;
		segment[1] = this->target;
		segment[1].y -= 10.0f;
		if (g_collisionManager.FindRails(&this->railQuery.results, &segment[0], &segment[1], 0.8f, &hits, NULL, NULL, 0x3F, -1) && hits.stageCnt > 0) {
			GrindPathHit * nearest = this->NearestPathHit(&hits);
			this->rail = *(RailWalker *)nearest;
			this->position = nearest->point;
			this->target = nearest->point;
			return TRUE;
		}
	}
	this->position = this->target;
	return FALSE;
}

// State 1
// Address: 0x000F4680
// Status: matching
void CRailSlider::State1() {
	if (this->FindRail()) {
		this->FollowRail();
		this->state = 2;
		this->railQuery.results.stageGrindPathResultCnt = 0;
	} else {
		this->SearchRail();
	}
}

