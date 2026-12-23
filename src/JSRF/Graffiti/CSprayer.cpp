/* CSprayer: a mission object component that follows a route of points and sprays marks, with an 11-state machine
(g_sprayerStates) */

#include <string.h>
#include "../Core/DrawDistance.hpp"
#include "CSprayer.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021916C
// The four bodies' collider sphere
static ColliderSpherePart g_sprayerBodyPart = { { 0.0f, 0.0f, 0.0f, 1.5f }, { 0.0f, 0.0f, 0.0f }, 4, 0x13 };
// Address: 0x00219190
static ColliderSphere g_sprayerBodySphere = { &g_sprayerBodyPart, 1, { 0.0f, 0.0f, 0.0f, 1.5f } };

// Address: 0x002191A8
// The four spray marks (0x002191A8) and the model nodes that carry them (0x002191D8)
static D3DVECTOR g_sprayMarkOffsets[4] = {
	{ -0.846f, -12.0f, -0.4178f },
	{ 0.7666f, -12.0f, -0.5861f },
	{ -0.8353f, -12.0f, 0.4388f },
	{ 0.846f, -12.0f, 0.4178f }
};
// Address: 0x002191D8
static UINT g_sprayMarkNodes[4] = { 5, 9, 0xD, 0x11 };

// Address: 0x002191E8
// Where the owner goes after state 8, and the model-space positions of state 9's three effects
static D3DVECTOR g_sprayerRestPlace = { 133.568f, -42.0f, -784.7275f };
// Address: 0x002191F4
static D3DVECTOR g_sprayerEffectPlaces[3] = {
	{ -27.4233f, -3.7421f, 16.8545f },
	{ 20.8357f, 1.5576f, -3.2026f },
	{ -9.0727f, 8.154f, -4.817f }
};
// Address: 0x00219218
static D3DVECTOR g_sprayCenter = { 0.0f, -15.0f, 0.0f };
// Address: 0x00219224
static D3DVECTOR g_sprayMarkPoints[5] = {
	{ 0.0f, -15.0f, 0.0f },
	{ -7.1928f, -13.2478f, -4.896f },
	{ 7.1928f, -13.2478f, -4.896f },
	{ -7.1928f, -13.2478f, 4.896f },
	{ 7.1928f, -13.2478f, 4.896f }
};

// Address: 0x000E96E0
// Moves the mission object to the component. When the helper is done, hides it and releases the effects and sounds.
void CSprayer::LateUpdate_MAYBE() {
	if (!(this->owner->flags & 0x2000000)) {
		this->owner->position = this->position;
		// tags are counted once a frame
		if (!g_frame) {
			return;
		}
		if (this->CountPaintedTags(&this->owner->flags) >= 4) {
			this->owner->flags |= 0x2000000;
			this->owner->GiveBackCount(1);
			this->state = 8;
			this->releasePoint_MAYBE = 1;
			this->counter = 0;
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				if (this->handles[0] != 0) {
					for (int i = 0; i < 4; i++) {
						effects->DeleteEffect(this->handles[i]);
						this->handles[i] = 0;
					}
				}
				if (this->topEffect != 0) {
					effects->DeleteEffect(this->topEffect);
				}
			}
			for (int i = 0; i < 4; i++) {
				this->owner->StopSoundHandle(&this->sounds[i]);
				this->owner->StopSoundHandle(&this->sounds[4 + i]);
			}
		} else {
			AddManagerPoint(this->owner->kind, &this->owner->position);
		}
	}
}

