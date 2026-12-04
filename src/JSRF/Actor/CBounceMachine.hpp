/* JSRF Decompilation: JSRF/Actor/CBounceMachine.hpp
Declarations for the object at 0x000DC9F0 (see CBounceMachine.cpp): the state
machine CBounceMachine (vtable 0x001CE7B8, 0x2DC bytes) of a mission object that
walks a list of points and bounces off the stage, derived from CRouteWalker,
and the helper object that its factory makes with it.
*/

#ifndef CBOUNCEMACHINE_HPP
#define CBOUNCEMACHINE_HPP

#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams, CFlock
#include "CPathEnemy.hpp" // EnemyModel, AnimationTable, PoseTreeAtTime, AddManagerPoint
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Stage/CFallingStageObjects.hpp" // ColliderResult
#include "../Stage/CSysTagManager.hpp" // TagData, CEffectManager
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "ThrownPickup.hpp" // SpawnPickupPair
#include "ThrownObject.hpp" // SpawnThrownObject
#include "../Mission/MissionObjectManager.hpp" // MissionRecord
#include "../Player/PlayerHelpers.hpp" // vVecProd, vDot
#include "../Stage/CPointRegistry.hpp" // vNormalized
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

// What the machine reads of the file FileGet(eFILETYPE_ENEMY, 1, 0, 0) returns
struct BounceEnemyFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	AnimationTable *         animations;   // 0x18
};

// What the machine reads of its parameters (0x5C bytes, g_bounceParams); the
// base reads the first words as RouteWalkerParams
// Layout: stand-in (a second declaration of the route walker parameters, cast to and from RouteWalkerParams)
struct BounceParams {
	int   waitFrames;   // 0x00, the number of frames of the state that waits
	float targetSpeed;   // 0x04, the speed to reach
	float approachSpeed_MAYBE;   // 0x08
	float minSpeed_MAYBE;   // 0x0C
	float speedStepUp;   // 0x10, the step up of the speed
	float speedStepDown;   // 0x14, the step down
	float arriveDistance;   // 0x18
	float nearDistance_MAYBE;   // 0x1C
	float reachDistance;   // 0x20, the distance at which a point is reached
	float farDistance_MAYBE;   // 0x24
	float stepDistance_MAYBE;   // 0x28
	float hoverDistance_MAYBE;   // 0x2C
	float showDistance;   // 0x30, the distance at which the model shows
	float fadeDistance;   // 0x34, the distance at which it fades
	float goneDistance;   // 0x38, the distance at which it is gone
	float bounceFactor_MAYBE;   // 0x3C
	float bounceSpeed_MAYBE;   // 0x40
	float slideDistance_MAYBE;   // 0x44
	int   pauseFrames_MAYBE;   // 0x48
	int   turnStep;   // 0x4C, the step of the turn
	int   turnStepFine_MAYBE;   // 0x50
	int   waitLimit_MAYBE;   // 0x54
	int   stateFrames;   // 0x58, the frames of a state
};

// The record of the helper CFlockChain_MAYBE (0x24 bytes, g_bounceHelperParams)
struct BounceHelperRecord {
	int   stepFrames;   // 0x00, frames
	int   loopCount_MAYBE;
	float radius;   // 0x08
	int   throws;
	int   windupFrames_MAYBE;
	int   flag_MAYBE;
	int   throwWaitFrames_MAYBE;
	int   fallFrames_MAYBE;
	int   extra_MAYBE;
};

// The object whose four states are at 0x000DF1F0-0x000DF2E0: a point that is
// shown by a scale (0 to 1) and follows the player's place. Its table is at
// 0x00217AA8 (entries 34 to 37 of g_bounceStates) and its class is not known (no
// vtable or constructor is in this object); the name is its first state.
struct CPlayerPoint_MAYBE : CActBase {
	int       state;      // 0x44
	BYTE      pad_0x48[8];
	D3DVECTOR heading;    // 0x50
	float     scale;      // 0x5C

	void FadeIn();
	void MoveToPlayer();
	void StayAtPlayer();
	void FadeOut();
};

struct CBounceMachine;
typedef void (CBounceMachine::*BounceMachineState)();

