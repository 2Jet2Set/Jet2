/* CFireKaijin: follows a list of points and stops at some of them. Its animations are in
FireKaijinAnimation.cpp. */

#include <string.h>
#include "CFireKaijin.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

extern RouteState g_fireKaijinStates[12];

// Address: 0x002171B8
static TagMarkSource g_fireKaijinTagMark = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.06456f, 0.015944f },
	{ 0.0f, 14.56456f, 0.015944f }
};

// Address: 0x00217260
static TagData g_fireKaijinTag = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.06456f, 0.015944f },
	&g_fireKaijinTagMark, 1,
	eTAGTYPE_SS, 0, NULL, NULL, NULL
};

// Address: 0x00217318
static ColliderSpherePart g_fireKaijinSphereParts[2] = {
	{ { { 0.0f, 14.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_FIREKAIJIN },
	{ { { 0.0f, 4.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_FIREKAIJIN }
};
// Address: 0x00217360
static ColliderSphere g_fireKaijinSphere = { g_fireKaijinSphereParts, 2, { { 0.0f, 9.0f, 0.0f }, 9.0f } };

// Address: 0x00217378
RouteState g_fireKaijinStates[12] = {
	&CFireKaijin::PlaceAtStart, &CFireKaijin::WalkToStop, &CFireKaijin::AimFlame, &CFireKaijin::SprayFlame,
	&CFireKaijin::LowerFlame, &CFireKaijin::GetUpLeft, &CFireKaijin::GetUpRight, &CFireKaijin::FlyRight,
	&CFireKaijin::LandRight, &CFireKaijin::FlyLeft, &CFireKaijin::LandLeft, &CFireKaijin::FadeOut
};

// Address: 0x002173A8
// Down normal and the model point LocateNozzle transforms
static D3DVECTOR g_downNormal = { 0.0f, -1.0f, 0.0f };
// Address: 0x002173B4
static D3DVECTOR g_trailStartOffset = { 0.17f, -6.5f, -1.07f };

// Address: 0x000D7CF0
// Sound callback for the owner's events. Events 9, 10, 12, 14 and 16 pick one of a few sounds at random.
int __cdecl PlayFireKaijinSound(int event, D3DVECTOR * soundPosition) {
	D3DVECTOR * position = soundPosition;
	int group = g_missionGeometry->GetSoundGroup(eENEMY_FIREKAIJIN);
	int kind;
	switch (event) {
	case eENEMYSOUND_WALK:
		group = 0x22;
	case eENEMYSOUND_NOTICE:
		kind = 0;
		break;
	case eENEMYSOUND_WALKTWO:
		group = 0x22;
		kind = 1;
		break;
	case eENEMYSOUND_WALKMANY:
		group = 0x22;
		kind = 2;
		break;
	case eENEMYSOUND_RAISE:
		kind = 1 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_ATTACK:
		kind = 3 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 14:
		kind = 5 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_REST:
		kind = 7;
		break;
	case 9:
		kind = 8 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_HIT:
		kind = 10 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_BEATEN:
		kind = 12;
		break;
	case eENEMYSOUND_SHOT:
		kind = 13;
		break;
	case 26:
		kind = 14;
		break;
	default:
		kind = -1;
		break;
	}
	if (kind != -1) {
		return g_missionPlayer->RequestSound(group, kind, position);
	}
	return -1;
}

// Address: 0x000D7EC0
void CFireKaijin::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			PopMatrix();
			return;
		}
		if (this->visibility == eVISIBILITY_NEAR) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, FALSE);
		}
		if (this->owner->flags & FLAG_LIES) {
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->alphaOverride = this->blink * model->alphaOverride;
		model->stage1VOffset = this->light;
		model->Draw(this->pose1, 0.0f);
		this->models[this->index]->alphaOverride = model->alphaOverride;
		this->models[this->index]->stage1VOffset = this->light;
		this->models[this->index]->DrawAt(model);
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == eVISIBILITY_MIDDLE || this->visibility == eVISIBILITY_NEAR)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			RotateY(g_missionPlayer->lightAngle);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000D8130
void CFireKaijin::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			PopMatrix();
			return;
		}
		if (this->visibility == eVISIBILITY_NEAR) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index], eMODELFLAG_OUTLINED, FALSE);
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->alphaOverride = this->blink * model->alphaOverride;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		this->models[this->index]->alphaOverride = model->alphaOverride;
		this->models[this->index]->stage1VOffset = this->light;
		this->models[this->index]->DrawAt(model);
		PopMatrix();
		if (this->shadowModel != NULL && (this->visibility == eVISIBILITY_MIDDLE || this->visibility == eVISIBILITY_NEAR)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			RotateY(g_missionPlayer->lightAngle);
			this->shadowModel->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000D8350
void CFireKaijin::LandRight() {
	if (this->animationState != ANIMATION_LAND_RIGHT) {
		this->state = STATE_GET_UP_RIGHT;
	}
}

// Address: 0x000D8370
void CFireKaijin::LandLeft() {
	if (this->animationState != ANIMATION_LAND_LEFT) {
		this->state = STATE_GET_UP_LEFT;
	}
}

// Address: 0x000D8390
// Fades the model out and deletes the owner
void CFireKaijin::FadeOut() {
	if (this->animationState == ANIMATION_HOLD_LAST_FRAME) {
		if (this->fadeLevel > 0.0f) {
			this->fadeLevel -= 0.0055555557f * g_step;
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
				CActBase * owner = this->owner;
				if (owner != NULL) {
					owner->SetDelete(owner);
					owner->SetDeleteChild(owner->m_lpChild);
				}
				this->owner->flags |= eOBJECTFLAG_OVER;
			}
		}
	}
}

