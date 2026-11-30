/* JSRF Decompilation: JSRF/CSysCameraRegionManager.cpp
Object part 0x00039920-0x00039B4E: CSysCameraRegionManager (vtable
0x001CA168, one slot; global g_CameraRegionManager at 0x001EFC74), see
CSysCameraRegionManager.hpp.

Edges. The part in front is the logo files of FileManager (LogoFiles.cpp), which
ends with readLogo at 0x39920; its functions carry EH handlers and these do
not, and no function of one calls an address of the other. The part behind starts at 0x39B50. The design is that of
CSysChallengeRegionManager (CSysChallengeRegionManager.cpp), which also starts with the
function that adds a region.
*/

#include "CSysCameraRegionManager.hpp"

// Address: 0x00039920
// Status: matching
// Adds a region (copies what the mission command gives).
CameraRegion * CSysCameraRegionManager::AddCameraRegion(CameraRegionSource * source) {
	CameraRegion * region = (CameraRegion *)operator new(sizeof(CameraRegion));
	region->volume = source->volume;
	region->mode = source->mode;
	region->cameraPositionBits[0] = source->cameraPositionBits[0];
	region->cameraPositionBits[1] = source->cameraPositionBits[1];
	region->cameraPositionBits[2] = source->cameraPositionBits[2];
	region->settings = source->settings;
	region->duration = source->duration;
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}

// Address: 0x000399C0
// Status: matching
// Removes a region.
void CSysCameraRegionManager::freeCameraRegion(void * regionToFree) {
	CameraRegion * region = (CameraRegion *)regionToFree;
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	operator delete(region);
}

// Address: 0x00039A10
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it); returns it.
CameraRegionMember * CSysCameraRegionManager::AddMember() {
	CameraRegionMember * member = (CameraRegionMember *)operator new(sizeof(CameraRegionMember));
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00039A40
// Status: matching
// Symbol: ?RemoveCameraMember@CSysCameraRegionManager@@QAEXPAX@Z
// Removes a member.
void CSysCameraRegionManager::RemoveCameraMember(void * memberToRemove) {
	CameraRegionMember * member = (CameraRegionMember *)memberToRemove;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Sets a member's position; folded into the identical
// CSysBoxRegionManager::SetMemberPosition (0x00066AB0).
void CSysCameraRegionManager::SetMemberPosition(void * member, D3DVECTOR * position) {
	((CameraRegionMember *)member)->position = *position;
}

// Address: 0x00039A80
// Status: matching
// Finds, for every member, the first region it is inside and takes that
// region's camera values.
void CSysCameraRegionManager::calledDuringExec() {
	for (CameraRegionMember * member = this->members; member != NULL; member = member->next) {
		member->active = FALSE;
		for (CameraRegion * region = this->regions; region != NULL; region = region->next) {
			if (someVecsDirectionCheck((D3DVECTOR *)member, (D3DVECTOR *)region)) {
				member->active = TRUE;
				member->mode = region->mode;
				member->cameraPosition = region->cameraPosition;
				member->settings = region->settings;
				member->duration = region->duration;
				break;
			}
			if (member->active) {
				break;
			}
		}
	}
}

inline CSysCameraRegionManager::~CSysCameraRegionManager() {
}

// Address: 0x0018AD50
// Status: matching
// Symbol: _$E1
// Address: 0x0018C990
// Status: matching
// Symbol: _$E2
// Address: 0x001EFC74
CSysCameraRegionManager g_CameraRegionManager;

// Address: 0x00039B30
// Status: matching
// CSysCameraRegionManager::`scalar_deleting_destructor', generated with
// the global.
