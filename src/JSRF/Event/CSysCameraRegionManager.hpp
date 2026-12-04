/* JSRF Decompilation: JSRF/Event/CSysCameraRegionManager.hpp
Types of the object part 0x00039920-0x00039B4E: CSysCameraRegionManager
(vtable 0x001CA168, one slot; global g_CameraRegionManager at 0x001EFC74).
The list of camera regions that the mission commands make (CMission) and the
list of members (one per CPlayer) that are tested against them every frame.
The design is that of CSysChallengeRegionManager (CSysChallengeRegionManager).
*/

#ifndef CSYSCAMERAREGIONMANAGER_HPP
#define CSYSCAMERAREGIONMANAGER_HPP

#include <stddef.h>
#include <xtl.h>

// Whether a point is inside a volume (0x90 bytes each; CSysTagManager.hpp)
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);

// Layout: stand-in (0x90 opaque bytes standing for the volume type the region test takes)
struct CameraVolume {
	BYTE pad_0x00[0x90];
};
// Layout: stand-in (eight untyped words standing for the camera values a region carries)
struct CameraSettings {
	DWORD values[8];
};

// What CMission::runNonblockingCmd hands over: the volume, then the values the
// camera takes while a member is inside (read by offset)
struct CameraRegionSource {
	CameraVolume volume;       // 0x00
	DWORD            mode;     // 0x90
	float            duration; // 0x94
	BYTE             pad_0x98[0xA0 - 0x98];
	DWORD            cameraPositionBits[3]; // 0xA0, the position one dword at a time
	CameraSettings settings;   // 0xAC
};

// A camera region (0xCC bytes)
struct CameraRegion {
	CameraVolume volume;       // 0x00, what the members are tested against
	DWORD            mode;     // 0x90
	// Copied as a vector to the member, one dword at a time from the source
	// Layout: stand-in (a union so that the position is copied a word at a time)
	union {
		D3DVECTOR    cameraPosition;      // 0x94
		DWORD        cameraPositionBits[3];
	};
	CameraSettings settings;   // 0xA0
	float            duration; // 0xC0
	CameraRegion * * prevNext; // 0xC4
	CameraRegion *   next;     // 0xC8
};

// A member tested against the regions (0x4C bytes; CPlayer keeps one and
// reads the part taken from the region it is in)
struct CameraRegionMember {
	D3DVECTOR        position;     // 0x00
	BOOL             active;       // 0x0C, inside a region
	DWORD            mode;         // 0x10, mode of the region the member is in
	D3DVECTOR        cameraPosition; // 0x14, the camera position of the region
	CameraSettings settings;   // 0x20
	float            duration; // 0x40
	CameraRegionMember * * prevNext; // 0x44
	CameraRegionMember *   next;     // 0x48
};

struct CSysCameraRegionManager {
	CameraRegion *       regions;       // 0x04
	CameraRegion * *     regionsTail;   // 0x08
	CameraRegionMember * members;       // 0x0C
	CameraRegionMember * * membersTail; // 0x10

	// Inline: the scalar deleting destructor 0x00039B30 stores the vtable only
	CSysCameraRegionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members) { }
	virtual ~CSysCameraRegionManager();

	CameraRegion * AddCameraRegion(CameraRegionSource * source);
	void freeCameraRegion(void * region);
	CameraRegionMember * AddMember();
	void RemoveCameraMember(void * member);
	void SetMemberPosition(void * member, D3DVECTOR * position);
	void calledDuringExec();
};
extern CSysCameraRegionManager g_CameraRegionManager;

#endif
