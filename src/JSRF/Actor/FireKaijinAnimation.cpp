/* CFireKaijin's animation states */

#include <string.h>
#include "CFireKaijin.hpp"
#include "../Core/TickRate.hpp"
#include "../Core/KeyframeAnimation.hpp"


// Address: 0x002173C0
static RouteState g_fireKaijinAnimationStates[13] = {
	&CFireKaijin::PlayStand, &CFireKaijin::PlayWalk, &CFireKaijin::PlayRaise, &CFireKaijin::PlaySpray,
	&CFireKaijin::PlayLower, &CFireKaijin::PlayGetUpLeft, &CFireKaijin::PlayGetUpRight, &CFireKaijin::PlayFlyRight,
	&CFireKaijin::PlayLandRight, &CFireKaijin::PlayFlyLeft, &CFireKaijin::PlayLandLeft, &CFireKaijin::PlayTagged,
	&CFireKaijin::HoldLastFrame
};

// Address: 0x002173F8
// What PlayTagged plays instead of each of the file's animations
static int g_fireKaijinTaggedAnimations[34] = {
	0, 1, 17, 17, 17, 17, 17, 0, 1, 17, 0, 17, 1, 17, 17, 17, 17, 17, 17, 17,
	17, 17, 17, 0, 0, 17, 1, 1, 17, 17, 1, 17, 1, 17
};

// Address: 0x000D97D0
// Runs the animation state and sets the poses. The animation, blended with a second one and two overlays, goes into
// pose2, which is blended into pose1.
void CFireKaijin::UpdateAnimation() {
	int state = this->animationState;
	if (state != this->lastAnimationState) {
		this->animationPhase = eANIMATIONPHASE_START;
		this->lastAnimationState = state;
		this->frame_blend = 0;
		this->frame_animation = 0;
		this->blend = NULL;
		this->overlay1 = NULL;
		this->overlay2 = NULL;
		this->frame_overlay2 = 0;
	}
	(this->*g_fireKaijinAnimationStates[state])();
	if (this->blend != NULL) {
		PoseTreeBlend(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame_animation, this->blend, this->frame_blend, this->weight_blend);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame_animation);
	}
	if (this->overlay1 != NULL) {
		PoseTreeOverlaid(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay1, this->frame_overlay1);
	}
	if (this->overlay2 != NULL) {
		PoseTreeOverlaid(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay2, this->frame_overlay2);
	}
	PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, TickApproach(0.25f));
}

// Address: 0x000D9920
// Advances the walk and blends it in by the owner's speed
void CFireKaijin::UpdateWalk() {
	float speed = this->owner->speed;
	this->animation = this->animations[22];
	this->blend = this->animations[6];
	this->frame_blend = this->frame_animation = this->frame_walk;
	speed = speed * 1.44f;
	if (speed > 1.0f) {
		speed = 1.0f;
	}
	float difference = speed - this->walkBlend;
	if (FAbs(difference) < 0.1f * g_step) {
		this->walkBlend = speed;
	} else {
		if (difference > 0.0f) {
			this->walkBlend = this->walkBlend + 0.1f * g_step;
		} else {
			this->walkBlend = this->walkBlend - 0.1f * g_step;
		}
	}
	this->weight_blend = this->walkBlend;
	AdvanceMotionFrame(this->animations[22], &this->frame_walk, 0.6f * g_step, FALSE);
}

// Address: 0x000D9A10
// Picks the overlay for the direction the owner is turning in
void CFireKaijin::SetTurnOverlay() {
	int turn = g_missionGeometry->AngleDifference(this->angle, this->owner->angles.y);
	if (turn != 0) {
		if (turn >= 0) {
			this->overlay1 = this->animations[15];
		} else {
			this->overlay1 = this->animations[14];
		}
		this->frame_overlay1 = this->frame_walk;
		AdvanceMotionFrame(this->overlay1, &this->frame_walk, 0.5f * g_step, FALSE);
		return;
	}
	this->overlay1 = NULL;
}

// Address: 0x000D9A90
// Stands (file animation 16) and fades the blend out. Goes to state 1 when the owner moves.
void CFireKaijin::PlayStand() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		PoseTreeAtTime(this->models[0]->meshes, (Motion *)this->pose3, 0, (Motion *)this->pose1, 0.0f);
		this->animation = this->animations[16];
		this->blendLeft = 0.8f;
		this->weight_blend = 0.8f;
		this->frame_animation = 0;
		this->frame_blend = 0;
		this->blend = (Motion *)this->pose3;
		this->animationPhase++;
		return;
	}
	if (this->blendLeft <= 0.0f) {
		this->blend = NULL;
		AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, FALSE);
	} else {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weight_blend = this->blendLeft;
	}
	// a defect: a move along x or z alone gives 0
	if ((this->owner->position.x - this->lastOwnerPosition.x) * (this->owner->position.z - this->lastOwnerPosition.z) != 0.0f) {
		this->animationState = ANIMATION_WALK;
	}
}

