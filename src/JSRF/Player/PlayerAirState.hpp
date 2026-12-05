/* JSRF Decompilation: JSRF/Player/PlayerAirState.hpp
Declarations for the CPlayer methods 0x00099AA0-0x0009B4C5: the state
handlers of the air movement (jump, hop, air trick, the fall) and the
handlers of the dialogue and respawn states.

*/

#ifndef PLAYERAIRSTATE_HPP
#define PLAYERAIRSTATE_HPP

#include "PlayerMethodsTwo.hpp"
#include "PlayerMovement.hpp" // CPickupEffect

#include "../../MUSASHI/CurveBase.hpp"

// Methods called through the tables of the player's states (by kind of
// contact, by item)
typedef void (CPlayer::*PlayerMethod)();
typedef int  (CPlayer::*PlayerContactMethod)(int first, int second);
typedef void (CPlayer::*PlayerAngleMethod)(int angle);

// What CPlayer::params points to as ResolveLanding and TurnToStick read it
// Layout: stand-in (a padded view cast over the int pointer CPlayer::params)
struct PlayerParams {
	BYTE  pad_0x00[0x60];
	int   turnStep;        // 0x60
	int   turnLimit;       // 0x64
	float turnScale;        // 0x68
	BYTE  pad_0x6C[0x88 - 0x6C];
	int   slopeLimit;        // 0x88
	BYTE  pad_0x8C[0x10C - 0x8C];
	float landingLoss_MAYBE;       // 0x10C
	float landingLossExtra_MAYBE;       // 0x110
};

// Tables beside the throw tables of the items (PlayerCombo)
extern UINT          g_jumpFlags[10];  // flags of jumpSub_MAYBE by kind of jump
extern PlayerContactMethod g_airborneContactMethods[12]; // by the first contact kind of FindPriorityContact
extern PlayerAngleMethod   g_airborneTurnMethods[4];  // by the result of MoveAirborne
extern PlayerMethod  g_airItemMethods[8];
extern PlayerMethod  g_airLandingMethods[8];
extern PlayerMethod  g_airGrindMethods[8];
extern PlayerMethod  g_airWallrideMethods[8];
extern float         g_airTrickSpeedFactor;      // factor of the speed when an air trick starts
extern int           g_dialogueAnimations[10];  // animations of the dialogue states by CPlayerInput::dialogueAnimation

// Random jump animations: five lists of {values, count}
struct ComboList {
	int * values;
	UINT  count;
};
extern ComboList g_comboLists[5];
extern UINT g_comboListCount;

#endif
