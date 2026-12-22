/* JSRF Decompilation: JSRF/Sound/PlayerSounds.cpp
A separate object: functions of PlayerStateTables call forward into it, and a function never lies below a callee of its own object.
*/

#include "../Player/PlayerStateTables.hpp"
#include "TrtSoundXbox.hpp"
#include "../Player/PlayerTick.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// port: the sounds a player makes follow them. The game places each at the player as it starts, and moves only its
// loops after that (SetSoundPosition3D each frame); a voice or a trick's sound stays where it began. With 3D sound
// panned across all of left to right (host/sound.cpp), one left behind as the player skates on swings to the side,
// as if it flew past. FollowSound keeps the handles of what a player started at their place, and FollowPlayerSounds,
// with the loops in the player's frame, moves those still playing to where the player is now.
namespace {
struct FollowedSound {
	const CPlayer * player;
	int handle;
};
FollowedSound s_followed[32];
int s_followedNext;
}

static int FollowSound(const CPlayer * player, int handle) {
	if (handle <= 0) return handle;   // refused (-1), or no such sound (0)
	for (FollowedSound & f : s_followed)
		if (f.handle == handle) f.player = NULL;   // that copy has finished and plays anew: it is this player's now
	s_followed[s_followedNext] = { player, handle };
	s_followedNext = (s_followedNext + 1) % (int)(sizeof(s_followed) / sizeof(*s_followed));
	return handle;
}

// A sound of the player's that plays once, which the others in an event hear too (NetSounds.cpp)
void NetGhostSound(const CPlayer * player, UINT sound);   // Player/NetGhost.cpp
static void PlayOnce(CPlayer * player, UINT bank, UINT cue) {
	FollowSound(player, playSound(bank, cue, &player->position));
	NetGhostSound(player, bank == player->playerSfxFileID ? 0x80 | cue : cue);
}

void FollowPlayerSounds(CPlayer * player) {
	for (FollowedSound & f : s_followed) {
		if (f.player != player) continue;
		if (IsSoundPlaying(f.handle)) SetSoundPosition3D(f.handle, &player->position);
		else f.player = NULL;
	}
}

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
		PlayOnce(this, this->playerSfxFileID, 1);
		return;
	}
	if (roll < 0x42) {
		PlayOnce(this, this->playerSfxFileID, 2);
		return;
	}
	PlayOnce(this, this->playerSfxFileID, 3);
}

// One of five voice clips (the third long clip, cue 6, is not in the draw).
// Address: 0x000A1E90
// Status: matching
void CPlayer::playShortOrLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x14) {
		PlayOnce(this, this->playerSfxFileID, 1);
		return;
	}
	if (roll < 0x28) {
		PlayOnce(this, this->playerSfxFileID, 2);
		return;
	}
	if (roll < 0x3C) {
		PlayOnce(this, this->playerSfxFileID, 3);
		return;
	}
	if (roll < 0x50) {
		PlayOnce(this, this->playerSfxFileID, 4);
		return;
	}
	PlayOnce(this, this->playerSfxFileID, 5);
}

// Address: 0x000A1F30
// Status: matching
void CPlayer::playLongVoice3() {
	PlayOnce(this, this->playerSfxFileID, 6);
}

// One of the three long voice clips (cues 4 to 6), a third each.
// Address: 0x000A1F50
// Status: matching
void CPlayer::playLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x21) {
		PlayOnce(this, this->playerSfxFileID, 4);
		return;
	}
	if (roll < 0x42) {
		PlayOnce(this, this->playerSfxFileID, 5);
		return;
	}
	PlayOnce(this, this->playerSfxFileID, 6);
}

// Address: 0x000A1FC0
// Status: matching
void CPlayer::PlayShoutVoice_MAYBE() {
	PlayOnce(this, this->playerSfxFileID, 7);
}

// Address: 0x000A1FE0
// Status: matching
void CPlayer::PlayAnimationVoice() {
	PlayOnce(this, this->playerSfxFileID, 8);
}

// Address: 0x000A2000
// Status: matching
void CPlayer::PlaySelectVoice() {
	PlayOnce(this, this->playerSfxFileID, 9);
}

// Address: 0x000A2020
// Status: matching
void CPlayer::PlayDefeatVoice() {
	PlayOnce(this, this->playerSfxFileID, 11);
}

