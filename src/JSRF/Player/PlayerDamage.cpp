/* JSRF Decompilation: JSRF/Player/PlayerDamage.cpp
A separate object: functions of PlayerHits call forward into it, and a function never lies below a callee of its own object.
*/

#include "PlayerHits.hpp"
#include "PlayerStateTables.hpp" // PlayerStateEntry
#include "../../MUSASHI/MMath.hpp"
#include "PlayerTick.hpp"

// reaction picks the voice of the hit, effectKind its effect (CAttachedEffect)
extern void HostLog(const char * format, ...);
BOOL NetGhostIs(const CPlayer * player);

// Address: 0x00092FF0
void CPlayer::DealDamage(UINT damage, int reaction, UINT effectKind, int dropsBall) {
	this->boostTimer = 0;
	if (this->invulnerableTimer <= 0) {
		if (dropsBall != 0) {
			dropBall();
		}
		switch (reaction) {
		case 0:
			PlayReactionVoice0();
			RumbleHit();
			break;
		case 1:
			PlayReactionVoice1();
			RumbleHit();
			break;
		case 2:
			PlayReactionVoice2();
			RumbleHit();
			break;
		case 3:
			PlayReactionVoice3();
			RumbleHit();
			break;
		case 4:
			PlayReactionVoice4();
			RumbleHit();
			PlayProfKDamageClip();
			break;
		}
		switch (effectKind) {
		case 1:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0xE, 0xB);
			break;
		case 2:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0xF, 0xB);
			break;
		case 3:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0x10, 0xB);
			break;
		case 4:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0x11, 0xB);
			break;
		case 5:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0x12, 0xB);
			break;
		case 6:
			new CAttachedEffect(this, (eACTID)-1, (eACTFLAG)0, 0x11, 0xB);
			break;
		}
		if (this->willPlayVictoryDance == 0 && this->team != this->contactTeam) {
			int staminaOrig = this->stamina;
			this->stamina = staminaOrig - damage;
			int staminaTired = this->stats->tiredStamina;
			if (staminaOrig > staminaTired && (int)(staminaOrig - damage) <= staminaTired) {
				PlayProfKLowStaminaClip();
			}
			if (this->stamina <= 0) {
				this->stamina = 0;
				this->dead = 1;
			} else {
				this->flashTimer = this->params->invulnerableTime;
			}
			if (!NetGhostIs(this)) HostLog("player: hit for %u at %.0f %.0f %.0f, %d health left", damage, this->position.x, this->position.y, this->position.z, (int)this->stamina);
		}
		this->invulnerableTimer = this->params->invulnerableTime;
	}
}

// Address: 0x00093240
void CPlayer::UpdateDrop() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		FollowTagStamina();
	}
	FindPriorityContact(&side, &hitSpeed);
	int angle = 0;
	MoveStep(&angle, NULL);
	ClearOverlayState();
	if (this->animationDone != 0) {
		this->invulnerableTimer = this->params->invulnerableTime;
		this->movementState = MOVESTATE_CRAWL;
		return;
	}
	this->dropFade = this->dropFade - 0.011111111f * g_playerStep;
	if (this->dropFade < 0.0f) {
		this->dropFade = 0.0f;
	}
	ApplyDeceleration();
}

// Address: 0x000932E0
// Steers the crawl: creeps at 0.23148148 and turns toward the stick while it is held. dropFrames counts down, faster
// on presses of button 0x10000, and the player gets up at zero.
void CPlayer::UpdateCrawl() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		FollowTagStamina();
	}
	FindPriorityContact(&side, &hitSpeed);
	int angle = 0;
	MoveStep(&angle, NULL);
	ClearOverlayState();
	if (StickMagnitude() > 0.5f && this->animationLocked == 0) {
		float step = (1.0f - FAbs(this->speedForwards) / this->stats->move[this->invincible].maxSkateSpeed) * this->stats->move[this->invincible].turnSpread + this->stats->move[this->invincible].turnBase;
		this->speedForwards = 0.23148148f;
		int turn = AngleDiff(StickAngle(), this->angles[1]);
		int size = turn < 0 ? -turn : turn;
		SmoothStick(turn, (float)size / this->stats->move[this->invincible].angleLimit);
		this->angles[1] = TurnAngle(this->angles[1], StickAngle(), PlayerWhole(&PlayerTickOf(this)->turnRest, step * 1820.0f));
		this->requestedAnimation = 0xA8;
	} else {
		this->speedForwards = 0.0f;
		this->requestedAnimation = 0xA7;
	}
	// the wait runs down by this tick's share of a frame, but a press gets its whole frame's bonus on its tick
	if (GetButtons() & 0x10000) {
		this->dropFrames -= this->stats->dropRateHeld * 60.0f - this->stats->dropRate * 60.0f * (1.0f - g_playerStep);
	} else {
		this->dropFrames -= this->stats->dropRate * 60.0f * g_playerStep;
	}
	if (this->dropFrames <= 0.0f) {
		this->speedForwards = 0.0f;
		this->requestedAnimation = 0xA9;
		this->movementState = MOVESTATE_RISE;
	}
}

