/* JSRF Decompilation: JSRF/Player/CManikin.hpp
Declarations for the object at 0x000E5450 (see CManikin.cpp): the
component CManikin (vtable 0x001CED80, 0x184 bytes) of a mission object, a
state machine with a model, three collision probes and a tag, derived from
CMissionComponent_MAYBE. The factory 0x000E6820 makes it and stores it in the mission
object (0xD4).
*/

#ifndef CMANIKIN_HPP
#define CMANIKIN_HPP

#include "../Actor/CPathEnemy.hpp" // EnemyModel, EnemyContact, AddManagerPoint
#include "../Actor/CRouteWalker.hpp" // CMissionComponent_MAYBE, CFlock
#include "../Mission/MissionObjectManager.hpp" // MissionRecord, g_missionPlayer, g_missionGeometry
#include "../Stage/CSysTagManager.hpp" // g_lpTagManager, TagData
#include "../Effect/CLensFlare.hpp" // CollisionQuery
#include "CPlayer.hpp" // ColliderSphereQuery
#include "PlayerHelpers.hpp" // vDiff, vNorm, vVecProd, vDot, vAdd
#include "../../MUSASHI/MMatrix.hpp"
#include "Motion.hpp"

void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
void __fastcall RotateCoord(int * angles, int ignored);

// The file FileGet(eFILETYPE_ENEMY, 0x17, 0, 0) returns: the models at 0x00 and
// the table of the animations at 0x18
struct ManikinFile {
	EnemyModel * *  models;      // 0x00
	BYTE                   pad_0x04[0x14];
	Motion * *              animations;  // 0x18
};

struct CManikin : CMissionComponent_MAYBE {
	CFlock *      owner;       // 0x04
	int                 state;       // 0x08, index in g_manikinStateList
	BYTE                pad_0x0C[4];
	int                 counter;     // 0x10
	D3DVECTOR           position;    // 0x14
	BYTE                pad_0x20[0x0C];
	float               light;       // 0x2C, from LightStack::LightValue
	int                 animation;   // 0x30, index in g_manikinAnimationStates
	int                 phase;       // 0x34, 0 starts the animation, 1 plays it, 2 is done
	int                 heading;     // 0x38
	int                 angle;       // 0x3C
	D3DVECTOR           velocity;    // 0x40
	int                 point;       // 0x4C
	float               distance;    // 0x50, the distance from the mission object to the component (LateUpdate_MAYBE)
	EnemyModel * model;       // 0x54
	Motion * *           animations;  // 0x58
	Motion *             clip;        // 0x5C
	float               frame;       // 0x60
	ColliderSphereQuery body;        // 0x64
	CollisionQuery      queries[3];  // 0x88
	D3DVECTOR           probes[3];   // 0x154
	int                 tag;         // 0x178
	float               tagFraction; // 0x17C, how much of the tag is sprayed (UpdateTag), drawn on the model
	float               tagGlowTo_MAYBE;   // 0x180

	CManikin(CFlock * owner);                        // 0x000E5FF0
	virtual ~CManikin();                                   // 0x000E6100, scalar deleting destructor 0x000E68E0
	virtual void Update();                                   // 0x000E6180
	virtual void LateUpdate_MAYBE();                                   // 0x000E6900
	virtual void Draw(unsigned phase);                   // 0x000E5450

	// The states that g_manikinStateList lists by number
	void State0();
	void WaitTimeout();
	void WaitTimeout2();
	void StartWaitTimeout2();
	void StartWaitTimeout();
	// The animations that g_manikinAnimationStates lists by number
	void Animation0();
	void Animation1();
	void Animation2();
	void Animation3();
	void Animation4();
	void Animation5();
	void Animation6();
	void Animation7();
	void Animation8();
	void Animation9();
	void Animation10();
	void Animation11();
	void Animation12();
	// The turns that pick the state from the contact (0x000E6590)
	void TurnAhead(EnemyContact * hit);
	void TurnBehind(EnemyContact * hit);
	void TurnSideBehind(EnemyContact * hit);
	void TurnSideAhead(EnemyContact * hit);
	void QueueQueries();
	BOOL PushOutOfContacts(CollisionQuery * query, D3DVECTOR * position);
	void KnockAheadSlow();
	void KnockAheadFast();
	void KnockBehindSlow();
	void KnockBehindFast();
	void KnockSideBehind();
	void KnockSideAhead();
	void ReactToContact();
	void ResolveProbes();
	void Fall();
	void GetUp();
};

typedef void (CManikin::*ManikinState)();
extern ManikinState g_manikinStateList[16];
extern ManikinState g_manikinAnimationStates[13];

// The factory (0x000E6820): makes the component of a mission object
void __cdecl MakeManikin(CFlock * object, MissionRecord * record);

#endif
