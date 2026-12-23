/* CThrownPickup: makes a PickupList of one pickup and throws it. SpawnPickupPair throws two. */

#include <string.h>
#include "ThrownPickup.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

void __fastcall PopMatrix() throw();

// Address: 0x000C6690
CThrownPickup::CThrownPickup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * velocity, DWORD type)
	: CActBase(lpParent, ActID, Flags) {
	OffCnt list;
	MissionBinPickup pickup;
	this->position = *position;
	this->previous = *position;
	this->velocity = *velocity;
	this->state = 0;
	this->settleFrames = 0;
	this->flightFrames = 0;
	this->bounces = 0;
	memset(&this->query, 0, sizeof(this->query));
	list.offset.p = &pickup;
	this->query.mask = 0xC3F;
	this->radius = 4.0f;
	list.count = 1;
	pickup.position = this->previous;
	pickup.type = type;
	this->pickupList = spawnPickupList(this, &list);
}

// Address: 0x000C67A0
void CThrownPickup::PlaceQueryBox() {
	PushMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	D3DVECTOR up;
	up.x = 0.0f;
	up.y = this->radius;
	up.z = 0.0f;
	TransformVertex(&this->center.x, &up.x);
	g_collisionManager.makeAABB(&this->query.bounds, &this->center, 1, this->radius);
	g_collisionManager.addQuery(&this->query, -1);
	PopMatrix();
}

// Address: 0x000C6820
// Bounces off a contact, losing 30% of the velocity, or falls without one. Ends some time after the second bounce.
void CThrownPickup::Bounce() {
	BOOL touched = FALSE;
	if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		SegmentHits probe;
		void * record;
		if (g_collisionManager.TraceSphere(&this->query.results, &this->center, this->radius, &probe, 0xFFFF, -1)) {
			int kind = g_collisionManager.NearestContact(&probe, &record);
			if (kind == 0) {
				SegmentStageHit * hit = (SegmentStageHit *)record;
				vProd(&this->velocity, &this->velocity, 0.7f);
				vAddProd(&this->velocity, &hit->normal, vDot(&this->velocity, &hit->normal) * -2.0f);
				vAdd(&this->position, &hit->offset);
			} else {
				SegmentObjectHit * hit = (SegmentObjectHit *)record;
				vProd(&this->velocity, &this->velocity, 0.7f);
				vAddProd(&this->velocity, &hit->normal, vDot(&this->velocity, &hit->normal) * -2.0f);
				vAdd(&this->position, &hit->offset);
			}
			touched = TRUE;
			this->bounces++;
		}
	}
	this->previous = this->position;
	if (!touched) {
		this->velocity.y = this->velocity.y - 1.0f / 18.0f * g_step;
	}
	if (this->bounces >= 2 && g_frame) {
		this->settleFrames++;
		if (this->settleFrames > 0x3C) {
			this->state = 1;
		}
	}
}

// Address: 0x000C6950
void __cdecl SpawnPickupPair(D3DVECTOR * position, D3DVECTOR * direction) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int angle = ATan(direction->x, direction->z);
	PushIdentityMatrix();
	RotateY(angle);
	D3DVECTOR spawn = *position;
	D3DVECTOR offset;
	TransformNormal(&offset.x, &g_pickupRightOffset_MAYBE.x);
	vAddProd(&spawn, &offset, 10.0f);
	new CThrownPickup(mission, (eACTID)-1, (eACTFLAG)0, &spawn, &offset, 1);
	spawn = *position;
	TransformNormal(&offset.x, &g_pickupLeftOffset_MAYBE.x);
	vAddProd(&spawn, &offset, 10.0f);
	new CThrownPickup(mission, (eACTID)-1, (eACTFLAG)0, &spawn, &offset, 1);
	PopMatrix();
}

// Address: 0x000C6A90
// Moves the pickup. Ends after 1200 frames or when its PickupList is gone.
void CThrownPickup::Exec0Default() {
	TICK_EVERY(this);
	PickupList * list = (PickupList *)g_lpActMan->GetAction(this->pickupList);
	if (list == NULL) {
		this->state = 2;
	}
	switch (this->state) {
	case 0:
		if (g_frame) this->flightFrames++;
		if (this->flightFrames < 0x4B0) {
			list->allocatedPickups->position = this->previous;
			PushMatrix();
			SetTranslateTransformedCoord(&this->previous.x);
			g_collisionManager.setupSphereCollider(list->allocatedPickups->query.collider, &g_colliderSphereTemplatePickup);
			PopMatrix();
			// over a frame's ticks this adds up to the 60 Hz move and fall
			this->position.x = this->previous.x + this->velocity.x * g_step;
			this->position.y = this->previous.y + (this->velocity.y + 1.0f / 18.0f * (1.0f - g_step) * 0.5f) * g_step;
			this->position.z = this->previous.z + this->velocity.z * g_step;
			this->PlaceQueryBox();
		} else {
			this->state = 2;
		}
		break;
	case 2:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000C6B50
void CThrownPickup::Exec1Default() {
	PickupList * list = (PickupList *)g_lpActMan->GetAction(this->pickupList);
	if (list != NULL) {
		if (list->allocatedPickups->visible != 0) {
			if (this->state == 0) {
				this->Bounce();
			}
		} else {
			this->state = 2;
		}
	}
}

// Address: 0x00216228
D3DVECTOR g_pickupRightOffset_MAYBE = { 0.4f, 1.0f, 0.0f };

// Address: 0x00216234
D3DVECTOR g_pickupLeftOffset_MAYBE = { -0.4f, 1.0f, 0.0f };
