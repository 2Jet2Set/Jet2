#include <string.h>
#include "CTank.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x000F0690
// Poses the first model: the walk or attack animation, with the head turn, the lean and the second tag's animation on
// top
void CTank::PoseTank() {
	UINT flags = this->owner->flags;
	if (!(flags & eOBJECTFLAG_HIDDEN)) {
		// a defect: eOBJECTFLAG_TAGGABLE is always set too, so this is never true
		if (flags == FLAG_DRIVER_FIGHTS) {
			PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[5], this->walkFrame);
			AdvanceMotionFrame(this->animations[5], &this->walkFrame, 0.5f * g_step, TRUE);
		} else if (this->frames[1] < 0.0f) {
			float step = this->owner->speed * 0.16f * g_step;
			AdvanceMotionFrame(this->animations[0], &this->walkFrame, step, FALSE);
			PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[0], this->walkFrame);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[2], this->frames[1]);
		}
		// a defect: turretYaw counts from the heading of the tank, so it isn't to be compared with it
		if (this->turretYaw != this->owner->angles.y) {
			float yawFrame = (float)this->turretYaw * 3.0517578e-05f + 1.0f;
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animations[3], yawFrame);
		}
		if (this->turretPitch != 0) {
			float pitchFrame;
			if (this->turretPitch < 0) {
				pitchFrame = (float)this->turretPitch * 0.0014471779f + 1.0f;
				if (pitchFrame < 0.0f) {
					pitchFrame = 0.0f;
				}
			} else {
				pitchFrame = (float)this->turretPitch * 0.00036630037f + 1.0f;
				if (pitchFrame > 2.0f) {
					pitchFrame = 2.0f;
				}
			}
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animations[4], pitchFrame);
		}
		if (this->frames[2] >= 0.0f) {
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animations[1], this->frames[2]);
			AdvanceMotionFrame(this->animations[1], &this->frames[2], 0.5f * g_step, TRUE);
		}
	}
}
