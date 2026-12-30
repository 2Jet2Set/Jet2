/* CTrackCar: a car that follows one of its CCarGroup's tracks */

#include <string.h>
#include "TrackCarMethods.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/TickRate.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Stage/StageObjectHelpers.hpp"

// Address: 0x000AD4B0
CTrackCar::CTrackCar(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, CarSpec * spec, float startDistance)
	: CActBase(lpParent, ActID, Flags) {
	if (spec == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else {
		this->spec = *spec;
		if (((CCarGroup *)lpParent)->group.flags & CarSpec::ONE_LANE) {
			this->spec.flags |= CarSpec::ONE_LANE;
		} else {
			this->spec.flags &= ~CarSpec::ONE_LANE;
		}
		memset(&this->drive, 0, sizeof(this->drive));
		this->drive.flags = CarDrive::NEW;
		this->drive.segmentIndex = 0;
		this->drive.distance = startDistance;
		this->drive.lane = 0;
		this->drive.length = 0.0f;
		this->drive.lookAhead = 0.0f;
		this->model = NULL;
		this->tiltedModel = NULL;
		this->unused_0x48 = 0;
		this->collider.parts = NULL;
		this->regionHandle = -1;
		this->effectHandle = -1;
		this->soundHandle = -1;
		this->state = STATE_NEW;
		this->unused_0xF0 = 0;
		this->ResetCar();
		this->fileIndex = this->spec.id >> 10;
		this->model = (CModel *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, eCAROBJDATA_MODEL1, this->spec.id);
		if (this->model != NULL) {
			this->model->drawMode = eMODELDRAW_WHOLEBYMATERIAL;
			ModelMesh * front = FindNthMesh(this->model->meshes, 1);
			ModelMesh * rear = FindNthMesh(this->model->meshes, 3);
			this->drive.length = FAbs(rear->placement.position.z - front->placement.position.z);
		}
		if (this->model == NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		} else {
			if (this->spec.flags & CarSpec::TILTED_MODEL) {
				this->tiltedModel = (CModel *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, eCAROBJDATA_MODEL2, this->spec.id);
			}
			ObjectCollisionEntry * entry = &this->collisionEntry;
			memset(entry, 0, sizeof(*entry));
			this->collisionFile = (CollisionTreeNode *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, eCAROBJDATA_COLLISIONTREE, this->spec.id);
			if (this->collisionFile != NULL) {
				this->collisionObject = g_collisionManager.MakeObject(this->collisionFile, -1);
				entry->collision = this->collisionObject;
			}
			memset(&this->sphereQuery, 0, sizeof(this->sphereQuery));
			memset(&this->collider, 0, sizeof(this->collider));
			this->collider.parts = new ColliderSpherePart;
			memset(this->collider.parts, 0, sizeof(ColliderSpherePart));
			this->collider.parts->type = eCOLLIDERTYPE_OBJECT;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.radius = this->drive.length * 2.5f;
			this->collider.partCnt = 1;
			memset(&this->boxQuery, 0, sizeof(this->boxQuery));
			memset(&this->box, 0, sizeof(this->box));
			this->boxTemplate = (ColliderBoxPart *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, eCAROBJDATA_BOXPART, this->spec.id);
			if (this->boxTemplate != NULL) {
				this->box.parts = new ColliderBoxPart;
				memset(this->box.parts, 0, sizeof(ColliderBoxPart));
				this->box.parts->type = eCOLLIDERTYPE_SLAM;
				this->box.parts->subtype = 0;
				this->box.partCnt = 1;
			} else {
				this->box.parts = NULL;
			}
			((CCarGroup *)lpParent)->MoveAlongTrack(this);
		}
	}
}

// Address: 0x000ACFB0
CTrackCar::~CTrackCar() {
	if (this->box.parts != NULL) {
		delete this->box.parts;
	}
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->collisionFile != NULL) {
		g_collisionManager.RemoveObject(this->collisionObject);
	}
}

