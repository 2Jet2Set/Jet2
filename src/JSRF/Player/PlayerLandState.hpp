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

// What CPlayer::params points to as these handlers read it
// Layout: stand-in (a padded view cast over params for fields of the parameter block)
struct MoveParams {
	BYTE  pad_0x00[0xF0];
	float decelDivisor; // 0xF0, divisor of the speed kept as deceleration
	float reverseDecelDivisor_MAYBE; // 0xF4, divisor of the reverse and hit stops
};
#define MOVE(p) ((MoveParams *)(p)->params)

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
