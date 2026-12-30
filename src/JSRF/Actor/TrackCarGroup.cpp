/* CTrackCar's state functions that work with its CCarGroup */

#include "TrackCarMethods.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000ACDB0
// Tilts the car (partAngles[1][0]) while it brakes, then levels it once it has stopped and clears bit 30 of the flags
void CTrackCar::Brake(CCarGroup * owner) {
	owner->MoveAlongTrack(this);
	this->drive.speed = this->drive.speed - this->deceleration * g_step;
	if (this->drive.speed > 0.0f && this->deceleration > 0.0f) {
		this->partAngles[1][0] += -TickWhole(TickRest(this, 1), DEG(0.5));
		if (this->partAngles[1][0] <= -DEG(3)) {
			this->partAngles[1][0] = -DEG(3);
		}
	} else {
		this->drive.speed = 0.0f;
		this->partAngles[1][0] += TickWhole(TickRest(this, 2), 36);
		if (this->partAngles[1][0] >= 0) {
			this->partAngles[1][0] = 0;
			this->drive.flags &= ~CarDrive::BRAKES;
		}
	}
	this->drive.distance = this->drive.speed * g_step + this->drive.distance;
}

// Address: 0x000ACE60
// Speeds up by 0.02 a frame to spec.speed, then clears bit 27 of the flags
void CTrackCar::Accelerate(CCarGroup * owner) {
	owner->MoveAlongTrack(this);
	if (this->drive.distance == 0.0f) {
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
	}
	this->drive.speed = this->drive.speed + 0.02f * g_step;
	if (this->drive.speed >= this->spec.speed) {
		this->drive.speed = this->spec.speed;
		this->drive.flags &= ~CarDrive::ACCELERATES;
	}
	this->drive.distance = this->drive.speed * g_step + this->drive.distance;
	this->RollWheels();
}

// Address: 0x000ACEF0
// Moves along the track while frontBlend rises, and rearBlend too once past blendStartDistance. Clears bit 31
// of the flags when both reach 1.
void CTrackCar::ChangeLane(CCarGroup * owner) {
	owner->MoveAlongBlendedTrack(this);
	int stopped = this->drive.distance == 0.0f;
	if (stopped) {
		this->previous.x = this->position.x;
		this->previous.y = this->position.y;
		this->previous.z = this->position.z;
	}
	float distance = this->drive.speed * g_step + this->drive.distance;
	this->drive.distance = distance;
	float fade = this->drive.frontBlend + this->drive.blendStep * g_step;
	this->drive.frontBlend = fade;
	if (this->drive.blendStartDistance < distance) {
		this->drive.rearBlend = this->drive.rearBlend + this->drive.blendStep * g_step;
	}
	if (fade >= 1.0f && this->drive.rearBlend >= 1.0f) {
		this->drive.flags &= ~CarDrive::CHANGES_LANE;
	}
	this->RollWheels();
}
