/* JSRF Decompilation: JSRF/Actor/PathEnemyMotion.cpp
Object 0x000C7240-0x000CBCCF (this file holds the first part, up to
0x000C941F): the class CPathEnemy (vtable 0x001CE1C8, 77 slots), an enemy
of the mission that walks along the path and picks the player up. It derives
from CActBase and from the path node CPathNode (vtable 0x001CE1B8) at
offset 0x44; its second vtable 0x001CE1C0 (slots 0x000C6090, 0x000C9EB0) is
the node's, stored over 0x001CE1B8 by the constructor.

Slots 17 (0x000D47F0), 27 and 38 (0x000C7CD0), 32 and 36 (0x000C7DB0) are
inline functions: the linker folded copies into one body. Slot 15 is folded
into 0x000B3DE0 like the other classes. The class has no scalar deleting
destructor of its own in this file: 0x000C87B0 is the compiler's.
*/

#include <string.h>
#include "CPathEnemy.hpp"
#include "../Core/KeyframeAnimation.hpp"

// Address: 0x002162F8
// The animation that Counterpart_MAYBE switches to, by the index of the current one in the file
static int g_animationCounterparts[0x28] = { 0, 1, 32, 32, 32, 32, 32, 32, 32, 32, 0, 0, 1, 1, 32, 32, 32, 32, 32, 32, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 32, 1, 1, 1, 1, 32, 32, 32 };

// Address: 0x000C9420
// Status: matching
// Each sphere-collider branch writes its mask and part types as constants (VC7
// keeps the type in ecx and cross-jumps the three tails); the moving case shares
// one call of addColliderSphereQuery after its if/else, the static case has its
// own. The segment end points are struct copies with y adjusted afterwards. The
// zero block is written twice because the original lays the early one out inline
// and jumps back to it from the end.
void CPathEnemy::UpdateCollisionQueries() {
	UINT flags = this->flags;
	if (flags & 0x100) {
		this->hits = NULL;
	}
	if (flags & 0x4000100) {
		this->queries[0].results.objectResultCnt = 0;
		this->queries[0].results.stageResultCnt = 0;
		this->queries[1].results.objectResultCnt = 0;
		this->queries[1].results.stageResultCnt = 0;
		this->queries[2].results.objectResultCnt = 0;
		this->queries[2].results.stageResultCnt = 0;
	} else {
		if ((flags & 0x2200000) && !(flags & 0x1000000) && this->state != 5) {
			if (this->speed != 0.0f) {
				g_collisionManager.setupSphereCollider(this->collider, this->colliderTemplate);
				if (this->flags & 0x200000) {
					this->bodyMask1 = 4;
					this->collider->parts[0].type = 2;
					this->collider->parts[1].type = 2;
				} else {
					this->bodyMask1 = 2;
					this->collider->parts[0].type = 1;
					this->collider->parts[1].type = 1;
				}
				g_collisionManager.addColliderSphereQuery((ColliderSphereQuery *)&this->bodyMask1);
			} else {
				this->hits = NULL;
			}
		} else {
			g_collisionManager.setupSphereCollider(this->collider, this->colliderTemplate);
			this->bodyMask1 = 2;
			this->collider->parts[0].type = 1;
			this->collider->parts[1].type = 1;
			g_collisionManager.addColliderSphereQuery((ColliderSphereQuery *)&this->bodyMask1);
		}
		if (this->flags & 0x2000000) {
			D3DVECTOR points[2];
			D3DVECTOR * source = &this->foot0;
			points[1] = *source;
			points[0] = *source;
			points[0].y += 3.0f;
			g_collisionManager.PointsBounds(&this->queries[3].bounds, points, 2);
			g_collisionManager.addQuery(&this->queries[3], this->m_ActID);
			source = &this->foot1;
			points[1] = *source;
			points[0] = *source;
			points[0].y += 3.0f;
			g_collisionManager.PointsBounds(&this->queries[4].bounds, points, 2);
			g_collisionManager.addQuery(&this->queries[4], this->m_ActID);
			source = &this->foot2;
			points[1] = *source;
			points[0] = *source;
			points[0].y += 3.0f;
			g_collisionManager.PointsBounds(&this->queries[5].bounds, points, 2);
			g_collisionManager.addQuery(&this->queries[5], this->m_ActID);
			PushMatrix();
			this->model->LoadMeshMatrix(0xB);
			TransformVertex(&this->sweepFrom.x, NULL);
			PopMatrix();
			g_collisionManager.makeAABB(&this->queries[1].bounds, (D3DVECTOR *)&this->sweepFrom, 1, this->sweepFrom.w);
			g_collisionManager.addQuery(&this->queries[1], this->m_ActID);
			return;
		}
		if ((this->flags & 0x80) || this->speed != 0.0f || this->fall != 0.0f) {
			D3DVECTOR points[2];
			D3DVECTOR * position = &this->position;
			D3DVECTOR * draw = &this->drawPosition;
			points[0] = *position;
			points[0].y += 3.0f;
			points[1] = *draw;
			points[1].y -= 1.0f;
			g_collisionManager.PointsBounds(&this->queries[0].bounds, points, 2);
			g_collisionManager.addQuery(&this->queries[0], -1);
			PushMatrix();
			this->model->LoadMeshMatrix(8);
			TransformVertex(&this->sweepFrom.x, NULL);
			PopMatrix();
			g_collisionManager.makeAABB(&this->queries[1].bounds, (D3DVECTOR *)&this->sweepFrom, 1, this->sweepFrom.w);
			g_collisionManager.addQuery(&this->queries[1], -1);
			points[0] = *position;
			points[0].y += this->sweepTo.w;
			points[1] = *draw;
			points[1].y += this->sweepTo.w;
			g_collisionManager.makeAABB(&this->queries[2].bounds, points, 2, this->sweepTo.w);
			g_collisionManager.addQuery(&this->queries[2], -1);
			return;
		}
		this->queries[0].results.objectResultCnt = 0;
		this->queries[0].results.stageResultCnt = 0;
		this->queries[1].results.objectResultCnt = 0;
		this->queries[1].results.stageResultCnt = 0;
		this->queries[2].results.objectResultCnt = 0;
		this->queries[2].results.stageResultCnt = 0;
	}
}

