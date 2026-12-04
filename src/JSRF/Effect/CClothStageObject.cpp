/* JSRF Decompilation: JSRF/Effect/CClothStageObject.cpp
Object 0x000ADE90-0x000AE6BD: the action CClothStageObject (vtable 0x001CD730).
The constructor, destructor and three methods are followed in the original by
the event slot 6 (0x000AE660, the surviving copy of an inline body that the
linker folded for many classes) and the scalar deleting destructor, both
emitted with the vtable.
*/

#include "CClothStageObject.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"

// Slot 4: folded into the identical body at 0x000AECC0 (CSwingDoors_MAYBE)
void CClothStageObject::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000ADE90
// Status: matching
// The early `add esp, 8` after GetRotationCoord is VC7 flushing deferred
// argument pops before a __fastcall call (PopMatrix).
// Copies the placement and the record it selects, places the model from the
// placement and the record's offset and angles, and makes the model, its
// CClothGrid_MAYBE and the collision sphere. Without a placement or a model
// the action deletes itself.
CClothStageObject::CClothStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->drawn = 0;
	this->visible = 1;
	this->model = NULL;
	this->owned = NULL;
	this->collider.parts = NULL;
	this->regionHandle = -1;
	this->regionValue_MAYBE = 0.0f;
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
		OneModelRecord * table = (OneModelRecord *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 5, 0x11);
		this->data = table[entry];
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->placement.position.x);
		RotateCoord(this->placement.angles, 0);
		SetTranslateTransformedCoord(&this->data.modelOffset.x);
		RotateX((int)(this->data.angles[0] * 182.04445f));
		RotateY((int)(this->data.angles[1] * 182.04445f));
		RotateZ((int)(this->data.angles[2] * 182.04445f));
		D3DVECTOR4 position;
		GetTranslate(&position.x);
		GetRotationCoord(this->angles, 0);
		PopMatrix();
		this->position.x = position.x;
		this->position.y = position.y;
		this->position.z = position.z;
		this->state = 0;
		this->counter_MAYBE = 0;
		this->timer_MAYBE = 0;
		this->alpha = 0xFF;
		this->handle_MAYBE = -1;
		this->model = (Progress *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.modelKey);
		if (this->model != NULL) {
			if (this->data.radius > 0.0f) {
				this->radius = this->data.radius;
			} else {
				this->radius = this->model->meshes->sphere.w;
			}
			this->owned = new CClothGrid_MAYBE(this->model);
			if (this->owned != NULL) {
				this->owned->MakeGrid();
				this->owned->gravity = this->data.gravity;
				this->owned->velocityScale = this->data.velocityScale;
				this->owned->anchorPull = this->data.anchorPull;
				this->owned->windStrength = this->data.windStrength;
				this->owned->winds[0].x = this->data.wind0X;
				this->owned->winds[0].y = this->data.wind0Y;
				this->owned->winds[0].z = this->data.wind0Z;
				this->owned->winds[0].w = 0.0f;
				this->owned->winds[1].x = this->data.wind1X;
				this->owned->winds[1].y = this->data.wind1Y;
				this->owned->winds[1].z = this->data.wind1Z;
				this->owned->winds[1].w = 0.0f;
				this->owned->wobbleStrength = this->data.wobbleStrength;
				this->owned->PlaceNodesOnMeshes();
			}
			this->model->flags &= ~8;
			this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
			this->collider.parts->type = 3;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.w = this->radius;
			this->collider.partCnt = 1;
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000AE220
// Status: matching
CClothStageObject::~CClothStageObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->owned != NULL) {
		delete this->owned;
	}
}

