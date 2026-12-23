/* CTrackCar's state functions that work with its CCarGroup */

#include "TrackCarMethods.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000ACDB0
// Tilts the car (partAngles[1][0]) while it brakes, then levels it once it has stopped and clears bit 30 of the flags
void CTrackCar::TurnBack(CCarGroup * owner) {
	owner->MoveAlongTrack(this);
	this->speed = this->speed - this->deceleration * g_step;
	if (this->speed > 0.0f && this->deceleration > 0.0f) {
		this->partAngles[1][0] += -TickWhole(TickRest(this, 1), 0x5B);
		if (this->partAngles[1][0] <= -0x222) {
			this->partAngles[1][0] = -0x222;
		}
	} else {
		this->speed = 0.0f;
		this->partAngles[1][0] += TickWhole(TickRest(this, 2), 0x24);
		if (this->partAngles[1][0] >= 0) {
			this->partAngles[1][0] = 0;
			this->flags &= 0xBFFFFFFF;
		}
	}
	this->distance = this->speed * g_step + this->distance;
}

// Address: 0x000ACE60
// Speeds up by 0.02 a frame to spec.speed, then clears bit 27 of the flags
void CTrackCar::Accelerate(CCarGroup * owner) {
	owner->MoveAlongTrack(this);
	if (this->distance == 0.0f) {
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
	}
	this->speed = this->speed + 0.02f * g_step;
	if (this->speed >= this->spec.speed) {
		this->speed = this->spec.speed;
		this->flags &= 0xF7FFFFFF;
	}
	this->distance = this->speed * g_step + this->distance;
	this->TurnByDistanceMoved();
}

// Address: 0x000ACEF0
// Moves along the track while frontBlend rises, and rearBlend too once past blendStartDistance_MAYBE. Clears bit 31
// of the flags when both reach 1.
void CTrackCar::MoveAlongTrack(CCarGroup * owner) {
	owner->MoveAlongBlendedTrack(this);
	int stopped = this->distance == 0.0f;
	if (stopped) {
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
	}
	float distance = this->speed * g_step + this->distance;
	this->distance = distance;
	float fade = this->frontBlend + this->blendStep * g_step;
	this->frontBlend = fade;
	if (this->blendStartDistance_MAYBE < distance) {
		this->rearBlend = this->rearBlend + this->blendStep * g_step;
	}
	if (fade >= 1.0f && this->rearBlend >= 1.0f) {
		this->flags &= 0x7FFFFFFF;
	}
	this->TurnByDistanceMoved();
}
