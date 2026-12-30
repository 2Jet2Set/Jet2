/* CStageChildObject: an object attached to a CStageHitObject, which comes loose when the parent is hit */

#include "CStageChildObject.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000B7170
// Copies the placement and its record, and makes the model, its motions and a collision sphere. Deletes itself
// without a placement or model.
CStageChildObject::CStageChildObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	if (placement == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else {
		this->placement = *placement;
		UINT file = placement->id >> 10;
		UINT fileIndex;
		if (file < 5) {
			fileIndex = file + 1;
		} else {
			fileIndex = 0;
		}
		UINT entry = placement->id - (file << 10);
		StageChildRecord * table = (StageChildRecord *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, eSTAGEOBJDATA_RECORDS, eSTAGEOBJRECORDS_CHILD);
		this->data = table[entry];
		this->model = NULL;
		this->motion = NULL;
		this->motions[0] = NULL;
		this->motions[1] = NULL;
		this->blend = NULL;
		this->collider.parts = NULL;
		this->lightValue = 0.0f;
		this->region = -1;
		for (int j = 0; j < 3; j++) {
			this->angles[j] = this->placement.angles[j];
			this->scale[j] = this->placement.scale[j];
		}
		this->position.x = this->placement.position.x;
		this->position.y = this->placement.position.y;
		this->position.z = this->placement.position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->state = STATE_SET_UP;
		this->followFrame = 0;
		this->flags = 0;
		this->alpha = 0xFF;
		this->radius = 0.0f;
		this->lift = 0.0f;
		float degrees;
		degrees = this->data.angles[0];
		this->baseAngles[0] = (int)(degrees * 182.04445f);
		degrees = this->data.angles[1];
		this->baseAngles[1] = (int)(degrees * 182.04445f);
		degrees = this->data.angles[2];
		this->baseAngles[2] = (int)(degrees * 182.04445f);
		if (this->data.flags & RECORD_SHOWN) {
			this->flags = FLAG_SHOWN;
		}
		this->model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, eSTAGEOBJDATA_MODEL, this->data.modelKey);
		if (this->model != NULL) {
			this->radius = this->model->meshes->sphere.radius;
			if (this->data.motionKey != -1) {
				this->motions[0] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, eSTAGEOBJDATA_MOTION, this->data.motionKey);
			}
			this->motion = this->motions[0];
			if (this->data.motion2Key != -1) {
				this->motions[1] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, eSTAGEOBJDATA_MOTION, this->data.motion2Key);
			}
			this->frame = 0.0f;
			if (this->data.motionKey != -1 && this->data.motion2Key != -1) {
				this->blend = NewAnimation(this->motions[0], this->model->matrixCount);
			}
			this->collider.parts = new ColliderSpherePart;
			this->collider.parts->type = eCOLLIDERTYPE_PLAYER;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.radius = this->radius;
			this->collider.partCnt = 1;
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000B7870
// States: 0 sets up, 1 waits for the parent to be hit, 2 follows it for the record's frame count, 3 falls and turns
// until at rest, 4 blends to the second motion, 5 plays it, 6 fades out, 7 deletes
void CStageChildObject::Exec0Default() {
	TICK_EVERY(this);
	CStageHitObject * owner = (CStageHitObject *)g_lpActMan->GetAction(this->parent);
	float low;
	float end;
	switch (this->state) {
	case STATE_SET_UP:
		this->state = STATE_REST;
		for (int j = 0; j < 3; j++) {
			this->angles[j] = this->placement.angles[j];
			this->scale[j] = this->placement.scale[j];
			float degrees = this->data.angles[j];
			this->baseAngles[j] = (int)(degrees * 182.04445f);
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
		this->lift = 0.0f;
		this->alpha = 0xFF;
		this->followFrame = 0;
		this->visibility = eMODELVISIBILITY_FULL;
		this->query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP;
		this->frame = 0.0f;
		break;
	case STATE_REST:
		break;
	case STATE_WAIT:
		if (g_frame) {
			this->followFrame++;
		}
		for (int j = 0; j < 3; j++) {
			this->placement.angles[j] = owner->angles[j];
		}
		this->placement.position.x = owner->position.x;
		this->placement.position.y = owner->position.y;
		this->placement.position.z = owner->position.z;
		this->placement.position.y = this->placement.position.y - owner->lift;
		if (g_frame && (UINT)this->followFrame >= this->data.frames - 1) {
			this->followFrame = 0;
			this->state = STATE_FLY;
			this->InheritParentMotion();
			g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->collider.parts->sphere.radius);
			g_collisionManager.addQuery(&this->query, -1);
		}
		break;
	case STATE_FLY:
		this->velocity.y = this->velocity.y - this->data.gravity * g_step;
		this->flags |= FLAG_FLIES;
		low = this->radius * -1.0f;
		if (this->velocity.y <= low) {
			this->velocity.y = low;
		}
		this->position.x = this->velocity.x * g_step + this->position.x;
		this->position.y = this->velocity.y * g_step + this->position.y;
		this->position.z = this->position.z + this->velocity.z * g_step;
		// at rest when it moves less than 0.01 per frame
		if (FAbs(this->previous.x - this->position.x) <= 0.01f * g_step
			&& FAbs(this->previous.y - this->position.y) <= 0.01f * g_step
			&& FAbs(this->previous.z - this->position.z) <= 0.01f * g_step) {
			this->velocity.x = 0.0f;
			this->velocity.y = 0.0f;
			this->velocity.z = 0.0f;
			if (this->motions[1] == NULL) {
				this->state = STATE_FADE_OUT;
			} else if (this->motions[0] == NULL) {
				this->motion = NULL;
				this->state = STATE_PLAY_SECOND;
			} else {
				this->blendStartFrame = this->frame;
				this->motion = this->blend;
				this->frame = 0.0f;
				this->blendWeight = 0.0f;
				PoseTreeBlend(this->model->meshes, this->blend, 0, this->motions[0], this->blendStartFrame, this->motions[1], 0, 0.0f);
				this->state = STATE_BLEND;
			}
		} else {
			if (this->motions[0] == NULL) {
				if (!(this->data.flags & RECORD_PASSES)) {
					if (FAbs(this->velocity.z) >= this->data.spinSpeedZ) {
						int spin = rint(this->velocity.z);
						float rate = (float)spin * 5.0f;
						this->angles[0] += TickWhole(TickRest(this, 0), rate * 182.04445f);
					} else {
						int turn = this->angles[0];
						int target = (int)(this->data.rest[0] * -182.04445f);
						int diff = -turn - target;
						if (diff > 0x222) {
							this->angles[0] = turn + TickWhole(TickRest(this, 0), 0x38E);
						} else if (diff < -0x222) {
							this->angles[0] = turn - TickWhole(TickRest(this, 0), 0x38E);
						}
					}
					if (FAbs(this->velocity.x) >= this->data.spinSpeedX) {
						int spin = rint(this->velocity.x);
						float rate = (float)spin * -5.0f;
						this->angles[2] += TickWhole(TickRest(this, 1), rate * 182.04445f);
					} else {
						int turn = this->angles[2];
						int target = (int)(this->data.rest[2] * -182.04445f);
						int diff = -turn - target;
						if (diff > 0x222) {
							this->angles[2] = turn + TickWhole(TickRest(this, 1), 0x38E);
						} else if (diff < -0x222) {
							this->angles[2] = turn - TickWhole(TickRest(this, 1), 0x38E);
						}
					}
					int turn = this->angles[1];
					int target = (int)(this->data.rest[1] * -182.04445f);
					int diff = -turn - target;
					if (diff > 0x222) {
						this->angles[1] = turn + TickWhole(TickRest(this, 2), 0x38E);
					} else if (diff < -0x222) {
						this->angles[1] = turn - TickWhole(TickRest(this, 2), 0x38E);
					}
				} else {
					int spin = rint(this->velocity.z);
					float rate = (float)spin * 5.0f;
					this->angles[0] += TickWhole(TickRest(this, 0), rate * 182.04445f);
					spin = rint(this->velocity.x);
					rate = (float)spin * -5.0f;
					this->angles[2] += TickWhole(TickRest(this, 1), rate * 182.04445f);
				}
			}
			this->previous.x = this->position.x;
			this->previous.y = this->position.y;
			this->previous.z = this->position.z;
			if (!(this->data.flags & RECORD_PASSES)) {
				g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->collider.parts->sphere.radius);
				this->query.mask = eSURFACEMASK_ALL;
				g_collisionManager.addQuery(&this->query, -1);
			}
			float reach = FAbs(this->radius * 0.7072136f);
			float lift = Cos(this->angles[0]) * reach;
			this->lift = lift;
			this->lift = this->radius - FAbs(lift);
			if (this->data.motionKey != -1) {
				this->frame += g_step;
				float last = (float)this->motion->frames - 1.0f;
				if (this->frame >= last) {
					if (this->data.flags & RECORD_LOOPS) {
						this->frame = 0.0f;
					} else {
						this->frame = last;
					}
				}
			}
		}
		break;
	case STATE_BLEND:
		PoseTreeBlend(this->model->meshes, this->blend, 0, this->motions[0], this->blendStartFrame, this->motions[1], 0, this->blendWeight);
		this->blendWeight += 0.2f * g_step;
		if (this->blendWeight >= 1.0f) {
			this->motion = this->motions[1];
			this->state = STATE_PLAY_SECOND;
		}
		break;
	case STATE_PLAY_SECOND:
		this->frame += g_step;
		end = (float)this->motions[1]->frames - 1.0f;
		if (this->frame >= end) {
			this->frame = end;
			this->state = STATE_FADE_OUT;
		}
		break;
	case STATE_FADE_OUT:
		this->alpha -= TickWhole(TickRest(this, 3), 5);
		if (this->alpha < 0) {
			this->alpha = 0;
			this->state = STATE_GONE;
		}
		break;
	}
}

