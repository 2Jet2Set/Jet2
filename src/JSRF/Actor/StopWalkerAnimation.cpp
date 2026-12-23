/* CStopWalker_MAYBE's animation states */

#include <string.h>
#include "CStopWalker_MAYBE.hpp"
#include "../Core/TickRate.hpp"
#include "../Core/KeyframeAnimation.hpp"


// Address: 0x002173C0
static RouteState g_routeAnimationStates[13] = {
	&CStopWalker_MAYBE::AnimState0, &CStopWalker_MAYBE::AnimState1, &CStopWalker_MAYBE::AnimState2, &CStopWalker_MAYBE::AnimState3,
	&CStopWalker_MAYBE::AnimState4, &CStopWalker_MAYBE::AnimState5, &CStopWalker_MAYBE::AnimState6, &CStopWalker_MAYBE::AnimState7,
	&CStopWalker_MAYBE::AnimState8, &CStopWalker_MAYBE::AnimState9, &CStopWalker_MAYBE::AnimState10, &CStopWalker_MAYBE::AnimState11,
	&CStopWalker_MAYBE::AnimState12
};

// Address: 0x002173F8
// What AnimState11 plays instead of each of the file's animations
static int g_replaceAnimation[23] = {
	0, 1, 0x11, 0x11, 0x11, 0x11, 0x11, 0, 1, 0x11, 0, 0x11,
	1, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11
};

// Address: 0x000D97D0
// Runs the animation state and sets the poses. The animation, blended with a second one and two overlays, goes into
// pose2, which is blended into pose1.
void CStopWalker_MAYBE::UpdateAnimation() {
	int state = this->animationState;
	if (state != this->lastAnimationState) {
		this->animationPhase = 0;
		this->lastAnimationState = state;
		this->frame_blend = 0;
		this->frame_animation = 0;
		this->blend = NULL;
		this->overlay1 = NULL;
		this->overlay2 = NULL;
		this->weight_overlay2 = 0;
	}
	(this->*g_routeAnimationStates[state])();
	if (this->blend != NULL) {
		PoseTreeBlend(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame_animation, this->blend, this->frame_blend, this->weight_blend);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame_animation);
	}
	if (this->overlay1 != NULL) {
		PoseTree(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay1, this->weight_overlay1);
	}
	if (this->overlay2 != NULL) {
		PoseTree(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay2, this->weight_overlay2);
	}
	PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, TickApproach(0.25f));
}

// Address: 0x000D9920
// Advances the walk and blends it in by the owner's speed
void CStopWalker_MAYBE::UpdateWalk() {
	float speed = this->owner->speed;
	this->animation = this->file->entries[22];
	this->blend = this->file->entries[6];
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
	addModOrClamp(this->file->entries[22], &this->frame_walk, 0.6f * g_step, FALSE);
}

// Address: 0x000D9A10
// Picks the overlay for the direction the owner is turning in
void CStopWalker_MAYBE::SetTurnOverlay() {
	int turn = g_missionGeometry->AngleDifference(this->angle, this->owner->angles.y);
	if (turn != 0) {
		if (turn >= 0) {
			this->overlay1 = this->file->entries[15];
		} else {
			this->overlay1 = this->file->entries[14];
		}
		this->weight_overlay1 = this->frame_walk;
		addModOrClamp(this->overlay1, &this->frame_walk, 0.5f * g_step, FALSE);
		return;
	}
	this->overlay1 = NULL;
}

// Address: 0x000D9A90
// Stands (file animation 16) and fades the blend out. Goes to state 1 when the owner moves.
void CStopWalker_MAYBE::AnimState0() {
	if (this->animationPhase == 0) {
		PoseTreeAtTime(this->models[0]->meshes, (Motion *)this->pose3, 0, (Motion *)this->pose1, 0.0f);
		this->animation = this->file->entries[16];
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
		addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, FALSE);
	} else {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weight_blend = this->blendLeft;
	}
	if ((this->owner->position.x - this->lastOwnerPosition.x) * (this->owner->position.z - this->lastOwnerPosition.z) != 0.0f) {
		this->animationState = 1;
	}
}

