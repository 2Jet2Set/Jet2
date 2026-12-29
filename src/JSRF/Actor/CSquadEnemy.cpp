/* CSquadEnemy: walks along its path and picks the player up. The rest of the class is in SquadEnemyMotion.cpp. */

#include <string.h>
#include <math.h>
#include "CSquadEnemy.hpp"
#include "CRouteWalker.hpp"
#include "../Files/Files.hpp"
#include "../Files/FileManager.hpp" // PeopleRecord
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

static void moveAhead(CSquadEnemy * enemy);

// Address: 0x002162D0
// Foot positions in model space, transformed into foot0 to foot2 (0x108, 0x114, 0x120)
static D3DVECTOR g_footOffsets[3] = { { -3.0f, 0.0f, -8.0f }, { 3.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 8.0f } };

// Address: 0x000C8680
CSquadEnemy::CSquadEnemy(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x100);
	PeopleRecord * file = (PeopleRecord *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0);
	if (file != NULL) {
		this->shadowModel = (EnemyModel *)file->models[0];
	} else {
		this->shadowModel = NULL;
	}
	this->flags = 0;
	memset(&this->queries[0], 0, sizeof(CollisionQuery));
	this->queries[0].mask = 0x41B;
	memset(&this->queries[1], 0, sizeof(CollisionQuery));
	this->queries[1].mask = 0x824;
	memset(&this->queries[2], 0, sizeof(CollisionQuery));
	this->tag = -1;
	this->point = -1;
	this->bodyQuery.results = NULL;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	this->queries[5].mask = 0x41B;
	this->queries[4].mask = 0x41B;
	this->queries[3].mask = 0x41B;
	this->bodyQuery.mask1 = 2;
	this->bodyQuery.mask2 = 0x207;
	this->queries[2].mask = 0x824;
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
	if (this->animation_state != 4) {
		this->PostAnimation();
	}
	if (this->slot >= 0 && this->state != 0x17) {
		this->slot = -1;
	}
	if (!(this->flags & 0x2000)) {
		this->BounceOffBarricade();
		// last tick's contacts have been read, and a query that isn't queued again must not keep them
		this->bodyQuery.results = NULL;
		PushMatrix();
		TranslateCoord(&this->nextPosition.x);
		RotateY(this->angles.y + 0x8000);
		if (this->state != 0x17) {
			if (this->flags & 0x2000000) {
				RotateX(this->angles.x);
				RotateZ(this->angles.z);
				TransformVertex(&this->foot0.x, &g_footOffsets[0].x);
				TransformVertex(&this->foot1.x, &g_footOffsets[1].x);
				TransformVertex(&this->foot2.x, &g_footOffsets[2].x);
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
		if (tag != -1 && !(this->flags & 0x1001)) {
			if ((this->flags & 0x8000) && this->distance < 100.0f) {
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
	if (this->flags & 0x2000) {
		return;
	}
	if (this->state != 0x17) {
		this->MoveToNextPosition();
	} else {
		this->ResolveSweptSphere();
	}
	if (this->owner->flags & 0x4000) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->flags = (this->flags & 0xFEDF7FFF) | 0x2000;
			this->state = 0x1A;
			this->animation_state = 0x18;
			if (this->slot >= 0) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
				if (player != NULL) {
					player->holdSlots[this->slot] = 0;
				}
				this->slot = -1;
			}
			this->owner->RunCallback(0x11, &this->position);
			this->releasePoint = 1;
		} else if (g_frame) {
			AddMapObject(this->owner->kind, &this->position);
		}
	}
	if (this->point != -1) {
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		TranslateCoord(&this->position.x);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(9);
		TransformVertex(&vertex.x, &vertex.x);
		PopMatrix();
		g_pointRegistry.SetPointPosition(this->point, &vertex);
	}
}

// Address: 0x000C74B0
void CSquadEnemy::DrawListDefault(unsigned phase) {
	TranslateCoord(&this->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->sphere.x, &this->model->wholeMesh->sphere.x);
		this->m_fZ = this->sphere.z;
		break;
	case 8:
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
			this->point = -1;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		if (this->flags & 0x100) {
			this->visibility = 0;
			return;
		}
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		if ((this->flags & 0x2000000) || this->state == 0x17) {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
		}
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->walker->params->showDistance, this->walker->params->fadeDistance, this->walker->params->goneDistance);
		if (this->visibility == 0) {
			this->flags |= 0x40000;
			PopMatrix();
			return;
		}
		this->flags &= ~0x40000;
		if (this->owner->kind != eMISSIONKIND_KEIKAN2) {
			if (this->visibility == 1) {
				this->model->flags &= ~0x10;
				this->model->flags |= 0x10;
			} else if (this->visibility == 2) {
				this->model->flags &= ~0x10;
				this->model->flags |= 0x10;
			} else {
				this->model->flags &= ~0x10;
			}
		}
		if ((this->flags & 0x8000) && !(this->flags & 0x1000)) {
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		this->model->alphaOverride = this->blink * this->model->alphaOverride;
		this->model->stage1VOffset = this->light;
		EnemyModel * model = this->model;
		if (!(this->flags & 0x1000)) {
			model->tagFraction = this->tagFraction;
			model->tagOffset = this->tagOffset;
			model->Draw(this->pose1, 0.0f);
		} else {
			model->Draw(this->pose1, 0.0f);
		}
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == 1 || this->visibility == 2)
			&& !(this->flags & 0x2000000) && this->state != 0x17) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000C7720
