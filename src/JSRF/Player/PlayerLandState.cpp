/* JSRF Decompilation: JSRF/Player/PlayerLandState.cpp
CPlayer methods 0x00090640-0x000947E0.
*/

#include "PlayerLandState.hpp"

// Moves the player one step (speedForwards along its heading) and resolves
// the contacts of the five body points; on a contact *out gets the
// heading to take. Same shape as MoveStep / MoveAirborne for a wall
// ride: the stage is probed along the side (+-radius, a float at
// PlayerStats 0x134 of the move block) first. The result is 3 when the
// points find no contact.
// Each side tests its probe directly before joining the common contact path.
// Keeping the no-hit exit in each arm also preserves the heading pointer
// across the call without merging the probe results into a temporary.
// Address: 0x00090640
// Status: matching
// Quality: stand-in (the MoveStatsSide view, raw byte offsets into the character file, and gotos that only shape the code)
int CPlayer::MoveWallRide(int * out) {
	int result = 0;
	D3DVECTOR pos;
	D3DVECTOR normal;
	D3DVECTOR next;
	float side[3];
	D3DVECTOR offset;
	D3DVECTOR points[5];
	D3DVECTOR ray[3]; // from, to for the +radius side, to for the -radius side
	SegmentHits probe;
	D3DVECTOR offset2;
	D3DVECTOR moved[5];
	D3DVECTOR body;
	CollisionContact contacts[20];
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	SetTranslateTransformedCoord((float *)&this->triangleMoveX);
	SetTranslateTransformedCoord(&this->stagePushX);
	RotateY(this->angleY);
	RotateX(-this->savedPitch);
	TransformVertex(&body.x, (float *)(this->somePlayerFile1 + 0x108));
	SetTranslateTransformed(0.0f, 0.0f, this->speedForwards);
	TransformVertex(&next.x, (float *)(this->somePlayerFile1 + 0x108));
	PopMatrix();
	this->triangleMoveX = 0;
	this->triangleMoveY = 0;
	this->triangleMoveZ = 0;
	this->triangleTurn = 0;
	this->stagePushX = 0;
	this->stagePushY = 0;
	this->stagePushZ = 0;
	pos = next;
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0 || this->stageQuery.results.stageGrindPathResultCnt > 0 || this->stageQuery.results.objectGrindPathResultCnt > 0) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&pos.x);
		RotateY(this->angleY);
		RotateX(-this->savedPitch);
		SetTranslateTransformedCoord((float *)(this->somePlayerFile1 + 0x108));
		TransformVertex(&ray[0].x, NULL);
		side[0] = ((MoveStatsSide *)&this->stats->move[this->invincible])->sideRadius;
		side[1] = 0.0f;
		side[2] = 0.0f;
		TransformVertex(&ray[1].x, side);
		side[0] = -((MoveStatsSide *)&this->stats->move[this->invincible])->sideRadius;
		side[1] = 0.0f;
		side[2] = 0.0f;
		TransformVertex(&ray[2].x, side);
		PopMatrix();
		int * angle = out;
		if (this->wallOnNegativeX) {
			if (!g_collisionManager.TraceSegment(&this->stageQuery.results, &ray[0], &ray[2], &probe, 0x20, -1)) goto no_side_hit;
		} else {
			if (!g_collisionManager.TraceSegment(&this->stageQuery.results, &ray[0], &ray[1], &probe, 0x20, -1)) goto no_side_hit;
		}
		{
			void * hit;
			int heading;
			if (g_collisionManager.NearestContact(&probe, &hit)) {
				normal = ((SegmentObjectHit *)hit)->tri.normal;
				this->surfaceAttribute = ((SegmentObjectHit *)hit)->tri.attribute;
				MakePlane((float *)&this->surfacePlane, (float *)&((SegmentObjectHit *)hit)->tri.vertices[0], (float *)&((SegmentObjectHit *)hit)->tri.vertices[1], (float *)&((SegmentObjectHit *)hit)->tri.vertices[2]);
			} else {
				normal = ((SegmentStageHit *)hit)->normal;
				this->surfaceAttribute = ((SegmentStageHit *)hit)->attribute;
				MakePlane((float *)&this->surfacePlane, (float *)&((SegmentStageHit *)hit)->vertices[0], (float *)&((SegmentStageHit *)hit)->vertices[1], (float *)&((SegmentStageHit *)hit)->vertices[2]);
			}
			heading = this->HeadingOnPlane((TrianglePlane *)&this->surfacePlane);
			normal.y = 0.0f;
			vNormalized(&normal, &normal);
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&pos.x);
			RotateY(heading);
			RotateX(-this->savedPitch);
			TransformVertex(&points[0].x, (float *)(this->somePlayerFile1 + 0x114));
			TransformVertex(&points[1].x, (float *)(this->somePlayerFile1 + 0x120));
			TransformVertex(&points[2].x, (float *)(this->somePlayerFile1 + 0x12C));
			TransformVertex(&points[3].x, (float *)(this->somePlayerFile1 + 0x138));
			TransformVertex(&points[4].x, (float *)(this->somePlayerFile1 + 0x144));
			PopMatrix();
			UINT count = this->SweepSphere(&this->bodyPoints[0], &points[0], 0, contacts, 0, 0x1124, 2.0f);
			count = this->SweepSphere(&this->bodyPoints[1], &points[1], 0, contacts, count, 0x1124, 2.0f);
			count = this->SweepSphere(&this->bodyPoints[2], &points[2], 0, contacts, count, 0x1124, 2.0f);
			count = this->SweepSphere(&this->bodyPoints[3], &points[3], 0, contacts, count, 0x1124, 2.0f);
			count = this->SweepSphere(&this->bodyPoints[4], &points[4], 0, contacts, count, 0x1124, 2.0f);
			if (count > 0) {
				this->PushOut(&offset, contacts, count, NULL);
				vSum(&moved[0], &points[0], &offset);
				vSum(&moved[1], &points[1], &offset);
				vSum(&moved[2], &points[2], &offset);
				vSum(&moved[3], &points[3], &offset);
				vSum(&moved[4], &points[4], &offset);
				vAdd(&pos, &offset);
				UINT count2 = this->SweepBody(&moved[0], &points[0], contacts, count, 0x1124, 2.0f);
				if (count2 > count) {
					pos.x = next.x;
					pos.y = next.y;
					pos.z = next.z;
					this->PushOut(&offset2, contacts, count2, NULL);
					vAdd(&pos, &offset2);
				}
			} else {
				result = 3;
				goto finish;
			}
			*angle = this->TargetDirectionClass(&next, &pos, -this->savedPitch);
		}
		no_side_hit:
		return this->MoveAirborne(out, &next);
	}
finish:
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&pos.x);
	RotateY(this->angleY);
	RotateX(-this->savedPitch);
	SetTranslateTransformed(-*(float *)(this->somePlayerFile1 + 0x108), -*(float *)(this->somePlayerFile1 + 0x10C), -*(float *)(this->somePlayerFile1 + 0x110));
	TransformVertex(&this->position.x, NULL);
	TransformVertex(&this->bodyPoints[0].x, (float *)(this->somePlayerFile1 + 0x114));
	TransformVertex(&this->bodyPoints[1].x, (float *)(this->somePlayerFile1 + 0x120));
	TransformVertex(&this->bodyPoints[2].x, (float *)(this->somePlayerFile1 + 0x12C));
	TransformVertex(&this->bodyPoints[3].x, (float *)(this->somePlayerFile1 + 0x138));
	TransformVertex(&this->bodyPoints[4].x, (float *)(this->somePlayerFile1 + 0x144));
	PopMatrix();
	return result;
}