// Address: 0x000AD7C0
// States: 0 sets the queries up, 1 follows the track, 2, 3 and 5 call the owner's helpers, 4 retries the effect every
// 600 frames, 6 asks the owner to remove the car. Then queues the sphere and, while moving, the box collider.
void CTrackCar::Exec0Default() {
	TICK_EVERY(this);
	if (this->model == NULL) {
		return;
	}
	for (int i = 0; i < 3; i++) {
		(&this->previous.x)[i] = (&this->position.x)[i];
		this->prevAngles[i] = this->angles[i];
		this->prevPartAngles[0][i] = this->partAngles[0][i];
		this->prevPartAngles[1][i] = this->partAngles[1][i];
	}
	CCarGroup * owner = (CCarGroup *)this->getParentAction();
	switch (this->state) {
	case STATE_NEW:
		this->ResetCar();
		this->state = STATE_DRIVES;
		if (this->collider.parts != NULL) {
			this->sphereQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY);
			this->sphereQuery.mask1 = 0x800;
			this->sphereQuery.collider = &this->collider;
		}
		if (this->boxTemplate != NULL) {
			this->boxQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY);
			this->boxQuery.mask1 = 1 << eCOLLIDERTYPE_SLAM;
			this->boxQuery.collider = &this->box;
		}
		// fall through
	case STATE_DRIVES:
		owner->MoveAlongTrack(this);
		if (this->drive.flags & CarDrive::NEW) {
			for (int i = 0; i < 3; i++) {
				(&this->previous.x)[i] = (&this->position.x)[i];
			}
			this->drive.flags &= ~CarDrive::NEW;
		}
		this->drive.distance += this->spec.speed * g_step;
		if (this->drive.distance >= (float)owner->tracks[this->drive.lane]->length - this->drive.lookAhead) {
			this->drive.distance = 0.0f;
			this->drive.segmentIndex = 0;
			this->drive.lookAhead = 0.0f;
			this->drive.lane = 0;
			if (this->spec.flags & CarSpec::ONE_WAY) {
				this->state = STATE_ENDS;
				break;
			}
		}
		this->RollWheels();
		break;
	case STATE_CHANGES_LANE:
		this->ChangeLane(owner);
		if (!(this->drive.flags & CarDrive::CHANGES_LANE)) {
			this->state = STATE_DRIVES;
			this->drive.lane = this->drive.lane == 0;
		}
		break;
	case STATE_BRAKES:
		this->Brake(owner);
		if (!(this->drive.flags & CarDrive::BRAKES)) {
			this->drive.flags |= CarDrive::PARKED;
			this->state = STATE_PARKED;
			this->parkedFrames = 0;
		}
		break;
	case STATE_PARKED:
		if (g_frame && ++this->parkedFrames > 600) {
			if (this->spec.soundCue != -1) {
				this->soundHandle = PlayObjectSound(this->fileIndex, 1, this->spec.soundCue, &this->position, this->soundHandle);
			}
			this->parkedFrames = 0;
		}
		break;
	case STATE_ACCELERATES:
		this->Accelerate(owner);
		if (!(this->drive.flags & CarDrive::ACCELERATES)) {
			this->state = STATE_DRIVES;
		}
		break;
	case STATE_ENDS:
		owner->DeleteCarByActID(this->m_ActID);
		break;
	}
	this->velocity.x = this->position.x - this->previous.x;
	this->velocity.y = this->position.y - this->previous.y;
	this->velocity.z = this->position.z - this->previous.z;
	if (g_step != 1.0f) {
		// velocity is per frame, for the contact tests and for whatever the car hits
		this->velocity.x /= g_step;
		this->velocity.y /= g_step;
		this->velocity.z /= g_step;
	}
	this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
	g_collisionManager.SphereColliderBounds(&this->collider);
	this->collider.parts->sphere.centre.x = this->position.x;
	this->collider.parts->sphere.centre.y = this->position.y;
	this->collider.parts->sphere.centre.z = this->position.z;
	this->collider.parts->velocity = this->velocity;
	g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
	PushMatrix();
	IdentityMatrix();
	TranslateCoord(&this->previous);
	RotateCoord(this->prevAngles, 0);
	g_collisionManager.PoseObject(this->collisionObject);
	if (this->boxTemplate != NULL && vNormSquared(&this->velocity) >= 2.0f) {
		for (int i = 0; i < 8; i++) {
			TransformVertex(&this->box.parts->corners[i], &this->boxTemplate->corners[i]);
		}
		this->box.parts->velocity = this->velocity;
		g_collisionManager.BoxColliderBounds(&this->box);
		g_collisionManager.addColliderBoxQuery(&this->boxQuery);
	}
	PopMatrix();
	g_collisionManager.registerObjectCollisions(&this->collisionEntry);
}

