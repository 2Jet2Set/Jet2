/* JSRF Decompilation: JSRF/Actor/CThrowingWalker.hpp
Declarations for the object at 0x000DB840 (see CThrowingWalker.cpp): the state
machine CThrowingWalker (vtable 0x001CE780, 0x15C bytes) of a mission object that
walks a list of points and turns toward the player, derived from CPointWalker.
*/

#ifndef CTHROWINGWALKER_HPP
#define CTHROWINGWALKER_HPP

#include "CPointWalker.hpp" // CPointWalker, WalkPoint, PointWalkParams, max, vDist
#include "CPathEnemy.hpp" // EnemyModel, AnimationTable, PoseTreeAtTime, AddManagerPoint
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Stage/CSysTagManager.hpp" // TagData, CEffectManager
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../Stage/CFallingStageObjects.hpp" // ObjectCollisionEntry
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);
void __cdecl SpawnThrownShot(D3DVECTOR * position, D3DVECTOR * normal, int id);

// What the machine reads of the file FileGet(eFILETYPE_ENEMY, 7, 0, 0) returns
struct ThrowingWalkerFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	AnimationTable *         animations;   // 0x18
	BYTE                   pad_0x1C[4];
	CollisionTreeNode * *               collisions;   // 0x20
};

// What the machine reads of its parameters (0x2C bytes, g_shotParams); the
// base reads the first words as PointWalkParams
// Layout: stand-in (a second declaration of PointWalkParams, cast from the base's pointer)
struct ThrowingWalkerParams {
	float speedUpStep;   // 0x00, the step up of the speed
	float speedDownStep;   // 0x04, the step down
	float unused_0x08;   // 0x08
	float showDistance;   // 0x0C, the distance at which the model shows
	float fadeDistance;   // 0x10, the distance at which it fades
	float goneDistance;   // 0x14, the distance at which it is gone
	float reachDistance;   // 0x18, the distance at which a point is reached
	int   fastestTurn;   // 0x1C, the fastest turn
	float unused_0x20;   // 0x20
	int   turnStep;   // 0x24, the step of the turn
	float unused_0x28;   // 0x28
};

// The timings and the range of the attack (0x24 bytes, g_shotRecord)
struct ThrowingWalkerRecord {
	int   rearmFrames_MAYBE;   // 0x00, frames of the countdown once the player is out of range
	int   unused_0x04;
	float attackRange;   // 0x08, how near the player has to be
	int   unused_0x0C;
	int   throwFrames_MAYBE;   // 0x10, frames between the throws
	int   unused_0x14;
	int   unused_0x18;
	int   unused_0x1C;
	int   unused_0x20;
};

// The object collision as the machine reads it
// Layout: stand-in (a padded view of the object collision node, cast over it)
struct ThrowingWalkerCollision {
	BYTE pad_0x00[0x0C];
	int  kind_MAYBE;   // 0x0C, 0x2C for the one that matters
	BYTE pad_0x10[0x4C];
	UINT count;      // 0x5C
};

struct CThrowingWalker;
typedef void (CThrowingWalker::*ThrowingWalkerState)();

struct CThrowingWalker : CPointWalker {
	BYTE                     pad_0x78[0x10];
	int                      fade;          // 0x88, how visible the model is (GetVisibility)
	ThrowingWalkerRecord *     record;        // 0x8C
	BYTE                     pad_0x90[8];
	int                      mode;          // 0x98, indexes the table from entry 8
	D3DVECTOR4               vertex;        // 0x9C, the model's place in view space
	int                      countdown;      // 0xAC, a countdown
	UINT                     table;         // 0xB0, the next of four places
	EnemyModel * *    models;        // 0xB4
	ColliderSphere *         collider;      // 0xB8
	ColliderSphere *         shape;         // 0xBC
	ObjectCollisionNode *                   collision;     // 0xC0
	CollisionQuery           floor;         // 0xC4
	ColliderSphereQuery      sphereQuery;   // 0x108
	ObjectCollisionEntry objectCollision; // 0x12C
	int                      tag;           // 0x134
	float                    tagFraction;     // 0x138
	float                    tagFrame_MAYBE;     // 0x13C
	int                      point;         // 0x140
	int                      effectsA[2];   // 0x144
	int                      effectsB[2];   // 0x14C
	int                      handleA;       // 0x154
	int                      handleB;       // 0x158

	CThrowingWalker(CFlock * owner);                  // 0x000DB8F0
	virtual ~CThrowingWalker();                             // 0x000DBA90, scalar deleting destructor 0x000DC470
	virtual void Draw(unsigned phase);             // 0x000DBBA0
	virtual void DrawEvent_MAYBE(unsigned phase);             // 0x000DBD80
	virtual void State0();                             // 0x000DBF00
	virtual void State1() {}                           // inline, folded into 0x00011C90
	virtual void State2();                             // 0x000DBF40
	virtual void Animate_MAYBE();                             // 0x000DC490
	virtual void Settle_MAYBE();                             // 0x000DC750
	virtual BOOL TurnTowardPoint(int * angles, float distance, float * direction);  // 0x000DC290

	// States, by number in g_shotStates (the first three are in the base object)
	void State3();
	void State4();
	void State5();
	void State6();
	void State7();
	void State9();
	void State10();
	void State11();

	// Not virtual
	void State8() {}                               // the empty state 8, folded into 0x00011C90
	void UpdateCollision();
	BOOL IsPlayerInAttackRange();
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl RequestThrowingWalkerSound(int event, D3DVECTOR * point);

// Makes the machine of a mission object
void __cdecl MakeThrowingWalker(CFlock * owner, MissionRecord * record);

#endif
