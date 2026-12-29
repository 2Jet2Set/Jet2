#include "CKnockableObject.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Whether the draw list set this flag in the last 60 Hz frame. Drawing sets bit 0 and the frame's last Exec1 moves it
// to bit 1, which the later ticks read.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}

// How far to move in a tick, as a part of the speed, when TickApproach applies the friction every tick. Over a frame
// it adds up to the 60 Hz move.
static inline float TickGlide(float friction) {
	if (g_step == 1.0f || friction <= 0.0f || friction >= 1.0f) return g_step;
	float keep = 1.0f - TickApproach(friction);
	return (1.0f - friction) * (1.0f - keep) / (keep * friction);
}

// Address: 0x000BF0C0
// Loads the model, motion and collision sphere for the placement. Deletes itself without a placement or a model.
CKnockableObject::CKnockableObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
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
		KnockableRecord * table = (KnockableRecord *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 5, 0xE);
		this->data = table[entry];
		this->regionVisible = 0;
		this->visible = 1;
		this->model = NULL;
		this->motion = NULL;
		this->motionFile = NULL;
		this->blend = NULL;
		this->collider.parts = NULL;
		this->region = -1;
		this->lightValue = 0.0f;
		this->frame = 0.0f;
		this->blendFrom = 0.0f;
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
		this->state = 0;
		this->slideFrames = 0;
		this->flags = 0;
		this->alpha = 0xFF;
		this->radius = 0.0f;
		this->model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.modelKey);
		if (this->model != NULL) {
			this->radius = this->model->meshes->sphere.w;
			if (this->data.motionKey != -1) {
				this->motionFile = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 3, this->data.motionKey);
				if (this->data.flags & 0x80000000) {
					float random = g_stageObjectRng.get();
					this->frame = (float)this->motionFile->frames * random;
				}
				this->blend = NewAnimation(this->motionFile, 1);
				this->motion = this->motionFile;
			} else {
				this->flags |= 0x40000000;
			}
			this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
			this->collider.parts->type = 3;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.w = this->data.radius;
			this->collider.partCnt = 1;
			this->flags |= 0x10000000;
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000BF340
CKnockableObject::~CKnockableObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->blend != NULL) {
		FreeAnimation(this->blend);
	}
}

