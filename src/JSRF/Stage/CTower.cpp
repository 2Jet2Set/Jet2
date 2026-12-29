/* CTower: a model from the enemy file with two effects and two looping animations */

#include "CTower.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021A9A4
// Offsets of the model (DrawListDefault) and the effects
static D3DVECTOR g_towerModelOffset = { 0.0f, 297.5703125f, -5.668f };
// Address: 0x0021A9B0
static D3DVECTOR g_towerFarPoint = { 0.0f, 236.0f, -320.0f };
// Address: 0x0021A9BC
static D3DVECTOR g_towerNearPoint = { 0.0f, 236.0f, -30.0f };

// Address: 0x000F08E0
CTower::CTower(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PlacementRecord * record)
	: CActBase(lpParent, ActID, Flags) {
	this->position = record->position;
	this->angles = record->angles;
	TowerFile * file = (TowerFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TOWER, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->frames[1] = 0.0f;
	this->frames[0] = 0.0f;
	EnemyModel * model = this->models[3];
	model->tagFraction = 300.0f;
	model->tagOffset = 1.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		D3DVECTOR vertex;
		PushIdentityMatrix();
		TranslateCoord(&this->position.x);
		PushMatrix();
		TransformVertex(&vertex.x, &g_towerFarPoint.x);
		this->effects[0] = effects->CreateEffect(0x80, &vertex, NULL);
		PopMatrix();
		TransformVertex(&vertex.x, &g_towerNearPoint.x);
		this->effects[1] = effects->CreateEffect(0x81, &vertex, NULL);
		PopMatrix();
	}
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000F0A40
CTower::~CTower() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->DeleteEffect(this->effects[1]);
		effects->DeleteEffect(this->effects[0]);
	}
}

// Address: 0x000F0AC0
void CTower::Exec0Default() {
	TICK_EVERY(this);
	AdvanceMotionFrame(this->animations->entries[0], &this->frames[0], 0.5f * g_step, FALSE);
	AdvanceMotionFrame(this->animations->entries[1], &this->frames[1], 0.5f * g_step, FALSE);
}

// Address: 0x000F0B00
// Pass 3 poses the model's five parts, pass 2 only takes its depth, passes 17 and 18 pose the fourth part
void CTower::DrawListDefault(unsigned phase) {
	TranslateCoord(&this->position.x);
	switch (phase) {
	case 3:
		RotateCoord(&this->angles.x, 0);
		this->models[0]->stage1VOffset = this->light;
		this->models[0]->Draw(this->animations->entries[0], this->frames[0]);
		TranslateCoord(&g_towerModelOffset.x);
		this->models[1]->stage1VOffset = this->light;
		this->models[1]->Draw(this->animations->entries[1], this->frames[1]);
		this->models[2]->stage1VOffset = this->light;
		this->models[2]->DrawAt(this->models[1]);
		this->models[4]->stage1VOffset = this->light;
		this->models[4]->DrawAt(this->models[1]);
		this->models[5]->stage1VOffset = this->light;
		this->models[5]->DrawAt(this->models[1]);
		break;
	case 2: {
		D3DVECTOR4 vertex;
		TransformVertex(&vertex.x, NULL);
		this->m_fZ = vertex.z;
		break;
	}
	case 17:
	case 18:
		this->models[3]->DrawAt(this->models[1]);
		break;
	}
}

inline void CTower::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CTower::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000F0C30
void __cdecl MakeTower(CActBase * lpParent, PlacementList * record) {
	PlacementRecord * entry = record->placements;
	for (UINT i = 0; i < record->count; i++, entry++) {
		new CTower(lpParent, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)0x8010, entry);
	}
}
