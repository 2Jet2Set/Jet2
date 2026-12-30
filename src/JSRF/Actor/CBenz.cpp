/* CBenz: walks a list of points and bounces off the stage */

#include <string.h>
#include "CBenz.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

extern PointWalkerState g_benzStates[];
extern ColliderSphere g_benzCollider;
extern TagData g_benzTag;
extern D3DVECTOR g_benzBoxTops[4];
extern D3DVECTOR g_benzFeet[4];
extern CarWalkParams g_benzParams;
// Address: 0x000D62C0
// Plays the sound for ids 0x1B-0x22, returns -1 for any other
int __cdecl PlayBenzSound(int id, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(eENEMY_BENZ);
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
	case eENEMYSOUND_CARENGINE:
		kind = 8;
		break;
	case eENEMYSOUND_CARSCRAPES:
		kind = 4;
		break;
	case eENEMYSOUND_CARSTOPS:
		kind = 5;
		break;
	case eENEMYSOUND_CARWRECK:
		kind = 6;
		break;
	case eENEMYSOUND_CARBLOWUP:
		kind = 7;
		break;
	default:
		return -1;
	}
	return g_missionPlayer->RequestSound(group, kind, position);
}

// Address: 0x000D6350
CBenz::CBenz(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_BENZ, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->models[0]->stage1Key = 0x299D7657;
	this->models[2]->stage1Key = 0x299D7657;
	this->state = STATE_PLACE_AT_START;
	this->walkFrame = 0.0f;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->states = g_benzStates;
	this->pose = NewAnimation(this->animations[0], 1);
	this->collider = g_collisionManager.createColliderSphere(&g_benzCollider);
	this->shape = &g_benzCollider;
	for (int i = 0; i < 4; i++) {
		memset(&this->queries[i], 0, sizeof(this->queries[i]));
		this->queries[i].mask = eSURFACEMASK_ENEMYFLOORS | eSURFACE_WALL | eSURFACE_WALLRIDE;
	}
	this->body.mask1 = 1 << eCOLLIDERTYPE_SLAM;
	this->body.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	this->entry.collision = this->collision;
	if (owner->flags & eOBJECTFLAG_TAGGABLE) {
		this->tag = g_lpTagManager.AddTag(&g_benzTag, -1, -1, TRUE, 0.2f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, FALSE);
		}
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
}

// Address: 0x000D6530
CBenz::~CBenz() {
	for (int i = 0; i < 4; i++) {
		this->owner->StopSoundHandle(&this->sounds[i]);
		if (this->cornerEffects[i] != 0) {
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				effects->DeleteEffect(this->cornerEffects[i]);
			}
		}
	}
	this->owner->StopSoundHandle(&this->handle);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->collision != NULL) {
		g_collisionManager.RemoveObject(this->collision);
	}
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
	FreeAnimation(this->pose);
}

// Address: 0x000D6640
// Slot 2: draws the model and its tag (pass 3) and the extra model (15 and 16), or takes the model's view-space
// position (pass 2)
void CBenz::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_SORTED1: {
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		CLayeredModel * model;
		if (!(this->owner->flags & FLAG_WRECK)) {
			model = (CLayeredModel *)this->models[0];
		} else {
			model = (CLayeredModel *)this->models[2];
		}
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		this->owner->flags &= ~FLAG_OUT_OF_VIEW;
		if (this->visibility == eVISIBILITY_HIDDEN) {
			this->owner->flags |= FLAG_OUT_OF_VIEW;
			return;
		}
		g_missionGeometry->DrawTagMarker(this->tag);
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->stage1VOffset = this->light;
		model->Draw(this->pose, 0.0f);
		return;
	}
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		return;
	case eDRAWPHASE_SHADOWINCR1:
	case eDRAWPHASE_SHADOWDECR1:
		if (this->visibility != eVISIBILITY_NEAR && this->visibility != eVISIBILITY_MIDDLE) {
			return;
		}
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		TranslateY(-2.0f);
		this->models[1]->Draw(0, 0);
		return;
	}
}

