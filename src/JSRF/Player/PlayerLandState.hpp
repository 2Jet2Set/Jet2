/* JSRF Decompilation: JSRF/Player/PlayerLandState.hpp
Declarations for the CPlayer methods 0x00090640-0x00092A79: the contact
classification (FindPriorityContact), the state handlers dispatched through the
tables below, and the landing/damage handlers.

The methods are declared in CPlayer (JSRF/Player/CPlayer.hpp).
*/

#ifndef PLAYERLANDSTATE_HPP
#define PLAYERLANDSTATE_HPP

#include "PlayerMethodsTwo.hpp"
#include "../Mission/CMission.hpp" // SomePerPlayerObjMember
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "PlayerMovement.hpp" // CPickupEffect

typedef void (CPlayer::*PlayerMethod)();
typedef int  (CPlayer::*PlayerContactMethod)(int animation, int hitSpeed);
typedef void (CPlayer::*PlayerAngleMethod)(int direction);

// Tables of CPlayer methods; the first two are indexed by the result of
// FindPriorityContact (contact kind) and MoveStep / MoveAirborne
extern PlayerContactMethod g_groundContactMethods[12];
extern PlayerContactMethod g_airContactMethods[12];
extern PlayerAngleMethod   g_groundTurnMethods[4];
extern PlayerAngleMethod   g_airTurnMethods[4];
extern PlayerMethod        g_groundTurn0Handlers[8];
extern PlayerMethod        g_groundTurn1Handlers[8];
extern PlayerMethod        g_groundTurn2Handlers[8];
extern PlayerMethod        g_groundTurn3Handlers[8];
extern PlayerMethod        g_airTurn0Handlers[8];
extern PlayerMethod        g_airTurn1Handlers[8];
extern PlayerMethod        g_airTurn2Handlers[8];
extern PlayerMethod        g_airTurn3Handlers[8];

// PlayerStats fields the landing and damage handlers read (the block is
// PlayerStats; CPlayer.hpp does not name them yet)
// Layout: stand-in (a padded view cast over PlayerStats for fields the stats struct should declare)
struct LandStats {
	BYTE  pad_0x00[0x40];
	int   damageC;     // 0x40, damage of DamageThrowsBall
	int   damageA;     // 0x44, damage of the harder landings
	int   damageB;     // 0x48, damage of the stage fall
	BYTE  pad_0x4C[0x6C - 0x4C];
	float fallLimit;   // 0x6C, largest fall speed (negated by ApplyFallStep)
	BYTE  pad_0x70[0x90 - 0x70];
	float landDistance; // 0x90
	UINT  landFrames;   // 0x94
};
#define LAND(p) ((LandStats *)(p)->stats)

// What CPlayer::params points to as these handlers read it
// Layout: stand-in (a padded view cast over params for fields of the parameter block)
struct MoveParams {
	BYTE  pad_0x00[0xF0];
	float decelDivisor; // 0xF0, divisor of the speed kept as deceleration
	float reverseDecelDivisor_MAYBE; // 0xF4, divisor of the reverse and hit stops
};
#define MOVE(p) ((MoveParams *)(p)->params)

// Air fields of CPlayer (0xAB8-0xAC0) with the types the code uses
// Layout: stand-in (a padded view cast over CPlayer to give its members other types)
struct PlayerLandView {
	BYTE  pad_0x00[0xAB8];
	float riseStep;    // 0xAB8
	float fallStep;    // 0xABC
	int   pitch;   // 0xAC0
};
#define LANDV(p) ((PlayerLandView *)(p))

// Two vectors of CPlayer (0x190 and 0x1A0; CPlayer declares them as ints)
// Layout: stand-in (a padded view cast over CPlayer to read int members as vectors)
struct PlayerVecView {
	BYTE      pad_0x00[0x190];
	D3DVECTOR from;    // 0x190
	BYTE      pad_0x19C[4];
	D3DVECTOR to;      // 0x1A0
};
#define VECV(p) ((PlayerVecView *)(p))

// Saved position and angles at 0x10DC (CPlayer declares them as ints)
// Layout: stand-in (a padded view cast over CPlayer to read int members as a vector and angles)
struct PlayerSavedView {
	BYTE      pad_0x00[0x10DC];
	D3DVECTOR saved;     // 0x10DC
	int       angles[3]; // 0x10E8
};
#define VEC10(p) ((PlayerSavedView *)(p))

// Kinds of contact (ColliderResult::type) FindPriorityContact looks for, in order
extern UINT g_contactTypeOrder[8];


