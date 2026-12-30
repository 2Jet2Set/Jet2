/* CAkumu: chases the player. Runs a sequence of attacks while the player is level with it (owner flag
0x1000000). */

#include "CAkumu.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

ColliderResult * KeepContacts(const void * owner, ColliderResult * list);   // CHayashi.cpp
void ForgetContacts(const void * owner);

// This tick's vertical move. Over a frame's ticks it adds up to the 60 Hz move (the speed itself drops by gravity *
// g_step a tick).
static float FallMove(float speed, float gravity) {
	return (speed + gravity * (1.0f - g_step) * 0.5f) * g_step;
}

// Each owner's position when its model was last posed. The animation (Core/AnimationMachine.cpp) steps once a frame
// and needs the owner's move over that frame, not over one tick.
static struct {
	const void * walker;
	D3DVECTOR place;
} s_posedAt[8];

// Address: 0x000CD8B0
int __cdecl PlayAkumuSound(int kind, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(eENEMY_AKUMU);
	int variant = -1;
	switch (kind) {
	case eENEMYSOUND_NOTICE:
		variant = (int)(g_missionPlayer->random->get() * 2.0f);
		break;
	case eENEMYSOUND_TRAILSTART:
		variant = 2;
		break;
	case eENEMYSOUND_BLASTSTART:
		variant = 3;
		break;
	case eENEMYSOUND_BLAST:
		variant = 4;
		break;
	case eENEMYSOUND_TRAIL:
	case eENEMYSOUND_PUNCH:
		variant = 5;
		break;
	case 14:
		variant = 6;
		break;
	case eENEMYSOUND_REST:
		variant = 7;
		break;
	case eENEMYSOUND_RAMMEDONCE:
		variant = 8;
		break;
	case eENEMYSOUND_RAMMEDTWICE:
		variant = 9;
		break;
	case eENEMYSOUND_TAGGED1:
		variant = 10;
		break;
	case eENEMYSOUND_TAGGED2:
		variant = 11;
		break;
	case 73:
		variant = 12;
		break;
	case eENEMYSOUND_BEATEN:
		variant = 13;
		break;
	}
	if (variant != -1) {
		return g_missionPlayer->RequestSound(group, variant, position);
	}
	return -1;
}

// Address: 0x000CDAC0
// Slot 1: checks the tag and plays its sounds as it fills, moves the point and the head effect with the model. A
// finished tag ends the object (state 27).
void CAkumu::LateUpdate() {
	this->body.results = KeepContacts(this, this->body.results);
	if (this->owner->flags & FLAG_PAINTED) {
		return;
	}
	// the tag, its sounds and the points update once a frame, the head effect follows the model every tick
	if (!g_frame) {
	} else if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
		this->owner->flags |= FLAG_PAINTED;
		this->state = STATE_TAGGED;
		this->counter = 0;
		this->owner->CountDefeated(1);
		this->releasePoint = 1;
	} else {
		AddMapObject(this->owner->kind, &this->owner->position);
		if (this->tagFraction > 0.7f && this->tagStage < 3) {
			this->tagStage++;
			this->soundHandle = this->owner->PlayEventSound(eENEMYSOUND_TAGGED1, &this->owner->position);
		} else if (this->tagFraction > 0.4f && this->tagStage < 2) {
			this->tagStage++;
			this->owner->PlayEventSound(eENEMYSOUND_TAGGED2, &this->owner->position);
		} else if (this->tagFraction > 0.1f && this->tagStage < 1) {
			this->tagStage++;
			this->owner->PlayEventSound(eENEMYSOUND_TAGGED1, &this->owner->position);
		}
	}
	if (this->point != -1) {
		PushMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_CHEST);
		D3DVECTOR place;
		TransformVertex(&place, NULL);
		PopMatrix();
		if (g_frame) g_pointRegistry.SetPointPosition(this->point, &place);
	}
	if (this->headEffect >= 0) {
		D3DVECTOR direction;
		D3DVECTOR place;
		direction.x = 0.0f;
		direction.y = 0.0f;
		direction.z = -1.0f;
		PushMatrix();
		this->models[0]->LoadMeshMatrix(eBONE_WAIST);
		TransformVertex(&place, &g_headOffset);
		TransformNormal(&direction, &direction);
		PopMatrix();
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			manager->SetPosition(this->headEffect, &place);
			manager->SetDirection(this->headEffect, &direction);
		}
	}
}

