/* A trail of effects with colliders around them, made by MakeFlameJet */

#include <string.h>
#include "CFlameJet.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x002174CC
// Collider of the effects, one sphere of radius 3
static ColliderSpherePart g_effectSphereParts[1] = {
	{ { { 0.0f, 0.0f, 0.0f }, 3.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_FIRE, eENEMY_FIREKAIJIN }
};
// Address: 0x002174F0
static ColliderSphere g_effectSphere = { g_effectSphereParts, 1, { { 0.0f, 0.0f, 0.0f }, 3.0f } };

// Address: 0x000DAC90
CFlameJet::CFlameJet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	this->state = STATE_EMIT;
	this->flags = 0;
	this->emitFrames = 0;
	this->head = 0;
	this->tail = 0;
	this->toggle = 1;
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP | eSURFACE_SLIDE | eSURFACE_WALLRIDE;
	for (int i = 0; i < 0x10; i++) {
		this->spheres[i].collider = g_collisionManager.createColliderSphere(&g_effectSphere);
		this->spheres[i].mask1 = 7;
		this->spheres[i].mask2 = 1 << eCOLLIDERTYPE_MANIKIN;
		this->spheres[i].results = NULL;
	}
}

// Address: 0x000DAD60
CFlameJet::~CFlameJet() {
	for (int i = 0; i < 0x10; i++) {
		if (this->spheres[i].collider != NULL) {
			g_collisionManager.freeCollider(this->spheres[i].collider);
		}
	}
}

// Address: 0x000DADD0
void CFlameJet::Stop() {
	if (this->state == STATE_EMIT) {
		this->state = STATE_STOPPED;
	}
}

// Address: 0x000DADE0
// Sets the position and velocity of the next effect
void CFlameJet::SetNextEffect(D3DVECTOR * position, D3DVECTOR * velocity) {
	this->effects[this->head].position = *position;
	this->effects[this->head].velocity = *velocity;
}

// Address: 0x000DAE30
// Makes an effect every second frame. The next one starts as a copy.
void CFlameJet::EmitEffect() {
	if (this->toggle != 0) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			this->effects[this->head].handle = manager->CreateEffect(eEFFECT_FLAMEJET, &this->effects[this->head].position, &this->effects[this->head].velocity);
		}
		UINT next = this->head + 1;
		if (next >= 0x3C) {
			next = 0;
		}
		this->effects[next] = this->effects[this->head];
		this->head = next;
	}
	this->toggle = this->toggle == 0;
}

// Address: 0x000DAED0
// Moves the running effects and drops the oldest finished ones. Sets flag 1 once the newest is over too.
void CFlameJet::UpdateEffects() {
	UINT index = this->tail;
	while (index != this->head) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL && manager->IsOver(this->effects[index].handle) == 0) {
			vAddProd(&this->effects[index].position, &this->effects[index].velocity, 2.0f * g_step);
			index++;
			if (index >= 0x3C) {
				index = 0;
			}
		} else {
			index++;
			if (index >= 0x3C) {
				index = 0;
			}
			this->tail = index;
		}
	}
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager == NULL || manager->IsOver(this->effects[this->head].handle) != 0) {
		this->flags |= FLAG_EFFECTS_OVER;
	}
}

// Address: 0x000DAF90
// Queues colliders for the effects near the player and a query for the segment from the oldest to the newest
void CFlameJet::QueueEffectQueries() {
	UINT used = 0;
	if (this->tail != this->head) {
		UINT index = this->tail;
		do {
			D3DVECTOR * point = &this->effects[index].position;
			if (vDistSquared(&g_missionPlayer->playerPosition, point) < 225.0f) {
				this->spheres[used].collider->bounds.centre = *point;
				this->spheres[used].collider->parts->sphere.centre = *point;
				g_collisionManager.addColliderSphereQuery(&this->spheres[used]);
				used++;
				if (used >= 0x10) {
					break;
				}
			}
			index++;
			if (index >= 0x3C) {
				index = 0;
			}
		} while (index != this->head);
	}
	D3DVECTOR ends[2];
	ends[0] = this->effects[this->head].position;
	ends[1] = this->effects[this->tail].position;
	if (vDistSquared(&ends[0], &ends[1]) > 0.0f) {
		g_collisionManager.PointsBounds(&this->query.bounds, ends, 2);
		g_collisionManager.addQuery(&this->query, -1);
		return;
	}
	this->query.results.stageResultCnt = 0;
	this->query.results.objectResultCnt = 0;
}

// Address: 0x000DB0F0
// Traces the segment from the newest to the oldest effect. The first hit makes a trail there, and every hit drops the
// oldest effect.
void CFlameJet::TestJetHit() {
	if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		D3DVECTOR segment[2];
		SegmentHits probe;
		segment[0] = this->effects[this->head].position;
		segment[1] = this->effects[this->tail].position;
		if (g_collisionManager.TraceSegment(&this->query.results, &segment[0], &segment[1], &probe, eSURFACEMASK_ALL, -1)) {
			if (!(this->flags & FLAG_FIRE_STARTED)) {
				void * hit;
				if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
					this->hit = ((SegmentStageHit *)hit)->point;
				} else {
					this->hit = ((SegmentObjectHit *)hit)->point;
				}
				MakeSpreadingFire(&this->hit, &this->effects[this->tail].velocity);
				this->flags |= FLAG_FIRE_STARTED;
			}
			if (this->tail != this->head) {
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) {
					effects->DeleteEffect(this->effects[this->tail].handle);
				}
				this->tail++;
				if (this->tail >= 60) {
					this->tail = 0;
				}
			}
		}
	}
}

// Address: 0x000DB260
// Makes the action under the mission. Returns its id, or -1 if none is free.
int __cdecl MakeFlameJet(D3DVECTOR * position, D3DVECTOR * velocity) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		CFlameJet * action = new CFlameJet(mission, (eACTID)id, eACTFLAG_NONE);
		if (action != NULL) {
			action->SetNextEffect(position, velocity);
		}
		return id;
	}
	return -1;
}
