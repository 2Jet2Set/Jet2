#include "CSwingDoors_MAYBE.hpp"
#include "../Core/TickRate.hpp"

// Whether the draw list set this flag in the last 60 Hz frame. Drawing sets bit 0 and the frame's last Exec1 moves it
// to bit 1, which the later ticks read.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"

void CSwingDoors_MAYBE::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->ready_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

void CSwingDoors_MAYBE::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

void CSwingDoors_MAYBE::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000AE6C0
// Loads the two models, their motions and the collision sphere for the placement. Deletes itself without a placement
// or either model.
CSwingDoors_MAYBE::CSwingDoors_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->drawn = 0;
	this->visible = 1;
	this->models[0] = NULL;
	this->models[1] = NULL;
	this->motions[0] = NULL;
	this->motions[1] = NULL;
	this->regionHandle = -1;
	this->regionValue_MAYBE = 0.0f;
	this->frames[0] = 0.0f;
	this->frames[1] = 0.0f;
	if (placement == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	this->placement = *placement;
	UINT file = placement->id >> 10;
	if (file < 5) {
		this->fileIndex = file + 1;
	} else {
		this->fileIndex = 0;
	}
	UINT entry = placement->id - (file << 10);
	TwoModelRecord * table = (TwoModelRecord *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 5, 0xB);
	this->data = table[entry];
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->placement.position.x);
	RotateCoord(this->placement.angles, 0);
	SetTranslateTransformedCoord(&this->data.objectOffset.x);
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
	this->axisX_MAYBE = 0.0f;
	this->axisY_MAYBE = 0.0f;
	this->axisZ_MAYBE = 1.0f;
	this->touchSide = 1.0f;
	this->state = 0;
	this->counter_MAYBE = 0;
	this->flags = 0;
	this->alpha = 0xFF;
	this->models[0] = (Progress *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.model0Key);
	this->models[1] = (Progress *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 2, this->data.model1Key);
	if (this->models[0] != NULL && this->models[1] != NULL) {
		if (this->data.radius == 0.0f) {
			this->radius = this->models[0]->meshes->sphere.w;
		} else {
			this->radius = this->data.radius;
		}
		this->motions[0] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 3, this->data.motion0Key);
		this->motions[1] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, 3, this->data.motion1Key);
		this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
		this->collider.parts->type = 3;
		this->collider.parts->subtype = 0;
		this->collider.parts->sphere.w = this->radius;
		this->collider.partCnt = 1;
		return;
	}
	this->SetDelete(this);
	this->SetDeleteChild(this->m_lpChild);
}

// Address: 0x000AE970
CSwingDoors_MAYBE::~CSwingDoors_MAYBE() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
}

