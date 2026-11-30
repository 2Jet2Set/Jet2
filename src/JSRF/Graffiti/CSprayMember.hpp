/* JSRF Decompilation: JSRF/Graffiti/CSprayMember.hpp
Declarations for the object at 0x000EBD60 (see CSprayMember.cpp): the mission
object CSprayMember (vtable 0x001CEF20, 0x378 bytes), which the factory
0x000ECF50 makes for a mission object, and its sound callback RequestSpraySound.
*/

#ifndef CSPRAYMEMBER_HPP
#define CSPRAYMEMBER_HPP

#include "CSprayer.hpp" // CSpray, RequestSpraySound
#include "../Effect/FlyingPiece.hpp" // SpawnPieces
#include "../Actor/CTrailWalker.hpp" // NewAnimation
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

// The file FileGet(eFILETYPE_ENEMY, 0xC, 0, 0) returns: the models at 0x00,
// the table of the animations at 0x18 and the collision objects at 0x20
struct SprayMemberFile {
	Progress * *   models;       // 0x00
	BYTE           pad_0x04[0x14];
	AnimationTable * animation;    // 0x18
	BYTE           pad_0x1C[4];
	CollisionTreeNode * *       collisions;   // 0x20
};

// What the factory reads of the record of a mission object: a count and the
// entries that it hands to the members
struct SprayMemberRecords {
	BYTE     pad_0x00[0x0C];
	UINT     count;     // 0x0C
	DWORD *  entries;   // 0x10
};

// The member of a mission object that sprays four marks (the object of
// CSpray, the helper at 0xBC, which the constructor runs after it stores
// the vtable of CPathNode: a base, not a member)
struct CSprayMember : CActBase, CPathNode, CSpray {
	int                      state;          // 0x128, index of the state function in g_sprayMemberStates
	int                      counter;        // 0x12C
	BYTE                     pad_0x130[4];
	int                      index;          // 0x134, 0 to 3
	UINT                     column;      // 0x138, 0 to 2
	Progress * *             models;         // 0x13C
	Progress *               model;          // 0x140
	AnimationTable *           file;           // 0x144
	Motion *                  animation;      // 0x148
	Motion *                  animation2;     // 0x14C, 0 for none
	Motion *                   pose;           // 0x150
	float                    frame;      // 0x154, the frame of animation
	float                    frame2;      // 0x158, the frame of animation2
	float                    frame6_MAYBE;      // 0x15C
	float                    frame13_MAYBE;      // 0x160
	int                      markEffects[4];     // 0x164, handles of CEffectManager::CreateEffect
	D3DVECTOR4               marks[4];       // 0x174, the four marks of the model and the extent of each query
	UINT                     kinds[4];       // 0x1B4, 0 to 3, how each mark stands
	int                      topEffect;        // 0x1C4
	ColliderSphereQuery      bodies[4];      // 0x1C8
	ObjectCollisionNode *                   collision;      // 0x258
	ObjectCollisionEntry entry;          // 0x25C
	CollisionQuery           queries[4];     // 0x264
	int                      pointSprite;      // 0x374, a point of CPointRegistry and CMissionGeometry, -1 for none

	CSprayMember(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD * record_MAYBE);   // 0x000ECB50
	virtual ~CSprayMember();                                       // 0x000EBD60, scalar deleting destructor 0x000ECD90
	virtual void Exec0Default();                                   // 0x000ECDB0
	virtual void Exec1Default();                                   // 0x000ECE70
	virtual void DrawListDefault(unsigned phase);                // 0x000EBE70
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000EC0B0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	void State0();
	void State1();
	void State2();
	void State3();
	void State4();
	void State5();
	void PoseAnimations();
	void QueueCollision();
	void UpdateKinds();
	void FollowMarks();
	void Nop0Arg();
};

// The state functions, by state number (filled at start-up)
typedef void (CSprayMember::*SprayMemberState)();
extern SprayMemberState g_sprayMemberStates[8];

// Makes a member for each entry of the record of a mission object and hands
// the owner the sound callback
void __cdecl MakeSprayMembers(CFlock * owner, SprayMemberRecords * record);

#endif
