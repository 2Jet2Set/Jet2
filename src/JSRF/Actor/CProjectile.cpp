/* Projectiles thrown or dropped by the player's items: CProjectile, its three derived classes and ThrowProjectile */

#include <string.h>
#include "CProjectile.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/PlayerHelpers.hpp" // PlayerModel
#include "../Files/Files.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// This tick's vertical move. Over a frame's ticks it adds up to the 60 Hz move (the speed itself drops by gravity *
// g_step a tick).
static float FallMove(float speed, float gravity) {
	return (speed + gravity * (1.0f - g_step) * 0.5f) * g_step;
}

void  __fastcall vSub(D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);

// Address: 0x000862B0
CProjectile::CProjectile(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)0x8100;
	this->position = *position;
	this->prevPosition = *position;
	this->flightDirection = *direction;
	this->flightDirection.y = 0.0f;
	if (vNormalizedEx(&this->flightDirection, &this->flightDirection) > 0.0f) {
		this->noDirection = FALSE;
	} else {
		this->flightDirection.z = 0.0f;
		this->flightDirection.x = 0.0f;
		this->noDirection = TRUE;
	}
	this->rotationZ = 0;
	this->rotationY = 0;
	this->rotationX = 0;
	this->state = 0;
	this->stateFrames = 0;
	this->stageFrames = 0;
	this->aliveFrames = 0;
	this->model = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0xE);
	this->shadowModel = (struct PlayerModel *)FileGet(eFILETYPE_MISC, 0, 2, 0);
	this->modelAnim_MAYBE = (Progress *)FileGet(eFILETYPE_MISC, 0, 3, 0);
	this->radius = 10.0f;
	memset(&this->stageQuery, 0, sizeof(this->stageQuery));
	this->stageQuery.mask = 0xF3FF;
	this->projectileQuery.collider = g_collisionManager.createColliderSphere(&g_projectileCollider);
	this->projectileQuery.mask1 = 0x40;
	this->projectileQuery.mask2 = 0x41;
	this->projectileQuery.resultCnt = 0;
	this->blastQuery.collider = g_collisionManager.createColliderSphere(&g_blastCollider);
	this->blastQuery.mask1 = 0x40;
	this->blastQuery.mask2 = 1;
	this->blastQuery.resultCnt = 0;
}

// Tells the online game about a projectile (Mission/NetItems.cpp)
void NetItemFlies(CProjectile * projectile);
void NetItemBlast(CProjectile * projectile);
void NetItemGone(CProjectile * projectile);
void NetItemMine(const D3DVECTOR * at);

// Address: 0x00086460
CProjectile::~CProjectile() {
	NetItemGone(this);   // however it ends, the online game forgets it
	if (this->projectileQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->projectileQuery.collider);
	}
	if (this->blastQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->blastQuery.collider);
	}
}

// Address: 0x000864E0
void CProjectile::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case 0:
		this->UpdateFlight();
		NetItemFlies(this);
		return;
	case 1:
		NetItemBlast(this);
		this->state = 2;
		this->stateFrames = 0;
		PushMatrix();
		SetTranslateTransformedCoord(&this->prevPosition.x);
		g_collisionManager.setupSphereCollider(this->blastQuery.collider, &g_blastCollider);
		PopMatrix();
		{
			CEffectManager * child = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (child != NULL) {
				child->CreateEffect(0x14, &this->prevPosition, NULL);
			}
		}
		playSound(eSFXFILE_P_CMN, 0x15, &this->prevPosition);
		// fall through
	case 2:
		// the blast collides on every tick of its 36 frames
		g_collisionManager.addColliderSphereQuery(&this->blastQuery);
		if (g_frame && ++this->stateFrames > 35) {
			this->state = 3;
		}
		break;
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000865D0
void CProjectile::Exec1Default() {
	if (this->state == 0) {
		this->CheckHit();
	}
}

