/* JSRF Decompilation: JSRF/Stage/CStageParentObject.cpp
Object 0x000AF090-0x000AFEDD (vtable 0x001CD7B0, CStageParentObject): the constructor,
destructor, Exec0Default, Exec1Default, DrawListDefault and the scalar deleting
destructor, generated with the vtable.
*/

#include <string.h>
#include "CStageParentObject.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"

// Address: 0x000AF090
// Status: matching
// Quality: stand-in (a float local assigned for each angle in turn keeps the negations and the order of later stores)
// Every angle of the loop goes through the float local `degrees`: for the
// negated ones it keeps fchs (written inline, VC7 folds -x * c into x * -c);
// for the z angles it renumbers VC7's temporaries so that the stores of
// spawn.placement.position.y and .z sink below the pushes of GetRotationCoord
// as in the original (field order, a structure copy or a loop copy do not).
// Copies the placement and the record it selects, places the object and
// makes its model and collider. Then it places every entry of the record's
// list relative to itself (the record's offset and rotation, then the entry's)
// and hands the placements of each kind (0, 2, 7) to the factory MakeStageObjects,
// marking every object made. Without a placement or a model the action
// deletes itself.
CStageParentObject::CStageParentObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->drawn = 0;
	this->visible = 1;
	this->model = NULL;
	this->boxCollider.parts = NULL;
	this->collider.parts = NULL;
	this->madeActionIDs_MAYBE = NULL;
	this->regionHandle = -1;
	this->regionValue = 0.0f;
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
		ParentRecord * table = (ParentRecord *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 5, 0xC);
		this->data = table[entry];
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->placement.position.x);
		RotateCoord(this->placement.angles, 0);
		SetTranslateTransformedCoord(&this->data.offset.x);
		D3DVECTOR4 position;
		GetTranslate(&position.x);
		GetRotationCoord(this->angles, 0);
		PopMatrix();
		this->position.x = position.x;
		this->position.y = position.y;
		this->position.z = position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->state = 0;
		this->stateFrames_MAYBE = 0;
		this->hitCount_MAYBE = 0;
		this->alpha = 0xFF;
		this->soundHandle = -1;
		this->model = (Progress *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.modelKey);
		if (this->model != NULL) {
			this->radius = this->model->meshes->sphere.w;
			if (this->data.boxKey != -1) {
				this->boxTemplate = (ColliderBoxPart *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 7, this->data.boxKey);
				this->boxCollider.parts = (ColliderBoxPart *)operator new(sizeof(ColliderBoxPart));
				this->boxCollider.parts->type = 3;
				this->boxCollider.parts->subtype = 0;
				this->boxCollider.partCnt = 1;
			} else {
				this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
				this->collider.parts->type = 3;
				this->collider.parts->subtype = 0;
				this->collider.parts->sphere.w = this->radius;
				this->collider.partCnt = 1;
			}
			StageObjectPlacement * placements0 = NULL;
			StageObjectPlacement * placements2 = NULL;
			StageObjectPlacement * placements7 = NULL;
			this->actIDs0 = (eACTID)-1;
			this->actIDs2 = (eACTID)-1;
			this->actIDs7 = (eACTID)-1;
			this->count0 = 0;
			this->count2 = 0;
			this->count7 = 0;
			this->madeActionIDs_MAYBE = (DWORD *)operator new(3 * sizeof(DWORD));
			memset(this->madeActionIDs_MAYBE, 0, 3 * sizeof(DWORD));
			CActBase * mission = g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
			this->entries = (ChildEntry *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 6, this->data.entriesKey);
			UINT i;
			for (i = 0; i < this->data.entryCount; i++) {
				switch (this->entries[i].kind) {
				case 0:
					this->count0++;
					break;
				case 2:
					this->count2++;
					break;
				case 7:
					this->count7++;
					break;
				}
			}
			if (this->count0 > 0) {
				placements0 = (StageObjectPlacement *)operator new(this->count0 * sizeof(StageObjectPlacement));
			}
			if (this->count2 > 0) {
				placements2 = (StageObjectPlacement *)operator new(this->count2 * sizeof(StageObjectPlacement));
			}
			if (this->count7 > 0) {
				placements7 = (StageObjectPlacement *)operator new(this->count7 * sizeof(StageObjectPlacement));
			}
			if (mission != NULL) {
				this->count0 = 0;
				this->count2 = 0;
				this->count7 = 0;
				for (i = 0; i < this->data.entryCount; i++) {
					StageObjectSpawn spawn;
					float degrees;
					spawn.kind = this->entries[i].kind;
					spawn.placement.id = this->entries[i].id;
					PushMatrix();
					SetTranslateTransformedCoord(&this->position.x);
					RotateCoord(this->angles, 0);
					SetTranslateTransformed(this->data.childOffset.x, this->data.childOffset.y, -this->data.childOffset.z);
					degrees = -this->data.angles[0];
					RotateX((int)(degrees * 182.04445f));
					degrees = -this->data.angles[1];
					RotateY((int)(degrees * 182.04445f));
					degrees = this->data.angles[2];
					RotateZ((int)(degrees * 182.04445f));

					SetTranslateTransformed(this->entries[i].offset.x, this->entries[i].offset.y, -this->entries[i].offset.z);
					degrees = -this->entries[i].angles[0];
					RotateX((int)(degrees * 182.04445f));
					degrees = -this->entries[i].angles[1];
					RotateY((int)(degrees * 182.04445f));
					degrees = this->entries[i].angles[2];
					RotateZ((int)(degrees * 182.04445f));
					GetTranslate(&position.x);
					spawn.placement.position.x = position.x;
					spawn.placement.position.y = position.y;
					spawn.placement.position.z = position.z;
					GetRotationCoord(spawn.placement.angles, 0);
					PopMatrix();
					spawn.placement.scale[0] = 1.0f;
					spawn.placement.scale[1] = 1.0f;
					spawn.placement.scale[2] = 1.0f;
					switch (this->entries[i].kind) {
					case 0:
						placements0[this->count0] = spawn.placement;
						this->count0++;
						break;
					case 2:
						placements2[this->count2] = spawn.placement;
						this->count2++;
						break;
					case 7:
						placements7[this->count7] = spawn.placement;
						this->count7++;
						break;
					}
				}
			}
			if (placements0 != NULL) {
				this->actIDs0 = MakeStageObjects(this, 0, placements0, this->count0);
				for (i = 0; i < this->count0; i++) {
					CFallingStageObjects * objects = (CFallingStageObjects *)g_lpActMan->GetAction(this->actIDs0);
					if (objects != NULL) {
						objects->SetFlags(i, 0, 0x8000000, TRUE);
					}
				}
				delete placements0;
			}
			if (placements2 != NULL) {
				this->actIDs2 = MakeStageObjects(this, 2, placements2, this->count2);
				for (i = 0; i < this->count2; i++) {
					CSparks * objects = (CSparks *)g_lpActMan->GetAction(this->actIDs2);
					if (objects != NULL) {
						objects->SetObjectFlags(i, 0, 0x10000000, TRUE);
					}
				}
				delete placements2;
			}
			if (placements7 != NULL) {
				this->actIDs7 = MakeStageObjects(this, 7, placements7, this->count7);
				for (i = 0; i < this->count7; i++) {
					CBouncingStageObjects * objects = (CBouncingStageObjects *)g_lpActMan->GetAction(this->actIDs7);
					if (objects != NULL) {
						objects->SetFlagBits(i, 0, 0x400000, TRUE);
					}
				}
				delete placements7;
			}
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000AF790
// Status: matching
// Frees the colliders, then deletes the three objects the action made (the
// actions listed in madeActionIDs_MAYBE) and the list.
CStageParentObject::~CStageParentObject() {
	if (this->boxCollider.parts != NULL) {
		delete this->boxCollider.parts;
	}
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->madeActionIDs_MAYBE != NULL) {
		for (int i = 0; i < 3; i++) {
			eACTID id = (eACTID)this->madeActionIDs_MAYBE[i];
			if (id != 0) {
				CActBase * action = g_lpActMan->GetAction(id);
				if (action != NULL) {
					action->SetDelete(action);
					action->SetDeleteChild(action->m_lpChild);
				}
			}
		}
		delete this->madeActionIDs_MAYBE;
	}
}