// Address: 0x000CDCF0
// Slot 2: draws the model and its parts. Pass 0 is the body, 0x11 and 0x12 the part drawn after the others.
void CAkumu::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		CModel * model;
		if (this->hits == 0) {
			model = this->models[0];
		} else if (this->hits == 1) {
			model = this->models[1];
		} else {
			model = this->models[2];
			((CLayeredModel *)model)->layerAlpha[0] = this->tagFraction;
			((CLayeredModel *)model)->layerV[0] = this->tagOffset;
		}
		model->stage1VOffset = this->light;
		model->Draw(this->pose1, 0.0f);
		this->face->stage1VOffset = this->light;
		this->face->DrawAt(model);
		if (this->state != STATE_PUNCH) {
			this->models[8]->stage1VOffset = this->light;
			this->models[9]->stage1VOffset = this->light;
			this->models[8]->DrawAt(model);
			this->models[9]->DrawAt(model);
		} else {
			this->models[10]->stage1VOffset = this->light;
			this->models[11]->stage1VOffset = this->light;
			this->models[10]->DrawAt(model);
			this->models[11]->DrawAt(model);
		}
		if (this->hits >= 2) {
			model->LoadMeshMatrix(eBONE_WAIST);
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		PopMatrix();
		this->cloth1->DrawModel();
		this->cloth2->DrawModel();
		PushMatrix();
		break;
	}
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2: {
		CModel * model;
		if (this->hits == 0) {
			model = this->models[0];
		} else if (this->hits == 1) {
			model = this->models[1];
		} else {
			model = this->models[2];
		}
		this->models[3]->DrawAt(model);
		break;
	}
	}
}

// Address: 0x000CDE90
// Slot 3: like slot 2, for the pass that doesn't need the sounds and the tag
void CAkumu::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CModel * model;
		if (this->hits == 0) {
			model = this->models[0];
		} else if (this->hits == 1) {
			model = this->models[1];
		} else {
			model = this->models[2];
			((CLayeredModel *)model)->layerAlpha[0] = this->tagFraction;
			((CLayeredModel *)model)->layerV[0] = this->tagOffset;
		}
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		this->face->stage1VOffset = this->light;
		this->face->DrawAt(model);
		if (this->state != STATE_PUNCH) {
			this->models[8]->stage1VOffset = this->light;
			this->models[9]->stage1VOffset = this->light;
			this->models[8]->DrawAt(model);
			this->models[9]->DrawAt(model);
		} else {
			this->models[10]->stage1VOffset = this->light;
			this->models[11]->stage1VOffset = this->light;
			this->models[10]->DrawAt(model);
			this->models[11]->DrawAt(model);
		}
		PopMatrix();
		this->cloth1->DrawModel();
		this->cloth2->DrawModel();
		PushMatrix();
		break;
	}
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2: {
		this->models[3]->DrawAt(this->models[0]);
		break;
	}
	}
}

// Address: 0x000CDFC0
void CAkumu::Start() {
	this->owner->speed = 0;
	this->owner->timer = 0;
	this->owner->flags = 0;
	this->counter = 0;
	this->state = STATE_WAIT_FOR_PLAYER;
	this->releasePoint = 0;
	this->hits = 0;
	this->headEffect = -1;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000CE010
// Moves the two effects with the hands. Goes to state 4 once the animation ends.
void CAkumu::Punch() {
	D3DVECTOR place;
	PushMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	this->models[0]->Animate(this->pose1, 0.0f);
	this->models[0]->LoadMeshMatrix(eBONE_RIGHTHAND);
	TranslateY(-5.0f);
	TransformVertex(&place, NULL);
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->SetPosition(this->handEffectA, &place);
	}
	this->models[0]->LoadMeshMatrix(eBONE_LEFTHAND);
	TranslateY(-5.0f);
	TransformVertex(&place, NULL);
	manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->SetPosition(this->handEffectB, &place);
	}
	PopMatrix();
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_CHASE_PLAYER;
		this->animationState = ANIMATION_WALK;
	}
}

// Address: 0x000CE110
// Stops the head effect after 180 frames. Goes to state 14 once the action blastId (0x128) is gone.
void CAkumu::FireBlast() {
	if (this->hits > 0 && g_frame) {
		this->counter++;
		if (this->counter > 0xB4) {
			this->hits = 0;
			if (this->headEffect >= 0) {
				CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (manager) {
					manager->DeleteEffect(this->headEffect);
				}
				this->headEffect = -1;
			}
		}
	}
	if (g_lpActMan->GetAction(this->blastId) == NULL) {
		this->state = STATE_REST;
		this->animationState = ANIMATION_REST;
		this->counter = 0;
	}
}

// Address: 0x000CE1A0
// Waits 120 frames, then goes to state 16
void CAkumu::LieForward() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = STATE_GET_UP_FORWARD;
		this->animationState = ANIMATION_GET_UP_FORWARD;
		this->owner->flags &= ~FLAG_THROWN;
		this->counter = 0;
	}
}

// Address: 0x000CE1E0
// Waits 120 frames, then goes to state 15
void CAkumu::LieBackward() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = STATE_GET_UP_BACKWARD;
		this->animationState = ANIMATION_GET_UP_BACKWARD;
		this->owner->flags &= ~FLAG_THROWN;
		this->counter = 0;
	}
}

// Address: 0x000CE220
// Goes to state 19 once the animation ends
void CAkumu::LandForward() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_FORWARD;
		this->counter = 0;
	}
}

// Address: 0x000CE240
// Goes to state 22 once the animation ends
void CAkumu::LandBackward() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BACKWARD;
		this->counter = 0;
	}
}