// Address: 0x000ADBE0
// Looks for a contact within 20 degrees either side of the heading (0x1C71 is 40 degrees). Returns 1 if it's on the
// side LaneSide expects, 2 if it's on the other side or the car isn't on a track (bit 31 of spec.flags), 0 if none.
UINT CTrackCar::ContactSide(ColliderResult ** results) {
	D3DVECTOR back;
	D3DVECTOR left;
	D3DVECTOR right;
	UINT found = 0;
	back.x = 0.0f;
	back.y = 0.0f;
	back.z = -1.0f;
	int side;
	if (!(this->spec.flags & CarSpec::ONE_LANE)) {
		side = this->LaneSide();
	}
	PushMatrix();
	IdentityMatrix();
	RotateY(this->angles[1] - 0xE38);
	TransformVertex(&left, &back);
	RotateY(0x1C71);
	TransformVertex(&right, &back);
	PopMatrix();
	for (ColliderResult * result = *results; result != NULL; result = result->next) {
		if (result->otherType == eCOLLIDERTYPE_PLAYER || result->otherType == eCOLLIDERTYPE_ENEMY) {
			float cross[2];
			cross[0] = left.z * result->normal.x - left.x * result->normal.z;
			cross[1] = right.x * result->normal.z - right.z * result->normal.x;
			if (cross[0] > 0.0f && cross[1] > 0.0f) {
				if (this->spec.flags & CarSpec::ONE_LANE) {
					return 2;
				}
				if (this->velocity.z * result->normal.x - this->velocity.x * result->normal.z < 0.0f) {
					if (side != 1) {
						return 2;
					}
				} else if (side == 1) {
					return 2;
				}
				found = 1;
			}
		}
	}
	return found;
}

// Address: 0x000ADD20
// State 1: a contact, or the owner's IsBlockedByCar returning 1, starts the effect and state 3. State 4: goes to 5
// once nothing touches the car. State 5: a new contact goes back to 3.
void CTrackCar::Exec1Default() {
	CCarGroup * owner = (CCarGroup *)this->getParentAction();
	switch (this->state) {
	case STATE_ACCELERATES:
		if (this->ContactSide(&this->sphereQuery.results) > 0 || owner->IsBlockedByCar(this) == 1) {
			this->drive.flags = (this->drive.flags & ~CarDrive::ACCELERATES) | CarDrive::BRAKES;
			this->deceleration = vNorm(&this->velocity) * 0.02f;
			this->state = STATE_BRAKES;
		}
		break;
	case STATE_PARKED:
		if (this->ContactSide(&this->sphereQuery.results) == 0 && owner->IsBlockedByCar(this) != 1) {
			this->drive.flags = (this->drive.flags & ~CarDrive::PARKED) | CarDrive::ACCELERATES;
			this->drive.speed = 0.0f;
			this->state = STATE_ACCELERATES;
		}
		break;
	case STATE_DRIVES: {
		UINT contact = this->ContactSide(&this->sphereQuery.results);
		int touched = owner->IsBlockedByCar(this);
		if (touched == 1 || contact > 0) {
			if (touched == 0 && this->spec.soundCue != -1) {
				this->soundHandle = PlayObjectSound(this->fileIndex, 1, this->spec.soundCue, &this->position, this->soundHandle);
			}
			this->drive.flags |= CarDrive::BRAKES;
			this->drive.speed = this->spec.speed;
			this->deceleration = vNorm(&this->velocity) * 0.02f;
			this->state = STATE_BRAKES;
		}
		break;
	}
	}
}

