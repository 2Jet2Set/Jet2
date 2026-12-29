/* A model that slides along a rail of the stage. States: 0 starts the sound, 1 looks for a rail, 2 follows it, 3
bursts after the collider touched something, 4 deletes the action. */

#include <string.h>
#include "CRailSlider.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021B258
// Body collider: three spheres along z
static ColliderSpherePart g_railSliderBodyParts[3] = {
	{ { 8.27f, 6.0f, 0.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD },
	{ { 8.27f, 6.0f, 10.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD },
	{ { 8.27f, 6.0f, 20.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0xD }
};
// Address: 0x0021B2C4
ColliderSphere g_railSliderBody = { g_railSliderBodyParts, 3, { 8.27f, 6.0f, 10.0f, 15.0f } };

// Indexed by state (0x0021B2DC)
static void (CRailSlider::* g_railSliderStates[5])() = {
	&CRailSlider::Start,
	&CRailSlider::LookForRail,
	&CRailSlider::Slide,
	&CRailSlider::Burst,
	&CRailSlider::WaitForDelete
};

// Address: 0x000F4480
void CRailSlider::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_railSliderStates[this->state])();
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (this->state < 3) {
		this->UpdateCollider();
		if (g_frame) {
			g_missionPlayer->MoveRequest(this->sound, &this->position);
		}
	}
}

// Address: 0x000F44E0
void CRailSlider::Exec1Default() {
	if (this->state < 3 && this->body.results != NULL) {
		this->state = 3;
	}
}

// Address: 0x000F4500
void CRailSlider::Start() {
	this->angle = ATan(this->direction.x, this->direction.z);
	this->SearchRail();
	this->state = 1;
	this->sound = g_missionPlayer->RequestSound(0x30, 8, &this->position);
}

// Address: 0x000F4540
void CRailSlider::Slide() {
	this->FollowRail();
	if (g_frame) {
		this->counter++;
		if (this->counter > 600) {
			this->state = 3;
		}
	}
}

// Address: 0x000F4570
// Takes the nearest rail between the position and the target as the one to follow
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
			memcpy(&this->rail, nearest, sizeof(this->rail));
			this->position = nearest->point;
			this->target = nearest->point;
			return TRUE;
		}
	}
	this->position = this->target;
	return FALSE;
}

// Address: 0x000F4680
void CRailSlider::LookForRail() {
	if (this->FindRail()) {
		this->FollowRail();
		this->state = 2;
		this->railQuery.results.stageGrindPathResultCnt = 0;
	} else {
		this->SearchRail();
	}
}

