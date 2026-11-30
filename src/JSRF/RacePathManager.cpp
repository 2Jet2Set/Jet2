/* JSRF Decompilation: JSRF/RacePathManager.cpp
Object 0x00066BB0-0x0006C83A (provisional name): CSysRacePathManager (race
paths and lap counting), the controller rumble player CRumble,
CSaveMenu (save/load menu), GraphicsSettings, the skinned-model Progress
CSkinProgress and CMusashi's shader setup, StageBin (the stage file: models,
regions, sorted drawing), CStageRegions (visual regions and their light
settings) and CTalkRegistry (talk characters and triggers).

Object boundaries: docs/generated/objects.md (U026) ends the object at
0x0006C331, but StageBin's scalar deleting destructor (0x0006C340) and
ListSorted (a StageBin method: it fills StageBin::draws and calls
StageBin::RadixPass) follow, and StageBin's methods are not split
between objects. CTalkRegistry (0x0006C540-0x0006C83A) also belongs here: its
instance g_talkRegistry (0x0020C750) follows g_stageRegions (0x0020C6C0)
in .data. The range ends before TalkCharLive::TalkCharLive (0x0006C840).

Globals defined here: g_RacePathManager, g_stageRegions and
g_graphicsSettings (the inline destructors make VC7 emit the scalar deleting
destructors; for the first two the original has the vtable in initialized
.data, VC7 adds dynamic initializers, as in CBatchBuffer).

Source shapes that mattered, found by compiling variants:
- CSaveMenu::AllocSaveFile: the key pointers come from a loop over the
  previous key; the constructor clears children with a loop.
- CSaveMenu::Exec0Default: the case order (0, 1, 2, 4, 5, 3, 6, 7, 8) and the
  failed-load branch first give the original block order.
- CancelMenu and FillSlotMenu: identical cases or branches written twice
  (case 0 and case 1; `if (mode == 0) x; else if (used) x;`) give the
  original constant registers.
- CStageRegions::UpdateVisibleRegions: the bit set is cleared with a loop (memset
  orders the rep stosd setup differently).
- CSkinProgress: its Free override is inline, so the destructor
  expands it and calls FreeMesh through the known vtable (call
  [0x001CC14C]), as the original does.
- GraphicsSettings::GraphicsSettings: the last loop is one flat loop over the
  95 entries, which VC7 unrolls by five.
- StageBin::ListSorted: the loop index is initialized before the list is
  reset (it holds the zero).
*/

#include <string.h>
#include "RacePathManager.hpp"
#include "../MUSASHI/MMatrix.hpp"

extern UINT g_objectCount;

// The vertex shader contexts of CMusashi used by the model drawing code

// Address: 0x00066BB0
// Status: matching
// Builds a race path from the mission data and appends it to the list. The
// empty walk over the list for a lap counting path is in the original.
RacePath * CSysRacePathManager::AddRacePath(RacePathSource * source, int lapCounting) {
	RacePath * path = (RacePath *)operator new(sizeof(RacePath));
	path->sections = (RaceSection *)operator new(source->count * sizeof(RaceSection));
	for (UINT i = 0; i < source->count; i++) {
		RaceSectionSource * src = &source->sections[i];
		MakeTriangle((float *)&path->sections[i].a, (float *)&src->p0, (float *)&src->p3, (float *)&src->p2);
		MakeTriangle((float *)&path->sections[i].b, (float *)&src->p0, (float *)&src->p2, (float *)&src->p1);
		path->sections[i].position = src->position;
	}
	path->lapLength_MAYBE = source->count;
	path->lapCounting = lapCounting;
	path->next = NULL;
	if (lapCounting != 0) {
		for (RacePath * p = this->paths; p != NULL; p = p->next) {
		}
	}
	*this->pathsTail = path;
	path->prevNext = this->pathsTail;
	this->pathsTail = &path->next;
	return path;
}

// Address: 0x00066CB0
// Status: matching
void CSysRacePathManager::freeRacePath(RacePath * racePath) {
	operator delete(racePath->sections);
	*racePath->prevNext = racePath->next;
	if (racePath->next != NULL) {
		racePath->next->prevNext = racePath->prevNext;
	} else {
		this->pathsTail = racePath->prevNext;
	}
	operator delete(racePath);
}

