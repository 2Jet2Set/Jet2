/* JSRF Decompilation: JSRF/CSoundTrail.cpp
Object 0x000DA1E0-0x000DA93F: the action CSoundTrail (vtable 0x001CE658, 0x6C4
bytes) that leaves a trail of points at the place it was made and a sound that
follows them. Evidence for the edges: the previous object (CStopWalker_MAYBE, the
machine CStopWalker_MAYBE) ends with its last animation state 0x000DA1A0, which only
its table at 0x002173C0 points to; 0x000DA1E0 is the constructor of a new class
(it calls the base constructor and stores the vtable 0x001CE658, exception
handler 0x00188C48), followed by its destructor 0x000DA360 (handler 0x00188C68),
the methods 0x000DA3E0 and 0x000DA5B0, the factory 0x000DA670 (handler
0x00188C8B, allocates 0x6C4 bytes), the scalar deleting destructor 0x000DA6E0
and the slots 0x000DA700 and 0x000DA8D0 with the method 0x000DA710 between
them. The next function, 0x000DA940, stores another vtable (0x001CE6A0) and is
the destructor of the next object (CPlaceList). The data 0x00217480-0x002174B7
(the collider of the points) belongs to this object.
*/

#include <string.h>
#include "CSoundTrail.hpp"

// The collider of a point: one sphere of radius 10
// Address: 0x00217480
static ColliderSpherePart g_trailSphereParts[1] = {
	{ { 0.0f, 10.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, 7, 10 }
};
// Address: 0x002174A4
static ColliderSphere g_trailSphere = { g_trailSphereParts, 1, { 0.0f, 10.0f, 0.0f, 10.0f } };

// Address: 0x000DA1E0
// Status: matching
CSoundTrail::CSoundTrail(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, Flags) {
	this->state = 0;
	this->flags_MAYBE = 0;
	this->counter = 0;
	this->head = 0;
	this->tail = 0;
	this->direction = *direction;
	this->direction.y = 0.0f;
	vNormalized(&this->direction, &this->direction);
	memset(this->points, 0, sizeof(this->points));
	for (int i = 0; i < 0x3C; i++) {
		this->points[i].state = 2;
	}
	this->points[this->head].position = *position;
	D3DVECTOR up;
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
	if (effects != NULL) {
		effects->CreateEffect(0x48, position, &up);
	}
	this->head++;
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0x3F;
	for (int i = 0; i < 0x10; i++) {
		this->spheres[i].collider = g_collisionManager.createColliderSphere(&g_trailSphere);
		this->spheres[i].mask1 = 7;
		this->spheres[i].mask2 = 0x400;
		this->spheres[i].results = NULL;
	}
	this->handle = g_missionPlayer->RequestSound(0x2E, 0xE, position);
}

// Address: 0x000DA360
// Status: matching
CSoundTrail::~CSoundTrail() {
	StopSound(this->handle);
	for (int i = 0; i < 0x10; i++) {
		if (this->spheres[i].collider != NULL) {
			g_collisionManager.freeCollider(this->spheres[i].collider);
		}
	}
}

// Address: 0x000DA3E0
// Status: matching
// Puts the next point of the trail where the segment hits the stage (or at its
// end), makes the effect there and moves the sound.
void CSoundTrail::AddTrailPoint() {
	void * hit;
	D3DVECTOR point;
	D3DVECTOR normal;
	D3DVECTOR * where;
	SegmentHits probe;
	if ((this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) &&
	    g_collisionManager.TraceSegment(&this->query.results, &this->segmentFrom, &this->segmentTo, &probe, 0xFFFF, -1)) {
		if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
			point = ((TrailStageHit *)hit)->point;
			normal = ((TrailStageHit *)hit)->normal;
		} else {
			point = ((TrailObjectHit *)hit)->point;
			normal = ((TrailObjectHit *)hit)->normal;
		}
		this->points[this->head].position = point;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
		if (effects != NULL) {
			effects->CreateEffect(0x48, &point, &normal);
			where = &point;
		} else {
			where = &point;
		}
	} else {
		where = &this->segmentTo;
		normal.x = 0.0f;
		normal.y = 1.0f;
		normal.z = 0.0f;
		this->points[this->head].position = *where;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
		if (effects != NULL) {
			effects->CreateEffect(0x48, where, &normal);
		}
	}
	if (IsSoundPlaying(this->handle)) {
		g_missionPlayer->MoveRequest(this->handle, where);
	} else {
		this->handle = g_missionPlayer->RequestSound(0x2E, 0xE, where);
	}
	this->head++;
	if (this->head >= 0x3C) {
		this->head = 0;
	}
	if (this->head == this->tail) {
		this->points[this->tail].state = 2;
		this->tail++;
		if (this->tail >= 0x3C) {
			this->tail = 0;
		}
	}
}

// Address: 0x000DA5B0
// Status: matching
// tail and head are plain member reads: VC7 merges the repeated reads itself into ebx and ebp, and leaves the reads at the
// bottom of the loops alone. With locals for them it folds the copy of the index into the first test.
// Picks the point of the trail with the lowest state (the oldest wins a tie)
// and moves it on one step: 0 goes to 1, 1 to 4. Returns its index, or -1 when
// there is none (the trail ends then).
int CSoundTrail::PickTrailPoint() {
	UINT index;
	int best = -1;
	UINT lowest = 2;
	for (index = this->tail; index != this->head; ) {
		UINT state = this->points[index].state;
		if (state < lowest) {
			best = index;
			lowest = state;
			index++;
			if (index >= 0x3C) {
				index = 0;
			}
		} else {
			index++;
			if (index >= 0x3C) {
				index = 0;
			}
		}
	}
	if (lowest == 2) {
		for (index = this->tail; index != this->head; ) {
			UINT * slot = &this->points[index].state;
			if (*slot == 2) {
				*slot = 0;
			}
			UINT state = *slot;
			if (state < lowest) {
				best = index;
				lowest = state;
				index++;
				if (index >= 0x3C) {
					index = 0;
				}
			} else {
				index++;
				if (index >= 0x3C) {
					index = 0;
				}
			}
		}
	}
	switch (lowest) {
	default:
		this->state = 1;
		return best;
	case 1:
		this->points[best].state = 4;
		return best;
	case 0:
		this->points[best].state++;
		return best;
	}
}

// Address: 0x000DA670
// Status: matching
// Makes the trail, a child of the mission.
void __cdecl MakeTrail(D3DVECTOR * position, D3DVECTOR * direction) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	new CSoundTrail(mission, (eACTID)-1, (eACTFLAG)0, position, direction);
}

// Address: 0x000DA6E0
// Status: matching
// CSoundTrail::`scalar_deleting_destructor', generated with the vtable.
