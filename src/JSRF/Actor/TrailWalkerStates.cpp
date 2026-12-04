/* JSRF Decompilation: JSRF/Actor/TrailWalkerStates.cpp
Object 0x000D5170-0x000D5E5F: the animation states of the component
CTrailWalker (CTrailWalker).
*/

#include "CTrailWalker.hpp"
#include "../Core/KeyframeAnimation.hpp"

// The states by number
typedef void (CTrailWalker::*TrailWalkerState)();
// Address: 0x00216DC8
static TrailWalkerState g_motionStates[24] = {
	&CTrailWalker::LoopWithBlend,
	&CTrailWalker::StartLoop,
	&CTrailWalker::PlayOnceWithOverlay,
	&CTrailWalker::PlayLooping,
	&CTrailWalker::LoopOnTrail,
	&CTrailWalker::PlayOnce,
	&CTrailWalker::PlayFall,
	&CTrailWalker::PlayChosenOnce,
	&CTrailWalker::StartChosenLoop,
	&CTrailWalker::PlayOnceWithOverlay,
	&CTrailWalker::PlayLooping,
	&CTrailWalker::ContinueLooping,
	&CTrailWalker::ContinueLooping,
	&CTrailWalker::PlayAfterRetract,
	&CTrailWalker::PlayRecoverB,
	&CTrailWalker::PlayRecoverA,
	&CTrailWalker::PlayKnockedDownA,
	&CTrailWalker::PlayLyingA,
	&CTrailWalker::PlayKnockedDownB,
	&CTrailWalker::PlayLyingB,
	&CTrailWalker::LoopAnimation,
	&CTrailWalker::PlayLyingThrown,
	&CTrailWalker::PlayCounterpart,
	&CTrailWalker::HoldLastFrame
};

// Address: 0x000D5170
// Status: matching
// Quality: stand-in (the pose held in a void pointer and cast back at each call)
// Runs the state (restarting its phase when it changed) and poses the model
// with the animation, the blend and the overlay.
void CTrailWalker::UpdateAnimation() {
	if (this->motion != this->previous) {
		this->phase = 0;
		this->previous = this->motion;
		this->blendFrame = 0.0f;
		this->frame = 0.0f;
		this->blend = NULL;
		this->overlay = NULL;
		this->second = 1;
		this->blendWeight = 0.0f;
	}
	(this->*g_motionStates[this->motion])();
	void * pose;
	if (this->second) {
		pose = this->pose2;
	} else {
		pose = this->pose1;
	}
	if (this->blend) {
		PoseTreeBlend(this->models[0]->meshes, (Motion *)pose, 0, this->animation, this->frame, this->blend, this->blendFrame, this->blendWeight);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, (Motion *)pose, 0, this->animation, this->frame);
	}
	if (this->overlay) {
		PoseTree(this->models[0]->meshes, (Motion *)pose, 0, (Motion *)pose, 0, this->overlay, this->overlayFrame);
	}
	if (this->second) {
		PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, 0.25f);
	}
}

// Address: 0x000D52A0
// Status: matching
// Quality: stand-in (a table index written as a byte offset divided by four, the trail flag read as an int through a cast over a float of the first point, and the owner's angles read through an int cast)
// Blends in the extra animation while the owner does not face the way the
// component does, and out when it does.
void CTrailWalker::UpdateFacingBlend() {
	if ((*(int *)&this->points[0].y) == 0) {
		if (((int *)&this->owner->angles)[1] != this->angle) {
			this->blendWeight += 0.1f;
			if (this->blendWeight > 1.0f) {
				this->blendWeight = 1.0f;
			}
		} else {
			this->blendWeight -= 0.1f;
			if (this->blendWeight < 0.0f) {
				this->blendWeight = 0.0f;
			}
		}
		if (this->blendWeight > 0.0f) {
			this->blend = this->animations[0xD8 / 4];
			addModOrClamp(this->blend, &this->blendFrame, 0.5f, FALSE);
			return;
		}
		this->blend = NULL;
		this->blendFrame = 0.0f;
	}
}