// Address: 0x000BF3B0
// States: 0 sets the object up at its placement and falls through to 1, which blends the motion in and queues the
// sphere while visible. 3 slides and slows down until it rests in 4, 4 falls, 5 starts over. The first frame goes
// from 1 to 4.
void CKnockableObject::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case 0:
		this->state = 1;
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
		this->slideFrames = 0;
		this->visibility = 0;
		this->query.mask = 0xF;
		this->depth = 0.0f;
		if (this->collider.parts != NULL) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			this->collider.parts->sphere.x = this->previous.x;
			this->collider.parts->sphere.y = this->previous.y;
			this->collider.parts->sphere.z = this->previous.z;
			this->collider.parts->velocity = this->velocity;
			this->sphereQuery.mask2 = 3;
			this->sphereQuery.mask1 = 0x800;
			this->sphereQuery.collider = &this->collider;
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		this->region = g_stageRegions.FindRegion(&this->position, this->region);
		this->lightValue = g_stageRegions.GetLightValue(&this->position, this->region);
		// fall through
	case 1:
		if (Seen(this->regionVisible) && Seen(this->visible)) {
			if (!(this->flags & 0x40000000) && !(this->data.flags & 0x80000000)) {
				if (!(this->flags & 0x20000000) && this->frame != 0.0f) {
					this->flags |= 0x20000000;
					this->blendFrom = this->frame;
					this->frame = 0.0f;
					this->motion = this->blend;
					this->blendAmount = 0.0f;
				}
				if (this->flags & 0x20000000) {
					PoseTreeBlend(this->model->meshes, this->blend, 0, this->motionFile, this->blendFrom, this->motionFile, 0, this->blendAmount);
					this->blendAmount = this->blendAmount + 0.02f * g_step;
					if (this->blendAmount >= 1.0f) {
						this->motion = this->motionFile;
						this->flags &= ~0x20000000;
					}
				}
			}
			g_collisionManager.SphereColliderBounds(&this->collider);
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
			if (this->flags & 0x10000000) {
				this->flags &= ~0x10000000;
				g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
				g_collisionManager.addQuery(&this->query, -1);
				this->collider.parts->sphere.x = this->previous.x;
				this->collider.parts->sphere.y = this->previous.y;
				this->collider.parts->sphere.z = this->previous.z;
				this->collider.parts->velocity = this->velocity;
				g_collisionManager.SphereColliderBounds(&this->collider);
				g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
				this->state = 4;
				return;
			}
		}
		break;
	case 2:
		break;
	case 3:
		// friction and slide scaled per tick
		this->velocity.x = this->velocity.x - this->velocity.x * TickApproach(this->data.friction * 0.5f);
		this->velocity.y = this->velocity.y - this->velocity.y * TickApproach(this->data.friction);
		this->velocity.z = this->velocity.z - this->velocity.z * TickApproach(this->data.friction);
		this->position.x = this->velocity.x * TickGlide(this->data.friction * 0.5f) + this->position.x;
		this->position.y = this->velocity.y * TickGlide(this->data.friction) + this->position.y;
		this->position.z = this->velocity.z * TickGlide(this->data.friction) + this->position.z;
		if (this->velocity.y < 0.01f) {
			this->velocity.x = 0.0f;
			this->velocity.y = 0.0f;
			this->velocity.z = 0.0f;
			this->state = 4;
			if (!(this->flags & 0x40000000)) {
				this->flags |= 0x80000000;
			}
		}
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
		g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
		g_collisionManager.addQuery(&this->query, -1);
		this->collider.parts->sphere.x = this->previous.x;
		this->collider.parts->sphere.y = this->previous.y;
		this->collider.parts->sphere.z = this->previous.z;
		this->collider.parts->velocity = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (g_frame) {
			this->slideFrames++;
		}
		this->frame = this->frame + g_step;
		if (this->frame > (float)this->motion->frames) {
			this->frame = this->frame - (float)this->motion->frames;
		}
		break;
	case 4: {
		float vz;
		float glide = TickGlide(this->data.friction);
		this->velocity.x = this->velocity.x - this->velocity.x * TickApproach(this->data.friction);
		this->velocity.y = this->velocity.y - this->data.friction * 0.01f * g_step;
		vz = this->velocity.z - this->velocity.z * TickApproach(this->data.friction);
		this->velocity.z = vz;
		if (this->velocity.y <= -0.1f) {
			this->velocity.y = -0.1f;
		}
		this->position.x = this->velocity.x * glide + this->position.x;
		this->position.y = this->position.y + this->velocity.y * g_step;
		vz = vz * glide + this->position.z;
		this->position.z = vz;
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = vz;
		g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
		g_collisionManager.addQuery(&this->query, -1);
		this->collider.parts->sphere.x = this->previous.x;
		this->collider.parts->sphere.y = this->previous.y;
		this->collider.parts->sphere.z = this->previous.z;
		this->collider.parts->velocity = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (!(this->flags & 0x40000000)) {
			this->frame = this->frame + 0.75f * g_step;
			if (this->frame > (float)this->motion->frames) {
				this->frame = this->frame - (float)this->motion->frames;
			}
		}
		break;
	}
	case 5:
		this->state = 0;
		break;
	}
}