// Address: 0x000865E0
void CProjectile::DrawListDefault(unsigned phase) {
	if (this->state <= 1) {
		SetTranslateTransformedCoord(&this->prevPosition.x);
		switch (phase) {
		case 7: {
			D3DVECTOR v;
			TransformVertex(&v.x, NULL);
			this->m_fZ = v.z;
			return;
		}
		case 8:
			PushMatrix();
			RotateY(this->rotationY);
			RotateX(this->rotationX);
			RotateZ(this->rotationZ);
			this->model->Draw(0, 0);
			PopMatrix();
			this->DrawShadow(phase);
			return;
		case 0x11:
		case 0x12:
			RotateY(this->rotationY);
			RotateX(this->rotationX);
			RotateZ(this->rotationZ);
			this->model->Animate(0, 0);
			this->modelAnim_MAYBE->DrawAt(this->model);
			break;
		}
	}
}

// Address: 0x000866F0
void CProjectile::DrawShadow(unsigned phase) {
	PlayerModel * shadow = this->shadowModel;
	TransformNormal(&shadow->shadowDirection.x, &this->moveDirection.x);
	shadow->shaderValues[2] = 70.0f;
	shadow->alphaOverride = 1.0f;
	shadow->DrawAt(this->model);
}

// Address: 0x00086730
// Moves out of the stage on contact and updates the direction of the last move. After 120 frames a contact counts as
// a hit.
void CProjectile::PushOutOfStage() {
	void * hit;
	SegmentHits probe;
	if (g_frame) this->stageFrames++;
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0) {
		if (g_collisionManager.TraceSphere(&this->stageQuery.results, &this->worldPosition, this->radius, &probe, 0xFFFF, -1)) {
			int kind = g_collisionManager.NearestContact(&probe, &hit);
			if (kind == 0) {
				SegmentStageHit * record = (SegmentStageHit *)hit;
				vAdd(&this->position, &record->offset);
				this->hitNormal = record->normal;
			} else {
				SegmentObjectHit * record = (SegmentObjectHit *)hit;
				vAdd(&this->position, &record->tri.offset);
				this->hitNormal = record->tri.normal;
			}
			if (this->stageFrames > 120) {
				this->state = 1;
			}
		}
	}
	vDiff(&this->moveDirection, &this->position, &this->prevPosition);
	if (vNormalizedEx(&this->moveDirection, &this->moveDirection) <= 0.0f) {
		this->moveDirection.x = 0.0f;
		this->moveDirection.y = 0.0f;
		this->moveDirection.z = 0.0f;
	}
	this->prevPosition = this->position;
}

// Address: 0x00086850
void CProjectile::QueryAfterDelay() {
	if (this->stateFrames > this->colliderDelay) {
		g_collisionManager.setupSphereCollider(this->projectileQuery.collider, &g_projectileCollider);
		g_collisionManager.addColliderSphereQuery(&this->projectileQuery);
		return;
	}
	if (g_frame) this->stateFrames++;
	this->projectileQuery.resultCnt = 0;
}

