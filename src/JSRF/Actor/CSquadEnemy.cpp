/* CSquadEnemy: walks along its path and picks the player up. The rest of the class is in SquadEnemyMotion.cpp. */

#include <string.h>
#include <math.h>
#include "CSquadEnemy.hpp"
#include "CRouteWalker.hpp"
#include "../Files/Files.hpp"
#include "../Files/FileManager.hpp" // EnemyFile
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

static void moveAhead(CSquadEnemy * enemy);

// Address: 0x002162D0
// Foot positions in model space, transformed into foot0 to foot2 (0x108, 0x114, 0x120)
static D3DVECTOR g_footOffsets[3] = { { -3.0f, 0.0f, -8.0f }, { 3.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 8.0f } };

// Address: 0x000C8680
CSquadEnemy::CSquadEnemy(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_SORTED2);
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0);
	if (file != NULL) {
		this->shadowModel = file->models[0];
	} else {
		this->shadowModel = NULL;
	}
	this->flags = 0;
	memset(&this->queries[0], 0, sizeof(CollisionQuery));
	this->queries[0].mask = eSURFACEMASK_ENEMYFLOORS;
	memset(&this->queries[1], 0, sizeof(CollisionQuery));
	this->queries[1].mask = eSURFACEMASK_ENEMYWALLS;
	memset(&this->queries[2], 0, sizeof(CollisionQuery));
	this->tag = -1;
	this->point = -1;
	this->bodyQuery.results = NULL;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	this->queries[5].mask = eSURFACEMASK_ENEMYFLOORS;
	this->queries[4].mask = eSURFACEMASK_ENEMYFLOORS;
	this->queries[3].mask = eSURFACEMASK_ENEMYFLOORS;
	this->bodyQuery.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->bodyQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY) | (1 << eCOLLIDERTYPE_KNOCKEDENEMY) | (1 << eCOLLIDERTYPE_BARRICADE);
	this->queries[2].mask = eSURFACEMASK_ENEMYWALLS;
}

// Address: 0x000C7240
CSquadEnemy::~CSquadEnemy() {
	if (this->slot >= 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL) {
			player->holdSlots[this->slot] = 0;
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->bodyQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->bodyQuery.collider);
	}
	FreeAnimation(this->pose1);
	FreeAnimation(this->pose2);
	FreeAnimation(this->blendPose);
}

// Address: 0x000C9280
// Runs every tick, also for derived classes
void CSquadEnemy::Exec0Default() {
	TICK_EVERY(this);
	this->distance = vDist(&this->position, &g_missionPlayer->playerPosition);
	(this->*this->states[this->state])();
	this->UpdateAnimation();
	if (this->animation_state != ANIMATION_LIE_AFTER_DIVE) {
		this->PostAnimation();
	}
	if (this->slot >= 0 && this->state != STATE_CLING_TO_PLAYER) {
		this->slot = -1;
	}
	if (!(this->flags & eMEMBERFLAG_BEATEN)) {
		this->BounceOffBarricade();
		// last tick's contacts have been read, and a query that isn't queued again must not keep them
		this->bodyQuery.results = NULL;
		PushMatrix();
		TranslateCoord(&this->nextPosition);
		RotateY(this->angles.y + 0x8000);
		if (this->state != STATE_CLING_TO_PLAYER) {
			if (this->flags & eMEMBERFLAG_DIVES) {
				RotateX(this->angles.x);
				RotateZ(this->angles.z);
				TransformVertex(&this->feet[0], &g_footOffsets[0]);
				TransformVertex(&this->feet[1], &g_footOffsets[1]);
				TransformVertex(&this->feet[2], &g_footOffsets[2]);
			}
			this->model->Animate(this->pose1, 0.0f);
			this->UpdateCollisionQueries();
		} else {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
			this->model->Animate(this->pose1, 0.0f);
			this->AddSweepQuery();
		}
		int tag = this->tag;
		if (tag != -1 && !(this->flags & (eMEMBERFLAG_ARMOURED | eMEMBERFLAG_WAITS))) {
			if ((this->flags & eMEMBERFLAG_LIES) && this->distance < 100.0f) {
				g_lpTagManager.SetTagActive(tag, 1);
				g_missionGeometry->RefreshTagPosition(this->tag);
				PopMatrix();
				return;
			}
			g_lpTagManager.SetTagActive(tag, 0);
		}
		PopMatrix();
	} else {
		this->bodyQuery.results = NULL;
	}
}