// Address: 0x000D6830
// Slot 3: like slot 2 without the tag
void CBenz::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_SORTED1: {
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		if (this->visibility != eVISIBILITY_HIDDEN) {
			model->layerAlpha[0] = this->tagFraction;
			model->layerV[0] = this->tagOffset;
			model->stage1VOffset = this->light;
			model->Draw(0, 0);
			return;
		}
		break;
	}
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR1:
	case eDRAWPHASE_SHADOWDECR1:
		if (this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE) {
			RotateY(this->owner->angles.y + 0x8000);
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[1]->Draw(0, 0);
		}
		break;
	}
}

// Address: 0x000D6980
// Stands still on its first point and clears the sounds
void CBenz::PlaceAtStart() {
	CPointWalker::PlaceAtStart();
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->footFallSpeed[0] = this->footFallSpeed[1] = this->footFallSpeed[2] = this->footFallSpeed[3] = this->owner->verticalSpeed = -0.01f;
	this->accelFrame = this->turnFrame = 1.0f;
	this->lastYaw = 0;
	this->handle = -1;
	for (int i = 0; i < 4; i++) {
		this->cornerEffects[i] = -1;
		this->sounds[i] = -1;
	}
}

// Address: 0x000D6A00
void CBenz::WaitForPlayer() {
	if (!g_frame) return;
	if (!g_missionGeometry->IsSphereInView(&this->viewSphere, this->params->goneDistance)) {
		this->owner->flags &= ~(eOBJECTFLAG_HIDDEN | eOBJECTFLAG_WAITS);
		if (this->count <= 2) {
			this->state = 5;
		} else {
			this->state = STATE_PATROL;
			this->counter = 0;
			this->ChooseWalkDirection();
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, 1);
		}
	}
}

// Address: 0x000D6A70
// Slides on for a while, slower every frame
void CBenz::SlideAway() {
	if (g_frame) this->counter++;
	if (this->counter < 0x78) {
		if (this->owner->speed > 0.0f) {
			this->position.x += this->direction.x * this->owner->speed * g_step;
			this->position.z += this->direction.z * this->owner->speed * g_step;
			this->owner->speed -= 0.083333336f * g_step;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
	} else {
		this->state = STATE_PATROL;
	}
}

// Address: 0x000D6AE0
void CBenz::StopTagged() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_BENZSTOP, &this->owner->position, NULL);
	}
	this->state = STATE_BECOME_WRECK;
	this->counter = 0;
	this->owner->speed = 0;
	this->owner->StopSoundHandle(&this->handle);
	this->owner->PlayEventSound(eENEMYSOUND_CARSTOPS, &this->owner->position);
	g_missionGeometry->ShowDefeatedCount();
}

// Address: 0x000D6B50
void CBenz::BecomeWreck() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > 10) {
		this->state = STATE_BLOW_UP;
		this->owner->flags |= FLAG_WRECK;
		this->owner->flags |= eOBJECTFLAG_OVER;
		this->owner->PlayEventSound(eENEMYSOUND_CARWRECK, &this->owner->position);
	}
}

// Address: 0x000D6B90
void CBenz::BlowUp() {
	if (this->owner->playerDistance < 30.0f) {
		MakeExplosion(NULL, &this->owner->position, eEXPLOSION_SMALL);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_BENZEXPLOSION, &this->owner->position, NULL);
		}
		this->counter = 0;
		this->state = STATE_REMOVE;
		PushMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		SpawnFadingModel(eFADINGMODEL_BENZ);
		PopMatrix();
		this->owner->PlayEventSound(eENEMYSOUND_CARBLOWUP, &this->owner->position);
	}
}

// Address: 0x000D6C50
// Done
void CBenz::Remove() {
	CMissionObject * owner = this->owner;
	if (owner != NULL) {
		owner->SetDelete(owner);
		owner->SetDeleteChild(owner->m_lpChild);
	}
}

// Address: 0x000D6C70
// Queues the four boxes below the object (cleared while it stands still) and, unless it's a shell, the sphere and the
// collision object
void CBenz::QueueFootQueries() {
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f) {
		for (int i = 0; i < 4; i++) {
			this->queries[i].results.objectResultCnt = 0;
			this->queries[i].results.stageResultCnt = 0;
		}
	} else {
		for (UINT i = 0; i < 4; i++) {
			TransformVertex(&this->bounds[i], &g_benzBoxTops[i]);
			TransformVertex(&this->bounds[4 + i], &g_benzFeet[i]);
			g_collisionManager.makeAABB(&this->queries[i].bounds, &this->bounds[i], 1, 5.0f);
			g_collisionManager.addQuery(&this->queries[i], this->owner->m_ActID);
		}
	}
	if (!(this->owner->flags & FLAG_WRECK)) {
		g_collisionManager.TransformSphereCollider(this->collider, this->shape);
		this->body.collider = this->collider;
		g_collisionManager.addColliderSphereQuery(&this->body);
		g_collisionManager.PoseObject(this->collision);
		g_collisionManager.registerObjectCollisions(&this->entry);
	}
}

