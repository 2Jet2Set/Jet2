/* The player's grind (movement state 3) and halfpipe air */

#include "PlayerGrind.hpp"
#include "PlayerTick.hpp"

// Address: 0x00097CB0
void CPlayer::UpdateGrindState() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		TakePickups();
		Spray();
		FollowTagStamina();
	}
	int kind = FindPriorityContact(&side, &hitSpeed);
	int push = ePLAYERPUSH_NONE;
	int result = AdvanceGrind(&push);
	if (g_grindContactMethods[kind] != NULL && (this->*g_grindContactMethods[kind])(side, *(float *)&hitSpeed)) {
		return;
	}
	if (g_grindMoveResultMethods[result] != NULL) {
		(this->*g_grindMoveResultMethods[result])(push);
	}
}

// Address: 0x00097D30
void CPlayer::DispatchGrindInAir(int push) {
	(this->*g_grindFallOffMethods[push])();
}

// Address: 0x00097D40
void CPlayer::DispatchGrindOnGround(int push) {
	(this->*g_grindLandMethods[push])();
}

// Address: 0x00097D50
void CPlayer::DispatchGrindOnRail(int push) {
	(this->*g_grindRunMethods[push])();
}

// Address: 0x00097D60
void CPlayer::DispatchGrindOnWall(int push) {
	(this->*g_grindWallrideMethods[push])();
}

// Address: 0x00097D70
int CPlayer::FallOffRail() {
	if (this->verticalGrind != 0) {
		Jump(eJUMP_BACKFLIP);
		return 1;
	}
	Jump(eJUMP_FALL);
	return 1;
}

// Address: 0x00097DA0
int CPlayer::BumpOffRail() {
	this->slopeAngle = 0;
	Jump(eJUMP_DROPOFFRAIL);
	return 1;
}

// Address: 0x00097DC0
// Changes the forward speed by the boost and the slope, with steps and limits from params. Beyond slopeLimit the step
// grows with the angle up to downFullSlope and upFullSlope, and in between the player brakes towards 0. A step can't
// flip the sign of the speed.
void CPlayer::UpdateGrindSpeed() {
	float limit;
	float step;
	if (this->boostTimer > 0) {
		step = this->params->downAccel * 6.0f;
		limit = this->stats->move[this->invincible].boostSpeed;
	} else {
		PlayerParams * params = this->params;
		int contact = this->slopeAngle;
		if (contact < -params->slopeLimit) {
			if (contact < -params->downFullSlope) {
				step = params->downAccel;
			} else {
				if (contact < 0) {
					contact = -contact;
				}
				step = (float)(contact - params->slopeLimit) * params->downAccel / (params->downFullSlope - params->slopeLimit);
			}
			limit = params->downSpeedLimit;
		} else if (contact > params->slopeLimit) {
			if (contact > params->upFullSlope) {
				step = -params->brakeStep - params->upBrake;
			} else {
				if (contact < 0) {
					contact = -contact;
				}
				step = -params->brakeStep - (float)(contact - params->slopeLimit) * params->upBrake / (params->upFullSlope - params->slopeLimit);
			}
			if (this->speedForwards < params->slowSpeed) {
				step = -params->brakeStep - params->slowStep;
			}
			limit = params->speedLimit;
		} else {
			if (this->speedForwards < 0.0f) {
				if (-params->slowSpeed < this->speedForwards) {
					step = params->slowStep;
				} else {
					step = params->brakeStep;
				}
			} else if (this->speedForwards > 0.0f) {
				if (this->speedForwards < params->slowSpeed) {
					step = -params->slowStep;
				} else {
					step = -params->brakeStep;
				}
			} else {
				step = 0.0f;
			}
			limit = params->speedLimit;
		}
	}
	float before = this->speedForwards;
	float speed = this->speedForwards + step * g_playerStep;
	this->speedForwards = speed;
	if ((before > 0.0f && speed <= 0.0f) || (before < 0.0f && speed >= 0.0f)) {
		this->speedForwards = 0.0f;
	} else if (speed > limit) {
		this->speedForwards = limit;
	} else if (speed < -limit) {
		this->speedForwards = -limit;
	}
	if (this->autoskateSpraying != 0 && this->speedForwards > 1.3888888f) {
		this->speedForwards = 1.3888888f;
	}
	if (IsComputerPlayer()) {
		if (this->speedForwards < 1.1574074f) {
			this->autoGrindTricks = 1;
		}
		if (this->speedForwards > 1.8518518f) {
			this->autoGrindTricks = 0;
		}
	}
}

// Address: 0x00098090
// Steering factor of a contact angle: -1 and 1 beyond +-0x4000, 0 within 0x38E of 0, linear between
float CPlayer::SlopeFactor() {
	int slope = this->slopeAngle;
	if (slope < -0x38E) {
		if (slope < -0x4000) {
			return -1.0f;
		}
		return (float)(slope + 0x38E) * 6.462871e-05f;
	}
	if (slope > 0x38E) {
		if (slope > 0x4000) {
			return 1.0f;
		}
		return (float)(slope - 0x38E) * 6.462871e-05f;
	}
	return 0.0f;
}