// Address: 0x000C7330
void CSquadEnemy::Exec1Default() {
	if (this->flags & eMEMBERFLAG_BEATEN) {
		return;
	}
	if (this->state != STATE_CLING_TO_PLAYER) {
		this->MoveToNextPosition();
	} else {
		this->ResolveSweptSphere();
	}
	if (this->owner->flags & eOBJECTFLAG_TAGGABLE) {
		if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->flags = (this->flags & ~(eMEMBERFLAG_GETSUP | eMEMBERFLAG_THROWN | eMEMBERFLAG_LIES)) | eMEMBERFLAG_BEATEN;
			this->state = STATE_TAGGED;
			this->animation_state = ANIMATION_TAGGED;
			if (this->slot >= 0) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
				if (player != NULL) {
					player->holdSlots[this->slot] = 0;
				}
				this->slot = -1;
			}
			this->owner->PlayEventSound(eENEMYSOUND_BEATEN, &this->position);
			this->releasePoint = 1;
		} else if (g_frame) {
			AddMapObject(this->owner->kind, &this->position);
		}
	}
	if (this->point != -1) {
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		TranslateCoord(&this->position);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(eBONE_CHEST);
		TransformVertex(&vertex, &vertex);
		PopMatrix();
		g_pointRegistry.SetPointPosition(this->point, &vertex);
	}
}

// Address: 0x000C74B0
void CSquadEnemy::DrawListDefault(unsigned phase) {
	TranslateCoord(&this->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->sphere.centre, &this->model->wholeMesh->sphere.centre);
		this->m_fZ = this->sphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
			this->point = -1;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		if (this->flags & eMEMBERFLAG_HIDDEN) {
			this->visibility = eVISIBILITY_HIDDEN;
			return;
		}
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		if ((this->flags & eMEMBERFLAG_DIVES) || this->state == STATE_CLING_TO_PLAYER) {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
		}
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->walker->params->nearLimit, this->walker->params->fadeDistance, this->walker->params->goneDistance);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			this->flags |= eMEMBERFLAG_OUTOFVIEW;
			PopMatrix();
			return;
		}
		this->flags &= ~eMEMBERFLAG_OUTOFVIEW;
		if (this->owner->kind != eMISSIONOBJECTKIND_KEIKAN2) {
			if (this->visibility == eVISIBILITY_NEAR) {
				SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, TRUE);
			} else if (this->visibility == eVISIBILITY_MIDDLE) {
				SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, TRUE);
			} else {
				SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, FALSE);
			}
		}
		if ((this->flags & eMEMBERFLAG_LIES) && !(this->flags & eMEMBERFLAG_ARMOURED)) {
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		this->model->alphaOverride = this->blink * this->model->alphaOverride;
		this->model->stage1VOffset = this->light;
		CLayeredModel * model = this->model;
		if (!(this->flags & eMEMBERFLAG_ARMOURED)) {
			model->layerAlpha[0] = this->tagFraction;
			model->layerV[0] = this->tagOffset;
			model->Draw(this->pose1, 0.0f);
		} else {
			model->Draw(this->pose1, 0.0f);
		}
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE)
			&& !(this->flags & eMEMBERFLAG_DIVES) && this->state != STATE_CLING_TO_PLAYER) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000C7720
void CSquadEnemy::DrawListFreezeCam(unsigned phase) {
	TranslateCoord(&this->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->sphere.centre, &this->model->wholeMesh->sphere.centre);
		this->m_fZ = this->sphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		if ((this->flags & eMEMBERFLAG_DIVES) || this->state == STATE_CLING_TO_PLAYER) {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
		}
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->walker->params->nearLimit, this->walker->params->fadeDistance, this->walker->params->goneDistance);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			PopMatrix();
			return;
		}
		if (this->visibility == eVISIBILITY_NEAR) {
			SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(this->model, eMODELFLAG_OUTLINED, FALSE);
		}
		this->model->alphaOverride = this->blink * this->model->alphaOverride;
		this->model->stage1VOffset = this->light;
		{ extern float g_drawStep; AdvanceMotionFrame(this->animations[15], &this->frame, 0.5f * g_drawStep, FALSE); }
		CLayeredModel * model = this->model;
		if (!(this->flags & eMEMBERFLAG_ARMOURED)) {
			model->layerAlpha[0] = this->tagFraction;
			model->layerV[0] = this->tagOffset;
			model->Draw(this->animations[15], this->frame);
		} else {
			model->Draw(this->animations[15], this->frame);
		}
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE)
			&& !(this->flags & eMEMBERFLAG_DIVES) && this->state != STATE_CLING_TO_PLAYER) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000C7910
