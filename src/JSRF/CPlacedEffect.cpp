/* JSRF Decompilation: JSRF/CPlacedEffect.cpp
Object 0x000DB3E0-0x000DB83D: the effect CPlacedEffect (vtable 0x001CE740, 0x80
bytes) and the factory that makes one per placement (0x000DB780).

Evidence for the edges. The previous object ends with the methods of the class
with the vtable 0x001CE6F8 (its scalar deleting destructor 0x000DB310, the
slots 0x000DB330 and 0x000DB3D0), which end at 0x000DB3DB; 0x000DB3E0 is the
constructor of CPlacedEffect (it stores the vtable 0x001CE740 and the
exception handler 0x00188D28, which the destructor 0x000DB520 shares). The
slots 0x000DB580, 0x000DB5B0 and 0x000DB690 and the factory 0x000DB780
(handler 0x00188D4B, allocates 0x80 bytes)
follow, and the scalar deleting destructor 0x000DB820 (slot 0) ends the object
at 0x000DB83D. The function after it, 0x000DB840, is the sound callback of the
next object (its switch tables are at 0x000DB8A4 and 0x000DB8C0). The slot 15
of the vtable is the inline DrawListUncoveredPause folded into 0x000B3DE0. The
class is the sibling of CPlacedModel (CPlacedModel): the same file entry
(FileGet(eFILETYPE_ENEMY, 0x11, 0, 0)), the same placement records and the
same factory, with three models instead of one. It has no data of its own.
*/

#include "CPlacedEffect.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"

// Address: 0x000DB3E0
// Status: matching
CPlacedEffect::CPlacedEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, EffectPlacement * placement)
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
// Status: matching
CPlacedEffect::~CPlacedEffect() {
	if (this->objectCollision.collision != NULL) {
		g_collisionManager.RemoveNode(this->objectCollision.collision);
	}
}

// Address: 0x000DB580
// Status: matching
void CPlacedEffect::Exec0Default() {
	g_collisionManager.registerObjectCollisions(&this->objectCollision);
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000DB5B0
// Status: matching
void CPlacedEffect::DrawListDefault(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 3:
		RotateCoord(&this->angles.x, 0);
		*(DWORD *)&this->model1->stage1AlphaOffset = *(DWORD *)&this->light;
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
// Status: matching
void CPlacedEffect::DrawListFreezeCam(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 3:
		RotateCoord(&this->angles.x, 0);
		*(DWORD *)&this->model1->stage1AlphaOffset = *(DWORD *)&this->light;
		this->model1->Draw(0, 0);
		break;
	case 2: {
		float vertex[4];
		TransformVertex(vertex, NULL);
		this->m_fZ = vertex[2];
		break;
	}
	case 0xD:
		addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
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
// Status: matching
// Makes an effect for each placement of the record.
void __cdecl MakePlacedEffects(CActBase * parent, PlacementList * param) {
	UINT i;
	EffectPlacement * placement = param->placements;
	for (i = 0; i < param->count; i++, placement++) {
		new CPlacedEffect(parent, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0x9010, placement);
	}
}

// Address: 0x000DB820
// Status: matching
// CPlacedEffect::`scalar_deleting_destructor', generated with the vtable.
