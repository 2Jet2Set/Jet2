#include <string.h>
#include "CHeli.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x000E19A0
// Blends in the point's animation (or the rest pose), layers the throw on top and turns the head by the angle at 0x98
void CHeli::PlayAnimation() {
	if (!(this->owner->flags & 0x100)) {
		float * frame = &this->restFrame;
		if (this->pointAnimation == NULL) {
			PoseTreeAtTime(this->models[0]->meshes, this->blend, 0, this->animations->rest, *frame);
		} else {
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->pointAnimation, this->animationFrame, this->animations->rest, *frame);
		}
		AdvanceMotionFrame(this->animations->rest, frame, 0.5f * g_step, FALSE);
		if (this->owner->flags & 0x2000000) {
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->blend, 0, this->animations->fireAnim, this->fireFrame);
			AdvanceMotionFrame(this->animations->fireAnim, &this->fireFrame, 0.5f * g_step, FALSE);
		}
		int hold = this->gunPitch;
		if (hold > 0) {
			float pitchFrame = (float)hold * 0.0001220703125f;
			if (pitchFrame > 1.0f) {
				pitchFrame = 1.0f;
			}
			PoseTreeOverlaid(this->models[0]->meshes, this->blend, 0, this->blend, 0, this->animations->gunPitchAnim, pitchFrame);
		}
	}
}
