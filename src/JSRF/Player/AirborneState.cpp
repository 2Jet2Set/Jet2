#include "AirborneState.hpp"
#include "PlayerStateTables.hpp" // PlayerStateEntry
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "PlayerGrind.hpp" // ATan
#include "PlayerTick.hpp"

// Address: 0x00099CA0
void CPlayer::UpdateAirborneState() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		TakePickups();
		Spray();
		FollowTagStamina();
	}
	int kind = FindPriorityContact(&side, &hitSpeed);
	int push = ePLAYERPUSH_NONE;
	int result = MoveAirborne(&push, NULL);
	if (g_airborneContactMethods[kind] != NULL && (this->*g_airborneContactMethods[kind])(side, *(float *)&hitSpeed)) {
		return;
	}
	if (g_airborneMoveResultMethods[result] != NULL) {
		(this->*g_airborneMoveResultMethods[result])(push);
	}
}

// Address: 0x00099D20
void CPlayer::DispatchJumpInAir(int push) {
	(this->*g_airItemMethods[push])();
}

// Address: 0x00099D30
void CPlayer::DispatchJumpOnGround(int push) {
	(this->*g_airLandingMethods[push])();
}

// Address: 0x00099D40
void CPlayer::DispatchJumpOnRail(int push) {
	(this->*g_airGrindMethods[push])();
}

// Address: 0x00099D50
void CPlayer::DispatchJumpOnWall(int push) {
	(this->*g_airWallrideMethods[push])();
}

// Address: 0x00099D60
int CPlayer::UseItemWithoutButton() {
	useItem(0);
	return 1;
}

// Address: 0x00099D70
int CPlayer::StartWallride() {
	wallride(0);
	return 1;
}

// Address: 0x00099D80
// The rise and the fall are triangular: the speed changes by one step a frame and the steps (1 + 2 + ... + n) add up
// to the distance. SetJumpCurve sets both, SetFallCurve only the fall.
void CPlayer::SetJumpCurve(float distance, UINT riseFrames, UINT fallFrames) {
	UINT rise = 0;
	for (UINT i = 0; i < riseFrames; i++) {
		rise += i + 1;
	}
	this->riseStep = distance / rise;
	this->verticalSpeed = riseFrames * this->riseStep;
	UINT fall = 0;
	for (UINT j = 0; j < fallFrames; j++) {
		fall += j + 1;
	}
	this->fallStep = distance / fall;
	this->jumpCurveFrames = riseFrames + fallFrames;
	this->phaseFrame = 0;
}

// Address: 0x00099E20
void CPlayer::SetFallCurve(float distance, int riseFrames, UINT fallFrames) {
	UINT fall = 0;
	for (UINT i = 0; i < fallFrames; i++) {
		fall += i + 1;
	}
	this->fallStep = this->stats->jumpHeight / fall;
	this->verticalSpeed = 0.0f;
}

// Address: 0x00099E70
// Sets verticalSpeed to the curve's vertical move between two frames
void CPlayer::SetCurveSpeed() {
	float step = 1.0f / this->jumpCurveFrames;
	__declspec(align(16)) D3DVECTOR4 points[2];
	this->jumpCurve->GetPoint(&points[0], (UINT)(this->phaseFrame - 1) * step);
	this->jumpCurve->GetPoint(&points[1], this->phaseFrame * step);
	this->verticalSpeed = points[1].y - points[0].y;
}

// Address: 0x00099F10
// Starts the landing animation for the height of the fall
void CPlayer::StartLanding() {
	int landing;
	switch (this->airState) {
	case AIRSTATE_FALL2:
		landing = eLANDING_LONGFALL;
		break;
	case AIRSTATE_FALL3:
		landing = eLANDING_HURT;
		break;
	case AIRSTATE_FALL4:
		landing = eLANDING_CRASH;
		break;
	default: {
		float drop = this->airTop - this->position.y;
		if (drop < 5.0f) {
			landing = eLANDING_PLAIN;
		} else if (drop < 20.0f) {
			landing = eLANDING_LOW;
		} else if (drop < 40.0f) {
			landing = eLANDING_MIDDLE;
		} else {
			landing = eLANDING_HIGH;
		}
		break;
	}
	}
	g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, eCHALLENGESTATE_LANDING, 0);
	EnterSkate(landing);
}

