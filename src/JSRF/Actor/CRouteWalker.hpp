/* JSRF Decompilation: JSRF/Actor/CRouteWalker.hpp
Declarations for the object at 0x000CBCD0 (see CRouteWalker.cpp): the state
machine CRouteWalker (vtable 0x001CE320) that walks a mission object along
its route and over the ground, with its abstract base CMissionComponent_MAYBE (vtable
0x001CE304). Classes in later objects derive from CRouteWalker and call its
helpers.
*/

#ifndef CROUTEWALKER_HPP
#define CROUTEWALKER_HPP

#include "../Mission/MissionMachine.hpp" // MissionStateParams, CFlock, MissionPlayerState, CMissionGeometry
#include "../Mission/MissionObjectManager.hpp" // g_graphSearch, g_missionPlayer, g_missionGeometry
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry, vAddProd
#include "CFlock.hpp" // CFlock, CPathNode
#include "../Player/PlayerHelpers.hpp" // vDiff, vNorm, vAdd
#include "../Effect/CLensFlare.hpp" // CollisionQuery
#include "../../MUSASHI/MMatrix.hpp"

// What the movement states read of their parameters (a record of floats and
// counts; only the words that the functions of this object use are named)
struct RouteWalkerParams {
	int   waitFrames;   // 0x00, the number of frames of the state that waits
	float walkSpeed;   // 0x04, the speed to reach
	float chaseSpeed;   // 0x08
	float chainBoost_MAYBE;   // 0x0C
	float accelStep;   // 0x10, the step up
	float decelStep;   // 0x14, the step down
	float seeDistance;   // 0x18, the distance at which the player is seen
	float holdDistance_MAYBE;   // 0x1C
	float followDistance_MAYBE;   // 0x20
	float nearDistance_MAYBE;   // 0x24
	float arriveDistance_MAYBE;   // 0x28
	float arriveDistanceNear_MAYBE;   // 0x2C
	BYTE  pad_0x30[8];
	UINT  checkKey_MAYBE;   // 0x38
	float fallStep;   // 0x3C
	float maxFallSpeed;   // 0x40
	BYTE  curveWords_MAYBE[8];  // 0x44, the word at 0x48 is the step of the curve
	int   turnStep;   // 0x4C, the step of the turn
	BYTE  pad_0x50[4];
	int   idleFrames_MAYBE;   // 0x54
};

// The parameters of the walk of the flock (RouteWalkerParams and one more word)
// Layout: stand-in (a second declaration of RouteWalkerParams, cast to and from it)
struct FlockRouteParams {
	int   waitFrames;
	float walkSpeed;
	float chaseSpeed;
	float chainBoost_MAYBE;
	float accelStep;
	float decelStep;
	float seeDistance;
	float holdDistance_MAYBE;
	float followDistance_MAYBE;
	float nearDistance_MAYBE;
	float arriveDistance_MAYBE;
	float arriveDistanceNear_MAYBE;
	float unused_0x30;
	float unused_0x34;
	float checkKey_MAYBE;
	float fallStep;
	float maxFallSpeed;
	float unused_0x44;
	int   unused_0x48;
	int   turnStep;
	int   unused_0x50;
	int   idleFrames_MAYBE;
	int   unused_0x58;
};

// The parameters of the state machine of the flock (MissionStateParams
// without its last word); the word at 0x10 is set to the walk's 0x48 by the
// factory
// Layout: stand-in (a second declaration of MissionStateParams, cast to and from it)
struct FlockStateParams {
	int    frames;
	int    interval_MAYBE;
	int    limit_MAYBE;
	float  maxDistance_MAYBE;
	UINT * curveStep_MAYBE;
};

// What PlaceOnFloor reads of the contact below the object: the point and the
// normal of a stage contact (0x2C, 0x48) and of an object contact (0x50, 0x6C)
// Layout: stand-in (a padded view of SegmentStageHit)
struct FloorStageHit {
	BYTE      pad_0x00[0x2C];
	D3DVECTOR point;     // 0x2C
	BYTE      pad_0x38[0x48 - 0x38];
	D3DVECTOR normal;    // 0x48
};
// Layout: stand-in (a padded view of SegmentObjectHit)
struct FloorObjectHit {
	BYTE      pad_0x00[0x50];
	D3DVECTOR point;     // 0x50
	BYTE      pad_0x5C[0x6C - 0x5C];
	D3DVECTOR normal;    // 0x6C
};

