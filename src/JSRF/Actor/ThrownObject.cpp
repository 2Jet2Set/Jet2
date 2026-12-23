/* Objects thrown by mission enemies: CThrownObject and its four kinds. They draw a blended model and start effects on
a contact or when their time is up. */

#include <string.h>
#include "ThrownObject.hpp"
#include "../Files/Files.hpp"
#include "../Files/FileManager.hpp" // PeopleRecord
#include "../Core/TickRate.hpp"

void MakeMissionObject(CActBase * parent, D3DVECTOR * position, UINT kind);

// Address: 0x000C4CF0
// Normalizes the direction and keeps its heading as angles. Deletes itself if there's no direction.
CThrownObject::CThrownObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x1000);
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
	this->query.mask = 0xF3FF;
	this->cylinderQuery.collider = this->cylinder = g_collisionManager.createColliderCylinder(&g_thrownCylinder);
	this->cylinderQuery.results = NULL;
	this->cylinderQuery.mask1 = 0x100;
	this->cylinderQuery.mask2 = 1;
}

// Address: 0x000C4E50
CThrownObject::~CThrownObject() {
	if (this->cylinder != NULL) {
		g_collisionManager.freeCollider(this->cylinder);
	}
}

inline void CThrownObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CThrownObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

void CThrownKind0::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x1F, &this->position, &this->hitNormal);
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

void CThrownKind3::DrawModel() {
	g_pMGameGLInterface->SetCullMode(0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 1);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	g_pMGameGLInterface->SetCullMode(1);
}

void CThrownKind2::DrawModel() {
	g_pMGameGLInterface->SetCullMode(0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 1);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	g_pMGameGLInterface->SetCullMode(1);
}

void CThrownKind1::DrawModel() {
	g_pMGameGLInterface->SetCullMode(0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 1);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	g_pMGameGLInterface->SetCullMode(1);
}

// Address: 0x000C4EB0
// Moves, counts the frames down and, while collisions are on, queries the stage, the objects and the cylinder along
// the move
void CThrownObject::Exec0Default() {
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
		cylinder->radius = vNorm(&points[1]) + cylinder->parts->radius;
		vAdd(&points[0], &points[1]);
		cylinder = this->cylinder;
		vDiff(&cylinder->parts->offset, &points[0], &cylinder->centre);
		// per-frame move, which is what the objects it hits expect
		vProd(&cylinder->parts->offset, &cylinder->parts->offset, 1.0f / g_step);
		this->cylinder->centre = points[0];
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
void CThrownObject::Exec1Default() {
	if (this->cylinderQuery.results != NULL) {
		this->hit = 1;
	} else if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		void * record;
		D3DVECTOR from = this->position;
		D3DVECTOR to = this->destination;
		SegmentHits probe;
		if (g_collisionManager.TraceSegment(&this->query.results, &from, &to, &probe, 0xFFFF, -1)) {
			if (g_collisionManager.NearestContact(&probe, &record) == 0) {
				this->destination = ((SegmentStageHit *)record)->point;
				this->hitNormal = ((SegmentStageHit *)record)->normal;
			} else {
				this->destination = ((SegmentObjectHit *)record)->tri.point;
				this->hitNormal = ((SegmentObjectHit *)record)->tri.normal;
			}
			this->hit = 1;
		}
	}
	this->position = this->destination;
	this->OnHit();
}

// Address: 0x000C5170
// Draws at the position, turned to the heading and spun. The sort depth is the transformed origin.
void CThrownObject::DrawListDefault(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	if (phase == 12) {
		D3DVECTOR transformed;
		TransformVertex(&transformed.x, NULL);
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
CThrownKind0::CThrownKind0(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CThrownObject(lpParent, ActID, Flags, position, direction) {
	this->model = ((PeopleRecord *)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0))->models[3];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x1D, position, direction);
	}
}

// Address: 0x000C5270
inline void CThrownKind0::DrawModel() {
	g_pMGameGLInterface->SetCullMode(0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 1);
	this->model->Draw(0, 0);
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	g_pMGameGLInterface->SetCullMode(1);
}

// Address: 0x000C52E0
// Model 1 of enemy file 0x12, effect 0x2D
CThrownKind1::CThrownKind1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CThrownObject(lpParent, ActID, Flags, position, direction) {
	this->model = ((PeopleRecord *)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0))->models[1];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x2D, position, direction);
	}
}

// Address: 0x000C5380
inline void CThrownKind1::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x1F, &this->position, &this->hitNormal);
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C53D0
// Model 2 of enemy file 0x12, 300 frames, a thicker collider, effect 0x2A
CThrownKind2::CThrownKind2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CThrownObject(lpParent, ActID, Flags, position, direction) {
	this->model = ((PeopleRecord *)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0))->models[2];
	this->framesLeft = 300;
	this->cylinder->parts->radius = 2.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x2A, position, direction);
	}
}

// Address: 0x000C5490
inline void CThrownKind2::Advance() {
	vAddProd(&this->destination, &this->direction, 3.7037036f * g_step);
}

// Address: 0x000C54B0
// Starts MakeMissionObject's effect and sound 0x2B
inline void CThrownKind2::OnHit() {
	if (this->hit != 0) {
		MakeMissionObject(NULL, &this->position, 1);
		g_missionPlayer->RequestSound(0x2B, 3, &this->position);
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C5500
// Model 1 of enemy file 0x12, effect 0x28 at the position and 0x29 two direction lengths behind it
CThrownKind3::CThrownKind3(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CThrownObject(lpParent, ActID, Flags, position, direction) {
	this->model = ((PeopleRecord *)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0))->models[1];
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x28, position, direction);
	}
	D3DVECTOR behind = *position;
	vAddProd(&behind, direction, -2.0f);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x29, &behind, NULL);
	}
}

// Address: 0x000C55F0
inline void CThrownKind3::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

// Address: 0x000C5610
inline void CThrownKind3::OnHit() {
	if (this->hit != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x1F, &this->position, &this->hitNormal);
		}
		g_missionPlayer->RequestSound(0x25, 0x10, &this->position);
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000C5670
void __cdecl SpawnThrownObject(CActBase * parent, D3DVECTOR * position, D3DVECTOR * direction, UINT kind) {
	if (parent == NULL) {
		parent = g_lpActMan->GetAction(eACTID_MISSION);
	}
	switch (kind) {
	case 0:
		new CThrownKind0(parent, (eACTID)-1, (eACTFLAG)0, position, direction);
		break;
	case 1:
		new CThrownKind1(parent, (eACTID)-1, (eACTFLAG)0, position, direction);
		break;
	case 2:
		new CThrownKind2(parent, (eACTID)-1, (eACTFLAG)0, position, direction);
		break;
	case 3:
		new CThrownKind3(parent, (eACTID)-1, (eACTFLAG)0, position, direction);
		break;
	}
}

inline void CThrownKind0::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

inline void CThrownKind1::Advance() {
	vAddProd(&this->destination, &this->direction, 5.5555553f * g_step);
}

// Address: 0x002161CC
ColliderCylinderPart g_thrownCylinderParts[1] = {
	{ { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f }, 1.0f, { 0.0f, 0.0f, 0.0f }, 8, 0 }
};

extern ColliderCylinderPart g_thrownCylinderParts[1];
// Address: 0x002161FC
ColliderCylinder g_thrownCylinder = { g_thrownCylinderParts, 1, { { 0.0f, 0.0f, 0.0f, 4.0f } } };
