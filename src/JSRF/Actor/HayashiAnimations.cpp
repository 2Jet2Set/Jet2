#include <string.h>
#include "CHayashi.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x00217AB8
// Indexed by animationState
HayashiState g_hayashiAnimations[28] = {
	&CHayashi::PlayStand, &CHayashi::PlayWalk, &CHayashi::PlayNothing, &CHayashi::PlayAim,
	&CHayashi::PlayShoot, &CHayashi::PlayLower, &CHayashi::PlayNotice, &CHayashi::PlayIdle,
	&CHayashi::PlayLookAround, &CHayashi::PlayFlyForwardSoft, &CHayashi::PlayFlyForwardHard, &CHayashi::PlayLandForward,
	&CHayashi::PlayGetUpForward, &CHayashi::PlayFlyBackwardSoft, &CHayashi::PlayFlyBackwardHard, &CHayashi::PlayLandBackward,
	&CHayashi::PlayGetUpBackward, &CHayashi::PlayFlyRight, &CHayashi::PlayLandRight, &CHayashi::PlayFlyLeft,
	&CHayashi::PlayLandLeft, &CHayashi::PlayKnockedBack, &CHayashi::PlayTagged, &CHayashi::HoldLastFrame,
	&CHayashi::PlayFallForward, &CHayashi::PlayFallForwardLanding, &CHayashi::PlayFallBackward, &CHayashi::PlayFallBackwardLanding
};

// Address: 0x00217B28
// What animation 22 plays instead of each of the file's first 33 animations
static int g_hayashiTaggedAnimations[34] = {
	0, 1, 27, 27, 27, 27, 27, 0, 1, 27, 0, 27, 1, 27, 27, 27, 27, 27, 27, 27,
	27, 27, 27, 0, 0, 27, 1, 1, 27, 27, 1, 27, 1, 27
};

// Address: 0x000DF1F0
// State 0
void CPlayerPoint::FadeIn() {
	this->scale = this->scale + (1.0f / 30.0f) * g_step;
	if (this->scale >= 1.0f) {
		this->scale = 1.0f;
		this->state = STATE_MOVE_TO_PLAYER;
	}
}

// Address: 0x000DF220
// State 1: moves to 13 above the player at 1.3889 per frame
void CPlayerPoint::MoveToPlayer() {
	D3DVECTOR target = g_missionPlayer->playerPosition;
	target.y = target.y + 13.0f;
	D3DVECTOR step;
	vDiff(&step, &target, &this->position);
	if (vNormalizedEx(&step, &step) > 1.388888836f * g_step) {
		vAddProd(&this->position, &step, 1.388888836f * g_step);
	} else {
		this->position = target;
		this->state = STATE_STAY_AT_PLAYER;
	}
}

// Address: 0x000DF2C0
// State 2
void CPlayerPoint::StayAtPlayer() {
	this->position = g_missionPlayer->playerPosition;
}

// Address: 0x000DF2E0
// Last state: fades out and deletes itself
void CPlayerPoint::FadeOut() {
	this->scale = this->scale - (1.0f / 30.0f) * g_step;
	if (this->scale <= 0.0f) {
		this->scale = 0.0f;
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000DF320
// Runs the animation state and sets the poses. The animation, blended with a second one and an overlay, goes into
// pose2, which is blended into pose1.
void CHayashi::UpdateAnimation() {
	if (!(this->owner->flags & eOBJECTFLAG_HIDDEN)) {
		int animation = this->animationState;
		if (animation != this->lastAnimation) {
			this->animPhase = eANIMATIONPHASE_START;
			this->lastAnimation = animation;
			this->frameBlend = 0.0f;
			this->frame = 0.0f;
			this->blend = NULL;
			this->overlay = NULL;
		}
		(this->*g_hayashiAnimations[animation])();
		if (this->blend != NULL) {
			PoseTreeBlend(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame, this->blend, this->frameBlend, this->weightBlend);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame);
		}
		if (this->overlay != NULL) {
			PoseTreeOverlaid(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay, this->frameOverlay);
		}
		PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, TickApproach(0.25f));
	}
}

