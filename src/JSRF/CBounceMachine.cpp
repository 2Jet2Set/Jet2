/* JSRF Decompilation: JSRF/CBounceMachine.cpp
Object 0x000DC9F0-: the state machine CBounceMachine (vtable 0x001CE7B8, 0x2DC
bytes) of a mission object that walks a list of points and bounces off the
stage, derived from CRouteWalker, the sound callback that its factory
0x000DDF50 stores in the owner, and the factory.

Evidence for the edges. The previous object (CThrowingWalker, CThrowingWalker) ends
at 0x000DC9EE. The function at 0x000DC9F0 has no
vtable or exception handler: it is the callback that the factory 0x000DDF50
stores in the owner (0xE8), a switch on the event with the jump table 0x000DCB6C
and its byte index 0x000DCBA0, which end at 0x000DCBBB, the counterpart of
RequestThrowingWalkerSound. Then come the constructor 0x000DCBC0 (vtable 0x001CE7B8,
exception handler 0x00188DA8, shared with the destructor 0x000DCDD0) and the
slots in the order of the vtable: 0x000DCE90 (1), 0x000DCFF0 (2), 0x000DD370
(3), 0x000DD670 (5), 0x000DD7A0 (6), 0x000DD830 (14) and 0x000DD8A0 (15). The
table-only states of the table at 0x00217A20 (0x000DD910, 0x000DD930, 0x000DD970,
0x000DD990 and 0x000DD9D0) and 0x000DDA90 follow, then
the collision answers 0x000DDB30-0x000DDC50, the helpers 0x000DDCB0, 0x000DDE20
and 0x000DDEF0, the factory 0x000DDF50 (handler 0x00188DD6, allocates 0x2DC
bytes and the 0x1C byte helper CFlockChain_MAYBE) and the scalar deleting
destructor 0x000DE030 (slot 4). After it come more states of the table
(0x000DE050 ..., 0x000DE3D0, 0x000DE0B0, 0x000DE1B0,
0x000DE250, 0x000DE2F0), the collision answers 0x000DE510 and 0x000DE6C0 and the
slots 0x000DE8A0 (0) and 0x000DE9E0 (7). The vtable goes on with 0x000DEBB0,
0x000DEC50, 0x000DECD0, 0x000DEE50 and 0x000DF070 (slots 9 to 13), and the table
at 0x00217A20 has 38 entries (states; the last four, 0x000DF1F0-0x000DF2E0, belong
to a CActBase object of unknown class, see CPlayerPoint_MAYBE in the header), followed
by the 28 animation functions at 0x00217AB8 (0x000DF450-0x000DFFB0, 0x000E00F0,
0x000E01C0 and 0x000E02C0, with 0x000DF320 that runs them and 0x000E0000 that
they call). The object ends at 0x000DF1EF. Its data is 0x002177D0-0x00217A1F (a
tag mark and the tag, the parameters, the record of the helper, the collider
and its parts), the vector 0x00217A10 and the table 0x00217A20.

Order. The file is written in the order of the vtable and of the state table,
with what the states share behind them: the collision answers, the helpers and
the inline slide. What calls nothing comes out first. The factory, which
stands ahead of the constructor, the scalar deleting destructor and the states
that use a helper follow; the states that call 0x000DE510 or 0x000DE6C0 come
last. The four states of CPlayerPoint_MAYBE call nothing and still lie behind all of
that, so they open the next object (BounceAnimations.cpp).
*/

#include <string.h>
#include "CBounceMachine.hpp"
#include "Files.hpp"

#define ANGLES(o) ((int *)&(o)->angles)

// The mark of the tag and the tag that the machine registers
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
	{ { (UINT)&g_bounceTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00217930
static BounceParams g_bounceParams = {
	0x12C, 1.388888836f, 1.62037039f, 0.23148148f, 0.023148147f, 0.09259259f, 250.0f, 100.0f, 100.0f, 100.0f, 10.0f, 10.0f,
	100.0f, 300.0f, 600.0f, 0.05f, 1.388888836f, 100.0f, 60, 0x1555, 0x71C, 0x4650, 0x5A
};

// The record of the helper CFlockChain_MAYBE

// Address: 0x0021798C
static BounceHelperRecord g_bounceHelperParams = {
	0x6B, 1, 250.0f, 6, 0x30, 1, 0x30, 0x5A, 0
};

// The sphere of the collider: two parts

// Address: 0x002179B0
static ColliderSpherePart g_bounceColliderParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 1 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 1 }
};