// Address: 0x000D5350
// Status: matching
void CTrailWalker::LoopWithBlend() {
	if (this->phase == 0) {
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	this->UpdateFacingBlend();
}

// Address: 0x000D5390
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::StartLoop() {
	this->animation = this->animations[0xB0 / 4];
	this->frame = 0.0f;
	this->motion = MOTION_WALK;
}

// Address: 0x000D53C0
// Status: matching
// Quality: stand-in (table indexes written as byte offsets divided by four, and the trail flag read as an int through a cast over a float of the first point)
void CTrailWalker::PlayLooping() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x6C / 4];
				goto overlay;
			}
			this->animation = this->animations[0x68 / 4];
		} else {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x94 / 4];
				goto overlay;
			}
			this->animation = this->animations[0x90 / 4];
		}
		this->frame = 0.0f;
overlay:
		this->overlayFrame = 0.0f;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	if ((*(int *)&this->points[0].y) != 0) {
		addModOrClamp(this->overlay, &this->overlayFrame, 0.5f, FALSE);
	}
}

// Address: 0x000D54A0
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::LoopOnTrail() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			this->animation = this->animations[0x3C / 4];
		} else {
			this->animation = this->animations[0x44 / 4];
		}
		this->frame = 0.0f;
		this->second = 0;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D5500
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayOnce() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			this->animation = this->animations[0x20 / 4];
		} else {
			this->animation = this->animations[0x2C / 4];
		}
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5580
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayFall() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			this->animation = this->animations[0x28 / 4];
		} else {
			this->animation = this->animations[0x34 / 4];
		}
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5600
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// The mode 0 has no animation: the original reads the uninitialized index.
void CTrailWalker::PlayChosenOnce() {
	int index;
	if (this->phase == 0) {
		switch ((*(int *)&this->points[0].y)) {
		case 1:
			index = (this->trailBone != 0x12) * 2 + 3;
			break;
		case 2:
			index = (this->trailBone != 0x12) * 2 + 0x32;
			break;
		}
		this->animation = this->animations[index];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->motion = MOTION_CHOSEN_LOOP;
	}
}

// Address: 0x000D56A0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CTrailWalker::StartChosenLoop() {
	int index;
	switch ((*(int *)&this->points[0].y)) {
	case 0:
		index = 0x2c;
		this->second = 0;
		break;
	case 1:
		index = (this->trailBone != 0x12) * 2 + 4;
		break;
	case 2:
		index = (this->trailBone != 0x12) * 2 + 0x33;
		break;
	}
	this->animation = this->animations[index];
	this->frame = 0.0f;
	this->motion = MOTION_WALK;
}

// Address: 0x000D5710
// Status: matching
// Quality: stand-in (table indexes written as byte offsets divided by four, and the trail flag read as an int through a cast over a float of the first point)
// The animation stores and the phase test are written in both arms and merged by VC7: that keeps the zero in eax for the
// whole function.
void CTrailWalker::PlayOnceWithOverlay() {
	if (this->phase == 0) {
		Motion * start;
		if (this->trailBone == 0x12) {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x64 / 4];
				goto overlay;
			}
			start = this->animations[0x60 / 4];
			this->animation = start;
			this->frame = 0.0f;
		} else {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x8C / 4];
				goto overlay;
			}
			start = this->animations[0x88 / 4];
			this->animation = start;
			this->frame = 0.0f;
		}
overlay:
		this->overlayFrame = 0.0f;
		this->phase = 1;
		return;
	}
	BOOL done;
	if ((*(int *)&this->points[0].y) != 0) {
		addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
		done = addModOrClamp(this->overlay, &this->overlayFrame, 0.5f, TRUE);
		if (done) {
			this->phase = 2;
		}
	} else {
		done = addModOrClamp(this->animation, &this->frame, 0.5f, TRUE);
		if (done) {
			this->phase = 2;
		}
	}
}

