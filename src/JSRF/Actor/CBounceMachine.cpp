/* CBounceMachine: walks a list of points and bounces off the stage. Its animations are in BounceAnimations.cpp. */

#include <string.h>
#include "CBounceMachine.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Contacts from this tick's collider test, kept because Update reads them a tick or a frame later. The manager reuses
// its own pool on every test. Call KeepContacts in the LateUpdate of the same tick and read the list it returns.
static struct {
	const void * owner;
	ColliderResult results[16];
} s_keptContacts[64];

ColliderResult * KeepContacts(const void * owner, ColliderResult * list) {
	ColliderResult kept[16];
	UINT count = 0;
	for (ColliderResult * hit = list; hit != NULL && count < 16; hit = hit->next) {
		kept[count++] = *hit;
	}
	int place = -1;
	for (int i = 0; i < 64; i++) {
		if (s_keptContacts[i].owner == owner) {
			s_keptContacts[i].owner = NULL;
			place = i;
		}
	}
	if (count == 0) {
		return NULL;
	}
	for (int i = 0; i < 64 && place < 0; i++) {
		if (s_keptContacts[i].owner == NULL) {
			place = i;
		}
	}
	if (place < 0) {
		return NULL;
	}
	s_keptContacts[place].owner = owner;
	for (UINT i = 0; i < count; i++) {
		s_keptContacts[place].results[i] = kept[i];
		s_keptContacts[place].results[i].next = i + 1 < count ? &s_keptContacts[place].results[i + 1] : NULL;
	}
	return s_keptContacts[place].results;
}

// Frees the owner's slot
void ForgetContacts(const void * owner) {
	for (int i = 0; i < 64; i++) {
		if (s_keptContacts[i].owner == owner) {
			s_keptContacts[i].owner = NULL;
		}
	}
}