// Address: 0x000B7FE0
// State 1 waits for the parent to be hit (bit 31 of its flags). In state 3 a contact pushes the object out, bounces
// it off the contact plane and takes some of its speed.
void CStageChildObject::Exec1Default() {
	CStageHitObject * owner = (CStageHitObject *)g_lpActMan->GetAction(this->parent);
	switch (this->state) {
	case STATE_REST:
		if (owner->flags & CStageHitObject::FLAG_HIT) {
			this->flags |= FLAG_SHOWN;
			if ((UINT)this->data.frames <= 0) {
				this->state = STATE_FLY;
				this->InheritParentMotion();
			} else {
				this->state = STATE_WAIT;
				this->InheritParentMotion();
			}
			this->region = g_stageRegions.FindRegion(&this->position, this->region);
			this->lightValue = g_stageRegions.GetLightValue(&this->position, this->region);
		}
		break;
	case STATE_FLY:
		if (!(this->data.flags & RECORD_PASSES)) {
			if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
				if (g_collisionManager.TraceSphere(&this->query.results, &this->previous, this->collider.parts->sphere.radius, &this->contacts, eSURFACEMASK_ALL, -1)) {
					void * found;
					if (!PickContact(&this->contacts, &found)) {
						SegmentStageHit * contact = (SegmentStageHit *)found;
						CollisionPlane plane;
						MakePlane(&plane, &contact->vertices[0], &contact->vertices[1], &contact->vertices[2]);
						if (vDot(&plane.normal, &this->velocity) < 0.0f) {
							D3DVECTOR point;
							D3DVECTOR reflected;
							point.x = contact->point.x + this->velocity.x;
							point.y = contact->point.y + this->velocity.y;
							point.z = this->velocity.z + contact->point.z;
							DistanceToPlane(&reflected, &point, &plane);
							this->velocity.x = (reflected.x - point.x) * 2.0f + point.x - contact->point.x;
							this->velocity.y = (2.0f - this->data.gravity) * (reflected.y - point.y) + point.y - contact->point.y;
							this->velocity.z = (reflected.z - point.z) * 2.0f + point.z - contact->point.z;
						}
						this->position.x = contact->offset.x + this->position.x;
						this->position.y = contact->offset.y + this->position.y;
						this->position.z = contact->offset.z + this->position.z;
					}
					// contact friction, scaled to a tick
					float friction = TickApproach(this->data.friction);
					this->velocity.x = this->velocity.x - friction * this->velocity.x;
					this->velocity.z = this->velocity.z - this->velocity.z * friction;
				}
			}
			this->lastPosition = this->previous;
		}
		break;
	}
}

