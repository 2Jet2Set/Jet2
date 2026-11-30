/* JSRF Decompilation: JSRF/Actor/CStageCarObject.hpp
Declarations for the object at 0x000BB4C0 (the action with vtable
0x001CDA60, CStageCarObject): one placed stage object of kind 10 (an object of
the car object file, FileGet type 7) that CStageSpawnGroup makes. A model at its
placement with a collision file, and, when the record names one, a tag whose
paint it draws.
*/

#ifndef CSTAGECAROBJECT_HPP
#define CSTAGECAROBJECT_HPP

#include "../Effect/CShards.hpp" // Progress, TestModelVisible, PlayObjectSound, RotateCoord
#include "../Stage/CMotionStageObjects.hpp" // ObjectCollisionNode
#include "../Stage/CSysTagManager.hpp" // g_lpTagManager, CSysTagManagerChild
#include "../../MUSASHI/MMatrix.hpp"

// Record of the car object file (FileGet type 7, kind 7, entry 2, 0x20 bytes)
struct StageCarRecord {
	DWORD unused_0x00;
	int   modelKey;    // 0x04, FileGet kind 2, also the key of the collision file (kind 5)
	DWORD unused_0x08;
	int   effect;    // handed to PlayObjectSound
	DWORD unused_0x10;
	float radius;      // 0x14, 0 to take the radius of the model
	float radiusScale;    // scale of the radius for the collision sphere
	DWORD unused_0x1C;
};

// The action with vtable 0x001CDA60 (0x1BC bytes)
struct CStageCarObject : CActBase {
	UINT                     flags;        // 0x44, 0x40000000 when the collision file has a moving part
	StageObjectPlacement    placement;    // 0x48
	StageCarRecord         data;         // 0x70
	int                      handle;       // 0x90, from CStageRegions::FindRegion
	UINT                     fileIndex;    // 0x94, never set
	int                      soundHandle;     // last result of PlayObjectSound
	Progress *      model;        // 0x9C
	Motion *           motion;     // the motion of the model
	float                    frame;     // and its frame
	BOOL                     hasTag;       // 0xA8
	Progress *      tagModel;     // 0xAC, drawn at the tag's marks
	Motion *           tagMotion;     // the motion of the tag model
	float                    tagFrame;     // and its frame
	UINT                     tagID;        // 0xB8, id in CSysTagManager
	D3DVECTOR                tagPosition;  // 0xBC
	float                    fade;         // 0xC8
	D3DVECTOR                position;     // 0xCC
	int                      angles[3];    // 0xD8
	float                    scale[3];     // 0xE4
	D3DVECTOR                previous;     // 0xF0
	D3DVECTOR                startPosition_MAYBE;
	D3DVECTOR                velocity;     // 0x108
	int                      alpha;        // 0x114
	float                    matrix[16];   // 0x118
	int                      visibility;    // result of TestModelVisible
	float                    depth;    // depth from TestModelVisible, becomes m_fZ
	int                      counter_MAYBE;
	int                      state;        // 0x164
	float                    radius;       // 0x168
	int                      stageID;
	ColliderSphereQuery      sphereQuery;  // 0x170
	ColliderSphere           collider;     // 0x194
	CollisionTreeNode *                   collisionFile; // 0x1AC, FileGet kind 5
	ObjectCollisionNode *  collision;    // 0x1B0, CSysColiManager::MakeObject
	ObjectCollisionEntry entry;        // 0x1B4, registered each frame

	CStageCarObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement, int stageID, int unused, int unused2);
	virtual ~CStageCarObject();                               // 0x000BB710
	virtual void Exec0Default();                           // 0x000BB7B0
	virtual void DrawListDefault(unsigned phase);        // 0x000BBA40
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
