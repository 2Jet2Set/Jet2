/* JSRF Decompilation: JSRF/Sound/PlayerSounds.cpp
A separate object: functions of PlayerStateTables call forward into it, and a function never lies below a callee of its own object.
*/

#include "../Player/PlayerStateTables.hpp"
#include "TrtSoundXbox.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// Address: 0x000A1CF0
// Status: matching
void CPlayer::StopLoopSound() {
	if (this->loopSound >= 0) {
		if (IsSoundPlaying(this->loopSound)) {
			StopSound(this->loopSound);
			this->loopSound = -1;
		}
	}
}

// Stops the five looping sounds of the player (the handles moveLoopSound to animationLoopSound).
// Address: 0x000A1D30
// Status: matching
void CPlayer::StopLoopSounds() {
	if (this->moveLoopSound >= 0) {
		if (IsSoundPlaying(this->moveLoopSound)) {
			StopSound(this->moveLoopSound);
		}
		this->moveLoopSound = -1;
	}
	if (this->boostLoopSound >= 0) {
		if (IsSoundPlaying(this->boostLoopSound)) {
			StopSound(this->boostLoopSound);
		}
		this->boostLoopSound = -1;
	}
	if (this->tiredLoopSound >= 0) {
		if (IsSoundPlaying(this->tiredLoopSound)) {
			StopSound(this->tiredLoopSound);
		}
		this->tiredLoopSound = -1;
	}
	if (this->loopSound >= 0) {
		if (IsSoundPlaying(this->loopSound)) {
			StopSound(this->loopSound);
		}
		this->loopSound = -1;
	}
	if (this->animationLoopSound >= 0) {
		if (IsSoundPlaying(this->animationLoopSound)) {
			StopSound(this->animationLoopSound);
		}
		this->animationLoopSound = -1;
	}
}

// One of the first three short voice clips, a third each.
// Address: 0x000A1E20
// Status: matching
void CPlayer::playShortVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x21) {
		playSound((UINT)this->playerSfxFileID, 1, &this->position);
		return;
	}
	if (roll < 0x42) {
		playSound((UINT)this->playerSfxFileID, 2, &this->position);
		return;
	}
	playSound((UINT)this->playerSfxFileID, 3, &this->position);
}

// One of five voice clips (the third long clip, cue 6, is not in the draw).
// Address: 0x000A1E90
// Status: matching
void CPlayer::playShortOrLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x14) {
		playSound((UINT)this->playerSfxFileID, 1, &this->position);
		return;
	}
	if (roll < 0x28) {
		playSound((UINT)this->playerSfxFileID, 2, &this->position);
		return;
	}
	if (roll < 0x3C) {
		playSound((UINT)this->playerSfxFileID, 3, &this->position);
		return;
	}
	if (roll < 0x50) {
		playSound((UINT)this->playerSfxFileID, 4, &this->position);
		return;
	}
	playSound((UINT)this->playerSfxFileID, 5, &this->position);
}

// Address: 0x000A1F30
// Status: matching
void CPlayer::playLongVoice3() {
	playSound((UINT)this->playerSfxFileID, 6, &this->position);
}

// One of the three long voice clips (cues 4 to 6), a third each.
// Address: 0x000A1F50
// Status: matching
void CPlayer::playLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x21) {
		playSound((UINT)this->playerSfxFileID, 4, &this->position);
		return;
	}
	if (roll < 0x42) {
		playSound((UINT)this->playerSfxFileID, 5, &this->position);
		return;
	}
	playSound((UINT)this->playerSfxFileID, 6, &this->position);
}

// Address: 0x000A1FC0
// Status: matching
void CPlayer::PlayShoutVoice_MAYBE() {
	playSound((UINT)this->playerSfxFileID, 7, &this->position);
}

// Address: 0x000A1FE0
// Status: matching
void CPlayer::PlayAnimationVoice() {
	playSound((UINT)this->playerSfxFileID, 8, &this->position);
}

