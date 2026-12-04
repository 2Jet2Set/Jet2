/* JSRF Decompilation: JSRF/Actor/HoverMember_MAYBE.hpp
Declarations for the object at 0x000F4C80 (see HoverMember_MAYBE.cpp): the mission
object CHoverMember_MAYBE (vtable 0x001CF220, second vtable 0x001CF214 at 0x44, 0x200
bytes), the base of at least one class in another object (CHiddenHoverMember_MAYBE,
CHiddenHoverMember_MAYBE), with the sound callback that its factory stores in the owner.
*/

#ifndef HOVERMEMBER_MAYBE_HPP
#define HOVERMEMBER_MAYBE_HPP

#include "CPathEnemy.hpp" // EnemyModel, AnimationTable, EnemyFile, g_missionPlayer, g_missionGeometry
#include "CRouteWalker.hpp" // ReturnsNull_MAYBE
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "ThrownObject.hpp" // SpawnThrownObject
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Stage/CSysTagManager.hpp" // TagData, g_lpTagManager
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

// What the constructor reads of the record of the mission object that makes
// the object (0x1C bytes: position and heading; the last word is not read)
struct HoverRecord {
	D3DVECTOR  position;   // 0x00
	Angles angles;     // 0x0C
	UINT       unused_0x18;   // 0x18
};
struct HoverRecords {
	BYTE                 pad_0x00[0x0C];
	UINT                 count;     // 0x0C
	HoverRecord * records;   // 0x10
};

// The numbers of the object, a record of 0x5C bytes like the walk parameters
// of CBird (g_hoverConfig)
struct HoverConfig {
	int   unused_0x00;
	float unused_0x04;
	float unused_0x08;
	float unused_0x0C;
	float unused_0x10;
	float unused_0x14;
	float unused_0x18;
	float unused_0x1C;
	float unused_0x20;
	float unused_0x24;
	float unused_0x28;
	float unused_0x2C;
	float fadeStart;   // the distances of the fade
	float fadeEnd;
	float hideDistance_MAYBE;
	float fallAccel;   // the fall acceleration
	float fallLimit;   // and its limit
	float unused_0x44;
	int   unused_0x48;
	int   unused_0x4C;
	int   turnStep;   // the step of the turn towards the player
	int   unused_0x54;
	int   hitFrames;   // the length of the states of the hit, in frames
};

// More numbers (g_hoverDelays, 9 words)
struct HoverDelays {
	int   unused_0x00;
	int   unused_0x04;
	float unused_0x08;
	int   unused_0x0C;
	int   throwInterval;   // frames between the throws
	int   unused_0x14;
	int   firstThrowFrames;
	int   unused_0x1C;
	int   unused_0x20;
};

// The animations of the file of the object (FileGet type 0x18 or 0x19, 0x33
// entries are read)
struct HoverAnims {
	Motion * entries[0x33];
};

struct CHoverMember_MAYBE;
typedef void (CHoverMember_MAYBE::*HoverState)();
extern HoverState g_hoverAnimationStates[17];   // the functions of the animations, indexed by animState
extern HoverState g_hoverStateList[19];   // the state functions, indexed by state