// Address: 0x000A2040
// Status: matching
void CPlayer::PlayThrowVoice() {
	PlayOnce(this, this->playerSfxFileID, 12);
}

// Address: 0x000A2060
// Status: matching
void CPlayer::PlayReactionVoice0() {
	PlayOnce(this, this->playerSfxFileID, 14);
}

// Address: 0x000A2080
// Status: matching
void CPlayer::PlayReactionVoice1() {
	PlayOnce(this, this->playerSfxFileID, 18);
}

// Address: 0x000A20A0
// Status: matching
void CPlayer::PlayReactionVoice2() {
	if (playerRNG(100) < 0x32) {
		PlayOnce(this, this->playerSfxFileID, 0x13);
		return;
	}
	PlayOnce(this, this->playerSfxFileID, 0x14);
}

// Address: 0x000A20F0
// Status: matching
void CPlayer::PlayReactionVoice3() {
	PlayOnce(this, this->playerSfxFileID, 21);
}

// Address: 0x000A2110
// Status: matching
void CPlayer::PlayReactionVoice4() {
	PlayOnce(this, this->playerSfxFileID, 22);
}

// Address: 0x000A2130
// Status: matching
void CPlayer::PlayPlayerCue(UINT cue) {
	PlayOnce(this, this->playerSfxFileID, cue);
}

// Address: 0x000A2150
// Status: matching
int CPlayer::PlayMoveLoop(UINT kind) {
	switch (kind) {
	case 0:
		return FollowSound(this, playSound(this->commonSfxFileID, 3, &this->position));
	case 1:
		return FollowSound(this, playSound(this->commonSfxFileID, 4, &this->position));
	case 2:
		return FollowSound(this, playSound(this->commonSfxFileID, 0x18, &this->position));
	}
	return -1;
}

// Address: 0x000A21C0
// Status: matching
int CPlayer::StartBoostLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 6, &this->position));
}

// Address: 0x000A21E0
// Status: matching
int CPlayer::StartAnimationLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 4, &this->position));
}

// The sound of the trick by the grind state stageAttribute. The tests of stageAttribute are switches
// (dec / sub eax, 2 / sub eax, 4 chains) with a return in every case.
// Address: 0x000A2200
// Status: matching
void CPlayer::TrickSound(int kind) {
	if (this->onGround != 0 && (UINT)this->groundAttribute <= 1) {
		PlayOnce(this, this->commonSfxFileID, 0x1A);
		return;
	}
	switch (kind) {
	case 1:
		switch (this->stageAttribute) {
		case 1:
			PlayOnce(this, this->commonSfxFileID, 7);
			return;
		default:
			PlayOnce(this, this->commonSfxFileID, 8);
			return;
		}
	default:
		if (this->boostTimer == 0) {
			if (this->dashTimer > 0) {
				PlayOnce(this, this->commonSfxFileID, 1);
				return;
			}
			switch (this->stageAttribute) {
			case 2:
				PlayOnce(this, this->commonSfxFileID, 0x1B);
				return;
			case 6:
				PlayOnce(this, this->commonSfxFileID, 0x1C);
				return;
			default:
				PlayOnce(this, this->commonSfxFileID, 1);
				return;
			}
		}
	}
}

// Address: 0x000A22F0
// Status: matching
void CPlayer::PlaySlideSound_MAYBE() {
	PlayOnce(this, this->commonSfxFileID, 2);
}

// Address: 0x000A2310
// Status: matching
void CPlayer::playSpraySound() {
	PlayOnce(this, this->commonSfxFileID, 9);
}

// Address: 0x000A2330
// Status: matching
void CPlayer::PlayGrindTrick() {
	PlayOnce(this, this->commonSfxFileID, 10);
}

// Address: 0x000A2350
// Status: matching
void CPlayer::PlayCanPickup() {
	PlayOnce(this, this->commonSfxFileID, 11);
}

// Address: 0x000A2370
// Status: matching
void CPlayer::PlayLanding() {
	PlayOnce(this, this->commonSfxFileID, 14);
}

// Address: 0x000A2390
// Status: matching
void CPlayer::PlayHeavyLanding() {
	PlayOnce(this, this->commonSfxFileID, 15);
}