// Address: 0x000BFA20
// State 1: a hard enough hit sends the object off (state 3), a quarter turn from the hit's direction. States 3 and 4:
// a stage contact pushes it out (back to state 1 on a floor), a hit adds to its speed.
void CKnockableObject::Exec1Default() {
	CharacterHitInfo hit;
	D3DVECTOR rotated;
	switch ((UINT)this->state) {
	case 3:
	case 4: {
		void * found;
		if ((this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) && g_collisionManager.TraceSphere(&this->query.results, &this->previous, this->radius, &this->hits, 0xFFFF, -1)) {
			if (g_collisionManager.NearestContact(&this->hits, (void * *)&found)) {
				this->position.x = ((SegmentObjectHit *)found)->tri.offset.x + this->position.x;
				this->position.y = ((SegmentObjectHit *)found)->tri.offset.y + this->position.y;
				this->position.z = ((SegmentObjectHit *)found)->tri.offset.z + this->position.z;
			} else {
				this->position.x = ((SegmentStageHit *)found)->offset.x + this->position.x;
				this->position.y = ((SegmentStageHit *)found)->offset.y + this->position.y;
				this->position.z = ((SegmentStageHit *)found)->offset.z + this->position.z;
			}
			for (UINT i = 0; i < this->query.results.stageResultCnt; i++) {
				if (this->query.results.stageResults[i].flags & 3) {
					this->state = 1;
				}
			}
		} else {
			if (CharacterHitFromContacts(&this->sphereQuery.results, &hit) == 1) {
				if (hit.offCentre < 0.0f) {
					RotateVectorY(&rotated.x, &hit.direction.x, 0x4000);
				} else {
					RotateVectorY(&rotated.x, &hit.direction.x, -0x4000);
				}
				// the push is scaled per tick, its sound plays once a frame
				float vx = rotated.x * this->data.speedScale;
				this->velocity.x += vx * hit.strength * 0.2f * g_step;
				if (this->state == 3) {
					this->velocity.y = FAbs(hit.strength * this->data.liftScale * 0.01f) * g_step + this->velocity.y;
				}
				float vz = rotated.z * this->data.speedScale;
				this->velocity.z += vz * hit.strength * 0.2f * g_step;
				if (g_frame && this->data.effect != -1) {
					PlayObjectSound(this->fileIndex, 0, this->data.effect, &this->position, -1);
				}
			}
		}
		this->lastPosition = this->previous;
		SeenFrameEnd(&this->regionVisible);
		SeenFrameEnd(&this->visible);
		return;
	}
	case 1:
		if (Seen(this->regionVisible) && Seen(this->visible)) {
			if (CharacterHitFromContacts(&this->sphereQuery.results, &hit) == 1 && hit.strength > 0.5f) {
				if (hit.offCentre < 0.0f) {
					RotateVectorY(&rotated.x, &hit.direction.x, 0x4000);
				} else {
					RotateVectorY(&rotated.x, &hit.direction.x, -0x4000);
				}
				float vx = rotated.x * this->data.speedScale;
				this->velocity.x = vx * hit.strength;
				float side = 1.5f - FAbs(hit.offCentre);
				if (hit.strength > 0.5f) {
					this->velocity.y = FAbs(side * this->data.liftScale * hit.strength);
				} else {
					this->velocity.y = FAbs(side * hit.strength);
				}
				float vz = rotated.z * this->data.speedScale;
				this->velocity.z = vz * hit.strength;
				this->state = 3;
				if (this->flags & 0x20000000) {
					this->flags &= ~0x20000000;
					this->motion = this->motionFile;
				}
				if (this->data.effect != -1) {
					PlayObjectSound(this->fileIndex, 0, this->data.effect, &this->position, -1);
				}
			}
		}
		break;
	}
	SeenFrameEnd(&this->regionVisible);
	SeenFrameEnd(&this->visible);
}

// Address: 0x000BFD70
// When in sight, phase 2 stores its matrix and depth and phase 3 draws it
void CKnockableObject::DrawListDefault(unsigned phase) {
	if (this->region != -1 && g_stageRegions.IsVisible(this->region) != 0) {
		this->regionVisible |= 1;
		BOOL blend = g_alphaBlendEnabled;
		switch (phase) {
		case 3:
		case 8:
			if (this->visibility != 2 && this->visibility != 3 && this->model != NULL) {
				if (g_alphaBlendEnabled != TRUE) {
					g_alphaBlendEnabled = TRUE;
					g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
				}
				if (this->visibility == 1) {
					this->model->alphaOverride = DepthFade(this->depth);
				}
				PushMatrix();
				LoadMatrix(this->matrix);
				SetMeshPartColour(this->model->meshes, -1);
				this->model->stage1VOffset = this->lightValue;
				this->model->Draw(this->motion, this->frame);
				PopMatrix();
				if (this->visibility == 1) {
					this->model->alphaOverride = 1.0f;
				}
				if (g_alphaBlendEnabled != blend) {
					g_alphaBlendEnabled = blend;
					g_pMGameGLInterface->setAlphaBlendEnabled(blend);
				}
			}
			break;
		case 2:
		case 7:
			PushMatrix();
			TranslateCoord(&this->position.x);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			StoreMatrix(this->matrix);
			this->visibility = GetModelVisibility(this->model, &this->depth);
			if (this->visibility != 2 && this->visibility != 3) {
				this->visible |= 1;
			}
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

inline void CKnockableObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CKnockableObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CKnockableObject::Exec0Event() {
	this->Exec0Default();
}

inline void CKnockableObject::Exec1Event() {
	this->Exec1Default();
}

inline void CKnockableObject::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}
