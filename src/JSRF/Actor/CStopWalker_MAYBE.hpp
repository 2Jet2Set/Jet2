/* JSRF Decompilation: JSRF/Actor/CStopWalker_MAYBE.hpp
Declarations for the object at 0x000D7CF0 (see CStopWalker_MAYBE.cpp): the state
machine CStopWalker_MAYBE (vtable 0x001CE63C, 0x1D0 bytes) of a mission object that
follows a list of points, derived from the abstract base CMissionComponent_MAYBE.
*/

#ifndef CSTOPWALKER_MAYBE_HPP
#define CSTOPWALKER_MAYBE_HPP

#include "CRouteWalker.hpp" // CMissionComponent_MAYBE, CFlock, CollisionQuery
#include "CPathEnemy.hpp" // EnemyModel, AnimationTable, PoseTreeAtTime, AddManagerPoint
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Effect/CTrailEffect.hpp" // CTrailEffect
#include "../Stage/CSysTagManager.hpp" // TagData, CEffectManager
#include "../Stage/CPointRegistry.hpp" // DistanceXZ
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

// The action CTrailEffect that MakeTrailAction makes is declared in CTrailEffect.hpp
int __cdecl MakeTrailAction(D3DVECTOR * a, D3DVECTOR * b);

// A contact of the collider (the list that the query leaves in its results)
// Layout: stand-in (a padded view of the collider result, cast to and from ColliderResult)
struct ColliderContact {
	UINT                  kind;      // 0x00, 0 for the contacts that push the owner
	BYTE                  pad_0x04[0x24];
	float                 depth;     // 0x28
	D3DVECTOR             normal;    // 0x2C
	ColliderContact * next;      // 0x38
};

// A point of the list that the machine follows (0x18 bytes)
struct RoutePoint {
	D3DVECTOR   position; // 0x00
	float       length;   // 0x0C, the distance to the next point
	UINT        frames;   // 0x10, how long the stop at the point lasts
	D3DVECTOR * route;    // 0x14, the places of the stop
};

// What the machine reads of the file FileGet(eFILETYPE_ENEMY, 10, 0, 0) returns
struct RouteFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	AnimationTable *         animations;   // 0x18
};

struct CStopWalker_MAYBE;
typedef void (CStopWalker_MAYBE::*RouteState)();

struct CStopWalker_MAYBE : CMissionComponent_MAYBE {
	CFlock *      owner;       // 0x04
	int                 state;       // 0x08
	BYTE                pad_0x0C[4];
	int                 counter;     // 0x10
	D3DVECTOR           position;    // 0x14
	BYTE                pad_0x20[0x0C];
	float               light;       // 0x2C, from LightStack::LightValue
	D3DVECTOR           lastOwnerPosition;    // 0x30, the position of the owner
	UINT                count;       // 0x3C, the points
	RoutePoint * points;      // 0x40
	UINT                nearest;     // 0x44
	int                 current;     // 0x48
	int                 step;        // 0x4C
	UINT                frame;       // 0x50
	int                 turn;
	D3DVECTOR           direction;   // 0x58
	int                 angle;       // 0x64
	D3DVECTOR           groundNormal;    // 0x68, the normal of the ground
	D3DVECTOR4          vertex;      // 0x74
	int                 pickupSpawned;    // 0x84
	int                 fade;        // 0x88, how visible the model is (GetVisibility)
	UINT                frames;      // 0x8C
	float               fadeAlpha;    // 0x90
	float               fadeLevel;    // 0x94
	int                 trailAction;    // 0x98, -1 for none
	int                 effectHandle;    // 0x9C
	int                 trailOn;    // 0xA0
	EnemyModel * * models;    // 0xA4
	EnemyModel * overlay;     // 0xA8, NULL for none
	int                 index;       // 0xAC, the model that the file's animations use
	AnimationTable *      file;        // 0xB0
	Motion *             animation;   // 0xB4
	Motion *              blend;       // 0xB8, a second animation or pose to blend with, NULL for none
	Motion *             overlay1;    // 0xBC, NULL for none
	Motion *              pose1;       // 0xC0
	Motion *              pose2;       // 0xC4
	void *              pose3;       // 0xC8
	float               frame_animation; // 0xCC
	float               frame_blend; // 0xD0
	float               weight_overlay1;// 0xD4
	float               weight_blend; // 0xD8
	float               blendLeft;    // 0xDC
	int                 animationState;    // 0xE0
	int                 lastAnimationState;    // 0xE4
	int                 animationPhase;    // 0xE8
	Motion *             overlay2;    // 0xEC, NULL for none
	float               weight_overlay2; // 0xF0
	float               frame_walk;  // 0xF4
	float               walkBlend;    // 0xF8
	CollisionQuery      floor;       // 0xFC
	CollisionQuery      around;      // 0x140
	ColliderSphereQuery sphereQuery; // 0x184, the collider is at 0x18C
	BYTE                pad_0x1A8[0x0C];
	float               sphereRadius_MAYBE;   // 0x1B4
	int                 tag;         // 0x1B8, -1 for none
	// Layout: stand-in (float members declared as DWORDs and handed on through float pointer casts)
	DWORD               tagGlowFrom_MAYBE;   // 0x1BC
	DWORD               tagGlowTo_MAYBE;   // 0x1C0
	int                 point;       // 0x1C4
	int                 pointHeld;   // 0x1C8
	int                 handle;      // 0x1CC, the sound that RunCallback started, -1 for none

	CStopWalker_MAYBE(CFlock * owner);                  // 0x000D8A40
	virtual ~CStopWalker_MAYBE();                             // 0x000D8CA0, scalar deleting destructor 0x000D9410
	virtual void Update();                             // 0x000D8D80
	virtual void LateUpdate_MAYBE();                             // 0x000D8E90
	virtual void Draw(unsigned phase);             // 0x000D7EC0
	virtual void DrawEvent_MAYBE(unsigned phase);             // 0x000D8130

	// States, by number in g_routeStates
	void State0();
	void State1();
	void State2();
	void State3();
	void State4();
	void State5();
	void State6();
	void State7();
	void State8();
	void State9();
	void State10();
	void State11();

	// Not virtual
	void ChooseNextPoint();
	BOOL TurnToPoint();
	BOOL WalkToPoint();
	void QueueQueries();
	void DropToGround();
	void LocateMeshPoint(D3DVECTOR * out1, D3DVECTOR * out2);
	void PushOutOfContact();
	void UpdateAnimation();
	void UpdateWalk();

	// Animation states, by number in g_routeAnimationStates
	void SetTurnOverlay();
	void AnimState0();
	void AnimState1();
	void AnimState2();
	void AnimState3();
	void AnimState4();
	void AnimState5();
	void AnimState6();
	void AnimState7();
	void AnimState8();
	void AnimState9();
	void AnimState10();
	void AnimState11();
	void AnimState12();
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayEventSound(int event, D3DVECTOR * soundPosition);

// Makes the machine of a mission object
void __cdecl MakeAnimMachine(CFlock * owner, MissionRecord * record);

#endif