// Address: 0x000E97F0
// Pass 0 draws the model at the mission object, pass 12 takes its distance, passes 13, 17 and 18 draw the other
// models
void CSprayer::Draw(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	switch (phase) {
	case 0: {
		Progress * model = this->model;
		TransformVertex(&this->position4.x, &model->secondMesh->sphere.x);
		if (this->position4.z < 600.0f * DrawScale()) {
			model->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
		}
		this->SetPosePaint(model);
		model->stage1AlphaOffset = this->light;
		model->Draw(this->pose, 0.0f);
		if (this->releasePoint_MAYBE) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint_MAYBE = 0;
			this->point = -1;
		}
		if (this->owner->flags & 0x2000000) {
			this->models[7]->stage1AlphaOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		this->model->LoadMeshMatrix(0);
		g_missionGeometry->UpdatePointSprite(this->point);
		this->DrawTags(this->model);
		break;
	}
	case 0xD:
		if (!(this->owner->flags & 0x2000000)) {
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(0);
			LoadMatrix((float *)this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->frame13_MAYBE);
			g_pMGameGLInterface->SetCullMode(1);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	case 0xC:
		this->owner->m_fZ = this->position4.z;
		break;
	case 0x11:
	case 0x12:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000E9A40
// Same as Draw without the helper, the mark and the spray effects
void CSprayer::DrawEvent_MAYBE(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	switch (phase) {
	case 0: {
		Progress * model = this->model;
		TransformVertex(&this->position4.x, &model->secondMesh->sphere.x);
		if (this->position4.z < 600.0f * DrawScale()) {
			model->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
		}
		this->SetPosePaint(model);
		model->stage1AlphaOffset = this->light;
		model->Draw(0, 0);
		if (this->owner->flags & 0x2000000) {
			this->models[7]->stage1AlphaOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		break;
	}
	case 0xD:
		if (!(this->owner->flags & 0x2000000)) {
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(0);
			LoadMatrix((float *)this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->frame13_MAYBE);
			g_pMGameGLInterface->SetCullMode(1);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	case 0xC:
		this->owner->m_fZ = this->position4.z;
		break;
	case 0x11:
	case 0x12:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000E9C30
// Puts the mission object at rest on the first point of the route and starts the effects
void CSprayer::State0() {
	this->phase = 0;
	this->counter = 0;
	this->state = 1;
	this->motion = this->animations[0x12];
	this->blendMotion = NULL;
	this->overlayMotion_MAYBE = NULL;
	this->frame13_MAYBE = 0.0f;
	this->frame6_MAYBE = 0.0f;
	this->motionFrame = 0.0f;
	this->owner->speed = 0;
	this->position = *this->points;
	this->owner->position = *this->points;
	this->index = 1;
	this->owner->target = this->points + 1;
	this->owner->flags = 0;
	memset(this->markUp, 0, sizeof(this->markUp));
	memset(this->placeEffects, 0, sizeof(this->placeEffects));
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			this->handles[i] = effects->CreateEffect(0x3B, NULL, NULL);
		}
		this->topEffect = effects->CreateEffect(0x3C, NULL, NULL);
	} else {
		memset(this->handles, 0, sizeof(this->handles));
		this->topEffect = 0;
	}
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000E9D80
// Drops a mark under the mission object every twelve frames. State 4 follows the third.
void CSprayer::State6() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	this->markTimer++;
	if ((float)this->markTimer >= 12.0f) {
		this->markTimer = 0;
		D3DVECTOR place = this->owner->position;
		place.y += 5.0f;
		MakeSprayRing(this->owner, &place);
		this->owner->RunCallback(0x36, &place);
		if (++this->marksDropped >= 3) {
			this->state = 4;
		}
	}
}

// Address: 0x000E9E20
// After a second hides the mission object and takes the model for the next states
void CSprayer::State8() {
	if (g_frame && ++this->counter > 0x3C) {
		this->owner->flags |= 0x2020;
		this->owner->position = g_sprayerRestPlace;
		this->model = this->models[6];
		this->state = 9;
		this->phase = 6;
		this->counter = 0;
	}
}

// Address: 0x000E9E90
// Starts the three effects on the model
void CSprayer::State9() {
	if (g_frame && ++this->counter > 5) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->owner->position.x);
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->model->Animate(this->pose, 0.0f);
			this->model->LoadMeshMatrix(0);
			D3DVECTOR * mark = g_sprayerEffectPlaces;
			int * handle = this->placeEffects;
			for (int i = 0; i < 3; i++, handle++, mark++) {
				D3DVECTOR4 place;
				TransformVertex(&place.x, &mark->x);
				*handle = effects->CreateEffect(0x3C, (D3DVECTOR *)&place, NULL);
			}
			PopMatrix();
		}
		this->state = 10;
	}
}

// Address: 0x000E9F70
// Turns the mission object toward the next point of the route. TRUE once it faces it.
BOOL CSprayer::TurnToNextPoint() {
	D3DVECTOR direction;
	vDiff(&direction, this->owner->target, &this->owner->position);
	Angles angles = this->owner->angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, TickWhole(TickRest(this, 0), 0x111));
	if (angles.y != this->owner->angles.y) {
		this->owner->angles.y = angles.y;
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000E9FE0
// Queues the collision object and the four spheres at the marks
void CSprayer::QueueMarkColliders() {
	g_collisionManager.MoveObjectCollision(this->collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
	this->PlaceRails(this->model);
	for (UINT i = 0; i < 4; i++) {
		this->model->LoadMeshMatrix(g_sprayMarkNodes[i]);
		SetTranslateTransformedCoord(&g_sprayMarkOffsets[i].x);
		g_collisionManager.setupSphereCollider(this->bodies[i].collider, &g_sprayerBodySphere);
		g_collisionManager.addColliderSphereQuery(&this->bodies[i]);
	}
}

// Address: 0x000EA080
void CSprayer::GetMarkPosition(D3DVECTOR * out) {
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->model->LoadMeshMatrix(0);
	TransformVertex(&out->x, &g_sprayCenter.x);
	PopMatrix();
}

// Address: 0x000EA100
void CSprayer::GetMarkPositions(D3DVECTOR out[5]) {
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->model->LoadMeshMatrix(0);
	TransformVertex(&out[0].x, &g_sprayMarkPoints[0].x);
	TransformVertex(&out[1].x, &g_sprayMarkPoints[1].x);
	TransformVertex(&out[2].x, &g_sprayMarkPoints[2].x);
	TransformVertex(&out[3].x, &g_sprayMarkPoints[3].x);
	TransformVertex(&out[4].x, &g_sprayMarkPoints[4].x);
	PopMatrix();
}

// Address: 0x000EA1B0
// Moves the effects and sounds with the four marks. A mark sprays while it is less than three units above the mission
// object.
void CSprayer::FollowMarks() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		if (!g_frame) {
			// between frames, active sprays only follow their marks. Starts, stops and sounds happen on the frame.
			PushMatrix();
			for (UINT i = 0; i < 4; i++) {
				if (this->markUp[i] == 0) {
					D3DVECTOR corner;
					this->model->LoadMeshMatrix(g_sprayMarkNodes[i]);
					TransformVertex(&corner.x, &g_sprayMarkOffsets[i].x);
					effects->SetDirection(this->handles[i], &corner);
				}
			}
			D3DVECTOR place = { 0.0f, 44.2253f, 6.3819f };
			this->model->LoadMeshMatrix(0);
			TransformVertex(&place.x, &place.x);
			effects->SetDirection(this->topEffect, &place);
			PopMatrix();
			return;
		}
		PushMatrix();
		for (UINT i = 0; i < 4; i++) {
			D3DVECTOR corner;
			this->model->LoadMeshMatrix(g_sprayMarkNodes[i]);
			TransformVertex(&corner.x, &g_sprayMarkOffsets[i].x);
			if (corner.y - this->owner->position.y < 3.0f) {
				if (this->markUp[i] != 0) {
					effects->CreateEffect(0x3A, &corner, NULL);
					effects->RestartEffect(this->handles[i], 0);
					this->markUp[i] = 0;
					if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
						this->owner->StopSoundHandle(&this->sounds[i]);
					}
					this->sounds[i] = this->owner->RunCallback(0x2F, &corner);
				}
				effects->SetDirection(this->handles[i], &corner);
			} else {
				if (this->markUp[i] == 0) {
					effects->RestartEffect(this->handles[i], 1);
					this->markUp[i] = 1;
					if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
						this->owner->StopSoundHandle(&this->sounds[i]);
					}
					this->sounds[i] = this->owner->RunCallback(0x2E, &corner);
				}
				if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
					this->owner->PlaySoundAt(this->sounds[i], &corner);
				}
			}
			if (this->owner->IsSoundHandlePlaying(this->sounds[4 + i])) {
				this->owner->PlaySoundAt(this->sounds[4 + i], &corner);
			} else {
				this->sounds[4 + i] = this->owner->RunCallback(0x30, &corner);
			}
		}
		D3DVECTOR top = { 0.0f, 44.2253f, 6.3819f };
		this->model->LoadMeshMatrix(0);
		TransformVertex(&top.x, &top.x);
		effects->SetDirection(this->topEffect, &top);
		PopMatrix();
	}
}

