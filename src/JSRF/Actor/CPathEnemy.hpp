/* JSRF Decompilation: JSRF/Actor/CPathEnemy.hpp
Declarations for the object at 0x000C7240 (see CPathEnemy.cpp): the
enemy-like mission objects of the stage. CPathEnemy (vtable 0x001CE1C8, 77
slots) is the base of many classes in other objects (their vtables share
slots 0x000C9280 ... 0x000CBC80); it derives from CActBase and from
CPathNode (the path node of CFlock.hpp, vtable 0x001CE1B8), which
sits at offset 0x44 and holds the fields up to 0xBB. Offsets in the comments
of CPathEnemy are from the start of the whole object.
*/

#ifndef CPATHENEMY_HPP
#define CPATHENEMY_HPP

#include "../Mission/MissionMachine.hpp" // CFlockState_MAYBE
#include "../Mission/MissionObjectManager.hpp" // CFlock, g_missionPlayer, g_missionGeometry
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry, vProd, vInverse
#include "../Effect/CLensFlare.hpp" // Progress
#include "../Stage/CSysTagManager.hpp" // CEffectManager, g_lpTagManager
#include "../Player/PlayerHelpers.hpp" // vVecProd, vDot, g_pointRegistry
#include "../Player/CPlayer.hpp" // CPlayer, ColliderSphere
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MMath.hpp"

void operator_delete_wrapper(void * ptr);
void __cdecl SpawnPickupPair(D3DVECTOR * position, D3DVECTOR * direction);
void __cdecl AddManagerPoint(int pointId_MAYBE, D3DVECTOR * position);
struct Motion;
BOOL PoseTreeAtTime(ProgressMesh * root, Motion * dst, int frame, Motion * src, float time);
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend);
void PoseTree(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB);
int rint(float x);
float __fastcall DistanceSquaredXZ(D3DVECTOR * from, D3DVECTOR * to);
// Layout: stand-in (a made-up free function standing for a folded method body, called with this through a void pointer)
BOOL __fastcall methodReturn0(void * self);

// The model: a Progress with three more fields
struct EnemyModel : Progress {
	float tagGlowFrom_MAYBE;
	DWORD tagGlowMid_MAYBE;
	float tagGlowTo_MAYBE;
};

// The file entry of the animations: a table of animation pointers (the index
// is the offset divided by four; 0x3C holds the one that is played at rest)
struct AnimationTable {
	Motion * entries[0x28];
};

// What the object reads of its parameters: a record at 0x30
struct EnemyConfig {
	BYTE  pad_0x00[4];
	float walkSpeed;     // 0x04
	float chaseSpeed_MAYBE;  // 0x08, the target speed when the mission has flag 2
	float catchUpSpeed_MAYBE;  // 0x0C, added to the target when far away
	float accel;
	float decel;
	BYTE  pad_0x18[4];
	float stopDistance;
	float nearDistance;
	BYTE  pad_0x24[4];
	float farRadius;
	float nearRadius;
	float visibleFrom;
	float visibleTo;
	float visibleFade;
	float gravity;
	float maxFallSpeed;
	float hopDistance;
	int   hopFrames;
	int   turnRate;
	int   turnAccel;
	BYTE  pad_0x54[4];
	int   pauseFrames_MAYBE;   // 0x58, the frames a pause state waits
};
// Layout: stand-in (a padded view of the route walker that is stored here through a cast)
struct EnemyParams {
	BYTE            pad_0x00[4];
	CFlock *  mission;  // 0x04
	BYTE            pad_0x08[0x28];
	EnemyConfig * config; // 0x30
};

// A contact of the collider (list at 0x39C of the object), as the movement states read it
// Layout: stand-in (a padded view of the collider result, cast to and from ColliderResult)
struct EnemyContact {
	int             kind;       // 0x00, 0, 1, 2 or 9
	BYTE            pad_0x04[0x18];
	D3DVECTOR       point;   // 0x1C
	float           depth;   // 0x28
	D3DVECTOR       normal;   // 0x2C
	EnemyContact * next;     // 0x38
};

struct CPathEnemy;
typedef void (CPathEnemy::*PathEnemyState)();

