/* JSRF Decompilation: JSRF/Stage/ExitNameRegionManager.hpp
Types of the object part 0x0001DC20-0x0001DDFF: CSysExitNameRegionManager
(vtable 0x001C45C0, one slot; global g_ExitNameRegionManager at 0x001EBAA8).
The list of exit name regions that the mission commands make (CMission) and
the list of members (one per CPlayer) that are tested against them every
frame. The design is that of CSysCameraRegionManager (CSysCameraRegionManager).
*/

#ifndef EXITNAMEREGIONMANAGER_HPP
#define EXITNAMEREGIONMANAGER_HPP

#include <stddef.h>
#include <xtl.h>

// Whether a point is inside a volume (0x90 bytes each; CSysTagManager.hpp)
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);

// Layout: stand-in (the 0x90-byte volume as an array of bytes; TagVolume is the real type)
struct ExitNameVolume {
	BYTE box[0x90]; // six points then six normals (TagVolume in CSysTagManager.hpp)
};

// What CMission::runNonblockingCmd hands over (0xA0 bytes): the volume, then
// the values a member takes while it is inside, read by offset
struct ExitNameRegionSource {
	ExitNameVolume volume;   // 0x00
	DWORD              nameParam0_MAYBE; // 0x90
	DWORD              nameParam1_MAYBE; // 0x94
	DWORD              nameParam2_MAYBE; // 0x98
	DWORD              name;     // 0x9C
};

// An exit name region (0xA8 bytes)
struct ExitNameRegion {
	ExitNameVolume volume;   // 0x00, what the members are tested against
	DWORD              name;     // 0x90
	// Layout: stand-in (the region's values declared twice in a union, as a vector and as three words, for two spellings of the copies)
	// Copied to the member one dword at a time from the source
	union {
		D3DVECTOR      nameParams_MAYBE; // 0x94, what SetWindowEffectState gets with the name
		struct { DWORD nameParam0_MAYBE; DWORD nameParam1_MAYBE; DWORD nameParam2_MAYBE; };
	};
	ExitNameRegion * * prevNext; // 0xA0
	ExitNameRegion *   next;     // 0xA4
};

// A member tested against the regions (0x28 bytes; CPlayer keeps one and
// reads the name of the region it is in)
struct ExitNameMember {
	D3DVECTOR   position;   // 0x00
	BOOL        active;     // 0x0C, inside a region
	int         name;       // 0x10
	D3DVECTOR   nameParams_MAYBE; // 0x14, from the region
	ExitNameMember * * prevNext; // 0x20
	ExitNameMember *   next;     // 0x24
};

struct CSysExitNameRegionManager {
	ExitNameRegion *       regions;       // 0x04
	ExitNameRegion * *     regionsTail;   // 0x08
	ExitNameMember *       members;       // 0x0C
	ExitNameMember * *     membersTail;   // 0x10

	// Inline: the scalar deleting destructor 0x0001DDE0 stores the vtable only
	CSysExitNameRegionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members) { }
	virtual ~CSysExitNameRegionManager();

	void * AddRegion(void * regionSource);
	void freeExitNameRegion(void * regionToFree);
	ExitNameMember * AddMember();
	void RemoveMember(void * member);
	void calledDuringExec();
};
extern CSysExitNameRegionManager g_ExitNameRegionManager;

#endif