// Address: 0x000CE260
// Stops the effect and goes to state 28
void CAkumu::Tagged() {
	this->state = STATE_VANISH;
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->DeleteEffect(this->headEffect);
	}
	this->headEffect = -1;
}

// Address: 0x000CE2A0
// After 60 frames marks the owner as finished (0x2020)
void CAkumu::Vanish() {
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		if (g_frame && ++this->counter > 0x3C) {
			this->owner->flags |= eOBJECTFLAG_BEATEN | eOBJECTFLAG_OVER;
		}
	}
}

// Address: 0x000CE2D0
// Reacts to a touch by a boosting player: picks state 0x11, 0x14, 0x17 or 0x19 from the contact normal and starts the
// hit effect and sound. Returns FALSE if nothing touched it or the player isn't boosting.
BOOL CAkumu::ReactToBoostTouch() {
	if (this->body.results != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL && player->boostTimer > 0) {
			this->hits++;
			this->owner->flags |= FLAG_THROWN;
			vNegate(&this->pushDirection, &this->body.results->normal);
			g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->pushDirection);
			D3DVECTOR * normal = &this->body.results->normal;
			D3DVECTOR forward;
			D3DVECTOR place;
			forward.x = 0.0f;
			forward.y = 0.0f;
			forward.z = 1.0f;
			PushIdentityMatrix();
			RotateY(this->owner->angles.y);
			TransformNormal(&forward, &forward);
			PopMatrix();
			float dot = vDot(&forward, normal);
			if (dot >= 0.707f) {
				this->state = STATE_FLY_BACKWARD;
				this->animationState = ANIMATION_FLY_BACKWARD;
			} else if (dot <= -0.707f) {
				this->state = STATE_FLY_FORWARD;
				this->animationState = ANIMATION_FLY_FORWARD;
			} else {
				vVecProd(&forward, normal, &forward);
				if (forward.y >= 0.0f) {
					this->state = STATE_FLY_RIGHT;
					this->animationState = ANIMATION_FLY_RIGHT;
				} else {
					this->state = STATE_FLY_LEFT;
					this->animationState = ANIMATION_FLY_LEFT;
				}
			}
			this->owner->speed = 2.3148148f;
			this->owner->verticalSpeed = 0.9259259f;
			PushMatrix();
			TranslateCoord(&this->owner->position);
			ProportionalScale(2.0f);
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(eBONE_WAIST);
			TransformVertex(&place, &g_headOffset);
			PopMatrix();
			CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (manager) {
				manager->CreateEffect(eEFFECT_AKUMUHIT, &place, NULL);
			}
			if (this->hits == 1) {
				if (this->headEffect >= 0) {
					manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (manager) {
						manager->DeleteEffect(this->headEffect);
					}
				}
				manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (manager) {
					this->headEffect = manager->CreateEffect(eEFFECT_AKUMUHITONCE, &place, NULL);
				}
				this->owner->PlayEventSound(eENEMYSOUND_RAMMEDONCE, &place);
				return TRUE;
			}
			if (this->hits == 2) {
				if (this->headEffect >= 0) {
					manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (manager) {
						manager->DeleteEffect(this->headEffect);
					}
				}
				manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (manager) {
					this->headEffect = manager->CreateEffect(eEFFECT_AKUMUHITTWICE, &place, NULL);
				}
				this->owner->PlayEventSound(eENEMYSOUND_RAMMEDTWICE, &place);
			}
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000CE5A0
// Queues the body's colliders, plus the hands' in states 5 and 6. The body's mask depends on whether the player is
// boosting.
void CAkumu::UpdateColliders() {
	UINT flags = this->owner->flags;
	if ((flags & FLAG_NOTICED) && !(flags & FLAG_THROWN)) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		int hasBoost = player != NULL && player->boostTimer > 0;
		if (!hasBoost) {
			this->body.mask1 = 1 << eCOLLIDERTYPE_SLAM;
			this->body.collider->parts[0].type = eCOLLIDERTYPE_SLAM;
			this->body.collider->parts[1].type = eCOLLIDERTYPE_SLAM;
		} else {
			this->body.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
			this->body.collider->parts[0].type = eCOLLIDERTYPE_ENEMY;
			this->body.collider->parts[1].type = eCOLLIDERTYPE_ENEMY;
		}
		g_collisionManager.TransformSphereCollider(this->body.collider, &g_bodySphere);
		g_collisionManager.addColliderSphereQuery(&this->body);
		if (this->state == STATE_PUNCH || this->state == STATE_WIND_UP_PUNCH) {
			PushMatrix();
			this->models[0]->LoadMeshMatrix(eBONE_RIGHTHAND);
			g_collisionManager.TransformSphereCollider(this->handL.collider, &g_handSphere);
			this->models[0]->LoadMeshMatrix(eBONE_LEFTHAND);
			g_collisionManager.TransformSphereCollider(this->handR.collider, &g_handSphere);
			PopMatrix();
			if (this->state == STATE_PUNCH) {
				g_collisionManager.addColliderSphereQuery(&this->handL);
				g_collisionManager.addColliderSphereQuery(&this->handR);
			}
		}
	} else {
		this->body.results = NULL;
	}
}