// Address: 0x000D8440
// Finds the stopping point nearest to the player and the shorter way to it along the list
void CFireKaijin::ChooseNextPoint() {
	float best = 10000.0f;
	UINT nearest = 0;
	for (UINT i = 0; i < this->count; i++) {
		if (this->points[i].targetCount > 0) {
			float distance = DistanceXZ(&g_missionPlayer->playerPosition, &this->points[i].position);
			if (distance < best) {
				best = distance;
				nearest = i;
			}
		}
	}
	int b = this->current;
	if ((int)nearest != b) {
		int count = this->count;
		float forward = 0.0f;
		float back = 0.0f;
		int f = b;
		for (UINT i = 0; i < this->count; i++) {
			if (f != (int)nearest) {
				forward += this->points[f].length;
				f++;
				if (f >= count) {
					f = 0;
				}
			} else if (forward <= back) {
				this->step = 1;
				break;
			}
			if (b != (int)nearest) {
				b--;
				if (b < 0) {
					b = count - 1;
				}
				back += this->points[b].length;
			} else if (back <= forward) {
				this->step = -1;
				break;
			}
		}
		this->current = this->step + this->current;
	}
	this->nearest = nearest;
	this->owner->target = &this->points[this->current].position;
}

// Address: 0x000D8560
// Turns toward the target. Returns TRUE once facing it.
BOOL CFireKaijin::TurnToPoint() {
	this->angle = this->owner->angles.y;
	D3DVECTOR difference;
	vDiff(&difference, this->owner->target, &this->owner->position);
	Angles angles = this->owner->angles;
	g_missionGeometry->TurnTowards(&angles.x, &difference, TickWhole(TickRest(this, 0), 0x222));
	this->owner->angles.y = angles.y;
	return this->angle == angles.y;
}

// Address: 0x000D85E0
// Walks toward the target, accelerating. Returns TRUE within 15 units.
BOOL CFireKaijin::WalkToPoint() {
	float distance = DistanceXZ(this->owner->target, &this->position);
	if (this->owner->speed < 1.8518518f) {
		this->owner->speed = this->owner->speed + 0.013888889f * g_step;
		if (this->owner->speed > 1.8518518f) {
			this->owner->speed = 1.8518518f;
		}
	}
	this->TurnToPoint();
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->owner->movement);
	vAddProd(&this->position, &this->owner->movement,this->owner->speed * g_step);
	this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
	if (distance > 15.0f) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000D8690
