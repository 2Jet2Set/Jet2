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
	int group = g_missionGeometry->GetSoundGroup(0x13);
	int variant = -1;
	switch (kind) {
	case 8:
		variant = (int)(g_missionPlayer->random->get() * 2.0f);
		break;
	case 64:
		variant = 2;
		break;
	case 65:
		variant = 3;
		break;
	case 66:
		variant = 4;
		break;
	case 67:
	case 68:
		variant = 5;
		break;
	case 14:
		variant = 6;
		break;
	case 15:
		variant = 7;
		break;
	case 69:
		variant = 8;
		break;
	case 70:
		variant = 9;
		break;
	case 71:
		variant = 10;
		break;
	case 72:
		variant = 11;
		break;
	case 73:
		variant = 12;
		break;
	case 17:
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
	if (this->owner->flags & 0x8000000) {
		return;
	}
	// the tag, its sounds and the points update once a frame, the head effect follows the model every tick
	if (!g_frame) {
	} else if (g_missionGeometry->UpdateTag(&this->tag, &this->tagOffset, &this->tagFraction)) {
		this->owner->flags |= 0x8000000;
		this->state = 0x1B;
		this->counter = 0;
		this->owner->CountDefeated(1);
		this->releasePoint = 1;
	} else {
		AddMapObject(this->owner->kind, &this->owner->position);
		if (this->tagFraction > 0.7f && this->tagStage < 3) {
			this->tagStage++;
			this->soundHandle = this->owner->RunCallback(0x47, &this->owner->position);
		} else if (this->tagFraction > 0.4f && this->tagStage < 2) {
			this->tagStage++;
			this->owner->RunCallback(0x48, &this->owner->position);
		} else if (this->tagFraction > 0.1f && this->tagStage < 1) {
			this->tagStage++;
			this->owner->RunCallback(0x47, &this->owner->position);
		}
	}
	if (this->point != -1) {
		PushMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		D3DVECTOR place;
		TransformVertex(&place.x, NULL);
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
		this->models[0]->LoadMeshMatrix(8);
		TransformVertex(&place.x, &g_headOffset.x);
		TransformNormal(&direction.x, &direction.x);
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
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	if (phase != 0) {
		if (phase > 0x10 && phase <= 0x12) {
			CModel * model;
			if (this->hits == 0) {
				model = this->models[0];
			} else if (this->hits == 1) {
				model = this->models[1];
			} else {
				model = this->models[2];
			}
			this->models[3]->DrawAt(model);
		}
	} else {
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
			((EnemyModel *)model)->tagFraction = this->tagFraction;
			((EnemyModel *)model)->tagOffset = this->tagOffset;
		}
		model->stage1VOffset = this->light;
		model->Draw(this->pose1, 0.0f);
		this->face->stage1VOffset = this->light;
		this->face->DrawAt(model);
		if (this->state != 6) {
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
			model->LoadMeshMatrix(8);
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		PopMatrix();
		this->cloth1->DrawModel();
		this->cloth2->DrawModel();
		PushMatrix();
	}
}

// Address: 0x000CDE90
// Slot 3: like slot 2, for the pass that doesn't need the sounds and the tag
void CAkumu::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	if (phase != 0) {
		if (phase > 0x10 && phase <= 0x12) {
			this->models[3]->DrawAt(this->models[0]);
		}
	} else {
		CModel * model;
		if (this->hits == 0) {
			model = this->models[0];
		} else if (this->hits == 1) {
			model = this->models[1];
		} else {
			model = this->models[2];
			((EnemyModel *)model)->tagFraction = this->tagFraction;
			((EnemyModel *)model)->tagOffset = this->tagOffset;
		}
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		this->face->stage1VOffset = this->light;
		this->face->DrawAt(model);
		if (this->state != 6) {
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
	}
}

// Address: 0x000CDFC0
void CAkumu::Start() {
	this->owner->speed = 0;
	this->owner->timer = 0;
	this->owner->flags = 0;
	this->counter = 0;
	this->state = 1;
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
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	this->models[0]->Animate(this->pose1, 0.0f);
	this->models[0]->LoadMeshMatrix(0xF);
	TranslateY(-5.0f);
	TransformVertex(&place.x, NULL);
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->SetPosition(this->handEffectA, &place);
	}
	this->models[0]->LoadMeshMatrix(0x13);
	TranslateY(-5.0f);
	TransformVertex(&place.x, NULL);
	manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->SetPosition(this->handEffectB, &place);
	}
	PopMatrix();
	if (this->animationPhase == 2) {
		this->state = 4;
		this->animationState = 1;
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
		this->state = 0xE;
		this->animationState = 10;
		this->counter = 0;
	}
}