// Address: 0x000868A0
// Flies under gravity. Deleted after 1200 frames.
void CProjectile::FlyOneFrame() {
	this->position.x += this->flightDirection.x * this->horizontalSpeed * g_step;
	this->position.z += this->flightDirection.z * this->horizontalSpeed * g_step;
	this->position.y += FallMove(this->verticalSpeed, this->flightParams->gravity);
	this->verticalSpeed -= this->flightParams->gravity * g_step;
	if (g_frame && ++this->aliveFrames > 1200) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x00086900
CMine::CMine(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, D3DVECTOR * position, D3DVECTOR * direction)
	: CProjectile(lpParent, ActID, ActFlag, position, direction) {
	this->colliderDelay = 10;
}

// Address: 0x00086940
void CMine::UpdateFlight() {
	PushMatrix();
	SetTranslateTransformedCoord(&this->prevPosition.x);
	this->QueryAfterDelay();
	PopMatrix();
}

// Address: 0x00086960
void CMine::CheckHit() {
	if (this->projectileQuery.resultCnt > 0) {
		this->state = 1;
	}
}

// Address: 0x00086980
CHomingProjectile::CHomingProjectile(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, D3DVECTOR * position, D3DVECTOR * direction, eACTID target)
	: CProjectile(lpParent, ActID, ActFlag, position, direction) {
	this->flightParams = &g_flightParams;
	this->horizontalSpeed = g_flightParams.speed;
	this->verticalSpeed = g_flightParams.speedY;
	this->colliderDelay = 10;
	this->targetID = target;
	this->homing = TRUE;
	this->rising = TRUE;
	if (this->noDirection) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(target);
		if (player != NULL) {
			D3DVECTOR dir;
			vDiff(&dir, &player->position, &this->prevPosition);
			dir.y = 0.0f;
			if (vNormalizedEx(&dir, &dir) > 0.0f) {
				this->flightDirection = dir;
			} else {
				this->flightDirection.x = 0.0f;
				this->flightDirection.z = 1.0f;
			}
		} else {
			this->flightDirection.x = 0.0f;
			this->flightDirection.z = 1.0f;
		}
		this->noDirection = FALSE;
	}
}

// Address: 0x00086FA0
void CHomingProjectile::UpdateFlight() {
	this->rotationX -= TickWhole(TickRest(this, 0), 0x222);
	this->rotationY += TickWhole(TickRest(this, 1), 0x111);
	this->rotationZ -= TickWhole(TickRest(this, 2), 0x111);
	if (this->homing) {
		CPlayer * target = (CPlayer *)g_lpActMan->GetAction(this->targetID);
		if (target != NULL && !target->invisible) {
			this->TurnTowardsTarget(target);
		} else {
			this->homing = FALSE;
			this->verticalSpeed = this->horizontalSpeed * this->flightDirection.y;
		}
	}
	if (!this->homing) {
		this->FlyOneFrame();
	}
	PushMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	TransformVertex(&this->worldPosition.x, NULL);
	g_collisionManager.makeAABB(&this->stageQuery.bounds, &this->worldPosition, 1, this->radius);
	g_collisionManager.addQuery(&this->stageQuery, -1);
	this->QueryAfterDelay();
	PopMatrix();
}

// Address: 0x00086AA0
void CHomingProjectile::CheckHit() {
	this->PushOutOfStage();
	if (this->projectileQuery.resultCnt > 0) {
		this->state = 1;
	}
}

// Address: 0x00086AC0
// Turns toward the target by at most the turn limit, then moves. While rising it only turns about the up axis, after
// that toward a point 15 units above the target.
void CHomingProjectile::TurnTowardsTarget(CPlayer * target) {
	D3DVECTOR dir;
	MGLROTATE rot;
	int turnLimit = TickWhole(TickRest(this, 3), (float)this->flightParams->turnLimit);
	if (!this->rising) {
		dir = target->position;
		dir.y += 15.0f;
		vSub(&dir, &this->prevPosition);
		if (vNormalizedEx(&dir, &dir) > 0.0f) {
			float d = vDot(&dir, &this->flightDirection);
			if (FAbs(d) < 0.999f) {
				vVecProd((D3DVECTOR *)rot.axis, &this->flightDirection, &dir);
				vNormalized((D3DVECTOR *)rot.axis, (D3DVECTOR *)rot.axis);
				int angle = ASin(d) & 0xFFFF;
				int limit = turnLimit;
				if ((short)angle > limit) {
					rot.angle = limit;
				} else if ((short)angle < -limit) {
					rot.angle = -limit;
				} else {
					rot.angle = angle;
				}
				PushMatrix();
				Rotate(&rot);
				TransformNormal(&this->flightDirection.x, &this->flightDirection.x);
				PopMatrix();
			}
		}
		vAddProd(&this->position, &this->flightDirection, this->horizontalSpeed * g_step);
		return;
	}
	vDiff(&dir, &target->position, &this->prevPosition);
	dir.y = 0.0f;
	if (vNormalizedEx(&dir, &dir) > 0.0f) {
		float d = vDot(&dir, &this->flightDirection);
		if (FAbs(d) < 0.999f) {
			vVecProd((D3DVECTOR *)rot.axis, &this->flightDirection, &dir);
			int angle = ASin(d) & 0xFFFF;
			if ((short)angle > turnLimit) {
				rot.angle = turnLimit;
			} else if ((short)angle < -turnLimit) {
				rot.angle = -turnLimit;
			} else {
				rot.angle = angle;
			}
			PushMatrix();
			Rotate(&rot);
			TransformNormal(&this->flightDirection.x, &this->flightDirection.x);
			PopMatrix();
		} else if (d < 0.0f) {
			rot.axis[0] = 0.0f;
			rot.axis[1] = 1.0f;
			rot.axis[2] = 0.0f;
			rot.angle = turnLimit;
			PushMatrix();
			Rotate(&rot);
			TransformNormal(&this->flightDirection.x, &this->flightDirection.x);
			PopMatrix();
		}
	}
	this->position.x += this->flightDirection.x * this->horizontalSpeed * g_step;
	this->position.z += this->flightDirection.z * this->horizontalSpeed * g_step;
	this->position.y += FallMove(this->verticalSpeed, this->flightParams->gravity);
	if ((this->verticalSpeed -= this->flightParams->gravity * g_step) <= 0.0f) {
		this->rising = FALSE;
	}
}

