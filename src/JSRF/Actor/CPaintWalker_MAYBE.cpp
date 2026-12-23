/* CPaintWalker_MAYBE: a CPointWalker like CBouncingWalker, with its own file (FileGet type 5, entry 2), parameters
and boxes */

#include <string.h>
#include <math.h>
#include "CPaintWalker_MAYBE.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000E7EC0
// Plays the sound for ids 0x1B-0x22, returns -1 for any other
int __cdecl RequestWalkerSound(int id, D3DVECTOR * position) {
	int sound = g_missionGeometry->GetSoundGroup(2);
	UINT kind;
	switch (id) {
	case 0x1B:
		kind = 0;
		break;
	case 0x1C:
		kind = 1;
		break;
	case 0x1D:
		kind = 2;
		break;
	case 0x1E:
		kind = 3;
		break;
	case 0x1F:
		kind = 4;
		break;
	case 0x20:
		kind = 5;
		break;
	case 0x21:
		kind = 6;
		break;
	case 0x22:
		kind = 7;
		break;
	default:
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, kind, position);
}

// Address: 0x00218ED0
static TagMarkSource g_walkerMark = {
	{ {
		{ -39.370567f, -40.0f, -54.240005f },
		{ 39.370567f, -40.0f, -54.240005f },
		{ 39.370567f, -40.0f, 54.240005f },
		{ -39.370567f, -40.0f, 54.240005f },
		{ 39.370567f, -40.0f, -54.240005f },
		{ -39.370567f, 50.0f, -54.240005f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.0f, 0.0f },
	{ 0.0f, 13.0f, 0.0f }
};

// Address: 0x00218F78
static TagData g_walkerTag = {
	{ {
		{ -39.370567f, -40.0f, -54.240005f },
		{ 39.370567f, -40.0f, -54.240005f },
		{ 39.370567f, -40.0f, 54.240005f },
		{ -39.370567f, -40.0f, 54.240005f },
		{ 39.370567f, -40.0f, -54.240005f },
		{ -39.370567f, 50.0f, -54.240005f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.0f, 0.0f },
	{ { &g_walkerMark }, 1 },
	eTAGTYPE_SS, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00219030
// Same values as CBouncingWalker's g_bouncingParams
static WalkerParams g_walkerParams = {
	0.055555556f, 2.3148148f, 0.027777778f, 100.0f, 300.0f, 700.0f, 10.0f, 0x222, 1.3333334f, 0x10, 100.0f, 0
};

// Address: 0x00219060
static ColliderSpherePart g_walkerSphereParts[3] = {
	{ { -8.0f, 3.0f, -15.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 2 },
	{ { 0.0f, 3.0f, -15.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 2 },
	{ { 8.0f, 3.0f, -15.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 4, 2 }
};
// Address: 0x002190CC
static ColliderSphere g_walkerSphere = { g_walkerSphereParts, 3, { 0.0f, 3.0f, -15.0f, 11.0f } };

// Address: 0x002190E4
// Corners of the boxes tested against the stage, above (0x002190E4) and below (0x00219114) the object
static D3DVECTOR g_walkerTopCorners[4] = {
	{ -4.0f, 7.0f, -15.0f },
	{ 4.0f, 7.0f, -15.0f },
	{ -4.0f, 7.0f, 15.0f },
	{ 4.0f, 7.0f, 15.0f }
};
// Address: 0x00219114
static D3DVECTOR g_walkerBottomCorners[4] = {
	{ -4.0f, 0.0f, -15.0f },
	{ 4.0f, 0.0f, -15.0f },
	{ -4.0f, 0.0f, 15.0f },
	{ 4.0f, 0.0f, 15.0f }
};

extern PointWalkerState g_paintWalkerStates[];

// Address: 0x000E7F50
CPaintWalker_MAYBE::CPaintWalker_MAYBE(CFlock * owner) {
	BouncingWalkerFile * file = (BouncingWalkerFile *)FileGet(eFILETYPE_ENEMY, 2, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->models[0]->stage1Key = 0x299D7657;
	this->models[3]->stage1Key = 0x299D7657;
	this->state = 0;
	this->frame = 0;
	this->position4 = this->models[0]->secondMesh->sphere;
	this->idleFrame_MAYBE = (float)floor(g_missionPlayer->random->get() * (int)this->animations[4]->frames);
	this->states = g_paintWalkerStates;
	this->pose = NewAnimation(this->animations[0], 1);
	this->collider = g_collisionManager.createColliderSphere(&g_walkerSphere);
	this->shape = &g_walkerSphere;
	for (int i = 0; i < 4; i++) {
		memset(&this->queries[i], 0, sizeof(this->queries[i]));
		this->queries[i].mask = 0x43F;
	}
	this->body.mask1 = 0x10;
	this->body.mask2 = 1;
	this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	this->entry.collision = this->collision;
	if (owner->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_walkerTag, -1, -1, TRUE, 0.1f, 1, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, FALSE);
		}
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->tagFraction = 0.0f;
	this->tagGlowTo_MAYBE = 0.0f;
}

// Address: 0x000E8170
CPaintWalker_MAYBE::~CPaintWalker_MAYBE() {
	for (int i = 0; i < 4; i++) {
		this->owner->StopSoundHandle(&this->cornerSounds[i]);
		if (this->cornerEffects[i] != 0) {
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->DeleteEffect(this->cornerEffects[i]);
			}
		}
	}
	this->owner->StopSoundHandle(&this->sound);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->collision != NULL) {
		g_collisionManager.RemoveNode(this->collision);
	}
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
	operator_delete_wrapper(this->pose);
}

// Address: 0x000E8280
// Slot 2: draws the model and its tag (pass 3), the effect model (13) and the extra model (15 and 16), or takes the
// model's view-space position (pass 2)
void CPaintWalker_MAYBE::Draw(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 3: {
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		EnemyModel * model;
		if (!(this->owner->flags & 0x1000000)) {
			model = (EnemyModel *)this->models[0];
		} else {
			model = (EnemyModel *)this->models[3];
		}
		if (this->pointHeld != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->pointHeld = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		PointWalkParams * params = this->params;
		this->fade = g_missionGeometry->GetVisibility(model, &this->position4, params->showDistance, params->fadeDistance, params->goneDistance);
		this->owner->flags &= ~0x400000;
		BOOL shown = this->fade == 1 || this->fade == 2;
		if (shown) {
			model->flags |= 0x10;
		} else if (this->fade == 3) {
			model->flags &= ~0x10;
		} else {
			this->owner->flags |= 0x400000;
			return;
		}
		g_missionGeometry->DrawTagProgress(this->tag);
		model->tagGlowFrom_MAYBE = this->tagFraction;
		model->tagGlowTo_MAYBE = this->tagGlowTo_MAYBE;
		model->Draw(this->pose, 0.0f);
		return;
	}
	case 2:
		TransformVertex(&this->position4.x, &this->models[0]->secondMesh->sphere.x);
		this->owner->m_fZ = this->position4.z;
		return;
	case 0xD:
		if (this->fade != 0 && !(this->owner->flags & 0x1000000)) {
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[0]->Animate(this->pose, 0.0f);
			this->models[0]->LoadMeshMatrix(4);
			this->models[2]->Draw(this->animations[4], this->idleFrame_MAYBE);
		}
		return;
	case 0xF:
	case 0x10:
		if (this->fade == 1 || this->fade == 2) {
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[1]->Draw(0, 0);
		}
		return;
	}
}

// Address: 0x000E8500
// Slot 3: like slot 2 without the tag. Its passes 17 and 18 are slot 2's 15 and 16.
void CPaintWalker_MAYBE::DrawEvent_MAYBE(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 3: {
		EnemyModel * model = (EnemyModel *)this->models[0];
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		PointWalkParams * params = this->params;
		this->fade = g_missionGeometry->GetVisibility(model, &this->position4, params->showDistance, params->fadeDistance, params->goneDistance);
		BOOL shown = this->fade == 1 || this->fade == 2;
		if (shown) {
			model->flags |= 0x10;
		} else if (this->fade == 3) {
			model->flags &= ~0x10;
		} else {
			return;
		}
		model->tagGlowFrom_MAYBE = this->tagFraction;
		model->tagGlowTo_MAYBE = this->tagGlowTo_MAYBE;
		model->Draw(0, 0);
		return;
	}
	case 2:
		TransformVertex(&this->position4.x, &this->models[0]->secondMesh->sphere.x);
		this->owner->m_fZ = this->position4.z;
		return;
	case 0xD:
		if (this->fade != 0) {
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[0]->Animate(0, 0);
			this->models[0]->LoadMeshMatrix(4);
			this->models[2]->Draw(this->animations[4], this->idleFrame_MAYBE);
		}
		return;
	case 0x11:
	case 0x12:
		if (this->fade == 1 || this->fade == 2) {
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[1]->Draw(0, 0);
		}
		return;
	}
}

// Address: 0x000E86F0
// Stands still on its first point and clears the sounds
void CPaintWalker_MAYBE::State0() {
	CPointWalker::State0();
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->cornerFalls[0] = this->cornerFalls[1] = this->cornerFalls[2] = this->cornerFalls[3] = this->owner->verticalSpeed = -0.01f;
	this->moveBlend = this->turnBlend = 1.0f;
	this->turn = 0;
	this->sound = -1;
	for (int i = 0; i < 4; i++) {
		this->cornerEffects[i] = -1;
		this->cornerSounds[i] = -1;
	}
}

inline void CPaintWalker_MAYBE::State1() {
	if (!g_frame) return;
	if (!g_missionGeometry->IsSphereInView_MAYBE(&this->position4, this->params->goneDistance)) {
		this->owner->flags &= ~0x101;
		if (this->count <= 2) {
			this->state = 5;
		} else {
			this->state = 2;
			this->counter = 0;
			this->ChooseWalkDirection();
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, 1);
		}
	}
}

inline void CPaintWalker_MAYBE::State2() {
	CPointWalker::State2();
	if (this->owner->IsPlayerInRegion()) {
		if (this->IsOnRoute(0)) {
			this->state = 3;
		}
	}
	if (!g_frame) return;
	if (this->owner->IsSoundHandlePlaying(this->sound)) {
		this->owner->PlaySoundAt(this->sound, &this->owner->position);
	} else {
		this->sound = this->owner->RunCallback(0x1E, &this->owner->position);
	}
}

// Address: 0x000E8770
// Slides along its direction for 120 frames on the owner's push, which drops by a ninth each frame, then goes to
// state 2
void CPaintWalker_MAYBE::SlideAway() {
	if (g_frame) ++this->counter;
	if (this->counter < 120) {
		CFlock * owner = this->owner;
		if (owner->speed > 0.0f) {
			this->position.x += this->direction.x * owner->speed * g_step;
			this->position.z += this->direction.z * owner->speed * g_step;
			owner->speed -= 0.11111111f * g_step;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
	} else {
		this->state = 2;
	}
}

// Address: 0x000E87E0
// Blows up when the player is near (ninth state)
void CPaintWalker_MAYBE::BlowUp() {
	if (this->owner->playerDistance < 30.0f) {
		MakeMissionObject(NULL, &this->owner->position, 1);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x37, &this->owner->position, NULL);
		}
		this->counter = 0;
		this->state = 9;
		PushMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		SpawnFadingModel(5);
		PopMatrix();
		this->owner->RunCallback(0x22, &this->owner->position);
	}
}

// Done
void CPaintWalker_MAYBE::State9() {
	CFlock * owner = this->owner;
	if (owner != NULL) {
		owner->SetDelete(owner);
		owner->SetDeleteChild(owner->m_lpChild);
	}
}

// Address: 0x000E88A0
// Queues the four boxes below the object (cleared while it stands still) and, unless it's a shell, the sphere and the
// collision object
void CPaintWalker_MAYBE::QueueCollision() {
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f && !(this->owner->flags & 0x1000000)) {
		for (int i = 0; i < 4; i++) {
			this->queries[i].results.objectResultCnt = 0;
			this->queries[i].results.stageResultCnt = 0;
		}
	} else {
		for (UINT i = 0; i < 4; i++) {
			TransformVertex(&this->bounds[i].x, &g_walkerTopCorners[i].x);
			TransformVertex(&this->bounds[4 + i].x, &g_walkerBottomCorners[i].x);
			g_collisionManager.makeAABB(&this->queries[i].bounds, &this->bounds[i], 1, 7.0f);
			g_collisionManager.addQuery(&this->queries[i], this->owner->m_ActID);
		}
	}
	if (!(this->owner->flags & 0x1000000)) {
		g_collisionManager.setupSphereCollider(this->collider, this->shape);
		this->body.collider = this->collider;
		g_collisionManager.addColliderSphereQuery(&this->body);
		g_collisionManager.PoseObject(this->collision);
		g_collisionManager.registerObjectCollisions(&this->entry);
	}
}

// Copies a corner, raised by its fall speed
inline void RaisedCopy(D3DVECTOR * dst, D3DVECTOR * src, float dy) {
	*dst = *src;
	dst->y += dy;
}

// Address: 0x000E89C0
// Slot 9: CBouncingWalker::SettleOnFloor without the object's fall. Settles the four corners on the floor (each
// airborne corner has its own fall speed at 0xA8), plays their touch effects, levels the pairs, pushes the object out
// along the longest contact normal and turns it to the slope.
void CPaintWalker_MAYBE::SettleCorners() {
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f && !(this->owner->flags & 0x1000000)) {
		return;
	}
	UINT n = 0;
	D3DVECTOR feet[4];
	BOOL grounded[4];
	D3DVECTOR normals[4];
	for (UINT i = 0; i < 4; i++) {
		grounded[i] = FALSE;
		if (this->queries[i].results.stageResultCnt > 0 || this->queries[i].results.objectResultCnt > 0) {
			SegmentHits hits;
			if (g_collisionManager.TraceSphere(&this->queries[i].results, &this->bounds[i], 7.0f, &hits, 0xFFFF, -1)) {
				void * found;
				BOOL second = this->FindHitWithFlags(&hits, &found, 0x413);
				if (found != NULL) {
					float height;
					if (!second) {
						SegmentStageHit * stage = (SegmentStageHit *)found;
						vSum(&feet[i], &this->bounds[4 + i], &stage->offset);
						height = stage->offset.y;
					} else {
						SegmentObjectHit * object = (SegmentObjectHit *)found;
						vSum(&feet[i], &this->bounds[4 + i], &object->tri.offset);
						height = object->tri.offset.y;
					}
					grounded[i] = TRUE;
					if (height >= 0.0f) {
						this->cornerFalls[i] = height;
					} else {
						this->cornerFalls[i] = 0.0f;
					}
					if (this->cornerFalls[i] > this->params->fallStep) {
						this->cornerFalls[i] = this->params->fallStep;
					}
				}
				second = g_missionGeometry->NearestContactOffset(&normals[n], &hits, &found, 0x2C);
				if (found != NULL) {
					D3DVECTOR * at;
					if (!second) {
						at = &((SegmentStageHit *)found)->point;
					} else {
						at = &((SegmentObjectHit *)found)->tri.point;
					}
					if (this->cornerEffects[i] >= 0) {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL && at != NULL) {
							effects->SetDirection(this->cornerEffects[i], at);
						}
					} else {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL) {
							this->cornerEffects[i] = effects->CreateEffect(0x35, at, NULL);
						}
					}
					if (!g_frame) {
						// the corner's sound updates once a frame
					} else if (this->owner->IsSoundHandlePlaying(this->cornerSounds[i])) {
						this->owner->PlaySoundAt(this->cornerSounds[i], at);
					} else {
						this->cornerSounds[i] = this->owner->RunCallback(0x1F, at);
					}
					n++;
				} else {
					if (this->cornerEffects[i] >= 0) {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL) {
							effects->DeleteEffect(this->cornerEffects[i]);
						}
						this->cornerEffects[i] = 0;
					}
					this->owner->StopSoundHandle(&this->cornerSounds[i]);
				}
			}
		}
		if (!grounded[i]) {
			D3DVECTOR * corner = &this->bounds[4 + i];
			RaisedCopy(&feet[i], corner, this->cornerFalls[i] * g_step);
			this->cornerFalls[i] = this->cornerFalls[i] - this->params->fallStep * g_step;
			if (this->cornerFalls[i] < -2.3148148f) {
				this->cornerFalls[i] = -2.3148148f;
			}
			if (this->cornerEffects[i] >= 0) {
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) {
					effects->DeleteEffect(this->cornerEffects[i]);
				}
				this->cornerEffects[i] = 0;
			}
			this->owner->StopSoundHandle(&this->cornerSounds[i]);
		}
	}
	if (grounded[2] && grounded[3]) {
		float tilt = feet[2].y - feet[3].y;
		if (grounded[0]) {
			if (grounded[1] && tilt >= 0.0f) {
				feet[0].y = feet[1].y + tilt;
			} else {
				feet[1].y = feet[0].y - tilt;
			}
		} else if (grounded[1]) {
			feet[0].y = feet[1].y + tilt;
		} else {
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			tilt *= 0.5f;
			feet[0].y = tilt + middle;
			feet[1].y = middle - tilt;
		}
	} else if (grounded[0] && grounded[1]) {
		float tilt = feet[0].y - feet[1].y;
		if (grounded[2]) {
			feet[3].y = feet[2].y - tilt;
		} else if (grounded[3]) {
			feet[2].y = tilt + feet[3].y;
		} else {
			float middle = (feet[3].y + feet[2].y) * 0.5f;
			tilt *= 0.5f;
			feet[2].y = tilt + middle;
			feet[3].y = middle - tilt;
		}
	} else if (!grounded[2] && !grounded[3]) {
		if (!grounded[0] && !grounded[1]) {
			float half = feet[2].y - feet[3].y;
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			half *= 0.5f;
			feet[0].y = half + middle;
			feet[1].y = middle - half;
		} else {
			float half = feet[0].y - feet[1].y;
			float middle = (feet[3].y + feet[2].y) * 0.5f;
			half *= 0.5f;
			feet[2].y = half + middle;
			feet[3].y = middle - half;
		}
	} else {
		float tilt = feet[2].y - feet[3].y;
		if (grounded[0]) {
			feet[1].y = feet[0].y - tilt;
		} else if (grounded[1]) {
			feet[0].y = tilt + feet[1].y;
		} else {
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			tilt *= 0.5f;
			feet[0].y = tilt + middle;
			feet[1].y = middle - tilt;
		}
	}
	D3DVECTOR back;
	D3DVECTOR front;
	vSubScaleAdd(&back, &feet[2], &feet[3], 0.5f);
	vSubScaleAdd(&front, &feet[0], &feet[1], 0.5f);
	vSubScaleAdd(&this->position, &front, &back, 0.5f);
	vSub(&front, &back);
	if (n > 0) {
		float length = 0.0f;
		UINT longest = 0;
		for (UINT k = 0; k < n; k++) {
			float l = vNorm(&normals[k]);
			if (l > length) {
				length = l;
				longest = k;
			}
		}
		D3DVECTOR * push = &normals[longest];
		D3DVECTOR up;
		vNormalized(&up, push);
		for (UINT k = 0; k < n; k++) {
			if (k != longest) {
				D3DVECTOR other;
				vNormalized(&other, &normals[k]);
				float dot = vDot(&other, &up);
				float weight;
				if (dot > 0.0f) {
					weight = 1.0f - dot;
				} else {
					weight = 1.0f;
				}
				vAddProd(push, &normals[k], weight);
			}
		}
		vAdd(&this->position, push);
	}
	if (this->body.results != NULL && this->state != 4) {
		this->state = 4;
		this->counter = 0;
	}
	vDiff(&this->direction, &this->position, &this->owner->position);
	// fall per frame
	this->owner->verticalSpeed = (this->position.y - this->owner->position.y) / g_step;
	if (this->owner->verticalSpeed > 0.0f) {
		this->owner->verticalSpeed = 0.0f;
	}
	if (this->owner->verticalSpeed < -2.3148148f) {
		this->owner->verticalSpeed = -2.3148148f;
	}
	this->owner->position = this->position;
	g_missionGeometry->TurnTowards(&this->owner->angles.x, &front, TickWhole(TickRest(this, 120), (float)this->params->maxTurn));
	D3DVECTOR axis;
	vDiff(&axis, &feet[2], &feet[3]);
	PushIdentityMatrix();
	RotateX(-this->owner->angles.x);
	RotateY(-this->owner->angles.y);
	TransformNormal(&axis.x, &axis.x);
	PopMatrix();
	this->owner->angles.z = -ATan(axis.y, axis.x);
}

