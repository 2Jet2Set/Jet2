/* JSRF Decompilation: JSRF/CStageHitEffect.cpp
Object 0x000BD8D0-0x000BE1AD: the action CStageHitEffect (vtable 0x001CDAE0).
Evidence for the edges: the object before it ends with Exec0Default of
CBouncingStageObjects (0x000BCF40-0x000BD8B0) and its switch table (0x000BD8B4); the
constructor 0x000BD8D0 starts the next class. The constructor and the
destructor (0x000BDAE0) share the unwind handler 0x00188658, which follows
those of CBouncingStageObjects (0x00188623, 0x00188638). Slot 0 of the vtable is the
scalar deleting destructor (0x000BE190, which calls 0x000BDAE0) and slots 1 to
3 are 0x000BDBA0, 0x000BDE30 and 0x000BDFD0; slots 4 to 6 and 12 to 15 are the
folded bodies at 0x000AECC0, 0x000AEE80, 0x000AE660 and 0x000B3DE0. The next
function, 0x000BE1B0, is the destructor of CPlayerMarker (CPlayerMarker).
*/

#include "CStageHitEffect.hpp"
#include "CStageRegions.hpp"
#include "Files.hpp"

// Address: 0x000BD8D0
// Status: matching
// Makes the object for a placement: the record, the model, a
// collision sphere of the record's radius and, for a record with a collision
// file, the collision object. Without a placement it deletes itself.
CStageHitEffect::CStageHitEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->effect = -1;
	this->effect2 = -1;
	this->region = -1;
	this->drawn = 0;
	this->visible = 1;
	this->model = NULL;
	this->spare2_MAYBE = 0;
	this->collider.parts = NULL;
	this->regionValue = 0.0f;
	this->spare3_MAYBE = 0;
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
		StageHitEffectRecord * table = (StageHitEffectRecord *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 5, 8);
		this->data = table[entry];
		int j = 0;
		do {
			this->angles[j] = 0;
			this->scale[j] = 1.0f;
			j++;
		} while (j < 3);
		this->position.x = 0.0f;
		this->position.y = 0.0f;
		this->position.z = 0.0f;
		this->colliderOffset.x = 0.0f;
		this->colliderOffset.y = 0.0f;
		this->colliderOffset.z = 0.0f;
		this->state = 0;
		this->spare4_MAYBE = 0;
		this->spare1_MAYBE = 0;
		this->alpha = 0xFF;
		if (this->data.modelKey != -1) {
			this->model = (Progress *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 2, this->data.modelKey);
			if (this->model != NULL) {
				this->radius = this->model->meshes->sphere.w;
			} else {
				this->state = 10;
			}
		}
		this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
		this->collider.parts->type = 3;
		this->collider.parts->subtype = 0;
		this->collider.parts->sphere.w = this->data.radius;
		this->collider.partCnt = 1;
		if (this->data.collisionKey != -1) {
			this->collisionTree = (CollisionTreeNode *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 4, this->data.collisionKey);
			this->collisionObject = g_collisionManager.MakeObject(this->collisionTree, -1);
			this->collisionEntry.collision = this->collisionObject;
		}
	}
}

