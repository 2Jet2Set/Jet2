/* CPlacedEnemy: a hovering target, base of CPlacedKigurumi. Its animations are in
PlacedEnemyAnimations.cpp. */

#include <string.h>
#include "CPlacedEnemy.hpp"

#include "../Mission/StageFlagRecord.hpp"
#include "../Files/Files.hpp"
#include "../Files/FileManager.hpp" // EnemyFile
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

static void moveAhead(CPlacedEnemy * enemy);

extern TagData g_placedEnemyTagData;
extern ColliderSphere g_placedEnemyCollider;
extern D3DVECTOR g_muzzlePlace;
extern PlacedEnemyConfig g_placedEnemyConfig;
extern PlacedEnemyDelays g_placedEnemyDelays;
// Address: 0x000F4C80
// Sound callback for the owner's events. Events 10 and 16 pick one of a few sounds at random.
int __cdecl PlayPlacedEnemySound(int event, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(3);
	int id;
	switch (event) {
	case 8:
		id = 0;
		break;
	case 10:
		id = 6 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 12:
		id = 0xC;
		break;
	case 16:
		id = 0x10 - (int)(g_missionPlayer->random->get() * -3.0f);
		break;
	case 17:
		id = 0x13;
		break;
	case 18:
		id = 0x19;
		break;
	case 4:
		group = 0x22;
		id = 4;
		break;
	case 5:
		group = 0x22;
		id = 5;
		break;
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(group, id, position);
}

// Address: 0x000F5E70
CPlacedEnemy::CPlacedEnemy(CMissionObject * lpParent, eACTID ActID, eACTFLAG Flags, PlacedEnemyRecord * record)
	: CActBase(lpParent, ActID, Flags) {
	switch (lpParent->kind) {
	case eMISSIONKIND_PLACEDZAKO: {
		EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_ZAKO, 0, 0);
		this->model = (EnemyModel *)file->models[1];
		this->file = (PlacedEnemyAnims *)file->animations;
		break;
	}
	case eMISSIONKIND_PLACEDKIGURUMI: {
		EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_KIGURUMI, 0, 0);
		this->model = (EnemyModel *)file->models[2];
		this->file = (PlacedEnemyAnims *)file->animations;
		break;
	}
	}
	this->startPosition = record->position;
	this->startHeading = record->angles.y;
	this->lastAnimState = 0;
	this->animState = 0;
	this->animPhase = 0;
	this->animation = this->file->entries[15];
	this->turnFrame = 0.0f;
	this->frame = 0.0f;
	this->turnPoseTime = 0;
	this->blendFromFrame = 0.0f;
	this->state = 0;
	this->flags = 0x101;
	this->sphere = this->model->wholeMesh->sphere;
	this->currentPose = NewAnimation(this->file->entries[0], 1);
	this->secondPose = NewAnimation(this->file->entries[0], 1);
	this->savedPose = NewAnimation(this->file->entries[0], 1);
	PoseTreeAtTime(this->model->meshes, this->currentPose, 0, this->animation, 0.0f);
	memset(&this->query, 0, sizeof(CollisionQuery));
	this->query.mask = 0x41B;
	this->collider = NULL;
	this->colliderTemplate = NULL;
	this->sphereQuery.results = NULL;
	this->config = &g_placedEnemyConfig;
	this->delays = &g_placedEnemyDelays;
	this->tag = -1;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	this->point = g_pointRegistry.AddPoint(1, FALSE, -1, -1);
	if (this->point != -1) {
		g_pointRegistry.SetPointEnabled(this->point, FALSE);
	}
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0);
	if (file != NULL) {
		this->shadowModel = (EnemyModel *)file->models[0];
	} else {
		this->shadowModel = NULL;
	}
	this->secondGunSound = -1;
	this->gunSound = -1;
}

// Address: 0x000F60C0
CPlacedEnemy::~CPlacedEnemy() {
	this->SetSoundsPlaying(FALSE);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
	FreeAnimation(this->currentPose);
	FreeAnimation(this->secondPose);
	FreeAnimation(this->savedPose);
}