// Address: 0x000C9860
// Status: matching
void CPathEnemy::ResolveSweptSphere() {
	if (this->queries[1].results.stageResultCnt > 0 || this->queries[1].results.objectResultCnt > 0) {
		SegmentHits hits;
		if (g_collisionManager.TraceSweptSphere(&this->queries[1].results, (D3DVECTOR *)&this->sweepFrom, (D3DVECTOR *)&this->sweepTo, this->sweepFrom.w, &hits, 0xFFFF, 0, -1)) {
			D3DVECTOR target;
			D3DVECTOR toTarget;
			D3DVECTOR toSphere;
			D3DVECTOR cross;
			target.x = this->sweepTo.x;
			target.y = this->sweepTo.y;
			target.z = this->sweepTo.z;
			float nearest = 10000.0f;
			for (UINT i = 0; i < hits.stageCnt; i++) {
				if ((hits.stage[i].flags & 0x824) && nearest > hits.stage[i].distance) {
					nearest = hits.stage[i].distance;
					D3DVECTOR * normal = &hits.stage[i].normal;
					this->contactNormal = *normal;
					vAddProd(&target, normal, this->sweepFrom.w + 2.0f);
				}
			}
			for (UINT i = 0; i < hits.objectCnt; i++) {
				if ((hits.object[i].tri.flags & 0x824) && nearest > hits.object[i].tri.distance) {
					nearest = hits.object[i].tri.distance;
					D3DVECTOR * normal = &hits.object[i].tri.normal;
					this->contactNormal = *normal;
					vAddProd(&target, normal, this->sweepFrom.w + 2.0f);
				}
			}
			float nearestLow = 10000.0f;
			for (UINT i = 0; i < hits.stageCnt; i++) {
				SegmentStageHit * hit = &hits.stage[i];
				if ((hit->flags & 0x41B) && nearestLow > hit->distance) {
					D3DVECTOR point = hit->point;
					vAddProd(&point, &hit->normal, this->sweepFrom.w);
					target.y = point.y;
					nearestLow = hit->distance;
				}
			}
			for (UINT i = 0; i < hits.objectCnt; i++) {
				SegmentObjectHit * hit = &hits.object[i];
				if ((hit->tri.flags & 0x41B) && nearestLow > hit->tri.distance) {
					D3DVECTOR point = hit->tri.point;
					vAddProd(&point, &hit->tri.normal, this->sweepFrom.w);
					target.y = point.y;
					nearestLow = hit->tri.distance;
				}
			}
			this->sweepTo.x = target.x;
			this->sweepTo.y = target.y;
			this->sweepTo.z = target.z;
			vDiff(&toTarget, &target, &this->drawPosition);
			float length = vNorm(&toTarget);
			vDiff(&toSphere, &target, (D3DVECTOR *)&this->sweepFrom);
			this->angles.x -= ATan(toSphere.y, length);
			toSphere.y = 0.0f;
			vVecProd(&cross, &toTarget, &toSphere);
			if (cross.y >= 0.0f) {
				this->angles.y += ATan(vNorm(&toSphere), length);
			} else {
				this->angles.y -= ATan(vNorm(&toSphere), length);
			}
		}
	}
	this->position = this->drawPosition;
}

