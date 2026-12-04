/* JSRF Decompilation: JSRF/Actor/BouncingWalkerAnimation.cpp
Object 0x000D62C0-0x000D7CEA: the sound helper of the owner and the mission
object CBouncingWalker (vtable 0x001CE5F0, 0x2E0 bytes) that walks a list of
points and bounces off the stage, derived from CPointWalker.
*/

#include <string.h>
#include "CBouncingWalker.hpp"
#include "../Core/KeyframeAnimation.hpp"

void PoseTreeAdded(struct ProgressMesh * root, struct Motion * dst, int frame, struct Motion * a, float timeA, struct Motion * b, float timeB);
// Layout: stand-in (the angles are reached as an int array through a cast macro)
#define ANGLES(o) ((int *)&(o)->angles)
// The mark of the tag (an absolute pointer to it is in the tag) and the tag
// of the object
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
	{ { (UINT)&g_bouncingTagMark }, 1 },
	eTAGTYPE_SS, 0, { 0 }, { 0 }, { 0 }
};

// The parameters of the walk
// Address: 0x00217078
WalkerParams g_bouncingParams = {
	0.055555556f, 2.3148148f, 0.027777778f, 100.0f, 300.0f, 700.0f, 10.0f, 0x222, 1.3333334f, 0x10, 100.0f, 0
};

// The three spheres of the collider and the collider itself
// Address: 0x002170A8
static ColliderSpherePart g_bouncingColliderParts[3] = {
	{ { -10.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 },
	{ { 0.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 },
	{ { 10.0f, 3.0f, -20.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 9 }
};
// Address: 0x00217114
ColliderSphere g_bouncingCollider = { g_bouncingColliderParts, 3, { 0.0f, 3.0f, -20.0f, 13.0f } };

// The corners of the boxes that are tested against the stage, above (0x0021712C)
// and below (0x0021715C) the object
// Address: 0x0021712C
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

// State tables in the original data (not defined here).
extern PointWalkerState g_bouncingStates[];

// Address: 0x000D79E0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// The step is a float local: written into the call, it leaves lea edi,
// [esi+0xF8] below the fstp. The constants (0.16, 9.0, +-0.111) are at
// 0x001CE628-0x001CE638, after -2.3148148 of SettleOnFloor at 0x001CE624.
// The comparisons are written member-first (+0xFC < target): with the
// target first VC7 keeps it on the x87 stack instead of in its stack slot.
// Plays the animations of the walk and the turn, blended by how fast the
// object speeds up and turns.
void CBouncingWalker::UpdateAnimations() {
	if (this->owner->flags & 0x100) {
		return;
	}
	float step = this->owner->speed * 0.16f;
	addModOrClamp(this->animations[0], (float *)&this->walkFrame, step, FALSE);
	PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[0], *(float *)&this->walkFrame);
	if (this->state == 4) {
		float change = this->owner->speed - *(float *)&this->lastSpeed_MAYBE;
		if (change != 0.0f || *(DWORD *)&this->speedBlend_MAYBE != 0x3F800000) {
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
				this->speedBlend_MAYBE = this->speedBlend_MAYBE + 0.16666667f;
				if (this->speedBlend_MAYBE > 2.0f) {
					this->speedBlend_MAYBE = 2.0f;
				}
			} else if (this->speedBlend_MAYBE > target) {
				this->speedBlend_MAYBE = this->speedBlend_MAYBE - 0.16666667f;
				if (this->speedBlend_MAYBE < 0.0f) {
					this->speedBlend_MAYBE = 0.0f;
				}
			}
			PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[1], this->speedBlend_MAYBE);
		}
	} else {
		this->speedBlend_MAYBE = 1.0f;
	}
	int turn = g_missionGeometry->AngleDifference(ANGLES(this->owner)[1], this->lastYaw_MAYBE);
	if (turn != 0 || *(DWORD *)&this->turnBlend_MAYBE != 0x3F800000) {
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
			this->turnBlend_MAYBE = this->turnBlend_MAYBE + 0.16666667f;
			if (this->turnBlend_MAYBE > 2.0f) {
				this->turnBlend_MAYBE = 2.0f;
			}
		} else if (this->turnBlend_MAYBE > target) {
			this->turnBlend_MAYBE = this->turnBlend_MAYBE - 0.16666667f;
			if (this->turnBlend_MAYBE < 0.0f) {
				this->turnBlend_MAYBE = 0.0f;
			}
		}
		PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[2], this->turnBlend_MAYBE);
		PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[3], ratio);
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
