/* JSRF Decompilation: JSRF/Player/PlayerHalfpipe.cpp
The object after PlayerGrindView: the order the compiler emits PlayerGrindView in ends there.
*/

#include "PlayerGrindView.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// Address: 0x00098760
// Status: matching
void CPlayer::SteerTowardsPipe(int turnRate) {
	int target = this->downHeading;
	this->angleY = TurnAngle(this->angleY, target, turnRate / 60);
}

// Address: 0x000987A0
// Status: matching
// Quality: stand-in (the angle read as an int through casts of a pointer member, and the PlayerGrindView cast)
void CPlayer::ApproachContactRatio() {
	float ratio = (float)(int)this->slopeAngle;
	if ((int)this->slopeAngle < 0) {
		ratio = ratio * -6.1035156e-05f;
	} else {
		ratio = ratio * 6.1035156e-05f;
	}
	ratio = fmin(ratio, 1.0f);
	GRIND(this)->contactRatio = Approach(GRIND(this)->contactRatio, ratio, (1.0f / 60.0f));
}

// Moves the rail speed (railSpeed_MAYBE) toward the target from the stick, the
// boost and the stats row of the movement block, and limits the speed by
// the boost speed or the top skate speed. The stats block is read as
// stats->move[invincible] in each expression: a pointer local to it gives
// lea of the block base, and a row view cast made VC7 hoist the shared
// index above the branch.
// Address: 0x00098800
// Status: matching
// Quality: stand-in (the SpeedParams and PlayerGrindView casts over params and the player)
void CPlayer::UpdateRailSpeed() {
	float target = StickMagnitude();
	float limit;
	if (this->boostTimer > 0) {
		target = target * SPEEDP(this)->boostRailSpeedScale + SPEEDP(this)->boostRailSpeedBase;
		limit = this->stats->move[this->invincible].boostSpeed;
	} else {
		target = target * SPEEDP(this)->railSpeedScale + SPEEDP(this)->railSpeedBase;
		limit = this->stats->move[this->invincible].maxSkateSpeed;
	}
	float rail = (target - GRIND(this)->railSpeed_MAYBE) / this->stats->move[this->invincible].maxSkateSpeed * this->stats->move[this->invincible].skateAccel + GRIND(this)->railSpeed_MAYBE;
	GRIND(this)->railSpeed_MAYBE = rail;
	if (limit == 0.0f) {
		if (rail < 0.0f) {
			rail = -rail;
		}
		if (rail < this->stats->move[this->invincible].skateAccel) {
			GRIND(this)->railSpeed_MAYBE = 0;
		}
	}
	this->speedForwards = GRIND(this)->railBaseSpeed_MAYBE + GRIND(this)->railSpeed_MAYBE;
	if (this->boostTimer == 0) {
		if (this->speedForwards > limit) {
			this->speedForwards = limit;
		}
		if (this->speedForwards < -limit) {
			this->speedForwards = -limit;
		}
	}
}

// Address: 0x00098910
// Status: matching
// Quality: stand-in (the heading stored through the PlayerGrindView cast over the player)
void CPlayer::SaveHandplantAngles() {
	this->handplantAngleX = this->angleX;
	this->handplantAngleZ = this->angleZ;
	GRIND(this)->handplantHeading_MAYBE = this->downHeading;
	this->handplantFacing = this->downHeading + 0x8000;
	this->handplantAngleY = this->downHeading - AngleDiff(this->downHeading, this->angleY);
}

// Address: 0x00098970
// Status: matching
// Quality: stand-in (the fields reached through the PlayerGrindView cast over the player)
void CPlayer::SetPipeTurnLimit() {
	GRIND(this)->pipeTurnSide_MAYBE = 0;
	if (this->angleFromUp > 0x1555) {
		int back = this->downHeading + 0x8000;
		GRIND(this)->pipeBackHeading = back;
		int diff = AngleDiff(this->angleY, back);
		if (diff < -0x222) {
			GRIND(this)->pipeTurnSide_MAYBE = 1;
			return;
		}
		if (diff > 0x222) {
			GRIND(this)->pipeTurnSide_MAYBE = 2;
		}
	}
}

