/* JSRF Decompilation: JSRF/Actor/CSwingDoors_MAYBE.hpp
Declarations for the object at 0x000AE6C0 (the action with vtable
0x001CD770, CSwingDoors_MAYBE): one placed stage object made of two animated
models that play their motions forwards when something touches it and
backwards afterwards.
*/

#ifndef CSWINGDOORS_MAYBE_HPP
#define CSWINGDOORS_MAYBE_HPP

#include "../Effect/CClothStageObject.hpp" // GetRotationCoord, Progress, ColliderResult
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"

// A motion (FileGet kind 3)
#include "../Player/Motion.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 0xB) that the
// placement selects (0x40 bytes)
struct TwoModelRecord {
	DWORD     model0Key;   // key of the first model (FileGet kind 2)
	DWORD     model1Key;   // key of the second model
	DWORD     motion0Key;   // key of the first motion (FileGet kind 3)
	DWORD     motion1Key;   // key of the second motion
	D3DVECTOR objectOffset;   // offset of the object from the placement
	D3DVECTOR model0Offset;   // offset of the first model
	D3DVECTOR model1Offset;   // offset of the second model
	float     unused_0x34;
	float     radius;   // radius, or 0 to take the first model's
	DWORD     unused_0x3C;
};

// The action with vtable 0x001CD770
struct CSwingDoors_MAYBE : CActBase {
	UINT                  flags;       // 0x44
	StageObjectPlacement placement;   // 0x48
	TwoModelRecord      data;        // 0x70
	int                   regionHandle;    // handle from CStageRegions::FindRegion
	float                 regionValue_MAYBE;
	int                   drawn;    // set when drawn
	int                   visible;
	UINT                  fileIndex;   // 0xC0
	Progress *   models[2];   // 0xC4
	Motion *  motions[2];  // 0xCC
	float                 frames[2];   // 0xD4
	D3DVECTOR             position;    // 0xDC
	int                   angles[3];   // 0xE8
	float                 scale[3];    // 0xF4
	D3DVECTOR             velocity;    // 0x100
	float                 axisX_MAYBE;
	float                 axisY_MAYBE;
	float                 axisZ_MAYBE;
	float                 touchSide;   // 1 or -1: the side the object was touched from
	int                   alpha;       // 0x11C
	float                 matrix[16];  // 0x120
	int                   visibility;   // result of TestModelVisible
	float                 depth;   // depth from TestModelVisible, becomes m_fZ
	int                   counter_MAYBE;
	UINT                  state;       // 0x16C
	float                 radius;      // 0x170
	ColliderSphereQuery   sphereQuery; // 0x174
	ColliderSphere        collider;    // 0x198

	CSwingDoors_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CSwingDoors_MAYBE();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, emitted here (0x000AECC0)
	virtual void Exec1Event();                             // inline, emitted here (0x000AEE80)
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
