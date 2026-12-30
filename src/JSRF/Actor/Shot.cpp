/* Objects thrown by mission enemies: CShot and its four kinds. They draw a blended model and start effects on
a contact or when their time is up. */

#include <string.h>
#include "Shot.hpp"
#include "../Files/Files.hpp"
#include "../Stage/Explosion.hpp"
#include "../Files/FileManager.hpp" // EnemyFile
#include "../Core/TickRate.hpp"

void MakeExplosion(CActBase * parent, D3DVECTOR * position, UINT kind);

// Address: 0x000C4CF0
// Normalizes the direction and keeps its heading as angles. Deletes itself if there's no direction.
CShot::CShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_SORTED3);
	this->destination = *position;
	this->position = *position;
	this->direction = *direction;
	if (vNormalizedEx(&this->direction, &this->direction) != 0.0f) {
		g_missionGeometry->TurnTowards(this->angles, &this->direction, 0x8000);
	} else {
		memset(&this->direction, 0, sizeof(D3DVECTOR));
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	this->spin = 0;
	this->hit = 0;
	this->collisionsOn = 1;
	this->framesLeft = 0xB4;
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = eSURFACEMASK_ALL & ~(eSURFACE_ENEMYFLOOR | eSURFACE_ENEMYWALL);
	this->cylinderQuery.collider = this->cylinder = g_collisionManager.createColliderCylinder(&g_shotCylinder);
	this->cylinderQuery.results = NULL;
	this->cylinderQuery.mask1 = 1 << eCOLLIDERTYPE_SHOT;
	this->cylinderQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
}

// Address: 0x000C4E50
CShot::~CShot() {
	if (this->cylinder != NULL) {
		g_collisionManager.freeCollider(this->cylinder);
	}
}

inline void CShot::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CShot::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

void CRifleShot::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_SHOTHIT, &this->position, &this->hitNormal);
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

void CHayashiShot::DrawModel() {
	g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
}

void CTankShell::DrawModel() {
	g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
}

void CHeliShot::DrawModel() {
	g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
}

// Address: 0x000C4EB0
// Moves, counts the frames down and, while collisions are on, queries the stage, the objects and the cylinder along
// the move
void CShot::Exec0Default() {
	TICK_EVERY(this);
	this->Advance();
	if (g_frame && --this->framesLeft == 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else if (this->collisionsOn != 0) {
		D3DVECTOR points[2];
		points[0] = this->position;
		points[1] = this->destination;
		g_collisionManager.PointsBounds(&this->query.bounds, points, 2);
		g_collisionManager.addQuery(&this->query, -1);
		vDiff(&points[1], &points[1], &points[0]);
		vProd(&points[1], &points[1], 0.5f);
		ColliderCylinder * cylinder = this->cylinder;
		cylinder->bounds.radius = vNorm(&points[1]) + cylinder->parts->radius;
		vAdd(&points[0], &points[1]);
		cylinder = this->cylinder;
		vDiff(&cylinder->parts->velocity, &points[0], &cylinder->bounds.centre);
		// per-frame move, which is what the objects it hits expect
		vProd(&cylinder->parts->velocity, &cylinder->parts->velocity, 1.0f / g_step);
		this->cylinder->bounds.centre = points[0];
		this->cylinder->parts->from = this->destination;
		this->cylinder->parts->to = this->position;
		g_collisionManager.addColliderCylinderQuery(&this->cylinderQuery);
	} else {
		this->query.results.stageResultCnt = 0;
		this->query.results.objectResultCnt = 0;
		this->cylinderQuery.results = NULL;
	}
	this->spin += TickWhole(TickRest(this, 0), 0xCCC);
}

// Address: 0x000C5040
// Stops at the first contact on the way to the destination and keeps its normal
void CShot::Exec1Default() {
	if (this->cylinderQuery.results != NULL) {
		// a defect: hitNormal stays unset, and OnHit gives it to the effect
		this->hit = 1;
	} else if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		void * record;
		D3DVECTOR from = this->position;
		D3DVECTOR to = this->destination;
		SegmentHits probe;
		if (g_collisionManager.TraceSegment(&this->query.results, &from, &to, &probe, eSURFACEMASK_ALL, -1)) {
			if (g_collisionManager.NearestContact(&probe, &record) == 0) {
				this->destination = ((SegmentStageHit *)record)->point;
				this->hitNormal = ((SegmentStageHit *)record)->normal;
			} else {
				this->destination = ((SegmentObjectHit *)record)->point;
				this->hitNormal = ((SegmentObjectHit *)record)->normal;
			}
			this->hit = 1;
		}
	}
	this->position = this->destination;
	this->OnHit();
}