struct CPathEnemy : CActBase, CPathNode {
	int           state;         // 0xBC, index of the state function
	int           unused_0xC0;      // 0xC0
	D3DVECTOR     motion;      // 0xC4
	D3DVECTOR     drawPosition;  // 0xD0
	D3DVECTOR     lastPosition;      // 0xDC
	float         verticalSpeed;      // 0xE8
	int           counter;       // 0xEC
	float         footFall[3];   // 0xF0, a fall speed for each of the vectors at 0x108 (PlaceFeet)
	D3DVECTOR     contactNormal;      // 0xFC
	D3DVECTOR     foot0;     // 0x108
	D3DVECTOR     foot1;     // 0x114
	D3DVECTOR     foot2;     // 0x120
	D3DVECTOR     direction;     // 0x12C
	float         alarm_MAYBE;     // 0x138
	int           slot;          // 0x13C, index of the player's hold, -1 for none
	int           dropCounter_MAYBE;     // 0x140
	int           typeFlags;     // 0x144
	int           prevHeading;     // 0x148
	float         arriveDistance;     // 0x14C, a distance (WalkPath)
	int           turnSpeed;     // 0x150
	int           turnTimer;     // 0x154
	D3DVECTOR     turnStart;     // 0x158, the position when the turn of WalkPath was last chosen
	int           turnSide;     // 0x164, toggled by WalkPath
	int           stillFrames;     // 0x168
	float         fallStartY;     // 0x16C
	int           visibility;     // 0x170
	int           blinkCount;     // 0x174
	float         fade;     // 0x178
	float         fadeTime;     // 0x17C
	int           heldFrames;     // 0x180
	EnemyModel * model;   // 0x184
	EnemyModel * extraModel_MAYBE; // 0x188
	AnimationTable * file;        // 0x18C
	Motion *       animation;     // 0x190
	// Layout: stand-in (an animation pointer held as an int and cast in and out)
	int           blendAnimation;     // 0x194
	Motion *       overlay;     // 0x198
	Motion *       pose1;     // 0x19C
	Motion *        pose2;     // 0x1A0
	Motion *        blendPose;     // 0x1A4
	float         frame;         // 0x1A8
	float         blendFrame;     // 0x1AC
	float         overlayFrame;     // 0x1B0
	float         blendWeight;     // 0x1B4
	float         blendLeft;     // 0x1B8
	int           animation_state; // 0x1BC
	int           lastAnimationState;     // 0x1C0
	int           animationPhase;     // 0x1C4
	int           usePose2;     // 0x1C8
	float         secondFrame;     // 0x1CC
	float         nearness;     // 0x1D0
	ColliderSphere * colliderTemplate;  // 0x1D4, the template of the collider
	D3DVECTOR4    sweepFrom;     // 0x1D8, a sphere: centre and radius
	D3DVECTOR4    sweepTo;     // 0x1E8, a sphere: centre and radius
	CollisionQuery queries[6];   // 0x1F8, 0x44 bytes each
	// Layout: stand-in (the members of a ColliderSphereQuery declared one by one and cast back to it at the first)
	int           bodyMask1;     // 0x390
	int           bodyMask2;     // 0x394
	ColliderSphere * collider;   // 0x398
	EnemyContact * hits;      // 0x39C
	BYTE          pad_0x3A0[0x14];
	EnemyParams * params;   // 0x3B4
	int           tag;           // 0x3B8, in g_lpTagManager, -1 for none
	float         tagGlowFrom_MAYBE;     // 0x3BC
	float         tagGlowTo_MAYBE;     // 0x3C0
	PathEnemyState * states;  // 0x3C4
	PathEnemyState * animationStates; // 0x3C8, by animation_state