// Address: 0x002177D0
static TagMarkSource g_bounceTagMark = {
	{ {
		{ -30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, 30.0f },
		{ -30.0f, -39.999996f, 30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ -30.0f, 40.000004f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.71777f, 0.016741f },
	{ 0.0f, 15.51777f, 0.016741f }
};

// Address: 0x00217878
static TagData g_bounceTag = {
	{ {
		{ -30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, 30.0f },
		{ -30.0f, -39.999996f, 30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ -30.0f, 40.000004f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.71777f, 0.016741f },
	{ { &g_bounceTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00217930
static RouteWalkerParams g_bounceParams = {
	0x12C, 1.388888836f, 1.62037039f, 0.23148148f, 0.023148147f, 0.09259259f, 250.0f, 100.0f, 100.0f, 100.0f, 10.0f, 10.0f,
	100.0f, 300.0f, 600.0f, 0.05f, 1.388888836f, 100.0f, 60, 0x1555, 0x71C, 0x4650, 0x5A
};

// Address: 0x0021798C
static BounceHelperRecord g_bounceHelperParams = {
	0x6B, 1, 250.0f, 6, 0x30, 1, 0x30, 0x5A, 0
};

// Address: 0x002179B0
static ColliderSpherePart g_bounceColliderParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 1 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 1 }
};

// Address: 0x002179F8
static ColliderSphere g_bounceCollider = { g_bounceColliderParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

// Address: 0x00217A10
D3DVECTOR g_throwOffset_MAYBE = { 0.14f, -5.32f, -1.1f };

// Indexed by state. The last four are CPlayerPoint_MAYBE's.

// Address: 0x00217A20
BounceMachineState g_bounceStates[38] = {
	&CBounceMachine::PlaceAtStart, &CBounceMachine::WaitForPath, &CBounceMachine::LocateInGraph, &CBounceMachine::SlowAndWait,
	&CBounceMachine::State4, &CBounceMachine::PatrolRoute, &CBounceMachine::FollowToPoint, &CBounceMachine::ApproachTarget,
	&CBounceMachine::State8, &CBounceMachine::State9, &CBounceMachine::ChasePlayer, &CBounceMachine::EndChase,
	&CBounceMachine::CheckKey_MAYBE, &CBounceMachine::WalkOnRoute, &CBounceMachine::State14, &CBounceMachine::State15,
	&CBounceMachine::State16, &CBounceMachine::State17, &CBounceMachine::States18And29, &CBounceMachine::State19,
	&CBounceMachine::State20, &CBounceMachine::State21, &CBounceMachine::State22, &CBounceMachine::States23And27,
	&CBounceMachine::State24, &CBounceMachine::State25, &CBounceMachine::State26, &CBounceMachine::States23And27,
	&CBounceMachine::State28, &CBounceMachine::States18And29, &CBounceMachine::State30, &CBounceMachine::State31,
	&CBounceMachine::State32, &CBounceMachine::State33, (BounceMachineState)&CPlayerPoint_MAYBE::FadeIn, (BounceMachineState)&CPlayerPoint_MAYBE::MoveToPlayer,
	(BounceMachineState)&CPlayerPoint_MAYBE::StayAtPlayer, (BounceMachineState)&CPlayerPoint_MAYBE::FadeOut
};

// Address: 0x000DC9F0
// Sound callback for the owner's events. Events 9, 12 and 16 pick one of a few sounds at random.
int __cdecl RequestBounceSound(int event, D3DVECTOR * origin) {
	D3DVECTOR * position = origin;
	int sound = g_missionGeometry->GetSoundGroup(1);
	int kind;
	switch (event) {
	case 8:
		kind = 0;
		break;
	case 12:
		kind = 1 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 14:
		kind = 3;
		break;
	case 15:
		kind = 4;
		break;
	case 9:
		kind = 5 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 16:
		kind = 9 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 17:
		kind = 11;
		break;
	case 0:
		kind = 12;
		break;
	case 23:
		kind = 13;
		break;
	case 24:
		kind = 14;
		break;
	case 25:
		kind = 15;
		break;
	case 26:
		kind = 16;
		break;
	default:
		kind = -1;
		break;
	}
	if (kind != -1) {
		return g_missionPlayer->RequestSound(sound, kind, position);
	}
	return -1;
}

// Address: 0x000DDF50
void __cdecl MakeBounceMachine(CFlock * owner, MissionRecord * record) {
	CBounceMachine * machine = new CBounceMachine(owner);
	CFlockChain_MAYBE * helper = new CFlockChain_MAYBE;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | 0x100);
	machine->owner = owner;
	machine->params = &g_bounceParams;
	machine->points = (D3DVECTOR4 *)record->data;
	machine->count = record->count;
	helper->owner = owner;
	helper->params = &g_bounceHelperParams;
	owner->walker = machine;
	owner->flockState_MAYBE = helper;
	owner->first = NULL;
	owner->callback = RequestBounceSound;
}

// Address: 0x000DCBC0
CBounceMachine::CBounceMachine(CFlock * owner) {
	BounceEnemyFile * file = (BounceEnemyFile *)FileGet(eFILETYPE_ENEMY, 1, 0, 0);
	this->models = file->models;
	this->file = file->animations;
	this->index1 = 4;
	this->index2 = 6;
	this->index3 = 0xB;
	this->vertex = this->models[0]->secondMesh->sphere;
	this->state = 0;
	this->lastAnimation = 0;
	this->animationNumber = 0;
	this->animPhase = 0;
	this->walkFrame = 0.0f;
	this->frame = 0.0f;
	this->weightOverlay = 0.0f;
	this->frameBlend = 0.0f;
	this->animation = this->file->entries[0x13];
	this->pose1 = NewAnimation(this->file->entries[0], 1);
	this->pose2 = NewAnimation(this->file->entries[0], 1);
	this->pose3 = NewAnimation(this->file->entries[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->animation, 0.0f);
	this->sphereQuery.collider = g_collisionManager.createColliderSphere(&g_bounceCollider);
	this->sphereQuery.mask1 = 2;
	this->sphereQuery.mask2 = 0x201;
	this->sphereQuery.results = NULL;
	if (owner->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_bounceTag, -1, -1, TRUE, 3.0f, 2, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, FALSE);
		}
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->pointHeld_MAYBE = 0;
	this->tagGlowFrom = 0.0f;
	this->tagGlowTo = 0.0f;
}

// Address: 0x000DCDD0
CBounceMachine::~CBounceMachine() {
	ForgetContacts(this);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->sphereQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->sphereQuery.collider);
	}
	operator_delete_wrapper(this->pose1);
	operator_delete_wrapper(this->pose2);
	operator_delete_wrapper(this->pose3);
}

// Address: 0x000DE8A0
// Runs the state, then queues the collision queries and updates the tag and sound
void CBounceMachine::Update() {
	CFlock * owner = this->owner;
	if (owner->flags & 0x10) {
		this->state = 0xB;
	}
	this->previous = owner->position;
	this->angle = owner->angles.y;
	(this->*g_bounceStates[this->state])();
	this->UpdateAnimation();
	if (!(this->owner->flags & 0x2000)) {
		this->BounceOffWall();
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		this->QueueCollisionQueries();
		this->QueueSphereQuery();
		if (g_frame && this->tag != -1) {
			UINT flags = this->owner->flags;
			if (!(flags & 1)) {
				if ((flags & 0x8000) && this->owner->playerDistance < 100.0f) {
					g_lpTagManager.SetTagActive(this->tag, TRUE);
					g_missionGeometry->RefreshTagPosition(this->tag);
				} else {
					g_lpTagManager.SetTagActive(this->tag, FALSE);
				}
			}
		}
		PopMatrix();
		if (g_frame && this->owner->speed > 0.0f && this->owner->playerDistance > 250.0f) {
			if (this->owner->IsSoundHandlePlaying(this->handle)) {
				this->owner->PlaySoundAt(this->handle, &this->owner->position);
			} else {
				this->handle = this->owner->RunCallback(0, &this->owner->position);
			}
		}
	}
}

// Address: 0x000DCE90
// Does the base's step and checks the tag. A hit stops the owner (state 30).
void CBounceMachine::LateUpdate_MAYBE() {
	UINT wasFalling = this->owner->flags & 0x80;
	this->PlaceOnFloor();
	if (!(this->owner->flags & 0x2000)) {
		if (wasFalling) {
			if (!(this->owner->flags & 0x400000) && 30.0f < this->height - this->position.y) {
				this->state = 0x1F;
				this->owner->flags |= 0x400000;
			}
		} else {
			this->height = this->position.y;
		}
		// the tag and points update once a frame
		if (!g_frame) {
			this->sphereQuery.results = KeepContacts(this, this->sphereQuery.results);
			return;
		}
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagGlowTo, &this->tagGlowFrom)) {
			this->owner->flags |= 0x2000;
			this->owner->flags &= ~0x8208000;
			this->state = 0x1E;
			this->animationNumber = 0x16;
			this->owner->GiveBackCount(1);
			this->pointHeld_MAYBE = 1;
			this->owner->RunCallback(0x11, &this->owner->position);
		}
		if (this->point != -1) {
			D3DVECTOR vertex;
			PushMatrix();
			SetTranslateTransformedCoord(&this->owner->position.x);
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(9);
			TransformVertex(&vertex.x, NULL);
			PopMatrix();
			g_pointRegistry.SetPointPosition(this->point, &vertex);
		}
		AddManagerPoint(this->owner->kind, &this->owner->position);
	}
	this->sphereQuery.results = KeepContacts(this, this->sphereQuery.results);
}

// Address: 0x000DCFF0
void CBounceMachine::Draw(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->vertex.x, &this->models[0]->secondMesh->sphere.x);
		this->owner->m_fZ = this->vertex.z;
		break;
	case 8:
		if (this->pointHeld_MAYBE != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->pointHeld_MAYBE = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		EnemyModel * model = this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		RouteWalkerParams * params = this->params;
		this->fade = g_missionGeometry->GetVisibility(model, &this->vertex, params->showDistance, params->fadeDistance, params->goneDistance);
		if (this->fade == 0) {
			this->owner->flags |= 0x40000;
			PopMatrix();
			return;
		}
		this->owner->flags &= ~0x40000;
		if (this->fade == 1) {
			model->flags |= 0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index1]->flags |= 0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index2]->flags |= 0x10;
			this->models[this->index3]->flags &= ~0x10;
			this->models[this->index3]->flags |= 0x10;
		} else if (this->fade == 2) {
			model->flags |= 0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index1]->flags |= 0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index2]->flags |= 0x10;
			this->models[this->index3]->flags &= ~0x10;
			this->models[this->index3]->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index3]->flags &= ~0x10;
		}
		if (this->owner->flags & 0x8000) {
			g_missionGeometry->DrawTagProgress(this->tag);
		}
		model->tagGlowFrom_MAYBE = this->tagGlowFrom;
		model->tagGlowTo_MAYBE = this->tagGlowTo;
		model->alphaOverride = this->light * model->alphaOverride;
		model->stage1AlphaOffset = this->lightValue_MAYBE;
		model->Draw(this->pose1, 0.0f);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		this->models[this->index1]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		this->models[this->index2]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		this->models[this->index3]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index3]->DrawAt(this->models[0]);
		PopMatrix();
		if (this->fade == 2 || this->fade == 1) {
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			RotateY(g_missionPlayer->angle);
			this->models[12]->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000DD370
void CBounceMachine::DrawEvent_MAYBE(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->vertex.x, &this->models[0]->secondMesh->sphere.x);
		this->owner->m_fZ = this->vertex.z;
		break;
	case 8:
		EnemyModel * model = this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		RouteWalkerParams * params = this->params;
		this->fade = g_missionGeometry->GetVisibility(model, &this->vertex, params->showDistance, params->fadeDistance, params->goneDistance);
		if (this->fade == 0) {
			PopMatrix();
			return;
		}
		if (this->fade == 1) {
			model->flags |= 0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index1]->flags |= 0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index2]->flags |= 0x10;
			this->models[this->index3]->flags &= ~0x10;
			this->models[this->index3]->flags |= 0x10;
		} else if (this->fade == 2) {
			model->flags |= 0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index1]->flags |= 0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index2]->flags |= 0x10;
			this->models[this->index3]->flags &= ~0x10;
			this->models[this->index3]->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
			this->models[this->index1]->flags &= ~0x10;
			this->models[this->index2]->flags &= ~0x10;
			this->models[this->index3]->flags &= ~0x10;
		}
		model->tagGlowFrom_MAYBE = this->tagGlowFrom;
		model->tagGlowTo_MAYBE = this->tagGlowTo;
		model->alphaOverride = this->light * model->alphaOverride;
		model->stage1AlphaOffset = this->lightValue_MAYBE;
		model->Draw(0, 0);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		this->models[this->index1]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		this->models[this->index2]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		this->models[this->index3]->stage1AlphaOffset = this->lightValue_MAYBE;
		this->models[this->index3]->DrawAt(this->models[0]);
		PopMatrix();
		if (this->fade == 2 || this->fade == 1) {
			g_pMGameGLInterface->SetBlendFunc(0x306, 0);
			RotateY(g_missionPlayer->angle);
			this->models[12]->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	}
}

