/* JSRF Decompilation: JSRF/CSysRouteSectionManager.cpp
Object 0x00065CB0-0x000663DF: CSysRouteSectionManager (vtable 0x001CB0A0, one slot;
global g_routeSectionManager at 0x001FB820), see CSysRouteSectionManager.hpp.

Edges. The part in front is the input state (PadHost.cpp, no vtable of
its own); this object's vtable 0x001CB0A0 follows the two floats of readInput
in .rdata. The part behind starts at 0x663E0 (CProgress, whose functions carry
EH handlers and whose vtable is 0x001CB0A8, the next one). The functions go in
the order of CSysPlaneRegionManager (PlaneRegionManager.cpp): add a region, remove
it, add a member, set the member's line, then the test the player state asks
for and the per frame test, then the scalar deleting destructor.
*/

#include "CSysRouteSectionManager.hpp"

// Removes a member; folded into the identical
// CSysCameraRegionManager::RemoveCameraMember (0x00039A40).
void CSysRouteSectionManager::RemoveMember(void * memberToRemove) {
	SectionMember * member = (SectionMember *)memberToRemove;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

inline CSysRouteSectionManager::CSysRouteSectionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members) {
	for (int i = 0; i < 32; i++) {
		this->memberTeam[i] = -1;
	}
}

// Address: 0x00065CB0
// Status: matching
// Adds a region made of the sections that the source lists. The low word of a source's kind says what it holds and the
// top bit that it is inverted. Kind 0 gives the eight points of a box (two planes per quad), kinds 1 and 2 a volume; the
// two volume cases are written twice, as in the original, and the original counts the sections with the parameter id
// once it is stored.
SectionRegion * CSysRouteSectionManager::AddSectionRegion(SectionSource * sources, UINT count, UINT id, int team) {
	SectionRegion * region = (SectionRegion *)operator new(sizeof(SectionRegion));
	region->id = id;
	region->team = team;
	region->sections = (RegionSection *)operator new(count * sizeof(RegionSection));
	region->count = count;
	for (id = 0; id < count; id++) {
		UINT k;
		region->sections[id].kind = sources[id].kind & 0xFFFF;
		if (sources[id].kind & 0x80000000) {
			region->sections[id].inverted = 1;
		} else {
			region->sections[id].inverted = 0;
		}
		for (k = 0; k < 32; k++) {
			region->sections[id].hit[k] = -1;
		}
		switch (sources[id].kind & 0xFFFF) {
		case 2:
			region->sections[id].volume = *(SectionVolume *)sources[id].data;
			break;
		case 0: {
			D3DVECTOR * p = (D3DVECTOR *)sources[id].data;
			D3DVECTOR * d = &p[3];
			MakeTriangle((float *)&region->sections[id].planes[0], (float *)&p[0], (float *)d, (float *)&p[2]);
			D3DVECTOR * b = &p[1];
			MakeTriangle((float *)&region->sections[id].planes[1], (float *)&p[0], (float *)&p[2], (float *)b);
			MakeTriangle((float *)&region->sections[id].planes[2], (float *)&p[4], (float *)&p[7], (float *)&p[6]);
			MakeTriangle((float *)&region->sections[id].planes[3], (float *)&p[4], (float *)&p[6], (float *)&p[5]);
			break;
		}
		case 1:
			region->sections[id].volume = *(SectionVolume *)sources[id].data;
			break;
		}
	}
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}
// Address: 0x00065E50
// Status: matching
// Removes a region.
void CSysRouteSectionManager::RemoveRegion(void * regionToRemove) {
	SectionRegion * region = (SectionRegion *)regionToRemove;
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	operator delete(region->sections);
	operator delete(region);
}

