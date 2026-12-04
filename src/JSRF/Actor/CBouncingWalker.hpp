/* JSRF Decompilation: JSRF/Actor/CBouncingWalker.hpp
Declarations for the object at 0x000D62C0 (see CBouncingWalker.cpp): the sound
helper of the owner and the mission object CBouncingWalker (vtable 0x001CE5F0,
0x2E0 bytes) that walks a list of points and bounces off the stage, derived
from CPointWalker.
*/

#ifndef CBOUNCINGWALKER_HPP
#define CBOUNCINGWALKER_HPP

#include "CPointWalker.hpp" // CPointWalker, WalkPoint, SegmentHits, FindHitWithFlags
#include "CTrailWalker.hpp" // EnemyFile, vNormalized, NewAnimation, CPlayer, ColliderSphere
#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, g_missionPlayer
#include "../Mission/MissionObjectManager.hpp" // g_missionGeometry, MissionRecord
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../Hud/Timer.hpp" // MakeSegment, SegmentRecord
#include "../Stage/CPointRegistry.hpp" // DistanceToLine
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../Stage/CSysTagManager.hpp" // CEffectManager, g_lpTagManager
#include "../Player/Motion.hpp"

int __cdecl PlayKindSound(UINT id, D3DVECTOR * position);

// What the object reads of the file FileGet(eFILETYPE_ENEMY, 9, 0, 0) returns
struct BouncingWalkerFile {
	Progress * *  models;       // 0x00
	BYTE          pad_0x04[0x14];
	Motion * *     animations;   // 0x18
	BYTE          pad_0x1C[4];
	CollisionTreeNode * *      collisions;   // 0x20
};

// What the object reads of its parameters (0x30 bytes, g_bouncingParams); the base
// reads the first words as PointWalkParams
// Layout: stand-in (a second declaration of the point walker parameters, cast to and from PointWalkParams)
struct WalkerParams {
	float speedUpStep;   // 0x00, the step up of the speed
	float speedDownStep;   // 0x04, the step down
	float fallStep;   // 0x08, the fall of one frame
	float showDistance;   // 0x0C, the distance at which the model shows
	float fadeDistance;   // 0x10, the distance at which it fades
	float goneDistance;   // 0x14, the distance at which it is gone
	float reachDistance;   // 0x18, the distance at which a point is reached
	int   fastestTurn;   // 0x1C, the fastest turn
	float unused_0x20;   // 0x20
	int   turnStep;   // 0x24, the step of the turn
	float routeDistance;   // 0x28, the distance at which the object is near the route
	DWORD unused_0x2C;   // 0x2C
};

struct CBouncingWalker : CPointWalker {
	BYTE                    pad_0x78[0x30];
	float                   footFallSpeed[4];    // 0xA8
	BYTE                    pad_0xB8[0x10];
	int                     lastYaw_MAYBE;       // 0xC8
	BYTE                    pad_0xCC[4];
	D3DVECTOR4              position4;      // 0xD0, the model's place in view space
	int                     fade;           // 0xE0, how visible the model is (GetVisibility)
	// Layout: stand-in (a float declared as bytes and read through casts)
	BYTE                    lastSpeed_MAYBE[4];
	float                   fallStartY;       // 0xE8
	Progress * *            models;         // 0xEC
	Motion * *               animations;     // 0xF0
	Motion *                  pose;           // 0xF4
	// Layout: stand-in (a float frame declared as a DWORD and read through casts)
	DWORD                   walkFrame;       // 0xF8
	float                   speedBlend_MAYBE;       // 0xFC
	float                   turnBlend_MAYBE;      // 0x100
	ColliderSphere *        collider;       // 0x104
	ColliderSphere *        shape;          // 0x108
	ObjectCollisionNode *                  collision;      // 0x10C
	CollisionQuery          queries[4];     // 0x110
	ColliderSphereQuery     body;           // 0x220
	D3DVECTOR               bounds[8];      // 0x244
	ObjectCollisionEntry entry;         // 0x2A4
	int                     tag;            // 0x2AC
	float                   tagFraction;      // 0x2B0
	float                   tagFrame_MAYBE;      // 0x2B4
	int                     point;          // 0x2B8
	int                     handles[4];     // 0x2BC
	int                     handle;         // 0x2CC
	int                     sounds[4];      // 0x2D0

	CBouncingWalker(CFlock * owner);                         // 0x000D6350
	virtual ~CBouncingWalker();                                    // 0x000D6530, scalar deleting destructor 0x000D77B0
	virtual void Draw(unsigned phase);                    // 0x000D6640
	virtual void DrawEvent_MAYBE(unsigned phase);                    // 0x000D6830
	virtual void State0();                                    // 0x000D6980
	virtual void State1();                                    // 0x000D6A00
	virtual void State2();                                    // 0x000D7950
	virtual void Animate_MAYBE();                                    // 0x000D77D0
	virtual void Settle_MAYBE();                                    // 0x000D7880

	void State4();
	void State6();
	void State7();
	void State8();
	void State9();
	void QueueFootQueries();
	void SettleOnFloor();
	void WalkToPlayer();                                        // folded into the same method of CPaintWalker_MAYBE (0x000E90A0)
	BOOL IsOnRoute(BOOL updateIndex);                           // 0x000D7540
	void State3();                                        // a state of the table
	void UpdateAnimations();
};

// The factory: makes the object for a mission object and hands the object its
// sound callback
void __cdecl MakeWalker(CFlock * object, MissionRecord * record);

#endif
