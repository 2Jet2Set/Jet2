/* JSRF Decompilation: JSRF/Effect/CSparks.hpp
Declarations for the object at 0x000AA550: the methods of
CShards (declared in CShards.hpp) and the constructor, destructor
and methods of CSparks (vtable 0x001CD6A0, the sparks).
*/

#ifndef CSPARKS_HPP
#define CSPARKS_HPP

#include "CShards.hpp" // CShards, Shard
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"


// The parameter block of the factory MakeStageObjects: a placement and the kind
// of object (the factory's second argument is repeated after the placement)
struct StageObjectSpawn {
	StageObjectPlacement placement;
	int                   kind;
	int                   unused_0x2C;
};

// Record of the stage object file (FileGet kind 5, entry 2, 0x30 bytes) that
// selects the spark: the layout of ShardRecord, with the members that the
// sparks read as floats declared as such
struct SparkRecord {
	DWORD     modelKey;           // key of the model (FileGet kind 2)
	int       unused_0x04;
	int       trailEffect;           // tag of the effect, -1 for none
	int       soundCue;           // -1 for none
	float     tiltAngle;
	float     gravity;
	float     friction;
	UINT      flags;              // 0x1C
	D3DVECTOR trailDirection;           // direction of the effect
	float     colliderRadius;           // radius, or 0 to take the model's
};

// One object of CSparks (0x1D0 bytes)
struct Spark {
	UINT                  flags;          // 0x00
	int                   frames_MAYBE;       // frames in state 3
	int                   state;          // 0x08
	int                   regionVisible;       // seen by the draw list
	int                   drawn_MAYBE;
	int                   inView_MAYBE;
	StageObjectPlacement placement;      // 0x18
	SparkRecord         data;           // 0x40
	int                   regionHandle;       // handle from CStageRegions::FindRegion
	float                 regionValue;
	Progress * model;     // 0x78
	D3DVECTOR             position;       // 0x7C
	int                   angles[3];      // 0x88
	float                 scale[3];       // 0x94
	D3DVECTOR             previous;       // 0xA0
	D3DVECTOR             sphereCenter_MAYBE;
	D3DVECTOR             velocity;       // 0xB8
	float                 hitSpeed_MAYBE;
	int                   tiltsLeft_MAYBE;
	int                   spinAngle_MAYBE;
	float                 spinSpeed;
	int                   trailEffectHandle;       // tag of the effect in CEffectManager, -1 for none
	D3DVECTOR             trailNormal;
	UINT                  fileIndex;      // 0xE4
	int                   soundHandle;
	float                 radius;         // 0xEC
	int                   alpha;          // 0xF0
	float                 matrix[16];     // 0xF4
	int                   visibility;
	float                 depth;      // depth of the model, becomes the action's m_fZ
	eACTID                childActID;     // 0x13C, the action the factory made
	CollisionQuery        query;          // 0x140
	SegmentHits           traceHits;      // 0x184
	ColliderSphereQuery   sphereQuery;    // 0x194
	ColliderSphere        collider;       // 0x1B8
};

// The action with vtable 0x001CD6A0: stage objects that make a second kind
// of object on their own (see MakeStageObjects)
struct CSparks : CActBase {
	Spark * objects; // 0x44
	UINT           count;   // 0x48

	CSparks(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CSparks();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void SetObjectFlags(UINT index, UINT which, UINT mask, BOOL set);
	void ThrowObject(UINT index, UINT unused, D3DVECTOR * direction);
};

// Makes the object of the given kind (0 to 7) for a set of placements and
// returns its action ID
eACTID MakeStageObjects(CActBase * lpParent, UINT kind, void * placements, UINT count);

// A second random number generator, used for the speed of the shards
extern FRNG g_stageObjectRng;

#endif
