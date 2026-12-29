/* CHarrier: walks a list of points and turns toward the player to throw */

#include <string.h>
#include "CHarrier.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

extern HarrierState g_harrierStates[12];
extern ColliderSphere g_harrierCollider;
extern TagData g_harrierTag;
extern PointWalkParams g_harrierParams;
extern HarrierRecord g_harrierRecord;
// Address: 0x000DB840
// Sound callback for the owner's events
int __cdecl PlayHarrierSound(int event, D3DVECTOR * point) {
	D3DVECTOR * position = point;
	int group = g_missionGeometry->GetSoundGroup(7);
	int kind;
	switch (event) {
	case 36:
		kind = 0;
		break;
	case 35:
		kind = 1;
		break;
	case 37:
		kind = 2;
		break;
	case 39:
		kind = 4;
		break;
	case 3:
		group = 0x22;
	case 38:
		kind = 3;
		break;
	default:
		return -1;
	}
	return g_missionPlayer->RequestSound(group, kind, position);
}

// Address: 0x000DB8F0
CHarrier::CHarrier(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_HARRIER, 0, 0);
	this->models = file->models;
	CShadowModel * model = (CShadowModel *)this->models[1];
	model->shadowLength = 300.0f;
	model->shadowOffset = 3.0f;
	this->state = 0;
	this->mode = 0;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->states = (PointWalkerState *)g_harrierStates;
	this->collider = g_collisionManager.createColliderSphere(&g_harrierCollider);
	this->shape = &g_harrierCollider;
	this->objectCollision.collision = this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	memset(&this->floor, 0, sizeof(this->floor));
	this->floor.mask = 0x43F;
	this->sphereQuery.mask1 = 2;
	this->sphereQuery.mask2 = 1;
	if (owner->flags & 0x4000) {
		this->tag = g_lpTagManager.AddTag(&g_harrierTag, -1, -1, TRUE, 1.0f, 1, owner->m_ActID, -1);
		this->point = g_pointRegistry.AddPoint(1, FALSE, -1, -1);
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	for (int i = 0; i < 2; i++) {
		this->effectHandles[i] = -1;
		this->effectHandles[i + 2] = -1;
	}
	this->flySound = -1;
	this->hoverSound = -1;
}

// Address: 0x000DBA90
CHarrier::~CHarrier() {
	this->owner->StopSoundHandle(&this->flySound);
	this->owner->StopSoundHandle(&this->hoverSound);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 2; i++) {
			if (this->effectHandles[i] >= 0) {
				effects->DeleteEffect(this->effectHandles[i]);
			}
			if (this->effectHandles[i + 2] >= 0) {
				effects->DeleteEffect(this->effectHandles[i + 2]);
			}
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->collision != NULL) {
		g_collisionManager.RemoveObject(this->collision);
	}
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
}

// Address: 0x000DBBA0
void CHarrier::Draw(unsigned phase) {
	if (this->owner->flags & 0x8000000) {
		return;
	}
	TranslateCoord(&this->owner->position.x);
	switch (phase) {
	case 0: {
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		BOOL shown = this->visibility == 1 || this->visibility == 2;
		if (shown) {
			model->flags |= 0x10;
		} else if (this->visibility == 3) {
			model->flags &= ~0x10;
		} else {
			this->owner->flags |= 0x400000;
			return;
		}
		this->owner->flags &= ~0x400000;
		g_missionGeometry->DrawTagMarker(this->tag);
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		break;
	}
	case 2:
		TransformVertex(&this->viewSphere.x, &this->models[0]->wholeMesh->sphere.x);
		this->owner->m_fZ = this->viewSphere.z;
		break;
	case 0x11:
	case 0x12:
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(0, 0);
		this->models[1]->DrawAt(this->models[0]);
		break;
	}
}

// Address: 0x000DBD80
void CHarrier::DrawFreezeCam(unsigned phase) {
	if (this->owner->flags & 0x8000000) {
		return;
	}
	TranslateCoord(&this->owner->position.x);
	switch (phase) {
	case 0: {
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		BOOL shown = this->visibility == 1 || this->visibility == 2;
		if (shown) {
			model->flags |= 0x10;
		} else if (this->visibility == 3) {
			model->flags &= ~0x10;
		} else {
			return;
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		break;
	}
	case 2:
		TransformVertex(&this->viewSphere.x, &this->models[0]->wholeMesh->sphere.x);
		this->owner->m_fZ = this->viewSphere.z;
		break;
	case 0x11:
	case 0x12:
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(0, 0);
		this->models[1]->DrawAt(this->models[0]);
		break;
	}
}

// Address: 0x000DBF00
// Stands still on its first point and lets it turn
void CHarrier::PlaceAtStart() {
	CPointWalker::PlaceAtStart();
	this->nextPlace = 0;
	this->state = 3;
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->owner->flags &= ~0x101;
}

// Address: 0x000DBF40
// Walks to the current point and stops there
void CHarrier::Patrol() {
	float scaled = this->points[this->index].speed * 10000.0f;
	this->AdjustSpeed(scaled * 4.6296295e-06f);
	if (this->WalkTowardPoint() < this->params->reachDistance) {
		this->state = 3;
		this->owner->speed = 0.0f;
		this->counter = 0;
		this->owner->angles.z = 0;
		this->owner->angles.x = 0;
	}
}

// Address: 0x000DBFA0
// Turns toward the point for a while
void CHarrier::TurnToPoint() {
	Angles angles = this->owner->angles;
	D3DVECTOR direction;
	vDiff(&direction, &this->points[this->index].position, &this->owner->position);
	this->TurnTowardPoint(&angles.x, this->params->reachDistance, &direction.x);
	if (g_frame && ++this->counter > 0xB4) {
		if (angles.y - this->owner->angles.y == 0) {
			this->state = 2;
		}
	}
	this->owner->angles.y = angles.y;
}

// Address: 0x000DC030
// The attack lands
void CHarrier::BlowUp() {
	PushMatrix();
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	SpawnFadingModel(2);
	PopMatrix();
	MakeExplosion(NULL, &this->owner->position, 2);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x32, &this->owner->position, NULL);
	}
	this->state = 6;
	this->counter = 0;
	this->owner->speed = 0.0f;
	if (this->hoverSound != 0) {
		this->owner->StopSoundHandle(&this->hoverSound);
	}
	if (this->flySound != 0) {
		this->owner->StopSoundHandle(&this->flySound);
	}
	this->owner->RunCallback(3, &this->owner->position);
	g_missionGeometry->ShowDefeatedCount();
}

