/* JSRF Decompilation: JSRF/Core/AnimationMachine.hpp
Declarations for the object at 0x000D0A80 (see AnimationMachine.cpp): the
animation state machine AnimationMachine of an enemy-like mission object, with a
table of 21 state functions.
*/

#ifndef ANIMATIONMACHINE_HPP
#define ANIMATIONMACHINE_HPP

#include "../Actor/CPathEnemy.hpp" // CFlock, PoseTreeAtTime, PoseTreeBlend, PoseTree, DistanceSquaredXZ
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

float __fastcall DistanceXZ(float * from, float * to);

// What the states read of the file at 0x58 of the machine (the models at 0x00)
struct AnimationFile {
	ProgressMesh ** models;   // 0x00, the mesh trees the poses are made for
	BYTE        pad_0x04[0x0C];
	DWORD       walkSpeed_MAYBE;
	DWORD       runSpeed_MAYBE;
	DWORD       jumpSpeed_MAYBE;
	DWORD       slideSpeed_MAYBE;
};

// The animation state machine (at least 0xA4 bytes; the vtable, if there is
// one, is not set by anything in this object). The state functions are the
// methods listed in g_stateHandlers by state number.
struct AnimationMachine {
	BYTE                pad_0x00[4];
	CFlock *      owner;       // 0x04
	BYTE                pad_0x08[0x28];
	D3DVECTOR           target;    // 0x30
	BYTE                pad_0x3C[0x1C];
	AnimationFile *  file;        // 0x58
	DWORD               moveSpeed;    // 0x5C, a word of the file
	BYTE                pad_0x60[8];
	Motion * *           animations;  // 0x68
	Motion *             animation;   // 0x6C
	Motion *             blend;       // 0x70, a second animation to blend with, NULL for none
	Motion *             overlay;     // 0x74
	Motion *              pose1;       // 0x78
	Motion *              pose2;       // 0x7C
	float               frame;       // 0x80
	float               blendFrame;    // 0x84, blend frame
	float               overlayFrame;    // 0x88
	float               blendWeight;    // 0x8C, blend weight
	float               approachFrame;    // 0x90
	int                 state;       // 0x94
	int                 previous;    // 0x98
	int                 phase;       // 0x9C, 0 starts the state, 1 plays it, 2 is done
	int                 second;      // 0xA0, plays into the second pose

	void PoseModel();
	void State0();
	void State1();
	void State2();
	void State3();
	void State4();
	void State5();
	void State6();
	void State7();
	void State8();
	void State9();
	void State10();
	void State11();
	void State12();
	void State13();
	void State14();
	void State15();
	void State16();
	void State17();
	void State18();
	void State19();
	void State20();
};

#endif