// Address: 0x000AE9D0
// States: 0 sets the doors up and falls through to 1, which queues the sphere while visible. 2 plays both motions
// forward (bits 29 and 28 of flags mark their ends) to 3, 4 plays them back to 1, 5 deletes the action. States 2 and
// 3 also queue the sphere.
void CSwingDoors_MAYBE::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case 0:
		this->state = 1;
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->alpha = 0xFF;
		this->counter_MAYBE = 0;
		this->visibility = 0;
		this->depth = 0.0f;
		if (this->collider.parts != NULL) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			this->collider.parts->sphere.x = this->position.x;
			this->collider.parts->sphere.y = this->position.y;
			this->collider.parts->sphere.z = this->position.z;
			this->collider.parts->offset = this->velocity;
			this->sphereQuery.mask2 = 3;
			this->sphereQuery.mask1 = 0x800;
			this->sphereQuery.collider = &this->collider;
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
		this->regionValue_MAYBE = g_stageRegions.GetRegionValue(&this->position, this->regionHandle);
		// fall through
	case 1:
		if (Seen(this->drawn) && this->collider.parts != NULL) {
			g_collisionManager.SphereColliderBounds(&this->collider);
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
		break;
	case 2: {
		// clamp at the last key, past it the pose would turn back toward the first
		this->frames[0] += g_step;
		float frame = this->frames[1] + g_step;
		this->frames[1] = frame;
		float count = this->motions[0]->frames;
		if (this->frames[0] >= count || (g_step != 1.0f && this->frames[0] > count - 1.0f)) {
			this->flags |= 0x20000000;
			this->frames[0] = count - 1.0f;
		}
		count = this->motions[1]->frames;
		if (frame >= count || (g_step != 1.0f && frame > count - 1.0f)) {
			this->flags |= 0x10000000;
			this->frames[1] = count - 1.0f;
		}
		if ((this->flags & 0x20000000) && (this->flags & 0x10000000)) {
			this->state = 3;
		}
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		break;
	}
	case 3:
		g_collisionManager.SphereColliderBounds(&this->collider);
		g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		break;
	case 4: {
		float frame = this->frames[0] -= g_step;
		this->frames[1] -= g_step;
		if (frame <= 0.0f) {
			this->frames[0] = 0.0f;
			this->flags |= 0x20000000;
		}
		if (this->frames[1] <= 0.0f) {
			this->frames[1] = 0.0f;
			this->flags |= 0x10000000;
		}
		if ((this->flags & 0x20000000) && (this->flags & 0x10000000)) {
			this->state = 1;
		}
		break;
	}
	case 5:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000AECC0
inline void CSwingDoors_MAYBE::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000AECD0
// State 1 opens the doors when a contact pushes harder than 0.1, on the side given by the contact and the heading.
// States 2 and 3 start closing them (state 4) once nothing touches them.
void CSwingDoors_MAYBE::Exec1Default() {
	D3DVECTOR forward;
	forward.x = 1.0f;
	forward.y = 0.0f;
	forward.z = 0.0f;
	ColliderResult * result;
	switch (this->state) {
	case 1:
		if (!Seen(this->drawn)) {
			break;
		}
		for (result = this->sphereQuery.results; result != NULL; result = result->next) {
			if ((result->otherType == 0 || result->otherType == 1) && vNorm(&result->otherOffset) > 0.1f) {
				PushIdentityMatrix();
				RotateY(this->angles[1]);
				TransformVertex(&forward.x, &forward.x);
				if (forward.z * result->normal.x - forward.x * result->normal.z < 0.0f) {
					this->touchSide = -1.0f;
				} else {
					this->touchSide = 1.0f;
				}
				PopMatrix();
				this->state = 2;
				this->flags = (this->flags & 0xCFFFFFFF) | 0x40000000;
				PlayObjectSound(this->fileIndex, 0, 0x16, &this->position, -1);
				break;
			}
		}
		break;
	case 2:
	case 3:
		for (result = this->sphereQuery.results; result != NULL; result = result->next) {
			if (result->otherType == 0 || result->otherType == 1) {
				float force = vNorm(&result->otherOffset);
				if (!(this->flags & 0x40000000) && force > 0.01f) {
					this->state = 2;
					this->flags |= 0x40000000;
				} else {
					this->flags |= 0x40000000;
				}
				goto done;
			}
		}
		this->state = 4;
		this->flags &= 0x8FFFFFFF;
		PlayObjectSound(this->fileIndex, 0, 0x16, &this->position, -1);
		break;
	}
done:
	SeenFrameEnd(&this->drawn);
	SeenFrameEnd(&this->visible);
}

// Address: 0x000AEE80
inline void CSwingDoors_MAYBE::Exec1Event() {
	this->Exec1Default();
}

// Address: 0x000AEE90
// Pass 2 stores the matrix and whether it's visible. Pass 3 draws both models, mirrored along z (cull mode switched)
// when touched from the other side.
void CSwingDoors_MAYBE::DrawListDefault(unsigned phase) {
	if (this->regionHandle == -1 || !g_stageRegions.IsRegionMarked(this->regionHandle)) {
		return;
	}
	this->drawn |= 1;
	switch (phase) {
	case 3:
		PushMatrix();
		LoadMatrix(this->matrix);
		if (this->touchSide <= 0.0f) {
			g_pMGameGLInterface->SetCullMode(0);
		}
		if (this->models[0] != NULL) {
			this->models[0]->stage1AlphaOffset = this->regionValue_MAYBE;
			PushMatrix();
			SetTranslateTransformedCoord(&this->data.model0Offset.x);
			if (this->touchSide <= 0.0f) {
				ScaleZ(this->touchSide);
			}
			this->models[0]->Draw(this->motions[0], this->frames[0]);
			PopMatrix();
		}
		if (this->models[1] != NULL) {
			this->models[1]->stage1AlphaOffset = this->regionValue_MAYBE;
			PushMatrix();
			SetTranslateTransformedCoord(&this->data.model1Offset.x);
			if (this->touchSide <= 0.0f) {
				ScaleZ(this->touchSide);
			}
			this->models[1]->Draw(this->motions[1], this->frames[1]);
			PopMatrix();
		}
		if (this->touchSide <= 0.0f) {
			g_pMGameGLInterface->SetCullMode(1);
		}
		PopMatrix();
		break;
	case 2:
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		ScaleCoord(this->scale);
		StoreMatrix(this->matrix);
		this->visibility = TestModelVisible(this->models[0], &this->depth);
		if (this->visibility != 2 && this->visibility != 3) {
			this->visible |= 1;
		}
		PopMatrix();
		this->m_fZ = this->depth;
		break;
	}
}