// Address: 0x000E90A0
// Turns toward the player and walks at them
void CPaintWalker_MAYBE::WalkToPlayer() {
	float distance;
	D3DVECTOR toPlayer;
	toPlayer.x = g_missionPlayer->playerPosition.x - this->position.x;
	toPlayer.y = 0.0f;
	toPlayer.z = g_missionPlayer->playerPosition.z - this->position.z;
	distance = FSqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
	if (!(this->owner->flags & 0x80)) {
		this->AdjustSpeed(1.7592592f);
	}
	this->TurnTowardPoint(&this->owner->angles.x, distance, &toPlayer.x);
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->direction.x);
	this->position.x = this->direction.x * this->owner->speed * g_step + this->position.x;
	this->position.z = this->direction.z * this->owner->speed * g_step + this->position.z;
}

// Like CBouncingWalker::IsOnRoute
BOOL CPaintWalker_MAYBE::IsOnRoute(BOOL updateIndex) {
	UINT nearest = 0;
	D3DVECTOR * player = &g_missionPlayer->playerPosition;
	float best = vDistSquared(&this->points->position, player);
	UINT i;
	for (i = 1; i < this->count; i++) {
		float distance = vDistSquared(&this->points[i].position, player);
		if (distance < best) {
			best = distance;
			nearest = i;
		}
	}
	float reach = this->params->routeDistance;
	if (best < reach * reach) {
		return TRUE;
	}
	int before;
	D3DVECTOR hit;
	D3DVECTOR direction;
	if (nearest > 0) {
		before = i - 1;
	} else {
		before = this->count - 1;
	}
	SegmentRecord segment;
	MakeSegment((float *)&segment, (float *)&this->points[nearest].position, (float *)&this->points[before].position);
	if (this->params->routeDistance > DistanceToLine((float *)&hit, (float *)player, (float *)&segment) &&
		IsPointBetween((float *)&segment, (float *)&hit)) {
		return TRUE;
	}
	float dot;
	if (updateIndex) {
		vNormalized(&direction, &this->direction);
		dot = vDot(&direction, &segment.direction);
	}
	UINT after = nearest < this->count - 1 ? nearest + 1 : 0;
	MakeSegment((float *)&segment, (float *)&this->points[nearest].position, (float *)&this->points[after].position);
	if (this->params->routeDistance > DistanceToLine((float *)&hit, (float *)player, (float *)&segment) &&
		IsPointBetween((float *)&segment, (float *)&hit)) {
		return TRUE;
	}
	if (updateIndex) {
		float along = vDot(&direction, &segment.direction);
		float limit = FAbs(dot);
		if (FAbs(along) <= limit) {
			this->index = nearest;
		} else {
			this->index = after;
		}
	}
	return FALSE;
}

// Address: 0x000E9150
void __cdecl MakePaintWalker_MAYBE(CFlock * object, MissionRecord * record) {
	CPaintWalker_MAYBE * machine = new CPaintWalker_MAYBE(object);
	machine->owner = object;
	machine->params = &g_walkerParams.walk;
	machine->count = record->count;
	machine->points = (WalkPoint *)record->data;
	object->walker = machine;
	object->first = NULL;
	object->m_ActFlag = (eACTFLAG)0x5010;
	object->callback = RequestWalkerSound;
}

// Address: 0x00219144
PointWalkerState g_paintWalkerStates[10] = {
	&CPointWalker::State0,
	&CPointWalker::State1,
	&CPointWalker::State2,
	(PointWalkerState)&CPaintWalker_MAYBE::ChasePlayer,
	(PointWalkerState)&CPaintWalker_MAYBE::SlideAway,
	&CPointWalker::Nop0Arg,
	(PointWalkerState)&CBouncingWalker::State6,
	(PointWalkerState)&CBouncingWalker::State7,
	(PointWalkerState)&CPaintWalker_MAYBE::BlowUp,
	(PointWalkerState)&CPaintWalker_MAYBE::State9
};
