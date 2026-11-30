/* JSRF Decompilation: JSRF/Effect/CClothStageObject.hpp
Declarations for the object at 0x000ADE90 (the action with vtable
0x001CD730, CClothStageObject): one placed stage object with a model, a
CClothGrid_MAYBE made for that model and a collision sphere.
*/

#ifndef CCLOTHSTAGEOBJECT_HPP
#define CCLOTHSTAGEOBJECT_HPP

#include "CShards.hpp" // Progress, RotateCoord, TestModelVisible
#include "../Stage/CFallingStageObjects.hpp" // StageObjectPlacement, ColliderResult, StageObjectManagerView
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery, CClothGrid_MAYBE
#include "../../MUSASHI/MMatrix.hpp"

// The callers pass a second argument 0, which GetRotationCoord ignores
void GetRotationCoord(int * out, int unused);

void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);

// Record of the stage object file (FileGet type 6, kind 5, 0x11) that the
// placement selects (0x68 bytes). gravity to wind1Z are handed to the
// CClothGrid_MAYBE.
struct OneModelRecord {
	DWORD     unused_0x00;
	DWORD     modelKey;      // key of the model (FileGet kind 2)
	DWORD     unused_0x08;
	DWORD     unused_0x0C;
	DWORD     unused_0x10;
	float     radius;      // radius, or 0 (or less) to take the model's
	D3DVECTOR modelOffset;      // offset of the model from the placement
	float     angles[3];     // 0x24, in degrees
	float     gravity;
	float     velocityScale;
	float     anchorPull;
	float     wobbleStrength;
	float     windStrength;
	float     sphereHeight;      // height of the collision sphere above the position
	float     wind0X;
	float     wind0Y;
	float     wind0Z;
	DWORD     unused_0x54;
	float     wind1X;
	float     wind1Y;
	float     wind1Z;
	DWORD     unused_0x64;
};

// The action with vtable 0x001CD730
struct CClothStageObject : CActBase {
	int                   timer_MAYBE;
	StageObjectPlacement placement;   // 0x48
	OneModelRecord      data;        // 0x70
	int                   regionHandle;    // handle from CStageRegions::FindRegion
	float                 regionValue_MAYBE;
	int                   drawn;    // set when drawn
	int                   visible;
	UINT                  fileIndex;   // 0xE8
	int                   handle_MAYBE;
	Progress *   model;       // 0xF0
	CClothGrid_MAYBE *     owned;       // 0xF4
	D3DVECTOR             position;    // 0xF8
	int                   angles[3];   // 0x104
	float                 scale[3];    // 0x110
	D3DVECTOR             spherePosition;
	D3DVECTOR             restPosition_MAYBE;
	D3DVECTOR             velocity;    // 0x134
	int                   alpha;       // 0x140
	BYTE                  pad_0x144[0x184 - 0x144];
	int                   visibility;   // result of TestModelVisible
	float                 depth;   // depth from TestModelVisible, becomes m_fZ
	int                   counter_MAYBE;
	int                   state;       // 0x190
	float                 radius;      // 0x194
	ColliderSphereQuery   sphereQuery; // 0x198
	ColliderSphere        collider;    // 0x1BC

	CClothStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CClothStageObject();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, emitted here (0x000AE660)
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
