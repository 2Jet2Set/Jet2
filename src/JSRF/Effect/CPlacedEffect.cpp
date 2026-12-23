#include "CPlacedEffect.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000DB3E0
CPlacedEffect::CPlacedEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PlacementRecord * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->position = placement->position;
	this->angles = placement->angles;
	PlacedModelFile * file = (PlacedModelFile *)FileGet(eFILETYPE_ENEMY, 0x11, 0, 0);
	this->model1 = file->models[1];
	this->model2 = file->models[2];
	this->model3 = file->models[3];
	this->model1->stage1Key = 0x299D7657;
	this->animation = file->animations[1];
	this->frame = (float)floor(g_missionPlayer->random->get() * (int)this->animation->frames);
	PushMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateCoord(&this->angles.x, 0);
	this->objectCollision.collision = g_collisionManager.MakeObject(file->collisions[1], -1);
	PopMatrix();
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000DB520
CPlacedEffect::~CPlacedEffect() {
	if (this->objectCollision.collision != NULL) {
		g_collisionManager.RemoveNode(this->objectCollision.collision);
	}
}

// Address: 0x000DB580
void CPlacedEffect::Exec0Default() {
	TICK_EVERY(this);
	g_collisionManager.registerObjectCollisions(&this->objectCollision);
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000DB5B0
void CPlacedEffect::DrawListDefault(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 3:
		RotateCoord(&this->angles.x, 0);
		this->model1->stage1AlphaOffset = this->light;
		this->model1->Draw(0, 0);
		break;
	case 2: {
		float vertex[4];
		TransformVertex(vertex, NULL);
		this->m_fZ = vertex[2];
		break;
	}
	case 0xD:
		RotateCoord(&this->angles.x, 0);
		this->model3->Draw(this->animation, this->frame);
		break;
	case 0x11:
	case 0x12:
		RotateCoord(&this->angles.x, 0);
		this->model2->Draw(0, 0);
		break;
	}
}

// Address: 0x000DB690
void CPlacedEffect::DrawListFreezeCam(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 3:
		RotateCoord(&this->angles.x, 0);
		this->model1->stage1AlphaOffset = this->light;
		this->model1->Draw(0, 0);
		break;
	case 2: {
		float vertex[4];
		TransformVertex(vertex, NULL);
		this->m_fZ = vertex[2];
		break;
	}
	case 0xD:
		{ extern float g_drawStep; addModOrClamp(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }
		RotateCoord(&this->angles.x, 0);
		this->model3->Draw(this->animation, this->frame);
		break;
	case 0x11:
	case 0x12:
		RotateCoord(&this->angles.x, 0);
		this->model2->Draw(0, 0);
		break;
	}
}

// Address: 0x000DB780
// Makes an effect for each placement of the record
void __cdecl MakePlacedEffects(CActBase * parent, PlacementList * param) {
	UINT i;
	PlacementRecord * placement = param->placements;
	for (i = 0; i < param->count; i++, placement++) {
		new CPlacedEffect(parent, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)0x9010, placement);
	}
}