// Address: 0x000D9BA0
// Walks (file animation 22), blended in from the previous pose. Goes back to state 0 when the owner stops.
void CFireKaijin::PlayWalk() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		PoseTreeAtTime(this->models[0]->meshes, (Motion *)this->pose3, 0, (Motion *)this->pose1, 0.0f);
		this->animation = this->animations[22];
		AdvanceMotionFrame(this->animation, &this->frame_walk, 0.5f * g_step, FALSE);
		this->frame_animation = this->frame_walk;
		this->blendLeft = 0.8f;
		this->weight_blend = 0.8f;
		this->frame_blend = 0;
		this->walkBlend = 0;
		this->blend = (Motion *)this->pose3;
		this->animationPhase++;
		return;
	}
	if (this->owner->speed == 0.0f) {
		this->animationState = ANIMATION_STAND;
		return;
	}
	if (this->blendLeft > 0.0f) {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weight_blend = this->blendLeft;
		this->walkBlend = 0;
		AdvanceMotionFrame(this->animation, &this->frame_walk, 0.35f * g_step, FALSE);
		return;
	}
	this->UpdateWalk();
}

// Address: 0x000D9CD0
// Plays file animation 7 once, with an overlay for the turn angle (10 if negative, 13 if positive)
void CFireKaijin::PlayRaise() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[7];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		int pitch = this->aimPitch;
		if (pitch < 0) {
			this->overlay2 = this->animations[10];
			pitch = -pitch;
			float pitchFrame = (float)pitch * 0.00012207031f;
			this->frame_overlay2 = pitchFrame;
			if (pitchFrame > 1.0f) {
				this->frame_overlay2 = 1.0f;
			}
		} else if (pitch > 0) {
			this->overlay2 = this->animations[13];
			float pitchFrame = (float)pitch * 6.1035156e-05f;
			this->frame_overlay2 = pitchFrame;
			if (pitchFrame > 1.0f) {
				this->frame_overlay2 = 1.0f;
			}
		}
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = eANIMATIONPHASE_OVER;
	}
	this->SetTurnOverlay();
}

// Address: 0x000D9DA0
// Like state 2, but loops file animation 8
void CFireKaijin::PlaySpray() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[8];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		int pitch = this->aimPitch;
		if (pitch < 0) {
			this->overlay2 = this->animations[10];
			pitch = -pitch;
			float pitchFrame = (float)pitch * 0.00012207031f;
			this->frame_overlay2 = pitchFrame;
			if (pitchFrame > 1.0f) {
				this->frame_overlay2 = 1.0f;
			}
		} else if (pitch > 0) {
			this->overlay2 = this->animations[13];
			float pitchFrame = (float)pitch * 6.1035156e-05f;
			this->frame_overlay2 = pitchFrame;
			if (pitchFrame > 1.0f) {
				this->frame_overlay2 = 1.0f;
			}
		}
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, FALSE);
	this->SetTurnOverlay();
}

// Address: 0x000D9E60
void CFireKaijin::PlayLower() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[9];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = eANIMATIONPHASE_OVER;
	}
	this->SetTurnOverlay();
}

// Address: 0x000D9ED0
void CFireKaijin::PlayGetUpLeft() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[5];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_STAND;
	}
}

// Address: 0x000D9F30
void CFireKaijin::PlayGetUpRight() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[4];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_STAND;
	}
}

// Address: 0x000D9F90
void CFireKaijin::PlayFlyRight() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[18];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D9FF0
void CFireKaijin::PlayLandRight() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[19];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_GET_UP_RIGHT;
	}
}

// Address: 0x000DA050
void CFireKaijin::PlayFlyLeft() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[20];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DA0B0
void CFireKaijin::PlayLandLeft() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[21];
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_GET_UP_LEFT;
	}
}

// Address: 0x000DA110
// Replaces the current animation through g_fireKaijinTaggedAnimations, plays that once and goes to state 12
void CFireKaijin::PlayTagged() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		for (UINT i = 0; i < 0x17; i++) {
			if (this->animation == this->animations[i]) {
				this->animation = this->animations[g_fireKaijinTaggedAnimations[i]];
				break;
			}
		}
		this->frame_animation = 0;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_HOLD_LAST_FRAME;
	}
}

// Address: 0x000DA1A0
// Holds the last frame
void CFireKaijin::HoldLastFrame() {
	if (this->animationPhase == eANIMATIONPHASE_START) {
		int frames = this->animation->frames;
		this->animationPhase = eANIMATIONPHASE_PLAYS;
		this->frame_animation = (float)frames - 1.0f;
	}
}
