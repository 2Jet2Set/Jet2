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

// Haptics for the 2026 Steam Controller, on top of the game's rumble. To tune: how strong (0 to 65535) and how long in
// milliseconds. Its rumble has a speed for each side, not a large and a small motor, so an effect plays on both. Steam
// is said to pass on rumble 20 times a second (Linux's hid-steam.c), so anything under 50 ms could be missed.
extern "C" void HostHaptic(int port, WORD strength, int ms);   // host/input.cpp
BOOL NetGhostIs(const CPlayer * player);   // Player/NetGhost.cpp
extern UINT someControllerMapping[8];

namespace {
struct Feel { WORD strength; int ms; };
const struct { UINT cue; Feel feel; } CUE_FEELS[] = {   // by the common effect they go with
	{ 9,  { 30000, 120 } },   // spray
	{ 10, { 40000, 60 } },    // grind trick
	{ 11, { 20000, 60 } },    // can picked up
	{ 14, { 35000, 60 } },    // landing
	{ 15, { 65535, 220 } },   // heavy landing
	{ 17, { 65535, 60 } },    // bump
};
const Feel TAG_FINISHED = { 40000, 150 }, TRICK_FAILED = { 50000, 250 }, SOUL = { 30000, 450 };
const Feel WALLRIDE_BEGUN = { 35000, 60 }, STAIR = { 28000, 60 };
const Feel GRINDING = { 16000, 100 }, WALLRIDING = { 13000, 100 }, BOOSTING = { 10000, 100 };   // asked for again on every tick
const UINT SURFACE_STAIRS = 0x10;   // of surfaceFlags: a ramp under a flight of stairs (see PlayerSkate.cpp)
const float STAIR_HEIGHT = 2.5f;    // of a step. 10 is a metre.
}

// Only for a player someone here is playing, with vibration on. As RumbleHit and CRumble.
static void Haptic(CPlayer * player, const Feel & feel) {
	if (NetGhostIs(player) || !g_SaveData.GetRumbleEnabled()) return;
	CPlayerInput * input = (CPlayerInput *)player->getParentAction();
	// -1 for none. The player's first tick can come before it is set, so check the whole range.
	if (input == NULL || (UINT)input->controller >= 8) return;
	UINT port = someControllerMapping[input->controller];
	HostHaptic((int)(port == 4 ? g_activeController_MAYBE : port), feel.strength, feel.ms);
}

// A graffiti soul collected. Its sound comes from the view that shows it, which knows no player.
void FeelSoul(CPlayer * player) { Haptic(player, SOUL); }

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
static void PlayOnce(CPlayer * player, UINT bank, UINT cue) {
	if (bank == player->commonSfxFileID)   // voices have the same cue numbers
		for (const auto & c : CUE_FEELS)
			if (c.cue == cue) Haptic(player, c.feel);
	FollowSound(player, playSound(bank, cue, &player->position));
	NetGhostSound(player, bank == player->playerSfxFileID ? 0x80 | cue : cue);
}

void FollowPlayerSounds(CPlayer * player) {
	// runs on every tick of a player, so the continuous haptics are asked for here
	if (player->movementState == MOVESTATE_GRIND) Haptic(player, GRINDING);
	else if (player->movementState == MOVESTATE_WALLRIDE) Haptic(player, WALLRIDING);
	else if (player->boostLoopSound >= 0) Haptic(player, BOOSTING);
	else if (player->movementState == MOVESTATE_SKATE && (player->surfaceFlags & SURFACE_STAIRS) && player->speedForwards != 0.0f) {
		// a tap for each step gone up or down on this tick
		float from = PlayerTickOf(player)->tickFrom.y;
		if (floor(player->position.y / STAIR_HEIGHT) != floor(from / STAIR_HEIGHT)) Haptic(player, STAIR);
	}
	for (FollowedSound & f : s_followed) {
		if (f.player != player) continue;
		if (IsSoundPlaying(f.handle)) SetSoundPosition3D(f.handle, &player->position);
		else f.player = NULL;
	}
}

// Address: 0x000A1CF0
void CPlayer::StopLoopSound() {
	if (this->loopSound >= 0) {
		if (IsSoundPlaying(this->loopSound)) {
			StopSound(this->loopSound);
			this->loopSound = -1;
		}
	}
}

// Address: 0x000A1D30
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

// Address: 0x000A1E20
// One of voice cues 1 to 3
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

// Address: 0x000A1E90
// One of voice cues 1 to 5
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
void CPlayer::playLongVoice3() {
	PlayOnce(this, this->playerSfxFileID, 6);
}

// Address: 0x000A1F50
// One of voice cues 4 to 6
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
void CPlayer::PlayShoutVoice_MAYBE() {
	PlayOnce(this, this->playerSfxFileID, 7);
}

// Address: 0x000A1FE0
void CPlayer::PlayAnimationVoice() {
	PlayOnce(this, this->playerSfxFileID, 8);
}

// Address: 0x000A2000
void CPlayer::PlaySelectVoice() {
	PlayOnce(this, this->playerSfxFileID, 9);
}

// Address: 0x000A2020
void CPlayer::PlayDefeatVoice() {
	PlayOnce(this, this->playerSfxFileID, 11);
}

// Address: 0x000A2040
void CPlayer::PlayThrowVoice() {
	PlayOnce(this, this->playerSfxFileID, 12);
}