// Address: 0x000AE290
// Status: matching
// State 0 sets the object up at its position and goes on as state 1, which
// queues the collision sphere once the object was drawn and is visible
// (drawn, visible); state 10 deletes the action.
void CClothStageObject::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->spherePosition.x = this->position.x;
		this->spherePosition.y = this->position.y;
		this->spherePosition.z = this->position.z;
		this->restPosition_MAYBE.x = this->position.x;
		this->restPosition_MAYBE.y = this->position.y;
		this->restPosition_MAYBE.z = this->position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->alpha = 0xFF;
		this->counter_MAYBE = 0;
		this->visibility = 0;
		this->depth = 0.0f;
		g_collisionManager.SphereColliderBounds(&this->collider);
		this->collider.parts->sphere.x = this->spherePosition.x;
		this->collider.parts->sphere.y = this->data.sphereHeight + this->spherePosition.y;
		this->collider.parts->sphere.z = this->spherePosition.z;
		this->collider.parts->offset = this->velocity;
		this->sphereQuery.mask2 = 3;
		this->sphereQuery.mask1 = 0x800;
		this->sphereQuery.collider = &this->collider;
		this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
		this->regionValue_MAYBE = g_stageRegions.GetRegionValue(&this->position, this->regionHandle);
		// fall through
	case 1:
		if (this->drawn != 0 && this->visible != 0) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		break;
	case 10:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000AE430
// Status: matching
// In state 8, or in state 1 once drawn and visible, hands the first stage
// contact of the sphere (its point scaled by the radius, in model space) to
// the CClothGrid_MAYBE; then updates the CClothGrid_MAYBE at the object's
// position.
void CClothStageObject::Exec1Default() {
	switch (this->state) {
	case 1:
		if (this->drawn == 0 || this->visible == 0) {
			break;
		}
		// fall through
	case 8: {
		ColliderResult * result;
		for (result = this->sphereQuery.results; result != NULL; result = result->next) {
			if (result->otherType == 0) {
				D3DVECTOR point;
				D3DVECTOR contact;
				struct {
					D3DVECTOR point;
					float     depth;
				} record;
				vProd(&contact, (D3DVECTOR *)&result->normal.x, this->radius);
				PushMatrix();
				SetTranslateTransformedCoord(&this->collider.parts->sphere.x);
				RotateCoord(this->angles, 0);
				ScaleCoord(this->scale);
				TransformVertex(&point.x, &contact.x);
				record.point.x = point.x;
				record.point.y = point.y;
				record.point.z = point.z;
				record.depth = result->depth;
				if (this->owned != NULL) {
					this->owned->AddVector(&record);
				}
				PopMatrix();
				break;
			}
		}
		break;
	}
	}
	if (this->owned != NULL) {
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		ScaleCoord(this->scale);
		this->owned->StepNodes();
		PopMatrix();
	}
	this->drawn = 0;
	this->visible = 0;
}

// Address: 0x000AE560
// Status: matching
// Pass 2 places the model and records whether it is visible; pass 3 draws
// the CClothGrid_MAYBE.
void CClothStageObject::DrawListDefault(unsigned phase) {
	if (this->regionHandle == -1 || !g_stageRegions.IsRegionMarked(this->regionHandle)) {
		return;
	}
	this->drawn = 1;
	switch (phase) {
	case 3:
		if (this->visibility != 2 && this->visibility != 3 && this->owned != NULL) {
			if (this->model != NULL) {
				this->model->stage1AlphaOffset = this->regionValue_MAYBE;
			}
			PushMatrix();
			this->owned->DrawModel();
			PopMatrix();
		}
		break;
	case 2:
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		ScaleCoord(this->scale);
		this->visibility = TestModelVisible((Progress *)this->model, &this->depth);
		if (this->visibility != 2 && this->visibility != 3) {
			this->visible = 1;
		}
		PopMatrix();
		this->m_fZ = this->depth;
		break;
	}
}

// Address: 0x000AE660
// Status: matching
// Quality: stand-in (the object manager read through a view struct cast over the action)
// Symbol: ?DrawListEvent@CClothStageObject@@UAEXI@Z
// Slot 6: the surviving copy of the identical inline bodies of many classes
// (CFallingStageObjects, CSparks, CSwingDoors_MAYBE and others). Draws only without
// the action of eACTID 0xEB or while its member 0xA4 is set.
inline void CClothStageObject::DrawListEvent(unsigned phase) {
	StageObjectManagerView * action = (StageObjectManagerView *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawEnabled_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x000AE6A0
// Status: matching
// CClothStageObject::`scalar_deleting_destructor', generated with the vtable.

// Slot 5: folded into the identical body at 0x000AEE80 (CSwingDoors_MAYBE)
inline void CClothStageObject::Exec1Event() {
	this->Exec1Default();
}

// Slots 12 and 15: the folded body at 0x000B3DE0 (CActBase::callDrawDefault)
inline void CClothStageObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CClothStageObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