// Address: 0x00066D00
// Status: matching
CSysRacePathManagerMember * CSysRacePathManager::addMember(int countLaps) {
	CSysRacePathManagerMember * member = (CSysRacePathManagerMember *)operator new(sizeof(CSysRacePathManagerMember));
	member->countLaps = countLaps;
	member->section = 0;
	member->distance = 0;
	member->lap = 0;
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00066D40
// Status: matching
void CSysRacePathManager::RemoveMember(CSysRacePathManagerMember * member) {
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x00066D80
// Status: matching
// For each member: find the first section plane its line crosses (crossed,
// normal); then, for lap counting members, step the current section forwards
// or backwards on each lap counting path while the line crosses the current
// (j = 0) or the previous section (j = 1), and keep the distance to it.
void CSysRacePathManager::calledDuringExec() {
	for (CSysRacePathManagerMember * m = this->members; m != NULL; m = m->next) {
		m->crossed = FALSE;
		RacePath * path;
		for (path = this->paths; path != NULL; path = path->next) {
			for (UINT i = 0; i < path->lapLength_MAYBE; i++) {
				D3DVECTOR hit;
				RaceSection * section = &path->sections[i];
				if (IntersectLinePlane((float *)&hit, (float *)&m->line, (float *)&section->a) && IsPointBetween((float *)&m->line, (float *)&hit) &&
				    IsInTriangle((float *)&section->a, (float *)&hit)) {
					m->crossed = TRUE;
					m->normal.x = section->a.normal.x;
					m->normal.y = section->a.normal.y;
					m->normal.z = section->a.normal.z;
					break;
				}
				if (IntersectLinePlane((float *)&hit, (float *)&m->line, (float *)&section->b) && IsPointBetween((float *)&m->line, (float *)&hit) &&
				    IsInTriangle((float *)&section->b, (float *)&hit)) {
					m->crossed = TRUE;
					m->normal.x = section->b.normal.x;
					m->normal.y = section->b.normal.y;
					m->normal.z = section->b.normal.z;
					break;
				}
			}
			if (m->crossed) {
				break;
			}
		}
		if (m->countLaps != 0) {
			for (path = this->paths; path != NULL; path = path->next) {
				if (path->lapCounting == 0) {
					continue;
				}
				BOOL moved = FALSE;
				BOOL forward = FALSE;
				for (;;) {
					UINT j;
					for (j = 0; j < 2; j++) {
						if (moved) {
							if (j == 0) {
								if (!forward) {
									continue;
								}
							} else if (forward) {
								continue;
							}
						}
						int index = m->section - j * 2;
						if (index < 0) {
							index = path->lapLength_MAYBE - 1;
						}
						D3DVECTOR hit;
						RaceSection * section = &path->sections[index];
						if (IntersectLinePlane((float *)&hit, (float *)&m->line, (float *)&section->a) && IsPointBetween((float *)&m->line, (float *)&hit) &&
						    IsInTriangle((float *)&section->a, (float *)&hit)) {
							break;
						}
						if (IntersectLinePlane((float *)&hit, (float *)&m->line, (float *)&section->b) && IsPointBetween((float *)&m->line, (float *)&hit) &&
						    IsInTriangle((float *)&section->b, (float *)&hit)) {
							break;
						}
					}
					switch (j) {
					case 1:
						if (--m->section < 0) {
							m->section = path->lapLength_MAYBE - 1;
							m->lap--;
						}
						moved = TRUE;
						forward = FALSE;
						continue;
					case 0:
						if (++m->section >= (int)path->lapLength_MAYBE) {
							m->section = 0;
							m->lap++;
						}
						moved = TRUE;
						forward = TRUE;
						continue;
					}
					m->distance = DistanceToPlane(NULL, (float *)&m->line.end, (float *)&path->sections[m->section].a);
					break;
				}
			}
		}
	}
}

// Address: 0x00066FF0
// Status: matching
int CSysRacePathManager::getLapLength_MAYBE() {
	for (RacePath * path = this->paths; path != NULL; path = path->next) {
		if (path->lapCounting != 0) {
			return path->lapLength_MAYBE;
		}
	}
	return -1;
}

// Address: 0x0018AEA0
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA80
// Status: matching
// Symbol: _$E2
// Address: 0x001FB8E8
CSysRacePathManager g_RacePathManager;

// Address: 0x00067010
// Status: matching
// CSysRacePathManager::`scalar_deleting_destructor', generated here with the
// empty destructor inlined.
inline CSysRacePathManager::~CSysRacePathManager() {
}
