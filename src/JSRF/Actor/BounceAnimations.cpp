#include <string.h>
#include "CBounceMachine.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x00217AB8
// Indexed by animationNumber
BounceMachineState g_bounceAnimations[28] = {
	&CBounceMachine::Stand, &CBounceMachine::Walk, &CBounceMachine::Animation2, &CBounceMachine::Animation3,
	&CBounceMachine::Animation4, &CBounceMachine::Animation5, &CBounceMachine::Animation6, &CBounceMachine::Idle,
	&CBounceMachine::Animation8, &CBounceMachine::Animation9, &CBounceMachine::Animation10, &CBounceMachine::Animation11,
	&CBounceMachine::Animation12, &CBounceMachine::Animation13, &CBounceMachine::Animation14, &CBounceMachine::Animation15,
	&CBounceMachine::Animation16, &CBounceMachine::Animation17, &CBounceMachine::Animation18, &CBounceMachine::Animation19,
	&CBounceMachine::Animation20, &CBounceMachine::Animation21, &CBounceMachine::Animation22, &CBounceMachine::HoldLastFrame,
	&CBounceMachine::Animation24, &CBounceMachine::Animation25, &CBounceMachine::Animation26, &CBounceMachine::Animation27
};

// Address: 0x00217B28
// What animation 22 plays instead of each of the file's first 33 animations
static int g_animationSubstitutes[33] = {
	0, 1, 27, 27, 27, 27, 27, 0, 1, 27, 0, 27, 1, 27, 27, 27,
	27, 27, 27, 27, 27, 27, 27, 0, 0, 27, 1, 1, 27, 27, 1, 27, 1
};

// Address: 0x000DF1F0
// State 0
void CPlayerPoint_MAYBE::FadeIn() {
	this->scale = this->scale + (1.0f / 30.0f) * g_step;
	if (this->scale >= 1.0f) {
		this->scale = 1.0f;
		this->state = 1;
	}
}

// Address: 0x000DF220
// State 1: moves to 13 above the player at 1.3889 per frame
void CPlayerPoint_MAYBE::MoveToPlayer() {
	D3DVECTOR target = g_missionPlayer->playerPosition;
	target.y = target.y + 13.0f;
	D3DVECTOR step;
	vDiff(&step, &target, &this->heading);
	if (vNormalizedEx(&step, &step) > 1.388888836f * g_step) {
		vAddProd(&this->heading, &step, 1.388888836f * g_step);
	} else {
		this->heading = target;
		this->state = 2;
	}
}

// Address: 0x000DF2C0
// State 2
void CPlayerPoint_MAYBE::StayAtPlayer() {
	this->heading = g_missionPlayer->playerPosition;
}

// Address: 0x000DF2E0
// Last state: fades out and deletes itself
void CPlayerPoint_MAYBE::FadeOut() {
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
void CBounceMachine::UpdateAnimation() {
	if (!(this->owner->flags & 0x100)) {
		int animation = this->animationNumber;
		if (animation != this->lastAnimation) {
			this->animPhase = 0;
			this->lastAnimation = animation;
			this->frameBlend = 0.0f;
			this->frame = 0.0f;
			this->blend = NULL;
			this->overlay = NULL;
		}
		(this->*g_bounceAnimations[animation])();
		if (this->blend != NULL) {
			PoseTreeBlend(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame, this->blend, this->frameBlend, this->weightBlend);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->pose2, 0, this->animation, this->frame);
		}
		if (this->overlay != NULL) {
			PoseTree(this->models[0]->meshes, this->pose2, 0, this->pose2, 0, this->overlay, this->weightOverlay);
		}
		PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, TickApproach(0.25f));
	}
}

// Address: 0x000DF450
// Animation 0: stands (file animation 19) and fades the blend out. Goes to animation 1 when the owner moves.
void CBounceMachine::Stand() {
	if (this->animPhase == 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->pose3, 0, this->pose1, 0.0f);
		this->animation = this->file->entries[19];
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
		addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	} else {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weightBlend = this->blendLeft;
	}
	if ((this->owner->position.x - this->previous.x) * (this->owner->position.z - this->previous.z) != 0.0f) {
		this->animationNumber = 1;
	}
}

// Address: 0x000DF570
// Animation 1: walks (file animation 32, with 12 blended in by speed). Goes back to standing when the owner stops.
void CBounceMachine::Walk() {
	if (this->animPhase == 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->pose3, 0, this->pose1, 0.0f);
		this->animation = this->file->entries[32];
		addModOrClamp(this->animation, &this->walkFrame, 0.5f * g_step, FALSE);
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
		this->animationNumber = 0;
		return;
	}
	if (this->blendLeft > 0.0f) {
		this->blendLeft = this->blendLeft - 0.2f * g_step;
		if (this->blendLeft < 0.0f) {
			this->blendLeft = 0.0f;
		}
		this->weightBlend = this->blendLeft;
		this->walkBlend = 0.0f;
		addModOrClamp(this->animation, &this->walkFrame, 0.35f * g_step, FALSE);
		return;
	}
	this->animation = this->file->entries[32];
	this->blend = this->file->entries[12];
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
	addModOrClamp(this->animation, &this->walkFrame, (this->weightBlend * 0.3f + 0.7f) * 0.5f * g_step, FALSE);
}

// Address: 0x000DF7A0
void CBounceMachine::Animation6() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[4];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 7;
	}
}