// Address: 0x000CE6F0
// Turns toward the point by at most 0x222 per frame
void CAkumu::TurnToward(D3DVECTOR * target) {
	D3DVECTOR direction;
	int angles[3];
	vDiff(&direction, target, &this->owner->position);
	g_missionGeometry->TurnTowards(angles, &direction, 0x8000);
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, angles[1], TickWhole(TickRest(this, 130), 0x222));
	g_missionGeometry->AngleDifference(angles[1], this->angle);
}

// Address: 0x000CE770
// Moves toward the point, accelerating to 1.5277778, and returns the distance left. Stays within 200 units of where
// it was made.
float CAkumu::MoveTowardPoint(D3DVECTOR * target) {
	D3DVECTOR forward;
	D3DVECTOR next;
	forward.x = 0.0f;
	forward.y = 0.0f;
	forward.z = 1.0f;
	next = this->owner->position;
	this->owner->speed += 0.027777778f * g_step;
	if (this->owner->speed > 1.5277778f) {
		this->owner->speed = 1.5277778f;
	}
	this->TurnToward(target);
	PushIdentityMatrix();
	RotateY(this->owner->angles.y);
	TransformNormal(&forward, &forward);
	PopMatrix();
	vAddProd(&next, &forward, this->owner->speed * g_step);
	vDiff(&forward, &next, &this->owner->home);
	if (vNormalizedEx(&forward, &forward) > 200.0f) {
		this->owner->position = this->owner->home;
		vAddProd(&this->owner->position, &forward, 200.0f);
	} else {
		this->owner->position = next;
	}
	return DistanceXZ(target, &this->owner->position);
}

// Address: 0x000CE8B0
// Moves by speed and fall, staying above its starting height and within 200 units of where it was made
void CAkumu::StepWithFall() {
	D3DVECTOR target = this->owner->position;
	D3DVECTOR direction;
	target.x += this->pushDirection.x * this->owner->speed * g_step;
	target.y += FallMove(this->owner->verticalSpeed, 0.027777778f);
	target.z += this->pushDirection.z * this->owner->speed * g_step;
	if (target.y > this->owner->home.y) {
		this->owner->verticalSpeed -= 0.027777778f * g_step;
		this->owner->flags |= eOBJECTFLAG_INAIR;
	} else {
		target.y = this->owner->home.y;
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
	}
	vDiff(&direction, &target, &this->owner->home);
	direction.y = 0.0f;
	if (vNormalizedEx(&direction, &direction) > 200.0f) {
		this->owner->position = this->owner->home;
		vAddProd(&this->owner->position, &direction, 200.0f);
		this->owner->position.y = target.y;
	} else {
		this->owner->position = target;
	}
}

// Address: 0x000CE9D0
// Loads the enemy models (FileGet 5, 0x13) and makes the parts drawn from models 12 and 13, two motions, three
// colliders, the tag and the sound point
CAkumu::CAkumu(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_AKUMU, 0, 0);
	this->models = file->models;
	this->face = this->models[4];
	CShadowModel * shadow = (CShadowModel *)this->models[3];
	shadow->shadowLength = 100.0f;
	shadow->shadowOffset = 1.0f;
	this->cloth1 = new CClothGrid(this->models[12]);
	this->cloth1->MakeGrid();
	this->cloth1->gravity = 0;
	this->cloth1->velocityScale = 0.6f;
	this->cloth1->anchorPull = 0.08f;
	this->cloth1->windStrength = 0;
	this->cloth1->wobbleStrength = 0;
	this->cloth2 = new CClothGrid(this->models[13]);
	this->cloth2->MakeGrid();
	this->cloth2->gravity = 0;
	this->cloth2->velocityScale = 0.6f;
	this->cloth2->anchorPull = 0.04f;
	this->cloth2->windStrength = 0;
	this->cloth2->wobbleStrength = 0;
	this->animations = file->animations;
	this->state = STATE_START;
	this->previousAnimationState = 0;
	this->animationState = ANIMATION_STAND;
	this->animationPhase = eANIMATIONPHASE_START;
	this->approachFrame = 0;
	this->frame = 0;
	this->overlayFrame = 0;
	this->blendFrame = 0;
	Motion ** animations = this->animations;
	this->currentAnimation = animations[0];
	this->overlay = 0;
	this->blend = 0;
	this->usePose2 = 1;
	this->sequenceIndex = 0;
	this->pose1 = NewAnimation(animations[0], 1);
	this->pose2 = NewAnimation(this->animations[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->currentAnimation, 0.0f);
	this->body.collider = g_collisionManager.createColliderSphere(&g_bodySphere);
	this->body.mask1 = 1 << eCOLLIDERTYPE_SLAM;
	this->body.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->body.results = NULL;
	this->handL.collider = g_collisionManager.createColliderSphere(&g_handSphere);
	this->handL.mask1 = 1 << eCOLLIDERTYPE_SLAM;
	this->handL.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->handL.results = NULL;
	this->handR.collider = g_collisionManager.createColliderSphere(&g_handSphere);
	this->handR.mask1 = 1 << eCOLLIDERTYPE_SLAM;
	this->handR.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->handR.results = NULL;
	this->tag = g_lpTagManager.AddTag(&g_akumuTag, -1, -1, 1, 7.0f, eTAGTARGET_BOSS, owner->m_ActID, -1);
	g_lpTagManager.SetTagActive(this->tag, 0);
	this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, 0, -1, -1);
	this->releasePoint = 0;
	this->tagFraction = 0;
	this->tagOffset = 0;
	this->trailId = -1;
	this->soundHandle = -1;
	this->tagStage = 0;
}

