/* JSRF Decompilation: JSRF/Effect/CTrailEffect.hpp
Declarations for the object at 0x000DAC90 (see CTrailEffect.cpp): the action
CTrailEffect (vtable 0x001CE6F8, at least 0x97C bytes) that keeps a ring of
effects, made by MakeTrailAction and fed by the machine CStopWalker_MAYBE.
*/

#ifndef CTRAILEFFECT_HPP
#define CTRAILEFFECT_HPP

#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, g_missionPlayer, vDistSquared, CEffectManager
#include "../Player/CPlayer.hpp" // ColliderSphereQuery
#include "../Mission/CMissionGeometry.hpp" // vAddProd
#include "../Stage/CSysColiManager.hpp" // SegmentStageHit, SegmentObjectHit

// One effect of the ring: where it is, how it moves and the handle that
// CEffectManager::CreateEffect gave (0x1C bytes)
struct RingEffect {
	D3DVECTOR position;  // 0x00
	D3DVECTOR velocity;  // 0x0C
	int       handle;    // 0x18
};

struct CTrailEffect : CActBase {
	int                 state;       // 0x44, 3 stops it
	DWORD               flags;       // 0x48, bit 0: the effects are over
	int                 counter_MAYBE;    // 0x4C
	RingEffect  effects[0x3C]; // 0x50
	UINT                head;        // 0x6E0, where the next effect goes
	UINT                tail;        // 0x6E4, the oldest one
	int                 toggle;      // 0x6E8, every second frame an effect is made
	D3DVECTOR           hit;         // 0x6EC, where the last segment touched the stage
	CollisionQuery      query;       // 0x6F8
	ColliderSphereQuery spheres[0x10]; // 0x73C, the collider is at +8 of each

	CTrailEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);  // 0x000DAC90
	virtual ~CTrailEffect();                             // 0x000DAD60, scalar deleting destructor 0x000DB310
	virtual void Exec0Default();                         // 0x000DB330
	virtual void Exec1Default();                         // 0x000DB3D0

	void Stop();
	void SetNextEffect(D3DVECTOR * a, D3DVECTOR * b);
	void EmitEffect();
	void UpdateEffects();
	void QueueEffectQueries();
	void TestLastSegment();
};

void __cdecl MakeTrail(D3DVECTOR * position, D3DVECTOR * direction);

// Makes the action and hands it two points
int __cdecl MakeTrailAction(D3DVECTOR * a, D3DVECTOR * b);

#endif
