/* JSRF Decompilation: JSRF/Sound/CSoundTrail.hpp
Declarations for the object at 0x000DA1E0 (see CSoundTrail.cpp): the action
CSoundTrail (vtable 0x001CE658, 0x6C4 bytes) that leaves a trail of points
and plays the sound along it.
*/

#ifndef CSOUNDTRAIL_HPP
#define CSOUNDTRAIL_HPP

#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, g_missionPlayer, vDist, IsSoundPlaying, MissionRecord, vDistSquared
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/CPlayer.hpp" // ColliderSphereQuery
#include "../Mission/CMissionGeometry.hpp" // vAddProd
#include "../Stage/CPointRegistry.hpp" // vNormalized
#include "../../MUSASHI/MMatrix.hpp"

// One point of the trail: where it is and how far its sound got (0 and 1: in
// use, 2: free, 4: finished)
struct TrailPoint {
	D3DVECTOR position;  // 0x00
	UINT      state;     // 0x0C
};

// The parts of the hit records of CSysColiManager::NearestContact that the trail
// reads (a stage hit, an object hit): the point and the normal
// Layout: stand-in (a view with pads over the collision manager's stage hit record, holding the two fields the trail reads)
struct TrailStageHit {
	BYTE      pad_0x00[0x2C];
	D3DVECTOR point;     // 0x2C
	BYTE      pad_0x38[0x10];
	D3DVECTOR normal;    // 0x48
};
// Layout: stand-in (a view with pads over the collision manager's object hit record, holding the two fields the trail reads)
struct TrailObjectHit {
	BYTE      pad_0x00[0x50];
	D3DVECTOR point;     // 0x50
	BYTE      pad_0x5C[0x10];
	D3DVECTOR normal;    // 0x6C
};

struct CSoundTrail : CActBase {
	int                 state;       // 0x44, 0 lays the trail, 1 waits, 3 ends
	DWORD               flags_MAYBE;    // 0x48
	int                 counter;     // 0x4C
	D3DVECTOR           direction;   // 0x50, normalized, with y cleared
	UINT                head;        // 0x5C, where the next point goes
	UINT                tail;        // 0x60, the oldest point
	TrailPoint   points[0x3C]; // 0x64
	CollisionQuery      query;       // 0x424
	ColliderSphereQuery spheres[0x10]; // 0x468, the collider is at +8 of each
	D3DVECTOR           segmentFrom;   // 0x6A8, the segment that is tested against the stage
	D3DVECTOR           segmentTo;   // 0x6B4
	int                 handle;      // 0x6C0, the sound that RequestSound started

	CSoundTrail(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual ~CSoundTrail();                             // 0x000DA360, scalar deleting destructor 0x000DA6E0
	virtual void Exec0Default();                         // 0x000DA8D0
	virtual void Exec1Default();                         // 0x000DA700, a tail call of 0x000DA3E0

	void AddTrailPoint();
	int  PickTrailPoint();
	void UpdateTrail();
};

// Makes the trail at a place, going in a direction
void __cdecl MakeTrail(D3DVECTOR * position, D3DVECTOR * direction);

#endif