// Address: 0x000EAC20
// Makes the mission object's component, which follows the points of the record
void __cdecl MakeSprayer(CFlock * object, MissionRecord * record) {
	CSprayer * machine = new CSprayer(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | 0x9004);
	machine->owner = object;
	machine->points = (D3DVECTOR *)record->data;
	machine->count = record->count;
	object->walker = machine;
	object->callback = RequestSpraySound;
}

// Address: 0x000EA3B0
CSprayer::CSprayer(CFlock * owner) : CSpray(0) {
	SprayerFile * file = (SprayerFile *)FileGet(eFILETYPE_ENEMY, 0xC, 0, 0);
	this->models = file->models;
	this->model = this->models[0];
	this->animations = file->animations;
	EnemyModel * second = (EnemyModel *)this->models[1];
	second->tagGlowFrom_MAYBE = 100.0f;
	second->tagGlowTo_MAYBE = 3.0f;
	this->state = 0;
	this->phase = 0;
	this->counter = 0;
	this->position4 = this->model->secondMesh->sphere;
	this->motion = this->animations[0x12];
	this->overlayMotion_MAYBE = NULL;
	this->blendMotion = NULL;
	this->frame13_MAYBE = 0.0f;
	this->frame6_MAYBE = 0.0f;
	this->motionFrame = 0.0f;
	this->pose = NewAnimation(this->animations[0], 1);
	for (int i = 0; i < 4; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_sprayerBodySphere);
		this->bodies[i].mask1 = 0x10;
		this->bodies[i].mask2 = 1;
		this->bodies[i].results = NULL;
	}
	this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	this->entry.collision = this->collision;
	this->MakeRails();
	this->RegisterTags(owner->m_ActID);
	this->tagFraction[1] = 0.0f;
	this->tagFraction[0] = 0.0f;
	this->tagGlowTo_MAYBE[1] = 0.0f;
	this->tagGlowTo_MAYBE[0] = 0.0f;
	this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
	this->releasePoint_MAYBE = 0;
}

