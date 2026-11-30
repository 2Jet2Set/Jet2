/* JSRF Decompilation: JSRF/Actor/ThrownShot.hpp
Declarations for the object at 0x000E69E0 (see ThrownShot.cpp): the action
CThrownShot (vtable 0x001CEDA0, 0x5B0 bytes), a thrown object that moves in
a straight line, derived from CActBase. The object continues after
0x000E6F6F; the members that are defined there are only declared.
*/

#ifndef THROWNSHOT_HPP
#define THROWNSHOT_HPP

#include <string.h>
#include "CPathEnemy.hpp" // EnemyModel, Progress
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry, vAddProd
#include "../Mission/MissionObjectManager.hpp" // g_missionPlayer, g_missionGeometry
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Effect/CLensFlare.hpp" // CollisionQuery
#include "../Player/PlayerHelpers.hpp" // StopSound
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../../MUSASHI/MMatrix.hpp"

void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
void __cdecl SpawnThrownShot(D3DVECTOR * position, D3DVECTOR * normal, int id);

struct CThrownShot : CActBase {
	D3DVECTOR           place;      // 0x44, the place of the object
	D3DVECTOR           movedPlace;      // 0x50, the place after the move
	D3DVECTOR           segmentStart;      // 0x5C, the start of the segment of the move
	D3DVECTOR           segmentEnd;      // 0x68, its end
	D3DVECTOR           direction;      // 0x74, the direction
	float               speed;      // 0x80, the speed
	int                 angles[3];     // 0x84, of the direction
	int                 segmentAngles[3];   // 0x90, a copy
	int                 state;         // 0x9C, index in g_thrownShotStates
	DWORD               contactFlags;      // 0xA0, bit 1: the sphere touched something
	int                 counter;       // 0xA4
	D3DVECTOR           trail[95];     // 0xA8
	int                 trailIndex;     // 0x51C
	float               wobble;     // 0x520, the wobble
	int                 wobbleAngle;     // 0x524
	int                 wobbleRoll_MAYBE;     // 0x528, a random start
	int                 objectId;      // 0x52C
	float               fade;     // 0x530, a fade
	Progress *          bodyModel;     // 0x534
	Progress *          headModel;     // 0x538
	Progress *          segmentModel;     // 0x53C
	Progress *          endModel;     // 0x540
	CollisionQuery      query;         // 0x544
	ColliderSphereQuery body;          // 0x588
	int                 handle;        // 0x5AC

	CThrownShot(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction, int objectId);   // 0x000E69E0
	virtual ~CThrownShot();                                       // 0x000E6C30, scalar deleting destructor 0x000E7450
	virtual void Exec0Default();                                   // 0x000E7470
	virtual void Exec1Default();                                   // 0x000E7540
	virtual void DrawListDefault(unsigned phase);                // 0x000E7550
	virtual void DrawListFreezeCam(unsigned phase);              // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	// The states that g_thrownShotStates lists by number
	void State0();
	void State1();
	void State2();
	void State3();
	void State4();
	void Nop0Arg();
	void QueueMoveQueries();
	void StopAtContact();
	void DrawTrail();
	void MoveTowardPlayer();
};

typedef void (CThrownShot::*ThrownShotState)();
extern ThrownShotState g_thrownShotStates[6];

#endif
