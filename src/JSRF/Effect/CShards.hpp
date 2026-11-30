/* JSRF Decompilation: JSRF/Effect/CShards.hpp
Declarations for the object at 0x000A8C00: the methods of
CFallingStageObjects (declared in CFallingStageObjects.hpp) and the constructor and
destructor of CShards (vtable 0x001CD658, a second kind of placed stage
object; its other methods are in CSparks).
*/

#ifndef CSHARDS_HPP
#define CSHARDS_HPP

#include "../Stage/CFallingStageObjects.hpp" // CFallingStageObjects, FallingObject
#include "../Mission/RacePathManager.hpp" // TrianglePlane
#include "../Player/PlayerHelpers.hpp" // vNorm, vDot
#include "../../MUSASHI/MMatrix.hpp"

#include "../../MUSASHI/CollisionPlane.hpp"



// The callers pass edx = 0 as a second argument, which RotateCoord ignores
void __fastcall RotateCoord(int * angles, int unused);

// Helpers of the stage object actions (cdecl unless noted)
int TestModelVisible(struct Progress * model, float * out);
float DepthFade(float value);
int   PickContact(SegmentHits * query, void * * out);
int   AddTurn(int angle, int delta);
int   PlayObjectSound(UINT fileIndex, int variant_MAYBE, int offset, D3DVECTOR * position, int previous);

// Record of the stage object file (FileGet type 6, kind 5, entry 1, 0x30 bytes)
// that selects the shard of CShards
struct ShardRecord {
	DWORD     modelKey;           // key of the model (FileGet kind 2)
	int       impactEffect;           // tag of the shard in CEffectManager
	int       trailEffect;           // tag of the effect, -1 for none
	int       soundCue;           // -1 for none
	DWORD     unused_0x10;
	float     gravity;           // gravity
	DWORD     unused_0x18;
	UINT      flags;              // 0x1C, bit 31 retires the shard on its first contact
	D3DVECTOR trailDirection;           // direction of the effect
	float     radius;           // radius, or 0 to take the model's
};

// One object of CShards (0x1BC bytes)
struct Shard {
	UINT                  flags;          // 0x00
	int                   fallFrames;       // frames in state 3
	int                   state;          // 0x08
	int                   regionVisible;
	int                   inView_MAYBE;
	StageObjectPlacement placement;      // 0x14
	ShardRecord         data;           // 0x3C
	int                   regionHandle;       // handle from CStageRegions::FindRegion
	float                 regionValue;
	Progress * model;     // 0x74
	int                   impactEffectHandle_MAYBE;
	int                   trailEffectHandle;
	UINT                  fileIndex;      // 0x80
	int                   soundHandle;
	D3DVECTOR             position;       // 0x88
	int                   angles[3];      // 0x94
	float                 scale[3];       // 0xA0
	D3DVECTOR             previous;       // 0xAC
	D3DVECTOR             sphereCenter_MAYBE;
	D3DVECTOR             velocity;       // 0xC4
	D3DVECTOR             trailNormal;
	float                 radius;         // 0xDC
	int                   alpha;          // 0xE0
	float                 matrix[16];     // 0xE4
	int                   visibility;
	float                 depth;
	CollisionQuery        query;          // 0x12C
	SegmentHits                  traceHits;
	ColliderSphereQuery   sphereQuery;    // 0x180
	ColliderSphere        collider;       // 0x1A4
};

// The action with vtable 0x001CD658: a set of shards that fall from the
// stage objects of CFallingStageObjects and fade out
struct CShards : CActBase {
	Shard * objects; // 0x44
	UINT           count;   // 0x48

	CShards(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CShards();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
