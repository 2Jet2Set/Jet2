/* CSprayer's seven phases (g_sprayerPhases) and RunPhase, which runs them and poses the model */

#include "CSprayer.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000ED010
// Runs the phase. Except in the last one, poses the model with the phase's animations, blended when there are two,
// and advances the frames used for drawing.
void CSprayer::RunPhase() {
	int phase = this->phase;
	if (phase != this->lastPhase) {
		this->phaseStep = 0;
		this->lastPhase = phase;
		this->blendMotion = NULL;
	}
	(this->*g_sprayerPhases[phase])();
	if (this->phase != 6) {
		if (this->blendMotion != 0) {
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->motion, this->motionFrame, this->blendMotion, this->blendFrame, this->blendWeight);
			PoseTree(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animations[6], this->frame6_MAYBE);
		} else {
			PoseTree(this->models[0]->meshes, this->pose, 0, this->motion, this->motionFrame, this->animations[6], this->frame6_MAYBE);
		}
		if (this->overlayMotion_MAYBE != 0) {
			PoseTree(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->overlayMotion_MAYBE, this->overlayFrame_MAYBE);
		}
		addModOrClamp(this->animations[6], &this->frame6_MAYBE, 0.5f * g_step, FALSE);
		addModOrClamp(this->animations[0x13], &this->frame13_MAYBE, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED190
// Plays animation 18 from its start
void CSprayer::Phase0() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED1E0
// Continues animation 18
void CSprayer::Phase1() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED230
// Blends from animation 18 to 17 over a second
void CSprayer::Phase2() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->blendMotion = this->animations[0x11];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += (1.0f / 60.0f) * g_step;
		if (this->blendWeight >= 1.0f) {
			this->phase = 3;
		}
	}
}

// Address: 0x000ED2A0
// Plays animation 17 from its start
void CSprayer::Phase3() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000ED2F0
// Blends from animation 17 back to 18 over a second, then returns to phase 0
void CSprayer::Phase4() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->blendMotion = this->animations[0x12];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += (1.0f / 60.0f) * g_step;
		if (this->blendWeight >= 1.0f) {
			this->phase = 0;
		}
	}
}

// Address: 0x000ED360
// Plays animation 1 once, then phase 3
void CSprayer::Phase5() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[1];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else if (addModOrClamp(this->motion, &this->motionFrame, 0.5f * g_step, TRUE)) {
		this->phase = 3;
	}
}

// Address: 0x000ED3C0
// Poses the model once with frame 49 of animation 5
void CSprayer::Phase6() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[5];
		this->motionFrame = 49.0f;
		PoseTreeAtTime(this->model->meshes, this->pose, 0, this->motion, 49.0f);
		this->phaseStep++;
	}
}

// Address: 0x0018C150
// Address: 0x00258560
SprayerState g_sprayerPhases[7] = {
	&CSprayer::Phase0, &CSprayer::Phase1, &CSprayer::Phase2,
	&CSprayer::Phase3, &CSprayer::Phase4, &CSprayer::Phase5,
	&CSprayer::Phase6
};