// Address: 0x000F61D0
// Runs the state, moves the sounds, sets up the colliders and shows the tag when the player is near. Runs every tick.
void CPlacedEnemy::Exec0Default() {
	TICK_EVERY(this);
	this->distance = vDist(&this->position, &g_missionPlayer->playerPosition);
	(this->*g_placedEnemyStateTable[this->state])();
	this->UpdateAnimation();
	PushMatrix();
	TranslateCoord(&this->target.x);
	RotateY(this->angles.y + 0x8000);
	this->model->Animate(this->currentPose, 0.0f);
	this->SetupCollision();
	if (this->tag != -1 && !(this->flags & 0x1001)) {
		if ((this->flags & 0x8000) && this->distance < 100.0f) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
			PopMatrix();
			return;
		}
		g_lpTagManager.SetTagActive(this->tag, FALSE);
	}
	PopMatrix();
}

// Address: 0x000F62B0
void CPlacedEnemy::Exec1Default() {
	this->MoveAlongGround();
	this->position = this->target;
	if (!(this->flags & 0x2000)) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->flags &= 0xFEDF7FFF;
			this->flags |= 0x2000;
			this->state = 0xF;
			this->animState = 0xB;
			this->RemoveFromOwner();
			this->counter = 0;
			this->releasePoint = 1;
			this->owner->RunCallback(0x11, &this->position);
		} else if (g_frame) {
			AddMapObject(this->owner->kind, &this->position);
		}
		if (this->point != -1) {
			PushMatrix();
			TranslateCoord(&this->position.x);
			this->model->Animate(this->currentPose, 0.0f);
			this->model->LoadMeshMatrix(9);
			D3DVECTOR vertex;
			TransformVertex(&vertex.x, NULL);
			PopMatrix();
			g_pointRegistry.SetPointPosition(this->point, &vertex);
		}
	}
}