// Address: 0x002179F8
static ColliderSphere g_bounceCollider = { g_bounceColliderParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

// The place in the model (0x00217A10)

// Address: 0x00217A10
D3DVECTOR g_throwOffset_MAYBE = { 0.14f, -5.32f, -1.1f };

// The state functions by state number (0x00217A20; the last four are the
// states of the object in CPlayerPoint_MAYBE)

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
// Status: matching
// The sound for an event of the owner (the callback that MakeBounceMachine stores in
// it): the events 9, 12 and 16 pick one of a few at random. Every case sets
// the kind (VC7 copies the tail into the constant cases with the kind in ecx);
// the test is `kind != -1` so that the -1 return goes last (as RequestEventSound).
int __cdecl RequestBounceSound(int event, int origin) {
	D3DVECTOR * position = (D3DVECTOR *)origin;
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
// Status: matching
// Makes the machine and its helper for a mission object and hands the owner
// its sound callback.
void __cdecl MakeBounceMachine(CFlock * owner, MissionRecord * record) {
	CBounceMachine * machine = new CBounceMachine(owner);
	CFlockChain_MAYBE * helper = new CFlockChain_MAYBE;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | 0x100);
	machine->owner = owner;
	machine->params = (RouteWalkerParams *)&g_bounceParams;
	machine->points = (D3DVECTOR4 *)record->data;
	machine->count = record->count;
	helper->owner = owner;
	helper->params = (MissionStateParams *)&g_bounceHelperParams;
	owner->walker = (CMissionMachine_MAYBE *)machine;
	owner->flockState_MAYBE = (CMissionMachine_MAYBE *)helper;
	owner->first = NULL;
	owner->callback = RequestBounceSound;
}

// Address: 0x000DCBC0
// Status: matching
CBounceMachine::CBounceMachine(CFlock * owner) {
	BounceEnemyFile * file = (BounceEnemyFile *)FileGet(eFILETYPE_ENEMY, 1, 0, 0);
	this->models = file->models;
	this->file = file->animations;
	this->index1 = 4;
	this->index2 = 6;
	this->index3 = 0xB;
	this->vertex = *(D3DVECTOR4 *)((BYTE *)this->models[0]->secondMesh + 0x54);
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

// Address: 0x000DE030
// Status: matching
// CBounceMachine::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000DCDD0
// Status: matching
CBounceMachine::~CBounceMachine() {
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
// Status: matching
// Plays the state, checks the collision of the frame and keeps the tag and the
// sound of the owner.
void CBounceMachine::Update() {
	CFlock * owner = this->owner;
	if (owner->flags & 0x10) {
		this->state = 0xB;
	}
	this->previous = owner->position;
	this->angle = ANGLES(owner)[1];
	(this->*g_bounceStates[this->state])();
	this->UpdateAnimation();
	if (!(this->owner->flags & 0x2000)) {
		this->BounceOffWall();
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		this->QueueCollisionQueries();
		this->QueueSphereQuery();
		if (this->tag != -1) {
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
		if (this->owner->speed > 0.0f && this->owner->playerDistance > 250.0f) {
			if (this->owner->IsSoundHandlePlaying(this->handle)) {
				this->owner->PlaySoundAt(this->handle, &this->owner->position);
			} else {
				this->handle = this->owner->RunCallback(0, (int)&this->owner->position);
			}
		}
	}
}

// Address: 0x000DCE90
// Status: matching
// Walks the base's step and looks for the tag; once it is hit the machine is
// done and the owner stops (state 30).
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
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagGlowTo, &this->tagGlowFrom)) {
			this->owner->flags |= 0x2000;
			this->owner->flags &= ~0x8208000;
			this->state = 0x1E;
			this->animationNumber = 0x16;
			this->owner->GiveBackCount(1);
			this->pointHeld_MAYBE = 1;
			this->owner->RunCallback(0x11, (int)&this->owner->position);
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
}

// Address: 0x000DCFF0
// Status: matching
void CBounceMachine::Draw(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->vertex.x, (float *)((BYTE *)this->models[0]->secondMesh + 0x54));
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
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		BounceParams * params = (BounceParams *)this->params;
		this->fade = g_missionGeometry->GetVisibility((FadeObject *)model, &this->vertex, params->showDistance, params->fadeDistance, params->goneDistance);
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
		*(DWORD *)&model->tagGlowFrom_MAYBE = *(DWORD *)&this->tagGlowFrom;
		*(DWORD *)&model->tagGlowTo_MAYBE = *(DWORD *)&this->tagGlowTo;
		model->alphaOverride = this->light * model->alphaOverride;
		*(DWORD *)&model->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		model->Draw(this->pose1, 0.0f);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index1]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index2]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index3]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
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
// Status: matching
void CBounceMachine::DrawEvent_MAYBE(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 7:
		TransformVertex(&this->vertex.x, (float *)((BYTE *)this->models[0]->secondMesh + 0x54));
		this->owner->m_fZ = this->vertex.z;
		break;
	case 8:
		EnemyModel * model = this->models[0];
		PushMatrix();
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		BounceParams * params = (BounceParams *)this->params;
		this->fade = g_missionGeometry->GetVisibility((FadeObject *)model, &this->vertex, params->showDistance, params->fadeDistance, params->goneDistance);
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
		*(DWORD *)&model->tagGlowFrom_MAYBE = *(DWORD *)&this->tagGlowFrom;
		*(DWORD *)&model->tagGlowTo_MAYBE = *(DWORD *)&this->tagGlowTo;
		model->alphaOverride = this->light * model->alphaOverride;
		*(DWORD *)&model->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		model->Draw(0, 0);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index1]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index2]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		*(DWORD *)&this->models[this->index3]->stage1AlphaOffset = *(DWORD *)&this->lightValue_MAYBE;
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
// Status: matching
// State 0: puts the object at its start, with the owner heading for the
// second point (or the first when there is only one).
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
// Status: matching
// State 1: waits until the nodes of the path no longer wait for the object,
// then starts walking.
void CBounceMachine::WaitForPath() {
	if (this->owner->flags & 0x100) {
		if (!((ReturnsNull_MAYBE *)g_missionGeometry)->RetNull2Arg(&this->vertex, this->params->checkKey_MAYBE)) {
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
// Status: matching
// State 2 (walk): the machine's own walk. Looks for the box of
// the graph that the owner is in and takes the state from the kind of the
// ground; when it is out of the graph it slows down and bounces.
void CBounceMachine::LocateInGraph() {
	this->counter = 0;
	if (g_missionPlayer->playerBox < 0 && (this->owner->flags & 0x1000000)) {
		if (this->owner->speed > 0.0f) {
			this->owner->speed = this->owner->speed - this->params->decelStep;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
		if (this->owner->flags & 0x80) {
			this->position.y = this->owner->verticalSpeed + this->position.y;
		}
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
// Status: matching
// State 4.
void CBounceMachine::State4() {
	this->animationNumber = 7;
	this->RaiseSpeedToLimit(0.0f);
	if (!(this->owner->flags & 0x1000000)) {
		if (this->owner->IsPlayerInRegion()) {
			this->state = 7;
			this->owner->target = &g_missionPlayer->playerPosition;
			this->owner->flags |= 0x1000000;
			this->owner->RunCallback(8, (int)&this->owner->position);
		}
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEBB0
// Status: matching
// State 5.
void CBounceMachine::PatrolRoute() {
	this->animationNumber = 1;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (this->counter++ > this->params->waitFrames) {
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
			this->owner->RunCallback(8, (int)&this->owner->position);
		}
	}
	this->ResolveGroundContact();
}

// Address: 0x000DEC50
// Status: matching
// State 6.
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
		this->owner->RunCallback(8, (int)&this->owner->position);
	}
	this->ResolveGroundContact();
}

// Address: 0x000DECD0
// Status: matching
// State 7.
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
// Status: matching
// State 8.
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
// Status: matching
// State 9.
void CBounceMachine::State9() {
	if (this->owner->timer == 0) {
		this->owner->RunCallback(0xC, (int)&this->owner->position);
		this->owner->timer = 1;
		this->throwsLeft = g_bounceHelperParams.throws;
		this->animationNumber = 3;
	}
	if ((int)this->owner->timer++ >= g_bounceHelperParams.stepFrames) {
		this->state = 0xA;
		this->owner->timer = g_bounceHelperParams.throwWaitFrames_MAYBE;
	}
	this->RaiseSpeedToLimit(((float *)this->params)[2]);
	this->StepTowardTarget();
	this->ResolveGroundContact();
}

// Address: 0x000DEE50
// Status: matching
// The end of the state is written on each path that reaches it: at the test
// of the steps, behind the inner test and in the else of the first. The
// copies merge, but the one at the steps takes a scratch register for the
// owner ahead of the threshold, which turns the registers of the stores
// behind it, and the one in the else still has the owner in ecx and joins
// the others behind their load.
// State 10.
void CBounceMachine::ChasePlayer() {
	D3DVECTOR vertex = this->owner->position;
	if (this->owner->flags & 2) {
		this->owner->flags |= 0x20000;
		this->RaiseSpeedToLimit(((float *)this->params)[2]);
		float distance = this->StepTowardTarget();
		if (!(distance > this->params->seeDistance) && g_missionPlayer->playerBox >= 0) {
			this->ResolveGroundContact();
			if (this->owner->flags & 0x200000) {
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
				RotateY(ANGLES(this->owner)[1] + 0x8000);
				this->models[0]->Animate(this->pose1, 0.0f);
				this->models[0]->LoadMeshMatrix(0xF);
				TransformVertex(&vertex.x, &g_throwOffset_MAYBE.x);
				if (this->throwsLeft > g_bounceHelperParams.throws - 3) {
					target.y = target.y + 30.0f;
					vDiff(&target, &target, &vertex);
					SpawnThrownObject(this->owner, &vertex, &target, 3);
					this->owner->RunCallback(0x18, (int)&vertex);
				} else {
					vDiff(&target, &target, &vertex);
					SpawnThrownObject(this->owner, &vertex, &target, 3);
					this->owner->RunCallback(0x19, (int)&vertex);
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
// Status: matching
// State 11.
void CBounceMachine::EndChase() {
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
// Status: matching
// State 12. The flag update is written in each branch (VC7 merges the store);
// a flags local updated in the branches puts the owner in ecx, not eax.
void CBounceMachine::CheckKey_MAYBE() {
	if (this->owner->flags & 0x100) {
		this->owner->flags |= 0x20;
		this->state = 0xD;
		this->animationNumber = 1;
		return;
	}
	if (!((ReturnsTrue_MAYBE *)this->owner)->methodReturnTrue(this->params->checkKey_MAYBE)) {
		this->owner->flags |= 0x20;
	} else {
		this->owner->flags &= ~0x10;
	}
	this->state = 0xD;
	this->animationNumber = 1;
}

// Address: 0x000DD8A0
// Status: matching
// State 13: speeds the owner up to twice the speed to reach; stops it when
// the walk ends.
void CBounceMachine::WalkOnRoute() {
	if (!(this->owner->flags & 0x20)) {
		if (this->owner->speed < this->params->walkSpeed + this->params->walkSpeed) {
			this->owner->speed = this->params->accelStep + this->params->accelStep + this->owner->speed;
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
// Status: matching
// State 14.
void CBounceMachine::State14() {
	this->owner->speed = 0;
	this->owner->target = &g_missionPlayer->playerPosition;
	this->owner->flags &= 0xFDFDFFFD;
	this->owner->timer = 0;
	this->owner->RunCallback(0xF, (int)&this->owner->position);
	this->state = 0xF;
	this->animationNumber = 0x15;
	this->ResolveGroundContact();
}

// Address: 0x000DF140
// Status: matching
// State 15: counts the frames of the owner and ends the wait.
void CBounceMachine::State15() {
	this->owner->timer++;
	if ((int)this->owner->timer > this->params->idleFrames_MAYBE) {
		this->state = 2;
		this->animationNumber = 0;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE050
// Status: matching
// State 16: slides along the push; once the animation is done, waits.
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
// Status: matching
// State 17: slides along the push; stops the owner and starts the sound of the hit.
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
// Status: matching
// State 18 and 29.
void CBounceMachine::States18And29() {
	if (this->animPhase == 2) {
		this->state = 0x13;
		this->counter = 0;
	}
}

// Address: 0x000DD930
// Status: matching
// State 19.
void CBounceMachine::State19() {
	this->counter++;
	if (this->counter > ((BounceParams *)this->params)->stateFrames) {
		this->state = 0x14;
		this->animationNumber = 0xC;
		this->owner->flags |= 0x8000000;
		this->counter = 0;
	}
}

// Address: 0x000DF170
// Status: matching
// State 20: falls with the owner until the animation 12 ends.
void CBounceMachine::State20() {
	this->position.y = this->position.y + this->owner->verticalSpeed;
	if (this->animationNumber != 0xC) {
		this->state = 2;
		this->animationNumber = 0;
		this->owner->flags &= 0xF7DF7FFF;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE150
// Status: matching
// State 21.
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
// Status: matching
// State 22: the same for another animation.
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
// Status: matching
// State 23 and 27.
void CBounceMachine::States23And27() {
	if (this->animPhase == 2) {
		this->state = 0x18;
		this->counter = 0;
	}
}

// Address: 0x000DD990
// Status: matching
// State 24.
void CBounceMachine::State24() {
	this->counter++;
	if (this->counter > ((BounceParams *)this->params)->stateFrames) {
		this->state = 0x19;
		this->animationNumber = 0x10;
		this->owner->flags |= 0x8000000;
		this->counter = 0;
	}
}

// Address: 0x000DF1B0
// Status: matching
// State 25: falls with the owner until the animation 16 ends.
void CBounceMachine::State25() {
	this->position.y = this->position.y + this->owner->verticalSpeed;
	if (this->animationNumber != 0x10) {
		this->state = 2;
		this->animationNumber = 0;
		this->owner->flags &= 0xF7DF7FFF;
	}
	this->ResolveGroundContact();
}

// Address: 0xDE250
// Status: matching
// State 26: the same for another animation.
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
// Status: matching
// State 28: the same for another animation.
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
// Status: matching
// State 30: once the animation has reached 0x17, starts the effect on the
// ground below the owner. The vertex is only partly set (x and z are
// whatever the stack held) in the original.
void CBounceMachine::State30() {
	D3DVECTOR vertex;
	if (this->animationNumber == 0x17) {
		this->state = 0x21;
		PushMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		RotateX(ANGLES(this->owner)[0]);
		RotateZ(ANGLES(this->owner)[2]);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
		if (effects != NULL) {
			effects->CreateEffect(0x26, &vertex, NULL);
		}
	}
}

// Address: 0x000DE390
// Status: matching
// State 31.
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
// Status: matching
// State 32: once the owner has landed (or has fallen far enough) it is
// knocked out: the effect starts and the tag is taken away.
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
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		RotateX(ANGLES(this->owner)[0]);
		RotateZ(ANGLES(this->owner)[2]);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		D3DVECTOR vertex;
		TransformVertex(&vertex.x, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
		if (effects != NULL) {
			effects->CreateEffect(0x26, &vertex, NULL);
		}
		g_lpTagManager.RemoveTag(this->tag);
		this->tag = -1;
		this->pointHeld_MAYBE = 1;
	}
}

// Address: 0x000DDA90
// Status: matching
// State 33: blinks the model out while its shine fades, then deletes the
// owner.
void CBounceMachine::State33() {
	if (this->shine > 0.0f) {
		this->shine -= 0.0055555557f;
		if (this->shine < 0.0f) {
			this->shine = 0.0f;
		}
	}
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
// Status: matching
// The contact of kind 9 (a wall hit from the side or from the front): takes
// the direction away from the wall as the push, picks the bounce by the angle
// between the push and the direction in which the owner faces (0.7 is about
// 45 degrees; the sign of the cross product tells the side), puts the owner
// clear of the wall and counts the hit (the tenth ends the machine).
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
		ColliderResult * contact = (ColliderResult *)hit;
		vInverse(&this->push, &contact->normal);
		this->push.y = 0.0f;
		if (this->push.x == 0.0f && this->push.z == 0.0f) {
			vInverse(&this->push, &contact->selfOffset);
		} else {
			vNormalized(&this->push, &this->push);
		}
		D3DVECTOR forward;
		g_missionGeometry->DirectionFromAngles(ANGLES(this->owner), &forward.x);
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
		float * depth = (float *)&hit->depth;
		if (*depth < 0.0f || *depth > this->sphereQuery.collider->parts[0].sphere.w) {
			*depth = this->sphereQuery.collider->parts[0].sphere.w;
		}
		vAddProd(&this->position, &this->push, *depth + 1.0f);
		this->owner->flags &= 0xF7FF7FF9;
		this->owner->flags |= 0xA00000;
		this->owner->RunCallback(0x10, (int)&this->owner->position);
		this->hits++;
		if (this->hits >= 10) {
			this->state = 0x1F;
			this->owner->flags |= 0x400000;
		}
	}
}

// Address: 0x000DE6C0
// Status: matching
// The contact of kind 0 (the ground or a wall that the owner walks into): the
// owner is pushed back by the contact, or, when it runs fast into it, bounces
// the same way as for kind 9. The speed starts at 0 so that one test decides
// between the push and the bounce: VC7 threads the zero push straight to the
// push block and lays it out before the bounce, as in the original (a bounce
// inside the push test keeps it inline before the push).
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
	ColliderResult * contact = (ColliderResult *)hit;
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
	g_missionGeometry->DirectionFromAngles(ANGLES(this->owner), &forward.x);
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
	this->owner->RunCallback(0x10, (int)&this->owner->position);
}

// Address: 0x000DDB30
// Status: matching
// What the owner does after it bounced off a wall straight on (see
// BounceOffWall): slow stages go on at 1.5 times the speed, fast ones at twice.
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
// Status: matching
// The same for a bounce to one side (see BounceOffWall).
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
// Status: matching
// The same for a bounce to the other side.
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
// Status: matching
// The same for a bounce backwards.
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
// Status: matching
// Walks the owner toward its point; TRUE while it is on the way, FALSE for the
// frame in which it reaches the point (and takes the next).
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
		g_missionGeometry->TurnToSide(&this->direction.x, ANGLES(this->owner), 1);
	} else {
		g_missionGeometry->TurnTowards(ANGLES(this->owner), &direction, this->params->turnStep);
	}
	g_missionGeometry->DirectionFromAngles(ANGLES(this->owner), &direction.x);
	position->x = direction.x * *speed + position->x;
	position->y = this->owner->verticalSpeed + position->y;
	position->z = direction.z * *speed + position->z;
	this->owner->startNode = g_graphSearch->FindContainingBox(&position->x);
	if (this->owner->startNode >= 0) {
		this->spot = this->owner->position;
	}
	this->heading = direction;
	return TRUE;
}

// Address: 0x000DDE20
// Status: matching
// Puts the collider where the owner is and queues the query for this frame
// (the parts get type 2 or 1, and 4 or 2 in the query's mask while the owner
// moves under its own power). The if/else chain keeps the first of the two
// identical stops inline (early returns keep the last); VC7 merges the part
// stores of the two arms back into a shared tail with the type in ecx.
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
// Status: matching
// Moves the owner by its speed along the push (while it bounces) or along the
// base's direction, and by its fall.
void CBounceMachine::MoveAtSpeed() {
	CFlock * owner = this->owner;
	if (owner->flags & 0x200000) {
		this->position.x = this->push.x * owner->speed + this->position.x;
		this->position.y = owner->verticalSpeed + this->position.y;
		this->position.z = this->push.z * owner->speed + this->position.z;
		return;
	}
	this->position.x = this->baseDirection_MAYBE.x * owner->speed + this->position.x;
	this->position.y = owner->verticalSpeed + this->position.y;
	this->position.z = this->baseDirection_MAYBE.z * owner->speed + this->position.z;
}

// Moves along the push at the owner's speed and falls.
inline void CBounceMachine::slide() {
	this->position.x = this->push.x * this->owner->speed + this->position.x;
	this->position.y = this->owner->verticalSpeed + this->position.y;
	this->position.z = this->push.z * this->owner->speed + this->position.z;
}
