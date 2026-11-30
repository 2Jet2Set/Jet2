/* JSRF Decompilation: JSRF/CPlacedModel.cpp
Object 0x000D5E60-0x000D62BD: the effect CPlacedModel (vtable 0x001CE5B0)
and the factory that makes one per placement (0x000D6200).

Evidence for the edges. The previous object (TrailWalkerStates) ends with the
state function 0x000D5E20 and its switch tables; 0x000D5E60 is the
constructor of CPlacedModel (it stores the vtable 0x001CE5B0, 0xA0 bytes,
which the factory 0x000D6200 allocates). The destructor 0x000D5FA0, the slots
0x000D6020, 0x000D6090, 0x000D6130 and 0x000D6190, and the factory follow;
the scalar deleting destructor 0x000D62A0 (slot 0) ends the object at
0x000D62BD. The function after it, 0x000D62C0, is the first function of the
next object. The constructor and the destructor share the exception handler
0x00188B88. The sphere data (0x00216E28, 0x00216F00) follows the table of
states of TrailWalkerStates.
*/

#include "CPlacedModel.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"

// The six spheres of the collider and the collider itself
// Address: 0x00216E28
static ColliderSpherePart g_placedModelSpheres[6] = {
	{ { -7.5f, 42.5f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 0 },
	{ { 7.5f, 42.5f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 1 },
	{ { -7.5f, 25.0f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 2 },
	{ { 7.5f, 25.0f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 3 },
	{ { -7.5f, 7.5f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 4 },
	{ { 7.5f, 7.5f, 0.0f, 7.5f }, { 0.0f, 0.0f, 0.0f }, 9, 5 }
};
// Address: 0x00216F00
static ColliderSphere g_placedModelSphere = { g_placedModelSpheres, 6, { 0.0f, 35.0f, 0.0f, 35.0f } };

// Address: 0x000D5E60
// Status: matching
CPlacedModel::CPlacedModel(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, EffectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->position = placement->position;
	this->angles = placement->angles;
	this->counter = 0;
	PlacedModelFile * file = (PlacedModelFile *)FileGet(eFILETYPE_ENEMY, 0x11, 0, 0);
	this->model = file->models[0];
	this->animation = file->animations[0];
	this->frame = 0.0f;
	PushMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateCoord(&this->angles.x, 0);
	this->objectCollision.collision = g_collisionManager.MakeObject(file->collisions[0], -1);
	this->query.collider = g_collisionManager.createColliderSphere(&g_placedModelSphere);
	g_collisionManager.setupSphereCollider(this->query.collider, &g_placedModelSphere);
	this->query.mask1 = 0x200;
	this->query.mask2 = 7;
	this->query.results = NULL;
	PopMatrix();
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000D5FA0
// Status: matching
CPlacedModel::~CPlacedModel() {
	if (this->query.collider != NULL) {
		g_collisionManager.freeCollider(this->query.collider);
	}
	if (this->objectCollision.collision != NULL) {
		g_collisionManager.RemoveNode(this->objectCollision.collision);
	}
}

// Address: 0x000D6020
// Status: matching
// Registers the object collision while the player is near, queries the
// collider and plays the animation without looping.
void CPlacedModel::Exec0Default() {
	if (vDist(&g_missionPlayer->playerPosition, &this->position) < 100.0f) {
		g_collisionManager.registerObjectCollisions(&this->objectCollision);
	}
	g_collisionManager.addColliderSphereQuery(&this->query);
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	if (this->counter > 0) {
		this->counter--;
	}
}

// Address: 0x000D6090
// Status: matching
// When something touched the collider, makes an effect and a sound at the
// point of the touched sphere that the contact direction moves out of it.
void CPlacedModel::Exec1Default() {
	D3DVECTOR point;  // declared ahead of the hit pointer: fixes the stack layout and registers
	ColliderHit * hit = (ColliderHit *)this->query.results;
	if (hit != NULL) {
		// The sphere of a part is its first four floats; a part has nine.
		point = *(D3DVECTOR *)((BYTE *)this->query.collider->parts + hit->part * 0x24);
		vAddProd(&point, &hit->direction, *(float *)((BYTE *)this->query.collider->parts + hit->part * 0x24 + 0xC));
		if (this->counter <= 0) {
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
			if (effects != NULL) {
				effects->CreateEffect(0x44, &point, NULL);
			}
			this->counter = 0x3C;
		}
		g_missionPlayer->RequestSound(0x22, 7, &point);
	}
}

// Address: 0x000D6130
// Status: matching
void CPlacedModel::DrawListDefault(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	if (phase == 7) {
		float vertex[4];
		TransformVertex(vertex, NULL);
		this->m_fZ = vertex[2];
		return;
	}
	RotateCoord(&this->angles.x, 0);
	*(DWORD *)&this->model->stage1AlphaOffset = *(DWORD *)&this->light;
	this->model->Draw(this->animation, this->frame);
}

// Address: 0x000D6190
// Status: matching
void CPlacedModel::DrawListFreezeCam(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	if (phase == 7) {
		float vertex[4];
		TransformVertex(vertex, NULL);
		this->m_fZ = vertex[2];
		return;
	}
	RotateCoord(&this->angles.x, 0);
	this->model->Draw(this->animation, this->frame);
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000D6200
// Status: matching
// Makes an effect for each placement of the record.
void __cdecl MakePlacements(CActBase * parent, PlacementList * list) {
	UINT i;
	EffectPlacement * placement = list->placements;
	for (i = 0; i < list->count; i++, placement++) {
		new CPlacedModel(parent, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0x100, placement);
	}
}

// Address: 0x000D62A0
// Status: matching
// CPlacedModel::`scalar_deleting_destructor', generated with the vtable.
