/* Projectiles thrown or dropped by the player's items: CProjectile, its three derived classes and ThrowProjectile */

#include <string.h>
#include "CProjectile.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/PlayerHelpers.hpp"
#include "../Files/Files.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// This tick's vertical move. Over a frame's ticks it adds up to the 60 Hz move (the speed itself drops by gravity *
// g_step a tick).
static float FallMove(float speed, float gravity) {
	return (speed + gravity * (1.0f - g_step) * 0.5f) * g_step;
}

// Address: 0x000862B0
CProjectile::CProjectile(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(eACTFLAG_SORTED2 | eACTFLAG_SHADOW2);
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
	this->state = STATE_FLIES;
	this->stateFrames = 0;
	this->stageFrames = 0;
	this->aliveFrames = 0;
	this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 14);
	this->gizaModel = (CGizaModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_GIZAMODEL, 0);
	this->shadowModel = (CShadowModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_SHADOWMODEL, 0);
	this->radius = 10.0f;
	memset(&this->stageQuery, 0, sizeof(this->stageQuery));
	this->stageQuery.mask = eSURFACEMASK_ALL & ~(eSURFACE_ENEMYFLOOR | eSURFACE_ENEMYWALL);
	this->projectileQuery.collider = g_collisionManager.createColliderSphere(&g_projectileCollider);
	this->projectileQuery.mask1 = 1 << eCOLLIDERTYPE_EXPLOSION;
	this->projectileQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_EXPLOSION);
	this->projectileQuery.resultCnt = 0;
	this->blastQuery.collider = g_collisionManager.createColliderSphere(&g_blastCollider);
	this->blastQuery.mask1 = 1 << eCOLLIDERTYPE_EXPLOSION;
	this->blastQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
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
	case STATE_FLIES:
		this->UpdateFlight();
		NetItemFlies(this);
		return;
	case STATE_EXPLODES:
		NetItemBlast(this);
		this->state = STATE_BLAST;
		this->stateFrames = 0;
		PushMatrix();
		TranslateCoord(&this->prevPosition);
		g_collisionManager.TransformSphereCollider(this->blastQuery.collider, &g_blastCollider);
		PopMatrix();
		{
			CEffectManager * child = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (child != NULL) {
				child->CreateEffect(eEFFECT_BLAST, &this->prevPosition, NULL);
			}
		}
		playSound(eSFXFILE_P_CMN, ePLAYERSOUND_BLAST, &this->prevPosition);
		// fall through
	case STATE_BLAST:
		// the blast collides on every tick of its 36 frames
		g_collisionManager.addColliderSphereQuery(&this->blastQuery);
		if (g_frame && ++this->stateFrames > 35) {
			this->state = STATE_ENDS;
		}
		break;
	case STATE_ENDS:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000865D0
void CProjectile::Exec1Default() {
	if (this->state == STATE_FLIES) {
		this->CheckHit();
	}
}

// Address: 0x000865E0
void CProjectile::DrawListDefault(unsigned phase) {
	if (this->state <= STATE_EXPLODES) {
		TranslateCoord(&this->prevPosition);
		switch (phase) {
		case eDRAWPHASE_DEPTH2: {
			D3DVECTOR v;
			TransformVertex(&v, NULL);
			this->m_fZ = v.z;
			return;
		}
		case eDRAWPHASE_SORTED2:
			PushMatrix();
			RotateY(this->rotationY);
			RotateX(this->rotationX);
			RotateZ(this->rotationZ);
			this->model->Draw(0, 0);
			PopMatrix();
			this->DrawGiza(phase);
			return;
		case eDRAWPHASE_SHADOWINCR2:
		case eDRAWPHASE_SHADOWDECR2:
			RotateY(this->rotationY);
			RotateX(this->rotationX);
			RotateZ(this->rotationZ);
			this->model->Animate(0, 0);
			this->shadowModel->DrawAt(this->model);
			break;
		}
	}
}

// Address: 0x000866F0
void CProjectile::DrawGiza(unsigned phase) {
	CGizaModel * giza = this->gizaModel;
	TransformNormal(&giza->direction, &this->moveDirection);
	giza->scale = 70.0f;
	giza->alphaOverride = 1.0f;
	giza->DrawAt(this->model);
}