// Address: 0x000F4DD0
// Pass 7 takes the sort depth, pass 8 draws the model
void CPlacedEnemy::DrawListDefault(unsigned phase) {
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
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		if (this->flags & 0x100) {
			this->visibility = 0;
			return;
		}
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->config->nearLimit, this->config->fadeDistance, this->config->hideDistance);
		if (this->visibility == 0) {
			this->flags |= 0x40000;
			PopMatrix();
			return;
		}
		this->flags &= ~0x40000;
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
		EnemyModel * model = this->model;
		if (!(this->flags & 0x1000)) {
			model->tagFraction = this->tagFraction;
			model->tagOffset = this->tagOffset;
			model->Draw(this->currentPose, 0.0f);
			if (this->flags & 0x8000) {
				g_missionGeometry->DrawTagMarker(this->tag);
			}
		} else {
			model->Draw(this->currentPose, 0.0f);
		}
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == 1 || this->visibility == 2)) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000F4FF0
// DrawListDefault without the hide flags, with the animation still running
void CPlacedEnemy::DrawListFreezeCam(unsigned phase) {
	TranslateCoord(&this->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->sphere.x, &this->model->wholeMesh->sphere.x);
		this->m_fZ = this->sphere.z;
		break;
	case 8:
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(this->model, &this->sphere,
			this->config->nearLimit, this->config->fadeDistance, this->config->hideDistance);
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
		if (this->shadowModel != NULL && (this->visibility == 1 || this->visibility == 2)) {
			RotateY(g_missionPlayer->lightAngle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

inline void CPlacedEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000F51A0
// Puts the object at its start and registers its tag and collider
void CPlacedEnemy::PlaceAtStart() {
	if (this->owner->flags & 0x4000) {
		this->tag = g_lpTagManager.AddTag(&g_placedEnemyTagData, -1, -1, TRUE, 0.5f, 1, this->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
	}
	this->target = this->startPosition;
	this->position = this->startPosition;
	this->angles.y = this->startHeading;
	this->angles.z = 0;
	this->angles.x = 0;
	this->state = 1;
	this->lastAnimState = 0;
	this->animState = 0;
	this->animPhase = 0;
	this->blendFrom = NULL;
	this->turnAnim = NULL;
	this->frame = 0.0f;
	this->turnPoseTime = 0;
	this->blendFromFrame = 0.0f;
	this->turnFrame = 0.0f;
	this->fall = 0.0f;
	this->speed = 0.0f;
	this->pickupSpawned = 0;
	this->counter = 0;
	memset(&this->moveDirection, 0, sizeof(D3DVECTOR));
	memset(&this->step, 0, sizeof(D3DVECTOR));
	this->releasePoint = 0;
	this->blinkCount = 0;
	this->blink = 1.0f;
	this->fadeLevel = 1.0f;
	this->collider = g_collisionManager.createColliderSphere(&g_placedEnemyCollider);
	this->colliderTemplate = &g_placedEnemyCollider;
	this->sphereQuery.collider = this->collider;
	this->sphereQuery.mask1 = 2;
	this->sphereQuery.mask2 = 1;
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000F5310
// Shows the object once it's out of view, then rests
void CPlacedEnemy::WaitUntilOutOfView() {
	if (this->flags & 0x100) {
		if (!g_missionGeometry->IsSphereInView(&this->sphere, this->config->hideDistance)) {
			this->flags &= ~0x101;
			if (this->point != -1) {
				g_pointRegistry.SetPointEnabled(this->point, TRUE);
			}
			this->state = 2;
			this->animState = 0;
		}
	}
}

// Address: 0x000F5380
// Rests until the player comes within 150
void CPlacedEnemy::Stand() {
	if (DistanceXZ(&this->position.x, &g_missionPlayer->playerPosition.x) <= 150.0f) {
		this->state = 3;
		this->animState = 1;
		this->owner->RunCallback(10, &this->position);
	}
	this->HandleContacts();
}

// Address: 0x000F53E0
// Picks the next state by the player's distance once the animation ends
void CPlacedEnemy::RaiseGun() {
	if ((float)this->animation->frames - 1.0f <= this->frame) {
		this->counter = this->delays->firstShotFrames;
		float distance = DistanceXZ(&this->position.x, &g_missionPlayer->playerPosition.x);
		if (distance <= 100.0f) {
			this->state = 5;
			this->animState = 3;
			this->owner->RunCallback(0xC, &this->position);
		} else if (distance <= 150.0f) {
			this->state = 4;
			this->animState = 2;
			this->owner->RunCallback(0xC, &this->position);
		} else {
			this->state = 6;
			this->animState = 4;
		}
	}
	this->HandleContacts();
}

// Address: 0x000F63E0
void CPlacedEnemy::ShootAhead() {
	if (g_frame) {
		this->counter--;
		if (this->counter <= 0) {
			this->Shoot(FALSE);
			this->counter = this->delays->shotInterval;
		}
	}
	this->SetSoundsPlaying(TRUE);
	float distance = DistanceXZ(&this->position.x, &g_missionPlayer->playerPosition.x);
	if (distance <= 100.0f) {
		this->state = 5;
		this->animState = 3;
	} else if (distance > 150.0f) {
		this->state = 6;
		this->animState = 4;
	}
	this->HandleContacts();
}

// Address: 0x000F6480
void CPlacedEnemy::ShootAtPlayer() {
	this->TurnTowardPlayer();
	if (g_frame) {
		this->counter--;
		if (this->counter <= 0) {
			this->Shoot(TRUE);
			this->counter = this->delays->shotInterval;
		}
	}
	this->SetSoundsPlaying(TRUE);
	if (DistanceXZ(&this->position.x, &g_missionPlayer->playerPosition.x) > 150.0f) {
		this->state = 6;
		this->animState = 4;
	}
	this->HandleContacts();
}

// Address: 0x000F6500
void CPlacedEnemy::LowerGun() {
	this->SetSoundsPlaying(FALSE);
	if (this->animState != 4) {
		this->state = 2;
		this->animState = 0;
	}
	this->HandleContacts();
}

// Address: 0x000F54C0
// Waits hitFrames, then goes to state 8
void CPlacedEnemy::LieForward() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter > this->config->hitFrames) {
		this->state = 8;
		this->animState = 5;
		this->flags |= 0x1000000;
		this->counter = 0;
	}
}

// Address: 0x000F5510
void CPlacedEnemy::GetUpForward() {
	this->target.y = this->fall * g_step + this->target.y;
	if (this->animState != 5) {
		this->flags &= 0xFEDF7FFF;
		this->state = 2;
		this->animState = 0;
	}
	this->HandleContacts();
}

// Address: 0x000F5550
// Waits hitFrames, then goes to state 10
void CPlacedEnemy::LieBackward() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter > this->config->hitFrames) {
		this->state = 10;
		this->animState = 6;
		this->flags |= 0x1000000;
		this->counter = 0;
	}
}

// Address: 0x000F55A0
void CPlacedEnemy::GetUpBackward() {
	this->target.y = this->fall * g_step + this->target.y;
	if (this->animState != 6) {
		this->flags &= 0xFEDF7FFF;
		this->state = 2;
		this->animState = 0;
	}
	this->HandleContacts();
}

// Address: 0x000F6580
void CPlacedEnemy::FlyRight() {
	moveAhead(this);
	if (this->animPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0xC;
		this->animState = 8;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->moveDirection);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000F55E0
void CPlacedEnemy::LandRight() {
	if (this->animPhase == 2) {
		this->state = 9;
		this->counter = 0;
	}
}

// Address: 0x000F6620
void CPlacedEnemy::FlyLeft() {
	moveAhead(this);
	if (this->animPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0xE;
		this->animState = 10;
		this->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->moveDirection);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000F5600
void CPlacedEnemy::LandLeft() {
	if (this->animPhase == 2) {
		this->state = 7;
		this->counter = 0;
	}
}

// Address: 0x000F5620
void CPlacedEnemy::Tagged() {
	if (this->animState == 0xC) {
		this->state = 0x12;
	}
}

// Address: 0x000F66C0
void CPlacedEnemy::StartFatalFall() {
	this->AdvanceTarget();
	this->state = 0x11;
	if ((UINT)this->animState >= 6 && (UINT)this->animState <= 8) {
		this->animState = 0xF;
	} else {
		this->animState = 0xD;
	}
}

// Address: 0x000F6700
void CPlacedEnemy::FatalFall() {
	this->AdvanceTarget();
	if (!(this->flags & 0x80) || this->fallStartY - this->position.y > 200.0f) {
		this->flags |= 0x2000;
		this->state = 0x12;
		this->animPhase = 2;
		this->RemoveFromOwner();
		this->counter = 0;
		this->releasePoint = 1;
	}
}

// Address: 0x000F5640
// Blinks and fades out, then deletes itself
void CPlacedEnemy::Vanish() {
	if (this->fadeLevel > 0.0f) {
		this->fadeLevel = this->fadeLevel - 0.0055555557f * g_step;
		if (this->fadeLevel < 0.0f) {
			this->fadeLevel = 0.0f;
		}
	}
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter >= 4) {
		this->counter = 0;
		if (this->blinkCount & 1) {
			this->blink = this->fadeLevel;
		} else {
			this->blink = 0.0f;
		}
		this->blinkCount++;
		if (this->blinkCount >= 0x2D) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			this->flags |= 0x20;
			g_missionGeometry->ShowDefeatedCount();
		}
	}
}

// Address: 0x000F6770
// Slot 35: if a type 0 contact comes while the player is faster than 1.389, launches the object away from it and
// starts the hit effect and sound. Otherwise clears flag 0x800000.
void CPlacedEnemy::HandleContacts() {
	for (ColliderResult * hit = this->sphereQuery.results; hit != NULL; hit = hit->next) {
		if (hit->otherType == 0) {
			g_missionGeometry->ReflectContact(&this->moveDirection, hit, 0.0f, 1.0f);
			if (this->moveDirection.x != 0.0f || this->moveDirection.z != 0.0f) {
				this->moveDirection.y = 0.0f;
				vNormalized(&this->moveDirection, &this->moveDirection);
				if (g_missionPlayer->playerSpeed > 1.3888888f) {
					this->owner->speed = 0;
					D3DVECTOR vertex;
					vVecProd(&vertex, &this->step, &this->moveDirection);
					if (vertex.y >= 0.0f) {
						this->BounceRight();
					} else {
						this->BounceLeft();
					}
					this->flags = (this->flags & 0xFCFF7FFF) | 0xA00000;
					PushIdentityMatrix();
					TranslateCoord(&this->position.x);
					this->model->Animate(this->currentPose, 0.0f);
					this->model->LoadMeshMatrix(9);
					TransformVertex(&vertex.x, NULL);
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						effects->CreateEffect(0x24, &vertex, NULL);
					}
					this->owner->RunCallback(0x10, &vertex);
					PopMatrix();
					this->SetSoundsPlaying(FALSE);
					return;
				}
			}
			break;
		}
	}
	this->flags &= 0xFF7FFFFF;
}