// Address: 0x00090CA0
// Status: matching
// Quality: stand-in (raw byte offsets into the character file, and a goto that only shapes the code)
// Airborne/ground variant of MoveWallRide that also keeps the step on the ground (wallQueryOn set: MoveAlongWall
// gives the ground point below) and tests the move against the rails and walls (FindRail, FindWall,
// HitStageDefault). The original calls FindWall with pos before pos is assigned (an uninitialized read); that is
// retained. Each of the two arms that start the step goes on to turn the step into the next position itself: the
// compiler merges the two tails, and a merged tail has its independent instructions in the reverse of the order
// they were written in. `ground` is also the push-out vector of PushOut (one slot in the original).
int CPlayer::MovePipeAir(int * heading, int railMode_MAYBE) {
	D3DVECTOR pos;
	int result = 0;
	D3DVECTOR ground;
	D3DVECTOR next;
	D3DVECTOR step;
	D3DVECTOR points[5];
	D3DVECTOR offset2;
	D3DVECTOR moved[5];
	CollisionContact contacts[20];
	if (this->wallQueryOn != 0) {
		this->wallHeading = this->MoveAlongWall(&ground);
		if (this->position.y >= ground.y) {
			ground.y = this->position.y;
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&ground.x);
			RotateY(this->wallHeading);
			SetTranslateTransformed(0.0f, this->someSpeed, 0.0f);
			TransformVertex(&step.x, NULL);
			PopMatrix();
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&step.x);
			RotateX(this->angleX);
			RotateZ(this->angleZ);
			RotateY(this->angleY);
			TransformVertex(&next.x, (float *)(this->somePlayerFile1 + 0x60));
			PopMatrix();
			goto moved;
		}
		this->wallQueryOn = 0;
	}
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	SetTranslateTransformedCoord((float *)&this->triangleOffset);
	SetTranslateTransformedCoord(&this->stagePushX);
	RotateY(this->wallHeading);
	SetTranslateTransformed(0.0f, this->someSpeed, this->speedForwards);
	TransformVertex(&step.x, NULL);
	PopMatrix();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&step.x);
	RotateX(this->angleX);
	RotateZ(this->angleZ);
	RotateY(this->angleY);
	TransformVertex(&next.x, (float *)(this->somePlayerFile1 + 0x60));
	PopMatrix();
moved:
	this->triangleMoveX = 0;
	this->triangleMoveY = 0;
	this->triangleMoveZ = 0;
	this->triangleTurn = 0;
	this->stagePushX = 0;
	this->stagePushY = 0;
	this->stagePushZ = 0;
	if (this->wallQueryOn == 0 && this->someSpeed > 0.0f) {
		if (this->FindWall(&step, &this->position)) {
			this->wallQueryOn = 1;
		}
		if (this->wallQueryOn == 0) {
			if (this->FindWall(&pos, &this->bodyPoint5) || this->FindWall(&pos, &this->bodyPoint6)) {
				this->wallQueryOn = 1;
			}
		}
	}
	pos = next;
	if (this->skipRailSearch_MAYBE == 0) {
		if (this->FindRail(&pos, &this->bodyPoint5, railMode_MAYBE) || this->FindRail(&pos, &this->bodyPoint6, railMode_MAYBE) || this->FindRail(&step, &this->position, railMode_MAYBE)) {
			return 2;
		}
	}
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0 || this->stageQuery.results.stageGrindPathResultCnt > 0 || this->stageQuery.results.objectGrindPathResultCnt > 0) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&pos.x);
		RotateX(this->angleX);
		RotateZ(this->angleZ);
		RotateY(this->angleY);
		SetTranslateTransformed(-*(float *)(this->somePlayerFile1 + 0x60), -*(float *)(this->somePlayerFile1 + 0x64), -*(float *)(this->somePlayerFile1 + 0x68));
		TransformVertex(&points[0].x, (float *)(this->somePlayerFile1 + 0x6C));
		TransformVertex(&points[1].x, (float *)(this->somePlayerFile1 + 0x78));
		TransformVertex(&points[2].x, (float *)(this->somePlayerFile1 + 0x84));
		TransformVertex(&points[3].x, (float *)(this->somePlayerFile1 + 0x90));
		TransformVertex(&points[4].x, (float *)(this->somePlayerFile1 + 0x9C));
		PopMatrix();
		UINT count = this->SweepSphere(&this->bodyPoints[0], &points[0], 0, contacts, 0, 0x1124, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[1], &points[1], 0, contacts, count, 0x1124, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[2], &points[2], 0, contacts, count, 0x1124, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[3], &points[3], 0, contacts, count, 0x1124, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[4], &points[4], 0, contacts, count, 0x1124, this->stats->move[this->invincible].stepDistance);
		if (count > 0) {
			this->PushOut(&ground, contacts, count, NULL);
			vSum(&moved[0], &points[0], &ground);
			vSum(&moved[1], &points[1], &ground);
			vSum(&moved[2], &points[2], &ground);
			vSum(&moved[3], &points[3], &ground);
			vSum(&moved[4], &points[4], &ground);
			vAdd(&pos, &ground);
			UINT count2 = this->SweepBody(&moved[0], &points[0], contacts, count, 0x1124, this->stats->move[this->invincible].stepDistance);
			if (count2 > count) {
				pos.x = next.x;
				pos.y = next.y;
				pos.z = next.z;
				this->PushOut(&offset2, contacts, count2, NULL);
				vAdd(&pos, &offset2);
			}
			*heading = this->TargetDirectionClass(&next, &pos, -this->pitch);
		}
		result = this->HitStageDefault(&pos, &this->angleX, &this->bodyPoint5);
		if (result == 0) {
			result = this->HitStageDefault(&pos, &this->angleX, &this->bodyPoint6);
		}
	}
	this->bodyPoint5 = pos;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&pos.x);
	RotateX(this->angleX);
	RotateZ(this->angleZ);
	RotateY(this->angleY);
	TransformVertex(&this->bodyPoint6.x, &g_bodyPoint6Offset_MAYBE.x);
	SetTranslateTransformed(-*(float *)(this->somePlayerFile1 + 0x60), -*(float *)(this->somePlayerFile1 + 0x64), -*(float *)(this->somePlayerFile1 + 0x68));
	TransformVertex(&this->position.x, NULL);
	TransformVertex(&this->bodyPoints[0].x, (float *)(this->somePlayerFile1 + 0x6C));
	TransformVertex(&this->bodyPoints[1].x, (float *)(this->somePlayerFile1 + 0x78));
	TransformVertex(&this->bodyPoints[2].x, (float *)(this->somePlayerFile1 + 0x84));
	TransformVertex(&this->bodyPoints[3].x, (float *)(this->somePlayerFile1 + 0x90));
	TransformVertex(&this->bodyPoints[4].x, (float *)(this->somePlayerFile1 + 0x9C));
	PopMatrix();
	this->grindMaskFlag_MAYBE = 0;
	this->stageMaskFlag_MAYBE = 0;
	return result;
}

