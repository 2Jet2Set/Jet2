/* JSRF Decompilation: JSRF/Effect/CStageHitEffect.hpp
Declarations for the object at 0x000BD8D0 (the action with vtable 0x001CDAE0,
CStageHitEffect): one placed stage object (record kind 8 of the stage object file) that waits to be hit, makes an effect through the manager with
ID 0xE8 and may take part in the collision manager. The constructor is
declared opaquely in CStageObjectManager.hpp (made by SpawnStageObject and
CStageSpawnGroup::MakeObjectsOfKind); a unit that includes both must drop that one.
*/

#ifndef CSTAGEHITEFFECT_HPP
#define CSTAGEHITEFFECT_HPP

#include "../Stage/CMotionStageObjects.hpp" // ObjectCollisionNode, ObjectCollisionEntry, Progress, StageObjectPlacement
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"

extern BOOL g_alphaBlendEnabled;
void __fastcall RotateCoord(int * angles, int ignored);

// Record of the stage object file (FileGet type 6, kind 5, entry 8, 0x20
// bytes) that the placement selects
struct StageHitEffectRecord {
	UINT  flags;         // 0x00, bit 31 makes the effect once, bit 30 keeps it, bit 29 retires the object
	int   modelKey;      // 0x04, FileGet kind 2, -1 for none
	int   effectKey;     // 0x08, effect for CEffectManager::CreateEffect, -1 for none
	int   collisionKey;  // 0x0C, FileGet kind 4, -1 for none
	DWORD unused_0x10;
	float effectHeight;      // height of the effect above the object
	float radius;        // 0x18, of the collision sphere
	int   effectKey2;    // 0x1C, a second effect, made when the object is set up
};

// The action with vtable 0x001CDAE0 (0x1A0 bytes)
struct CStageHitEffect : CActBase {
	int                      spare1_MAYBE;
	StageObjectPlacement    placement;     // 0x48
	StageHitEffectRecord         data;          // 0x70
	int                      region;      // handle from CStageRegions::FindRegion, -1 for none
	float                    regionValue;      // from CStageRegions::GetRegionValue, passed to the model
	int                      drawn;      // set when drawn
	int                      visible;      // set when visible
	Progress *      model;         // 0xA0, FileGet kind 2
	DWORD                    spare2_MAYBE;
	DWORD                    spare3_MAYBE;
	int                      effect;        // 0xAC, handle in CEffectManager, -1 for none
	int                      effect2;       // 0xB0, the same for effectKey2
	D3DVECTOR                position;      // 0xB4
	int                      angles[3];     // 0xC0
	float                    scale[3];      // 0xCC
	D3DVECTOR                spherePosition;
	D3DVECTOR                homePosition;
	D3DVECTOR                colliderOffset;
	int                      alpha;         // 0xFC
	float                    matrix[16];    // 0x100
	int                      visibility;     // result of TestModelVisible
	float                    depth;     // depth from TestModelVisible, becomes m_fZ
	int                      spare4_MAYBE;
	int                      state;         // 0x14C, 10 is gone
	float                    radius;        // 0x150
	ColliderSphereQuery      sphereQuery;   // 0x154
	ColliderSphere           collider;      // 0x178
	CollisionTreeNode *                   collisionTree;     // collision file (FileGet kind 4)
	ObjectCollisionNode *  collisionObject;     // its collision object (CSysColiManager::MakeObject)
	ObjectCollisionEntry collisionEntry;     // registered each frame with CSysColiManager

	CStageHitEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CStageHitEffect();                               // 0x000BDAE0
	virtual void Exec0Default();                           // 0x000BDBA0
	virtual void Exec1Default();                           // 0x000BDE30
	virtual void DrawListDefault(unsigned phase);        // 0x000BDFD0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
