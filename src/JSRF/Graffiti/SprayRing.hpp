/* JSRF Decompilation: JSRF/Graffiti/SprayRing.hpp
Declarations for the object at 0x000EAD20 (see SprayRing.cpp): the action
CSprayRing (vtable 0x001CEE90), a model drawn with a vertex shader of
CMusashi in the pass 11, derived from CActBase.
*/

#ifndef SPRAYRING_HPP
#define SPRAYRING_HPP

#include "../Mission/CWeightedProgress_MAYBE.hpp" // Progress, g_lighting, g_texIndexPerStage
#include "../Player/CPlayer.hpp" // ColliderSphereQuery
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "CSprayer.hpp" // CFlock, MakeSprayRing, vDiff, vNormalized
#include "../Stage/CFadingModel.hpp" // vMultNorm
#include "../Actor/CAimingWalker.hpp" // ATan
#include "../../MUSASHI/MMatrix.hpp"

struct CSprayRing : CActBase {
	D3DVECTOR           position;    // 0x44
	D3DVECTOR           radiusFade;    // 0x50, (0, 1, 0)
	Progress *          model;       // 0x5C
	ColliderSphereQuery body;        // 0x60

	CSprayRing(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position);   // 0x000EAD20
	virtual ~CSprayRing();                                       // 0x000EADE0, scalar deleting destructor 0x000EB1E0
	virtual void Exec0Default();                                   // 0x000EB200
	virtual void Exec1Default();                                   // inline, an empty body folded into 0x00011C90
	virtual void DrawListDefault(unsigned phase);                // 0x000EAE40
	virtual void DrawListFreezeCam(unsigned phase);              // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	void PlaceColliderSpheres();
};

#endif