// Address: 0x000C9BB0
// Status: matching
void CPathEnemy::AddSweepQuery() {
	this->sweepFrom = this->sweepTo;
	PushMatrix();
	this->model->LoadMeshMatrix(7);
	TransformVertex(&this->sweepTo.x, NULL);
	PopMatrix();
	D3DVECTOR points[2];
	points[0].x = this->sweepFrom.x;
	points[0].y = this->sweepFrom.y;
	points[0].z = this->sweepFrom.z;
	points[1].x = this->sweepTo.x;
	points[1].y = this->sweepTo.y;
	points[1].z = this->sweepTo.z;
	g_collisionManager.makeAABB(&this->queries[1].bounds, points, 2, this->sweepFrom.w);
	g_collisionManager.addQuery(&this->queries[1], -1);
	g_collisionManager.setupSphereCollider(this->collider, this->colliderTemplate);
	this->bodyMask1 = 2;
	this->collider->parts[0].type = 1;
	this->collider->parts[1].type = 1;
	g_collisionManager.addColliderSphereQuery((ColliderSphereQuery *)&this->bodyMask1);
}

// Address: 0x000C9CC0
// Status: matching
// Quality: stand-in (floats zeroed and copied as DWORDs through casts)
// The float result is the constant 0 that the original loads for the caller. The
// height goes through a local: y + v, v + y and += all load verticalSpeed first.
float CPathEnemy::MoveForward() {
	if (this->flags & 0x200) {
		*(DWORD *)&this->speed = 0;
	}
	D3DVECTOR forward;
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
	this->drawPosition.x = forward.x * this->speed + this->drawPosition.x;
	float y = this->drawPosition.y;
	this->drawPosition.y = y + this->verticalSpeed;
	this->drawPosition.z = forward.z * this->speed + this->drawPosition.z;
	EnemyConfig * config = this->params->config;
	this->verticalSpeed = this->verticalSpeed - config->gravity;
	float limit = -this->params->config->maxFallSpeed;
	if (this->verticalSpeed < limit) {
		*(DWORD *)&this->verticalSpeed = *(DWORD *)&limit;
	}
	return 0.0f;
}

// Address: 0x000C9D70
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CPathEnemy::FaceTarget() {
	int * angles = &this->angles.x;
	this->prevHeading = angles[1];
	if (!(this->flags & 2)) {
		CFlock * mission = this->params->mission;
		if (!(mission->flags & 2)) {
			*angles = g_missionGeometry->MoveAngleTowards(*angles, *(int *)&mission->angles.x, this->params->config->turnRate);
			angles[1] = g_missionGeometry->MoveAngleTowards(angles[1], *(int *)&this->params->mission->angles.y, this->params->config->turnRate);
			return;
		}
	}
	D3DVECTOR direction;
	direction.x = g_missionPlayer->playerPosition.x - this->position.x;
	direction.y = g_missionPlayer->playerPosition.y - this->position.y;
	direction.z = g_missionPlayer->playerPosition.z - this->position.z;
	g_missionGeometry->TurnTowards(angles, &direction, this->params->config->turnRate);
}

// Address: 0x000C9E40
// Status: matching
// Quality: stand-in (a float copied as a DWORD through casts)
void CPathEnemy::ApproachSpeed(float targetSpeed) {
	EnemyConfig * config = this->params->config;
	float accel = config->accel;
	if (this->flags & 0x10) {
		targetSpeed = config->walkSpeed + config->walkSpeed;
		accel = accel * 4.0f;
	}
	if (this->speed < targetSpeed) {
		this->speed = accel + this->speed;
		if (this->speed > targetSpeed) {
			*(DWORD *)&this->speed = *(DWORD *)&targetSpeed;
		}
	} else if (this->speed > targetSpeed) {
		this->speed = this->speed - config->decel;
	}
}

// Address: 0x000C9EB0
// Status: matching
// The test of the owner reads the member (so VC7 keeps the null test after the
// dereference); the calls use a local, which keeps the owner in esi across them.
// The offsets from the node (this is the node at 0x44 in the original) come out
// the same as the plain method's.
void CPathEnemy::RemoveFromPath() {
	CFlockState_MAYBE * machine = (CFlockState_MAYBE *)this->params->mission->flockState_MAYBE;
	if (machine->current == (CPathNode *)this) {
		machine->current = this->next;
	}
	CPathNode::RemoveFromPath();
	if ((this->owner->flags & 0x2000) && this->owner != NULL) {
		CFlock * owner = this->owner;
		owner->SetDelete(owner);
		owner->SetDeleteChild(owner->m_lpChild);
	}
	g_missionGeometry->ShowTextOverlay();
}

