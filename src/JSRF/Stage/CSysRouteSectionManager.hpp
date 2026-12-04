/* JSRF Decompilation: JSRF/Stage/CSysRouteSectionManager.hpp
Types of the object 0x00065CB0-0x000663DF: CSysRouteSectionManager (vtable 0x001CB0A0,
one slot; global g_routeSectionManager at 0x001FB820). The list of regions that
CPlayerInput makes (PlayerCameraModes) and the list of members (one per CPlayer)
that are tested against them every frame. A region is made of sections; a
section is either a box given by eight points (kind 0: four planes, two per
quad) or a volume (kinds 1 and 2: whatever someVecsDirectionCheck tests). The
design is that of CSysPlaneRegionManager (PlaneRegionManager).

The geometry helpers come from PlaneRegionManager.hpp.
*/

#ifndef CSYSROUTESECTIONMANAGER_HPP
#define CSYSROUTESECTIONMANAGER_HPP

#include "PlaneRegionManager.hpp"

// Whether a point is inside a volume (0x90 bytes each; CSysTagManager.hpp)
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);

// Layout: stand-in (the 0x90-byte volume as an array of bytes; AreaVolume is the same thing again)
struct SectionVolume {
	BYTE pad_0x00[0x90];
};

// What CPlayerInput hands over for a section: the kind (in the low 16 bits;
// the sign bit marks the section as seen from inside) and the data, by kind
struct SectionSource {
	int    kind;     // 0x00
	void * data;     // 0x04, kind 0: eight D3DVECTORs, kinds 1 and 2: an SectionVolume
};

// A section (0x1D8 bytes)
struct RegionSection {
	UINT          kind;        // 0x000
	BOOL          inverted;    // 0x004
	TrianglePlane planes[4];   // 0x008, kind 0: two planes per quad
	int           hit[32];     // 0x0C8, per member: its team while it is in the section, else -1
	SectionVolume volume;      // 0x148, kinds 1 and 2
};

// A region (0x18 bytes)
struct SectionRegion {
	UINT              id;        // 0x00, the member with this id is not tested
	int               team;      // 0x04
	RegionSection *  sections;  // 0x08
	UINT              count;     // 0x0C
	SectionRegion * * prevNext;  // 0x10
	SectionRegion *   next;      // 0x14
};

// A member (0x4C bytes; CPlayer::CPlayer keeps one)
struct SectionMember {
	UINT             id;         // 0x00, the controller index of the player
	int              team;       // 0x04
	D3DVECTOR        position;   // 0x08
	SegmentRecord     line;       // 0x14, from the previous to the current position
	SectionMember * * prevNext;  // 0x44
	SectionMember *  next;       // 0x48
};

struct CSysRouteSectionManager {
	SectionRegion *    regions;       // 0x04
	SectionRegion * *  regionsTail;   // 0x08
	SectionMember *    members;       // 0x0C
	SectionMember * *  membersTail;   // 0x10
	int                memberTeam[32]; // 0x14, per id: the team of its member this frame, else -1

	CSysRouteSectionManager();
	virtual ~CSysRouteSectionManager();

	SectionRegion * AddSectionRegion(SectionSource * sources, UINT count, UINT id, int team);
	void RemoveRegion(void * regionToRemove);
	SectionMember * AddMember(UINT id, int team);
	void RemoveMember(void * memberToRemove);
	void MoveMember(void * memberToMove, D3DVECTOR * previous, D3DVECTOR * position);
	BOOL IsSectionPassable(SectionRegion * region, int * sectionIndices, UINT count);
	void calledDuringExec0Default();
};
extern CSysRouteSectionManager g_routeSectionManager;

#endif