// Address: 0x00086730
// Moves out of the stage on contact and updates the direction of the last move. After 120 frames a contact counts as
// a hit.
void CProjectile::PushOutOfStage() {
	void * hit;
	SegmentHits probe;
	if (g_frame) this->stageFrames++;
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0) {
		if (g_collisionManager.TraceSphere(&this->stageQuery.results, &this->worldPosition, this->radius, &probe, eSURFACEMASK_ALL, -1)) {
			int kind = g_collisionManager.NearestContact(&probe, &hit);
			if (kind == 0) {
				SegmentStageHit * record = (SegmentStageHit *)hit;
				vAdd(&this->position, &record->offset);
				this->hitNormal = record->normal;
			} else {
				SegmentObjectHit * record = (SegmentObjectHit *)hit;
				vAdd(&this->position, &record->offset);
				this->hitNormal = record->normal;
			}
			if (this->stageFrames > 120) {
				this->state = STATE_EXPLODES;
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
		g_collisionManager.TransformSphereCollider(this->projectileQuery.collider, &g_projectileCollider);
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
	TranslateCoord(&this->prevPosition);
	this->QueryAfterDelay();
	PopMatrix();
}

// Address: 0x00086960
void CMine::CheckHit() {
	if (this->projectileQuery.resultCnt > 0) {
		this->state = STATE_EXPLODES;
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
	this->rotationX -= TickWhole(TickRest(this, 0), DEG(3));
	this->rotationY += TickWhole(TickRest(this, 1), DEG(1.5));
	this->rotationZ -= TickWhole(TickRest(this, 2), DEG(1.5));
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
	TranslateCoord(&this->position);
	TransformVertex(&this->worldPosition, NULL);
	g_collisionManager.makeAABB(&this->stageQuery.bounds, &this->worldPosition, 1, this->radius);
	g_collisionManager.addQuery(&this->stageQuery, -1);
	this->QueryAfterDelay();
	PopMatrix();
}

// Address: 0x00086AA0
void CHomingProjectile::CheckHit() {
	this->PushOutOfStage();
	if (this->projectileQuery.resultCnt > 0) {
		this->state = STATE_EXPLODES;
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
				vVecProd(&rot.axis, &this->flightDirection, &dir);
				vNormalized(&rot.axis, &rot.axis);
				int angle = ACos(d) & 0xFFFF;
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
				TransformNormal(&this->flightDirection, &this->flightDirection);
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
			vVecProd(&rot.axis, &this->flightDirection, &dir);
			int angle = ACos(d) & 0xFFFF;
			if ((short)angle > turnLimit) {
				rot.angle = turnLimit;
			} else if ((short)angle < -turnLimit) {
				rot.angle = -turnLimit;
			} else {
				rot.angle = angle;
			}
			PushMatrix();
			Rotate(&rot);
			TransformNormal(&this->flightDirection, &this->flightDirection);
			PopMatrix();
		} else if (d < 0.0f) {
			rot.axis.x = 0.0f;
			rot.axis.y = 1.0f;
			rot.axis.z = 0.0f;
			rot.angle = turnLimit;
			PushMatrix();
			Rotate(&rot);
			TransformNormal(&this->flightDirection, &this->flightDirection);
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
	this->rotationX -= TickWhole(TickRest(this, 0), DEG(3));
	this->rotationY += TickWhole(TickRest(this, 1), DEG(1.5));
	this->rotationZ -= TickWhole(TickRest(this, 2), DEG(1.5));
	this->FlyOneFrame();
	PushMatrix();
	TranslateCoord(&this->position);
	TransformVertex(&this->worldPosition, NULL);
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
		case ePROJECTILE_MINE:
			new CMine(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
			NetItemMine(position);
			break;
		case ePROJECTILE_HOMING: {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction((eACTID)target);
			if (player != NULL && !player->invisible) {
				new CHomingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction, (eACTID)target);
				break;
			}
		}
			// fall through: without a visible target it's a plain throw
		case ePROJECTILE_FALLING:
			new CFallingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, position, direction);
			break;
		}
	}
}

// Address: 0x0020DA18
ColliderSpherePart g_projectileColliderParts[1] = {
	{ { { 0.0f, 0.0f, 0.0f }, 10.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_OBJECT, 0 }
};

// Address: 0x0020DA3C
ColliderSphere g_projectileCollider = { g_projectileColliderParts, 1, { { 0.0f, 0.0f, 0.0f }, 10.0f } };

// Address: 0x0020DA54
ColliderSpherePart g_blastColliderParts[1] = {
	{ { { 0.0f, 0.0f, 0.0f }, 12.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_EXPLOSION, 0 }
};

// Address: 0x0020DA78
ColliderSphere g_blastCollider = { g_blastColliderParts, 1, { { 0.0f, 0.0f, 0.0f }, 12.5f } };

// Address: 0x0020DA90
FlightParams g_flightParams = { KMH(90), 20 * ACCEL(9.8f), ACCEL(9.8f), DEG(6) };