// Address: 0x00099FC0
void CPlayer::SetTakeoffPitch() {
	int turn = this->slopeAngle;
	this->angles[0] = 0;
	this->angles[2] = 0;
	if (turn > 0) {
		if (this->speedForwards < 0.0f) {
			this->pitch = 0;
			return;
		}
		this->pitch = turn;
		return;
	}
	if (this->surfaceFlags & eSURFACE_THROWSUP) {
		this->pitch = -turn;
		return;
	}
	if (!(this->speedForwards < 0.0f)) {
		this->pitch = 0;
		return;
	}
	this->pitch = turn;
}

// Address: 0x0009A030
void CPlayer::AccelerateWhileHeld() {
	float held = StickMagnitude();
	if (this->speedForwards < this->stats->airAccel && held > 0.2f) {
		this->speedForwards += this->stats->airAccel;
		if (this->stats->airAccel < this->speedForwards) {
			this->speedForwards = this->stats->airAccel;
		}
	}
}

// Address: 0x0009A090
// Turns towards the stick direction by at most turnStep
void CPlayer::TurnToStick() {
	if (StickMagnitude() > 0.5f) {
		UINT direction = StickAngle();
		if (this->tagOutline) {
			direction = FollowTagOutline(this->angles[1]);
		}
		PlayerParams * params = this->params;
		int diff = (int)(AngleDiff(direction, this->angles[1]) * params->turnScale);
		int size = diff < 0 ? -diff : diff;
		if (size < params->turnLimit) {
			int step = params->turnStep;
			if (diff > step) {
				this->angles[1] -= step;
			} else if (diff < -step) {
				this->angles[1] += step;
			} else {
				this->angles[1] -= diff;
			}
		}
	}
}

// Address: 0x0009A140
int CPlayer::ResolveJumpLanding() {
	if (IsOnHalfpipe()) {
		StartHalfpipeSkate(1, 1, 1, 0.0f);
		return 1;
	}
	StartLanding();
	return 1;
}

