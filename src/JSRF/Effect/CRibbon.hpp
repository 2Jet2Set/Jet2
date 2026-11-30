/* JSRF Decompilation: JSRF/Effect/CRibbon.hpp
Declarations for the object at 0x000F37B0 (see CRibbon.cpp): the action
CRibbon (vtable 0x001CF058, 0x11F0 bytes), a ribbon of marks drawn along
a list of points, derived from CActBase, which the states of CEffectSequence add
points to and which CreateRibbon makes.
*/

#ifndef CRIBBON_HPP
#define CRIBBON_HPP

#include "CLensFlare.hpp" // Progress
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Mission/CMissionGeometry.hpp" // vSubScaleAdd, vAddProd
#include "../Player/PlayerHelpers.hpp" // vDiff
#include "../Actor/CPathEnemy.hpp" // AnimationTable
#include "../Event/Action.hpp"
#include "../Player/Motion.hpp"
#include "../../MUSASHI/MMatrix.hpp"

int __cdecl ATan(float a, float b);

struct CRibbon : CActBase {
	D3DVECTOR           points[150];   // 0x44
	UINT                count;         // 0x74C
	UINT                flags;         // 0x750, bit 0 set after the first Exec0Default, bit 1 once it fades
	float               scale;         // 0x754, 1 and falling once it fades
	Progress *          model;         // 0x758
	Motion *             animation;     // 0x75C
	float               frame;         // 0x760
	ColliderSphereQuery bodies[75];    // 0x764

	CRibbon(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * firstPoint);   // 0x000F37B0
	virtual ~CRibbon();                                       // 0x000F38B0, scalar deleting destructor 0x000F3E40
	virtual void Exec0Default();                                   // 0x000F3920
	virtual void DrawListDefault(unsigned phase);                // 0x000F3A20
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000F3BB0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	void AddPoint(D3DVECTOR * point);
};

// Makes the action and returns its id, -1 when there is none free
int __cdecl CreateRibbon(D3DVECTOR * point);

#endif