// Address: 0x00098100
// Starts the grind, or kills the player (die(0x16)) if they are dead or their back tag has no time left, unless
// dancing. Keeps the speed at least 0.9259259 from 0.
void CPlayer::grind(int unused) {
	CSysTagManagerChild * tag;
	if ((this->dead == 0 || this->willPlayVictoryDance != 0) &&
		(this->hasBackTag == 0 || (tag = g_lpTagManager.FindTag(this->backTagId)) == NULL ||
		!(tag->stamina <= 0.0f) || this->willPlayVictoryDance != 0)) {
		if (this->cameraMode != CAMMODE_LOCKON) {
			this->cameraMode = CAMMODE_GRIND;
		}
		this->lastWallPlane = 0;
		PlayerTickOf(this)->grindMoveStep = 0.0f;   // no move in this grind yet (AdvanceGrind)
		this->grindStopFrames = 12;
		this->speedForwards = this->stats->grindWallrideStartSpeedMultiplier * this->speedForwards;
		if (this->speedForwards < 0.9259259f && this->speedForwards >= 0.0f) {
			this->speedForwards = 0.9259259f;
		}
		if (this->speedForwards > -0.9259259f && this->speedForwards < 0.0f) {
			this->speedForwards = -0.9259259f;
		}
		int node = PickComboAnimation();
		this->requestedAnimation = node;
		this->slopeFactor = SlopeFactor();
		this->trickBoostStep = 0.0077160494f;
		this->trickBoostFrames = 0;
		this->trickLockout = 0;
		this->trickWindowStart = 0;
		this->trickWindowEnd = 0;
		this->trickWindowTimeout = 60;
		this->grindComboTimer = 60;
		this->sliding = 0;
		this->movementState = MOVESTATE_GRIND;
		ResetComboLevel();
		if (this->railSide != 0) {
			ShowGrindPopup(node, eTRICKNAME_GRIND);
		} else {
			ShowGrindPopup(node, eTRICKNAME_FARSIDEGRIND);
		}
		IncrementGrindScore(eTRICK_START);
		StopFallVoice();
		this->grindRun = 0;
		this->verticalGrindRun = 0;
		this->consecutiveGrindXTricks = 0;
		this->consecutiveGrindYTricks = 0;
		this->grindComboCount = 0;
		this->layersDisabled = 0;
		this->autoGrindTricks = 0;
		return;
	}
	die(ePLAYERANIMATION_DIE);
}

