/* JSRF Decompilation: JSRF/Stage/TouchTrigger.hpp
Declarations for the object at 0x000C6B90 (see TouchTrigger.cpp): the mission
objects that wait for the player to touch them. CTouchTrigger (vtable
0x001CE078, 0x70 bytes) is their base; CTouchTriggerLong, CTouchTriggerShort, CTouchTriggerLong2
and CTouchTriggerShort2 are four kinds of it that differ in the effect, the lifetime
and the sphere of the collider.
*/

#ifndef TOUCHTRIGGER_HPP
#define TOUCHTRIGGER_HPP

#include "../Player/CPlayer.hpp" // CPlayer, ColliderSphereQuery
#include "CSysTagManager.hpp" // CEffectManager
#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState
#include "../../MUSASHI/MMatrix.hpp"

struct CTouchTrigger : CActBase {
	int                 handle;   // 0x44, the effect that CEffectManager::CreateEffect started
	int                 counter;  // 0x48, frames left
	ColliderSphereQuery query;    // 0x4C, the collider is at 0x54

	CTouchTrigger(CActBase * lpParent, eACTID ActID, eACTFLAG Flags) : CActBase(lpParent, ActID, Flags) {}
	virtual ~CTouchTrigger();                                // 0x000C6B90, scalar deleting destructor 0x000C71F0
	virtual void Exec0Default();                            // 0x000C6BF0
};

struct CTouchTriggerLong : CTouchTrigger {
	CTouchTriggerLong(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position); // 0x000C6C40
};

struct CTouchTriggerShort : CTouchTrigger {
	CTouchTriggerShort(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position); // 0x000C6D60
};

struct CTouchTriggerLong2 : CTouchTrigger {
	CTouchTriggerLong2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position); // 0x000C6E70
};

struct CTouchTriggerShort2 : CTouchTrigger {
	CTouchTriggerShort2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position); // 0x000C6F90
};

void MakeMissionObject(CActBase * parent, D3DVECTOR * position, UINT kind);

#endif
