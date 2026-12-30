/* CRobo: a mission object component that follows a route of points and sprays marks, with an 11-state machine
(g_roboStates) */

#include <string.h>
#include "../Core/DrawDistance.hpp"
#include "CRobo.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021916C
// The four bodies' collider sphere
static ColliderSpherePart g_roboFootPart = { { { 0.0f, 0.0f, 0.0f }, 1.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, 0x13 };
// Address: 0x00219190
static ColliderSphere g_roboFootSphere = { &g_roboFootPart, 1, { { 0.0f, 0.0f, 0.0f }, 1.5f } };

// Address: 0x002191A8
// The four spray marks (0x002191A8) and the model nodes that carry them (0x002191D8)
static D3DVECTOR g_roboFootOffsets[4] = {
	{ -0.846f, -12.0f, -0.4178f },
	{ 0.7666f, -12.0f, -0.5861f },
	{ -0.8353f, -12.0f, 0.4388f },
	{ 0.846f, -12.0f, 0.4178f }
};
// Address: 0x002191D8
static UINT g_roboFootNodes[4] = { 5, 9, 0xD, 0x11 };

// Address: 0x002191E8
// Where the owner goes after state 8, and the model-space positions of state 9's three effects
static D3DVECTOR g_roboWreckPlace = { 133.568f, -42.0f, -784.7275f };
// Address: 0x002191F4
static D3DVECTOR g_roboWreckEffectPlaces[3] = {
	{ -27.4233f, -3.7421f, 16.8545f },
	{ 20.8357f, 1.5576f, -3.2026f },
	{ -9.0727f, 8.154f, -4.817f }
};
// Address: 0x00219218
static D3DVECTOR g_roboChargeCentre = { 0.0f, -15.0f, 0.0f };
// Address: 0x00219224
static D3DVECTOR g_roboChargePoints[5] = {
	{ 0.0f, -15.0f, 0.0f },
	{ -7.1928f, -13.2478f, -4.896f },
	{ 7.1928f, -13.2478f, -4.896f },
	{ -7.1928f, -13.2478f, 4.896f },
	{ 7.1928f, -13.2478f, 4.896f }
};

// Address: 0x000E96E0
// Moves the mission object to the component. When the helper is done, hides it and releases the effects and sounds.
void CRobo::LateUpdate() {
	if (!(this->owner->flags & FLAG_PAINTED)) {
		this->owner->position = this->position;
		// tags are counted once a frame
		if (!g_frame) {
			return;
		}
		if (this->CountPaintedTags(&this->owner->flags) >= 4) {
			this->owner->flags |= FLAG_PAINTED;
			this->owner->CountDefeated(1);
			this->state = STATE_BECOME_WRECK;
			this->releasePoint = 1;
			this->counter = 0;
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				if (this->footEffects[0] != 0) {
					for (int i = 0; i < 4; i++) {
						effects->DeleteEffect(this->footEffects[i]);
						this->footEffects[i] = 0;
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
			AddMapObject(this->owner->kind, &this->owner->position);
		}
	}
}

// Address: 0x000E97F0
// Pass 0 draws the model at the mission object, pass 12 takes its distance, passes 13, 17 and 18 draw the other
// models
void CRobo::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CModel * model = this->model;
		TransformVertex(&this->viewSphere.centre, &model->wholeMesh->sphere.centre);
		if (this->viewSphere.centre.z < 600.0f * DrawScale()) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		}
		this->SetModelPaint(model);
		model->stage1VOffset = this->light;
		model->Draw(this->pose, 0.0f);
		if (this->releasePoint) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
			this->point = -1;
		}
		if (this->owner->flags & FLAG_PAINTED) {
			this->models[7]->stage1VOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		this->model->LoadMeshMatrix(0);
		g_missionGeometry->UpdatePointSprite(this->point);
		this->DrawTags(this->model);
		break;
	}
	case eDRAWPHASE_SORTED3:
		if (!(this->owner->flags & FLAG_PAINTED)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
			LoadMatrix(this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->glowFrame);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	case eDRAWPHASE_DEPTH3:
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000E9A40
// Same as Draw without the helper, the mark and the spray effects
void CRobo::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CModel * model = this->model;
		TransformVertex(&this->viewSphere.centre, &model->wholeMesh->sphere.centre);
		if (this->viewSphere.centre.z < 600.0f * DrawScale()) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		}
		this->SetModelPaint(model);
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		if (this->owner->flags & FLAG_PAINTED) {
			this->models[7]->stage1VOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		break;
	}
	case eDRAWPHASE_SORTED3:
		if (!(this->owner->flags & FLAG_PAINTED)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
			LoadMatrix(this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->glowFrame);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	case eDRAWPHASE_DEPTH3:
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000E9C30
// Puts the mission object at rest on the first point of the route and starts the effects
void CRobo::PlaceAtStart() {
	this->phase = PHASE_WALK;
	this->counter = 0;
	this->state = STATE_WALK;
	this->motion = this->animations[0x12];
	this->blendMotion = NULL;
	this->overlayMotion = NULL;
	this->glowFrame = 0.0f;
	this->idleFrame = 0.0f;
	this->motionFrame = 0.0f;
	this->owner->speed = 0;
	this->position = *this->points;
	this->owner->position = *this->points;
	this->index = 1;
	this->owner->target = this->points + 1;
	this->owner->flags = 0;
	memset(this->footUp, 0, sizeof(this->footUp));
	memset(this->wreckEffects, 0, sizeof(this->wreckEffects));
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			this->footEffects[i] = effects->CreateEffect(eEFFECT_ROBOFOOT, NULL, NULL);
		}
		this->topEffect = effects->CreateEffect(eEFFECT_ROBOTOP, NULL, NULL);
	} else {
		memset(this->footEffects, 0, sizeof(this->footEffects));
		this->topEffect = 0;
	}
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000E9D80
// Drops a mark under the mission object every twelve frames. State 4 follows the third.
void CRobo::DropRings() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	this->ringTimer++;
	if ((float)this->ringTimer >= 12.0f) {
		this->ringTimer = 0;
		D3DVECTOR place = this->owner->position;
		place.y += 5.0f;
		MakeShockRing(this->owner, &place);
		this->owner->PlayEventSound(eENEMYSOUND_SHOCKRING, &place);
		if (++this->ringsDropped >= 3) {
			this->state = STATE_CHARGE;
		}
	}
}