// Address: 0x000A2000
// Status: matching
void CPlayer::PlaySelectVoice() {
	playSound((UINT)this->playerSfxFileID, 9, &this->position);
}

// Address: 0x000A2020
// Status: matching
void CPlayer::PlayDefeatVoice() {
	playSound((UINT)this->playerSfxFileID, 11, &this->position);
}

// Address: 0x000A2040
// Status: matching
void CPlayer::PlayThrowVoice() {
	playSound((UINT)this->playerSfxFileID, 12, &this->position);
}

// Address: 0x000A2060
// Status: matching
void CPlayer::PlayReactionVoice0() {
	playSound((UINT)this->playerSfxFileID, 14, &this->position);
}

// Address: 0x000A2080
// Status: matching
void CPlayer::PlayReactionVoice1() {
	playSound((UINT)this->playerSfxFileID, 18, &this->position);
}

// Address: 0x000A20A0
// Status: matching
void CPlayer::PlayReactionVoice2() {
	if (playerRNG(100) < 0x32) {
		playSound((UINT)this->playerSfxFileID, 0x13, &this->position);
		return;
	}
	playSound((UINT)this->playerSfxFileID, 0x14, &this->position);
}

// Address: 0x000A20F0
// Status: matching
void CPlayer::PlayReactionVoice3() {
	playSound((UINT)this->playerSfxFileID, 21, &this->position);
}

// Address: 0x000A2110
// Status: matching
void CPlayer::PlayReactionVoice4() {
	playSound((UINT)this->playerSfxFileID, 22, &this->position);
}

// Address: 0x000A2130
// Status: matching
void CPlayer::PlayPlayerCue(UINT cue) {
	playSound((UINT)this->playerSfxFileID, cue, &this->position);
}

// Address: 0x000A2150
// Status: matching
int CPlayer::PlayMoveLoop(UINT kind) {
	switch (kind) {
	case 0:
		return playSound((UINT)this->commonSfxFileID, 3, &this->position);
	case 1:
		return playSound((UINT)this->commonSfxFileID, 4, &this->position);
	case 2:
		return playSound((UINT)this->commonSfxFileID, 0x18, &this->position);
	}
	return -1;
}

// Address: 0x000A21C0
// Status: matching
int CPlayer::StartBoostLoop() {
	return playSound((UINT)this->commonSfxFileID, 6, &this->position);
}

// Address: 0x000A21E0
// Status: matching
int CPlayer::StartAnimationLoop() {
	return playSound((UINT)this->commonSfxFileID, 4, &this->position);
}

// The sound of the trick by the grind state stageAttribute. The tests of stageAttribute are switches
// (dec / sub eax, 2 / sub eax, 4 chains) with a return in every case.
// Address: 0x000A2200
// Status: matching
void CPlayer::TrickSound(int kind) {
	if (this->onGround != 0 && (UINT)this->groundAttribute <= 1) {
		playSound((UINT)this->commonSfxFileID, 0x1A, &this->position);
		return;
	}
	switch (kind) {
	case 1:
		switch (this->stageAttribute) {
		case 1:
			playSound((UINT)this->commonSfxFileID, 7, &this->position);
			return;
		default:
			playSound((UINT)this->commonSfxFileID, 8, &this->position);
			return;
		}
	default:
		if (this->boostTimer == 0) {
			if (this->dashTimer > 0) {
				playSound((UINT)this->commonSfxFileID, 1, &this->position);
				return;
			}
			switch (this->stageAttribute) {
			case 2:
				playSound((UINT)this->commonSfxFileID, 0x1B, &this->position);
				return;
			case 6:
				playSound((UINT)this->commonSfxFileID, 0x1C, &this->position);
				return;
			default:
				playSound((UINT)this->commonSfxFileID, 1, &this->position);
				return;
			}
		}
	}
}

// Address: 0x000A22F0
// Status: matching
void CPlayer::PlaySlideSound_MAYBE() {
	playSound((UINT)this->commonSfxFileID, 2, &this->position);
}

// Address: 0x000A2310
// Status: matching
void CPlayer::playSpraySound() {
	playSound((UINT)this->commonSfxFileID, 9, &this->position);
}

