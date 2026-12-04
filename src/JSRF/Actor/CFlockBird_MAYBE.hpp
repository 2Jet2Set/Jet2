/* JSRF Decompilation: JSRF/Actor/CFlockBird_MAYBE.hpp
Declarations for the object at 0x000E3090 (see CFlockBird_MAYBE.cpp): the mission
object CFlockBird_MAYBE (vtable 0x001CEBA0, 0x3CC bytes), one of a flock that the
factory 0x000E32C0 makes for a mission object, derived from CPathEnemy.
*/

#ifndef CFLOCKBIRD_MAYBE_HPP
#define CFLOCKBIRD_MAYBE_HPP

#include "CPathEnemy.hpp" // CPathEnemy, EnemyModel, AnimationTable
#include "CRouteWalker.hpp" // CRouteWalker, RouteWalkerParams
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

struct CFlockBird_MAYBE : CPathEnemy {
	CFlockBird_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000E30E0
	virtual ~CFlockBird_MAYBE();                                       // 0x000E32A0, scalar deleting destructor 0x000E34D0
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayFlockBirdSound_MAYBE(int event, D3DVECTOR * soundPosition);

// Makes the flock of a mission object
void MakeFlockBirds_MAYBE(CFlock * owner);

#endif
