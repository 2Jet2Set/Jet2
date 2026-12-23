/* CThrownShot: a shot with a trail, stopped by the stage */

#include "ThrownShot.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00218E04
static ColliderSpherePart g_thrownShotSphereParts[1] = {
	{ { 0.0f, 0.0f, -9.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0x12 }
};
// Address: 0x00218E28
static ColliderSphere g_thrownShotSphere = { g_thrownShotSphereParts, 1, { 0.0f, 0.0f, -9.0f, 3.0f } };

// Address: 0x00218E40
// Tip of the shot in its own frame, where the trail starts
static D3DVECTOR g_thrownShotTip = { 0.0f, 0.0f, 24.0f };

// Address: 0x00218E4C
ThrownShotState g_thrownShotStates[6] = {
	&CThrownShot::State0, &CThrownShot::State1, &CThrownShot::State2,
	&CThrownShot::State3, &CThrownShot::State4, &CThrownShot::Nop0Arg
};

// Address: 0x00218E64
// Axis of the trail's meshes
static D3DVECTOR g_trailAxis = { 0.0f, 0.0f, 1.0f };

// Address: 0x000E69E0
// Fills the whole trail with the starting point
CThrownShot::CThrownShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction, int objectId)
	: CActBase(lpParent, ActID, Flags) {
	this->segmentEnd = *position;
	this->segmentStart = *position;
	this->movedPlace = *position;
	this->place = *position;
	this->direction = *direction;
	this->speed = 0.0f;
	g_missionGeometry->TurnTowards(this->angles, direction, 0x8000);
	memcpy(this->segmentAngles, this->angles, sizeof(this->angles));
	this->state = 0;
	this->contactFlags = 0;
	this->counter = 0;
	this->trailIndex = 0;
	this->wobble = 0;
	this->wobbleAngle = 0;
	this->wobbleRoll_MAYBE = (int)(g_fRng.get() * 65536.0f);
	this->objectId = objectId;
	this->fade = 1.0f;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->place.x);
	RotateY(this->angles[1] + 0x8000);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	D3DVECTOR place;
	TransformVertex(&place.x, &g_thrownShotTip.x);
	PopMatrix();
	D3DVECTOR * trail = this->trail;
	for (int i = 0; i < 95; i++) {
		trail[i] = place;
	}
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 7, 0, 0);
	this->bodyModel = file->models[2];
	this->headModel = file->models[4];
	this->segmentModel = file->models[5];
	this->endModel = file->models[6];
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0x3F;
	this->body.collider = g_collisionManager.createColliderSphere(&g_thrownShotSphere);
	this->body.results = NULL;
	this->body.mask1 = 2;
	this->body.mask2 = 1;
	this->handle = -1;
}

// Address: 0x000E7470
// Runs the state, queues the segment and sphere, moves the sound and adds a trail point
void CThrownShot::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_thrownShotStates[this->state])();
	if (!(this->contactFlags & 1)) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->segmentEnd.x);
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
			TransformVertex(&this->trail[this->trailIndex].x, &g_thrownShotTip.x);
			if ((UINT)++this->trailIndex >= 0x5F) {
				this->trailIndex = 0;
			}
		} else {
			// between frames the newest trail point follows the shot
			TransformVertex(&this->trail[this->trailIndex > 0 ? this->trailIndex - 1 : 0x5E].x, &g_thrownShotTip.x);
		}
		PopMatrix();
	}
}

// Address: 0x000E7540
void CThrownShot::Exec1Default() {
	if (!(this->contactFlags & 1)) {
		this->StopAtContact();
	}
}