// Address: 0x000EACD0
// Walks. State 2 follows at the end of the walk.
void CSprayer::State1() {
	if (this->WalkToNextPoint()) {
		this->state = 2;
		this->phase = 1;
		this->owner->speed = 0.0f;
	}
}

// Address: 0x000EAD00
void CSprayer::StartWalk() {
	if (this->phase == 0) {
		this->state = 1;
		this->WalkToNextPoint();
	}
}

inline void CSprayer::Nop0Arg() {
}

// Address: 0x0018C000
// Address: 0x002584C8
SprayerState g_sprayerStates[11] = {
	&CSprayer::State0, &CSprayer::State1, &CSprayer::State2,
	&CSprayer::State3, &CSprayer::State4, &CSprayer::State5,
	&CSprayer::State6, &CSprayer::StartWalk, &CSprayer::State8,
	&CSprayer::State9, &CSprayer::Nop0Arg
};

// Address: 0x000EA570
CSprayer::~CSprayer() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		if (this->handles[0] != 0) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->handles[i]);
			}
		}
		if (this->topEffect != 0) {
			effects->DeleteEffect(this->topEffect);
		}
		if (this->placeEffects[0] != 0) {
			for (int i = 0; i < 3; i++) {
				effects->DeleteEffect(this->placeEffects[i]);
			}
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	this->RemoveTags();
	this->FreeRails();
	if (this->collision != NULL) {
		g_collisionManager.RemoveNode(this->collision);
	}
	for (int i = 0; i < 4; i++) {
		if (this->bodies[i].collider != NULL) {
			g_collisionManager.freeCollider(this->bodies[i].collider);
		}
	}
	operator_delete_wrapper(this->pose);
}

