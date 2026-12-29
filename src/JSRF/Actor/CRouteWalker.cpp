/* CRouteWalker: state machine that walks a CMissionObject along its route and over the ground */

#include <string.h>
#include "CRouteWalker.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000CC620
CRouteWalker::CRouteWalker() {
	this->state = 0;
	this->handle = -1;
	memset(&this->baseDirection, 0, sizeof(this->baseDirection));
	memset(&this->floor, 0, sizeof(this->floor));
	this->floor.mask = 0x41B;
	memset(&this->around, 0, sizeof(this->around));
	this->around.mask = 0x824;
	this->radius = 7.0f;
}

// Address: 0x000CC680
CRouteWalker::~CRouteWalker() {
	this->stopSound();
}

// Address: 0x000CC6E0
// Runs the current state, then queues the collision queries and plays the group's sound (louder with more nodes)
void CRouteWalker::Update() {
	UINT flags = this->owner->flags;
	if (flags & 0x20) {
		this->stopSound();
		return;
	}
	CMissionMember * node = this->owner->firstMember;
	if (flags & 0x10) {
		for (; node != NULL; node = node->next) {
			node->flags |= 0x10;
		}
		if (this->owner->chainPrev != NULL) {
			this->owner->chainPrev = this->owner->chainNext;
		}
		if (this->owner->chainNext != NULL) {
			this->owner->chainNext = this->owner->chainPrev;
			this->owner->chainNext->target = &g_missionPlayer->playerPosition;
		}
		this->owner->chainPrev = NULL;
		this->owner->chainNext = NULL;
		this->state = 11;
	}
	(this->*g_routeWalkerStates[this->state])();
	if (this->owner->flags & 0x20) {
		for (node = this->owner->firstMember; node != NULL; node = node->next) {
			node->flags |= 0x20;
		}
	}
	PushIdentityMatrix();
	UINT count = 0;
	PushMatrix();
	TranslateCoord(&this->owner->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	int i = 0;
	for (node = this->owner->firstMember; node != NULL; node = node->next) {
		TransformVertex(&node->origin.x, &this->owner->formation[i].x);
		if (node->flags & 0x40) {
			count++;
		}
		i++;
	}
	TransformVertex(&this->owner->followPoint.x,&this->owner->formation[this->owner->memberCount].x);
	PopMatrix();
	TranslateCoord(&this->position.x);
	RotateY(this->owner->angles.y + 0x8000);
	this->QueueCollisionQueries();
	if (this->owner->firstMember == NULL && (UINT)this->owner->memberCount > 0) {
		count = this->owner->memberCount;
	}
	if (count > 0) {
		if (this->owner->speed > 0.0f && this->owner->playerDistance < 100.0f) {
			if (this->handle != -1) {
				this->owner->MoveSoundHandle(this->handle, &this->owner->position);
			} else if (!g_frame) {
				// sounds play once a frame
			} else if (count > 3) {
				this->handle = this->owner->RunCallback(2, &this->owner->position);
			} else if (count > 1) {
				this->handle = this->owner->RunCallback(1, &this->owner->position);
			} else {
				this->handle = this->owner->RunCallback(0, &this->owner->position);
			}
		} else {
			count = 0;
		}
	}
	if (count == 0) {
		this->owner->StopSoundHandle(&this->handle);
	}
	PopMatrix();
}

// Address: 0x000CD050
void CRouteWalker::LateUpdate() {
	this->PlaceOnFloor();
}

// Address: 0x000CBCD0
// State 0
void CRouteWalker::PlaceAtStart() {
	this->position = this->owner->home;
	this->owner->position = this->owner->home;
	this->owner->verticalSpeed = 0;
	this->owner->speed = 0;
	this->owner->angles = this->owner->homeAngles;
	this->owner->chainNext = NULL;
	this->owner->chainPrev = NULL;
	this->owner->target = &g_missionPlayer->playerPosition;
	this->arriveLimit = this->params->arriveDistance;
	this->owner->timer = 0;
	this->counter = 0;
	this->state = 1;
	this->owner->flags |= 0x101;
}

// Address: 0x000CBD90
// State 1: waits for the path to be out of view and the player in the region
void CRouteWalker::WaitForPlayer() {
	CMissionMember * node;
	if (this->owner->flags & 0x100) {
		node = this->owner->firstMember;
		while (node != NULL) {
			if (g_missionGeometry->IsSphereInView(&node->sphere, this->params->goneDistance)) {
				return;
			}
			node = node->next;
		}
		this->owner->flags &= ~0x100;
		for (node = this->owner->firstMember; node != NULL; node = node->next) {
			node->flags &= ~0x100;
		}
	}
	if (this->owner->IsPlayerInRegion()) {
		node = this->owner->firstMember;
		this->owner->flags &= ~1;
		for (; node != NULL; node = node->next) {
			node->flags &= ~1;
		}
		this->state = 2;
		this->owner->RunCallback(8, &this->owner->position);
	}
}

// Address: 0x000CBE60
// State 2: finds the object's graph box and picks the next state
void CRouteWalker::LocateInGraph() {
	this->counter = 0;
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position.x);
	if (this->owner->startNode < 0) {
		int node = g_graphSearch->FindContainingBox(&this->lastGraphPosition.x);
		if (node < 0) {
			if (this->owner->speed > 0.0f) {
				this->owner->speed -= this->params->decelStep * g_step;
				if (this->owner->speed < 0.0f) {
					this->owner->speed = 0.0f;
				}
			}
		} else {
			this->owner->target = &g_graphSearch->graph->nodes[node].center;
			this->state = 6;
		}
	} else {
		int result = this->owner->UpdateRoute();
		if (result == 0) {
			this->state = 5;
		} else {
			this->state = (result != 1) ? 3 : 4;
		}
	}
}