// Slot 6: folded into the identical body at 0x000AE660 (CClothStageObject)
inline void CStageParentObject::DrawListEvent(unsigned phase) {
	StageObjectManagerView * action = (StageObjectManagerView *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawEnabled_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

// Slots 12 and 15: the folded body at 0x000B3DE0 (CActBase::callDrawDefault)
inline void CStageParentObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageParentObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000AF860
// Status: matching
// State 0 sets the object up at its position (the collider follows the
// position, or the box follows the placement's matrix) and goes on as state
// 1, which queues the box or the sphere once the object was drawn and is
// visible (drawn, visible).
void CStageParentObject::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->sphereCenter.x = this->position.x;
		this->sphereCenter.y = this->position.y;
		this->sphereCenter.z = this->position.z;
		this->homePosition_MAYBE.x = this->position.x;
		this->homePosition_MAYBE.y = this->position.y;
		this->homePosition_MAYBE.z = this->position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->alpha = 0xFF;
		this->stateFrames_MAYBE = 0;
		this->visibility = 0;
		this->depth = 0.0f;
		if (this->data.boxKey != -1) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			for (int i = 0; i < 8; i++) {
				TransformVertex(&this->boxCollider.parts->corners[i].x, &this->boxTemplate->corners[i].x);
			}
			PopMatrix();
			this->boxCollider.parts->centre = this->velocity;
			this->boxQuery.mask2 = 1;
			this->boxQuery.mask1 = 0x800;
			this->boxQuery.collider = &this->boxCollider;
		} else {
			g_collisionManager.SphereColliderBounds(&this->collider);
			this->collider.parts->sphere.x = this->sphereCenter.x;
			this->collider.parts->sphere.y = this->sphereCenter.y;
			this->collider.parts->sphere.z = this->sphereCenter.z;
			this->collider.parts->offset = this->velocity;
			this->sphereQuery.mask2 = 1;
			this->sphereQuery.mask1 = 0x800;
			this->sphereQuery.collider = &this->collider;
		}
		this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
		this->regionValue = g_stageRegions.GetRegionValue(&this->position, this->regionHandle);
		// fall through
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
			if (this->data.boxKey != -1) {
				g_collisionManager.BoxColliderBounds(&this->boxCollider);
				g_collisionManager.addColliderBoxQuery(&this->boxQuery);
			} else {
				g_collisionManager.SphereColliderBounds(&this->collider);
				g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
			}
		}
		break;
	}
}

