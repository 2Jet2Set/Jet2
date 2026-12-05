/* JSRF Decompilation: JSRF/Stage/CSysDeathWarpManager.hpp
Types of the object part 0x00024970-0x00024C8F: CSysDeathWarpManager (global
g_DeathWarpManager), the death warp regions it keeps and the members tested
against them (CPlayer keeps one member each).
*/

#ifndef CSYSDEATHWARPMANAGER_HPP
#define CSYSDEATHWARPMANAGER_HPP

#include <stddef.h>
#include <xtl.h>
#include "../../MUSASHI/CollisionPlane.hpp"


// MUSASHI geometry helpers (fastcall: first two arguments in ecx, edx)

// A region as read from the mission data: four points per section (0x30
// bytes each) and the data the region hands to a member that enters it
struct DeathWarpSection {
	D3DVECTOR p0;        // 0x00
	D3DVECTOR p1;        // 0x0C
	D3DVECTOR p2;        // 0x18
	D3DVECTOR p3;        // 0x24
};
struct DeathWarpSource {
	DWORD                  id;          // 0x00
	DeathWarpSection * sections;    // 0x04
	UINT                   count;       // 0x08
	DWORD                  unused_0x0C;
	D3DVECTOR              position;    // 0x10, copied to member->warpPosition
	DWORD                  section;     // 0x1C, race section a member takes
	DWORD                  angles[3];   // 0x20, copied to member->angles
	DWORD                  unused_0x2C;
};

// A region (0x30 bytes, followed by two planes per section)
struct DeathWarp {
	struct DeathWarpPlanes * planes;    // 0x00, the planes that follow
	UINT                         count;     // 0x04
	DWORD                        id;        // 0x08
	D3DVECTOR                    position;  // 0x0C
	DWORD                        angles[3];     // 0x18
	DWORD                        section;       // 0x24
	DeathWarp * *            prevNext;  // 0x28
	DeathWarp *              next;      // 0x2C
};
struct DeathWarpPlanes {
	TrianglePlane a;
	TrianglePlane b;
};

// A member tested against the regions (0x68 bytes)
struct DeathWarpMember {
	SegmentRecord                line;         // 0x00
	DeathWarpMember * *     prevNext;     // 0x30
	DeathWarpMember *       next;         // 0x34
	BOOL                        crossed;      // 0x38
	DWORD                       id;           // 0x3C, of the region crossed (CPlayer picks Drown, 690 or 750 by it)
	D3DVECTOR                   hit;          // 0x40, where the line crossed the plane
	D3DVECTOR                   position;     // 0x4C, of the region
	DWORD                       angles[3];    // 0x58, angles (x, y, z) the player is put at
	DWORD                       section;      // 0x64, race section it takes
};

struct CSysDeathWarpManager {
	DeathWarp *           warps;        // 0x04
	DeathWarp * *         warpsTail;    // 0x08
	DeathWarpMember *     members;      // 0x0C
	DeathWarpMember * *   membersTail;  // 0x10
	DWORD                     unknown5;     // 0x14

	CSysDeathWarpManager();
	virtual ~CSysDeathWarpManager();

	DeathWarp * AddDeathWarp(DeathWarpSource * source);
	void freeDeathWarp(void * warpToFree);
	DeathWarpMember * AddMember();
	void UnlinkMember(void * memberToUnlink);
	void calledDuringExec0Default();
	// The body is CSysPortalManager::SetMemberLine's, folded with it
	void SetMemberLine(DeathWarpMember * member, D3DVECTOR * previous, D3DVECTOR * position);
};
extern CSysDeathWarpManager g_DeathWarpManager;

#endif