// Address: 0x00065E90
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
SectionMember * CSysRouteSectionManager::AddMember(UINT id, int team) {
	SectionMember * member = (SectionMember *)operator new(sizeof(SectionMember));
	member->id = id;
	member->team = team;
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00065ED0
// Status: matching
// Sets a member's position and its line from the previous to the current
// position.
void CSysRouteSectionManager::MoveMember(void * memberToMove, D3DVECTOR * previous, D3DVECTOR * position) {
	SectionMember * member = (SectionMember *)memberToMove;
	member->position = *position;
	MakeSegment((float *)&member->line, (float *)previous, (float *)position);
}

// Address: 0x00065F10
// Status: matching
// Whether the member of a region may go through the given sections: the
// members outside the region's team must have touched one of the sections of
// kind 0 or 1 (and none of kind 2), the members with the team must have done
// so for the sections seen from inside.
BOOL CSysRouteSectionManager::IsSectionPassable(SectionRegion * region, int * sectionIndices, UINT count) {
	if (count == 0) {
		return FALSE;
	}
	{
		int touched[32];
		for (UINT k = 0; k < 32; k++) {
			touched[k] = 0;
		}
		BOOL insideSeen = FALSE;
		BOOL outsideSeen = FALSE;
		{
			for (UINT i = 0; i < count; i++) {
				RegionSection * section = &region->sections[sectionIndices[i]];
				if (section->inverted != 0) {
					if (section->kind > 1) {
						if (section->kind == 2) {
							for (UINT k = 0; k < 32; k++) {
								if (this->memberTeam[k] >= 0 && this->memberTeam[k] == region->team && k != region->id &&
								    section->hit[k] >= 0) {
									return FALSE;
								}
							}
						}
					} else {
						for (UINT k = 0; k < 32; k++) {
							if (touched[k] == 0 && this->memberTeam[k] >= 0 && this->memberTeam[k] == region->team &&
							    k != region->id && section->hit[k] >= 0) {
								touched[k] = 1;
							}
						}
						insideSeen = TRUE;
					}
				} else if (section->kind > 1) {
					if (section->kind == 2) {
						for (UINT k = 0; k < 32; k++) {
							if (this->memberTeam[k] >= 0 && this->memberTeam[k] != region->team && section->hit[k] >= 0) {
								return FALSE;
							}
						}
					}
				} else {
					for (UINT k = 0; k < 32; k++) {
						if (touched[k] == 0 && this->memberTeam[k] >= 0 && this->memberTeam[k] != region->team &&
						    section->hit[k] >= 0) {
							touched[k] = 1;
						}
					}
					outsideSeen = TRUE;
				}
			}
		}
		for (UINT k = 0; k < 32; k++) {
			BOOL outsideTouched = FALSE;
			BOOL outsideChecked = FALSE;
			if (outsideSeen && this->memberTeam[k] >= 0 && this->memberTeam[k] != region->team) {
				if (touched[k] != 0) {
					outsideTouched = TRUE;
				}
				outsideChecked = TRUE;
			}
			if (insideSeen && this->memberTeam[k] >= 0 && this->memberTeam[k] == region->team && k != region->id) {
				if (touched[k] == 0 && !outsideTouched) {
					return FALSE;
				}
			} else if (outsideChecked && !outsideTouched) {
				return FALSE;
			}
		}
	}
	return TRUE;
}

// Address: 0x00066110
// Status: matching
// Records, for every member, its team in memberTeam and, in every section of
// the other regions, whether the member's line crosses it from the front
// (kind 0: the planes, tested one by one) or its position is inside (kinds 1
// and 2).
void CSysRouteSectionManager::calledDuringExec0Default() {
	for (UINT k = 0; k < 32; k++) {
		this->memberTeam[k] = -1;
	}
	for (SectionMember * member = this->members; member != NULL; member = member->next) {
		this->memberTeam[member->id] = member->team;
		for (SectionRegion * region = this->regions; region != NULL; region = region->next) {
			if (member->id == region->id) {
				continue;
			}
			for (UINT i = 0; i < region->count; i++) {
				RegionSection * section = &region->sections[i];
				switch (section->kind) {
				case 1:
				case 2:
					if (someVecsDirectionCheck(&member->position, (D3DVECTOR *)&section->volume)) {
						section->hit[member->id] = member->team;
					} else {
						section->hit[member->id] = -1;
					}
					break;
				case 0: {
					D3DVECTOR hit;
					if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&section->planes[0]) && IsPointBetween((float *)&member->line, (float *)&hit) &&
					    IsInTriangle((float *)&section->planes[0], (float *)&hit)) {
						if (vDot(&member->line.direction, &section->planes[0].normal) < 0.0f) {
							section->hit[member->id] = member->team;
						} else {
							section->hit[member->id] = -1;
						}
					}
					if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&section->planes[1]) && IsPointBetween((float *)&member->line, (float *)&hit) &&
					    IsInTriangle((float *)&section->planes[1], (float *)&hit)) {
						if (vDot(&member->line.direction, &section->planes[0].normal) < 0.0f) {
							section->hit[member->id] = member->team;
						} else {
							section->hit[member->id] = -1;
						}
					}
					if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&section->planes[2]) && IsPointBetween((float *)&member->line, (float *)&hit) &&
					    IsInTriangle((float *)&section->planes[2], (float *)&hit)) {
						if (vDot(&member->line.direction, &section->planes[2].normal) < 0.0f) {
							section->hit[member->id] = -1;
						} else {
							section->hit[member->id] = member->team;
						}
					}
					if (IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&section->planes[3]) && IsPointBetween((float *)&member->line, (float *)&hit) &&
					    IsInTriangle((float *)&section->planes[3], (float *)&hit)) {
						if (vDot(&member->line.direction, &section->planes[2].normal) < 0.0f) {
							section->hit[member->id] = -1;
						} else {
							section->hit[member->id] = member->team;
						}
					}
					break;
				}
				}
			}
		}
	}
}

inline CSysRouteSectionManager::~CSysRouteSectionManager() {
}

// Address: 0x0018AE50
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA50
// Status: matching
// Symbol: _$E2
// Address: 0x001FB820
CSysRouteSectionManager g_routeSectionManager;

// Address: 0x000663C0
// Status: matching
// CSysRouteSectionManager::`scalar_deleting_destructor', generated with the vtable.
