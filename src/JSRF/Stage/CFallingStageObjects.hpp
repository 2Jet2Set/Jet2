/* JSRF Decompilation: JSRF/Stage/CFallingStageObjects.hpp
Declarations for the object at 0x000A82D0 : the mission
manager's child 0xB, two CPlayer helpers and the constructor and destructor of
the action with vtable 0x001CD608 (CFallingStageObjects, a set of placed stage objects
that fall, bounce off the stage and come to rest; its other methods are in
CShards). Its scalar deleting destructor (0x000A9810) is generated with
the vtable here, so its claim is in CFallingStageObjects.cpp although the original
places it among the methods.
*/

#ifndef CFALLINGSTAGEOBJECTS_HPP
#define CFALLINGSTAGEOBJECTS_HPP

#include "../Mission/CMission.hpp" // CPlayerSlots
#include "../Player/CPlayer.hpp" // CPlayerInput, CPlayer, ColliderSphere
#include "../Effect/CLensFlare.hpp" // AABB, CollisionQuery
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 0x40 bytes) that
// the placement of an object selects
struct FallingObjectRecord {
	DWORD  modelKey;           // key of the model (FileGet kind 2)
	DWORD  unused_0x04;
	int    collisionKey;           // key of the collision file (FileGet kind 4), -1 for none
	float  gravity;
	float  friction;
	float  rollThresholdZ;
	float  rollThresholdX;
	UINT   flags;              // 0x1C
	DWORD  unused_0x20;
	float  radiusScale;
	DWORD  unused_0x28;
	int    soundCue;           // -1 for none
	BYTE   pad_0x30[0x40 - 0x30];
};

// Placement of one object in the stage (0x28 bytes, the table the constructor gets)
struct StageObjectPlacement {
	D3DVECTOR position;        // 0x00
	int       angles[3];       // 0x0C
	float     scale[3];        // 0x18, [0] also scales the collision sphere
	UINT      id;              // 0x24, file number * 0x400 + index in the file
};

// One object of CFallingStageObjects (0x1CC bytes)
struct FallingObject {
	UINT                  flags;          // 0x00, bit 31 is set when the object stopped
	DWORD                 frames_MAYBE;
	int                   state;          // 0x08
	int                   regionVisible;
	int                   drawn_MAYBE;
	int                   inView_MAYBE;
	UINT                  fileIndex;      // 0x18
	int                   soundHandle;
	StageObjectPlacement placement;      // 0x20
	FallingObjectRecord      data;           // 0x48
	int                   regionHandle;       // handle from CStageRegions::FindRegion
	float                 regionValue;
	Progress * model;     // 0x90
	D3DVECTOR             position;       // 0x94
	int                   angles[3];      // 0xA0
	float                 scale[3];       // 0xAC
	D3DVECTOR             previous;       // 0xB8
	D3DVECTOR             sphereCenter_MAYBE;
	D3DVECTOR             velocity;       // 0xD0
	float                 radius;         // 0xDC
	int                   alpha;
	float                 matrix[16];     // 0xE4
	int                   visibility;
	float                 depth;      // depth of the model, becomes the action's m_fZ
	CollisionQuery        query;          // 0x12C
	SegmentHits           traceHits;      // 0x170
	ColliderSphereQuery   sphereQuery;    // 0x180
	ColliderSphere        collider;       // 0x1A4
	CollisionTreeNode *                collisionFile;      // collision file (FileGet kind 4)
	ObjectCollisionNode *                collisionObject;      // its collision object (CSysColiManager::MakeObject)
	ObjectCollisionEntry collisionEntry;   // registered each frame with CSysColiManager
};

// The action with vtable 0x001CD608: a set of placed stage objects that fall,
// bounce off the stage and rest
struct CFallingStageObjects : CActBase {
	FallingObject * objects; // 0x44
	UINT           count;   // 0x48

	CFallingStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CFallingStageObjects();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                 // folded into 0x000AECC0
	virtual void Exec1Event();                 // folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase); // folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	BOOL CheckAtRest(UINT index);
	void SetFlags(UINT index, UINT which, UINT mask, BOOL set);
	void Throw(UINT index, UINT unused, D3DVECTOR * direction);
};

// The action of eACTID 0xEB, as far as the inline event functions read it
// Layout: stand-in (a padded view of the stage object manager for one member)
struct StageObjectManagerView : CActBase {
	BYTE  pad_0x44[0xA4 - 0x44];
	DWORD drawEnabled_MAYBE;
};

#include "../../MUSASHI/CurveBase.hpp"

// Tables of 16-byte points that CPlayer::CreateObjectSets hands to MakeCubicCurve
// Layout: stand-in (tables of 16-byte curve points declared as bytes, this and the next)
extern BYTE g_jumpCurvePoints[];
extern BYTE g_spareBlendCurvePoints_MAYBE[];
extern float g_blendCurvePoints[][4];

#endif
