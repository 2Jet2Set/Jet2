/* JSRF Decompilation: JSRF/Stage/CMotionStageObject.hpp
Declarations for the object at 0x000B2F40 (the action with vtable
0x001CD878, CMotionStageObject): one placed stage object with a model and up to two
motions that falls, slides and comes to rest on the stage, and plays its
motion while it moves. The shape of CShards (CShards) for a single
object.
*/

#ifndef CMOTIONSTAGEOBJECT_HPP
#define CMOTIONSTAGEOBJECT_HPP

#include "../Effect/CSparks.hpp" // g_stageObjectRng, Progress, StageObjectPlacement
#include "../Actor/CSwingDoors_MAYBE.hpp" // Motion
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 0xD) that the
// placement selects (0x38 bytes)
struct MotionStageRecord {
	DWORD     modelKey;   // key of the model (FileGet kind 2)
	int       motionKey;   // key of the motion (FileGet kind 3), -1 for none
	int       motionKey2;   // key of the second motion, -1 for none
	int       soundCue;   // -1 for none; handed to PlayObjectSound once it was hit
	DWORD     unused_0x10;
	float     hardHitLift;   // scale of the sideways speed when hit hard
	float     hitSpeed;   // scale of the speed after a hit
	DWORD     flags;   // bit 31: starts the motion at a random frame
	DWORD     unused_0x20;
	DWORD     unused_0x24;
	DWORD     unused_0x28;
	float     colliderRadius;   // radius of the collision sphere
	float     friction;   // fraction of its speed the object loses per frame
	DWORD     unused_0x34;
};

// What StageHitFromContacts makes of the contacts of a sphere query (0x30 bytes)
struct StageHitInfo {
	BYTE      pad_0x00[0x0C];
	int       angle;        // 0x0C, of the direction around the vertical axis
	D3DVECTOR direction;    // 0x10
	float     strength;     // strength of the hit
	D3DVECTOR normal;       // 0x20, of the contact
	float     sideTurn_MAYBE;     // sign gives the side
};

// Turns v by angle (0x4000 is a quarter turn) into out
void __fastcall RotateVectorY(float * out, float * v, int angle);

int StageHitFromContacts(ColliderResult * * results, StageHitInfo * out);
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend);
Motion * NewAnimation(Motion * anim, UINT frames);
void operator_delete_wrapper(void * ptr);

// The action with vtable 0x001CD878
struct CMotionStageObject : CActBase {
	UINT                  flags;       // 0x44, 0x40000000 no motion, 0x20000000 blending, 0x80000000 retired, 0x10000000 has collider
	int                   stateFrames;    // frames in state 3
	int                   state;       // 0x4C
	int                   drawn;    // set when drawn
	int                   visible;    // set when visible
	StageObjectPlacement placement;   // 0x58
	MotionStageRecord      data;        // 0x80
	int                   regionHandle;    // handle from CStageRegions::FindRegion
	float                 regionValue;
	UINT                  fileIndex;   // 0xC0
	int                   soundHandle;    // last result of PlayObjectSound
	Progress *   model;       // 0xC8
	Motion *  motion;      // 0xCC, the one in use
	Motion *  motions[2];  // 0xD0
	Motion *  blend;       // 0xD8, made by NewAnimation
	float                 frame;       // 0xDC
	float                 blendFrame;    // frame the blend started from
	float                 blendAmount;    // blend, 0 to 1
	BYTE                  pad_0xE8[0xF4 - 0xE8];
	D3DVECTOR             position;    // 0xF4
	int                   angles[3];   // 0x100
	float                 scale[3];    // 0x10C
	D3DVECTOR             previous;    // 0x118
	D3DVECTOR             lastPosition;
	D3DVECTOR             velocity;    // 0x130
	float                 radius;      // 0x13C
	int                   alpha;       // 0x140
	float                 matrix[16];  // 0x144
	int                   visibility;   // result of TestModelVisible
	float                 depth;   // depth from TestModelVisible, becomes m_fZ
	CollisionQuery        query;       // 0x18C
	SegmentHits                  traceHits;
	ColliderSphereQuery   sphereQuery; // 0x1E0
	ColliderSphere        collider;    // 0x204

	CMotionStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CMotionStageObject();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, emitted here (0x000B3DE0)
	virtual void DrawListUncoveredPause(unsigned phase); // inline, emitted here (0x000B3DE0)
};

#endif