struct CBounceMachine : CRouteWalker {
	int                  throwsLeft;     // 0x108
	BYTE                 pad_0x10C[4];
	UINT                 count;         // 0x110, the points
	D3DVECTOR4 *         points;        // 0x114, 16 bytes each
	UINT                 index;         // 0x118, the point that the owner walks to
	int                  angle;         // 0x11C, the owner's turn at the start of the frame
	BYTE                 pad_0x120[4];
	D3DVECTOR            push;          // 0x124, the direction in which the stage pushed the object back
	BYTE                 pad_0x130[0x14];
	D3DVECTOR            previous;      // 0x144, the owner's place at the start of the frame
	D3DVECTOR4           vertex;        // 0x150, the model's place in view space
	int                  pickupSpawned;     // 0x160
	int                  fade;          // 0x164, how visible the model is (GetVisibility)
	UINT                 frames;        // 0x168
	float                light;         // 0x16C
	float                shine;         // 0x170
	float                height;        // 0x174, the height at the last frame on the ground
	int                  effect_MAYBE;     // 0x178, -1
	UINT                 hits;          // 0x17C
	EnemyModel * * models;       // 0x180
	int                  index1;        // 0x184, the models that follow the first
	int                  index2;        // 0x188
	int                  index3;        // 0x18C
	AnimationTable *       file;          // 0x190
	Motion *              animation;     // 0x194
	Motion *               blend;         // 0x198, a second animation or pose to blend with, NULL for none
	Motion *              overlay;       // 0x19C, NULL for none
	Motion *               pose1;         // 0x1A0
	Motion *               pose2;         // 0x1A4
	Motion *               pose3;         // 0x1A8
	float                frame;         // 0x1AC, in the animation
	float                frameBlend;    // 0x1B0, in the blend
	float                weightOverlay; // 0x1B4
	float                weightBlend;   // 0x1B8
	float                blendLeft;     // 0x1BC, how long the blend lasts
	int                  animationNumber;     // 0x1C0, the animation that the state plays
	int                  lastAnimation;     // 0x1C4
	int                  animPhase;     // 0x1C8
	float                walkFrame;     // 0x1CC, in the walk animation
	float                walkBlend;     // 0x1D0, how much of the second walk animation
	BYTE                 pad_0x1D4[0xCC];
	ColliderSphereQuery  sphereQuery;   // 0x2A0, the collider is at 0x2A8
	int                  tag;           // 0x2C4, -1 for none
	float                tagGlowFrom;     // 0x2C8
	float                tagGlowTo;     // 0x2CC
	int                  point;         // 0x2D0, -1 for none
	int                  pointHeld_MAYBE;     // 0x2D4
	BYTE                 pad_0x2D8[4];

	CBounceMachine(CFlock * owner);                  // 0x000DCBC0
	virtual ~CBounceMachine();                             // 0x000DCDD0, scalar deleting destructor 0x000DE030
	virtual void Update();                             // 0x000DE8A0
	virtual void LateUpdate_MAYBE();                             // 0x000DCE90
	virtual void Draw(unsigned phase);             // 0x000DCFF0
	virtual void DrawEvent_MAYBE(unsigned phase);             // 0x000DD370
	virtual void PlaceAtStart();                             // 0x000DD670
	virtual void WaitForPath();                             // 0x000DD7A0
	virtual void LocateInGraph();                             // 0x000DE9E0
	virtual void PatrolRoute();                             // 0x000DEBB0
	virtual void FollowToPoint();                             // 0x000DEC50
	virtual void ApproachTarget();                             // 0x000DECD0
	virtual void ChasePlayer();                             // 0x000DEE50
	virtual void EndChase();                             // 0x000DF070
	virtual void CheckKey_MAYBE();                             // 0x000DD830
	virtual void WalkOnRoute();                             // 0x000DD8A0

	// States, by number in g_bounceStates (the ones in this object's first part)
	void States18And29();
	void State19();
	void States23And27();
	void State24();
	void State30();
	void State33();
	void State16();
	void State17();
	void State21();
	void State22();
	void State26();
	void State28();
	void State31();
	void State32();
	void Animation2() {}                               // the empty animation 2, folded into 0x00011C90
	void State4();
	void State8();
	void State9();
	void State14();
	void State15();
	void State20();
	void State25();
	void Stand();
	void Walk();
	void WalkBlended();
	void Animation3();
	void Animation4();
	void Animation5();
	void Animation6();
	void Idle();
	void Animation8();
	void Animation9();
	void Animation10();
	void Animation11();
	void Animation12();
	void Animation13();
	void Animation14();
	void Animation15();
	void Animation16();
	void Animation17();
	void Animation18();
	void Animation19();
	void Animation20();
	void Animation21();
	void Animation22();
	void HoldLastFrame();
	void Animation24();
	void Animation25();
	void Animation26();
	void Animation27();

	// Not virtual
	void BounceForward();
	void BounceToOneSide();
	void BounceToOtherSide();
	void BounceBackwards();
	BOOL WalkToPoint();
	void QueueSphereQuery();
	void MoveAtSpeed();
	void BounceOffWall();
	void ResolveGroundContact();
	void UpdateAnimation();
	void slide();
};

// The state functions by state number (66 entries, 0x00217A20; the ones that
// are not in this object's first part are thunks of the base or functions of
// the part after 0x000DEB3F)
extern BounceMachineState g_bounceStates[38];
extern BounceMachineState g_bounceAnimations[28];

// The place in the model that a thrown object starts from (0x00217A10)
extern D3DVECTOR g_throwOffset_MAYBE;

// The helper object made with the machine (0x1C bytes, vtable 0x001CDDCC)

// The sound for an event of the owner (stored in it by the factory)
int __cdecl RequestBounceSound(int event, D3DVECTOR * origin);

// Makes the machine of a mission object
void __cdecl MakeBounceMachine(CFlock * owner, MissionRecord * record);

#endif