// Address: 0x000CBF20
// State 3: slows down, falls and waits waitFrames
void CRouteWalker::SlowAndWait() {
	if (this->owner->speed > 0.0f) {
		this->owner->speed -= this->params->decelStep * g_step;
		if (this->owner->speed < 0.0f) {
			this->owner->speed = 0.0f;
		}
	}
	if (this->owner->flags & 0x80) {
		this->position.y += this->owner->verticalSpeed * g_step;
	}
	if (g_frame && this->counter++ > this->params->waitFrames) {
		this->state = 2;
	}
}

// Address: 0x000CC910
// State 4: walks the route. Goes to state 9 when a reachable player is within seeDistance.
void CRouteWalker::PatrolRoute() {
	if (g_missionPlayer->playerBox >= 0 && g_missionGeometry->IsPlayerReachable() && this->params->seeDistance > vDist(&g_missionPlayer->playerPosition, &this->owner->position)) {
		this->state = 9;
		this->owner->flags |= 2;
		this->IsFacingPlayerDirection();
		if (this->owner->chainPrev == NULL) {
			return;
		}
		this->owner->chainPrev->chainNext = NULL;
		this->owner->chainPrev = NULL;
		this->owner->target = &g_missionPlayer->playerPosition;
		return;
	}
	if (g_frame && this->counter++ > this->params->waitFrames) {
		this->state = 2;
	}
	if (this->WalkRoute()) {
		this->RaiseSpeedToLimit(this->params->walkSpeed);
		if (this->owner->chainPrev == NULL) {
			if (g_frame) {
				this->owner->timer++;
				this->JoinChain();
			}
			return;
		}
	} else {
		if (this->owner->speed > 0.0f) {
			this->owner->speed -= this->params->decelStep * g_step;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
		this->state = 2;
	}
}

// Address: 0x000CD060
// State 5: follows the route to the target. Goes to state 9 when the player is near.
void CRouteWalker::WalkToTarget() {
	if (this->owner->chainPrev == NULL && g_frame) {
		this->JoinChain();
		this->owner->timer++;
	}
	this->owner->playerDistance = this->StepTowardTarget();
	CMissionObject * owner = this->owner;
	if (owner->playerDistance < 0.0f || owner->startNode != g_graphSearch->FindContainingBox(&owner->target->x)) {
		this->state = 2;
		goto leave;
	}
	if (owner->chainPrev != NULL) {
		if (owner->playerDistance <= this->params->placeDistance) {
			owner->flags |= 0x40;
			return;
		}
	}
	if (owner->chainPrev != NULL && owner->playerDistance > this->params->placeDistance) {
		goto leave;
	}
	if (owner->playerDistance <= this->params->seeDistance && g_missionGeometry->IsPlayerReachable()) {
		this->state = 9;
		this->owner->flags |= 2;
		this->IsFacingPlayerDirection();
	}
	return;
leave:
	owner->flags &= ~0x40;
}

// Address: 0x000CD140
// State 6
void CRouteWalker::ApproachTarget() {
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	this->AccelerateTowardTarget();
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position.x);
	if (this->owner->startNode >= 0) {
		this->state = 2;
		this->owner->target = &g_missionPlayer->playerPosition;
	}
}

