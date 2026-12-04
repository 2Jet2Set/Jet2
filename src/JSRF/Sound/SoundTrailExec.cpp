/* JSRF Decompilation: JSRF/Sound/SoundTrailExec.cpp
The object after CSoundTrail: the order the compiler emits CSoundTrail in ends there.
*/

#include <string.h>
#include "CSoundTrail.hpp"

// Address: 0x000DA700
// Status: matching
void CSoundTrail::Exec1Default() {
	if (this->state == 0) {
		this->AddTrailPoint();
	}
}

// Address: 0x000DA710
// Status: matching
// Quality: stand-in (the point stored into the collider through casts of its bounds and sphere to D3DVECTOR)
// Registers the points near the player as colliders, and while the trail is
// laid takes the next point and tests the segment from it, turned by a random
// angle and 40 units long, against the stage.
void CSoundTrail::UpdateTrail() {
	UINT used = 0;
	if (this->tail != this->head) {
		UINT index = this->tail;
		do {
			D3DVECTOR * point = &this->points[index].position;
			if (vDistSquared(&g_missionPlayer->playerPosition, point) < 400.0f) {
				*(D3DVECTOR *)&this->spheres[used].collider->bounds = *point;
				*(D3DVECTOR *)&this->spheres[used].collider->parts->sphere = *point;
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
	if (this->state == 0) {
		int next = this->PickTrailPoint();
		if (next != -1) {
			D3DVECTOR * from = &this->points[next].position;
			this->segmentFrom = *from;
			this->segmentTo = *from;
			MGLROTATE rotation;
			rotation.axis[0] = 0.0f;
			rotation.axis[1] = 1.0f;
			rotation.axis[2] = 0.0f;
			rotation.angle = 0;
			rotation.angle = (int)((g_missionPlayer->random->get() - 0.5f) * 10922.0f);
			D3DVECTOR away;
			PushIdentityMatrix();
			Rotate(&rotation);
			TransformNormal(&away.x, &this->direction.x);
			PopMatrix();
			vAddProd(&this->segmentTo, &away, 40.0f);
			this->segmentFrom.y = this->segmentFrom.y + 20.0f;
			this->segmentTo.y = this->segmentTo.y - 20.0f;
			g_collisionManager.PointsBounds(&this->query.bounds, &this->segmentFrom, 2);
			g_collisionManager.addQuery(&this->query, -1);
		}
	}
}

// Address: 0x000DA8D0
// Status: matching
void CSoundTrail::Exec0Default() {
	switch (this->state) {
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->UpdateTrail();
		return;
	case 1:
		this->counter++;
		if (this->counter >= 0x78) {
			this->state = 3;
			this->UpdateTrail();
			return;
		}
		break;
	case 0:
		this->counter++;
		if (this->counter >= 0x78) {
			this->state = 1;
			this->counter = 0;
		}
		break;
	}
	this->UpdateTrail();
}