// Address: 0x000E9E20
// After a second hides the mission object and takes the model for the next states
void CRobo::BecomeWreck() {
	if (g_frame && ++this->counter > 0x3C) {
		this->owner->flags |= eOBJECTFLAG_BEATEN | eOBJECTFLAG_OVER;
		this->owner->position = g_roboWreckPlace;
		this->model = this->models[6];
		this->state = STATE_START_WRECK_EFFECTS;
		this->phase = PHASE_POSE_WRECK;
		this->counter = 0;
	}
}

// Address: 0x000E9E90
// Starts the three effects on the model
void CRobo::StartWreckEffects() {
	if (g_frame && ++this->counter > 5) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			PushMatrix();
			TranslateCoord(&this->owner->position);
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->model->Animate(this->pose, 0.0f);
			this->model->LoadMeshMatrix(0);
			D3DVECTOR * mark = g_roboWreckEffectPlaces;
			int * handle = this->wreckEffects;
			for (int i = 0; i < 3; i++, handle++, mark++) {
				D3DVECTOR4 place;
				TransformVertex((D3DVECTOR *)&place, mark);
				*handle = effects->CreateEffect(eEFFECT_ROBOTOP, (D3DVECTOR *)&place, NULL);
			}
			PopMatrix();
		}
		this->state = 10;
	}
}