// Address: 0x000DD670
// State 0: stands at the start, heading for the second point (or the first if it's the only one)
void CBounceMachine::PlaceAtStart() {
	this->position = this->owner->home;
	this->owner->position = this->owner->home;
	this->height = this->position.y;
	this->owner->speed = 0;
	this->owner->verticalSpeed = 0.1f;
	this->owner->angles = this->owner->homeAngles;
	if (this->count > 1) {
		this->index = 1;
	} else {
		this->index = 0;
	}
	this->owner->target = (D3DVECTOR *)(this->points + this->index);
	this->index = 1;
	this->owner->timer = 0;
	this->owner->flags |= 0x101;
	this->state = 1;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->hits = 0;
	this->pointHeld_MAYBE = 0;
	this->frames = 0;
	this->lastAnimation = 7;
	this->light = 1.0f;
	this->animationNumber = 7;
	this->shine = 1.0f;
	this->effect_MAYBE = -1;
	this->lightValue_MAYBE = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000DD7A0
// State 1: waits until the owner is out of view, then starts walking
void CBounceMachine::WaitForPath() {
	if (!g_frame) return;
	if (this->owner->flags & 0x100) {
		if (!g_missionGeometry->IsSphereInView_MAYBE(&this->vertex, this->params->goneDistance)) {
			this->owner->flags &= ~0x100;
			if (this->point != -1) {
				g_pointRegistry.SetPointEnabled(this->point, TRUE);
			}
			this->owner->flags &= ~1;
			this->state = this->count > 1 ? 2 : 4;
			this->animationNumber = 0;
		}
	}
}

// Address: 0x000DE9E0
// State 2: walks. Finds the graph box the owner is in and picks the state from the ground type. Outside the graph it
// slows down and bounces.
void CBounceMachine::LocateInGraph() {
	this->counter = 0;
	if (g_missionPlayer->playerBox < 0 && (this->owner->flags & 0x1000000)) {
		if (this->owner->speed > 0.0f) {
			this->owner->speed = this->owner->speed - this->params->decelStep * g_step;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
		if (this->owner->flags & 0x80) {
			this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
		}
		this->ResolveGroundContact();
		return;
	}
	// the graph lookup runs once a frame
	if (!g_frame) {
		this->ResolveGroundContact();
		return;
	}
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position.x);
	if (this->owner->startNode < 0) {
		int node = g_graphSearch->FindContainingBox(&this->spot.x);
		if (node < 0) {
			if (this->owner->speed > 0.0f) {
				this->owner->speed = this->owner->speed - this->params->decelStep;
				if (this->owner->speed < 0.0f) {
					this->owner->speed = 0.0f;
					this->ResolveGroundContact();
					return;
				}
			}
		} else {
			this->owner->target = &g_graphSearch->graph->nodes[node].center;
			this->state = 8;
		}
		this->ResolveGroundContact();
		return;
	}
	if (this->owner->UpdateRoute() == 1) {
		this->state = 5;
		this->ResolveGroundContact();
		return;
	}
	if ((this->owner->flags & 0x1000000) != 0) {
		this->state = 7;
	} else {
		this->state = 6;
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEB40
void CBounceMachine::State4() {
	this->animationNumber = 7;
	this->RaiseSpeedToLimit(0.0f);
	if (!(this->owner->flags & 0x1000000)) {
		if (this->owner->IsPlayerInRegion()) {
			this->state = 7;
			this->owner->target = &g_missionPlayer->playerPosition;
			this->owner->flags |= 0x1000000;
			this->owner->RunCallback(8, &this->owner->position);
		}
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEBB0
// State 5
void CBounceMachine::PatrolRoute() {
	this->animationNumber = 1;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (g_frame && this->counter++ > this->params->waitFrames) {
		this->state = 2;
	}
	if (!this->WalkRoute()) {
		this->state = 2;
	}
	if (!(this->owner->flags & 0x1000000)) {
		if (this->owner->IsPlayerInRegion()) {
			this->state = 7;
			this->owner->target = &g_missionPlayer->playerPosition;
			this->owner->flags |= 0x1000000;
			this->owner->RunCallback(8, &this->owner->position);
		}
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEC50
// State 6
void CBounceMachine::FollowToPoint() {
	this->animationNumber = 1;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (!this->WalkToPoint()) {
		this->state = 2;
		this->owner->flags &= ~0x40;
	}
	if (this->owner->IsPlayerInRegion()) {
		this->state = 7;
		this->owner->target = &g_missionPlayer->playerPosition;
		this->owner->flags |= 0x1000000;
		this->owner->RunCallback(8, &this->owner->position);
	}
	this->ResolveGroundContact();
}

// Address: 0x000DECD0
// State 7
void CBounceMachine::ApproachTarget() {
	this->animationNumber = 1;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	float distance = this->StepTowardTarget();
	if (distance < 0.0f || this->owner->startNode != g_missionPlayer->playerBox) {
		this->state = 2;
		this->owner->flags &= ~0x40;
	} else if (distance <= this->params->seeDistance) {
		this->state = 9;
		this->owner->flags |= 2;
		this->owner->timer = 0;
		return;
	}
	this->ResolveGroundContact();
}

// Address: 0x000DED50
void CBounceMachine::State8() {
	this->animationNumber = 1;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	this->AccelerateTowardTarget();
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position.x);
	if (this->owner->startNode >= 0) {
		this->state = 2;
		this->owner->target = &g_missionPlayer->playerPosition;
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEDC0
void CBounceMachine::State9() {
	if (this->owner->timer == 0) {
		this->owner->RunCallback(0xC, &this->owner->position);
		this->owner->timer = 1;
		this->throwsLeft = g_bounceHelperParams.throws;
		this->animationNumber = 3;
	}
	if (g_frame && (int)this->owner->timer++ >= g_bounceHelperParams.stepFrames) {
		this->state = 0xA;
		this->owner->timer = g_bounceHelperParams.throwWaitFrames_MAYBE;
	}
	this->RaiseSpeedToLimit(this->params->chaseSpeed);
	this->StepTowardTarget();
	this->ResolveGroundContact();
}

// Address: 0x000DEE50
// State 10
void CBounceMachine::ChasePlayer() {
	D3DVECTOR vertex = this->owner->position;
	if (this->owner->flags & 2) {
		this->owner->flags |= 0x20000;
		this->RaiseSpeedToLimit(this->params->chaseSpeed);
		float distance = this->StepTowardTarget();
		if (!(distance > this->params->seeDistance) && g_missionPlayer->playerBox >= 0) {
			this->ResolveGroundContact();
			if (this->owner->flags & 0x200000) {
				return;
			}
			// the wait between throws counts frames
			if (!g_frame) {
				return;
			}
			if ((int)this->owner->timer-- > 0) {
				return;
			}
			this->animationNumber = 4;
			if (this->throwsLeft > 0) {
				D3DVECTOR target = g_missionPlayer->playerPosition;
				PushIdentityMatrix();
				SetTranslateTransformedCoord(&this->owner->position.x);
				RotateY(this->owner->angles.y + 0x8000);
				this->models[0]->Animate(this->pose1, 0.0f);
				this->models[0]->LoadMeshMatrix(0xF);
				TransformVertex(&vertex.x, &g_throwOffset_MAYBE.x);
				if (this->throwsLeft > g_bounceHelperParams.throws - 3) {
					target.y = target.y + 30.0f;
					vDiff(&target, &target, &vertex);
					SpawnThrownObject(this->owner, &vertex, &target, 3);
					this->owner->RunCallback(0x18, &vertex);
				} else {
					vDiff(&target, &target, &vertex);
					SpawnThrownObject(this->owner, &vertex, &target, 3);
					this->owner->RunCallback(0x19, &vertex);
				}
				this->owner->flags &= 0x9FFFFFFF;
				this->animPhase = 0;
				PopMatrix();
			}
			int steps = --this->throwsLeft;
			if (steps <= -3) {
				this->state = 0xB;
				this->owner->timer = 0;
			} else if (steps == g_bounceHelperParams.throws - 3) {
				this->owner->timer = g_bounceHelperParams.windupFrames_MAYBE;
			} else {
				this->owner->timer = g_bounceHelperParams.stepFrames;
			}
			return;
		}
		this->state = 0xB;
		this->owner->timer = 0;
	} else {
		this->state = 0xB;
		this->owner->timer = 0;
	}
}

// Address: 0x000DF070
// State 11
void CBounceMachine::EndChase() {
	if (!g_frame) {
		this->ResolveGroundContact();
		return;
	}
	int frame = this->owner->timer++;
	if (frame == 0) {
		this->animationNumber = 5;
		this->owner->speed = 0;
		this->owner->target = &g_missionPlayer->playerPosition;
		this->ResolveGroundContact();
		return;
	}
	if ((int)this->owner->timer >= 0xB4) {
		this->owner->flags &= ~0x20000;
		this->state = 2;
		this->owner->flags &= ~2;
		this->owner->timer = 0;
	}
	this->ResolveGroundContact();
}

// Address: 0x000DD830
// State 12
void CBounceMachine::CheckKey_MAYBE() {
	if (this->owner->flags & 0x100) {
		this->owner->flags |= 0x20;
		this->state = 0xD;
		this->animationNumber = 1;
		return;
	}
	if (!this->owner->IsInRange_MAYBE(this->params->goneDistance)) {
		this->owner->flags |= 0x20;
	} else {
		this->owner->flags &= ~0x10;
	}
	this->state = 0xD;
	this->animationNumber = 1;
}

// Address: 0x000DD8A0
// State 13: speeds up to twice the walking speed and stops when the walk ends
void CBounceMachine::WalkOnRoute() {
	if (!(this->owner->flags & 0x20)) {
		if (this->owner->speed < this->params->walkSpeed + this->params->walkSpeed) {
			this->owner->speed = (this->params->accelStep + this->params->accelStep) * g_step + this->owner->speed;
			float limit = this->params->walkSpeed + this->params->walkSpeed;
			if (limit < this->owner->speed) {
				this->owner->speed = limit;
			}
		}
		if (!this->WalkRoute()) {
			this->owner->flags |= 0x20;
			this->owner->speed = 0.0f;
		}
	}
}

// Address: 0x000DF0E0
void CBounceMachine::State14() {
	this->owner->speed = 0;
	this->owner->target = &g_missionPlayer->playerPosition;
	this->owner->flags &= 0xFDFDFFFD;
	this->owner->timer = 0;
	this->owner->RunCallback(0xF, &this->owner->position);
	this->state = 0xF;
	this->animationNumber = 0x15;
	this->ResolveGroundContact();
}

// Address: 0x000DF140
// Waits idleFrames_MAYBE frames, then goes back to state 2
void CBounceMachine::State15() {
	if (g_frame) this->owner->timer++;
	if (g_frame && (int)this->owner->timer > this->params->idleFrames_MAYBE) {
		this->state = 2;
		this->animationNumber = 0;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE050
// Slides along the push, then waits once the animation is done
void CBounceMachine::State16() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2) {
		this->state = 0x13;
		owner->flags |= 0x8000;
		this->counter = 0;
		this->owner->speed = 0.0f;
	}
}

// Address: 0xDE0B0
// Slides along the push. Once landed it stops and drops a pickup pair.
void CBounceMachine::State17() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2 && !(owner->flags & 0x80)) {
		this->state = 0x12;
		this->animationNumber = 0xB;
		owner->flags |= 0x8000;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD910
void CBounceMachine::States18And29() {
	if (this->animPhase == 2) {
		this->state = 0x13;
		this->counter = 0;
	}
}

// Address: 0x000DD930
void CBounceMachine::State19() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > this->params->stateFrames) {
		this->state = 0x14;
		this->animationNumber = 0xC;
		this->owner->flags |= 0x8000000;
		this->counter = 0;
	}
}

// Address: 0x000DF170
// Falls until animation 12 ends
void CBounceMachine::State20() {
	this->position.y = this->position.y + this->owner->verticalSpeed * g_step;
	if (this->animationNumber != 0xC) {
		this->state = 2;
		this->animationNumber = 0;
		this->owner->flags &= 0xF7DF7FFF;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE150
void CBounceMachine::State21() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2) {
		this->state = 0x18;
		owner->flags |= 0x8000;
		this->counter = 0;
		this->owner->speed = 0.0f;
	}
}

// Address: 0xDE1B0
// Like state 17
void CBounceMachine::State22() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2 && !(owner->flags & 0x80)) {
		this->state = 0x17;
		this->animationNumber = 0xF;
		owner->flags |= 0x8000;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD970
void CBounceMachine::States23And27() {
	if (this->animPhase == 2) {
		this->state = 0x18;
		this->counter = 0;
	}
}

// Address: 0x000DD990
void CBounceMachine::State24() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > this->params->stateFrames) {
		this->state = 0x19;
		this->animationNumber = 0x10;
		this->owner->flags |= 0x8000000;
		this->counter = 0;
	}
}

// Address: 0x000DF1B0
// Falls until animation 16 ends
void CBounceMachine::State25() {
	this->position.y = this->position.y + this->owner->verticalSpeed * g_step;
	if (this->animationNumber != 0x10) {
		this->state = 2;
		this->animationNumber = 0;
		this->owner->flags &= 0xF7DF7FFF;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE250
// Like state 17
void CBounceMachine::State26() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2 && !(owner->flags & 0x80)) {
		this->state = 0x1B;
		this->animationNumber = 0x12;
		owner->flags |= 0x8000;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0xDE2F0
// Like state 17
void CBounceMachine::State28() {
	CFlock * owner = this->owner;
	this->slide();
	if (this->animPhase == 2 && !(owner->flags & 0x80)) {
		this->state = 0x1D;
		this->animationNumber = 0x14;
		owner->flags |= 0x8000;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD9D0
// Once the animation reaches 0x17, starts the effect on the ground below the owner
void CBounceMachine::State30() {
	D3DVECTOR vertex;
	if (this->animationNumber == 0x17) {
		this->state = 0x21;
		PushMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x26, &vertex, NULL);
		}
	}
}

// Address: 0x000DE390
void CBounceMachine::State31() {
	this->MoveAtSpeed();
	UINT animation = this->animationNumber;
	this->state = 0x20;
	if (animation >= 0xD && animation <= 0x12) {
		this->animationNumber = 0x1A;
	} else {
		this->animationNumber = 0x18;
	}
}

// Address: 0x000DE3D0
// Knocked out once it lands or falls 200 units. Starts the effect and removes the tag.
void CBounceMachine::State32() {
	this->MoveAtSpeed();
	if (!(this->owner->flags & 0x80) || this->height - this->owner->position.y > 200.0f) {
		this->owner->flags |= 0x2000;
		this->state = 0x21;
		this->animPhase = 2;
		this->owner->GiveBackCount(1);
		this->owner->speed = 0.0f;
		this->owner->verticalSpeed = 0.0f;
		PushMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		D3DVECTOR vertex;
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x26, &vertex, NULL);
		}
		g_lpTagManager.RemoveTag(this->tag);
		this->tag = -1;
		this->pointHeld_MAYBE = 1;
	}
}

// Address: 0x000DDA90
// Blinks the model out while its shine fades, then deletes the owner
void CBounceMachine::State33() {
	if (this->shine > 0.0f) {
		this->shine -= 0.0055555557f * g_step;
		if (this->shine < 0.0f) {
			this->shine = 0.0f;
		}
	}
	if (!g_frame) return;
	this->counter++;
	if (this->counter >= 4) {
		this->counter = 0;
		if (this->frames & 1) {
			this->light = this->shine;
		} else {
			this->light = 0.0f;
		}
		this->frames++;
		if (this->frames >= 0x2D) {
			CActBase * owner = this->owner;
			if (owner != NULL) {
				owner->SetDelete(owner);
				owner->SetDeleteChild(owner->m_lpChild);
			}
			this->owner->flags |= 0x20;
		}
	}
}

// Address: 0x000DE510
// Handles a wall contact (type 9). Pushes the owner clear of the wall, picks the bounce from the angle between the
// push and its heading (0.7 is about 45 degrees, the cross product gives the side) and counts the hit. The tenth ends
// the machine.
void CBounceMachine::BounceOffWall() {
	ColliderResult * hit = this->sphereQuery.results;
	if (hit != NULL) {
		for (; hit != NULL; hit = hit->next) {
			if (hit->otherType == 9) {
				goto found;
			}
		}
		return;
	found:
		ColliderResult * contact = hit;
		vInverse(&this->push, &contact->normal);
		this->push.y = 0.0f;
		if (this->push.x == 0.0f && this->push.z == 0.0f) {
			vInverse(&this->push, &contact->selfOffset);
		} else {
			vNormalized(&this->push, &this->push);
		}
		D3DVECTOR forward;
		g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &forward.x);
		float dot = vDot(&this->push, &forward);
		this->owner->speed = 1.388888836f;
		if (dot > 0.7f) {
			this->BounceForward();
		} else if (dot < -0.7f) {
			this->BounceToOneSide();
		} else {
			D3DVECTOR cross;
			vVecProd(&cross, &forward, &this->push);
			if (cross.y >= 0.0f) {
				this->BounceToOtherSide();
			} else {
				this->BounceBackwards();
			}
		}
		this->owner->speed = 1.388888836f;
		float * depth = &hit->depth;
		if (*depth < 0.0f || *depth > this->sphereQuery.collider->parts[0].sphere.w) {
			*depth = this->sphereQuery.collider->parts[0].sphere.w;
		}
		vAddProd(&this->position, &this->push, *depth + 1.0f);
		this->owner->flags &= 0xF7FF7FF9;
		this->owner->flags |= 0xA00000;
		this->owner->RunCallback(0x10, &this->owner->position);
		this->hits++;
		if (this->hits >= 10) {
			this->state = 0x1F;
			this->owner->flags |= 0x400000;
		}
	}
}

// Address: 0x000DE6C0
// Handles a contact of type 0. Pushes the owner back, or bounces it as in BounceOffWall when the player's speed is
// above 1.389.
void CBounceMachine::ResolveGroundContact() {
	ColliderResult * hit = this->sphereQuery.results;
	if (hit == NULL) {
		return;
	}
	for (; hit != NULL; hit = hit->next) {
		if (hit->otherType == 0) {
			goto found;
		}
	}
	return;
found:
	if (!(this->owner->flags & 0x1000000)) {
		this->owner->flags |= 0x800;
	}
	ColliderResult * contact = hit;
	g_missionGeometry->ReflectContact(&this->push, contact, 0.0f, 1.0f);
	float speed = 0.0f;
	if (this->push.x != 0.0f || this->push.z != 0.0f) {
		this->push.y = 0.0f;
		vNormalized(&this->push, &this->push);
		speed = g_missionPlayer->playerSpeed;
	}
	if (!(speed > 1.388888836f)) {
		vProd(&this->push, &contact->normal, -hit->depth);
		this->position.x = this->position.x + this->push.x;
		this->position.z = this->push.z + this->position.z;
		this->owner->flags |= 0x80;
		return;
	}
	D3DVECTOR forward;
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &forward.x);
	float dot = vDot(&this->push, &forward);
	this->owner->speed = speed;
	if (dot > 0.7f) {
		this->BounceForward();
	} else if (dot < -0.7f) {
		this->BounceToOneSide();
	} else {
		D3DVECTOR cross;
		vVecProd(&cross, &forward, &this->push);
		if (cross.y >= 0.0f) {
			this->BounceToOtherSide();
		} else {
			this->BounceBackwards();
		}
	}
	if (this->owner->speed > 2.7777777f) {
		this->owner->speed = 2.777777791f;
	}
	g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->push);
	this->owner->flags &= ~0x8000;
	this->owner->flags |= 0x200000;
	this->owner->RunCallback(0x10, &this->owner->position);
}

// Address: 0x000DDB30
// Below 1.389 the speed goes up 1.5 times, otherwise it doubles. The other three bounces do the same.
void CBounceMachine::BounceForward() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = 0x10;
		this->animationNumber = 9;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = 0x11;
	this->animationNumber = 0xA;
}