// Address: 0x000C9F10
// Status: matching
// The randomized z stays on the FPU stack (a local) while x is computed.
void CPathEnemy::AimAtWanderPoint() {
	D3DVECTOR target = this->wanderCentre_MAYBE;
	D3DVECTOR direction;
	if (this->params->mission->flags & 0x400) {
		target.x = (g_missionPlayer->random->get() * 40.0f - 20.0f) + target.x;
		float z = g_missionPlayer->random->get() * 40.0f - 20.0f + target.z;
		direction.y = 0.0f;
		direction.x = target.x - this->drawPosition.x;
		direction.z = z - this->drawPosition.z;
		float squares = direction.x * direction.x + direction.z * direction.z;
		float length = FSqrt(squares);
		this->speed = length / (float)this->params->config->hopFrames;
		g_missionGeometry->TurnTowards(&this->angles.x, &direction, 0x71C);
	} else {
		direction.y = 0.0f;
		direction.x = target.x - this->drawPosition.x;
		direction.z = target.z - this->drawPosition.z;
		this->speed = this->params->config->hopDistance / (float)this->params->config->hopFrames;
		g_missionGeometry->TurnTowards(&this->angles.x, &direction, 0x2AAA);
	}
	if (this->speed > 1.8518518f) {
		this->speed = 1.85185182f;
	}
	this->verticalSpeed = (float)this->params->config->hopFrames * this->params->config->gravity * 0.5f + this->fall;
}

// Address: 0x000CA070
// Status: matching
// Defined `inline` (and kept out of line) so that VC7 compiles it after its
// callers: otherwise Airborne assumes that ecx survives the call.
void CPathEnemy::MarkGroundHit() {
	UINT flags = this->flags;
	if (!(flags & 4)) {
		for (EnemyContact * hit = this->hits; hit != NULL; hit = hit->next) {
			if (hit->kind == 0) {
				this->flags = flags | 4;
				return;
			}
		}
	}
}

// Address: 0x000CA0A0
// Status: matching
// The second loop adds the first record of the objects every time: the original
// does not advance its pointer.
void CPathEnemy::PushOutOfSphere(CollisionQuery * query, D3DVECTOR4 * sphere) {
	SegmentHits hits;
	if (g_collisionManager.TraceSphere(&query->results, (D3DVECTOR *)sphere, sphere->w, &hits, 0xFFFF, -1)) {
		D3DVECTOR sum = { 0.0f, 0.0f, 0.0f };
		SegmentStageHit * stage = hits.stage;
		for (UINT i = 0; i < hits.stageCnt; i++) {
			vAdd(&sum, &stage[i].offset);
		}
		SegmentObjectHit * object = hits.object;
		for (UINT i = 0; i < hits.objectCnt; i++) {
			vAdd(&sum, &object->tri.offset);
		}
		vProd(&sum, &sum, 1.0f / (float)(hits.objectCnt + hits.stageCnt));
		vAdd(&this->drawPosition, &sum);
		this->contactNormal = sum;
		this->flags |= 0x200;
	}
}

// Address: 0x000CA1C0
// Status: matching
// Each arm copies its contact point before taking the normal, adds the offset
// and stores the draw position (x before z) and the normal itself: VC7 merges
// the identical tails after register allocation, and the split gives the
// original's registers and the lea of the point (docs/compiler.md, identical
// arms). With vAddProd in both arms VC7 computes sphere->w + 1.0f before the
// test and keeps it on the x87 stack, as the original does. One tail after the
// if steps the hit pointer to the point instead (add eax).
void CPathEnemy::StopAtSweepContact(CollisionQuery * query, D3DVECTOR4 * sphere) {
	SegmentHits hits;
	void * hit;
	D3DVECTOR points[2];
	points[0] = this->position;
	points[0].y = points[0].y + sphere->w;
	points[1] = this->drawPosition;
	points[1].y = points[1].y + sphere->w;
	if (g_collisionManager.TraceSweptSphere(&query->results, &points[0], &points[1], sphere->w, &hits, 0xFFFF, 0, -1)) {
		D3DVECTOR target;
		D3DVECTOR * normal;
		if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
			target = ((SegmentStageHit *)hit)->point;
			normal = &((SegmentStageHit *)hit)->normal;
			vAddProd(&target, normal, sphere->w + 1.0f);
			this->drawPosition.x = target.x;
			this->drawPosition.z = target.z;
			this->contactNormal = *normal;
		} else {
			target = ((SegmentObjectHit *)hit)->tri.point;
			normal = &((SegmentObjectHit *)hit)->tri.normal;
			vAddProd(&target, normal, sphere->w + 1.0f);
			this->drawPosition.x = target.x;
			this->drawPosition.z = target.z;
			this->contactNormal = *normal;
		}
		this->flags |= 0x200;
	}
}

// The horizontal difference a - b (y cleared), as WalkPath writes it.
static inline void FlatDiff(D3DVECTOR * out, const D3DVECTOR * a, const D3DVECTOR * b) {
	out->x = a->x - b->x;
	out->y = 0.0f;
	out->z = a->z - b->z;
}

