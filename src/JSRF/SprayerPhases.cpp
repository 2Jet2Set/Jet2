/* JSRF Decompilation: JSRF/SprayerPhases.cpp
Object 0x000ED010-0x000ED417: the phases of the component CSprayer
(CSprayer): the method that runs the phase and poses the model with the
animations of the phase (0x000ED010), and the seven phase functions that the
second entry of the dynamic initializer (0x0018C150) lists in the table
g_sprayerPhases (8-byte entries, 7 phases).

Evidence for the edges. The previous object, CSprayMember (CSprayMember),
ends with its factory 0x000ECF50 (0x000ED00C); the initializer entry of that
object (0x0018C0C0) lists its states in g_sprayMemberStates. 0x000ED010 is called by
slot 0 of the component (0x000EA6A0) and indexes g_sprayerPhases by the phase at
0x144 of the component; 0x000ED190, 0x000ED1E0, 0x000ED230, 0x000ED2A0 and
0x000ED2F0 follow it, and 0x000ED360 and 0x000ED3C0 are
referenced only as data by the initializer. The next object starts at
0x000ED420 (the destructor of the vtable 0x001CEF68, CTagTarget). The
functions reach the fields of the component that CSprayer names
(motion to frame6_MAYBE: motions and their frames).
*/

#include "CSprayer.hpp"
#include "KeyframeAnimation.hpp"

// Address: 0x000ED010
// Status: matching
// Runs the phase; unless it is the last poses the model with the animations
// of the phase (blended with the second one when there is one) and moves
// the frames of the two that the draw plays.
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
		addModOrClamp(this->animations[6], &this->frame6_MAYBE, 0.5f, FALSE);
		addModOrClamp(this->animations[0x13], (float *)&this->frame13_MAYBE, 0.5f, FALSE);
	}
}

// Address: 0x000ED190
// Status: matching
// Phase 0: plays the animation 18 from its start.
void CSprayer::Phase0() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f, FALSE);
	}
}

// Address: 0x000ED1E0
// Status: matching
// Phase 1: plays the animation 18, from where it is.
void CSprayer::Phase1() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f, FALSE);
	}
}

// Address: 0x000ED230
// Status: matching
// Phase 2: blends from the animation 18 to the animation 17 for a second.
void CSprayer::Phase2() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x12];
		this->blendMotion = this->animations[0x11];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += 0.016666668f;
		if (this->blendWeight >= 1.0f) {
			this->phase = 3;
		}
	}
}

// Address: 0x000ED2A0
// Status: matching
// Phase 3: plays the animation 17 from its start.
void CSprayer::Phase3() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else {
		addModOrClamp(this->motion, &this->motionFrame, 0.5f, FALSE);
	}
}

// Address: 0x000ED2F0
// Status: matching
// Phase 4: blends from the animation 17 back to the animation 18 for a
// second, then returns to the phase 0.
void CSprayer::Phase4() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[0x11];
		this->blendMotion = this->animations[0x12];
		this->blendFrame = 0.0f;
		this->blendWeight = 0.0f;
		this->phaseStep = 1;
	} else {
		this->blendWeight += 0.016666668f;
		if (this->blendWeight >= 1.0f) {
			this->phase = 0;
		}
	}
}

// Address: 0x000ED360
// Status: matching
// Phase 5: plays the animation 1 once, then the phase 3.
void CSprayer::Phase5() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[1];
		this->motionFrame = 0.0f;
		this->phaseStep = 1;
	} else if (addModOrClamp(this->motion, &this->motionFrame, 0.5f, TRUE)) {
		this->phase = 3;
	}
}

// Address: 0x000ED3C0
// Status: matching
// Phase 6: poses the model once with the animation 5 at its frame 49.
void CSprayer::Phase6() {
	if (this->phaseStep == 0) {
		this->motion = this->animations[5];
		this->motionFrame = 49.0f;
		PoseTreeAtTime(this->model->meshes, this->pose, 0, this->motion, 49.0f);
		this->phaseStep++;
	}
}

// Address: 0x0018C150
// Status: matching
// Symbol: _$E1
// Address: 0x00258560
SprayerState g_sprayerPhases[7] = {
	&CSprayer::Phase0, &CSprayer::Phase1, &CSprayer::Phase2,
	&CSprayer::Phase3, &CSprayer::Phase4, &CSprayer::Phase5,
	&CSprayer::Phase6
};