// Address: 0x000CE1A0
// Waits 120 frames, then goes to state 16
void CAkumu::LieForward() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = 0x10;
		this->animationState = 0xC;
		this->owner->flags &= ~0x4000000;
		this->counter = 0;
	}
}

// Address: 0x000CE1E0
// Waits 120 frames, then goes to state 15
void CAkumu::LieBackward() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = 0xF;
		this->animationState = 0xB;
		this->owner->flags &= ~0x4000000;
		this->counter = 0;
	}
}

// Address: 0x000CE220
// Goes to state 19 once the animation ends
void CAkumu::LandForward() {
	if (this->animationPhase == 2) {
		this->state = 0x13;
		this->counter = 0;
	}
}

// Address: 0x000CE240
// Goes to state 22 once the animation ends
void CAkumu::LandBackward() {
	if (this->animationPhase == 2) {
		this->state = 0x16;
		this->counter = 0;
	}
}

// Address: 0x000CE260
// Stops the effect and goes to state 28
void CAkumu::Tagged() {
	this->state = 0x1C;
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager) {
		manager->DeleteEffect(this->headEffect);
	}
	this->headEffect = -1;
}

// Address: 0x000CE2A0
// After 60 frames marks the owner as finished (0x2020)
void CAkumu::Vanish() {
	if (!(this->owner->flags & 0x2000)) {
		if (g_frame && ++this->counter > 0x3C) {
			this->owner->flags |= 0x2020;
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
			this->owner->flags |= 0x4000000;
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
			TransformNormal(&forward.x, &forward.x);
			PopMatrix();
			float dot = vDot(&forward, normal);
			if (dot >= 0.707f) {
				this->state = 0x11;
				this->animationState = 0xD;
			} else if (dot <= -0.707f) {
				this->state = 0x14;
				this->animationState = 0xF;
			} else {
				vVecProd(&forward, normal, &forward);
				if (forward.y >= 0.0f) {
					this->state = 0x17;
					this->animationState = 0x11;
				} else {
					this->state = 0x19;
					this->animationState = 0x13;
				}
			}
			this->owner->speed = 2.3148148f;
			this->owner->verticalSpeed = 0.9259259f;
			PushMatrix();
			TranslateCoord(&this->owner->position.x);
			ProportionalScale(2.0f);
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(8);
			TransformVertex(&place.x, &g_headOffset.x);
			PopMatrix();
			CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (manager) {
				manager->CreateEffect(0x7F, &place, NULL);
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
					this->headEffect = manager->CreateEffect(0x57, &place, NULL);
				}
				this->owner->RunCallback(0x45, &place);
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
					this->headEffect = manager->CreateEffect(0x58, &place, NULL);
				}
				this->owner->RunCallback(0x46, &place);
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
	if ((flags & 0x1000000) && !(flags & 0x4000000)) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		int hasBoost = player != NULL && player->boostTimer > 0;
		if (!hasBoost) {
			this->body.mask1 = 0x10;
			this->body.collider->parts[0].type = 4;
			this->body.collider->parts[1].type = 4;
		} else {
			this->body.mask1 = 2;
			this->body.collider->parts[0].type = 1;
			this->body.collider->parts[1].type = 1;
		}
		g_collisionManager.TransformSphereCollider(this->body.collider, &g_bodySphere);
		g_collisionManager.addColliderSphereQuery(&this->body);
		if (this->state == 6 || this->state == 5) {
			PushMatrix();
			this->models[0]->LoadMeshMatrix(0xF);
			g_collisionManager.TransformSphereCollider(this->handL.collider, &g_handSphere);
			this->models[0]->LoadMeshMatrix(0x13);
			g_collisionManager.TransformSphereCollider(this->handR.collider, &g_handSphere);
			PopMatrix();
			if (this->state == 6) {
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
	TransformNormal(&forward.x, &forward.x);
	PopMatrix();
	vAddProd(&next, &forward, this->owner->speed * g_step);
	vDiff(&forward, &next, &this->owner->home);
	if (vNormalizedEx(&forward, &forward) > 200.0f) {
		this->owner->position = this->owner->home;
		vAddProd(&this->owner->position, &forward, 200.0f);
	} else {
		this->owner->position = next;
	}
	return DistanceXZ((float *)target, (float *)&this->owner->position);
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
		this->owner->flags |= 0x80;
	} else {
		target.y = this->owner->home.y;
		this->owner->flags &= ~0x80;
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
	EnemyModel * shadow = (EnemyModel *)this->models[3];
	shadow->tagFraction = 100.0f;
	shadow->tagOffset = 1.0f;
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
	this->animation = (AnimationTable *)file->animations;
	this->state = 0;
	this->previousAnimationState = 0;
	this->animationState = 0;
	this->animationPhase = 0;
	this->approachFrame = 0;
	this->frame = 0;
	this->overlayFrame = 0;
	this->blendFrame = 0;
	AnimationTable * animation = this->animation;
	this->currentAnimation = animation->entries[0];
	this->overlay = 0;
	this->blend = 0;
	this->usePose2 = 1;
	this->sequenceIndex = 0;
	this->pose1 = NewAnimation(animation->entries[0], 1);
	this->pose2 = NewAnimation(this->animation->entries[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->currentAnimation, 0.0f);
	this->body.collider = g_collisionManager.createColliderSphere(&g_bodySphere);
	this->body.mask1 = 0x10;
	this->body.mask2 = 1;
	this->body.results = NULL;
	this->handL.collider = g_collisionManager.createColliderSphere(&g_handSphere);
	this->handL.mask1 = 0x10;
	this->handL.mask2 = 1;
	this->handL.results = NULL;
	this->handR.collider = g_collisionManager.createColliderSphere(&g_handSphere);
	this->handR.mask1 = 0x10;
	this->handR.mask2 = 1;
	this->handR.results = NULL;
	this->tag = g_lpTagManager.AddTag(&g_akumuTag, -1, -1, 1, 7.0f, 2, owner->m_ActID, -1);
	g_lpTagManager.SetTagActive(this->tag, 0);
	this->point = g_pointRegistry.AddPoint(1, 0, -1, -1);
	this->releasePoint = 0;
	this->tagFraction = 0;
	this->tagOffset = 0;
	this->trailId = -1;
	this->soundHandle = -1;
	this->tagStage = 0;
}

extern TagMarkSource g_akumuTagMark;

// Address: 0x00216480
TagData g_akumuTag = { { { { -30.0f, -18.226965f, -39.858143f }, { -30.0f, 21.773045f, -39.858143f }, { 30.0f, 21.773045f, -39.858143f }, { 30.0f, -18.226965f, -39.858143f }, { -30.0f, -18.226965f, 0.141845f }, { 30.0f, -18.226965f, -39.858143f } }, { { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f } } }, { 0.0f, 12.080169f, -2.320136f }, { { &g_akumuTagMark }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x00216538
ColliderSpherePart g_bodySphereParts[2] = {
	{ { 0.0f, 28.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, 4, 0x13 },
	{ { 0.0f, 8.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, 4, 0x13 }
};

extern ColliderSpherePart g_bodySphereParts[2];
// Address: 0x00216580
ColliderSphere g_bodySphere = { g_bodySphereParts, 2, { { 0.0f, 18.0f, 0.0f, 18.0f } } };

// Address: 0x00216598
ColliderSpherePart g_handSphereParts[1] = {
	{ { 0.0f, -5.0f, 0.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, 4, 0x13 }
};

extern ColliderSpherePart g_handSphereParts[1];
// Address: 0x002165BC
ColliderSphere g_handSphere = { g_handSphereParts, 1, { { 0.0f, -5.0f, 0.0f, 5.0f } } };

// Address: 0x002165D4
D3DVECTOR g_headOffset = { 0.0f, 0.16f, -3.15f };

extern D3DVECTOR g_beamOffset;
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
		if (!(this->owner->flags & 0x1000000)) {
			this->owner->RunCallback(8, &this->owner->position);
			this->owner->flags |= 0x1000000;
		}
	} else {
		this->owner->flags &= ~0x1000000;
	}
	this->position = this->owner->position;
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
			this->position = s_posedAt[kept].place;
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
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	CModel * model = this->models[0];
	model->Animate(this->pose1, 0.0f);
	// CClothGrid steps once a frame
	if (g_frame) {
		PushMatrix();
		model->LoadMeshMatrix(0xA);
		this->cloth1->StepNodes();
		model->LoadMeshMatrix(1);
		D3DVECTOR4 sphere;
		TransformVertex(&sphere.x, &g_clothPoint1.x);
		sphere.w = 3.1603f;
		this->cloth2->AddSphere(&sphere);
		model->LoadMeshMatrix(2);
		TransformVertex(&sphere.x, &g_clothPoint2.x);
		sphere.w = 3.4805f;
		this->cloth2->AddSphere(&sphere);
		model->LoadMeshMatrix(9);
		this->cloth2->StepNodes();
		PopMatrix();
	}
	if (!(this->owner->flags & 0x8000000)) {
		this->UpdateColliders();
		if (g_frame && this->tag != -1) {
			if (this->hits >= 2) {
				model->LoadMeshMatrix(8);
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
	if (this->owner->flags & 0x1000000) {
		this->animationState = g_sequenceAnimations[this->sequenceIndex];
		this->timer = g_sequenceTimers[this->sequenceIndex];
		this->state = g_sequenceStates[this->sequenceIndex];
	}
}

// Address: 0x000CEFA0
// Like state 1. Until then it heads home, and goes to state 1 within 10 units of it.
void CAkumu::ReturnHome() {
	if (this->owner->flags & 0x1000000) {
		this->animationState = g_sequenceAnimations[this->sequenceIndex];
		this->timer = g_sequenceTimers[this->sequenceIndex];
		this->state = g_sequenceStates[this->sequenceIndex];
		return;
	}
	if (this->MoveTowardPoint(&this->owner->home) < 10.0f) {
		this->state = 1;
		this->animationState = 0;
	}
}

// Address: 0x000CF010
// Waits 120 frames, then goes to state 1
void CAkumu::Pause() {
	if (g_frame && ++this->counter > 0x78) {
		this->state = 1;
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF030
// Goes toward the player and attacks (state 5) within 10 units, or within 30 if facing them. When the timer runs out
// it moves on to the next step of the sequence (state 3).
void CAkumu::ChasePlayer() {
	if (this->timer <= 0) {
		this->sequenceIndex++;
		this->state = 3;
		this->animationState = 0;
		this->counter = 0;
		this->ReactToBoostTouch();
		return;
	}
	if (this->owner->flags & 0x1000000) {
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
				TransformNormal(&forward.x, &forward.x);
				PopMatrix();
				if (!(vDot(&toPlayer, &forward) > 0.8f)) {
					this->ReactToBoostTouch();
					return;
				}
			}
			this->state = 5;
			this->animationState = 0;
			this->counter = 0;
		}
	} else {
		this->state = 2;
		this->animationState = 1;
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF170
// After 30 frames starts the attack (hand effects and sound) and goes to state 6
void CAkumu::WindUpPunch() {
	if (g_frame && ++this->counter > 30.0f) {
		D3DVECTOR place;
		this->state = 6;
		this->animationState = 2;
		PushMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(0xF);
		TranslateY(-5.0f);
		TransformVertex(&place.x, NULL);
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectA = manager->CreateEffect(0x54, &place, NULL);
		}
		this->models[0]->LoadMeshMatrix(0x13);
		TranslateY(-5.0f);
		TransformVertex(&place.x, NULL);
		manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectB = manager->CreateEffect(0x54, &place, NULL);
		}
		PopMatrix();
		this->owner->RunCallback(0x44, &this->owner->position);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF2A0
// Once the animation ends, starts the hand effect and its sound and goes to state 8
void CAkumu::StartTrail() {
	if (this->animationPhase == 2) {
		D3DVECTOR place;
		this->state = 8;
		this->animationState = 4;
		this->counter = 0;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(0xB);
		TransformVertex(&place.x, &g_beamOffset.x);
		PopMatrix();
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager) {
			this->handEffectA = manager->CreateEffect(0x55, &place, NULL);
		}
		this->owner->RunCallback(0x40, &place);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF370
// Keeps the effect on the model. Once the animation ends, starts a new trail and goes to state 9.
void CAkumu::ChargeTrail() {
	D3DVECTOR place;
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	ProportionalScale(2.0f);
	this->models[0]->Animate(this->pose1, 0.0f);
	this->models[0]->LoadMeshMatrix(0xB);
	TransformVertex(&place.x, &g_beamOffset.x);
	if (this->animationPhase == 2) {
		this->state = 9;
		this->animationState = 5;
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
			this->handEffectA = manager->CreateEffect(0x56, &place, NULL);
		}
		this->owner->RunCallback(0x43, &this->owner->position);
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
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(0xB);
		TransformVertex(&place.x, &g_beamOffset.x);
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
			if (!trail->IsNotEnded()) {
				trail->SetDelete(trail);
				trail->SetDeleteChild(trail->m_lpChild);
				this->trailId = -1;
				this->state = 0xA;
				this->animationState = 6;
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
	if (this->animationPhase == 2) {
		this->sequenceIndex++;
		this->counter = 0;
		if (this->owner->flags & 0x1000000) {
			this->state = 3;
			this->animationState = 0;
		} else {
			this->state = 2;
			this->animationState = 1;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF690
// Once the animation ends, starts its sound and goes to state 12
void CAkumu::StartBlast() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->animationState = 8;
		this->counter = 0;
		this->owner->RunCallback(0x41, &this->owner->position);
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF6D0
// Once the animation ends, starts the effect on the model and its sound and goes to state 13
void CAkumu::ChargeBlast() {
	if (this->animationPhase == 2) {
		D3DVECTOR place;
		this->state = 0xD;
		this->animationState = 9;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		ProportionalScale(2.0f);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(8);
		TransformVertex(&place.x, NULL);
		PopMatrix();
		this->blastId = (eACTID)MakeExpandingBlast(this->owner, &place);
		this->owner->RunCallback(0x42, &this->owner->position);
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
		if (this->owner->flags & 0x1000000) {
			this->state = 3;
			this->animationState = 0;
		} else {
			this->state = 2;
			this->animationState = 1;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF7E0
// Adds the fall to fallDistance (0x18). Once the animation ends, resumes the sequence, or goes to state 2 if the
// player isn't level with it.
void CAkumu::GetUpBackward() {
	this->fallDistance = this->owner->verticalSpeed * g_step + this->fallDistance;
	if (this->animationState != 0xB) {
		this->owner->flags &= ~0x4000000;
		if (this->owner->flags & 0x1000000) {
			this->animationState = g_sequenceAnimations[this->sequenceIndex];
			this->timer = g_sequenceTimers[this->sequenceIndex];
			this->state = g_sequenceStates[this->sequenceIndex];
		} else {
			this->state = 2;
			this->animationState = 1;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF850
// Like state 15, for animation 0xC
void CAkumu::GetUpForward() {
	this->fallDistance = this->owner->verticalSpeed * g_step + this->fallDistance;
	if (this->animationState != 0xC) {
		this->owner->flags &= ~0x4000000;
		if (this->owner->flags & 0x1000000) {
			this->animationState = g_sequenceAnimations[this->sequenceIndex];
			this->timer = g_sequenceTimers[this->sequenceIndex];
			this->state = g_sequenceStates[this->sequenceIndex];
		} else {
			this->state = 2;
			this->animationState = 1;
		}
	}
	this->ReactToBoostTouch();
}

// Address: 0x000CF8C0
// Falls. Goes to state 18 once it has landed and the animation has ended.
void CAkumu::FlyBackward() {
	this->StepWithFall();
	if (this->animationPhase == 2 && !(this->owner->flags & 0x80)) {
		this->state = 0x12;
		this->animationState = 0xE;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF900
// Like state 17, but goes to state 21
void CAkumu::FlyForward() {
	this->StepWithFall();
	if (this->animationPhase == 2 && !(this->owner->flags & 0x80)) {
		this->state = 0x15;
		this->animationState = 0x10;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF940
// Like state 17, but goes to state 24
void CAkumu::FlyRight() {
	this->StepWithFall();
	if (this->animationPhase == 2 && !(this->owner->flags & 0x80)) {
		this->state = 0x18;
		this->animationState = 0x12;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF980
// Like state 17, but goes to state 26
void CAkumu::FlyLeft() {
	this->StepWithFall();
	if (this->animationPhase == 2 && !(this->owner->flags & 0x80)) {
		this->state = 0x1A;
		this->animationState = 0x14;
		this->owner->speed = 0;
	}
}

// Address: 0x000CF9C0
void __cdecl MakeAkumu(CMissionObject * object, MissionRecord * record) {
	CAkumu * machine = new CAkumu(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | 0x8004);
	machine->owner = object;
	MissionRecordData * data = record->data;
	object->home = data->position;
	object->position = data->position;
	object->angles.y = data->targetAngles.x;
	object->walker = machine;
	object->callback = PlayAkumuSound;
}

// Address: 0x00216664
int g_sequenceStates[5] = { 4, 7, 7, 4, 0xb };

// Address: 0x00216678
int g_sequenceTimers[5] = { 0x4b0, 0, 0, 0x12c, 0 };

// Address: 0x0021668C
int g_sequenceAnimations[5] = { 1, 3, 3, 1, 7 };

// Address: 0x002166A0
D3DVECTOR g_clothPoint2 = { -0.002f, 2.026f, -0.0081f };

// Address: 0x002166AC
D3DVECTOR g_clothPoint1 = { -0.002f, 0.3996f, -0.6527f };