// Address: 0x000CD1A0
// State 9
void CRouteWalker::ChasePlayer() {
	if (!(this->owner->flags & 2)) {
		this->state = 10;
		return;
	}
	this->owner->flags |= 0x20000;
	if (!(this->owner->flags & 8)) {
		this->owner->playerDistance = this->StepTowardTarget();
	}
}

// Indexed by state. States 7, 8, 13 and 15 don't exist.

// Address: 0x000CBF90
void CRouteWalker::EndChase() {
	this->owner->timer = 0;
	this->owner->flags &= ~0x20000;
	this->owner->flags &= ~0x400;
	this->state = 2;
}

// Address: 0x000CBFC0
void CRouteWalker::StartLeaving() {
	if (this->owner->flags & 0x100) {
		this->owner->flags |= 0x20;
		this->state = 12;
		return;
	}
	if (!this->owner->IsInRange(this->params->goneDistance)) {
		this->owner->flags |= 0x20;
		this->state = 12;
		return;
	}
	this->owner->flags &= ~0x10;
	this->state = 12;
}

// Address: 0x000CCA40
// State 12
void CRouteWalker::Leave() {
	CMissionMember * node = this->owner->firstMember;
	if (!(this->owner->flags & 0x20)) {
		for (; node != NULL; node = node->next) {
			if (!(node->flags & 0x40000)) {
				break;
			}
		}
		if (node == NULL) {
			this->owner->flags |= 0x20;
		}
		float limit = this->params->walkSpeed;
		if (this->owner->speed < limit + limit) {
			float step = this->params->accelStep;
			this->owner->speed = (step + step) * g_step + this->owner->speed;
			limit = this->params->walkSpeed;
			limit = limit + limit;
			if (limit < this->owner->speed) {
				this->owner->speed = limit;
			}
		}
		if (!this->WalkRoute()) {
			this->owner->flags |= 0x20;
			this->owner->speed = 0.0f;
		}
	}
}

// Address: 0x000CC020
void CRouteWalker::WaitIdle() {
	if (g_frame && ++this->counter > this->params->idleFrames) {
		this->state = 2;
	}
}

// Address: 0x00216398
RouteWalkerState g_routeWalkerStates[16] = {
	&CRouteWalker::PlaceAtStart, &CRouteWalker::WaitForPlayer, &CRouteWalker::LocateInGraph, &CRouteWalker::SlowAndWait,
	&CRouteWalker::PatrolRoute, &CRouteWalker::WalkToTarget, &CRouteWalker::ApproachTarget, NULL,
	NULL, &CRouteWalker::ChasePlayer, &CRouteWalker::EndChase, &CRouteWalker::StartLeaving,
	&CRouteWalker::Leave, NULL, &CRouteWalker::WaitIdle, NULL
};

// Address: 0x002163D8
// Mark of CChaseWalker's tag
TagMarkSource g_akumuTagMark = {
	{ {
		{ -30.0f, -18.226965f, -39.858143f },
		{ -30.0f, 21.773045f, -39.858143f },
		{ 30.0f, 21.773045f, -39.858143f },
		{ 30.0f, -18.226965f, -39.858143f },
		{ -30.0f, -18.226965f, 0.141845f },
		{ 30.0f, -18.226965f, -39.858143f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f }
	} },
	{ 0.0f, 12.080169f, -2.320136f },
	{ 0.0f, 3.680262f, -5.760337f }
};