// Address: 0x002163D8
static TagMarkSource g_akumuTagMark = {
	{ {
		{ -30.0f, -18.226965f, -39.858143f },
		{ -30.0f, 21.773045f, -39.858143f },
		{ 30.0f, 21.773045f, -39.858143f },
		{ 30.0f, -18.226965f, -39.858143f },
		{ -30.0f, -18.226965f, 0.141845f },
		{ 30.0f, -18.226965f, -39.858143f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f }
	} },
	{ 0.0f, 12.080169f, -2.320136f },
	{ 0.0f, 3.680262f, -5.760337f }
};

// Address: 0x00216480
TagData g_akumuTag = {
	{ {
		{ -30.0f, -18.226965f, -39.858143f },
		{ -30.0f, 21.773045f, -39.858143f },
		{ 30.0f, 21.773045f, -39.858143f },
		{ 30.0f, -18.226965f, -39.858143f },
		{ -30.0f, -18.226965f, 0.141845f },
		{ 30.0f, -18.226965f, -39.858143f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f }
	} },
	{ 0.0f, 12.080169f, -2.320136f },
	&g_akumuTagMark, 1,
	eTAGTYPE_SS, 0, NULL, NULL, NULL
};

// Address: 0x00216538
ColliderSpherePart g_bodySphereParts[2] = {
	{ { { 0.0f, 28.0f, 0.0f }, 8.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, eENEMY_AKUMU },
	{ { { 0.0f, 8.0f, 0.0f }, 8.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, eENEMY_AKUMU }
};

// Address: 0x00216580
ColliderSphere g_bodySphere = { g_bodySphereParts, 2, { { 0.0f, 18.0f, 0.0f }, 18.0f } };

// Address: 0x00216598
ColliderSpherePart g_handSphereParts[1] = {
	{ { { 0.0f, -5.0f, 0.0f }, 5.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, eENEMY_AKUMU }
};

// Address: 0x002165BC
ColliderSphere g_handSphere = { g_handSphereParts, 1, { { 0.0f, -5.0f, 0.0f }, 5.0f } };

// Address: 0x002165D4
D3DVECTOR g_headOffset = { 0.0f, 0.16f, -3.15f };

// Address: 0x002165E0
D3DVECTOR g_beamOffset = { -0.002f, 0.506f, -0.9143f };

// Address: 0x002165F0
// Indexed by state (the field at 0x08)
AkumuState g_akumuStates[29] = {
	&CAkumu::Start, &CAkumu::WaitForPlayer, &CAkumu::ReturnHome, &CAkumu::Pause,
	&CAkumu::ChasePlayer, &CAkumu::WindUpPunch, &CAkumu::Punch, &CAkumu::StartTrail,
	&CAkumu::ChargeTrail, &CAkumu::FireTrail, &CAkumu::EndTrail, &CAkumu::StartBlast,
	&CAkumu::ChargeBlast, &CAkumu::FireBlast, &CAkumu::Rest, &CAkumu::GetUpBackward,
	&CAkumu::GetUpForward, &CAkumu::FlyBackward, &CAkumu::LandBackward, &CAkumu::LieForward,
	&CAkumu::FlyForward, &CAkumu::LandForward, &CAkumu::LieBackward, &CAkumu::FlyRight,
	&CAkumu::LandForward, &CAkumu::FlyLeft, &CAkumu::LandBackward, &CAkumu::Tagged,
	&CAkumu::Vanish
};

// Address: 0x000CEC70
CAkumu::~CAkumu() {
	ForgetContacts(this);
	for (int i = 0; i < 8; i++) {
		if (s_posedAt[i].walker == this) {
			s_posedAt[i].walker = NULL;
		}
	}
	this->owner->StopSoundHandle(&this->soundHandle);
	if (this->headEffect >= 0) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			manager->DeleteEffect(this->headEffect);
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->handR.collider) {
		g_collisionManager.freeCollider(this->handR.collider);
	}
	if (this->handL.collider) {
		g_collisionManager.freeCollider(this->handL.collider);
	}
	if (this->body.collider) {
		g_collisionManager.freeCollider(this->body.collider);
	}
	FreeAnimation(this->pose1);
	FreeAnimation(this->pose2);
	delete this->cloth2;
	delete this->cloth1;
}

// Address: 0x000CED90
// Slot 0: plays a sound when the player comes level with it, runs the state, then updates the colliders and tag
void CAkumu::Update() {
	if (!g_frame) {
		// the player check and its sound run once a frame
	} else if (this->owner->position.y - 15.0f < g_missionPlayer->playerPosition.y) {
		if (!(this->owner->flags & FLAG_NOTICED)) {
			this->owner->PlayEventSound(eENEMYSOUND_NOTICE, &this->owner->position);
			this->owner->flags |= FLAG_NOTICED;
		}
	} else {
		this->owner->flags &= ~FLAG_NOTICED;
	}
	this->ownerPosition = this->owner->position;
	this->angle = this->owner->angles.y;
	(this->*g_akumuStates[this->state])();
	if (g_frame) {
		this->timer--;
		// The animation steps once a frame, so above 60 Hz it gets the owner's move since the last pose
		int kept = -1;
		for (int i = 0; i < 8; i++) {
			if (s_posedAt[i].walker == this) {
				kept = i;
			}
		}
		if (kept >= 0 && g_step != 1.0f) {
			this->ownerPosition = s_posedAt[kept].place;
		}
		this->PoseModel();
		for (int i = 0; i < 8 && kept < 0; i++) {
			if (s_posedAt[i].walker == NULL) {
				kept = i;
			}
		}
		if (kept >= 0) {
			s_posedAt[kept].walker = this;
			s_posedAt[kept].place = this->owner->position;
		}
	}
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	CModel * model = this->models[0];
	model->Animate(this->pose1, 0.0f);
	// CClothGrid steps once a frame
	if (g_frame) {
		PushMatrix();
		model->LoadMeshMatrix(eBONE_NECK);
		this->cloth1->StepNodes();
		model->LoadMeshMatrix(eBONE_HIPS);
		Sphere sphere;
		TransformVertex(&sphere.centre, &g_clothPoint1);
		sphere.radius = 3.1603f;
		this->cloth2->AddSphere(&sphere);
		model->LoadMeshMatrix(eBONE_RIGHTTHIGH);
		TransformVertex(&sphere.centre, &g_clothPoint2);
		sphere.radius = 3.4805f;
		this->cloth2->AddSphere(&sphere);
		model->LoadMeshMatrix(eBONE_CHEST);
		this->cloth2->StepNodes();
		PopMatrix();
	}
	if (!(this->owner->flags & FLAG_PAINTED)) {
		this->UpdateColliders();
		if (g_frame && this->tag != -1) {
			if (this->hits >= 2) {
				model->LoadMeshMatrix(eBONE_WAIST);
				g_lpTagManager.SetTagActive(this->tag, 1);
				g_missionGeometry->RefreshTagPosition(this->tag);
				PopMatrix();
				return;
			}
			g_lpTagManager.SetTagActive(this->tag, 0);
		}
	}
	PopMatrix();
}

// Address: 0x000CEF60
// Starts the current step of the sequence once the player is level with it
void CAkumu::WaitForPlayer() {
	if (this->owner->flags & FLAG_NOTICED) {
		this->animationState = g_sequenceAnimations[this->sequenceIndex];
		this->timer = g_sequenceTimers[this->sequenceIndex];
		this->state = g_sequenceStates[this->sequenceIndex];
	}
}

// Address: 0x000CEFA0
// Like state 1. Until then it heads home, and goes to state 1 within 10 units of it.
void CAkumu::ReturnHome() {
	if (this->owner->flags & FLAG_NOTICED) {
		this->animationState = g_sequenceAnimations[this->sequenceIndex];
		this->timer = g_sequenceTimers[this->sequenceIndex];
		this->state = g_sequenceStates[this->sequenceIndex];
		return;
	}
	if (this->MoveTowardPoint(&this->owner->home) < 10.0f) {
		this->state = STATE_WAIT_FOR_PLAYER;
		this->animationState = ANIMATION_STAND;
	}
}

// Address: 0x000CF010
// Waits 120 frames, then goes to state 1
void CAkumu::Pause() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = STATE_WAIT_FOR_PLAYER;
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF030
// Goes toward the player and attacks (state 5) within 10 units, or within 30 if facing them. When the timer runs out
// it moves on to the next step of the sequence (state 3).
void CAkumu::ChasePlayer() {
	if (this->timer <= 0) {
		this->sequenceIndex++;
		this->state = STATE_PAUSE;
		this->animationState = ANIMATION_STAND;
		this->counter = 0;
		this->ReactToBoostTouch();
		return;
	}
	if (this->owner->flags & FLAG_NOTICED) {
		float distance = this->MoveTowardPoint(&g_missionPlayer->playerPosition);
		if (distance < 30.0f) {
			if (distance > 10.0f) {
				D3DVECTOR forward;
				D3DVECTOR toPlayer;
				forward.x = 0.0f;
				forward.y = 0.0f;
				forward.z = 1.0f;
				vDiff(&toPlayer, &g_missionPlayer->playerPosition, &this->owner->position);
				vNormalized(&toPlayer, &toPlayer);
				PushIdentityMatrix();
				RotateY(this->owner->angles.y);
				TransformNormal(&forward, &forward);
				PopMatrix();
				if (!(vDot(&toPlayer, &forward) > 0.8f)) {
					this->ReactToBoostTouch();
					return;
				}
			}
			this->state = STATE_WIND_UP_PUNCH;
			this->animationState = ANIMATION_STAND;
			this->counter = 0;
		}
	} else {
		this->state = STATE_RETURN_HOME;
		this->animationState = ANIMATION_WALK;
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF170
// After 30 frames starts the attack (hand effects and sound) and goes to state 6
void CAkumu::WindUpPunch() {
	if (g_frame && ++this->counter > 30.0f) {
		D3DVECTOR place;
		this->state = STATE_PUNCH;
		this->animationState = ANIMATION_PUNCH;
		PushMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_RIGHTHAND);
		TranslateY(-5.0f);
		TransformVertex(&place, NULL);
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectA = manager->CreateEffect(eEFFECT_AKUMUPUNCH, &place, NULL);
		}
		this->models[0]->LoadMeshMatrix(eBONE_LEFTHAND);
		TranslateY(-5.0f);
		TransformVertex(&place, NULL);
		manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectB = manager->CreateEffect(eEFFECT_AKUMUPUNCH, &place, NULL);
		}
		PopMatrix();
		this->owner->PlayEventSound(eENEMYSOUND_PUNCH, &this->owner->position);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF2A0
// Once the animation ends, starts the hand effect and its sound and goes to state 8
void CAkumu::StartTrail() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		D3DVECTOR place;
		this->state = STATE_CHARGE_TRAIL;
		this->animationState = ANIMATION_CHARGE_TRAIL;
		this->counter = 0;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_HEAD);
		TransformVertex(&place, &g_beamOffset);
		PopMatrix();
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectA = manager->CreateEffect(eEFFECT_AKUMUCHARGE, &place, NULL);
		}
		this->owner->PlayEventSound(eENEMYSOUND_TRAILSTART, &place);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF370
// Keeps the effect on the model. Once the animation ends, starts a new trail and goes to state 9.
void CAkumu::ChargeTrail() {
	D3DVECTOR place;
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	this->models[0]->Animate(this->pose1, 0.0f);
	this->models[0]->LoadMeshMatrix(eBONE_HEAD);
	TransformVertex(&place, &g_beamOffset);
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_FIRE_TRAIL;
		this->animationState = ANIMATION_FIRE_TRAIL;
		CActBase * action = g_lpActMan->GetAction((eACTID)this->trailId);
		if (action) {
			action->SetDelete(action);
			action->SetDeleteChild(action->m_lpChild);
		}
		this->trailId = MakeHomingTrail(this->owner, &place);
		CHomingTrail * trail = (CHomingTrail *)g_lpActMan->GetAction((eACTID)this->trailId);
		if (trail) {
			trail->SetEndpoints(&place, &g_missionPlayer->olderPositionCopy);
		}
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectA = manager->CreateEffect(eEFFECT_AKUMUTRAIL, &place, NULL);
		}
		this->owner->PlayEventSound(eENEMYSOUND_TRAIL, &this->owner->position);
	} else {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			manager->SetPosition(this->handEffectA, &place);
		}
		this->ReactToBoostTouch();
	}
	PopMatrix();
}