void CSquadEnemy::Reset() {
	this->FaceTarget();
	this->lastPosition = this->origin;
	this->nextPosition = this->origin;
	this->position = this->origin;
	this->fallStartY = this->position.y;
	this->queries[0].results.objectResultCnt = 0;
	this->queries[0].results.stageResultCnt = 0;
	this->animationPhase = eANIMATIONPHASE_START;
	this->blendAnimation = NULL;
	this->overlay = 0;
	this->frame = 0.0f;
	this->overlayFrame = 0.0f;
	this->blendFrame = 0.0f;
	this->secondFrame = 0.0f;
	this->angles.z = 0;
	this->angles.x = 0;
	this->state = STATE_WAIT_FOR_PLAYER;
	this->animation_state = this->lastAnimationState = ANIMATION_IDLE;
	this->arriveDistance = this->walker->params->arriveDistance;
	this->turnSpeed = 0;
	this->fall = 0.0f;
	this->speed = 0.0f;
	this->footFall[2] = 0.0f;
	this->footFall[1] = 0.0f;
	this->footFall[0] = 0.0f;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->turnTimer = 0;
	this->barricadeHits = 0;
	this->slot = -1;
	memset(&this->direction, 0, sizeof(D3DVECTOR));
	memset(&this->motion, 0, sizeof(D3DVECTOR));
	this->releasePoint = 0;
	this->blinkCount = 0;
	this->fadeLevel = this->blink = 1.0f;
	this->light = g_lightStack.LightValue(&this->position, -1);
}

void CSquadEnemy::WaitForPlayer() {
	if (!(this->flags & eMEMBERFLAG_HIDDEN)) {
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, 1);
		}
	}
	if (this->flags & eMEMBERFLAG_LEAVES) {
		this->state = STATE_KEEP_FORMATION;
		this->animation_state = ANIMATION_WALK;
		return;
	}
	if (!(this->flags & eMEMBERFLAG_WAITS)) {
		this->state = STATE_WAIT_FOR_ANIM_END;
		this->animation_state = ANIMATION_NOTICE;
		return;
	}
	this->ReactToContacts();
}

// Address: 0x000C7A70
void CSquadEnemy::WaitForAnimEnd() {
	if ((float)(this->animation->frames - 1) <= this->frame) {
		this->state = STATE_KEEP_FORMATION;
		this->animation_state = ANIMATION_STAND;
	}
	this->ReactToContacts();
}

// Address: 0x000C7AB0
void CSquadEnemy::KeepFormation() {
	this->WalkToPlace();
	if (this->speed == 0.0f && this->fall == 0.0f) {
		if (g_frame && ++this->stillFrames > 0x3C) {
			this->flags |= eMEMBERFLAG_INAIR;
			this->stillFrames = 0;
		}
	} else {
		this->stillFrames = 0;
	}
	if (this->flags & eMEMBERFLAG_ATTACKS) {
		this->state = STATE_START_DIVE;
		this->flags &= ~eMEMBERFLAG_OVERLAY;
		return;
	}
	this->ReactToContacts();
}

// Address: 0x000C7B30
void CSquadEnemy::StartDive() {
	this->AimDive();
	this->animation_state = ANIMATION_DIVE;
	this->state = STATE_AIRBORNE;
	this->flags = (this->flags & ~eMEMBERFLAG_INPLACE) | eMEMBERFLAG_DIVES;
	this->counter = 0;
	this->soundHandle = this->owner->PlayEventSound(eENEMYSOUND_ATTACK, &this->position);
	this->MoveForward();
}

// Address: 0x000C87D0
void CSquadEnemy::Airborne() {
	this->owner->MoveSoundHandle(this->soundHandle, &this->position);
	this->MoveForward();
	this->MarkPlayerContact();
	if (this->flags & eMEMBERFLAG_TOUCHED) {
		if (this->TryGrabPlayer()) {
			return;
		}
	}
	if (this->verticalSpeed < 0.0f) {
		if (!(this->flags & eMEMBERFLAG_INAIR)) {
			this->angles.x = 0;
			this->state = STATE_LIE_AFTER_DIVE;
			this->animation_state = ANIMATION_DIVE_LANDING;
			this->flags |= eMEMBERFLAG_LIES;
			this->speed = 0.0f;
			this->owner->PlayEventSound(eENEMYSOUND_DIVELANDING, &this->position);
		}
	} else if (g_frame) {
		this->counter++;
	}
}