// Address: 0x000CCAE0
// Steps toward the target (0xA8): speeds up when far, slows down when near and follows the object ahead in the chain.
// Returns the distance left, or -1 if the step would leave the graph.
float CRouteWalker::StepTowardTarget() {
	D3DVECTOR * target = this->owner->target;
	D3DVECTOR direction;
	direction.x = target->x - this->position.x;
	direction.y = 0.0f;
	float * speed = &this->owner->speed;
	direction.z = target->z - this->position.z;
	float distance = direction.x * direction.x + direction.z * direction.z;
	distance = FSqrt(distance);
	float slowest;
	float nearLimit;
	if (this->owner->chainPrev != NULL) {
		slowest = this->owner->chainPrev->speed;
		nearLimit = this->params->followDistance;
	} else {
		slowest = FAbs(g_missionPlayer->playerSpeed);
		nearLimit = this->params->nearDistance;
	}
	if (distance < nearLimit) {
		if (distance < this->arriveLimit) {
			this->arriveLimit = this->params->leaveDistance;
			if (slowest > this->params->chaseSpeed) {
				*speed = this->params->chaseSpeed;
			} else {
				*speed = slowest;
			}
			if (distance < *speed) {
				*speed = distance;
			}
		} else {
			this->arriveLimit = this->params->arriveDistance;
			if (slowest < *speed) {
				*speed -= this->params->decelStep * g_step;
				if (*speed < slowest) {
					*speed = slowest;
				}
			}
		}
	} else {
		this->arriveLimit = this->params->arriveDistance;
		if (this->owner->flags & 2) {
			this->RaiseSpeedToLimit(this->params->chaseSpeed);
		} else {
			this->RaiseSpeedToLimit(this->params->walkSpeed);
		}
	}
	if (*speed < 0.0f) {
		*speed = 0.0f;
	}
	if (this->owner->flags & 0x200) {
		g_missionGeometry->TurnToSide(&this->contactNormal.x, &this->owner->angles.x, 1);
	} else {
		g_missionGeometry->TurnTowards(&this->owner->angles.x, &direction, TickWhole(TickRest(this, 102), (float)this->params->turnStep));
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction.x);
	D3DVECTOR next;
	next.x = direction.x * *speed * g_step + this->position.x;
	next.y = this->owner->verticalSpeed * g_step + this->position.y;
	next.z = direction.z * *speed * g_step + this->position.z;
	int node = g_graphSearch->FindContainingBox(&next.x);
	if (node < 0) {
		return -1.0f;
	}
	this->lastGraphPosition = this->owner->position;
	this->owner->startNode = node;
	this->position = next;
	this->heading = direction;
	return distance - *speed;
}

// Address: 0x000CCD10
// Same step toward the target, but only speeds up to the limit
void CRouteWalker::AccelerateTowardTarget() {
	D3DVECTOR * target = this->owner->target;
	D3DVECTOR direction;
	direction.x = target->x - this->position.x;
	direction.y = 0.0f;
	float * speed = &this->owner->speed;
	direction.z = target->z - this->position.z;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (this->owner->flags & 0x200) {
		g_missionGeometry->TurnToSide(&this->contactNormal.x, &this->owner->angles.x, 1);
	} else {
		g_missionGeometry->TurnTowards(&this->owner->angles.x, &direction, TickWhole(TickRest(this, 102), (float)this->params->turnStep));
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction.x);
	D3DVECTOR next;
	next.x = direction.x * *speed * g_step + this->position.x;
	next.y = this->owner->verticalSpeed * g_step + this->position.y;
	next.z = direction.z * *speed * g_step + this->position.z;
	this->position = next;
	this->heading = direction;
}

