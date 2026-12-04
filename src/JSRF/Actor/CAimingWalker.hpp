/* JSRF Decompilation: JSRF/Actor/CAimingWalker.hpp
Declarations for the object at 0x000E03A0 (see CAimingWalker.cpp): the state
machine CAimingWalker (vtable 0x001CE804, 0x138 bytes) of a mission object that
walks a list of points and aims at the player, derived from CPointWalker.
*/

#ifndef CAIMINGWALKER_HPP
#define CAIMINGWALKER_HPP

#include "CPointWalker.hpp" // CPointWalker, WalkPoint, max, vDist
#include "CPathEnemy.hpp" // EnemyModel, NewAnimation
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Stage/CSysTagManager.hpp" // TagData, CEffectManager
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../Event/EventPlayerTypes.hpp" // NewAnimation
#include "../../MUSASHI/MMatrix.hpp"

#include "ThrownObject.hpp" // SpawnThrownObject
BOOL SampleBonePose(struct Motion * anim, float frame, UINT bone, struct AnimPose * out);
int  __cdecl ATan(float a, float b);
void __fastcall RotateCoord(int * angles, int unused);

// What the machine reads of the file FileGet(eFILETYPE_ENEMY, 6, 0, 0) returns
struct AimingWalkerFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	struct ThrowAnimations * animations; // 0x18
};

// The animations: one that is played at rest and a table of pairs
// Layout: stand-in (animations declared as short pointers and read through casts to Motion)
struct ThrowAnimations {
	short * rest;          // 0x00
	short * throwAnim;      // 0x04, the throw
	short * headAnim;      // 0x08, the head
	BYTE    pad_0x0C[0x8];
	Motion * entries[1];    // 0x14, two for each point
};

// What the machine reads of its parameters (0x2C bytes, g_throwParams)
// Layout: stand-in (a second declaration of the walker parameters, cast to and from PointWalkParams)
struct AimingWalkerParams {
	float unused_0x00;
	float unused_0x04;
	float unused_0x08;
	float showDistance;   // 0x0C, the distance at which the model shows
	float fadeDistance;   // 0x10, the distance at which it fades
	float goneDistance;   // 0x14, the distance at which it is gone
	float reachDistance;   // 0x18, the distance at which a point is reached
	int   turnRate;   // 0x1C, the fastest turn
	float unused_0x20;
	int   turnStep;   // 0x24, the step of the turn
	float unused_0x28;
};

// The timings and the range of the attack (0x24 bytes, g_throwRecord)
struct AimingWalkerRecord {
	int   waitFrames;   // 0x00, frames to wait after the attacks
	int   unused_0x04;
	float playerRange;   // 0x08, how near the player has to be
	int   throwCount;   // 0x0C, throws in an attack
	int   throwInterval;   // 0x10, frames between the throws
	int   unused_0x14;
	int   firstThrowFrames;   // 0x18, frames before the first throw
	int   unused_0x1C;
	int   unused_0x20;
};

struct CAimingWalker;
typedef void (CAimingWalker::*AimingWalkerState)();

struct CAimingWalker : CPointWalker {
	int                      pointIndex;      // 0x78, the point that the object is on, rounded
	BYTE                     pad_0x7C[0xC];
	int                      fade;          // 0x88, how visible the model is (GetVisibility)
	AimingWalkerRecord *     record;        // 0x8C
	int                      throwsLeft;      // 0x90, a countdown of throws
	int                      headPitch_MAYBE;      // 0x94, the angles of the head
	int                      neckPitch_MAYBE;      // 0x98
	int                      headRoll_MAYBE;      // 0x9C
	int                      mode;          // 0xA0, indexes the table from entry 8
	D3DVECTOR4               vertex;        // 0xA4, the model's place in view space
	int                      modeFrames;      // 0xB4, a countdown
	EnemyModel * *    models;        // 0xB8
	ThrowAnimations *      animations;    // 0xBC
	Motion *                   blend;         // 0xC0
	Motion *                  pointAnimation;      // 0xC4, the animation that plays
	float                    animationFrame;      // 0xC8, its frame
	float                    restFrame_MAYBE;      // 0xCC, frame of the rest animation
	float                    throwFrame_MAYBE;      // 0xD0, frame of the throw
	BYTE                     pad_0xD4[0xC];
	float                    sinceThrow_MAYBE;      // 0xE0
	ColliderSphere *         collider;      // 0xE4
	ColliderSphere *         shape;         // 0xE8
	ColliderSphereQuery      sphereQuery;   // 0xEC
	int                      tag;           // 0x110
	float                    modelRange_MAYBE;     // 0x114
	float                    modelSize_MAYBE;     // 0x118
	int                      point;         // 0x11C
	int                      effectsA[2];   // 0x120
	int                      effectsB[2];   // 0x128
	int                      handleA;       // 0x130
	int                      handleB;       // 0x134

	CAimingWalker(CFlock * owner);                  // 0x000E0440
	virtual ~CAimingWalker();                             // 0x000E05E0, scalar deleting destructor 0x000E1430
	virtual void Draw(unsigned phase);             // 0x000E0710
	virtual void DrawEvent_MAYBE(unsigned phase);             // 0x000E08A0
	virtual void State0();                             // 0x000E0A20
	virtual void State1() {}                           // inline, folded into 0x00011C90
	virtual void State2();                             // 0x000E1780
	virtual void Animate_MAYBE();                             // 0x000E1450
	virtual void Settle_MAYBE();                             // 0x000E16F0
	virtual BOOL TurnTowardPoint(int * angles, float distance, float * direction);  // 0x000E1000

	// States, by number in g_aimingStates (the first three are the virtual slots)
	void State3();
	void State4();
	void State5();
	void State6();
	void State7();
	void State8();
	void State10();
	void State11();
	void WaitToRestart();

	// Not virtual
	void State9();                                 // the empty state 9, folded into 0x00011C90
	void TurnHeadToPlayer();
	BOOL IsPlayerNearOtherEnd();
	BOOL TurnToStartHeading();
	void PlayAnimation();
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayMachineSound(int event, D3DVECTOR * soundPosition);

// Makes the machine of a mission object
void __cdecl MakeAimingWalker(CFlock * owner, MissionRecord * record);

#endif