// Check contacts in priority order. The contact-state switches preserve the
// original byte promotion and its separate handling of states 0, 1 and 2.
// Address: 0x00091380
// Status: matching
// Quality: stand-in (the speed out pointer declared as int and passed on as float through casts)
int CPlayer::FindPriorityContact(int * animation, int * speed) {
	if (MoveStateInSomeRange()) {
		return 0;
	}
	if (HasControllerInRange()) {
		return 0;
	}
	this->contactController = -1;
	this->contactTeam = -1;
	for (UINT i = 0; i < 8; i++) {
		for (ColliderResult * c = (ColliderResult *)this->sphereContacts; c != NULL; c = c->next) {
			UINT kind = g_contactTypeOrder[i];
			if (c->otherType != kind) {
				continue;
			}
			switch (kind) {
			case 0:
				switch (c->selfVariant_MAYBE) {
				case 1: return 0;
				}
				switch (c->otherVariant_MAYBE) {
				case 0:
				case 2:
				case 3:
					return TakeStageContact(animation, (float *)speed, 0.5f);
				case 1:
					TakeStageContact(animation, (float *)speed, 1.0f);
					return 0;
				default:
					return 0;
				}
			case 1:
				switch (c->selfVariant_MAYBE) {
				case 1: case 3: return 0;
				}
				return FindDeepestContactType1(animation, (float *)speed);
			case 4:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType4(animation, (float *)speed);
			case 5:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType5(animation, (float *)speed);
			case 9:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType9(animation, (float *)speed);
			case 6:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType6(animation, (float *)speed);
			case 7:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType7(animation, (float *)speed);
			case 8:
				switch (c->selfVariant_MAYBE) {
				case 0: break;
				case 1: case 2: return 0;
				}
				return FindDeepestContactType8(animation, (float *)speed);
			}
		}
	}
	return 0;
}

// Address: 0x00091580
// Status: matching
void CPlayer::UpdateLightHit() {
	int first;
	int second;
	FollowTagStamina();
	int kind = FindPriorityContact(&first, &second);
	int angle = 0;
	int turn = MoveStep(&angle, NULL);
	ClearOverlayState();
	if (g_groundContactMethods[kind] != NULL && (this->*g_groundContactMethods[kind])(first, second)) {
		return;
	}
	(this->*g_groundTurnMethods[turn])(angle);
}

// Address: 0x00091600
// Status: matching
void CPlayer::GroundTurn0(int direction) {
	(this->*g_groundTurn0Handlers[direction])();
}

// Address: 0x00091610
// Status: matching
void CPlayer::GroundTurn1(int direction) {
	(this->*g_groundTurn1Handlers[direction])();
}

// Address: 0x00091620
// Status: matching
void CPlayer::GroundTurn2(int direction) {
	(this->*g_groundTurn2Handlers[direction])();
}

// Address: 0x00091630
// Status: matching
void CPlayer::GroundTurn3(int direction) {
	(this->*g_groundTurn3Handlers[direction])();
}

// Address: 0x00091640
// Status: matching
void CPlayer::GroundCoast() {
	if (this->contactFlag_MAYBE) {
		if (!this->tiredTimer) {
			NextState(1);
		}
	} else if (this->animationDone) {
		if (this->dead && !this->willPlayVictoryDance) {
			die(0x16);
		} else if (!this->tiredTimer) {
			NextState(1);
		} else {
			this->contactFlag_MAYBE = 1;
			this->requestedAnimation = 1;
		}
	} else if (IsOnHalfpipe()) {
		if (this->speedForwards >= 0.0f) {
			this->angleY = TurnAngle(this->angleY, this->downHeading, 0x38E);
		} else {
			this->angleY = TurnAngle(this->angleY, this->downHeading + 0x8000, 0x38E);
		}
	} else {
		ApplyDeceleration();
	}
}

// Address: 0x00091720
// Status: matching
void CPlayer::GroundStop() {
	if (this->contactFlag_MAYBE) {
		if (!this->tiredTimer) {
			NextState(1);
		}
	} else if (this->animationDone) {
		if (this->dead && !this->willPlayVictoryDance) {
			die(0x16);
		} else if (!this->tiredTimer) {
			NextState(1);
		} else {
			this->contactFlag_MAYBE = 1;
			this->requestedAnimation = 1;
		}
	} else if (IsOnHalfpipe()) {
		if (this->speedForwards >= 0.0f) {
			this->angleY = TurnAngle(this->angleY, this->downHeading, 0x38E);
		} else {
			this->angleY = TurnAngle(this->angleY, this->downHeading + 0x8000, 0x38E);
		}
	} else {
		this->speedForwards = 0.0f;
		this->deceleration = 0.0f;
	}
}

// Address: 0x00091810
// Status: matching
void CPlayer::UpdateQueryFrame() {
	AddStageQuery();
	SetupSphereQuery();
	PlaceBackTag();
}

// Address: 0x00091830
// Status: matching
void CPlayer::UpdateAirborne() {
	int first;
	int second;
	FollowTagStamina();
	int kind = FindPriorityContact(&first, &second);
	int angle = 0;
	int turn = MoveAirborne(&angle, NULL);
	ClearOverlayState();
	if (g_airContactMethods[kind] != NULL && (this->*g_airContactMethods[kind])(first, second)) {
		return;
	}
	(this->*g_airTurnMethods[turn])(angle);
}

// Address: 0x000918B0
// Status: matching
void CPlayer::AirTurn0(int direction) {
	(this->*g_airTurn0Handlers[direction])();
}

// Address: 0x000918C0
// Status: matching
void CPlayer::AirTurn1(int direction) {
	(this->*g_airTurn1Handlers[direction])();
}

// Address: 0x000918D0
// Status: matching
void CPlayer::AirTurn2(int direction) {
	(this->*g_airTurn2Handlers[direction])();
}

// Address: 0x000918E0
// Status: matching
void CPlayer::AirTurn3(int direction) {
	(this->*g_airTurn3Handlers[direction])();
}

// Address: 0x000918F0
// Status: matching
// Quality: stand-in (the fall step and limit read through the LANDV and LAND view casts)
void CPlayer::ApplyFallStep() {
	this->someSpeed -= LANDV(this)->fallStep;
	float limit = -LAND(this)->fallLimit;
	if (this->someSpeed < limit) {
		this->someSpeed = limit;
	}
}

// Address: 0x00091930
// Status: matching
// Quality: stand-in (the divisor read through the MOVE view cast over params)
void CPlayer::EnterLightHit() {
	this->deceleration = -(this->speedForwards / MOVE(this)->decelDivisor);
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = HasStateFlag100_MAYBE() ? 0x98 : 0x9B;
}

