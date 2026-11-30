/* JSRF Decompilation: JSRF/ExitNameRegionManager.cpp
Object part 0x0001DC20-0x0001DDFF: CSysExitNameRegionManager (vtable
0x001C45C0, one slot; global g_ExitNameRegionManager at 0x001EBAA8), see
ExitNameRegionManager.hpp.

Edges. The part in front is CFullScreenView (CFullScreenView.cpp), which ends
with its scalar deleting destructor at 0x1DC00; its functions carry EH
handlers and these do not. This part ends with its own scalar deleting
destructor (0x1DDE0, the only store of the vtable 0x1C45C0), and 0x1DE00 is
CSysTeleporterManager::AddTeleporter (CSysTeleporterManager.cpp), the next manager of
the same design (see CSysCameraRegionManager, CSysCameraRegionManager.cpp). The caller
of the member functions is CPlayer (the member add and remove).
*/

#include "ExitNameRegionManager.hpp"

// Address: 0x0001DC20
// Status: matching
// Adds a region (copies what the mission command gives; the four values at
// the end of the source are rotated by one place).
void * CSysExitNameRegionManager::AddRegion(void * regionSource) {
	ExitNameRegionSource * source = (ExitNameRegionSource *)regionSource;
	ExitNameRegion * region = (ExitNameRegion *)operator new(sizeof(ExitNameRegion));
	region->volume = source->volume;
	region->name = source->name;
	region->nameParam0_MAYBE = source->nameParam0_MAYBE;
	region->nameParam1_MAYBE = source->nameParam1_MAYBE;
	region->nameParam2_MAYBE = source->nameParam2_MAYBE;
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}

// Address: 0x0001DCA0
// Status: matching
// Removes a region.
void CSysExitNameRegionManager::freeExitNameRegion(void * regionToFree) {
	ExitNameRegion * region = (ExitNameRegion *)regionToFree;
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	operator delete(region);
}

// Address: 0x0001DCF0
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
ExitNameMember * CSysExitNameRegionManager::AddMember() {
	ExitNameMember * member = (ExitNameMember *)operator new(sizeof(ExitNameMember));
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x0001DD20
// Status: matching
// Removes a member.
void CSysExitNameRegionManager::RemoveMember(void * memberToRemove) {
	ExitNameMember * member = (ExitNameMember *)memberToRemove;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x0001DD60
// Status: matching
// Finds, for every member, the first region it is inside and takes that
// region's name and values.
void CSysExitNameRegionManager::calledDuringExec() {
	for (ExitNameMember * member = this->members; member != NULL; member = member->next) {
		member->active = FALSE;
		for (ExitNameRegion * region = this->regions; region != NULL; region = region->next) {
			if (someVecsDirectionCheck((D3DVECTOR *)member, (D3DVECTOR *)region)) {
				member->active = TRUE;
				member->name = region->name;
				member->nameParams_MAYBE = region->nameParams_MAYBE;
				break;
			}
			if (member->active) {
				break;
			}
		}
	}
}

inline CSysExitNameRegionManager::~CSysExitNameRegionManager() {
}

// Address: 0x0018AD20
// Status: matching
// Symbol: _$E1
// Address: 0x0018C960
// Status: matching
// Symbol: _$E2
// Address: 0x001EBAA8
CSysExitNameRegionManager g_ExitNameRegionManager;

// Address: 0x0001DDE0
// Status: matching
// CSysExitNameRegionManager::`scalar_deleting_destructor', generated with
// the global.