// Address: 0x000C7B90
void CSquadEnemy::LieAfterDive() {
	if (this->flags & eMEMBERFLAG_CALLEDBACK) {
		this->state = STATE_GET_UP;
		this->animation_state = ANIMATION_GET_UP_AFTER_DIVE;
	}
}

// Address: 0x000C7BB0
void CSquadEnemy::GetUp() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (!(this->flags & eMEMBERFLAG_LEAVES)) {
		if (this->MustStayDown()) {
			this->animation_state = ANIMATION_LIE_AFTER_DIVE;
			this->flags |= eMEMBERFLAG_DIVES;
			return;
		}
	}
	this->animation_state = ANIMATION_GET_UP_AFTER_DIVE;
	this->flags = (this->flags & ~eMEMBERFLAG_DIVES) | eMEMBERFLAG_GETSUP;
	if ((float)(this->animation->frames - 1) == this->frame) {
		this->state = STATE_RETURN_TO_PLACE;
		this->animation_state = ANIMATION_WALK;
		this->flags &= ~(eMEMBERFLAG_GETSUP | eMEMBERFLAG_LIES);
		this->counter = 0;
	}
}

// Address: 0x000C7C70
void CSquadEnemy::ReturnToPlace() {
	float distance = this->WalkToPlace();
	if (distance <= this->walker->params->followDistance || (g_frame && this->counter++ > 600)) {
		this->flags &= ~(eMEMBERFLAG_CALLEDBACK | eMEMBERFLAG_ATTACKS);
		this->state = STATE_KEEP_FORMATION;
		this->counter = 0;
	}
}

// Address: 0x000C8870
void CSquadEnemy::FlyForwardSoft() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LIE_FORWARD;
		this->counter = 0;
		this->speed = 0.0f;
	}
}

// Address: 0x000C88E0
void CSquadEnemy::FlyForwardHard() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->flags & eMEMBERFLAG_INAIR)) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LAND_FORWARD;
		this->animation_state = ANIMATION_LAND_FORWARD;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7CD0
void CSquadEnemy::LandForward() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_FORWARD;
		this->counter = 0;
	}
}

// Same as slot 27
inline void CSquadEnemy::LandLeft() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_FORWARD;
		this->counter = 0;
	}
}

// Address: 0x000C7CF0
void CSquadEnemy::LieForward() {
	if (g_frame && ++this->counter > this->walker->params->stateFrames) {
		UINT flags = this->flags | eMEMBERFLAG_GETSUP;
		this->state = STATE_GET_UP_FORWARD;
		this->animation_state = ANIMATION_GET_UP_FORWARD;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7D40
void CSquadEnemy::GetUpForward() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (this->animation_state != ANIMATION_GET_UP_FORWARD) {
		this->flags &= ~(eMEMBERFLAG_GETSUP | eMEMBERFLAG_THROWN | eMEMBERFLAG_LIES);
		if (this->flags & eMEMBERFLAG_WAITS) {
			this->state = STATE_WAIT_FOR_PLAYER;
			this->animation_state = ANIMATION_IDLE;
		} else {
			this->state = STATE_KEEP_FORMATION;
			this->animation_state = ANIMATION_STAND;
		}
	}
	this->ReactToContacts();
}

// Address: 0x000C8980
void CSquadEnemy::FlyBackwardSoft() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LIE_BACKWARD;
		this->counter = 0;
		this->speed = 0.0f;
	}
}

// Address: 0x000C89F0
void CSquadEnemy::FlyBackwardHard() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->flags & eMEMBERFLAG_INAIR)) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LAND_BACKWARD;
		this->animation_state = ANIMATION_LAND_BACKWARD;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7DB0
void CSquadEnemy::LandBackward() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BACKWARD;
		this->counter = 0;
	}
}

// Same as slot 32
inline void CSquadEnemy::LandRight() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BACKWARD;
		this->counter = 0;
	}
}

