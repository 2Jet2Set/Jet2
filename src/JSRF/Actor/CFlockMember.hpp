/* JSRF Decompilation: JSRF/Actor/CFlockMember.hpp
Declarations for the object at 0x000D4470 (see CFlockMember.cpp): the
mission object CFlockMember (vtable 0x001CE478, 0x3D0 bytes), one of a flock
that the factory 0x000D4F40 makes for a mission object, derived from
CPathEnemy.
*/

#ifndef CFLOCKMEMBER_HPP
#define CFLOCKMEMBER_HPP

#include "CPathEnemy.hpp" // CPathEnemy, EnemyModel, AnimationTable
#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

struct CFlockMember : CPathEnemy {
	int hitState_MAYBE;   // 0x3CC, 0 once the flock has been hit, set again by Reset

	CFlockMember(CFlock * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000D4590
	virtual ~CFlockMember();                                       // 0x000D47B0, scalar deleting destructor 0x000D5150
	virtual void Reset();                                       // 0x000D47D0
	virtual void Start_MAYBE();                                       // 0x000D47F0
	virtual void HandleContacts();                                       // 0x000D4860
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayFlockSound(int event, D3DVECTOR * position);

// Makes the flock of a mission object
void MakeFlock(CFlock * owner);

#endif