	CPathEnemy(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000C8680
	virtual void RemoveFromPath();                                 // 0x000C9EB0, slot 1 of the vtable at 0x44
	virtual ~CPathEnemy();                                       // 0x000C7240, scalar deleting destructor 0x000C87B0
	virtual void Exec0Default();                                   // 0x000C9280
	virtual void Exec1Default();                                   // 0x000C7330
	virtual void DrawListDefault(unsigned phase);                // 0x000C74B0
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000C7720
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0
	virtual void Reset();                                // 0x000C7910
	virtual void Start_MAYBE();                                // folded into CFlockMember's, 0x000D47F0
	virtual void WaitForAnimEnd();                                // 0x000C7A70
	virtual void FollowPath();                                // 0x000C7AB0
	virtual void StartHop();                                // 0x000C7B30
	virtual void Airborne();                                // 0x000C87D0
	virtual void AwaitLanding_MAYBE();                                // 0x000C7B90
	virtual void GetUp_MAYBE();                                // 0x000C7BB0
	virtual void ReturnToPath_MAYBE();                                // 0x000C7C70
	virtual void FlyForwardSoft_MAYBE();                                // 0x000C8870
	virtual void FlyForwardHard_MAYBE();                                // 0x000C88E0
	virtual void LandForward_MAYBE();                                // 0x000C7CD0
	virtual void PauseForward_MAYBE();                                // 0x000C7CF0
	virtual void RecoverForward_MAYBE();                                // 0x000C7D40
	virtual void FlyBackwardSoft_MAYBE();                                // 0x000C8980
	virtual void FlyBackwardHard_MAYBE();                                // 0x000C89F0
	virtual void LandBackward_MAYBE();                                // 0x000C7DB0
	virtual void PauseBackward_MAYBE();                                // 0x000C7DD0
	virtual void RecoverBackward_MAYBE();                                // 0x000C7E20
	virtual void FlyRight_MAYBE();                                // 0x000C8A90
	virtual void LandRight_MAYBE();                                // 0x000C7DB0
	virtual void FlyLeft_MAYBE();                                // 0x000C8B30
	virtual void LandLeft_MAYBE();                                // 0x000C7CD0
	virtual void Held_MAYBE();                                // 0x000C7E90
	virtual void DropForward_MAYBE();                                // 0x000C8140
	virtual void DropBackward_MAYBE();                                // 0x000C81C0
	virtual void Tagged_MAYBE();                                // 0x000C8240
	virtual void Escape_MAYBE();                                // 0x000C8BD0
	virtual void FallAway_MAYBE();                                // 0x000C8C10
	virtual void Vanish_MAYBE();                                // 0x000C8300
	virtual void HandleContacts();                                // 0x000C8F30
	virtual void Stand_MAYBE();                                // 0x000CAD70
	virtual void Walk_MAYBE();                                // 0x000CAED0
	virtual void Hop_MAYBE();                                // 0x000CB130
	virtual void PlayOnce19();                                // 0x000CB1A0
	virtual void PlayLoop21();                                // 0x000CB200
	virtual void PlayOnce20();                                // 0x000CB250
	virtual void LookAround_MAYBE();                                // 0x000CB2A0
	virtual void PlayOnce2();                                // 0x000CB360
	virtual void PlayOnce27();                                // 0x000CB3B0
	virtual void PlayOnce28();                                // 0x000CB410
	virtual void PlayOnce29();                                // 0x000CB470
	virtual void PlayOnce7();                                // 0x000CB4D0
	virtual void PlayOnce22();                                // 0x000CB530
	virtual void PlayOnce23();                                // 0x000CB590
	virtual void PlayOnce24();                                // 0x000CB5F0
	virtual void PlayOnce6();                                // 0x000CB650
	virtual void PlayOnce33();                                // 0x000CB6B0
	virtual void PlayOnce34();                               // 0x000CB720
	virtual void PlayOnce35();                               // 0x000CB790
	virtual void PlayOnce36();                               // 0x000CB800
	virtual void GrabPlayer_MAYBE();                               // 0x000CB870
	virtual void HoldPlayer_MAYBE();                               // 0x000CB950
	virtual void PlayOnce29FromFrame11();                               // 0x000CB9C0
	virtual void PlayOnce22Again();                               // 0x000CBA30
	virtual void Counterpart_MAYBE();                               // 0x000CBAA0
	virtual void HoldLastFrame();                               // 0x000CBB30
	virtual void Drop_MAYBE();                               // 0x000CBB70
	virtual void PlayOnce13();                               // 0x000CBBD0
	virtual void Bounce_MAYBE();                               // 0x000CBC20
	virtual void PlayOnce11();                               // 0x000CBC80

	// Not virtual: the functions that the states and the slots call
	void  BounceForward();
	void  BounceBackward();
	void  BounceRight();
	void  BounceLeft();
	BOOL  TryPickUpPlayer();
	void  AdvanceDrawPosition();
	void  Bounce();
	void  UpdateCollisionQueries();
	void  ResolveSweptSphere();
	void  AddSweepQuery();
	float MoveForward();
	void  FaceTarget();
	void  ApproachSpeed(float targetSpeed);
	void  PushOutOfSphere(CollisionQuery * query, D3DVECTOR4 * sphere);
	void  StopAtSweepContact(CollisionQuery * query, D3DVECTOR4 * sphere);
	void  AimAtWanderPoint();
	void  MarkGroundHit();
	float WalkPath();
	void  PlaceFeet();
	void  MoveToDrawPosition();
	void  UpdateAnimation();
};

#endif
