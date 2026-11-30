/* JSRF Decompilation: JSRF/CPathEnemy.cpp
Object 0x000C7240-0x000C941F: the class CPathEnemy (vtable 0x001CE1C8, 77 slots), an enemy of the mission that
walks along the path and picks the player up: its constructor, destructor, Exec and draw functions and the states
of slots 16 to 46. It derives from CActBase and from the path node CPathNode (vtable 0x001CE1B8) at offset
0x44; its second vtable 0x001CE1C0 (slots 0x000C6090, 0x000C9EB0) is the node's, stored over 0x001CE1B8 by the
constructor. The rest of the class is the next object (PathEnemyMotion): Airborne calls forward into it.

Order. Constructor, destructor, Exec0Default, the other Exec and draw functions, the states in the order of the
vtable (slots 36 and 38 each right behind the slot whose body it repeats), then the functions they call. The
destructor and whatever calls nothing behind it come out first; the
constructor waits for the node's constructor, which the compiler writes, and heads the rest with the scalar
deleting destructor behind it; ten states wait for the functions at the end of the file, six of them only for
the inline step along the direction; Exec0Default waits a pass more, for Bounce.

Evidence for the start: the previous object ends with the folded implicit destructor and scalar deleting
destructor of the four kinds of CTouchTrigger (0x000C7210, 0x000C7220; TouchTrigger), a complete class family with
its own factory; 0x000C7240 is the destructor of a different hierarchy (it stores 0x001CE1C8 and 0x001CE1C0, and is
called by the scalar deleting destructor 0x000C87B0 and by the destructors of classes in other objects:
0x000D47B0, 0x000E1E20, 0x000E2470, 0x000E32A0, 0x000F4A30). The data of this object (the vectors at 0x002162D0)
follows the data of TouchTrigger without a gap.

Identical bodies the linker folds: slot 17 into CFlockMember's override 0x000D47F0 (CFlockMember),
slots 27 and 38 into 0x000C7CD0, 32 and 36 into 0x000C7DB0. Slot 15 is folded into 0x000B3DE0 like the other classes.
*/

#include <string.h>
#include "CPathEnemy.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"

static void moveAhead(CPathEnemy * enemy);

// Address: 0x002162D0
// The vectors that the draw of Exec0Default transforms into 0x108, 0x114 and 0x120
static D3DVECTOR g_footOffsets[3] = { { -3.0f, 0.0f, -8.0f }, { 3.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 8.0f } };

// Address: 0x000C8680
// Status: matching
CPathEnemy::CPathEnemy(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x100);
	void ** file = (void **)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0);
	if (file != NULL) {
		this->extraModel_MAYBE = **(EnemyModel ***)file;
	} else {
		this->extraModel_MAYBE = NULL;
	}
	this->flags = 0;
	memset(&this->queries[0], 0, sizeof(CollisionQuery));
	this->queries[0].mask = 0x41B;
	memset(&this->queries[1], 0, sizeof(CollisionQuery));
	this->queries[1].mask = 0x824;
	memset(&this->queries[2], 0, sizeof(CollisionQuery));
	this->tag = -1;
	this->point = -1;
	this->hits = NULL;
	this->tagGlowFrom_MAYBE = 0.0f;
	this->tagGlowTo_MAYBE = 0.0f;
	this->queries[5].mask = 0x41B;
	this->queries[4].mask = 0x41B;
	this->queries[3].mask = 0x41B;
	this->bodyMask1 = 2;
	this->bodyMask2 = 0x207;
	this->queries[2].mask = 0x824;
}

// Address: 0x000C7240
// Status: matching
CPathEnemy::~CPathEnemy() {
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
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
	operator_delete_wrapper(this->pose1);
	operator_delete_wrapper(this->pose2);
	operator_delete_wrapper(this->blendPose);
}

// Address: 0x000C87B0
// Status: matching
// CPathEnemy::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000C9280
// Status: matching
void CPathEnemy::Exec0Default() {
	this->distance = vDist(&this->position, &g_missionPlayer->playerPosition);
	(this->*this->states[this->state])();
	this->UpdateAnimation();
	if (this->animation_state != 4) {
		LTCG::Nop0Arg(this);
	}
	if (this->slot >= 0 && this->state != 0x17) {
		this->slot = -1;
	}
	if (!(this->flags & 0x2000)) {
		this->Bounce();
		PushMatrix();
		SetTranslateTransformedCoord(&this->drawPosition.x);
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
	}
}