// Address: 0x00086D30
CFallingProjectile::CFallingProjectile(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, D3DVECTOR * position, D3DVECTOR * direction)
	: CProjectile(lpParent, ActID, ActFlag, position, direction) {
	this->flightParams = &g_flightParams;
	this->horizontalSpeed = g_flightParams.speed;
	this->verticalSpeed = g_flightParams.speedY;
	this->colliderDelay = 10;
}

// Address: 0x00086D90
void CFallingProjectile::UpdateFlight() {
	this->rotationX -= TickWhole(TickRest(this, 0), 0x222);
	this->rotationY += TickWhole(TickRest(this, 1), 0x111);
	this->rotationZ -= TickWhole(TickRest(this, 2), 0x111);
	this->FlyOneFrame();
	PushMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	TransformVertex(&this->worldPosition.x, NULL);
	g_collisionManager.makeAABB(&this->stageQuery.bounds, &this->worldPosition, 1, this->radius);
	g_collisionManager.addQuery(&this->stageQuery, -1);
	this->QueryAfterDelay();
	PopMatrix();
}

// Address: 0x00086E30
void ThrowProjectile(D3DVECTOR * position, D3DVECTOR * direction, int target, int kind) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		switch (kind) {
		case 0:
			new CMine(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
			NetItemMine(position);
			break;
		case 1: {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction((eACTID)target);
			if (player != NULL && !player->invisible) {
				new CHomingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction, (eACTID)target);
				break;
			}
		}
			// fall through: without a visible target it's a plain throw
		case 2:
			new CFallingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
			break;
		}
	}
}

// Address: 0x0020DA18
ColliderSpherePart g_projectileColliderParts[1] = {
	{ { 0.0f, 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, 3, 0 }
};

extern ColliderSpherePart g_projectileColliderParts[1];
// Address: 0x0020DA3C
ColliderSphere g_projectileCollider = { g_projectileColliderParts, 1, { { 0.0f, 0.0f, 0.0f, 10.0f } } };

// Address: 0x0020DA54
ColliderSpherePart g_blastColliderParts[1] = {
	{ { 0.0f, 0.0f, 0.0f, 12.5f }, { 0.0f, 0.0f, 0.0f }, 6, 0 }
};

extern ColliderSpherePart g_blastColliderParts[1];
// Address: 0x0020DA78
ColliderSphere g_blastCollider = { g_blastColliderParts, 1, { { 0.0f, 0.0f, 0.0f, 12.5f } } };

// Address: 0x0020DA90
FlightParams g_flightParams = { 4.1666665f, 0.54444444f, 0.027222224f, 0x444 };