// Slot 4: folded into the identical body at 0x000AECC0 (CSwingDoors_MAYBE)
inline void CStageParentObject::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000AFA90
// Status: matching
// The float local `length` for the vNorm result only renumbers VC7's
// temporaries: without it the load of entries[i].kind in the loop is
// `mov eax, [eax + ecx]`, where the original has `[ecx + eax]` (no spelling of
// the entry access itself changes it).
// When the first stage contact (type 0) of the box or sphere has some
// strength, throws every object the action made away from it: each gets a
// random direction (the contact's normal turned by up to 22.5 degrees on
// every axis) and a random speed of up to 2.5, handed to the object of its
// kind. Then the action ends (state 10).
void CStageParentObject::Exec1Default() {
	switch (this->state) {
	case 1:
	if (this->drawn != 0 && this->visible != 0) {
		ColliderResult * result;
		if (this->data.boxKey != -1) {
			result = this->boxQuery.results;
		} else {
			result = this->sphereQuery.results;
		}
		for (; result != NULL; result = result->next) {
			if (result->otherType == 0) {
				D3DVECTOR * normal = &result->otherOffset;
				float length = vNorm(normal);
				if (length > 0.01f) {

					UINT index0 = 0;
					UINT index2 = 0;
					UINT index7 = 0;
					for (int i = 0; i < (int)this->data.entryCount; i++) {
						D3DVECTOR direction;
						float degrees;
						PushIdentityMatrix();
						degrees = (g_stageObjectRng.get() - 0.5f) * 45.0f;
						RotateX((int)(degrees * 182.04445f));
						degrees = (g_stageObjectRng.get() - 0.5f) * 45.0f;
						RotateY((int)(degrees * 182.04445f));
						degrees = (g_stageObjectRng.get() - 0.5f) * 45.0f;
						RotateZ((int)(degrees * 182.04445f));
						TransformNormal(&direction.x, &normal->x);
						PopMatrix();
						vProd(&direction, &direction, g_stageObjectRng.get() * 2.5f);
						switch (this->entries[i].kind) {
						case 7: {
							CBouncingStageObjects * objects = (CBouncingStageObjects *)g_lpActMan->GetAction(this->actIDs7);
							if (objects != NULL) {
								objects->SetFlagBits(index7, 1, 0x8000000, TRUE);
								objects->SetVelocityFromDirection(index7, 0, &direction);
								index7++;
							}
							break;
						}
						case 2: {
							CSparks * objects = (CSparks *)g_lpActMan->GetAction(this->actIDs2);
							if (objects != NULL) {
								objects->SetObjectFlags(index2, 1, 0x8000000, TRUE);
								objects->ThrowObject(index2, 0, &direction);
								index2++;
							}
							break;
						}
						case 0: {
							CFallingStageObjects * objects = (CFallingStageObjects *)g_lpActMan->GetAction(this->actIDs0);
							if (objects != NULL) {
								objects->SetFlags(index0, 1, 0x20000000, TRUE);
								objects->Throw(index0, 0, &direction);
							}
							index0++;
							break;
						}
						}
					}
					if (this->data.soundCue != -1) {
						this->soundHandle = PlayObjectSound(this->fileIndex, 0, this->data.soundCue, &this->position, this->soundHandle);
					}
					this->state = 10;
				}
				break;
			}
		}
	}
	break;
	}
	this->drawn = 0;
	this->visible = 0;
}