// Queues a box around this frame's step and a sphere around the owner
void CFireKaijin::QueueQueries() {
	CMissionObject * owner = this->owner;
	D3DVECTOR steps[2];
	if (!(owner->flags & eOBJECTFLAG_INAIR) && owner->speed == 0.0f && owner->verticalSpeed == 0.0f) {
		this->floor.results.objectResultCnt = 0;
		this->floor.results.stageResultCnt = 0;
		this->around.results.objectResultCnt = 0;
		this->around.results.stageResultCnt = 0;
	} else {
		steps[0] = owner->position;
		steps[0].y += 3.0f;
		steps[1] = this->position;
		steps[1].y -= 1.0f;
		g_collisionManager.PointsBounds(&this->floor.bounds, steps, 2);
		g_collisionManager.addQuery(&this->floor, -1);
	}
	if (this->owner->playerDistance < 80.0f && !(this->owner->flags & FLAG_THROWN)) {
		g_collisionManager.TransformSphereCollider(this->sphereQuery.collider, &g_fireKaijinSphere);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		return;
	}
	if (this->owner->playerDistance < 100.0f) {
		g_collisionManager.TransformSphereCollider(this->sphereQuery.collider, &g_fireKaijinSphere);
	}
	this->sphereQuery.results = NULL;
}

// Address: 0x000D87E0
// Drops the owner onto the ground below it, or lets it fall
void CFireKaijin::DropToGround() {
	D3DVECTOR from;
	CMissionObject * owner = this->owner;
	if (!(owner->flags & eOBJECTFLAG_INAIR) && owner->speed == 0.0f && owner->verticalSpeed == 0.0f) {
		return;
	}
	BOOL onGround = FALSE;
	if (this->floor.results.stageResultCnt > 0 || this->floor.results.objectResultCnt > 0) {
		from = owner->position;
		from.y += 3.0f;
		D3DVECTOR to = this->position;
		to.y -= 1.0f;
		SegmentHits probe;
		if (g_collisionManager.TraceSegment(&this->floor.results, &from, &to, &probe, eSURFACEMASK_ALL, -1)) {
			void * hit;
			if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
				this->position = ((SegmentStageHit *)hit)->point;
				this->groundNormal = ((SegmentStageHit *)hit)->normal;
			} else {
				this->position = ((SegmentObjectHit *)hit)->point;
				this->groundNormal = ((SegmentObjectHit *)hit)->normal;
			}
			onGround = TRUE;
		}
	}
	if (onGround) {
		vDiff(&this->owner->movement,&this->position, &this->owner->position);
		if (!(this->owner->flags & FLAG_THROWN)) {
			this->owner->verticalSpeed = this->owner->movement.y / g_step;   // rise per frame
		}
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
	} else {
		if (this->owner->verticalSpeed > 0.0f) {
			this->owner->verticalSpeed = 0.0f;
		}
		this->owner->verticalSpeed -= 0.055555556f * g_step;
		if (this->owner->verticalSpeed < -1.3888888f) {
			this->owner->verticalSpeed = -1.3888888f;
		}
		this->owner->flags |= eOBJECTFLAG_INAIR;
	}
	this->owner->position = this->position;
}

// Address: 0x000D89D0
void CFireKaijin::LocateNozzle(D3DVECTOR * out1, D3DVECTOR * out2) {
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	this->models[0]->Animate(this->pose1, 0.0f);
	this->models[0]->LoadMeshMatrix(eBONE_RIGHTHAND);
	TransformVertex(out1, &g_trailStartOffset);
	TransformNormal(out2, &g_downNormal);
	PopMatrix();
}

