/* JSRF Decompilation: JSRF/Player/RailModel.hpp
Declarations for the object at 0x000F3E60 (see RailModel.cpp): the action
CRailSlider (vtable 0x001CF098), a model drawn at a place with a collider and
a sound, derived from CActBase, that follows a rail of the stage. The object
is complete (0x000F3E60-0x000F46AB).
*/

#ifndef RAILMODEL_HPP
#define RAILMODEL_HPP

#include "../Effect/CLensFlare.hpp" // Progress, CollisionQuery
#include "CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Actor/CPathEnemy.hpp" // AnimationTable
#include "PlayerHelpers.hpp" // StopSound
#include "../Stage/CPointRegistry.hpp" // vNormalized
#include "../Mission/CMissionGeometry.hpp" // PathWalker, CMissionGeometry
#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, g_missionPlayer
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../Event/Action.hpp"
#include "Motion.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// A rail followed by the action: the walker of WalkPath (CMissionGeometry), 0x20
// bytes. The records that CSysColiManager::FindRails finds near a segment
// have the same layout (distance from the segment at 0x1C).
struct RailWalker : PathWalker {
	float distance; // 0x1C
};
struct CRailSlider : CActBase {
	UINT                state;         // 0x44, the state: an index of g_railSliderStates
	D3DVECTOR           position;      // 0x48
	D3DVECTOR           target;        // 0x54, the search ahead, then the walker's place
	int                 angle;         // 0x60
	D3DVECTOR           direction;     // 0x64, normalized
	int                 counter;       // 0x70, frames in the state
	RailWalker          rail;          // 0x74, the rail it moves along
	Progress *          model;         // 0x94
	Motion *             animation;     // 0x98
	float               frame;         // 0x9C
	CollisionQuery      railQuery;     // 0xA0
	ColliderSphereQuery body;          // 0xE4
	int                 handle;        // 0x108, a sound (StopSound)

	CRailSlider(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);   // 0x000F3E60
	virtual ~CRailSlider();                                       // 0x000F3F70, scalar deleting destructor 0x000F4460
	virtual void Exec0Default();                                   // 0x000F4480
	virtual void Exec1Default();                                   // 0x000F44E0
	virtual void DrawListDefault(unsigned phase);                // 0x000F3FE0
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000F4050
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	// The five states (table at 0x0021B2DC, in the order of Exec0Default)
	void State0();
	void State1();
	void State2();
	void State3();
	void State4();

	void UpdateCollider();
	void SearchRail();
	void FollowRail();
	GrindPathHit * NearestPathHit(GrindPathHits * hits);
	BOOL FindRail();
};

// Spawns the action at a position with a direction
void __cdecl MakeRailSlider(D3DVECTOR * position, D3DVECTOR * direction);

struct RailSliderFile {
	Progress * *   models;       // 0x00
	BYTE           pad_0x04[0x14];
	AnimationTable * animation;    // 0x18
};

#endif
