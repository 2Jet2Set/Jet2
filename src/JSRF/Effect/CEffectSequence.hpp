/* JSRF Decompilation: JSRF/Effect/CEffectSequence.hpp
Declarations for the object at 0x000F2090 (see CEffectSequence.cpp): the state
machine CEffectSequence (vtable 0x001CF040, 0xAC bytes) of the mission object, a
sibling of CFlockState_MAYBE (MissionMachine) on the abstract base CMissionMachine_MAYBE. It
runs the four effects/animations of the model of the object with the vtable
0x001CF02C (CEffectBody) from a table of 32 states.
*/

#ifndef CEFFECTSEQUENCE_HPP
#define CEFFECTSEQUENCE_HPP

#include "../Mission/MissionMachine.hpp" // CMissionMachine_MAYBE, CFlock
#include "CLensFlare.hpp" // Progress
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Actor/CPathEnemy.hpp" // AnimationTable
#include "CEffectBody.hpp"
#include "CRibbon.hpp" // CRibbon, CreateRibbon
#include "../Player/RailModel.hpp" // CRailSlider, MakeRailSlider
#include "../Event/Action.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// What the state machine reads of the object with the vtable 0x001CF02C (made
// together with it by the factory 0x000F1FC0, CEffectBody defines the rest)

struct CEffectSequence : CMissionMachine_MAYBE {
	CFlock *   owner;       // 0x04
	int              state;       // 0x08
	int              counter;     // 0x0C
	int              unused_0x10;
	int              next;        // 0x14, the state that follows the pause of state 1
	int              kinds[4];    // 0x18, per effect: 0 off, 1 starting, 2 running, 3 stopping
	int              kinds2[2];   // 0x28, the same for the two other animations
	UINT step;    // 0x30, the step of the sequence
	int effectIndex;    // 0x34, the effect of the step
	int              effects[12]; // 0x38, handles of CEffectManager::CreateEffect, three per effect
	int firstEffect;    // 0x68, the first of the two effects that run
	int secondEffect;    // 0x6C, the second
	int              ribbons[4];  // 0x70, ids of the CRibbon that CreateRibbon made
	CEffectBody *   body;        // 0x80
	int              sounds[4];   // 0x84, handles of the sounds, -1 for none
	int              sounds2[4];  // 0x94
	int              sounds3[2];  // 0xA4

	CEffectSequence(CFlock * owner);                         // 0x000F2710
	virtual ~CEffectSequence();                                    // 0x000F2770, scalar deleting destructor 0x000F2BF0
	virtual void Exec0();                                    // 0x000F2C10
	virtual void Exec1() {}

	void State0();
	void State1();
	void State3();
	void State4();
	void State7();
	void State9();
	void State10();
	void State13();
	void State15();
	void State16();
	void State19();
	void State21();
	void State22();
	void State25();
	void State27();
	void State28();
	void State31();
	void PlaceEffect(int index, BOOL create);
	void Shoot(int index);
	void MoveEffects();
	void State5();
	void State11();
	void State17();
	void State23();
	void State29();
	void SetEffectKind(int index, BOOL finish);
	void SetAnimationKind(int index, BOOL finish);
	void State2();
	void State6();
	void State8();
	void State12();
	void State14();
	void State18();
	void State20();
	void State24();
	void State26();
	void State30();
};

typedef void (CEffectSequence::*EffectSequenceState)();

#endif
