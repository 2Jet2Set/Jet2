/* JSRF Decompilation: JSRF/Stage/CStageObjectSet.hpp
Declarations for the object at 0x000B4FD0 (the action with vtable 0x001CD910,
CStageObjectSet): a set of placed stage objects that each pose their model, take
part in the collision manager and make further objects of their own. The same
shape as CSparks (CSparks), made from an array of placements.
*/

#ifndef CSTAGEOBJECTSET_HPP
#define CSTAGEOBJECTSET_HPP

#include "../Effect/CSparks.hpp" // MakeStageObjects, StageObjectPlacement, CEffectManager, Progress
#include "CSysTagManager.hpp" // CEffectManager
#include "CMotionStageObjects.hpp" // ObjectCollisionNode, MotionEntryUpdate, ObjectCollisionEntry
#include "../Actor/CSwingDoors_MAYBE.hpp" // Motion
#include "CStageHitObject.hpp" // CStageHitObject, made one by one for the children of kind 6
#include "../Files/SaveData.hpp"      // g_SaveData
#include "../../MUSASHI/MMatrix.hpp"

// The callers pass a second argument 0 to GetRotationCoord and RotateCoord,
// which both ignore it.
void GetRotationCoord(int * out, int unused);
void __fastcall RotateCoord(int * angles, int unused);

// Takes the key of a model (cdecl); the constructor asks it for every record
int IsNestedSetModel(UINT modelKey);

// Record of the stage object file (FileGet(eFILETYPE_STAGEOBJ, file, 5, 5))
// that the placement selects (0x78 bytes)
struct StageItemRecord {
	int       modelKey;      // 0x00, FileGet kind 2, -1 for none
	int       motionKey;     // 0x04, FileGet kind 3, -1 for none
	int       collisionKey;  // 0x08, FileGet kind 4, -1 for none
	DWORD     flags;
	D3DVECTOR offset;        // 0x10, where the model sits relative to the placement
	float     angles[3];     // 0x1C, degrees
	int       children[16];  // 0x28, ids of further stage objects that this one makes, -1 for none
	float     startFrame;      // the frame the motion starts at
	float     speed;      // speed of the motion
	DWORD     effectKey;
	DWORD     unused_0x74;
};

// One placed object (0x248 bytes)
struct StageItem {
	BOOL                  active;          // 0x00
	DWORD                 pad_0x04[2];
	int                   state;        // state: 0 sets up, 3 runs
	int                   kind;        // 0 or 1, selects the update and draw code
	StageObjectPlacement placement;       // 0x14
	StageItemRecord    record;          // 0x3C
	int                   regionHandle;        // handle from CStageRegions::FindRegion, -1 for none
	float                 regionValue;        // from CStageRegions::GetRegionValue, becomes the alpha of the models
	int                   visible;
	D3DVECTOR             translation;     // 0xC0, where the model is drawn
	int                   rotation[3];     // 0xCC
	D3DVECTOR             facing;        // the direction the placement faces (record.modelKey 0x852)
	D3DVECTOR             aheadPoint;        // the point 127 units ahead
	Progress *            model;           // 0xF0, FileGet kind 2
	Progress *            secondModel;        // second model
	int                   handles[16];     // 0xF8, tags in CEffectManager, -1 for none
	int                   touching_MAYBE;
	UINT                  colliderCount;   // 0x13C
	UINT *                colliders;       // 0x140, one per collision file
	Motion *  motion;       // motion
	float                 frame;           // 0x148, frame of the motion
	float                 speed;       // its speed
	Motion *  motionA;       // motions of the model 0x86E
	Motion *  motionB;
	float                 frameA;        // 0x158, frame of motionA
	float                 frameB;        // 0x15C, frame of motionB
	float                 frameACopy;       // copy of frameA
	DWORD                 unused_0x164;
	float                 speedA;       // speed of motionA
	float                 speedB;       // speed of motionB
	float                 poseMatrix[16];   // 0x170, the pose when drawing
	int                   visibility;       // result of TestModelVisible
	float                 depth;       // its depth, becomes m_fZ
	float                 matrix[16];      // 0x1B8
	eACTID                childActions[16]; // 0x1F8, the actions made for the children
	// Layout: stand-in (the collision file's pointer held as a word and cast at each use)
	DWORD                 collisionFile;       // collision file, then the action the factory returned
	ObjectCollisionNode * collisionObject;     // its collision object
	ObjectCollisionEntry collisionEntry;    // registered each frame with CSysColiManager
};

// The action with vtable 0x001CD910
struct CStageObjectSet : CActBase {
	StageItem * items; // 0x44
	UINT               count; // 0x48

	CStageObjectSet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CStageObjectSet();
	virtual void Exec0Default();                           // 0x000B5E70
	virtual void DrawListDefault(unsigned phase);        // 0x000B5EB0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void UpdateKind0Item(UINT index);
	void UpdateKind1Item(UINT index);
};

// The update functions of the two kinds of item (kind), called with the
// index of the item by Exec0Default: 0x000B6760 and 0x000B6ED0
typedef void (CStageObjectSet::* StageItemUpdate)(UINT index);
extern StageItemUpdate g_itemUpdateMethods[2];

#endif
