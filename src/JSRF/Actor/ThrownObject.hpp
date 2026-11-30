/* JSRF Decompilation: JSRF/Actor/ThrownObject.hpp
Declarations for the object at 0x000C4CF0 (see ThrownObject.cpp): the base
class CThrownObject (vtable 0x001CDE60, 0x100 bytes) of the thrown objects of
the mission and the four classes derived from it (vtables 0x1CDEB0, 0x1CDF00,
0x1CDF50 and 0x1CDFA0): a position, a destination, a direction with its
angles, and a cylinder collider.
*/

#ifndef THROWNOBJECT_HPP
#define THROWNOBJECT_HPP

#include "../Mission/MissionObjectManager.hpp" // CMissionGeometry, g_missionGeometry
#include "../Stage/CFadingModel.hpp" // CollisionQuery
#include "../../MUSASHI/MMatrix.hpp"

extern ColliderCylinder g_thrownCylinder;

struct CThrownObject : CActBase {
	D3DVECTOR      position;     // 0x44
	D3DVECTOR      destination;  // 0x50, where the object goes this frame
	D3DVECTOR      direction;    // 0x5C, unit length or zero
	D3DVECTOR      hitNormal;    // 0x68, of the last contact
	int            angles[3];    // 0x74, the heading of the direction
	int            spin;     // 0x80, spin, 0xCCC more each frame
	BOOL           hit;          // 0x84, set by a contact
	int            collisionsOn;     // 0x88, 1
	int            framesLeft;     // 0x8C, frames left, 0xB4
	Progress *     model;     // 0x90, the model drawn
	CollisionQuery query;        // 0x94
	ColliderCylinderQuery cylinderQuery; // 0xD8
	ColliderCylinder * cylinder; // 0xFC, the collider of the query (from CSysColiManager::createColliderCylinder)

	CThrownObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual ~CThrownObject();                               // 0x000C4E50, scalar deleting destructor 0x000C57E0
	virtual void Exec0Default();                           // 0x000C4EB0
	virtual void Exec1Default();                           // 0x000C5040
	virtual void DrawListDefault(unsigned phase);        // 0x000C5170
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
	virtual void Advance() {}
	virtual void OnHit() {}
	virtual void DrawModel() {}
};

// The derived classes add no members (0x100 bytes). Their inline slots are
// folded by the linker where identical: 0x000C55F0 (slot 0x40 of 0x1CDEB0,
// 0x1CDF00 and 0x1CDFA0), 0x000C5380 (slot 0x44 of 0x1CDEB0 and 0x1CDF00) and
// 0x000C5270 (slot 0x48 of all four).
struct CThrownKind0 : CThrownObject {
	CThrownKind0(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual void Advance();
	virtual void OnHit();
	virtual void DrawModel();   // 0x000C5270
};

struct CThrownKind1 : CThrownObject {
	CThrownKind1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual void Advance();
	virtual void OnHit();   // 0x000C5380
	virtual void DrawModel();
};

struct CThrownKind2 : CThrownObject {
	CThrownKind2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual void Advance();   // 0x000C5490
	virtual void OnHit();   // 0x000C54B0
	virtual void DrawModel();
};

struct CThrownKind3 : CThrownObject {
	CThrownKind3(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);
	virtual void Advance();   // 0x000C55F0
	virtual void OnHit();   // 0x000C5610
	virtual void DrawModel();
};

// Makes the thrown object of a kind (0 to 3) at a position going along a direction
void __cdecl SpawnThrownObject(CActBase * parent, D3DVECTOR * position, D3DVECTOR * direction, UINT kind);

#endif
