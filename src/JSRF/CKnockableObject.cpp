/* JSRF Decompilation: JSRF/CKnockableObject.cpp
Object 0x000BF0C0-0x000BFF5D: the action CKnockableObject (vtable 0x001CDBA0).
Evidence for the edges: the vtable stores are in the constructor (0x000BF0C0)
and the destructor (0x000BF340), which share one exception handler block
(handler 0x001886b8); slots 0 to 3 are the scalar deleting destructor (0x000BFF40,
which calls 0x000BF340) and the three methods 0x000BF3B0, 0x000BFA20 and
0x000BFD70; slots 4 to 6 and 12 to 15 are the folded bodies at 0x000AECC0,
0x000AEE80, 0x000AE660 and 0x000B3DE0. The previous function, 0x000BEA80,
makes CPlayerMarker (its own vtable and exception handler block). The next
function, 0x000BFF60, is not referenced by this vtable: it is the constructor
of the plain class of GraphSearch.
*/

#include "CKnockableObject.hpp"
#include "CStageRegions.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x000BF0C0
// Status: matching
// Copies the placement and the record it selects, and makes the model, its
// motion and the collision sphere. Without a placement or a model the action
// deletes itself.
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
		this->drawn = 0;
		this->visible = 1;
		this->model = NULL;
		this->motion = NULL;
		this->motionFile = NULL;
		this->blend = NULL;
		this->collider.parts = NULL;
		this->region = -1;
		this->regionValue = 0.0f;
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
		this->model = (Progress *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.modelKey);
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
// Status: matching
CKnockableObject::~CKnockableObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->blend != NULL) {
		operator_delete_wrapper(this->blend);
	}
}

