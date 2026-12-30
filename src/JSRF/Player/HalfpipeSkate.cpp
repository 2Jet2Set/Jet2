/* More of the player's halfpipe skating (see PlayerGrind.cpp) */

#include "PlayerGrind.hpp"
#include "PlayerTick.hpp"

// Address: 0x000992D0
void CPlayer::StartHalfpipeSkate(int takeSpeed, int createEffect, int playLanding, float speed) {
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_DEFAULT;
	}
	int slope = this->slopeAngle;
	if (slope < 0) {
		this->slopeRatio = (float)slope * -0.00006103515625f;
	} else {
		this->slopeRatio = (float)slope * 0.00006103515625f;
	}
	this->slopeRatio = fmin(this->slopeRatio, 1.0f);
	SaveHandplantAngles();
	this->halfpipePushFrame = 0;
	this->requestedAnimation = ePLAYERANIMATION_HALFPIPE;
	if (takeSpeed != 0) {
		this->leavingHandplant = 0;
		this->halfpipeSpeed = this->speedForwards;
	}
	if (createEffect != 0) {
		CreateLandingEffect();
	}
	if (playLanding != 0) {
		PlayLanding();
	}
	this->halfpipeBaseSpeed = speed;
	if (speed > 1.3888888f) {
		this->halfpipeBaseSpeed = 1.3888888f;
	}
	this->lastAngleFromUp = this->angleFromUp;
	SetPipeTurnLimit();
	this->skipRailSearch = 0;
	StopFallVoice();
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_PIPESKATE;
}

// Address: 0x000993D0
// Picks the action by the angle to the wall. Above sharpAngle the player turns towards the pipe, and above steerAngle
// SteerDownhill steers, if slow or without stick. Else SteerHalfpipe.
void CPlayer::UpdateHalfpipeSkate() {
	if (this->lastAngleFromUp != this->angleFromUp) {
		SetPipeTurnLimit();
		this->lastAngleFromUp = this->angleFromUp;
	}
	if (this->angleFromUp > this->stats->move[this->invincible].sharpAngle) {
		if (!(this->speedForwards < this->stats->move[this->invincible].sharpMinSpeed) && StickMagnitude() != 0.0f) {
			SteerHalfpipe();
		} else {
			int target = this->downHeading;
			this->angles[1] = TurnAngle(this->angles[1], target, PlayerWhole(&PlayerTickOf(this)->turnRest, this->stats->move[this->invincible].sharpTurnRate / 60));
		}
		this->halfpipePushFrame = 0x77;
	} else if (this->angleFromUp > this->stats->move[this->invincible].steerAngle) {
		if (!(this->speedForwards < this->stats->move[this->invincible].steerMinSpeed) && StickMagnitude() != 0.0f) {
			SteerHalfpipe();
		} else {
			SteerDownhill(this->stats->move[this->invincible].steerRate);
		}
		this->halfpipePushFrame = 0x77;
	} else {
		SteerHalfpipe();
	}
	UpdateHalfpipeSpeed();
	if (this->halfpipePushFrame == 0) {
		this->requestedAnimation = ePLAYERANIMATION_HALFPIPEPUSH;
		this->animationLocked = 1;
		this->lastAngleFromUp = this->angleFromUp;
		return;
	}
	this->lastAngleFromUp = this->angleFromUp;
}

// Address: 0x00099560
void CPlayer::ContinueHalfpipeSkate() {
	if (this->animationLocked == 0) {
		this->requestedAnimation = ePLAYERANIMATION_HALFPIPE;
	}
	useItem(1);
	ApproachSlopeRatio();
	SaveHandplantAngles();
}

// Address: 0x00099590
void CPlayer::UpdateHandplant() {
	int side;
	float hitSpeed;
	// pickups, the tag and the hold are handled once per 60 Hz frame
	if (g_playerFrame) {
		TakePickups();
		FollowTagStamina();
	}
	FindPriorityContact(&side, &hitSpeed);
	useItem(0);
	switch (this->handplantPhase) {
	case HANDPLANT_STARTS:
		if (this->animationDone != 0) {
			this->requestedAnimation = ePLAYERANIMATION_HANDPLANTHOLD;
			this->handplantPhase = HANDPLANT_HOLDS;
		}
		break;
	case HANDPLANT_HOLDS: {
		if (!g_playerFrame) {
			break;
		}
		UINT frames = this->handplantFrames - 1;
		this->handplantFrames = frames;
		if (frames == 0 || (this->handplantHeld == 0 && frames < 174.0)) {
			this->requestedAnimation = ePLAYERANIMATION_HANDPLANTEND;
			this->handplantPhase = HANDPLANT_ENDS;
		}
		break;
	}
	case HANDPLANT_ENDS:
		if (this->animationDone != 0) {
			this->angles[1] = this->handplantAngleY;
			this->leavingHandplant = 1;
			StartHalfpipeSkate(0, 0, 0, this->halfpipeBaseSpeed + 0.9259259f);
			this->handplantCount++;
		}
		break;
	}
}