// The fall and the rise of the jump are triangular (see PlayerAirState:
// SetJumpCurve is the same body): the speed changes by a step each frame and
// the steps add up to the distance over n frames (1 + 2 + ... + n).
// Address: 0x00091980
// Status: matching
// Quality: stand-in (the steps written through the LANDV view cast over the player)
void CPlayer::SetJumpSteps(float distance, UINT riseFrames, UINT fallFrames) {
	UINT rise = 0;
	for (UINT i = 0; i < riseFrames; i++) {
		rise += i + 1;
	}
	LANDV(this)->riseStep = distance / rise;
	this->someSpeed = riseFrames * LANDV(this)->riseStep;
	UINT fall = 0;
	for (UINT j = 0; j < fallFrames; j++) {
		fall += j + 1;
	}
	LANDV(this)->fallStep = distance / fall;
}

// Address: 0x00091A10
// Status: matching
// Quality: stand-in (the step written through the LANDV view cast over the player)
void CPlayer::SetFallStep(float distance, UINT fallFrames) {
	UINT fall = 0;
	for (UINT i = 0; i < fallFrames; i++) {
		fall += i + 1;
	}
	LANDV(this)->fallStep = distance / fall;
	this->someSpeed = 0.0f;
}

// Address: 0x00091A60
// Status: matching
// Quality: stand-in (the pitch written through the LANDV view cast, and the angle read as an int through a cast of a pointer member)
// One leaf per combination of the contact sign and the sign of the speed,
// written out: VC7 then computes the speed compare once and keeps a zero in
// esi, where the ternary forms give setcc code.
void CPlayer::SetPitchFromSlope() {
	int contact = (int)this->slopeAngle;
	this->angleX = 0;
	this->angleZ = 0;
	if (this->groundObjectHeld_MAYBE != 0) {
		if (contact <= 0) {
			if (this->speedForwards < 0.0f) {
				LANDV(this)->pitch = 0;
			} else {
				LANDV(this)->pitch = contact;
			}
		} else {
			if (this->speedForwards < 0.0f) {
				LANDV(this)->pitch = contact;
			} else {
				LANDV(this)->pitch = 0;
			}
		}
	} else {
		if (contact > 0) {
			if (this->speedForwards < 0.0f) {
				LANDV(this)->pitch = 0;
			} else {
				LANDV(this)->pitch = contact;
			}
		} else {
			if (this->speedForwards < 0.0f) {
				LANDV(this)->pitch = contact;
			} else {
				LANDV(this)->pitch = 0;
			}
		}
	}
}

// Address: 0x00091AB0
// Status: matching
void CPlayer::UpdateTagFrame() {
	PlaceBackTag();
}

// Address: 0x00091AC0
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the damage read through the LAND view cast)
void CPlayer::UpdateDrown() {
	this->position.x += this->respawnStepX;
	this->position.y += this->respawnStepY;
	this->position.z += this->respawnStepZ;
	FollowTagStamina();
	ClearOverlayState();
	if (--this->respawnTimer == 0) {
		CPlayerInput * state = (CPlayerInput *)getParentAction();
		state->playerMember->startSpeed = 0.0f;
		state->playerMember->startPosMaybe.x = this->deathWarpPosition.x;
		state->playerMember->startPosMaybe.y = this->deathWarpPosition.y;
		state->playerMember->startPosMaybe.z = this->deathWarpPosition.z;
		state->playerMember->startAngleX = this->deathWarpAngleX;
		state->playerMember->startAngleMaybe = this->deathWarpAngleY;
		state->playerMember->startAngleZ = this->deathWarpAngleZ;
		ResetAtStart(state->playerMember, this->willPlayVictoryDance);
		if (this->racePathMember != NULL) {
			((PlayerProgress *)this->racePathMember)->section = this->deathWarpSection;
		}
		this->cameraMode = 3;
		this->requestedAnimation = 0x9E;
		this->movementState = 0xC;
		SetCameraFade_MAYBE(0, 0x3C888889); // 1/60 as a float
		StopLoopSound();
		dealDamage_MAYBE(LAND(this)->damageB, -1, 0, 0);
	}
}

// Address: 0x00091C00
// Status: matching
void CPlayer::WaitForNextState() {
	FollowTagStamina();
	ClearOverlayState();
	if (this->animationDone) {
		NextState(1);
	}
}

// Address: 0x00091C30
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the damage read through the LAND view cast)
void CPlayer::UpdatePitRespawn() {
	this->position.x += this->respawnStepX;
	this->position.y += this->respawnStepY;
	this->position.z += this->respawnStepZ;
	FollowTagStamina();
	ClearOverlayState();
	if (--this->respawnTimer == 0) {
		CPlayerInput * state = (CPlayerInput *)getParentAction();
		state->playerMember->startSpeed = 0.0f;
		state->playerMember->startPosMaybe.x = this->startPosition.x;
		state->playerMember->startPosMaybe.y = this->startPosition.y;
		state->playerMember->startPosMaybe.z = this->startPosition.z;
		state->playerMember->startAngleX = this->startAngles[0];
		state->playerMember->startAngleMaybe = this->startAngles[1];
		state->playerMember->startAngleZ = this->startAngles[2];
		ResetAtStart(state->playerMember, this->willPlayVictoryDance);
		if (this->racePathMember != NULL) {
			((PlayerProgress *)this->racePathMember)->section = this->startSection;
		}
		this->cameraMode = 3;
		this->requestedAnimation = 0x9F;
		this->movementState = 0xE;
		SetCameraFade_MAYBE(0, 0x3C888889); // 1/60 as a float
		StopLoopSound();
		dealDamage_MAYBE(LAND(this)->damageB, -1, 0, 0);
	}
}

// Address: 0x00091D70
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the damage read through the LAND view cast)
void CPlayer::UpdatePit() {
	this->position.x += this->respawnStepX;
	this->position.y += this->respawnStepY;
	this->position.z += this->respawnStepZ;
	FollowTagStamina();
	ClearOverlayState();
	if (--this->respawnTimer == 0) {
		CPlayerInput * state = (CPlayerInput *)getParentAction();
		state->playerMember->startSpeed = 0.0f;
		state->playerMember->startPosMaybe.x = this->deathWarpPosition.x;
		state->playerMember->startPosMaybe.y = this->deathWarpPosition.y;
		state->playerMember->startPosMaybe.z = this->deathWarpPosition.z;
		state->playerMember->startAngleX = this->deathWarpAngleX;
		state->playerMember->startAngleMaybe = this->deathWarpAngleY;
		state->playerMember->startAngleZ = this->deathWarpAngleZ;
		ResetAtStart(state->playerMember, this->willPlayVictoryDance);
		if (this->racePathMember != NULL) {
			((PlayerProgress *)this->racePathMember)->section = this->deathWarpSection;
		}
		this->cameraMode = 3;
		this->requestedAnimation = 0x9F;
		this->movementState = 0x10;
		SetCameraFade_MAYBE(0, 0x3C888889); // 1/60 as a float
		StopLoopSound();
		dealDamage_MAYBE(LAND(this)->damageB, -1, 0, 0);
	}
}

// Address: 0x00091EB0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseLightHit() {
	this->cameraMode = 3;
	this->deceleration = this->speedForwards / MOVE(this)->reverseDecelDivisor_MAYBE;
	this->skipRailSearch_MAYBE = 1;
	this->speedForwards = this->speedForwards * -1.0f;
	ApplyDeceleration();
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = IsOnHalfpipe() ? 0x95 : 0x91;
	return 1;
}