// Address: 0x000DDB90
void CBounceMachine::BounceToOneSide() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = 0x15;
		this->animationNumber = 0xD;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = 0x16;
	this->animationNumber = 0xE;
}

// Address: 0x000DDBF0
void CBounceMachine::BounceToOtherSide() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = 0x1A;
		this->animationNumber = 0x11;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = 0x1A;
	this->animationNumber = 0x11;
}

// Address: 0x000DDC50
void CBounceMachine::BounceBackwards() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = 0x1C;
		this->animationNumber = 0x13;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = 0x1C;
	this->animationNumber = 0x13;
}

// Address: 0x000DDCB0
// Walks toward the owner's point. Returns FALSE on the frame it reaches it and takes the next.
BOOL CBounceMachine::WalkToPoint() {
	D3DVECTOR direction;
	D3DVECTOR * target = this->owner->target;
	direction.x = target->x - this->position.x;
	direction.y = 0.0f;
	D3DVECTOR * position = &this->position;
	float * speed = &this->owner->speed;
	direction.z = target->z - position->z;
	float squared = direction.x * direction.x + direction.z * direction.z;
	float distance = FSqrt(squared);
	if (distance < this->params->followDistance_MAYBE) {
		this->index++;
		if (this->index >= this->count) {
			this->index = 0;
		}
		this->owner->target = (D3DVECTOR *)(this->points + this->index);
		return FALSE;
	}
	if (this->owner->flags & 0x200) {
		g_missionGeometry->TurnToSide(&this->direction.x, &this->owner->angles.x, 1);
	} else {
		g_missionGeometry->TurnTowards(&this->owner->angles.x, &direction, TickWhole(TickRest(this, 110), (float)this->params->turnStep));
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction.x);
	position->x = direction.x * *speed * g_step + position->x;
	position->y = this->owner->verticalSpeed * g_step + position->y;
	position->z = direction.z * *speed * g_step + position->z;
	this->owner->startNode = g_graphSearch->FindContainingBox(&position->x);
	if (this->owner->startNode >= 0) {
		this->spot = this->owner->position;
	}
	this->heading = direction;
	return TRUE;
}