void CSquadEnemy::DrawListFreezeCam(unsigned phase) {
	TranslateCoord(&this->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->sphere.x, &this->model->wholeMesh->sphere.x);
		this->m_fZ = this->sphere.z;
		break;
	case 8:
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		if ((this->flags & 0x2000000) || this->state == 0x17) {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
		}
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->walker->params->showDistance, this->walker->params->fadeDistance, this->walker->params->goneDistance);
		if (this->visibility == 0) {
			PopMatrix();
			return;
		}
		if (this->visibility == 1) {
			this->model->flags &= ~0x10;
			this->model->flags |= 0x10;
		} else if (this->visibility == 2) {
			this->model->flags &= ~0x10;
			this->model->flags |= 0x10;
		} else {
			this->model->flags &= ~0x10;
		}
		this->model->alphaOverride = this->blink * this->model->alphaOverride;
		this->model->stage1VOffset = this->light;
		{ extern float g_drawStep; AdvanceMotionFrame(this->file->entries[15], &this->frame, 0.5f * g_drawStep, FALSE); }
		EnemyModel * model = this->model;
		if (!(this->flags & 0x1000)) {
			model->tagFraction = this->tagFraction;
			model->tagOffset = this->tagOffset;
			model->Draw(this->file->entries[15], this->frame);
		} else {
			model->Draw(this->file->entries[15], this->frame);
		}
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == 1 || this->visibility == 2)
			&& !(this->flags & 0x2000000) && this->state != 0x17) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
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
	this->animationPhase = 0;
	this->blendAnimation = NULL;
	this->overlay = 0;
	this->frame = 0.0f;
	this->overlayFrame = 0.0f;
	this->blendFrame = 0.0f;
	this->secondFrame = 0.0f;
	this->angles.z = 0;
	this->angles.x = 0;
	this->state = 1;
	this->animation_state = this->lastAnimationState = 6;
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
	if (!(this->flags & 0x100)) {
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, 1);
		}
	}
	if (this->flags & 0x10) {
		this->state = 3;
		this->animation_state = 1;
		return;
	}
	if (!(this->flags & 1)) {
		this->state = 2;
		this->animation_state = 7;
		return;
	}
	this->HandleContacts();
}

// Address: 0x000C7A70
void CSquadEnemy::WaitForAnimEnd() {
	if ((float)(this->animation->frames - 1) <= this->frame) {
		this->state = 3;
		this->animation_state = 0;
	}
	this->HandleContacts();
}

// Address: 0x000C7AB0
void CSquadEnemy::KeepFormation() {
	this->WalkToPlace();
	if (this->speed == 0.0f && this->fall == 0.0f) {
		if (g_frame && ++this->stillFrames > 0x3C) {
			this->flags |= 0x80;
			this->stillFrames = 0;
		}
	} else {
		this->stillFrames = 0;
	}
	if (this->flags & 2) {
		this->state = 4;
		this->flags &= 0xF7FFFFFF;
		return;
	}
	this->HandleContacts();
}

