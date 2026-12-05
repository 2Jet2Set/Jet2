/* JSRF Decompilation: JSRF/Player/CarriedBall.hpp
Types of the object part 0x00014960-0x00014EC6: the class of the global at 0x001EB938 (vtable
0x001C4540, one slot, 0x5C bytes). It keeps the point and the player of a
carried object (the ball of ThrowBall) for the race and tag modes; the
players, the stage objects and the mission commands call it through the
members declared in PlayerHelpers.hpp, Ball.hpp and others.

The class is in CCarriedBall.hpp.
*/

#ifndef CARRIEDBALL_HPP
#define CARRIEDBALL_HPP

#include "CPlayer.hpp" // CPlayerInput, CPlayer
#include "../Mission/RacePathManager.hpp" // g_RacePathManager, CSysRacePathManagerMember
#include <xtl.h>

#include "../Actor/CBall.hpp"

// Creates the action with id 0x50
void CreateBall(CActBase * parent, eACTID type);

extern int g_ballThrowKinds_MAYBE[3]; // the kinds of throw ThrowBall passes to CBall::Throw

#include "CCarriedBall.hpp"


#endif