// Address: 0x000E9F70
// Turns the mission object toward the next point of the route. TRUE once it faces it.
BOOL CRobo::TurnToNextPoint() {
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
void CRobo::QueueFootColliders() {
	g_collisionManager.MoveObjectCollision(this->collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
	this->PlaceRails(this->model);
	for (UINT i = 0; i < 4; i++) {
		this->model->LoadMeshMatrix(g_roboFootNodes[i]);
		TranslateCoord(&g_roboFootOffsets[i]);
		g_collisionManager.TransformSphereCollider(this->bodies[i].collider, &g_roboFootSphere);
		g_collisionManager.addColliderSphereQuery(&this->bodies[i]);
	}
}

// Address: 0x000EA080
void CRobo::GetChargeCentre(D3DVECTOR * out) {
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->model->LoadMeshMatrix(0);
	TransformVertex(out, &g_roboChargeCentre);
	PopMatrix();
}

// Address: 0x000EA100
void CRobo::GetChargePlaces(D3DVECTOR out[5]) {
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->model->LoadMeshMatrix(0);
	TransformVertex(&out[0], &g_roboChargePoints[0]);
	TransformVertex(&out[1], &g_roboChargePoints[1]);
	TransformVertex(&out[2], &g_roboChargePoints[2]);
	TransformVertex(&out[3], &g_roboChargePoints[3]);
	TransformVertex(&out[4], &g_roboChargePoints[4]);
	PopMatrix();
}

// Address: 0x000EA1B0
// Moves the effects and sounds with the four marks. A mark sprays while it is less than three units above the mission
// object.
void CRobo::FollowFeet() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		if (!g_frame) {
			// between frames, active sprays only follow their marks. Starts, stops and sounds happen on the frame.
			PushMatrix();
			for (UINT i = 0; i < 4; i++) {
				if (this->footUp[i] == 0) {
					D3DVECTOR corner;
					this->model->LoadMeshMatrix(g_roboFootNodes[i]);
					TransformVertex(&corner, &g_roboFootOffsets[i]);
					effects->SetPosition(this->footEffects[i], &corner);
				}
			}
			D3DVECTOR place = { 0.0f, 44.2253f, 6.3819f };
			this->model->LoadMeshMatrix(0);
			TransformVertex(&place, &place);
			effects->SetPosition(this->topEffect, &place);
			PopMatrix();
			return;
		}
		PushMatrix();
		for (UINT i = 0; i < 4; i++) {
			D3DVECTOR corner;
			this->model->LoadMeshMatrix(g_roboFootNodes[i]);
			TransformVertex(&corner, &g_roboFootOffsets[i]);
			if (corner.y - this->owner->position.y < 3.0f) {
				if (this->footUp[i] != 0) {
					effects->CreateEffect(eEFFECT_ROBOSTEP, &corner, NULL);
					effects->SetEmissionStopped(this->footEffects[i], 0);
					this->footUp[i] = 0;
					if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
						this->owner->StopSoundHandle(&this->sounds[i]);
					}
					this->sounds[i] = this->owner->PlayEventSound(eENEMYSOUND_FOOTDOWN, &corner);
				}
				effects->SetPosition(this->footEffects[i], &corner);
			} else {
				if (this->footUp[i] == 0) {
					effects->SetEmissionStopped(this->footEffects[i], 1);
					this->footUp[i] = 1;
					if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
						this->owner->StopSoundHandle(&this->sounds[i]);
					}
					this->sounds[i] = this->owner->PlayEventSound(eENEMYSOUND_FOOTUP, &corner);
				}
				if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
					this->owner->MoveSoundHandle(this->sounds[i], &corner);
				}
			}
			if (this->owner->IsSoundHandlePlaying(this->sounds[4 + i])) {
				this->owner->MoveSoundHandle(this->sounds[4 + i], &corner);
			} else {
				this->sounds[4 + i] = this->owner->PlayEventSound(eENEMYSOUND_FOOT, &corner);
			}
		}
		D3DVECTOR top = { 0.0f, 44.2253f, 6.3819f };
		this->model->LoadMeshMatrix(0);
		TransformVertex(&top, &top);
		effects->SetPosition(this->topEffect, &top);
		PopMatrix();
	}
}

// Address: 0x000EAC20
// Makes the mission object's component, which follows the points of the record
void __cdecl MakeRobo(CMissionObject * object, MissionRecord * record) {
	CRobo * machine = new CRobo(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_SORTED3 | eACTFLAG_SHADOW2);
	machine->owner = object;
	machine->points = (D3DVECTOR *)record->data;
	machine->count = record->count;
	object->walker = machine;
	object->playEventSound = PlayRoboSound;
}