// Address: 0x000A2330
// Status: matching
void CPlayer::PlayGrindTrick() {
	playSound((UINT)this->commonSfxFileID, 10, &this->position);
}

// Address: 0x000A2350
// Status: matching
void CPlayer::PlayCanPickup() {
	playSound((UINT)this->commonSfxFileID, 11, &this->position);
}

// Address: 0x000A2370
// Status: matching
void CPlayer::PlayLanding() {
	playSound((UINT)this->commonSfxFileID, 14, &this->position);
}

// Address: 0x000A2390
// Status: matching
void CPlayer::PlayHeavyLanding() {
	playSound((UINT)this->commonSfxFileID, 15, &this->position);
}

// Address: 0x000A23B0
// Status: matching
void CPlayer::PlayLockOn() {
	playSound((UINT)this->commonSfxFileID, 16, &this->position);
}

// Address: 0x000A23D0
// Status: matching
void CPlayer::PlayBump() {
	playSound((UINT)this->commonSfxFileID, 17, &this->position);
}

// Address: 0x000A23F0
// Status: matching
void CPlayer::PlayVsItemPickup() {
	playSound((UINT)this->commonSfxFileID, 18, &this->position);
}

// Address: 0x000A2410
// Status: matching
void CPlayer::PlayInvisibleEnable() {
	playSound((UINT)this->commonSfxFileID, 19, &this->position);
}

// Address: 0x000A2430
// Status: matching
void CPlayer::PlayInvincibleEnable() {
	playSound((UINT)this->commonSfxFileID, 20, &this->position);
}

// Address: 0x000A2450
// Status: matching
void CPlayer::PlayStaminaPickup() {
	playSound((UINT)this->commonSfxFileID, 22, &this->position);
}

// The cue has no position.
// Address: 0x000A2470
// Status: matching
void CPlayer::PlayFlagGet() {
	playSound((UINT)this->commonSfxFileID, 0x17, NULL);
}

// Address: 0x000A2490
// Status: matching
void CPlayer::playDrownSound_MAYBE() {
	playSound((UINT)this->commonSfxFileID, 29, &this->position);
}

// Sound file 8 is the shared effects file.
// Address: 0x000A24B0
// Status: matching
void CPlayer::PlayTagFinished() {
	playSound(eSFXFILE_SYS, 4, &this->position);
}

// Address: 0x000A24D0
// Status: matching
void CPlayer::PlayTrickFail() {
	playSound(eSFXFILE_SYS, 5, &this->position);
}

// Address: 0x000A24F0
// Status: matching
void CPlayer::wallride(int entryKind_MAYBE) {
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_WALLRIDE;
	}
	this->wallrideTimer = this->params[0x2D];
	this->someSpeed = 0.0f;
	this->speedForwards = this->stats->grindWallrideStartSpeedMultiplier * this->speedForwards;
	this->requestedAnimation = (this->wallOnNegativeX != 0 ? -5 : 0) + 0x55;
	PlaySlideSound_MAYBE();
	StopLoopSound();
	ShowWallridePopup();
	wallrideHandlplantScore();
	this->wallrideCount++;
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_WALLRIDE;
}

// Address: 0x000A2590
// Status: matching
void CPlayer::UpdateWallrideState() {
	int first;
	int second;
	int angle;
	TakePickups();
	spray_MAYBE();
	FollowTagStamina();
	int kind = FindPriorityContact(&first, &second);
	angle = 0;
	int turn = MoveWallRide(&angle);
	if (g_wallrideContactHandlers[kind] != NULL && (this->*g_wallrideContactHandlers[kind])(first, second)) {
		return;
	}
	if (g_wallrideMoveResultHandlers[turn] != NULL) {
		(this->*g_wallrideMoveResultHandlers[turn])(angle);
	}
}

// Address: 0x000A2610
// Status: matching
void CPlayer::WallrideMoveResult0(int angle) {
	(this->*g_wallrideMoveResult0ByDirection[angle])();
}

