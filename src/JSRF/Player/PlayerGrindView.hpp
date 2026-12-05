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

int __cdecl ATan(float a, float b);

#endif