// Address: 0x000CA2F0
// Status: matching
// Quality: stand-in (the heading and the arrive distance are stored through pointer locals, only as barriers for the order of the x87 code)
// Stores that the original keeps ahead of the following x87 code go through
// pointers, which VC7 does not move loads and stores across: the direction
// differences (FlatDiff, so the clear of flag 0x40 comes before the loads),
// arriveDistance (`range`) and angles.y (`heading`). Written directly, each was
// scheduled one or two x87 instructions later.
// Walks toward the origin of the path (0x60 of the node) and, near it, toward the
// player. Returns the horizontal distance minus the speed. The mission's word at
// 0x5C is read as a float (the speed near the player). One variable holds the sum
// of squares and then the distance (they share a stack slot in the original).
float CPathEnemy::WalkPath() {
	this->flags &= ~0x40;
	D3DVECTOR direction;
	FlatDiff(&direction, &this->origin, &this->drawPosition);
	float distance = direction.x * direction.x + direction.z * direction.z;
	distance = FSqrt(distance);
	EnemyParams * params = this->params;
	EnemyConfig * config = params->config;
	if (distance < config->nearDistance) {
		float speed = params->mission->speed;
		float * range = &this->arriveDistance;
		if (distance < *range) {
			*range = config->nearRadius;
			this->speed = speed;
			distance = distance - 1.0f;
			if (distance < 0.0f) {
				distance = 0.0f;
			}
			if (distance < speed) {
				this->speed = distance;
			}
			FlatDiff(&direction, &g_missionPlayer->playerPosition, &this->drawPosition);
		} else {
			*range = config->farRadius;
			if (speed < this->speed) {
				this->speed = this->speed - params->config->decel;
				if (this->speed < 0.0f) {
					this->speed = 0.0f;
				}
			} else if (this->speed == 0.0f) {
				FlatDiff(&direction, &g_missionPlayer->playerPosition, &this->drawPosition);
			}
		}
	} else if (!(this->flags & 0x80)) {
		this->arriveDistance = config->farRadius;
		float target;
		if (params->mission->flags & 2) {
			target = params->config->chaseSpeed_MAYBE;
		} else {
			target = params->config->walkSpeed;
		}
		float faster = target + params->config->catchUpSpeed_MAYBE;
		if (faster < distance - params->config->stopDistance) {
			target = faster;
		}
		this->ApproachSpeed(target);
	}
	if (distance < this->params->config->stopDistance) {
		this->flags |= 0x40;
	}
	Angles angles;
	if (this->turnTimer <= 0) {
	if (this->flags & 0x200) {
		g_missionGeometry->TurnTowards(&angles.x, &this->motion, 0x8000);
		if (vDist(&this->position, &this->turnStart) > 2.0f) {
			g_missionGeometry->TurnToSide(&this->contactNormal.x, &angles.x, 1);
		} else {
			g_missionGeometry->TurnToSide(&this->contactNormal.x, &angles.x, this->turnSide);
			this->turnSide = this->turnSide == 0;
		}
		this->turnTimer = rint(12.0f);
		this->turnStart = this->position;
	} else {
		angles = this->angles;
		int heading = ATan(direction.x, direction.z);
		int turn = g_missionGeometry->AngleDifference(angles.y, heading);
		turn = max(turn, -turn);
		if (this->turnSpeed > turn) {
			this->turnSpeed = turn;
		} else {
			this->turnSpeed = g_missionGeometry->MoveAngleTowards(this->turnSpeed, turn, this->params->config->turnAccel);
			if (this->turnSpeed > this->params->config->turnRate) {
				this->turnSpeed = this->params->config->turnRate;
			}
		}
		angles.y = g_missionGeometry->MoveAngleTowards(angles.y, heading, this->turnSpeed);
	}
	} else {
		angles = this->angles;
		this->turnTimer--;
	}
	g_missionGeometry->DirectionFromAngles(&angles.x, &direction.x);
	int * heading = &this->angles.y;
	*heading = angles.y;
	this->drawPosition.x = direction.x * this->speed + this->drawPosition.x;
	this->drawPosition.y = this->fall + this->drawPosition.y;
	this->drawPosition.z = direction.z * this->speed + this->drawPosition.z;
	return distance - this->speed;
}

