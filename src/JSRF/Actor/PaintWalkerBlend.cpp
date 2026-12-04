/* JSRF Decompilation: JSRF/Actor/PaintWalkerBlend.cpp
The object after CPaintWalker_MAYBE: the order the compiler emits CPaintWalker_MAYBE in ends there.
*/

#include <string.h>
#include <math.h>
#include "CPaintWalker_MAYBE.hpp"
#include "../Core/KeyframeAnimation.hpp"

// Layout: stand-in (the angles are reached as an int array through a cast macro)
#define ANGLES(o) ((int *)&(o)->angles)

// Address: 0x000E93C0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// The step is a float local, as in CBouncingWalker::UpdateAnimations: written into
// the call, it leaves lea edi, [esi+0xF4] below the fstp.
// Plays the animations of the walk and the turn, blended by how fast the
// object speeds up and turns; it is CBouncingWalker::UpdateAnimations without the
// test of the state and with one more frame at 0x100.
void CPaintWalker_MAYBE::BlendAnimations() {
	if (this->owner->flags & 0x100) {
		return;
	}
	float step = this->owner->speed * 0.16f;
	addModOrClamp(this->animations[0], &this->frame, step, FALSE);
	PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->animations[0], this->frame);
	float change = this->owner->speed - *(float *)&this->lastSpeed;
	if (change != 0.0f || *(DWORD *)&this->moveBlend != 0x3F800000) {
		if (change > 0.11111111f) {
			change = 0.11111111f;
		} else if (change < -0.11111111f) {
			change = -0.11111111f;
		}
		float target = change * 9.0f + 1.0f;
		if (FAbs(target - 1.0f) < 0.1f) {
			target = 1.0f;
		}
		if (this->moveBlend < target) {
			this->moveBlend = this->moveBlend + 0.16666667f;
			if (this->moveBlend > 2.0f) {
				this->moveBlend = 2.0f;
			}
		} else if (this->moveBlend > target) {
			this->moveBlend = this->moveBlend - 0.16666667f;
			if (this->moveBlend < 0.0f) {
				this->moveBlend = 0.0f;
			}
		}
		PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[1], this->moveBlend);
	}
	int turn = g_missionGeometry->AngleDifference(ANGLES(this->owner)[1], this->turn);
	if (turn != 0 || *(DWORD *)&this->turnBlend != 0x3F800000) {
		int limit = this->params->maxTurn >> 1;
		if (turn > limit || turn < -limit) {
			turn = (turn > limit) ? limit : -limit;
		}
		float ratio = (float)turn / (float)limit + 1.0f;
		float target = ratio;
		if (FAbs(ratio - 1.0f) < 0.1f) {
			target = 1.0f;
		}
		if (this->turnBlend < target) {
			this->turnBlend = this->turnBlend + 0.16666667f;
			if (this->turnBlend > 2.0f) {
				this->turnBlend = 2.0f;
			}
		} else if (this->turnBlend > target) {
			this->turnBlend = this->turnBlend - 0.16666667f;
			if (this->turnBlend < 0.0f) {
				this->turnBlend = 0.0f;
			}
		}
		PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[2], this->turnBlend);
		PoseTreeAdded((ProgressMesh *)this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->animations[3], ratio);
	}
	addModOrClamp(this->animations[4], &this->idleFrame_MAYBE, 0.5f, FALSE);
}