// Address: 0x0009A170
// Air tricks (from the buttons or the combo list), rise and fall, the fall stage by drop height, and steering
void CPlayer::UpdateAir() {
	BOOL stop = FALSE;
	if (this->airTrickPlaying && this->animationDone) {
		this->requestedAnimation = ePLAYERANIMATION_FALL;
	}
	BOOL xTrick = FALSE;
	BOOL yTrick = FALSE;
	if (g_playerFrame && this->comboList && IsComputerPlayer() && this->airComboTimer >= this->minAirComboTime) {
		ComboList * list = this->comboList;
		if ((UINT)this->comboIndex < list->count) {
			if (list->values[this->comboIndex] != 0) {
				yTrick = TRUE;
			} else {
				xTrick = TRUE;
			}
			this->comboIndex++;
		}
	}
	if (((GetButtons() & ePLAYERBUTTON_XTRICKPRESSED) || xTrick) && this->airComboOpen) {
		if (this->airComboTimer < this->minAirComboTime || this->airComboTimer > this->maxAirComboTime) {
			PlayTrickFail();
			this->airComboOpen = 0;
		} else {
			this->currentAnimation = this->airAnim;
			this->airAnim = NextXTrickAnimation();
			this->requestedAnimation = this->airAnim;
			ShowAirTrickPopup(this->airAnim);
			airScore(eTRICK_X);
			new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_AIRTRICK, ePLAYERPOINT_BODY);
			playLongVoice();
			this->airComboTimer = 0;
			this->minAirComboTime = 0x2D;
			this->maxAirComboTime = 0x44;
			this->airAnim = ePLAYERANIMATION_JUMPFAST;
			this->airXTricks++;
			this->airTricks++;
		}
	}
	if (((GetButtons() & ePLAYERBUTTON_YTRICKPRESSED) || yTrick) && this->airComboOpen) {
		if (this->airComboTimer < this->minAirComboTime || this->airComboTimer > this->maxAirComboTime) {
			PlayTrickFail();
			this->airComboOpen = 0;
		} else {
			this->currentAnimation = this->airAnim;
			this->airAnim = NextYTrickAnimation();
			this->requestedAnimation = this->airAnim;
			ShowAirTrickPopup(this->airAnim);
			airScore(eTRICK_Y);
			playLongVoice();
			this->airComboTimer = 0;
			this->minAirComboTime = 0x3E;
			this->maxAirComboTime = 0x57;
			new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_AIRTRICK, ePLAYERPOINT_BODY);
			this->airAnim = ePLAYERANIMATION_JUMPFAST;
			this->airYTricks++;
			this->airTricks++;
		}
	}
	if (this->airTrickPlaying && g_playerFrame) {
		if (++this->airComboTimer > this->maxAirComboTime) {
			this->airTrickPlaying = 0;
			stop = TRUE;
		}
	}
	if (this->flipPlaying && this->animationDone) {
		this->flipPlaying = 0;
		this->requestedAnimation = ePLAYERANIMATION_FALL;
		stop = TRUE;
	}
	// The rise follows the jump curve frame by frame and MoveAirborne shares a frame's step between its ticks. The
	// fall gains speed every tick.
	PlayerTickOf(this)->riseWaits = FALSE;
	BOOL falls = FALSE;
	switch (this->airPhase) {
	case AIRPHASE_RISES:
		if (!g_playerFrame) {
			// The jump began between frames, so the rise starts with the next one. Moving at SetJumpCurve's speed
			// until then made jumps up to 5% higher.
			if (this->phaseFrame == 0) {
				PlayerTickOf(this)->riseWaits = TRUE;
			}
			break;
		}
		this->airFrames++;
		this->phaseFrame++;
		if (!this->jumpHeld && !this->airTrickPlaying && this->airFrames >= this->stats->minRiseFrames) {
			if (this->verticalSpeed > 0.0f) {
				this->verticalSpeed = 0.0f;
			}
			this->phaseFrame = this->jumpCurveFrames;
		} else {
			SetCurveSpeed();
		}
		if (CountHolders() && this->airFrames > this->stats->heldRiseFrames) {
			if (this->verticalSpeed > 0.0f) {
				this->verticalSpeed = 0.0f;
			}
			this->phaseFrame = this->jumpCurveFrames;
		}
		if (this->verticalSpeed < 0.0f) {
			this->pitch = 0;
		}
		if (this->phaseFrame < this->jumpCurveFrames) {
			break;
		}
	case AIRPHASE_TOP:
		this->airPhase = AIRPHASE_FALLS;
		this->pitch = 0;
		// the last rise step covers its whole frame, so the fall begins on the next frame, not the next tick
		PlayerTickOf(this)->fallWaitFrame = this->frameCounter + 1;
		break;
	case AIRPHASE_FALLS:
		this->pitch = 0;
		if (!g_playerFrame && PlayerTickOf(this)->fallWaitFrame == this->frameCounter) {
			break;
		}
		this->verticalSpeed = this->verticalSpeed - this->fallStep * g_playerStep;
		falls = TRUE;
		break;
	}
	switch (this->airState) {
	case AIRSTATE_JUMP:
		if (this->airTrickPlaying || this->flipPlaying || (!this->animationDone && this->airPhase != AIRPHASE_FALLS)) {
			break;
		}
		switch (this->airAnim) {
		case ePLAYERANIMATION_JUMPMIDDLE:
			this->airAnim = ePLAYERANIMATION_JUMPMIDDLEFALL;
			break;
		case ePLAYERANIMATION_JUMPSLOW:
			this->airAnim = ePLAYERANIMATION_JUMPSLOWFALL;
			break;
		case ePLAYERANIMATION_JUMPSTANDING:
			this->airAnim = ePLAYERANIMATION_JUMPSTANDINGFALL;
			break;
		case ePLAYERANIMATION_JUMPTURN:
			this->airAnim = ePLAYERANIMATION_JUMPTURNFALL;
			break;
		case ePLAYERANIMATION_GRIND1JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND1FALL;
			break;
		case ePLAYERANIMATION_GRIND2JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND2FALL;
			break;
		case ePLAYERANIMATION_GRIND3JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND3FALL;
			break;
		case ePLAYERANIMATION_GRIND4JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND4FALL;
			break;
		case ePLAYERANIMATION_GRIND5JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND5FALL;
			break;
		case ePLAYERANIMATION_GRIND6JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRIND6FALL;
			break;
		case ePLAYERANIMATION_GRINDFRONT1JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRINDFRONT1FALL;
			break;
		case ePLAYERANIMATION_GRINDFRONT2JUMPTURN:
			this->airAnim = ePLAYERANIMATION_GRINDFRONT2FALL;
			break;
		case ePLAYERANIMATION_JUMPFAST:
			this->airAnim = ePLAYERANIMATION_JUMPFASTFALL;
			break;
		default:
			this->airAnim = ePLAYERANIMATION_JUMPFASTFALL;
			break;
		}
		if (!stop) {
			this->requestedAnimation = this->airAnim;
		}
		this->airState = AIRSTATE_FALL;
		this->airStartY = this->position.y;
		break;
	case AIRSTATE_FALL:
		if (this->airStartY - this->position.y > 25.0f) {
			this->requestedAnimation = ePLAYERANIMATION_FALL;
			this->airStartY = this->position.y;
			this->airState = AIRSTATE_FALL2;
		}
		break;
	case AIRSTATE_FALL2:
		if (this->airStartY - this->position.y > 200.0f) {
			this->requestedAnimation = ePLAYERANIMATION_FALLVOICE;
			this->airStartY = this->position.y;
			this->airState = AIRSTATE_FALL3;
			StartFallVoice();
		}
		break;
	case AIRSTATE_FALL3:
		if (this->airStartY - this->position.y > 125.0f) {
			this->requestedAnimation = ePLAYERANIMATION_LONGFALL;
			this->airState = AIRSTATE_FALL4;
			this->airStartY = this->position.y;
		}
		break;
	}
	float limit = -this->stats->maxFallSpeed;
	if (this->verticalSpeed < limit) {
		this->verticalSpeed = limit;
	} else if (falls) {
		// the speed changes before the move here, so this tick's move takes the correction
		PlayerTickOf(this)->fallAdd = PlayerFallAdd(this->fallStep, -1.0f);
	}
	if (this->position.y > this->airTop) {
		this->airTop = this->position.y;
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
	} else {
		RegisteredPoint * target = g_pointRegistry.FindPoint(this->boostTargetPoint);
		if (this->boostTimer > 0 && target != NULL) {
			D3DVECTOR to;
			D3DVECTOR local;
			to.x = target->position.x - this->position.x;
			to.y = target->position.y - this->position.y;
			to.z = target->position.z - this->position.z;
			PushIdentityMatrix();
			RotateX(this->angles[0]);
			RotateZ(this->angles[2]);
			TransposeMatrix();
			TransformNormal(&local, &to);
			PopMatrix();
			int angle = ATan(local.x, local.z);
			this->angles[1] = TurnAngle(this->angles[1], angle, PlayerWhole(&PlayerTickOf(this)->turnRest, this->stats->move[this->invincible].cornering));
		} else if (StickMagnitude() > 0.5f) {
			UINT direction = StickAngle();
			if (this->tagOutline) {
				direction = FollowTagOutline(this->angles[1]);
			}
			int diff = AngleDiff(direction, this->angles[1]);
			int size = diff < 0 ? -diff : diff;
			PlayerStats * s = this->stats;
			int brake = s->move[this->invincible].brakeAngle;
			if (size < brake) {
				if (this->speedForwards < s->airAccel) {
					this->speedForwards = this->speedForwards + s->airAccel * g_playerStep;
					if (this->speedForwards > s->airAccel) {
						this->speedForwards = s->airAccel;
					}
				}
				if (diff < -s->move[this->invincible].turnDeadZone) {
					this->angles[1] += PlayerWhole(&PlayerTickOf(this)->turnRest, s->move[this->invincible].cornering);
				}
				if (diff > s->move[this->invincible].turnDeadZone) {
					this->angles[1] -= PlayerWhole(&PlayerTickOf(this)->turnRest, s->move[this->invincible].cornering);
				}
			} else {
				this->speedForwards = this->speedForwards - s->airBrake * g_playerStep;
				if (this->speedForwards < 0.0f) {
					this->speedForwards = 0.0f;
				}
			}
		}
		if (this->autoskateSpraying && this->speedForwards > 1.3888888f) {
			this->speedForwards = 1.3888888f;
		}
	}
}