// Address: 0x000CA6B0
// Status: matching
// Places the three vectors at 0x108 on the ground (queries 3 to 5) or lets each
// fall with its own speed at 0xF0, then sets the draw position and the angles
// from the triangle they make.
void CPathEnemy::PlaceFeet() {
	void * hit;
	D3DVECTOR axis;
	D3DVECTOR from;
	D3DVECTOR to;
	D3DVECTOR middle;
	SegmentHits hits;
	D3DVECTOR feet[3];
	this->flags |= 0x80;
	for (int i = 0; i < 3; i++) {
		CollisionQuery * query = &this->queries[3 + i];
		D3DVECTOR * source = &(&this->foot0)[i];
		if (query->results.stageResultCnt > 0 || query->results.objectResultCnt > 0) {
			to = *source;
			from = *source;
			from.y = from.y + 3.0f;
			if (g_collisionManager.TraceSegment(&query->results, &from, &to, &hits, 0xFFFF, -1)) {
				if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
					feet[i] = ((SegmentStageHit *)hit)->point;
					this->flags &= ~0x10000000;
				} else {
					feet[i] = ((SegmentObjectHit *)hit)->tri.point;
					this->flags |= 0x10000000;
				}
				this->footFall[i] = 0.0f;
				this->flags &= ~0x80;
				continue;
			}
		}
		feet[i] = *source;
		feet[i].y = feet[i].y + this->footFall[i];
		this->footFall[i] = this->footFall[i] - this->params->config->gravity;
		if (this->footFall[i] > this->params->config->maxFallSpeed) {
			this->footFall[i] = this->params->config->maxFallSpeed;
		}
	}
	vSubScaleAdd(&middle, &feet[0], &feet[1], 0.5f);
	vSubScaleAdd(&this->drawPosition, &middle, &feet[2], 0.5f);
	if (this->queries[1].results.stageResultCnt > 0 || this->queries[1].results.objectResultCnt > 0) {
		this->PushOutOfSphere(&this->queries[1], &this->sweepFrom);
	}
	vDiff(&axis, &middle, &feet[2]);
	g_missionGeometry->TurnTowards(&this->angles.x, &axis, 0x8000);
	vDiff(&axis, &feet[0], &feet[1]);
	PushIdentityMatrix();
	RotateX(-this->angles.x);
	RotateY(-this->angles.y);
	TransformNormal(&axis.x, &axis.x);
	PopMatrix();
	this->angles.z = -ATan(axis.y, axis.x);
}

// Address: 0x000CA920
// Status: matching
// Quality: stand-in (a float copied as a DWORD through casts)
// Moves the object to its draw position: on the three vectors (PlaceFeet) while
// bit 0x2000000 is set, otherwise on the ground found by query 0, falling when there
// is none.
void CPathEnemy::MoveToDrawPosition() {
	this->lastPosition = this->position;
	UINT flags = this->flags;
	if (flags & 0x4000100) {
		return;
	}
	flags &= ~0x200;
	this->flags = flags;
	if (flags & 0x2000000) {
		this->PlaceFeet();
		this->position = this->drawPosition;
		return;
	}
	if ((flags & 0x80) || this->speed != 0.0f || this->fall != 0.0f) {
		BOOL grounded = FALSE;
		if (this->queries[0].results.stageResultCnt > 0 || this->queries[0].results.objectResultCnt > 0) {
			void * hit;
			D3DVECTOR to;
			D3DVECTOR from;
			SegmentHits hits;
			from = this->position;
			from.y = from.y + 3.0f;
			to = this->drawPosition;
			if (!(flags & 0x200000)) {
				to.y = to.y - 1.0f;
			}
			if (g_collisionManager.TraceSegment(&this->queries[0].results, &from, &to, &hits, 0xFFFF, -1)) {
				if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
					grounded = TRUE;
					this->flags &= ~0x10000000;
					this->drawPosition = ((SegmentStageHit *)hit)->point;
				} else {
					grounded = TRUE;
					this->flags |= 0x10000000;
					this->drawPosition = ((SegmentObjectHit *)hit)->tri.point;
				}
			}
		}
		if (this->queries[1].results.stageResultCnt > 0 || this->queries[1].results.objectResultCnt > 0) {
			this->PushOutOfSphere(&this->queries[1], &this->sweepFrom);
		}
		if (this->queries[2].results.stageResultCnt > 0 || this->queries[2].results.objectResultCnt > 0) {
			this->StopAtSweepContact(&this->queries[2], &this->sweepTo);
		}
		if (grounded) {
			vDiff(&this->motion, &this->drawPosition, &this->position);
			flags = this->flags;
			if (!(flags & 0x200000)) {
				this->fall = this->motion.y;
			}
			this->flags = flags & ~0x80;
		} else {
			flags = this->flags;
			if (!(flags & 0x200000) && this->fall > 0.0f) {
				this->fall = 0.0f;
			}
			this->fall = this->fall - this->params->config->gravity;
			float limit = -this->params->config->maxFallSpeed;
			if (this->fall < limit) {
				*(DWORD *)&this->fall = *(DWORD *)&limit;
			}
			this->angles.x = 0;
			if (flags & 0x80) {
				if (!(flags & 0x400000) && this->fallStartY - this->drawPosition.y > 30.0f) {
					this->state = 0x1B;
					this->flags = flags | 0x400000;
				}
			} else {
				this->flags = flags | 0x80;
				this->fallStartY = this->drawPosition.y;
			}
		}
		this->position = this->drawPosition;
		return;
	}
	this->position = this->drawPosition;
}

