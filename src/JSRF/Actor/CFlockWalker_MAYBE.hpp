/* JSRF Decompilation: JSRF/Actor/CFlockWalker_MAYBE.hpp
Declarations for the object at 0x000F46B0 (see CFlockWalker_MAYBE.cpp): the mission
object CFlockWalker_MAYBE (vtable 0x001CF0E0, 0x3CC bytes), one of a flock that the
factory 0x000F4A50 makes for a mission object, derived from CPathEnemy.
*/

#ifndef CFLOCKWALKER_MAYBE_HPP
#define CFLOCKWALKER_MAYBE_HPP

#include "CPathEnemy.hpp" // CPathEnemy, EnemyModel, AnimationTable
#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

struct CFlockWalker_MAYBE : CPathEnemy {
	CFlockWalker_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000F4820
	virtual ~CFlockWalker_MAYBE();                                       // 0x000F4A30, scalar deleting destructor 0x000F4C60
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl FlockEventSound(int event, D3DVECTOR * position);

// Makes the flock of a mission object
void CreateFlock(CFlock * owner);

#endif