// Address: 0x000CF4E0
// Follows the trail to the player and goes to state 10 at its end. If something touches it first, removes the trail
// and the effect.
void CAkumu::FireTrail() {
	if (!this->ReactToBoostTouch()) {
		D3DVECTOR place;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_HEAD);
		TransformVertex(&place, &g_beamOffset);
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			manager->SetPosition(this->handEffectA, &place);
		}
		PopMatrix();
		CHomingTrail * trail = (CHomingTrail *)g_lpActMan->GetAction((eACTID)this->trailId);
		if (trail) {
			// the trail ends at the player's current position, not the one sampled on the frame
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
			trail->SetEndpoints(&place, g_step != 1.0f && player != NULL ? &player->position : &g_missionPlayer->playerPosition);
			if (!trail->IsRunning()) {
				trail->SetDelete(trail);
				trail->SetDeleteChild(trail->m_lpChild);
				this->trailId = -1;
				this->state = STATE_END_TRAIL;
				this->animationState = ANIMATION_END_TRAIL;
			}
		}
	} else {
		CHomingTrail * trail = (CHomingTrail *)g_lpActMan->GetAction((eACTID)this->trailId);
		if (trail) {
			trail->RequestStop();
			this->trailId = -1;
		}
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			manager->DeleteEffect(this->handEffectA);
		}
	}
}