// Address: 0x000EA3B0
CRobo::CRobo(CMissionObject * owner) : CRoboBase(0) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_ROBO, 0, 0);
	this->models = file->models;
	this->model = this->models[0];
	this->animations = file->animations;
	CShadowModel * shadow = (CShadowModel *)this->models[1];
	shadow->shadowLength = 100.0f;
	shadow->shadowOffset = 3.0f;
	this->state = STATE_PLACE_AT_START;
	this->phase = PHASE_WALK;
	this->counter = 0;
	this->viewSphere = this->model->wholeMesh->sphere;
	this->motion = this->animations[0x12];
	this->overlayMotion = NULL;
	this->blendMotion = NULL;
	this->glowFrame = 0.0f;
	this->idleFrame = 0.0f;
	this->motionFrame = 0.0f;
	this->pose = NewAnimation(this->animations[0], 1);
	for (int i = 0; i < 4; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_roboFootSphere);
		this->bodies[i].mask1 = 1 << eCOLLIDERTYPE_SLAM;
		this->bodies[i].mask2 = 1 << eCOLLIDERTYPE_PLAYER;
		this->bodies[i].results = NULL;
	}
	this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	this->entry.collision = this->collision;
	this->MakeRails();
	this->RegisterTags(owner->m_ActID);
	this->tagFraction[1] = 0.0f;
	this->tagFraction[0] = 0.0f;
	this->tagOffset[1] = 0.0f;
	this->tagOffset[0] = 0.0f;
	this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
	this->releasePoint = 0;
}

// Address: 0x000EACD0
// Walks. State 2 follows at the end of the walk.
void CRobo::Walk() {
	if (this->WalkToNextPoint()) {
		this->state = STATE_TURN_TO_POINT;
		this->phase = PHASE_KEEP_WALKING;
		this->owner->speed = 0.0f;
	}
}

// Address: 0x000EAD00
void CRobo::StartWalk() {
	if (this->phase == PHASE_WALK) {
		this->state = STATE_WALK;
		this->WalkToNextPoint();
	}
}

inline void CRobo::Nop0Arg() {
}

// Address: 0x0018C000
// Address: 0x002584C8
RoboState g_roboStates[11] = {
	&CRobo::PlaceAtStart, &CRobo::Walk, &CRobo::TurnToPoint,
	&CRobo::StartCharge, &CRobo::Charge, &CRobo::DropFirstRing,
	&CRobo::DropRings, &CRobo::StartWalk, &CRobo::BecomeWreck,
	&CRobo::StartWreckEffects, &CRobo::Nop0Arg
};

// Address: 0x000EA570
CRobo::~CRobo() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		if (this->footEffects[0] != 0) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->footEffects[i]);
			}
		}
		if (this->topEffect != 0) {
			effects->DeleteEffect(this->topEffect);
		}
		if (this->wreckEffects[0] != 0) {
			for (int i = 0; i < 3; i++) {
				effects->DeleteEffect(this->wreckEffects[i]);
			}
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	this->RemoveTags();
	this->FreeRails();
	if (this->collision != NULL) {
		g_collisionManager.RemoveObject(this->collision);
	}
	for (int i = 0; i < 4; i++) {
		if (this->bodies[i].collider != NULL) {
			g_collisionManager.freeCollider(this->bodies[i].collider);
		}
	}
	FreeAnimation(this->pose);
}

// Address: 0x000EA6A0
// Runs the state, poses the model, queues its collisions and, while the mission object is visible, its effects and
// mark
void CRobo::Update() {
	(this->*g_roboStates[this->state])();
	this->RunPhase();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->model->Animate(this->pose, 0.0f);
	this->QueueFootColliders();
	if (!(this->owner->flags & FLAG_PAINTED)) {
		this->FollowFeet();
		// tags and the point are registered on the 60 Hz frame
		if (g_frame) {
			this->RefreshTags(this->model);
		}
		if (g_frame && this->point != -1) {
			this->model->LoadMeshMatrix(0);
			D3DVECTOR place;
			TransformVertex(&place, NULL);
			place.y -= 20.0f;
			g_pointRegistry.SetPointPosition(this->point, &place);
		}
	}
}