// Address: 0x00091F30
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseHitDamaged() {
	this->cameraMode = 3;
	this->deceleration = this->speedForwards / MOVE(this)->reverseDecelDivisor_MAYBE;
	this->skipRailSearch_MAYBE = 1;
	this->speedForwards = this->speedForwards * -1.0f;
	ApplyDeceleration();
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x95;
	dealDamage_MAYBE(LAND(this)->damageA, 2, 2, 1);
	return 1;
}

// Address: 0x00091FC0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseHeavyHit() {
	this->speedForwards = this->speedForwards * -0.3f;
	this->cameraMode = 3;
	this->deceleration = -(this->speedForwards / MOVE(this)->reverseDecelDivisor_MAYBE);
	this->skipRailSearch_MAYBE = 1;
	SetFallStep(LAND(this)->landDistance, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x96;
	dealDamage_MAYBE(LAND(this)->damageA, 2, 2, 1);
	return 1;
}

// Address: 0x00092060
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseHalfHeavyHit() {
	this->speedForwards = this->speedForwards * -0.5f;
	this->cameraMode = 3;
	this->deceleration = -(this->speedForwards / MOVE(this)->reverseDecelDivisor_MAYBE);
	this->skipRailSearch_MAYBE = 1;
	SetFallStep(LAND(this)->landDistance, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x96;
	dealDamage_MAYBE(LAND(this)->damageA, 2, 2, 1);
	return 1;
}

// Address: 0x00092100
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::StartBackwardJump() {
	this->cameraMode = 3;
	this->speedForwards = -0.92592591f;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetJumpSteps(LAND(this)->landDistance, LAND(this)->landFrames >> 1, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	VECV(this)->to = VECV(this)->from;
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x96;
	this->triangleOffset.y = 0;
	return 1;
}

// Address: 0x000921A0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseLightHitAnim95() {
	this->cameraMode = 3;
	this->deceleration = this->speedForwards / MOVE(this)->decelDivisor;
	this->skipRailSearch_MAYBE = 1;
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x95;
	this->speedForwards = this->speedForwards * -1.0f;
	return 1;
}

// Address: 0x00092200
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ReverseLightHitAnim91() {
	this->cameraMode = 3;
	this->deceleration = this->speedForwards / MOVE(this)->decelDivisor;
	this->skipRailSearch_MAYBE = 1;
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x91;
	this->speedForwards = this->speedForwards * -1.0f;
	return 1;
}

// Address: 0x00092260
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::StartForwardJump() {
	this->cameraMode = 3;
	this->speedForwards = 0.92592591f;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetJumpSteps(LAND(this)->landDistance, LAND(this)->landFrames >> 1, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	VECV(this)->to = VECV(this)->from;
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x99;
	this->triangleOffset.y = 0;
	return 1;
}

// Address: 0x00092300
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::LightHitBrakeAnim94() {
	this->cameraMode = 3;
	this->deceleration = -(this->speedForwards / MOVE(this)->decelDivisor);
	this->skipRailSearch_MAYBE = 1;
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x94;
	return 1;
}

// Address: 0x00092350
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::LightHitBrakeAnim92() {
	this->cameraMode = 3;
	this->deceleration = -(this->speedForwards / MOVE(this)->decelDivisor);
	this->skipRailSearch_MAYBE = 1;
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x92;
	return 1;
}

// Address: 0x000923A0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::StartBackwardJumpPlain_MAYBE() {
	this->cameraMode = 3;
	this->speedForwards = -0.92592591f;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetJumpSteps(LAND(this)->landDistance, LAND(this)->landFrames >> 1, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x96;
	return 1;
}

// Address: 0x00092410
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::FallSlowedAnim95() {
	this->speedForwards = this->speedForwards * 0.3f;
	this->cameraMode = 3;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetFallStep(LAND(this)->landDistance, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x95;
	return 1;
}

// Address: 0x00092490
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::StartForwardJumpPlain_MAYBE() {
	this->cameraMode = 3;
	this->speedForwards = 0.92592591f;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetJumpSteps(LAND(this)->landDistance, LAND(this)->landFrames >> 1, LAND(this)->landFrames >> 1);
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x99;
	return 1;
}

// Address: 0x00092500
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::FallSlowedAnim99() {
	this->speedForwards = this->speedForwards * 0.3f;
	this->cameraMode = 3;
	this->deceleration = 0.0f;
	this->skipRailSearch_MAYBE = 1;
	SetFallStep(LAND(this)->landDistance, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = 0x99;
	return 1;
}

// The player at 0x10DC: where the respawn puts it (position and angles)
// Address: 0x00092580
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the saved place written through the VEC10 view cast)
int CPlayer::Drown() {
	this->cameraMode = 11;
	this->respawnTimer = 60;
	playDrownSound_MAYBE();
	CEffectManager * mission = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (mission != NULL) {
		mission->CreateEffect(0x18, &this->deathWarpHit, NULL);
	}
	this->requestedAnimation = 0x9D;
	SetCameraFade_MAYBE(0xFF000000, 0x3C888889); // 1/60 as a float
	float x = this->deathWarpHit.x;
	this->position.x = x;
	float z = this->deathWarpHit.z;
	this->movementState = 11;
	this->position.z = z;
	this->respawnStepX = (x - this->lastPosition.x) * 0.5f;
	this->respawnStepY = (this->position.y - this->lastPosition.y) * 0.3f;
	this->respawnStepZ = (z - this->lastPosition.z) * 0.5f;
	PlayProfKDrown();
	VEC10(this)->saved = this->deathWarpPosition;
	VEC10(this)->angles[0] = this->deathWarpAngleX;
	VEC10(this)->angles[1] = this->deathWarpAngleY;
	VEC10(this)->angles[2] = this->deathWarpAngleZ;
	return 1;
}

// Address: 0x00092690
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the saved place written through the VEC10 view cast)
int CPlayer::EnterPitRespawn() {
	this->cameraMode = 11;
	this->respawnTimer = 60;
	this->requestedAnimation = 0x80;
	SetCameraFade_MAYBE(0xFF000000, 0x3C888889); // 1/60 as a float
	this->respawnStepX = this->position.x - this->lastPosition.x;
	this->movementState = 13;
	this->respawnStepY = this->position.y - this->lastPosition.y;
	this->respawnStepZ = this->position.z - this->lastPosition.z;
	PlayProfKPit();
	VEC10(this)->saved = this->startPosition;
	VEC10(this)->angles[0] = this->startAngles[0];
	VEC10(this)->angles[1] = this->startAngles[1];
	VEC10(this)->angles[2] = this->startAngles[2];
	return 1;
}

// Address: 0x00092750
// Status: matching
// Quality: stand-in (a float written as its bit pattern, and the saved place written through the VEC10 view cast)
int CPlayer::PitFall() {
	this->cameraMode = 11;
	this->respawnTimer = 60;
	this->requestedAnimation = 0x80;
	SetCameraFade_MAYBE(0xFF000000, 0x3C888889); // 1/60 as a float
	this->respawnStepX = this->position.x - this->lastPosition.x;
	this->movementState = 15;
	this->respawnStepY = this->position.y - this->lastPosition.y;
	this->respawnStepZ = this->position.z - this->lastPosition.z;
	PlayProfKPit();
	VEC10(this)->saved = this->deathWarpPosition;
	VEC10(this)->angles[0] = this->deathWarpAngleX;
	VEC10(this)->angles[1] = this->deathWarpAngleY;
	VEC10(this)->angles[2] = this->deathWarpAngleZ;
	return 1;
}

// Address: 0x00092810
// Status: matching
void CPlayer::dropBall() {
	D3DVECTOR direction;
	direction.x = 0.0f;
	direction.y = 1.0f;
	direction.z = 0.0f;
	if (this->heldItem == 10) {
		g_CarriedBall.ThrowBall(this->controllerIndex, -1, &this->attachPointsWorld[12], &direction, this->bodyPoints, 2);
		this->heldItem = -1;
	}
}

// Address: 0x00092870
// Status: matching
void CPlayer::ThrowHeldBall() {
	D3DVECTOR forward;
	D3DVECTOR direction;
	forward.x = 0.0f;
	forward.y = 0.0f;
	forward.z = 1.0f;
	if (this->heldItem == 10) {
		PushIdentityMatrix();
		RotateX(this->angleX);
		RotateZ(this->angleZ);
		RotateY(this->angleY);
		TransformNormal(&direction.x, &forward.x);
		PopMatrix();
		g_CarriedBall.ThrowBall(this->controllerIndex, -1, &this->attachPointsWorld[12], &direction, this->bodyPoints, 3);
		this->heldItem = -1;
	}
}

// Address: 0x00092910
// Status: matching
void CPlayer::PassBall(int controllerIndex, int team) {
	if (controllerIndex != -1 && this->heldItem == 10) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(controllerIndex + 0xC));
		if (state != NULL) {
			CPlayer * other = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (other != NULL && other->movementState != 0x15) {
				other->heldItem = 10;
				this->heldItem = -1;
				g_CarriedBall.SetState(1);
				g_CarriedBall.PickUp(controllerIndex, team);
				return;
			}
		}
	}
	dropBall();
}