// Address: 0x000BF3B0
// Status: matching
// The z speed of state 4 goes through a float local whose bits are copied to
// previous.z (the original keeps it in a stack slot; plain float stores do
// not give that).
// State 0 sets the object up at its placement and goes on as state 1, which
// blends the motion in and queues the collision sphere once the object was
// drawn and is visible; the first frame it moves on to state 4. State 3
// slides and slows the object until it rests (state 4), state 4 lets it
// fall; state 5 starts over.
void CKnockableObject::Exec0Default() {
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
			this->collider.parts->offset = this->velocity;
			this->sphereQuery.mask2 = 3;
			this->sphereQuery.mask1 = 0x800;
			this->sphereQuery.collider = &this->collider;
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		this->region = g_stageRegions.FindRegion(&this->position, this->region);
		this->regionValue = g_stageRegions.GetRegionValue(&this->position, this->region);
		// fall through
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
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
					this->blendAmount = this->blendAmount + 0.02f;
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
				this->collider.parts->offset = this->velocity;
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
		this->velocity.x = this->velocity.x - this->velocity.x * this->data.friction * 0.5f;
		this->velocity.y = this->velocity.y - this->velocity.y * this->data.friction;
		this->velocity.z = this->velocity.z - this->velocity.z * this->data.friction;
		this->position.x = this->velocity.x + this->position.x;
		this->position.y = this->velocity.y + this->position.y;
		this->position.z = this->velocity.z + this->position.z;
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
		this->collider.parts->offset = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		this->slideFrames++;
		this->frame = this->frame + 1.0f;
		if (this->frame > (float)this->motion->frames) {
			this->frame = this->frame - (float)this->motion->frames;
		}
		break;
	case 4: {
		float vz;
		this->velocity.x = this->velocity.x - this->velocity.x * this->data.friction;
		this->velocity.y = this->velocity.y - this->data.friction * 0.01f;
		vz = this->velocity.z - this->velocity.z * this->data.friction;
		this->velocity.z = vz;
		if (this->velocity.y <= -0.1f) {
			this->velocity.y = -0.1f;
		}
		this->position.x = this->velocity.x + this->position.x;
		this->position.y = this->position.y + this->velocity.y;
		vz = vz + this->position.z;
		this->position.z = vz;
		*(DWORD *)&this->previous.z = *(DWORD *)&vz;
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		g_collisionManager.makeAABB(&this->query.bounds, &this->previous, 1, this->radius);
		g_collisionManager.addQuery(&this->query, -1);
		this->collider.parts->sphere.x = this->previous.x;
		this->collider.parts->sphere.y = this->previous.y;
		this->collider.parts->sphere.z = this->previous.z;
		this->collider.parts->offset = this->velocity;
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (!(this->flags & 0x40000000)) {
			this->frame = this->frame + 0.75f;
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
// Status: matching
// The lift of state 1 is an if with one FAbs call per branch: a single call over a
// ternary reserves the argument slot (`push ecx`) after the test against 0.5.
// The test repeats the one of the condition above (always true here).
// In state 1 a strong enough hit sends the object off (state 3) in the
// direction of the hit, rotated a quarter turn to the side it came from. In
// states 3 and 4 a contact with the stage moves the object out of it (and
// back to state 1 when it is a floor), and a hit adds to the speed.
void CKnockableObject::Exec1Default() {
	StageHitInfo hit;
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
				if (((BYTE *)this->query.results.stageResults)[0x24 + i * 0x108] & 3) {
					this->state = 1;
				}
			}
		} else {
			if (StageHitFromContacts(&this->sphereQuery.results, &hit) == 1) {
				if (hit.sideTurn_MAYBE < 0.0f) {
					RotateVectorY(&rotated.x, &hit.direction.x, 0x4000);
				} else {
					RotateVectorY(&rotated.x, &hit.direction.x, -0x4000);
				}
				float vx = rotated.x * this->data.speedScale;
				this->velocity.x += vx * hit.strength * 0.2f;
				if (this->state == 3) {
					this->velocity.y = FAbs(hit.strength * this->data.liftScale * 0.01f) + this->velocity.y;
				}
				float vz = rotated.z * this->data.speedScale;
				this->velocity.z += vz * hit.strength * 0.2f;
				if (this->data.effect != -1) {
					PlayObjectSound(this->fileIndex, 0, this->data.effect, &this->position, -1);
				}
			}
		}
		this->lastPosition = this->previous;
		this->drawn = 0;
		this->visible = 0;
		return;
	}
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
			if (StageHitFromContacts(&this->sphereQuery.results, &hit) == 1 && hit.strength > 0.5f) {
				if (hit.sideTurn_MAYBE < 0.0f) {
					RotateVectorY(&rotated.x, &hit.direction.x, 0x4000);
				} else {
					RotateVectorY(&rotated.x, &hit.direction.x, -0x4000);
				}
				float vx = rotated.x * this->data.speedScale;
				this->velocity.x = vx * hit.strength;
				float side = 1.5f - FAbs(hit.sideTurn_MAYBE);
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
	this->drawn = 0;
	this->visible = 0;
}

// Address: 0x000BFD70
// Status: matching
// Draws the object when it is in sight: phase 2 stores its matrix and depth,
// phase 3 draws the model with the motion at the current frame.
void CKnockableObject::DrawListDefault(unsigned phase) {
	if (this->region != -1 && g_stageRegions.IsRegionMarked(this->region) != 0) {
		this->drawn = 1;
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
				PassMeshTextures((ProgressMesh *)this->model->meshes, -1);
				this->model->stage1AlphaOffset = this->regionValue;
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
			SetTranslateTransformedCoord(&this->position.x);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			StoreMatrix(this->matrix);
			this->visibility = TestModelVisible((Progress *)this->model, &this->depth);
			if (this->visibility != 2 && this->visibility != 3) {
				this->visible = 1;
			}
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

// Slots 4 to 6 and 12 to 15: bodies that the linker folded into other objects.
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
	StageObjectManagerView * action = (StageObjectManagerView *)g_lpActMan->GetAction((eACTID)0xEB);
	if (action == NULL || action->drawEnabled_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x000BFF40
// Status: matching
// CKnockableObject::`scalar_deleting_destructor', generated with the vtable.
