/* JSRF Decompilation: JSRF/Player/PlayerGrindView.hpp
Declarations for the CPlayer methods 0x00097CB0-0x00099A4F: the state handler
that picks the movement of the ground state by contact and by angle, its
dispatchers, the change of the forward speed, the grind and the halfpipe air
and skating handlers.

The methods are declared in CPlayer (JSRF/Player/CPlayer.hpp).
*/

#ifndef PLAYERGRINDVIEW_HPP
#define PLAYERGRINDVIEW_HPP

#include "PlayerLandState.hpp" // PlayerMethod and the other method types
#include "../Stage/CSysTagManager.hpp" // CSysTagManager
#include "PlayerAirState.hpp" // ComboList, g_comboLists, AIR
#include "../Event/PlayerCameraModes.hpp" // TurnAngle, fmin
#include "../../MUSASHI/MMath.hpp"

// Tables of CPlayer methods of UpdateGrindState: by the first kind of contact of
// FindPriorityContact, by the result of AdvanceGrind (the dispatchers DispatchGrind0
// to DispatchGrind3), and the four tables those dispatchers read
extern PlayerContactMethod g_grindContactMethods[12];
extern PlayerAngleMethod   g_grindTurnMethods[4];
extern PlayerMethod        g_grindFallOffMethods[8];
extern PlayerMethod        g_grindLandMethods[8];
extern PlayerMethod        g_grindRunMethods[8];
extern PlayerMethod        g_grindWallrideMethods[8];

// The same for the halfpipe air state handler UpdateHalfpipeAirState (the
// dispatchers DispatchHalfpipeAir0 to DispatchHalfpipeAir3)
extern PlayerContactMethod g_halfpipeAirContactMethods[12];
extern PlayerAngleMethod   g_halfpipeTurnMethods[4];
extern PlayerMethod        g_halfpipeItemMethods[8];
extern PlayerMethod        g_halfpipeLandingMethods[8];
extern PlayerMethod        g_halfpipeGrindMethods[8];
extern PlayerMethod        g_halfpipeWallrideMethods_MAYBE[8];

// What CPlayer::params points to as ChangeSpeed reads it (the limits and
// steps of the forward speed; CPlayer declares the pointer as int *)
// Layout: stand-in (a padded view cast over the int pointer CPlayer::params)
struct SpeedParams {
	BYTE  pad_0x00[0x80];
	float speedLimit; // 0x80, speed limit
	float downSpeedLimit; // 0x84, speed limit on the downhill side (contact below -slopeLimit)
	int   slopeLimit; // 0x88
	float brakeStep; // 0x8C
	float slowSpeed; // 0x90
	float slowStep; // 0x94
	int   downFullSlope; // 0x98
	float downAccel; // 0x9C
	int   upFullSlope; // 0xA0
	float upBrake; // 0xA4
	BYTE  pad_0xA8[4];
	int   turnBrakeAngle; // 0xAC
	float turnBrakeStep; // 0xB0
	BYTE  pad_0xB4[0x10C - 0xB4];
	float railSpeedBase; // 0x10C
	float boostRailSpeedScale; // 0x110
	float boostRailSpeedBase; // 0x114
	float railSpeedScale; // 0x118
};
#define SPEEDP(p) ((SpeedParams *)(p)->params)

// What CPlayer::stats points to as CPlayer::grind reads it (the factor of the
// speed at the start of a grind or wallride)
// Layout: stand-in (a padded view cast over PlayerStats)
struct GrindStatsView {
	BYTE  pad_0x00[0x64];
	float grindWallrideStartSpeedMultiplier; // 0x64
};
#define GRINDSTATS(p) ((GrindStatsView *)(p)->stats)

// CPlayer members of the grind (0xB3C-0x1158) with the types the code uses;
// CPlayer declares them with other types. Reached through the player's
// address so that the code is unchanged.
// Layout: stand-in (a padded view cast over CPlayer for fields CPlayer declares with other types)
struct PlayerGrindView {
	BYTE  pad_0x00[0xB3C];
	int   trickWindowOpen_MAYBE;       // 0xB3C
	UINT  grindComboTimer; // 0xB40
	UINT  trickWindowStart;       // 0xB44, first frame of the trick window
	UINT  trickWindowEnd;       // 0xB48, last frame of the trick window
	UINT  trickWindowTimeout;       // 0xB4C
	UINT  trickBoostFrames;       // 0xB50
	float trickBoostStep;       // 0xB54
	BYTE  pad_0xB58[0xB90 - 0xB58];
	float contactRatio;       // 0xB90
	BYTE  pad_0xB94[0xBAC - 0xB94];
	int   pipeBackHeading;       // 0xBAC
	int   pipeTurnSide_MAYBE;       // 0xBB0
	float railSpeed_MAYBE;       // 0xBB4
	float railBaseSpeed_MAYBE;       // 0xBB8
	UINT  unused_0xBBC;       // 0xBBC
	BYTE  pad_0xBC0[0x1158 - 0xBC0];
	int   handplantHeading_MAYBE;      // 0x1158
};
#define GRIND(p) ((PlayerGrindView *)(p))

