/* JSRF Decompilation: JSRF/Stage/CPlacedModel.hpp
Declarations for the object at 0x000D5E60 (see CPlacedModel.cpp): the effect
CPlacedModel (vtable 0x001CE5B0, 0xA0 bytes), a placed model that plays an
animation with a collision sphere and an object collision.
*/

#ifndef CPLACEDMODEL_HPP
#define CPLACEDMODEL_HPP

#include "CFallingStageObjects.hpp" // ColliderResult, ObjectCollisionEntry
#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, g_missionPlayer
#include "../Mission/CMissionGeometry.hpp" // vAddProd
#include "CSysTagManager.hpp" // CEffectManager, vDist
#include "../Effect/CLensFlare.hpp" // Progress
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

void __fastcall RotateCoord(int * angles, int ignored);

// What the effect reads of the file FileGet(eFILETYPE_ENEMY, 0x11, 0, 0)
// returns
// Layout: stand-in (a padded view of the enemy file's header, declared again for this reader)
struct PlacedModelFile {
	Progress * *  models;       // 0x00
	BYTE          pad_0x04[0x14];
	Motion * *     animations;   // 0x18
	BYTE          pad_0x1C[4];
	CollisionTreeNode * *      collisions;   // 0x20
};

// The angles of the effect (for RotateCoord)
struct EffectAngles {
	int x;
	int y;
	int z;
};

// A placement of the effect (0x1C bytes)
struct EffectPlacement {
	D3DVECTOR position;     // 0x00
	EffectAngles angles; // 0x0C
	DWORD     unused_0x18;
};

// What the factory reads of its parameters
// Layout: stand-in (a padded view of the record list, the same shape as GlowPropRecords)
struct PlacementList {
	BYTE                    pad_0x00[0x0C];
	UINT                    count;       // 0x0C
	EffectPlacement * placements;  // 0x10
};

// What the effect reads of a result of its collider query (ColliderResult)
// Layout: stand-in (a padded view of ColliderResult for two members)
struct ColliderHit {
	BYTE      pad_0x00[0x18];
	UINT      part;      // 0x18, the sphere that was touched
	BYTE      pad_0x1C[0x10];
	D3DVECTOR direction; // 0x2C
};

// The effect (0xA0 bytes)
struct CPlacedModel : CActBase {
	D3DVECTOR                position;    // 0x44
	EffectAngles       angles;      // 0x50
	BYTE                     pad_0x5C[4];
	int                      counter;     // 0x60
	Progress *               model;       // 0x64
	float                    light;       // 0x68, from LightStack::LightValue
	Motion *                  animation;   // 0x6C
	float                    frame;       // 0x70
	ObjectCollisionEntry objectCollision; // 0x74
	ColliderSphereQuery      query;       // 0x7C, the collider is at 0x84

	CPlacedModel(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, EffectPlacement * placement);
	virtual ~CPlacedModel();                                // 0x000D5FA0, scalar deleting destructor 0x000D62A0
	virtual void Exec0Default();                            // 0x000D6020
	virtual void Exec1Default();                            // 0x000D6090
	virtual void DrawListDefault(unsigned phase);         // 0x000D6130
	virtual void DrawListFreezeCam(unsigned phase);       // 0x000D6190
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0
};

void __cdecl MakePlacements(CActBase * parent, PlacementList * list);

inline void CPlacedModel::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

#endif
