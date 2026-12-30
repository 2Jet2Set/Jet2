/* CShockRing: a ring with a radius of 8.0 that grows and fades around a position */

#include "ShockRing.hpp"
#include "../CMusashi.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00219260
// The three collider spheres and the collider
static ColliderSpherePart g_shockRingSpheres[3] = {
	{ { { 0.0f, 0.0f, 0.0f }, 1.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_EXPLOSION, eENEMY_ROBO },
	{ { { 0.0f, 0.0f, 0.0f }, 1.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_EXPLOSION, eENEMY_ROBO },
	{ { { 0.0f, 0.0f, 0.0f }, 1.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_EXPLOSION, eENEMY_ROBO }
};
// Address: 0x002192CC
static ColliderSphere g_shockRingSphere = { g_shockRingSpheres, 3, { { 0.0f, 0.0f, 0.0f }, 4.5f } };

// Address: 0x002192E4
// The ring's three corners, transformed to the action's position
static D3DVECTOR g_shockRingCorners[3] = {
	{ 0.0f, 0.0f, 0.0f },
	{ -3.0f, 0.0f, 0.0f },
	{ 3.0f, 0.0f, 0.0f }
};

// Address: 0x000EAD20
CShockRing::CShockRing(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_ROBO, 0, 0);
	this->model = file->models[5];
	this->position = *position;
	this->radius = 0.0f;
	this->alpha = 1.0f;
	this->unused_0x58 = 0.0f;
	this->body.collider = g_collisionManager.createColliderSphere(&g_shockRingSphere);
	this->body.mask1 = 1 << eCOLLIDERTYPE_EXPLOSION;
	this->body.mask2 = 1 << eCOLLIDERTYPE_MANIKIN;
}

// Address: 0x000EB200
// Grows the ring and keeps the spheres on it while visible. Fades from frame 200, deleted with its children at 300.
void CShockRing::Exec0Default() {
	TICK_EVERY(this);
	float radius = this->radius + 1.1574074f * g_step;
	this->radius = radius;
	if (radius > 300.0f) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else if (radius > 200.0f) {
		this->alpha = 1.0f - (radius - 200.0f) * 0.01f;
	}
	if (this->alpha > 0.5f) {
		this->PlaceColliderSpheres();
	}
}

inline void CShockRing::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CShockRing::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CShockRing::Exec1Default() {
}

// Address: 0x000EADE0
CShockRing::~CShockRing() {
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000EAE40
// Pass 11 draws the model at the action's position with CMusashi's vertex shader from context 0x548
void CShockRing::DrawListDefault(unsigned phase) {
	if (phase == eDRAWPHASE_BLENDED3) {
		CVertexShader * shader = g_lpMusashi->shockRingShader;
		SET_LIGHTING(FALSE);
		TranslateCoord(&this->position);
		if (shader->SelectShader() >= 0) {
			D3DVECTOR4 first;
			D3DVECTOR4 second;
			first.x = 0.0f;
			first.y = 0.0f;
			first.z = 0.0f;
			first.w = this->radius;
			second.x = 1.0f;
			second.y = 1.0f;
			second.z = 1.0f;
			second.w = this->alpha;
			shader->SetShaderConstant(0, &first, 1);
			shader->SetShaderConstant(1, &second, 1);
			shader->SetShaderConstant(2, NULL, eSHADERCONSTANT_TRANSFORM);
			shader->SetShaderConstant(6, NULL, eSHADERCONSTANT_PROJECTION);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			SET_TEXTURE(0, this->model->GetPartTexture(this->model->meshes->parts->partTextureIndex));
			this->model->entryList->DrawBufferEntry(this->model->meshes->entry);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			shader->ClearShaderHandle();
		}
	}
}

// Address: 0x000EAFC0
// Turns the ring toward the player and places the three collider spheres. The first sits on the ring's first corner,
// the other two are pushed out from the action's position by the radius plus 8.0.
void CShockRing::PlaceColliderSpheres() {
	ColliderSpherePart * parts = this->body.collider->parts;
	D3DVECTOR direction;
	D3DVECTOR first;
	D3DVECTOR second;
	D3DVECTOR third;
	vDiff(&direction, &g_missionPlayer->playerPosition, &this->position);
	int angle = ATan(direction.x, direction.z);
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(angle);
	float reach = this->radius + 8.0f;
	TranslateZ(reach);
	TransformVertex(&first, &g_shockRingCorners[0]);
	TransformVertex(&second, &g_shockRingCorners[1]);
	TransformVertex(&third, &g_shockRingCorners[2]);
	PopMatrix();
	this->body.collider->bounds.centre = first;
	vNormalized(&parts[0].velocity, &direction);
	parts[0].sphere.centre = first;
	vDiff(&direction, &second, &this->position);
	vMultNorm(&direction, &direction, this->radius + 8.0f);
	vSum(&second, &this->position, &direction);
	vNormalized(&parts[1].velocity, &direction);
	parts[1].sphere.centre = second;
	vDiff(&direction, &third, &this->position);
	vMultNorm(&direction, &direction, this->radius + 8.0f);
	vSum(&third, &this->position, &direction);
	vNormalized(&parts[2].velocity, &direction);
	parts[2].sphere.centre = third;
	g_collisionManager.addColliderSphereQuery(&this->body);
}

// Address: 0x000EB160
void __cdecl MakeShockRing(CMissionObject * object, D3DVECTOR * position) {
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		new CShockRing(object, (eACTID)id, eACTFLAG_BLENDED3, position);
	}
}
