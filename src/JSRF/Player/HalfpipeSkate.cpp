/* JSRF Decompilation: JSRF/Player/HalfpipeSkate.cpp
A separate object: functions of PlayerGrindView call forward into it, and a function never lies below a callee of its own object.
*/

#include "PlayerGrindView.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// Address: 0x000992D0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CPlayer::StartHalfpipeSkate(int fromLanding, int createEffect, int playLanding, float speed) {
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_DEFAULT;
	}
	int contact = HALFPIPE(this)->slopeAngle;
	if (contact < 0) {
		HALFPIPE(this)->contactRatio = (float)contact * -0.00006103515625f;
	} else {
		HALFPIPE(this)->contactRatio = (float)contact * 0.00006103515625f;
	}
	HALFPIPE(this)->contactRatio = fmin(HALFPIPE(this)->contactRatio, 1.0f);
	SaveHandplantAngles();
	HALFPIPE(this)->halfpipeFrame_MAYBE = 0;
	this->requestedAnimation = 9;
	if (fromLanding != 0) {
		HALFPIPE(this)->halfpipeSkating_MAYBE = 0;
		HALFPIPE(this)->railSpeed_MAYBE = *(int *)&this->speedForwards;
	}
	if (createEffect != 0) {
		CreateUpEffect();
	}
	if (playLanding != 0) {
		PlayLanding();
	}
	HALFPIPE(this)->railBaseSpeed_MAYBE = speed;
	if (speed > 1.3888888f) {
		HALFPIPE(this)->railBaseSpeed_MAYBE = 1.3888888f;
	}
	HALFPIPE(this)->lastAngleFromUp = this->angleFromUp;
	SetPipeTurnLimit();
	this->skipRailSearch_MAYBE = 0;
	StopLoopSound();
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_PIPESKATE;
}

// Chooses the skating action in the halfpipe by the angle to the wall
// (angleFromUp) against the thresholds of the stats row: beyond 0xE8 the player
// turns towards the pipe by 0xF0/60 per frame, beyond 0xD8 SteerTowardsPipe steers,
// else HalfpipeAirTricks. The store of 0x77 follows each inner if/else once: VC7
// copies it into both arms (after pop edi in the angle arm); written in each
// arm with a goto past the rest, the two HalfpipeAirTricks arms are merged into
// one block. The target angle in a local is what orders the loads.
// Address: 0x000993D0
// Status: matching
// Quality: stand-in (the fields reached through the PlayerHalfpipeView and PIPEROW casts over the player)
void CPlayer::ChooseHalfpipeAction() {
	if (HALFPIPE(this)->lastAngleFromUp != this->angleFromUp) {
		SetPipeTurnLimit();
		HALFPIPE(this)->lastAngleFromUp = this->angleFromUp;
	}
	if (this->angleFromUp > PIPEROW(this)->sharpAngle) {
		if (!(this->speedForwards < PIPEROW(this)->sharpMinSpeed) && StickMagnitude() != 0.0f) {
			HalfpipeAirTricks();
		} else {
			int target = HALFPIPE(this)->downHeading;
			this->angleY = TurnAngle(this->angleY, target, PIPEROW(this)->sharpTurnRate / 60);
		}
		HALFPIPE(this)->halfpipeFrame_MAYBE = 0x77;
	} else if (this->angleFromUp > PIPEROW(this)->steerAngle) {
		if (!(this->speedForwards < PIPEROW(this)->steerMinSpeed) && StickMagnitude() != 0.0f) {
			HalfpipeAirTricks();
		} else {
			SteerTowardsPipe(PIPEROW(this)->steerRate);
		}
		HALFPIPE(this)->halfpipeFrame_MAYBE = 0x77;
	} else {
		HalfpipeAirTricks();
	}
	UpdateRailSpeed();
	if (HALFPIPE(this)->halfpipeFrame_MAYBE == 0) {
		this->requestedAnimation = 10;
		this->animationLocked = 1;
		HALFPIPE(this)->lastAngleFromUp = this->angleFromUp;
		return;
	}
	HALFPIPE(this)->lastAngleFromUp = this->angleFromUp;
}

// Address: 0x00099560
// Status: matching
void CPlayer::ContinueHalfpipeSkate() {
	if (this->animationLocked == 0) {
		this->requestedAnimation = 9;
	}
	useItem(1);
	ApproachContactRatio();
	SaveHandplantAngles();
}

// Address: 0x00099590
// Status: matching
// Quality: stand-in (the PlayerHalfpipeView cast over the player, and the frame count compared through a cast to double)
void CPlayer::UpdateHandplant() {
	int first;
	int second;
	TakePickups();
	FollowTagStamina();
	FindPriorityContact(&first, &second);
	useItem(0);
	switch (HALFPIPE(this)->handplantPhase) {
	case 0:
		if (this->animationDone != 0) {
			this->requestedAnimation = 0x79;
			HALFPIPE(this)->handplantPhase = 1;
		}
		break;
	case 1: {
		int frames = HALFPIPE(this)->handplantFrames - 1;
		HALFPIPE(this)->handplantFrames = frames;
		if (frames == 0 || (HALFPIPE(this)->handplantHeld == 0 && (double)(UINT)frames < 174.0)) {
			this->requestedAnimation = 0x7A;
			HALFPIPE(this)->handplantPhase = 2;
		}
		break;
	}
	case 2:
		if (this->animationDone != 0) {
			this->angleY = HALFPIPE(this)->handplantAngleY;
			HALFPIPE(this)->halfpipeSkating_MAYBE = 1;
			StartHalfpipeSkate(0, 0, 0, HALFPIPE(this)->railBaseSpeed_MAYBE + 0.9259259f);
			this->handplantCount_MAYBE++;
		}
		break;
	}
}