// Address: 0x000CF640
// Once the animation ends, goes to state 3 for the next step, or to state 2 if the player isn't level with it
void CAkumu::EndTrail() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->sequenceIndex++;
		this->counter = 0;
		if (this->owner->flags & FLAG_NOTICED) {
			this->state = STATE_PAUSE;
			this->animationState = ANIMATION_STAND;
		} else {
			this->state = STATE_RETURN_HOME;
			this->animationState = ANIMATION_WALK;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF690
// Once the animation ends, starts its sound and goes to state 12
void CAkumu::StartBlast() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_CHARGE_BLAST;
		this->animationState = ANIMATION_CHARGE_BLAST;
		this->counter = 0;
		this->owner->PlayEventSound(eENEMYSOUND_BLASTSTART, &this->owner->position);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF6D0
// Once the animation ends, starts the effect on the model and its sound and goes to state 13
void CAkumu::ChargeBlast() {
	if (this->animationPhase == eANIMATIONPHASE_OVER) {
		D3DVECTOR place;
		this->state = STATE_FIRE_BLAST;
		this->animationState = ANIMATION_FIRE_BLAST;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_WAIST);
		TransformVertex(&place, NULL);
		PopMatrix();
		this->blastId = (eACTID)MakeExpandingBlast(this->owner, &place);
		this->owner->PlayEventSound(eENEMYSOUND_BLAST, &this->owner->position);
	} else {
		this->ReactToBoostTouch();
	}
}