// Address: 0x000A2620
// Status: matching
void CPlayer::WallrideMoveResult1(int angle) {
	(this->*g_wallrideMoveResult1ByDirection[angle])();
}

// Address: 0x000A2630
// Status: matching
void CPlayer::WallrideMoveResult2(int angle) {
	(this->*g_wallrideMoveResult2ByDirection[angle])();
}

// Address: 0x000A2640
// Status: matching
void CPlayer::WallrideMoveResult3(int angle) {
	(this->*g_wallrideMoveResult3ByDirection[angle])();
}

// Address: 0x000A2650
// Status: matching
int CPlayer::LandOnGround() {
	NextState(2);
	return 1;
}

// Address: 0x000A2660
// Status: matching
int CPlayer::LeaveWallride() {
	jump_MAYBE(6);
	return 1;
}

// Address: 0x000A2670
// Status: matching
int CPlayer::StartGrind() {
	grind(0);
	return 1;
}

// Address: 0x000A2680
// Status: matching
// Quality: stand-in (the parameters read as a float array through a cast, by bare index)
void CPlayer::ClampSpeed() {
	float * file = (float *)this->params;
	if (this->speedForwards > file[0x20]) {
		this->speedForwards = file[0x20];
	}
	if (-file[0x20] > this->speedForwards) {
		this->speedForwards = -file[0x20];
	}
}

// Address: 0x000A26D0
// Status: matching
// Symbol: ?UpdateWallrideFrame@CPlayer@@QAEXXZ
// The frame function of the wallride (movement state 4).
void CPlayer::UpdateWallrideFrame() {
	AddGroundStageQuery_MAYBE();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x000A2700
// Status: matching
// Quality: stand-in (the speed passed as its bit pattern through an int cast, and steps typed as 0.011022927f and 0.025720164f)
int CPlayer::UpdateWallride() {
	if (this->ramTimer > 0) {
		if (this->ramTimer > 0x12) {
			this->speedForwards += 0.011022927f;
		} else {
			this->speedForwards -= 0.025720164f;
		}
		if (this->speedForwards < this->ramSpeed) {
			this->ramTimer = 0;
			return 1;
		}
	} else {
		if (getInputMask_MAYBE() & 0x10000) {
			jump_MAYBE(1);
			return 1;
		}
		if ((int)this->wallrideTimer <= 0) {
			jump_MAYBE(6);
		} else {
			useItem(1);
			ClampSpeed();
			this->wallrideTimer--;
		}
		g_ChallengeRegionManager.SetMemberState((ChallengeMember *)this->challengeRegionMember, &this->position, 2, *(int *)&this->speedForwards);
	}
	return 1;
}

// Address: 0x000A27C0
// Status: matching
int CPlayer::TickWallride() {
	if (getInputMask_MAYBE() & 0x10000) {
		jump_MAYBE(1);
		return 1;
	}
	if ((int)this->wallrideTimer <= 0) {
		jump_MAYBE(6);
		return 1;
	}
	useItem(1);
	ClampSpeed();
	this->wallrideTimer--;
	return 1;
}

// The second state's dispatchers.
// Address: 0x002152F4
PlayerAngleMethod g_wallrideMoveResultHandlers[4] = {
	&CPlayer::WallrideMoveResult0, &CPlayer::WallrideMoveResult1, &CPlayer::WallrideMoveResult2, &CPlayer::WallrideMoveResult3,
};

// Address: 0x00215304
PlayerMethod g_wallrideMoveResult0ByDirection[8] = {
	(PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride,
	(PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride,
};

// Address: 0x00215324
PlayerMethod g_wallrideMoveResult1ByDirection[8] = {
	(PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround,
};

// Address: 0x00215344
PlayerMethod g_wallrideMoveResult2ByDirection[8] = {
	(PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind,
};

// Address: 0x00215364
PlayerMethod g_wallrideMoveResult3ByDirection[15] = {
	(PlayerMethod)&CPlayer::UpdateWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride,
	(PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride,
};



