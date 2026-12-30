#include "CLastStage.hpp"
#include "../Files/Files.hpp"
#include "KeyframeAnimation.hpp"
#include "TickRate.hpp"

// Address: 0x002188D8
// Position of the sound and the models
static D3DVECTOR g_lastStagePlace = { 144.77585f, -658.3994f, 46.67175f };

// Address: 0x000E34F0
CLastStage::CLastStage(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_LASTSTAGE, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	for (int i = 0; i < 4; i++) {
		this->frames[i] = 0.0f;
	}
	CActBase * manager = g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		this->effect = ((CEffectManager *)manager)->CreateEffect(eEFFECT_LASTSTAGE, &g_lastStagePlace, NULL);
	}
}

// Address: 0x000E35A0
CLastStage::~CLastStage() {
	EndEffect(this->effect);
}

// Address: 0x000E3600
void CLastStage::Exec0Default() {
	TICK_EVERY(this);
	for (UINT i = 0; i < 4; i++) {
		AdvanceMotionFrame(this->animations[i], &this->frames[i], 0.5f * g_step, FALSE);
	}
}

// Address: 0x000E3640
void CLastStage::DrawListDefault(unsigned phase) {
	if (phase == eDRAWPHASE_BLENDED1) {
		TranslateCoord(&g_lastStagePlace);
		for (UINT i = 0; i < 4; i++) {
			this->models[i]->Draw(this->animations[i], this->frames[i]);
		}
	}
}

inline void CLastStage::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CLastStage::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E3690
void MakeLastStage(CActBase * lpParent) {
	new CLastStage(lpParent, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), eACTFLAG_BLENDED1);
}