// Address: 0x000DF800
// Animation 7: loops file animation 19, with a one in ten chance of animation 8 after each loop
void CBounceMachine::Idle() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[19];
		this->frame = 0.0f;
		this->weightOverlay = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		if (g_missionPlayer->random->get() < 0.1f) {
			this->animationNumber = 8;
			return;
		}
		this->frame = 0.0f;
	}
}

// Address: 0x000DF890
void CBounceMachine::Animation8() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[20];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 7;
	}
}

// Address: 0x000DF8F0
void CBounceMachine::Animation9() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[24];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DF950
void CBounceMachine::Animation10() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[25];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DF9B0
void CBounceMachine::Animation11() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[26];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFA10
void CBounceMachine::Animation12() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[7];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 0;
	}
}

// Address: 0x000DFA70
void CBounceMachine::Animation13() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[21];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFAD0
void CBounceMachine::Animation14() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[22];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFB30
void CBounceMachine::Animation15() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[23];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFB90
void CBounceMachine::Animation16() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[6];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 0;
	}
}

// Address: 0x000DFBF0
void CBounceMachine::Animation17() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[28];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFC50
void CBounceMachine::Animation18() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[29];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFCB0
void CBounceMachine::Animation19() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[30];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFD10
void CBounceMachine::Animation20() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[31];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animPhase = 2;
	}
}

// Address: 0x000DFD70
void CBounceMachine::Animation21() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[21];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 0x10;
	}
}

// Address: 0x000DFDD0
// Finds the current animation in the file, plays its entry from g_animationSubstitutes once and goes to animation 23
void CBounceMachine::Animation22() {
	if (this->animPhase == 0) {
		for (UINT i = 0; i < 0x21; i++) {
			if (this->animation == this->file->entries[i]) {
				this->animation = this->file->entries[g_animationSubstitutes[i]];
				break;
			}
		}
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->animationNumber = 0x17;
	}
}

// Address: 0x000DFE60
// Animation 23
void CBounceMachine::HoldLastFrame() {
	if (this->animPhase == 0) {
		this->frame = this->animation->frames - 1.0f;
		this->animPhase = 1;
	}
}

// Address: 0x000DFEA0
// Plays file animation 10, then goes to animation 25 in phase 2
void CBounceMachine::Animation24() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[10];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (this->animPhase == 2) {
		this->animationNumber = 0x19;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000DFF00
void CBounceMachine::Animation25() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[11];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE);
}

// Address: 0x000DFF50
// Plays file animation 8, then goes to animation 27 in phase 2
void CBounceMachine::Animation26() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[8];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	if (this->animPhase == 2) {
		this->animationNumber = 0x1B;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000DFFB0
void CBounceMachine::Animation27() {
	if (this->animPhase == 0) {
		this->animation = this->file->entries[9];
		this->frame = 0.0f;
		this->animPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE);
}

// Address: 0x000E0000
// Walk of animations 3 to 5: file animation 32 with 12 blended in by speed
void CBounceMachine::WalkBlended() {
	float speed = this->owner->speed;
	this->animation = this->file->entries[32];
	this->blend = this->file->entries[12];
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
	addModOrClamp(this->file->entries[32], &this->walkFrame, 0.5f * g_step, FALSE);
}

// Address: 0x000E00F0
// Stands (file animation 19) or walks, with overlay 14 on top
void CBounceMachine::Animation3() {
	if (this->animPhase == 0) {
		this->overlay = this->file->entries[14];
		this->weightOverlay = -1.0f;
		this->animPhase = 1;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->file->entries[32];
		this->blend = this->file->entries[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->WalkBlended();
	} else {
		this->animation = this->file->entries[19];
		this->blend = NULL;
		addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	addModOrClamp(this->overlay, &this->weightOverlay, 0.5f * g_step, TRUE);
}

// Address: 0x000E01C0
// Like animation 3 with overlay 16. When standing, the owner's turn picks between file animations 19 and 32.
void CBounceMachine::Animation4() {
	if (this->animPhase == 0) {
		this->overlay = this->file->entries[16];
		this->weightOverlay = -1.0f;
		this->animPhase = 1;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->file->entries[32];
		this->blend = this->file->entries[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->WalkBlended();
	} else {
		if (g_missionGeometry->AngleDifference(this->owner->angles.y, this->angle) < 0xB6) {
			this->animation = this->file->entries[19];
		} else {
			this->animation = this->file->entries[32];
		}
		this->blend = NULL;
		addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	addModOrClamp(this->overlay, &this->weightOverlay, 0.5f * g_step, TRUE);
}

// Address: 0x000E02C0
// Like animation 3 with overlay 18. Goes back to state 1 when the overlay ends.
void CBounceMachine::Animation5() {
	if (this->animPhase == 0) {
		this->overlay = this->file->entries[18];
		this->weightOverlay = -1.0f;
		this->animPhase = 1;
	}
	if (this->owner->speed != 0.0f) {
		this->animation = this->file->entries[32];
		this->blend = this->file->entries[12];
		this->frame = this->frameBlend = this->walkFrame;
		this->WalkBlended();
	} else {
		this->animation = this->file->entries[19];
		this->blend = NULL;
		addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	}
	if (addModOrClamp(this->overlay, &this->weightOverlay, 0.5f * g_step, TRUE)) {
		this->animationNumber = 1;
	}
}

// Address: 0x00217BAC
DWORD g_defaultAnimation_MAYBE[1] = {
	0x1b
};