// Address: 0x000EA6A0
// Runs the state, poses the model, queues its collisions and, while the mission object is visible, its effects and
// mark
void CSprayer::Update() {
	(this->*g_sprayerStates[this->state])();
	this->RunPhase();
	SetTranslateTransformedCoord(&this->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->QueueMarkColliders();
	if (!(this->owner->flags & 0x2000000)) {
		this->FollowMarks();
		// tags and the point are registered on the 60 Hz frame
		if (g_frame) {
			this->RefreshTags(this->model);
		}
		if (g_frame && this->point != -1) {
			this->model->LoadMeshMatrix(0);
			D3DVECTOR place;
			TransformVertex(&place.x, NULL);
			place.y -= 20.0f;
			g_pointRegistry.SetPointPosition(this->point, &place);
		}
	}
}

// Address: 0x000EA780
// Turns toward the next point, then walks
void CSprayer::State2() {
	if (this->TurnToNextPoint()) {
		this->state = 3;
		this->phase = 2;
	}
}

// Address: 0x000EA7A0
// Starts the four walk effects at the marks
void CSprayer::State3() {
	if (this->phase == 3) {
		D3DVECTOR marks[5];
		this->state = 4;
		this->round = 0;
		this->counter = 0;
		this->GetMarkPositions(marks);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->effects[0] = effects->CreateEffect(0x3F, &marks[0], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->effects[1] = effects->CreateEffect(0x3E, &marks[1], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->effects[2] = effects->CreateEffect(0x3E, &marks[2], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->effects[3] = effects->CreateEffect(0x3E, &marks[3], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->effects[4] = effects->CreateEffect(0x3E, &marks[4], NULL);
		}
		this->handle = this->owner->RunCallback(0x35, &marks[0]);
	}
}

// Address: 0x000EA8C0
// Keeps the walk effects at the marks. After four seconds goes to state 5 for another round, or ends in state 7.
void CSprayer::State4() {
	D3DVECTOR marks[5];
	this->GetMarkPositions(marks);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetDirection(this->effects[0], &marks[0]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetDirection(this->effects[1], &marks[1]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetDirection(this->effects[2], &marks[2]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetDirection(this->effects[3], &marks[3]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetDirection(this->effects[4], &marks[4]);
	}
	if (g_frame && ++this->counter > 0xF0) {
		if (this->round < 5) {
			this->state = 5;
			this->counter = 0;
			D3DVECTOR top = { 0.0f, -1.0f, 0.0f };
			D3DVECTOR place;
			this->GetMarkPosition(&place);
			effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->CreateEffect(0x40, &place, &top);
				return;
			}
		} else {
			this->state = 7;
			this->phase = 4;
		}
	}
}

// Address: 0x000EAA30
// Waits briefly, then starts another round of the walk
void CSprayer::State5() {
	if (g_frame && ++this->counter >= 0xD) {
		D3DVECTOR place = this->owner->position;
		place.y += 5.0f;
		MakeSprayRing(this->owner, &place);
		this->state = 6;
		this->phase = 5;
		this->counter = 0;
		this->markTimer = 0;
		this->marksDropped = 1;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x41, &place, NULL);
		}
		if (++this->round < 5) {
			this->GetMarkPosition(&place);
			effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				this->effects[0] = effects->CreateEffect(0x3F, &place, NULL);
			}
		}
		this->owner->StopSoundHandle(&this->handle);
		this->owner->RunCallback(0x36, &place);
	}
}

// Address: 0x000EAB40
// Accelerates the mission object toward the next point. Within twenty units it advances to the next one and returns
// TRUE.
BOOL CSprayer::WalkToNextPoint() {
	if (this->owner->speed < 0.9259259f) {
		this->owner->speed += 0.013888889f * g_step;
		if (this->owner->speed > 0.9259259f) {
			this->owner->speed = 0.9259259f;
		}
	}
	this->TurnToNextPoint();
	D3DVECTOR direction;
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction.x);
	vAddProd(&this->position, &direction, this->owner->speed * g_step);
	if (vDistSquared(&this->position, this->owner->target) > 400.0f) {
		return FALSE;
	}
	if (++this->index >= this->count) {
		this->index = 0;
	}
	this->owner->target = &this->points[this->index];
	return TRUE;
}