// Address: 0x0009AA70
// Starts a jump. flags:
//     1       hop, or an air trick with 0x20 and enough speed
//     2, 4    fall
//     0x10    backflip
//     0x40    AccelerateWhileHeld
//     0x800   SetTakeoffPitch
//     0x2000  steering
void CPlayer::SetUpJump(UINT flags) {
	this->airTop = this->position.y;
	this->bodyPoint5 = this->position;
	this->angles[0] = 0;
	this->angles[2] = 0;
	this->pitch = 0;
	this->jumpHeld = 0;
	this->airFrames = 0;
	this->airTrickPlaying = 0;
	this->steepTakeoff = 0;
	this->unused_0xACC = 0;
	this->railFrontOnly = 0;
	this->ignoreHalfpipe = 0;
	this->bodyPoint6 = this->position;
	this->flipPlaying = 0;
	this->airComboOpen = 0;
	this->airComboTimer = 0;
	this->minAirComboTime = 0;
	this->maxAirComboTime = 0;
	if (flags & eJUMPFLAG_HOP) {
		g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, eCHALLENGESTATE_JUMP, 0);
		float speed = this->speedForwards < 0.0f ? -this->speedForwards : this->speedForwards;
		if (speed > this->stats->move[0].trickJumpThresh && (flags & eJUMPFLAG_TRICK)) {
			this->airComboOpen = 1;
			this->airAnim = NextJumpTrickAnimation();
			this->minAirComboTime = 0x2D;
			this->maxAirComboTime = 0x44;
			ShowAirTrickPopup(this->airAnim);
			airScore(eTRICK_START);
			int frames = (int)EntryAnimationFrames(GetStateEntry(this->airAnim)->firstAnimation);
			SetJumpCurve(this->stats->jumpHeight, frames / 2, frames / 2);
			this->speedForwards = g_airTrickSpeedFactor * this->speedForwards;
			this->airTrickPlaying = 1;
			this->requestedAnimation = this->airAnim;
			this->airAnim = ePLAYERANIMATION_JUMPFAST;
			playLongVoice();
			this->airComboOpen = 1;
			g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, eCHALLENGESTATE_AIRTRICK, 0);
		} else {
			switch (this->currentAnimation) {
			case ePLAYERANIMATION_GRIND1:
			case ePLAYERANIMATION_GRIND1SIDE1:
			case ePLAYERANIMATION_GRIND1SIDE2:
			case ePLAYERANIMATION_GRIND1TURN:
				this->airAnim = ePLAYERANIMATION_GRIND1JUMP;
				break;
			case ePLAYERANIMATION_GRIND2:
			case ePLAYERANIMATION_GRIND2SIDE1:
			case ePLAYERANIMATION_GRIND2SIDE2:
			case ePLAYERANIMATION_GRIND2TURN:
				this->airAnim = ePLAYERANIMATION_GRIND2JUMP;
				break;
			case ePLAYERANIMATION_GRIND3:
			case ePLAYERANIMATION_GRIND3SIDE1:
			case ePLAYERANIMATION_GRIND3SIDE2:
			case ePLAYERANIMATION_GRIND3TURN:
				this->airAnim = ePLAYERANIMATION_GRIND3JUMP;
				break;
			case ePLAYERANIMATION_GRIND4:
			case ePLAYERANIMATION_GRIND4SIDE1:
			case ePLAYERANIMATION_GRIND4SIDE2:
			case ePLAYERANIMATION_GRIND4TURN:
				this->airAnim = ePLAYERANIMATION_GRIND4JUMP;
				break;
			case ePLAYERANIMATION_GRIND5:
			case ePLAYERANIMATION_GRIND5SIDE1:
			case ePLAYERANIMATION_GRIND5SIDE2:
			case ePLAYERANIMATION_GRIND5TURN:
				this->airAnim = ePLAYERANIMATION_GRIND5JUMP;
				break;
			case ePLAYERANIMATION_GRIND6:
			case ePLAYERANIMATION_GRIND6SIDE1:
			case ePLAYERANIMATION_GRIND6SIDE2:
			case ePLAYERANIMATION_GRIND6TURN:
				this->airAnim = ePLAYERANIMATION_GRIND6JUMP;
				break;
			case ePLAYERANIMATION_GRINDFRONT1:
				this->airAnim = ePLAYERANIMATION_GRINDFRONT1JUMP;
				break;
			case ePLAYERANIMATION_GRINDFRONT2:
				this->airAnim = ePLAYERANIMATION_GRINDFRONT2JUMP;
				break;
			default:
				speed = this->speedForwards < 0.0f ? -this->speedForwards : this->speedForwards;
				if (speed > 0.6944444f) {
					this->airAnim = ePLAYERANIMATION_JUMPFAST;
				} else {
					speed = this->speedForwards < 0.0f ? -this->speedForwards : this->speedForwards;
					if (speed > 0.46296296f) {
						this->airAnim = ePLAYERANIMATION_JUMPMIDDLE;
					} else {
						speed = this->speedForwards < 0.0f ? -this->speedForwards : this->speedForwards;
						if (speed > 0.0f) {
							this->airAnim = ePLAYERANIMATION_JUMPSLOW;
						} else {
							this->airAnim = ePLAYERANIMATION_JUMPSTANDING;
						}
					}
				}
				break;
			}
			this->requestedAnimation = this->airAnim;
			SetJumpCurve(this->stats->jumpHeight, (int)((float)this->stats->jumpFrames * this->stats->riseShare), (int)((1.0f - this->stats->riseShare) * (float)this->stats->jumpFrames));
			playShortVoice();
		}
		this->jumpHeld = 1;
		this->airPhase = AIRPHASE_RISES;
		this->airState = AIRSTATE_JUMP;
	}
	if (flags & eJUMPFLAG_FALL) {
		PlayerStats * s = this->stats;
		SetFallCurve(s->jumpHeight, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
		this->airPhase = AIRPHASE_TOP;
		this->airState = AIRSTATE_FALL;
		this->airFrames = 0x24;
		this->airAnim = ePLAYERANIMATION_FALL;
		this->requestedAnimation = ePLAYERANIMATION_FALL;
	}
	if (flags & eJUMPFLAG_DROP) {
		this->airState = AIRSTATE_FALL;
		PlayerStats * s = this->stats;
		this->airPhase = AIRPHASE_FALLS;
		SetFallCurve(s->jumpHeight, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
		this->requestedAnimation = ePLAYERANIMATION_AIRHIT;
	}
	if (flags & eJUMPFLAG_BACKFLIP) {
		vAdd(&this->position, &this->railNormal);
		this->flipPlaying = 1;
		PlayerStats * s = this->stats;
		this->airPhase = AIRPHASE_FALLS;
		this->airState = AIRSTATE_JUMP;
		SetFallCurve(s->jumpHeight, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
		this->pitch = 0;
		if (IsFacingBackwards() != this->verticalGrindUp) {
			this->airAnim = ePLAYERANIMATION_BACKFLIP;
			this->backflipCount++;
		} else {
			this->airAnim = 0x76;
		}
		this->angles[1] = this->grindYaw;
		this->speedForwards = this->speedForwards * 0.5f;
		this->drawAngles[0] = 0;
		this->drawAngles[2] = 0;
		this->drawAngles[1] = this->grindYaw;
		this->requestedAnimation = this->airAnim;
		playShortVoice();
	}
	if (flags & eJUMPFLAG_STEER) {
		if (this->speedForwards < 0.0f) {
			if (this->slopeAngle < -this->params->slopeLimit) {
				this->steepTakeoff = 1;
			}
		} else if (this->slopeAngle > this->params->slopeLimit) {
			this->steepTakeoff = 1;
		}
		if (this->verticalGrind) {
			this->pitch = 0;
			this->angles[1] = this->grindYaw;
			PlayerStats * s = this->stats;
			SetFallCurve(s->jumpHeight, (int)((float)s->jumpFrames * s->riseShare), (int)((1.0f - s->riseShare) * (float)s->jumpFrames));
			this->airPhase = AIRPHASE_FALLS;
		}
	}
	if (flags & eJUMPFLAG_RAILFRONTONLY) {
		this->railFrontOnly = 1;
	}
	if (flags & eJUMPFLAG_IGNOREHALFPIPE) {
		this->ignoreHalfpipe = 1;
	}
	if (flags & eJUMPFLAG_TAKEOFFPITCH) {
		SetTakeoffPitch();
	}
	if (flags & eJUMPFLAG_ACCELERATE) {
		AccelerateWhileHeld();
	}
	if (flags & eJUMPFLAG_STEER) {
		TurnToStick();
	}
	if (flags & eJUMPFLAG_SAVEDPITCH) {
		this->pitch = this->savedPitch;
	}
	this->bodyPoint5 = this->position;
	this->bodyPoint6 = this->position;
	this->takeoffY = this->position.y;
	this->triangleOffset = this->triangleMove;
	this->triangleOffset.y = 0;
}

// Address: 0x0009B190
void CPlayer::Jump(int jumpKind) {
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_DEFAULT;
	}
	SetUpJump(g_jumpFlags[jumpKind]);
	FillStickHistory();
	StopFallVoice();
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_AIR;
	this->comboList = &g_comboLists[playerRNG(g_comboListCount << 8) >> 8];
	this->comboIndex = 0;
	if (this->airState == AIRSTATE_JUMP) {
		if (this->jumpCountDelay > 0) {
			this->jumpCount++;
		}
		this->jumpCountDelay = 0x1E;
	}
	this->airXTricks = 0;
	this->airYTricks = 0;
	this->airTricks = 0;
}

// Address: 0x0009B240
void CPlayer::UpdateAirFrame() {
	if (this->jumpHeld != 0) {
		this->jumpHeld = GetButtons() & ePLAYERBUTTON_JUMP;
	}
	UpdateAir();
	AddStageQuery();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x0009B290
void CPlayer::UpdateIdleFrame() {
	this->requestedAnimation = ePLAYERANIMATION_LONGIDLE;
	((CPlayerInput *)getParentAction())->state = ePLAYERINPUT_PAD;
}

// Address: 0x0009B2B0
void CPlayer::SkateIfVictoryDance() {
	if (this->willPlayVictoryDance) {
		EnterSkate(eLANDING_PLAIN);
	}
}

// Address: 0x0009B2D0
void CPlayer::talk() {
	this->movementState = MOVESTATE_TALK;
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
	this->currentAnimation = ePLAYERANIMATION_STAND;
	this->layersDisabled = 1;
	this->angles[1] = this->talkAngle;
	this->drawAngles[1] = this->talkAngle;
	this->cameraMode = CAMMODE_TALK;
}

// Address: 0x0009B330
void CPlayer::UpdateTalkFrame() {
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
}

// Address: 0x0009B350
void CPlayer::EnterTalkWait(int unused) {
	this->movementState = MOVESTATE_TALKWAIT;
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
}

// Address: 0x0009B380
void CPlayer::UpdateTalkWaitFrame() {
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
	SetupSphereQuery();
}

// Table entry for a state that always passes
inline BOOL CPlayer::SkipItem() {
	return TRUE;
}

// Address: 0x0009B3B0
void CPlayer::UpdateTalkWaitState() {
	int side;
	float hitSpeed;
	FindPriorityContact(&side, &hitSpeed);
	HideTagSizeAndTarget();
}

// Address: 0x0009B3E0
void CPlayer::EnterTalkTurn() {
	this->movementState = MOVESTATE_TALKTURN;
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
	this->currentAnimation = ePLAYERANIMATION_STAND;
	this->angles[1] = this->talkAngle;
	this->drawAngles[1] = this->talkAngle;
}

// Address: 0x0009B430
void CPlayer::UpdateTalkTurnFrame() {
	this->requestedAnimation = g_dialogueAnimations[((CPlayerInput *)getParentAction())->dialogueAnimation];
	SetupSphereQuery();
	HideTagSizeAndTarget();
	DWORD global = g_lpActMan->GetGlobal(eGLOBAL_TALKCUE);
	if (global != 0xFFFFFFFF) {
		PlayPlayerCue(global);
		g_lpActMan->SetGlobal(eGLOBAL_TALKCUE, 0xFFFFFFFF);
	}
}

// Address: 0x0009B490
void CPlayer::UpdateTalkTurnState() {
	int side;
	float hitSpeed;
	FindPriorityContact(&side, &hitSpeed);
}

// Address: 0x0009B4B0
void CPlayer::EnterCutscene() {
	this->movementState = MOVESTATE_CUTSCENE;
	this->cameraMode = CAMMODE_CUTSCENE;
}

// Address: 0x0020E5E4
UINT g_jumpFlags[10] = { 0x98e1, 0xd961, 0x3b861, 0x10010, 0x9008, 0x802, 0x4902, 0x10802, 0x904, 0xe04 };

// Address: 0x0020E60C
PlayerContactMethod g_airborneContactMethods[12] = {
	0,
	(PlayerContactMethod)&CPlayer::AirPlayerContact,
	&CPlayer::AirEnemyContact,
	&CPlayer::AirEnemyContact,
	&CPlayer::AirSlamContact,
	&CPlayer::AirBarricadeContact,
	&CPlayer::AirExplosionContact,
	&CPlayer::FireContact,
	&CPlayer::AirGunContact,
	&CPlayer::ResetBoostToFlatSkate,
	(PlayerContactMethod)&CPlayer::AirRammedContact,
	&CPlayer::AirSlamContact
};


// Address: 0x0020E63C
PlayerPushMethod g_airborneMoveResultMethods[4] = {
	&CPlayer::DispatchJumpInAir,
	&CPlayer::DispatchJumpOnGround,
	&CPlayer::DispatchJumpOnRail,
	&CPlayer::DispatchJumpOnWall
};

// Address: 0x0020E64C
PlayerMethod g_airItemMethods[8] = {
	(PlayerMethod)&CPlayer::UseItemWithoutButton,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem,
	(PlayerMethod)&CPlayer::SkipItem
};


// Address: 0x0020E66C
PlayerMethod g_airLandingMethods[8] = {
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding,
	(PlayerMethod)&CPlayer::ResolveJumpLanding
};

// Address: 0x0020E68C
PlayerMethod g_airGrindMethods[8] = {
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind
};

// Address: 0x0020E6AC
PlayerMethod g_airWallrideMethods[8] = {
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride,
	(PlayerMethod)&CPlayer::StartWallride
};


// Address: 0x0020E6CC
float g_airTrickSpeedFactor = 0.8f;

// Address: 0x0020E6D0
int g_dialogueAnimations[10] = { 0xaa, 0xab, 0xab, 0xad, 0xae, 0xaf, 0xbb, 0xbc, 0xbd, 0xbe };