// Address: 0x000D8A40
CFireKaijin::CFireKaijin(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_FIREKAIJIN, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->index = 1;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->state = STATE_PLACE_AT_START;
	this->lastAnimationState = ANIMATION_STAND;
	this->animationState = ANIMATION_STAND;
	this->animationPhase = eANIMATIONPHASE_START;
	this->frame_walk = 0;
	this->frame_animation = 0;
	this->frame_overlay1 = 0;
	this->frame_blend = 0;
	this->animation = this->animations[0x10];
	this->overlay1 = 0;
	this->blend = 0;
	this->overlay2 = 0;
	this->frame_overlay2 = 0;
	this->flameAction = -1;
	this->pose1 = NewAnimation(this->animations[0], 1);
	this->pose2 = NewAnimation(this->animations[0], 1);
	this->pose3 = NewAnimation(this->animations[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->animation, 0.0f);
	memset(&this->floor, 0, sizeof(this->floor));
	this->floor.mask = eSURFACEMASK_ENEMYFLOORS;
	memset(&this->around, 0, sizeof(this->around));
	this->around.mask = eSURFACEMASK_ENEMYWALLS;
	this->sphereRadius = 3.0f;
	this->sphereQuery.collider = g_collisionManager.createColliderSphere(&g_fireKaijinSphere);
	this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->sphereQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->sphereQuery.results = NULL;
	if (owner->flags & eOBJECTFLAG_TAGGABLE) {
		this->tag = g_lpTagManager.AddTag(&g_fireKaijinTag, -1, -1, TRUE, 6.0f, eTAGTARGET_BOSS, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->releasePoint = 0;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	EnemyFile * shadowModel = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0);
	if (shadowModel != NULL) {
		this->shadowModel = shadowModel->models[0];
	} else {
		this->shadowModel = NULL;
	}
	this->handle = -1;
}

// Address: 0x000D8CA0
CFireKaijin::~CFireKaijin() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->DeleteEffect(this->effectHandle);
	}
	this->owner->StopSoundHandle(&this->handle);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->sphereQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->sphereQuery.collider);
	}
	FreeAnimation(this->pose1);
	FreeAnimation(this->pose2);
	FreeAnimation(this->pose3);
}

// Address: 0x000D8D80
void CFireKaijin::Update() {
	(this->*g_fireKaijinStates[this->state])();
	this->UpdateAnimation();
	this->lastOwnerPosition = this->owner->position;
	this->angle = this->owner->angles.y;
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + 0x8000);
	this->QueueQueries();
	if (this->tag != -1) {
		UINT flags = this->owner->flags;
		if (!(flags & eOBJECTFLAG_WAITS)) {
			if ((flags & FLAG_LIES) && this->owner->playerDistance < 100.0f) {
				g_lpTagManager.SetTagActive(this->tag, TRUE);
				g_missionGeometry->RefreshTagPosition(this->tag);
			} else {
				g_lpTagManager.SetTagActive(this->tag, FALSE);
			}
		}
	}
	PopMatrix();
	if (this->animationState == ANIMATION_WALK) {
		if (this->owner->IsSoundHandlePlaying(this->handle)) {
			this->owner->MoveSoundHandle(this->handle, &this->owner->position);
		} else if (g_frame) {
			this->handle = this->owner->PlayEventSound(eENEMYSOUND_WALK, &this->owner->position);
		}
	} else {
		this->owner->StopSoundHandle(&this->handle);
	}
}

// Address: 0x000D8E90
void CFireKaijin::LateUpdate() {
	this->DropToGround();
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->owner->flags |= eOBJECTFLAG_BEATEN;
			this->owner->flags &= ~(FLAG_THROWN | FLAG_LIES);
			this->state = STATE_FADE_OUT;
		this->animationState = ANIMATION_TAGGED;
			this->owner->CountDefeated(1);
			CFlameJet * action = (CFlameJet *)g_lpActMan->GetAction((eACTID)this->flameAction);
			if (action != NULL) {
				action->Stop();
				this->flameAction = -1;
			}
			this->releasePoint = 1;
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->DeleteEffect(this->effectHandle);
			}
			this->owner->PlayEventSound(eENEMYSOUND_BEATEN, &this->owner->position);
		} else if (g_frame) {
			AddMapObject(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			PushMatrix();
			TranslateCoord(&this->owner->position);
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(eBONE_CHEST);
			D3DVECTOR vertex;
			TransformVertex(&vertex, NULL);
			PopMatrix();
			g_pointRegistry.SetPointPosition(this->point, &vertex);
		}
		if (this->flameOn == 0) {
			D3DVECTOR a;
			D3DVECTOR b;
			this->LocateNozzle(&a, &b);
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->SetPosition(this->effectHandle, &a);
				effects->SetDirection(this->effectHandle, &b);
			}
		}
	}
}