// Address: 0x000D6D80
// Settles the four corners on the floor found by QueueFootQueries (each airborne corner has its own fall speed at
// 0xA8) and plays the effect and sound of a corner that touches. Then levels the corner pairs, pushes the object out
// along the longest contact normal and turns it to the slope.
void CBenz::SettleOnFloor() {
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f && !(this->owner->flags & FLAG_WRECK)) {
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
			if (g_collisionManager.TraceSphere(&this->queries[i].results, &this->bounds[i], 5.0f, &hits, eSURFACEMASK_ALL, -1)) {
				void * found;
				BOOL second = this->FindHitWithFlags(&hits, &found, eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_SLIDE | eSURFACE_ENEMYFLOOR);
				if (found != NULL) {
					float height;
					if (!second) {
						SegmentStageHit * stage = (SegmentStageHit *)found;
						vSum(&feet[i], &this->bounds[4 + i], &stage->offset);
						height = stage->offset.y;
					} else {
						SegmentObjectHit * object = (SegmentObjectHit *)found;
						vSum(&feet[i], &this->bounds[4 + i], &object->offset);
						height = object->offset.y;
					}
					grounded[i] = TRUE;
					if (height >= 0.0f) {
						this->footFallSpeed[i] = height;
					} else {
						this->footFallSpeed[i] = 0.0f;
					}
					if (this->footFallSpeed[i] > this->params->fallStep) {
						this->footFallSpeed[i] = this->params->fallStep;
					}
				}
				second = g_missionGeometry->NearestContactOffset(&normals[n], &hits, &found, eSURFACE_WALL | eSURFACE_STEP | eSURFACE_WALLRIDE);
				if (found != NULL) {
					D3DVECTOR * at;
					if (!second) {
						at = &((SegmentStageHit *)found)->point;
					} else {
						at = &((SegmentObjectHit *)found)->point;
					}
					if (this->cornerEffects[i] >= 0) {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL && at != NULL) {
							effects->SetPosition(this->cornerEffects[i], at);
						}
					} else {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL) {
							this->cornerEffects[i] = effects->CreateEffect(eEFFECT_CARSCRAPE, at, NULL);
						}
					}
					if (!g_frame) {
						// the corner's sound updates once a frame
					} else if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
						this->owner->MoveSoundHandle(this->sounds[i], at);
					} else {
						this->sounds[i] = this->owner->PlayEventSound(eENEMYSOUND_CARSCRAPES, at);
					}
					n++;
				} else {
					if (this->cornerEffects[i] >= 0) {
						CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
						if (effects != NULL) {
							effects->DeleteEffect(this->cornerEffects[i]);
						}
						// a defect: 0 passes the tests above but is no effect, so a corner never gets a second one
						this->cornerEffects[i] = 0;
					}
					this->owner->StopSoundHandle(&this->sounds[i]);
				}
			}
		}
		if (!grounded[i]) {
			feet[i] = this->bounds[4 + i];
			feet[i].y = feet[i].y + this->footFallSpeed[i] * g_step;
			this->footFallSpeed[i] = this->footFallSpeed[i] - this->params->fallStep * g_step;
			if (this->footFallSpeed[i] < -2.3148148f) {
				this->footFallSpeed[i] = -2.3148148f;
			}
			if (this->cornerEffects[i] >= 0) {
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) {
					effects->DeleteEffect(this->cornerEffects[i]);
				}
				this->cornerEffects[i] = 0;
			}
			this->owner->StopSoundHandle(&this->sounds[i]);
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
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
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
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
	} else if (!grounded[2] && !grounded[3]) {
		if (!grounded[0] && !grounded[1]) {
			// half before middle here and below: it decides the order of the loads
			float half = feet[2].y - feet[3].y;
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			half *= 0.5f;
			feet[0].y = half + middle;
			feet[1].y = middle - half;
			CMissionObject * owner = this->owner;
			if (owner->flags & eOBJECTFLAG_INAIR) {
				if (this->fallStartY - feet[0].y > 50.0f) {
					owner->flags |= eOBJECTFLAG_BEATEN;
					this->owner->CountDefeated(1);
					g_missionGeometry->ShowDefeatedCount();
					owner = this->owner;
					if (owner != NULL) {
						owner->SetDelete(owner);
						owner->SetDeleteChild(owner->m_lpChild);
					}
				}
			} else {
				owner->flags |= eOBJECTFLAG_INAIR;
				this->fallStartY = feet[0].y;
			}
		} else {
			float half = feet[0].y - feet[1].y;
			float middle = (feet[3].y + feet[2].y) * 0.5f;
			half *= 0.5f;
			feet[2].y = half + middle;
			feet[3].y = middle - half;
			this->owner->flags &= ~eOBJECTFLAG_INAIR;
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
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
	}
	D3DVECTOR back;
	D3DVECTOR front;
	vLerp(&back, &feet[2], &feet[3], 0.5f);
	vLerp(&front, &feet[0], &feet[1], 0.5f);
	vLerp(&this->position, &front, &back, 0.5f);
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
	if (this->body.results != NULL && this->state != STATE_SLIDE_AWAY) {
		this->state = STATE_SLIDE_AWAY;
		this->counter = 0;
	}
	D3DVECTOR * direction = &this->direction;
	vDiff(direction, &this->position, &this->owner->position);
	if (vNormalizedEx(direction, direction) <= 0.0f) {
		memset(direction, 0, sizeof(*direction));
	}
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
	TransformNormal(&axis, &axis);
	PopMatrix();
	this->owner->angles.z = -ATan(axis.y, axis.x);
}

