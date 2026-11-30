/* JSRF Decompilation: JSRF/Actor/CKnockableObject.hpp
Declarations for the object at 0x000BF0C0 (the action with vtable
0x001CDBA0, CKnockableObject): one placed stage object (record kind 5, entry 0xE
of the stage object file) with a model and one motion that is knocked away
when something hits it, slides, falls and comes to rest. Of the shape of
CMotionStageObject (CMotionStageObject), with one motion instead of two.
*/

#ifndef CKNOCKABLEOBJECT_HPP
#define CKNOCKABLEOBJECT_HPP

#include "../Stage/CMotionStageObject.hpp" // StageHitInfo, StageHitFromContacts, RotateVectorY, PoseTreeBlend, NewAnimation, operator_delete_wrapper
#include "../Stage/StageObjectHelpers.hpp" // PassMeshTextures
#include "../../MUSASHI/MMatrix.hpp"

// The overload that takes the info of a model
void PassMeshTextures(struct ProgressMesh * mesh, DWORD materialData);

// Record of the stage object file (FileGet type 6, kind 5, entry 0xE) that
// the placement selects (0x30 bytes)
struct KnockableRecord {
	DWORD     modelKey;     // 0x00, FileGet kind 2
	int       motionKey;    // 0x04, FileGet kind 3, -1 for none
	int       effect;       // 0x08, effect for PlayObjectSound, -1 for none
	DWORD     unused_0x0C;
	float     liftScale;    // 0x10, scale of the lift of a strong hit
	float     speedScale;   // 0x14, scale of the speed after a hit
	UINT      flags;        // 0x18, bit 31: starts the motion at a random frame
	DWORD     unused_0x1C;
	DWORD     unused_0x20;
	DWORD     unused_0x24;
	float     radius;       // 0x28, radius of the collision sphere
	float     friction;     // 0x2C, fraction of its speed the object loses per frame
};

// The action with vtable 0x001CDBA0 (0x208 bytes)
struct CKnockableObject : CActBase {
	UINT                  flags;       // 0x44, 0x40000000 no motion, 0x20000000 blending, 0x80000000 retired, 0x10000000 has collider
	int                   slideFrames;    // frames in state 3
	int                   state;       // 0x4C
	int                   drawn;    // set when drawn
	int                   visible;    // set when visible
	UINT                  fileIndex;   // 0x58
	StageObjectPlacement placement;   // 0x5C
	KnockableRecord      data;        // 0x84
	int                   region;    // handle from CStageRegions::FindRegion
	float                 regionValue;    // from CStageRegions::GetRegionValue, becomes the alpha of the model
	Progress *   model;       // 0xBC
	Motion *  motion;      // 0xC0, the one in use
	Motion *  motionFile;  // 0xC4
	Motion *  blend;       // 0xC8, made by NewAnimation
	float                 frame;       // 0xCC
	float                 blendFrom;    // frame the blend started from
	float                 blendAmount;    // blend, 0 to 1
	BYTE                  pad_0xD8[0xE0 - 0xD8];
	D3DVECTOR             position;    // 0xE0
	int                   angles[3];   // 0xEC
	float                 scale[3];    // 0xF8
	D3DVECTOR             previous;    // 0x104
	D3DVECTOR             lastPosition;
	D3DVECTOR             velocity;    // 0x11C
	float                 radius;      // 0x128
	int                   alpha;       // 0x12C
	float                 matrix[16];  // 0x130
	int                   visibility;   // result of TestModelVisible
	float                 depth;   // depth from TestModelVisible, becomes m_fZ
	CollisionQuery        query;       // 0x178
	SegmentHits                  hits;
	ColliderSphereQuery   sphereQuery; // 0x1CC
	ColliderSphere        collider;    // 0x1F0

	CKnockableObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CKnockableObject();                               // 0x000BF340
	virtual void Exec0Default();                           // 0x000BF3B0
	virtual void Exec1Default();                           // 0x000BFA20
	virtual void DrawListDefault(unsigned phase);        // 0x000BFD70
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
