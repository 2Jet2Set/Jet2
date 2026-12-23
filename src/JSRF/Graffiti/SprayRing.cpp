/* CSprayRing: a ring with a radius of 8.0 that grows and fades around a position */

#include "SprayRing.hpp"
#include "../CMusashi.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00219260
// The three collider spheres and the collider
static ColliderSpherePart g_sprayRingSpheres[3] = {
	{ { 0.0f, 0.0f, 0.0f, 1.5f }, { 0.0f, 0.0f, 0.0f }, 6, 0xC },
	{ { 0.0f, 0.0f, 0.0f, 1.5f }, { 0.0f, 0.0f, 0.0f }, 6, 0xC },
	{ { 0.0f, 0.0f, 0.0f, 1.5f }, { 0.0f, 0.0f, 0.0f }, 6, 0xC }
};
// Address: 0x002192CC
static ColliderSphere g_sprayRingSphere = { g_sprayRingSpheres, 3, { 0.0f, 0.0f, 0.0f, 4.5f } };

// Address: 0x002192E4
// The ring's three corners, transformed to the action's position
static D3DVECTOR g_sprayRingCorners[3] = {
	{ 0.0f, 0.0f, 0.0f },
	{ -3.0f, 0.0f, 0.0f },
	{ 3.0f, 0.0f, 0.0f }
};

// Address: 0x000EAD20
CSprayRing::CSprayRing(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 0xC, 0, 0);
	this->model = file->models[5];
	this->position = *position;
	this->radiusFade.x = 0.0f;
	this->radiusFade.y = 1.0f;
	this->radiusFade.z = 0.0f;
	this->body.collider = g_collisionManager.createColliderSphere(&g_sprayRingSphere);
	this->body.mask1 = 0x40;
	this->body.mask2 = 0x400;
}

// Address: 0x000EB200
// Grows the ring and keeps the spheres on it while visible. Fades from frame 200, deleted with its children at 300.
void CSprayRing::Exec0Default() {
	TICK_EVERY(this);
	float radius = this->radiusFade.x + 1.1574074f * g_step;
	this->radiusFade.x = radius;
	if (radius > 300.0f) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else if (radius > 200.0f) {
		this->radiusFade.y = 1.0f - (radius - 200.0f) * 0.01f;
	}
	if (this->radiusFade.y > 0.5f) {
		this->PlaceColliderSpheres();
	}
}

inline void CSprayRing::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CSprayRing::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CSprayRing::Exec1Default() {
}

// Address: 0x000EADE0
CSprayRing::~CSprayRing() {
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000EAE40
// Pass 11 draws the model at the action's position with CMusashi's vertex shader from context 0x548
void CSprayRing::DrawListDefault(unsigned phase) {
	if (phase == 0xB) {
		CVertexShader * shader = g_lpMusashi->listShader_MAYBE;
		if (g_lighting != FALSE) {
			g_lighting = FALSE;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		SetTranslateTransformedCoord(&this->position.x);
		if (shader->SelectShader() >= 0) {
			D3DVECTOR4 first;
			D3DVECTOR4 second;
			first.x = 0.0f;
			first.y = 0.0f;
			first.z = 0.0f;
			first.w = this->radiusFade.x;
			second.x = 1.0f;
			second.y = 1.0f;
			second.z = 1.0f;
			second.w = this->radiusFade.y;
			shader->SetShaderConstant(0, &first, 1);
			shader->SetShaderConstant(1, &second, 1);
			shader->SetShaderConstant(2, NULL, 2);
			shader->SetShaderConstant(6, NULL, 3);
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			if (g_texIndexPerStage[0] != this->model->GetPartTexture(this->model->meshes->parts->partTextureIndex)) {
				g_texIndexPerStage[0] = this->model->GetPartTexture(this->model->meshes->parts->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, this->model->GetPartTexture(this->model->meshes->parts->partTextureIndex));
			}
			this->model->entryList->DrawBufferEntry(this->model->meshes->entry);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			shader->ClearShaderHandle();
		}
	}
}

// Address: 0x000EAFC0
// Turns the ring toward the player and places the three collider spheres. The first sits on the ring's first corner,
// the other two are pushed out from the action's position by the radius plus 8.0.
void CSprayRing::PlaceColliderSpheres() {
	ColliderSpherePart * parts = this->body.collider->parts;
	D3DVECTOR direction;
	D3DVECTOR first;
	D3DVECTOR second;
	D3DVECTOR third;
	vDiff(&direction, &g_missionPlayer->playerPosition, &this->position);
	int angle = ATan(direction.x, direction.z);
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateY(angle);
	float reach = this->radiusFade.x + 8.0f;
	TranslateZ(reach);
	TransformVertex(&first.x, &g_sprayRingCorners[0].x);
	TransformVertex(&second.x, &g_sprayRingCorners[1].x);
	TransformVertex(&third.x, &g_sprayRingCorners[2].x);
	PopMatrix();
	*(D3DVECTOR *)&this->body.collider->bounds = first;
	vNormalized(&parts[0].offset, &direction);
	*(D3DVECTOR *)&parts[0].sphere = first;
	vDiff(&direction, &second, &this->position);
	vMultNorm(&direction, &direction, this->radiusFade.x + 8.0f);
	vSum(&second, &this->position, &direction);
	vNormalized(&parts[1].offset, &direction);
	*(D3DVECTOR *)&parts[1].sphere = second;
	vDiff(&direction, &third, &this->position);
	vMultNorm(&direction, &direction, this->radiusFade.x + 8.0f);
	vSum(&third, &this->position, &direction);
	vNormalized(&parts[2].offset, &direction);
	*(D3DVECTOR *)&parts[2].sphere = third;
	g_collisionManager.addColliderSphereQuery(&this->body);
}

// Address: 0x000EB160
void __cdecl MakeSprayRing(CFlock * object, D3DVECTOR * position) {
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		new CSprayRing(object, (eACTID)id, (eACTFLAG)0x800, position);
	}
}

