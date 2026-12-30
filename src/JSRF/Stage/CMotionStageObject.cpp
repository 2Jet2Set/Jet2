/* CMotionStageObject: a stage object with a motion that slides or falls when hit */

#include "CMotionStageObject.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Flags from the draw list (drawn, visible), as of the last 60 Hz frame. Draws set bit 0, the frame's last Exec1
// moves it to bit 1 for the ticks between frames.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}

// Distance to move per tick, as a fraction of the speed, when friction slows it with TickApproach each tick. A
// frame's ticks add up to the distance of a 60 Hz frame.
static inline float TickGlide(float friction) {
	if (g_step == 1.0f || friction <= 0.0f || friction >= 1.0f) return g_step;
	float keep = 1.0f - TickApproach(friction);
	return (1.0f - friction) * (1.0f - keep) / (keep * friction);
}

void CMotionStageObject::Exec0Event() {
	this->Exec0Default();
}

void CMotionStageObject::Exec1Event() {
	this->Exec1Default();
}

// Address: 0x000B2F40
// Copies the placement and its record, and makes the model, its motions and the collision sphere. Deletes itself
// without a placement or model.
CMotionStageObject::CMotionStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	if (placement == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else {
		this->placement = *placement;
		UINT file = placement->id >> 10;
		if (file < 5) {
			this->fileIndex = file + 1;
		} else {
			this->fileIndex = 0;
		}
		UINT entry = placement->id - (file << 10);
		MotionStageRecord * table = (MotionStageRecord *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_RECORDS, eSTAGEOBJRECORDS_MOTION);
		this->data = table[entry];
		this->regionVisible = 0;
		this->visible = 1;
		this->model = NULL;
		this->motion = NULL;
		this->motions[0] = NULL;
		this->motions[1] = NULL;
		this->blend = NULL;
		this->collider.parts = NULL;
		this->regionHandle = -1;
		this->lightValue = 0.0f;
		this->frame = 0.0f;
		this->blendFrame = 0.0f;
		this->blendAmount = 0.0f;
		for (int i = 0; i < 3; i++) {
			this->angles[i] = 0;
			this->scale[i] = 1.0f;
		}
		this->position.x = 0.0f;
		this->position.y = 0.0f;
		this->position.z = 0.0f;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->state = STATE_SET_UP;
		this->stateFrames = 0;
		this->flags = 0;
		this->alpha = 0xFF;
		this->radius = 0.0f;
		this->soundHandle = -1;
		this->model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_MODEL, this->data.modelKey);
		if (this->model != NULL) {
			this->radius = this->model->meshes->sphere.radius;
			if (this->data.motionKey != -1) {
				this->motions[0] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_MOTION, this->data.motionKey);
				if (this->data.flags & RECORD_RANDOM_START) {
					float random = g_stageObjectRng.get();
					this->frame = (float)this->motions[0]->frames * random;
				}
				if (this->data.motionKey2 != -1) {
					this->motions[1] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_MOTION, this->data.motionKey2);
				}
				this->blend = NewAnimation(this->motions[0], 1);
				this->motion = this->motions[0];
			} else {
				this->flags |= FLAG_NO_MOTION;
			}
			this->collider.parts = new ColliderSpherePart;
			this->collider.parts->type = eCOLLIDERTYPE_OBJECT;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.radius = this->data.colliderRadius;
			this->collider.partCnt = 1;
			this->flags |= FLAG_DROPS;
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000B3200
CMotionStageObject::~CMotionStageObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->blend != NULL) {
		FreeAnimation(this->blend);
	}
}