// Address: 0x000C7DD0
void CSquadEnemy::LieBackward() {
	if (g_frame && ++this->counter > this->walker->params->stateFrames) {
		UINT flags = this->flags | eMEMBERFLAG_GETSUP;
		this->state = STATE_GET_UP_BACKWARD;
		this->animation_state = ANIMATION_GET_UP_BACKWARD;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7E20
void CSquadEnemy::GetUpBackward() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (this->animation_state != ANIMATION_GET_UP_BACKWARD) {
		this->flags &= ~(eMEMBERFLAG_GETSUP | eMEMBERFLAG_THROWN | eMEMBERFLAG_LIES);
		if (this->flags & eMEMBERFLAG_WAITS) {
			this->state = STATE_WAIT_FOR_PLAYER;
			this->animation_state = ANIMATION_IDLE;
		} else {
			this->state = STATE_KEEP_FORMATION;
			this->animation_state = ANIMATION_STAND;
		}
	}
	this->ReactToContacts();
}

// Address: 0x000C8A90
void CSquadEnemy::FlyRight() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->flags & eMEMBERFLAG_INAIR)) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LAND_RIGHT;
		this->animation_state = ANIMATION_LAND_RIGHT;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C8B30
void CSquadEnemy::FlyLeft() {
	moveAhead(this);
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->flags & eMEMBERFLAG_INAIR)) {
		this->flags |= eMEMBERFLAG_LIES;
		this->state = STATE_LAND_LEFT;
		this->animation_state = ANIMATION_LAND_LEFT;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7E90
void CSquadEnemy::ClingToPlayer() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	// follow the player every tick
	if (player != NULL) {
		this->nextPosition = player->holdPositions[this->slot];
	}
	if (this->animation_state == ANIMATION_GRAB) {
		// the share of the way left after a frame, compounded over its ticks
		float weight = this->blendWeight;
		if (g_step != 1.0f && weight > 0.0f) {
			weight = (float)pow(weight, g_step);
		}
		float s = 1.0f - weight;
		this->nextPosition.x = this->position.x * weight + s * this->nextPosition.x;
		this->nextPosition.y = this->position.y * weight + s * this->nextPosition.y;
		this->nextPosition.z = this->position.z * weight + s * this->nextPosition.z;
		return;
	}
	// moveLength is per frame
	this->draggedDistance = g_missionPlayer->moveLength * g_step + this->draggedDistance;
	int turn = TickWhole(TickRest(this, 3), 0x38E);
	if (g_missionPlayer->moveLength > 0.0f) {
		Angles angles = this->angles;
		g_missionGeometry->TurnTowards(&angles.x, &g_missionPlayer->moveVector, turn);
		this->angles.x = angles.x;
		this->angles.y = angles.y;
	} else {
		this->angles.x = g_missionGeometry->MoveAngleTowards(this->angles.x, 0, turn);
	}
	if (g_frame && g_missionPlayer->prevMovement != MOVESTATE_AIR && g_missionPlayer->playerMovement == MOVESTATE_AIR) {
		this->jumpsLeft--;
	}
	if (!(this->draggedDistance > 400.0f) && g_missionGeometry->IsPlayerReachable() && !(this->flags & eMEMBERFLAG_LEAVES) && this->jumpsLeft > 0) {
		return;
	}
	{
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		TranslateCoord(&this->nextPosition);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		if (this->slot == 0) {
			this->model->LoadMeshMatrix(eBONE_RIGHTFOOT);
			TransformVertex(&this->nextPosition, &vertex);
			this->state = STATE_DROP_BACKWARD;
		} else {
			this->model->LoadMeshMatrix(eBONE_WAIST);
			TransformVertex(&this->nextPosition, &vertex);
			this->state = STATE_DROP_FORWARD;
		}
		PopMatrix();
	}
	if (player != NULL) {
		player->holdSlots[this->slot] = 0;
		if (player->boostTimer > 0) {
			this->flags |= eMEMBERFLAG_STAYSDOWN;
		}
	}
	this->slot = -1;
	this->flags = (this->flags & ~(eMEMBERFLAG_CLINGS | eMEMBERFLAG_TOUCHED | eMEMBERFLAG_ATTACKS)) | eMEMBERFLAG_THROWN;
	this->fall = -0.01f;
	g_pointRegistry.SetPointEnabled(this->point, 1);
	this->queries[1].mask &= ~eSURFACEMASK_ENEMYFLOORS;
}

