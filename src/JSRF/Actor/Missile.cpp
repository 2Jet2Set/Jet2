/* CMissile: a shot with a trail, stopped by the stage */

#include "Missile.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00218E04
static ColliderSpherePart g_missileSphereParts[1] = {
	{ { { 0.0f, 0.0f, -9.0f }, 3.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_EFFECT }
};
// Address: 0x00218E28
static ColliderSphere g_missileSphere = { g_missileSphereParts, 1, { { 0.0f, 0.0f, -9.0f }, 3.0f } };

// Address: 0x00218E40
// Tip of the shot in its own frame, where the trail starts
static D3DVECTOR g_missileTip = { 0.0f, 0.0f, 24.0f };

// Address: 0x00218E4C
MissileState g_missileStates[6] = {
	&CMissile::Start, &CMissile::FlyStraight, &CMissile::HomeIn,
	&CMissile::Burst, &CMissile::FadeTrail, &CMissile::Nop0Arg
};

// Address: 0x00218E64
// Axis of the trail's meshes
static D3DVECTOR g_trailAxis = { 0.0f, 0.0f, 1.0f };

// Address: 0x000E69E0
// Fills the whole trail with the starting point
CMissile::CMissile(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction, int objectId)
	: CActBase(lpParent, ActID, Flags) {
	this->segmentEnd = *position;
	this->segmentStart = *position;
	this->movedPlace = *position;
	this->place = *position;
	this->direction = *direction;
	this->speed = 0.0f;
	g_missionGeometry->TurnTowards(this->angles, direction, 0x8000);
	memcpy(this->segmentAngles, this->angles, sizeof(this->angles));
	this->state = STATE_START;
	this->contactFlags = 0;
	this->counter = 0;
	this->trailIndex = 0;
	this->wobble = 0;
	this->wobbleAngle = 0;
	this->wobbleRoll = (int)(g_fRng.get() * 65536.0f);
	this->objectId = objectId;
	this->fade = 1.0f;
	PushIdentityMatrix();
	TranslateCoord(&this->place);
	RotateY(this->angles[1] + 0x8000);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	D3DVECTOR place;
	TransformVertex(&place, &g_missileTip);
	PopMatrix();
	D3DVECTOR * trail = this->trail;
	for (int i = 0; i < 95; i++) {
		trail[i] = place;
	}
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_HARRIER, 0, 0);
	this->bodyModel = file->models[2];
	this->headModel = file->models[4];
	this->segmentModel = file->models[5];
	this->endModel = file->models[6];
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP | eSURFACE_SLIDE | eSURFACE_WALLRIDE;
	this->body.collider = g_collisionManager.createColliderSphere(&g_missileSphere);
	this->body.results = NULL;
	this->body.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->body.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->handle = -1;
}

// Address: 0x000E7470
// Runs the state, queues the segment and sphere, moves the sound and adds a trail point
void CMissile::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_missileStates[this->state])();
	if (!(this->contactFlags & CONTACT_TOUCHED)) {
		PushIdentityMatrix();
		TranslateCoord(&this->segmentEnd);
		RotateY(this->segmentAngles[1] + 0x8000);
		RotateX(this->segmentAngles[0]);
		RotateZ(this->segmentAngles[2]);
		this->QueueMoveQueries();
		if (g_frame) {
			if (IsSoundPlaying(this->handle)) {
				g_missionPlayer->MoveRequest(this->handle, &this->segmentEnd);
			} else {
				g_missionPlayer->RequestSound(0x2A, 3, &this->segmentEnd);
			}
			TransformVertex(&this->trail[this->trailIndex], &g_missileTip);
			if ((UINT)++this->trailIndex >= 0x5F) {
				this->trailIndex = 0;
			}
		} else {
			// between frames the newest trail point follows the shot
			TransformVertex(&this->trail[this->trailIndex > 0 ? this->trailIndex - 1 : 0x5E], &g_missileTip);
		}
		PopMatrix();
	}
}

// Address: 0x000E7540
void CMissile::Exec1Default() {
	if (!(this->contactFlags & CONTACT_TOUCHED)) {
		this->StopAtContact();
	}
}

// Address: 0x000E7550
// Phase 0 draws the model, 7 takes the sort depth and 8 draws the trail
void CMissile::DrawListDefault(unsigned phase) {
	D3DVECTOR place;
	switch (phase) {
	case eDRAWPHASE_SORTED2:
		this->headModel->alphaOverride = this->fade;
		this->segmentModel->alphaOverride = this->fade;
		this->endModel->alphaOverride = this->fade;
		this->DrawTrail();
		break;
	case eDRAWPHASE_DEPTH2:
		TranslateCoord(&this->segmentEnd);
		TransformVertex(&place, NULL);
		this->m_fZ = place.z;
		break;
	case eDRAWPHASE_OPAQUE1:
		if (!(this->contactFlags & CONTACT_TOUCHED)) {
			TranslateCoord(&this->segmentEnd);
			RotateY(this->segmentAngles[1] + 0x8000);
			RotateX(this->segmentAngles[0]);
			RotateZ(this->segmentAngles[2]);
			this->bodyModel->Draw(0, 0);
		}
		break;
	}
}

