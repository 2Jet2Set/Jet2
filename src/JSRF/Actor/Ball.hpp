/* JSRF Decompilation: JSRF/Actor/Ball.hpp
The class CBall (vtable 0x001CD0C0), an action that moves a ball-like
object under gravity and bounces it off the stage collision. Its code is the
object 0x000850C0-0x000862A5 (see the .cpp for the object edges).
*/

#ifndef BALL_HPP
#define BALL_HPP

#include "../Event/Action.hpp"
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Effect/CLensFlare.hpp" // Progress, CollisionQuery
#include <xtl.h>

// Movement parameters of CBall, selected by state (the default is
// g_ballParams; the others are g_ballRiseParams and g_ballHighLaunchParams).
struct BallParams {
	float speed;        // 0x00, initial horizontal speed
	float speedY;       // 0x04, initial vertical speed (state 1 scales it by the distance to the player)
	float gravity;      // 0x08, subtracted from the vertical speed each frame
	int   turnLimit;    // 0x0C, largest turn per frame while homing (angle)
	float bounceFactor; // 0x10, factor applied to the speed after a bounce
};

// Collision records read by Bounce (only the members it uses): the
// stage hit (flags at 0x24) and the object hit (flags at 0x48)
// Layout: stand-in (a padded view of the stage hit record beside SegmentStageHit)
struct StageHit {
	BYTE      pad_0x00[0x24];
	UINT      flags;      // 0x24, bit 0x200 tested
	BYTE      pad_0x28[4];
	D3DVECTOR point;      // 0x2C
	BYTE      pad_0x38[0x10];
	D3DVECTOR normal;     // 0x48
};
// Global object at 0x001EB938 that CBall notifies
#include "../Player/CCarriedBall.hpp"

struct CBall;
typedef void (CBall::*BallStateFunc)();

#include "CBall.hpp"

// Functions of the state tables: five entries each, indexed by state
extern BallStateFunc g_ballEnterStates[5];
extern BallStateFunc g_ballMoveStates[5];
extern BallStateFunc g_ballPlacedStates[5];
extern BallStateFunc g_ballResolveStates[5];

// Creates the object
void CreateBall(CActBase * parent, eACTID type);

#endif
