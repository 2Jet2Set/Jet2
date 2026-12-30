#include <string.h>
#include <math.h>
#include "CPatcar.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x000E93C0
// CBenz::UpdateAnimations without the state test, plus one more frame counter at 0x100
void CPatcar::BlendAnimations() {
	if (this->owner->flags & eOBJECTFLAG_HIDDEN) {
		return;
	}
	float step = this->owner->speed * 0.16f * g_step;
	AdvanceMotionFrame(this->animations[0], &this->frame, step, FALSE);
	PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[0], this->frame);
	// change per frame (lastSpeed is from the last tick)
	float change = (this->owner->speed - this->lastSpeed) / g_step;
	if (change != 0.0f || this->accelFrame != 1.0f) {
		if (change > 0.11111111f) {
			change = 0.11111111f;
		} else if (change < -0.11111111f) {
			change = -0.11111111f;
		}
		float target = change * 9.0f + 1.0f;
		if (FAbs(target - 1.0f) < 0.1f) {
			target = 1.0f;
		}
		if (this->accelFrame < target) {
			this->accelFrame = this->accelFrame + 0.16666667f * g_step;
			if (this->accelFrame > 2.0f) {
				this->accelFrame = 2.0f;
			}
		} else if (this->accelFrame > target) {
			this->accelFrame = this->accelFrame - 0.16666667f * g_step;
			if (this->accelFrame < 0.0f) {
				this->accelFrame = 0.0f;
			}
		}
		PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[1], this->accelFrame);
	}
	// turn per frame (`turn` holds the last tick's yaw)
	int turn = (int)((float)g_missionGeometry->AngleDifference(this->owner->angles.y, this->lastYaw) / g_step);
	if (turn != 0 || this->turnFrame != 1.0f) {
		int limit = this->params->maxTurn >> 1;
		if (turn > limit || turn < -limit) {
			turn = (turn > limit) ? limit : -limit;
		}
		float ratio = (float)turn / (float)limit + 1.0f;
		float target = ratio;
		if (FAbs(ratio - 1.0f) < 0.1f) {
			target = 1.0f;
		}
		if (this->turnFrame < target) {
			this->turnFrame = this->turnFrame + 0.16666667f * g_step;
			if (this->turnFrame > 2.0f) {
				this->turnFrame = 2.0f;
			}
		} else if (this->turnFrame > target) {
			this->turnFrame = this->turnFrame - 0.16666667f * g_step;
			if (this->turnFrame < 0.0f) {
				this->turnFrame = 0.0f;
			}
		}
		PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[2], this->turnFrame);
		PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[3], ratio);
	}
	AdvanceMotionFrame(this->animations[4], &this->lightFrame, 0.5f * g_step, FALSE);
}