// Address: 0x000C8140
void CSquadEnemy::DropForward() {
	int s = this->animation_state;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (s == ANIMATION_GRAB || s == ANIMATION_HOLD) {
		this->animation_state = ANIMATION_DROP_FORWARD;
	} else if (s != ANIMATION_DIVE && !(this->flags & eMEMBERFLAG_INAIR)) {
		if (this->flags & eMEMBERFLAG_STAYSDOWN) {
			this->state = STATE_LIE_FORWARD;
			this->counter = 0;
			this->flags &= ~eMEMBERFLAG_STAYSDOWN;
		} else {
			this->state = STATE_GET_UP_FORWARD;
			this->animation_state = ANIMATION_GET_UP_FORWARD;
		}
		this->flags |= eMEMBERFLAG_LIES;
	}
}

// Address: 0x000C81C0
void CSquadEnemy::DropBackward() {
	int s = this->animation_state;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (s == ANIMATION_GRAB || s == ANIMATION_HOLD) {
		this->animation_state = ANIMATION_DROP_BACKWARD;
	} else if (s != ANIMATION_DIVE && !(this->flags & eMEMBERFLAG_INAIR)) {
		if (this->flags & eMEMBERFLAG_STAYSDOWN) {
			this->state = STATE_LIE_BACKWARD;
			this->counter = 0;
			this->flags &= ~eMEMBERFLAG_STAYSDOWN;
		} else {
			this->state = STATE_GET_UP_BACKWARD;
			this->animation_state = ANIMATION_GET_UP_BACKWARD;
		}
		this->flags |= eMEMBERFLAG_LIES;
	}
}

// Address: 0x000C8240
void CSquadEnemy::Tagged() {
	if (this->animation_state == ANIMATION_HOLD_LAST_FRAME) {
		this->state = STATE_VANISH;
		this->counter = 0;
		D3DVECTOR vertex;
		PushMatrix();
		TranslateCoord(&this->position);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(eBONE_WAIST);
		TransformVertex(&vertex, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(eEFFECT_BEATENENEMY, &vertex, NULL);
		}
	}
}

// Address: 0x000C8BD0
void CSquadEnemy::StartFatalFall() {
	this->AdvanceNextPosition();
	this->state = STATE_FATAL_FALL;
	if ((UINT)this->animation_state >= ANIMATION_FLY_BACKWARD_SOFT && (UINT)this->animation_state <= ANIMATION_LAND_RIGHT) {
		this->animation_state = ANIMATION_FALL_BACKWARD;
		return;
	}
	this->animation_state = ANIMATION_FALL_FORWARD;
}

// Address: 0x000C8C10
void CSquadEnemy::FatalFall() {
	this->AdvanceNextPosition();
	if (!(this->flags & eMEMBERFLAG_INAIR) || this->fallStartY - this->position.y > 200.0f) {
		this->flags |= eMEMBERFLAG_BEATEN;
		this->state = STATE_VANISH;
		this->animationPhase = eANIMATIONPHASE_OVER;
		this->counter = 0;
		this->speed = 0.0f;
		this->fall = 0.0f;
		D3DVECTOR vertex;
		PushMatrix();
		TranslateCoord(&this->position);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(eBONE_WAIST);
		TransformVertex(&vertex, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(eEFFECT_BEATENENEMY, &vertex, NULL);
		}
		g_lpTagManager.RemoveTag(this->tag);
		this->tag = -1;
		this->releasePoint = 1;
	}
}

// Address: 0x000C8300
void CSquadEnemy::Vanish() {
	if (this->fadeLevel > 0.0f) {
		this->fadeLevel -= 1.0f / 180.0f * g_step;
		if (this->fadeLevel < 0.0f) {
			this->fadeLevel = 0.0f;
		}
	}
	if (g_frame && ++this->counter >= 4) {
		this->counter = 0;
		if (this->blinkCount & 1) {
			this->blink = this->fadeLevel;
		} else {
			this->blink = 0.0f;
		}
		this->blinkCount++;
		if ((UINT)this->blinkCount >= 0x2D) {
			this->RemoveFromOwner();
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			this->flags |= eMEMBERFLAG_OVER;
		}
	}
}