// Address: 0x000929A0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
void CPlayer::EnterHeavyHit() {
	SetFallStep(LAND(this)->landDistance, LAND(this)->landFrames >> 1);
	SetPitchFromSlope();
	LANDV(this)->pitch = 0;
	this->movementState = 10;
	this->requestedAnimation = HasStateFlag100_MAYBE() ? 0x97 : 0x9A;
}

// Address: 0x00092A00
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::DamageThrowsBall() {
	this->cameraMode = 3;
	this->deceleration = -(this->speedForwards / MOVE(this)->reverseDecelDivisor_MAYBE);
	this->skipRailSearch_MAYBE = 1;
	ApplyDeceleration();
	this->movementState = 9;
	this->contactFlag_MAYBE = 0;
	this->requestedAnimation = 0x81;
	dealDamage_MAYBE(LAND(this)->damageC, 3, 2, 1);
	ThrowHeldBall();
	return 1;
}

// Damage dispatch by speed class: calls the handler of table row 0-8 chosen
// by the current speed and the speed of the hit (thresholds 1.3888888 and
// 0.6944444), for the kind. The store of invulnerableTimer is written once
// after the chain, which VC7 copies into each arm (as the original has it).
// Address: 0x00092A80
// Status: matching
void CPlayer::DispatchDamage(int kind, float hitSpeed) {
	if (this->speedForwards > 1.3888888f) {
		if (hitSpeed > 1.3888888f) {
			(this->*g_damageFastHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_damageFastMidHandlers[kind])();
		} else {
			(this->*g_damageFastSoftHandlers[kind])();
		}
	} else if (this->speedForwards > 0.6944444f) {
		if (hitSpeed > 1.3888888f) {
			(this->*g_damageMidHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_damageMidMidHandlers[kind])();
		} else {
			(this->*g_damageMidSoftHandlers[kind])();
		}
	} else {
		if (hitSpeed > 1.3888888f) {
			(this->*g_damageSlowHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_damageSlowMidHandlers[kind])();
		} else {
			(this->*g_damageSlowSoftHandlers[kind])();
		}
	}
	this->invulnerableTimer = *this->params;
}

// Address: 0x00092C10
// Status: matching
void CPlayer::DispatchContact(int kind, float hitSpeed) {
	if (this->speedForwards > 1.3888888f) {
		if (hitSpeed > 1.3888888f) {
			(this->*g_contactFastHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_contactFastMidHandlers[kind])();
		} else {
			(this->*g_contactFastSoftHandlers[kind])();
		}
	} else if (this->speedForwards > 0.6944444f) {
		if (hitSpeed > 1.3888888f) {
			(this->*g_contactMidHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_contactMidMidHandlers[kind])();
		} else {
			(this->*g_contactMidSoftHandlers[kind])();
		}
	} else {
		if (hitSpeed > 1.3888888f) {
			(this->*g_contactSlowHardHandlers[kind])();
		} else if (hitSpeed > 0.6944444f) {
			(this->*g_contactSlowMidHandlers[kind])();
		} else {
			(this->*g_contactSlowSoftHandlers[kind])();
		}
	}
	this->invulnerableTimer = *this->params;
}

// Preserve the selected handler result while refreshing the contact timer.
// UpdateGrindState reads this result through g_grindContactMethods[1] to decide whether
// to stop dispatching; all four original arms keep that result in eax.
// Address: 0x00092DA0
// Status: matching
int CPlayer::DispatchContactResult(int kind, float hitSpeed) {
	int result;
	if (this->speedForwards > 1.3888888f) {
		if (hitSpeed > 1.3888888f) {
			result = (this->*g_resultFastHardHandlers[kind])();
		} else {
			result = (this->*g_resultFastSoftHandlers[kind])();
		}
	} else {
		if (hitSpeed > 1.3888888f) {
			result = (this->*g_resultNotFastHardHandlers[kind])();
		} else {
			result = (this->*g_resultNotFastSoftHandlers[kind])();
		}
	}
	this->invulnerableTimer = *this->params;

	return result;
}

// Address: 0x00092E40
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
int CPlayer::ResetBoost(int animation, int hitSpeed) {
	this->boostTimer = 0;
	this->speedForwards = MOVE2(this)->resetSpeed;
	return 0;
}

// Address: 0x00092E70
// Status: matching
void CPlayer::GrindTimedContact_MAYBE(int animation, int hitSpeed) {
	(this->*g_grindTimedHandlers[animation])();
	this->invulnerableTimer = *this->params;
}

// Address: 0x00092E90
// Status: matching
void CPlayer::GunContact(int animation, int hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	(this->*g_gunContactHandlers[animation])();
}

// Address: 0x00092EB0
// Status: matching
void CPlayer::AirGunContact(int animation, int hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	(this->*g_airGunContactHandlers[animation])();
}