// Steers the halfpipe skating towards the heading of the slope by a turn that
// falls with the speed, and keeps the angle within 0x4000 of the pipe's.
// Address: 0x000989D0
// Status: matching
// Quality: stand-in (the PipeTurnView and PlayerHalfpipeView casts over the stats and the player)
void CPlayer::HalfpipeAirTricks() {
	if (StickMagnitude() != 0.0f) {
		float turn;
		if (this->boostTimer > 0) {
			turn = (1.0f - ABS(this->speedForwards) / PIPETURN(this)->boostSpeed) * PIPETURN(this)->pipeBoostTurnSpread + PIPETURN(this)->pipeBoostTurnBase;
		} else {
			turn = (1.0f - ABS(this->speedForwards) / PIPETURN(this)->maxSkateSpeed) * PIPETURN(this)->pipeTurnSpread + PIPETURN(this)->pipeTurnBase;
		}
		int yaw = StickAngle();
		if (this->tagOutline != NULL) {
			yaw = FollowTagOutline(this->angleY);
		}
		float down[3];
		down[0] = Sin(yaw) * 10.0f;
		down[1] = 0.0f;
		down[2] = Cos(yaw) * 10.0f;
		D3DVECTOR heading;
		PushIdentityMatrix();
		RotateX(this->angleX);
		RotateZ(this->angleZ);
		TransposeMatrix();
		TransformNormal((float *)&heading, down);
		PopMatrix();
		if (vNorm(&heading) > 0.1f) {
			int target = ATan(heading.x, heading.z);
			this->angleY = TurnAngle(this->angleY, target, (int)(turn * 1820.0f));
		}
		int diff = AngleDiff(this->angleY, HALFPIPE(this)->downHeading);
		if (diff < 0) {
			diff = -AngleDiff(this->angleY, HALFPIPE(this)->downHeading);
		} else {
			diff = AngleDiff(this->angleY, HALFPIPE(this)->downHeading);
		}
		if (diff > 0x4000) {
			switch (HALFPIPE(this)->pipeTurnSide_MAYBE) {
			case 1:
				if (AngleDiff(this->angleY, HALFPIPE(this)->pipeBackHeading) > 0) {
					this->angleY = HALFPIPE(this)->pipeBackHeading + 0x222;
				}
				break;
			case 2:
				if (AngleDiff(this->angleY, HALFPIPE(this)->pipeBackHeading) < 0) {
					this->angleY = HALFPIPE(this)->pipeBackHeading - 0x222;
				}
				break;
			}
		}
	}
	HALFPIPE(this)->halfpipeFrame_MAYBE = (UINT)(HALFPIPE(this)->halfpipeFrame_MAYBE + 1) % 0x78;
}

// Address: 0x00098C20
// Status: matching
void CPlayer::handplant() {
	this->cameraMode = CAMMODE_HANDPLANT;
	this->handplantFrames = 180;
	this->handplantPhase = 0;
	this->requestedAnimation = 120;
	this->halfpipeSkating_MAYBE = 0;
	this->angleX = this->handplantAngleX;
	this->angleZ = this->handplantAngleZ;
	this->angleY = this->handplantFacing;
	playLongVoice();
	ShowFlagPopup();
	wallrideHandlplantScore();
	this->handplantHeld = 1;
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_HANDPLANT;
}

// Address: 0x00098CB0
// Status: matching
void CPlayer::UpdateHandplantFrame() {
	PlaceBackTag();
	UpdateTalkTrigger(0);
	SetupSphereQuery();
	if (this->handplantHeld != 0 && !(getInputMask_MAYBE() & 0x10)) {
		this->handplantHeld = 0;
	}
}

// Address: 0x00098CF0
// Status: matching
void CPlayer::UpdateHalfpipeAirState() {
	int first;
	int second;
	TakePickups();
	spray_MAYBE();
	FollowTagStamina();
	int kind = FindPriorityContact(&first, &second);
	UINT buttons = (BYTE)getInputMask_MAYBE();
	int angle = 0;
	int turn = MovePipeAir(&angle, buttons >> 4 & 1);
	if (g_halfpipeAirContactMethods[kind] != NULL && (this->*g_halfpipeAirContactMethods[kind])(first, second)) {
		return;
	}
	if (g_halfpipeTurnMethods[turn] != NULL) {
		(this->*g_halfpipeTurnMethods[turn])(angle);
	}
}