// Address: 0x000C7330
// Status: matching
void CPathEnemy::Exec1Default() {
	if (this->flags & 0x2000) {
		return;
	}
	if (this->state != 0x17) {
		this->MoveToDrawPosition();
	} else {
		this->ResolveSweptSphere();
	}
	if (this->owner->flags & 0x4000) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagGlowTo_MAYBE, &this->tagGlowFrom_MAYBE)) {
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
			this->owner->RunCallback(0x11, (int)&this->position);
			this->pointHeld = 1;
		} else {
			AddManagerPoint(this->owner->kind, &this->position);
		}
	}
	if (this->point != -1) {
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(9);
		TransformVertex(&vertex.x, &vertex.x);
		PopMatrix();
		g_pointRegistry.SetPointPosition(this->point, &vertex);
	}
}

// Address: 0x000C74B0
// Status: matching
// Three-way if/else for the flag at 0x24 reproduces the original branches. The
// call on the model is written in both branches of the 0x1000 test, with the model
// in a local: VC7 then hoists its push 0 above the alpha store and loads the model
// once before the test.
void CPathEnemy::DrawListDefault(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->sphereCentre.x, (float *)((BYTE *)this->model->secondMesh + 0x54));
		this->m_fZ = this->sphereCentre.z;
		break;
	case 8:
		if (this->pointHeld != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->pointHeld = 0;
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
		this->visibility = g_missionGeometry->GetVisibility((FadeObject *)this->model, (D3DVECTOR4 *)&this->sphereCentre,
			this->params->config->visibleFrom, this->params->config->visibleTo, this->params->config->visibleFade);
		if (this->visibility == 0) {
			this->flags |= 0x40000;
			PopMatrix();
			return;
		}
		this->flags &= ~0x40000;
		if (this->owner->kind != 0x1C) {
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
			g_missionGeometry->DrawTagProgress(this->tag);
		}
		this->model->alphaOverride = this->fade * this->model->alphaOverride;
		*(DWORD *)&this->model->stage1AlphaOffset = *(DWORD *)&this->light;
		EnemyModel * model = this->model;
		if (!(this->flags & 0x1000)) {
			*(DWORD *)&model->tagGlowFrom_MAYBE = *(DWORD *)&this->tagGlowFrom_MAYBE;
			*(DWORD *)&model->tagGlowTo_MAYBE = *(DWORD *)&this->tagGlowTo_MAYBE;
			model->Draw(this->pose1, 0.0f);
		} else {
			model->Draw(this->pose1, 0.0f);
		}
		PopMatrix();
		if (this->extraModel_MAYBE != NULL && (this->visibility == 1 || this->visibility == 2)
			&& !(this->flags & 0x2000000) && this->state != 0x17) {
			RotateY(g_missionPlayer->angle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->extraModel_MAYBE->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000C7720
// Status: matching
// The call on the model is written in both branches, as in DrawListDefault.
void CPathEnemy::DrawListFreezeCam(unsigned phase) {
	SetTranslateTransformedCoord(&this->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->sphereCentre.x, (float *)((BYTE *)this->model->secondMesh + 0x54));
		this->m_fZ = this->sphereCentre.z;
		break;
	case 8:
		PushMatrix();
		RotateY(this->angles.y + 0x8000);
		if ((this->flags & 0x2000000) || this->state == 0x17) {
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
		}
		this->visibility = g_missionGeometry->GetVisibility((FadeObject *)this->model, (D3DVECTOR4 *)&this->sphereCentre,
			this->params->config->visibleFrom, this->params->config->visibleTo, this->params->config->visibleFade);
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
		this->model->alphaOverride = this->fade * this->model->alphaOverride;
		*(DWORD *)&this->model->stage1AlphaOffset = *(DWORD *)&this->light;
		addModOrClamp(this->file->entries[15], &this->frame, 0.5f, FALSE);
		EnemyModel * model = this->model;
		if (!(this->flags & 0x1000)) {
			*(DWORD *)&model->tagGlowFrom_MAYBE = *(DWORD *)&this->tagGlowFrom_MAYBE;
			*(DWORD *)&model->tagGlowTo_MAYBE = *(DWORD *)&this->tagGlowTo_MAYBE;
			model->Draw(this->file->entries[15], this->frame);
		} else {
			model->Draw(this->file->entries[15], this->frame);
		}
		PopMatrix();
		if (this->extraModel_MAYBE != NULL && (this->visibility == 1 || this->visibility == 2)
			&& !(this->flags & 0x2000000) && this->state != 0x17) {
			RotateY(g_missionPlayer->angle);
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			this->extraModel_MAYBE->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000C7910
// Status: matching
void CPathEnemy::Reset() {
	this->FaceTarget();
	this->lastPosition = this->origin;
	this->drawPosition = this->origin;
	this->position = this->origin;
	this->fallStartY = this->position.y;
	this->queries[0].results.objectResultCnt = 0;
	this->queries[0].results.stageResultCnt = 0;
	this->animationPhase = 0;
	this->blendAnimation = 0;
	this->overlay = 0;
	*(DWORD *)&this->frame = 0;
	*(DWORD *)&this->overlayFrame = 0;
	*(DWORD *)&this->blendFrame = 0;
	*(DWORD *)&this->secondFrame = 0;
	this->angles.z = 0;
	this->angles.x = 0;
	this->state = 1;
	this->animation_state = this->lastAnimationState = 6;
	this->arriveDistance = this->params->config->farRadius;
	this->turnSpeed = 0;
	*(DWORD *)&this->fall = 0;
	*(DWORD *)&this->speed = 0;
	this->footFall[2] = 0.0f;
	this->footFall[1] = 0.0f;
	this->footFall[0] = 0.0f;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->turnTimer = 0;
	this->heldFrames = 0;
	this->slot = -1;
	memset(&this->direction, 0, sizeof(D3DVECTOR));
	memset(&this->motion, 0, sizeof(D3DVECTOR));
	this->pointHeld = 0;
	this->blinkCount = 0;
	this->fadeTime = this->fade = 1.0f;
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Folded with CFlockMember's copy (0x000D47F0), which the linker keeps.
void CPathEnemy::Start_MAYBE() {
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
// Status: matching
void CPathEnemy::WaitForAnimEnd() {
	if ((float)(this->animation->frames - 1) <= this->frame) {
		this->state = 3;
		this->animation_state = 0;
	}
	this->HandleContacts();
}

// Address: 0x000C7AB0
// Status: matching
void CPathEnemy::FollowPath() {
	this->WalkPath();
	if (this->speed == 0.0f && this->fall == 0.0f) {
		if (++this->stillFrames > 0x3C) {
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
// Status: matching
void CPathEnemy::StartHop() {
	this->AimAtWanderPoint();
	this->animation_state = 2;
	this->state = 5;
	this->flags = (this->flags & 0xFFFFFFBF) | 0x2000000;
	this->counter = 0;
	this->soundHandle = this->owner->RunCallback(0xC, (int)&this->position);
	this->MoveForward();
}

// Address: 0x000C87D0
// Status: matching
// The stores are in the order that gives the original's schedule (found by
// trying all orders): the speed store last. MarkGroundHit is in the next
// object: defined in this one, VC7 would know it keeps ecx and drop the
// reload of this before the call to TryPickUpPlayer.
// 0x000C5B40 is called with the owner in ecx (a __thiscall member of
// CFlock).
void CPathEnemy::Airborne() {
	this->owner->PlaySoundAt(this->soundHandle, &this->position);
	this->MoveForward();
	this->MarkGroundHit();
	if (this->flags & 4) {
		if (this->TryPickUpPlayer()) {
			return;
		}
	}
	if (this->verticalSpeed < 0.0f) {
		if (!(this->flags & 0x80)) {
			this->angles.x = 0;
			this->state = 6;
			this->animation_state = 3;
			this->flags |= 0x8000;
			*(DWORD *)&this->speed = 0;
			this->owner->RunCallback(0x12, (int)&this->position);
		}
	} else {
		this->counter++;
	}
}

// Address: 0x000C7B90
// Status: matching
void CPathEnemy::AwaitLanding_MAYBE() {
	if (this->flags & 0x80000000) {
		this->state = 7;
		this->animation_state = 5;
	}
}

// Address: 0x000C7BB0
// Status: matching
void CPathEnemy::GetUp_MAYBE() {
	this->drawPosition.y = this->fall + this->drawPosition.y;
	if (!(this->flags & 0x10)) {
		if (methodReturn0(this)) {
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
// Status: matching
void CPathEnemy::ReturnToPath_MAYBE() {
	float distance = this->WalkPath();
	if (distance <= this->params->config->nearDistance || this->counter++ > 600) {
		this->flags &= 0x7FFFFFFD;
		this->state = 3;
		this->counter = 0;
	}
}

// Address: 0x000C8870
// Status: matching
void CPathEnemy::FlyForwardSoft_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2) {
		this->flags |= 0x8000;
		this->state = 0xC;
		this->counter = 0;
		*(DWORD *)&this->speed = 0;
	}
}

// Address: 0x000C88E0
// Status: matching
void CPathEnemy::FlyForwardHard_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0xB;
		this->animation_state = 0xA;
		*(DWORD *)&this->speed = 0;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7CD0
// Status: matching
void CPathEnemy::LandForward_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->counter = 0;
	}
}

// Slot 38: the body of slot 27, written behind it; the linker keeps one copy.
inline void CPathEnemy::LandLeft_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->counter = 0;
	}
}

// Address: 0x000C7CF0
// Status: matching
void CPathEnemy::PauseForward_MAYBE() {
	if (++this->counter > this->params->config->pauseFrames_MAYBE) {
		UINT flags = this->flags | 0x1000000;
		this->state = 0xD;
		this->animation_state = 0xB;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7D40
// Status: matching
void CPathEnemy::RecoverForward_MAYBE() {
	this->drawPosition.y = this->fall + this->drawPosition.y;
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
// Status: matching
void CPathEnemy::FlyBackwardSoft_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2) {
		this->flags |= 0x8000;
		this->state = 0x11;
		this->counter = 0;
		*(DWORD *)&this->speed = 0;
	}
}

// Address: 0x000C89F0
// Status: matching
void CPathEnemy::FlyBackwardHard_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x10;
		this->animation_state = 0xE;
		*(DWORD *)&this->speed = 0;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7DB0
// Status: matching
void CPathEnemy::LandBackward_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0x11;
		this->counter = 0;
	}
}

// Slot 36: the body of slot 32, written behind it; the linker keeps one copy.
inline void CPathEnemy::LandRight_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0x11;
		this->counter = 0;
	}
}

// Address: 0x000C7DD0
// Status: matching
void CPathEnemy::PauseBackward_MAYBE() {
	if (++this->counter > this->params->config->pauseFrames_MAYBE) {
		UINT flags = this->flags | 0x1000000;
		this->state = 0x12;
		this->animation_state = 0xF;
		this->flags = flags;
		this->counter = 0;
	}
}

// Address: 0x000C7E20
// Status: matching
void CPathEnemy::RecoverBackward_MAYBE() {
	this->drawPosition.y = this->fall + this->drawPosition.y;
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
// Status: matching
void CPathEnemy::FlyRight_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x14;
		this->animation_state = 0x11;
		*(DWORD *)&this->speed = 0;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C8B30
// Status: matching
void CPathEnemy::FlyLeft_MAYBE() {
	moveAhead(this);
	if (this->animationPhase == 2 && !(this->flags & 0x80)) {
		this->flags |= 0x8000;
		this->state = 0x16;
		this->animation_state = 0x13;
		*(DWORD *)&this->speed = 0;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000C7E90
// Status: matching
void CPathEnemy::Held_MAYBE() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL) {
		this->drawPosition = player->holdPositions[this->slot];
	}
	if (this->animation_state == 0x14) {
		float s = 1.0f - this->blendWeight;
		this->drawPosition.x = this->position.x * this->blendWeight + s * this->drawPosition.x;
		this->drawPosition.y = this->position.y * this->blendWeight + s * this->drawPosition.y;
		this->drawPosition.z = this->position.z * this->blendWeight + s * this->drawPosition.z;
		return;
	}
	this->alarm_MAYBE = g_missionPlayer->moveLength + this->alarm_MAYBE;
	if (g_missionPlayer->moveLength > 0.0f) {
		Angles angles = this->angles;
		g_missionGeometry->TurnTowards(&angles.x, &g_missionPlayer->moveVector, 0x38E);
		this->angles.x = angles.x;
		this->angles.y = angles.y;
	} else {
		this->angles.x = g_missionGeometry->MoveAngleTowards(this->angles.x, 0, 0x38E);
	}
	if (g_missionPlayer->prevMovement != 2 && g_missionPlayer->playerMovement == 2) {
		this->dropCounter_MAYBE--;
	}
	if (!(this->alarm_MAYBE > 400.0f) && g_missionGeometry->IsPlayerReachable() && !(this->flags & 0x10) && this->dropCounter_MAYBE > 0) {
		return;
	}
	{
		D3DVECTOR vertex = { 0.0f };
		PushMatrix();
		SetTranslateTransformedCoord(&this->drawPosition.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		if (this->slot == 0) {
			this->model->LoadMeshMatrix(4);
			TransformVertex(&this->drawPosition.x, &vertex.x);
			this->state = 0x19;
		} else {
			this->model->LoadMeshMatrix(8);
			TransformVertex(&this->drawPosition.x, &vertex.x);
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
	*(DWORD *)&this->fall = 0xBC23D70A;
	g_pointRegistry.SetPointEnabled(this->point, 1);
	this->queries[1].mask &= 0xFFFFFBE4;
}

// Address: 0x000C8140
// Status: matching
void CPathEnemy::DropForward_MAYBE() {
	int s = this->animation_state;
	this->drawPosition.y = this->fall + this->drawPosition.y;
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
// Status: matching
void CPathEnemy::DropBackward_MAYBE() {
	int s = this->animation_state;
	this->drawPosition.y = this->fall + this->drawPosition.y;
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
// Status: matching
void CPathEnemy::Tagged_MAYBE() {
	if (this->animation_state == 0x19) {
		this->state = 0x1D;
		this->counter = 0;
		D3DVECTOR vertex;
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(8);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
		if (manager != NULL) {
			manager->CreateEffect(0x26, &vertex, NULL);
		}
	}
}

// Address: 0x000C8BD0
// Status: matching
void CPathEnemy::Escape_MAYBE() {
	this->AdvanceDrawPosition();
	this->state = 0x1C;
	if ((UINT)this->animation_state >= 0xC && (UINT)this->animation_state <= 0x11) {
		this->animation_state = 0x1C;
		return;
	}
	this->animation_state = 0x1A;
}

// Address: 0x000C8C10
// Status: matching
void CPathEnemy::FallAway_MAYBE() {
	this->AdvanceDrawPosition();
	if (!(this->flags & 0x80) || this->fallStartY - this->position.y > 200.0f) {
		this->flags |= 0x2000;
		this->state = 0x1D;
		this->animationPhase = 2;
		this->counter = 0;
		*(DWORD *)&this->speed = 0;
		*(DWORD *)&this->fall = 0;
		D3DVECTOR vertex;
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(this->angles.y + 0x8000);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		this->model->Animate(this->pose1, 0.0f);
		this->model->LoadMeshMatrix(8);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->position.y + 1.0f;
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
		if (manager != NULL) {
			manager->CreateEffect(0x26, &vertex, NULL);
		}
		g_lpTagManager.RemoveTag(this->tag);
		this->tag = -1;
		this->pointHeld = 1;
	}
}

// Address: 0x000C8300
// Status: matching
// The scale store is written in both arms of the step test (as in
// CHoverMember_MAYBE::State18); one store of a selected local after the test
// shifts the registers of the vtable load and of SetDeleteChild's argument.
void CPathEnemy::Vanish_MAYBE() {
	DWORD scale = 0;
	if (this->fadeTime > 0.0f) {
		this->fadeTime -= 1.0f / 180.0f;
		if (this->fadeTime < 0.0f) {
			this->fadeTime = 0.0f;
		}
	}
	if (++this->counter >= 4) {
		this->counter = 0;
		if (this->blinkCount & 1) {
			*(DWORD *)&this->fade = *(DWORD *)&this->fadeTime;
		} else {
			*(DWORD *)&this->fade = scale;
		}
		this->blinkCount++;
		if ((UINT)this->blinkCount >= 0x2D) {
			this->RemoveFromPath();
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			this->flags |= 0x20;
		}
	}
}

// Address: 0x000C8D30
// Status: matching
void CPathEnemy::Bounce() {
	EnemyContact * hit = this->hits;
	if (hit == NULL) {
		return;
	}
	for (; hit != NULL; hit = hit->next) {
		if (hit->kind == 9) {
			goto found;
		}
	}
	return;
found:
	D3DVECTOR * direction = &this->direction;
	D3DVECTOR forward;
	D3DVECTOR cross;
	vInverse(direction, &hit->normal);
	this->direction.y = 0.0f;
	if (this->direction.x == 0.0f && this->direction.z == 0.0f) {
		vInverse(direction, &hit->point);
	} else {
		vNormalized(direction, direction);
	}
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
	float dot = vDot(direction, &forward);
	*(DWORD *)&this->speed = 0x3FB1C71C;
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
	*(DWORD *)&this->speed = 0x3FB1C71C;
	if (hit->depth < 0.0f || hit->depth > this->collider->parts->sphere.w) {
		hit->depth = this->collider->parts->sphere.w;
	}
	vAddProd(&this->drawPosition, direction, hit->depth + 1.0f);
	this->flags = (this->flags & 0xF8FF7FF9) | 0xA00000;
	this->queries[1].mask &= 0xFFFFFBE4;
	if (this->slot >= 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL) {
			player->holdSlots[this->slot] = 0;
		}
		this->slot = -1;
	}
	this->owner->RunCallback(0x10, (int)&this->position);
	if ((UINT)++this->heldFrames >= 10) {
		this->state = 0x1B;
		this->flags |= 0x400000;
	}
}

// Address: 0x000C8F30
// Status: matching
void CPathEnemy::HandleContacts() {
	float speed = 0.0f;
	D3DVECTOR forward;
	D3DVECTOR cross;
	for (EnemyContact * hit = this->hits; hit != NULL; hit = hit->next) {
		if (hit->kind == 0) {
			CFlock * owner = this->owner;
			if (owner->flags & 1) {
				owner->flags |= 0x800;
			}
			g_missionGeometry->ReflectContact(&this->direction, (ColliderResult *)hit, 0.1f, 1.0f);
			if (this->direction.x != 0.0f || this->direction.z != 0.0f) {
				this->direction.y = 0.0f;
				vNormalized(&this->direction, &this->direction);
				speed = g_missionPlayer->playerSpeed;
				if (speed > 25.0f / 18.0f) {
					goto turn;
				}
			}
			if (this->TryPickUpPlayer()) {
				break;
			}
			vProd(&this->direction, &hit->normal, -hit->depth);
			this->flags |= 0x80;
			this->drawPosition.x = this->drawPosition.x + this->direction.x;
			this->drawPosition.z = this->direction.z + this->drawPosition.z;
			break;
		}
		if (hit->kind == 1) {
			vProd(&this->direction, &hit->normal, hit->depth * -0.5f);
			this->drawPosition.x = this->drawPosition.x + this->direction.x;
			this->drawPosition.z = this->direction.z + this->drawPosition.z;
		} else if (hit->kind == 2) {
			g_missionGeometry->ReflectContact(&this->direction, (ColliderResult *)hit, 0.5f, 0.5f);
			if (this->direction.x != 0.0f || this->direction.y != 0.0f || this->direction.z != 0.0f) {
				speed = vNormalizedEx(&this->direction, &this->direction);
			}
		turn:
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
				*(DWORD *)&this->speed = 0x401425ED;
			}
			g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->direction);
			this->flags = (this->flags & 0xFAFF7FBF) | 0xA00000;
			this->queries[1].mask &= 0xFFFFFBE4;
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			this->model->Animate(this->pose1, 0.0f);
			this->model->LoadMeshMatrix(8);
			TransformVertex(&forward.x, NULL);
			CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
			if (manager != NULL) {
				manager->CreateEffect(0x24, &forward, NULL);
			}
			this->model->LoadMeshMatrix(0xB);
			TransformVertex(&forward.x, NULL);
			this->owner->RunCallback(0x10, (int)&forward);
			PopMatrix();
			return;
		}
	}
	this->flags &= 0xFF7FFFFF;
}

// Address: 0x000C83A0
// Status: matching
void CPathEnemy::BounceForward() {
	if (this->speed < 25.0f / 18.0f) {
		*(DWORD *)&this->fall = 0x3EED097B;
		this->state = 9;
		this->animation_state = 8;
		this->speed = this->speed * 1.5f;
	} else {
		*(DWORD *)&this->fall = 0x3F6D097B;
		this->state = 10;
		this->animation_state = 9;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C8400
// Status: matching
void CPathEnemy::BounceBackward() {
	if (this->speed < 25.0f / 18.0f) {
		*(DWORD *)&this->fall = 0x3EED097B;
		this->state = 0xE;
		this->animation_state = 0xC;
		this->speed = this->speed * 1.5f;
	} else {
		*(DWORD *)&this->fall = 0x3F6D097B;
		this->state = 0xF;
		this->animation_state = 0xD;
		this->speed = this->speed + this->speed;
	}
}

// Inline: folded into 0x000B3DE0
inline void CPathEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C8460
// Status: matching
void CPathEnemy::BounceRight() {
	this->animation_state = 0x10;
	this->state = 0x13;
	if (this->speed < 25.0f / 18.0f) {
		*(DWORD *)&this->fall = 0x3EED097B;
		this->speed = this->speed * 1.5f;
	} else {
		*(DWORD *)&this->fall = 0x3F6D097B;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C84B0
// Status: matching
void CPathEnemy::BounceLeft() {
	this->animation_state = 0x12;
	this->state = 0x15;
	if (this->speed < 25.0f / 18.0f) {
		*(DWORD *)&this->fall = 0x3EED097B;
		this->speed = this->speed * 1.5f;
	} else {
		*(DWORD *)&this->fall = 0x3F6D097B;
		this->speed = this->speed + this->speed;
	}
}

// Address: 0x000C8500
// Status: matching
// The closing stores are in the order that gives the original's schedule
// (found by trying all orders of the five statements).
BOOL CPathEnemy::TryPickUpPlayer() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL && g_missionGeometry->IsPlayerReachable()) {
		for (UINT i = 0; i < 3; i++) {
			if (player->holdSlots[i] == 0) {
				player->holdSlots[i] = 1;
				this->flags = (this->flags & 0xFCDF7FB9) | 0x4000000;
				this->state = 0x17;
				this->animation_state = 0x14;
				this->alarm_MAYBE = 0.0f;
				this->slot = i;
				this->dropCounter_MAYBE = 10;
				*(DWORD *)&this->fall = 0;
				*(DWORD *)&this->speed = 0;
				g_pointRegistry.SetPointEnabled(this->point, 0);
				this->queries[1].mask |= 0x41B;
				*(DWORD *)&this->sweepTo.x = *(DWORD *)&this->position.x;
				*(DWORD *)&this->sweepTo.y = *(DWORD *)&this->position.y;
				this->sweepTo.y = this->sweepTo.w + this->sweepTo.y;
				*(DWORD *)&this->sweepTo.z = *(DWORD *)&this->position.z;
				return TRUE;
			}
		}
	}
	return FALSE;
}

// A step along the direction
static inline void moveAhead(CPathEnemy * enemy) {
	enemy->drawPosition.x = enemy->direction.x * enemy->speed + enemy->drawPosition.x;
	enemy->drawPosition.y = enemy->fall + enemy->drawPosition.y;
	enemy->drawPosition.z = enemy->direction.z * enemy->speed + enemy->drawPosition.z;
}

// Address: 0x000C8600
// Status: matching
void CPathEnemy::AdvanceDrawPosition() {
	if (this->flags & 0x200000) {
		moveAhead(this);
		return;
	}
	this->drawPosition.x = this->motion.x * this->speed + this->drawPosition.x;
	this->drawPosition.y = this->fall + this->drawPosition.y;
	this->drawPosition.z = this->motion.z * this->speed + this->drawPosition.z;
}