// Address: 0x000AD040
// Phases 0, 3 and 8 pose the parts (wheels turn with the heading offsets) and draw the car and tiltedModel with
// alpha blending. Phases 0, 2, 3, 7 and 8 store the matrix and depth for the next frame.
void CTrackCar::DrawListDefault(unsigned phase) {
	BOOL blend = g_alphaBlendEnabled;
	D3DMATRIX local;
	if (this->regionHandle != -1 && g_stageRegions.IsVisible(this->regionHandle) != 0) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_SORTED2:
			if (this->model != NULL) {
				SET_ALPHA_BLEND(TRUE);
				PushMatrix();
				LoadMatrix(&this->matrix);
				StoreMatrix(&this->model->matrices[0]);
				ModelMesh * node = FindNthMesh(this->model->meshes, 2);
				PushMatrix();
				TranslateCoord(&node->placement.position);
				RotateCoord(this->prevPartAngles[0], 0);
				TranslateNegativeCoord(&node->placement.position);
				StoreMatrix(&this->model->matrices[2]);
				PopMatrix();
				node = FindNthMesh(this->model->meshes, 1);
				PushMatrix();
				TranslateCoord(&node->placement.position);
				RotateCoord(this->prevPartAngles[0], 0);
				TranslateNegativeCoord(&node->placement.position);
				StoreMatrix(&this->model->matrices[1]);
				PopMatrix();
				node = FindNthMesh(this->model->meshes, 3);
				PushMatrix();
				TranslateCoord(&node->placement.position);
				RotateX(this->prevPartAngles[0][0]);
				TranslateNegativeCoord(&node->placement.position);
				StoreMatrix(&this->model->matrices[3]);
				PopMatrix();
				PushMatrix();
				RotateCoord(this->prevPartAngles[1], 0);
				StoreMatrix(&local);
				StoreMatrix(&this->model->matrices[4]);
				PopMatrix();
				this->model->SetShaderConstants();
				this->model->DrawAt(this->model);
				if (this->tiltedModel != NULL) {
					PushMatrix();
					LoadMatrix(&local);
					this->tiltedModel->Draw(0, 0);
					PopMatrix();
				}
				PopMatrix();
				SET_ALPHA_BLEND(blend);
			}
			// fall through
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			PushMatrix();
			TranslateCoord(&this->previous);
			RotateCoord(this->prevAngles, 0);
			ScaleCoord(this->scale);
			StoreMatrix(&this->matrix);
			this->visibility = GetModelVisibility(this->model, &this->depth);
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

// Address: 0x000AD2D0
void CTrackCar::ResetCar() {
	for (int i = 0; i < 3; i++) {
		((float *)&this->position)[i] = 0.0f;
		this->angles[i] = 0;
		this->scale[i] = 1.0f;
		this->partAngles[0][i] = 0;
		this->partAngles[1][i] = 0;
	}
	this->partOffsets[0].x = 0.0f;
	this->partOffsets[0].y = 0.0f;
	this->partOffsets[0].z = 0.0f;
	this->partOffsets[1].x = 0.0f;
	this->partOffsets[1].y = 0.0f;
	this->partOffsets[1].z = 0.0f;
	this->velocity.x = 0.0f;
	this->velocity.y = 0.0f;
	this->velocity.z = 0.0f;
	this->visibility = eMODELVISIBILITY_FULL;
}

// Address: 0x000AD340
// Turns the wheels by the distance moved
void CTrackCar::RollWheels() {
	D3DVECTOR delta;
	delta.x = this->position.x - this->previous.x;
	delta.y = this->position.y - this->previous.y;
	delta.z = this->position.z - this->previous.z;
	float scaled = vNorm(&delta) * 10.0f;
	if (g_step == 1.0f) {
		this->partAngles[0][0] += (int)(scaled * -182.04445f);
	} else {
		// keep the fraction of an angle unit for the next tick
		float * rest = TickRest(this, 0);
		float turn = scaled * -182.04445f + *rest;
		int whole = (int)turn;
		*rest = turn - (float)whole;
		this->partAngles[0][0] += whole;
	}
}

// Address: 0x000AD3A0
// Which side of the line through two lane points the car's next point is on: 0 on the line, else 1 or 2
int CTrackCar::LaneSide() {
	CCarGroup * owner = (CCarGroup *)this->getParentAction();
	D3DVECTOR p[3];
	if (this->drive.lane == 0) {
		owner->PointOnTrackAt(1, this->drive.distance + this->drive.lookAhead, &p[0]);
		owner->PointOnTrackAt(0, this->drive.distance + this->drive.lookAhead, &p[1]);
		owner->PointOnTrackAt(0, this->drive.distance, &p[2]);
	} else {
		owner->PointOnTrackAt(0, this->drive.distance + this->drive.lookAhead, &p[0]);
		owner->PointOnTrackAt(1, this->drive.distance + this->drive.lookAhead, &p[1]);
		owner->PointOnTrackAt(1, this->drive.distance, &p[2]);
	}
	float offset[2][2];   // p[0] and p[1] from p[2], in x and z
	offset[1][0] = p[1].x - p[2].x;
	offset[1][1] = p[1].z - p[2].z;
	offset[0][0] = p[0].x - p[2].x;
	offset[0][1] = p[0].z - p[2].z;
	float side = offset[1][1] * offset[0][0] - offset[0][1] * offset[1][0];
	if (side == 0.0f) {
		return 0;
	}
	if (side > 0.0f) {
		return 1;
	}
	return 2;
}

inline void CTrackCar::Exec0Event() {
	this->Exec0Default();
}

inline void CTrackCar::Exec1Event() {
	this->Exec1Default();
}

inline void CTrackCar::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CTrackCar::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CTrackCar::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