// Address: 0x00098D80
// Status: matching
void CPlayer::DispatchHalfpipeAir0(int index) {
	(this->*g_halfpipeItemMethods[index])();
}

// Address: 0x00098D90
// Status: matching
void CPlayer::DispatchHalfpipeAir1(int index) {
	(this->*g_halfpipeLandingMethods[index])();
}

// Address: 0x00098DA0
// Status: matching
void CPlayer::DispatchHalfpipeAir2(int index) {
	(this->*g_halfpipeGrindMethods[index])();
}

// Address: 0x00098DB0
// Status: matching
void CPlayer::DispatchHalfpipeAir3(int index) {
	(this->*g_halfpipeWallrideMethods_MAYBE[index])();
}

// Address: 0x00098DC0
// Status: matching
int CPlayer::StartGrindAtVerticalSpeed() {
	this->speedForwards = this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed;
	grind(0);
	return 1;
}

// Air tricks of the halfpipe jump: the buttons come from the player or, for
// the computer player, from the scripted list in comboList. Two tricks may be
// chained in the window of airTrickFirst..airTrickLast frames; leaving the
// window ends the chance. The stage of the fall (airState) follows the
// height lost since airStartY.
// Address: 0x00098DF0
// Status: matching
// Quality: stand-in (the PlayerHalfpipeView, PlayerAirView and AirStats casts over the player and its stats)
void CPlayer::UpdateAirTricks() {
	BOOL expired = FALSE;
	if (this->airTrickPlaying_MAYBE != 0 && this->animationDone != 0) {
		this->requestedAnimation = 0x7E;
	}
	BOOL hit = FALSE;
	BOOL miss = FALSE;
	if (HALFPIPE(this)->comboList != NULL && parentStateIsFour() && AIR(this)->airComboTimer >= AIR(this)->minAirComboTime_MAYBE) {
		ComboList * list = HALFPIPE(this)->comboList;
		UINT index = HALFPIPE(this)->comboIndex;
		if (index < list->count) {
			if (list->values[index] != 0) {
				hit = TRUE;
			} else {
				miss = TRUE;
			}
			HALFPIPE(this)->comboIndex = index + 1;
		}
	}
	if (((getInputMask_MAYBE() & 0x100000) || miss) && AIR(this)->consecutiveAirTricks_MAYBE != 0) {
		if (AIR(this)->airComboTimer < AIR(this)->minAirComboTime_MAYBE || AIR(this)->airComboTimer > AIR(this)->maxAirComboTime_MAYBE) {
			PlayTrickFail();
			AIR(this)->consecutiveAirTricks_MAYBE = 0;
		} else {
			this->currentAnimation = AIR(this)->airAnim;
			int node = NextYTrickAnimation();
			AIR(this)->airAnim = node;
			this->requestedAnimation = node;
			ShowAnimationPopup(node);
			airScore(2);
			new CPickupEffect(this, (eACTID)-1, (eACTFLAG)0, 0xD, 0xB);
			playLongVoice();
			AIR(this)->airComboTimer = 0;
			AIR(this)->minAirComboTime_MAYBE = 0x2D;
			AIR(this)->maxAirComboTime_MAYBE = 0x44;
			AIR(this)->airAnim = 0x6A;
			this->airXTricks++;
			this->airTricks++;
		}
	}
	if (((getInputMask_MAYBE() & 0x80000) || hit) && AIR(this)->consecutiveAirTricks_MAYBE != 0) {
		if (AIR(this)->airComboTimer < AIR(this)->minAirComboTime_MAYBE || AIR(this)->airComboTimer > AIR(this)->maxAirComboTime_MAYBE) {
			PlayTrickFail();
			AIR(this)->consecutiveAirTricks_MAYBE = 0;
		} else {
			this->currentAnimation = AIR(this)->airAnim;
			int node = NextXTrickAnimation();
			AIR(this)->airAnim = node;
			this->requestedAnimation = node;
			ShowAnimationPopup(node);
			airScore(3);
			playLongVoice();
			AIR(this)->airComboTimer = 0;
			AIR(this)->minAirComboTime_MAYBE = 0x3E;
			AIR(this)->maxAirComboTime_MAYBE = 0x57;
			new CPickupEffect(this, (eACTID)-1, (eACTFLAG)0, 0xD, 0xB);
			AIR(this)->airAnim = 0x6A;
			this->airYTricks++;
			this->airTricks++;
		}
	}
	if (this->airTrickPlaying_MAYBE != 0 && ++AIR(this)->airComboTimer > AIR(this)->maxAirComboTime_MAYBE) {
		this->airTrickPlaying_MAYBE = 0;
		expired = TRUE;
	}
	switch (AIR(this)->airState) {
	case 0:
		if (this->animationDone == 0 || this->airTrickPlaying_MAYBE != 0) {
			break;
		}
		if (!expired) {
			this->requestedAnimation = 0x7E;
		}
		AIR(this)->airState = 1;
		AIR(this)->airStartY = this->position.y;
		break;
	case 1:
		if (AIR(this)->airStartY - this->position.y > 25.0f) {
			this->requestedAnimation = 0x7E;
			AIR(this)->airStartY = this->position.y;
			AIR(this)->airState = 2;
		}
		break;
	case 2:
		if (AIR(this)->airStartY - this->position.y > 200.0f) {
			AIR(this)->airStartY = this->position.y;
			this->requestedAnimation = 0x9C;
			AIR(this)->airState = 3;
			StartLoopSound();
		}
		break;
	case 3:
		if (AIR(this)->airStartY - this->position.y > 125.0f) {
			this->requestedAnimation = 0x80;
			AIR(this)->airState = 4;
			AIR(this)->airStartY = this->position.y;
		}
		break;
	}
	this->someSpeed = this->someSpeed - AIR(this)->fallStep;
	float fastest = -((AirStats *)this->stats)->maxFallSpeed;
	if (this->someSpeed < fastest) {
		this->someSpeed = fastest;
	}
	if ((this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed) < HALFPIPE(this)->halfpipeMinSpeed_MAYBE) {
		int turn = AngleDiff(HALFPIPE(this)->airStartAngle, HALFPIPE(this)->airTargetAngle);
		this->angleY = (int)(turn * HALFPIPE(this)->airTurnBlend) + HALFPIPE(this)->airStartAngle;
		HALFPIPE(this)->airTurnBlend = HALFPIPE(this)->airTurnBlend + (1.0f / 60.0f);
		if (HALFPIPE(this)->airTurnBlend > 1.0f) {
			HALFPIPE(this)->airTurnBlend = 1.0f;
		}
	}
	fastest = -((AirStats *)this->stats)->maxFallSpeed;
	if (this->someSpeed < fastest) {
		this->someSpeed = fastest;
	}
	if (this->position.y > AIR(this)->airTop) {
		AIR(this)->airTop = this->position.y;
	}
}

// Address: 0x0020E554
PlayerAngleMethod g_halfpipeTurnMethods[4] = {
	&CPlayer::DispatchHalfpipeAir0,
	&CPlayer::DispatchHalfpipeAir1,
	&CPlayer::DispatchHalfpipeAir2,
	&CPlayer::DispatchHalfpipeAir3
};


// Address: 0x0020E564
PlayerMethod g_halfpipeItemMethods[8] = {
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton
};

// Address: 0x0020E584
PlayerMethod g_halfpipeLandingMethods[8] = {
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding,
	(PlayerMethod)&CPlayer::ResolveLanding
};

// Address: 0x0020E5A4
PlayerMethod g_halfpipeGrindMethods[8] = {
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed,
	(PlayerMethod)&CPlayer::StartGrindAtVerticalSpeed
};

// Address: 0x0020E5C4
PlayerMethod g_halfpipeWallrideMethods_MAYBE[8] = {
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::UseItemWithoutButton
};