// Folded into the identical body at 0x000AE660.
inline void CStageHitEffect::DrawListEvent(unsigned phase) {
	StageObjectManagerView * action = (StageObjectManagerView *)g_lpActMan->GetAction((eACTID)0xEB);
	if (action == NULL || action->drawEnabled_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x000BDAE0
// Status: matching
// Lets the manager 0xE8 drop the effects and the collision manager the
// collision object.
CStageHitEffect::~CStageHitEffect() {
	CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (tags != NULL) {
		if (this->effect != -1) {
			tags->StopEmission(this->effect);
		}
		if (this->effect2 != -1) {
			tags->StopEmission(this->effect2);
		}
	}
	if (this->data.collisionKey != -1) {
		g_collisionManager.RemoveNode(this->collisionObject);
	}
}

// Address: 0x000BDBA0
// Status: matching
// State 0 sets the object up at its placement (retired at once for a record
// with bit 29) and goes on as state 1, which queues the sphere once the
// object was drawn and is visible. State 3 (hit) queues it every frame.
void CStageHitEffect::Exec0Default() {
	switch (this->state) {
	case 3:
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		if (this->data.collisionKey != -1) {
			g_collisionManager.registerObjectCollisions(&this->collisionEntry);
		}
		break;
	case 0:
		this->position.x = this->placement.position.x;
		this->position.y = this->placement.position.y;
		this->position.z = this->placement.position.z;
		this->angles[0] = this->placement.angles[0];
		this->angles[1] = this->placement.angles[1];
		this->angles[2] = this->placement.angles[2];
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->spherePosition.x = this->placement.position.x;
		this->spherePosition.y = this->placement.position.y;
		this->spherePosition.z = this->placement.position.z;
		this->homePosition.x = this->placement.position.x;
		this->state = 1;
		this->homePosition.y = this->placement.position.y;
		this->homePosition.z = this->placement.position.z;
		this->colliderOffset.x = 0.0f;
		this->colliderOffset.y = 0.0f;
		this->colliderOffset.z = 0.0f;
		this->spare4_MAYBE = 0;
		this->visibility = 0;
		this->depth = 0.0f;
		this->alpha = 0xFF;
		if (this->data.effectKey2 != -1) {
			CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
			if (tags != NULL) {
				this->effect2 = tags->CreateEffect(this->data.effectKey2, &this->position, NULL);
			}
		}
		if (this->data.flags & 0x20000000) {
			this->state = 10;
			return;
		}
		this->collider.parts->sphere.x = this->spherePosition.x;
		this->collider.parts->sphere.y = this->spherePosition.y;
		this->collider.parts->sphere.z = this->spherePosition.z;
		this->collider.parts->offset = this->colliderOffset;
		this->sphereQuery.collider = &this->collider;
		this->sphereQuery.mask2 = 3;
		this->sphereQuery.mask1 = 0x800;
		if (this->data.collisionKey != -1) {
			PushMatrix();
			IdentityMatrix();
			SetTranslateTransformedCoord(&this->placement.position.x);
			RotateCoord(this->placement.angles, 0);
			ScaleCoord(this->placement.scale);
			g_collisionManager.PoseObject(this->collisionObject);
			g_collisionManager.PoseObject(this->collisionObject);
			PopMatrix();
		}
		this->region = g_stageRegions.FindRegion(&this->position, this->region);
		this->regionValue = g_stageRegions.GetRegionValue(&this->position, this->region);
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
			if (this->data.collisionKey != -1) {
				g_collisionManager.registerObjectCollisions(&this->collisionEntry);
			}
		}
		break;
	}
}

// Folded into the identical bodies at 0x000AEE80, 0x000B3DE0 and 0x000AECC0.
inline void CStageHitEffect::Exec1Event() {
	this->Exec1Default();
}

inline void CStageHitEffect::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageHitEffect::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000BDE30
// Status: matching
// State 1 waits for a contact with the stage that pushes the collider and
// then makes the effect (or moves the one made earlier) and goes to state 3;
// state 3 goes back to 1 once nothing pushes any more and stops the effect.
// Pass-through spin on the result list: the original loops forever on a
// result whose type is neither 0 nor 1.
void CStageHitEffect::Exec1Default() {
	CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
	switch (this->state) {
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
			ColliderResult * hit = this->sphereQuery.results;
			while (hit != NULL) {
				if (hit->otherType == 0 || hit->otherType == 1) {
					if (vNorm(&hit->otherOffset) > 0.01f) {
						D3DVECTOR at;
						at.x = this->position.x;
						at.y = this->position.y + this->data.effectHeight;
						at.z = this->position.z;
						if (tags != NULL && this->data.effectKey != -1) {
							if (!(this->data.flags & 0x80000000)) {
								if (this->effect != -1) {
									tags->SetDirection(this->effect, &at);
									tags->RestartEffect(this->effect, 0);
								} else {
									this->effect = tags->CreateEffect(this->data.effectKey, &at, NULL);
								}
							} else {
								tags->CreateEffect(this->data.effectKey, &at, NULL);
							}
						}
						this->state = 3;
					}
					break;
				}
				hit = hit->next;
			}
		}
		break;
	case 3: {
		ColliderResult * hit = this->sphereQuery.results;
		if (hit != NULL) {
			do {
				if (hit->otherType == 0) {
					break;
				}
			} while (hit->otherType != 1);
			if ((this->data.flags & 0x40000000) || vNorm(&hit->otherOffset) > 0.01f) {
				break;
			}
		}
		if (!(this->data.flags & 0x80000000) && tags != NULL && this->effect != -1) {
			tags->RestartEffect(this->effect, 1);
		}
		this->state = 1;
		break;
	}
	}
	this->drawn = 0;
	this->visible = 0;
}

// Address: 0x000BDFD0
// Status: matching
// Draw list: phase 2 places the model (and the action takes its depth),
// phase 3 draws it with alpha blending on.
void CStageHitEffect::DrawListDefault(unsigned phase) {
	if (this->region != -1 && g_stageRegions.IsRegionMarked(this->region)) {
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
				this->model->stage1AlphaOffset = this->regionValue;
				this->model->Draw(0, 0);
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
			if (this->model != NULL) {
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
			} else {
				this->visible = 1;
			}
			break;
		}
	}
}

// Folded into the identical body at 0x000B3DE0.
inline void CStageHitEffect::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000BE190
// Status: matching
// CStageHitEffect::`scalar_deleting_destructor', generated with the vtable.
