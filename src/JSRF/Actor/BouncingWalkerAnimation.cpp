#include <string.h>
#include "CBouncingWalker.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

void PoseTreeAdded(struct ProgressMesh * root, struct Motion * dst, int frame, struct Motion * a, float timeA, struct Motion * b, float timeB);
// Address: 0x00216F18
static TagMarkSource g_bouncingTagMark = {
	{ {
		{ -39.370567f, -40.0f, -61.56768f },
		{ 39.370567f, -40.0f, -61.56768f },
		{ 39.370567f, -40.0f, 61.56768f },
		{ -39.370567f, -40.0f, 61.56768f },
		{ 39.370567f, -40.0f, -61.56768f },
		{ -39.370567f, 50.0f, -61.56768f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 22.762514f, 0.0f },
	{ 0.0f, 10.134233f, 0.0f }
};

// Address: 0x00216FC0
TagData g_bouncingTag = {
	{ {
		{ -39.370567f, -40.0f, -61.56768f },
		{ 39.370567f, -40.0f, -61.56768f },
		{ 39.370567f, -40.0f, 61.56768f },
		{ -39.370567f, -40.0f, 61.56768f },
		{ 39.370567f, -40.0f, -61.56768f },
		{ -39.370567f, 50.0f, -61.56768f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 22.762514f, 0.0f },
	{ { &g_bouncingTagMark }, 1 },
	eTAGTYPE_SS, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00217078
WalkerParams g_bouncingParams = {
	0.055555556f, 2.3148148f, 0.027777778f, 100.0f, 300.0f, 700.0f, 10.0f, 0x222, 1.3333334f, 0x10, 100.0f, 0
};

// Address: 0x002170A8
static ColliderSpherePart g_bouncingColliderParts[3] = {
	{ { -10.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 },
	{ { 0.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 },
	{ { 10.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 }
};
// Address: 0x00217114
ColliderSphere g_bouncingCollider = { g_bouncingColliderParts, 3, { 0.0f, 3.0f, -20.0f, 13.0f } };

// Address: 0x0021712C
// Corners of the boxes tested against the stage, above (0x0021712C) and below (0x0021715C) the object
D3DVECTOR g_bouncingBoxTops[4] = {
	{ -6.0f, 5.0f, -18.0f },
	{ 6.0f, 5.0f, -18.0f },
	{ -6.0f, 5.0f, 18.0f },
	{ 6.0f, 5.0f, 18.0f }
};
// Address: 0x0021715C
D3DVECTOR g_bouncingFeet[4] = {
	{ -6.0f, 0.0f, -18.0f },
	{ 6.0f, 0.0f, -18.0f },
	{ -6.0f, 0.0f, 18.0f },
	{ 6.0f, 0.0f, 18.0f }
};

extern PointWalkerState g_bouncingStates[];

// Address: 0x000D79E0
// Plays the walk and turn animations, blended by how fast the object speeds up and turns
void CBouncingWalker::UpdateAnimations() {
	if (this->owner->flags & 0x100) {
		return;
	}
	float step = this->owner->speed * 0.16f * g_step;
	addModOrClamp(this->animations[0], &this->walkFrame, step, FALSE);
	PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[0], this->walkFrame);
	if (this->state == 4) {
		// change per frame (lastSpeed_MAYBE is from the last tick)
		float change = (this->owner->speed - this->lastSpeed_MAYBE) / g_step;
		if (change != 0.0f || this->speedBlend_MAYBE != 1.0f) {
			if (change > 0.11111111f) {
				change = 0.11111111f;
			} else if (change < -0.11111111f) {
				change = -0.11111111f;
			}
			float target = change * 9.0f + 1.0f;
			if (FAbs(target - 1.0f) < 0.1f) {
				target = 1.0f;
			}
			if (this->speedBlend_MAYBE < target) {
				this->speedBlend_MAYBE = this->speedBlend_MAYBE + 0.16666667f * g_step;
				if (this->speedBlend_MAYBE > 2.0f) {
					this->speedBlend_MAYBE = 2.0f;
				}
			} else if (this->speedBlend_MAYBE > target) {
				this->speedBlend_MAYBE = this->speedBlend_MAYBE - 0.16666667f * g_step;
				if (this->speedBlend_MAYBE < 0.0f) {
					this->speedBlend_MAYBE = 0.0f;
				}
			}
			PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[1], this->speedBlend_MAYBE);
		}
	} else {
		this->speedBlend_MAYBE = 1.0f;
	}
	// turn per frame (lastYaw_MAYBE is from the last tick)
	int turn = (int)((float)g_missionGeometry->AngleDifference(this->owner->angles.y, this->lastYaw_MAYBE) / g_step);
	if (turn != 0 || this->turnBlend_MAYBE != 1.0f) {
		int limit = this->params->maxTurn >> 1;
		if (turn > limit || turn < -limit) {
			turn = (turn > limit) ? limit : -limit;
		}
		float ratio = (float)turn / (float)limit + 1.0f;
		float target = ratio;
		if (FAbs(ratio - 1.0f) < 0.1f) {
			target = 1.0f;
		}
		if (this->turnBlend_MAYBE < target) {
			this->turnBlend_MAYBE = this->turnBlend_MAYBE + 0.16666667f * g_step;
			if (this->turnBlend_MAYBE > 2.0f) {
				this->turnBlend_MAYBE = 2.0f;
			}
		} else if (this->turnBlend_MAYBE > target) {
			this->turnBlend_MAYBE = this->turnBlend_MAYBE - 0.16666667f * g_step;
			if (this->turnBlend_MAYBE < 0.0f) {
				this->turnBlend_MAYBE = 0.0f;
			}
		}
		PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[2], this->turnBlend_MAYBE);
		PoseTreeAdded(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[3], ratio);
	}
}

// Address: 0x0021718C
PointWalkerState g_bouncingStates[11] = {
	&CPointWalker::State0,
	&CPointWalker::State1,
	&CPointWalker::State2,
	(PointWalkerState)&CBouncingWalker::State3,
	(PointWalkerState)&CBouncingWalker::State4,
	&CPointWalker::Nop0Arg,
	(PointWalkerState)&CBouncingWalker::State6,
	(PointWalkerState)&CBouncingWalker::State7,
	(PointWalkerState)&CBouncingWalker::State8,
	(PointWalkerState)&CBouncingWalker::State9,
	0
};