// Address: 0x000C8D30
void CSquadEnemy::BounceOffBarricade() {
	float * bounced = TickRest(this, 4);
	if (g_frame) {
		*bounced = 0.0f;
	}
	ColliderResult * hit = this->bodyQuery.results;
	if (hit == NULL) {
		return;
	}
	for (; hit != NULL; hit = hit->next) {
		if (hit->otherType == eCOLLIDERTYPE_BARRICADE) {
			goto found;
		}
	}
	return;
found:
	// bounce once per frame of contact
	if (*bounced != 0.0f) {
		return;
	}
	*bounced = 1.0f;
	D3DVECTOR * direction = &this->direction;
	D3DVECTOR forward;
	D3DVECTOR cross;
	vNegate(direction, &hit->normal);
	this->direction.y = 0.0f;
	if (this->direction.x == 0.0f && this->direction.z == 0.0f) {
		vNegate(direction, &hit->selfVelocity);
	} else {
		vNormalized(direction, direction);
	}
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward);
	float dot = vDot(direction, &forward);
	this->speed = 1.3888888f;
	if (dot > 0.7f) {
		this->BounceForward();
	} else if (dot < -0.7f) {
		this->BounceBackward();
	} else {
		vVecProd(&cross, &forward, direction);
		if (cross.y >= 0.0f) {
			this->BounceRight();
		} else {
			this->BounceLeft();
		}
	}
	this->speed = 1.3888888f;
	if (hit->depth < 0.0f || hit->depth > this->bodyQuery.collider->parts->sphere.radius) {
		hit->depth = this->bodyQuery.collider->parts->sphere.radius;
	}
	vAddProd(&this->nextPosition, direction, hit->depth + 1.0f);
	this->flags = (this->flags & ~(eMEMBERFLAG_CLINGS | eMEMBERFLAG_DIVES | eMEMBERFLAG_GETSUP | eMEMBERFLAG_LIES |
		eMEMBERFLAG_TOUCHED | eMEMBERFLAG_ATTACKS)) | eMEMBERFLAG_BOUNCED | eMEMBERFLAG_THROWN;
	this->queries[1].mask &= ~eSURFACEMASK_ENEMYFLOORS;
	if (this->slot >= 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL) {
			player->holdSlots[this->slot] = 0;
		}
		this->slot = -1;
	}
	this->owner->PlayEventSound(eENEMYSOUND_HIT, &this->position);
	if ((UINT)++this->barricadeHits >= 10) {
		this->state = STATE_START_FATAL_FALL;
		this->flags |= eMEMBERFLAG_FATALFALL;
	}
}

// Address: 0x000C8F30
void CSquadEnemy::ReactToContacts() {
	float speed = 0.0f;
	BOOL bounce = FALSE;
	D3DVECTOR forward;
	D3DVECTOR cross;
	for (ColliderResult * hit = this->bodyQuery.results; hit != NULL; hit = hit->next) {
		if (hit->otherType == eCOLLIDERTYPE_PLAYER) {
			CMissionObject * owner = this->owner;
			if (owner->flags & eOBJECTFLAG_WAITS) {
				owner->flags |= eOBJECTFLAG_WAKES;
			}
			g_missionGeometry->ReflectContact(&this->direction, hit, 0.1f, 1.0f);
			if (this->direction.x != 0.0f || this->direction.z != 0.0f) {
				this->direction.y = 0.0f;
				vNormalized(&this->direction, &this->direction);
				speed = g_missionPlayer->playerSpeed;
				if (speed > 25.0f / 18.0f) {
					bounce = TRUE;
					break;
				}
			}
			if (this->TryGrabPlayer()) {
				break;
			}
			vProd(&this->direction, &hit->normal, -hit->depth);
			this->flags |= eMEMBERFLAG_INAIR;
			this->nextPosition.x = this->nextPosition.x + this->direction.x;
			this->nextPosition.z = this->direction.z + this->nextPosition.z;
			break;
		}
		if (hit->otherType == eCOLLIDERTYPE_ENEMY) {
			vProd(&this->direction, &hit->normal, hit->depth * -0.5f);
			this->nextPosition.x = this->nextPosition.x + this->direction.x;
			this->nextPosition.z = this->direction.z + this->nextPosition.z;
		} else if (hit->otherType == eCOLLIDERTYPE_KNOCKEDENEMY) {
			g_missionGeometry->ReflectContact(&this->direction, hit, 0.5f, 0.5f);
			if (this->direction.x != 0.0f || this->direction.y != 0.0f || this->direction.z != 0.0f) {
				speed = vNormalizedEx(&this->direction, &this->direction);
			}
			bounce = TRUE;
			break;
		}
	}
	if (bounce) {
		g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward);
		float dot = vDot(&this->direction, &forward);
		this->speed = speed;
		if (dot > 0.7f) {
			this->BounceForward();
		} else if (dot < -0.7f) {
			this->BounceBackward();
		} else {
			vVecProd(&cross, &forward, &this->direction);
			if (cross.y >= 0.0f) {
				this->BounceRight();
			} else {
				this->BounceLeft();
			}
		}
		if (this->speed > 2.3148148f) {
			this->speed = 2.3148148f;
		}
		g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->direction);
		this->flags = (this->flags & ~(eMEMBERFLAG_CLINGS | eMEMBERFLAG_GETSUP | eMEMBERFLAG_LIES | eMEMBERFLAG_INPLACE)) |
			eMEMBERFLAG_BOUNCED | eMEMBERFLAG_THROWN;
		this->queries[1].mask &= ~eSURFACEMASK_ENEMYFLOORS;
		PushIdentityMatrix();
		TranslateCoord(&this->position);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(eBONE_WAIST);
		TransformVertex(&forward, NULL);
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(eEFFECT_KNOCKEDENEMY, &forward, NULL);
		}
		this->model->LoadMeshMatrix(eBONE_HEAD);
		TransformVertex(&forward, NULL);
		this->owner->PlayEventSound(eENEMYSOUND_HIT, &forward);
		PopMatrix();
		return;
	}
	this->flags &= ~eMEMBERFLAG_BOUNCED;
}