// Turns toward the player and walks at them
void CBenz::WalkToPlayer() {
	float distance;
	D3DVECTOR toPlayer;
	toPlayer.x = g_missionPlayer->playerPosition.x - this->position.x;
	toPlayer.y = 0.0f;
	toPlayer.z = g_missionPlayer->playerPosition.z - this->position.z;
	distance = FSqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
	if (!(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->AdjustSpeed(1.7592592f);
	}
	this->TurnTowardPoint(&this->owner->angles.x, distance, &toPlayer);
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->direction);
	this->position.x = this->direction.x * this->owner->speed * g_step + this->position.x;
	this->position.z = this->direction.z * this->owner->speed * g_step + this->position.z;
}

// Address: 0x000D7540
// Whether the player is within reach of the route segments around the point nearest to them. If not and updateIndex
// is set, picks the next index from the segment that lines up best with its direction.
//
// Original bug, kept: `before` should be nearest - 1, but i - 1 is always the last point.
BOOL CBenz::IsPlayerNearRoute(BOOL updateIndex) {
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
		before = i - 1;   // a defect: nearest - 1 was meant; i is count here, so this is always the last point
	} else {
		before = this->count - 1;
	}
	CollisionSegment segment;
	MakeSegment(&segment, &this->points[nearest].position, &this->points[before].position);
	if (this->params->routeDistance > DistanceToLine(&hit, player, &segment) &&
		IsPointBetween(&segment, &hit)) {
		return TRUE;
	}
	float dot;
	if (updateIndex) {
		vNormalized(&direction, &this->direction);
		dot = vDot(&direction, &segment.direction);
	}
	UINT after = nearest < this->count - 1 ? nearest + 1 : 0;
	MakeSegment(&segment, &this->points[nearest].position, &this->points[after].position);
	if (this->params->routeDistance > DistanceToLine(&hit, player, &segment) &&
		IsPointBetween(&segment, &hit)) {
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

// Address: 0x000D7720
void __cdecl MakeBenz(CMissionObject * object, MissionRecord * record) {
	CBenz * machine = new CBenz(object);
	machine->owner = object;
	machine->params = &g_benzParams.walk;
	machine->count = record->count;
	machine->points = (WalkPoint *)record->data;
	object->walker = machine;
	object->firstMember = NULL;
	object->m_ActFlag = (eACTFLAG)(eACTFLAG_SORTED1 | eACTFLAG_SHADOW1);
	object->playEventSound = PlayBenzSound;
}

