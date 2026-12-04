/* JSRF Decompilation: JSRF/Actor/CHiddenBird_MAYBE.hpp
Declarations for the object at 0x000E2070 (see CHiddenBird_MAYBE.cpp): the mission
object CHiddenBird_MAYBE (vtable 0x001CE980, 0x3D0 bytes), one of a flock that the
factory 0x000E27F0 makes for a mission object, derived from CPathEnemy.
*/

#ifndef CHIDDENBIRD_MAYBE_HPP
#define CHIDDENBIRD_MAYBE_HPP

#include "CPathEnemy.hpp" // CPathEnemy, EnemyModel, AnimationTable
#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

struct CHiddenBird_MAYBE : CPathEnemy {
	int hitState_MAYBE;   // 0x3CC, 0 once the flock has been hit, set again by Reset

	CHiddenBird_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000E2260
	virtual ~CHiddenBird_MAYBE();                                       // 0x000E2470, scalar deleting destructor 0x000E2A00
	virtual void Reset();                                       // 0x000E2490
	virtual void HandleContacts();                                       // 0x000E24B0
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayHiddenBirdSound_MAYBE(int event, D3DVECTOR * soundPosition);

// Makes the flock of a mission object
void MakeHiddenBirds_MAYBE(CFlock * owner);

#endif
