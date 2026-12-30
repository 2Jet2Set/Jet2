/* CPointWalker: base state machine that walks a mission object along a list of points. Slots 8 and 9 are pure
virtual. */

#include <string.h>
#include "CPointWalker.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000CD1E0
// Runs the current state, then slot 8
void CPointWalker::Update() {
	(this->*this->states[this->state])();
	this->UpdatePose();
}

// Address: 0x000CD200
void CPointWalker::LateUpdate() {
	this->UpdateContacts();
}

// Address: 0x000CD210
// Puts the object on the first point, facing the second
void CPointWalker::PlaceAtStart() {
	this->index = 1;
	this->step = 1;
	this->nearest = 1;
	this->heading = this->points->heading;
	this->owner->verticalSpeed = 0;
	this->owner->speed = 0;
	this->owner->flags |= FLAG_OUT_OF_VIEW | eOBJECTFLAG_INCHASE;
	this->nextHeading = this->points[this->index].heading;
	this->position = this->points->position;
	this->owner->position = this->points->position;
	D3DVECTOR next = this->points[1].position;
	D3DVECTOR toNext;
	toNext.x = next.x - this->position.x;
	toNext.y = next.y - this->position.y;
	toNext.z = next.z - this->position.z;
	g_missionGeometry->TurnTowards(&this->owner->angles.x, &toNext, 0x8000);
	this->turnSpeed = 0;
	this->state = STATE_WAIT_FOR_PLAYER;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000CD310
// Moves the speed one step toward the limit
void CPointWalker::AdjustSpeed(float limit) {
	if (this->owner->speed < limit) {
		this->owner->speed += this->params->accel * g_step;
		if (this->owner->speed > limit) {
			this->owner->speed = limit;
		}
		this->owner->flags |= FLAG_SPEEDS_UP;
		return;
	}
	this->owner->speed -= this->params->decel * g_step;
	if (this->owner->speed < limit) {
		this->owner->speed = limit;
	}
	this->owner->flags &= ~FLAG_SPEEDS_UP;
}

// Address: 0x000CD390
// Turns by turnSpeed, which grows to maxTurn. TRUE, without a turn, within reachDistance.
BOOL CPointWalker::TurnTowardPoint(int * angles, float distance, D3DVECTOR * direction) {
	if (distance < this->params->reachDistance) {
		return TRUE;
	}
	if (!(this->owner->flags & eOBJECTFLAG_INAIR)) {
		int target = ATan(direction->x, direction->z);
		int turn = g_missionGeometry->AngleDifference(angles[1], target);
		turn = max(turn, -turn);
		if (this->turnSpeed < turn) {
			int fastest = this->params->maxTurn;
			if (turn > fastest) {
				turn = fastest;
			}
			turn = g_missionGeometry->MoveAngleTowards(this->turnSpeed, turn, TickWhole(TickRest(this, 100), (float)this->params->turnStep));
			this->turnSpeed = turn;
		} else {
			this->turnSpeed = turn;
		}
		int yaw = angles[1];
		angles[1] = g_missionGeometry->MoveAngleTowards(yaw, target, TickWhole(TickRest(this, 101), (float)turn));
	}
	return FALSE;
}

// Address: 0x000CD440
// Walks toward the current point. Once slot 12 says it's reached, takes the next one (forward or backward, wrapping).
float CPointWalker::WalkTowardPoint() {
	D3DVECTOR toPoint;
	vDiff(&toPoint, &this->points[this->index].position, &this->position);
	float distance = vNorm(&toPoint);
	if (this->TurnTowardPoint(&this->owner->angles.x, distance, &toPoint)) {
		this->index = this->index + this->step;
		if (this->index == -1) {
			this->index = this->count - 1;
		} else if ((UINT)this->index >= this->count) {
			this->index = 0;
		}
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->direction);
	vAddProd(&this->position, &this->direction, this->owner->speed * g_step);
	return distance;
}

// Address: 0x000CD4F0
// WalkTowardPoint in the XZ plane
float CPointWalker::WalkTowardPointXZ() {
	D3DVECTOR toPoint;
	toPoint.x = this->points[this->index].position.x - this->position.x;
	toPoint.y = 0.0f;
	toPoint.z = this->points[this->index].position.z - this->position.z;
	float distance = FSqrt(toPoint.x * toPoint.x + toPoint.z * toPoint.z);
	if (this->TurnTowardPoint(&this->owner->angles.x, distance, &toPoint)) {
		this->index = this->index + this->step;
		if (this->index == -1) {
			this->index = this->count - 1;
		} else if ((UINT)this->index >= this->count) {
			this->index = 0;
		}
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->direction);
	this->position.x += this->direction.x * this->owner->speed * g_step;
	this->position.z += this->direction.z * this->owner->speed * g_step;
	return distance;
}

// Address: 0x000CD5C0
// Finds the point nearest to the player and walks along the list in the direction that reaches it over the shorter
// distance
void CPointWalker::ChooseWalkDirection() {
	UINT nearest = 0;
	D3DVECTOR * player = &g_missionPlayer->playerPosition;
	float best = vDistSquared(&this->points->position, player);
	for (UINT i = 1; i < this->count; i++) {
		float d = vDistSquared(&this->points[i].position, player);
		if (d < best) {
			best = d;
			nearest = i;
		}
	}
	this->nearest = nearest;
	int back;
	int forward;
	if (this->step >= 0) {
		forward = this->index;
		if (forward != 0) {
			back = forward - 1;
		} else {
			back = this->count - 1;
		}
	} else {
		back = this->index;
		if (back != (int)this->count - 1) {
			forward = back + 1;
		} else {
			forward = 0;
		}
	}
	float backDist = vDist(player, &this->points[back].position);
	float forwardDist = vDist(player, &this->points[forward].position);
	int walkBack = back;
	int walkForward = forward;
	for (;;) {
		if (walkBack != (int)this->nearest) {
			if (walkBack == 0) {
				walkBack = this->count;
			}
			walkBack--;
			backDist += this->points[walkBack].segmentLength;
		} else {
			if (backDist <= forwardDist) {
				this->index = back;
				this->step = -1;
				return;
			}
		}
		if (walkForward != (int)this->nearest) {
			if (walkForward != (int)this->count - 1) {
				walkForward++;
			} else {
				walkForward = 0;
			}
			forwardDist += this->points[walkForward].segmentLength;
		} else {
			if (forwardDist <= backDist) {
				this->index = forward;
				this->step = 1;
				return;
			}
		}
	}
}

// Address: 0x000CD720
// Finds the nearest hit within 1000 whose mask matches. Returns whether it came from the second list, which only wins
// if it's nearer.
BOOL CPointWalker::FindHitWithFlags(SegmentHits * lists, void ** found, DWORD mask) {
	BOOL second = FALSE;
	float best = 1000.0f;
	*found = NULL;
	for (UINT i = 0; i < lists->stageCnt; i++) {
		if ((lists->stage[i].flags & mask) && lists->stage[i].distance < best) {
			best = lists->stage[i].distance;
			*found = &lists->stage[i];
		}
	}
	for (UINT i = 0; i < lists->objectCnt; i++) {
		SegmentObjectHit * record = &lists->object[i];
		if ((mask & record->flags) && record->distance < best) {
			second = TRUE;
			best = record->distance;
			*found = record;
		}
	}
	return second;
}

// Address: 0x000CD7D0
CPointWalker::CPointWalker() {
	this->nearest = 0;
	this->index = 0;
	this->counter = 0;
	this->soundHandle = 0;
	this->secondSoundHandle = 0;
	this->state = STATE_PLACE_AT_START;
	this->releasePoint = 0;
	memset(&this->direction, 0, sizeof(this->direction));
}

CPointWalker::~CPointWalker() {
}

// Address: 0x000CD800
// Starts the walk: takes the first point's speed and picks the direction
void CPointWalker::WaitForPlayer() {
	if (this->owner->IsPlayerInRegion()) {
		this->owner->speed = this->points->speed;
		this->owner->flags &= ~eOBJECTFLAG_HIDDEN;
		this->owner->flags &= ~eOBJECTFLAG_WAITS;
		this->state = STATE_PATROL;
		this->counter = 0;
		this->ChooseWalkDirection();
	}
}

// Address: 0x000CD850
// Walks, picking the direction again every 61 frames
void CPointWalker::Patrol() {
	if (g_frame) {
		int count = this->counter;
		this->counter = count + 1;
		if (count > 0x3C) {
			this->ChooseWalkDirection();
			this->counter = 0;
		}
	}
	this->AdjustSpeed(1.388888836f);
	this->stepDistance = this->WalkTowardPointXZ();
}