// Address: 0x000934A0
void CPlayer::UpdateGroundHitFrame() {
	AddGroundStageQuery();
	SetupSphereQuery();
	PlaceBackTag();
}

// Address: 0x000934C0
void CPlayer::UpdateRise() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		FollowTagStamina();
	}
	FindPriorityContact(&side, &hitSpeed);
	int angle = 0;
	MoveStep(&angle, NULL);
	ClearOverlayState();
	if (this->animationDone != 0) {
		EnterSkate(1);
	}
}

// Address: 0x00093520
int CPlayer::ReverseRamHitFront
() {
	this->cameraMode = CAMMODE_DEFAULT;
	this->hitRecoverFrames = 0x78;
	this->skipRailSearch = 1;
	this->requestedAnimation = 0x91;
	this->speedForwards = this->speedForwards * -1.0f;
	this->animationLocked = 1;
	dropBall();
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00093590
int CPlayer::ReverseRamFlinchLeft
() {
	this->cameraMode = CAMMODE_DEFAULT;
	this->hitRecoverFrames = 0x78;
	this->speedForwards = this->speedForwards * -1.0f;
	this->skipRailSearch = 1;
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	dropBall();
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00093610
int CPlayer::ReverseRamFlinchRight
() {
	this->cameraMode = CAMMODE_DEFAULT;
	this->hitRecoverFrames = 0x78;
	this->speedForwards = this->speedForwards * -1.0f;
	this->skipRailSearch = 1;
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	dropBall();
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00093690
int CPlayer::ReverseLightContact
() {
	return ReverseLightHit();
}

// Address: 0x000936A0
int CPlayer::FlinchLeft
() {
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	return 0;
}

// Address: 0x000936E0
int CPlayer::FlinchRight
() {
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	return 0;
}

// Address: 0x00093720
int CPlayer::ShoutBump
() {
	BumpPlayer();
	PlayBump();
	PlayShoutVoice();
	this->animationLocked = 1;
	return 0;
}

// Address: 0x00093750
int CPlayer::PassBallKnockBackward
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return KnockBackward();
}

// Address: 0x00093790
int CPlayer::PassBallKnockForward
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return KnockForward();
}

// Address: 0x000937D0
int CPlayer::PassBallReverseHit
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return ReverseHitDamaged();
}

// Address: 0x00093810
int CPlayer::PassBallReverseLight
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return ReverseLightHit();
}

// Address: 0x00093850
int CPlayer::DropBallReverseHalfHeavy
() {
	dropBall();
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return ReverseHalfHeavyHit();
}

// Address: 0x00093880
int CPlayer::DropBallFlinchLeft
() {
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	dropBall();
	DealDamage(this->stats->damageRam, 0, 1, 1);
	return 0;
}

// Address: 0x000938D0
int CPlayer::DropBallFlinchRight
() {
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	dropBall();
	DealDamage(this->stats->damageRam, 0, 1, 1);
	return 0;
}