// Address: 0x000C7B30
void CSquadEnemy::StartDive() {
	this->AimDive();
	this->animation_state = 2;
	this->state = 5;
	this->flags = (this->flags & 0xFFFFFFBF) | 0x2000000;
	this->counter = 0;
	this->soundHandle = this->owner->RunCallback(0xC, &this->position);
	this->MoveForward();
}

// Address: 0x000C87D0
void CSquadEnemy::Airborne() {
	this->owner->MoveSoundHandle(this->soundHandle, &this->position);
	this->MoveForward();
	this->MarkPlayerContact();
	if (this->flags & 4) {
		if (this->TryGrabPlayer()) {
			return;
		}
	}
	if (this->verticalSpeed < 0.0f) {
		if (!(this->flags & 0x80)) {
			this->angles.x = 0;
			this->state = 6;
			this->animation_state = 3;
			this->flags |= 0x8000;
			this->speed = 0.0f;
			this->owner->RunCallback(0x12, &this->position);
		}
	} else if (g_frame) {
		this->counter++;
	}
}

// Address: 0x000C7B90
void CSquadEnemy::LieAfterDive() {
	if (this->flags & 0x80000000) {
		this->state = 7;
		this->animation_state = 5;
	}
}

// Address: 0x000C7BB0
void CSquadEnemy::GetUp() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (!(this->flags & 0x10)) {
		if (this->MustStayDown()) {
			this->animation_state = 4;
			this->flags |= 0x2000000;
			return;
		}
	}
	this->animation_state = 5;
	this->flags = (this->flags & 0xFDFFFFFF) | 0x1000000;
	if ((float)(this->animation->frames - 1) == this->frame) {
		this->state = 8;
		this->animation_state = 1;
		this->flags &= 0xFEFF7FFF;
		this->counter = 0;
	}
}

// Address: 0x000C7C70
void CSquadEnemy::ReturnToPlace() {
	float distance = this->WalkToPlace();
	if (distance <= this->walker->params->followDistance || (g_frame && this->counter++ > 600)) {
		this->flags &= 0x7FFFFFFD;
		this->state = 3;
		this->counter = 0;
	}
}

// Address: 0x000C8870
void CSquadEnemy::FlyForwardSoft() {
	moveAhead(this);
	if (this->animationPhase == 2) {
		this->flags |= 0x8000;
		this->state = 0xC;
		this->counter = 0;
		this->speed = 0.0f;
	}
}

// Address: 0x000C88E0
void CSquadEnemy::FlyForwardHard() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0xB;
		this->animation_state = 0xA;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7CD0
void CSquadEnemy::LandForward() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->counter = 0;
	}
}

// Same as slot 27
inline void CSquadEnemy::LandLeft() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->counter = 0;
	}
}