// Address: 0x000CAC10
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts, and the pose held in a void pointer cast back at each call)
void CPathEnemy::UpdateAnimation() {
	if (this->flags & 0x100) {
		return;
	}
	int animationState = this->animation_state;
	if (animationState != this->lastAnimationState) {
		this->animationPhase = 0;
		this->lastAnimationState = animationState;
		*(DWORD *)&this->blendFrame = 0;
		*(DWORD *)&this->frame = 0;
		this->blendAnimation = 0;
		this->overlay = NULL;
		this->usePose2 = 1;
	}
	(this->*this->animationStates[animationState])();
	if (!(this->flags & 0x40000) || this->params->mission->kind == 10) {
		void * pose;
		if (this->usePose2 != 0) {
			pose = this->pose2;
		} else {
			pose = this->pose1;
		}
		if (this->blendAnimation != 0) {
			PoseTreeBlend(this->model->meshes, (Motion *)pose, 0, this->animation, this->frame, (Motion *)this->blendAnimation, this->blendFrame, this->blendWeight);
		} else {
			PoseTreeAtTime(this->model->meshes, (Motion *)pose, 0, this->animation, this->frame);
		}
		if (this->overlay != NULL) {
			PoseTree(this->model->meshes, (Motion *)pose, 0, (Motion *)pose, 0, this->overlay, this->overlayFrame);
		}
		if (this->usePose2 != 0) {
			PoseTreeBlend(this->model->meshes, this->pose1, 0, this->pose1, 0, this->pose2, 0, 0.33f);
		}
	}
}

// Address: 0x000CAD70
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::Stand_MAYBE() {
	Motion * limit;
	if (!(this->flags & 0x8000000) || (limit = this->file->entries[9]) == NULL) {
		this->overlay = NULL;
	} else {
		this->overlay = limit;
		addModOrClamp(limit, &this->overlayFrame, 0.5f, FALSE);
	}
	if (this->animationPhase == 0) {
		PoseTreeAtTime(this->model->meshes, this->blendPose, 0, this->pose1, 0);
		if (this->file->entries[17] == (Motion *)-1) {
			this->animation = this->file->entries[15];
		} else {
			this->animation = this->file->entries[17];
		}
		this->blendWeight = this->blendLeft = 0.8f;
		*(DWORD *)&this->frame = 0;
		*(DWORD *)&this->blendFrame = 0;
		this->blendAnimation = (int)this->blendPose;
		this->animationPhase++;
		return;
	}
	if (this->blendLeft <= 0.0f) {
		this->blendAnimation = 0;
		addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	} else {
		this->blendLeft = this->blendLeft - 0.2f;
		if (this->blendLeft < 0.0f) {
			*(DWORD *)&this->blendLeft = 0;
		}
		this->blendWeight = this->blendLeft;
	}
	if (DistanceSquaredXZ(&this->position, &this->lastPosition) != 0.0f) {
		this->animation_state = 1;
	}
}

// Address: 0x000CAED0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
// The scale of the last call is computed from blendWeight just stored (one load of
// nearness, stored with fst), which lets VC7 merge the tails of the two calls.
void CPathEnemy::Walk_MAYBE() {
	float closeness;
	Motion * limit;
	if (!(this->flags & 0x8000000) || (limit = this->file->entries[9]) == NULL) {
		this->overlay = NULL;
	} else {
		this->overlay = limit;
		addModOrClamp(limit, &this->overlayFrame, 0.5f, FALSE);
	}
	if (this->animationPhase == 0) {
		PoseTreeAtTime(this->model->meshes, this->blendPose, 0, this->pose1, 0);
		this->animation = this->file->entries[39];
		addModOrClamp(this->animation, &this->secondFrame, 0.5f, FALSE);
		this->blendWeight = this->blendLeft = 0.8f;
		*(DWORD *)&this->blendFrame = 0;
		*(DWORD *)&this->nearness = 0;
		this->frame = this->secondFrame;
		this->blendAnimation = (int)this->blendPose;
		this->animationPhase++;
		return;
	}
	closeness = DistanceSquaredXZ(&this->position, &this->lastPosition);
	if (closeness == 0.0f) {
		this->animation_state = 0;
		return;
	}
	if (this->blendLeft > 0.0f) {
		this->blendLeft = this->blendLeft - 0.2f;
		if (this->blendLeft < 0.0f) {
			*(DWORD *)&this->blendLeft = 0;
		}
		this->blendWeight = this->blendLeft;
		*(DWORD *)&this->nearness = 0;
		addModOrClamp(this->animation, &this->secondFrame, 0.35f, FALSE);
	} else {
		this->animation = this->file->entries[39];
		this->blendAnimation = (int)this->file->entries[14];
		this->blendFrame = this->frame = this->secondFrame;
		closeness = closeness * 1.44f;
		if (closeness > 1.0f) {
			closeness = 1.0f;
		}
		float delta = closeness - this->nearness;
		if (FAbs(delta) < 0.1f) {
			this->nearness = closeness;
		} else if (delta > 0.0f) {
			this->nearness = this->nearness + 0.1f;
		} else {
			this->nearness = this->nearness - 0.1f;
		}
		this->blendWeight = this->nearness;
		addModOrClamp(this->animation, &this->secondFrame, (this->blendWeight * 0.3f + 0.7f) * 0.5f, FALSE);
	}
}

