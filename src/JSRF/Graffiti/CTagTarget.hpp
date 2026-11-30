/* JSRF Decompilation: JSRF/Graffiti/CTagTarget.hpp
Declarations for the object at 0x000ED420 (see CTagTarget.cpp): the mission
object CTagTarget (vtable 0x001CEF68, 0xF0 bytes), which the factory
0x000EDA30 makes for a mission object.
*/

#ifndef CTAGTARGET_HPP
#define CTAGTARGET_HPP

#include "CSprayer.hpp" // ObjectCollisionEntry, CEffectManager, EnemyModel
#include "../Effect/FlyingPiece.hpp" // RotateCoord
#include "../Stage/CSysTagManager.hpp" // TagData, TagMarkSource, g_lpTagManager
#include "../Effect/CLensFlare.hpp" // Progress
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

// The file FileGet(eFILETYPE_ENEMY, 0x16, 0, 0) returns: the models at 0x00,
// the table of the animations at 0x18 and the collision objects at 0x20
struct TagTargetFile {
	Progress * *   models;       // 0x00
	BYTE           pad_0x04[0x14];
	AnimationTable * animation;    // 0x18
	BYTE           pad_0x1C[4];
	CollisionTreeNode * *       collisions;   // 0x20
};

// An entry of the record of a mission object (0x1C bytes): where it stands,
// how it faces and which kind it is (0, 1 or 2)
struct TagTargetRecord {
	D3DVECTOR  position;   // 0x00
	Angles angles;     // 0x0C
	UINT       kind;       // 0x18
};
struct TagTargetRecords {
	BYTE                 pad_0x00[0x0C];
	UINT                 count;     // 0x0C
	TagTargetRecord * entries;   // 0x10
};

// A mission object that stands at a place with a model, a collision object
// and a tag, and plays one animation when the player paints the tag
struct CTagTarget : CActBase, CPathNode {
	UINT                     kind;        // 0xBC, of the record
	int                      effect;      // 0xC0, a handle of CEffectManager::CreateEffect, -1 for none
	UINT                     id;          // 0xC4, the index of the record, for the kind 2
	Progress *               model;       // 0xC8
	EnemyModel *      painted;     // 0xCC, the model once the tag is painted
	Motion *                  animation;   // 0xD0
	Motion *                  animation2;  // 0xD4
	float                    frame;    // 0xD8, the frame of animation
	ObjectCollisionEntry entry;       // 0xDC
	int                      tag;         // 0xE4, -1 for none
	float                    tagFraction;    // 0xE8
	float                    tagGlowTo_MAYBE;    // 0xEC

	CTagTarget(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, TagTargetRecord * record, UINT index);   // 0x000ED7E0
	virtual ~CTagTarget();                                       // 0x000ED420, scalar deleting destructor 0x000EDA10
	virtual void Exec0Default();                                   // 0x000ED4D0
	virtual void Exec1Default();                                   // 0x000ED570
	virtual void DrawListDefault(unsigned phase);                // 0x000ED670
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000ED730
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0
};

// Makes a member for each entry of the record of a mission object
void __cdecl MakeTagTargets(CFlock * owner, TagTargetRecords * record);

#endif