// Address: 0x000996A0
void CPlayer::halfpipeAir() {
	D3DVECTOR forward;
	D3DVECTOR velocity;
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_HALFPIPEAIR;
	}
	PlayerStats * s = this->stats;
	SetFallCurve(s->jumpHeight, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
	this->fallStep = this->fallStep * 0.6f;
	this->halfpipeMinRiseSpeed = this->fallStep * 30.0f;
	PushIdentityMatrix();
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	forward.z = this->speedForwards;
	forward.x = 0;
	forward.y = 0;
	TransformNormal(&velocity, &forward);
	PopMatrix();
	this->verticalSpeed = velocity.y * 1.2f;
	if (this->verticalSpeed > 3.0092592f) {
		this->verticalSpeed = 3.0092592f;
	}
	this->airTrickPlaying = 0;
	this->airComboOpen = 0;
	this->airComboTimer = 0;
	this->minAirComboTime = 0;
	this->maxAirComboTime = 0;
	if (this->verticalSpeed < this->halfpipeMinRiseSpeed) {
		this->verticalSpeed = this->halfpipeMinRiseSpeed;
		this->airAnim = ePLAYERANIMATION_JUMPFAST;
	} else if (this->verticalSpeed < this->stats->airTrickSpeed) {
		this->airAnim = ePLAYERANIMATION_JUMPFAST;
	} else {
		this->airTrickPlaying = 1;
		this->airAnim = NextJumpTrickAnimation();
		this->minAirComboTime = 0x2D;
		this->maxAirComboTime = 0x44;
		ShowAirTrickPopup(this->airAnim);
		airScore(eTRICK_START);
		this->halfpipeAirCount++;
		this->airComboOpen = 1;
		if (this->maxAirSpeed < this->speedForwards) {
			this->maxAirSpeed = this->speedForwards;
		}
	}
	this->requestedAnimation = this->airAnim;
	this->halfpipeAirYaws[0] = this->angles[1];
	this->halfpipeAirVelocity.x = velocity.x;
	this->halfpipeAirVelocity.y = 0;
	this->halfpipeAirVelocity.z = velocity.z;
	this->halfpipeAirYaws[1] = this->downHeading - AngleDiff(this->downHeading, this->angles[1] + 0x8000);
	this->speedForwards = FSqrt(this->halfpipeAirVelocity.z * this->halfpipeAirVelocity.z + this->halfpipeAirVelocity.x * this->halfpipeAirVelocity.x);
	int heading = ATan(this->groundPlane.normal.x, this->groundPlane.normal.z);
	int side = heading + 0x4000;
	D3DVECTOR across;
	across.x = Sin(side);
	across.y = 0;
	across.z = Cos(side);
	if (vDot(&across, &this->halfpipeAirVelocity) > 0.0f) {
		this->lipHeading = side;
	} else {
		this->lipHeading = heading - 0x4000;
	}
	this->takeoffY = this->position.y;
	this->triangleOffset = this->triangleMove;
	this->bodyPoint5 = this->position;
	this->bodyPoint6 = this->position;
	this->jumpHeld = 1;
	this->triangleOffset.y = 0;
	this->airTurnBlend = 0;
	this->lipQueryOn = 0;
	playLongVoice();
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_PIPEAIR;
	this->comboList = &g_comboLists[playerRNG(g_comboListCount << 8) >> 8];
	this->comboIndex = 0;
	this->airState = AIRSTATE_JUMP;
	if (this->jumpCountDelay > 0) {
		this->jumpCount++;
	}
	this->airXTricks = 0;
	this->airYTricks = 0;
	this->airTricks = 0;
	this->jumpCountDelay = 0x1E;
}

// Address: 0x00099A50
void CPlayer::UpdateHalfpipeAirFrame() {
	if (this->jumpHeld != 0) {
		this->jumpHeld = this->GetButtons() & ePLAYERBUTTON_JUMP;
	}
	this->UpdateHalfpipeAir();
	this->AddStageQueries();
	this->UpdateTalkTrigger(0);
	this->QueueTagLookup();
	this->PlaceBackTag();
	this->SetupSphereQuery();
}
