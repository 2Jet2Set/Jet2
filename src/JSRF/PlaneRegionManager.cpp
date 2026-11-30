/* JSRF Decompilation: JSRF/PlaneRegionManager.cpp
Object part 0x000656D0-0x0006593E: CSysPlaneRegionManager (vtable 0x001CB094,
one slot; global g_PlaneRegionManager at 0x001FB804), see PlaneRegionManager.hpp.

Edges. The part in front is the particle system (CParticleSystem.cpp), whose last
function is its scalar deleting destructor 0x000656B0 (the system's vtable
0x001CB040 ends at 0x001CB090 and the next vtable, 0x001CB094, is this
manager's). The part behind starts at 0x00065940 (initInputs, the input
reader), a different object. This one starts with the function that adds a
region and goes on in the order of CSysPortalManager (Timer.cpp): add
a region, remove it, add a member, remove it, set the member's line, the
per frame test, the destructor.

The scalar deleting destructor 0x00065910 is generated where the global is
defined (inline destructor), as for g_PortalManager.
*/

#include "PlaneRegionManager.hpp"

// Address: 0x000656D0
// Status: matching
// Adds a region made of the two planes of a section.
PlaneRegion * CSysPlaneRegionManager::AddPlaneRegion(PlaneRegionSource * section) {
	PlaneRegion * region = (PlaneRegion *)operator new(sizeof(PlaneRegion));
	MakeTriangle((float *)&region->a, (float *)&section->p0, (float *)&section->p3, (float *)&section->p2);
	MakeTriangle((float *)&region->b, (float *)&section->p0, (float *)&section->p2, (float *)&section->p1);
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}

// Address: 0x00065730
// Status: matching
// Removes a region.
void CSysPlaneRegionManager::freePlaneRegion(void * regionToFree) {
	PlaneRegion * region = (PlaneRegion *)regionToFree;
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	operator delete(region);
}

// Address: 0x00065770
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it); returns it.
PlaneRegionMember * CSysPlaneRegionManager::AddMember() {
	PlaneRegionMember * member = (PlaneRegionMember *)operator new(sizeof(PlaneRegionMember));
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x000657A0
// Status: matching
// Removes a member.
void CSysPlaneRegionManager::RemoveMember(void * memberToRemove) {
	PlaneRegionMember * member = (PlaneRegionMember *)memberToRemove;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x000657E0
// Status: matching
// Sets a member's line from the previous to the current position. Called on
// g_PlaneRegionManager and g_RacePathManager (CPlayer::Exec0Default); does not
// use this.
void CSysPlaneRegionManager::SetMemberSegment(void * member, D3DVECTOR * previous, D3DVECTOR * position) {
	MakeSegment((float *)member, (float *)previous, (float *)position);
}

// Address: 0x00065800
// Status: matching
// Gives every region the hits of this frame: the members whose line crosses
// the front of one of its planes. Original defect: the count of hits already
// in the buffer (used) is zero throughout, so every region's hits start at
// the start of the buffer.
void CSysPlaneRegionManager::calledDuringExec0Default() {
	this->used = 0;
	for (PlaneRegion * region = this->regions; region != NULL; region = region->next) {
		region->hits = this->buffer + this->used;
		PlaneRegionMember * member = this->members;
		region->hitCount = 0;
		for (; member != NULL; member = member->next) {
			if (vDot(&member->line.direction, &region->a.normal) < 0.0f) {
				D3DVECTOR hit;
				if ((IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&region->a) && IsPointBetween((float *)&member->line, (float *)&hit) &&
				     IsInTriangle((float *)&region->a, (float *)&hit)) ||
				    (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&region->b) && IsPointBetween((float *)&member->line, (float *)&hit) &&
				     IsInTriangle((float *)&region->b, (float *)&hit))) {
					region->hits[region->hitCount].regionData_MAYBE = member->regionData_MAYBE;
					region->hits[region->hitCount].regionState_MAYBE = member->regionState_MAYBE;
					region->hits[region->hitCount].controllerIndex = member->controllerIndex;
					region->hitCount++;
				}
			}
		}
	}
}

inline CSysPlaneRegionManager::~CSysPlaneRegionManager() {
	if (buffer) {
			operator delete(buffer);
		}
}

// Address: 0x0018AE20
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA30
// Status: matching
// Symbol: _$E2
// Address: 0x001FB804
CSysPlaneRegionManager g_PlaneRegionManager;

// Address: 0x00065910
// Status: matching
// CSysPlaneRegionManager::`scalar_deleting_destructor', generated with the
// global.
