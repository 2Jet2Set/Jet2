/* JSRF Decompilation: JSRF/AnimationMachine.cpp
Object 0x000D0A80-0x000D143F: the animation state machine AnimationMachine and
its 21 state functions.

Evidence for the edges. The previous object (CFlickerEffect) ends with its
scalar deleting destructor at 0x000D0A7D. 0x000D0A80 runs the state function
that g_stateHandlers lists for the current state (the table is the first data of
this object, 0x00216730, right after the sphere data of the previous one) and
nothing refers to it; the 21 states follow at 0x000D0BA0 ... 0x000D13E0.
No function here has an exception handler, no vtable is
stored, so the class has no constructor in this object. The function at
0x000D1440 is the callback that the factory 0x000D39C0 of the class with
vtable 0x001CE450 hands to its owner, so the object of that class starts
there (CTrailWalker).
*/

#include "AnimationMachine.hpp"
#include "KeyframeAnimation.hpp"

typedef void (AnimationMachine::*AnimationMachineState)();

// The state functions by state number
// Address: 0x00216730
static AnimationMachineState g_stateHandlers[21] = {
	&AnimationMachine::State0,
	&AnimationMachine::State1,
	&AnimationMachine::State2,
	&AnimationMachine::State3,
	&AnimationMachine::State4,
	&AnimationMachine::State5,
	&AnimationMachine::State6,
	&AnimationMachine::State7,
	&AnimationMachine::State8,
	&AnimationMachine::State9,
	&AnimationMachine::State10,
	&AnimationMachine::State11,
	&AnimationMachine::State12,
	&AnimationMachine::State13,
	&AnimationMachine::State14,
	&AnimationMachine::State15,
	&AnimationMachine::State16,
	&AnimationMachine::State17,
	&AnimationMachine::State18,
	&AnimationMachine::State19,
	&AnimationMachine::State20
};

// Address: 0x000D0A80
// Status: matching
// Runs the state function and poses the model: the pose of the current
// animation, the blend with a second one and the overlay.
void AnimationMachine::PoseModel() {
	if (!(this->owner->flags & 0x120)) {
		int state = this->state;
		if (state != this->previous) {
			this->phase = 0;
			this->previous = state;
			this->blendFrame = 0.0f;
			this->frame = 0.0f;
			this->blend = NULL;
			this->overlay = NULL;
			this->second = 1;
			this->blendWeight = 0.0f;
		}
		(this->*g_stateHandlers[state])();
		void * pose = this->second ? this->pose2 : this->pose1;
		if (this->blend != NULL) {
			PoseTreeBlend(this->file->models[2], (Motion *)pose, 0, this->animation, this->frame, (Motion *)this->blend, this->blendFrame, this->blendWeight);
		} else {
			PoseTreeAtTime(this->file->models[2], (Motion *)pose, 0, this->animation, this->frame);
		}
		if (this->overlay != NULL) {
			PoseTree(this->file->models[2], (Motion *)pose, 0, (Motion *)pose, 0, (Motion *)this->overlay, this->overlayFrame);
		}
		if (this->second) {
			PoseTreeBlend(this->file->models[2], this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, 0.25f);
		}
	}
}