// Address: 0x000E7550
// Phase 0 draws the model, 7 takes the sort depth and 8 draws the trail
void CThrownShot::DrawListDefault(unsigned phase) {
	D3DVECTOR place;
	switch (phase) {
	case 8:
		this->headModel->alphaOverride = this->fade;
		this->segmentModel->alphaOverride = this->fade;
		this->endModel->alphaOverride = this->fade;
		this->DrawTrail();
		break;
	case 7:
		SetTranslateTransformedCoord(&this->segmentEnd.x);
		TransformVertex(&place.x, NULL);
		this->m_fZ = place.z;
		break;
	case 0:
		if (!(this->contactFlags & 1)) {
			SetTranslateTransformedCoord(&this->segmentEnd.x);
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
void CThrownShot::State2() {
	if (this->speed < 1.6203704f) {
		this->speed += 0.027777778f * g_step;
		if (this->speed > 1.6203704f) {
			this->speed = 1.6203704f;
		}
	}
	this->MoveTowardPlayer();
}

// Address: 0x000E6C30
CThrownShot::~CThrownShot() {
	StopSound(this->handle);
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000E6CA0
void CThrownShot::State0() {
	if (!g_frame) return;
	this->counter = 0;
	this->state = 1;
}

// Address: 0x000E6CC0
// Speeds up to the top speed and flies straight
void CThrownShot::State1() {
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
		this->state = 2;
	}
}

// Address: 0x000E6D50
// Bursts (effect kind 1, sound 0x2A)
void CThrownShot::State3() {
	MakeMissionObject(NULL, &this->place, 1);
	this->state = 4;
	g_missionPlayer->RequestSound(0x2A, 4, &this->segmentEnd);
	this->counter = 0;
}

inline void CThrownShot::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E6D90
// Fades out and deletes itself after a second
void CThrownShot::State4() {
	this->fade -= 0.016949153f * g_step;
	if (this->fade < 0.0f) {
		this->fade = 0.0f;
	}
	if (!g_frame) return;
	this->counter++;
	if (this->counter > 0x3C) {
		this->state = 5;
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000E6DF0
void CThrownShot::QueueMoveQueries() {
	D3DVECTOR segment[2];
	segment[0] = this->segmentStart;
	segment[1] = this->segmentEnd;
	g_collisionManager.PointsBounds(&this->query.bounds, segment, 2);
	g_collisionManager.addQuery(&this->query, this->objectId);
	g_collisionManager.setupSphereCollider(this->body.collider, &g_thrownShotSphere);
	g_collisionManager.addColliderSphereQuery(&this->body);
}

// Address: 0x000E6E80
// Stops at the first contact along the move
void CThrownShot::StopAtContact() {
	SegmentHits probe;
	void * hit;
	if (this->body.results == NULL) {
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			if (g_collisionManager.TraceSegment(&this->query.results, &this->segmentStart, &this->segmentEnd, &probe, 0xFFFF, -1)) {
				if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
					this->movedPlace = ((SegmentStageHit *)hit)->point;
				} else {
					this->movedPlace = ((SegmentObjectHit *)hit)->tri.point;
				}
				DWORD flags = this->contactFlags | 1;
				this->state = 3;
				this->contactFlags = flags;
			}
		}
	} else {
		DWORD flags = this->contactFlags | 1;
		this->state = 3;
		this->contactFlags = flags;
	}
	this->place = this->movedPlace;
	this->segmentStart = this->segmentEnd;
}

// Address: 0x000E6F70
// Draws a head model (0x538) at the newest point, the 19 meshes of the segment model (0x53C) along the trail five
// times, each turned from g_trailAxis to its segment, and an end model (0x540)
void CThrownShot::DrawTrail() {
	int newest = this->trailIndex - 1;
	if (newest < 0) {
		newest = 0x5E;
	}
	int older = newest - 1;
	if (older < 0) {
		older = 0x5E;
	}
	Progress * model = this->segmentModel;
	UINT drawn = 0;
	MGLROTATE rotation;
	D3DVECTOR direction;
	rotation.angle = 0;
	rotation.axis[0] = 0.0f;
	rotation.axis[1] = 1.0f;
	rotation.axis[2] = 0.0f;
	vDiff(&direction, &this->trail[older], &this->trail[newest]);
	vNormalized(&direction, &direction);
	float cosine = vDot(&direction, &g_trailAxis);
	if (FAbs(cosine) < 0.999f) {
		vVecProd((D3DVECTOR *)rotation.axis, &g_trailAxis, &direction);
		vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
		rotation.angle = ASin(cosine);
	} else if (cosine < 0.0f) {
		rotation.angle = 0x8000;
	}
	PushMatrix();
	SetTranslateTransformedCoord(&this->trail[newest].x);
	Rotate(&rotation);
	StoreMatrix(model->matrices[19].m);
	this->headModel->Draw(0, 0);
	PopMatrix();
	do {
		PushMatrix();
		model->LoadMeshMatrix(0x13);
		StoreMatrix(model->matrices[0].m);
		PopMatrix();
		for (UINT mesh = 1; mesh < 20; mesh++) {
			BOOL turn = TRUE;
			if (drawn < 0x5E) {
				vDiff(&direction, &this->trail[older], &this->trail[newest]);
				turn = vNormalizedEx(&direction, &direction) >= 0.0f;
			}
			if (turn) {
				cosine = vDot(&direction, &g_trailAxis);
				if (FAbs(cosine) < 0.999f) {
					vVecProd((D3DVECTOR *)rotation.axis, &g_trailAxis, &direction);
					vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
					rotation.angle = ASin(cosine);
				} else if (cosine < 0.0f) {
					rotation.axis[0] = rotation.axis[2] = 0.0f;
					rotation.axis[1] = 1.0f;
					rotation.angle = 0x8000;
				} else {
					rotation.axis[0] = rotation.axis[2] = 0.0f;
					rotation.axis[1] = 1.0f;
					rotation.angle = 0;
				}
			}
			PushMatrix();
			SetTranslateTransformedCoord(&this->trail[newest].x);
			Rotate(&rotation);
			TranslateTransformed(model->meshes[mesh].nodeMatrix.m);
			StoreMatrix(model->matrices[mesh].m);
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
void CThrownShot::MoveTowardPlayer() {
	D3DVECTOR toPlayer;
	D3DVECTOR vector;
	vDiff(&toPlayer, &g_missionPlayer->playerPosition, &this->place);
	g_missionGeometry->TurnTowards(this->angles, &toPlayer, TickWhole(TickRest(this, 0), 0x111));
	g_missionGeometry->DirectionFromAngles(this->angles, &this->direction.x);
	vAddProd(&this->movedPlace, &this->direction, this->speed * g_step);
	vector.x = 0.0f;
	vector.y = 1.0f;
	vector.z = 0.0f;
	PushIdentityMatrix();
	RotateY(this->angles[1] + 0x8000);
	RotateX(this->angles[0]);
	RotateZ(this->wobbleRoll_MAYBE);
	TransformNormal(&vector.x, &vector.x);
	PopMatrix();
	vProd(&vector, &vector, this->wobble);
	vSum(&this->segmentEnd, &this->movedPlace, &vector);
	this->wobbleAngle += TickWhole(TickRest(this, 1), 0x36);
	// take the random number on a frame only
	if (this->wobbleAngle >= 0x8000 && g_frame) {
		this->wobbleAngle = 0;
		this->wobbleRoll_MAYBE += 0x6000 - (int)(g_fRng.get() * -16384.0f);
		this->wobbleRoll_MAYBE &= 0xFFFF;
	}
	this->wobble = Sin(this->wobbleAngle) * 20.0f;
	vDiff(&vector, &this->segmentEnd, &this->segmentStart);
	g_missionGeometry->TurnTowards(this->segmentAngles, &vector, 0x8000);
}

inline void CThrownShot::Nop0Arg() {
}

// Address: 0x000E73D0
void __cdecl SpawnThrownShot(D3DVECTOR * position, D3DVECTOR * normal, int id) {
	CActBase * parent = g_lpActMan->GetAction(eACTID_MISSION);
	new CThrownShot(parent, (eACTID)-1, (eACTFLAG)0x104, position, normal, id);
}

inline void CThrownShot::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
