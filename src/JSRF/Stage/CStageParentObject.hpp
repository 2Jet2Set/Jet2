/* JSRF Decompilation: JSRF/Stage/CStageParentObject.hpp
Declarations for the object at 0x000AF090 (the action with vtable
0x001CD7B0, CStageParentObject): a placed stage object with a model that places a
list of further objects (kinds 0, 2 and 7 of the factory MakeStageObjects)
relative to itself. The whole object is 0x000AF090-0x000AFEDD: the constructor, destructor,
Exec0Default, Exec1Default, DrawListDefault and the scalar deleting destructor.
*/

#ifndef CSTAGEPARENTOBJECT_HPP
#define CSTAGEPARENTOBJECT_HPP

#include "../Effect/CClothStageObject.hpp" // GetRotationCoord, Progress, StageObjectPlacement
#include "../Effect/CSparks.hpp" // CSparks, StageObjectSpawn, MakeStageObjects, g_stageObjectRng
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../Actor/CBouncingStageObjects.hpp" // CBouncingStageObjects, the kind 7 action
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 0xC) that the
// placement selects (0x40 bytes)
struct ParentRecord {
	DWORD     unused_0x00;
	DWORD     modelKey;   // key of the model (FileGet kind 2)
	DWORD     entriesKey;   // key of the list of objects to place (FileGet kind 6)
	UINT      entryCount;   // number of entries in that list
	D3DVECTOR offset;   // offset of the object from the placement
	D3DVECTOR childOffset;   // offset of the listed objects (z negated)
	float     angles[3];  // 0x28, their rotation in degrees (x and y negated)
	int       boxKey;   // key of FileGet kind 7, -1 for none
	int       soundCue;
	DWORD     unused_0x3C;
};

// An entry of the list of objects to place (0x20 bytes)
struct ChildEntry {
	UINT      kind;       // 0x00, 0, 2 or 7 (the kind of MakeStageObjects)
	UINT      id;         // 0x04, becomes the placement id
	D3DVECTOR offset;     // 0x08 (z negated)
	float     angles[3];  // 0x14, in degrees (x and y negated)
};

// The action of kind 7 that CStageParentObject places is CBouncingStageObjects (CBouncingStageObjects).

// The action with vtable 0x001CD7B0
struct CStageParentObject : CActBase {
	int                   hitCount_MAYBE;
	int                   stateFrames_MAYBE;
	int                   state;        // 0x4C
	StageObjectPlacement placement;    // 0x50
	ParentRecord      data;         // 0x78
	int                   regionHandle;
	float                 regionValue;
	int                   drawn;      // set when drawn
	int                   visible;      // set when visible
	UINT                  fileIndex;    // 0xC8
	int                   soundHandle;
	Progress *   model;        // 0xD0
	D3DVECTOR             position;     // 0xD4
	int                   angles[3];    // 0xE0
	float                 scale[3];     // 0xEC
	D3DVECTOR             sphereCenter;
	D3DVECTOR             homePosition_MAYBE;
	D3DVECTOR             velocity;     // 0x110
	ChildEntry *   entries;      // 0x11C
	DWORD *               madeActionIDs_MAYBE;    // three dwords, cleared
	eACTID                actIDs0;      // 0x124, the kind 0 objects
	UINT                  count0;       // 0x128
	eACTID                actIDs2;      // 0x12C, the kind 2 objects
	UINT                  count2;       // 0x130
	eACTID                actIDs7;      // 0x134, the kind 7 objects
	UINT                  count7;       // 0x138
	float                 radius;       // 0x13C
	int                   alpha;        // 0x140
	float                 matrix[16];   // 0x144
	int                   visibility;    // result of TestModelVisible
	float                 depth;    // depth from TestModelVisible, becomes m_fZ
	int                   unused_0x18C;
	ColliderBoxPart * boxTemplate;   // FileGet kind 7, the box the collider follows
	ColliderBoxQuery      boxQuery;     // 0x194
	ColliderBox      boxCollider;    // 0x1B8
	ColliderSphereQuery   sphereQuery;  // 0x1D0
	ColliderSphere        collider;     // 0x1F4

	CStageParentObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CStageParentObject();                               // 0x000AF790
	virtual void Exec0Default();                           // 0x000AF860
	virtual void Exec1Default();                           // 0x000AFA90
	virtual void DrawListDefault(unsigned phase);        // 0x000AFD40
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
