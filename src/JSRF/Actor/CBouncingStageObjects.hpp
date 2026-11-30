/* JSRF Decompilation: JSRF/Actor/CBouncingStageObjects.hpp
Declarations for the object at 0x000BBD10 (the action with vtable
0x001CDAA0, CBouncingStageObjects): a set of placed stage objects of kind 8 (record
kind 7 of the stage object file) that fall, bounce off the stage and rest, as
CFallingStageObjects (CFallingStageObjects) does. The members SetFlagBits and SetVelocityFromDirection
are called by CStageParentObject (CStageParentObject) as members of CBouncingStageObjects,
which is this class.
*/

#ifndef CBOUNCINGSTAGEOBJECTS_HPP
#define CBOUNCINGSTAGEOBJECTS_HPP

#include <string.h>
#include "../Effect/CShards.hpp" // Progress, CollisionPlane, PlayObjectSound, MakePlane, DistanceToPlane
#include "../Player/PlayerHelpers.hpp" // vNorm, vDot
#include "../../MUSASHI/MMatrix.hpp"

int IsNestedSetModel(UINT modelKey);
int rint(float x);

// Record of the stage object file (FileGet type 6, kind 5, entry 7, 0x40 bytes)
// that the placement of an object selects
struct BouncingStageRecord {
	UINT  flags;        // 0x00, bit 22 retires the object once it rests
	int   modelKey;     // 0x04, FileGet kind 2
	DWORD pad_0x08[2];
	float gravity;      // 0x10, taken off the vertical speed each frame; 1.5 less this is the share of it kept per contact
	float friction;     // 0x14, fraction of the speed along x and z lost per contact
	float spinSpeedZ;     // below this speed along z the object turns back to rest
	float spinSpeedX;     // the same along x
	float rest[3];      // 0x20, the angle (degrees) the three axes turn back to
	float extentX_MAYBE;     // extents that SetRestLift turns to a lift
	float extentY_MAYBE;
	float extentZ_MAYBE;
	int   effect;       // 0x38, effect for PlayObjectSound, -1 for none
	DWORD unused_0x3C;
};

// One object of CBouncingStageObjects (0x1D0 bytes)
struct BouncingStageObject {
	BOOL                  active;        // 0x00, 0 where a nested set took over
	DWORD                 counter_MAYBE;
	int                   state;         // 0x08, 1 rests, 3 moves, 10 is gone
	int                   region;
	float                 regionValue;      // copied to the model before it is drawn
	int                   drawn;      // set when drawn, with its region marked
	int                   inView;      // set when drawn in view this frame
	int                   visible;
	StageObjectPlacement placement;     // 0x20
	BouncingStageRecord      data;          // 0x48
	Progress *   model;         // 0x88
	UINT                  fileIndex;     // 0x8C
	int                   soundHandle;      // last result of PlayObjectSound
	UINT                  flags;         // 0x94, 0x80000000 hit, 0x20000000 hit this frame
	D3DVECTOR             position;      // 0x98
	float                 lift;      // how far the model is lifted
	int                   angles[3];     // 0xA8
	float                 scale[3];      // 0xB4
	D3DVECTOR             previous;      // 0xC0
	D3DVECTOR             pushFrom_MAYBE;
	D3DVECTOR             velocity;      // 0xD8
	int                   extraAngles_MAYBE[3];
	float                 radius;        // 0xF0
	int                   alpha;         // 0xF4
	float                 matrix[16];    // 0xF8
	int                   visibility;     // result of TestModelVisible
	float                 depth;     // depth from TestModelVisible, becomes m_fZ
	CollisionQuery        query;         // 0x140
	SegmentHits                  contacts;
	ColliderSphereQuery   sphereQuery;   // 0x194
	ColliderSphere        collider;      // 0x1B8
};

// The action with vtable 0x001CDAA0 (0x4C bytes)
struct CBouncingStageObjects : CActBase {
	BouncingStageObject * objects; // 0x44
	UINT              count;   // 0x48

	CBouncingStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CBouncingStageObjects();                               // 0x000BC0C0
	virtual void Exec0Default();                           // 0x000BCF40
	virtual void Exec1Default();                           // 0x000BC160
	virtual void DrawListDefault(unsigned phase);        // 0x000BC7E0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void SetRestLift(UINT index);
	void SetFlagBits(UINT index, UINT which, UINT mask, BOOL set);
	void SetVelocityFromDirection(UINT index, UINT unused, D3DVECTOR * direction);
};

#endif