// Address: 0x000D5800
// Status: matching
// Quality: stand-in (table indexes written as byte offsets divided by four, and the trail flag read as an int through a cast over a float of the first point)
void CTrailWalker::ContinueLooping() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x6C / 4];
				this->phase = 1;
				return;
			}
			this->animation = this->animations[0x68 / 4];
			this->phase = 1;
			return;
		}
		if ((*(int *)&this->points[0].y) != 0) {
			this->overlay = this->animations[0x94 / 4];
			this->phase = 1;
			return;
		}
		this->animation = this->animations[0x90 / 4];
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	if ((*(int *)&this->points[0].y) != 0) {
		addModOrClamp(this->overlay, &this->overlayFrame, 0.5f, FALSE);
	}
}

// Address: 0x000D58E0
// Status: matching
// Quality: stand-in (table indexes written as byte offsets divided by four, and the trail flag read as an int through a cast over a float of the first point)
void CTrailWalker::PlayAfterRetract() {
	if (this->phase == 0) {
		if (this->trailBone == 0x12) {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x74 / 4];
			} else {
				this->animation = this->animations[0x70 / 4];
				this->frame = 0.0f;
			}
		} else {
			if ((*(int *)&this->points[0].y) != 0) {
				this->overlay = this->animations[0x9C / 4];
			} else {
				this->animation = this->animations[0x98 / 4];
				this->frame = 0.0f;
			}
		}
		this->overlayFrame = 0.0f;
		this->phase = 1;
		return;
	}
	if ((*(int *)&this->points[0].y) != 0) {
		addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
		if (addModOrClamp(this->overlay, &this->overlayFrame, 0.5f, TRUE)) {
			this->phase = 2;
		}
	} else {
		if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
			this->animation = this->animations[0xB0 / 4];
			this->frame = 0.0f;
			this->phase = 2;
		}
	}
}

// Address: 0x000D5A00
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayRecoverB() {
	if (this->phase == 0) {
		this->animation = this->animations[0x4C / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->motion = MOTION_RESTART_WALK;
	}
}

// Address: 0x000D5A60
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayRecoverA() {
	if (this->phase == 0) {
		this->animation = this->animations[0x48 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->motion = MOTION_RESTART_WALK;
	}
}

// Address: 0x000D5AC0
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayKnockedDownA() {
	if (this->phase == 0) {
		this->animation = this->animations[0xB8 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5B30
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayLyingA() {
	if (this->phase == 0) {
		this->animation = this->animations[0xBC / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5BA0
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayKnockedDownB() {
	if (this->phase == 0) {
		this->animation = this->animations[0xC0 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5C10
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayLyingB() {
	if (this->phase == 0) {
		this->animation = this->animations[0xC4 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5C80
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::LoopAnimation() {
	if (this->phase == 0) {
		this->animation = this->animations[0x50 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D5CD0
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
void CTrailWalker::PlayLyingThrown() {
	if (this->phase == 0) {
		this->animation = this->animations[0x54 / 4];
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->phase = 2;
	}
}

// Address: 0x000D5D30
// Status: matching
// Looks for the playing animation in the 55 entries of the table and starts
// its counterpart: 0 and 1 (and 0x2E-0x31 after them) swap, the others go to
// entry 0x2D.
void CTrailWalker::PlayCounterpart() {
	if (this->phase == 0) {
		Motion * * table = this->animations;
		UINT i = 0;
		Motion * * entry = table;
		do {
			if (this->animation == *entry) {
				switch (i) {
				case 0:
				case 0x2E:
				case 0x2F:
					this->animation = table[0];
					break;
				case 1:
				case 0x30:
				case 0x31:
					this->animation = table[1];
					break;
				default:
					this->animation = table[0x2D];
				}
				break;
			}
			i++;
			entry++;
		} while (i < 0x37);
		this->frame = 0.0f;
		this->phase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->motion = MOTION_HOLD_LAST_FRAME;
	}
}

// Address: 0x000D5E20
// Status: matching
// The animation is played backwards from its last frame: its second word is
// the frame count.
void CTrailWalker::HoldLastFrame() {
	if (this->phase == 0) {
		int frames = this->animation->frames;
		this->phase = 1;
		this->frame = (float)frames - 1.0f;
	}
}