// Address: 0x000CF790
// Waits 120 frames, then restarts the sequence
void CAkumu::Rest() {
	if (g_frame && ++this->counter > 0x78) {
		this->sequenceIndex = 0;
		this->counter = 0;
		if (this->owner->flags & FLAG_NOTICED) {
			this->state = STATE_PAUSE;
			this->animationState = ANIMATION_STAND;
		} else {
			this->state = STATE_RETURN_HOME;
			this->animationState = ANIMATION_WALK;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF7E0
// Falls. Once the animation ends, resumes the sequence, or goes to state 2 if the
// player isn't level with it.
void CAkumu::GetUpBackward() {
	this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
	if (this->animationState != ANIMATION_GET_UP_BACKWARD) {
		this->owner->flags &= ~FLAG_THROWN;
		if (this->owner->flags & FLAG_NOTICED) {
			this->animationState = g_sequenceAnimations[this->sequenceIndex];
			this->timer = g_sequenceTimers[this->sequenceIndex];
			this->state = g_sequenceStates[this->sequenceIndex];
		} else {
			this->state = STATE_RETURN_HOME;
			this->animationState = ANIMATION_WALK;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF850
// Like state 15, for animation 0xC
void CAkumu::GetUpForward() {
	this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
	if (this->animationState != ANIMATION_GET_UP_FORWARD) {
		this->owner->flags &= ~FLAG_THROWN;
		if (this->owner->flags & FLAG_NOTICED) {
			this->animationState = g_sequenceAnimations[this->sequenceIndex];
			this->timer = g_sequenceTimers[this->sequenceIndex];
			this->state = g_sequenceStates[this->sequenceIndex];
		} else {
			this->state = STATE_RETURN_HOME;
			this->animationState = ANIMATION_WALK;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF8C0
// Falls. Goes to state 18 once it has landed and the animation has ended.
void CAkumu::FlyBackward() {
	this->StepWithFall();
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_BACKWARD;
		this->animationState = ANIMATION_LAND_BACKWARD;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF900
// Like state 17, but goes to state 21
void CAkumu::FlyForward() {
	this->StepWithFall();
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_FORWARD;
		this->animationState = ANIMATION_LAND_FORWARD;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF940
// Like state 17, but goes to state 24
void CAkumu::FlyRight() {
	this->StepWithFall();
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_RIGHT;
		this->animationState = ANIMATION_LAND_RIGHT;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF980
// Like state 17, but goes to state 26
void CAkumu::FlyLeft() {
	this->StepWithFall();
	if (this->animationPhase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_LEFT;
		this->animationState = ANIMATION_LAND_LEFT;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF9C0
void __cdecl MakeAkumu(CMissionObject * object, MissionRecord * record) {
	CAkumu * machine = new CAkumu(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_SHADOW2);
	machine->owner = object;
	MissionRecordData * data = record->data;
	object->home = data->position;
	object->position = data->position;
	object->angles.y = data->targetAngles.x;
	object->walker = machine;
	object->playEventSound = PlayAkumuSound;
}

// Address: 0x00216664
int g_sequenceStates[5] = {
	CAkumu::STATE_CHASE_PLAYER,
	CAkumu::STATE_START_TRAIL,
	CAkumu::STATE_START_TRAIL,
	CAkumu::STATE_CHASE_PLAYER,
	CAkumu::STATE_START_BLAST
};

// Address: 0x00216678
int g_sequenceTimers[5] = { 0x4b0, 0, 0, 0x12c, 0 };

// Address: 0x0021668C
int g_sequenceAnimations[5] = {
	CAkumu::ANIMATION_WALK,
	CAkumu::ANIMATION_START_TRAIL,
	CAkumu::ANIMATION_START_TRAIL,
	CAkumu::ANIMATION_WALK,
	CAkumu::ANIMATION_START_BLAST
};

// Address: 0x002166A0
D3DVECTOR g_clothPoint2 = { -0.002f, 2.026f, -0.0081f };

// Address: 0x002166AC
D3DVECTOR g_clothPoint1 = { -0.002f, 0.3996f, -0.6527f };
