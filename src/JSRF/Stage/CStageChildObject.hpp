/* JSRF Decompilation: JSRF/Stage/CStageChildObject.hpp
Declarations for the object at 0x000B7170 (the action with vtable
0x001CD950, CStageChildObject): one placed stage object that CStageHitObject (kind 6,
CStageHitObject) makes for a child. It waits until its parent is hit, then
flies off with the velocity of the parent, falls, turns and comes to rest like
CStageHitObject and CMotionStageObject (CMotionStageObject), plays a motion and fades out.
*/

#ifndef CSTAGECHILDOBJECT_HPP
#define CSTAGECHILDOBJECT_HPP

#include "CStageHitObject.hpp" // CStageHitObject (the parent), Motion, StageObjectPlacement, TestModelVisible, PickContact
#include "CMotionStageObject.hpp" // NewAnimation, PoseTreeBlend
#include "../Effect/CLensFlare.hpp" // Progress, CollisionQuery
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 0x10) that the
// placement selects (0x4C bytes)
struct StageChildRecord {
	UINT      flags;       // 0x00, bit 31 loops the motion, bit 30 has no motion, bit 29 spins freely
	DWORD     modelKey;    // 0x04, FileGet kind 2
	int       motionKey;   // 0x08, FileGet kind 3, -1 for none
	int       motion2Key;  // 0x0C, FileGet kind 3, -1 for none
	float     gravity;     // 0x10
	float     friction;    // 0x14, fraction of the speed lost per contact
	float     spinSpeedZ;    // below this speed along z the object settles its first turn
	float     spinSpeedX;    // the same along x
	D3DVECTOR offset;      // 0x20, of the object from the parent
	float     angles[3];   // 0x2C, degrees, the object's turn from the parent
	float     rest[3];     // 0x38, the angle (degrees) the three axes turn back to
	UINT      frames;      // 0x44, frames the object follows the parent after the hit
	DWORD     unused_0x48;
};

// The action with vtable 0x001CD950
struct CStageChildObject : CActBase {
	UINT                  flags;        // 0x44, 0x80000000 hit, 0x40000000 falling
	int                   followFrame;     // frames in state 2
	int                   state;        // 0x4C, 7 is gone
	StageObjectPlacement placement;    // 0x50
	StageChildRecord      data;         // 0x78
	int                   region;     // handle from CStageRegions::FindRegion
	float                 regionValue;
	Progress *            model;        // 0xCC
	Motion *  motion;       // 0xD0, the one in use
	Motion *  motions[2];   // 0xD4
	Motion *  blend;        // 0xDC, made by NewAnimation
	float                 frame;        // 0xE0
	float                 blendStartFrame;     // frame the blend started from
	float                 blendWeight;     // blend, 0 to 1
	D3DVECTOR             position;     // 0xEC
	float                 lift;     // how far the model is lifted
	int                   angles[3];    // 0xFC
	float                 scale[3];     // 0x108
	D3DVECTOR             previous;     // 0x114
	D3DVECTOR             pushFrom_MAYBE;
	D3DVECTOR             velocity;     // 0x12C
	float                 radius;       // 0x138
	int                   baseAngles[3]; // 0x13C
	int                   alpha;        // 0x148
	float                 matrix[16];   // 0x14C
	int                   visibility;    // result of TestModelVisible
	float                 depth;    // depth from TestModelVisible
	CollisionQuery        query;        // 0x194
	SegmentHits                  contacts;
	ColliderSphere        collider;     // 0x1E8
	eACTID                parent;       // 0x200, the CStageHitObject that made this action

	CStageChildObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CStageChildObject();
	virtual void Exec0Default();                           // 0x000B7870
	virtual void Exec1Default();                           // 0x000B7FE0
	virtual void DrawListDefault(unsigned phase);        // 0x000B74B0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void InheritParentMotion();
	void SetParent(eACTID parent);
};

#endif
