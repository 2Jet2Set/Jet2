/* JSRF Decompilation: JSRF/Actor/CPointWalker.hpp
Declarations for the object at 0x000CD1E0 (see CPointWalker.cpp): the state
machine CPointWalker (vtable 0x001CE364) that walks a mission object along a
list of points, derived from the abstract base CMissionComponent_MAYBE.
*/

#ifndef CPOINTWALKER_HPP
#define CPOINTWALKER_HPP

#include "CRouteWalker.hpp" // CFlock, CMissionGeometry, vAddProd
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MMath.hpp"

float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
float __fastcall vDistSquared(D3DVECTOR * u, D3DVECTOR * v);

// A point of the list that the object walks (0x18 bytes)
struct WalkPoint {
	D3DVECTOR position;   // 0x00
	float     speed;   // 0x0C the speed at the point
	float     segmentLength;   // 0x10
	DWORD     heading;   // 0x14, 0x50 of the object is taken from the first
};

// The parameters of a walk (0x2C bytes), shared by the walkers that derive
// from CPointWalker
struct PointWalkParams {
	float accel;           // 0x00, the step up of the speed
	float decel;           // 0x04, the step down
	float fallStep;        // 0x08, the fall of one frame
	float showDistance;    // 0x0C, the distance at which the model shows
	float fadeDistance;    // 0x10, the distance at which it fades
	float goneDistance;    // 0x14, the distance at which it is gone
	float reachDistance;   // 0x18, the distance at which a point is reached
	int   maxTurn;         // 0x1C, the fastest turn
	float unused_0x20;     // 0x20
	int   turnStep;        // 0x24, the step of the turn
	float routeDistance;   // 0x28, the distance at which the object is near the route
};

struct CPointWalker;
typedef void (CPointWalker::*PointWalkerState)();

struct CPointWalker : CMissionComponent_MAYBE {
	CFlock *      owner;      // 0x04
	int                 state;      // 0x08
	BYTE                pad_0x0C[4];
	int                 counter;    // 0x10
	D3DVECTOR           position;   // 0x14
	D3DVECTOR           direction;  // 0x20
	float               light;   // 0x2C, light value
	PointWalkParams *     params;     // 0x30
	int                 step;       // 0x34
	int                 nearest;   // 0x38
	int                 index;      // 0x3C
	float               stepDistance;   // 0x40, the distance that the last step walked
	DWORD               soundHandle_MAYBE;   // 0x44
	DWORD               secondSoundHandle_MAYBE;   // 0x48
	BYTE                pad_0x4C[4];
	DWORD               heading;   // 0x50, the heading of the first point
	DWORD               nextHeading;   // 0x54, the heading of the point that is walked to
	BYTE                pad_0x58[0xC];
	int                 turnSpeed;   // 0x64
	DWORD               pointHeld;   // 0x68, the point sprite is held (released by the subclasses)
	UINT                count;      // 0x6C
	WalkPoint *     points;     // 0x70
	PointWalkerState * states;     // 0x74

	virtual void  Update();                                // 0x000CD1E0
	virtual void  LateUpdate_MAYBE();                                // 0x000CD200
	virtual void  State0();                                // 0x000CD210
	virtual void  State1();                                // 0x000CD800
	virtual void  State2();                                // 0x000CD850
	virtual void  Animate_MAYBE() = 0;
	virtual void  Settle_MAYBE() = 0;
	virtual float WalkTowardPoint();                                // 0x000CD440
	virtual float WalkTowardPointXZ();                                // 0x000CD4F0
	virtual BOOL  TurnTowardPoint(int * angles, float distance, float * direction);  // 0x000CD390

	CPointWalker();                                          // 0x000CD7D0
	virtual ~CPointWalker();                                 // empty, folded into 0x000E7EB0; scalar deleting destructor 0x000CD890

	void AdjustSpeed(float limit);
	void ChooseWalkDirection();
	BOOL FindHitWithFlags(SegmentHits * lists, void ** found, DWORD mask); // ignores this; callers load it into ecx
	void Nop0Arg() { }   // what the state tables hold for a state with nothing to do
};


#endif
