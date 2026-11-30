/* JSRF Decompilation: JSRF/CSysBoxRegionManager.cpp
Object 0x00066990-0x00066BAF: CSysBoxRegionManager (vtable 0x001CB0F0, one
slot; global g_BoxRegionManager at 0x001FB8CC), see CSysBoxRegionManager.hpp.

Edges. The part in front is FRNG (FRNG.cpp), whose last function is
seed (0x66980); this object starts with the function that adds a region, as
CSysPlaneRegionManager does (PlaneRegionManager.cpp), and its vtable 0x001CB0F0
follows the float of FRNG::get in .rdata. The part behind starts at 0x66BB0
(CSysRacePathManager, RacePathManager.cpp). The scalar deleting destructor
0x66B80 is generated where the global is defined (inline destructor), as for
g_PlaneRegionManager.
*/

#include <string.h>
#include "CSysBoxRegionManager.hpp"

// Address: 0x00066990
// Status: matching
// Adds a region (a copy of the volumes the mission command gives).
BoxArea * CSysBoxRegionManager::AddBoxRegion(AreaSource * source) {
	BoxArea * region = (BoxArea *)operator new(sizeof(BoxArea));
	region->volumes = (AreaVolume *)operator new(source->count * sizeof(AreaVolume));
	memcpy(region->volumes, source->volumes, source->count * sizeof(AreaVolume));
	region->count = source->count;
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}

// Address: 0x00066A00
// Status: matching
// Removes a region.
void CSysBoxRegionManager::freeBoxRegion(unsigned * regionToFree) {
	BoxArea * region = (BoxArea *)regionToFree;
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	if (region->volumes != NULL) {
		operator delete(region->volumes);
	}
	operator delete(region);
}

// Address: 0x00066A40
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
BoxAreaMember * CSysBoxRegionManager::AddMember() {
	BoxAreaMember * member = (BoxAreaMember *)operator new(sizeof(BoxAreaMember));
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00066A70
// Status: matching
// Removes a member.
void CSysBoxRegionManager::RemoveMember(void * memberToRemove) {
	BoxAreaMember * member = (BoxAreaMember *)memberToRemove;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x00066AB0
// Status: matching
// Symbol: ?SetMemberPosition@CSysBoxRegionManager@@QAEXPAXPAU_D3DVECTOR@@@Z
// Sets a member's position. Also called on g_ExitNameRegionManager
// (CPlayer::Exec0Default); does not use this.
void CSysBoxRegionManager::SetMemberPosition(void * member, D3DVECTOR * position) {
	*(D3DVECTOR *)member = *position;
}

// Address: 0x00066AD0
// Status: matching
// Gives every region the hits of this frame: the members that are inside one
// of its volumes. Original defect: the count of hits so far (used) is the
// number of all hits, so a region's hits start in the buffer after those of
// the regions in front of it.
void CSysBoxRegionManager::calledDuringExec0Default() {
	this->used = 0;
	for (BoxArea * region = this->regions; region != NULL; region = region->next) {
		region->hits = this->buffer + this->used;
		BoxAreaMember * member = this->members;
		region->hitCount = 0;
		for (; member != NULL; member = member->next) {
			UINT i;
			for (i = 0; i < region->count; i++) {
				if (someVecsDirectionCheck((D3DVECTOR *)member, (D3DVECTOR *)((BYTE *)region->volumes + i * sizeof(AreaVolume)))) {
					break;
				}
			}
			if (i < region->count) {
				region->hits[region->hitCount].kind = member->regionData_MAYBE;
				region->hits[region->hitCount].id = member->regionState_MAYBE;
				region->hitCount++;
				this->used++;
			}
		}
	}
}

inline CSysBoxRegionManager::~CSysBoxRegionManager() {
	if (buffer) {
			operator delete(buffer);
		}
}

// Address: 0x0018AE70
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA60
// Status: matching
// Symbol: _$E2
// Address: 0x001FB8CC
CSysBoxRegionManager g_BoxRegionManager;

// Address: 0x00066B80
// Status: matching
// CSysBoxRegionManager::`scalar_deleting_destructor', generated with the
// global.