// Address: 0x000CCE00
// Puts the object on the stage or object floor below its step, which gives the position and slope
void CRouteWalker::PlaceOnFloor() {
	D3DVECTOR from;
	CMissionObject * owner = this->owner;
	if (owner->speed == 0.0f && owner->verticalSpeed == 0.0f && !(owner->flags & 0x80)) {
		owner->angles.x = 0;
	} else {
		BOOL onGround = FALSE;
		if (this->floor.results.stageResultCnt > 0 || this->floor.results.objectResultCnt > 0) {
			SegmentHits probe;
			from = owner->position;
			from.y += 3.0f;
			D3DVECTOR to = this->position;
			to.y -= 1.0f;
			if (g_collisionManager.TraceSegment(&this->floor.results, &from, &to, &probe, 0xFFFF, -1)) {
				void * hit;
				if (g_collisionManager.NearestContact(&probe, &hit) == 0) {
					this->position = ((SegmentStageHit *)hit)->point;
					this->contactNormal = ((SegmentStageHit *)hit)->normal;
				} else {
					this->position = ((SegmentObjectHit *)hit)->point;
					this->contactNormal = ((SegmentObjectHit *)hit)->normal;
				}
				onGround = TRUE;
			}
		}
		this->owner->flags &= ~0x200;
		if (this->around.results.stageResultCnt > 0) {
			this->PushAwayFromContacts();
		} else if (this->around.results.objectResultCnt > 0) {
			this->PushAwayFromContacts();
		}
		if (onGround) {
			vDiff(&this->owner->movement,&this->position, &this->owner->position);
			this->owner->verticalSpeed = this->owner->movement.y / g_step;   // rise per frame
			this->owner->flags &= ~0x80;
		} else {
			if (this->owner->verticalSpeed > 0.0f) {
				this->owner->verticalSpeed = 0.0f;
			}
			this->owner->verticalSpeed -= this->params->fallStep * g_step;
			float limit = -this->params->maxFallSpeed;
			if (this->owner->verticalSpeed < limit) {
				this->owner->verticalSpeed = limit;
			}
			this->owner->angles.x = 0;
			this->owner->flags |= 0x80;
		}
	}
	this->owner->position = this->position;
}