// Address: 0x00093920
int CPlayer::DealRamDamage
() {
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00093940
int CPlayer::RamReverseHeavy
() {
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return ReverseHeavyHit();
}

// Address: 0x00093970
int CPlayer::RamFlinchLeft
() {
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x000939C0
int CPlayer::RamFlinchRight
() {
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00093A10
int CPlayer::BumpRam
() {
	BumpPlayer();
	PlayBump();
	PlayShoutVoice();
	this->animationLocked = 1;
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00093A50
int CPlayer::PassBallReverseHeavy
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return ReverseHeavyHit();
}

// Address: 0x00093A90
int CPlayer::ReverseDropBall
() {
	this->speedForwards = -this->speedForwards;
	dropBall();
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return 0;
}

// Address: 0x00093AD0
int CPlayer::PassBallKnockBackwardInAir
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return KnockBackwardInAir();
}

// Address: 0x00093B10
int CPlayer::PassBallKnockForwardInAir
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return KnockForwardInAir();
}

// Address: 0x00093B50
int CPlayer::ReverseHitDamagedDrop
() {
	ReverseHitDamaged();
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return 1;
}

// Address: 0x00093B80
int CPlayer::ReverseLightDrop
() {
	ReverseLightHit();
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return 1;
}

// Address: 0x00093BB0
int CPlayer::HalfSpeedHitRear
() {
	this->requestedAnimation = 0xA3;
	this->speedForwards = this->speedForwards * 0.5f;
	this->animationLocked = 1;
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return 0;
}

// Address: 0x00093BF0
int CPlayer::HalfSpeedHitSide
() {
	this->requestedAnimation = 0xA4;
	this->speedForwards = this->speedForwards * 0.5f;
	this->animationLocked = 1;
	DealDamage(this->stats->damageRam, 0, 1, 1);
	return 0;
}

// Address: 0x00093C30
int CPlayer::StopHitAir
() {
	this->speedForwards = 0.0f;
	this->verticalSpeed = 0.0f;
	this->airFrames = 0;
	this->requestedAnimation = 0xA0;
	this->animationLocked = 1;
	this->airPhase = 2;
	DealDamage(this->stats->damageRam, 1, 1, 1);
	return 0;
}

// Address: 0x00093C80
int CPlayer::AirHitLeft
() {
	this->requestedAnimation = 0xA1;
	this->animationLocked = 1;
	DealDamage(this->stats->damageRam, 0, 1, 1);
	return 0;
}

// Address: 0x00093CB0
int CPlayer::AirHitRight
() {
	this->requestedAnimation = 0xA2;
	this->animationLocked = 1;
	DealDamage(this->stats->damageRam, 0, 1, 1);
	return 0;
}

// Address: 0x00093CE0
BOOL CPlayer::methodReturn0() {
	return 0;
}

// Address: 0x00093CF0
int CPlayer::TurnTiredKnockBackward
() {
	this->angles[1] = this->contactAngle;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	this->tiredTimer = 0xB4;
	return KnockBackward();
}

// Address: 0x00093D40
int CPlayer::TurnTiredKnockBackwardInAir
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	this->angles[1] = this->contactAngle;
	this->tiredTimer = 0xB4;
	return KnockBackwardInAir();
}

// Address: 0x00093D90
int CPlayer::GrindTiredKnockBackward
() {
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	this->tiredTimer = 0xB4;
	return KnockBackwardInAir();
}

// Address: 0x00093DE0
int CPlayer::GunHitRandomSide
() {
	UINT roll = playerRNG(100);
	this->speedForwards = this->speedForwards * 0.5f;
	this->requestedAnimation = roll < 0x32 ? 0xA4 : 0xA5;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093E40
int CPlayer::GunHitLeft
() {
	this->requestedAnimation = 0xA4;
	this->speedForwards = this->speedForwards * 0.5f;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093E80
int CPlayer::GunHitRight
() {
	this->requestedAnimation = 0xA5;
	this->speedForwards = this->speedForwards * 0.5f;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093EC0
int CPlayer::AirGunHitRandomSide
() {
	UINT roll = playerRNG(100);
	this->requestedAnimation = roll < 0x32 ? 0xA1 : 0xA2;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093F00
int CPlayer::AirGunHitLeft
() {
	this->requestedAnimation = 0xA1;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093F30
int CPlayer::AirGunHitRight
() {
	this->requestedAnimation = 0xA2;
	this->animationLocked = 1;
	DealDamage(this->stats->damageGun, 0, 5, 1);
	return 0;
}

// Address: 0x00093F60
int CPlayer::SlamContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageSlam, 2, 2, 1);
	this->angles[1] = this->contactAngle;
	PlayReactionVoice2();
	return (this->*g_slamContactHandlers[side])();
}

// Address: 0x00093FB0
int CPlayer::AirSlamContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageSlam, 2, 2, 1);
	this->angles[1] = this->contactAngle;
	return (this->*g_airMiscHandlers[side])();
}

// Address: 0x00094000
int CPlayer::ExplosionContact(int side, float hitSpeed) {
	HostLog("player: a blast hits this one (%s)", NetGhostIs(this) ? "a stand-in" : "this game's own");
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageExplosion, 2, 5, 1);
	this->angles[1] = this->contactAngle;
	return (this->*g_explosionContactHandlers[side])();
}

// Address: 0x00094050
int CPlayer::AirExplosionContact(int side, float hitSpeed) {
	HostLog("player: a blast hits this one (%s)", NetGhostIs(this) ? "a stand-in" : "this game's own");
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageExplosion, 2, 5, 1);
	this->angles[1] = this->contactAngle;
	return (this->*g_airExplosionHandlers[side])();
}

