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
	int group = g_missionGeometry->GetSoundGroup(eENEMY_HARRIER);
	int kind;
	switch (event) {
	case eENEMYSOUND_HOVER:
		kind = 0;
		break;
	case eENEMYSOUND_FLY:
		kind = 1;
		break;
	case eENEMYSOUND_FIRE:
		kind = 2;
		break;
	case eENEMYSOUND_ARMHITS:
		kind = 4;
		break;
	case eENEMYSOUND_BLOWUP:
		group = 0x22;
	case eENEMYSOUND_ARMMOVES:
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
	this->state = STATE_PLACE_AT_START;
	this->mode = MODE_HOLD_FIRE;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->states = (PointWalkerState *)g_harrierStates;
	this->collider = g_collisionManager.createColliderSphere(&g_harrierCollider);
	this->shape = &g_harrierCollider;
	this->objectCollision.collision = this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	memset(&this->floor, 0, sizeof(this->floor));
	this->floor.mask = eSURFACEMASK_ENEMYFLOORS | eSURFACE_WALL | eSURFACE_WALLRIDE;
	this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->sphereQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	if (owner->flags & eOBJECTFLAG_TAGGABLE) {
		this->tag = g_lpTagManager.AddTag(&g_harrierTag, -1, -1, TRUE, 1.0f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
		this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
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
	if (this->owner->flags & FLAG_GONE) {
		return;
	}
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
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
		// in a variable of its own: in the if it compiles differently
		BOOL shown = this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE;
		if (shown) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_FADES) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		} else {
			this->owner->flags |= FLAG_OUT_OF_VIEW;
			return;
		}
		this->owner->flags &= ~FLAG_OUT_OF_VIEW;
		g_missionGeometry->DrawTagMarker(this->tag);
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		break;
	}
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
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
	if (this->owner->flags & FLAG_GONE) {
		return;
	}
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		// as in Draw
		BOOL shown = this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE;
		if (shown) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_FADES) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		} else {
			return;
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		break;
	}
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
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
	this->state = STATE_WATCH_PLAYER;
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->owner->flags &= ~(eOBJECTFLAG_HIDDEN | eOBJECTFLAG_WAITS);
}

// Address: 0x000DBF40
// Walks to the current point and stops there
void CHarrier::Patrol() {
	float scaled = this->points[this->index].speed * 10000.0f;
	this->AdjustSpeed(scaled * 4.6296295e-06f);
	if (this->WalkTowardPoint() < this->params->reachDistance) {
		this->state = STATE_WATCH_PLAYER;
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
	this->TurnTowardPoint(&angles.x, this->params->reachDistance, &direction);
	if (g_frame && ++this->counter > 0xB4) {
		if (angles.y - this->owner->angles.y == 0) {
			this->state = STATE_PATROL;
		}
	}
	this->owner->angles.y = angles.y;
}

// Address: 0x000DC030
// The attack lands
void CHarrier::BlowUp() {
	PushMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	SpawnFadingModel(eFADINGMODEL_HARRIER);
	PopMatrix();
	MakeExplosion(NULL, &this->owner->position, eEXPLOSION_LARGE2);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_HARRIEREXPLOSION, &this->owner->position, NULL);
	}
	this->state = STATE_HIDE_AFTER_BLAST;
	this->counter = 0;
	this->owner->speed = 0.0f;
	if (this->hoverSound != 0) {
		this->owner->StopSoundHandle(&this->hoverSound);
	}
	if (this->flySound != 0) {
		this->owner->StopSoundHandle(&this->flySound);
	}
	this->owner->PlayEventSound(eENEMYSOUND_BLOWUP, &this->owner->position);
	g_missionGeometry->ShowDefeatedCount();
}

// Address: 0x000DC120
// Waits, then hides the owner
void CHarrier::HideAfterBlast() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > 0x78) {
		this->state = STATE_REMOVE;
		return;
	}
	if (!(this->owner->flags & FLAG_GONE) && this->counter > 5) {
		this->owner->flags |= FLAG_GONE;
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
	this->owner->flags |= eOBJECTFLAG_BEATEN | eOBJECTFLAG_OVER;
}

// Address: 0x000DC1A0
// Mode 1
void CHarrier::StartAttack() {
	this->owner->flags |= FLAG_SHOOTS;
	this->counter = 0;
	this->mode = MODE_LAUNCH_MISSILE;
}

// Address: 0x000DC1C0
// Mode 3
void CHarrier::Rearm() {
	this->owner->flags &= ~FLAG_SHOOTS;
	if (!g_frame) return;
	this->countdown--;
	if (this->countdown <= 0) {
		this->mode = MODE_HOLD_FIRE;
	}
}

// Address: 0x000DC1F0
// Looks for the part of the collision object that stops it, and registers the collision
void CHarrier::UpdateCollision() {
	ObjectCollisionNode * collision = this->objectCollision.collision;
	int * actId = &collision->riders[0].actId;
	this->owner->flags &= ~FLAG_RIDDEN;
	UINT i = 0;
	// a defect: actId stays on the first rider, so no other is tested
	while (i < this->objectCollision.collision->riderCnt) {
		if (*actId == eACTID_PLAYER_MIN) {
			this->owner->flags |= FLAG_RIDDEN;
			if (this->count > 1) {
				this->state = STATE_TURN_TO_POINT;
				if (this->mode != MODE_HOLD_FIRE) {
					this->mode = MODE_REARM;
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
// Turns by turnSpeed, which grows to maxTurn and never passes what is left. TRUE within reachDistance.
BOOL CHarrier::TurnTowardPoint(int * angles, float distance, D3DVECTOR * direction) {
	if (distance < this->params->reachDistance) {
		return TRUE;
	}
	int target[3];
	g_missionGeometry->TurnTowards(target, direction, 0x8000);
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
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | eACTFLAG_SORTED1 | eACTFLAG_SHADOW2);
	owner->playEventSound = PlayHarrierSound;
}
