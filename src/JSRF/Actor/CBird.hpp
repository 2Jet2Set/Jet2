/* JSRF Decompilation: JSRF/Actor/CBird.hpp
Declarations for the object at 0x000E1B00 (see CBird.cpp): the mission
object CBird (vtable 0x001CE840, 0x3CC bytes), one of a flock that the
factory 0x000E1E40 makes for a mission object, derived from CPathEnemy.
*/

#ifndef CBIRD_HPP
#define CBIRD_HPP

#include "CPathEnemy.hpp" // CPathEnemy, EnemyModel, AnimationTable
#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

struct CBird : CPathEnemy {
	CBird(CFlock * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000E1C10
	virtual ~CBird();                                       // 0x000E1E20, scalar deleting destructor 0x000E2050
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayBirdSound(int event, D3DVECTOR * soundPosition);

// Makes the flock of a mission object
void MakeBirdRoute(CFlock * owner);

#endif