// Address: 0x000CB130
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::Hop_MAYBE() {
	float ratio = (float)this->animation->frames / (float)this->params->config->hopFrames;
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[18];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, ratio * 0.5f, TRUE);
}

// Address: 0x000CB1A0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce19() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[19];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animation_state = 4;
	}
}

// Address: 0x000CB200
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayLoop21() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[21];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000CB250
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce20() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[20];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, TRUE);
}

// Address: 0x000CB2A0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::LookAround_MAYBE() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[15];
		*(DWORD *)&this->frame = 0;
		*(DWORD *)&this->overlayFrame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
	if (this->overlay == NULL) {
		if (g_missionPlayer->random->get() < 0.01f) {
			this->overlay = this->file->entries[16];
		}
	} else if (addModOrClamp(this->overlay, &this->overlayFrame, 0.5f, TRUE)) {
		this->overlay = NULL;
		*(DWORD *)&this->overlayFrame = 0;
	}
}

// Address: 0x000CB360
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce2() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[2];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, TRUE);
}

// Address: 0x000CB3B0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce27() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[27];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB410
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce28() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[28];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB470
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce29() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[29];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB4D0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce7() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[7];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animation_state = 0;
	}
}

// Address: 0x000CB530
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce22() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[22];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB590
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce23() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[23];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB5F0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce24() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[24];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB650
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce6() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[6];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animation_state = 0;
	}
}

// Address: 0x000CB6B0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce33() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[33];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB720
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce34() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[34];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB790
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce35() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[35];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB800
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce36() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[36];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CB870
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::GrabPlayer_MAYBE() {
	if (this->animationPhase == 0) {
		if (this->slot != 1) {
			this->animation = this->file->entries[38];
		} else {
			this->animation = this->file->entries[37];
		}
		*(DWORD *)&this->frame = 0;
		PoseTreeAtTime(this->model->meshes, this->blendPose, 0, this->pose1, 0);
		this->blendAnimation = (int)this->blendPose;
		*(DWORD *)&this->blendFrame = 0;
		this->blendWeight = 0.8f;
		this->usePose2 = 0;
		this->animationPhase++;
		return;
	}
	this->blendWeight = this->blendWeight - 0.2f;
	if (this->blendWeight <= 0.0f) {
		this->animation_state = 0x15;
	}
}

// Address: 0x000CB950
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::HoldPlayer_MAYBE() {
	if (this->animationPhase == 0) {
		if (this->slot != 1) {
			this->animation = this->file->entries[38];
		} else {
			this->animation = this->file->entries[37];
		}
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000CB9C0
// Status: matching
void CPathEnemy::PlayOnce29FromFrame11() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[29];
		this->frame = 11.0f;
		this->usePose2 = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CBA30
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce22Again() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[22];
		*(DWORD *)&this->frame = 0;
		this->usePose2 = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animationPhase = 2;
	}
}

// Address: 0x000CBAA0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::Counterpart_MAYBE() {
	if (this->animationPhase == 0) {
		UINT i = 0;
		Motion ** entry = this->file->entries;
		do {
			if (this->animation == *entry) {
				this->animation = this->file->entries[g_animationCounterparts[i]];
				break;
			}
			i++;
			entry++;
		} while (i < 0x28);
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		this->animation_state = 0x19;
	}
}

// Address: 0x000CBB30
// Status: matching
void CPathEnemy::HoldLastFrame() {
	if (this->animationPhase == 0) {
		int last = this->animation->frames;
		this->animationPhase = 1;
		this->frame = (float)last - 1.0f;
	}
}

// Address: 0x000CBB70
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::Drop_MAYBE() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[12];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (this->animationPhase == 2) {
		this->animation_state = 0x1B;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000CBBD0
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce13() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[13];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, TRUE);
}

// Address: 0x000CBC20
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::Bounce_MAYBE() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[10];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	if (this->animationPhase == 2) {
		this->animation_state = 0x1D;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);
}

// Address: 0x000CBC80
// Status: matching
// Quality: stand-in (float members zeroed as DWORDs through casts)
void CPathEnemy::PlayOnce11() {
	if (this->animationPhase == 0) {
		this->animation = this->file->entries[11];
		*(DWORD *)&this->frame = 0;
		this->animationPhase = 1;
		return;
	}
	addModOrClamp(this->animation, &this->frame, 0.5f, TRUE);
}

// 0x000C87B0 is the scalar deleting destructor of CPathEnemy (slot 0): it
// calls the destructor 0x000C7240 and deletes the object when bit 0 of its
// argument is set.
