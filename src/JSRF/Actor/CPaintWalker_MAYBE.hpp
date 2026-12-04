/* JSRF Decompilation: JSRF/Actor/CPaintWalker_MAYBE.hpp
Declarations for the object at 0x000E7EC0 (see CPaintWalker_MAYBE.cpp): the sound
helper of the owner and the mission object CPaintWalker_MAYBE (vtable 0x001CEE44,
0x2E0 bytes), a copy of CBouncingWalker (CBouncingWalker.hpp) with its own fields
from 0xE8, derived from CPointWalker.
*/

#ifndef CPAINTWALKER_MAYBE_HPP
#define CPAINTWALKER_MAYBE_HPP

#include "CBouncingWalker.hpp" // CBouncingWalker, CPointWalker, WalkPoint, SegmentHits, FindHitWithFlags

// The sound callback that the factory stores in the owner (0x000E7EC0), the
// counterpart of PlayKindSound
int __cdecl RequestWalkerSound(UINT id, D3DVECTOR * position);

void PoseTreeAdded(struct ProgressMesh * root, struct Motion * dst, int frame, struct Motion * a, float timeA, struct Motion * b, float timeB);

struct CPaintWalker_MAYBE : CPointWalker {
	BYTE                    pad_0x78[0x30];
	float                   cornerFalls[4];    // 0xA8
	BYTE                    pad_0xB8[0x10];
	int                     turn;       // 0xC8
	BYTE                    pad_0xCC[4];
	D3DVECTOR4              position4;      // 0xD0, the model's place in view space
	int                     fade;           // 0xE0
	// Layout: stand-in (a float speed declared as a DWORD and read through casts)
	DWORD                   lastSpeed;       // 0xE4, the speed of the owner in the last frame
	Progress * *            models;         // 0xE8
	Motion * *               animations;     // 0xEC
	Motion *                  pose;           // 0xF0
	float                   frame;          // 0xF4
	float                   moveBlend;       // 0xF8, the weight of animation 1 (the speed)
	float                   turnBlend;       // 0xFC, the weight of animation 2 (the turn)
	float                   idleFrame_MAYBE;      // 0x100
	ColliderSphere *        collider;       // 0x104
	ColliderSphere *        shape;          // 0x108
	ObjectCollisionNode *                  collision;      // 0x10C
	CollisionQuery          queries[4];     // 0x110
	ColliderSphereQuery     body;           // 0x220
	D3DVECTOR               bounds[8];      // 0x244
	ObjectCollisionEntry entry;         // 0x2A4
	int                     tag;            // 0x2AC
	float                   tagFraction;      // 0x2B0
	float                   tagGlowTo_MAYBE;      // 0x2B4
	int                     point;          // 0x2B8
	int                     cornerEffects[4];     // 0x2BC
	int                     sound;         // 0x2CC
	int                     cornerSounds[4];      // 0x2D0

	CPaintWalker_MAYBE(CFlock * owner);                         // 0x000E7F50
	virtual ~CPaintWalker_MAYBE();                                    // 0x000E8170, scalar deleting destructor 0x000E91E0
	virtual void Draw(unsigned phase);                    // 0x000E8280
	virtual void DrawEvent_MAYBE(unsigned phase);                    // 0x000E8500
	virtual void State0();                                    // 0x000E86F0
	virtual void State1();                                    // folded into 0x000D6A00
	virtual void State2();                                    // folded into 0x000D7950
	virtual void Animate_MAYBE();                                    // 0x000E9200
	virtual void Settle_MAYBE();                                    // 0x000E92B0

	void SlideAway();
	void BlowUp();
	void State9();                                              // folded into 0x000D6C50
	void QueueCollision();
	void SettleCorners();
	void WalkToPlayer();                                        // 0x000E90A0
	BOOL IsOnRoute(BOOL updateIndex);                           // folded into 0x000D7540
	void ChasePlayer();
	void BlendAnimations();
};

// The factory (0x000E9150): makes the object for a mission object
void __cdecl MakePaintWalker_MAYBE(CFlock * object, MissionRecord * record);

#endif
