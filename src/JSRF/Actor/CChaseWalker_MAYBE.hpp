/* JSRF Decompilation: JSRF/Actor/CChaseWalker_MAYBE.hpp
Declarations for the object at 0x000CD8B0 (see CChaseWalker_MAYBE.cpp): the state
machine CChaseWalker_MAYBE (vtable 0x001CE3A0, 0x140 bytes) of a mission object that
is drawn from a model and tested against sphere colliders, derived from the
abstract base CMissionComponent_MAYBE. The offsets of the fields come from the states.
*/

#ifndef CCHASEWALKER_MAYBE_HPP
#define CCHASEWALKER_MAYBE_HPP

#include "CPointWalker.hpp"  // CMissionComponent_MAYBE through CRouteWalker.hpp, CFlock, g_missionPlayer
#include "../Stage/CSysTagManager.hpp"  // CEffectManager, g_lpTagManager
#include "../Effect/CLensFlare.hpp"  // Progress
#include "../Player/CPlayer.hpp"  // ColliderSphereQuery, CClothGrid_MAYBE, CPlayer
#include "../Stage/CFallingStageObjects.hpp"  // ColliderResult
#include "CPathEnemy.hpp"  // EnemyModel, AddManagerPoint, PoseTreeAtTime, operator_delete_wrapper
#include "../Core/AnimationMachine.hpp" // AnimationMachine::PoseModel
#include "../Effect/CFlickerEffect.hpp"  // EnemyFile, MakeFlickerEffect, vNormalized, MakeTrailEffect through CMotionTrail.hpp
#include "../Stage/CPointRegistry.hpp"  // DistanceXZ
#include "../Event/Action.hpp"         // g_lpActMan
#include "../../MUSASHI/MMatrix.hpp"

// Makes the second copy of a motion
struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

// The callback of the mission object (slot 0xE8 of CFlock): returns -1
// for the kinds that it does not know
int __cdecl PlaySoundForKind(int kind, D3DVECTOR * position);

// The data that the states read: the constants of the tags and colliders
// (g_chaseTag_MAYBE, g_bodySphere, g_handSphere), the places on the model
// (g_headOffset_MAYBE, g_effectOffset_MAYBE, g_clothPoint2_MAYBE, g_clothPoint1_MAYBE) and, by the field
// at 0x40, the state, the timer and the animation to go to
extern TagData         g_chaseTag_MAYBE;
extern ColliderSphere  g_bodySphere;
extern ColliderSphere  g_handSphere;
extern D3DVECTOR       g_headOffset_MAYBE;
extern D3DVECTOR       g_effectOffset_MAYBE;
extern D3DVECTOR       g_clothPoint2_MAYBE;
extern D3DVECTOR       g_clothPoint1_MAYBE;
extern int             g_sequenceStates[5];
extern int             g_sequenceTimers[5];
extern int             g_sequenceAnimations[5];

struct CChaseWalker_MAYBE : CMissionComponent_MAYBE {
	CFlock *      owner;        // 0x04
	int                 state;        // 0x08
	BYTE                pad_0x0C[4];
	int                 counter;      // 0x10
	BYTE                pad_0x14[4];
	float               fallDistance;     // 0x18, grows by the fall of the owner
	BYTE                pad_0x1C[0x2C - 0x1C];
	float               light;     // 0x2C, light value
	D3DVECTOR           position;     // 0x30, taken from the owner every frame
	int                 angle;        // 0x3C, the same
	UINT                sequenceIndex;     // 0x40
	UINT                mode;         // 0x44
	int                 timer;        // 0x48
	D3DVECTOR           pushDirection;     // 0x4C
	Progress * *        parts;        // 0x58
	Progress *          overlayPart_MAYBE;     // 0x5C
	CClothGrid_MAYBE *   cloth1_MAYBE;     // 0x60
	CClothGrid_MAYBE *   cloth2_MAYBE;     // 0x64
	EnemyFileAnimation * animation;   // 0x68
	Motion *             firstAnimation;     // 0x6C
	Motion *      blend;     // 0x70, a second animation to blend with, NULL for none
	Motion *      overlay;   // 0x74
	Motion *              pose1;     // 0x78
	Motion *      pose2;     // 0x7C
	float               frame;     // 0x80
	float               blendFrame;     // 0x84
	float               overlayFrame;     // 0x88
	float               blendWeight;     // 0x8C
	float               approachFrame;     // 0x90
	int                 animationState;     // 0x94, the state of the animation machine
	int                 previousAnimationState;     // 0x98
	UINT                kind;         // 0x9C
	int                 usePose2;     // 0xA0
	ColliderSphereQuery body;         // 0xA4
	ColliderSphereQuery handL;        // 0xC8
	ColliderSphereQuery handR;        // 0xEC
	UINT                tag;          // 0x110
	float               tagGlowFrom_MAYBE;    // 0x114
	float               tagGlowTo_MAYBE;    // 0x118
	int                 point;        // 0x11C
	DWORD               pointHeld;    // 0x120
	int                 trailId;    // 0x124
	eACTID              flickerId;    // 0x128
	int                 handEffectA_MAYBE;    // 0x12C
	int                 handEffectB_MAYBE;    // 0x130
	int                 headEffect_MAYBE;    // 0x134
	int                 soundHandle;    // 0x138
	UINT                tagStage;    // 0x13C

	CChaseWalker_MAYBE(CFlock * owner);                      // 0x000CE9D0
	virtual ~CChaseWalker_MAYBE();                                 // 0x000CEC70, scalar deleting destructor 0x000CFA70
	virtual void Update();                                 // 0x000CED90
	virtual void LateUpdate_MAYBE();                                 // 0x000CDAC0
	virtual void Draw(unsigned phase);                       // 0x000CDCF0
	virtual void DrawEvent_MAYBE(unsigned phase);                       // 0x000CDE90

	// States (g_chaseWalkerStates_MAYBE)
	void State0();
	void State6();
	void State13();
	void State19();
	void State22();
	void States21And24();
	void States18And26();
	void State27();
	void State28();
	void State1();
	void State2();
	void State3();
	void State4();
	void State5();
	void State7();
	void State8();
	void State9();
	void State10();
	void State11();
	void State12();
	void State14();
	void State15();
	void State16();
	void State17();
	void State20();
	void State23();
	void State25();

	// Not states
	BOOL  ReactToBoostTouch();
	void  UpdateColliders();
	void  TurnToward(D3DVECTOR * target);
	float MoveTowardPoint(D3DVECTOR * target);
	void  StepWithFall();
};

typedef void (CChaseWalker_MAYBE::*ChaseWalkerState_MAYBE)();
extern ChaseWalkerState_MAYBE g_chaseWalkerStates_MAYBE[29];

// The factory that g_missionSpawnFuncs lists for this kind of mission object
void __cdecl MakeStateMachine(CFlock * object, MissionRecord * record);

#endif
