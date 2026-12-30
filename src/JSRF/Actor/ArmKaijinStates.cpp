/* CArmKaijin's animation states */

#include "CArmKaijin.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

typedef void (CArmKaijin::*ArmKaijinState)();
// Address: 0x00216DC8
static ArmKaijinState g_motionStates[24] = {
	&CArmKaijin::LoopWithBlend,
	&CArmKaijin::StartStanding,
	&CArmKaijin::PlayBeforeArm,
	&CArmKaijin::PlayExtendArm,
	&CArmKaijin::LoopOnArm,
	&CArmKaijin::PlayArmEnd,
	&CArmKaijin::PlayFall,
	&CArmKaijin::PlayLandOnSurface,
	&CArmKaijin::StartSurfaceLoop,
	&CArmKaijin::PlayBeforeArm,
	&CArmKaijin::PlayExtendArm,
	&CArmKaijin::PlayHoldArm,
	&CArmKaijin::PlayHoldArm,
	&CArmKaijin::PlayAfterRetract,
	&CArmKaijin::PlayGetUpLeft,
	&CArmKaijin::PlayGetUpRight,
	&CArmKaijin::PlayFlyRight,
	&CArmKaijin::PlayLandRight,
	&CArmKaijin::PlayFlyLeft,
	&CArmKaijin::PlayLandLeft,
	&CArmKaijin::PlayThrownUp,
	&CArmKaijin::PlayLandThrown,
	&CArmKaijin::PlayTagged,
	&CArmKaijin::HoldLastFrame
};

// Address: 0x000D5170
// Runs the state, restarting it on a change, and poses the model with the animation, blend and overlay
void CArmKaijin::UpdateAnimation() {
	if (this->motion != this->previous) {
		this->phase = eANIMATIONPHASE_START;
		this->previous = this->motion;
		this->blendFrame = 0.0f;
		this->frame = 0.0f;
		this->blend = NULL;
		this->overlay = NULL;
		this->usePose2 = 1;
		this->blendWeight = 0.0f;
	}
	(this->*g_motionStates[this->motion])();
	Motion * pose;
	if (this->usePose2) {
		pose = this->pose2;
	} else {
		pose = this->pose1;
	}
	if (this->blend) {
		PoseTreeBlend(this->models[0]->meshes, pose, 0, this->animation, this->frame, this->blend, this->blendFrame, this->blendWeight);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, pose, 0, this->animation, this->frame);
	}
	if (this->overlay) {
		PoseTreeOverlaid(this->models[0]->meshes, pose, 0, pose, 0, this->overlay, this->overlayFrame);
	}
	if (this->usePose2) {
		PoseTreeBlend(this->models[0]->meshes, this->pose1, 0, this->pose1, 0.0f, this->pose2, 0.0f, TickApproach(0.25f));
	}
}

// Address: 0x000D52A0
// Blends in the extra animation while the owner faces a different way than the component
void CArmKaijin::UpdateFacingBlend() {
	if (this->surface == SURFACE_FLOOR) {
		if (this->owner->angles.y != this->angle) {
			this->blendWeight += 0.1f * g_step;
			if (this->blendWeight > 1.0f) {
				this->blendWeight = 1.0f;
			}
		} else {
			this->blendWeight -= 0.1f * g_step;
			if (this->blendWeight < 0.0f) {
				this->blendWeight = 0.0f;
			}
		}
		if (this->blendWeight > 0.0f) {
			this->blend = this->animations[54];
			AdvanceMotionFrame(this->blend, &this->blendFrame, 0.5f * g_step, FALSE);
			return;
		}
		this->blend = NULL;
		this->blendFrame = 0.0f;
	}
}

// Address: 0x000D5350
void CArmKaijin::LoopWithBlend() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	this->UpdateFacingBlend();
}

// Address: 0x000D5390
void CArmKaijin::StartStanding() {
	this->animation = this->animations[44];
	this->frame = 0.0f;
	this->motion = MOTION_STAND;
}

// Address: 0x000D53C0
void CArmKaijin::PlayExtendArm() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[27];
				goto overlay;
			}
			this->animation = this->animations[26];
		} else {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[37];
				goto overlay;
			}
			this->animation = this->animations[36];
		}
		this->frame = 0.0f;
overlay:
		this->overlayFrame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (this->surface != SURFACE_FLOOR) {
		AdvanceMotionFrame(this->overlay, &this->overlayFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000D54A0
void CArmKaijin::LoopOnArm() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			this->animation = this->animations[15];
		} else {
			this->animation = this->animations[17];
		}
		this->frame = 0.0f;
		this->usePose2 = 0;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000D5500
void CArmKaijin::PlayArmEnd() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			this->animation = this->animations[8];
		} else {
			this->animation = this->animations[11];
		}
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5580
void CArmKaijin::PlayFall() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			this->animation = this->animations[10];
		} else {
			this->animation = this->animations[13];
		}
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5600
// Original bug, kept: surface 0 has no animation, so `index` is read uninitialised
void CArmKaijin::PlayLandOnSurface() {
	int index;
	if (this->phase == eANIMATIONPHASE_START) {
		switch (this->surface) {
		case SURFACE_WALL:
			index = this->armBone != eBONE_LEFTFOREARM ? 5 : 3;
			break;
		case SURFACE_CEILING:
			index = this->armBone != eBONE_LEFTFOREARM ? 0x34 : 0x32;
			break;
		}
		this->animation = this->animations[index];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->motion = MOTION_START_SURFACE_LOOP;
	}
}