// Address: 0x000B3270
// States: 0 sets the object up and continues as 1, 1 blends the motion in and queues the collision sphere once drawn
// and visible, 3 slides and slows down until at rest (4), 5 falls, 6 starts over
void CMotionStageObject::Exec0Default() {
	TICK_EVERY(this);
	float friction, glide;
	switch (this->state) {
	case STATE_SET_UP:
		this->state = STATE_REST;
		for (int j = 0; j < 3; j++) {
			this->angles[j] = this->placement.angles[j];
			this->scale[j] = this->placement.scale[j];
		}
		this->position.x = this->placement.position.x;
		this->position.y = this->placement.position.y;
		this->position.z = this->placement.position.z;
		this->previous.x = this->placement.position.x;
		this->previous.y = this->placement.position.y;
		this->previous.z = this->placement.position.z;
		this->lastPosition.x = this->placement.position.x;
		this->lastPosition.y = this->placement.position.y;
		this->lastPosition.z = this->placement.position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->alpha = 0xFF;
		this->stateFrames = 0;
		this->visibility = eMODELVISIBILITY_FULL;
		this->query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP;
		if (this->collider.parts != NULL) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			this->collider.parts->sphere.centre.x = this->previous.x;
			this->collider.parts->sphere.centre.y = this->previous.y;
			this->collider.parts->sphere.centre.z = this->previous.z;
			this->collider.parts->velocity = this->velocity;
			this->sphereQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY);
			this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_OBJECT;
			this->sphereQuery.collider = &this->collider;
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
		this->lightValue = g_stageRegions.GetLightValue(&this->position, this->regionHandle);
	case STATE_REST:
		if (Seen(this->regionVisible) && Seen(this->visible)) {
			if (!(this->flags & FLAG_NO_MOTION) && !(this->data.flags & RECORD_RANDOM_START)) {
				if (!(this->flags & FLAG_BLENDS) && this->frame != 0.0f) {
					this->flags |= FLAG_BLENDS;
					this->blendFrame = this->frame;
					this->frame = 0.0f;
					this->motion = this->blend;
					this->blendAmount = 0.0f;
				}
				if (this->flags & FLAG_BLENDS) {
					PoseTreeBlend(this->model->meshes, this->blend, 0, this->motions[1], this->blendFrame, this->motions[0], 0, this->blendAmount);
					this->blendAmount = this->blendAmount + 0.02f * g_step;
					if (this->blendAmount >= 1.0f) {
						this->motion = this->motions[0];
						this->flags &= ~FLAG_BLENDS;
					}
				}
			}
			g_collisionManager.SphereColliderBounds(&this->collider);
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		break;
	case 2:
		break;
	case STATE_RISE:
		// a frame's ticks lose the same speed and cover the same distance as one 60 Hz frame
		friction = TickApproach(this->data.friction);
		glide = TickGlide(this->data.friction);
		this->velocity.x = this->velocity.x - this->velocity.x * friction;
		this->velocity.y = this->velocity.y - this->velocity.y * friction;
		this->velocity.z = this->velocity.z - this->velocity.z * friction;
		this->position.x = this->velocity.x * glide + this->position.x;
		this->position.y = this->velocity.y * glide + this->position.y;
		this->position.z = this->velocity.z * glide + this->position.z;
		if (this->velocity.y < 0.01f) {
			this->velocity.x = 0.0f;
			this->velocity.y = 0.0f;
			this->velocity.z = 0.0f;
			this->state = STATE_BLEND;
			if (!(this->flags & FLAG_NO_MOTION)) {
				this->flags |= FLAG_FALLEN;
			}
		}
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
		g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
		this->query.mask = eSURFACEMASK_ALL;
		g_collisionManager.addQuery(&this->query, -1);
		this->collider.parts->sphere.centre.x = this->previous.x;
		this->collider.parts->sphere.centre.y = this->previous.y;
		this->collider.parts->sphere.centre.z = this->previous.z;
		this->collider.parts->velocity = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (g_frame) {
			this->stateFrames++;
		}
		this->frame = this->frame + g_step;
		if (this->frame > (float)this->motion->frames) {
			this->frame = this->frame - (float)this->motion->frames;
		}
		break;
	case STATE_BLEND:
		if (!(this->flags & FLAG_NO_MOTION)) {
			if (!(this->flags & FLAG_BLENDS) && this->frame != 0.0f) {
				this->flags |= FLAG_BLENDS;
				this->blendFrame = this->frame;
				this->frame = 0.0f;
				this->motion = this->blend;
				this->blendAmount = 0.0f;
			}
			if (this->flags & FLAG_BLENDS) {
				PoseTreeBlend(this->model->meshes, this->blend, 0, this->motions[0], this->blendFrame, this->motions[1], 0, this->blendAmount);
				this->blendAmount = this->blendAmount + 0.02f * g_step;
				if (this->blendAmount >= 1.0f) {
					this->motion = this->motions[1];
					this->state = STATE_FALL;
					this->flags &= ~FLAG_BLENDS;
				}
			} else {
				this->motion = this->motions[1];
				this->state = STATE_FALL;
				this->flags &= ~FLAG_BLENDS;
			}
		}
		this->collider.parts->sphere.centre.x = this->previous.x;
		this->collider.parts->sphere.centre.y = this->previous.y;
		this->collider.parts->sphere.centre.z = this->previous.z;
		this->collider.parts->velocity = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		break;
	case STATE_FALL:
		friction = TickApproach(this->data.friction);
		glide = TickGlide(this->data.friction);
		this->velocity.x = this->velocity.x - this->velocity.x * friction;
		this->velocity.y = this->velocity.y - this->data.friction * 0.01f * g_step;
		this->velocity.z = this->velocity.z - this->velocity.z * friction;
		if (this->velocity.y <= -0.5f) {
			this->velocity.y = -0.5f;
		}
		this->position.x = this->velocity.x * glide + this->position.x;
		this->position.y = this->position.y + this->velocity.y * g_step;
		this->position.z = this->velocity.z * glide + this->position.z;
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
		g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
		g_collisionManager.addQuery(&this->query, -1);
		this->collider.parts->sphere.centre.x = this->previous.x;
		this->collider.parts->sphere.centre.y = this->previous.y;
		this->collider.parts->sphere.centre.z = this->previous.z;
		this->collider.parts->velocity = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (!(this->flags & FLAG_NO_MOTION)) {
			this->frame = this->frame + 0.75f * g_step;
			if (this->frame > (float)this->motion->frames) {
				this->frame = this->frame - (float)this->motion->frames;
			}
		}
		break;
	case STATE_START_OVER:
		this->state = STATE_SET_UP;
		break;
	}
}