// Address: 0x000DC120
// Waits, then hides the owner
void CHarrier::HideAfterBlast() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > 0x78) {
		this->state = 7;
		return;
	}
	if (!(this->owner->flags & 0x8000000) && this->counter > 5) {
		this->owner->flags |= 0x8000000;
	}
}

// Address: 0x000DC160
// Deletes the owner
void CHarrier::Remove() {
	CActBase * owner = this->owner;
	if (owner != NULL) {
		owner->SetDelete(owner);
		owner->SetDeleteChild(owner->m_lpChild);
	}
	this->owner->flags |= 0x2020;
}

// Address: 0x000DC1A0
// Mode 1
void CHarrier::StartAttack() {
	this->owner->flags |= 0x2000000;
	this->counter = 0;
	this->mode = 2;
}

// Address: 0x000DC1C0
// Mode 3
void CHarrier::Rearm() {
	this->owner->flags &= ~0x2000000;
	if (!g_frame) return;
	this->countdown--;
	if (this->countdown <= 0) {
		this->mode = 0;
	}
}

// Address: 0x000DC1F0
// Looks for the part of the collision object that stops it, and registers the collision
void CHarrier::UpdateCollision() {
	ObjectCollisionNode * collision = this->objectCollision.collision;
	int * actId = &collision->riders[0].actId;
	this->owner->flags &= ~0x1000000;
	UINT i = 0;
	while (i < this->objectCollision.collision->riderCnt) {
		if (*actId == 0x2C) {
			this->owner->flags |= 0x1000000;
			if (this->count > 1) {
				this->state = 4;
				if (this->mode != 0) {
					this->mode = 3;
				}
			}
			break;
		}
		i++;
	}
	g_collisionManager.PoseObject(this->collision);
	g_collisionManager.registerObjectCollisions((&this->objectCollision));
}

// Address: 0x000DC290
// Turns toward the direction by a limited angle. Returns TRUE within reach of the point.
BOOL CHarrier::TurnTowardPoint(int * angles, float distance, float * direction) {
	if (distance < this->params->reachDistance) {
		return TRUE;
	}
	int target[3];
	g_missionGeometry->TurnTowards(target, (D3DVECTOR *)direction, 0x8000);
	int turn = g_missionGeometry->AngleDifference(angles[1], target[1]);
	turn = max(turn, -turn);
	if (this->turnSpeed < turn) {
		int fastest = this->params->maxTurn;
		if (turn > fastest) {
			turn = fastest;
		}
		this->turnSpeed = g_missionGeometry->MoveAngleTowards(this->turnSpeed, turn, TickWhole(TickRest(this, 150), (float)this->params->turnStep));
	} else {
		this->turnSpeed = turn;
	}
	int turned = TickWhole(TickRest(this, 151), (float)this->turnSpeed);
	angles[0] = g_missionGeometry->MoveAngleTowards(angles[0], target[0], turned);
	angles[1] = g_missionGeometry->MoveAngleTowards(angles[1], target[1], turned);
	angles[2] = 0;
	return FALSE;
}

// Address: 0x000DC360
// Whether the player is within the attack's height and range
BOOL CHarrier::IsPlayerInAttackRange() {
	D3DVECTOR offset;
	vDiff(&offset, &g_missionPlayer->playerPosition, &this->owner->position);
	if (FAbs(offset.y) <= 40.0f) {
		HarrierRecord * record = this->record;
		if (vNorm(&offset) < record->attackRange) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000DC3D0
void __cdecl MakeHarrier(CMissionObject * owner, MissionRecord * record) {
	CHarrier * machine = new CHarrier(owner);
	machine->owner = owner;
	machine->params = &g_harrierParams;
	machine->record = &g_harrierRecord;
	machine->count = record->count;
	machine->points = (WalkPoint *)record->data;
	owner->walker = machine;
	owner->firstMember = NULL;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | 0x8010);
	owner->callback = PlayHarrierSound;
}