// Address: 0x000D56A0
void CArmKaijin::StartSurfaceLoop() {
	int index;
	switch (this->surface) {
	case SURFACE_FLOOR:
		index = 0x2c;
		this->usePose2 = 0;
		break;
	case SURFACE_WALL:
		index = this->armBone != eBONE_LEFTFOREARM ? 6 : 4;
		break;
	case SURFACE_CEILING:
		index = this->armBone != eBONE_LEFTFOREARM ? 0x35 : 0x33;
		break;
	}
	this->animation = this->animations[index];
	this->frame = 0.0f;
	this->motion = MOTION_STAND;
}

// Address: 0x000D5710
void CArmKaijin::PlayBeforeArm() {
	if (this->phase == eANIMATIONPHASE_START) {
		Motion * start;
		if (this->armBone == eBONE_LEFTFOREARM) {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[25];
				goto overlay;
			}
			start = this->animations[24];
			this->animation = start;
			this->frame = 0.0f;
		} else {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[35];
				goto overlay;
			}
			start = this->animations[34];
			this->animation = start;
			this->frame = 0.0f;
		}
overlay:
		this->overlayFrame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	BOOL done;
	if (this->surface != SURFACE_FLOOR) {
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
		done = AdvanceMotionFrame(this->overlay, &this->overlayFrame, 0.5f * g_step, TRUE);
		if (done) {
			this->phase = eANIMATIONPHASE_OVER;
		}
	} else {
		done = AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE);
		if (done) {
			this->phase = eANIMATIONPHASE_OVER;
		}
	}
}

// Address: 0x000D5800
void CArmKaijin::PlayHoldArm() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[27];
				this->phase = eANIMATIONPHASE_PLAYS;
				return;
			}
			this->animation = this->animations[26];
			this->phase = eANIMATIONPHASE_PLAYS;
			return;
		}
		if (this->surface != SURFACE_FLOOR) {
			this->overlay = this->animations[37];
			this->phase = eANIMATIONPHASE_PLAYS;
			return;
		}
		this->animation = this->animations[36];
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (this->surface != SURFACE_FLOOR) {
		AdvanceMotionFrame(this->overlay, &this->overlayFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000D58E0
void CArmKaijin::PlayAfterRetract() {
	if (this->phase == eANIMATIONPHASE_START) {
		if (this->armBone == eBONE_LEFTFOREARM) {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[29];
			} else {
				this->animation = this->animations[28];
				this->frame = 0.0f;
			}
		} else {
			if (this->surface != SURFACE_FLOOR) {
				this->overlay = this->animations[39];
			} else {
				this->animation = this->animations[38];
				this->frame = 0.0f;
			}
		}
		this->overlayFrame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (this->surface != SURFACE_FLOOR) {
		AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
		if (AdvanceMotionFrame(this->overlay, &this->overlayFrame, 0.5f * g_step, TRUE)) {
			this->phase = eANIMATIONPHASE_OVER;
		}
	} else {
		if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
			this->animation = this->animations[44];
			this->frame = 0.0f;
			this->phase = eANIMATIONPHASE_OVER;
		}
	}
}

// Address: 0x000D5A00
void CArmKaijin::PlayGetUpLeft() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[19];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->motion = MOTION_RESTART_STAND;
	}
}

// Address: 0x000D5A60
void CArmKaijin::PlayGetUpRight() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[18];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->motion = MOTION_RESTART_STAND;
	}
}

// Address: 0x000D5AC0
void CArmKaijin::PlayFlyRight() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[46];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5B30
void CArmKaijin::PlayLandRight() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[47];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5BA0
void CArmKaijin::PlayFlyLeft() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[48];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5C10
void CArmKaijin::PlayLandLeft() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[49];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5C80
void CArmKaijin::PlayThrownUp() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[20];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000D5CD0
void CArmKaijin::PlayLandThrown() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->animation = this->animations[21];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000D5D30
// Replaces the playing animation with entry 0 (for 0, 0x2E, 0x2F), 1 (for 1, 0x30, 0x31) or 0x2D (any other)
void CArmKaijin::PlayTagged() {
	if (this->phase == eANIMATIONPHASE_START) {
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
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->motion = MOTION_HOLD_LAST_FRAME;
	}
}

// Address: 0x000D5E20
void CArmKaijin::HoldLastFrame() {
	if (this->phase == eANIMATIONPHASE_START) {
		int frames = this->animation->frames;
		this->phase = eANIMATIONPHASE_PLAYS;
		this->frame = (float)frames - 1.0f;
	}
}