// Address: 0x000D0BA0
// Status: matching
void AnimationMachine::State0() {
	if (this->phase == 0) {
		if (this->owner->flags & 0x2000000) {
			this->animation = this->animations[1];
			this->moveSpeed = this->file->runSpeed_MAYBE;
		} else {
			this->animation = this->animations[0];
			this->moveSpeed = this->file->walkSpeed_MAYBE;
		}
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D0C10
// Status: matching
void AnimationMachine::State1() {
	float dist = DistanceXZ(&this->owner->position.x, &this->target.x);
	if (this->phase == 0) {
		if (this->owner->flags & 0x2000000) {
			this->moveSpeed = this->file->runSpeed_MAYBE;
		} else {
			this->moveSpeed = this->file->walkSpeed_MAYBE;
		}
		this->frame = 0.0f;
		this->approachFrame = 0.0f;
		this->phase = 1;
	}
	if (dist == 0.0f) {
		if (this->owner->flags & 0x2000000) {
			this->animation = this->animations[1];
		} else {
			this->animation = this->animations[0];
		}
		this->blend = NULL;
		addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
		return;
	}
	if (this->owner->flags & 0x2000000) {
		this->animation = this->animations[5];
		this->blend = this->animations[4];
	} else {
		this->animation = this->animations[3];
		this->blend = this->animations[2];
	}
	addModOrClamp(this->animation, &this->approachFrame, 0.5f, FALSE);
	this->frame = this->blendFrame = this->approachFrame;
	if (dist < 0.9259259f) {
		this->blendWeight = 1.0f - dist * 1.08f;
	} else {
		this->blend = NULL;
	}
}

// Address: 0x000D0D40
// Status: matching
void AnimationMachine::State2() {
	if (this->phase == 0) {
		this->animation = this->animations[6];
		this->moveSpeed = this->file->jumpSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0DA0
// Status: matching
void AnimationMachine::State3() {
	if (this->phase == 0) {
		this->animation = this->animations[11];
		this->moveSpeed = this->file->walkSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0E00
// Status: matching
void AnimationMachine::State4() {
	if (this->phase == 0) {
		this->animation = this->animations[12];
		this->moveSpeed = this->file->slideSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0E60
// Status: matching
void AnimationMachine::State5() {
	if (this->phase == 0) {
		this->animation = this->animations[13];
		this->moveSpeed = this->file->slideSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D0EB0
// Status: matching
void AnimationMachine::State6() {
	if (this->phase == 0) {
		this->animation = this->animations[14];
		this->moveSpeed = this->file->walkSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0F10
// Status: matching
void AnimationMachine::State7() {
	if (this->phase == 0) {
		this->animation = this->animations[7];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0F70
// Status: matching
void AnimationMachine::State8() {
	if (this->phase == 0) {
		this->animation = this->animations[8];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D0FD0
// Status: matching
void AnimationMachine::State9() {
	if (this->phase == 0) {
		this->animation = this->animations[9];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D1020
// Status: matching
void AnimationMachine::State10() {
	if (this->phase == 0) {
		this->animation = this->animations[10];
		this->moveSpeed = this->file->walkSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D1080
// Status: matching
void AnimationMachine::State11() {
	if (this->phase == 0) {
		this->animation = this->animations[15];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->state = 0;
	}
}

// Address: 0x000D10E0
// Status: matching
void AnimationMachine::State12() {
	if (this->phase == 0) {
		this->animation = this->animations[16];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->state = 0;
	}
}

// Address: 0x000D1140
// Status: matching
void AnimationMachine::State13() {
	if (this->phase == 0) {
		this->animation = this->animations[19];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D11A0
// Status: matching
void AnimationMachine::State14() {
	if (this->phase == 0) {
		this->animation = this->animations[20];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D1200
// Status: matching
void AnimationMachine::State15() {
	if (this->phase == 0) {
		this->animation = this->animations[17];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D1260
// Status: matching
void AnimationMachine::State16() {
	if (this->phase == 0) {
		this->animation = this->animations[18];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D12C0
// Status: matching
void AnimationMachine::State17() {
	if (this->phase == 0) {
		this->animation = this->animations[23];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D1320
// Status: matching
void AnimationMachine::State18() {
	if (this->phase == 0) {
		this->animation = this->animations[24];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D1380
// Status: matching
void AnimationMachine::State19() {
	if (this->phase == 0) {
		this->animation = this->animations[21];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D13E0
// Status: matching
void AnimationMachine::State20() {
	if (this->phase == 0) {
		this->animation = this->animations[22];
		this->moveSpeed = this->file->runSpeed_MAYBE;
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x00216788
float g_tagMark_MAYBE[42] = {
	-30.0f, -39.999996f, -30.0f, 30.0f, -39.999996f, -30.0f,
	30.0f, -39.999996f, 30.0f, -30.0f, -39.999996f, 30.0f,
	30.0f, -39.999996f, -30.0f, -30.0f, 40.000004f, -30.0f,
	-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f,
	1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
	0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 27.02425f, 0.018336f, 0.0f, 17.02425f, 0.018336f
};