// Address: 0x000D9BA0
// Walks (file animation 22), blended in from the previous pose. Goes back to state 0 when the owner stops.
void CStopWalker_MAYBE::AnimState1() {
	if (this->animationPhase == 0) {
		PoseTreeAtTime(this->models[0]->meshes, (Motion *)this->pose3, 0, (Motion *)this->pose1, 0.0f);
		this->animation = this->file->entries[22];
		addModOrClamp(this->animation, &this->frame_walk, 0.5f * g_step, FALSE);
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
		this->animationState = 0;
		return;
	}
	if (this->blendLeft > 0.0f) {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weight_blend = this->blendLeft;
		this->walkBlend = 0;
		addModOrClamp(this->animation, &this->frame_walk, 0.35f * g_step, FALSE);
		return;
	}
	this->UpdateWalk();
}

// Address: 0x000D9CD0
// Plays file animation 7 once, with an overlay for the turn angle (10 if negative, 13 if positive)
void CStopWalker_MAYBE::AnimState2() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[7];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = 1;
		int turn = this->turn;
		if (turn < 0) {
			this->overlay2 = this->file->entries[10];
			turn = -turn;
			float weight = (float)turn * 0.00012207031f;
			this->weight_overlay2 = weight;
			if (weight > 1.0f) {
				this->weight_overlay2 = 1.0f;
			}
		} else if (turn > 0) {
			this->overlay2 = this->file->entries[13];
			float weight = (float)turn * 6.1035156e-05f;
			this->weight_overlay2 = weight;
			if (weight > 1.0f) {
				this->weight_overlay2 = 1.0f;
			}
		}
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = 2;
	}
	this->SetTurnOverlay();
}

// Address: 0x000D9DA0
// Like state 2, but loops file animation 8
void CStopWalker_MAYBE::AnimState3() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[8];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = 1;
		int turn = this->turn;
		if (turn < 0) {
			this->overlay2 = this->file->entries[10];
			turn = -turn;
			float weight = (float)turn * 0.00012207031f;
			this->weight_overlay2 = weight;
			if (weight > 1.0f) {
				this->weight_overlay2 = 1.0f;
			}
		} else if (turn > 0) {
			this->overlay2 = this->file->entries[13];
			float weight = (float)turn * 6.1035156e-05f;
			this->weight_overlay2 = weight;
			if (weight > 1.0f) {
				this->weight_overlay2 = 1.0f;
			}
		}
		return;
	}
	addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, FALSE);
	this->SetTurnOverlay();
}

// Address: 0x000D9E60
void CStopWalker_MAYBE::AnimState4() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[9];
		this->frame_animation = 0;
		this->frame_walk = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = 2;
	}
	this->SetTurnOverlay();
}

// Address: 0x000D9ED0
void CStopWalker_MAYBE::AnimState5() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[5];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = 0;
	}
}

// Address: 0x000D9F30
void CStopWalker_MAYBE::AnimState6() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[4];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = 0;
	}
}

// Address: 0x000D9F90
void CStopWalker_MAYBE::AnimState7() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[18];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000D9FF0
void CStopWalker_MAYBE::AnimState8() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[19];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = 6;
	}
}

// Address: 0x000DA050
void CStopWalker_MAYBE::AnimState9() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[20];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000DA0B0
void CStopWalker_MAYBE::AnimState10() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[21];
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = 5;
	}
}

// Address: 0x000DA110
// Replaces the current animation through g_replaceAnimation, plays that once and goes to state 12
void CStopWalker_MAYBE::AnimState11() {
	if (this->animationPhase == 0) {
		for (UINT i = 0; i < 0x17; i++) {
			if (this->animation == this->file->entries[i]) {
				this->animation = this->file->entries[g_replaceAnimation[i]];
				break;
			}
		}
		this->frame_animation = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame_animation, 0.5f * g_step, TRUE)) {
		this->animationState = 12;
	}
}

// Address: 0x000DA1A0
// Holds the last frame
void CStopWalker_MAYBE::AnimState12() {
	if (this->animationPhase == 0) {
		int frames = this->animation->frames;
		this->animationPhase = 1;
		this->frame_animation = (float)frames - 1.0f;
	}
}

// Address: 0x00217454
DWORD g_animationIndex_MAYBE[11] = {
	0, 0, 0x11, 1, 1, 0x11, 0x11, 1, 0x11, 1, 0x11
};