// Address: 0x000DDE20
// Queues the sphere query at the owner's position. While it slides along the push the parts have type 2 and mask 4,
// otherwise type 1 and mask 2.
void CBounceMachine::QueueSphereQuery() {
	if (this->owner->flags & 0x100) {
		this->sphereQuery.results = NULL;
	} else {
		g_collisionManager.setupSphereCollider(this->sphereQuery.collider, &g_bounceCollider);
		UINT flags = this->owner->flags;
		if (!(flags & 0x8000000) && (flags & 0x200000) && this->owner->speed == 0.0f) {
			this->sphereQuery.results = NULL;
		} else {
			if ((flags & 0x200000) && this->owner->speed != 0.0f) {
				this->sphereQuery.mask1 = 4;
				this->sphereQuery.collider->parts[0].type = 2;
				this->sphereQuery.collider->parts[1].type = 2;
			} else {
				this->sphereQuery.mask1 = 2;
				this->sphereQuery.collider->parts[0].type = 1;
				this->sphereQuery.collider->parts[1].type = 1;
			}
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
	}
}

// Address: 0x000DDEF0
// Moves by the owner's speed along the push while bouncing, else along the base's direction, and falls
void CBounceMachine::MoveAtSpeed() {
	CFlock * owner = this->owner;
	if (owner->flags & 0x200000) {
		this->position.x = this->push.x * owner->speed * g_step + this->position.x;
		this->position.y = owner->verticalSpeed * g_step + this->position.y;
		this->position.z = this->push.z * owner->speed * g_step + this->position.z;
		return;
	}
	this->position.x = this->baseDirection_MAYBE.x * owner->speed * g_step + this->position.x;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	this->position.z = this->baseDirection_MAYBE.z * owner->speed * g_step + this->position.z;
}

// Moves along the push at the owner's speed and falls
inline void CBounceMachine::slide() {
	this->position.x = this->push.x * this->owner->speed * g_step + this->position.x;
	this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
	this->position.z = this->push.z * this->owner->speed * g_step + this->position.z;
}
