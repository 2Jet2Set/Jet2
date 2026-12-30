#include <string.h>
#include "CHeli.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x000E19A0
// Blends in the point's animation (or the rest pose), layers the throw on top and turns the head by the angle at 0x98
void CHeli::PlayAnimation() {
	if (!(this->owner->flags & eOBJECTFLAG_HIDDEN)) {
		float * frame = &this->restFrame;
		if (this->pointAnimation == NULL) {
			PoseTreeAtTime(this->models[0]->meshes, this->blend, 0, this->animations[0], *frame);
		} else {
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->pointAnimation, this->animationFrame, this->animations[0], *frame);
		}
		AdvanceMotionFrame(this->animations[0], frame, 0.5f * g_step, FALSE);
		if (this->owner->flags & FLAG_SHOOTS) {
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->blend, 0, this->animations[1], this->fireFrame);
			AdvanceMotionFrame(this->animations[1], &this->fireFrame, 0.5f * g_step, FALSE);
		}
		int hold = this->gunPitch;
		if (hold > 0) {
			float pitchFrame = (float)hold * 0.0001220703125f;
			if (pitchFrame > 1.0f) {
				pitchFrame = 1.0f;
			}
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->blend, 0, this->animations[2], pitchFrame);
		}
	}
}
