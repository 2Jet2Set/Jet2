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

// Air movement fields of CPlayer (0xA98-0xAE8) with the types the code uses;
// CPlayer declares them with other types. Reached through the player's
// address so that the code is unchanged.
// Layout: stand-in (a padded view cast over CPlayer for fields CPlayer declares with other types)
struct PlayerAirView {
	BYTE  pad_0x00[0xA98];
	float airTop;          // 0xA98, highest y since the jump
	int   jumpHeld;       // 0xA9C, the jump button is held
	int   airPhase;        // 0xAA0, 0 rising, 1 and 2 falling
	int   airState;        // 0xAA4, 0 start, 1..4 fall stages, by drop height
	float airStartY;       // 0xAA8, y when the stage began
	int   airFrames;       // 0xAAC
	int   airAnim;         // 0xAB0, animation of the jump
	float railSearchY_MAYBE;       // 0xAB4
	float riseStep;        // 0xAB8, speed gained each frame while rising
	float fallStep;        // 0xABC, speed lost each frame while falling
	int   pitch;       // 0xAC0
	int   airTrickFlag_MAYBE;       // 0xAC4
	int   trickIndex;       // 0xAC8
	int   airTrickCount_MAYBE;       // 0xACC
	int   airTrickQueued_MAYBE;       // 0xAD0
	UINT  riseFrames;      // 0xAD4, frames in the phase
	UINT  phaseFrame;      // 0xAD8, frame within the phase
	int   consecutiveAirTricks_MAYBE; // 0xADC, an air trick may be started
	UINT  airComboTimer;   // 0xAE0
	UINT  minAirComboTime_MAYBE;   // 0xAE4, first frame in which the trick may be started
	UINT  maxAirComboTime_MAYBE;    // 0xAE8, last frame
};
#define AIR(p) ((PlayerAirView *)(p))

// One of the two movement parameter blocks of PlayerStats (0x98 bytes at
// 0xA8 and 0x140; CPlayer::invincible selects it) as the air code reads it
// Layout: stand-in (a padded view over part of PlayerStats)
struct AirMoveStats {
	float trickJumpThresh; // 0x00, speed above which a jump may be an air trick
	BYTE  pad_0x04[0x7C - 0x04];
	int   turnDeadZone;        // 0x7C, angle limit
	int   cornering;       // 0x80, turn per frame
	int   brakeAngle;        // 0x84, angle beyond which the player brakes
	BYTE  pad_0x88[0x98 - 0x88];
};

// PlayerStats as the air code reads it
// Layout: stand-in (a padded view cast over PlayerStats)
struct AirStats {
	BYTE  pad_0x00[0x5C];
	float jumpDistance;        // 0x5C, distance of the jump
	UINT  jumpFrames;        // 0x60
	BYTE  pad_0x64[0x78 - 0x64];
	float riseShare;        // 0x78
	int   minRiseFrames;        // 0x7C, frames before the rise may stop
	float maxFallSpeed;        // 0x80, largest fall speed
	float airAccel;        // 0x84, speed gained in the air
	float airBrake;        // 0x88, speed lost in the air
	int   airCutFrames_MAYBE;        // 0x8C
	BYTE  pad_0x90[0xA8 - 0x90];
	AirMoveStats move[2]; // 0xA8
};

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
