/* JSRF Decompilation: JSRF/Actor/CSysTeleporterManager.cpp
The object CSysTeleporterManager (vtable at the constructor of the global g_TeleporterManager,
0x001EBABC), 0x0001DE00-0x0001E13F. It has the design of CSysExitNameRegionManager in front of it
(ExitNameRegionManager.cpp) and of CSysCameraRegionManager (CSysCameraRegionManager.cpp): add region, remove region,
add member, remove member, exec, scalar deleting destructor.
*/

#include "../Event/EventPlayerTypes.hpp"
#include "../../MUSASHI/CollisionPlane.hpp"
#include "../Event/CEventCamera.hpp"   // CEventCamera


// What CMission::runNonblockingCmd hands over (0x60 bytes): the four corners
// of the gate, then the run behind it (read by offset)
struct TeleporterSource {
	D3DVECTOR corners[4];   // 0x00
	D3DVECTOR start;        // 0x30
	D3DVECTOR end;          // 0x3C
	DWORD     pad_0x48[2];
	D3DVECTOR cameraPosition; // 0x50, the player camera after the teleport
};

#include "PortalMember.hpp"
#include "CSysTeleporterManager.hpp"

// Address: 0x0001DE00
// Status: matching
// Adds a teleporter: two planes through the corners of the gate (MakeTriangle
// makes a plane from three points) and the run behind it; returns it.
void * CSysTeleporterManager::AddTeleporter(void * teleporterSource) {
	TeleporterSource * source = (TeleporterSource *)teleporterSource;
	TeleporterManagerData * manager = (TeleporterManagerData *)this;
	Teleporter * teleporter = (Teleporter *)operator new(sizeof(Teleporter));
	MakeTriangle((float *)&teleporter->a, &source->corners[0].x, &source->corners[3].x, &source->corners[2].x);
	MakeTriangle((float *)&teleporter->b, &source->corners[0].x, &source->corners[2].x, &source->corners[1].x);
	teleporter->start = source->start;
	teleporter->end = source->end;
	teleporter->cameraPosition = source->cameraPosition;
	teleporter->next = NULL;
	*manager->teleportersTail = teleporter;
	teleporter->prevNext = manager->teleportersTail;
	manager->teleportersTail = &teleporter->next;
	return teleporter;
}

// Address: 0x0001DEA0
// Status: matching
// Removes a teleporter.
void CSysTeleporterManager::freeTeleporter(void * teleporterToFree) {
	Teleporter * teleporter = (Teleporter *)teleporterToFree;
	TeleporterManagerData * manager = (TeleporterManagerData *)this;
	*teleporter->prevNext = teleporter->next;
	if (teleporter->next != NULL) {
		teleporter->next->prevNext = teleporter->prevNext;
	} else {
		manager->teleportersTail = teleporter->prevNext;
	}
	operator delete(teleporter);
}

// Address: 0x0001E0D0
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
void * CSysTeleporterManager::AddMember() {
	TeleporterManagerData * manager = (TeleporterManagerData *)this;
	TeleporterMember * member = new TeleporterMember;
	D3DVECTOR zero = { 0.0f, 0.0f, 0.0f };
	MakeSegment((float *)&member->line, (float *)&zero, (float *)&zero);
	member->crossed = FALSE;
	member->next = NULL;
	*manager->membersTail = member;
	member->prevNext = manager->membersTail;
	manager->membersTail = &member->next;
	return member;
}

// Address: 0x0001DEF0
// Status: matching
// Symbol: ?UnlinkMember@CSysTeleporterManager@@QAEXPAX@Z
// Removes a member. The portal and death warp managers have the same method
// (CSysPortalManager, CSysDeathWarpManager); the linker keeps this copy for all three.
void CSysTeleporterManager::UnlinkMember(void * memberToUnlink) {
	TeleporterManagerData * manager = (TeleporterManagerData *)this;
	TeleporterMember * member = (TeleporterMember *)memberToUnlink;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		manager->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x0001DF30
// Status: matching
// Finds, for every member, the last teleporter with a plane whose front the
// member's line crosses, and takes the run behind it.
void CSysTeleporterManager::calledDuringExec0Default() {
	TeleporterManagerData * manager = (TeleporterManagerData *)this;
	for (TeleporterMember * member = manager->members; member != NULL; member = member->next) {
		for (Teleporter * teleporter = manager->teleporters; teleporter != NULL; teleporter = teleporter->next) {
			D3DVECTOR hit;
			if (vDot(&member->line.direction, &teleporter->a.normal) < 0.0f && IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&teleporter->a) &&
			    IsPointBetween((float *)&member->line, (float *)&hit) && IsInTriangle((float *)&teleporter->a, (float *)&hit)) {
				member->crossed = TRUE;
				member->start = teleporter->start;
				member->end = teleporter->end;
				member->cameraPosition = teleporter->cameraPosition;
				break;
			}
			if (vDot(&member->line.direction, &teleporter->b.normal) < 0.0f && IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&teleporter->b) &&
			    IsPointBetween((float *)&member->line, (float *)&hit) && IsInTriangle((float *)&teleporter->b, (float *)&hit)) {
				member->crossed = TRUE;
				member->start = teleporter->start;
				member->end = teleporter->end;
				member->cameraPosition = teleporter->cameraPosition;
				break;
			}
		}
	}
}

// Address: 0x0018AD30
// Status: matching
// Symbol: _$E1
// Address: 0x0018C970
// Status: matching
// Symbol: _$E2
// Address: 0x001EBABC
CSysTeleporterManager g_TeleporterManager;

extern D3DRECT g_fullScreenViewport;

// Inline: the scalar deleting destructor 0x0001E0B0 stores the vtable only
inline CSysTeleporterManager::~CSysTeleporterManager() {}

// Address: 0x0001E0B0
// Status: matching
// CSysTeleporterManager::`scalar_deleting_destructor'. It waits for the
// destructor and comes out ahead of AddMember, which waits for the member's
// constructor.