// Address: 0x000D9040
// Puts the owner at its start and finds the first point
void CFireKaijin::PlaceAtStart() {
	this->position = this->owner->home;
	this->owner->position = this->owner->home;
	this->owner->verticalSpeed = 0.0f;
	this->owner->speed = 0.0f;
	this->owner->angles = this->owner->homeAngles;
	this->owner->timer = 0;
	this->owner->flags = 0;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->state = STATE_WALK_TO_STOP;
	this->lastAnimationState = ANIMATION_STAND;
	this->animationState = ANIMATION_STAND;
	this->releasePoint = 0;
	this->blinkCount = 0;
	this->blink = 1.0f;
	this->fadeLevel = 1.0f;
	this->current = 0;
	this->ChooseNextPoint();
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		this->effectHandle = effects->CreateEffect(eEFFECT_FIREKAIJIN, NULL, NULL);
	}
	this->flameOn = 0;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000D9140
void CFireKaijin::FlyRight() {
	CMissionObject * owner = this->owner;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_RIGHT;
		this->animationState = ANIMATION_LAND_RIGHT;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000D91B0
void CFireKaijin::FlyLeft() {
	CMissionObject * owner = this->owner;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_LEFT;
		this->animationState = ANIMATION_LAND_LEFT;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->direction);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000D9430
// Walks to the nearest point and stops there
void CFireKaijin::WalkToStop() {
	int previous;
	if (this->WalkToPoint()) {
		previous = this->current;
		this->ChooseNextPoint();
		if (previous == (int)this->nearest) {
			this->state = STATE_AIM_FLAME;
			this->targetIndex = 0;
			this->animationState = ANIMATION_RAISE;
			this->owner->speed = 0;
			D3DVECTOR point = this->owner->position;
			point.y += 8.6f;
			D3DVECTOR difference;
			vDiff(&difference, this->owner->target, &point);
			this->aimPitch = ATan(difference.y, FSqrt(difference.x * difference.x + difference.z * difference.z));
			this->owner->PlayEventSound(eENEMYSOUND_RAISE, &this->owner->position);
		}
	}
	this->ReactToBodyHit();
}

// Address: 0x000D9500
// Turns toward the stop. Once facing it, starts the effect and sounds and goes to state 3.
void CFireKaijin::AimFlame() {
	this->owner->target = &this->points[this->nearest].targets[this->targetIndex];
	if (this->TurnToPoint() && this->animationPhase == eANIMATIONPHASE_OVER) {
		D3DVECTOR a;
		D3DVECTOR b;
		this->state = STATE_SPRAY_FLAME;
		this->animationState = ANIMATION_SPRAY;
		this->counter = 0;
		this->LocateNozzle(&a, &b);
		CActBase * old = g_lpActMan->GetAction((eACTID)this->flameAction);
		if (old != NULL) {
			old->SetDelete(old);
			old->SetDeleteChild(old->m_lpChild);
		}
		this->flameAction = MakeFlameJet(&a, &b);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->SetEmissionStopped(this->effectHandle, 1);
		}
		this->flameOn = 1;
		this->owner->PlayEventSound(eENEMYSOUND_ATTACK, &this->owner->position);
		this->owner->PlayEventSound(eENEMYSOUND_SHOT, &a);
	}
	this->ReactToBodyHit();
}

// Address: 0x000D9610
void CFireKaijin::SprayFlame() {
	CFlameJet * action = (CFlameJet *)g_lpActMan->GetAction((eACTID)this->flameAction);
	if (action != NULL) {
		D3DVECTOR a;
		D3DVECTOR b;
		this->LocateNozzle(&a, &b);
		action->SetNextEffect(&a, &b);
		this->ReactToBodyHit();
		return;
	}
	if (this->flameOn != 0) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->SetEmissionStopped(this->effectHandle, 0);
		}
		this->flameOn = 0;
	}
	this->counter++;
	if (this->counter > 0) {
		this->state = STATE_LOWER_FLAME;
		this->animationState = ANIMATION_LOWER;
		this->counter = 0;
	}
	this->flameAction = -1;
	this->ReactToBodyHit();
}