// Address: 0x000F56F0
void CPlacedEnemy::TurnTowardPlayer() {
	this->turnStartHeading = this->angles.y;
	D3DVECTOR direction;
	vDiff(&direction, &g_missionPlayer->playerPosition, &this->position);
	Angles angles = this->angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, TickWhole(TickRest(this, 0), (float)this->config->turnStep));
	this->angles.y = angles.y;
}

// Address: 0x000F5760
// Throws an object from the model's current pose, with a hit effect
void CPlacedEnemy::Shoot(BOOL aimAtPlayer) {
	D3DVECTOR direction = { 0.0f, -1.0f, 0.0f };
	D3DVECTOR point;
	PushMatrix();
	TranslateCoord(&this->position.x);
	RotateY(this->angles.y + 0x8000);
	this->model->Animate(this->currentPose, 0.0f);
	this->model->LoadMeshMatrix(0xF);
	TransformVertex(&point.x, &g_muzzlePlace.x);
	TransformNormal(&direction.x, &direction.x);
	PopMatrix();
	if (aimAtPlayer) {
		D3DVECTOR player = g_missionPlayer->olderPositionCopy;
		player.y += 5.0f;
		vSub(&player, &point);
		direction.y = player.y / FSqrt(player.x * player.x + player.z * player.z);
	}
	SpawnShot(NULL, &point, &direction, 0);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x1D, &point, NULL);
	}
}