// Address: 0x000C83A0
void CSquadEnemy::BounceForward() {
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->state = STATE_FLY_FORWARD_SOFT;
		this->animation_state = ANIMATION_FLY_FORWARD_SOFT;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->state = STATE_FLY_FORWARD_HARD;
		this->animation_state = ANIMATION_FLY_FORWARD_HARD;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C8400
void CSquadEnemy::BounceBackward() {
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->state = STATE_FLY_BACKWARD_SOFT;
		this->animation_state = ANIMATION_FLY_BACKWARD_SOFT;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->state = STATE_FLY_BACKWARD_HARD;
		this->animation_state = ANIMATION_FLY_BACKWARD_HARD;
		this->speed = this->speed + this->speed;
	}
}

inline void CSquadEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C8460
void CSquadEnemy::BounceRight() {
	this->animation_state = ANIMATION_FLY_RIGHT;
	this->state = STATE_FLY_RIGHT;
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C84B0
void CSquadEnemy::BounceLeft() {
	this->animation_state = ANIMATION_FLY_LEFT;
	this->state = STATE_FLY_LEFT;
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C8500
BOOL CSquadEnemy::TryGrabPlayer() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL && g_missionGeometry->IsPlayerReachable()) {
		for (UINT i = 0; i < 3; i++) {
			if (player->holdSlots[i] == 0) {
				player->holdSlots[i] = 1;
				this->flags = (this->flags & ~(eMEMBERFLAG_DIVES | eMEMBERFLAG_GETSUP | eMEMBERFLAG_THROWN | eMEMBERFLAG_LIES |
					eMEMBERFLAG_INPLACE | eMEMBERFLAG_TOUCHED | eMEMBERFLAG_ATTACKS)) | eMEMBERFLAG_CLINGS;
				this->state = STATE_CLING_TO_PLAYER;
				this->animation_state = ANIMATION_GRAB;
				this->draggedDistance = 0.0f;
				this->slot = i;
				this->jumpsLeft = 10;
				this->fall = 0.0f;
				this->speed = 0.0f;
				g_pointRegistry.SetPointEnabled(this->point, 0);
				this->queries[1].mask |= eSURFACEMASK_ENEMYFLOORS;
				vCopy(&this->sweepTo, &this->position);
				this->sweepTo.centre.y += this->sweepTo.radius;
				return TRUE;
			}
		}
	}
	return FALSE;
}

static inline void moveAhead(CSquadEnemy * enemy) {
	enemy->nextPosition.x = enemy->direction.x * enemy->speed * g_step + enemy->nextPosition.x;
	enemy->nextPosition.y = enemy->fall * g_step + enemy->nextPosition.y;
	enemy->nextPosition.z = enemy->direction.z * enemy->speed * g_step + enemy->nextPosition.z;
}

// Address: 0x000C8600
void CSquadEnemy::AdvanceNextPosition() {
	if (this->flags & eMEMBERFLAG_THROWN) {
		moveAhead(this);
		return;
	}
	this->nextPosition.x = this->motion.x * this->speed * g_step + this->nextPosition.x;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	this->nextPosition.z = this->motion.z * this->speed * g_step + this->nextPosition.z;
}
