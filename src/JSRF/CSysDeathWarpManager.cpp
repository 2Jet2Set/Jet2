/* JSRF Decompilation: JSRF/CSysDeathWarpManager.cpp
Object part 0x00024970-0x00024C8F: CSysDeathWarpManager (vtable 0x001C4D50, one
slot; global g_DeathWarpManager at 0x001EC050), the list of death warp regions
and the list of members that are tested against them, the same design as
CSysPortalManager (Timer) and CSysRacePathManager (RacePathManager).

Edges. The functions in front (0x000243F0-0x0002470F) are CFadeManager
(CFadeManager); the next function, 0x00024C90, is the constructor of another
class (CCacheBuilder). No object boundary falls between
them, so this may be one object with CFadeManager and the Event classes.

The scalar deleting destructor 0x00024C70 is generated where the global is
defined (inline destructor), as for g_PortalManager.
*/

#include "CSysDeathWarpManager.hpp"

// Removes a member; folded into the identical method of CSysTeleporterManager
// (0x0001DEF0).
void CSysDeathWarpManager::UnlinkMember(void * memberToUnlink) {
	DeathWarpMember * member = (DeathWarpMember *)memberToUnlink;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Inline: the scalar deleting destructor 0x00024C70 stores the vtable only
inline CSysDeathWarpManager::CSysDeathWarpManager() : warps(NULL), warpsTail(&warps), members(NULL), membersTail(&members), unknown5(0) {
}

// Address: 0x00024970
// Status: matching
// Adds a region: the two planes of each section are built from its points.
DeathWarp * CSysDeathWarpManager::AddDeathWarp(DeathWarpSource * source) {
	UINT words = (source->count * sizeof(DeathWarpPlanes) + sizeof(DeathWarp)) / sizeof(DWORD) + 1;
	DeathWarp * warp = (DeathWarp *)operator new(words * sizeof(DWORD));
	warp->planes = (DeathWarpPlanes *)(warp + 1);
	warp->count = source->count;
	for (UINT i = 0; i < warp->count; i++) {
		DeathWarpSection * src = &source->sections[i];
		MakeTriangle((float *)&warp->planes[i].a, (float *)&src->p0, (float *)&src->p3, (float *)&src->p2);
		MakeTriangle((float *)&warp->planes[i].b, (float *)&src->p0, (float *)&src->p2, (float *)&src->p1);
	}
	warp->id = source->id;
	warp->position = source->position;
	warp->angles[0] = source->angles[0];
	warp->angles[1] = source->angles[1];
	warp->angles[2] = source->angles[2];
	warp->section = source->section;
	warp->next = NULL;
	*this->warpsTail = warp;
	warp->prevNext = this->warpsTail;
	this->warpsTail = &warp->next;
	return warp;
}

// Address: 0x00024A70
// Status: matching
void CSysDeathWarpManager::freeDeathWarp(void * warpToFree) {
	DeathWarp * warp = (DeathWarp *)warpToFree;
	*warp->prevNext = warp->next;
	if (warp->next != NULL) {
		warp->next->prevNext = warp->prevNext;
	} else {
		this->warpsTail = warp->prevNext;
	}
	operator delete(warp);
}

// Address: 0x00024AB0
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
DeathWarpMember * CSysDeathWarpManager::AddMember() {
	DeathWarpMember * member = (DeathWarpMember *)operator new(sizeof(DeathWarpMember));
	member->crossed = FALSE;
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00024AE0
// Status: matching
// Finds, for every member, the last region with a section whose plane its
// line crosses, and takes the region's data.
void CSysDeathWarpManager::calledDuringExec0Default() {
	for (DeathWarpMember * member = this->members; member != NULL; member = member->next) {
		for (DeathWarp * warp = this->warps; warp != NULL; warp = warp->next) {
			for (UINT i = 0; i < warp->count; i++) {
				D3DVECTOR hit;
				if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&warp->planes[i].a) && IsPointBetween((float *)&member->line, (float *)&hit) &&
				    IsInTriangle((float *)&warp->planes[i].a, (float *)&hit)) {
					member->crossed = TRUE;
					member->id = warp->id;
					member->hit = hit;
					member->position = warp->position;
					member->angles[0] = warp->angles[0];
					member->angles[1] = warp->angles[1];
					member->angles[2] = warp->angles[2];
					member->section = warp->section;
					break;
				}
				if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&warp->planes[i].b) && IsPointBetween((float *)&member->line, (float *)&hit) &&
				    IsInTriangle((float *)&warp->planes[i].b, (float *)&hit)) {
					member->crossed = TRUE;
					member->id = warp->id;
					member->hit = hit;
					member->position = warp->position;
					member->angles[0] = warp->angles[0];
					member->angles[1] = warp->angles[1];
					member->angles[2] = warp->angles[2];
					member->section = warp->section;
					break;
				}
			}
		}
	}
}

inline CSysDeathWarpManager::~CSysDeathWarpManager() {
}

// Address: 0x0018AD40
// Status: matching
// Symbol: _$E1
// Address: 0x0018C980
// Status: matching
// Symbol: _$E2
// Address: 0x001EC050
CSysDeathWarpManager g_DeathWarpManager;

// Address: 0x00024C70
// Status: matching
// CSysDeathWarpManager::`scalar_deleting_destructor', generated with the
// global.