// Address: 0x000940A0
int CPlayer::GroundEnemyContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	if (this->speedForwards > 1.3888888f) {
		return 0;
	}
	if (CountHolders() != 0) {
		DealDamage(this->stats->damageHold, 1, 1, 1);
	} else {
		DealDamage(this->stats->damageRam, 1, 1, 1);
	}
	if (hitSpeed > 0.6944444f) {
		int result = (this->*g_groundEnemyMidHandlers[side])();
		this->invulnerableTimer = this->params->invulnerableTime;
		return result;
	}
	int result = (this->*g_groundEnemySoftHandlers[side])();
	this->invulnerableTimer = this->params->invulnerableTime;
	return result;
}

// A hit that doesn't stop the player costs a third of the forward speed
inline void CPlayer::LoseSpeed() {
	this->speedForwards = this->speedForwards * 0.6666667f;
}

// Address: 0x00094150
int CPlayer::AirEnemyContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	if (CountHolders() != 0) {
		DealDamage(this->stats->damageHold, 1, 1, 1);
	} else {
		DealDamage(this->stats->damageRam, 1, 1, 1);
	}
	if (this->speedForwards > 1.3888888f) {
		return 0;
	}
	if (hitSpeed > 0.23148148f) {
		int result = (this->*g_airEnemyMidHandlers[side])();
		this->invulnerableTimer = this->params->invulnerableTime;
		return result;
	}
	int result = (this->*g_airEnemySoftHandlers[side])();
	this->invulnerableTimer = this->params->invulnerableTime;
	return result;
}

// Address: 0x000941F0
int CPlayer::BarricadeContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageBarricade, 2, 4, 1);
	this->angles[1] = this->contactAngle;
	return (this->*g_barricadeContactHandlers[side])();
}

// Address: 0x00094240
int CPlayer::AirBarricadeContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageSlam, 2, 4, 1);
	this->angles[1] = this->contactAngle;
	return (this->*g_airBarricadeHandlers[side])();
}

// Address: 0x00094290
int CPlayer::FireContact(int side, float hitSpeed) {
	this->cameraMode = CAMMODE_DEFAULT;
	DealDamage(this->stats->damageFire, 4, 3, 1);
	this->burnTimer = 0xB4;
	SetLayerAnimation(0xEE, 0xB4);
	return 0;
}

// Address: 0x000942E0
int CPlayer::GroundRamPush
() {
	this->requestedAnimation = 0xA3;
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	this->animationLocked = 1;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00094340
int CPlayer::SlowRamFlinchLeft
() {
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	this->LoseSpeed();
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x000943B0
int CPlayer::SlowRamFlinchRight
() {
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	this->LoseSpeed();
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00094420
int CPlayer::AirRamPush
() {
	this->requestedAnimation = 0x94;
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	this->animationLocked = 1;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00094480
int CPlayer::RamPushFlinchLeft
() {
	PlayerStateEntry * a = GetStateEntry(0xA4);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00094500
int CPlayer::RamPushFlinchRight
() {
	PlayerStateEntry * a = GetStateEntry(0xA5);
	SetLayerAnimation(a->firstAnimation, (int)EntryAnimationFrames(a->firstAnimation));
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 0, 1, 0);
	return 0;
}

// Address: 0x00094580
int CPlayer::SlowRamHitFront
() {
	this->LoseSpeed();
	this->requestedAnimation = 0x91;
	this->animationLocked = 1;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x000945E0
int CPlayer::GrindRamPush
() {
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00094630
int CPlayer::LoseSpeedDamage
() {
	this->LoseSpeed();
	DealDamage(this->stats->damageRam, 1, 1, 0);
	return 0;
}

// Address: 0x00094660
int CPlayer::GroundTiredRamPush() {
	this->requestedAnimation = 0xA3;
	this->speedForwards = this->stats->move[0].flatSkateSpeed;
	this->ramTimer = 0x3C;
	this->tiredTimer = 0xB4;
	this->ramSpeed = this->speedForwards;
	this->angles[1] = this->contactAngle;
	this->animationLocked = 1;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	return 0;
}

// Address: 0x000946F0
int CPlayer::AirTiredRamPush() {
	this->requestedAnimation = 0x94;
	this->speedForwards = this->stats->move[0].flatSkateSpeed;
	this->ramTimer = 0x3C;
	this->tiredTimer = 0xB4;
	this->ramSpeed = this->speedForwards;
	this->angles[1] = this->contactAngle;
	this->animationLocked = 1;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	return 0;
}

// Address: 0x00094780
int CPlayer::GrindTiredRamPush() {
	this->speedForwards = this->params->speedLimit;
	this->ramTimer = 0x3C;
	this->ramSpeed = this->speedForwards;
	this->tiredTimer = 0xB4;
	PassBall(this->contactController, this->contactTeam);
	DealDamage(this->stats->damageRam, 1, 6, 0);
	return 0;
}