// Address: 0x000A23B0
// Status: matching
void CPlayer::PlayLockOn() {
	PlayOnce(this, this->commonSfxFileID, 16);
}

// Address: 0x000A23D0
// Status: matching
void CPlayer::PlayBump() {
	PlayOnce(this, this->commonSfxFileID, 17);
}

// Address: 0x000A23F0
// Status: matching
void CPlayer::PlayVsItemPickup() {
	PlayOnce(this, this->commonSfxFileID, 18);
}

// Address: 0x000A2410
// Status: matching
void CPlayer::PlayInvisibleEnable() {
	PlayOnce(this, this->commonSfxFileID, 19);
}

// Address: 0x000A2430
// Status: matching
void CPlayer::PlayInvincibleEnable() {
	PlayOnce(this, this->commonSfxFileID, 20);
}

// Address: 0x000A2450
// Status: matching
void CPlayer::PlayStaminaPickup() {
	PlayOnce(this, this->commonSfxFileID, 22);
}

// The cue has no position.
// Address: 0x000A2470
// Status: matching
void CPlayer::PlayFlagGet() {
	playSound(this->commonSfxFileID, 0x17, NULL);
}

// Address: 0x000A2490
// Status: matching
void CPlayer::playDrownSound_MAYBE() {
	PlayOnce(this, this->commonSfxFileID, 29);
}

// Sound file 8 is the shared effects file.
// Address: 0x000A24B0
// Status: matching
void CPlayer::PlayTagFinished() {
	FollowSound(this, playSound(eSFXFILE_SYS, 4, &this->position));
}

// Address: 0x000A24D0
// Status: matching
void CPlayer::PlayTrickFail() {
	FollowSound(this, playSound(eSFXFILE_SYS, 5, &this->position));
}

// Address: 0x000A24F0
// Status: matching
extern void HostLog(const char * format, ...);
void CPlayer::wallride(int entryKind_MAYBE) {
	// port (a trace): which wall is ridden, a rail of the stage's or of an object's
	if (this->wallObjectPath != NULL) HostLog("wallride: an object's rail %u (object %x), %u nodes, flags %x, at %.1f %.1f %.1f", this->wallObjectPath->id, this->wallObjectPath->objectId, this->wallObjectPath->nodeCnt, this->wallObjectPath->flags, this->position.x, this->position.y, this->position.z);
	else if (this->wallPath != NULL) HostLog("wallride: the stage's rail, %u nodes, flags %x, from %.1f %.1f %.1f, at %.1f %.1f %.1f", this->wallPath->nodeCnt, this->wallPath->flags, this->wallPath->nodes[0].pos.x, this->wallPath->nodes[0].pos.y, this->wallPath->nodes[0].pos.z, this->position.x, this->position.y, this->position.z);
	else HostLog("wallride: no rail, at %.1f %.1f %.1f", this->position.x, this->position.y, this->position.z);
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_WALLRIDE;
	}
	this->wallrideTimer = this->params->wallrideTime;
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
	if (g_playerFrame) {
		TakePickups();
		spray_MAYBE();
		FollowTagStamina();
	}
	int kind = FindPriorityContact(&first, &second);
	angle = 0;
	int turn = MoveWallRide(&angle);
	if (g_wallrideContactHandlers[kind] != NULL && (this->*g_wallrideContactHandlers[kind])(first, *(float *)&second)) {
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
void CPlayer::ClampSpeed() {
	PlayerParams * params = this->params;
	if (this->speedForwards > params->speedLimit) {
		this->speedForwards = params->speedLimit;
	}
	if (-params->speedLimit > this->speedForwards) {
		this->speedForwards = -params->speedLimit;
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
int CPlayer::UpdateWallride() {
	if (this->ramTimer > 0) {
		if (this->ramTimer > 0x12) {
			this->speedForwards += 1.0f / 90.72f * g_playerStep;
		} else {
			this->speedForwards -= 1.0f / 38.88f * g_playerStep;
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
			if (g_playerFrame) {
				this->wallrideTimer--;
			}
		}
		if (g_playerFrame) {
			g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, 2, this->speedForwards);
		}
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
	if (g_playerFrame) {
		this->wallrideTimer--;
	}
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



