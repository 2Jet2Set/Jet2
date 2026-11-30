/* JSRF Decompilation: JSRF/CStageCarObject.cpp
Object 0x000BB4C0-0x000BBD0D: the action CStageCarObject (vtable 0x001CDA60).
Evidence for the edges: the constructor (0x000BB4C0) and the destructor
(0x000BB710) store vtable 0x001CDA60 and share one exception handler block
(the handler at 0x001885f8); slot 0 is the scalar deleting destructor 0x000BBCF0, slots 1
and 3 are 0x000BB7B0 and 0x000BBA40, slots 4 to 6 and 12 to 15 are the folded
bodies at 0x000AECC0, 0x000AEE80, 0x000AE660 and 0x000B3DE0. The previous
function, 0x000BB440, belongs to the object of CStageObjectManager (it makes
CStageSpawnGroup, whose vtable is stored there). The next function, 0x000BBD10, is
the constructor of the action with vtable 0x001CDAA0 (CBouncingStageObjects), which
stores its own vtable and has its own exception handler block.
*/

#include "CStageCarObject.hpp"
#include "CStageRegions.hpp"
#include "Files.hpp"

// Address: 0x000BB4C0
// Status: matching
// Reads the placement and the record of the car object file that it selects,
// makes the model and, when the record's collision file exists, a sphere
// collider and the collision object. Without a placement or a model the
// action deletes itself. stageID is kept in stageID; the other two extra
// arguments are unused.
CStageCarObject::CStageCarObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement, int stageID, int unused, int unused2)
	: CActBase(lpParent, ActID, Flags) {
	this->stageID = stageID;
	this->model = NULL;
	this->motion = NULL;
	this->collisionFile = NULL;
	this->collider.parts = NULL;
	this->hasTag = 0;
	this->handle = -1;
	this->frame = 0.0f;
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
		StageCarRecord * table = (StageCarRecord *)FileGet(eFILETYPE_CAROBJ, fileIndex, 7, 2);
		this->data = table[entry];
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
		this->counter_MAYBE = 0;
		this->flags = 0;
		this->alpha = 0xFF;
		this->soundHandle = -1;
		this->model = (Progress *)FileGet(eFILETYPE_CAROBJ, fileIndex, 2, this->data.modelKey);
		if (this->model != NULL) {
			this->model->drawMode = 5;
			if (this->data.radius == 0.0f) {
				this->radius = this->model->meshes->sphere.w;
			} else {
				this->radius = this->data.radius;
			}
			this->collisionFile = (CollisionTreeNode *)FileGet(eFILETYPE_CAROBJ, fileIndex, 5, this->data.modelKey);
			if (this->collisionFile != NULL) {
				this->collision = g_collisionManager.MakeObject(this->collisionFile, -1);
				this->entry.collision = this->collision;
			}
			this->collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
			this->collider.parts->type = 3;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.w = this->data.radiusScale * this->radius;
			this->collider.partCnt = 1;
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000BB710
// Status: matching
CStageCarObject::~CStageCarObject() {
	if (this->collisionFile != NULL) {
		g_collisionManager.RemoveNode(this->collision);
	}
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->hasTag != 0) {
		g_lpTagManager.RemoveTag(this->tagID);
	}
}

// Slots 4 to 6 and 12 to 15: bodies that the linker folded into other objects.
inline void CStageCarObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageCarObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageCarObject::Exec0Event() {
	this->Exec0Default();
}

inline void CStageCarObject::Exec1Event() {
	this->Exec1Default();
}

inline void CStageCarObject::DrawListEvent(unsigned phase) {
	StageObjectManagerView * action = (StageObjectManagerView *)g_lpActMan->GetAction((eACTID)0xEB);
	if (action == NULL || action->drawEnabled_MAYBE != 0) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x000BB7B0
// Status: matching
// State 0 places the object and makes its collider; state 1 keeps the
// handle of its position and registers the collision file each frame
// (state 3 only registers); state 4 fades the object out and returns to
// state 0; state 10 deletes it. The test of bit 30 after setting it in state
// 1 is dead code that the original keeps.
void CStageCarObject::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		this->position.x = this->placement.position.x;
		this->position.y = this->placement.position.y;
		this->position.z = this->placement.position.z;
		this->angles[0] = this->placement.angles[0];
		this->angles[1] = this->placement.angles[1];
		this->angles[2] = this->placement.angles[2];
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->previous.x = this->placement.position.x;
		this->previous.y = this->placement.position.y;
		this->previous.z = this->placement.position.z;
		this->startPosition_MAYBE.x = this->placement.position.x;
		this->startPosition_MAYBE.y = this->placement.position.y;
		this->startPosition_MAYBE.z = this->placement.position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->alpha = 0xFF;
		this->counter_MAYBE = 0;
		this->visibility = 0;
		this->depth = 0.0f;
		g_collisionManager.SphereColliderBounds(&this->collider);
		this->collider.parts->sphere.x = this->previous.x;
		this->collider.parts->sphere.y = this->previous.y;
		this->collider.parts->sphere.z = this->previous.z;
		this->collider.parts->offset = this->velocity;
		this->sphereQuery.mask2 = 3;
		this->sphereQuery.mask1 = 0x800;
		this->sphereQuery.collider = &this->collider;
		PushMatrix();
		IdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		g_collisionManager.PoseObject(this->collision);
		g_collisionManager.PoseObject(this->collision);
		PopMatrix();
		this->handle = g_stageRegions.FindRegion(&this->position, this->handle);
	case 1:
		if (this->handle != -1 && g_stageRegions.IsRegionMarked(this->handle)) {
			if (this->collision->pointCnt > 0) {
				this->flags |= 0x40000000;
				if (!(this->flags & 0x40000000) && this->data.effect != -1) {
					this->soundHandle = PlayObjectSound(this->fileIndex, 0, this->data.effect, &this->position, this->soundHandle);
				}
			} else {
				this->flags &= ~0x40000000;
			}
			g_collisionManager.registerObjectCollisions(&this->entry);
		}
		break;
	case 3:
		g_collisionManager.registerObjectCollisions(&this->entry);
		break;
	case 4:
		this->alpha -= 4;
		if (this->alpha < 0) {
			this->alpha = 0;
			this->state = 0;
		}
		break;
	case 10:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// The chain search of CSysTagManager::FindTag, folded into its identical body
// at 0x0003E720.
inline CSysTagManagerChild * CSysTagManager::find(UINT id) {
	UINT idx = id & 0xFF;
	CSysTagManagerChild * tag = this->byID[idx];
	while (tag != NULL) {
		if (tag->id == id) {
			return tag;
		}
		tag = tag->nextByID;
	}
	return NULL;
}

// Address: 0x000BBA40
// Status: matching
// Pass 2 places the object, stores its matrix and the depth of its model;
// pass 3 draws the model and, for a tag of the object, either the model at
// the tag or at each painted mark, moved towards the mark by the fade (which
// grows when the camera is nearer than 200 and shrinks otherwise).
void CStageCarObject::DrawListDefault(unsigned phase) {
	if (this->handle != -1 && g_stageRegions.IsRegionMarked(this->handle)) {
		switch (phase) {
		case 3: {
			PushMatrix();
			LoadMatrix(this->matrix);
			UINT j = 0;
			if (this->model != NULL) {
				this->model->Draw(this->motion, this->frame);
			}
			PopMatrix();
			if (this->hasTag != 0) {
				CSysTagManagerChild * tag = g_lpTagManager.find(this->tagID);
				if (tag->active != 0) {
					PushMatrix();
					float dist = vDist((D3DVECTOR *)g_lpActMan->m_pCurrentDraw->unknown0x44, &this->tagPosition);
					if (dist < 200.0f) {
						this->fade = this->fade + 0.033333335f;
						if (this->fade > 1.0f) {
							this->fade = 1.0f;
						}
					} else {
						this->fade = this->fade - 0.033333335f;
						if (this->fade < 0.0f) {
							this->fade = 0.0f;
						}
					}
					if (this->fade > 0.0f) {
						for (j = 0; j < tag->GMarkCnt; j++) {
							if (((tag->frontTagState >> j * 3) & 7) == 7) {
								D3DVECTOR position;
								position.x = (tag->marks[j].position.x - this->tagPosition.x) * this->fade + this->tagPosition.x;
								position.y = (tag->marks[j].position.y - this->tagPosition.y) * this->fade + this->tagPosition.y;
								position.z = (tag->marks[j].position.z - this->tagPosition.z) * this->fade + this->tagPosition.z;
								PushMatrix();
								SetTranslateTransformedCoord(&position.x);
								this->tagModel->Draw(this->tagMotion, this->tagFrame);
								PopMatrix();
							}
						}
					} else {
						PushMatrix();
						SetTranslateTransformedCoord(&this->tagPosition.x);
						this->tagModel->Draw(this->tagMotion, this->tagFrame);
						PopMatrix();
					}
					PopMatrix();
				}
			}
			break;
		}
		case 2:
			PushMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			StoreMatrix(this->matrix);
			this->visibility = TestModelVisible((Progress *)this->model, &this->depth);
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

// Address: 0x000BBCF0
// Status: matching
// CStageCarObject::`scalar_deleting_destructor', generated with the vtable.
