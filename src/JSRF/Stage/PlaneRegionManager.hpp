/* JSRF Decompilation: JSRF/Stage/PlaneRegionManager.hpp
Types of the object part 0x000656D0-0x0006593E: CSysPlaneRegionManager (vtable
0x001CB094, one slot; global g_PlaneRegionManager at 0x001FB804), the list of
plane regions that the mission commands make (CMission) and the list of
members (one per CPlayer) that are tested against them every frame. The design
is that of CSysPortalManager (Timer) and CSysDeathWarpManager
(CSysDeathWarpManager).
*/

#ifndef PLANEREGIONMANAGER_HPP
#define PLANEREGIONMANAGER_HPP

#include <stddef.h>
#include <xtl.h>
#include "../../MUSASHI/CollisionPlane.hpp"


// MUSASHI geometry helpers (fastcall: first two arguments in ecx, edx)
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);

// The four points of a section as the mission data gives them
struct PlaneRegionSource {
	D3DVECTOR p0;        // 0x00
	D3DVECTOR p1;        // 0x0C
	D3DVECTOR p2;        // 0x18
	D3DVECTOR p3;        // 0x24
};

// What a member that crosses a region leaves in the buffer (0x0C bytes)
struct PlaneHit {
	DWORD regionData_MAYBE;
	DWORD regionState_MAYBE;
	DWORD controllerIndex; // 0x08, the member's (PlaneRegionMember in PlayerHelpers.hpp)
};

// A plane region (0x70 bytes): two planes; the hits of this frame
struct PlaneRegion {
	TrianglePlane       a;          // 0x00
	TrianglePlane       b;          // 0x30
	PlaneRegion * * prevNext;   // 0x60
	PlaneRegion *   next;       // 0x64
	PlaneHit *      hits;       // 0x68, in the buffer of the manager
	int                 hitCount;   // 0x6C
};

// A member tested against the regions (0x44 bytes; CPlayer::CPlayer keeps
// one and sets its controllerIndex)
struct PlaneRegionMember {
	SegmentRecord              line;     // 0x00
	DWORD                     regionData_MAYBE;
	DWORD                     regionState_MAYBE;
	DWORD                     controllerIndex; // 0x38
	PlaneRegionMember * * prevNext; // 0x3C
	PlaneRegionMember *   next;     // 0x40
};

struct CSysPlaneRegionManager {
	PlaneRegion *         regions;      // 0x04
	PlaneRegion * *       regionsTail;  // 0x08
	PlaneRegionMember *   members;      // 0x0C
	PlaneRegionMember * * membersTail;  // 0x10
	PlaneHit *            buffer;       // 0x14, the hits of all regions of a frame
	int                       used;         // 0x18, hits already in the buffer

	// Layout: stand-in (the buffer's size is the number 0x2EE0 where sizeof(PlaneHit) times its count belongs)
	// Inline: the scalar deleting destructor 0x00065910 releases the buffer
	CSysPlaneRegionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members), buffer((PlaneHit *)operator new(0x2EE0)), used(0) { }
	virtual ~CSysPlaneRegionManager();

	PlaneRegion * AddPlaneRegion(PlaneRegionSource * section);
	void freePlaneRegion(void * regionToFree);
	PlaneRegionMember * AddMember();
	void RemoveMember(void * memberToRemove);
	void SetMemberSegment(void * member, D3DVECTOR * previous, D3DVECTOR * position);
	void calledDuringExec0Default();
};
extern CSysPlaneRegionManager g_PlaneRegionManager;

#endif