struct CHoverMember_MAYBE : CActBase, CPathNode {
	int                  state;          // 0xBC, index of the state function in g_hoverStateList
	D3DVECTOR            step;       // 0xC0, the step of the last move
	D3DVECTOR            target;         // 0xCC, where the move ends
	int                  counter;        // 0xD8
	BYTE                 pad_0xDC[0xC];
	D3DVECTOR            moveDirection;       // 0xE8
	int                  turnStartHeading;       // 0xF4, the heading before the turn
	BYTE                 pad_0xF8[0xC];
	float                fallStartY;      // 0x104, the height at the start of a fall
	int                  visibility;      // 0x108, how the model was drawn: 0, 1 or 2
	UINT                 fadeStep;      // 0x10C
	float                drawFade_MAYBE;      // 0x110
	float                fadeLevel;      // 0x114
	HoverConfig * config;         // 0x118
	HoverDelays * delays;         // 0x11C
	D3DVECTOR            startPosition;      // 0x120, where it starts
	int                  startHeading;      // 0x12C, how it faces at the start
	EnemyModel *  model;          // 0x130
	EnemyModel *  shadowModel_MAYBE;      // 0x134
	HoverAnims * file;           // 0x138
	Motion *              animation;      // 0x13C
	Motion *       blendFrom;      // 0x140, the animation to blend from
	Motion *              turnAnim;      // 0x144, a second animation
	Motion *               currentPose;      // 0x148
	Motion *       secondPose;      // 0x14C, a pose
	Motion *       savedPose;      // 0x150
	float                frame;          // 0x154
	float                blendFromFrame;      // 0x158, the frame of blendFrom
	// Layout: stand-in (float members declared as ints and handed on through float pointer casts)
	int                  turnPoseTime;      // 0x15C
	float                blendWeight;      // 0x160, the blend
	BYTE                 pad_0x164[4];
	int                  animState;      // 0x168
	int                  lastAnimState;      // 0x16C
	int                  animPhase;      // 0x170
	int                  blendingFromSecond;      // 0x174, 1 while it blends from the second pose
	int                  turnFrame;      // 0x178
	ColliderSphere *     collider;       // 0x17C
	ColliderSphere *     colliderTemplate;      // 0x180, the template of the collider
	CollisionQuery       query;          // 0x184
	ColliderSphereQuery  sphereQuery;    // 0x1C8
	int                  tag;            // 0x1EC, in g_lpTagManager, -1 for none
	float                tagGlowFrom_MAYBE;      // 0x1F0
	float                tagGlowTo_MAYBE;      // 0x1F4
	int                  hoverSound_MAYBE;      // 0x1F8, a sound of the owner
	int                  throwSound_MAYBE;      // 0x1FC

	CHoverMember_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags, HoverRecord * record);   // 0x000F5E70
	virtual ~CHoverMember_MAYBE();                                       // 0x000F60C0, scalar deleting destructor 0x000F6A10
	virtual void Exec0Default();                                   // 0x000F61D0
	virtual void Exec1Default();                                   // 0x000F62B0
	virtual void DrawListDefault(unsigned phase);                // 0x000F4DD0
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000F4FF0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0
	virtual void State0();                            // 0x000F51A0
	virtual void State1();                            // 0x000F5310
	virtual void State2();                            // 0x000F5380
	virtual void State3();                            // 0x000F53E0
	virtual void State4();                            // 0x000F63E0
	virtual void State5();                            // 0x000F6480
	virtual void State6();                            // 0x000F6500
	virtual void State7();                            // 0x000F54C0
	virtual void State8();                            // 0x000F5510
	virtual void State9();                            // 0x000F5550
	virtual void State10();                            // 0x000F55A0
	virtual void State11();                            // 0x000F6580
	virtual void State12();                            // 0x000F55E0
	virtual void State13();                            // 0x000F6620
	virtual void State14();                            // 0x000F5600
	virtual void State15();                            // 0x000F5620
	virtual void State16();                            // 0x000F66C0
	virtual void State17();                            // 0x000F6700
	virtual void State18();                            // 0x000F5640
	virtual void BounceOffStage();                            // 0x000F6770
	virtual void AnimationState0();                            // 0x000F6B70
	virtual void AnimationState1();                            // 0x000F6BF0
	virtual void AnimationState2();                            // 0x000F6C40
	virtual void AnimationState3();                            // 0x000F6C90
	virtual void AnimationState4();                            // 0x000F6D60
	virtual void AnimationState5();                            // 0x000F6DD0
	virtual void AnimationState6();                            // 0x000F6E30
	virtual void AnimationState7();                            // 0x000F6E90
	virtual void AnimationState8();                            // 0x000F6F00
	virtual void AnimationState9();                            // 0x000F6F70
	virtual void AnimationState10();                            // 0x000F6FE0
	virtual void AnimationState11();                            // 0x000F7050
	virtual void AnimationState12();                            // 0x000F70E0
	virtual void AnimationState13();                            // 0x000F7120
	virtual void AnimationState14();                            // 0x000F7180
	virtual void AnimationState15();                            // 0x000F71D0
	virtual void AnimationState16();                            // 0x000F7230

	// Not virtual
	void TurnTowardPlayer();
	void ThrowFromModel(BOOL aimAtPlayer);
	void StartLaunch();
	void StartHighLaunch();
	void AdvanceTarget();
	void MoveAlongGround();
	void SetupCollision();
	void SetSoundsPlaying(BOOL playing);
	void UpdateAnimation();
};

// The sound for an event of the owner (stored in it by the factory 0x000F6930)
int __cdecl HoverEventSound(int event, D3DVECTOR * position);

// Makes the objects of a mission object
void __cdecl MakeHoverMembers(CFlock * owner, HoverRecords * record);

#endif