// Address: 0x000C5170
// Draws at the position, turned to the heading and spun. The sort depth is the transformed origin.
void CShot::DrawListDefault(unsigned phase) {
	TranslateCoord(&this->position);
	if (phase == eDRAWPHASE_DEPTH3) {
		D3DVECTOR transformed;
		TransformVertex(&transformed, NULL);
		this->m_fZ = transformed.z;
		return;
	}
	RotateY(this->angles[1] + 0x8000);
	RotateX(this->angles[0]);
	RotateZ(this->spin);
	this->DrawModel();
}

// Address: 0x000C51D0
// Model 3 of enemy file 0x12, effect 0x1D
CRifleShot::CRifleShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CShot(lpParent, ActID, Flags, position, direction) {
	this->model = ((EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0))->models[3];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_MUZZLEFLASH, position, direction);
	}
}

// Address: 0x000C5270
inline void CRifleShot::DrawModel() {
	g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
}

// Address: 0x000C52E0
// Model 1 of enemy file 0x12, effect 0x2D
CHeliShot::CHeliShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CShot(lpParent, ActID, Flags, position, direction) {
	this->model = ((EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0))->models[1];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_HELISHOT, position, direction);
	}
}

// Address: 0x000C5380
inline void CHeliShot::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_SHOTHIT, &this->position, &this->hitNormal);
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C53D0
// Model 2 of enemy file 0x12, 300 frames, a thicker collider, effect 0x2A
CTankShell::CTankShell(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CShot(lpParent, ActID, Flags, position, direction) {
	this->model = ((EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0))->models[2];
	this->framesLeft = 300;
	this->cylinder->parts->radius = 2.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_TANKSHELL, position, direction);
	}
}

// Address: 0x000C5490
inline void CTankShell::Advance() {
	vAddProd(&this->destination, &this->direction, 3.7037036f * g_step);
}

// Address: 0x000C54B0
// Starts MakeExplosion's effect and sound 0x2B
inline void CTankShell::OnHit() {
	if (this->hit != 0) {
		MakeExplosion(NULL, &this->position, eEXPLOSION_SMALL);
		g_missionPlayer->RequestSound(eSFXFILE_E_TANK, 3, &this->position);
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C5500
// Model 1 of enemy file 0x12, effect 0x28 at the position and 0x29 two direction lengths behind it
CHayashiShot::CHayashiShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CShot(lpParent, ActID, Flags, position, direction) {
	this->model = ((EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0))->models[1];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_HAYASHISHOT, position, direction);
	}
	D3DVECTOR behind = *position;
	vAddProd(&behind, direction, -2.0f);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_HAYASHISHOTBACK, &behind, NULL);
	}
}

// Address: 0x000C55F0
inline void CHayashiShot::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

// Address: 0x000C5610
inline void CHayashiShot::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_SHOTHIT, &this->position, &this->hitNormal);
		}
		g_missionPlayer->RequestSound(eSFXFILE_E_HAYA_G, 0x10, &this->position);
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C5670
void __cdecl SpawnShot(CActBase * parent, D3DVECTOR * position, D3DVECTOR * direction, UINT kind) {
	if (parent == NULL) {
		parent = g_lpActMan->GetAction(eACTID_MISSION);
	}
	switch (kind) {
	case eSHOT_RIFLE:
		new CRifleShot(parent, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
		break;
	case eSHOT_HELI:
		new CHeliShot(parent, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
		break;
	case eSHOT_TANKSHELL:
		new CTankShell(parent, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
		break;
	case eSHOT_HAYASHI:
		new CHayashiShot(parent, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
		break;
	}
}

inline void CRifleShot::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

inline void CHeliShot::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

// Address: 0x002161CC
ColliderCylinderPart g_shotCylinderParts[1] = {
	{ { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f }, 1.0f, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SHOT, 0 }
};

// Address: 0x002161FC
ColliderCylinder g_shotCylinder = { g_shotCylinderParts, 1, { { 0.0f, 0.0f, 0.0f }, 4.0f } };