// The air combo and halfpipe fields of CPlayer (0xA68-0x1164) with the types
// the code uses; CPlayer declares them with other types. The combo list
// (0xA68) points into g_comboLists.
// Layout: stand-in (a padded view cast over CPlayer for fields CPlayer declares with other types)
struct PlayerHalfpipeView {
	BYTE  pad_0x00[0x178];
	D3DVECTOR bodyPoint5;   // 0x178
	D3DVECTOR bodyPoint6;   // 0x184
	D3DVECTOR triangleMoveX;   // 0x190
	BYTE  pad_0x19C[4];
	D3DVECTOR triangleOffset;   // 0x1A0
	BYTE  pad_0x1AC[0xA68 - 0x1AC];
	ComboList * comboList; // 0xA68, the buttons of the scripted trick
	UINT  comboIndex;      // 0xA6C
	BYTE  pad_0xA70[0xB90 - 0xA70];
	float contactRatio;       // 0xB90
	int   handplantHeld;       // 0xB94
	int   halfpipeSkating_MAYBE;       // 0xB98
	int   handplantPhase;       // 0xB9C
	int   handplantFrames;       // 0xBA0
	UINT  handplantAngleY;       // 0xBA4
	int   lastAngleFromUp;       // 0xBA8
	int   pipeBackHeading;       // 0xBAC
	int   pipeTurnSide_MAYBE;       // 0xBB0, 1 or 2
	int   railSpeed_MAYBE;       // 0xBB4, a copy of the forward speed
	float railBaseSpeed_MAYBE;       // 0xBB8
	int   halfpipeFrame_MAYBE;       // 0xBBC
	float halfpipeMinSpeed_MAYBE;       // 0xBC0
	D3DVECTOR halfpipeTurn_MAYBE;   // 0xBC4
	int   wallHeading;       // 0xBD0
	float airTurnBlend;       // 0xBD4
	float wallQueryOn;       // 0xBD8
	BYTE  pad_0xBDC[0xE94 - 0xBDC];
	float groundNormalX;       // 0xE94
	BYTE  pad_0xE98[4];
	float groundNormalZ;       // 0xE9C
	BYTE  pad_0xEA0[0x10AC - 0xEA0];
	float maxAirSpeed;      // 0x10AC
	BYTE  pad_0x10B0[0x1120 - 0x10B0];
	int   slopeAngle;      // 0x1120
	BYTE  pad_0x1124[4];
	int   downHeading;      // 0x1128
	BYTE  pad_0x112C[0x1160 - 0x112C];
	int   airStartAngle;      // 0x1160
	int   airTargetAngle;      // 0x1164
};
// PlayerStats displaced by invincible * 0x98 as HalfpipeAirTricks reads it (the
// scale and offset of the turn per speed; with and without the boost)
// Layout: stand-in (a padded view over PlayerStats placed by a bare 0x98 stride)
struct PipeTurnView {
	BYTE  pad_0x00[0xAC];
	float boostSpeed;      // 0xAC
	BYTE  pad_0xB0[0xB8 - 0xB0];
	float maxSkateSpeed;   // 0xB8
	BYTE  pad_0xBC[0x114 - 0xBC];
	float pipeTurnBase;       // 0x114
	float pipeTurnSpread;       // 0x118
	float pipeBoostTurnBase;       // 0x11C
	float pipeBoostTurnSpread;       // 0x120
};
#define PIPETURN(p) ((PipeTurnView *)((BYTE *)(p)->stats + (p)->invincible * 0x98))

#define HALFPIPE(p) ((PlayerHalfpipeView *)(p))

// PlayerStats as halfpipeAir reads it (the speed at which an air trick starts)
// Layout: stand-in (a padded view cast over PlayerStats)
struct PipeStatsView {
	BYTE  pad_0x00[0x5C];
	float jumpDistance;        // 0x5C
	UINT  jumpFrames;        // 0x60
	BYTE  pad_0x64[0x78 - 0x64];
	float riseShare;        // 0x78
	BYTE  pad_0x7C[0x98 - 0x7C];
	float airTrickSpeed;        // 0x98
};

// PlayerStats displaced by invincible * 0x98 as the halfpipe skating code reads
// it (the turn thresholds by the angle of the pipe)
// Layout: stand-in (a padded view over PlayerStats placed by a bare 0x98 stride)
struct PipeRowView {
	BYTE  pad_0x00[0xD8];
	int   steerAngle;        // 0xD8, angle beyond which the player turns
	float steerMinSpeed;        // 0xDC
	int   steerRate;        // 0xE0
	BYTE  pad_0xE4[4];
	int   sharpAngle;        // 0xE8, angle beyond which the turn is sharp
	float sharpMinSpeed;        // 0xEC
	int   sharpTurnRate;        // 0xF0
};
#define PIPEROW(p) ((PipeRowView *)((BYTE *)(p)->stats + (p)->invincible * 0x98))

int __cdecl ATan(float a, float b);

#endif