// Address: 0x000F5890
void CPlacedEnemy::BounceRight() {
	this->animState = 7;
	this->state = 0xB;
	if (this->speed < 1.3888888f) {
		this->fall = 0.46296296f;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000F58E0
void CPlacedEnemy::BounceLeft() {
	this->animState = 9;
	this->state = 0xD;
	if (this->speed < 1.3888888f) {
		this->fall = 0.46296296f;
		this->speed = this->speed * 1.5f;
	} else {
		this->fall = 0.9259259f;
		this->speed = this->speed + this->speed;
	}
}

static inline void moveAhead(CPlacedEnemy * enemy) {
	enemy->target.x = enemy->moveDirection.x * enemy->speed * g_step + enemy->target.x;
	enemy->target.y = enemy->fall * g_step + enemy->target.y;
	enemy->target.z = enemy->moveDirection.z * enemy->speed * g_step + enemy->target.z;
}

// Address: 0x000F5930
// Moves the end point by the step and the fall, or along the launch direction while flag 0x200000 is set
void CPlacedEnemy::AdvanceTarget() {
	if (this->flags & 0x200000) {
		moveAhead(this);
		return;
	}
	this->target.x = this->step.x * this->speed * g_step + this->target.x;
	this->target.y = this->fall * g_step + this->target.y;
	this->target.z = this->step.z * this->speed * g_step + this->target.z;
}

// Address: 0x000F59B0
// Moves to the end point along the stage. Falls when there's no ground.
void CPlacedEnemy::MoveAlongGround() {
	if (this->flags & 0x2000100) {
		return;
	}
	this->flags &= ~0x200;
	if (!(this->flags & 0x80) && this->speed == 0.0f && this->fall == 0.0f) {
		return;
	}
	SegmentHits out;
	D3DVECTOR from;
	D3DVECTOR to;
	void * hit;
	if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		from = this->position;
		from.y += 3.0f;
		to = this->target;
		if (!(this->flags & 0x200000)) {
			to.y -= 1.0f;
		}
		if (g_collisionManager.TraceSegment(&this->query.results, &from, &to, &out, 0xFFFF, -1)) {
			if (g_collisionManager.NearestContact(&out, &hit) == 0) {
				this->flags &= ~0x4000000;
				this->target = ((SegmentStageHit *)hit)->point;
			} else {
				this->flags |= 0x4000000;
				this->target = ((SegmentObjectHit *)hit)->point;
			}
			vDiff(&this->step, &this->target, &this->position);
			if (g_step != 1.0f) {
				// per-frame move, the states read it as a speed
				vProd(&this->step, &this->step, 1.0f / g_step);
			}
			if (!(this->flags & 0x200000)) {
				this->fall = this->step.y;
			}
			this->flags &= ~0x80;
			return;
		}
	}
	if (!(this->flags & 0x200000) && this->fall > 0.0f) {
		this->fall = 0.0f;
	}
	this->fall = this->fall - this->config->fallAccel * g_step;
	float limit = -this->config->fallLimit;
	if (this->fall < limit) {
		this->fall = limit;
	}
	this->angles.x = 0;
	if (this->flags & 0x80) {
		if (!(this->flags & 0x400000) && 30.0f < this->fallStartY - this->target.y) {
			this->state = 0x10;
			this->flags |= 0x400000;
		}
	} else {
		this->flags |= 0x80;
		this->fallStartY = this->target.y;
	}
}

// Address: 0x000F5C00
// Sets up the collider when the player is near, and the ground query under the move
void CPlacedEnemy::SetupCollision() {
	if (this->flags & 0x2000100) {
		this->query.results.objectResultCnt = 0;
		this->query.results.stageResultCnt = 0;
		this->sphereQuery.results = NULL;
		return;
	}
	if (this->distance < 80.0f && ((this->flags & 0x1000000) || !(this->flags & 0x200000))) {
		g_collisionManager.TransformSphereCollider(this->collider, this->colliderTemplate);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
	} else {
		if (this->distance < 100.0f) {
			g_collisionManager.TransformSphereCollider(this->collider, this->colliderTemplate);
		}
		this->sphereQuery.results = NULL;
	}
	if (!(this->flags & 0x80) && this->speed == 0.0f && this->fall == 0.0f) {
		this->query.results.objectResultCnt = 0;
		this->query.results.stageResultCnt = 0;
		return;
	}
	D3DVECTOR points[2];
	points[0] = this->position;
	points[0].y += 3.0f;
	points[1] = this->target;
	points[1].y -= 1.0f;
	g_collisionManager.PointsBounds(&this->query.bounds, points, 2);
	g_collisionManager.addQuery(&this->query, -1);
}

// Address: 0x000F5D70
// Starts or moves the two sounds, or stops them
inline void CPlacedEnemy::SetSoundsPlaying(BOOL playing) {
	if (playing) {
		if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
			this->owner->MoveSoundHandle(this->gunSound, &this->position);
		} else if (g_frame) {
			this->gunSound = this->owner->RunCallback(4, &this->position);
		}
		if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
			this->owner->MoveSoundHandle(this->secondGunSound, &this->position);
		} else if (g_frame) {
			this->secondGunSound = this->owner->RunCallback(5, &this->position);
		}
	} else {
		if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
			this->owner->StopSoundHandle(&this->gunSound);
		}
		if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
			this->owner->StopSoundHandle(&this->secondGunSound);
		}
	}
}