// Address: 0x000A2060
void CPlayer::PlayReactionVoice0() {
	PlayOnce(this, this->playerSfxFileID, 14);
}

// Address: 0x000A2080
void CPlayer::PlayReactionVoice1() {
	PlayOnce(this, this->playerSfxFileID, 18);
}

// Address: 0x000A20A0
void CPlayer::PlayReactionVoice2() {
	if (playerRNG(100) < 0x32) {
		PlayOnce(this, this->playerSfxFileID, 0x13);
		return;
	}
	PlayOnce(this, this->playerSfxFileID, 0x14);
}

// Address: 0x000A20F0
void CPlayer::PlayReactionVoice3() {
	PlayOnce(this, this->playerSfxFileID, 21);
}

// Address: 0x000A2110
void CPlayer::PlayReactionVoice4() {
	PlayOnce(this, this->playerSfxFileID, 22);
}

// Address: 0x000A2130
void CPlayer::PlayPlayerCue(UINT cue) {
	PlayOnce(this, this->playerSfxFileID, cue);
}

// Address: 0x000A2150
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
int CPlayer::StartBoostLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 6, &this->position));
}

// Address: 0x000A21E0
int CPlayer::StartAnimationLoop() {
	return FollowSound(this, playSound(this->commonSfxFileID, 4, &this->position));
}

// Address: 0x000A2200
// Sound of a trick by the surface being ground (stageAttribute)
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
void CPlayer::PlaySlideSound_MAYBE() {
	PlayOnce(this, this->commonSfxFileID, 2);
}

// Address: 0x000A2310
void CPlayer::playSpraySound() {
	PlayOnce(this, this->commonSfxFileID, 9);
}

// Address: 0x000A2330
void CPlayer::PlayGrindTrick() {
	PlayOnce(this, this->commonSfxFileID, 10);
}

// Address: 0x000A2350
void CPlayer::PlayCanPickup() {
	PlayOnce(this, this->commonSfxFileID, 11);
}

// Address: 0x000A2370
void CPlayer::PlayLanding() {
	PlayOnce(this, this->commonSfxFileID, 14);
}

// Address: 0x000A2390
void CPlayer::PlayHeavyLanding() {
	PlayOnce(this, this->commonSfxFileID, 15);
}

// Address: 0x000A23B0
void CPlayer::PlayLockOn() {
	PlayOnce(this, this->commonSfxFileID, 16);
}

// Address: 0x000A23D0
void CPlayer::PlayBump() {
	PlayOnce(this, this->commonSfxFileID, 17);
}

// Address: 0x000A23F0
void CPlayer::PlayVsItemPickup() {
	PlayOnce(this, this->commonSfxFileID, 18);
}

// Address: 0x000A2410
void CPlayer::PlayInvisibleEnable() {
	PlayOnce(this, this->commonSfxFileID, 19);
}

// Address: 0x000A2430
void CPlayer::PlayInvincibleEnable() {
	PlayOnce(this, this->commonSfxFileID, 20);
}

// Address: 0x000A2450
void CPlayer::PlayStaminaPickup() {
	PlayOnce(this, this->commonSfxFileID, 22);
}

// Address: 0x000A2470
// not positional
void CPlayer::PlayFlagGet() {
	playSound(this->commonSfxFileID, 0x17, NULL);
}

// Address: 0x000A2490
void CPlayer::playDrownSound_MAYBE() {
	PlayOnce(this, this->commonSfxFileID, 29);
}

// Address: 0x000A24B0
// Sound file 8 is the shared effects file
void CPlayer::PlayTagFinished() {
	Haptic(this, TAG_FINISHED);
	FollowSound(this, playSound(eSFXFILE_SYS, 4, &this->position));
}

// Address: 0x000A24D0
void CPlayer::PlayTrickFail() {
	Haptic(this, TRICK_FAILED);
	FollowSound(this, playSound(eSFXFILE_SYS, 5, &this->position));
}

// Address: 0x000A24F0
extern void HostLog(const char * format, ...);
void CPlayer::wallride(int entryKind_MAYBE) {
	// log which wall is ridden: a rail of the stage or of an object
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
	Haptic(this, WALLRIDE_BEGUN);
	StopLoopSound();
	ShowWallridePopup();
	wallrideHandlplantScore();
	this->wallrideCount++;
	this->layersDisabled = 0;
	this->movementState = MOVESTATE_WALLRIDE;
}

// Address: 0x000A2590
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
void CPlayer::WallrideMoveResult0(int angle) {
	(this->*g_wallrideMoveResult0ByDirection[angle])();
}

// Address: 0x000A2620
void CPlayer::WallrideMoveResult1(int angle) {
	(this->*g_wallrideMoveResult1ByDirection[angle])();
}

// Address: 0x000A2630
void CPlayer::WallrideMoveResult2(int angle) {
	(this->*g_wallrideMoveResult2ByDirection[angle])();
}

// Address: 0x000A2640
void CPlayer::WallrideMoveResult3(int angle) {
	(this->*g_wallrideMoveResult3ByDirection[angle])();
}

// Address: 0x000A2650
int CPlayer::LandOnGround() {
	NextState(2);
	return 1;
}

// Address: 0x000A2660
int CPlayer::LeaveWallride() {
	jump_MAYBE(6);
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
	AddGroundStageQuery_MAYBE();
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