// Address: 0x000CC040
// Walks toward the next point of the route. Returns FALSE when the route ends.
BOOL CRouteWalker::WalkRoute() {
	CMissionObject * owner = this->owner;
	RouteStep * route = owner->route;
	D3DVECTOR * target = route->point;
	if (route->node < 0) {
		return FALSE;
	}
	D3DVECTOR direction;
	direction.x = target->x - this->position.x;
	direction.y = 0.0f;
	direction.z = target->z - this->position.z;
	g_missionGeometry->TurnTowards(&owner->angles.x, &direction, TickWhole(TickRest(this, 102), (float)this->params->turnStep));
	float distance = direction.x * direction.x + direction.z * direction.z;
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction.x);
	D3DVECTOR * position = &this->position;
	position->x += direction.x * owner->speed * g_step;
	position->y += this->owner->verticalSpeed * g_step;
	position->z += direction.z * owner->speed * g_step;
	this->heading = direction;
	if ((int)g_graphSearch->FindContainingBox(&this->owner->position.x) >= 0) {
		this->lastGraphPosition = this->owner->position;
	}
	// reached if within this tick's step
	if (owner->speed * g_step * (owner->speed * g_step) >= distance) {
		this->owner->startNode = route->node;
		this->owner->route = route->next;
		if (this->owner->route->node < 0) {
			owner->speed = 0.0f;
		}
		RouteStep * next = this->owner->route;
		if (next->kind == 4) {
			return FALSE;
		}
		if (next->next->node < 0) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x000CC1A0
// Chains objects of the same kind in the same graph box, the one nearer to the player first
void CRouteWalker::JoinChain() {
	CMissionObject * owner = this->owner;
	MissionObjectNode * node = g_missionPlayer->lists[owner->kind];
	if (node == NULL) {
		return;
	}
	while (node->object == owner || (node->object->flags & 0x2001B) || node->object->chainPrev != NULL || node->object->startNode != owner->startNode) {
		node = node->next;
		if (node == NULL) {
			return;
		}
	}
	float ownDistance = vDist(&owner->position, &g_missionPlayer->playerPosition);
	float otherDistance = vDist(&node->object->position, &g_missionPlayer->playerPosition);
	CMissionObject * first;
	CMissionObject * second;
	if (otherDistance >= ownDistance) {
		first = this->owner;
		second = node->object;
	} else {
		first = node->object;
		second = this->owner;
	}
	while (first->chainNext != NULL) {
		first = first->chainNext;
	}
	first->chainNext = second;
	second->chainPrev = first;
	second->target = &first->followPoint;
}

// Address: 0x000CC270
// Queues a box around this frame's step and a sphere around the position, unless it stands still on the ground
void CRouteWalker::QueueCollisionQueries() {
	D3DVECTOR steps[2];
	CMissionObject * owner = this->owner;
	if (owner->speed == 0.0f && owner->verticalSpeed == 0.0f && !(owner->flags & 0x80)) {
		this->floor.results.objectResultCnt = 0;
		this->floor.results.stageResultCnt = 0;
		this->around.results.objectResultCnt = 0;
		this->around.results.stageResultCnt = 0;
		return;
	}
	{
		steps[0] = owner->position;
		steps[0].y += 3.0f;
		steps[1] = this->position;
		steps[1].y -= 1.0f;
		g_collisionManager.PointsBounds(&this->floor.bounds, steps, 2);
		g_collisionManager.addQuery(&this->floor, -1);
	}
	{
		steps[0].x = 0.0f;
		steps[0].y = 7.0f;
		steps[0].z = 0.0f;
		TransformVertex(&this->center.x, &steps[0].x);
	}
	g_collisionManager.makeAABB(&this->around.bounds, &this->center, 1, this->radius);
	g_collisionManager.addQuery(&this->around, -1);
}

// Address: 0x000CC390
// Pushes the object away from the stage and objects touching its sphere, by the average of their normals
void CRouteWalker::PushAwayFromContacts() {
	SegmentHits contacts;
	D3DVECTOR sum;
	if (g_collisionManager.TraceSphere(&this->around.results, &this->center, this->radius, &contacts, 0xFFFF, -1)) {
		UINT i;
		sum.x = 0.0f;
		sum.y = 0.0f;
		sum.z = 0.0f;
		SegmentStageHit * stage = contacts.stage;
		for (i = 0; i < contacts.stageCnt; i++, stage++) {
			vAdd(&sum, &stage->offset);
		}
		SegmentObjectHit * object = contacts.object;
		for (i = 0; i < contacts.objectCnt; i++, object++) {
			vAdd(&sum, &object->tri.offset);
		}
		vProd(&sum, &sum, 1.0f / (float)(contacts.stageCnt + contacts.objectCnt));
		vAdd(&this->position, &sum);
		this->contactNormal = sum;
		this->owner->flags |= 0x200;
	}
}

// Address: 0x000CC4B0
void CRouteWalker::RaiseSpeedToLimit(float limit) {
	if (this->owner->speed < limit) {
		this->owner->speed += this->params->accelStep * g_step;
		if (this->owner->speed > limit) {
			this->owner->speed = limit;
		}
	}
	CMissionObject * owner = this->owner;
	if (owner->chainPrev != NULL) {
		if (owner->flags & 0x40) {
			owner->speed = owner->chainPrev->speed;
			return;
		}
		owner->speed += this->params->accelStep * g_step;
		CMissionObject * current = this->owner;
		limit += this->params->catchUpSpeed;
		if (limit < current->speed) {
			current->speed = limit;
		}
	}
}

// Address: 0x000CC540
// Sets flag 0x400 when it faces the way the player is moving
BOOL CRouteWalker::IsFacingPlayerDirection() {
	if (vDot(&g_missionPlayer->moveVector, &this->heading) > 0.85f) {
		this->owner->flags |= 0x400;
		return TRUE;
	}
	return FALSE;
}

inline void CRouteWalker::stopSound() {
	if (this->handle != -1) {
		this->owner->StopSoundHandle(&this->handle);
	}
}

void CMissionComponent::DrawFreezeCam(unsigned phase) {
}

void CMissionComponent::LateUpdate() {
}