// The folded body RetNull2Arg (0x00157F10, returns 0), called on the
// helper object of the stage
// Layout: stand-in (a made-up class whose method stands for a folded body, called on other objects through casts)
struct ReturnsNull_MAYBE {
	UINT RetNull2Arg(void * point, UINT key);
};

// The folded body methodReturnTrue (0x00033800, returns 1 and drops one
// argument), called on a mission object
// Layout: stand-in (a made-up class whose method stands for a folded body, called on other objects through casts)
struct ReturnsTrue_MAYBE {
	BOOL methodReturnTrue(UINT key);
};

// The abstract base: slot 0 is pure, 1 to 3 do nothing
struct CMissionComponent_MAYBE {
	CMissionComponent_MAYBE() {}
	virtual void Update() = 0;
	virtual void LateUpdate_MAYBE();
	virtual void Draw(unsigned phase) {}
	virtual void DrawEvent_MAYBE(unsigned phase);
	virtual ~CMissionComponent_MAYBE();                                       // scalar deleting destructor 0x000CC600
};

inline CMissionComponent_MAYBE::~CMissionComponent_MAYBE() {
}

// Layout: stand-in (the constructor 0x000CC620 comes out one pass late, as the first function to use a constructor
// the compiler writes does, and nothing it uses leaves code: an empty class between the base and the walk is the
// smallest thing that gives that; which class or member it really was is not known)
struct CRouteWalkerBase_MAYBE : CMissionComponent_MAYBE {
};

// A mission object's walk (0x108 bytes). The state functions are the virtual
// functions from slot 5; g_routeWalkerStates lists them by state number.
struct CRouteWalker : CRouteWalkerBase_MAYBE {
	CFlock *   owner;       // 0x04
	int              state;       // 0x08
	BYTE             pad_0x0C[4];
	int              counter;     // 0x10
	D3DVECTOR        position;    // 0x14
	D3DVECTOR        baseDirection_MAYBE;    // 0x20
	float            lightValue_MAYBE;    // 0x2C
	RouteWalkerParams * params;      // 0x30
	D3DVECTOR        direction;   // 0x34
	BYTE             pad_0x40[0x10];
	D3DVECTOR        heading;     // 0x50
	float            arriveLimit_MAYBE;    // 0x5C
	D3DVECTOR        spot;        // 0x60
	int              handle;      // 0x6C, the sound that RunCallback started, -1 for none
	CollisionQuery   floor;       // 0x70
	CollisionQuery   around;      // 0xB4
	D3DVECTOR        center;      // 0xF8
	float            radius;      // 0x104

	CRouteWalker();                                                // 0x000CC620
	virtual ~CRouteWalker();                                       // 0x000CC680, scalar deleting destructor 0x000CD030
	virtual void Update();                                       // 0x000CC6E0
	virtual void LateUpdate_MAYBE();                                       // 0x000CD050
	virtual void PlaceAtStart();                                       // 0x000CBCD0
	virtual void WaitForPath();                                       // 0x000CBD90
	virtual void LocateInGraph();                                       // 0x000CBE60
	virtual void SlowAndWait();                                       // 0x000CBF20
	virtual void PatrolRoute();                                       // 0x000CC910
	virtual void FollowToPoint();                                       // 0x000CD060
	virtual void ApproachTarget();                                       // 0x000CD140
	virtual void ChasePlayer();                                       // 0x000CD1A0
	virtual void EndChase();                                       // 0x000CBF90
	virtual void CheckKey_MAYBE();                                       // 0x000CBFC0
	virtual void WalkOnRoute();                                       // 0x000CCA40
	virtual void WaitIdle();                                       // 0x000CC020

	// Not virtual
	BOOL  WalkRoute();
	void  JoinChain();
	void  QueueCollisionQueries();
	void  PushAwayFromContacts();
	void  RaiseSpeedToLimit(float limit);
	BOOL  IsFacingPlayerDirection();
	float StepTowardTarget();
	void  AccelerateTowardTarget();
	void  PlaceOnFloor();
	void  stopSound();
};

typedef void (CRouteWalker::*RouteWalkerState)();
extern RouteWalkerState g_routeWalkerStates[16];


#endif