inline void CStageChildObject::Exec0Event() {
	this->Exec0Default();
}

inline void CStageChildObject::Exec1Event() {
	this->Exec1Default();
}

inline void CStageChildObject::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CStageChildObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageChildObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000B7440
CStageChildObject::~CStageChildObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->blend != NULL) {
		FreeAnimation(this->blend);
	}
}

// Address: 0x000B74B0
// Phase 2 places the object (at the placement until hit, then at its own position) and takes its depth. Phase 3 draws
// the model once the parent was hit.
void CStageChildObject::DrawListDefault(unsigned phase) {
	if (this->state != STATE_GONE) {
		switch (phase) {
		case eDRAWPHASE_SORTED1:
			if ((this->flags & FLAG_SHOWN) && this->model != NULL) {
				if (this->alpha < 0xFF) {
					SET_ALPHA_BLEND(TRUE);
					this->model->alphaOverride = (float)this->alpha * 0.003921569f;
				}
				PushMatrix();
				LoadMatrix(&this->matrix);
				this->model->stage1VOffset = this->lightValue;
				this->model->Draw(this->motion, this->frame);
				PopMatrix();
				if (this->alpha < 0xFF) {
					this->model->alphaOverride = 1.0f;
				}
			}
			break;
		case eDRAWPHASE_DEPTH1:
			if (this->flags & FLAG_SHOWN) {
				D3DVECTOR here;
				here.x = 0.0f;
				here.y = 0.0f;
				here.z = 0.0f;
				PushMatrix();
				if (!(this->flags & FLAG_FLIES)) {
					TranslateCoord(&this->placement.position);
					RotateCoord(this->placement.angles, 0);
					ScaleCoord(this->placement.scale);
					TranslateCoord(&this->data.offset);
					RotateCoord(this->baseAngles, 0);
				} else {
					TranslateCoord(&this->position);
					TranslateY(this->lift * -1.0f);
					RotateCoord(this->angles, 0);
					ScaleCoord(this->scale);
				}
				TransformVertex(&here, &here);
				this->m_fZ = here.z;
				if ((this->data.flags & RECORD_PASSES) && this->state == STATE_FLY) {
					this->visibility = GetModelVisibility((this->model), &this->depth);
					if (this->visibility == eMODELVISIBILITY_HIDDEN || this->visibility == eMODELVISIBILITY_FAR) {
						this->state = STATE_GONE;
					}
				}
				StoreMatrix(&this->matrix);
				PopMatrix();
			}
			break;
		}
	}
}

