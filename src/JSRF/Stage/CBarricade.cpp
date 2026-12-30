/* CBarricade: an animated effect model with collision, made per placement */

#include "CBarricade.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00216E28
// The collider's six spheres and the collider
static ColliderSpherePart g_barricadeSphereParts[6] = {
	{ { { -7.5f, 42.5f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 0 },
	{ { { 7.5f, 42.5f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 1 },
	{ { { -7.5f, 25.0f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 2 },
	{ { { 7.5f, 25.0f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 3 },
	{ { { -7.5f, 7.5f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 4 },
	{ { { 7.5f, 7.5f, 0.0f }, 7.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, 5 }
};
// Address: 0x00216F00
static ColliderSphere g_barricadeSphere = { g_barricadeSphereParts, 6, { { 0.0f, 35.0f, 0.0f }, 35.0f } };

// Address: 0x000D5E60
CBarricade::CBarricade(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PlacementRecord * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->position = placement->position;
	this->angles = placement->angles;
	this->counter = 0;
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_BARRICADE, 0, 0);
	this->model = file->models[0];
	this->animation = file->animations[0];
	this->frame = 0.0f;
	PushMatrix();
	TranslateCoord(&this->position);
	RotateCoord(&this->angles.x, 0);
	this->objectCollision.collision = g_collisionManager.MakeObject(file->collisions[0], -1);
	this->query.collider = g_collisionManager.createColliderSphere(&g_barricadeSphere);
	g_collisionManager.TransformSphereCollider(this->query.collider, &g_barricadeSphere);
	this->query.mask1 = 1 << eCOLLIDERTYPE_BARRICADE;
	this->query.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY) | (1 << eCOLLIDERTYPE_KNOCKEDENEMY);
	this->query.results = NULL;
	PopMatrix();
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000D5FA0
CBarricade::~CBarricade() {
	if (this->query.collider != NULL) {
		g_collisionManager.freeCollider(this->query.collider);
	}
	if (this->objectCollision.collision != NULL) {
		g_collisionManager.RemoveObject(this->objectCollision.collision);
	}
}

// Address: 0x000D6020
// While the player is near, registers the object's collision. Queries the collider and plays the animation once.
void CBarricade::Exec0Default() {
	TICK_EVERY(this);
	if (vDist(&g_missionPlayer->playerPosition, &this->position) < 100.0f) {
		g_collisionManager.registerObjectCollisions(&this->objectCollision);
	}
	g_collisionManager.addColliderSphereQuery(&this->query);
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (g_frame && this->counter > 0) {
		this->counter--;
	}
}

// Address: 0x000D6090
// On a touch, makes an effect and a sound at the edge of the touched sphere, in the contact's direction
void CBarricade::Exec1Default() {
	D3DVECTOR point;
	ColliderResult * hit = this->query.results;
	// once per frame
	if (hit != NULL && g_frame) {
		point = this->query.collider->parts[hit->selfSubtype].sphere.centre;
		vAddProd(&point, &hit->normal, this->query.collider->parts[hit->selfSubtype].sphere.radius);
		if (this->counter <= 0) {
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->CreateEffect(eEFFECT_BARRICADE, &point, NULL);
			}
			this->counter = 0x3C;
		}
		g_missionPlayer->RequestSound(eSFXFILE_E_CMN, 7, &point);
	}
}

// Address: 0x000D6130
void CBarricade::DrawListDefault(unsigned phase) {
	TranslateCoord(&this->position);
	if (phase == eDRAWPHASE_DEPTH2) {
		D3DVECTOR4 vertex;
		TransformVertex((D3DVECTOR *)&vertex, NULL);
		this->m_fZ = vertex.z;
		return;
	}
	RotateCoord(&this->angles.x, 0);
	this->model->stage1VOffset = this->light;
	this->model->Draw(this->animation, this->frame);
}

// Address: 0x000D6190
void CBarricade::DrawListFreezeCam(unsigned phase) {
	TranslateCoord(&this->position);
	if (phase == eDRAWPHASE_DEPTH2) {
		D3DVECTOR4 vertex;
		TransformVertex((D3DVECTOR *)&vertex, NULL);
		this->m_fZ = vertex.z;
		return;
	}
	RotateCoord(&this->angles.x, 0);
	this->model->Draw(this->animation, this->frame);
	{ extern float g_drawStep; AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }
}

// Address: 0x000D6200
// Makes an effect for each placement of the record
void __cdecl MakeBarricade(CActBase * parent, PlacementList * list) {
	UINT i;
	PlacementRecord * placement = list->placements;
	for (i = 0; i < list->count; i++, placement++) {
		new CBarricade(parent, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), eACTFLAG_SORTED2, placement);
	}
}
