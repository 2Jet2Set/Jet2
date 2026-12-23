#include "CAnimationSet.hpp"
#include "../Files/Files.hpp"
#include "KeyframeAnimation.hpp"
#include "TickRate.hpp"

// Address: 0x002188D8
// Position of the sound and the models
static D3DVECTOR g_animationSetPoint = { 144.77585f, -658.3994f, 46.67175f };

// Address: 0x000E34F0
CAnimationSet::CAnimationSet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 0x14, 0, 0);
	this->models = file->models;
	this->animations = (Motion **)file->animation;
	for (int i = 0; i < 4; i++) {
		this->frames[i] = 0.0f;
	}
	CActBase * manager = g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		this->sound = ((CEffectManager *)manager)->CreateEffect(0x82, &g_animationSetPoint, NULL);
	}
}

// Address: 0x000E35A0
CAnimationSet::~CAnimationSet() {
	EndEffect(this->sound);
}

// Address: 0x000E3600
void CAnimationSet::Exec0Default() {
	TICK_EVERY(this);
	for (UINT i = 0; i < 4; i++) {
		addModOrClamp(this->animations[i], &this->frames[i], 0.5f * g_step, FALSE);
	}
}

// Address: 0x000E3640
void CAnimationSet::DrawListDefault(unsigned phase) {
	if (phase == 1) {
		SetTranslateTransformedCoord(&g_animationSetPoint.x);
		for (UINT i = 0; i < 4; i++) {
			this->models[i]->Draw(this->animations[i], this->frames[i]);
		}
	}
}

inline void CAnimationSet::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CAnimationSet::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E3690
void MakeAnimationSet(CActBase * lpParent) {
	new CAnimationSet(lpParent, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)8);
}