// Address: 0x00092ED0
// Status: matching
// Quality: stand-in (the parameters and fields reached through the MOVE, LAND and LANDV view casts over params, the stats and the player)
void CPlayer::EnterDrop() {
	if (this->dead != 0 && this->willPlayVictoryDance == 0) {
		die(0x16);
		return;
	}
	this->movementState = MOVESTATE_DROP;
	this->cameraMode = CAMMODE_DEFAULT;
	this->dropFrames = DMG(this)->dropTime * 60.0f;
	this->speedForwards = this->speedForwards * 0.5f;
	this->deceleration = -(this->speedForwards / MOVE2(this)->decelDivisor);
	this->dropFade_MAYBE = 1.0f;
	this->invulnerableTimer = *this->params;
	this->requestedAnimation = 0xA6;
}

// Address: 0x00092F60
// Status: matching
int CPlayer::ResetBoostToFlatSkate(int animation, int hitSpeed) {
	this->boostTimer = 0;
	this->speedForwards = this->stats->move[this->invincible].flatSkateSpeed;
	return 0;
}

// Address: 0x00092F90
// Status: matching
void CPlayer::GroundTimedContact_MAYBE(int animation, int hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	(this->*g_groundTimedHandlers[animation])();
	this->invulnerableTimer = *this->params;
}

// Address: 0x00092FC0
// Status: matching
void CPlayer::AirTimedContact_MAYBE(int animation, int hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	(this->*g_airTimedHandlers[animation])();
	this->invulnerableTimer = *this->params;
}

// Address: 0x0020DADC
UINT g_contactTypeOrder[8] = { 6, 9, 7, 5, 4, 8, 0, 1 };

extern int vsItems_MAYBE[8];
// Address: 0x0020DAFC
int vsItems_MAYBE[8] = { 1, 2, 3, 4, 6, 7, 8, 9 };


// Address: 0x0020DB1C
PlayerAngleMethod g_groundTurnMethods[4] = {
	&CPlayer::GroundTurn0,
	&CPlayer::GroundTurn1,
	&CPlayer::GroundTurn2,
	&CPlayer::GroundTurn3
};

// Address: 0x0020DB2C
PlayerMethod g_groundTurn0Handlers[8] = {
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit
};

// Address: 0x0020DB4C
PlayerMethod g_groundTurn1Handlers[8] = {
	&CPlayer::GroundCoast,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop,
	&CPlayer::GroundStop
};

// Address: 0x0020DB6C
PlayerMethod g_groundTurn2Handlers[8] = {
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit,
	&CPlayer::EnterHeavyHit
};

// Address: 0x0020DB8C
PlayerMethod g_groundTurn3Handlers[8] = {
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast,
	&CPlayer::GroundCoast
};

// Address: 0x0020DBAC
PlayerAngleMethod g_airTurnMethods[4] = {
	&CPlayer::AirTurn0,
	&CPlayer::AirTurn1,
	&CPlayer::AirTurn2,
	&CPlayer::AirTurn3
};

// Address: 0x0020DBBC
PlayerMethod g_airTurn0Handlers[8] = {
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep
};

// Address: 0x0020DBDC
PlayerMethod g_airTurn1Handlers[8] = {
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit,
	&CPlayer::EnterLightHit
};

// Address: 0x0020DBFC
PlayerMethod g_airTurn2Handlers[8] = {
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep
};

// Address: 0x0020DC1C
PlayerMethod g_airTurn3Handlers[8] = {
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep,
	&CPlayer::ApplyFallStep
};