// Address: 0x000996A0
// Status: matching
// Quality: stand-in (the PlayerAirView, PlayerHalfpipeView and PipeStatsView casts over the player and its stats)
void CPlayer::halfpipeAir() {
	D3DVECTOR forward;
	D3DVECTOR velocity;
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_HALFPIPEAIR;
	}
	PipeStatsView * s = (PipeStatsView *)this->stats;
	SetFallCurve(s->jumpDistance, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
	AIR(this)->fallStep = AIR(this)->fallStep * 0.6f;
	HALFPIPE(this)->halfpipeMinSpeed_MAYBE = AIR(this)->fallStep * 30.0f;
	PushIdentityMatrix();
	RotateX(this->angleX);
	RotateZ(this->angleZ);
	RotateY(this->angleY);
	forward.z = this->speedForwards;
	forward.x = 0;
	forward.y = 0;
	TransformNormal(&velocity.x, &forward.x);
	PopMatrix();
	this->someSpeed = velocity.y * 1.2f;
	if (this->someSpeed > 3.0092592f) {
		this->someSpeed = 3.0092592f;
	}
	this->airTrickPlaying_MAYBE = 0;
	AIR(this)->consecutiveAirTricks_MAYBE = 0;
	AIR(this)->airComboTimer = 0;
	AIR(this)->minAirComboTime_MAYBE = 0;
	AIR(this)->maxAirComboTime_MAYBE = 0;
	if (this->someSpeed < HALFPIPE(this)->halfpipeMinSpeed_MAYBE) {
		this->someSpeed = HALFPIPE(this)->halfpipeMinSpeed_MAYBE;
		AIR(this)->airAnim = 0x6A;
	} else if (this->someSpeed < ((PipeStatsView *)this->stats)->airTrickSpeed) {
		AIR(this)->airAnim = 0x6A;
	} else {
		this->airTrickPlaying_MAYBE = 1;
		AIR(this)->airAnim = NextJumpTrickAnimation();
		AIR(this)->minAirComboTime_MAYBE = 0x2D;
		AIR(this)->maxAirComboTime_MAYBE = 0x44;
		ShowAnimationPopup(AIR(this)->airAnim);
		airScore(1);
		this->halfpipeAirCount++;
		AIR(this)->consecutiveAirTricks_MAYBE = 1;
		if (HALFPIPE(this)->maxAirSpeed < this->speedForwards) {
			HALFPIPE(this)->maxAirSpeed = this->speedForwards;
		}
	}
	this->requestedAnimation = AIR(this)->airAnim;
	HALFPIPE(this)->airStartAngle = this->angleY;
	HALFPIPE(this)->halfpipeTurn_MAYBE.x = velocity.x;
	HALFPIPE(this)->halfpipeTurn_MAYBE.y = 0;
	HALFPIPE(this)->halfpipeTurn_MAYBE.z = velocity.z;
	HALFPIPE(this)->airTargetAngle = HALFPIPE(this)->downHeading - AngleDiff(HALFPIPE(this)->downHeading, this->angleY + 0x8000);
	this->speedForwards = FSqrt(HALFPIPE(this)->halfpipeTurn_MAYBE.z * HALFPIPE(this)->halfpipeTurn_MAYBE.z + HALFPIPE(this)->halfpipeTurn_MAYBE.x * HALFPIPE(this)->halfpipeTurn_MAYBE.x);
	int heading = ATan(HALFPIPE(this)->groundNormalX, HALFPIPE(this)->groundNormalZ);
	int side = heading + 0x4000;
	D3DVECTOR across;
	across.x = Sin(side);
	across.y = 0;
	across.z = Cos(side);
	if (vDot(&across, &HALFPIPE(this)->halfpipeTurn_MAYBE) > 0.0f) {
		HALFPIPE(this)->wallHeading = side;
	} else {
		HALFPIPE(this)->wallHeading = heading - 0x4000;
	}
	AIR(this)->railSearchY_MAYBE = this->position.y;
	HALFPIPE(this)->triangleOffset = HALFPIPE(this)->triangleMoveX;
	HALFPIPE(this)->bodyPoint5 = this->position;
	HALFPIPE(this)->bodyPoint6 = this->position;
	AIR(this)->jumpHeld = 1;
	HALFPIPE(this)->triangleOffset.y = 0;
	HALFPIPE(this)->airTurnBlend = 0;
	HALFPIPE(this)->wallQueryOn = 0;
	playLongVoice();
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_PIPEAIR;
	HALFPIPE(this)->comboList = &g_comboLists[playerRNG(g_comboListCount << 8) >> 8];
	HALFPIPE(this)->comboIndex = 0;
	AIR(this)->airState = 0;
	if (this->jumpCountDelay > 0) {
		this->jumpCount++;
	}
	this->airXTricks = 0;
	this->airYTricks = 0;
	this->airTricks = 0;
	this->jumpCountDelay = 0x1E;
}

// Address: 0x00099A50
// Status: matching
// Refreshes the jump button flag, then the
// air state handler and the shared per frame updates (no direct caller).
void CPlayer::UpdateHalfpipeAirFrame() {
	if (this->jumpHeld != 0) {
		this->jumpHeld = this->getInputMask_MAYBE() & 1;
	}
	this->UpdateAirTricks();
	this->AddStageQueries();
	this->UpdateTalkTrigger(0);
	this->QueueTagLookup();
	this->PlaceBackTag();
	this->SetupSphereQuery();
}

extern int g_comboValues2[2];

extern int g_comboValues4[3];

extern UINT g_comboListCount;

// Address: 0x00257C68
int g_comboValues0[1] = { 0 };

// Address: 0x00257C6C
int g_comboValues1[2] = { 0 };

// Address: 0x00257C74
int g_comboValues3[3] = { 0 };

