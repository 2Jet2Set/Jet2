#include "../Player/PlayerStateTables.hpp"
#include "TrtSoundXbox.hpp"
#include "../Player/PlayerTick.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// Keeps a player's sounds with them. The game only moves loops, so a one-shot would stay behind and swing to the side
// as the player skates on. FollowSound records the handles and FollowPlayerSounds moves those still playing.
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
		if (f.handle == handle) f.player = NULL;   // that copy has finished and its handle is reused
	s_followed[s_followedNext] = { player, handle };
	s_followedNext = (s_followedNext + 1) % (int)(sizeof(s_followed) / sizeof(*s_followed));
	return handle;
}

// Plays a one-shot that the other players hear too (NetSounds.cpp)
void NetGhostSound(const CPlayer * player, UINT sound);   // Player/NetGhost.cpp
static void PlayArmEnd(CPlayer * player, UINT bank, UINT cue) {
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
void CPlayer::StopFallVoice() {
	if (this->fallVoice >= 0) {
		if (IsSoundPlaying(this->fallVoice)) {
			StopSound(this->fallVoice);
			this->fallVoice = -1;
		}
	}
}

// Address: 0x000A1D30
void CPlayer::StopLoopSounds() {
	if (this->grindLoopSound >= 0) {
		if (IsSoundPlaying(this->grindLoopSound)) {
			StopSound(this->grindLoopSound);
		}
		this->grindLoopSound = -1;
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
	if (this->fallVoice >= 0) {
		if (IsSoundPlaying(this->fallVoice)) {
			StopSound(this->fallVoice);
		}
		this->fallVoice = -1;
	}
	if (this->slideLoopSound >= 0) {
		if (IsSoundPlaying(this->slideLoopSound)) {
			StopSound(this->slideLoopSound);
		}
		this->slideLoopSound = -1;
	}
}

// Address: 0x000A1E20
// One of voice cues 1 to 3
void CPlayer::playShortVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x21) {
		PlayArmEnd(this, this->playerSfxFileID, 1);
		return;
	}
	if (roll < 0x42) {
		PlayArmEnd(this, this->playerSfxFileID, 2);
		return;
	}
	PlayArmEnd(this, this->playerSfxFileID, 3);
}

// Address: 0x000A1E90
// One of voice cues 1 to 5
void CPlayer::playShortOrLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x14) {
		PlayArmEnd(this, this->playerSfxFileID, 1);
		return;
	}
	if (roll < 0x28) {
		PlayArmEnd(this, this->playerSfxFileID, 2);
		return;
	}
	if (roll < 0x3C) {
		PlayArmEnd(this, this->playerSfxFileID, 3);
		return;
	}
	if (roll < 0x50) {
		PlayArmEnd(this, this->playerSfxFileID, 4);
		return;
	}
	PlayArmEnd(this, this->playerSfxFileID, 5);
}

// Address: 0x000A1F30
void CPlayer::playLongVoice3() {
	PlayArmEnd(this, this->playerSfxFileID, 6);
}

// Address: 0x000A1F50
// One of voice cues 4 to 6
void CPlayer::playLongVoice() {
	UINT roll = playerRNG(100);
	if (roll < 0x21) {
		PlayArmEnd(this, this->playerSfxFileID, 4);
		return;
	}
	if (roll < 0x42) {
		PlayArmEnd(this, this->playerSfxFileID, 5);
		return;
	}
	PlayArmEnd(this, this->playerSfxFileID, 6);
}

// Address: 0x000A1FC0
void CPlayer::PlayShoutVoice() {
	PlayArmEnd(this, this->playerSfxFileID, 7);
}

// Address: 0x000A1FE0
void CPlayer::PlayAnimationVoice() {
	PlayArmEnd(this, this->playerSfxFileID, 8);
}

// Address: 0x000A2000
void CPlayer::PlaySelectVoice() {
	PlayArmEnd(this, this->playerSfxFileID, 9);
}

// Address: 0x000A2020
void CPlayer::PlayDefeatVoice() {
	PlayArmEnd(this, this->playerSfxFileID, 11);
}

// Address: 0x000A2040
void CPlayer::PlayThrowVoice() {
	PlayArmEnd(this, this->playerSfxFileID, 12);
}

// Address: 0x000A2060
void CPlayer::PlayReactionVoice0() {
	PlayArmEnd(this, this->playerSfxFileID, 14);
}

// Address: 0x000A2080
void CPlayer::PlayReactionVoice1() {
	PlayArmEnd(this, this->playerSfxFileID, 18);
}

// Address: 0x000A20A0
void CPlayer::PlayReactionVoice2() {
	if (playerRNG(100) < 0x32) {
		PlayArmEnd(this, this->playerSfxFileID, 0x13);
		return;
	}
	PlayArmEnd(this, this->playerSfxFileID, 0x14);
}

// Address: 0x000A20F0
void CPlayer::PlayReactionVoice3() {
	PlayArmEnd(this, this->playerSfxFileID, 21);
}