// Address: 0x000D96D0
void CFireKaijin::LowerFlame() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->targetIndex++;
		if (this->targetIndex < this->points[this->nearest].targetCount) {
			this->state = STATE_AIM_FLAME;
			return;
		}
		this->state = STATE_WALK_TO_STOP;
		this->animationState = ANIMATION_STAND;
		this->ChooseNextPoint();
		this->ReactToBodyHit();
	}
}

// Address: 0x000D9730
// Falls until animation 5 ends
void CFireKaijin::GetUpLeft() {
	this->owner->flags &= ~FLAG_THROWN;
	CMissionObject * owner = this->owner;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	if (this->animationState != ANIMATION_GET_UP_LEFT) {
		this->state = STATE_WALK_TO_STOP;
		this->animationState = ANIMATION_STAND;
		owner->flags &= ~FLAG_LIES;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D9780
// Falls until animation 6 ends
void CFireKaijin::GetUpRight() {
	this->owner->flags &= ~FLAG_THROWN;
	CMissionObject * owner = this->owner;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	if (this->animationState != ANIMATION_GET_UP_RIGHT) {
		this->state = STATE_WALK_TO_STOP;
		this->animationState = ANIMATION_STAND;
		owner->flags &= ~FLAG_LIES;
	}
	this->ReactToBodyHit();
}
// Address: 0x000D9220
// Pushes the owner out of a type 0 contact. If the player is faster than 1.389 it falls instead (state 7 or 9, the
// side comes from cross.y).
void CFireKaijin::ReactToBodyHit() {
	ColliderResult * contact = this->sphereQuery.results;
	if (contact == NULL) {
		return;
	}
	do {
		if (contact->otherType == eCOLLIDERTYPE_PLAYER) {
			goto found;
		}
		contact = contact->next;
	} while (contact != NULL);
	return;
found:
	g_missionGeometry->ReflectContact(&this->direction, contact, 0.0f, 1.0f);
	BOOL push = TRUE;
	if (!(this->direction.x == 0.0f && this->direction.z == 0.0f)) {
		this->direction.y = 0.0f;
		vNormalized(&this->direction, &this->direction);
		push = !(g_missionPlayer->playerSpeed > 1.3888888f);
	}
	if (push) {
		vProd(&this->direction, &contact->normal, -contact->depth);
		this->position.x = this->direction.x + this->position.x;
		this->position.z = this->direction.z + this->position.z;
		this->owner->flags |= eOBJECTFLAG_INAIR;
		return;
	}
	this->owner->speed = 0.0f;
	D3DVECTOR cross;
	vVecProd(&cross, &this->owner->movement, &this->direction);
	int state;
	if (cross.y >= 0.0f) {
		this->owner->verticalSpeed = 0.9259259f;
		state = STATE_FLY_RIGHT;
	} else {
		this->owner->verticalSpeed = 0.9259259f;
		state = STATE_FLY_LEFT;
	}
	this->state = state;
	this->animationState = state;
	this->owner->flags &= ~FLAG_LIES;
	this->owner->flags |= FLAG_THROWN;
	CFlameJet * action = (CFlameJet *)g_lpActMan->GetAction((eACTID)this->flameAction);
	if (action != NULL) {
		action->Stop();
		this->flameAction = -1;
	}
	this->owner->PlayEventSound(eENEMYSOUND_HIT, &this->owner->position);
}

// Address: 0x000D9390
void __cdecl MakeFireKaijin(CMissionObject * owner, MissionRecord * record) {
	CFireKaijin * machine = new CFireKaijin(owner);
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | eACTFLAG_SORTED2);
	machine->owner = owner;
	machine->points = (RoutePoint *)record->data;
	machine->count = record->count;
	owner->walker = machine;
	owner->playEventSound = PlayFireKaijinSound;
}