// Address: 0x000DF450
// Animation 0: stands (file animation 19) and fades the blend out. Goes to animation 1 when the owner moves.
void CHayashi::PlayStand() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		PoseTreeAtTime(this->models[0]->meshes, this->pose3, 0, this->pose1, 0.0f);
		this->animation = this->animations[19];
		this->blendLeft = 0.8f;
		this->weightBlend = 0.8f;
		this->frame = 0.0f;
		this->frameBlend = 0.0f;
		this->blend = this->pose3;
		this->animPhase++;
		return;
	}
	if (this->blendLeft <= 0.0f) {
		this->blend = NULL;
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	} else {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weightBlend = this->blendLeft;
	}
	// a defect: a move along x or z alone gives 0
	if ((this->owner->position.x - this->previous.x) * (this->owner->position.z - this->previous.z) != 0.0f) {
		this->animationState = ANIMATION_WALK;
	}
}

// Address: 0x000DF570
// Animation 1: walks (file animation 32, with 12 blended in by speed). Goes back to standing when the owner stops.
void CHayashi::PlayWalk() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		PoseTreeAtTime(this->models[0]->meshes, this->pose3, 0, this->pose1, 0.0f);
		this->animation = this->animations[32];
		AdvanceMotionFrame(this->animation, &this->walkFrame, 0.5f * g_step, FALSE);
		this->frame = this->walkFrame;
		this->blendLeft = 0.8f;
		this->weightBlend = 0.8f;
		this->frameBlend = 0.0f;
		this->walkBlend = 0.0f;
		this->blend = this->pose3;
		this->animPhase++;
		return;
	}
	float speed = this->owner->speed;
	if (speed == 0.0f) {
		this->animationState = ANIMATION_STAND;
		return;
	}
	if (this->blendLeft > 0.0f) {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weightBlend = this->blendLeft;
		this->walkBlend = 0.0f;
		AdvanceMotionFrame(this->animation, &this->walkFrame, 0.35f * g_step, FALSE);
		return;
	}
	this->animation = this->animations[32];
	this->blend = this->animations[12];
	this->frameBlend = this->frame = this->walkFrame;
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
	this->weightBlend = this->walkBlend;
	AdvanceMotionFrame(this->animation, &this->walkFrame, (this->weightBlend * 0.3f + 0.7f) * 0.5f * g_step, FALSE);
}

// Address: 0x000DF7A0
void CHayashi::PlayNotice() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[4];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_IDLE;
	}
}

// Address: 0x000DF800
// Animation 7: loops file animation 19, with a one in ten chance of animation 8 after each loop
void CHayashi::PlayIdle() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[19];
		this->frame = 0.0f;
		this->frameOverlay = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		if (g_missionPlayer->random->get() < 0.1f) {
			this->animationState = ANIMATION_LOOK_AROUND;
			return;
		}
		this->frame = 0.0f;
	}
}

// Address: 0x000DF890
void CHayashi::PlayLookAround() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[20];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_IDLE;
	}
}

// Address: 0x000DF8F0
void CHayashi::PlayFlyForwardSoft() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[24];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DF950
void CHayashi::PlayFlyForwardHard() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[25];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DF9B0
void CHayashi::PlayLandForward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[26];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFA10
void CHayashi::PlayGetUpForward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[7];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_STAND;
	}
}

// Address: 0x000DFA70
void CHayashi::PlayFlyBackwardSoft() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[21];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFAD0
void CHayashi::PlayFlyBackwardHard() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[22];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFB30
void CHayashi::PlayLandBackward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[23];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFB90
void CHayashi::PlayGetUpBackward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[6];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_STAND;
	}
}