// Address: 0x000A2110
void CPlayer::PlayReactionVoice4() {
	PlayArmEnd(this, this->playerSfxFileID, 22);
}

// Address: 0x000A2130
void CPlayer::PlayPlayerCue(UINT cue) {
	PlayArmEnd(this, this->playerSfxFileID, cue);
}

// Address: 0x000A2150
int CPlayer::StartGrindLoop(UINT kind) {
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
int CPlayer::StartBoostLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 6, &this->position));
}

// Address: 0x000A21E0
int CPlayer::StartSlideLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 4, &this->position));
}

// Address: 0x000A2200
// Sound of a trick by the surface being ground (stageAttribute)
void CPlayer::PlaySkateSound(int kind) {
	if (this->onGround != 0 && (UINT)this->groundAttribute <= 1) {
		PlayArmEnd(this, this->commonSfxFileID, 0x1A);
		return;
	}
	switch (kind) {
	case 1:
		switch (this->stageAttribute) {
		case 1:
			PlayArmEnd(this, this->commonSfxFileID, 7);
			return;
		default:
			PlayArmEnd(this, this->commonSfxFileID, 8);
			return;
		}
	default:
		if (this->boostTimer == 0) {
			if (this->dashTimer > 0) {
				PlayArmEnd(this, this->commonSfxFileID, 1);
				return;
			}
			switch (this->stageAttribute) {
			case 2:
				PlayArmEnd(this, this->commonSfxFileID, 0x1B);
				return;
			case 6:
				PlayArmEnd(this, this->commonSfxFileID, 0x1C);
				return;
			default:
				PlayArmEnd(this, this->commonSfxFileID, 1);
				return;
			}
		}
	}
}

// Address: 0x000A22F0
void CPlayer::PlaySlideSound() {
	PlayArmEnd(this, this->commonSfxFileID, 2);
}

// Address: 0x000A2310
void CPlayer::playSpraySound() {
	PlayArmEnd(this, this->commonSfxFileID, 9);
}

// Address: 0x000A2330
void CPlayer::PlayGrindTrick() {
	PlayArmEnd(this, this->commonSfxFileID, 10);
}

// Address: 0x000A2350
void CPlayer::PlayCanPickup() {
	PlayArmEnd(this, this->commonSfxFileID, 11);
}

// Address: 0x000A2370
void CPlayer::PlayLanding() {
	PlayArmEnd(this, this->commonSfxFileID, 14);
}

// Address: 0x000A2390
void CPlayer::PlayHeavyLanding() {
	PlayArmEnd(this, this->commonSfxFileID, 15);
}

// Address: 0x000A23B0
void CPlayer::PlayLockOn() {
	PlayArmEnd(this, this->commonSfxFileID, 16);
}

// Address: 0x000A23D0
void CPlayer::PlayBump() {
	PlayArmEnd(this, this->commonSfxFileID, 17);
}

// Address: 0x000A23F0
void CPlayer::PlayVsItemPickup() {
	PlayArmEnd(this, this->commonSfxFileID, 18);
}

// Address: 0x000A2410
void CPlayer::PlayInvisibleEnable() {
	PlayArmEnd(this, this->commonSfxFileID, 19);
}

// Address: 0x000A2430
void CPlayer::PlayInvincibleEnable() {
	PlayArmEnd(this, this->commonSfxFileID, 20);
}

// Address: 0x000A2450
void CPlayer::PlayStaminaPickup() {
	PlayArmEnd(this, this->commonSfxFileID, 22);
}

// Address: 0x000A2470
// not positional
void CPlayer::PlayFlagGet() {
	playSound(this->commonSfxFileID, 0x17, NULL);
}

// Address: 0x000A2490
void CPlayer::PlayDrownSound() {
	PlayArmEnd(this, this->commonSfxFileID, 29);
}

// Address: 0x000A24B0
// Sound file 8 is the shared effects file
void CPlayer::PlayTagFinished() {
	FollowSound(this, playSound(eSFXFILE_SYS, 4, &this->position));
}

// Address: 0x000A24D0
void CPlayer::PlayTrickFail() {
	FollowSound(this, playSound(eSFXFILE_SYS, 5, &this->position));
}