// Address: 0x000EA780
// Turns toward the next point, then walks
void CRobo::TurnToPoint() {
	if (this->TurnToNextPoint()) {
		this->state = STATE_START_CHARGE;
		this->phase = PHASE_BLEND_TO_ATTACK;
	}
}

// Address: 0x000EA7A0
// Starts the four walk effects at the marks
void CRobo::StartCharge() {
	if (this->phase == PHASE_ATTACK) {
		D3DVECTOR marks[5];
		this->state = STATE_CHARGE;
		this->round = 0;
		this->counter = 0;
		this->GetChargePlaces(marks);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->chargeEffects[0] = effects->CreateEffect(eEFFECT_ROBOCHARGECENTRE, &marks[0], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->chargeEffects[1] = effects->CreateEffect(eEFFECT_ROBOCHARGE, &marks[1], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->chargeEffects[2] = effects->CreateEffect(eEFFECT_ROBOCHARGE, &marks[2], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->chargeEffects[3] = effects->CreateEffect(eEFFECT_ROBOCHARGE, &marks[3], NULL);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			this->chargeEffects[4] = effects->CreateEffect(eEFFECT_ROBOCHARGE, &marks[4], NULL);
		}
		this->chargeSound = this->owner->PlayEventSound(eENEMYSOUND_CHARGE, &marks[0]);
	}
}

// Address: 0x000EA8C0
// Keeps the walk effects at the marks. After four seconds goes to state 5 for another round, or ends in state 7.
void CRobo::Charge() {
	D3DVECTOR marks[5];
	this->GetChargePlaces(marks);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetPosition(this->chargeEffects[0], &marks[0]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetPosition(this->chargeEffects[1], &marks[1]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetPosition(this->chargeEffects[2], &marks[2]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetPosition(this->chargeEffects[3], &marks[3]);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->SetPosition(this->chargeEffects[4], &marks[4]);
	}
	if (g_frame && ++this->counter > 0xF0) {
		if (this->round < 5) {
			this->state = STATE_DROP_FIRST_RING;
			this->counter = 0;
			D3DVECTOR down = { 0.0f, -1.0f, 0.0f };
			D3DVECTOR place;
			this->GetChargeCentre(&place);
			effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->CreateEffect(eEFFECT_ROBOCHARGED, &place, &down);
				return;
			}
		} else {
			this->state = STATE_START_WALK;
			this->phase = PHASE_BLEND_TO_WALK;
		}
	}
}

// Address: 0x000EAA30
// Waits briefly, then starts another round of the walk
void CRobo::DropFirstRing() {
	if (g_frame && ++this->counter >= 0xD) {
		D3DVECTOR place = this->owner->position;
		place.y += 5.0f;
		MakeShockRing(this->owner, &place);
		this->state = STATE_DROP_RINGS;
		this->phase = PHASE_RING_DROP;
		this->counter = 0;
		this->ringTimer = 0;
		this->ringsDropped = 1;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_ROBORING, &place, NULL);
		}
		if (++this->round < 5) {
			this->GetChargeCentre(&place);
			effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				this->chargeEffects[0] = effects->CreateEffect(eEFFECT_ROBOCHARGECENTRE, &place, NULL);
			}
		}
		this->owner->StopSoundHandle(&this->chargeSound);
		this->owner->PlayEventSound(eENEMYSOUND_SHOCKRING, &place);
	}
}

// Address: 0x000EAB40
// Accelerates the mission object toward the next point. Within twenty units it advances to the next one and returns
// TRUE.
BOOL CRobo::WalkToNextPoint() {
	if (this->owner->speed < 0.9259259f) {
		this->owner->speed += 0.013888889f * g_step;
		if (this->owner->speed > 0.9259259f) {
			this->owner->speed = 0.9259259f;
		}
	}
	this->TurnToNextPoint();
	D3DVECTOR direction;
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction);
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
