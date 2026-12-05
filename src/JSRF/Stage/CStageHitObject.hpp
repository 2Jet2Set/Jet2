/* JSRF Decompilation: JSRF/Stage/CStageHitObject.hpp
Declarations for the object at 0x000B8230 (the action with vtable
0x001CD998, CStageHitObject): one placed stage object of kind 6 that a
CStageObjectSet makes for each of its children. A model (and a second model it
shows once it was hit) that sits at its placement until something touches it,
then slides, turns and comes to rest, plays a motion and fades out. It can
make further actions of its own (the ids in its record). The shape of
CMotionStageObject (CMotionStageObject) with a box collider as an alternative to the
sphere.
*/

#ifndef CSTAGEHITOBJECT_HPP
#define CSTAGEHITOBJECT_HPP

#include "CMotionStageObject.hpp" // NewAnimation, PoseTreeBlend, StageHitFromContacts, Motion, StageObjectPlacement
#include "../Effect/CShards.hpp" // Progress, CollisionPlane, TestModelVisible, DepthFade, PickContact
#include "../Actor/TrackCarGroup.hpp" // ColliderBox, ColliderBoxPart
#include "CSysTagManager.hpp" // CStageObjectManager
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 6) that the
// placement selects (0xF0 bytes)
struct StageHitRecord {
	UINT      flags;          // 0x00, bit 31 selects the simple set of states
	int       modelKey;       // 0x04, FileGet kind 2
	int       model2Key;      // 0x08, the model shown after a hit, -1 for none
	int       motionKey;      // 0x0C, FileGet kind 3, -1 for none
	int       motion2Key;     // 0x10, FileGet kind 3, -1 for none
	int       boxKey;         // 0x14, the corners of a box collider (FileGet kind 7), -1 for a sphere
	float     gravity;        // 0x18
	float     friction;       // 0x1C, fraction of the speed lost per contact
	float     spinSpeedZ;       // below this speed along z the object settles its first turn
	float     spinSpeedX;       // the same along x
	float     turn[3];        // 0x28, degrees
	float     rest[3];        // 0x34, the angle (degrees) the three axes turn back to
	D3DVECTOR corners[8];     // 0x40, the model's box (the object's depth is taken from them)
	int       children[16];  // 0xA0, ids of further stage objects this one makes, -1 for none
	D3DVECTOR offset;         // 0xE0
	int       effect;         // 0xEC, effect for PlayObjectSound, -1 for none
};

// What SpawnFromRecord takes for each child: a placement and a kind
struct StageChildSpawn {
	StageObjectPlacement placement;
	UINT                  kind;      // 0x28
	UINT                  unused_0x2C;
};

// The action with vtable 0x001CD998
struct CStageHitObject : CActBase {
	int                   counter_MAYBE;
	int                   state;         // 0x48, 7 is gone
	int                   drawn;         // 0x4C, set when drawn
	int                   inView;      // set when drawn in view this frame
	int                   visible;       // 0x54, set when visible
	int                   region;         // 0x58, handle from CStageRegions::FindRegion
	float                 regionValue;   // 0x5C, from GetRegionValue
	UINT                  fileIndex;     // 0x60
	int                   soundHandle;      // last result of PlayObjectSound
	Progress *   model;         // 0x68
	Progress *   model2;        // 0x6C, shown after the hit
	Progress *   shown;         // 0x70, the one in use
	DWORD                 extraFlags_MAYBE;
	int                   handle_MAYBE;
	Motion *  motion;        // 0x7C, the one in use
	Motion *  motions[2];    // 0x80
	Motion *  blend;         // 0x88, made by NewAnimation
	float                 frame;         // 0x8C
	float                 blendStartFrame;      // frame the blend started from
	float                 blendWeight;      // blend, 0 to 1
	eACTID                childActions[16]; // 0x98, the actions made for the children
	int                   childCount;    // 0xD8
	float                 radius;        // 0xDC
	int                   alpha;         // 0xE0
	float                 matrix[16];    // 0xE4
	int                   visibility;    // 0x124, result of TestModelVisible
	float                 depth;         // 0x128, depth from TestModelVisible, becomes m_fZ
	DWORD                 unused_0x12C;
	CollisionQuery        query;         // 0x130
	SegmentHits                  contacts;
	ColliderSphereQuery   sphereQuery;   // 0x184
	ColliderSphere        collider;      // 0x1A8
	ColliderBoxPart * boxTemplate;   // 0x1C0, FileGet kind 7
	ColliderBoxQuery   boxQuery;      // 0x1C4
	ColliderBox       box;           // 0x1E8
	StageObjectPlacement placement;     // 0x200
	StageHitRecord      data;          // 0x228
	UINT                  flags;         // 0x318, 0x80000000 hit, 0x40000000 no second model, 0x20000000 hit this frame, 0x10000000 gone
	D3DVECTOR             position;      // 0x31C
	float                 lift;     // how far the model is lifted
	int                   angles[3];     // 0x32C
	int                   baseAngles[3]; // 0x338
	float                 scale[3];      // 0x344
	D3DVECTOR             previous;      // 0x350
	D3DVECTOR             pushFrom_MAYBE;
	D3DVECTOR             velocity;      // 0x368

	CStageHitObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CStageHitObject();                               // 0x000B8610
	virtual void Exec0Default();                           // 0x000B9960
	virtual void Exec1Default();                           // 0x000B9980
	virtual void DrawListDefault(unsigned phase);        // 0x000B86E0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void UpdateSliding();
	void UpdateSimple();
	void ResolveContact();
	void ReboundFromContact();
};

#endif