void CPlayer::UpdateGrindFrame() {
	AddGroundStageQuery();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x000982B0
// Leaves the grind with Jump(5) when the player is dead or their back tag has no time left, and with
// Jump(9) after 12 frames at speed 0
int CPlayer::UpdateGrind() {
	if (this->dead != 0) {
		this->skipRailSearch = 1;
		Jump(eJUMP_FALL);
		return 1;
	}
	if (this->hasBackTag != 0) {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->backTagId);
		if (tag != NULL && tag->stamina <= 0.0f) {
			this->skipRailSearch = 1;
			Jump(eJUMP_FALL);
			return 1;
		}
	}
	if (g_playerFrame) {
		int count = ++this->grindRun;
		if (this->grindLongest < count) {
			this->grindLongest = count;
		}
		if (this->verticalGrind != 0) {
			count = ++this->verticalGrindRun;
			if (this->verticalGrindLongest < count) {
				this->verticalGrindLongest = count;
			}
		}
	}
	if (this->ramTimer > 0) {
		if (this->ramTimer > 0x12) {
			this->speedForwards = this->speedForwards + 0.011022927f * g_playerStep;
		} else {
			this->speedForwards = this->speedForwards - 0.025720164f * g_playerStep;
		}
		if (this->speedForwards < this->ramSpeed) {
			this->ramTimer = 0;
		}
		return 1;
	}
	if (GetButtons() & ePLAYERBUTTON_JUMPPRESSED) {
		if (this->verticalGrind != 0) {
			Jump(eJUMP_BACKFLIP);
			return 1;
		}
		Jump(eJUMP_RAIL);
		return 1;
	}
	if ((GetButtons() & ePLAYERBUTTON_SLIDEPRESSED) && (this->railFlags & eGRINDPATH_LIP) && this->speedForwards > 0.0f && LandOnGrindSurface()) {
		StartHalfpipeSkate(1, 0, 0, 0.0f);
		return 1;
	}
	int turn = AngleDiff(StickAngle(), this->angles[1]);
	if (turn < 0) {
		turn = -turn;
	}
	if (turn > this->params->turnBrakeAngle && StickMagnitude() > 0.5f && this->speedForwards > 0.9259259f && IsAutoskating() == 0) {
		this->speedForwards -= this->params->turnBrakeStep * g_playerStep;
		this->grindBraking = 1;
		this->grindBraked = 1;
		if (this->trickBoostFrames > 0) {
			this->trickBoostFrames = 0;
		}
	}
	if (this->trickBoostFrames > 0) {
		if (g_playerFrame) {
			this->trickBoostFrames--;
		}
		this->speedForwards = this->trickBoostStep * g_playerStep + this->speedForwards;
	}
	UINT timer = g_playerFrame ? ++this->grindComboTimer : this->grindComboTimer;
	if (timer > this->trickWindowTimeout && this->trickLockout != 0) {
		this->trickLockout = 0;
	}
	BOOL xTrick = FALSE;
	BOOL yTrick = FALSE;
	if (g_playerFrame && this->autoGrindTricks != 0 && timer > this->trickWindowStart) {
		if (playerRNG(10) < 5) {
			xTrick = TRUE;
		} else {
			yTrick = TRUE;
		}
	}
	if ((GetButtons() & ePLAYERBUTTON_YTRICKPRESSED) || yTrick) {
		if (this->trickLockout == 0) {
			timer = this->grindComboTimer;
			if ((timer >= this->trickWindowStart && timer <= this->trickWindowEnd) || timer > this->trickWindowTimeout) {
				int node = TurnAroundAnimation();
				this->requestedAnimation = node;
				ShowGrindPopup(node, eTRICKNAME_GRINDTRICK);
				IncrementGrindScore(eTRICK_Y);
				this->trickBoostFrames += 30;
				this->trickWindowStart = 0x1A;
				this->trickWindowEnd = 0x30;
				PlayGrindTrick();
				playShortVoice();
				this->consecutiveGrindYTricks++;
				this->consecutiveGrindXTricks = 0;
				this->grindComboTimer = 0;
				IncrementGrindCombo();
				goto done;
			}
			this->trickLockout = 1;
		}
	} else {
		if (!(GetButtons() & ePLAYERBUTTON_XTRICKPRESSED) && !xTrick) {
			goto done;
		}
		if (this->trickLockout == 0) {
			timer = this->grindComboTimer;
			if ((timer >= this->trickWindowStart && timer <= this->trickWindowEnd) || timer > this->trickWindowTimeout) {
				int node = AdvanceComboAnimation();
				this->requestedAnimation = node;
				ShowGrindPopup(node, eTRICKNAME_GRINDTRICK);
				IncrementGrindScore(eTRICK_X);
				this->trickBoostFrames += 30;
				this->trickWindowStart = 0x14;
				this->trickWindowEnd = 0x29;
				PlayGrindTrick();
				playShortVoice();
				this->consecutiveGrindXTricks++;
				this->consecutiveGrindYTricks = 0;
				this->grindComboTimer = 0;
				IncrementGrindCombo();
				goto done;
			}
			this->trickLockout = 1;
		}
	}
	PlayTrickFail();
	ResetComboLevel();
	ResetComboCount();
	this->consecutiveGrindXTricks = 0;
	this->consecutiveGrindYTricks = 0;
	this->grindComboCount = 0;
	this->grindComboTimer = 0;
done:
	useItem(1);
	UpdateGrindSpeed();
	if (this->speedForwards < 1.3888888f) {
		ResetComboLevel();
	}
	if (this->speedForwards == 0.0f) {
		if (g_playerFrame) {
			this->grindStopFrames--;
		}
		if (this->grindStopFrames < 0) {
			this->slopeAngle = 0;
			this->skipRailSearch = 1;
			Jump(eJUMP_DROPOFFRAIL);
		}
	} else {
		this->grindStopFrames = 12;
	}
	if (g_playerFrame) {
		g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, eCHALLENGESTATE_GRIND, this->speedForwards);
	}
	return 1;
}

// Address: 0x0020E464
PlayerContactMethod g_grindContactMethods[12] = {
	0,
	&CPlayer::GrindPlayerContact,
	0,
	0,
	0,
	&CPlayer::AirBarricadeContact,
	&CPlayer::AirExplosionContact,
	0,
	0,
	&CPlayer::ResetBoost,
	(PlayerContactMethod)&CPlayer::GrindRammedContact,
	&CPlayer::AirSlamContact
};

// Address: 0x0020E494
PlayerPushMethod g_grindMoveResultMethods[4] = {
	&CPlayer::DispatchGrindInAir,
	&CPlayer::DispatchGrindOnGround,
	&CPlayer::DispatchGrindOnRail,
	&CPlayer::DispatchGrindOnWall
};


// Address: 0x0020E4A4
PlayerMethod g_grindFallOffMethods[8] = {
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail,
	(PlayerMethod)&CPlayer::FallOffRail
};

// Address: 0x0020E4C4
PlayerMethod g_grindLandMethods[8] = {
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround
};

// Address: 0x0020E4E4
PlayerMethod g_grindRunMethods[8] = {
	(PlayerMethod)&CPlayer::UpdateGrind,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail,
	(PlayerMethod)&CPlayer::BumpOffRail
};

// Address: 0x0020E504
PlayerMethod g_grindWallrideMethods[8] = {
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride
};
