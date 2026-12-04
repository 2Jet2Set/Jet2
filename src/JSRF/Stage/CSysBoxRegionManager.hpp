/* JSRF Decompilation: JSRF/Stage/CSysBoxRegionManager.hpp
Types of the object 0x00066990-0x00066BAF: CSysBoxRegionManager (vtable
0x001CB0F0, one slot; global g_BoxRegionManager at 0x001FB8CC). The list of
box regions that the mission commands make (CMission) and the list of members
(one per CPlayer) that are tested against them every frame; a region is a
number of 0x90 byte volumes (what someVecsDirectionCheck tests). The design is
that of CSysPlaneRegionManager (PlaneRegionManager).
*/

#ifndef CSYSBOXREGIONMANAGER_HPP
#define CSYSBOXREGIONMANAGER_HPP

#include <stddef.h>
#include <xtl.h>

// Whether a point is inside a volume (0x90 bytes each; CSysTagManager.hpp)
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);

// Layout: stand-in (the 0x90-byte volume as an array of bytes; SectionVolume is the same thing again)
struct AreaVolume {
	BYTE pad_0x00[0x90];
};

// What CMission::runNonblockingCmd hands over: the volumes and their number
struct AreaSource {
	AreaVolume * volumes; // 0x00
	UINT                count;   // 0x04
};

// What a member inside a region leaves in the buffer (8 bytes)
struct AreaHit {
	DWORD kind;
	DWORD id;
};

// A region (0x18 bytes)
struct BoxArea {
	AreaVolume * volumes;   // 0x00, a copy of the source
	UINT                count;     // 0x04
	BoxArea * *     prevNext;  // 0x08
	BoxArea *       next;      // 0x0C
	AreaHit *        hits;      // 0x10, in the buffer of the manager
	int                 hitCount;  // 0x14
};

// A member (0x1C bytes; CPlayer::CPlayer keeps one). Its first three dwords
// are the position that the regions are tested with.
struct BoxAreaMember {
	D3DVECTOR             position;  // 0x00
	DWORD                 regionData_MAYBE; // copied into the hit
	DWORD                 regionState_MAYBE;
	BoxAreaMember * * prevNext;  // 0x14
	BoxAreaMember *   next;      // 0x18
};

struct CSysBoxRegionManager {
	BoxArea *         regions;      // 0x04
	BoxArea * *       regionsTail;  // 0x08
	BoxAreaMember *   members;      // 0x0C
	BoxAreaMember * * membersTail;  // 0x10
	AreaHit *          buffer;       // 0x14, the hits of all regions of a frame
	int                   used;         // 0x18, hits in the buffer so far

	// Inline: the scalar deleting destructor 0x00066B80 releases the buffer
	// Layout: stand-in (0x320 is a hundred hits)
	CSysBoxRegionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members), buffer((AreaHit *)operator new(0x320)), used(0) { }
	virtual ~CSysBoxRegionManager();

	BoxArea * AddBoxRegion(AreaSource * source);
	void freeBoxRegion(unsigned * regionToFree);
	BoxAreaMember * AddMember();
	void RemoveMember(void * memberToRemove);
	void SetMemberPosition(void * member, D3DVECTOR * position);
	void calledDuringExec0Default();
};
extern CSysBoxRegionManager g_BoxRegionManager;

#endif