// Address: 0x000B3970
// In state 1 a strong enough hit sends the object off (state 3) in the hit's direction, turned a quarter to the side
// it came from. In states 3 and 5 stage contacts push it out and solid contacts stop it.
void CMotionStageObject::Exec1Default() {
	switch (this->state) {
	case STATE_RISE:
	case STATE_FALL:
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			void * found;
			if (g_collisionManager.TraceSphere(&this->query.results, &this->previous, this->radius, &this->traceHits, eSURFACEMASK_ALL, -1)) {
				if (g_collisionManager.NearestContact(&this->traceHits, (void * *)&found)) {
					SegmentObjectHit * contact = (SegmentObjectHit *)found;
					this->position.x = contact->offset.x + this->position.x;
					this->position.y = FAbs(contact->offset.y) + this->position.y;
					this->position.z = contact->offset.z + this->position.z;
				} else {
					SegmentStageHit * contact = (SegmentStageHit *)found;
					this->position.x = contact->offset.x + this->position.x;
					if (contact->flags & (eSURFACE_FLOOR | eSURFACE_FLOOR2)) {
						this->position.y = FAbs(contact->offset.y) + this->position.y;
					}
					this->position.z = contact->offset.z + this->position.z;
				}
				for (UINT i = 0; i < this->query.results.stageResultCnt; i++) {
					if (this->query.results.stageResults[i].flags & (eSURFACE_FLOOR | eSURFACE_FLOOR2)) {
						this->velocity.x = 0.0f;
						this->velocity.y = 0.0f;
						this->velocity.z = 0.0f;
						// from STATE_RISE through STATE_FALL to STATE_REST at once
						if (this->state == STATE_RISE) {
							this->state = STATE_FALL;
						}
						if (this->state == STATE_FALL) {
							this->state = STATE_REST;
						}
					}
				}
			}
		}
		this->lastPosition = this->previous;
		break;
	case STATE_REST:
		if (Seen(this->regionVisible) && Seen(this->visible)) {
			CharacterHitInfo hit;
			D3DVECTOR rotated;
			if (CharacterHitFromContacts(&this->sphereQuery.results, &hit) == 1 && hit.strength > 0.4f) {
				if (hit.offCentre < 0.0f) {
					RotateVectorY(&rotated, &hit.direction, DEG(90));
				} else {
					RotateVectorY(&rotated, &hit.direction, -DEG(90));
				}
				float side = 1.0f - hit.offCentre;
				this->velocity.x = rotated.x * side * hit.strength * this->data.hitSpeed;
				if (hit.strength > 0.5f) {
					this->velocity.y = FAbs(side * this->data.hardHitLift * hit.strength);
				} else {
					this->velocity.y = FAbs(side * hit.strength);
				}
				this->state = STATE_RISE;
				this->velocity.z = rotated.z * side * hit.strength * this->data.hitSpeed;
				if (this->flags & FLAG_BLENDS) {
					this->flags &= ~FLAG_BLENDS;
					this->motion = this->motions[0];
				}
				if (this->data.soundCue != -1) {
					this->soundHandle = PlayObjectSound(this->fileIndex, 0, this->data.soundCue, &this->position, this->soundHandle);
				}
			}
		}
		break;
	}
	SeenFrameEnd(&this->regionVisible);
	SeenFrameEnd(&this->visible);
}

// Address: 0x000B3C30
// Phase 2 stores the matrix and depth, phase 3 draws the model at the motion's current frame
void CMotionStageObject::DrawListDefault(unsigned phase) {
	if (this->regionHandle != -1 && g_stageRegions.IsVisible(this->regionHandle) != 0) {
		this->regionVisible |= 1;
		switch (phase) {
		case eDRAWPHASE_SORTED1:
			if (this->visibility != eMODELVISIBILITY_FAR && this->visibility != eMODELVISIBILITY_HIDDEN && this->model != NULL) {
				if (this->visibility == eMODELVISIBILITY_FADES) {
					SET_ALPHA_BLEND(TRUE);
					this->model->alphaOverride = DepthFade(this->depth);
				}
				if (this->model->alphaOverride != 0.0f) {
					D3DVECTOR origin = { 0.0f, 0.0f, 0.0f };
					PushMatrix();
					LoadMatrix(&this->matrix);
					TransformVertex(&origin, NULL);
					this->model->stage1VOffset = this->lightValue;
					this->model->Draw(this->motion, this->frame);
					PopMatrix();
				}
				if (this->visibility == eMODELVISIBILITY_FADES) {
					this->model->alphaOverride = -1.0f;
				}
			}
			break;
		case eDRAWPHASE_DEPTH1:
			PushMatrix();
			TranslateCoord(&this->position);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			StoreMatrix(&this->matrix);
			this->visibility = GetModelVisibility(this->model, &this->depth);
			if (this->visibility != eMODELVISIBILITY_FAR && this->visibility != eMODELVISIBILITY_HIDDEN) {
				this->visible |= 1;
			}
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

// Address: 0x000B3DE0
inline void CMotionStageObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMotionStageObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMotionStageObject::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}
