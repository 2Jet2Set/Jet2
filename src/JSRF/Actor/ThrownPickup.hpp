/* JSRF Decompilation: JSRF/Actor/ThrownPickup.hpp
Declarations for the object at 0x000C6690 (see ThrownPickup.cpp): a thrown
pickup of the mission (vtable 0x001CE030) and the function that throws two of
them.
*/

#ifndef THROWNPICKUP_HPP
#define THROWNPICKUP_HPP

#include "../Player/CPlayer.hpp" // PickupList, MissionBinPickup, OffCnt
#include "../Mission/CMissionGeometry.hpp" // vProd, vAddProd
#include "../Player/PlayerHelpers.hpp" // vAdd, vSum, vDot
#include "ThrownObject.hpp" // CollisionQuery
#include "../../MUSASHI/MMatrix.hpp"

eACTID spawnPickupList(CActBase * parent, OffCnt * pickupList);

// Directions (to the left and to the right of the heading, turned by
// TransformNormal) in which two pickups are thrown
extern D3DVECTOR g_pickupRightOffset_MAYBE;
extern D3DVECTOR g_pickupLeftOffset_MAYBE;

// The pickup that flies off (0xD0 bytes): it makes a PickupList of one
// pickup and moves it along a path that bounces on the stage.
struct CThrownPickup : CActBase {
	eACTID         pickupList;  // 0x44, the PickupList that holds its pickup
	D3DVECTOR      previous;    // 0x48
	D3DVECTOR      position;    // 0x54
	D3DVECTOR      velocity;    // 0x60
	int            state;       // 0x6C, 0 flying, 1 on the ground, 2 to delete
	UINT           settleFrames; // 0x70, frames since the second bounce
	UINT           flightFrames; // 0x74, frames in the air
	UINT           bounces;     // 0x78
	CollisionQuery query;       // 0x7C
	D3DVECTOR      center;      // 0xC0
	float          radius;      // 0xCC

	CThrownPickup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * velocity, DWORD type);
	virtual void Exec0Default();  // 0x000C6A90
	virtual void Exec1Default();  // 0x000C6B50

	void PlaceQueryBox();
	void Bounce();
};

// Throws two pickups from a position, to the left and to the right of the direction
void __cdecl SpawnPickupPair(D3DVECTOR * position, D3DVECTOR * direction);

#endif
