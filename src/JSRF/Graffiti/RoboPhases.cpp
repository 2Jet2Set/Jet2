/* CRobo's seven phases (g_roboPhases) and RunPhase, which runs them and poses the model */

#include "CRobo.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000ED010
// Runs the phase. Except in the last one, poses the model with the phase's animations, blended when there are two,
// and advances the frames used for drawing.
void CRobo::RunPhase() {
	int phase = this->phase;
	if (phase != this->lastPhase) {
		this->phaseStep = 0;
		this->lastPhase = phase;
		this->blendMotion = NULL;
	}
	(this->*g_roboPhases[phase])();
	if (this->phase != PHASE_POSE_WRECK) {
		if (this->blendMotion != 0) {
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->motion, this->motionFrame, this->blendMotion, this->blendFrame, this->blendWeight);
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animations[6], this->idleFrame);
		} else {
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->motion, this->motionFrame, this->animations[6], this->idleFrame);
		}
		if (this->overlayMotion != 0) {
			PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->overlayMotion, this->overlayFrame);
		}
		AdvanceMotionFrame(this->animations[6], &this->idleFrame, 0.5f * g_step, FALSE);
		AdvanceMotionFrame(this->animations[0x13], &this->glowFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED190
// Plays animation 18 from its start
void CRobo::PlayWalk() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		AdvanceMotionFrame(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED1E0
// Continues animation 18
void CRobo::KeepWalking() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->phaseStep = 1;
	} else {
		AdvanceMotionFrame(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED230
// Blends from animation 18 to 17 over a second
void CRobo::BlendToAttack() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->blendMotion = this->animations[0x11];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += (1.0f / 60.0f) * g_step;
		if (this->blendWeight >= 1.0f) {
			this->phase = PHASE_ATTACK;
		}
	}
}

// Address: 0x000ED2A0
// Plays animation 17 from its start
void CRobo::PlayAttack() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		AdvanceMotionFrame(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED2F0
// Blends from animation 17 back to 18 over a second, then returns to phase 0
void CRobo::BlendToWalk() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->blendMotion = this->animations[0x12];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += (1.0f / 60.0f) * g_step;
		if (this->blendWeight >= 1.0f) {
			this->phase = PHASE_WALK;
		}
	}
}

// Address: 0x000ED360
// Plays animation 1 once, then phase 3
void CRobo::PlayRingDrop() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[1];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else if (AdvanceMotionFrame(this->motion, &this->motionFrame, 0.5f * g_step, TRUE)) {
		this->phase = PHASE_ATTACK;
	}
}

// Address: 0x000ED3C0
// Poses the model once with frame 49 of animation 5
void CRobo::PoseWreck() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[5];
		this->motionFrame = 49.0f;
		PoseTreeAtTime(this->model->meshes, this->pose, 0, this->motion, 49.0f);
		this->phaseStep++;
	}
}

// Address: 0x0018C150
// Address: 0x00258560
RoboState g_roboPhases[7] = {
	&CRobo::PlayWalk, &CRobo::KeepWalking, &CRobo::BlendToAttack,
	&CRobo::PlayAttack, &CRobo::BlendToWalk, &CRobo::PlayRingDrop,
	&CRobo::PoseWreck
};