// Address: 0x000DFBF0
void CHayashi::PlayFlyRight() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[28];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFC50
void CHayashi::PlayLandRight() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[29];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFCB0
void CHayashi::PlayFlyLeft() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[30];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFD10
void CHayashi::PlayLandLeft() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[31];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000DFD70
void CHayashi::PlayKnockedBack() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[21];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_GET_UP_BACKWARD;
	}
}

// Address: 0x000DFDD0
// Finds the current animation in the file, plays its entry from g_hayashiTaggedAnimations once and goes to animation 23
void CHayashi::PlayTagged() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		for (UINT i = 0; i < 0x21; i++) {
			if (this->animation == this->animations[i]) {
				this->animation = this->animations[g_hayashiTaggedAnimations[i]];
				break;
			}
		}
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_HOLD_LAST_FRAME;
	}
}

// Address: 0x000DFE60
// Animation 23
void CHayashi::HoldLastFrame() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->frame = this->animation->frames - 1.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
	}
}

// Address: 0x000DFEA0
// Plays file animation 10, then goes to animation 25 in phase 2
void CHayashi::PlayFallForward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[10];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->animationState = ANIMATION_FALL_FORWARD_LANDING;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000DFF00
void CHayashi::PlayFallForwardLanding() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[11];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE);
}

// Address: 0x000DFF50
// Plays file animation 8, then goes to animation 27 in phase 2
void CHayashi::PlayFallBackward() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[8];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->animationState = ANIMATION_FALL_BACKWARD_LANDING;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000DFFB0
void CHayashi::PlayFallBackwardLanding() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->animation = this->animations[9];
		this->frame = 0.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE);
}

// Address: 0x000E0000
// Walk of animations 3 to 5: file animation 32 with 12 blended in by speed
void CHayashi::UpdateWalk() {
	float speed = this->owner->speed;
	this->animation = this->animations[32];
	this->blend = this->animations[12];
	this->frameBlend = this->frame = this->walkFrame;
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
	this->weightBlend = this->walkBlend;
	AdvanceMotionFrame(this->animations[32], &this->walkFrame, 0.5f * g_step, FALSE);
}

// Address: 0x000E00F0
// Stands (file animation 19) or walks, with overlay 14 on top
void CHayashi::PlayAim() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->overlay = this->animations[14];
		this->frameOverlay = -1.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->animations[32];
		this->blend = this->animations[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->UpdateWalk();
	} else {
		this->animation = this->animations[19];
		this->blend = NULL;
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	AdvanceMotionFrame(this->overlay, &this->frameOverlay, 0.5f * g_step, TRUE);
}

// Address: 0x000E01C0
// Like animation 3 with overlay 16. When standing, the owner's turn picks between file animations 19 and 32.
void CHayashi::PlayShoot() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->overlay = this->animations[16];
		this->frameOverlay = -1.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->animations[32];
		this->blend = this->animations[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->UpdateWalk();
	} else {
		// a defect: a turn to the other side is negative and counts as none
		if (g_missionGeometry->AngleDifference(this->owner->angles.y, this->angle) < 0xB6) {
			this->animation = this->animations[19];
		} else {
			this->animation = this->animations[32];
		}
		this->blend = NULL;
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	AdvanceMotionFrame(this->overlay, &this->frameOverlay, 0.5f * g_step, TRUE);
}

// Address: 0x000E02C0
// Like animation 3 with overlay 18. Goes back to state 1 when the overlay ends.
void CHayashi::PlayLower() {
	if (this->animPhase == eANIMATIONPHASE_START) {
		this->overlay = this->animations[18];
		this->frameOverlay = -1.0f;
		this->animPhase = eANIMATIONPHASE_PLAYS;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->animations[32];
		this->blend = this->animations[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->UpdateWalk();
	} else {
		this->animation = this->animations[19];
		this->blend = NULL;
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	if (AdvanceMotionFrame(this->overlay, &this->frameOverlay, 0.5f * g_step, TRUE)) {
		this->animationState = ANIMATION_WALK;
	}
}