// Address: 0x000E7620
// Speeds up to the top speed and homes in on the player
void CMissile::HomeIn() {
	if (this->speed < 1.6203704f) {
		this->speed += 0.027777778f * g_step;
		if (this->speed > 1.6203704f) {
			this->speed = 1.6203704f;
		}
	}
	this->MoveTowardPlayer();
}

// Address: 0x000E6C30
CMissile::~CMissile() {
	StopSound(this->handle);
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000E6CA0
void CMissile::Start() {
	if (!g_frame) return;
	this->counter = 0;
	this->state = STATE_FLY_STRAIGHT;
}

// Address: 0x000E6CC0
// Speeds up to the top speed and flies straight
void CMissile::FlyStraight() {
	if (this->speed < 1.6203704f) {
		this->speed += 0.027777778f * g_step;
		if (this->speed > 1.6203704f) {
			this->speed = 1.6203704f;
		}
	}
	vAddProd(&this->movedPlace, &this->direction, this->speed * g_step);
	this->segmentEnd.x = this->movedPlace.x;
	this->segmentEnd.y = this->movedPlace.y;
	this->segmentEnd.z = this->movedPlace.z;
	if (g_frame && ++this->counter > 0x3C) {
		this->counter = 0;
		this->state = STATE_HOME_IN;
	}
}

// Address: 0x000E6D50
// Bursts (effect kind 1, sound 0x2A)
void CMissile::Burst() {
	MakeExplosion(NULL, &this->place, eEXPLOSION_SMALL);
	this->state = STATE_FADE_TRAIL;
	g_missionPlayer->RequestSound(eSFXFILE_E_HARRI, 4, &this->segmentEnd);
	this->counter = 0;
}

inline void CMissile::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E6D90
// Fades out and deletes itself after a second
void CMissile::FadeTrail() {
	this->fade -= 0.016949153f * g_step;
	if (this->fade < 0.0f) {
		this->fade = 0.0f;
	}
	if (!g_frame) return;
	this->counter++;
	if (this->counter > 0x3C) {
		this->state = STATE_DONE;
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000E6DF0
void CMissile::QueueMoveQueries() {
	D3DVECTOR segment[2];
	segment[0] = this->segmentStart;
	segment[1] = this->segmentEnd;
	g_collisionManager.PointsBounds(&this->query.bounds, segment, 2);
	g_collisionManager.addQuery(&this->query, this->objectId);
	g_collisionManager.TransformSphereCollider(this->body.collider, &g_missileSphere);
	g_collisionManager.addColliderSphereQuery(&this->body);
}

// Address: 0x000E6E80
// Stops at the first contact along the move
void CMissile::StopAtContact() {
	SegmentHits probe;
	void * hit;
	if (this->body.results == NULL) {
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			if (g_collisionManager.TraceSegment(&this->query.results, &this->segmentStart, &this->segmentEnd, &probe, eSURFACEMASK_ALL, -1)) {
				if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
					this->movedPlace = ((SegmentStageHit *)hit)->point;
				} else {
					this->movedPlace = ((SegmentObjectHit *)hit)->point;
				}
				DWORD flags = this->contactFlags | CONTACT_TOUCHED;
				this->state = STATE_BURST;
				this->contactFlags = flags;
			}
		}
	} else {
		DWORD flags = this->contactFlags | CONTACT_TOUCHED;
		this->state = STATE_BURST;
		this->contactFlags = flags;
	}
	this->place = this->movedPlace;
	this->segmentStart = this->segmentEnd;
}

// Address: 0x000E6F70
// Draws a head model (0x538) at the newest point, the 19 meshes of the segment model (0x53C) along the trail five
// times, each turned from g_trailAxis to its segment, and an end model (0x540)
void CMissile::DrawTrail() {
	int newest = this->trailIndex - 1;
	if (newest < 0) {
		newest = 0x5E;
	}
	int older = newest - 1;
	if (older < 0) {
		older = 0x5E;
	}
	CModel * model = this->segmentModel;
	UINT drawn = 0;
	MGLROTATE rotation;
	D3DVECTOR direction;
	rotation.angle = 0;
	rotation.axis.x = 0.0f;
	rotation.axis.y = 1.0f;
	rotation.axis.z = 0.0f;
	vDiff(&direction, &this->trail[older], &this->trail[newest]);
	vNormalized(&direction, &direction);
	float cosine = vDot(&direction, &g_trailAxis);
	if (FAbs(cosine) < 0.999f) {
		vVecProd(&rotation.axis, &g_trailAxis, &direction);
		vNormalized(&rotation.axis, &rotation.axis);
		rotation.angle = ACos(cosine);
	} else if (cosine < 0.0f) {
		rotation.angle = 0x8000;
	}
	PushMatrix();
	TranslateCoord(&this->trail[newest]);
	Rotate(&rotation);
	StoreMatrix(&model->matrices[19]);
	this->headModel->Draw(0, 0);
	PopMatrix();
	do {
		PushMatrix();
		model->LoadMeshMatrix(0x13);
		StoreMatrix(&model->matrices[0]);
		PopMatrix();
		for (UINT mesh = 1; mesh < 20; mesh++) {
			BOOL turn = TRUE;
			if (drawn < 0x5E) {
				vDiff(&direction, &this->trail[older], &this->trail[newest]);
				// a defect: a length is never negative, so two points in the same place count as well
				turn = vNormalizedEx(&direction, &direction) >= 0.0f;
			}
			if (turn) {
				cosine = vDot(&direction, &g_trailAxis);
				if (FAbs(cosine) < 0.999f) {
					vVecProd(&rotation.axis, &g_trailAxis, &direction);
					vNormalized(&rotation.axis, &rotation.axis);
					rotation.angle = ACos(cosine);
				} else if (cosine < 0.0f) {
					rotation.axis.x = rotation.axis.z = 0.0f;
					rotation.axis.y = 1.0f;
					rotation.angle = 0x8000;
				} else {
					rotation.axis.x = rotation.axis.z = 0.0f;
					rotation.axis.y = 1.0f;
					rotation.angle = 0;
				}
			}
			PushMatrix();
			TranslateCoord(&this->trail[newest]);
			Rotate(&rotation);
			TranslateNegativeCoord(&model->meshes[mesh].placement.position);
			StoreMatrix(&model->matrices[mesh]);
			PopMatrix();
			drawn++;
			if (--newest < 0) {
				newest = 0x5E;
			}
			if (--older < 0) {
				older = 0x5E;
			}
		}
		model->SetShaderConstants();
		model->DrawAt(model);
	} while (drawn < 0x5F);
	PushMatrix();
	model->LoadMeshMatrix(0x13);
	this->endModel->Draw(0, 0);
	PopMatrix();
}

// Address: 0x000E7260
// Turns toward the player, moves and wobbles: a sine of 0x524 times 20, along the direction turned by 0x528
void CMissile::MoveTowardPlayer() {
	D3DVECTOR toPlayer;
	D3DVECTOR vector;
	vDiff(&toPlayer, &g_missionPlayer->playerPosition, &this->place);
	g_missionGeometry->TurnTowards(this->angles, &toPlayer, TickWhole(TickRest(this, 0), 0x111));
	g_missionGeometry->DirectionFromAngles(this->angles, &this->direction);
	vAddProd(&this->movedPlace, &this->direction, this->speed * g_step);
	vector.x = 0.0f;
	vector.y = 1.0f;
	vector.z = 0.0f;
	PushIdentityMatrix();
	RotateY(this->angles[1] + 0x8000);
	RotateX(this->angles[0]);
	RotateZ(this->wobbleRoll);
	TransformNormal(&vector, &vector);
	PopMatrix();
	vProd(&vector, &vector, this->wobble);
	vSum(&this->segmentEnd, &this->movedPlace, &vector);
	this->wobbleAngle += TickWhole(TickRest(this, 1), 0x36);
	// take the random number on a frame only
	if (this->wobbleAngle >= 0x8000 && g_frame) {
		this->wobbleAngle = 0;
		this->wobbleRoll += 0x6000 - (int)(g_fRng.get() * -16384.0f);
		this->wobbleRoll &= 0xFFFF;
	}
	this->wobble = Sin(this->wobbleAngle) * 20.0f;
	vDiff(&vector, &this->segmentEnd, &this->segmentStart);
	g_missionGeometry->TurnTowards(this->segmentAngles, &vector, 0x8000);
}

inline void CMissile::Nop0Arg() {
}

// Address: 0x000E73D0
void __cdecl SpawnMissile(D3DVECTOR * position, D3DVECTOR * direction, int id) {
	CActBase * parent = g_lpActMan->GetAction(eACTID_MISSION);
	new CMissile(parent, eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_OPAQUE1 | eACTFLAG_SORTED2), position, direction, id);
}

inline void CMissile::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