// Address: 0x000B76A0
// Starts the object at the parent plus its own offset and angles, with the parent's speed in a direction turned from
// -z by the record's angles
void CStageChildObject::InheritParentMotion() {
	D3DVECTOR direction;
	int turn[3];
	D3DVECTOR heading;
	direction.x = 0.0f;
	direction.y = 0.0f;
	direction.z = -1.0f;
	CStageHitObject * owner = (CStageHitObject *)g_lpActMan->GetAction(this->parent);
	PushMatrix();
	IdentityMatrix();
	TranslateCoord(&owner->position);
	TranslateY(owner->lift * -1.0f);
	RotateCoord(owner->baseAngles, 0);
	RotateCoord(owner->angles, 0);
	ScaleCoord(owner->scale);
	PushMatrix();
	turn[0] = (int)(owner->data.turn[0] * 182.04445f);
	turn[1] = (int)(owner->data.turn[1] * 182.04445f);
	turn[2] = (int)(owner->data.turn[2] * 182.04445f);
	RotateCoord(turn, 0);
	TransformVertex(&direction, &direction);
	vNormalized(&direction, &direction);
	vNormalized(&heading, &owner->velocity);
	float speed = vNorm(&owner->velocity);
	this->velocity.x = (direction.x + owner->velocity.x) * speed * 0.6f;
	this->velocity.y = (direction.y + owner->velocity.y) * speed * 0.6f;
	this->velocity.z = (direction.z + owner->velocity.z) * speed * 0.6f;
	PopMatrix();
	TranslateCoord(&this->data.offset);
	RotateCoord(this->baseAngles, 0);
	GetTranslate(&this->position);
	GetRotationCoord(this->angles, 0);
	PopMatrix();
}

// Address: 0x000B7840
// Called by CStageHitObject on the action it makes
void CStageChildObject::SetParent(eACTID parent) {
	this->parent = parent;
}