// Address: 0x000F6930
void __cdecl MakePlacedEnemy(CMissionObject * owner, PlacedEnemyRecords * record) {
	PlacedEnemyRecord * entry = record->records;
	CMissionMember * prev = NULL;
	for (UINT i = 0; i < record->count; i++, entry++) {
		CPlacedEnemy * member = new CPlacedEnemy(owner, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)0x100, entry);
		member->AddToOwner(prev, owner, i);
		prev = member;
	}
	owner->callback = PlayPlacedEnemySound;
}

// Address: 0x0018C5B0
// Address: 0x00258800
PlacedEnemyState g_placedEnemyStateTable[19] = {
	&CPlacedEnemy::PlaceAtStart, &CPlacedEnemy::WaitUntilOutOfView, &CPlacedEnemy::Stand,
	&CPlacedEnemy::RaiseGun, &CPlacedEnemy::ShootAhead, &CPlacedEnemy::ShootAtPlayer,
	&CPlacedEnemy::LowerGun, &CPlacedEnemy::LieForward, &CPlacedEnemy::GetUpForward,
	&CPlacedEnemy::LieBackward, &CPlacedEnemy::GetUpBackward, &CPlacedEnemy::FlyRight,
	&CPlacedEnemy::LandRight, &CPlacedEnemy::FlyLeft, &CPlacedEnemy::LandLeft,
	&CPlacedEnemy::Tagged, &CPlacedEnemy::StartFatalFall, &CPlacedEnemy::FatalFall,
	&CPlacedEnemy::Vanish,
};

// Address: 0x0018C6F0
// Address: 0x00258778
PlacedEnemyState g_placedEnemyAnimationTable[17] = {
	&CPlacedEnemy::PlayStand, &CPlacedEnemy::PlayRaiseGun, &CPlacedEnemy::PlayShoot,
	&CPlacedEnemy::PlayShootTurning, &CPlacedEnemy::PlayLowerGun, &CPlacedEnemy::PlayGetUpForward,
	&CPlacedEnemy::PlayGetUpBackward, &CPlacedEnemy::PlayFlyRight, &CPlacedEnemy::PlayLandRight,
	&CPlacedEnemy::PlayFlyLeft, &CPlacedEnemy::PlayLandLeft, &CPlacedEnemy::PlayTagged,
	&CPlacedEnemy::HoldLastFrame, &CPlacedEnemy::PlayFallForward, &CPlacedEnemy::PlayFallForwardLanding,
	&CPlacedEnemy::PlayFallBackward, &CPlacedEnemy::PlayFallBackwardLanding,
};