// Address: 0x000AFD40
// Status: matching
// Pass 2 (and 7) places the model and records whether it is visible; pass 3
// (and 8) draws the model with the matrix stored then.
void CStageParentObject::DrawListDefault(unsigned phase) {
	if (this->regionHandle == -1 || !g_stageRegions.IsRegionMarked(this->regionHandle)) {
		return;
	}
	this->drawn = 1;
	if (this->state != 10) {
		switch (phase) {
		case 3:
		case 8:
			if (this->visibility != 2 && this->visibility != 3 && this->model != NULL) {
				this->model->stage1AlphaOffset = this->regionValue;
				if (this->visibility == 1) {
					this->model->alphaOverride = DepthFade(this->depth);
				}
				if (this->model->alphaOverride != 0.0f) {
					PushMatrix();
					LoadMatrix(this->matrix);
					this->model->Draw(0, 0);
					PopMatrix();
				}
				if (this->visibility == 1) {
					this->model->alphaOverride = -1.0f;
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

// Slot 5: folded into the identical body at 0x000AEE80 (CSwingDoors_MAYBE)
inline void CStageParentObject::Exec1Event() {
	this->Exec1Default();
}

// Address: 0x000AFEC0
// Status: matching
// CStageParentObject::`scalar_deleting_destructor', generated with the vtable.