// Address: 0x0020DC3C
PlayerIntMethod g_damageFastHardHandlers[12] = { &CPlayer::ReverseRamHit91, &CPlayer::ReverseRamLayerA4, &CPlayer::ReverseRamLayerA5, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::RamHitA3, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DC6C
PlayerIntMethod g_damageFastMidHandlers[12] = { &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DC9C
PlayerIntMethod g_damageFastSoftHandlers[12] = { &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::ShoutBump, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DCCC
PlayerIntMethod g_damageMidHardHandlers[12] = { &CPlayer::PassBallBackJump, &CPlayer::PassBallBackJump, &CPlayer::PassBallBackJump, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::RamHitA3, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DCFC
PlayerIntMethod g_damageMidMidHandlers[12] = { &CPlayer::ReverseRamHit91, &CPlayer::ReverseRamLayerA4, &CPlayer::ReverseRamLayerA5, &CPlayer::ReverseLightContact, &CPlayer::LayerHitA4, &CPlayer::LayerHitA5, &CPlayer::RamHitA3, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DD2C
PlayerIntMethod g_damageMidSoftHandlers[12] = { &CPlayer::ReverseRamHit91, &CPlayer::ReverseRamLayerA4, &CPlayer::ReverseRamLayerA5, &CPlayer::ReverseLightContact, &CPlayer::LayerHitA4, &CPlayer::LayerHitA5, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DD5C
PlayerIntMethod g_damageSlowHardHandlers[12] = { &CPlayer::PassBallBackJump, &CPlayer::PassBallBackJump, &CPlayer::PassBallBackJump, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::PassBallForwardJump, &CPlayer::PassBallForwardJump, &CPlayer::PassBallForwardJump, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DD8C
PlayerIntMethod g_damageSlowMidHandlers[12] = { &CPlayer::PassBallReverseHit, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::RamHitA3, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DDBC
PlayerIntMethod g_damageSlowSoftHandlers[12] = { &CPlayer::PassBallReverseLight, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::ReverseLightContact, &CPlayer::LayerHitA4, &CPlayer::LayerHitA5, &CPlayer::RamHitA3, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DDEC
PlayerIntMethod g_contactFastHardHandlers[12] = { &CPlayer::DropBallReverseHalfHeavy, &CPlayer::DropBallLayerA4, &CPlayer::DropBallLayerA5, &CPlayer::DealRamDamage, &CPlayer::DealRamDamage, &CPlayer::DealRamDamage, &CPlayer::RamHitA94, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DE1C
PlayerIntMethod g_contactFastMidHandlers[12] = { &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::DealRamDamage, &CPlayer::DealRamDamage, &CPlayer::DealRamDamage, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DE4C
PlayerIntMethod g_contactFastSoftHandlers[12] = { &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::BumpRam, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DE7C
PlayerIntMethod g_contactMidHardHandlers[12] = { &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::RamHitA94, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DEAC
PlayerIntMethod g_contactMidMidHandlers[12] = { &CPlayer::DropBallReverseHalfHeavy, &CPlayer::DropBallLayerA4, &CPlayer::DropBallLayerA5, &CPlayer::RamReverseHeavy, &CPlayer::RamLayerA4, &CPlayer::RamLayerA5, &CPlayer::RamHitA94, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DEDC
PlayerIntMethod g_contactMidSoftHandlers[12] = { &CPlayer::DropBallReverseHalfHeavy, &CPlayer::DropBallLayerA4, &CPlayer::DropBallLayerA5, &CPlayer::RamReverseHeavy, &CPlayer::RamLayerA4, &CPlayer::RamLayerA5, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DF0C
PlayerIntMethod g_contactSlowHardHandlers[12] = { &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::PassBallForwardJumpPlain, &CPlayer::PassBallForwardJumpPlain, &CPlayer::PassBallForwardJumpPlain, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DF3C
PlayerIntMethod g_contactSlowMidHandlers[12] = { &CPlayer::PassBallReverseHeavy, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::SlowRamHit91, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::RamHitA94, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DF6C
PlayerIntMethod g_contactSlowSoftHandlers[12] = { &CPlayer::PassBallReverseHeavy, &CPlayer::RamLayerA4Slow, &CPlayer::RamLayerA5Slow, &CPlayer::RamReverseHeavy, &CPlayer::RamLayerA4, &CPlayer::RamLayerA5, &CPlayer::RamHitA94, &CPlayer::RamLayerA4Pass, &CPlayer::RamLayerA5Pass, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DF9C
PlayerIntMethod g_resultFastHardHandlers[12] = { &CPlayer::ReverseDropBall, &CPlayer::ReverseDropBall, &CPlayer::ReverseDropBall, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::RamStart, &CPlayer::RamStart, &CPlayer::RamStart, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DFCC
PlayerIntMethod g_resultFastSoftHandlers[12] = { &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020DFFC
PlayerIntMethod g_resultNotFastHardHandlers[12] = { &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::PassBallBackJumpPlain, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::PassBallForwardJumpPlain, &CPlayer::PassBallForwardJumpPlain, &CPlayer::PassBallForwardJumpPlain, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E02C
PlayerIntMethod g_resultNotFastSoftHandlers[12] = { &CPlayer::ReverseDropBall, &CPlayer::ReverseDropBall, &CPlayer::ReverseDropBall, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::LoseSpeedDamage, &CPlayer::RamStart, &CPlayer::RamStart, &CPlayer::RamStart, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E05C
PlayerIntMethod g_grindTimedHandlers[12] = { &CPlayer::TiredBackJumpPlain, &CPlayer::TiredBackJumpPlain, &CPlayer::TiredBackJumpPlain, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired, &CPlayer::ResetRamTired };

// Address: 0x0020E08C
PlayerIntMethod g_miscContactHandlers[12] = { &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::ReverseLightHitAnim95, &CPlayer::ReverseLightHitAnim91, &CPlayer::ReverseLightHitAnim91, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::LightHitBrakeAnim94, &CPlayer::LightHitBrakeAnim92, &CPlayer::LightHitBrakeAnim92 };

// Address: 0x0020E0BC
PlayerIntMethod g_damageMisc1Handlers[12] = { &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::FallSlowedAnim95, &CPlayer::FallSlowedAnim95, &CPlayer::FallSlowedAnim95, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::FallSlowedAnim99, &CPlayer::FallSlowedAnim99, &CPlayer::FallSlowedAnim99 };

// Address: 0x0020E0EC
PlayerIntMethod g_gunContactHandlers[12] = { &CPlayer::GunHitRandomA4A5, &CPlayer::GunHitA4, &CPlayer::GunHitA5, &CPlayer::GunHitRandomA4A5, &CPlayer::GunHitA4, &CPlayer::GunHitA5, &CPlayer::GunHitRandomA4A5, &CPlayer::GunHitA4, &CPlayer::GunHitA5, &CPlayer::GunHitRandomA4A5, &CPlayer::GunHitA4, &CPlayer::GunHitA5 };

// Address: 0x0020E11C
PlayerIntMethod g_airGunContactHandlers[12] = { &CPlayer::GunHitRandomA1A2, &CPlayer::GunHitA1, &CPlayer::GunHitA2, &CPlayer::GunHitRandomA1A2, &CPlayer::GunHitA1, &CPlayer::GunHitA2, &CPlayer::GunHitRandomA1A2, &CPlayer::GunHitA1, &CPlayer::GunHitA2, &CPlayer::GunHitRandomA1A2, &CPlayer::GunHitA1, &CPlayer::GunHitA2 };

// Address: 0x0020E14C
PlayerIntMethod g_explosionContactHandlers[12] = { &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump };

// Address: 0x0020E17C
PlayerIntMethod g_damageExplosionHandlers[12] = { &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE };

// Address: 0x0020E1AC
PlayerIntMethod g_slowCopMidCopyHandlers_MAYBE[12] = { &CPlayer::ReverseHitDamagedDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::ReverseLightDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA3, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA3, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E1DC
PlayerIntMethod g_slowCopSoftHeadHandlers_MAYBE[12] = { &CPlayer::ReverseLightDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E20C
PlayerIntMethod g_slowCopMidHandlers[12] = { &CPlayer::ReverseHitDamagedDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::ReverseLightDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA3, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA3, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E23C
PlayerIntMethod g_slowCopSoftHandlers[12] = { &CPlayer::ReverseLightDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::ReverseLightDrop, &CPlayer::HalfSpeedHitA4, &CPlayer::HalfSpeedHitA4, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E26C
PlayerIntMethod g_damageCopMidCopyHandlers_MAYBE[12] = { &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E29C
PlayerIntMethod g_damageCopSoftHeadHandlers_MAYBE[12] = { &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E2CC
PlayerIntMethod g_damageCopMidHandlers[12] = { &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E2FC
PlayerIntMethod g_damageCopSoftHandlers[12] = { &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::StopHitAir, &CPlayer::HitA1Drop, &CPlayer::HitA2Drop, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0, &CPlayer::methodReturn0 };

// Address: 0x0020E32C
PlayerIntMethod g_fenceContactHandlers[12] = { &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartBackwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump, &CPlayer::StartForwardJump };

// Address: 0x0020E35C
PlayerIntMethod g_damageMisc2Handlers[12] = { &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartBackwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE, &CPlayer::StartForwardJumpPlain_MAYBE };

// Address: 0x0020E38C
PlayerIntMethod g_groundTimedHandlers[12] = { &CPlayer::TurnTiredBackJump, &CPlayer::TurnTiredBackJump, &CPlayer::TurnTiredBackJump, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3, &CPlayer::TiredRamHitA3 };

// Address: 0x0020E3BC
PlayerIntMethod g_airTimedHandlers[12] = { &CPlayer::TurnTiredBackJumpPlain, &CPlayer::TurnTiredBackJumpPlain, &CPlayer::TurnTiredBackJumpPlain, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94, &CPlayer::TiredRamHitA94 };

// Address: 0x0020E3EC
PlayerIntMethod g_skateContactHandlersCopy_MAYBE[12] = { 0, (PlayerIntMethod)&CPlayer::DispatchDamage, (PlayerIntMethod)&CPlayer::SlowCopContact, (PlayerIntMethod)&CPlayer::SlowCopContact, (PlayerIntMethod)&CPlayer::MiscContact, (PlayerIntMethod)&CPlayer::FenceContact, (PlayerIntMethod)&CPlayer::ExplosionContact, (PlayerIntMethod)&CPlayer::damageFire, (PlayerIntMethod)&CPlayer::GunContact, (PlayerIntMethod)&CPlayer::ResetBoostToFlatSkate, (PlayerIntMethod)&CPlayer::GroundTimedContact_MAYBE, (PlayerIntMethod)&CPlayer::MiscContact };

// Address: 0x00257BF8
// Layout: stand-in (12 bytes of the original's .bss that no code reads, ahead of the contact tables; they are
// not CEndingPictures's, but whose of the objects linked from there to here they are is not known)
DWORD g_landSpare_MAYBE[3] = { 0 };

// Address: 0x00257C04
PlayerContactMethod g_groundContactMethods[12] = { 0 };

// Address: 0x00257C34
PlayerContactMethod g_airContactMethods[12] = { 0 };
