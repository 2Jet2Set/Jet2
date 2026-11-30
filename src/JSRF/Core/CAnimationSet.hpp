/* JSRF Decompilation: JSRF/Core/CAnimationSet.hpp
Declarations for the object at 0x000E34F0 (see CAnimationSet.cpp): the action
CAnimationSet (vtable 0x001CECD8, 0x60 bytes) that plays four animations.
*/

#ifndef CANIMATIONSET_HPP
#define CANIMATIONSET_HPP

#include "../Actor/CPathEnemy.hpp" // Progress, CEffectManager, g_lpActMan
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

void __cdecl EndEffect(int handle);

struct CAnimationSet : CActBase {
	Progress ** models;     // 0x44, four models
	Motion * *    animations; // 0x48, the animation of each
	float       frames[4];  // 0x4C, the frame of each
	int         sound;      // 0x5C, the handle of the sound that CEffectManager::CreateEffect started

	CAnimationSet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);   // 0x000E34F0
	virtual ~CAnimationSet();                                       // 0x000E35A0, scalar deleting destructor 0x000E3700
	virtual void Exec0Default();                                   // 0x000E3600
	virtual void DrawListDefault(unsigned phase);                // 0x000E3640
	virtual void DrawListFreezeCam(unsigned phase);              // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0
};

// Makes the action
void MakeAnimationSet(CActBase * lpParent);

#endif