// What CPlayer::params points to as ResetBoost and EnterDrop read it (more of
// MoveParams; kept apart so the earlier view stays as it is)
// Layout: stand-in (a second padded view cast over params beside MoveParams)
struct BoostMoveParams {
	BYTE  pad_0x00[0x80];
	float resetSpeed;  // 0x80, forward speed set by ResetBoost
	BYTE  pad_0x84[0xF0 - 0x84];
	float decelDivisor; // 0xF0
};
#define MOVE2(p) ((BoostMoveParams *)(p)->params)

// PlayerStats fields of the damage handlers
// Layout: stand-in (a padded view cast over PlayerStats for fields the stats struct should declare)
struct DamageStats {
	BYTE  pad_0x00[0x14];
	float dropTime;      // 0x14, drop time of EnterDrop
	float dropRate;      // 0x18, crawl drop rate
	float dropRateHeld;  // 0x1C, crawl drop rate with the button held
	BYTE  pad_0x20[0x2C - 0x20];
	int   damageMisc;     // 0x2C
	int   damageFence;    // 0x30
	int   damageFire;     // 0x34
	int   damageGun;      // 0x38
	int   damageExplosion; // 0x3C
};
#define DMG(p) ((DamageStats *)(p)->stats)

// The rest of the PlayerStats movement block that SteerCrawl reads (the block
// of PlayerMoveStats chosen by CPlayer::invincible)
// Layout: stand-in (a padded view cast over the move block for a field it should declare)
struct MoveStatsSide {
	BYTE  pad_0x00[0x8C];
	float sideRadius;  // 0x8C (PlayerStats 0x134), contact radius of the side probes
};
// Layout: stand-in (a padded view cast over the move block for fields it should declare)
struct SteerMoveStats {
	BYTE  pad_0x00[0x58];
	int   turnLimit_MAYBE; // 0x58, angle limit
	float crawlTurnBase_MAYBE; // 0x5C, crawl turn step base
	float crawlTurnRange_MAYBE; // 0x60, crawl turn step range
};
#define MOVEST(p) ((SteerMoveStats *)&(p)->stats->move[(p)->invincible])

// The state handler tables of DispatchDamage and its relatives: 42 tables of 12
// handlers, 0x20DC3C-0x20E41B, one per state, chosen by speed class, the table
// indexed by the argument. They are separate arrays: each starts 4 bytes off an
// 8-byte boundary, where an array of two or more of them would be aligned. Some
// are read for the result of the handler, so the type returns int.
typedef int (CPlayer::*PlayerIntMethod)();
extern PlayerIntMethod g_damageFastHardHandlers[12], g_damageFastMidHandlers[12], g_damageFastSoftHandlers[12], g_damageMidHardHandlers[12];
extern PlayerIntMethod g_damageMidMidHandlers[12], g_damageMidSoftHandlers[12], g_damageSlowHardHandlers[12], g_damageSlowMidHandlers[12];
extern PlayerIntMethod g_damageSlowSoftHandlers[12], g_contactFastHardHandlers[12], g_contactFastMidHandlers[12], g_contactFastSoftHandlers[12];
extern PlayerIntMethod g_contactMidHardHandlers[12], g_contactMidMidHandlers[12], g_contactMidSoftHandlers[12], g_contactSlowHardHandlers[12];
extern PlayerIntMethod g_contactSlowMidHandlers[12], g_contactSlowSoftHandlers[12], g_resultFastHardHandlers[12], g_resultFastSoftHandlers[12];
extern PlayerIntMethod g_resultNotFastHardHandlers[12], g_resultNotFastSoftHandlers[12], g_grindTimedHandlers[12], g_miscContactHandlers[12];
extern PlayerIntMethod g_damageMisc1Handlers[12], g_gunContactHandlers[12], g_airGunContactHandlers[12], g_explosionContactHandlers[12];
extern PlayerIntMethod g_damageExplosionHandlers[12], g_slowCopMidCopyHandlers_MAYBE[12], g_slowCopSoftHeadHandlers_MAYBE[12], g_slowCopMidHandlers[12];
extern PlayerIntMethod g_slowCopSoftHandlers[12], g_damageCopMidCopyHandlers_MAYBE[12], g_damageCopSoftHeadHandlers_MAYBE[12], g_damageCopMidHandlers[12];
extern PlayerIntMethod g_damageCopSoftHandlers[12], g_fenceContactHandlers[12], g_damageMisc2Handlers[12], g_groundTimedHandlers[12];
extern PlayerIntMethod g_airTimedHandlers[12], g_skateContactHandlersCopy_MAYBE[12];

// Signed difference of two 16-bit angles (cdecl)
int AngleDiff(int a, int b);

#endif