// Address: 0x000A24F0
extern void HostLog(const char * format, ...);
void CPlayer::wallride(int unused) {
	// log which wall is ridden: a rail of the stage or of an object
	if (this->lipObjectPath != NULL) HostLog("wallride: an object's rail %u (object %x), %u nodes, flags %x, at %.1f %.1f %.1f", this->lipObjectPath->id, this->lipObjectPath->objectId, this->lipObjectPath->nodeCnt, this->lipObjectPath->flags, this->position.x, this->position.y, this->position.z);
	else if (this->lipPath != NULL) HostLog("wallride: the stage's rail, %u nodes, flags %x, from %.1f %.1f %.1f, at %.1f %.1f %.1f", this->lipPath->nodeCnt, this->lipPath->flags, this->lipPath->nodes[0].pos.x, this->lipPath->nodes[0].pos.y, this->lipPath->nodes[0].pos.z, this->position.x, this->position.y, this->position.z);
	else HostLog("wallride: no rail, at %.1f %.1f %.1f", this->position.x, this->position.y, this->position.z);
	if (this->cameraMode != CAMMODE_LOCKON) {
		this->cameraMode = CAMMODE_WALLRIDE;
	}
	this->wallrideTimer = this->params->wallrideTime;
	this->verticalSpeed = 0.0f;
	this->speedForwards = this->stats->grindWallrideStartSpeedMultiplier * this->speedForwards;
	this->requestedAnimation = (this->wallOnLeft != 0 ? -5 : 0) + 0x55;
	PlaySlideSound();
	StopFallVoice();
	ShowWallridePopup();
	wallrideHandplantScore();
	this->wallrideCount++;
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_WALLRIDE;
}

// Address: 0x000A2590
void CPlayer::UpdateWallrideState() {
	int side;
	float hitSpeed;
	int angle;
	if (g_playerFrame) {
		TakePickups();
		Spray();
		FollowTagStamina();
	}
	int kind = FindPriorityContact(&side, &hitSpeed);
	angle = 0;
	int result = MoveWallRide(&angle);
	if (g_wallrideContactMethods[kind] != NULL && (this->*g_wallrideContactMethods[kind])(side, *(float *)&hitSpeed)) {
		return;
	}
	if (g_wallrideMoveResultMethods[result] != NULL) {
		(this->*g_wallrideMoveResultMethods[result])(angle);
	}
}

// Address: 0x000A2610
void CPlayer::DispatchWallrideInAir(int angle) {
	(this->*g_wallrideInAirByDirection[angle])();
}

// Address: 0x000A2620
void CPlayer::DispatchWallrideOnGround(int angle) {
	(this->*g_wallrideOnGroundByDirection[angle])();
}

// Address: 0x000A2630
void CPlayer::DispatchWallrideOnRail(int angle) {
	(this->*g_wallrideOnRailByDirection[angle])();
}

// Address: 0x000A2640
void CPlayer::DispatchWallrideOnWall(int angle) {
	(this->*g_wallrideOnWallByDirection[angle])();
}

// Address: 0x000A2650
int CPlayer::LandOnGround() {
	EnterSkate(2);
	return 1;
}

// Address: 0x000A2660
int CPlayer::LeaveWallride() {
	Jump(6);
	return 1;
}

// Address: 0x000A2670
int CPlayer::StartGrind() {
	grind(0);
	return 1;
}

// Address: 0x000A2680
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
// Frame function of the wallride (movement state 4)
void CPlayer::UpdateWallrideFrame() {
	AddGroundStageQuery();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x000A2700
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
		if (GetButtons() & 0x10000) {
			Jump(1);
			return 1;
		}
		if ((int)this->wallrideTimer <= 0) {
			Jump(6);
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
int CPlayer::TickWallride() {
	if (GetButtons() & 0x10000) {
		Jump(1);
		return 1;
	}
	if ((int)this->wallrideTimer <= 0) {
		Jump(6);
		return 1;
	}
	useItem(1);
	ClampSpeed();
	if (g_playerFrame) {
		this->wallrideTimer--;
	}
	return 1;
}

// Address: 0x002152C4
PlayerContactMethod g_wallrideContactMethods[12] = {
	0,
	(PlayerContactMethod)&CPlayer::AirPlayerContact,
	0,
	0,
	0,
	&CPlayer::AirBarricadeContact,
	&CPlayer::AirExplosionContact,
	0,
	0,
	&CPlayer::ResetBoostToFlatSkate,
	(PlayerContactMethod)&CPlayer::AirRammedContact,
	&CPlayer::AirSlamContact
};

// The second state's dispatchers.
// Address: 0x002152F4
PlayerAngleMethod g_wallrideMoveResultMethods[4] = {
	&CPlayer::DispatchWallrideInAir, &CPlayer::DispatchWallrideOnGround, &CPlayer::DispatchWallrideOnRail, &CPlayer::DispatchWallrideOnWall,
};

// Address: 0x00215304
PlayerMethod g_wallrideInAirByDirection[8] = {
	(PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride,
	(PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride, (PlayerMethod)&CPlayer::LeaveWallride,
};

// Address: 0x00215324
PlayerMethod g_wallrideOnGroundByDirection[8] = {
	(PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround,
	(PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround, (PlayerMethod)&CPlayer::LandOnGround,
};

// Address: 0x00215344
PlayerMethod g_wallrideOnRailByDirection[8] = {
	(PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind,
	(PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind, (PlayerMethod)&CPlayer::StartGrind,
};

// Address: 0x00215364
PlayerMethod g_wallrideOnWallByDirection[15] = {
	(PlayerMethod)&CPlayer::UpdateWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride,
	(PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride, (PlayerMethod)&CPlayer::TickWallride,
};