// Address: 0x000C7CF0
void CSquadEnemy::LieForward() {
	if (g_frame && ++this->counter > this->walker->params->stateFrames) {
		UINT flags = this->flags | 0x1000000;
		this->state = 0xD;
		this->animation_state = 0xB;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7D40
void CSquadEnemy::GetUpForward() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (this->animation_state != 0xB) {
		this->flags &= 0xFEDF7FFF;
		if (this->flags & 1) {
			this->state = 1;
			this->animation_state = 6;
		} else {
			this->state = 3;
			this->animation_state = 0;
		}
	}
	this->HandleContacts();
}

// Address: 0x000C8980
void CSquadEnemy::FlyBackwardSoft() {
	moveAhead(this);
	if (this->animationPhase == 2) {
		this->flags |= 0x8000;
		this->state = 0x11;
		this->counter = 0;
		this->speed = 0.0f;
	}
}

// Address: 0x000C89F0
void CSquadEnemy::FlyBackwardHard() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x10;
		this->animation_state = 0xE;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7DB0
void CSquadEnemy::LandBackward() {
	if (this->animationPhase == 2) {
		this->state = 0x11;
		this->counter = 0;
	}
}

// Same as slot 32
inline void CSquadEnemy::LandRight() {
	if (this->animationPhase == 2) {
		this->state = 0x11;
		this->counter = 0;
	}
}

// Address: 0x000C7DD0
void CSquadEnemy::LieBackward() {
	if (g_frame && ++this->counter > this->walker->params->stateFrames) {
		UINT flags = this->flags | 0x1000000;
		this->state = 0x12;
		this->animation_state = 0xF;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7E20
void CSquadEnemy::GetUpBackward() {
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (this->animation_state != 0xF) {
		this->flags &= 0xFEDF7FFF;
		if (this->flags & 1) {
			this->state = 1;
			this->animation_state = 6;
		} else {
			this->state = 3;
			this->animation_state = 0;
		}
	}
	this->HandleContacts();
}

// Address: 0x000C8A90
void CSquadEnemy::FlyRight() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x14;
		this->animation_state = 0x11;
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
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x16;
		this->animation_state = 0x13;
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
	if (this->animation_state == 0x14) {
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
	if (g_frame && g_missionPlayer->prevMovement != 2 && g_missionPlayer->playerMovement == 2) {
		this->jumpsLeft--;
	}
	if (!(this->draggedDistance > 400.0f) && g_missionGeometry->IsPlayerReachable() && !(this->flags & 0x10) && this->jumpsLeft > 0) {
		return;
	}
	{
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		TranslateCoord(&this->nextPosition.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		if (this->slot == 0) {
			this->model->LoadMeshMatrix(4);
			TransformVertex(&this->nextPosition.x, &vertex.x);
			this->state = 0x19;
		} else {
			this->model->LoadMeshMatrix(8);
			TransformVertex(&this->nextPosition.x, &vertex.x);
			this->state = 0x18;
		}
		PopMatrix();
	}
	if (player != NULL) {
		player->holdSlots[this->slot] = 0;
		if (player->boostTimer > 0) {
			this->flags |= 0x100000;
		}
	}
	this->slot = -1;
	this->flags = (this->flags & 0xFBFFFFF9) | 0x200000;
	this->fall = -0.01f;
	g_pointRegistry.SetPointEnabled(this->point, 1);
	this->queries[1].mask &= 0xFFFFFBE4;
}

// Address: 0x000C8140
void CSquadEnemy::DropForward() {
	int s = this->animation_state;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (s == 0x14 || s == 0x15) {
		this->animation_state = 0x16;
	} else if (s != 2 && !(this->flags & 0x80)) {
		if (this->flags & 0x100000) {
			this->state = 0xC;
			this->counter = 0;
			this->flags &= 0xFFEFFFFF;
		} else {
			this->state = 0xD;
			this->animation_state = 0xB;
		}
		this->flags |= 0x8000;
	}
}

// Address: 0x000C81C0
void CSquadEnemy::DropBackward() {
	int s = this->animation_state;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	if (s == 0x14 || s == 0x15) {
		this->animation_state = 0x17;
	} else if (s != 2 && !(this->flags & 0x80)) {
		if (this->flags & 0x100000) {
			this->state = 0x11;
			this->counter = 0;
			this->flags &= 0xFFEFFFFF;
		} else {
			this->state = 0x12;
			this->animation_state = 0xF;
		}
		this->flags |= 0x8000;
	}
}

// Address: 0x000C8240
void CSquadEnemy::Tagged() {
	if (this->animation_state == 0x19) {
		this->state = 0x1D;
		this->counter = 0;
		D3DVECTOR vertex;
		PushMatrix();
		TranslateCoord(&this->position.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(8);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(0x26, &vertex, NULL);
		}
	}
}

// Address: 0x000C8BD0
void CSquadEnemy::StartFatalFall() {
	this->AdvanceNextPosition();
	this->state = 0x1C;
	if ((UINT)this->animation_state >= 0xC && (UINT)this->animation_state <= 0x11) {
		this->animation_state = 0x1C;
		return;
	}
	this->animation_state = 0x1A;
}

// Address: 0x000C8C10
void CSquadEnemy::FatalFall() {
	this->AdvanceNextPosition();
	if (!(this->flags & 0x80) || this->fallStartY - this->position.y > 200.0f) {
		this->flags |= 0x2000;
		this->state = 0x1D;
		this->animationPhase = 2;
		this->counter = 0;
		this->speed = 0.0f;
		this->fall = 0.0f;
		D3DVECTOR vertex;
		PushMatrix();
		TranslateCoord(&this->position.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(8);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(0x26, &vertex, NULL);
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
			this->flags |= 0x20;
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
		if (hit->otherType == 9) {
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
		vNegate(direction, &hit->selfOffset);
	} else {
		vNormalized(direction, direction);
	}
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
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
	if (hit->depth < 0.0f || hit->depth > this->bodyQuery.collider->parts->sphere.w) {
		hit->depth = this->bodyQuery.collider->parts->sphere.w;
	}
	vAddProd(&this->nextPosition, direction, hit->depth + 1.0f);
	this->flags = (this->flags & 0xF8FF7FF9) | 0xA00000;
	this->queries[1].mask &= 0xFFFFFBE4;
	if (this->slot >= 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL) {
			player->holdSlots[this->slot] = 0;
		}
		this->slot = -1;
	}
	this->owner->RunCallback(0x10, &this->position);
	if ((UINT)++this->barricadeHits >= 10) {
		this->state = 0x1B;
		this->flags |= 0x400000;
	}
}

// Address: 0x000C8F30
void CSquadEnemy::HandleContacts() {
	float speed = 0.0f;
	BOOL bounce = FALSE;
	D3DVECTOR forward;
	D3DVECTOR cross;
	for (ColliderResult * hit = this->bodyQuery.results; hit != NULL; hit = hit->next) {
		if (hit->otherType == 0) {
			CMissionObject * owner = this->owner;
			if (owner->flags & 1) {
				owner->flags |= 0x800;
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
			this->flags |= 0x80;
			this->nextPosition.x = this->nextPosition.x + this->direction.x;
			this->nextPosition.z = this->direction.z + this->nextPosition.z;
			break;
		}
		if (hit->otherType == 1) {
			vProd(&this->direction, &hit->normal, hit->depth * -0.5f);
			this->nextPosition.x = this->nextPosition.x + this->direction.x;
			this->nextPosition.z = this->direction.z + this->nextPosition.z;
		} else if (hit->otherType == 2) {
			g_missionGeometry->ReflectContact(&this->direction, hit, 0.5f, 0.5f);
			if (this->direction.x != 0.0f || this->direction.y != 0.0f || this->direction.z != 0.0f) {
				speed = vNormalizedEx(&this->direction, &this->direction);
			}
			bounce = TRUE;
			break;
		}
	}
	if (bounce) {
		g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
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
		this->flags = (this->flags & 0xFAFF7FBF) | 0xA00000;
		this->queries[1].mask &= 0xFFFFFBE4;
		PushIdentityMatrix();
		TranslateCoord(&this->position.x);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(8);
		TransformVertex(&forward.x, NULL);
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->CreateEffect(0x24, &forward, NULL);
		}
		this->model->LoadMeshMatrix(0xB);
		TransformVertex(&forward.x, NULL);
		this->owner->RunCallback(0x10, &forward);
		PopMatrix();
		return;
	}
	this->flags &= 0xFF7FFFFF;
}

// Address: 0x000C83A0
void CSquadEnemy::BounceForward() {
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->state = 9;
		this->animation_state = 8;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->state = 10;
		this->animation_state = 9;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C8400
void CSquadEnemy::BounceBackward() {
	if (this->speed < 25.0f / 18.0f) {
		this->fall = 0.46296296f;
		this->state = 0xE;
		this->animation_state = 0xC;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->state = 0xF;
		this->animation_state = 0xD;
		this->speed = this->speed + this->speed;
	}
}

inline void CSquadEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C8460
void CSquadEnemy::BounceRight() {
	this->animation_state = 0x10;
	this->state = 0x13;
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
	this->animation_state = 0x12;
	this->state = 0x15;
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
				this->flags = (this->flags & 0xFCDF7FB9) | 0x4000000;
				this->state = 0x17;
				this->animation_state = 0x14;
				this->draggedDistance = 0.0f;
				this->slot = i;
				this->jumpsLeft = 10;
				this->fall = 0.0f;
				this->speed = 0.0f;
				g_pointRegistry.SetPointEnabled(this->point, 0);
				this->queries[1].mask |= 0x41B;
				vCopy(&this->sweepTo, &this->position);
				this->sweepTo.y += this->sweepTo.w;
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
	if (this->flags & 0x200000) {
		moveAhead(this);
		return;
	}
	this->nextPosition.x = this->motion.x * this->speed * g_step + this->nextPosition.x;
	this->nextPosition.y = this->fall * g_step + this->nextPosition.y;
	this->nextPosition.z = this->motion.z * this->speed * g_step + this->nextPosition.z;
}
